#include "../platform/host.h"
#include "core/env.h"
#include "core/log_detail.h"
#ifdef __APPLE__
#include <pthread/qos.h>
#endif
#include <condition_variable>
#include <deque>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <atomic>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

#include "gx2.h"
#include "gfx/frame_dump.h"
#include "gx2_cmd.h"
#include "gx2_fence.h"
#include "gx2_regs.h"
#define GX2_KNUMREGS_READY 1
#include "register_class.h"
#undef GX2_KNUMREGS_READY
#include "uniform_pack_gen.h"
#include "register_blocks.h"
#include "gx2_texture_regs.h"
#ifdef NSMBU_HAS_VULKAN
#include "shader_key_dirty.h"
#include "gfx/vulkan/api.h"
#endif
#include "core/runtime.h"
#include "core/debug_dump.h"
#include "scripting/scripting_ctl.h"
#include "save/savestate.h"
#include "mods/hot_reloading/hot_reloading.h"
#include "mods/sdk/nsmbu.h"
#include "guest_addr.h"
#include "gfx/aspect.h"
#include "gfx/renderer.h"
#include "gfx/draw_batch.h"
#include "overlay/hostui.h"
#include "platform/perf_hint.h"
#include "gfx/render_prof.h"
#include "mods/packages.h"
#include "hooks/collision_wireframe.h"
#include "hooks/interp.h"
#include "hooks/interp_pacing.h"
#include "vsync_pacing.h"

using namespace Latte;

namespace render {
static std::atomic<int64_t> g_host_present_ns{0};
static std::atomic<int64_t> g_repeat_hold_ns{0};
static std::atomic<uint64_t> g_host_presents{0};

static int64_t steady_ns() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
void note_host_present() {
    g_host_present_ns.store(steady_ns(), std::memory_order_relaxed);
    g_host_presents.fetch_add(1, std::memory_order_relaxed);
}
int64_t last_host_present_ns() { return g_host_present_ns.load(std::memory_order_relaxed); }
int64_t since_host_present_ns() {
    const int64_t last = last_host_present_ns();
    if (last <= 0) return -1;
    return steady_ns() - last;
}
int64_t repeat_hold_ns() { return g_repeat_hold_ns.load(std::memory_order_relaxed); }
void hold_repeat() { g_repeat_hold_ns.store(steady_ns() + 2000000, std::memory_order_relaxed); }
uint64_t host_presents() { return g_host_presents.load(std::memory_order_relaxed); }

static std::atomic<int64_t> g_deferred_present_ns{0};
void arm_deferred_present_in(int64_t delay_ns) {
    if (delay_ns <= 0) {
        g_deferred_present_ns.store(0, std::memory_order_relaxed);
        return;
    }
    g_deferred_present_ns.store(steady_ns() + delay_ns, std::memory_order_relaxed);
}
void clear_deferred_present() { g_deferred_present_ns.store(0, std::memory_order_relaxed); }
bool deferred_present_due() {
    const int64_t due = g_deferred_present_ns.load(std::memory_order_relaxed);
    if (due <= 0 || steady_ns() < due) return false;
    int64_t expected = due;
    return g_deferred_present_ns.compare_exchange_strong(expected, 0, std::memory_order_relaxed);
}
}

