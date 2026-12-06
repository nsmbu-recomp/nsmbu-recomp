#pragma once

#include <cstdint>

#include "core/env.h"

constexpr uint32_t kMiiShaderObject = 0x3CCu;
constexpr uint32_t kMiiShaderProgram = 0x3D0u;

inline bool mii_model_draw_ready_cxx(uint32_t central, uint32_t program) {
    return central != 0 && program != 0;
}

bool odin_take_mii_model_draw_ready(uint32_t central, uint32_t program, bool* out);
void odin_compare_mii_model_draw_ready(uint32_t central, uint32_t program, bool cxx);

inline bool mii_model_draw_ready(uint32_t central, uint32_t program) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_mii_model_draw_ready(central, program, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = mii_model_draw_ready_cxx(central, program);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_mii_model_draw_ready(central, program, cxx);
    return cxx;
}