#include "crash/report_header.h"

#include "core/odin_log.h"

#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void report_driver_version(uint32_t vendor, uint32_t v, int windows, char* out, size_t cap, int* mode);
extern "C" void report_pretty_name(const uint8_t* text, size_t n, char* out, size_t cap, int* mode);
extern "C" void report_windows_name(uint32_t major, uint32_t minor, uint32_t build, const char* display, uint32_t ubr,
                                   char* out, size_t cap, int* mode);
extern "C" void report_vulkan_gpu(const char* device, uint32_t vendor, uint32_t driver, uint32_t api, int windows,
                                  char* out, size_t cap, int* mode);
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

bool odin_take_pretty_name(const char* text, size_t n, char* out, size_t cap) {
#if NSMBU_HAS_ODIN
    odin_only_log("os_release_pretty_name");
    int mode = 2;
    report_pretty_name(reinterpret_cast<const uint8_t*>(text), n, out, cap, &mode);
    return mode == 1;
#else
    (void)text;
    (void)n;
    (void)out;
    (void)cap;
    return false;
#endif
}

void odin_compare_pretty_name(const char* text, size_t n, const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[4096];
    int mode = 2;
    report_pretty_name(reinterpret_cast<const uint8_t*>(text), n, buf, sizeof buf, &mode);
    if (mode != 1)
        return;
    if (!cxx || std::strcmp(cxx, buf) != 0)
        log_msg("[odin] DIFFER os_release_pretty_name cpp=%s odin=%s", cxx ? cxx : "", buf);
#else
    (void)text;
    (void)n;
    (void)cxx;
#endif
}

bool odin_take_windows_name(uint32_t major, uint32_t minor, uint32_t build, const char* display, uint32_t ubr, char* out,
                            size_t cap) {
#if NSMBU_HAS_ODIN
    odin_only_log("windows_name");
    int mode = 2;
    report_windows_name(major, minor, build, display, ubr, out, cap, &mode);
    return mode == 1;
#else
    (void)major;
    (void)minor;
    (void)build;
    (void)display;
    (void)ubr;
    (void)out;
    (void)cap;
    return false;
#endif
}

void odin_compare_windows_name(uint32_t major, uint32_t minor, uint32_t build, const char* display, uint32_t ubr,
                               const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[512];
    int mode = 2;
    report_windows_name(major, minor, build, display, ubr, buf, sizeof buf, &mode);
    if (mode != 1)
        return;
    if (!cxx || std::strcmp(cxx, buf) != 0)
        log_msg("[odin] DIFFER windows_name cpp=%s odin=%s", cxx ? cxx : "", buf);
#else
    (void)major;
    (void)minor;
    (void)build;
    (void)display;
    (void)ubr;
    (void)cxx;
#endif
}

bool odin_take_vulkan_gpu(const char* device, uint32_t vendor, uint32_t driver, uint32_t api, bool windows, char* out,
                          size_t cap) {
#if NSMBU_HAS_ODIN
    odin_only_log("vulkan_gpu");
    int mode = 2;
    report_vulkan_gpu(device, vendor, driver, api, windows ? 1 : 0, out, cap, &mode);
    return mode == 1;
#else
    (void)device;
    (void)vendor;
    (void)driver;
    (void)api;
    (void)windows;
    (void)out;
    (void)cap;
    return false;
#endif
}

void odin_compare_vulkan_gpu(const char* device, uint32_t vendor, uint32_t driver, uint32_t api, bool windows,
                             const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[512];
    int mode = 2;
    report_vulkan_gpu(device, vendor, driver, api, windows ? 1 : 0, buf, sizeof buf, &mode);
    if (mode != 1)
        return;
    if (!cxx || std::strcmp(cxx, buf) != 0)
        log_msg("[odin] DIFFER vulkan_gpu cpp=%s odin=%s", cxx ? cxx : "", buf);
#else
    (void)device;
    (void)vendor;
    (void)driver;
    (void)api;
    (void)windows;
    (void)cxx;
#endif
}

}  // namespace reporthdr