namespace gx2 {

static uint32 g_regs[kNumRegs];
static uint32* g_shadow = nullptr;
static std::unordered_map<uint32, std::vector<uint32>> g_contexts;
static std::recursive_mutex g_exec_mutex;
static RegisterBlocks<kNumRegs> g_register_blocks;

uint32* regs() { return g_regs; }

extern "C" { uint64_t g_shader_state_gen = 1; }
uint64_t g_uniform_pack_gen = 1;

static_assert(mmSQ_ALU_CONSTANT0_0 == 0xC000);
static_assert(mmSQ_VTX_ATTRIBUTE_BLOCK_START == 0xE8C0);
static_assert(mmSQ_VTX_UNIFORM_BLOCK_START == 0xE7E0);
static_assert(mmSQ_PS_UNIFORM_BLOCK_START == 0xE250);
static_assert(mmSQ_GS_UNIFORM_BLOCK_START == 0xECB0);
static_assert(uint32(REGADDR::SQ_TEX_RESOURCE_WORD0_N_PS) == 0xE000);
static_assert(uint32(REGADDR::SQ_TEX_RESOURCE_WORD0_N_VS) == 0xE460);
static_assert(uint32(REGADDR::SQ_TEX_RESOURCE_WORD0_N_GS) == 0xE930);
static_assert(uint32(REGADDR::SX_ALPHA_REF) == 0xA10E);
static_assert(uint32(REGADDR::PA_SU_POINT_SIZE) == 0xA280);
static_assert(uint32(REGADDR::PA_CL_VPORT_XSCALE) == 0xA10F);
static_assert(uint32(REGADDR::PA_CL_VPORT_YSCALE) == 0xA111);
static_assert(LATTE_NUM_MAX_TEX_UNITS == 18);

static bool shader_address_memo() {
#ifdef NSMBU_HAS_VULKAN
    static const bool addressMemo = [] {
        const char* e = env::VK_SHADER_ADDRESS_MEMO();
        return render::vulkan() && e && !strcmp(e, "1");
    }();
    return addressMemo;
#else
    return false;
#endif
}
static bool shader_irrelevant(uint32 reg) {
    static bool memo[kNumRegs];
    static const bool filled = [] {
        const bool addressMemo = shader_address_memo();
        for (uint32 r = 0; r < kNumRegs; r++) memo[r] = shader_irrelevant_reg(r, addressMemo);
        return true;
    }();
    (void)filled;
    if (reg >= kNumRegs) return false;
    return memo[reg];
}
static bool uniform_pack_changed(uint32 first, const uint32* v, uint32 n) {
    auto span = [&](uint32 base, uint32 count) {
        uint32 end = first + n, bend = base + count;
        if (first >= bend || base >= end) return false;
        uint32 lo = first > base ? first : base;
        uint32 hi = end < bend ? end : bend;
        return memcmp(&g_regs[lo], v + (lo - first), (hi - lo) * 4) != 0;
    };
    if (span(mmSQ_ALU_CONSTANT0_0, 0x1000)) return true;
    if (span(uint32(mmSQ_VTX_UNIFORM_BLOCK_START), 7 * 16)) return true;
    if (span(uint32(mmSQ_PS_UNIFORM_BLOCK_START), 7 * 16)) return true;
    if (span(uint32(mmSQ_GS_UNIFORM_BLOCK_START), 7 * 16)) return true;
    const uint32 one[] = {
        uint32(REGADDR::SX_ALPHA_REF), uint32(REGADDR::PA_SU_POINT_SIZE),
        uint32(REGADDR::PA_CL_VPORT_XSCALE), uint32(REGADDR::PA_CL_VPORT_YSCALE)};
    for (uint32 r : one)
        if (r >= first && r < first + n && g_regs[r] != v[r - first]) return true;
    return false;
}
static ShaderKeyDirtyStats shaderKeyDirtyStats;
ShaderKeyDirtyStats shader_key_dirty_stats() { return shaderKeyDirtyStats; }

#ifdef NSMBU_HAS_VULKAN
struct KeyBits { bool known; uint32 mask; };
static const KeyBits& key_bits(uint32 reg) {
    static KeyBits table[kNumRegs];
    static const bool ready = [] {
        for (uint32 r = 0; r < kNumRegs; ++r)
            table[r].known = vulkan_shader_key_mask(r, table[r].mask);
        return true;
    }();
    (void)ready;
    return table[reg];
}
static bool same_words(const uint32* a, const uint32* b, uint32 n) {
    for (uint32 i = 0; i < n; ++i)
        if (a[i] != b[i]) return false;
    return true;
}
#endif

void mirror_reg(uint32 reg, uint32 value) {
    if (reg >= kNumRegs) return;
    g_regs[reg] = value;
    if (g_shadow) g_shadow[reg] = value;
}
#ifdef NSMBU_HAS_VULKAN
static void apply_small_regs(uint32 first, const uint32* v, uint32 n) {
    if (same_words(&g_regs[first], v, n) &&
        (!g_shadow || same_words(&g_shadow[first], v, n)))
        return;
    static const bool keyDirty = [] {
        const char* e = env::VK_SHADER_KEY_DIRTY();
        return e && !strcmp(e, "1");
    }();
    const bool collectStats = log_detail::on(log_detail::kPerformance);
    const bool packChanged = uniform_pack_changed(first, v, n);
    bool changed = false, shadowDiff = false;
    const bool classify = rprof::enabled();
    bool baselineBump = false, actualBump = false;
    uint64_t maskedWords = 0;
    for (uint32 i = 0; i < n; ++i) {
        const uint32 reg = first + i, value = v[i], old = g_regs[reg];
        if (g_shadow && g_shadow[reg] != value) shadowDiff = true;
        if (old == value) continue;
        changed = true;
        g_regs[reg] = value;
        if (classify) {
            if (rprof::fast_class_reg(reg)) rprof::g_reg_dirty |= 1;
            else rprof::note_other_reg(reg);
        }
        if ((collectStats || !actualBump) && !shader_irrelevant(reg)) {
            baselineBump = true;
            const KeyBits& bits = key_bits(reg);
            if (keyDirty && bits.known && !((old ^ value) & bits.mask)) {
                if (collectStats) ++maskedWords;
            } else actualBump = true;
        }
    }
    if (shadowDiff) {
        for (uint32 i = 0; i < n; ++i) g_shadow[first + i] = v[i];
    }
    if (!changed) return;
    if (packChanged) ++g_uniform_pack_gen;
    if (actualBump) ++g_shader_state_gen;
    if (collectStats) {
        ++shaderKeyDirtyStats.changedBatches;
        shaderKeyDirtyStats.baselineWouldBumps += baselineBump;
        shaderKeyDirtyStats.actualBumps += actualBump;
        shaderKeyDirtyStats.avoidedBumps += baselineBump && !actualBump;
        shaderKeyDirtyStats.maskedWords += maskedWords;
    }
}
#endif

static void apply_regs(uint32 first, const uint32* v, uint32 n) {
    if (first >= kNumRegs || n > kNumRegs - first) return;
    g_register_blocks.touch(first, n);
    if (n == 1 && g_regs[first] == v[0] && (!g_shadow || g_shadow[first] == v[0])) return;
#ifdef NSMBU_HAS_VULKAN
    const bool collectVkStats = log_detail::on(log_detail::kPerformance);
#else
    constexpr bool collectVkStats = false;
#endif
    if (first >= mmSQ_ALU_CONSTANT0_0 && first + n <= mmSQ_ALU_CONSTANT0_0 + 0x1000 && !collectVkStats) {
        if (memcmp(&g_regs[first], v, n * 4) != 0) {
            if (rprof::enabled()) {
                static const bool aluFast = [] {
                    for (uint32 r = mmSQ_ALU_CONSTANT0_0; r < mmSQ_ALU_CONSTANT0_0 + 0x1000; ++r)
                        if (!rprof::fast_class_reg(r)) return false;
                    return true;
                }();
                if (aluFast) rprof::g_reg_dirty |= 1;
                else
                    for (uint32 i = 0; i < n; ++i)
                        if (g_regs[first + i] != v[i]) {
                            if (rprof::fast_class_reg(first + i)) rprof::g_reg_dirty |= 1;
                            else rprof::note_other_reg(first + i);
                        }
            }
            memcpy(&g_regs[first], v, n * 4);
            ++g_uniform_pack_gen;
        }
        if (g_shadow && memcmp(&g_shadow[first], v, n * 4) != 0) memcpy(&g_shadow[first], v, n * 4);
        return;
    }
#ifdef NSMBU_HAS_VULKAN

    static const bool fusedSmall = [] {
        const char* e = env::VK_FUSE_SMALL_REGS();

        return render::vulkan() && (!e || strcmp(e, "0") != 0);
    }();
    if (fusedSmall && n <= 16) {
        apply_small_regs(first, v, n);
        return;
    }
#endif
    if (memcmp(&g_regs[first], v, n * 4) != 0) {
        const bool packChanged = uniform_pack_changed(first, v, n);
        if (rprof::enabled())
            for (uint32 i = 0; i < n; i++)
                if (g_regs[first + i] != v[i]) {
                    if (rprof::fast_class_reg(first + i)) rprof::g_reg_dirty |= 1;
                    else rprof::note_other_reg(first + i);
                }
#ifdef NSMBU_HAS_VULKAN
        static const bool keyDirty = [] {
            const char* value = env::VK_SHADER_KEY_DIRTY();
            return render::vulkan() && value && !strcmp(value, "1");
        }();
        const bool collectStats = render::vulkan() && log_detail::on(log_detail::kPerformance);
        if(keyDirty || collectStats) {
            bool baselineBump = false, actualBump = false;
            uint64_t maskedWords = 0;
            for(uint32 i = 0; i < n; ++i) {
                uint32 reg = first + i;
                if(g_regs[reg] == v[i] || shader_irrelevant(reg)) continue;
                baselineBump = true;
                const KeyBits& bits = key_bits(reg);
                if(keyDirty && bits.known && !((g_regs[reg] ^ v[i]) & bits.mask)) {
                    if(collectStats) ++maskedWords;
                } else actualBump = true;
                if(actualBump && !collectStats) break;
            }
            if(actualBump) ++g_shader_state_gen;
            if(collectStats) {
                ++shaderKeyDirtyStats.changedBatches;
                shaderKeyDirtyStats.baselineWouldBumps += baselineBump;
                shaderKeyDirtyStats.actualBumps += actualBump;
                shaderKeyDirtyStats.avoidedBumps += baselineBump && !actualBump;
                shaderKeyDirtyStats.maskedWords += maskedWords;
            }
        } else
#endif
        for (uint32 i = 0; i < n; i++)
            if (g_regs[first + i] != v[i] && !shader_irrelevant(first + i)) { g_shader_state_gen++; break; }
        memcpy(&g_regs[first], v, n * 4);
        if (packChanged) ++g_uniform_pack_gen;
    }
    if (g_shadow && memcmp(&g_shadow[first], v, n * 4) != 0) memcpy(&g_shadow[first], v, n * 4);
}

struct Recording {
    uint32 start = 0, pos = 0, end = 0;
};
static thread_local Recording t_rec;

static void execute_one(Op op, const uint32* p, uint32 n);

static const bool g_render_thread = env::NO_RENDER_THREAD() == nullptr;
static std::mutex g_q_mutex;
static std::condition_variable g_q_cv, g_q_done_cv, g_q_space_cv;
static std::vector<uint32> g_q_pending, g_q_work;
static bool g_q_waiting = false;
static uint64_t g_fence_issued = 0, g_fence_done = 0;
static constexpr size_t kQMaxWords = 1u << 20;
static constexpr size_t kQResumeWords = kQMaxWords / 2;

struct PendingDl {
    uint32_t start, bytes;
    uint64_t fence;
};
static std::mutex g_dl_leases_mutex;
static std::vector<PendingDl> g_dl_leases;

static void dl_release_done(uint64_t fence) {
    std::lock_guard<std::mutex> lk(g_dl_leases_mutex);
    g_dl_leases.erase(std::remove_if(g_dl_leases.begin(), g_dl_leases.end(),
                          [=](const PendingDl& dl) { return dl.fence <= fence; }),
        g_dl_leases.end());
}

static void dl_lease(uint32_t ea, uint32_t bytes) {
    if (bytes > 0x1000000u || ea < 0x02000000u) return;
    std::lock_guard<std::mutex> lk(g_dl_leases_mutex);
    uint64_t fence;
    {
        std::lock_guard<std::mutex> q(g_q_mutex);
        fence = g_fence_issued;
    }
    g_dl_leases.push_back({ea, bytes, fence});
}

static void check_dl_race(uint32_t ea, uint32_t bytes) {
    if (bytes > 0x1000000u || ea < 0x02000000u) return;
    uint32_t clash = 0;
    {
        std::lock_guard<std::mutex> lk(g_dl_leases_mutex);
        for (PendingDl& dl : g_dl_leases)
            if (ea < dl.start + dl.bytes && dl.start < ea + bytes) clash++;
    }
    if (!clash) return;
    static uint64_t last = 0;
    const uint64_t now = timebase::now();
    if (now - last <= timebase::kTicksPerSec) return;
    last = now;
    LOG("[gx2] display list %08X of %X bytes reused while %u of %u lists still queued",
        ea, bytes, clash, [] {
            std::lock_guard<std::mutex> lk(g_dl_leases_mutex);
            return (unsigned)g_dl_leases.size();
        }());
}

// A thrown command skips the rest of its batch. A fence in that tail is the
// guest's wait, so complete it or the guest and this thread wait on each other.
static void finish_aborted_fences(const uint32* words, uint32 count) {
    const uint64_t done = max_fence_payload(words, count);
    if (!done) return;
    std::lock_guard<std::mutex> lk(g_q_mutex);
    if (done > g_fence_done) g_fence_done = done;
    g_q_done_cv.notify_all();
}

static void render_thread_main() {
    host::set_thread_name("GX2 render");
    host::boost_thread_priority();
    perf_hint::add_current_thread();
    for (;;) {
        {
            std::unique_lock<std::mutex> lk(g_q_mutex);
            g_q_waiting = true;
            if (g_q_pending.empty()) {
                const uint64_t idle = rprof::enabled() ? rprof::now_ns() : 0;
                const int64_t period = render::g_backend && render::g_backend->repeat_present && !uncapped()
                    ? interp::pacing::repeat_period_ns(interp::course_play_active(), interp::output_fps())
                    : 0;
                const int64_t last = render::last_host_present_ns();
                bool repeated = false;
                if (period > 0 && last > 0) {
                    int64_t due = last + period;
                    const int64_t hold = render::repeat_hold_ns();
                    if (hold > due) due = hold;
                    const auto deadline = std::chrono::steady_clock::time_point(std::chrono::nanoseconds(due));
                    if (!g_q_cv.wait_until(lk, deadline, [] { return !g_q_pending.empty(); }) && g_q_pending.empty()) {
                        g_q_waiting = false;
                        lk.unlock();
                        render::g_backend->repeat_present();
                        repeated = true;
                        lk.lock();
                        g_q_waiting = true;
                    }
                } else {
                    g_q_cv.wait(lk, [] { return !g_q_pending.empty(); });
                }
                if (idle) rprof::add_idle(rprof::now_ns() - idle);
                if (repeated && g_q_pending.empty()) {
                    g_q_waiting = false;
                    continue;
                }
            }
            g_q_waiting = false;
            g_q_work.swap(g_q_pending);
            g_q_space_cv.notify_all();
        }
        {
            std::lock_guard<std::recursive_mutex> lk(g_exec_mutex);
            render::with_autorelease_pool([] {
                try {
                    execute(g_q_work.data(), (uint32)g_q_work.size());
                } catch (const std::exception& e) {
                    static uint64_t last = 0;
                    const uint64_t now = timebase::now();
                    if (now - last > timebase::kTicksPerSec) {
                        last = now;
                        LOG("[gx2] render thread exception: %s (frame work aborted)", e.what());
                    }
                    try { render::wait_idle(); } catch (...) {}
                    finish_aborted_fences(g_q_work.data(), (uint32)g_q_work.size());
                } catch (...) {
                    try { render::wait_idle(); } catch (...) {}
                    finish_aborted_fences(g_q_work.data(), (uint32)g_q_work.size());
                    LOG("[gx2] render thread exception (frame work aborted)");
                }
            });
        }
        g_q_work.clear();
        if (g_fence_done) dl_release_done(__atomic_load_n(&g_fence_done, __ATOMIC_RELAXED));
    }
}

static void enqueue(Op op, const uint32* payload, uint32 n) {
    static std::once_flag once;
    std::call_once(once, [] { std::thread(render_thread_main).detach(); });
    {
        std::unique_lock<std::mutex> space(g_q_mutex);
        g_q_space_cv.wait(space, [] { return g_q_pending.size() <= kQResumeWords; });
    }
    std::lock_guard<std::mutex> lk(g_q_mutex);
    g_q_pending.push_back(op | (n << 8));
    if (n <= 16) {
        for (uint32 i = 0; i < n; ++i) g_q_pending.push_back(payload[i]);
    } else {
        g_q_pending.insert(g_q_pending.end(), payload, payload + n);
    }
    if (g_q_waiting) g_q_cv.notify_one();
}

enum SyncSite { kSyncShutdown, kSyncFlip, kSyncDrawDone, kSyncVsyncUncapped, kSyncVsyncFlip, kSyncSaveState, kSyncCopySurface, kSyncInterp, kSyncSites };
static void sync_stat(int site, std::chrono::steady_clock::duration waited) {
    static const bool on = env::SYNC_STATS() != nullptr;
    if (!on) return;
    static std::mutex mu;
    static uint64_t count[kSyncSites], ns[kSyncSites];
    static auto t0 = std::chrono::steady_clock::now();
    std::lock_guard<std::mutex> lk(mu);
    count[site]++;
    ns[site] += std::chrono::duration_cast<std::chrono::nanoseconds>(waited).count();
    const auto now = std::chrono::steady_clock::now();
    if (now - t0 < std::chrono::seconds(5)) return;
    const double secs = std::chrono::duration<double>(now - t0).count();
    static const char* names[kSyncSites] = {"shutdown", "flip", "DrawDone", "vsync-uncapped", "vsync-flip", "savestate", "CopySurface", "interp"};
    char buf[400];
    int k = snprintf(buf, sizeof buf, "[gx2] render_sync per second:");
    for (int i = 0; i < kSyncSites; i++)
        if (count[i]) k += snprintf(buf + k, sizeof buf - k, " %s %.1f x %.2f ms", names[i], count[i] / secs, ns[i] / 1e6 / count[i]);
    LOG("%s", buf);
    memset(count, 0, sizeof count); memset(ns, 0, sizeof ns);
    t0 = now;
}
static void render_sync(int site = kSyncShutdown) {
    if (!g_render_thread) return;
    const auto started = std::chrono::steady_clock::now();
    struct Done {
        int site;
        std::chrono::steady_clock::time_point t;
        ~Done() {
            const auto waited = std::chrono::steady_clock::now() - t;
            sync_stat(site, waited);
            if (rprof::enabled())
                rprof::add_sync(site == kSyncDrawDone ? rprof::kSyncDrawDone : site == kSyncCopySurface ? rprof::kSyncCopySurface
                                : site == kSyncFlip || site == kSyncVsyncFlip ? rprof::kSyncFlip : rprof::kSyncOther,
                                (uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(waited).count());
        }
    } done{site, started};
    uint64_t id;
    {
        std::lock_guard<std::mutex> lk(g_q_mutex);
        id = ++g_fence_issued;
    }
    uint32 w = (uint32)id;
    enqueue(OP_FENCE, &w, 1);
    std::unique_lock<std::mutex> lk(g_q_mutex);
    while (g_fence_done < id) {
        if (threads::reboot_killing()) {
            lk.unlock();
            threads::abort_for_reboot();
        }
        g_q_done_cv.wait_for(lk, std::chrono::milliseconds(2),
                             [&] { return g_fence_done >= id || threads::reboot_killing(); });
    }
}

void sync_submitted() {
    BlockingScope block;
    render_sync(kSyncInterp);
}

uint32_t recording_pos() { return t_rec.start ? t_rec.pos : 0; }

void emit(Op op, const uint32* payload, uint32 n) {
    if (t_rec.start) {
        uint32 bytes = 4 * (n + 1);
        if (t_rec.pos + bytes > t_rec.end) {
            LOG("[gx2] display list overflow at %08X", t_rec.start);
            return;
        }
        uint32* w = (uint32*)mem::ptr(t_rec.pos);
        w[0] = op | (n << 8);
        memcpy(w + 1, payload, n * 4);
        t_rec.pos += bytes;
        return;
    }
    if (g_render_thread) {
        enqueue(op, payload, n);
        return;
    }
    std::lock_guard<std::recursive_mutex> lk(g_exec_mutex);
    host::with_autorelease_pool([&] { execute_one(op, payload, n); });
}

static void emit_host(Op op, std::initializer_list<uint32> payload) {
    if (g_render_thread) {
        enqueue(op, payload.begin(), (uint32)payload.size());
        return;
    }
    std::lock_guard<std::recursive_mutex> lk(g_exec_mutex);
    host::with_autorelease_pool([&] { execute_one(op, payload.begin(), (uint32)payload.size()); });
}

#ifdef NSMBU_HAS_VULKAN
void checkpoint_vulkan_caches() {

    render_sync();
    std::lock_guard<std::recursive_mutex> lk(g_exec_mutex);
    host::with_autorelease_pool([] {
        gfxvk::wait_idle();
        gfxvk::save_renderer_caches();
    });
}
#endif

void set_regs(uint32 first, const uint32* values, uint32 count) {
    if (!count) return;
    static thread_local std::vector<uint32> buf;
    buf.resize(count + 1);
    buf[0] = first;
    if (count <= 16) {
        for (uint32 i = 0; i < count; ++i) buf[i + 1] = values[i];
    } else {
        memcpy(&buf[1], values, count * 4);
    }
    emit(OP_SET_REGS, buf.data(), count + 1);
}
void set_reg(uint32 reg, uint32 value) { emit(OP_SET_REGS, {reg, value}); }

void execute(const uint32* words, uint32 count) {
    uint32 i = 0;
    while (i < count) {
        uint32 hdr = words[i];
        Op op = (Op)(hdr & 0xFF);
        uint32 n = hdr >> 8;
        if (op >= OP_COUNT || i + 1 + n > count) {
            static uint64_t last = 0;
            const uint64_t now = timebase::now();
            if (now - last > timebase::kTicksPerSec) {
                last = now;
                const uint8_t* w = (const uint8_t*)words;
                const bool guest = (uintptr_t)w >= (uintptr_t)PPC_MEM_BASE
                    && (uintptr_t)w < (uintptr_t)(PPC_MEM_BASE + 0x100000000ull);
                LOG("[gx2] corrupt display list command %08X at %s %08X op %u words %u (+%u)",
                    hdr, guest ? "guest" : "host", guest ? mem::guest(w) + i : 0, (unsigned)op, n, i);
            }
            return;
        }
        if (render::deferred_present_due() && render::g_backend && render::g_backend->repeat_present)
            render::g_backend->repeat_present();
        execute_one(op, &words[i + 1], n);
        i += 1 + n;
    }
}

static void set_context(uint32 ctx) {
    if (!ctx) {
        g_shadow = nullptr;
        return;
    }
    auto it = g_contexts.find(ctx);
    if (it == g_contexts.end()) {
        g_shadow = nullptr;
        return;
    }
    g_shadow = it->second.data();

    ++g_uniform_pack_gen;
    g_register_blocks.touch(uint32(REGADDR::VGT_PRIMITIVE_TYPE), 1);
    if (g_register_blocks.restore(g_regs, g_shadow, [](uint32 reg, uint32 old, uint32 value) {
        if (shader_irrelevant(reg)) return false;
#ifdef NSMBU_HAS_VULKAN
        static const bool keyDirty = [] {
            const char* e = env::VK_SHADER_KEY_DIRTY();
            return render::vulkan() && e && !strcmp(e, "1");
        }();
        const KeyBits& bits = key_bits(reg);
        if (keyDirty && bits.known) return ((old ^ value) & bits.mask) != 0;
#endif
        return true;
    })) ++g_shader_state_gen;
    rprof::g_reg_dirty |= 2;
}

constexpr uint32 kColorBufferWords = 0x9C / 4, kDepthBufferWords = 0xAC / 4, kSurfaceWords = 0x74 / 4;

static uint32 unpack_struct(const uint32* words, uint32 count, int slot) {
    static uint32 scratch = 0;
    if (!scratch) scratch = mem::host_alloc(2 * 0x100, 0x40);
    uint32 addr = scratch + slot * 0x100;
    memcpy(mem::ptr(addr), words, count * 4);
    return addr;
}

static bool lazy_draw_done() {
    static const bool on = [] {
        const char* e = env::VK_LAZY_DRAW_DONE();
        return render::vulkan() && (!e || atoi(e) != 0);
    }();
    return on;
}

static void execute_op(Op op, const uint32* p, uint32 n);

static void execute_one(Op op, const uint32* p, uint32 n);

#include "draw_runs.h"
bool draw_runs::hold_allowed() { return true; }

static void execute_one(Op op, const uint32* p, uint32 n) {
    if (draw_runs::any_on() && draw_runs::before_op(op, p, n)) return;
    rprof::Op kind;
    switch (op) {
    case OP_CALL: execute_op(op, p, n); return;
    case OP_SET_REGS: case OP_SET_PROJ_REGS: kind = rprof::kOpRegs; break;
    case OP_DRAW: case OP_DRAW_INDEXED: kind = rprof::kOpDraw; rprof::classify_draw(); break;
    case OP_CLEAR_COLOR: case OP_CLEAR_DEPTH: case OP_CLEAR_BUFFERS: kind = rprof::kOpClear; break;
    case OP_COPY_SURFACE: kind = rprof::kOpCopy; break;
    case OP_COPY_TO_SCAN: kind = rprof::kOpScan; break;
    case OP_INVALIDATE: kind = rprof::kOpInvalidate; break;
    case OP_PEEK_Z: kind = rprof::kOpCopy; break;
    case OP_FLUSH: kind = rprof::kOpFlush; break;
    case OP_DRAW_DONE: kind = rprof::kOpDrawDone; break;
    case OP_SWAP: kind = rprof::kOpSwap; break;
    default: kind = rprof::kOpOther; break;
    }
    const uint64_t started = rprof::op_begin(kind);
    execute_op(op, p, n);
    rprof::op_end(kind, started);
    if (op == OP_SWAP) rprof::frame_end(n >= 2 && p[1]);
}

static void execute_op(Op op, const uint32* p, uint32 n) {
    switch (op) {
    case OP_NOP: break;
    case OP_SET_REGS: apply_regs(p[0], p + 1, n - 1); break;
    case OP_DRAW: render::draw(g_regs, p[0], p[1], 0, 0, p[2], p[3]); break;
    case OP_DRAW_INDEXED: render::draw(g_regs, p[0], p[1], p[2], p[3], p[4], p[5]); break;
    case OP_CLEAR_COLOR: {
        const uint32* q = p + kColorBufferWords;
        float rgba[4] = {bitsf(q[0]), bitsf(q[1]), bitsf(q[2]), bitsf(q[3])};
        render::clear_color(g_regs, unpack_struct(p, kColorBufferWords, 0), rgba);
        break;
    }
    case OP_CLEAR_DEPTH: {
        const uint32* q = p + kDepthBufferWords;
        render::clear_depth_stencil(g_regs, unpack_struct(p, kDepthBufferWords, 0), bitsf(q[0]), q[1], q[2]);
        break;
    }
    case OP_CLEAR_BUFFERS: {
        uint32 cb = unpack_struct(p, kColorBufferWords, 0), db = unpack_struct(p + kColorBufferWords, kDepthBufferWords, 1);
        const uint32* q = p + kColorBufferWords + kDepthBufferWords;
        float rgba[4] = {bitsf(q[0]), bitsf(q[1]), bitsf(q[2]), bitsf(q[3])};
        render::clear_color(g_regs, cb, rgba);
        render::clear_depth_stencil(g_regs, db, bitsf(q[4]), q[5], q[6]);
        break;
    }
    case OP_COPY_SURFACE: {

        static const int delay = env::GX2_DELAY_COPY.integer_or(0);
        if (delay) std::this_thread::sleep_for(std::chrono::milliseconds(delay));
        uint32 src = unpack_struct(p, kSurfaceWords, 0);
        const uint32* q = p + kSurfaceWords;
        uint32 dst = unpack_struct(q + 2, kSurfaceWords, 1);
        const uint32* r = q + 2 + kSurfaceWords;
        render::copy_surface(src, q[0], q[1], dst, r[0], r[1]);
        break;
    }
    case OP_COPY_TO_SCAN: render::copy_to_scan(unpack_struct(p, kColorBufferWords, 0), p[kColorBufferWords]); break;
    case OP_CALL: {
        const uint32 list = p[0];
        if (list < 0x02000000u || p[1] < 4u || (p[1] & 3u) || p[1] > 0x400000u) {
            static uint64_t last = 0;
            const uint64_t now = timebase::now();
            if (now - last > timebase::kTicksPerSec) {
                last = now;
                LOG("[gx2] ignored display list %08X of %u bytes", list, p[1]);
            }
            break;
        }
        execute((const uint32*)mem::ptr(list), p[1] / 4);
        break;
    }
    case OP_SET_CONTEXT: set_context(p[0]); break;
    case OP_INVALIDATE: render::invalidate(p[0], p[1], p[2]); break;
    case OP_EXPAND_COLOR: case OP_EXPAND_DEPTH: break;
    case OP_PEEK_Z: render::peek_z(p, n); break;
    case OP_FLUSH: render::guest_flush(); break;
    case OP_DRAW_DONE:

        if (lazy_draw_done() && !(n && p[0])) render::guest_flush();
        else render::wait_idle();

        render::write_back();
        break;
    case OP_SWAP:
        if (n) render::set_frame_aspect(gx2::bitsf(p[0]));
        if (n >= 3 && p[2]) render::request_capture();
        frame_dump::current_mark() = frame_dump::take_mark();
        render::swap();
        break;
    case OP_SET_PROJ_REGS: {
        uint32 v[16];
        memcpy(v, p + 1, sizeof v);
        float kx, ky;
        if (n == 17 && render::target_aspect_factors(g_regs[mmCB_COLOR0_TILE] & 0xFFFF, g_regs[mmCB_COLOR0_FRAG], kx, ky))
            for (int i = 0; i < 4; i++) {
                v[i] = fbits(bitsf(v[i]) / kx);
                v[4 + i] = fbits(bitsf(v[4 + i]) / ky);
            }
        apply_regs(p[0], v, std::min<uint32>(n - 1, 16));
        break;
    }
    case OP_LAYOUT_CONTENT:
        aspect::set_content_clip(n && p[0]);
        aspect::set_edge_hud(n > 1 && p[1]);
        break;
    case OP_COVER_DRAW:
        aspect::set_cover_draw(n && p[0]);
        break;
    case OP_LAYOUT_ROOT: {
        float kx, ky;
        aspect::layout_root_target(p[0], render::target_aspect_factors(g_regs[mmCB_COLOR0_TILE] & 0xFFFF, g_regs[mmCB_COLOR0_FRAG], kx, ky));
#ifdef NSMBU_HAS_VULKAN
        if (render::vulkan()) gfxvk::on_layout_root(g_regs, n ? p[0] : 0);
#endif
        break;
    }
    case OP_SETUP_CONTEXT:
        g_contexts[p[0]].assign(kNumRegs, 0);
        g_shadow = g_contexts[p[0]].data();
        break;
    case OP_FENCE: {
        std::lock_guard<std::mutex> lk(g_q_mutex);
        g_fence_done = std::max<uint64_t>(g_fence_done, p[0]);
        g_q_done_cv.notify_all();
        break;
    }
    default: break;
    }
}

static void set_default_state() {

    LATTE_SQ_CONFIG sq;
    sq.set_DX9_CONSTS(true).set_ALU_INST_PREFER_VECTOR(true).set_PS_PRIO(3).set_VS_PRIO(2).set_GS_PRIO(1).set_ES_PRIO(0);
    set_reg(REGADDR::SQ_CONFIG, sq.getRawValue());
    set_reg(REGADDR::VGT_GS_MODE, 0);
    LATTE_PA_CL_VTE_CNTL vte{};
    vte.set_VPORT_X_OFFSET_ENA(true).set_VPORT_X_SCALE_ENA(true).set_VPORT_Y_OFFSET_ENA(true).set_VPORT_Y_SCALE_ENA(true);
    vte.set_VPORT_Z_OFFSET_ENA(true).set_VPORT_Z_SCALE_ENA(true).set_VTX_W0_FMT(true);
    set_reg(REGADDR::PA_CL_VTE_CNTL, vte.getRawValue());
    set_reg(REGADDR::DB_DEPTH_CONTROL, (1 << 1) | (1 << 2) | (1 << 4));
    LATTE_SX_ALPHA_TEST_CONTROL at;
    at.set_ALPHA_FUNC(LATTE_SX_ALPHA_TEST_CONTROL::E_ALPHA_FUNC::LESS).set_ALPHA_TEST_ENABLE(false);
    set_reg(REGADDR::SX_ALPHA_TEST_CONTROL, at.getRawValue());
    set_reg(REGADDR::SX_ALPHA_REF, 0);
    LATTE_PA_SU_SC_MODE_CNTL pm{};
    pm.set_FRONT_FACE(LATTE_PA_SU_SC_MODE_CNTL::E_FRONTFACE::CCW);
    pm.set_FRONT_POLY_MODE(LATTE_PA_SU_SC_MODE_CNTL::E_PTYPE::TRIANGLES).set_BACK_POLY_MODE(LATTE_PA_SU_SC_MODE_CNTL::E_PTYPE::TRIANGLES);
    set_reg(REGADDR::PA_SU_SC_MODE_CNTL, pm.getRawValue());
    set_reg(REGADDR::VGT_MULTI_PRIM_IB_RESET_INDX, 0xFFFFFFFF);
    set_reg(REGADDR::CB_TARGET_MASK, 0xFFFFFFFF);
    for (int i = 0; i < 4; i++) set_reg(REGADDR::CB_BLEND_RED + i, 0);
    set_reg(REGADDR::PA_SU_POINT_SIZE, LATTE_PA_SU_POINT_SIZE().set_WIDTH(8).set_HEIGHT(8).getRawValue());
    LATTE_CB_COLOR_CONTROL cc;
    cc.set_SPECIAL_OP(LATTE_CB_COLOR_CONTROL::E_SPECIALOP::NORMAL).set_ROP(LATTE_CB_COLOR_CONTROL::E_LOGICOP::COPY);
    set_reg(REGADDR::CB_COLOR_CONTROL, cc.getRawValue());
    LATTE_PA_CL_CLIP_CNTL clip{};
    clip.set_DX_LINEAR_ATTR_CLIP_ENA(true);
    set_reg(REGADDR::PA_CL_CLIP_CNTL, clip.getRawValue());
    set_reg(mmDB_DEPTH_CLEAR, fbits(1.0f));
}

}

using namespace gx2;

static uint64_t g_swap_count = 0, g_flip_count = 0;
namespace gx2 { uint64_t flips_presented() { return __atomic_load_n(&g_flip_count, __ATOMIC_RELAXED); } }
static uint32 g_swap_interval = 1;
namespace interp { uint32_t effective_swap_interval(uint32_t game); uint64_t logic_steps(); int vsync_granule(); }
static std::mutex g_flip_mutex;
namespace gx2 {
uint64_t swap_count() { std::lock_guard<std::mutex> lk(g_flip_mutex); return g_swap_count; }
int gpu_frames_queued() {
    if (!render::g_backend || !render::g_backend->frames_completed) return 0;
    const uint64_t done = render::frames_completed();
    uint64_t swaps;
    {
        std::lock_guard<std::mutex> lk(g_flip_mutex);
        swaps = g_swap_count;
    }
    if (swaps <= done) return 0;
    const uint64_t n = swaps - done;
    return n > 1000 ? 1000 : (int)n;
}
}
static const auto g_vsync_epoch = std::chrono::steady_clock::now();
static constexpr int64_t kDefaultVsyncNs = 16683333;
static std::atomic<int64_t> g_vsync_period_ns{kDefaultVsyncNs};
static constexpr uint64_t kTicksPerVsync = 4;
static constexpr vsync_pacing::Clock kVsyncClock{kDefaultVsyncNs, kTicksPerVsync};

void gx2::set_display_vsync_ns(int64_t ns) {
    if (ns <= 0) return;
    const int64_t reported = ns;
    if (ns < 16000000 || ns > 17000000) ns = interp::pacing::present_period_ns(60);
    const int64_t old = g_vsync_period_ns.exchange(ns, std::memory_order_relaxed);
    if (old != ns) LOG("[gx2] vsync period %lld ns (display reported %lld ns)", (long long)ns, (long long)reported);
}
static int64_t vsync_period_ns() { return g_vsync_period_ns.load(std::memory_order_relaxed); }

static uint64_t g_uncapped_guest_mark = 0;
static uint64_t g_uncapped_paced_swaps = 0;
static bool g_uncapped_pace_ready = false;
static uint64_t g_last_flip_time = 0;

static void reset_uncapped_guest_pace() {
    g_uncapped_pace_ready = false;
    g_uncapped_guest_mark = 0;
    g_uncapped_paced_swaps = 0;
}

static uint64_t vsync_period_ticks() {
    return (uint64_t)((unsigned __int128)vsync_period_ns() * timebase::kTicksPerSec / 1000000000ull);
}

static void advance_uncapped_guest_time() {
    if (!g_uncapped_pace_ready) {
        g_uncapped_pace_ready = true;
        g_uncapped_paced_swaps = g_swap_count ? g_swap_count - 1 : 0;
        g_uncapped_guest_mark = timebase::guest_now();
    }
    const uint64_t period = vsync_period_ticks();
    if (!period) return;
    while (g_uncapped_paced_swaps < g_swap_count) {
        const uint64_t guest = timebase::guest_now();
        const uint64_t next = g_uncapped_guest_mark + period;
        if (guest < next) timebase::set_guest_now(next);
        g_uncapped_guest_mark = timebase::guest_now();
        g_uncapped_paced_swaps++;
    }
    const uint64_t guest = timebase::guest_now();
    if (period < guest) g_last_flip_time = timebase::to_host(guest - period);
}

struct PendingFlip { uint64_t vsync, swap; };
static std::deque<PendingFlip> g_pending_flips;
static uint64_t g_last_flip_vsync = 0;
static int64_t g_count_offset = 0;

static uint64_t vsync_index() {
    return uint64_t((std::chrono::steady_clock::now() - g_vsync_epoch).count()) * kTicksPerVsync / uint64_t(vsync_period_ns());
}
static uint64_t vsync_granule() {
    const int quarters = std::clamp(interp::vsync_granule(), 1, int(kTicksPerVsync));
    return uint64_t(quarters);
}
static std::chrono::steady_clock::time_point g_capped_vsync_last_wake;
static bool g_capped_vsync_last_wake_valid = false;
static uint64_t g_paced_vsync = 0;
static bool g_paced_vsync_valid = false;
static bool g_presented_since_wake = false;
static std::chrono::nanoseconds capped_vsync_wait_period(uint64_t granule) {
    if (interp::unlocked() && interp::blend_enabled()) return std::chrono::nanoseconds(0);
    if (interp::holds_shed()) return std::chrono::nanoseconds(interp::pacing::kLogicStepNs);
    if (interp::mode() == 1) {
        const int fps = interp::output_fps();
        if (fps > 0) return std::chrono::nanoseconds(interp::pacing::present_period_ns(fps));
    }
    return std::chrono::nanoseconds(uint64_t(vsync_period_ns()) * granule / kTicksPerVsync);
}
static bool capped_vsync_same_frame(uint64_t granule, std::chrono::steady_clock::time_point now) {
    (void)granule;
    const int64_t since = g_capped_vsync_last_wake_valid
        ? std::chrono::duration_cast<std::chrono::nanoseconds>(now - g_capped_vsync_last_wake).count()
        : 0;
    return interp::pacing::collapse_duplicate_vsync(g_presented_since_wake, g_capped_vsync_last_wake_valid, since);
}
static void capped_vsync_note_wake(uint64_t granule) {
    g_presented_since_wake = false;
    if (!g_paced_vsync_valid) {
        g_paced_vsync = vsync_index() / granule * granule;
        g_paced_vsync_valid = true;
    }
    g_paced_vsync += granule;
}
static std::chrono::steady_clock::time_point g_last_paced_swap{};
static bool g_last_paced_swap_valid = false;
static int64_t g_paced_swap_period = 0;
static interp::pacing::EvenSchedule g_even_present;
static void capped_vsync_reset_pace() {
    g_capped_vsync_last_wake_valid = false;
    g_paced_vsync_valid = false;
    g_presented_since_wake = false;
    g_last_paced_swap_valid = false;
    g_paced_swap_period = 0;
    g_even_present.reset();
}
static uint64_t flip_clock() { return g_paced_vsync_valid ? g_paced_vsync : vsync_index(); }
static void capped_vsync_ready_flip_last_wake(uint64_t granule) {
    const auto now = std::chrono::steady_clock::now();
    if (capped_vsync_same_frame(granule, now)) return;
    g_capped_vsync_last_wake = now;
    g_capped_vsync_last_wake_valid = true;
    capped_vsync_note_wake(granule);
}
// Late flip is the default. Either flag set to 0 restores the sleep until the next tick.
static bool restore_old_vsync_wait() {
    static const bool old = [] {
        const char* wait = env::VK_READY_FLIP_WAIT();
        const char* park = env::VK_READY_FLIP_PARK();
        return (wait && !strcmp(wait, "0")) || (park && !strcmp(park, "0"));
    }();
    return old;
}

static void capped_vsync_wait_for_wake(uint64_t granule, bool preciseSleep, void (*before_resume)()) {
    if (interp::pacing::yield_blocked_draw_lock(interp::course_setup_active(), threads::draw_lock_wait_ns()))
        threads::park_sleep_until(std::chrono::steady_clock::now() + std::chrono::milliseconds(8), false, nullptr);
    const auto now = std::chrono::steady_clock::now();
    if (capped_vsync_same_frame(granule, now)) {
        const int64_t since = g_capped_vsync_last_wake_valid
            ? std::chrono::duration_cast<std::chrono::nanoseconds>(now - g_capped_vsync_last_wake).count()
            : 0;
        if (since > 2'000'000)
            threads::park_sleep_until(now + std::chrono::microseconds(200), false, nullptr);
        return;
    }
    const auto period = capped_vsync_wait_period(granule);
    if (!g_capped_vsync_last_wake_valid) {
        g_capped_vsync_last_wake = now;
        g_capped_vsync_last_wake_valid = true;
        capped_vsync_note_wake(granule);
        return;
    }
    const auto target = g_capped_vsync_last_wake + period;
    if (now >= target) {
        bool hold_phase = false;
        if (!restore_old_vsync_wait() && period.count() > 0) {
            std::lock_guard<std::mutex> lk(g_flip_mutex);
            hold_phase = !g_pending_flips.empty();
        }
        if (hold_phase) {
            // The missed tick stays the due time. flip_executed then keeps the grid or moves it.
            g_capped_vsync_last_wake = target;
            g_capped_vsync_last_wake_valid = true;
            capped_vsync_note_wake(granule);
            return;
        }
        if (period.count() > 0) {
            const int64_t last = std::chrono::duration_cast<std::chrono::nanoseconds>(g_capped_vsync_last_wake.time_since_epoch()).count();
            const int64_t now_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(now.time_since_epoch()).count();
            const int64_t absorbed = interp::pacing::absorb_late_wake(last, now_ns, period.count());
            g_capped_vsync_last_wake = std::chrono::steady_clock::time_point(std::chrono::nanoseconds(absorbed));
        } else {
            g_capped_vsync_last_wake = now;
        }
        capped_vsync_note_wake(granule);
        return;
    }
    threads::park_sleep_until(target, preciseSleep, before_resume);
    g_capped_vsync_last_wake = target;
    capped_vsync_note_wake(granule);
}

static bool g_pacing_present = false;

static bool drain_before_swap() {
    std::vector<uint32> chunk;
    {
        std::lock_guard<std::mutex> lk(g_q_mutex);
        size_t i = 0;
        while (i < g_q_pending.size()) {
            const uint32 hdr = g_q_pending[i];
            const Op op = (Op)(hdr & 0xFF);
            const uint32 n = hdr >> 8;
            if (op >= OP_COUNT || i + 1 + n > g_q_pending.size() || op == OP_SWAP) break;
            i += 1 + n;
        }
        if (!i) return false;
        chunk.assign(g_q_pending.begin(), g_q_pending.begin() + (std::ptrdiff_t)i);
        g_q_pending.erase(g_q_pending.begin(), g_q_pending.begin() + (std::ptrdiff_t)i);
        g_q_space_cv.notify_all();
    }
    execute(chunk.data(), (uint32)chunk.size());
    return true;
}

static bool even_present_pacing() {
#ifdef __ANDROID__
    constexpr bool android = true;
#else
    constexpr bool android = false;
#endif
    return interp::pacing::even_pacing_enabled(android, env::INTERP_EVEN_PACING());
}

void gx2::pace_host_present() {
    if (uncapped() || g_pacing_present) return;
    const auto period = capped_vsync_wait_period(vsync_granule());
    if (period.count() <= 0) return;
    // The hold runs on the render thread. The game keeps queuing while this waits.
    const bool even = even_present_pacing();
    if (!even && period.count() > 10'000'000) return;
    if (g_paced_swap_period != period.count()) {
        g_paced_swap_period = period.count();
        g_last_paced_swap_valid = false;
        g_even_present.reset();
    }
    const auto now = std::chrono::steady_clock::now();
    const int64_t now_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(now.time_since_epoch()).count();
    int64_t sleep_ns = 0;
    int64_t stamp_ns = now_ns;
    int64_t even_due = 0;
    if (even) {
        even_due = g_even_present.plan(now_ns, period.count());
        sleep_ns = even_due > now_ns ? even_due - now_ns : 0;
        stamp_ns = even_due;
    } else {
        const int64_t last_ns = g_last_paced_swap_valid
            ? std::chrono::duration_cast<std::chrono::nanoseconds>(g_last_paced_swap.time_since_epoch()).count()
            : 0;
        const interp::pacing::PresentGap gap = interp::pacing::pace_present(now_ns, last_ns, g_last_paced_swap_valid, period.count());
        sleep_ns = gap.sleep_ns;
        stamp_ns = gap.swap_ns;
    }
    const auto target = now + std::chrono::nanoseconds(sleep_ns);
    g_pacing_present = true;
    while (std::chrono::steady_clock::now() < target) {
        if (drain_before_swap()) continue;
        std::unique_lock<std::mutex> lk(g_q_mutex);
        if (!g_q_pending.empty()) continue;
        g_q_waiting = true;
        g_q_cv.wait_until(lk, target, [] { return !g_q_pending.empty(); });
        g_q_waiting = false;
    }
    while (drain_before_swap()) {}
    g_pacing_present = false;
    if (even) {
        const int64_t at = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
        g_even_present.presented(even_due, at);
        stamp_ns = g_even_present.last;
    }
    g_last_paced_swap = std::chrono::steady_clock::time_point(std::chrono::nanoseconds(stamp_ns));
    g_last_paced_swap_valid = true;
}

static void align_swap_after_wake() {
    if (gx2::uncapped() || !g_capped_vsync_last_wake_valid) return;
    static std::chrono::steady_clock::time_point seen_wake{};
    static bool used = false;
    if (seen_wake != g_capped_vsync_last_wake) {
        seen_wake = g_capped_vsync_last_wake;
        used = false;
    }
    if (used) return;
    const auto now = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(now - g_capped_vsync_last_wake);
    const auto period = capped_vsync_wait_period(vsync_granule());
    static int64_t offset_ns = 2'500'000;
    const interp::pacing::SwapAlign plan = interp::pacing::align_swap(elapsed.count(), period.count(), offset_ns);
    offset_ns = plan.offset_ns;
    if (plan.sleep_ns <= 0) return;
    used = true;
    threads::park_sleep_until(g_capped_vsync_last_wake + elapsed + std::chrono::nanoseconds(plan.sleep_ns), true, nullptr);
}

static uint64_t flip_due(const PendingFlip& f) {
    const uint64_t g = vsync_granule();
    return std::max((f.vsync / g + 1) * g, g_last_flip_vsync + interp::effective_swap_interval(g_swap_interval) * g);
}

static std::atomic<int> g_uncapped{-1};
bool gx2::uncapped() {
    int v = g_uncapped.load(std::memory_order_relaxed);
    if (v < 0) {
        const char* any = env::UNCAPPED();
        const char* vk = env::VK_UNCAPPED();
        v = (any && !strcmp(any, "1")) || (vk && !strcmp(vk, "1") && render::vulkan()) ? 1 : 0;
        int expected = -1;
        g_uncapped.compare_exchange_strong(expected, v);
        v = g_uncapped.load(std::memory_order_relaxed);
    }
    return v == 1;
}

void gx2::set_uncapped(bool on) {
    if (uncapped() == on) return;
    g_uncapped = on ? 1 : 0;
    if (!on) {
        reset_uncapped_guest_pace();
        capped_vsync_reset_pace();
    }
    LOG("[gx2] fast forward %s", on ? "on (the game runs as fast as it can)" : "off");
}
static bool uncapped_benchmark() { return gx2::uncapped(); }

static int64_t vsync_clock_ns(std::chrono::steady_clock::time_point t) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(t - g_vsync_epoch).count();
}

