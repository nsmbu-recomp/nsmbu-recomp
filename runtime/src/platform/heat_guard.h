#pragma once
#include <atomic>
#include <cmath>
#include <cstring>

#include "core/env.h"

namespace heat_guard {
enum DeviceClass { kPhone = 0, kFanHandheld = 1 };
enum Setting { kNormal = 0, kRelaxed = 1, kOff = 2 };

struct Limits {
    bool active;
    float pause;
    float resume;
};

bool odin_take_limits(int device, int setting, Limits* out);
void odin_compare_limits(int device, int setting, const Limits& cxx);
bool odin_take_next_paused(bool paused, float headroom, const Limits& limits, bool* out);
void odin_compare_next_paused(bool paused, float headroom, const Limits& limits, bool cxx);
bool odin_take_parse(const char* text, int* out);
void odin_compare_parse(const char* text, int cxx);
bool odin_take_name(int setting, const char** out);
void odin_compare_name(int setting, const char* cxx);
bool odin_take_to_device(int value, int* out);
void odin_compare_to_device(int value, int cxx);
bool odin_take_to_setting(int value, int* out);
void odin_compare_to_setting(int value, int cxx);

inline Limits limits_cxx(DeviceClass device, Setting setting) {
    if (setting == kOff) return {false, 0.0f, 0.0f};
    if (device == kFanHandheld) return setting == kRelaxed ? Limits{true, 1.10f, 1.00f} : Limits{true, 1.00f, 0.90f};
    if (setting == kRelaxed) return {true, 0.90f, 0.80f};
    return {true, 0.72f, 0.60f};
}

inline Limits limits(DeviceClass device, Setting setting) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        Limits odin{};
        if (odin_take_limits(device, setting, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const Limits cxx = limits_cxx(device, setting);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_limits(device, setting, cxx);
    return cxx;
}

inline bool next_paused_cxx(bool paused, float headroom, Limits l) {
    if (!l.active) return false;
    if (std::isnan(headroom)) return paused;
    if (!paused) return headroom >= l.pause;
    return !(headroom < l.resume);
}

inline bool next_paused(bool paused, float headroom, Limits l) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_next_paused(paused, headroom, l, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = next_paused_cxx(paused, headroom, l);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_next_paused(paused, headroom, l, cxx);
    return cxx;
}

inline Setting parse_cxx(const char* v) {
    if (!v) return kNormal;
    if (!std::strcmp(v, "relaxed") || !std::strcmp(v, "1")) return kRelaxed;
    if (!std::strcmp(v, "off") || !std::strcmp(v, "2")) return kOff;
    return kNormal;
}

inline Setting parse(const char* v) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = kNormal;
        if (odin_take_parse(v, &odin))
            return Setting(odin);
    }
    env::odin_only_note_fallback();
    const Setting cxx = parse_cxx(v);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_parse(v, cxx);
    return cxx;
}
inline const char* name_cxx(Setting s) { return s == kRelaxed ? "relaxed" : s == kOff ? "off" : "normal"; }

inline const char* name(Setting s) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        const char* odin = nullptr;
        if (odin_take_name(s, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const char* cxx = name_cxx(s);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_name(s, cxx);
    return cxx;
}
inline const char* device_name(DeviceClass d) { return d == kFanHandheld ? "handheld (fan)" : "phone"; }

inline DeviceClass to_device_cxx(int v) { return v == kFanHandheld ? kFanHandheld : kPhone; }

inline DeviceClass to_device(int v) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = kPhone;
        if (odin_take_to_device(v, &odin))
            return DeviceClass(odin);
    }
    env::odin_only_note_fallback();
    const DeviceClass cxx = to_device_cxx(v);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_to_device(v, cxx);
    return cxx;
}
inline Setting to_setting_cxx(int v) { return v == kRelaxed ? kRelaxed : v == kOff ? kOff : kNormal; }

inline Setting to_setting(int v) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = kNormal;
        if (odin_take_to_setting(v, &odin))
            return Setting(odin);
    }
    env::odin_only_note_fallback();
    const Setting cxx = to_setting_cxx(v);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_to_setting(v, cxx);
    return cxx;
}

inline std::atomic<int> device{kPhone};
inline std::atomic<int> choice{parse(env::HEAT_GUARD())};
inline bool env_override() { return env::HEAT_GUARD.present(); }
}
