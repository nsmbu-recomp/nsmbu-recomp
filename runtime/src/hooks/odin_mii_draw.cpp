#include "core/odin_log.h"
#include "hooks/mii_draw.h"

#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" bool interp_mii_model_draw_ready(uint32_t central, uint32_t program);
#endif

bool odin_take_mii_model_draw_ready(uint32_t central, uint32_t program, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("mii_model_draw_ready");
    *out = interp_mii_model_draw_ready(central, program);
    return true;
#else
    (void)central;
    (void)program;
    (void)out;
    return false;
#endif
}

void odin_compare_mii_model_draw_ready(uint32_t central, uint32_t program, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = interp_mii_model_draw_ready(central, program);
    if (cxx != odin)
        log_msg("[odin] DIFFER mii_model_draw_ready central=%08x program=%08x cpp=%d odin=%d", central,
                program, (int)cxx, (int)odin);
#else
    (void)central;
    (void)program;
    (void)cxx;
#endif
}