static int64_t grid_shift() {
    return kVsyncClock.time(g_paced_vsync, 0) - vsync_clock_ns(g_capped_vsync_last_wake);
}

static void update_flips() {
    const bool late_flip = !restore_old_vsync_wait() && !uncapped_benchmark() && g_capped_vsync_last_wake_valid && g_paced_vsync_valid;
    uint64_t now = uncapped_benchmark() ? vsync_index() : flip_clock();
    while (!g_pending_flips.empty()) {
        const uint64_t due = flip_due(g_pending_flips.front());
        if ((!uncapped_benchmark() && due > now) || render::frames_completed() < g_pending_flips.front().swap) break;
        uint64_t at = now / vsync_granule() * vsync_granule();
        if (late_flip) {
            int64_t shift = grid_shift();
            const int64_t t = vsync_clock_ns(std::chrono::steady_clock::now());
            at = vsync_pacing::flip_executed(kVsyncClock, shift, due, t, vsync_granule());
            if (at != due) {
                g_paced_vsync = at;
                g_paced_vsync_valid = true;
                g_capped_vsync_last_wake = g_vsync_epoch + std::chrono::nanoseconds(kVsyncClock.time(at, shift));
                g_capped_vsync_last_wake_valid = true;
            }
            now = std::max(now, at);
        }
        g_pending_flips.pop_front();
        g_last_flip_vsync = at;
        if (!uncapped_benchmark()) g_last_flip_time = timebase::now();
        g_flip_count++;
    }
}
#ifdef NSMBU_HAS_VULKAN
static void ready_flip_before_resume() {
    bool needsSync;
    {
        std::lock_guard<std::mutex> lk(g_flip_mutex);
        if(g_pending_flips.empty()) return;
        const auto& front = g_pending_flips.front();
        const uint64_t at = flip_due(front);
        if(at > flip_clock()) return;
        needsSync = render::frames_completed() < front.swap;
    }
    if(needsSync) render_sync(kSyncFlip);
    std::lock_guard<std::mutex> lk(g_flip_mutex);
    update_flips();
}
#endif

