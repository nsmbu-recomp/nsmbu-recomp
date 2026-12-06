#include "mods/shader_interface.h"

#include "core/odin_log.h"

#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void cemu_targets_title(const char* titleids, const char* title, int* out);
extern "C" void cemu_pixel_inputs(const char* source, const char* const* values, char* out, int cap, int* out_n);
#endif

namespace mods::cemu {

bool odin_take_targets_title(const char* titleids, const char* title, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("targets_title");
    if (!out)
        return false;
    cemu_targets_title(titleids, title, out);
    return true;
#else
    (void)titleids;
    (void)title;
    (void)out;
    return false;
#endif
}

void odin_compare_targets_title(const char* titleids, const char* title, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    cemu_targets_title(titleids, title, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER targets_title ids=%s title=%s cpp=%d odin=%d", titleids ? titleids : "(nil)",
                title ? title : "(nil)", cxx, odin);
#else
    (void)titleids;
    (void)title;
    (void)cxx;
#endif
}

bool odin_take_pixel_inputs(const char* source, const char* const values[32], char* out, int cap, int* out_n) {
#if NSMBU_HAS_ODIN
    odin_only_log("const_pixel_inputs");
    if (!out || !out_n || cap < 1)
        return false;
    cemu_pixel_inputs(source, values, out, cap, out_n);
    return *out_n >= 0 && *out_n <= cap;
#else
    (void)source;
    (void)values;
    (void)out;
    (void)cap;
    (void)out_n;
    return false;
#endif
}

void odin_compare_pixel_inputs(const char* source, const char* const values[32], const std::string& cxx) {
#if NSMBU_HAS_ODIN
    char buf[4096];
    int n = -1;
    if (cxx.size() < sizeof buf)
        cemu_pixel_inputs(source, values, buf, (int)sizeof buf, &n);
    const bool same = n >= 0 && (size_t)n == cxx.size() && std::memcmp(buf, cxx.data(), cxx.size()) == 0;
    if (!same)
        log_msg("[odin] DIFFER const_pixel_inputs cpp=%zu odin=%d", cxx.size(), n);
#else
    (void)source;
    (void)values;
    (void)cxx;
#endif
}

}
