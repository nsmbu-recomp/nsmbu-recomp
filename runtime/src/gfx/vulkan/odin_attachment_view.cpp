#include "core/odin_log.h"
#include "gfx/vulkan/attachment_view_usage.h"

#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" bool gfx_attachment_view_usage_wanted(uint32_t vendorID, const char* env);
#endif

bool gfxvk::odin_take_attachment_view_usage_wanted(uint32_t vendorID, const char* env, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("attachment_view_usage_wanted");
    *out = gfx_attachment_view_usage_wanted(vendorID, env);
    return true;
#else
    (void)vendorID;
    (void)env;
    (void)out;
    return false;
#endif
}

void gfxvk::odin_compare_attachment_view_usage_wanted(uint32_t vendorID, const char* env, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = gfx_attachment_view_usage_wanted(vendorID, env);
    if (cxx != odin)
        log_msg("[odin] DIFFER attachment_view_usage_wanted vendor=%08x cpp=%d odin=%d", vendorID, (int)cxx,
                (int)odin);
#else
    (void)vendorID;
    (void)env;
    (void)cxx;
#endif
}