static bool late_flip_pending() {
    if (g_pending_flips.empty()) return false;
    const auto& front = g_pending_flips.front();
    return flip_due(front) <= flip_clock() && render::frames_completed() < front.swap;
}

static std::chrono::steady_clock::time_point late_flip_deadline(uint64_t granule) {
    const auto now = std::chrono::steady_clock::now();
    const auto step = capped_vsync_wait_period(granule);
    const auto advance = step.count() > 0 ? step : std::chrono::nanoseconds(kDefaultVsyncNs);
    if (!g_capped_vsync_last_wake_valid) return now + advance;
    const auto next = g_capped_vsync_last_wake + advance;
    if (next > now) return next;
    return now + std::chrono::nanoseconds(kDefaultVsyncNs);
}

// A flip whose tick has passed waits for the frame here, then flips. It does not sleep out the next tick.
static bool wait_for_late_flip(std::chrono::steady_clock::time_point deadline) {
    uint64_t flips;
    {
        std::lock_guard<std::mutex> lk(g_flip_mutex);
        flips = g_flip_count;
        update_flips();
        if (g_flip_count != flips) return true;
        if (!late_flip_pending()) return false;
    }
    constexpr auto kStep = std::chrono::microseconds(250);
    for (auto now = std::chrono::steady_clock::now(); now < deadline; now = std::chrono::steady_clock::now()) {
        threads::park_sleep_until(std::min(deadline, now + kStep));
        std::lock_guard<std::mutex> lk(g_flip_mutex);
        update_flips();
        if (g_flip_count != flips) return true;
        if (!late_flip_pending()) return false;
    }
    return false;
}

