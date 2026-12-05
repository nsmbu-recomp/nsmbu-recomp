#include "gfx/bg_scroll_wide.h"

#include "core/odin_log.h"

#include <cmath>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void aspect_scroll_widen(float left, float right, float center, float kx, float* oleft, float* oright,
                                    float* owidth);
#endif

namespace aspect::scroll {

bool odin_take_widen(float left, float right, float center, float kx, Edges* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("widen");
    if (!out)
        return false;
    aspect_scroll_widen(left, right, center, kx, &out->left, &out->right, &out->width);
    return true;
#else
    (void)left;
    (void)right;
    (void)center;
    (void)kx;
    (void)out;
    return false;
#endif
}

void odin_compare_widen(float left, float right, float center, float kx, const Edges& cxx) {
#if NSMBU_HAS_ODIN
    Edges odin{};
    aspect_scroll_widen(left, right, center, kx, &odin.left, &odin.right, &odin.width);
    if (std::fabs(cxx.left - odin.left) > 1e-5f || std::fabs(cxx.right - odin.right) > 1e-5f ||
        std::fabs(cxx.width - odin.width) > 1e-5f)
        log_msg("[odin] DIFFER widen field=edges");
#else
    (void)left;
    (void)right;
    (void)center;
    (void)kx;
    (void)cxx;
#endif
}

}  // namespace aspect::scroll
