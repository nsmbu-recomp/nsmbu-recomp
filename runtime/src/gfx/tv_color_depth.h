#pragma once

#include <cstdint>
#include <cstring>

namespace gfx {

enum class TvColorDepth : uint8_t { Native, R8ToR16, RGBA8ToRGBA16 };

inline TvColorDepth tv_color_depth(uint32_t format, uint32_t width, uint32_t height, uint32_t tileMode, float scale) {
    (void)width;
    (void)height;
    if (!(scale > 1.f)) return TvColorDepth::Native;
    const uint32_t hw = format & 0x3f;
    if (hw == 0x01 && tileMode != 1) return TvColorDepth::R8ToR16;
    if (hw == 0x1a) return TvColorDepth::RGBA8ToRGBA16;
    return TvColorDepth::Native;
}

inline void expand_unorm8(const uint8_t* src, uint8_t* dst, uint32_t n) {
    uint32_t i = 0;
    for (; i + 4 <= n; i += 4) {
        const uint16_t a = uint16_t(src[i]) * 257u;
        const uint16_t b = uint16_t(src[i + 1]) * 257u;
        const uint16_t c = uint16_t(src[i + 2]) * 257u;
        const uint16_t d = uint16_t(src[i + 3]) * 257u;
        std::memcpy(dst + i * 2, &a, 2);
        std::memcpy(dst + i * 2 + 2, &b, 2);
        std::memcpy(dst + i * 2 + 4, &c, 2);
        std::memcpy(dst + i * 2 + 6, &d, 2);
    }
    for (; i < n; i++) {
        const uint16_t e = uint16_t(src[i]) * 257u;
        std::memcpy(dst + i * 2, &e, 2);
    }
}

inline void quantize_unorm16(const uint8_t* src, uint8_t* dst, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) {
        uint16_t e = 0;
        std::memcpy(&e, src + i * 2, 2);
        dst[i] = uint8_t((uint32_t(e) + 128u) / 257u);
    }
}

}
