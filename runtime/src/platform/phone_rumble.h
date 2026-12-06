#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>

#include "core/env.h"

namespace phone_rumble {
enum Mode { kOff, kTouch, kFallback };
bool odin_take_phone_parse(const char* v, int* out);
void odin_compare_phone_parse(const char* v, int cxx);

inline Mode parse_cxx(const char* v) {
    if (!v || !std::strcmp(v, "touch") || !std::strcmp(v, "1")) return kTouch;
    if (!std::strcmp(v, "fallback") || !std::strcmp(v, "2")) return kFallback;
    return kOff;
}

inline Mode parse(const char* v) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = 0;
        if (odin_take_phone_parse(v, &odin))
            return Mode(odin);
    }
    env::odin_only_note_fallback();
    const Mode cxx = parse_cxx(v);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_phone_parse(v, int(cxx));
    return cxx;
}
bool odin_take_phone_touch(bool controls, bool last, int* out);
void odin_compare_phone_touch(bool controls, bool last, int cxx);

inline bool touch_selected_cxx(bool controlsVisible, bool lastTouch) {
    return controlsVisible && lastTouch;
}

inline bool touch_selected(bool controlsVisible, bool lastTouch) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = 0;
        if (odin_take_phone_touch(controlsVisible, lastTouch, &odin))
            return odin != 0;
    }
    env::odin_only_note_fallback();
    const bool cxx = touch_selected_cxx(controlsVisible, lastTouch);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_phone_touch(controlsVisible, lastTouch, cxx ? 1 : 0);
    return cxx;
}
bool odin_take_phone_allowed(int mode, bool touch, bool motor, int* out);
void odin_compare_phone_allowed(int mode, bool touch, bool motor, int cxx);

inline bool allowed_cxx(Mode mode, bool touchActive, bool hasControllerRumble) {
    return mode != kOff && (touchActive || (mode == kFallback && !hasControllerRumble));
}

inline bool allowed(Mode mode, bool touchActive, bool hasControllerRumble) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = 0;
        if (odin_take_phone_allowed(int(mode), touchActive, hasControllerRumble, &odin))
            return odin != 0;
    }
    env::odin_only_note_fallback();
    const bool cxx = allowed_cxx(mode, touchActive, hasControllerRumble);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_phone_allowed(int(mode), touchActive, hasControllerRumble, cxx ? 1 : 0);
    return cxx;
}
inline std::atomic<Mode> choice{parse(env::PHONE_RUMBLE())};
inline std::atomic<bool> last_input_touch{false};
inline bool env_override() { return env::PHONE_RUMBLE.present(); }

/** Sustained levels go out at most every 100 ms (the phone's lease lasts 150 ms); a stop or a new level goes at once. */
class Refresh {
    uint16_t last_ = 0;
    uint64_t time_ = 0;
public:
    bool send(uint16_t level, uint64_t now) {
        if (level == last_ && (!level || now - time_ < 100)) return false;
        last_ = level; time_ = now; return true;
    }
};
}
