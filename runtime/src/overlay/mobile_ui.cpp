#include "overlay/mobile_ui.h"

#include "core/env.h"

#include <algorithm>

namespace mobile_ui {

bool odin_take_desktop_scale(float density, float window_height, float* out);
void odin_compare_desktop_scale(float density, float window_height, float cxx);

float desktop_scale_cxx(float density, float window_height) {
    return std::max({1.0f, density, window_height / 820.0f});
}

float desktop_scale(float density, float window_height) {
    if (env::ODIN_ONLY.enabled()) {
        float odin = 1;
        if (odin_take_desktop_scale(density, window_height, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const float cxx = desktop_scale_cxx(density, window_height);
    if (env::ODIN.enabled())
        odin_compare_desktop_scale(density, window_height, cxx);
    return cxx;
}

}  // namespace mobile_ui