HLE(gx2, GX2Init) {
    set_default_state();
    LOG("[gx2] initialized (native GX2 -> %s)", render::api_name(render::active()));
    if(uncapped_benchmark())
        LOG("[gx2 benchmark] uncapped guest flips; GPU completion ordering retained; each swap advances guest time by one vsync; audio stays on the wall clock");
}

HLE(gx2, GX2SetupContextStateEx) {
    uint32 ctx = arg(c, 0);
    emit_host(OP_SETUP_CONTEXT, {ctx});
    set_default_state();

    uint32 dl = ctx + 0x9800;
    uint32* w = (uint32*)mem::ptr(dl);
    w[0] = OP_SET_CONTEXT | (1u << 8);
    w[1] = ctx;
}
HLE(gx2, GX2SetContextState) { emit(OP_SET_CONTEXT, {arg(c, 0)}); }
HLE(gx2, GX2GetContextStateDisplayList) {
    if (arg(c, 1)) st32(arg(c, 1), arg(c, 0) + 0x9800);
    if (arg(c, 2)) st32(arg(c, 2), 8);
}

HLE(gx2, GX2BeginDisplayListEx) {
    check_dl_race(arg(c, 0), arg(c, 1));
    t_rec.start = t_rec.pos = arg(c, 0);
    t_rec.end = arg(c, 0) + arg(c, 1);
}
HLE(gx2, GX2EndDisplayList) {
    uint32 size = t_rec.pos - t_rec.start;
    t_rec = Recording{};
    ret(c, size);
}
HLE(gx2, GX2GetCurrentDisplayList) {
    if (arg(c, 0)) st32(arg(c, 0), t_rec.start);
    if (arg(c, 1)) st32(arg(c, 1), t_rec.start ? t_rec.end - t_rec.start : 0);
    ret(c, t_rec.start != 0);
}
HLE(gx2, GX2CallDisplayList) {
    dl_lease(arg(c, 0), arg(c, 1));
    emit(OP_CALL, {arg(c, 0), arg(c, 1)});
}
HLE(gx2, GX2DirectCallDisplayList) { emit(OP_CALL, {arg(c, 0), arg(c, 1)}); }

