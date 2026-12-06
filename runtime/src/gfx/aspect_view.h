#pragma once
#include "core/env.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <vector>

namespace aspect::view {
constexpr float kBase = 16.0f / 9.0f;
constexpr float kMinScreen = 160.0f;

inline bool near_base_cxx(float aspect) { return std::fabs(aspect - kBase) <= 0.01f * kBase; }

bool odin_take_near_base(float aspect, bool* out);
void odin_compare_near_base(float aspect, bool cxx);

inline bool near_base(float aspect) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_near_base(aspect, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = near_base_cxx(aspect);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_near_base(aspect, cxx);
    return cxx;
}

inline bool gamepad_target_cxx(uint32_t width, uint32_t height) {
    for (uint32_t w = 854, h = 480; w >= 32; w >>= 1, h >>= 1)
        if ((width == w || width == w + 1) && height == h) return true;
    return false;
}

bool odin_take_gamepad_target(uint32_t width, uint32_t height, bool* out);
void odin_compare_gamepad_target(uint32_t width, uint32_t height, bool cxx);

inline bool gamepad_target(uint32_t width, uint32_t height) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_gamepad_target(width, height, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = gamepad_target_cxx(width, height);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_gamepad_target(width, height, cxx);
    return cxx;
}

inline bool near_px(float value, float size) { return std::fabs(value - size) <= 1.0f; }

inline bool framebuffer_ortho_cxx(float top, float bottom, float left, float right);

inline void factors_cxx(float aspect, float& kx, float& ky) {
    kx = aspect >= kBase ? aspect / kBase : 1.0f;
    ky = aspect >= kBase ? 1.0f : kBase / aspect;
}

bool odin_take_factors(float aspect, float* kx, float* ky);
void odin_compare_factors(float aspect, float cxx_kx, float cxx_ky);

inline void factors(float aspect, float& kx, float& ky) {
    NSMBU_IF_ODIN(env::odin_bodies_on() && odin_take_factors(aspect, &kx, &ky))
        return;
    env::odin_only_note_fallback();
    factors_cxx(aspect, kx, ky);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_factors(aspect, kx, ky);
}

struct Ortho {
    float top, bottom, left, right;
};

bool odin_take_expand_ortho(float top, float bottom, float left, float right, float aspect, Ortho* out);
void odin_compare_expand_ortho(float top, float bottom, float left, float right, float aspect, const Ortho& cxx);

inline Ortho expand_ortho_cxx(float top, float bottom, float left, float right, float aspect) {
    Ortho o{top, bottom, left, right};
    float w = right - left, h = top - bottom;
    float aw = std::fabs(w), ah = std::fabs(h);
    if (!(aw > 1.0f && ah > 1.0f)) return o;
    if (framebuffer_ortho_cxx(top, bottom, left, right)) return o;
    if (std::fabs(aw / ah - kBase) > 0.01f * kBase) return o;
    if (std::min(aw, ah) < kMinScreen) return o;
    float kx, ky;
    factors_cxx(aspect, kx, ky);
    if (kx == 1.0f && ky == 1.0f) return o;
    float cx = (left + right) * 0.5f, cy = (top + bottom) * 0.5f;
    o.left = cx + (left - cx) * kx;
    o.right = cx + (right - cx) * kx;
    o.top = cy + (top - cy) * ky;
    o.bottom = cy + (bottom - cy) * ky;
    return o;
}

inline Ortho expand_ortho(float top, float bottom, float left, float right, float aspect) {
    Ortho odin{};
    NSMBU_IF_ODIN(env::odin_bodies_on() && odin_take_expand_ortho(top, bottom, left, right, aspect, &odin))
        return odin;
    env::odin_only_note_fallback();
    const Ortho cxx = expand_ortho_cxx(top, bottom, left, right, aspect);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_expand_ortho(top, bottom, left, right, aspect, cxx);
    return cxx;
}

struct Persp {
    float fovy, aspect;
};

bool odin_take_expand_perspective(float fovy, float aspect, float requested, Persp* out);
void odin_compare_expand_perspective(float fovy, float aspect, float requested, const Persp& cxx);

inline Persp expand_perspective_cxx(float fovy, float aspect, float requested) {
    Persp p{fovy, aspect};
    if (!(fovy > 0.0f) || !near_base_cxx(aspect)) return p;
    float kx, ky;
    factors_cxx(requested, kx, ky);
    (void)kx;
    if (ky != 1.0f) p.fovy = 2.0f * std::atan(std::tan(fovy * 0.5f) * ky);
    p.aspect = requested;
    return p;
}

inline Persp expand_perspective(float fovy, float aspect, float requested) {
    Persp odin{};
    NSMBU_IF_ODIN(env::odin_bodies_on() && odin_take_expand_perspective(fovy, aspect, requested, &odin))
        return odin;
    env::odin_only_note_fallback();
    const Persp cxx = expand_perspective_cxx(fovy, aspect, requested);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_expand_perspective(fovy, aspect, requested, cxx);
    return cxx;
}

bool odin_take_fullscreen_quad(const float* values, size_t count, float width, float height, bool* out);
void odin_compare_fullscreen_quad(const float* values, size_t count, float width, float height, bool cxx);

inline bool fullscreen_quad_cxx(const float* values, size_t count, float width, float height) {
    if (!values || count < 4 || !(width >= 32.0f && height >= 32.0f)) return false;
    bool wide = false;
    bool inset = false;
    auto rect = [](float w, float h, float x, float y) {
        if (!(w > 32.0f && h > 16.0f && w < 4000.0f && h < 2000.0f)) return false;
        if (std::fabs(x) > 2500.0f || std::fabs(y) > 2500.0f) return false;
        if (w <= 255.0f && h <= 255.0f && x >= 0.0f && y >= 0.0f && x <= 255.0f && y <= 255.0f) return false;
        return true;
    };
    for (size_t i = 0; i + 3 < count; i += 4) {
        if (!rect(values[i], values[i + 1], values[i + 2], values[i + 3])) continue;
        if (values[i] >= width * 0.85f && values[i + 1] >= 64.0f) wide = true;
        else inset = true;
    }
    if (count >= 6 && std::fabs(values[0] - width) < 8.0f && std::fabs(values[1]) < 1.0f && std::fabs(values[4]) < 1.0f &&
        std::fabs(values[5] - height) < 8.0f)
        wide = true;
    return wide && !inset;
}

inline bool fullscreen_quad(const float* values, size_t count, float width, float height) {
    bool odin = false;
    NSMBU_IF_ODIN(env::odin_bodies_on() && odin_take_fullscreen_quad(values, count, width, height, &odin))
        return odin;
    env::odin_only_note_fallback();
    const bool cxx = fullscreen_quad_cxx(values, count, width, height);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_fullscreen_quad(values, count, width, height, cxx);
    return cxx;
}

bool odin_take_framebuffer_ortho(float top, float bottom, float left, float right, bool* out);
void odin_compare_framebuffer_ortho(float top, float bottom, float left, float right, bool cxx);
inline bool framebuffer_ortho_cxx(float top, float bottom, float left, float right) {
    float w = std::fabs(right - left), h = std::fabs(top - bottom);
    if (near_px(w, 1280.0f) && near_px(h, 720.0f)) return true;
    if (near_px(w, 640.0f) && near_px(h, 360.0f)) return true;
    if ((near_px(w, 854.0f) || near_px(w, 855.0f)) && near_px(h, 480.0f)) return true;
    if ((near_px(w, 427.0f) || near_px(w, 428.0f)) && near_px(h, 240.0f)) return true;
    return false;
}
inline bool framebuffer_ortho(float top, float bottom, float left, float right) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_framebuffer_ortho(top, bottom, left, right, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = framebuffer_ortho_cxx(top, bottom, left, right);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_framebuffer_ortho(top, bottom, left, right, cxx);
    return cxx;
}

bool odin_take_screen_ortho_scale(const float* values, size_t count, float width, float height, bool* out);
void odin_compare_screen_ortho_scale(const float* values, size_t count, float width, float height, bool cxx);
inline bool screen_ortho_scale_cxx(const float* values, size_t count, float width, float height) {
    if (!values || !(width >= 32.0f && height >= 32.0f) || count < 8) return false;
    float sx = 2.0f / width, sy = 2.0f / height;
    float tx = 0.02f * sx;
    for (size_t i = 0; i + 6 < count; ++i) {
        if (std::fabs(values[i + 1]) > tx || std::fabs(values[i + 4]) > tx) continue;
        float zx = values[i] / sx;
        float zy = std::fabs(values[i + 5]) / sy;
        if (zx < 0.2f || zx > 5.0f) continue;
        if (std::fabs(zx - zy) <= 0.02f * zx) return true;
    }
    return false;
}
inline bool screen_ortho_scale(const float* values, size_t count, float width, float height) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_screen_ortho_scale(values, count, width, height, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = screen_ortho_scale_cxx(values, count, width, height);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_screen_ortho_scale(values, count, width, height, cxx);
    return cxx;
}

bool odin_take_screen_ortho_ranges(const float* base, const uint32_t* begin, const uint32_t* end, size_t count,
                                   float width, float height, bool* out);
void odin_compare_screen_ortho_ranges(const float* base, const uint32_t* begin, const uint32_t* end, size_t count,
                                      float width, float height, bool cxx);
inline bool screen_ortho_ranges_cxx(const float* base, const uint32_t* begin, const uint32_t* end, size_t count,
                                    float width, float height) {
    if (!base || !begin || !end || !count) return false;
    uint32_t order[64];
    size_t n = count > 64 ? 64 : count;
    for (size_t i = 0; i < n; ++i) order[i] = uint32_t(i);
    std::sort(order, order + n, [&](uint32_t a, uint32_t b) { return begin[a] < begin[b]; });
    uint32_t start = begin[order[0]], stop = end[order[0]];
    auto hit = [&](uint32_t a, uint32_t b) {
        return b > a && screen_ortho_scale_cxx(base + a, b - a, width, height);
    };
    for (size_t i = 1; i < n; ++i) {
        uint32_t next = begin[order[i]], next_end = end[order[i]];
        if (next <= stop) stop = std::max(stop, next_end);
        else {
            if (hit(start, stop)) return true;
            start = next;
            stop = next_end;
        }
    }
    return hit(start, stop);
}
inline bool screen_ortho_ranges(const float* base, const uint32_t* begin, const uint32_t* end, size_t count, float width,
                                float height) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_screen_ortho_ranges(base, begin, end, count, width, height, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = screen_ortho_ranges_cxx(base, begin, end, count, width, height);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_screen_ortho_ranges(base, begin, end, count, width, height, cxx);
    return cxx;
}

struct OrthoPlace {
    float x, y, w, h;
    float pad_x, pad_y, scale_x, scale_y;
};

bool odin_take_cover_min(float value, uint32_t limit, uint32_t* out);
void odin_compare_cover_min(float value, uint32_t limit, uint32_t cxx);
inline uint32_t cover_min_cxx(float value, uint32_t limit) {
    return uint32_t(std::clamp(std::floor(double(value) + 1e-3), 0.0, double(limit)));
}
inline uint32_t cover_min(float value, uint32_t limit) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint32_t odin = 0;
        if (odin_take_cover_min(value, limit, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const uint32_t cxx = cover_min_cxx(value, limit);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_cover_min(value, limit, cxx);
    return cxx;
}

bool odin_take_cover_max(float value, uint32_t limit, uint32_t* out);
void odin_compare_cover_max(float value, uint32_t limit, uint32_t cxx);
inline uint32_t cover_max_cxx(float value, uint32_t limit) {
    return uint32_t(std::clamp(std::ceil(double(value) - 1e-3), 0.0, double(limit)));
}
inline uint32_t cover_max(float value, uint32_t limit) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint32_t odin = 0;
        if (odin_take_cover_max(value, limit, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const uint32_t cxx = cover_max_cxx(value, limit);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_cover_max(value, limit, cxx);
    return cxx;
}

bool odin_take_center_framebuffer(bool wide_target, bool screen_ortho, bool cover, bool* out);
void odin_compare_center_framebuffer(bool wide_target, bool screen_ortho, bool cover, bool cxx);
inline bool center_framebuffer_draw_cxx(bool wide_target, bool screen_ortho, bool cover) {
    return wide_target && screen_ortho && !cover;
}
inline bool center_framebuffer_draw(bool wide_target, bool screen_ortho, bool cover) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_center_framebuffer(wide_target, screen_ortho, cover, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = center_framebuffer_draw_cxx(wide_target, screen_ortho, cover);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_center_framebuffer(wide_target, screen_ortho, cover, cxx);
    return cxx;
}

bool odin_take_scale_guest(const float* values, size_t count, float guest_w, float guest_h, float kx, float ky,
                           float* out);
void odin_compare_scale_guest(const float* original, size_t count, float guest_w, float guest_h, float kx, float ky,
                              const float* cxx);
inline void scale_guest_ortho_cxx(float* values, size_t count, float guest_w, float guest_h, float kx, float ky) {
    if (!values || count == 0 || !(guest_w >= 32.0f && guest_h >= 32.0f)) return;
    if (kx == 1.0f && ky == 1.0f) return;
    float sx = 2.0f / guest_w, sy = 2.0f / guest_h;
    float ax = 2.0f / (guest_w * kx), ay = 2.0f / (guest_h * ky);
    float tx = 0.02f * sx, ty = 0.02f * sy;
    for (size_t i = 0; i < count; ++i) {
        float v = values[i];
        float a = std::fabs(v);
        if (std::fabs(a - sx) <= tx && std::fabs(a - ax) > tx) values[i] = v / kx;
        else if (std::fabs(a - sy) <= ty && std::fabs(a - ay) > ty) values[i] = v / ky;
    }
}
inline void scale_guest_ortho(float* values, size_t count, float guest_w, float guest_h, float kx, float ky) {
    NSMBU_IF_ODIN(env::odin_bodies_on() && values && count && count <= static_cast<size_t>(INT_MAX)) {
        std::vector<float> odin(count);
        if (odin_take_scale_guest(values, count, guest_w, guest_h, kx, ky, odin.data())) {
            std::copy(odin.begin(), odin.end(), values);
            return;
        }
    }
    env::odin_only_note_fallback();
    std::vector<float> original;
    NSMBU_IF_ODIN(env::odin_compare_on() && values && count)
        original.assign(values, values + count);
    scale_guest_ortho_cxx(values, count, guest_w, guest_h, kx, ky);
    NSMBU_IF_ODIN(env::odin_compare_on() && !original.empty())
        odin_compare_scale_guest(original.data(), original.size(), guest_w, guest_h, kx, ky, values);
}

bool odin_take_place_ortho(float xo, float xs, float yo, float ys, float extent_w, float extent_h, float logical_w,
                           float logical_h, float sx, float sy, float ax, float ay, bool center, OrthoPlace* out);
void odin_compare_place_ortho(float xo, float xs, float yo, float ys, float extent_w, float extent_h, float logical_w,
                              float logical_h, float sx, float sy, float ax, float ay, bool center, const OrthoPlace& cxx);
inline OrthoPlace place_ortho_cxx(float xo, float xs, float yo, float ys, float extent_w, float extent_h,
                                  float logical_w, float logical_h, float sx, float sy, float ax, float ay, bool center) {
    float scale_x = center && ax > 0.0f ? sx / ax : sx;
    float scale_y = center && ay > 0.0f ? sy / ay : sy;
    float pad_x = center ? (extent_w - logical_w * scale_x) * 0.5f : 0.0f;
    float pad_y = center ? (extent_h - logical_h * scale_y) * 0.5f : 0.0f;
    return {pad_x + (xo - xs) * scale_x, pad_y + (yo - ys) * scale_y, xs * 2.0f * scale_x, ys * 2.0f * scale_y,
            pad_x, pad_y, scale_x, scale_y};
}
inline OrthoPlace place_ortho(float xo, float xs, float yo, float ys, float extent_w, float extent_h, float logical_w,
                               float logical_h, float sx, float sy, float ax, float ay, bool center) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        OrthoPlace odin{};
        if (odin_take_place_ortho(xo, xs, yo, ys, extent_w, extent_h, logical_w, logical_h, sx, sy, ax, ay, center,
                                  &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const OrthoPlace cxx =
        place_ortho_cxx(xo, xs, yo, ys, extent_w, extent_h, logical_w, logical_h, sx, sy, ax, ay, center);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_place_ortho(xo, xs, yo, ys, extent_w, extent_h, logical_w, logical_h, sx, sy, ax, ay, center, cxx);
    return cxx;
}
}
