#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>
#include <cstring>

#include "core/env.h"

namespace gfxvk {
constexpr uint32_t kVendorIntel = 0x8086;

inline bool attachment_view_usage_wanted_cxx(uint32_t vendorID, const char* env) {
    if (env && !std::strcmp(env, "1")) return true;
    if (env && !std::strcmp(env, "0")) return false;
    return vendorID == kVendorIntel;
}

bool odin_take_attachment_view_usage_wanted(uint32_t vendorID, const char* env, bool* out);
void odin_compare_attachment_view_usage_wanted(uint32_t vendorID, const char* env, bool cxx);

inline bool attachment_view_usage_wanted(uint32_t vendorID, const char* env) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_attachment_view_usage_wanted(vendorID, env, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = attachment_view_usage_wanted_cxx(vendorID, env);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_attachment_view_usage_wanted(vendorID, env, cxx);
    return cxx;
}

inline VkImageUsageFlags attachment_view_usage_cxx(VkImageUsageFlags imageUsage, bool depth) {
    const VkImageUsageFlags want =
        depth ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    return imageUsage & want;
}

bool odin_take_attachment_view_usage(VkImageUsageFlags imageUsage, bool depth, VkImageUsageFlags* out);
void odin_compare_attachment_view_usage(VkImageUsageFlags imageUsage, bool depth, VkImageUsageFlags cxx);

inline VkImageUsageFlags attachment_view_usage(VkImageUsageFlags imageUsage, bool depth) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        VkImageUsageFlags odin = 0;
        if (odin_take_attachment_view_usage(imageUsage, depth, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const VkImageUsageFlags cxx = attachment_view_usage_cxx(imageUsage, depth);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_attachment_view_usage(imageUsage, depth, cxx);
    return cxx;
}
}