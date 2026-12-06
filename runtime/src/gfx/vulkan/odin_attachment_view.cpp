#include "core/odin_log.h"
#include "gfx/vulkan/attachment_view_usage.h"

#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" bool gfx_attachment_view_usage_wanted(uint32_t vendorID, const char* env);
extern "C" uint32_t gfx_attachment_view_usage(uint32_t imageUsage, bool depth);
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
    
#else
    (void)vendorID;
    (void)env;
    (void)cxx;
#endif
}

bool gfxvk::odin_take_attachment_view_usage(VkImageUsageFlags imageUsage, bool depth, VkImageUsageFlags* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("attachment_view_usage");
    *out = gfx_attachment_view_usage(imageUsage, depth);
    return true;
#else
    (void)imageUsage;
    (void)depth;
    (void)out;
    return false;
#endif
}

void gfxvk::odin_compare_attachment_view_usage(VkImageUsageFlags imageUsage, bool depth, VkImageUsageFlags cxx) {
#if NSMBU_HAS_ODIN
    const VkImageUsageFlags odin = gfx_attachment_view_usage(imageUsage, depth);
    
#else
    (void)imageUsage;
    (void)depth;
    (void)cxx;
#endif
}