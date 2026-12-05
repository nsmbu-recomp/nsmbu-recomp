#include "hooks/interp_pacing.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" bool interp_even_pacing_enabled(bool android, const char* env_value);
extern "C" int64_t interp_present_period_ns(int present_cap);
#endif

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
