// Cheaper window composition. NSMBU_VK_PRESENT_TRIM=0 turns it off. The default mask is
// the plain picture shader, no clear when opaque quads cover the window, and skipping a
// quad a later opaque quad covers. Pixel centres follow the same boxes the draw loop uses.
#pragma once
#include "core/env.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace gfxvk::present_trim {
enum : uint32_t { kShader = 1, kClear = 4, kHidden = 8 };
uint32_t mask();
inline bool shader() { return mask() & kShader; }
inline bool clear() { return mask() & kClear; }
inline bool hidden() { return mask() & kHidden; }
const char* plain_fragment_source();
bool odin_take_plain_params(int aa, float sharp, float foot, bool* out);
void odin_compare_plain_params(int aa, float sharp, float foot, bool cxx);
inline bool plain_params_cxx(int aa, float sharp, float foot) {
    return !aa && sharp <= 1.0f && foot <= 1.25f;
}
inline bool plain_params(int aa, float sharp, float foot) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_plain_params(aa, sharp, foot, &odin)) return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = plain_params_cxx(aa, sharp, foot);
    NSMBU_IF_ODIN(env::odin_compare_on()) odin_compare_plain_params(aa, sharp, foot, cxx);
    return cxx;
}

struct Rect { int x0, y0, x1, y1; };
bool odin_take_pixels(float x, float y, float w, float h, const Rect& scissor, Rect* out);
void odin_compare_pixels(float x, float y, float w, float h, const Rect& scissor, const Rect& cxx);
inline Rect pixels_cxx(float x, float y, float w, float h, const Rect& scissor) {
    constexpr float e = 1e-3f;
    if (!(w > 0) || !(h > 0) || !std::isfinite(x + y + w + h)) return {0, 0, 0, 0};
    Rect r{int(std::floor(x - 0.5f + e)) + 1, int(std::floor(y - 0.5f + e)) + 1, int(std::ceil(x + w - 0.5f - e)),
           int(std::ceil(y + h - 0.5f - e))};
    r.x0 = std::max(r.x0, scissor.x0);
    r.y0 = std::max(r.y0, scissor.y0);
    r.x1 = std::min(r.x1, scissor.x1);
    r.y1 = std::min(r.y1, scissor.y1);
    if (r.x1 <= r.x0 || r.y1 <= r.y0) return {0, 0, 0, 0};
    return r;
}
inline Rect pixels(float x, float y, float w, float h, const Rect& scissor) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        Rect odin{};
        if (odin_take_pixels(x, y, w, h, scissor, &odin)) return odin;
    }
    env::odin_only_note_fallback();
    const Rect cxx = pixels_cxx(x, y, w, h, scissor);
    NSMBU_IF_ODIN(env::odin_compare_on()) odin_compare_pixels(x, y, w, h, scissor, cxx);
    return cxx;
}
bool odin_take_outer_pixels(float x, float y, float w, float h, const Rect& scissor, Rect* out);
void odin_compare_outer_pixels(float x, float y, float w, float h, const Rect& scissor, const Rect& cxx);
inline Rect outer_pixels_cxx(float x, float y, float w, float h, const Rect& scissor) {
    if (!(w > 0) || !(h > 0) || !std::isfinite(x + y + w + h)) return {0, 0, 0, 0};
    Rect r{int(std::floor(x)) - 1, int(std::floor(y)) - 1, int(std::ceil(x + w)) + 1, int(std::ceil(y + h)) + 1};
    r.x0 = std::max(r.x0, scissor.x0);
    r.y0 = std::max(r.y0, scissor.y0);
    r.x1 = std::min(r.x1, scissor.x1);
    r.y1 = std::min(r.y1, scissor.y1);
    if (r.x1 <= r.x0 || r.y1 <= r.y0) return {0, 0, 0, 0};
    return r;
}
inline Rect outer_pixels(float x, float y, float w, float h, const Rect& scissor) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        Rect odin{};
        if (odin_take_outer_pixels(x, y, w, h, scissor, &odin)) return odin;
    }
    env::odin_only_note_fallback();
    const Rect cxx = outer_pixels_cxx(x, y, w, h, scissor);
    NSMBU_IF_ODIN(env::odin_compare_on()) odin_compare_outer_pixels(x, y, w, h, scissor, cxx);
    return cxx;
}
bool odin_take_covers(const std::vector<Rect>& opaque, const Rect& region, bool* out);
void odin_compare_covers(const std::vector<Rect>& opaque, const Rect& region, bool cxx);
inline bool covers_cxx(const std::vector<Rect>& opaque, const Rect& region) {
    if (region.x1 <= region.x0 || region.y1 <= region.y0) return true;
    if (opaque.empty()) return false;
    std::vector<int> xs{region.x0, region.x1}, ys{region.y0, region.y1};
    for (const auto& r : opaque) {
        if (r.x1 <= r.x0 || r.y1 <= r.y0) continue;
        xs.push_back(std::clamp(r.x0, region.x0, region.x1));
        xs.push_back(std::clamp(r.x1, region.x0, region.x1));
        ys.push_back(std::clamp(r.y0, region.y0, region.y1));
        ys.push_back(std::clamp(r.y1, region.y0, region.y1));
    }
    std::sort(xs.begin(), xs.end());
    xs.erase(std::unique(xs.begin(), xs.end()), xs.end());
    std::sort(ys.begin(), ys.end());
    ys.erase(std::unique(ys.begin(), ys.end()), ys.end());
    for (size_t j = 0; j + 1 < ys.size(); ++j)
        for (size_t i = 0; i + 1 < xs.size(); ++i) {
            const int x = xs[i], y = ys[j];
            bool in = false;
            for (const auto& r : opaque)
                if (x >= r.x0 && x < r.x1 && y >= r.y0 && y < r.y1) { in = true; break; }
            if (!in) return false;
        }
    return true;
}
inline bool covers(const std::vector<Rect>& opaque, const Rect& region) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_covers(opaque, region, &odin)) return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = covers_cxx(opaque, region);
    NSMBU_IF_ODIN(env::odin_compare_on()) odin_compare_covers(opaque, region, cxx);
    return cxx;
}
inline bool covers(const std::vector<Rect>& opaque, uint32_t width, uint32_t height) {
    if (!width || !height) return false;
    return covers(opaque, Rect{0, 0, int(width), int(height)});
}
}  // namespace gfxvk::present_trim
