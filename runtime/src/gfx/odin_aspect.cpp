#include "core/odin_log.h"
#include "gfx/aspect_view.h"

#include <climits>
#include <cmath>
#include <cstdint>
#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" bool aspect_near_base(float aspect);
extern "C" bool aspect_gamepad_target(uint32_t width, uint32_t height);
extern "C" void aspect_factors(float aspect, float* kx, float* ky);
extern "C" void aspect_expand_ortho(float top, float bottom, float left, float right, float aspect, float* ot,
                                    float* ob, float* ol, float* orr);
extern "C" void aspect_expand_perspective(float fovy, float aspect, float requested, float* ofovy, float* oaspect);
extern "C" void aspect_fullscreen_quad(const float* values, int count, float width, float height, bool* out);
extern "C" void aspect_framebuffer_ortho(float top, float bottom, float left, float right, bool* out);
extern "C" void aspect_screen_ortho_scale(const float* values, int count, float width, float height, bool* out);
extern "C" void aspect_screen_ortho_ranges(const float* base, const uint32_t* begin, const uint32_t* end, int count,
                                           float width, float height, bool* out);
extern "C" void aspect_cover_min(float value, uint32_t limit, uint32_t* out);
extern "C" void aspect_cover_max(float value, uint32_t limit, uint32_t* out);
extern "C" void aspect_center_framebuffer(bool wide_target, bool screen_ortho, bool cover, bool* out);
extern "C" void aspect_scale_guest(const float* values, int count, float guest_w, float guest_h, float kx, float ky,
                                   float* out);
extern "C" void aspect_place_ortho(float xo, float xs, float yo, float ys, float extent_w, float extent_h,
                                   float logical_w, float logical_h, float sx, float sy, float ax, float ay, bool center,
                                   float* x, float* y, float* w, float* h, float* pad_x, float* pad_y, float* scale_x,
                                   float* scale_y);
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

static bool aspect_count_fits(size_t count) { return count <= static_cast<size_t>(INT_MAX); }

bool aspect::view::odin_take_framebuffer_ortho(float top, float bottom, float left, float right, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("framebuffer_ortho");
    if (!out)
        return false;
    aspect_framebuffer_ortho(top, bottom, left, right, out);
    return true;
#else
    (void)top;
    (void)bottom;
    (void)left;
    (void)right;
    (void)out;
    return false;
#endif
}

