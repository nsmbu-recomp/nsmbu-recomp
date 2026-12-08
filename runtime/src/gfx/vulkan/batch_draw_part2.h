// Same-state draw runs, part 2. Included by draw.cpp inside namespace gfxvk, after draw()
// is declared. A vertex shader's batched variant is rewritten and compiled on its own thread.
#pragma once
#include <atomic>
#include <cstdlib>
#include <map>
#include <memory>
#include <thread>
#include <utility>

inline bool batch_runs_on() { return draw_batch::env_on("NSMBU_VK_BATCH_RUNS"); }
inline bool batch_can_hold(const uint32_t* r) {
    static const bool blocked = draw_batch::runs_blocked(std::getenv("NSMBU_VK_BATCH_RUNS"), intel_classic_active());
    const bool gs = r[REGADDR::VGT_GS_MODE] != 0;
    const bool ok = batch_runs_on() && R.device && !gs && !blocked;
    static int logged = 0;
    if (!ok && logged < 4) {
        ++logged;
        LOG("[vulkan batch] no run held: on %d device %d geometry shader %d",
            batch_runs_on(), R.device != VK_NULL_HANDLE, gs);
    }
    return ok;
}
inline void batch_register() {
    static const bool registered = [] {
        draw_batch::can_hold() = batch_can_hold;
        if (draw_batch::runs_blocked(std::getenv("NSMBU_VK_BATCH_RUNS"), intel_classic_active()))
            LOG("[vulkan batch] same-state runs off (Intel Windows render passes; NSMBU_VK_BATCH_RUNS=1 turns them on)");
        else
            LOG("[vulkan batch] same-state runs %s (NSMBU_VK_BATCH_RUNS)", batch_runs_on() ? "on" : "off");
        return true;
    }();
    (void)registered;
}

struct BatchVariant {
    std::atomic<int> state{0};
    const vk::Shader* base = nullptr;
    const LatteDecompilerShader* baseDec = nullptr;
    std::unique_ptr<vk::Shader> shader;
    vk::batch::Variant layout;
};
inline std::map<std::pair<uint64_t, uint32_t>, std::shared_ptr<BatchVariant>> g_batchVariants;
inline std::atomic<uint64_t> g_batchVariantsMade{0}, g_batchVariantsFailed{0};
inline void clear_batch_variants() { g_batchVariants.clear(); }
inline BatchVariant* batch_variant(vk::Shader* base, uint32_t blocks) {
    auto& slot = g_batchVariants[{base->key, blocks}];
    if (slot && (slot->base != base || slot->baseDec != base->dec)) slot.reset();
    if (slot) return slot.get();
    slot = std::make_shared<BatchVariant>();
    slot->base = base;
    slot->baseDec = base->dec;
    auto sh = std::make_unique<vk::Shader>(*base);
    const uint64_t salt = 0xBA7C4ED000000000ull ^ (0x9E3779B97F4A7C15ull * (uint64_t(blocks) + 1));
    sh->key = base->key ^ salt;
    sh->pipelineId = base->pipelineId ^ salt;
    sh->spirvWords.reset();
    sh->compile.reset();
    sh->glsl.clear();
    sh->translatedGlsl.clear();
    sh->error.clear();
    slot->shader = std::move(sh);
    slot->layout.blocks = blocks & 0xFFFF;
    slot->layout.support = blocks >> 16 & 1;
    slot->layout.supportBytes = uint32_t((std::max(base->uniforms.offset_endOfBlock, 16) + 15) & ~15);
    std::thread([v = slot, source = base->batchSource, maxRange = R.properties.limits.maxUniformBufferRange] {
        std::string glsl, why;
        bool ok = false;
        try {
            ok = source && vk::batch::rewrite(*source, v->layout, maxRange, glsl, &why);
            if (!source) why = "no shader text";
            if (ok) {
                auto compiled = vk::compile_glsl(glsl, true, &why);
                ok = !compiled.empty();
                if (ok) v->shader->spirvWords = std::make_shared<const std::vector<uint32_t>>(std::move(compiled));
                else if (why.empty()) why = "an empty compile";
            }
        } catch (const std::exception& e) {
            ok = false;
            why = e.what();
        }
        if (!ok && g_batchVariantsFailed.load() < 8)
            LOG("[vulkan batch] a vertex shader's batched variant failed: %s", why.c_str());
        ++(ok ? g_batchVariantsMade : g_batchVariantsFailed);
        v->state.store(ok ? 1 : 2, std::memory_order_release);
    }).detach();
    return slot.get();
}
enum BatchWhy { kBatchDrawn, kBatchState, kBatchFetch, kBatchShader, kBatchBlocks, kBatchMaking,
                kBatchFailed, kBatchPipeline, kBatchWhys };
