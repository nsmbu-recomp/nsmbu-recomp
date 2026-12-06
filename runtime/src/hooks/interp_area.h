#pragma once
#include <cstdint>

#include "core/env.h"

namespace interp {

// agl::lyr::Renderer layer slots that Renderer::calcForAreaTask writes.
// Slot 9 is the TV 3D layer and slot 0x17 is the GamePad 3D layer.
// Each store is Layer+0x48. A null slot writes guest address 0x48.
inline bool area_camera_layers_ready_cxx(uint32_t count, uint32_t tv, uint32_t drc) {
    if (count <= 0x17) return false;
    return tv != 0 && drc != 0;
}

bool odin_take_area_camera_layers_ready(uint32_t count, uint32_t tv, uint32_t drc, bool* out);
void odin_compare_area_camera_layers_ready(uint32_t count, uint32_t tv, uint32_t drc, bool cxx);

inline bool area_camera_layers_ready(uint32_t count, uint32_t tv, uint32_t drc) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_area_camera_layers_ready(count, tv, drc, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = area_camera_layers_ready_cxx(count, tv, drc);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_area_camera_layers_ready(count, tv, drc, cxx);
    return cxx;
}

}