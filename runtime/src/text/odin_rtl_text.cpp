#include "text/rtl_text.h"

#include "core/odin_log.h"

#include <cmath>
#include <cstdint>
#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void rtl_joining_type(uint32_t cp, uint8_t* out);
extern "C" void rtl_presentation_form(uint32_t cp, uint8_t form, uint32_t* out);
extern "C" void rtl_lam_alef(uint32_t alef, bool final_form, uint32_t* out);
extern "C" void rtl_bidi_class(uint32_t cp, uint8_t* out);
extern "C" void rtl_visual_order(const uint8_t* levels, size_t n, const uint8_t* ws, size_t ws_n, int para, size_t* out);
extern "C" void rtl_resolve_levels(const uint8_t* cls, size_t n, int para, uint8_t* out);
extern "C" void rtl_reorder_line(const float* pen, const float* advance, const uint8_t* level, const uint8_t* ws,
                                 size_t n, int para, float* out);
extern "C" void rtl_shape(const char16_t* text, size_t n, int (*has)(uint32_t, void*), void* user, uint32_t* out,
                          size_t* out_n);
extern "C" void rtl_plan(const uint16_t* text, size_t n, int (*has)(uint32_t, void*), void* user, int* rtl,
                         uint32_t* code, uint8_t* skip, uint8_t* level, uint8_t* ws);
extern "C" void rtl_mirror(uint32_t cp, uint32_t* out);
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

bool odin_take_presentation_form(uint32_t cp, uint8_t form, uint32_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("presentation_form");
    if (!out)
        return false;
    rtl_presentation_form(cp, form, out);
    return true;
#else
    (void)cp;
    (void)form;
    (void)out;
    return false;
#endif
}

