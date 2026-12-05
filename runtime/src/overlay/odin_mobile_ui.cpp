#include "overlay/mobile_ui.h"

#include "core/odin_log.h"

#include <cmath>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void mobile_desktop_scale(float density, float window_height, float* out);
#endif

namespace mobile_ui {

bool odin_take_desktop_scale(float density, float window_height, float* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("desktop_scale");
    if (!out)
        return false;
    mobile_desktop_scale(density, window_height, out);
    return true;
#else
    (void)density;
    (void)window_height;
    (void)out;
    return false;
#endif
}

void odin_compare_desktop_scale(float density, float window_height, float cxx) {
#if NSMBU_HAS_ODIN
    float odin = 0;
    mobile_desktop_scale(density, window_height, &odin);
    if (std::fabs(cxx - odin) > 1e-5f)
        log_msg("[odin] DIFFER desktop_scale field=scale cpp=%f odin=%f", cxx, odin);
#else
    (void)density;
    (void)window_height;
    (void)cxx;
#endif
}

}  // namespace mobile_ui
