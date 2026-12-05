#include "platform/phone_rumble.h"

#include "core/odin_log.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void phone_rumble_parse(const char* text, int* out);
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

}  // namespace phone_rumble
