// A draw whose colour targets are a strict subset of the open pass stays in that pass.
// Absent slots keep the pass's surfaces with those write masks cleared. A draw that
// samples an absent target still ends the pass. NSMBU_VK_PASS_SUBSET=1 forces this on
// and =0 forces it off. Unset follows the GPU: on for Mali and PowerVR.
#pragma once
#include "core/env.h"
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace gfxvk::pass_reuse {
inline bool gpu_default_cxx(uint32_t vendorID, const char* deviceName, const char** why = nullptr) {
    auto has = [&](const char* w) { return deviceName && std::strstr(deviceName, w); };
    const char* r;
    bool on;
    if (vendorID == 0x13B5u) on = true, r = "ARM Mali";
    else if (vendorID == 0x1010u) on = true, r = "Imagination PowerVR";
    else if (has("Mali")) on = true, r = "Mali by device name";
    else if (has("PowerVR")) on = true, r = "PowerVR by device name";
    else if (vendorID == 0x5143u) on = false, r = "Qualcomm Adreno";
    else if (vendorID == 0x106Bu) on = false, r = "Apple GPU / MoltenVK";
    else on = false, r = "not Mali or PowerVR";
    if (why) *why = r;
    return on;
}
bool odin_take_gpu_default(uint32_t vendorID, const char* deviceName, bool* on, const char** why);
void odin_compare_gpu_default(uint32_t vendorID, const char* deviceName, bool cxx_on, const char* cxx_why);
inline bool gpu_default(uint32_t vendorID, const char* deviceName, const char** why = nullptr) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool on = false;
        if (odin_take_gpu_default(vendorID, deviceName, &on, why))
            return on;
    }
    env::odin_only_note_fallback();
    const char* cxx_reason = nullptr;
    const char** cxx_why = why ? why : &cxx_reason;
    const bool cxx_on = gpu_default_cxx(vendorID, deviceName, cxx_why);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_gpu_default(vendorID, deviceName, cxx_on, *cxx_why);
    return cxx_on;
}
inline bool env_on(const char* name, bool def) {
    const char* e = std::getenv(name);
    if (!e || !*e) return def;
    return std::atoi(e) != 0;
}
inline std::atomic<bool>& subset_flag() { static std::atomic<bool> f{false}; return f; }
inline bool subset_on() { return subset_flag().load(std::memory_order_relaxed); }
inline bool configure(uint32_t vendorID, const char* deviceName, const char** why = nullptr) {
    const bool def = gpu_default(vendorID, deviceName, why);
    subset_flag().store(env_on("NSMBU_VK_PASS_SUBSET", def), std::memory_order_relaxed);
    return def;
}
struct Targets {
    std::array<const void*, 8> colors{};
    std::array<uint32_t, 8> slices{};
    std::array<uint32_t, 8> addr{}, bytes{}, mipAddr{};
    const void* depth = nullptr;
    uint32_t depthSlice = 0, width = 0, height = 0;
};
bool odin_take_target_bytes(uint32_t dataSize, uint32_t pitch, uint32_t height, uint32_t slices, uint32_t bytesPerBlock,
                            uint32_t* out);
void odin_compare_target_bytes(uint32_t dataSize, uint32_t pitch, uint32_t height, uint32_t slices,
                               uint32_t bytesPerBlock, uint32_t cxx);
