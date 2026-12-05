#include "core/odin_log.h"
#include "gfx/aspect_view.h"

#include <climits>
#include <cmath>
#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" bool aspect_near_base(float aspect);
extern "C" bool aspect_gamepad_target(uint32_t width, uint32_t height);
extern "C" void aspect_factors(float aspect, float* kx, float* ky);
extern "C" void aspect_expand_ortho(float top, float bottom, float left, float right, float aspect, float* ot,
                                    float* ob, float* ol, float* orr);
extern "C" void aspect_expand_perspective(float fovy, float aspect, float requested, float* ofovy, float* oaspect);
extern "C" void aspect_fullscreen_quad(const float* values, int count, float width, float height, bool* out);
#endif

static bool aspect_float_match(float cxx, float odin) { return std::fabs(cxx - odin) <= 1e-5f; }

bool aspect::view::odin_take_near_base(float aspect, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("near_base");
    *out = aspect_near_base(aspect);
    return true;
#else
    (void)aspect;
    (void)out;
    return false;
#endif
}

bool aspect::view::odin_take_gamepad_target(uint32_t width, uint32_t height, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("gamepad_target");
    *out = aspect_gamepad_target(width, height);
    return true;
#else
    (void)width;
    (void)height;
    (void)out;
    return false;
#endif
}

bool aspect::view::odin_take_factors(float aspect, float* kx, float* ky) {
#if NSMBU_HAS_ODIN
    odin_only_log("factors");
    aspect_factors(aspect, kx, ky);
    return true;
#else
    (void)aspect;
    (void)kx;
    (void)ky;
    return false;
#endif
}

void aspect::view::odin_compare_near_base(float aspect, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = aspect_near_base(aspect);
    if (cxx != odin)
        log_msg("[odin] DIFFER near_base aspect=%g cpp=%d odin=%d", aspect, (int)cxx, (int)odin);
#else
    (void)aspect;
    (void)cxx;
#endif
}

void aspect::view::odin_compare_gamepad_target(uint32_t width, uint32_t height, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = aspect_gamepad_target(width, height);
    if (cxx != odin)
        log_msg("[odin] DIFFER gamepad_target width=%u height=%u cpp=%d odin=%d", width, height, (int)cxx, (int)odin);
#else
    (void)width;
    (void)height;
    (void)cxx;
#endif
}

void aspect::view::odin_compare_factors(float aspect, float cxx_kx, float cxx_ky) {
#if NSMBU_HAS_ODIN
    float odin_kx = 0.0f;
    float odin_ky = 0.0f;
    aspect_factors(aspect, &odin_kx, &odin_ky);
    if (!aspect_float_match(cxx_kx, odin_kx) || !aspect_float_match(cxx_ky, odin_ky)) {
        log_msg("[odin] DIFFER factors aspect=%g cpp_kx=%g cpp_ky=%g odin_kx=%g odin_ky=%g", aspect, cxx_kx, cxx_ky,
                odin_kx, odin_ky);
    }
#else
    (void)aspect;
    (void)cxx_kx;
    (void)cxx_ky;
#endif
}

bool aspect::view::odin_take_expand_ortho(float top, float bottom, float left, float right, float aspect, Ortho* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("expand_ortho");
    if (!out)
        return false;
    aspect_expand_ortho(top, bottom, left, right, aspect, &out->top, &out->bottom, &out->left, &out->right);
    return true;
#else
    (void)top;
    (void)bottom;
    (void)left;
    (void)right;
    (void)aspect;
    (void)out;
    return false;
#endif
}

void aspect::view::odin_compare_expand_ortho(float top, float bottom, float left, float right, float aspect,
                                              const Ortho& cxx) {
#if NSMBU_HAS_ODIN
    float ot = 0.0f, ob = 0.0f, ol = 0.0f, orr = 0.0f;
    aspect_expand_ortho(top, bottom, left, right, aspect, &ot, &ob, &ol, &orr);
    if (!aspect_float_match(cxx.top, ot)) {
        log_msg("[odin] DIFFER expand_ortho field=top cpp=%g odin=%g", cxx.top, ot);
        return;
    }
    if (!aspect_float_match(cxx.bottom, ob)) {
        log_msg("[odin] DIFFER expand_ortho field=bottom cpp=%g odin=%g", cxx.bottom, ob);
        return;
    }
    if (!aspect_float_match(cxx.left, ol)) {
        log_msg("[odin] DIFFER expand_ortho field=left cpp=%g odin=%g", cxx.left, ol);
        return;
    }
    if (!aspect_float_match(cxx.right, orr)) {
        log_msg("[odin] DIFFER expand_ortho field=right cpp=%g odin=%g", cxx.right, orr);
        return;
    }
#else
    (void)top;
    (void)bottom;
    (void)left;
    (void)right;
    (void)aspect;
    (void)cxx;
#endif
}

bool aspect::view::odin_take_expand_perspective(float fovy, float aspect, float requested, Persp* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("expand_perspective");
    if (!out)
        return false;
    aspect_expand_perspective(fovy, aspect, requested, &out->fovy, &out->aspect);
    return true;
#else
    (void)fovy;
    (void)aspect;
    (void)requested;
    (void)out;
    return false;
#endif
}

void aspect::view::odin_compare_expand_perspective(float fovy, float aspect, float requested, const Persp& cxx) {
#if NSMBU_HAS_ODIN
    float odin_fovy = 0.0f, odin_aspect = 0.0f;
    aspect_expand_perspective(fovy, aspect, requested, &odin_fovy, &odin_aspect);
    if (!aspect_float_match(cxx.fovy, odin_fovy)) {
        log_msg("[odin] DIFFER expand_perspective field=fovy cpp=%g odin=%g", cxx.fovy, odin_fovy);
        return;
    }
    if (!aspect_float_match(cxx.aspect, odin_aspect)) {
        log_msg("[odin] DIFFER expand_perspective field=aspect cpp=%g odin=%g", cxx.aspect, odin_aspect);
        return;
    }
#else
    (void)fovy;
    (void)aspect;
    (void)requested;
    (void)cxx;
#endif
}

bool aspect::view::odin_take_fullscreen_quad(const float* values, size_t count, float width, float height, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("fullscreen_quad");
    if (!out)
        return false;
    if (count > static_cast<size_t>(INT_MAX))
        return false;
    aspect_fullscreen_quad(values, static_cast<int>(count), width, height, out);
    return true;
#else
    (void)values;
    (void)count;
    (void)width;
    (void)height;
    (void)out;
    return false;
#endif
}

void aspect::view::odin_compare_fullscreen_quad(const float* values, size_t count, float width, float height, bool cxx) {
#if NSMBU_HAS_ODIN
    if (count > static_cast<size_t>(INT_MAX))
        return;
    bool odin = false;
    aspect_fullscreen_quad(values, static_cast<int>(count), width, height, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER fullscreen_quad field=quad cpp=%d odin=%d", (int)cxx, (int)odin);
#else
    (void)values;
    (void)count;
    (void)width;
    (void)height;
    (void)cxx;
#endif
}