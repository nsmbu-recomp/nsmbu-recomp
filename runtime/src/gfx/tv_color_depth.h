#pragma once

#include <cstdint>
#include <cstring>

namespace gfx {

// 1280x720 TV color at a scale above 1. Matches the Cemu resolution pack:
// R8 (0x001) becomes R16, except linear-aligned (tile mode 1); RGBA8 (0x01a) becomes RGBA16.
enum class TvColorDepth : uint8_t { Native, R8ToR16, RGBA8ToRGBA16 };

inline TvColorDepth tv_color_depth(uint32_t format, uint32_t width, uint32_t height, uint32_t tileMode, float scale) {
    if (!(scale > 1.f) || width != 1280 || height != 720) return TvColorDepth::Native;
    if (format == 0x001 && tileMode != 1) return TvColorDepth::R8ToR16;
    if (format == 0x01a) return TvColorDepth::RGBA8ToRGBA16;
    return TvColorDepth::Native;
}

inline void expand_unorm8(const uint8_t* src, uint8_t* dst, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) {
        uint16_t e = uint16_t(src[i]) * 257u;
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
