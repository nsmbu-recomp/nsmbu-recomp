#include "core/odin_log.h"
#include "gfx/vulkan/shader_present_gate.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_present_period_or(int64_t period_ns, int64_t* out);
#endif

namespace gfxvk {

bool odin_take_period_or(int64_t periodNs, int64_t* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("period_or");
    gfx_present_period_or(periodNs, out);
    return true;
#else
    (void)periodNs;
    (void)out;
    return false;
#endif
}

void odin_compare_period_or(int64_t periodNs, int64_t cxx) {
#if NSMBU_HAS_ODIN
    int64_t odin = 0;
    gfx_present_period_or(periodNs, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER period_or field=period cpp=%lld odin=%lld", (long long)cxx, (long long)odin);
#else
    (void)periodNs;
    (void)cxx;
#endif
}

}