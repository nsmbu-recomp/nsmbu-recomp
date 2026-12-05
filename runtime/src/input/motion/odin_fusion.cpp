#include "core/odin_log.h"
#include "fusion.h"

#include <cmath>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void motion_from_sdl(const float g[3], const float a[3], float gyro_h[3], float acc_h[3]);
extern "C" void motion_from_dsu(const float g[3], const float a[3], float gyro_h[3], float acc_h[3]);
#endif

static bool from_sdl_float_match(float cxx, float odin) {
    const bool cxx_fin = std::isfinite(cxx);
    const bool odin_fin = std::isfinite(odin);
    if (cxx_fin != odin_fin) return false;
    if (!cxx_fin) return true;
    return std::fabs(cxx - odin) <= 1e-5f;
}

bool motion::odin_take_from_sdl(const float g[3], const float a[3], float gyro[3], float acc[3]) {
#if NSMBU_HAS_ODIN
    odin_only_log("from_sdl");
    motion_from_sdl(g, a, gyro, acc);
    return true;
#else
    (void)g;
    (void)a;
    (void)gyro;
    (void)acc;
    return false;
#endif
}

bool motion::odin_take_from_dsu(const float g[3], const float a[3], float gyro[3], float acc[3]) {
#if NSMBU_HAS_ODIN
    odin_only_log("from_dsu");
    motion_from_dsu(g, a, gyro, acc);
    return true;
#else
    (void)g;
    (void)a;
    (void)gyro;
    (void)acc;
    return false;
#endif
}

void motion::odin_compare_from_sdl(const float g[3], const float a[3], float cxx_gx, float cxx_gy, float cxx_gz,
                                   float cxx_ax, float cxx_ay, float cxx_az) {
#if NSMBU_HAS_ODIN
    float odin_g[3] = {};
    float odin_a[3] = {};
    motion_from_sdl(g, a, odin_g, odin_a);
    if (!from_sdl_float_match(cxx_gx, odin_g[0]) || !from_sdl_float_match(cxx_gy, odin_g[1]) ||
        !from_sdl_float_match(cxx_gz, odin_g[2]) || !from_sdl_float_match(cxx_ax, odin_a[0]) ||
        !from_sdl_float_match(cxx_ay, odin_a[1]) || !from_sdl_float_match(cxx_az, odin_a[2])) {
        const float g0 = g ? g[0] : 0.0f;
        const float g1 = g ? g[1] : 0.0f;
        const float g2 = g ? g[2] : 0.0f;
        const float a0 = a ? a[0] : 0.0f;
        const float a1 = a ? a[1] : 0.0f;
        const float a2 = a ? a[2] : 0.0f;
        log_msg("[odin] DIFFER from_sdl g=%g %g %g a=%g %g %g cpp_g=%g %g %g cpp_a=%g %g %g odin_g=%g %g %g "
                "odin_a=%g %g %g",
                g0, g1, g2, a0, a1, a2, cxx_gx, cxx_gy, cxx_gz, cxx_ax, cxx_ay, cxx_az, odin_g[0], odin_g[1], odin_g[2],
                odin_a[0], odin_a[1], odin_a[2]);
    }
#else
    (void)g;
    (void)a;
    (void)cxx_gx;
    (void)cxx_gy;
    (void)cxx_gz;
    (void)cxx_ax;
    (void)cxx_ay;
    (void)cxx_az;
#endif
}

void motion::odin_compare_from_dsu(const float g[3], const float a[3], float cxx_gx, float cxx_gy, float cxx_gz,
                                   float cxx_ax, float cxx_ay, float cxx_az) {
#if NSMBU_HAS_ODIN
    float odin_g[3] = {};
    float odin_a[3] = {};
    motion_from_dsu(g, a, odin_g, odin_a);
    if (!from_sdl_float_match(cxx_gx, odin_g[0]) || !from_sdl_float_match(cxx_gy, odin_g[1]) ||
        !from_sdl_float_match(cxx_gz, odin_g[2]) || !from_sdl_float_match(cxx_ax, odin_a[0]) ||
        !from_sdl_float_match(cxx_ay, odin_a[1]) || !from_sdl_float_match(cxx_az, odin_a[2])) {
        const float g0 = g ? g[0] : 0.0f;
        const float g1 = g ? g[1] : 0.0f;
        const float g2 = g ? g[2] : 0.0f;
        const float a0 = a ? a[0] : 0.0f;
        const float a1 = a ? a[1] : 0.0f;
        const float a2 = a ? a[2] : 0.0f;
        log_msg("[odin] DIFFER from_dsu g=%g %g %g a=%g %g %g cpp_g=%g %g %g cpp_a=%g %g %g odin_g=%g %g %g "
                "odin_a=%g %g %g",
                g0, g1, g2, a0, a1, a2, cxx_gx, cxx_gy, cxx_gz, cxx_ax, cxx_ay, cxx_az, odin_g[0], odin_g[1], odin_g[2],
                odin_a[0], odin_a[1], odin_a[2]);
    }
#else
    (void)g;
    (void)a;
    (void)cxx_gx;
    (void)cxx_gy;
    (void)cxx_gz;
    (void)cxx_ax;
    (void)cxx_ay;
    (void)cxx_az;
#endif
}