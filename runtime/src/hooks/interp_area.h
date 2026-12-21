#pragma once
#include <cstdint>

namespace interp {

inline bool area_camera_layers_ready(uint32_t count, uint32_t tv, uint32_t drc) {
    if (count <= 0x17) return false;
    return tv != 0 && drc != 0;
}

}
