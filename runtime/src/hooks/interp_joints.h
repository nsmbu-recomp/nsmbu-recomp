#pragma once
#include <cstdint>
#include <cstring>
#include <utility>

#include "hooks/interp_pacing.h"

namespace interp::joints {

constexpr uint32_t kWords = 12;
constexpr float kCutDist = 400.f;

inline bool stale_cxx(bool hidden, const uint32_t* rec, const uint32_t* before) {
    return hidden && (!before || std::memcmp(rec, before, 4 * kWords) == 0);
}

bool odin_take_stale(bool hidden, const uint32_t* rec, const uint32_t* before, bool* out);
void odin_compare_stale(bool hidden, const uint32_t* rec, const uint32_t* before, bool cxx);

inline bool stale(bool hidden, const uint32_t* rec, const uint32_t* before) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_stale(hidden, rec, before, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = stale_cxx(hidden, rec, before);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_stale(hidden, rec, before, cxx);
    return cxx;
}

inline float word_f_cxx(uint32_t w) {
    w = __builtin_bswap32(w);
    float f;
    std::memcpy(&f, &w, 4);
    return f;
}

bool odin_take_word_f(uint32_t w, float* out);
void odin_compare_word_f(uint32_t w, float cxx);

inline float word_f(uint32_t w) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        float odin = 0.f;
        if (odin_take_word_f(w, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const float cxx = word_f_cxx(w);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_word_f(w, cxx);
    return cxx;
}
inline uint32_t f_word_cxx(float f) {
    uint32_t w;
    std::memcpy(&w, &f, 4);
    return __builtin_bswap32(w);
}

bool odin_take_f_word(float f, uint32_t* out);
void odin_compare_f_word(float f, uint32_t cxx);

inline uint32_t f_word(float f) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint32_t odin = 0;
        if (odin_take_f_word(f, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const uint32_t cxx = f_word_cxx(f);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_f_word(f, cxx);
    return cxx;
}

struct Result {
    bool cut = false;
    uint32_t cut_joint = 0;
    uint32_t shown = 0;
};

using BlendFn = void (*)(const float* a, const float* b, float* out, float t, void* ctx);

bool odin_take_blend(const uint32_t* prev, const uint32_t* cur, const uint8_t* stale_flags, uint32_t n, float cut_dist,
                     float t, uint32_t* out, BlendFn blend, void* ctx, bool* cut, uint32_t* cut_joint, uint32_t* shown);
void odin_compare_blend(const uint32_t* prev, const uint32_t* cur, const uint8_t* stale_flags, uint32_t n,
                        float cut_dist, float t, const uint32_t* cxx_out, BlendFn blend, void* ctx, const Result& cxx);

template <class Blend>
Result blend_cxx(const uint32_t* prev, const uint32_t* cur, const uint8_t* stale_flags, uint32_t n, float cut_dist,
                 float t, uint32_t* out, Blend&& blend_mtx) {
    Result r;
    for (uint32_t m = 0; m < n; m++) {
        const uint32_t* pa = prev + kWords * m;
        const uint32_t* pb = cur + kWords * m;
        uint32_t* po = out + kWords * m;
        const bool moved = std::memcmp(pa, pb, 4 * kWords) != 0;
        if (!moved || (stale_flags && stale_flags[m])) {
            if (moved) r.shown++;
            std::memcpy(po, pb, 4 * kWords);
            continue;
        }
        float a[kWords], b[kWords], o[kWords];
        for (uint32_t k = 0; k < kWords; k++) {
            a[k] = word_f(pa[k]);
            b[k] = word_f(pb[k]);
        }
        const float dx = a[3] - b[3], dy = a[7] - b[7], dz = a[11] - b[11];
        if (!(dx * dx + dy * dy + dz * dz <= cut_dist * cut_dist)) {
            r.cut = true;
            r.cut_joint = m;
            return r;
        }
        blend_mtx(a, b, o, t);
        for (uint32_t k = 0; k < kWords; k++) po[k] = f_word(o[k]);
    }
    return r;
}

template <class Blend>
Result blend(const uint32_t* prev, const uint32_t* cur, const uint8_t* stale_flags, uint32_t n, float cut_dist, float t,
             uint32_t* out, Blend&& blend_mtx) {
    auto call = [&](const float* a, const float* b, float* o, float blend_t) { blend_mtx(a, b, o, blend_t); };
    using Call = decltype(call);
    BlendFn thunk = [](const float* a, const float* b, float* o, float blend_t, void* ctx) {
        (*static_cast<Call*>(ctx))(a, b, o, blend_t);
    };
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool cut = false;
        uint32_t cut_joint = 0;
        uint32_t shown = 0;
        if (odin_take_blend(prev, cur, stale_flags, n, cut_dist, t, out, thunk, &call, &cut, &cut_joint, &shown))
            return Result{cut, cut_joint, shown};
    }
    env::odin_only_note_fallback();
    const Result cxx = blend_cxx(prev, cur, stale_flags, n, cut_dist, t, out, std::forward<Blend>(blend_mtx));
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_blend(prev, cur, stale_flags, n, cut_dist, t, out, thunk, &call, cxx);
    return cxx;
}

inline void blend_mtx_cxx(const float* a, const float* b, float* out, float t) {
    for (int k = 0; k < 12; k++) out[k] = pacing::lerp_f_cxx(a[k], b[k], t);
}

bool odin_take_blend_mtx(const float* a, const float* b, float* out, float t);
void odin_compare_blend_mtx(const float* a, const float* b, const float* cxx, float t);

inline void blend_mtx(const float* a, const float* b, float* out, float t) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        if (odin_take_blend_mtx(a, b, out, t))
            return;
    }
    env::odin_only_note_fallback();
    float cxx[12];
    blend_mtx_cxx(a, b, cxx, t);
    for (int k = 0; k < 12; k++) out[k] = cxx[k];
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_blend_mtx(a, b, cxx, t);
}

}
