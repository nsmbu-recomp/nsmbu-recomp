// The renderer's side of a same-state run (gfx/draw_batch.h).
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>
#include "gfx/draw_batch.h"
#include "core/runtime.h"
#include "batch_glsl.h"

namespace gfxvk {
struct BatchDraw {
    const draw_batch::Batch* run = nullptr;
    vk::Shader* base = nullptr;
    vk::Shader* variant = nullptr;
    const vk::batch::Variant* layout = nullptr;
    uint32_t first = 0, count = 0;
    bool declined = false;
};
inline BatchDraw*& batch_draw() {
    static thread_local BatchDraw* current = nullptr;
    return current;
}
inline void batch_gather(const BatchDraw& b, const uint32_t* r, uint32_t i, std::vector<uint8_t>& out) {
    const uint32_t stride = b.layout->vec4s[i] * 16;
    const uint32_t size = std::min<uint32_t>(r[mmSQ_VTX_UNIFORM_BLOCK_START + i * 7 + 1] + 1, 0x10000);
    const uint32_t copy = std::min(size, stride);
    out.assign(size_t(b.count) * stride, 0);
    for (uint32_t k = 0; k < b.count; ++k) {
        const uint32_t addr = b.run->addrs[b.first + k][i];
        const uint8_t* source = addr ? static_cast<const uint8_t*>(mem::ptr(addr)) : nullptr;
        if (source) std::memcpy(out.data() + size_t(k) * stride, source, copy);
    }
}
inline void batch_support(const BatchDraw& b, const uint32_t* r, const vk::Shader& sh, const std::vector<uint8_t>& support,
                          std::vector<uint8_t>& out) {
    const uint32_t stride = b.layout->supportBytes;
    const int remapped = sh.uniforms.offset_remapped;
    out.resize(size_t(b.count) * stride);
    for (uint32_t k = 0; k < b.count; ++k) {
        uint8_t* piece = out.data() + size_t(k) * stride;
        const size_t base = std::min<size_t>(stride, support.size());
        std::memcpy(piece, support.data(), base);
        if (stride > base) std::memset(piece + base, 0, stride - base);
        const uint32_t* addrs = b.run->addrs[b.first + k];
        for (const auto& group : sh.dec->list_remappedUniformEntries_bufferGroups) {
            const uint32_t i = group.kcacheBankIdOffset / 4 / 7;
            if (i >= 16 || !(b.run->blocks >> i & 1)) continue;
            const uint32_t address = addrs[i];
            if (!address) continue;
            for (const auto& entry : group.entries) {
                const int at = remapped + int(entry.mappedIndexOffset);
                if (remapped < 0 || at < 0 || size_t(at) + 16 > stride) continue;
                std::memcpy(piece + at, mem::ptr(address + entry.indexOffset), 16);
            }
        }
    }
}
}  // namespace gfxvk
