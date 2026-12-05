#include "text/rtl_text.h"

#include "core/odin_log.h"

#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void rtl_joining_type(uint32_t cp, uint8_t* out);
#endif

namespace rtl {

bool odin_take_joining_type(uint32_t cp, uint8_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("joining_type");
    if (!out)
        return false;
    rtl_joining_type(cp, out);
    return true;
#else
    (void)cp;
    (void)out;
    return false;
#endif
}

void odin_compare_joining_type(uint32_t cp, uint8_t cxx) {
#if NSMBU_HAS_ODIN
    uint8_t odin = 0xFF;
    rtl_joining_type(cp, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER joining_type field=join cpp=%u odin=%u", cxx, odin);
#else
    (void)cp;
    (void)cxx;
#endif
}

}  // namespace rtl
