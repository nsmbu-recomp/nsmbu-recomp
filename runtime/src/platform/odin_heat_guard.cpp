#include "platform/heat_guard.h"

#include "core/odin_log.h"

#include <cmath>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void heat_limits(int device, int setting, bool* active, float* pause, float* resume);
extern "C" void heat_next_paused(bool paused, float headroom, bool active, float pause, float resume, bool* out);
extern "C" void heat_parse(const char* text, int* out);
extern "C" void heat_name(int setting, const char** out);
extern "C" void heat_to_device(int value, int* out);
extern "C" void heat_to_setting(int value, int* out);
#endif

namespace heat_guard {

bool odin_take_limits(int device, int setting, Limits* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("limits");
    if (!out)
        return false;
    bool active = false;
    heat_limits(device, setting, &active, &out->pause, &out->resume);
    out->active = active;
    return true;
#else
    (void)device;
    (void)setting;
    (void)out;
    return false;
#endif
}

void odin_compare_limits(int device, int setting, const Limits& cxx) {
#if NSMBU_HAS_ODIN
    Limits odin{};
    bool active = false;
    heat_limits(device, setting, &active, &odin.pause, &odin.resume);
    odin.active = active;
    if (cxx.active != odin.active) {
        log_msg("[odin] DIFFER limits field=active cpp=%d odin=%d", int(cxx.active), int(odin.active));
        return;
    }
    if (std::fabs(cxx.pause - odin.pause) > 1e-5f) {
        log_msg("[odin] DIFFER limits field=pause cpp=%g odin=%g", cxx.pause, odin.pause);
        return;
    }
    if (std::fabs(cxx.resume - odin.resume) > 1e-5f)
        log_msg("[odin] DIFFER limits field=resume cpp=%g odin=%g", cxx.resume, odin.resume);
#else
    (void)device;
    (void)setting;
    (void)cxx;
#endif
}

bool odin_take_next_paused(bool paused, float headroom, const Limits& limits, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("next_paused");
    if (!out)
        return false;
    heat_next_paused(paused, headroom, limits.active, limits.pause, limits.resume, out);
    return true;
#else
    (void)paused;
    (void)headroom;
    (void)limits;
    (void)out;
    return false;
#endif
}

void odin_compare_next_paused(bool paused, float headroom, const Limits& limits, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    heat_next_paused(paused, headroom, limits.active, limits.pause, limits.resume, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER next_paused field=paused cpp=%d odin=%d", int(cxx), int(odin));
#else
    (void)paused;
    (void)headroom;
    (void)limits;
    (void)cxx;
#endif
}

bool odin_take_parse(const char* text, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("parse");
    if (!out)
        return false;
    heat_parse(text, out);
    return true;
#else
    (void)text;
    (void)out;
    return false;
#endif
}

void odin_compare_parse(const char* text, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    heat_parse(text, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER parse field=setting cpp=%d odin=%d", cxx, odin);
#else
    (void)text;
    (void)cxx;
#endif
}

bool odin_take_name(int setting, const char** out) {
#if NSMBU_HAS_ODIN
    odin_only_log("name");
    if (!out)
        return false;
    heat_name(setting, out);
    return *out != nullptr;
#else
    (void)setting;
    (void)out;
    return false;
#endif
}

void odin_compare_name(int setting, const char* cxx) {
#if NSMBU_HAS_ODIN
    const char* odin = nullptr;
    heat_name(setting, &odin);
    if (!cxx || !odin || std::strcmp(cxx, odin) != 0)
        log_msg("[odin] DIFFER name field=text cpp=%s odin=%s", cxx ? cxx : "(null)", odin ? odin : "(null)");
#else
    (void)setting;
    (void)cxx;
#endif
}

bool odin_take_to_device(int value, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("to_device");
    if (!out)
        return false;
    heat_to_device(value, out);
    return true;
#else
    (void)value;
    (void)out;
    return false;
#endif
}

void odin_compare_to_device(int value, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    heat_to_device(value, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER to_device field=device cpp=%d odin=%d", cxx, odin);
#else
    (void)value;
    (void)cxx;
#endif
}

bool odin_take_to_setting(int value, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("to_setting");
    if (!out)
        return false;
    heat_to_setting(value, out);
    return true;
#else
    (void)value;
    (void)out;
    return false;
#endif
}

void odin_compare_to_setting(int value, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    heat_to_setting(value, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER to_setting field=setting cpp=%d odin=%d", cxx, odin);
#else
    (void)value;
    (void)cxx;
#endif
}

}  // namespace heat_guard