inline uint64_t g_batchWhy[kBatchWhys]{}, g_batchPieces = 0, g_batchDraws = 0;
inline bool batch_accept(const uint32_t* r, const draw_batch::Batch& run, BatchDraw& out) {
    auto no = [](BatchWhy why) { ++g_batchWhy[why]; return false; };
    if (!batch_can_hold(r)) return no(kBatchState);
    uint64_t fsKey = 0;
    LatteFetchShader* fs = vk::get_fetch_shader(r, &fsKey, R.frame);
    if (!fs) return no(kBatchFetch);
    for (const auto& g : fs->bufferGroups)
        for (int j = 0; j < g.attribCount; ++j)
            if (g.attrib[j].fetchType != LatteConst::VertexFetchType2::VERTEX_DATA) return no(kBatchFetch);
    vk::Shader *vs = nullptr, *ps = nullptr;
    vs = vk::translate(r, true, fs, fsKey, R.frame, g_shader_state_gen);
    ps = vk::translate(r, false, fs, fsKey, R.frame, g_shader_state_gen, vs && vs->dec ? vs : nullptr);
    if (!vs || !vs->ready() || !vs->batchSource || !vs->dec || !ps || !ps->ready()) return no(kBatchShader);
    uint32_t blocks = 0, remapped = 0;
    for (uint32_t i = 0; i < 16; ++i)
        if ((run.blocks >> i & 1) && vs->mapping.uniformBuffersBindingPoint[i] >= 0) blocks |= 1u << i;
    if (vs->uniforms.offset_remapped >= 0 && vs->mapping.uniformVarsBufferBindingPoint >= 0)
        for (const auto& group : vs->dec->list_remappedUniformEntries_bufferGroups) {
            const uint32_t i = group.kcacheBankIdOffset / 4 / 7;
            if (i < 16 && (run.blocks >> i & 1)) remapped |= 1u << i;
        }
    for (uint32_t i = 0; i < 16; ++i) {
        if (!((blocks | remapped) >> i & 1)) continue;
        for (uint32_t k = 0; k < run.count; ++k)
            if (!run.addrs[k][i]) return no(kBatchBlocks);
    }
    BatchVariant* v = batch_variant(vs, blocks | (remapped ? 1u << 16 : 0));
    const int state = v->state.load(std::memory_order_acquire);
    if (state == 0) return no(kBatchMaking);
    if (state != 1) return no(kBatchFailed);
    out = {&run, vs, v->shader.get(), &v->layout, 0, 0, false};
    return true;
}
inline void batch_log() {
    static const bool stats = env::VK_STATS() != nullptr;
    if (!stats) return;
    static uint64_t frame0 = 0;
    if (R.frame < frame0 + 600) return;
    const double f = frame0 ? double(R.frame - frame0) : 600.0;
    frame0 = R.frame;
    LOG("[vulkan batch] per frame: %.1f runs drawn as %.1f instanced draws (%.0f draws in them); runs drawn draw by draw: "
        "%.1f state, %.1f fetch, %.1f shader, %.1f blocks, %.1f variant being made, %.1f variant failed, %.1f pipeline not ready; "
        "variants made %llu, failed %llu",
        g_batchWhy[kBatchDrawn] / f, g_batchDraws / f, g_batchPieces / f, g_batchWhy[kBatchState] / f,
        g_batchWhy[kBatchFetch] / f, g_batchWhy[kBatchShader] / f, g_batchWhy[kBatchBlocks] / f,
        g_batchWhy[kBatchMaking] / f, g_batchWhy[kBatchFailed] / f, g_batchWhy[kBatchPipeline] / f,
        (unsigned long long)g_batchVariantsMade.load(), (unsigned long long)g_batchVariantsFailed.load());
    for (auto& w : g_batchWhy) w = 0;
    g_batchPieces = 0;
    g_batchDraws = 0;
}
inline void batch_draw_run(const uint32_t* r, uint32_t prim, uint32_t count, uint32_t indexType, uint32_t indexAddr,
                           uint32_t baseVertex, const draw_batch::Batch& run) {
    batch_log();
    BatchDraw b;
    if (!batch_accept(r, run, b)) return;
    struct Clear { ~Clear() { batch_draw() = nullptr; } } clear;
    static const uint32_t testChunk = [] {
        const char* e = std::getenv("NSMBU_TEST_BATCH_CHUNK");
        return e ? uint32_t(std::atoi(e)) : 0u;
    }();
    const uint32_t chunk = testChunk ? std::min(testChunk, b.layout->pieces) : b.layout->pieces;
    for (uint32_t first = 0; first < run.count; first += chunk) {
        b.first = first;
        b.count = std::min(chunk, run.count - first);
        b.declined = false;
        batch_draw() = &b;
        draw(r, prim, count, indexType, indexAddr, baseVertex, b.count);
        batch_draw() = nullptr;
        if (!b.declined) {
            ++g_batchDraws;
            continue;
        }
        if (!first) {
            ++g_batchWhy[kBatchPipeline];
            return;
        }
        uint32_t* regs = const_cast<uint32_t*>(r);
        uint32_t saved[16];
        for (uint32_t i = 0; i < 16; ++i) saved[i] = regs[mmSQ_VTX_UNIFORM_BLOCK_START + i * 7];
        for (uint32_t k = first; k < run.count; ++k) {
            for (uint32_t i = 0; i < 16; ++i) regs[mmSQ_VTX_UNIFORM_BLOCK_START + i * 7] = run.addrs[k][i];
            draw(r, prim, count, indexType, indexAddr, baseVertex, 1);
        }
        for (uint32_t i = 0; i < 16; ++i) regs[mmSQ_VTX_UNIFORM_BLOCK_START + i * 7] = saved[i];
        break;
    }
    draw_batch::consumed() = true;
    ++g_batchWhy[kBatchDrawn];
    g_batchPieces += run.count;
}