void odin_compare_presentation_form(uint32_t cp, uint8_t form, uint32_t cxx) {
#if NSMBU_HAS_ODIN
    uint32_t odin = 0;
    rtl_presentation_form(cp, form, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER presentation_form field=code cpp=%u odin=%u", cxx, odin);
#else
    (void)cp;
    (void)form;
    (void)cxx;
#endif
}

bool odin_take_lam_alef(uint32_t alef, bool final_form, uint32_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("lam_alef");
    if (!out)
        return false;
    rtl_lam_alef(alef, final_form, out);
    return true;
#else
    (void)alef;
    (void)final_form;
    (void)out;
    return false;
#endif
}

void odin_compare_lam_alef(uint32_t alef, bool final_form, uint32_t cxx) {
#if NSMBU_HAS_ODIN
    uint32_t odin = 0;
    rtl_lam_alef(alef, final_form, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER lam_alef field=code cpp=%u odin=%u", cxx, odin);
#else
    (void)alef;
    (void)final_form;
    (void)cxx;
#endif
}

bool odin_take_bidi_class(uint32_t cp, uint8_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("bidi_class");
    if (!out)
        return false;
    rtl_bidi_class(cp, out);
    return true;
#else
    (void)cp;
    (void)out;
    return false;
#endif
}

void odin_compare_bidi_class(uint32_t cp, uint8_t cxx) {
#if NSMBU_HAS_ODIN
    uint8_t odin = 0xFF;
    rtl_bidi_class(cp, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER bidi_class field=class cpp=%u odin=%u", cxx, odin);
#else
    (void)cp;
    (void)cxx;
#endif
}

bool odin_take_visual_order(const uint8_t* levels, size_t n, const uint8_t* ws, size_t ws_n, int para, size_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("visual_order");
    if (n > 4096 || (n && !out))
        return false;
    if (!n)
        return true;
    rtl_visual_order(levels, n, ws, ws_n, para, out);
    return true;
#else
    (void)levels;
    (void)n;
    (void)ws;
    (void)ws_n;
    (void)para;
    (void)out;
    return false;
#endif
}

void odin_compare_visual_order(const uint8_t* levels, size_t n, const uint8_t* ws, size_t ws_n, int para,
                               const size_t* cxx) {
#if NSMBU_HAS_ODIN
    if (n > 4096 || !cxx)
        return;
    std::vector<size_t> odin(n);
    rtl_visual_order(levels, n, ws, ws_n, para, odin.data());
    for (size_t i = 0; i < n; i++) {
        if (cxx[i] != odin[i]) {
            log_msg("[odin] DIFFER visual_order field=index cpp=%zu odin=%zu", cxx[i], odin[i]);
            return;
        }
    }
#else
    (void)levels;
    (void)n;
    (void)ws;
    (void)ws_n;
    (void)para;
    (void)cxx;
#endif
}

bool odin_take_resolve_levels(const uint8_t* cls, size_t n, int para, uint8_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("resolve_levels");
    if (n > 4096 || (n && !out))
        return false;
    if (!n)
        return true;
    rtl_resolve_levels(cls, n, para, out);
    return true;
#else
    (void)cls;
    (void)n;
    (void)para;
    (void)out;
    return false;
#endif
}

void odin_compare_resolve_levels(const uint8_t* cls, size_t n, int para, const uint8_t* cxx) {
#if NSMBU_HAS_ODIN
    if (n > 4096 || !cxx)
        return;
    std::vector<uint8_t> odin(n);
    rtl_resolve_levels(cls, n, para, odin.data());
    for (size_t i = 0; i < n; i++) {
        if (cxx[i] != odin[i]) {
            log_msg("[odin] DIFFER resolve_levels field=level cpp=%u odin=%u", cxx[i], odin[i]);
            return;
        }
    }
#else
    (void)cls;
    (void)n;
    (void)para;
    (void)cxx;
#endif
}

bool odin_take_reorder_line(const float* pen, const float* advance, const uint8_t* level, const uint8_t* ws, size_t n,
                            int para, float* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("reorder_line");
    if (n > 4096 || (n && !out))
        return false;
    if (!n)
        return true;
    rtl_reorder_line(pen, advance, level, ws, n, para, out);
    return true;
#else
    (void)pen;
    (void)advance;
    (void)level;
    (void)ws;
    (void)n;
    (void)para;
    (void)out;
    return false;
#endif
}

void odin_compare_reorder_line(const float* pen, const float* advance, const uint8_t* level, const uint8_t* ws, size_t n,
                               int para, const float* cxx) {
#if NSMBU_HAS_ODIN
    if (n > 4096 || !cxx)
        return;
    std::vector<float> odin(n);
    rtl_reorder_line(pen, advance, level, ws, n, para, odin.data());
    for (size_t i = 0; i < n; i++) {
        if (std::fabs(cxx[i] - odin[i]) > 1e-5f) {
            log_msg("[odin] DIFFER reorder_line field=pen cpp=%f odin=%f", cxx[i], odin[i]);
            return;
        }
    }
#else
    (void)pen;
    (void)advance;
    (void)level;
    (void)ws;
    (void)n;
    (void)para;
    (void)cxx;
#endif
}

bool odin_take_shape(const char16_t* text, size_t n, int (*has)(uint32_t, void*), void* user, uint32_t* out,
                     size_t* out_n) {
#if NSMBU_HAS_ODIN
    odin_only_log("shape");
    if (!out_n || n > 4096 || (n && !out))
        return false;
    if (!n) {
        *out_n = 0;
        return true;
    }
    rtl_shape(text, n, has, user, out, out_n);
    return true;
#else
    (void)text;
    (void)n;
    (void)has;
    (void)user;
    (void)out;
    (void)out_n;
    return false;
#endif
}

void odin_compare_shape(const char16_t* text, size_t n, int (*has)(uint32_t, void*), void* user,
                        const std::vector<uint32_t>& cxx) {
#if NSMBU_HAS_ODIN
    if (n > 4096)
        return;
    std::vector<uint32_t> odin(n);
    size_t count = 0;
    rtl_shape(text, n, has, user, odin.data(), &count);
    if (count != cxx.size()) {
        log_msg("[odin] DIFFER shape field=count cpp=%zu odin=%zu", cxx.size(), count);
        return;
    }
    for (size_t i = 0; i < count; i++) {
        if (cxx[i] != odin[i]) {
            log_msg("[odin] DIFFER shape field=code cpp=%u odin=%u", cxx[i], odin[i]);
            return;
        }
    }
#else
    (void)text;
    (void)n;
    (void)has;
    (void)user;
    (void)cxx;
#endif
}

bool odin_take_plan(const uint16_t* text, size_t n, int (*has)(uint32_t, void*), void* user, int* rtl, uint32_t* code,
                    uint8_t* skip, uint8_t* level, uint8_t* ws) {
#if NSMBU_HAS_ODIN
    odin_only_log("plan");
    if (n > 4096 || (n && (!rtl || !code || !skip || !level || !ws)))
        return false;
    if (!n) {
        if (rtl)
            *rtl = 0;
        return true;
    }
    rtl_plan(text, n, has, user, rtl, code, skip, level, ws);
    return true;
#else
    (void)text;
    (void)n;
    (void)has;
    (void)user;
    (void)rtl;
    (void)code;
    (void)skip;
    (void)level;
    (void)ws;
    return false;
#endif
}

void odin_compare_plan(const uint16_t* text, size_t n, int (*has)(uint32_t, void*), void* user, const Plan& cxx) {
#if NSMBU_HAS_ODIN
    if (n > 4096 || cxx.code.size() != n)
        return;
    std::vector<uint32_t> code(n);
    std::vector<uint8_t> skip(n), level(n), ws(n);
    int rtl = 0;
    rtl_plan(text, n, has, user, &rtl, code.data(), skip.data(), level.data(), ws.data());
    if ((rtl != 0) != cxx.rtl) {
        log_msg("[odin] DIFFER plan field=rtl cpp=%d odin=%d", cxx.rtl ? 1 : 0, rtl);
        return;
    }
    for (size_t i = 0; i < n; i++) {
        if (cxx.code[i] != code[i] || cxx.skip[i] != skip[i] || cxx.level[i] != level[i] || cxx.ws[i] != ws[i]) {
            log_msg("[odin] DIFFER plan field=glyph cpp=%u odin=%u", cxx.code[i], code[i]);
            return;
        }
    }
#else
    (void)text;
    (void)n;
    (void)has;
    (void)user;
    (void)cxx;
#endif
}

bool odin_take_mirror(uint32_t cp, uint32_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("mirror");
    if (!out)
        return false;
    rtl_mirror(cp, out);
    return true;
#else
    (void)cp;
    (void)out;
    return false;
#endif
}

void odin_compare_mirror(uint32_t cp, uint32_t cxx) {
#if NSMBU_HAS_ODIN
    uint32_t odin = 0;
    rtl_mirror(cp, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER mirror field=code cpp=%u odin=%u", cxx, odin);
#else
    (void)cp;
    (void)cxx;
#endif
}

}  // namespace rtl
