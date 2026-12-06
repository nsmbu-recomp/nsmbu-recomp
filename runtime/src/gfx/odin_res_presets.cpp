#include "core/odin_log.h"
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

bool gfx::odin_take_clamp_res_scale(float f, float* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("clamp_res_scale");
    *out = gfx_clamp_res_scale(f);
    return true;
#else
    (void)f;
    (void)out;
    return false;
#endif
}

bool gfx::odin_take_next_res_preset(float cur, float* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("next_res_preset");
    *out = gfx_next_res_preset(cur);
    return true;
#else
    (void)cur;
    (void)out;
    return false;
#endif
}

void gfx::odin_compare_clamp_res_scale(float f, float cxx) {
#if NSMBU_HAS_ODIN
    const float odin = gfx_clamp_res_scale(f);
    
#else
    (void)f;
    (void)cxx;
#endif
}

void gfx::odin_compare_next_res_preset(float cur, float cxx) {
#if NSMBU_HAS_ODIN
    const float odin = gfx_next_res_preset(cur);
    
#else
    (void)cur;
    (void)cxx;
#endif
}