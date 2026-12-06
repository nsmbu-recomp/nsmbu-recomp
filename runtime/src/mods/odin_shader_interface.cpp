#include "mods/shader_interface.h"

#include "core/odin_log.h"

#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void cemu_targets_title(const char* titleids, const char* title, int* out);
extern "C" void cemu_shader_compatible(const uint32_t* left, int left_n, const uint32_t* right, int right_n, int* out, int* overflow);
extern "C" void cemu_expression(const char* text, int text_n, const char* const* names, const double* vals, int nvars,
                               double* out, int* ok);
extern "C" void cemu_pixel_inputs(const char* source, const char* const* values, char* out, int cap, int* out_n);
#endif

namespace mods::cemu {

bool odin_take_shader_compatible(const uint32_t* left, int left_n, const uint32_t* right, int right_n, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("compatible_shader_interface");
    if (!out)
        return false;
    int overflow = 0;
    cemu_shader_compatible(left, left_n, right, right_n, out, &overflow);
    return overflow == 0;
#else
    (void)left;
    (void)left_n;
    (void)right;
    (void)right_n;
    (void)out;
    return false;
#endif
}

void odin_compare_shader_compatible(const uint32_t* left, int left_n, const uint32_t* right, int right_n, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    int overflow = 0;
    cemu_shader_compatible(left, left_n, right, right_n, &odin, &overflow);
    if (!overflow && cxx != odin)
        log_msg("[odin] DIFFER compatible_shader_interface cpp=%d odin=%d", cxx, odin);
#else
    (void)left;
    (void)left_n;
    (void)right;
    (void)right_n;
    (void)cxx;
#endif
}

bool odin_take_expression(const char* text, int text_n, const char* const* names, const double* vals, int nvars, double* out,
                          int* ok) {
#if NSMBU_HAS_ODIN
    odin_only_log("expression");
    if (!out || !ok)
        return false;
    cemu_expression(text, text_n, names, vals, nvars, out, ok);
    return true;
#else
    (void)text;
    (void)text_n;
    (void)names;
    (void)vals;
    (void)nvars;
    (void)out;
    (void)ok;
    return false;
#endif
}

void odin_compare_expression(const char* text, int text_n, const char* const* names, const double* vals, int nvars,
                             int cxx_ok, double cxx) {
#if NSMBU_HAS_ODIN
    double odin = 0;
    int ok = 0;
    cemu_expression(text, text_n, names, vals, nvars, &odin, &ok);
    const bool nan = cxx != cxx && odin != odin;
    const double gap = cxx > odin ? cxx - odin : odin - cxx;
    if (cxx_ok != ok || (cxx_ok && ok && !nan && gap > 1e-5))
        log_msg("[odin] DIFFER expression text=%s cpp_ok=%d odin_ok=%d cpp=%.6f odin=%.6f", text ? text : "(nil)", cxx_ok,
                ok, cxx, odin);
#else
    (void)text;
    (void)text_n;
    (void)names;
    (void)vals;
    (void)nvars;
    (void)cxx_ok;
    (void)cxx;
#endif
}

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
