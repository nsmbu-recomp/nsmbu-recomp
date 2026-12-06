#pragma once
#include "core/env.h"

#include <cmath>

namespace aspect::scroll {

struct Edges {
    float left, right, width;
};

bool odin_take_widen(float left, float right, float center, float kx, Edges* out);
void odin_compare_widen(float left, float right, float center, float kx, const Edges& cxx);
bool odin_take_should_widen(float width, float height, float kx, bool* out);
void odin_compare_should_widen(float width, float height, float kx, bool cxx);

inline Edges widen_cxx(float left, float right, float center, float kx) {
    Edges e{left, right, right - left};
    if (kx <= 1.0f)
        return e;
    e.left = center + (left - center) * kx;
    e.right = center + (right - center) * kx;
    e.width = e.right - e.left;
    return e;
}

inline Edges widen(float left, float right, float center, float kx) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        Edges odin{};
        if (odin_take_widen(left, right, center, kx, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const Edges cxx = widen_cxx(left, right, center, kx);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_widen(left, right, center, kx, cxx);
    return cxx;
}

inline bool should_widen_cxx(float width, float height, float kx) {
    if (!(height > 1.0f) || !(width > 1.0f) || !(kx > 1.0f))
        return false;
    float aspect = width / height;
    float base = 16.0f / 9.0f;
    return std::fabs(aspect - base) <= 0.02f * base;
}

inline bool should_widen(float width, float height, float kx) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_should_widen(width, height, kx, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = should_widen_cxx(width, height, kx);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_should_widen(width, height, kx, cxx);
    return cxx;
}

}
