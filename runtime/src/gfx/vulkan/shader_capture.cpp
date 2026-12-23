#include "shader_capture.h"

#include "shader_recipe.h"
#include "shaders.h"
#include "backend.h"
#include "gfx/shader_warm.h"

#include "Cafe/HW/Latte/Core/FetchShader.h"
#include "Cafe/HW/Latte/Core/LatteConst.h"
#include "Cafe/HW/Latte/ISA/LatteReg.h"
#include "Cafe/HW/Latte/ISA/RegDefines.h"
#include "core/env.h"
#include "core/runtime.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace gfxvk {
namespace {
using recipe::Attr;
using recipe::Pipe;
using recipe::Shader;
constexpr uint32_t kNoLink = recipe::kNoLink;

std::atomic<bool> replaying{false};
std::mutex mu;
std::string record_path;
bool record_ready = false;
bool saved = false;
std::vector<std::pair<uint32_t, std::vector<uint8_t>>> records;
std::unordered_map<std::string, uint32_t> shader_index;
std::unordered_map<const vk::Shader*, uint32_t> shader_ptr;
size_t record_bytes = 0;
size_t dropped = 0;
std::chrono::steady_clock::time_point flushed{};

bool pointer_reg(uint32_t reg) {
    return reg == mmSQ_PGM_START_VS || reg == mmSQ_PGM_START_PS || reg == mmSQ_PGM_START_FS;
}

bool recording() {
    if (record_ready) return !record_path.empty();
    record_ready = true;
    const char* path = env::SHADER_RECORD();
    if (!path || !*path || !std::strcmp(path, "0")) return false;
    record_path = path;
    std::atexit(save_shader_capture);
    return true;
}

void collect_regs(const uint32_t* regs, std::vector<std::pair<uint32_t, uint32_t>>& out) {
    out.clear();
    if (!regs) return;
    for (uint32_t i = 0; i < 0x10000 && out.size() < size_t(recipe::kMaxRegs); ++i)
        if (regs[i] && !pointer_reg(i)) out.emplace_back(i, regs[i]);
}

void collect_attrs(const LatteFetchShader* fetch, std::vector<Attr>& out) {
    out.clear();
    if (!fetch) return;
    int group = 0;
    auto take = [&](const std::vector<LatteParsedFetchShaderBufferGroup>& groups) {
        for (const auto& g : groups) {
            for (int i = 0; i < g.attribCount && g.attrib; ++i) {
                if (out.size() >= size_t(recipe::kMaxAttrs)) return;
                const auto& src = g.attrib[i];
                Attr attr{};
                attr.v[0] = g.attributeBufferIndex;
                attr.v[1] = src.semanticId;
                attr.v[2] = int32_t(src.format);
                attr.v[3] = int32_t(src.fetchType);
                attr.v[4] = src.nfa;
                attr.v[5] = src.isSigned;
                attr.v[6] = int32_t(src.endianSwap);
                attr.v[7] = src.ds[0];
                attr.v[8] = src.ds[1];
                attr.v[9] = src.ds[2];
                attr.v[10] = src.ds[3];
                attr.v[11] = int32_t(src.offset);
                attr.v[12] = src.aluDivisor;
                attr.v[13] = group;
                out.push_back(attr);
            }
            ++group;
        }
    };
    take(fetch->bufferGroups);
    take(fetch->bufferGroupsInvalid);
}

bool read_program(const uint32_t* regs, bool vertex, std::vector<uint8_t>& code) {
    code.clear();
    if (!regs) return false;
    const uint32_t start = vertex ? mmSQ_PGM_START_VS : mmSQ_PGM_START_PS;
    const uint32_t address = regs[start] << 8;
    const uint32_t size = regs[start + 1] << 3;
    if (!address || !size || size > recipe::kMaxCode || (size & 7) || uint64_t(address) + size > 0x100000000ull)
        return false;
    const uint8_t* bytes = mem::ptr(address);
    code.assign(bytes, bytes + size);
    return true;
}

bool fill_shader(recipe::Shader& rec, const uint32_t* regs, bool vertex, const LatteFetchShader* fetch, uint32_t linked) {
    rec = {};
    rec.vertex = vertex ? 1u : 0u;
    rec.linked = linked;
    if (!read_program(regs, vertex, rec.code)) return false;
    if (vertex) collect_attrs(fetch, rec.attrs);
    collect_regs(regs, rec.regs);
    return true;
}

void write_capture() {
    if (record_path.empty() || saved) return;
    std::string tmp = record_path + ".tmp";
    try {
        auto parent = std::filesystem::path(record_path).parent_path();
        if (!parent.empty()) std::filesystem::create_directories(parent);
        FILE* file = std::fopen(tmp.c_str(), "wb");
        if (!file) throw std::runtime_error("cannot open the shader recording");
        for (const auto& [type, raw] : records) {
            std::vector<uint8_t> packed;
            if (!recipe::append_record(packed, type, raw) ||
                std::fwrite(packed.data(), 1, packed.size(), file) != packed.size()) {
                std::fclose(file);
                throw std::runtime_error("cannot write the shader recording");
            }
        }
        if (std::fclose(file)) throw std::runtime_error("cannot close the shader recording");
        std::error_code ec;
        std::filesystem::rename(tmp, record_path, ec);
        if (ec) {
            std::filesystem::remove(record_path, ec);
            std::filesystem::rename(tmp, record_path, ec);
        }
        if (ec) throw std::runtime_error(ec.message());
        saved = true;
        LOG("[shader] recorded %zu states, %zu dropped -> %s", records.size(), dropped, record_path.c_str());
    } catch (const std::exception& error) {
        std::error_code ec;
        std::filesystem::remove(tmp, ec);
        LOG("[shader] recording failed: %s", error.what());
    }
}

void maybe_flush() {
    auto now = std::chrono::steady_clock::now();
    if (flushed != std::chrono::steady_clock::time_point{} && now - flushed < std::chrono::seconds(2)) return;
    flushed = now;
    saved = false;
    write_capture();
    saved = false;
}

uint32_t remember_shader(const vk::Shader* self, recipe::Shader rec) {
    std::vector<uint8_t> raw;
    if (!recipe::encode_shader(rec, raw)) {
        ++dropped;
        return kNoLink;
    }
    std::string key(raw.begin(), raw.end());
    auto found = shader_index.find(key);
    if (found != shader_index.end()) {
        if (self && !shader_ptr.count(self)) shader_ptr.emplace(self, found->second);
        return found->second;
    }
    if (raw.size() > 128u * 1024u * 1024u - record_bytes) {
        ++dropped;
        return kNoLink;
    }
    uint32_t index = 0;
    for (const auto& item : records) index += item.first == recipe::kShader;
    record_bytes += raw.size();
    records.emplace_back(recipe::kShader, std::move(raw));
    shader_index.emplace(std::move(key), index);
    if (self) shader_ptr.emplace(self, index);
    maybe_flush();
    return index;
}

LatteFetchShader* fetch_from_attrs(const std::vector<Attr>& attrs) {
    if (attrs.empty()) return nullptr;
    auto* fetch = new LatteFetchShader;
    auto* store = new std::vector<LatteParsedFetchShaderAttribute>(attrs.size());
    static std::vector<std::vector<LatteParsedFetchShaderAttribute>*> keep;
    keep.push_back(store);
    std::vector<int> order;
    std::unordered_map<int, std::vector<int>> groups;
    for (int i = 0; i < int(attrs.size()); ++i) {
        int group = attrs[i].v[13];
        if (!groups.count(group)) order.push_back(group);
        groups[group].push_back(i);
    }
    int cursor = 0;
    for (int group : order) {
        LatteParsedFetchShaderBufferGroup buffer{};
        const auto& ids = groups[group];
        buffer.attributeBufferIndex = uint8_t(attrs[ids[0]].v[0]);
        buffer.attribCount = sint8(ids.size());
        buffer.attrib = store->data() + cursor;
        buffer.minOffset = 0xffffffffu;
        for (int id : ids) {
            const Attr& src = attrs[id];
            auto& dst = (*store)[cursor++];
            dst = {};
            dst.attributeBufferIndex = uint8_t(src.v[0]);
            dst.semanticId = uint8_t(src.v[1]);
            dst.format = Latte::E_HWFMT(uint32_t(src.v[2]));
            dst.fetchType = LatteConst::VertexFetchType2(uint8_t(src.v[3]));
            dst.nfa = uint8_t(src.v[4]);
            dst.isSigned = uint8_t(src.v[5]);
            dst.endianSwap = LatteConst::VertexFetchEndianMode(src.v[6]);
            dst.ds[0] = uint8_t(src.v[7]);
            dst.ds[1] = uint8_t(src.v[8]);
            dst.ds[2] = uint8_t(src.v[9]);
            dst.ds[3] = uint8_t(src.v[10]);
            dst.offset = uint32_t(src.v[11]);
            dst.aluDivisor = src.v[12];
            buffer.minOffset = std::min(buffer.minOffset, dst.offset);
            if (dst.fetchType == LatteConst::VertexFetchType2::VERTEX_DATA) buffer.hasVtxIndexAccess = true;
            else buffer.hasInstanceIndexAccess = true;
        }
        fetch->bufferGroups.push_back(buffer);
        if (buffer.attributeBufferIndex < 16) fetch->attributeBufferMask |= 1u << buffer.attributeBufferIndex;
    }
    fetch->CalculateFetchShaderVkHash();
    return fetch;
}

uint32_t copy_program(std::unordered_map<std::string, uint32_t>& pool, const std::vector<uint8_t>& code) {
    std::string key(code.begin(), code.end());
    auto found = pool.find(key);
    if (found != pool.end()) return found->second;
    uint32_t address = mem::host_alloc(uint32_t(code.size()), 256);
    if (!address) return 0;
    std::memcpy(mem::ptr(address), code.data(), code.size());
    pool.emplace(std::move(key), address);
    return address;
}

void log_warm(uint64_t done, uint64_t total) {
    LOG("[warm] progress %llu %llu %llu of %llu shaders",
        (unsigned long long)done, (unsigned long long)total,
        (unsigned long long)done, (unsigned long long)total);
}
}

