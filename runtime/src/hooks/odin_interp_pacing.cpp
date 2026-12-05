#include "core/odin_log.h"
#include "hooks/interp_pacing.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" bool interp_even_pacing_enabled(bool android, const char* env_value);
extern "C" int64_t interp_present_period_ns(int present_cap);
extern "C" int interp_pace_fps(int output, bool blend, bool fast_forward);
extern "C" bool interp_wants_holds(bool uncapped, bool shed, bool blend, bool unlocked, bool rate_on, int paced_fps);
extern "C" int64_t interp_keep_window(int64_t step, int64_t frame, bool one_frame);
extern "C" bool interp_wait_after_drop(bool one_frame);
extern "C" int64_t interp_one_frame_budget(int64_t step, int64_t frame);
#endif

bool interp::pacing::odin_take_even_pacing_enabled(bool android, const char* env_value, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("even_pacing_enabled");
    *out = interp_even_pacing_enabled(android, env_value);
    return true;
#else
    (void)android;
    (void)env_value;
    (void)out;
    return false;
#endif
}

bool interp::pacing::odin_take_present_period_ns(int present_cap, int64_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("present_period_ns");
    *out = interp_present_period_ns(present_cap);
    return true;
#else
    (void)present_cap;
    (void)out;
    return false;
#endif
}

bool interp::pacing::odin_take_pace_fps(int output, bool blend, bool fast_forward, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("pace_fps");
    *out = interp_pace_fps(output, blend, fast_forward);
    return true;
#else
    (void)output;
    (void)blend;
    (void)fast_forward;
    (void)out;
    return false;
#endif
}

bool interp::pacing::odin_take_wants_holds(bool uncapped, bool shed, bool blend, bool unlocked, bool rate_on,
                                           int paced_fps, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("wants_holds");
    *out = interp_wants_holds(uncapped, shed, blend, unlocked, rate_on, paced_fps);
    return true;
#else
    (void)uncapped;
    (void)shed;
    (void)blend;
    (void)unlocked;
    (void)rate_on;
    (void)paced_fps;
    (void)out;
    return false;
#endif
}

bool interp::pacing::odin_take_keep_window(int64_t step, int64_t frame, bool one_frame, int64_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("keep_window");
    *out = interp_keep_window(step, frame, one_frame);
    return true;
#else
    (void)step;
    (void)frame;
    (void)one_frame;
    (void)out;
    return false;
#endif
}

bool interp::pacing::odin_take_wait_after_drop(bool one_frame, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("wait_after_drop");
    *out = interp_wait_after_drop(one_frame);
    return true;
#else
    (void)one_frame;
    (void)out;
    return false;
#endif
}

bool interp::pacing::odin_take_one_frame_budget(int64_t step, int64_t frame, int64_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("one_frame_budget");
    *out = interp_one_frame_budget(step, frame);
    return true;
#else
    (void)step;
    (void)frame;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_even_pacing_enabled(bool android, const char* env_value, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = interp_even_pacing_enabled(android, env_value);
    if (odin != cxx)
        log_msg("[odin] DIFFER even_pacing_enabled android=%d env=%s cpp=%d odin=%d", (int)android,
                env_value ? env_value : "(null)", (int)cxx, (int)odin);
#else
    (void)android;
    (void)env_value;
    (void)cxx;
#endif
}

void interp::pacing::odin_compare_present_period_ns(int present_cap, int64_t cxx) {
#if NSMBU_HAS_ODIN
    const int64_t odin = interp_present_period_ns(present_cap);
    if (odin != cxx)
        log_msg("[odin] DIFFER present_period_ns cap=%d cpp=%lld odin=%lld", present_cap, (long long)cxx,
                (long long)odin);
#else
    (void)present_cap;
    (void)cxx;
#endif
}

void interp::pacing::odin_compare_pace_fps(int output, bool blend, bool fast_forward, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = interp_pace_fps(output, blend, fast_forward);
    if (odin != cxx)
        log_msg("[odin] DIFFER pace_fps output=%d blend=%d fast_forward=%d cpp=%d odin=%d", output, (int)blend,
                (int)fast_forward, cxx, odin);
#else
    (void)output;
    (void)blend;
    (void)fast_forward;
    (void)cxx;
#endif
}

void interp::pacing::odin_compare_wants_holds(bool uncapped, bool shed, bool blend, bool unlocked, bool rate_on,
                                              int paced_fps, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = interp_wants_holds(uncapped, shed, blend, unlocked, rate_on, paced_fps);
    if (odin != cxx)
        log_msg("[odin] DIFFER wants_holds uncapped=%d shed=%d blend=%d unlocked=%d rate_on=%d paced_fps=%d cpp=%d odin=%d",
                (int)uncapped, (int)shed, (int)blend, (int)unlocked, (int)rate_on, paced_fps, (int)cxx, (int)odin);
#else
    (void)uncapped;
    (void)shed;
    (void)blend;
    (void)unlocked;
    (void)rate_on;
    (void)paced_fps;
    (void)cxx;
#endif
}

void interp::pacing::odin_compare_keep_window(int64_t step, int64_t frame, bool one_frame, int64_t cxx) {
#if NSMBU_HAS_ODIN
    const int64_t odin = interp_keep_window(step, frame, one_frame);
    if (odin != cxx)
        log_msg("[odin] DIFFER keep_window step=%lld frame=%lld one_frame=%d cpp=%lld odin=%lld", (long long)step,
                (long long)frame, (int)one_frame, (long long)cxx, (long long)odin);
#else
    (void)step;
    (void)frame;
    (void)one_frame;
    (void)cxx;
#endif
}

void interp::pacing::odin_compare_wait_after_drop(bool one_frame, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = interp_wait_after_drop(one_frame);
    if (odin != cxx)
        log_msg("[odin] DIFFER wait_after_drop one_frame=%d cpp=%d odin=%d", (int)one_frame, (int)cxx, (int)odin);
#else
    (void)one_frame;
    (void)cxx;
#endif
}

void interp::pacing::odin_compare_one_frame_budget(int64_t step, int64_t frame, int64_t cxx) {
#if NSMBU_HAS_ODIN
    const int64_t odin = interp_one_frame_budget(step, frame);
    if (odin != cxx)
        log_msg("[odin] DIFFER one_frame_budget step=%lld frame=%lld cpp=%lld odin=%lld", (long long)step,
                (long long)frame, (long long)cxx, (long long)odin);
#else
    (void)step;
    (void)frame;
    (void)cxx;
#endif
}
