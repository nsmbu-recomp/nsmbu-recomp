#include "gfx/aspect_view.h"

#include <cmath>
#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" bool aspect_near_base(float aspect);
extern "C" bool aspect_gamepad_target(uint32_t width, uint32_t height);
extern "C" void aspect_factors(float aspect, float* kx, float* ky);
#endif

static bool aspect_float_match(float cxx, float odin) { return std::fabs(cxx - odin) <= 1e-5f; }

void aspect::view::odin_compare_near_base(float aspect, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = aspect_near_base(aspect);
    log_msg("[odin] near_base aspect=%g cpp=%d odin=%d %s", aspect, (int)cxx, (int)odin,
            cxx == odin ? "match" : "differ");
#else
    log_msg("[odin] near_base aspect=%g cpp=%d odin=absent", aspect, (int)cxx);
#endif
}

void aspect::view::odin_compare_gamepad_target(uint32_t width, uint32_t height, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = aspect_gamepad_target(width, height);
    log_msg("[odin] gamepad_target width=%u height=%u cpp=%d odin=%d %s", width, height, (int)cxx, (int)odin,
            cxx == odin ? "match" : "differ");
#else
    log_msg("[odin] gamepad_target width=%u height=%u cpp=%d odin=absent", width, height, (int)cxx);
#endif
}

void aspect::view::odin_compare_factors(float aspect, float cxx_kx, float cxx_ky) {
#if NSMBU_HAS_ODIN
    float odin_kx = 0.0f;
    float odin_ky = 0.0f;
    aspect_factors(aspect, &odin_kx, &odin_ky);
    const bool match = aspect_float_match(cxx_kx, odin_kx) && aspect_float_match(cxx_ky, odin_ky);
    log_msg("[odin] factors aspect=%g cpp_kx=%g cpp_ky=%g odin_kx=%g odin_ky=%g %s", aspect, cxx_kx, cxx_ky, odin_kx,
            odin_ky, match ? "match" : "differ");
#else
    log_msg("[odin] factors aspect=%g cpp_kx=%g cpp_ky=%g odin=absent", aspect, cxx_kx, cxx_ky);
#endif
}