void note_translated_shader(const vk::Shader* self, const uint32_t* regs, bool vertex,
                            const LatteFetchShader* fetch, const vk::Shader* linked) {
    if (replaying.load(std::memory_order_relaxed) || !recording()) return;
    recipe::Shader rec;
    uint32_t link = kNoLink;
    {
        std::lock_guard lock(mu);
        if (!vertex && linked) {
            auto it = shader_ptr.find(linked);
            if (it != shader_ptr.end()) link = it->second;
        }
    }
    if (!fill_shader(rec, regs, vertex, fetch, link)) return;
    std::lock_guard lock(mu);
    remember_shader(self, std::move(rec));
}

void note_new_pipeline(const uint32_t* regs, const vk::Shader* vs, const vk::Shader* ps,
                       const LatteFetchShader* fetch, uint32_t topology,
                       Surface* const* colors, const Surface* depth) {
    (void)fetch;
    if (replaying.load(std::memory_order_relaxed) || !recording() || !vs || !ps) return;
    Pipe pipe;
    {
        std::lock_guard lock(mu);
        auto vs_it = shader_ptr.find(vs);
        auto ps_it = shader_ptr.find(ps);
        if (vs_it == shader_ptr.end() || ps_it == shader_ptr.end()) {
            ++dropped;
            return;
        }
        pipe.vs = vs_it->second;
        pipe.ps = ps_it->second;
        pipe.topology = topology;
        for (int i = 0; i < 8; ++i) {
            if (!colors || !colors[i]) continue;
            pipe.color_fmt[i] = uint32_t(colors[i]->fmt.pixel);
            pipe.color_kind[i] = uint32_t(colors[i]->fmt.kind);
        }
        if (depth) {
            pipe.depth_fmt = uint32_t(depth->fmt.pixel);
            pipe.depth_flags = 1u | (depth->fmt.stencil ? 2u : 0u);
        }
        collect_regs(regs, pipe.regs);
        std::vector<uint8_t> raw;
        if (!recipe::encode_pipe(pipe, raw)) {
            ++dropped;
            return;
        }
        if (raw.size() > 128u * 1024u * 1024u - record_bytes) {
            ++dropped;
            return;
        }
        record_bytes += raw.size();
        records.emplace_back(recipe::kPipe, std::move(raw));
        maybe_flush();
    }
}

