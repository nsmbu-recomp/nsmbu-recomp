#include "gx2/register_class.h"

#include "core/odin_log.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gx2_shader_irrelevant(uint32_t reg, int memo, int* out);
#endif

namespace gx2 {

bool odin_take_shader_irrelevant(uint32_t reg, int memo, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("shader_irrelevant_reg");
    if (!out)
        return false;
    gx2_shader_irrelevant(reg, memo, out);
    return true;
#else
    (void)reg;
    (void)memo;
    (void)out;
    return false;
#endif
}

void odin_compare_shader_irrelevant(uint32_t reg, int memo, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    gx2_shader_irrelevant(reg, memo, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER shader_irrelevant_reg reg=%04x memo=%d cpp=%d odin=%d", reg, memo, cxx, odin);
#else
    (void)reg;
    (void)memo;
    (void)cxx;
#endif
}

}  // namespace gx2
