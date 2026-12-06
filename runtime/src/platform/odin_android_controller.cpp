#include "platform/android_controller.h"

#include "core/odin_log.h"

#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void android_mapping(uint16_t vendor, uint16_t product, const char* original, char* out, int cap,
                                int* out_n);
#endif

namespace android_controller {

bool odin_take_mapping(uint16_t vendor, uint16_t product, const char* original, char* out, int cap, int* out_n) {
#if NSMBU_HAS_ODIN
    odin_only_log("mapping");
    if (!out || !out_n || cap < 2)
        return false;
    android_mapping(vendor, product, original, out, cap, out_n);
    return *out_n >= 0 && *out_n < cap;
#else
    (void)vendor;
    (void)product;
    (void)original;
    (void)out;
    (void)cap;
    (void)out_n;
    return false;
#endif
}

void odin_compare_mapping(uint16_t vendor, uint16_t product, const char* original, const std::string& cxx) {
#if NSMBU_HAS_ODIN
    char buf[4096];
    int n = -1;
    android_mapping(vendor, product, original, buf, (int)sizeof buf, &n);
    const bool same = n >= 0 && (size_t)n == cxx.size() && std::memcmp(buf, cxx.data(), cxx.size()) == 0;
    if (!same)
        log_msg("[odin] DIFFER mapping vendor=%u product=%u cpp=%s odin=%s", vendor, product, cxx.c_str(),
                n >= 0 ? buf : "(overflow)");
#else
    (void)vendor;
    (void)product;
    (void)original;
    (void)cxx;
#endif
}

}