void save_shader_capture() {
    std::lock_guard lock(mu);
    if (!recording() || records.empty()) return;
    saved = false;
    write_capture();
}

void replay_shader_headstart() {
    if (!render::shader_warm_active()) return;
    const char* path = env::HEADSTART();
    if (!path || !*path || !std::strcmp(path, "0")) return;
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec)) return;
    auto started = std::chrono::steady_clock::now();
    replaying.store(true, std::memory_order_relaxed);
    size_t shaders_ok = 0, pipes_ok = 0, failed = 0, missing = 0;
    try {
        FILE* file = std::fopen(path, "rb");
        if (!file) throw std::runtime_error("cannot open the shader head start");
        std::vector<uint8_t> bytes;
        std::fseek(file, 0, SEEK_END);
        long length = std::ftell(file);
        std::fseek(file, 0, SEEK_SET);
        if (length < 0 || length > 128 * 1024 * 1024) {
            std::fclose(file);
            throw std::runtime_error("shader head start is too large");
        }
        bytes.resize(size_t(length));
        if (length && std::fread(bytes.data(), 1, bytes.size(), file) != bytes.size()) {
            std::fclose(file);
            throw std::runtime_error("cannot read the shader head start");
        }
        std::fclose(file);
        std::vector<recipe::Stored> stored;
        if (!recipe::read_records(bytes.data(), bytes.size(), stored))
            throw std::runtime_error("shader head start is damaged");
        std::vector<recipe::Shader> shader_recs;
        std::vector<Pipe> pipes;
        for (const auto& item : stored) {
            if (item.type == recipe::kShader) {
                recipe::Shader rec;
                if (!recipe::decode_shader(item.raw.data(), item.raw.size(), rec)) throw std::runtime_error("bad shader record");
                shader_recs.push_back(std::move(rec));
            } else if (item.type == recipe::kPipe) {
                Pipe rec;
                if (!recipe::decode_pipe(item.raw.data(), item.raw.size(), rec)) throw std::runtime_error("bad pipeline record");
                pipes.push_back(std::move(rec));
            }
        }
        const uint64_t total = shader_recs.size() + pipes.size();
        std::unordered_map<std::string, uint32_t> pool;
        std::vector<vk::Shader*> shaders(shader_recs.size());
        std::vector<LatteFetchShader*> fetches(shader_recs.size());
        std::vector<std::vector<uint32_t>> reg_words(shader_recs.size());
        auto place = [&](const recipe::Shader& rec, std::vector<uint32_t>& words) {
            words.assign(0x10000, 0);
            for (auto [reg, value] : rec.regs)
                if (reg < words.size()) words[reg] = value;
            if (rec.code.empty() || (rec.code.size() & 7)) return false;
            uint32_t address = copy_program(pool, rec.code);
            if (!address) return false;
            const uint32_t start = rec.vertex ? mmSQ_PGM_START_VS : mmSQ_PGM_START_PS;
            words[start] = address >> 8;
            words[start + 1] = uint32_t(rec.code.size() >> 3);
            return true;
        };
        for (size_t i = 0; i < shader_recs.size(); ++i) {
            const recipe::Shader& rec = shader_recs[i];
            bool ok = false;
            try {
                if (place(rec, reg_words[i])) {
                    fetches[i] = rec.vertex ? fetch_from_attrs(rec.attrs) : nullptr;
                    const vk::Shader* linked = nullptr;
                    if (!rec.vertex && rec.linked != kNoLink && rec.linked < shaders.size())
                        linked = shaders[rec.linked];
                    if (!rec.vertex || fetches[i]) {
                        vk::Shader* shader = vk::translate(reg_words[i].data(), rec.vertex != 0, fetches[i], 0,
                                                           ~uint64_t{0}, ~uint64_t{0}, linked);
                        if (shader && shader->ready()) {
                            shaders[i] = shader;
                            ok = true;
                            ++shaders_ok;
                        }
                    }
                } else if (rec.code.empty()) {
                    ++missing;
                }
            } catch (const std::exception& error) {
                LOG("[shader] head start shader %zu failed: %s", i, error.what());
            }
            if (!ok && !rec.code.empty()) ++failed;
            uint64_t seen = 0, done = 0;
            bool compiling = false;
            vk::warm_shader_counts(seen, done, compiling);
            log_warm(done, std::max(total, seen));
        }
        Surface color_store[8];
        Surface depth_store;
        for (size_t i = 0; i < pipes.size(); ++i) {
            const Pipe& pipe = pipes[i];
            bool ok = false;
            try {
                if (pipe.vs < shaders.size() && pipe.ps < shaders.size() && shaders[pipe.vs] && shaders[pipe.ps] &&
                    pipe.vs < reg_words.size()) {
                    Surface* colors[8]{};
                    for (int c = 0; c < 8; ++c) {
                        if (pipe.color_kind[c] == 255) continue;
                        color_store[c].fmt = {};
                        color_store[c].fmt.pixel = VkFormat(pipe.color_fmt[c]);
                        color_store[c].fmt.kind = FormatInfo::Kind(pipe.color_kind[c]);
                        colors[c] = &color_store[c];
                    }
                    Surface* depth = nullptr;
                    if (pipe.depth_flags & 1u) {
                        depth_store.fmt = {};
                        depth_store.fmt.pixel = VkFormat(pipe.depth_fmt);
                        depth_store.fmt.stencil = (pipe.depth_flags & 2u) != 0;
                        depth_store.fmt.depth = true;
                        depth = &depth_store;
                    }
                    std::vector<uint32_t> draw(0x10000, 0);
                    for (auto [reg, value] : pipe.regs)
                        if (reg < draw.size()) draw[reg] = value;
                    auto copy_start = [&](size_t index, bool vertex) {
                        if (index >= reg_words.size()) return;
                        const uint32_t start = vertex ? mmSQ_PGM_START_VS : mmSQ_PGM_START_PS;
                        draw[start] = reg_words[index][start];
                        draw[start + 1] = reg_words[index][start + 1];
                    };
                    copy_start(pipe.vs, true);
                    copy_start(pipe.ps, false);
                    compile_recorded_pipeline(draw.data(), shaders[pipe.vs], shaders[pipe.ps],
                                              fetches[pipe.vs], pipe.topology, colors, depth);
                    vk::note_warm_extra();
                    ok = true;
                    ++pipes_ok;
                }
            } catch (const std::exception& error) {
                LOG("[shader] head start pipeline %zu failed: %s", i, error.what());
            }
            if (!ok) ++failed;
            uint64_t seen = 0, done = 0;
            bool compiling = false;
            vk::warm_shader_counts(seen, done, compiling);
            log_warm(done, std::max(total, seen));
        }
        finish_deferred_pipelines();
    } catch (const std::exception& error) {
        LOG("[shader] head start failed: %s", error.what());
    }
    replaying.store(false, std::memory_order_relaxed);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
    LOG("[shader] head start: %zu shaders, %zu pipelines, %zu missing, %zu failed, %.0f ms from %s",
        shaders_ok, pipes_ok, missing, failed, ms, path);
}

