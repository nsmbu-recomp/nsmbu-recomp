#include "core/odin_log.h"
#include "hooks/interp_joints.h"

#include <cmath>
#include <cstdint>
#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" bool joints_stale(bool hidden, const uint32_t* rec, const uint32_t* before);
extern "C" float joints_word_f(uint32_t w);
extern "C" uint32_t joints_f_word(float f);
extern "C" void joints_blend_mtx(const float* a, const float* b, float* out, float t);
extern "C" void joints_blend(const uint32_t* prev, const uint32_t* cur, const uint8_t* stale_flags, uint32_t n,
                             float cut_dist, float t, uint32_t* out, interp::joints::BlendFn blend, void* ctx,
                             bool* cut, uint32_t* cut_joint, uint32_t* shown);
#endif

namespace {

bool floats_agree(float cxx, float odin) {
    if (std::isnan(cxx) && std::isnan(odin))
        return true;
    if (std::isinf(cxx) && std::isinf(odin))
        return (cxx > 0.f) == (odin > 0.f);
    return std::fabs(cxx - odin) <= 1e-5f;
}

} // namespace

bool interp::joints::odin_take_stale(bool hidden, const uint32_t* rec, const uint32_t* before, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("stale");
    *out = joints_stale(hidden, rec, before);
    return true;
#else
    (void)hidden;
    (void)rec;
    (void)before;
    (void)out;
    return false;
#endif
}

void interp::joints::odin_compare_stale(bool hidden, const uint32_t* rec, const uint32_t* before, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = joints_stale(hidden, rec, before);
    if (cxx != odin)
        log_msg("[odin] DIFFER stale hidden=%d rec=%p before=%p cpp=%d odin=%d", (int)hidden, rec, before, (int)cxx,
                (int)odin);
#else
    (void)hidden;
    (void)rec;
    (void)before;
    (void)cxx;
#endif
}

bool interp::joints::odin_take_word_f(uint32_t w, float* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("word_f");
    *out = joints_word_f(w);
    return true;
#else
    (void)w;
    (void)out;
    return false;
#endif
}

void interp::joints::odin_compare_word_f(uint32_t w, float cxx) {
#if NSMBU_HAS_ODIN
    const float odin = joints_word_f(w);
    if (!floats_agree(cxx, odin))
        log_msg("[odin] DIFFER word_f w=%08x cpp=%g odin=%g", w, cxx, odin);
#else
    (void)w;
    (void)cxx;
#endif
}

bool interp::joints::odin_take_f_word(float f, uint32_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("f_word");
    *out = joints_f_word(f);
    return true;
#else
    (void)f;
    (void)out;
    return false;
#endif
}

void interp::joints::odin_compare_f_word(float f, uint32_t cxx) {
#if NSMBU_HAS_ODIN
    const uint32_t odin = joints_f_word(f);
    if (cxx != odin)
        log_msg("[odin] DIFFER f_word f=%g cpp=%08x odin=%08x", f, cxx, odin);
#else
    (void)f;
    (void)cxx;
#endif
}

bool interp::joints::odin_take_blend_mtx(const float* a, const float* b, float* out, float t) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("blend_mtx");
    joints_blend_mtx(a, b, out, t);
    return true;
#else
    (void)a;
    (void)b;
    (void)out;
    (void)t;
    return false;
#endif
}

bool interp::joints::odin_take_blend(const uint32_t* prev, const uint32_t* cur, const uint8_t* stale_flags, uint32_t n,
                                     float cut_dist, float t, uint32_t* out, BlendFn blend, void* ctx, bool* cut,
                                     uint32_t* cut_joint, uint32_t* shown) {
#if NSMBU_HAS_ODIN
    if (!cut || !cut_joint || !shown)
        return false;
    odin_only_log("blend");
    joints_blend(prev, cur, stale_flags, n, cut_dist, t, out, blend, ctx, cut, cut_joint, shown);
    return true;
#else
    (void)prev;
    (void)cur;
    (void)stale_flags;
    (void)n;
    (void)cut_dist;
    (void)t;
    (void)out;
    (void)blend;
    (void)ctx;
    (void)cut;
    (void)cut_joint;
    (void)shown;
    return false;
#endif
}

void interp::joints::odin_compare_blend(const uint32_t* prev, const uint32_t* cur, const uint8_t* stale_flags,
                                        uint32_t n, float cut_dist, float t, const uint32_t* cxx_out, BlendFn blend,
                                        void* ctx, const Result& cxx) {
#if NSMBU_HAS_ODIN
    bool odin_cut = false;
    uint32_t odin_cut_joint = 0;
    uint32_t odin_shown = 0;
    std::vector<uint32_t> odin_out(static_cast<size_t>(n) * kWords);
    joints_blend(prev, cur, stale_flags, n, cut_dist, t, odin_out.data(), blend, ctx, &odin_cut, &odin_cut_joint,
                 &odin_shown);
    if (cxx.cut != odin_cut || cxx.cut_joint != odin_cut_joint || cxx.shown != odin_shown) {
        log_msg("[odin] DIFFER blend n=%u t=%g cut=%d/%d joint=%u/%u shown=%u/%u word=%d cpp=%08x odin=%08x", n, t,
                (int)cxx.cut, (int)odin_cut, cxx.cut_joint, odin_cut_joint, cxx.shown, odin_shown, -1, 0u, 0u);
        return;
    }
    size_t words = 0;
    if (cxx.cut) {
        if (cxx.cut_joint != odin_cut_joint)
            return;
        words = static_cast<size_t>(cxx.cut_joint) * kWords;
    } else {
        words = static_cast<size_t>(n) * kWords;
    }
    for (size_t i = 0; i < words; i++) {
        if (cxx_out[i] != odin_out[i]) {
            log_msg("[odin] DIFFER blend n=%u t=%g cut=%d/%d joint=%u/%u shown=%u/%u word=%d cpp=%08x odin=%08x", n,
                    t, (int)cxx.cut, (int)odin_cut, cxx.cut_joint, odin_cut_joint, cxx.shown, odin_shown, (int)i,
                    cxx_out[i], odin_out[i]);
            return;
        }
    }
#else
    (void)prev;
    (void)cur;
    (void)stale_flags;
    (void)n;
    (void)cut_dist;
    (void)t;
    (void)cxx_out;
    (void)blend;
    (void)ctx;
    (void)cxx;
#endif
}

void interp::joints::odin_compare_blend_mtx(const float* a, const float* b, const float* cxx, float t) {
#if NSMBU_HAS_ODIN
    float odin[12];
    joints_blend_mtx(a, b, odin, t);
    for (int k = 0; k < 12; k++) {
        if (!floats_agree(cxx[k], odin[k])) {
            log_msg("[odin] DIFFER blend_mtx k=%d t=%g cpp=%g odin=%g", k, t, cxx[k], odin[k]);
            return;
        }
    }
#else
    (void)a;
    (void)b;
    (void)cxx;
    (void)t;
#endif
}