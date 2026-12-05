#include "platform/phone_rumble.h"

#include "core/odin_log.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void phone_rumble_parse(const char* text, int* out);
extern "C" void phone_rumble_allowed(int mode, bool touch, bool motor, int* out);
extern "C" void phone_rumble_touch(bool controls, bool last, int* out);
#endif

namespace phone_rumble {

bool odin_take_phone_parse(const char* v, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("parse");
    if (!out)
        return false;
    phone_rumble_parse(v, out);
    return true;
#else
    (void)v;
    (void)out;
    return false;
#endif
}

void odin_compare_phone_parse(const char* v, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    phone_rumble_parse(v, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER parse text=%s cpp=%d odin=%d", v ? v : "(nil)", cxx, odin);
#else
    (void)v;
    (void)cxx;
#endif
}

bool odin_take_phone_allowed(int mode, bool touch, bool motor, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("allowed");
    if (!out)
        return false;
    phone_rumble_allowed(mode, touch, motor, out);
    return true;
#else
    (void)mode;
    (void)touch;
    (void)motor;
    (void)out;
    return false;
#endif
}

void odin_compare_phone_allowed(int mode, bool touch, bool motor, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    phone_rumble_allowed(mode, touch, motor, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER allowed mode=%d touch=%d motor=%d cpp=%d odin=%d",
                mode, touch ? 1 : 0, motor ? 1 : 0, cxx, odin);
#else
    (void)mode;
    (void)touch;
    (void)motor;
    (void)cxx;
#endif
}

bool odin_take_phone_touch(bool controls, bool last, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("touch_selected");
    if (!out)
        return false;
    phone_rumble_touch(controls, last, out);
    return true;
#else
    (void)controls;
    (void)last;
    (void)out;
    return false;
#endif
}

void odin_compare_phone_touch(bool controls, bool last, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    phone_rumble_touch(controls, last, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER touch_selected controls=%d last=%d cpp=%d odin=%d",
                controls ? 1 : 0, last ? 1 : 0, cxx, odin);
#else
    (void)controls;
    (void)last;
    (void)cxx;
#endif
}

}  // namespace phone_rumble
