#include "gfx/picture_box.h"

#include "core/odin_log.h"

#include <cmath>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_fit_picture(float dw, float dh, float tw, float th, int filter, float* scale, float* x, float* y,
                                float* w, float* h);
extern "C" void gfx_tv_picture(float dw, float dh, float tw, float th, bool stretch, bool match_window, float chosen,
                               int filter, float* scale, float* x, float* y, float* w, float* h);
#endif

namespace gfx {
namespace {
bool near_f(float a, float b) { return std::fabs(a - b) <= 1e-5f; }
}

bool odin_take_fit_picture(float dw, float dh, float tw, float th, int filter, float* scale, Box* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("fit_picture");
    if (!scale || !out)
        return false;
    gfx_fit_picture(dw, dh, tw, th, filter, scale, &out->x, &out->y, &out->w, &out->h);
    return true;
#else
    (void)dw;
    (void)dh;
    (void)tw;
    (void)th;
    (void)filter;
    (void)scale;
    (void)out;
    return false;
#endif
}

void odin_compare_fit_picture(float dw, float dh, float tw, float th, int filter, float scale, const Box& cxx) {
#if NSMBU_HAS_ODIN
    float odin_scale = 0;
    Box odin{};
    gfx_fit_picture(dw, dh, tw, th, filter, &odin_scale, &odin.x, &odin.y, &odin.w, &odin.h);
    if (!near_f(scale, odin_scale)) {
        log_msg("[odin] DIFFER fit_picture field=scale cpp=%g odin=%g", scale, odin_scale);
        return;
    }
    if (!near_f(cxx.x, odin.x) || !near_f(cxx.y, odin.y) || !near_f(cxx.w, odin.w) || !near_f(cxx.h, odin.h))
        log_msg("[odin] DIFFER fit_picture field=box");
#else
    (void)dw;
    (void)dh;
    (void)tw;
    (void)th;
    (void)filter;
    (void)scale;
    (void)cxx;
#endif
}

bool odin_take_tv_picture(float dw, float dh, float tw, float th, bool stretch, bool match_window, float chosen,
                          int filter, float* scale, Box* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("tv_picture");
    if (!scale || !out)
        return false;
    gfx_tv_picture(dw, dh, tw, th, stretch, match_window, chosen, filter, scale, &out->x, &out->y, &out->w, &out->h);
    return true;
#else
    (void)dw;
    (void)dh;
    (void)tw;
    (void)th;
    (void)stretch;
    (void)match_window;
    (void)chosen;
    (void)filter;
    (void)scale;
    (void)out;
    return false;
#endif
}

void odin_compare_tv_picture(float dw, float dh, float tw, float th, bool stretch, bool match_window, float chosen,
                             int filter, float scale, const Box& cxx) {
#if NSMBU_HAS_ODIN
    float odin_scale = 0;
    Box odin{};
    gfx_tv_picture(dw, dh, tw, th, stretch, match_window, chosen, filter, &odin_scale, &odin.x, &odin.y, &odin.w,
                   &odin.h);
    if (!near_f(scale, odin_scale)) {
        log_msg("[odin] DIFFER tv_picture field=scale cpp=%g odin=%g", scale, odin_scale);
        return;
    }
    if (!near_f(cxx.x, odin.x) || !near_f(cxx.y, odin.y) || !near_f(cxx.w, odin.w) || !near_f(cxx.h, odin.h))
        log_msg("[odin] DIFFER tv_picture field=box");
#else
    (void)dw;
    (void)dh;
    (void)tw;
    (void)th;
    (void)stretch;
    (void)match_window;
    (void)chosen;
    (void)filter;
    (void)scale;
    (void)cxx;
#endif
}

}  // namespace gfx
