

#pragma once
#include <vulkan/vulkan.h>

#include <cstdint>

namespace gfxvk {

enum class Convert : uint8_t {
    NONE,
    RGB565,
    RGBA5551,
    ABGR1555,
    RGBA4,
    RG4,
    D24S8,
    D24_R32F,
    X24_8_32F,
    R8_R16,
    RGBA8_RGBA16,
};

struct FormatInfo {
    VkFormat pixel = VK_FORMAT_UNDEFINED;
    uint32_t bytesPerBlock = 0;
    uint32_t hostBytesPerBlock = 0;
    bool compressed = false;
    bool depth = false;
    bool stencil = false;
    Convert convert = Convert::NONE;
    enum Kind : uint8_t { FLOAT, UINT, SINT } kind = FLOAT;
};

// Only known normalized colour formats guarantee sampled RGB <= 1.0.
inline bool bounded_color_format(VkFormat format) {
    switch (format) {
    case VK_FORMAT_R8_UNORM: case VK_FORMAT_R8_SNORM:
    case VK_FORMAT_R16_UNORM: case VK_FORMAT_R16_SNORM:
    case VK_FORMAT_R8G8_UNORM: case VK_FORMAT_R8G8_SNORM:
    case VK_FORMAT_R16G16_UNORM: case VK_FORMAT_R16G16_SNORM:
    case VK_FORMAT_R8G8B8A8_UNORM: case VK_FORMAT_R8G8B8A8_SNORM: case VK_FORMAT_R8G8B8A8_SRGB:
    case VK_FORMAT_B8G8R8A8_UNORM: case VK_FORMAT_B8G8R8A8_SRGB:
    case VK_FORMAT_A2B10G10R10_UNORM_PACK32: case VK_FORMAT_A2R10G10B10_UNORM_PACK32:
    case VK_FORMAT_R16G16B16A16_UNORM: case VK_FORMAT_R16G16B16A16_SNORM:
    case VK_FORMAT_BC1_RGBA_UNORM_BLOCK: case VK_FORMAT_BC1_RGBA_SRGB_BLOCK:
    case VK_FORMAT_BC2_UNORM_BLOCK: case VK_FORMAT_BC2_SRGB_BLOCK:
    case VK_FORMAT_BC3_UNORM_BLOCK: case VK_FORMAT_BC3_SRGB_BLOCK:
    case VK_FORMAT_BC4_UNORM_BLOCK: case VK_FORMAT_BC4_SNORM_BLOCK:
    case VK_FORMAT_BC5_UNORM_BLOCK: case VK_FORMAT_BC5_SNORM_BLOCK:
        return true;
    default:
        return false;
    }
}

FormatInfo format_info(uint32_t gx2Format, bool isDepth);
FormatInfo cpu_copy_format(uint32_t gx2Format);

void convert_row(Convert c, const uint8_t* src, uint8_t* dst, uint32_t count);

}
