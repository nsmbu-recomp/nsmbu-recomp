#include "gfx/res_presets.h"

#include <cmath>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" float gfx_clamp_res_scale(float f);
extern "C" float gfx_next_res_preset(float cur);
#endif

static bool res_scale_match(float cxx, float odin) {
    return std::fabs(cxx - odin) <= 1e-5f;
}

void gfx::odin_compare_clamp_res_scale(float f, float cxx) {
#if NSMBU_HAS_ODIN
    const float odin = gfx_clamp_res_scale(f);
    log_msg("[odin] clamp_res_scale f=%g cpp=%g odin=%g %s", f, cxx, odin,
            res_scale_match(cxx, odin) ? "match" : "differ");
#else
    log_msg("[odin] clamp_res_scale f=%g cpp=%g odin=absent", f, cxx);
#endif
}

void gfx::odin_compare_next_res_preset(float cur, float cxx) {
#if NSMBU_HAS_ODIN
    const float odin = gfx_next_res_preset(cur);
    log_msg("[odin] next_res_preset cur=%g cpp=%g odin=%g %s", cur, cxx, odin,
            res_scale_match(cxx, odin) ? "match" : "differ");
#else
    log_msg("[odin] next_res_preset cur=%g cpp=%g odin=absent", cur, cxx);
#endif
}