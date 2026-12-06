#include "overlay/mobile_ui.h"

#include "core/env.h"

#include <algorithm>

namespace mobile_ui {

bool odin_take_desktop_scale(float density, float window_height, float* out);
void odin_compare_desktop_scale(float density, float window_height, float cxx);
bool odin_take_layout(float dpi, float density, int preset, float width, float height, float* scale, float* pad_y,
                      int* phone);
void odin_compare_layout(float dpi, float density, int preset, float width, float height, const Layout& cxx);
bool odin_take_android_settings(float dpi, float density, float width, float height, float* scale, float* pad_y,
                                int* phone);
void odin_compare_android_settings(float dpi, float density, float width, float height, const Layout& cxx);

Layout android_settings_cxx(float dpi, float density, float width, float height) {
    dpi = dpi_of(dpi, density);
    Layout l;
    l.phone = phone_screen(width, height, dpi);
    l.pad_y = kPhonePad;
    l.scale = std::clamp(dpi * kAndroidSettingsMm / (25.4f * l.control()), 1.0f, 12.0f);
    l.scale = std::clamp(l.scale * kAndroidSettingsScaleBoost, 1.0f, 12.0f);
    return l;
}

Layout android_settings(float dpi, float density, float width, float height) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        float scale = 1, pad = kPhonePad;
        int phone = 0;
        if (odin_take_android_settings(dpi, density, width, height, &scale, &pad, &phone)) {
            Layout l;
            l.scale = scale;
            l.pad_y = pad;
            l.phone = phone != 0;
            return l;
        }
    }
    env::odin_only_note_fallback();
    const Layout cxx = android_settings_cxx(dpi, density, width, height);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_android_settings(dpi, density, width, height, cxx);
    return cxx;
}

Layout layout_cxx(float dpi, float density, int preset, float width, float height) {
    dpi = dpi_of(dpi, density);
    Layout l;
    l.phone = phone_screen(width, height, dpi);
    l.pad_y = l.phone ? kPhonePad : kClassicPad;
    const float mm = preset == kSmall ? 7.0f : preset == kLarge ? 9.0f : preset == kMedium ? 8.0f
                     : l.phone        ? kPhoneAutomaticMm
                                      : 8.0f;
    l.scale = std::clamp(dpi * mm / (25.4f * l.control()), 1.0f, 12.0f);
    return l;
}

Layout layout(float dpi, float density, int preset, float width, float height) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        float scale = 1, pad = kClassicPad;
        int phone = 0;
        if (odin_take_layout(dpi, density, preset, width, height, &scale, &pad, &phone)) {
            Layout l;
            l.scale = scale;
            l.pad_y = pad;
            l.phone = phone != 0;
            return l;
        }
    }
    env::odin_only_note_fallback();
    const Layout cxx = layout_cxx(dpi, density, preset, width, height);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_layout(dpi, density, preset, width, height, cxx);
    return cxx;
}

float desktop_scale_cxx(float density, float window_height) {
    return std::max({1.0f, density, window_height / 820.0f});
}

float desktop_scale(float density, float window_height) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        float odin = 1;
        if (odin_take_desktop_scale(density, window_height, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const float cxx = desktop_scale_cxx(density, window_height);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_desktop_scale(density, window_height, cxx);
    return cxx;
}

}  // namespace mobile_ui
