#pragma once

#include "core/env.h"
#include "gfx/tv_color_depth.h"

#include <cstdint>
#include <cstring>

namespace gfx::surface_policy {

constexpr uint32_t kMaliVendor = 0x13B5u;

inline bool guest_color8(uint32_t format, bool for_rendering, bool has_addr, bool is_depth,
                         bool explicit_extent) {
    if (!for_rendering || !has_addr || is_depth || explicit_extent) return false;
    const uint32_t hw = format & 0x3f;
    return hw == 0x01 || hw == 0x1a;
}

inline bool cloud_light_map(uint32_t format, uint32_t width, uint32_t height, uint32_t mips,
                            bool compressed, bool is_depth) {
    if (compressed || is_depth || mips != 1 || width != 48 || height != 48) return false;
    const uint32_t hw = format & 0x3f;
    return hw == 0x15 || hw == 0x16;
}

inline TvColorDepth promote(uint32_t format, uint32_t width, uint32_t height, uint32_t tile_mode,
                            float scale) {
    return tv_color_depth(format, width, height, tile_mode, scale);
}

inline bool rt_mips_off(const char* env_value, uint32_t vendor_id, bool mali_default) {
    if (env_value) return std::strcmp(env_value, "0") != 0;
    return mali_default && vendor_id == kMaliVendor;
}

inline bool rt_mips_off_now(uint32_t vendor_id, bool mali_default) {
    return rt_mips_off(env::NO_RT_MIPS(), vendor_id, mali_default);
}

inline bool mip_chain_shape(bool mips_off, uint32_t requested_mips, bool depth, bool compressed,
                            bool color_float, bool is_2d, uint32_t array_layers, uint32_t have_mips) {
    return !mips_off && requested_mips > 1 && !depth && !compressed && color_float && is_2d &&
           array_layers == 1 && have_mips == 1;
}

}
