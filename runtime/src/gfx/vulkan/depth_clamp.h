#pragma once
#include <cstdint>
#include <string>

namespace gfxvk::vk {

// PA_CL_CLIP_CNTL ZCLIP_FAR_DISABLE. GX2 sets it together with the near-plane bit
// when a draw turns clipping off. Vulkan depth clamp covers both planes.
constexpr uint32_t kFarClipDisable = 1u << 27;
// Vertex-shader key flag. Bits 1, 2, 4, 8, and 16 are already used.
constexpr uint32_t kDepthClampShaderFlag = 64u;

// A device with no depthClamp feature cannot enable it on the pipeline.
// Those draws use a vertex-shader variant instead.
inline bool depth_clamp_variant(bool deviceDepthClamp, uint32_t clipControl) {
    return !deviceDepthClamp && (clipControl & kFarClipDisable) != 0;
}

inline bool hardware_depth_clamp(bool deviceDepthClamp, uint32_t clipControl) {
    return deviceDepthClamp && (clipControl & kFarClipDisable) != 0;
}

// Clamp clip depth at the near plane after the decompiler writes gl_Position.
// Exact for a vertex wholly in front of that plane. A triangle that crosses
// the plane lands a little too deep. The far plane still clips.
// Returns false when the shader has no SET_POSITION define.
inline bool clamp_position_depth(std::string& glsl) {
    static const std::string def = "#define SET_POSITION(_v) ";
    const size_t at = glsl.find(def);
    if (at == std::string::npos) return false;
    const size_t eol = glsl.find_first_of("\r\n", at);
    const char* clamp = "; if (gl_Position.w > 0.0) gl_Position.z = max(gl_Position.z, 0.0)";
    if (eol == std::string::npos) glsl += clamp;
    else glsl.insert(eol, clamp);
    return true;
}

}