std::string headstart_library_path() {
    const char* path = env::HEADSTART();
    if (path && *path) return path;
    if (config::game_dir.empty()) return {};
    return config::game_dir + "/shadercache/headstart.bin";
}

void log_shader_precompile_inventory() {
    const std::string path = headstart_library_path();
    if (path.empty() || path == "0") {
        LOG("[shaders] setup precompile library: none (no game folder)");
        return;
    }
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec)) {
        LOG("[shaders] setup precompile library: none at %s", path.c_str());
        return;
    }
    const auto length = std::filesystem::file_size(path, ec);
    if (ec || length == 0 || length > 128 * 1024 * 1024) {
        LOG("[shaders] setup precompile library: unreadable at %s", path.c_str());
        return;
    }
    std::vector<uint8_t> bytes(static_cast<size_t>(length));
    FILE* file = std::fopen(path.c_str(), "rb");
    if (!file || std::fread(bytes.data(), 1, bytes.size(), file) != bytes.size()) {
        if (file) std::fclose(file);
        LOG("[shaders] setup precompile library: cannot read %s", path.c_str());
        return;
    }
    std::fclose(file);
    size_t shaders = 0, pipelines = 0;
    if (!recipe::count_records(bytes.data(), bytes.size(), &shaders, &pipelines)) {
        LOG("[shaders] setup precompile library: damaged (%zu bytes) at %s", bytes.size(), path.c_str());
        return;
    }
    LOG("[shaders] setup precompile library: %zu shaders, %zu pipelines (%.1f MiB) at %s", shaders, pipelines,
        bytes.size() / (1024.0 * 1024.0), path.c_str());
}

}
