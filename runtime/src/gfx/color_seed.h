#pragma once

#include "core/env.h"

#include <cstdint>

namespace gfx {

inline bool seed_new_color_target_cxx(bool forRendering, bool isDepth, uint32_t slices, bool is2d, bool compressed,
                                      uint32_t guestWidth, uint32_t guestHeight, uint32_t texWidth,
                                      uint32_t texHeight) {
    const bool sized = guestWidth > 0 && guestHeight > 0 && texWidth > 0 && texHeight > 0;
    return forRendering && !isDepth && slices == 1 && is2d && !compressed && sized;
}

bool odin_take_color_seed(bool forRendering, bool isDepth, uint32_t slices, bool is2d, bool compressed,
                          uint32_t guestWidth, uint32_t guestHeight, uint32_t texWidth, uint32_t texHeight, bool* out);
void odin_compare_color_seed(bool forRendering, bool isDepth, uint32_t slices, bool is2d, bool compressed,
                             uint32_t guestWidth, uint32_t guestHeight, uint32_t texWidth, uint32_t texHeight, bool cxx);

inline bool seed_new_color_target(bool forRendering, bool isDepth, uint32_t slices, bool is2d, bool compressed,
                                  uint32_t guestWidth, uint32_t guestHeight, uint32_t texWidth, uint32_t texHeight) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_color_seed(forRendering, isDepth, slices, is2d, compressed, guestWidth, guestHeight, texWidth,
                                 texHeight, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx =
        seed_new_color_target_cxx(forRendering, isDepth, slices, is2d, compressed, guestWidth, guestHeight, texWidth,
                                  texHeight);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_color_seed(forRendering, isDepth, slices, is2d, compressed, guestWidth, guestHeight, texWidth,
                                texHeight, cxx);
    return cxx;
}

}
