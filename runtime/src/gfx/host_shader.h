#pragma once

#include "gfx/area_sample.h"
#include "gfx/banding_dither.h"

#include <cstdint>
#include <string>

namespace gfx::host_shader {

enum class Dialect { Glsl, Msl };

struct Rewrite {
    int area_taps = 0;
    int banding = 0;
};

inline Rewrite rewrite(std::string& src, Dialect dialect, uint32_t area_units, uint64_t pack_base,
                       float res_scale) {
    Rewrite out;
    const bool msl = dialect == Dialect::Msl;
    if (area_units) out.area_taps = area_sample::rewrite(src, area_units, msl);
    if (banding_dither::wants(pack_base))
        out.banding = banding_dither::rewrite(src, msl, res_scale, pack_base);
    return out;
}

inline void pack_frag_coord(float out[4], float hx, float hy, float zw_x, float zw_y) {
    out[0] = hx != 0.f ? 1.f / hx : 1.f;
    out[1] = hy != 0.f ? 1.f / hy : 1.f;
    out[2] = zw_x;
    out[3] = zw_y;
}

}