HLE(gx2, GX2DrawEx) { emit(OP_DRAW, {arg(c, 0), arg(c, 1), arg(c, 2), arg(c, 3)}); }
HLE(gx2, GX2DrawIndexedEx) { emit(OP_DRAW_INDEXED, {arg(c, 0), arg(c, 1), arg(c, 2), arg(c, 3), arg(c, 4), arg(c, 5)}); }

static float farg(Cpu* c, int i) { return (float)c->f[1 + i].ps0; }

static void put_struct(std::vector<uint32>& p, uint32 addr, uint32 words) {
    size_t at = p.size();
    p.resize(at + words);
    if (addr) memcpy(&p[at], mem::ptr(addr), words * 4);
}
HLE(gx2, GX2ClearColor) {
    std::vector<uint32> p;
    put_struct(p, arg(c, 0), kColorBufferWords);
    for (int i = 0; i < 4; i++) p.push_back(fbits(farg(c, i)));
    emit(OP_CLEAR_COLOR, p.data(), (uint32)p.size());
}
HLE(gx2, GX2ClearDepthStencilEx) {
    std::vector<uint32> p;
    put_struct(p, arg(c, 0), kDepthBufferWords);
    p.insert(p.end(), {fbits(farg(c, 0)), arg(c, 1) & 0xFF, arg(c, 2)});
    emit(OP_CLEAR_DEPTH, p.data(), (uint32)p.size());
}
HLE(gx2, GX2ClearBuffersEx) {
    std::vector<uint32> p;
    put_struct(p, arg(c, 0), kColorBufferWords);
    put_struct(p, arg(c, 1), kDepthBufferWords);
    p.insert(p.end(), {fbits(farg(c, 0)), fbits(farg(c, 1)), fbits(farg(c, 2)), fbits(farg(c, 3)), fbits(farg(c, 4)),
                       arg(c, 2) & 0xFF, arg(c, 3)});
    emit(OP_CLEAR_BUFFERS, p.data(), (uint32)p.size());
}
HLE(gx2, GX2SetClearDepthStencil) {
    auto* db = (GX2::GX2DepthBuffer*)mem::ptr(arg(c, 0));
    db->clearDepth = farg(c, 0);
    db->clearStencil = arg(c, 1) & 0xFF;
}
HLE(gx2, GX2CopySurface) {

    static const bool dbg = env::COPYDBG() != nullptr;
    if (dbg)
        LOG("[copydbg] issue t=%.3f thread %08X lr %08X src %08X img %08X dst %08X img %08X size %X", timebase::now() / (double)timebase::kTicksPerSec,
            threads::current_thread(), c->lr, arg(c, 0), ld32(arg(c, 0) + 0x24), arg(c, 3), ld32(arg(c, 3) + 0x24), ld32(arg(c, 3) + 0x20));
    std::vector<uint32> p;
    put_struct(p, arg(c, 0), kSurfaceWords);
    p.insert(p.end(), {arg(c, 1), arg(c, 2)});
    put_struct(p, arg(c, 3), kSurfaceWords);
    p.insert(p.end(), {arg(c, 4), arg(c, 5)});
    emit(OP_COPY_SURFACE, p.data(), (uint32)p.size());

    if (!t_rec.start) {
        BlockingScope b;
        render_sync(kSyncCopySurface);
    }
}
HLE(gx2, GX2CopyColorBufferToScanBuffer) {
    std::vector<uint32> p;
    put_struct(p, arg(c, 0), kColorBufferWords);
    p.push_back(arg(c, 1));
    emit(OP_COPY_TO_SCAN, p.data(), (uint32)p.size());
}
HLE(gx2, GX2ExpandAAColorBuffer) { emit(OP_EXPAND_COLOR, {arg(c, 0)}); }
HLE(gx2, GX2ExpandDepthBuffer) { emit(OP_EXPAND_DEPTH, {arg(c, 0)}); }
HLE(gx2, GX2Invalidate) { emit(OP_INVALIDATE, {arg(c, 0), arg(c, 1), arg(c, 2)}); }