void aspect::view::odin_compare_framebuffer_ortho(float top, float bottom, float left, float right, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    aspect_framebuffer_ortho(top, bottom, left, right, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER framebuffer_ortho field=hit cpp=%d odin=%d", (int)cxx, (int)odin);
#else
    (void)top;
    (void)bottom;
    (void)left;
    (void)right;
    (void)cxx;
#endif
}

bool aspect::view::odin_take_screen_ortho_scale(const float* values, size_t count, float width, float height, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("screen_ortho_scale");
    if (!out || !aspect_count_fits(count))
        return false;
    aspect_screen_ortho_scale(values, static_cast<int>(count), width, height, out);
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

void aspect::view::odin_compare_screen_ortho_scale(const float* values, size_t count, float width, float height, bool cxx) {
#if NSMBU_HAS_ODIN
    if (!aspect_count_fits(count))
        return;
    bool odin = false;
    aspect_screen_ortho_scale(values, static_cast<int>(count), width, height, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER screen_ortho_scale field=scale cpp=%d odin=%d", (int)cxx, (int)odin);
#else
    (void)values;
    (void)count;
    (void)width;
    (void)height;
    (void)cxx;
#endif
}

bool aspect::view::odin_take_screen_ortho_ranges(const float* base, const uint32_t* begin, const uint32_t* end,
                                                 size_t count, float width, float height, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("screen_ortho_ranges");
    if (!out || !aspect_count_fits(count))
        return false;
    aspect_screen_ortho_ranges(base, begin, end, static_cast<int>(count), width, height, out);
    return true;
#else
    (void)base;
    (void)begin;
    (void)end;
    (void)count;
    (void)width;
    (void)height;
    (void)out;
    return false;
#endif
}

void aspect::view::odin_compare_screen_ortho_ranges(const float* base, const uint32_t* begin, const uint32_t* end,
                                                    size_t count, float width, float height, bool cxx) {
#if NSMBU_HAS_ODIN
    if (!aspect_count_fits(count))
        return;
    bool odin = false;
    aspect_screen_ortho_ranges(base, begin, end, static_cast<int>(count), width, height, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER screen_ortho_ranges field=ranges cpp=%d odin=%d", (int)cxx, (int)odin);
#else
    (void)base;
    (void)begin;
    (void)end;
    (void)count;
    (void)width;
    (void)height;
    (void)cxx;
#endif
}

bool aspect::view::odin_take_cover_min(float value, uint32_t limit, uint32_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("cover_min");
    if (!out)
        return false;
    aspect_cover_min(value, limit, out);
    return true;
#else
    (void)value;
    (void)limit;
    (void)out;
    return false;
#endif
}

void aspect::view::odin_compare_cover_min(float value, uint32_t limit, uint32_t cxx) {
#if NSMBU_HAS_ODIN
    uint32_t odin = 0;
    aspect_cover_min(value, limit, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER cover_min field=px cpp=%u odin=%u", cxx, odin);
#else
    (void)value;
    (void)limit;
    (void)cxx;
#endif
}

bool aspect::view::odin_take_cover_max(float value, uint32_t limit, uint32_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("cover_max");
    if (!out)
        return false;
    aspect_cover_max(value, limit, out);
    return true;
#else
    (void)value;
    (void)limit;
    (void)out;
    return false;
#endif
}

void aspect::view::odin_compare_cover_max(float value, uint32_t limit, uint32_t cxx) {
#if NSMBU_HAS_ODIN
    uint32_t odin = 0;
    aspect_cover_max(value, limit, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER cover_max field=px cpp=%u odin=%u", cxx, odin);
#else
    (void)value;
    (void)limit;
    (void)cxx;
#endif
}

bool aspect::view::odin_take_center_framebuffer(bool wide_target, bool screen_ortho, bool cover, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("center_framebuffer_draw");
    if (!out)
        return false;
    aspect_center_framebuffer(wide_target, screen_ortho, cover, out);
    return true;
#else
    (void)wide_target;
    (void)screen_ortho;
    (void)cover;
    (void)out;
    return false;
#endif
}

void aspect::view::odin_compare_center_framebuffer(bool wide_target, bool screen_ortho, bool cover, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    aspect_center_framebuffer(wide_target, screen_ortho, cover, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER center_framebuffer_draw field=center cpp=%d odin=%d", (int)cxx, (int)odin);
#else
    (void)wide_target;
    (void)screen_ortho;
    (void)cover;
    (void)cxx;
#endif
}

bool aspect::view::odin_take_scale_guest(const float* values, size_t count, float guest_w, float guest_h, float kx,
                                         float ky, float* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("scale_guest_ortho");
    if (!out || !values || !aspect_count_fits(count))
        return false;
    aspect_scale_guest(values, static_cast<int>(count), guest_w, guest_h, kx, ky, out);
    return true;
#else
    (void)values;
    (void)count;
    (void)guest_w;
    (void)guest_h;
    (void)kx;
    (void)ky;
    (void)out;
    return false;
#endif
}

void aspect::view::odin_compare_scale_guest(const float* original, size_t count, float guest_w, float guest_h, float kx,
                                            float ky, const float* cxx) {
#if NSMBU_HAS_ODIN
    if (!original || !cxx || !aspect_count_fits(count))
        return;
    std::vector<float> odin(count);
    aspect_scale_guest(original, static_cast<int>(count), guest_w, guest_h, kx, ky, odin.data());
    for (size_t i = 0; i < count; ++i) {
        if (!aspect_float_match(cxx[i], odin[i])) {
            log_msg("[odin] DIFFER scale_guest_ortho field=value cpp=%g odin=%g", cxx[i], odin[i]);
            return;
        }
    }
#else
    (void)original;
    (void)count;
    (void)guest_w;
    (void)guest_h;
    (void)kx;
    (void)ky;
    (void)cxx;
#endif
}

bool aspect::view::odin_take_place_ortho(float xo, float xs, float yo, float ys, float extent_w, float extent_h,
                                         float logical_w, float logical_h, float sx, float sy, float ax, float ay,
                                         bool center, OrthoPlace* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("place_ortho");
    if (!out)
        return false;
    aspect_place_ortho(xo, xs, yo, ys, extent_w, extent_h, logical_w, logical_h, sx, sy, ax, ay, center, &out->x,
                       &out->y, &out->w, &out->h, &out->pad_x, &out->pad_y, &out->scale_x, &out->scale_y);
    return true;
#else
    (void)xo;
    (void)xs;
    (void)yo;
    (void)ys;
    (void)extent_w;
    (void)extent_h;
    (void)logical_w;
    (void)logical_h;
    (void)sx;
    (void)sy;
    (void)ax;
    (void)ay;
    (void)center;
    (void)out;
    return false;
#endif
}

void aspect::view::odin_compare_place_ortho(float xo, float xs, float yo, float ys, float extent_w, float extent_h,
                                            float logical_w, float logical_h, float sx, float sy, float ax, float ay,
                                            bool center, const OrthoPlace& cxx) {
#if NSMBU_HAS_ODIN
    OrthoPlace odin{};
    aspect_place_ortho(xo, xs, yo, ys, extent_w, extent_h, logical_w, logical_h, sx, sy, ax, ay, center, &odin.x,
                       &odin.y, &odin.w, &odin.h, &odin.pad_x, &odin.pad_y, &odin.scale_x, &odin.scale_y);
    const float cppv[] = {cxx.x, cxx.y, cxx.w, cxx.h, cxx.pad_x, cxx.pad_y, cxx.scale_x, cxx.scale_y};
    const float odinv[] = {odin.x, odin.y, odin.w, odin.h, odin.pad_x, odin.pad_y, odin.scale_x, odin.scale_y};
    const char* names[] = {"x", "y", "w", "h", "pad_x", "pad_y", "scale_x", "scale_y"};
    for (int i = 0; i < 8; ++i) {
        if (!aspect_float_match(cppv[i], odinv[i])) {
            log_msg("[odin] DIFFER place_ortho field=%s cpp=%g odin=%g", names[i], cppv[i], odinv[i]);
            return;
        }
    }
#else
    (void)xo;
    (void)xs;
    (void)yo;
    (void)ys;
    (void)extent_w;
    (void)extent_h;
    (void)logical_w;
    (void)logical_h;
    (void)sx;
    (void)sy;
    (void)ax;
    (void)ay;
    (void)center;
    (void)cxx;
#endif
}