inline uint32_t target_bytes_cxx(uint32_t dataSize, uint32_t pitch, uint32_t height, uint32_t slices,
                                 uint32_t bytesPerBlock) {
    const uint64_t geometry = uint64_t(pitch) * height * (slices ? slices : 1) * bytesPerBlock;
    const uint64_t bytes = dataSize > geometry ? dataSize : geometry;
    return bytes > 0xFFFFFFFFull ? 0xFFFFFFFFu : uint32_t(bytes);
}
inline uint32_t target_bytes(uint32_t dataSize, uint32_t pitch, uint32_t height, uint32_t slices, uint32_t bytesPerBlock) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint32_t odin = 0;
        if (odin_take_target_bytes(dataSize, pitch, height, slices, bytesPerBlock, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const uint32_t cxx = target_bytes_cxx(dataSize, pitch, height, slices, bytesPerBlock);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_target_bytes(dataSize, pitch, height, slices, bytesPerBlock, cxx);
    return cxx;
}
inline bool samples_target(uint32_t sampled, uint32_t addr, uint32_t bytes) {
    if (!sampled || !addr) return false;
    const uint32_t lo = addr & ~0x7FFu;
    const uint64_t hi = uint64_t(addr) + (bytes ? bytes : 1u);
    return sampled >= lo && sampled < hi;
}
bool odin_take_subset_candidates(const Targets& pass, const Targets& draw, uint32_t* absent);
void odin_compare_subset_candidates(const Targets& pass, const Targets& draw, uint32_t cxx);
bool odin_take_subset_absent(const Targets& pass, const Targets& draw, const uint32_t* sampled, size_t sampledCount, uint32_t* absent);
void odin_compare_subset_absent(const Targets& pass, const Targets& draw, const uint32_t* sampled, size_t sampledCount, uint32_t cxx);
inline uint32_t subset_candidates_cxx(const Targets& pass, const Targets& draw) {
    if (!draw.colors[0] || draw.colors[0] != pass.colors[0] || draw.slices[0] != pass.slices[0]) return 0;
    if (draw.depth != pass.depth || (draw.depth && draw.depthSlice != pass.depthSlice)) return 0;
    if (draw.width != pass.width || draw.height != pass.height) return 0;
    uint32_t absent = 0;
    for (int i = 1; i < 8; i++) {
        if (draw.colors[i]) {
            if (draw.colors[i] != pass.colors[i] || draw.slices[i] != pass.slices[i]) return 0;
        } else if (pass.colors[i]) {
            if (!pass.addr[i]) return 0;
            absent |= 1u << i;
        }
    }
    return absent;
}
inline uint32_t subset_candidates(const Targets& pass, const Targets& draw) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint32_t odin = 0;
        if (odin_take_subset_candidates(pass, draw, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const uint32_t cxx = subset_candidates_cxx(pass, draw);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_subset_candidates(pass, draw, cxx);
    return cxx;
}
inline bool samples_absent(const Targets& pass, uint32_t absent, const uint32_t* sampled, size_t sampledCount) {
    for (int i = 1; i < 8; i++) {
        if (!((absent >> i) & 1)) continue;
        for (size_t t = 0; t < sampledCount; t++)
            if (samples_target(sampled[t], pass.addr[i], pass.bytes[i]) ||
                samples_target(sampled[t], pass.mipAddr[i], pass.bytes[i]))
                return true;
    }
    return false;
}
inline uint32_t subset_absent_cxx(const Targets& pass, const Targets& draw, const uint32_t* sampled, size_t sampledCount) {
    const uint32_t absent = subset_candidates_cxx(pass, draw);
    if (!absent || samples_absent(pass, absent, sampled, sampledCount))
        return 0;
    return absent;
}
inline uint32_t subset_absent(const Targets& pass, const Targets& draw, const uint32_t* sampled, size_t sampledCount) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint32_t odin = 0;
        if (odin_take_subset_absent(pass, draw, sampled, sampledCount, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const uint32_t cxx = subset_absent_cxx(pass, draw, sampled, sampledCount);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_subset_absent(pass, draw, sampled, sampledCount, cxx);
    return cxx;
}
bool odin_take_clear_mask(uint32_t absent, uint32_t* out);
void odin_compare_clear_mask(uint32_t absent, uint32_t cxx);
inline uint32_t clear_mask_cxx(uint32_t absent) {
    uint32_t m = 0;
    for (int i = 0; i < 8; i++)
        if ((absent >> i) & 1) m |= 0xFu << (4 * i);
    return m;
}
inline uint32_t clear_mask(uint32_t absent) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint32_t odin = 0;
        if (odin_take_clear_mask(absent, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const uint32_t cxx = clear_mask_cxx(absent);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_clear_mask(absent, cxx);
    return cxx;
}
}  // namespace gfxvk::pass_reuse