HLE(gx2, GX2Flush) { emit_host(OP_FLUSH, {}); }
HLE(gx2, GX2DrawDone) {
    BlockingScope b;
    emit_host(OP_DRAW_DONE, {});
    render_sync(kSyncDrawDone);
    ret(c, 1);
}
HLE(gx2, GX2SwapScanBuffers) {
    g_presented_since_wake = true;

    static int trace = env::TRACE_SWAP.integer_or(0);
    if (trace > 0) {
        trace--;
        char buf[256];
        int n = snprintf(buf, sizeof buf, "[gx2] swap from lr=%08X", c->lr);
        uint32_t sp = c->r[1];
        for (int i = 0; i < 8 && sp; i++) {
            uint32_t prev = ld32(sp);
            if (!prev || prev <= sp) break;
            n += snprintf(buf + n, sizeof buf - n, " <- %08X", ld32(prev + 4));
            sp = prev;
        }
        LOG("%s", buf);
    }
    float a = aspect::on_swap();
    uint32 ab;
    memcpy(&ab, &a, 4);

    static uint64_t lastSteps = ~0ull;
    const uint64_t steps = interp::logic_steps();
    const bool hold = steps == lastSteps;
    lastSteps = steps;
    frame_dump::push_mark(hold, interp::pass_t());
    if (frame_dump::title_is_lit() && frame_dump::title_burst().left < 0) {
        static bool prev_hold = false;
        static bool prev_valid = false;
        static int alternations = 0;
        if (interp::holds_shed()) {
            alternations = 0;
            prev_valid = false;
        } else {
            if (prev_valid && hold != prev_hold) alternations++;
            else alternations = 0;
            prev_hold = hold;
            prev_valid = true;
            if (alternations >= 80 && hold) frame_dump::title_arm();
        }
    }
    if (!hold) {
        mods::scene::set_cpu(c);
        mods::packages::frame(steps);
        mods::scene::service_level_open();
        mods::hot_reloading::service_hard_reload();
        mods::hot_reloading::service_reload();
        mods::scene::native_intro_skip_tick(steps);
        scripting_ctl::guest_service();
        debug_dump::service();
        collision_wireframe::capture(c);
    } else {
        scripting_ctl::guest_observe();
        debug_dump::service();
    }

    static const char* captureCounter = env::TEST_CAPTURE_LOAD_COUNTER();
    static const char* captureStep = env::TEST_CAPTURE_LOAD_STEP();
    bool capture = false;
    if ((captureCounter || captureStep) && ss::last_load_frame()) {
        static uint64_t capturedLoad = 0;
        const auto loaded = ss::last_load_frame();
        const uint32_t counter = ld32(GD(0x101FF560));
        const uint64_t offset = captureStep ? steps - ss::last_load_step()
                                            : uint32_t(counter - ss::last_load_counter());
        const uint64_t target = strtoull(captureStep ? captureStep : captureCounter, nullptr, 10);
        if (capturedLoad != loaded && !hold && offset == target) {
            capturedLoad = loaded;
            capture = true;
            LOG("[test] capture at loaded %s +%llu (game counter %08X), full pass",
                captureStep ? "logic step" : "game counter",(unsigned long long)offset,counter);
        }
    }
    align_swap_after_wake();
    if (capture) emit_host(OP_SWAP, {ab, hold ? 1u : 0u, 1u});
    else emit_host(OP_SWAP, {ab, hold ? 1u : 0u});
    {
        std::lock_guard<std::mutex> lk(g_flip_mutex);
        update_flips();
        g_swap_count++;
        g_pending_flips.push_back({uncapped_benchmark() ? vsync_index() : flip_clock(), g_swap_count});
    }

    // One clock read per swap. The pace line is about every 5 seconds.
    // A spike writes at most one line each second, unless Performance logs are on.
    static const double env_slow_ms = env::LOG_SLOW_SWAP.real_or(0);
    static auto pace_window = std::chrono::steady_clock::now();
    static auto pace_prev = pace_window;
    static auto pace_slow_log = pace_window;
    static bool pace_have = false, pace_slow_logged = false;
    static uint32_t pace_swaps = 0, pace_slow = 0, pace_held = 0;
    static double pace_worst = 0, pace_ema = 16.7;
    static uint64_t pace_logic = 0;
    const auto pace_now = std::chrono::steady_clock::now();
    if (!pace_have) {
        pace_have = true;
        pace_prev = pace_now;
        pace_window = pace_now;
        pace_logic = interp::logic_steps();
    } else {
        const double ms = std::chrono::duration<double, std::milli>(pace_now - pace_prev).count();
        pace_prev = pace_now;
        pace_swaps++;
        if (ms > pace_worst) pace_worst = ms;
        const bool detail = env_slow_ms > 0 || log_detail::on(log_detail::kPerformance);
        double limit;
        if (detail) {
            limit = env_slow_ms > 0 ? env_slow_ms : 20.0;
        } else {
            limit = pace_ema * 2.0;
            if (limit < 40.0) limit = 40.0;
            double sample = ms;
            if (sample > pace_ema * 3.0) sample = pace_ema * 3.0;
            if (sample > 100.0) sample = 100.0;
            pace_ema = pace_ema * 0.95 + sample * 0.05;
        }
        if (ms > limit) {
            pace_slow++;
            if (detail) {
                LOG("[gx2] slow swap %llu: %.1f ms", (unsigned long long)g_swap_count, ms);
            } else if (!pace_slow_logged || pace_now - pace_slow_log >= std::chrono::seconds(1)) {
                pace_held++;
                if (pace_held > 1)
                    LOG("[gx2] slow swap %llu: %.1f ms (%u more since the last note)",
                        (unsigned long long)g_swap_count, ms, pace_held - 1);
                else
                    LOG("[gx2] slow swap %llu: %.1f ms", (unsigned long long)g_swap_count, ms);
                pace_held = 0;
                pace_slow_log = pace_now;
                pace_slow_logged = true;
            } else {
                pace_held++;
            }
        }
        if (pace_now - pace_window >= std::chrono::seconds(5)) {
            const double secs = std::chrono::duration<double>(pace_now - pace_window).count();
            const uint64_t logic = interp::logic_steps();
            LOG("[gx2] frame %llu, %.1f swaps/s, %.1f logic/s, interval %u, worst %.1f ms, slow %u",
                (unsigned long long)g_swap_count, pace_swaps / secs, (logic - pace_logic) / secs, g_swap_interval,
                pace_worst, pace_slow);
            if (env::SCHED_STATS()) threads::report_sched();
            pace_window = pace_now;
            pace_swaps = 0;
            pace_slow = 0;
            pace_worst = 0;
            pace_logic = logic;
        }
    }
    ss::service(c);
}
HLE(gx2, GX2GetSwapStatus) {
    std::lock_guard<std::mutex> lk(g_flip_mutex);
    update_flips();
    if (arg(c, 0)) st32(arg(c, 0), (uint32)(g_swap_count + g_count_offset));
    if (arg(c, 1)) st32(arg(c, 1), (uint32)(g_flip_count + g_count_offset));
    if (arg(c, 2)) st64(arg(c, 2), timebase::to_guest(g_last_flip_time));
    if (arg(c, 3)) st64(arg(c, 3), timebase::guest_now());
}
HLE(gx2, GX2SetSwapInterval) { g_swap_interval = std::max<uint32>(arg(c, 0), 1); }
HLE(gx2, GX2WaitForVsync) {
    if (!hostui::run_in_background()) {
        while (!hostui::app_focused()) {
            if (threads::reboot_killing()) threads::abort_for_reboot();
            threads::park_sleep_until(std::chrono::steady_clock::now() + std::chrono::milliseconds(50));
        }
    }
    if(uncapped_benchmark()) {
        BlockingScope b;

        render_sync(kSyncVsyncUncapped);
        std::lock_guard<std::mutex> lk(g_flip_mutex);
        update_flips();
        advance_uncapped_guest_time();
        return;
    }
    static const bool preciseSleep = [] {
#ifdef NSMBU_HAS_VULKAN

        if (!render::vulkan()) return false;
        const char* value = env::VSYNC_PRECISE();
#if defined(__ANDROID__)
        return value && atoi(value) != 0;
#else
        return !value || atoi(value) != 0;
#endif
#else
        return false;
#endif
    }();
    const uint64_t granule = vsync_granule();
#ifdef NSMBU_HAS_VULKAN
    static const bool readyFlipPark = [] {
        const char* value = env::VK_READY_FLIP_PARK();
        return render::vulkan() && value && !strcmp(value, "1");
    }();
    void (*const before_resume)() = readyFlipPark ? ready_flip_before_resume : nullptr;
#else
    void (*const before_resume)() = nullptr;
#endif
    auto note = [&] {
        std::lock_guard<std::mutex> lk(g_flip_mutex);
        update_flips();
        static uint64_t calls = 0;
        if (log_detail::on(log_detail::kStalls) && ++calls % 60 == 0)
            LOG("[gx2] vsync %llu: swaps %llu flips %llu pending %zu", (unsigned long long)vsync_index(),
                (unsigned long long)g_swap_count, (unsigned long long)g_flip_count, g_pending_flips.size());
    };
    if (!restore_old_vsync_wait()) {
        if (wait_for_late_flip(late_flip_deadline(granule))) {
            note();
            return;
        }
        capped_vsync_wait_for_wake(granule, preciseSleep, before_resume);
        const auto deadline = g_capped_vsync_last_wake + std::chrono::nanoseconds(kDefaultVsyncNs);
        if (std::chrono::steady_clock::now() < deadline) wait_for_late_flip(deadline);
        note();
        return;
    }
#ifdef NSMBU_HAS_VULKAN
    static const bool readyFlipWait = [] {
        const char* value = env::VK_READY_FLIP_WAIT();
        return render::vulkan() && value && !strcmp(value, "1");
    }();
    if(readyFlipWait) {
        bool eligible = false, needsSync = false;
        {
            std::lock_guard<std::mutex> lk(g_flip_mutex);
            if(!g_pending_flips.empty()) {
                const auto& front = g_pending_flips.front();
                const uint64_t at = flip_due(front);
                eligible = at <= flip_clock();
                if(eligible) needsSync = render::frames_completed() < front.swap;
            }
        }
        if(eligible) {
            if(needsSync) {
                BlockingScope b;
                render_sync(kSyncVsyncFlip);
            }
            std::lock_guard<std::mutex> lk(g_flip_mutex);
            update_flips();
            capped_vsync_ready_flip_last_wake(vsync_granule());
            return;
        }
    }
#endif
    capped_vsync_wait_for_wake(granule, preciseSleep, before_resume);
    note();
}

