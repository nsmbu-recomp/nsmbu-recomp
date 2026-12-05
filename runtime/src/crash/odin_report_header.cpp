#include "crash/report_header.h"

#include "core/odin_log.h"

#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void report_driver_version(uint32_t vendor, uint32_t v, int windows, char* out, size_t cap, int* mode);
#endif

namespace reporthdr {

bool odin_take_driver_version(uint32_t vendor, uint32_t v, bool windows, char* out, size_t cap) {
#if NSMBU_HAS_ODIN
    odin_only_log("driver_version");
    int mode = 2;
    report_driver_version(vendor, v, windows ? 1 : 0, out, cap, &mode);
    return mode == 1;
#else
    (void)vendor;
    (void)v;
    (void)windows;
    (void)out;
    (void)cap;
    return false;
#endif
}

void odin_compare_driver_version(uint32_t vendor, uint32_t v, bool windows, const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[64];
    int mode = 2;
    report_driver_version(vendor, v, windows ? 1 : 0, buf, sizeof buf, &mode);
    if (mode != 1)
        return;
    if (!cxx || std::strcmp(cxx, buf) != 0)
        log_msg("[odin] DIFFER driver_version vendor=%08x v=%08x windows=%d cpp=%s odin=%s", vendor, v, windows ? 1 : 0,
                cxx ? cxx : "", buf);
#else
    (void)vendor;
    (void)v;
    (void)windows;
    (void)cxx;
#endif
}

}  // namespace reporthdr
