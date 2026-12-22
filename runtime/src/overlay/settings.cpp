#include "overlay/settings.h"

#include "core/env.h"
#include "gfx/hdr.h"
#include "gfx/renderer.h"
#include "hooks/cheats.h"
#include "overlay/hostui.h"

#include <cstdlib>
#include <cstring>
#include <string>

namespace settings {
namespace {

bool flag_on(const std::string& value) { return value == "1" || value == "true"; }

bool persist_key(const char* key, const std::string& value) {
    if (env_locks(key)) return true;
    hostui::set(key, value);
    return true;
}

bool apply_cheat(const char* key, const std::string& value) {
    const bool on = flag_on(value);
    if (std::strcmp(key, "cheatsEnabled") == 0) {
        cheats::set_enabled(value != "0");
        return true;
    }
    if (std::strcmp(key, "infiniteLives") == 0) {
        cheats::set_infinite_lives(on);
        return true;
    }
    if (std::strcmp(key, "infiniteTime") == 0) {
        cheats::set_infinite_time(on);
        return true;
    }
    if (std::strcmp(key, "rapidFire") == 0) {
        cheats::set_rapid_fire(on);
        return true;
    }
    if (std::strcmp(key, "superStar") == 0) {
        cheats::set_super_star(on);
        return true;
    }
    if (std::strcmp(key, "invincibility") == 0) {
        cheats::set_invincibility(on);
        return true;
    }
    if (std::strcmp(key, "noclip") == 0) {
        cheats::set_noclip(on);
        return true;
    }
    return false;
}

bool apply_picture(const char* key, const std::string& value) {
    if (std::strcmp(key, "resScale") == 0) {
        hostui::set_res_scale((float)std::atof(value.c_str()));
        return true;
    }
    if (std::strcmp(key, "aniso") == 0) {
        if (render::g_backend) render::set_aniso(value != "0");
        return true;
    }
    if (std::strcmp(key, "fxaa") == 0) {
        if (render::g_backend) render::set_fxaa(value != "0");
        return true;
    }
    if (std::strcmp(key, "sharpen") == 0) {
        render::set_sharpen((float)std::atof(value.c_str()));
        return true;
    }
    if (std::strcmp(key, "vibrance") == 0) {
        render::set_vibrance((float)std::atof(value.c_str()));
        return true;
    }
    return false;
}

bool apply_hdr(const char* key, const std::string& value) {
#ifdef NSMBU_HDR_OUTPUT
    if (std::strcmp(key, "hdrEnabled") == 0) {
        hdr::enabled = flag_on(value);
        hdr::fellBackToSdr = false;
        return true;
    }
    if (std::strcmp(key, "hdrSdrCurve") == 0) {
        hdr::sdrCurve = hdr::setting(value);
        return true;
    }
    if (std::strcmp(key, "hdrFormat") == 0) {
        hdr::format = hdr::setting(value);
        return true;
    }
    if (std::strcmp(key, "hdrPaperWhite") == 0) {
        hdr::set(hdr::paperWhite, (float)std::atof(value.c_str()), 80, 500);
        return true;
    }
    if (std::strcmp(key, "hdrPeak") == 0) {
        hdr::set(hdr::peak, (float)std::atof(value.c_str()), 200, 4000);
        return true;
    }
    if (std::strcmp(key, "hdrPeakAuto") == 0) {
        hdr::peakAuto = flag_on(value);
        return true;
    }
    if (std::strcmp(key, "hdrExposure") == 0) {
        hdr::set(hdr::exposure, (float)std::atof(value.c_str()), -3, 3);
        return true;
    }
    if (std::strcmp(key, "hdrHighlights") == 0) {
        hdr::set(hdr::highlights, (float)std::atof(value.c_str()), 0, 1);
        return true;
    }
    if (std::strcmp(key, "hdrMenuWhite") == 0) {
        hdr::set(hdr::menuWhite, (float)std::atof(value.c_str()), 80, 500);
        return true;
    }
#else
    (void)key;
    (void)value;
#endif
    return false;
}

}

bool env_locks(const char* key) {
    if (!key) return false;
    if (std::strcmp(key, "resScale") == 0) return env::RES_SCALE.present();
    if (std::strcmp(key, "aniso") == 0) return env::ANISO.present();
    if (std::strcmp(key, "fxaa") == 0) return env::FXAA.present();
    if (std::strcmp(key, "sharpen") == 0) return env::SHARPEN.present();
    if (std::strcmp(key, "vibrance") == 0) return env::VIBRANCE.present();
    return false;
}

bool apply_live(const char* key, const std::string& value) {
    if (!key || !*key) return false;
    if (std::strcmp(key, "invincible") == 0) {
        cheats::set_super_star(flag_on(value));
        return true;
    }
    if (apply_cheat(key, value)) return true;
    if (apply_picture(key, value)) return true;
    if (apply_hdr(key, value)) return true;
    return false;
}

bool apply(const char* key, const std::string& value) {
    if (!key || !*key) return false;
    if (std::strcmp(key, "invincible") == 0) {
        persist_key("superStar", value);
        return apply_live("superStar", value);
    }
    persist_key(key, value);
    apply_live(key, value);
    return true;
}

bool apply_saved(const char* key) {
    if (!key || env_locks(key)) return false;
    std::string value;
    if (!hostui::get(key, value)) return false;
    return apply_live(key, value);
}

}