HLE(gx2, GX2SetTVBuffer) {
    LOG("[gx2] TV buffer format %X", arg(c, 3));
    render::set_tv_format(arg(c, 3), true);
}
HLE(gx2, GX2SetDRCBuffer) { render::set_tv_format(arg(c, 3), false); }
HLE(gx2, GX2SetTVScale) {}
HLE(gx2, GX2SetDRCScale) {}
HLE(gx2, GX2SetTVEnable) {}
HLE(gx2, GX2SetDRCEnable) {}
HLE(gx2, GX2CalcTVSize) {

    uint32 mode = arg(c, 0), buffers = std::max<uint32>(arg(c, 2), 1);
    uint32 w = mode >= 5 ? 1920 : mode <= 2 ? 854 : 1280, h = mode >= 5 ? 1080 : mode <= 2 ? 480 : 720;
    st32(arg(c, 3), w * h * 4 * buffers);
    st32(arg(c, 4), 0);
}
HLE(gx2, GX2CalcDRCSize) {
    st32(arg(c, 3), 854 * 480 * 4 * std::max<uint32>(arg(c, 2), 1));
    st32(arg(c, 4), 0);
}

HLE(gx2, GX2TempGetGPUVersion) { ret(c, 2); }
HLE(gx2, GX2GetLastFrame) {}
HLE(gx2, GX2CalcGeometryShaderInputRingBufferSize) { ret(c, arg(c, 0) * 4 * 0x1000); }
HLE(gx2, GX2CalcGeometryShaderOutputRingBufferSize) { ret(c, arg(c, 0) * 4 * 0x1000); }
HLE(gx2, GX2CalcFetchShaderSizeEx) {
    uint32 n = arg(c, 0);
    uint32 cf = ((((n + 15) / 16) + 1) * 8 + 0xF) & ~0xFu;
    ret(c, std::max<uint32>(cf + n * 16, 16 + n * 16));
}
HLE(gx2, GX2GPUTimeToCPUTime) { ret64(c, arg64(c, 3)); }
HLE(gx2, GX2SampleTopGPUCycle) { if (arg(c, 0)) st64(arg(c, 0), timebase::guest_now()); }
HLE(gx2, GX2SampleBottomGPUCycle) { if (arg(c, 0)) st64(arg(c, 0), timebase::guest_now()); }

void gx2_ss_drain() {
    emit_host(OP_DRAW_DONE, {1});
    render_sync(kSyncSaveState);
    for (int i = 0; i < 300; i++) {
        {
            std::lock_guard<std::mutex> lk(g_flip_mutex);
            update_flips();
            if (g_pending_flips.empty()) return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    LOG("[savestate] flips still pending after 300 ms");
}

void gx2_reset_for_reboot() {
    std::lock_guard<std::recursive_mutex> lk(g_exec_mutex);
    memset(g_regs, 0, sizeof g_regs);
    g_register_blocks = {};
    g_contexts.clear();
    g_shadow = nullptr;
    g_shader_state_gen++;
    g_uniform_pack_gen++;
    {
        std::lock_guard<std::mutex> fl(g_flip_mutex);
        g_pending_flips.clear();
        g_count_offset = -(int64_t)g_swap_count;
        g_flip_count = g_swap_count;
        g_last_flip_vsync = 0;
        g_last_flip_time = timebase::now();
    }
    reset_uncapped_guest_pace();
    capped_vsync_reset_pace();
    render::ss_reset();
}

void gx2_ss_save(ss::Writer& w) {
    std::lock_guard<std::recursive_mutex> lk(g_exec_mutex);
    w.u32(kNumRegs);
    w.bytes(g_regs, sizeof g_regs);
    uint32 active = 0;
    std::vector<uint32> keys;
    for (auto& [k, v] : g_contexts) {
        keys.push_back(k);
        if (g_shadow == v.data()) active = k;
    }
    std::sort(keys.begin(), keys.end());
    w.u32((uint32)keys.size());
    for (uint32 k : keys) {
        w.u32(k);
        w.u32((uint32)g_contexts[k].size());
        w.bytes(g_contexts[k].data(), g_contexts[k].size() * 4);
    }
    w.u32(active);
    w.u32(g_swap_interval);
    std::lock_guard<std::mutex> fl(g_flip_mutex);
    w.u64(g_swap_count + g_count_offset);
}

bool gx2_ss_check(ss::Reader r, std::string& why) {
    if (r.u32() != kNumRegs) { why = "GX2 register file size differs"; return false; }
    return r.ok;
}

void gx2_ss_load(ss::Reader& r) {
    std::lock_guard<std::recursive_mutex> lk(g_exec_mutex);
    r.u32();
    r.bytes(g_regs, sizeof g_regs);
    g_uniform_pack_gen++;
    g_register_blocks = {};
    g_register_blocks.include(g_regs);
    g_contexts.clear();
    uint32 n = r.u32();
    for (uint32 i = 0; i < n && r.ok; i++) {
        uint32 k = r.u32(), words = r.u32();
        auto& v = g_contexts[k];
        v.resize(words);
        r.bytes(v.data(), (size_t)words * 4);
        if (words == kNumRegs) g_register_blocks.include(v.data());
    }
    uint32 active = r.u32();
    auto it = g_contexts.find(active);
    g_shadow = active && it != g_contexts.end() ? it->second.data() : nullptr;
    g_shader_state_gen++;
    g_swap_interval = std::max<uint32>(r.u32(), 1);
    uint64_t guest_swaps = r.u64();
    {
        std::lock_guard<std::mutex> fl(g_flip_mutex);
        g_count_offset = (int64_t)guest_swaps - (int64_t)g_swap_count;
    }
    reset_uncapped_guest_pace();
    capped_vsync_reset_pace();
    render::ss_reset();
}
