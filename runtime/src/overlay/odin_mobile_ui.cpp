#include "overlay/mobile_ui.h"

#include "core/odin_log.h"

#include <cmath>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void mobile_desktop_scale(float density, float window_height, float* out);
extern "C" void mobile_layout(float dpi, float density, int preset, float width, float height, float* scale,
                              float* pad_y, int* phone);
extern "C" void mobile_android_settings(float dpi, float density, float width, float height, float* scale, float* pad_y,
                                        int* phone);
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

bool odin_take_layout(float dpi, float density, int preset, float width, float height, float* scale, float* pad_y,
                      int* phone) {
#if NSMBU_HAS_ODIN
    odin_only_log("layout");
    if (!scale || !pad_y || !phone)
        return false;
    mobile_layout(dpi, density, preset, width, height, scale, pad_y, phone);
    return true;
#else
    (void)dpi;
    (void)density;
    (void)preset;
    (void)width;
    (void)height;
    (void)scale;
    (void)pad_y;
    (void)phone;
    return false;
#endif
}

void odin_compare_layout(float dpi, float density, int preset, float width, float height, const Layout& cxx) {
#if NSMBU_HAS_ODIN
    float scale = 0, pad = 0;
    int phone = 0;
    mobile_layout(dpi, density, preset, width, height, &scale, &pad, &phone);
    if (std::fabs(cxx.scale - scale) > 1e-5f || std::fabs(cxx.pad_y - pad) > 1e-5f || (phone != 0) != cxx.phone)
        log_msg("[odin] DIFFER layout field=scale cpp=%f odin=%f", cxx.scale, scale);
#else
    (void)dpi;
    (void)density;
    (void)preset;
    (void)width;
    (void)height;
    (void)cxx;
#endif
}

bool odin_take_android_settings(float dpi, float density, float width, float height, float* scale, float* pad_y,
                                int* phone) {
#if NSMBU_HAS_ODIN
    odin_only_log("android_settings");
    if (!scale || !pad_y || !phone)
        return false;
    mobile_android_settings(dpi, density, width, height, scale, pad_y, phone);
    return true;
#else
    (void)dpi;
    (void)density;
    (void)width;
    (void)height;
    (void)scale;
    (void)pad_y;
    (void)phone;
    return false;
#endif
}

void odin_compare_android_settings(float dpi, float density, float width, float height, const Layout& cxx) {
#if NSMBU_HAS_ODIN
    float scale = 0, pad = 0;
    int phone = 0;
    mobile_android_settings(dpi, density, width, height, &scale, &pad, &phone);
    if (std::fabs(cxx.scale - scale) > 1e-5f || std::fabs(cxx.pad_y - pad) > 1e-5f || (phone != 0) != cxx.phone)
        log_msg("[odin] DIFFER android_settings field=scale cpp=%f odin=%f", cxx.scale, scale);
#else
    (void)dpi;
    (void)density;
    (void)width;
    (void)height;
    (void)cxx;
#endif
}

}  // namespace mobile_ui
