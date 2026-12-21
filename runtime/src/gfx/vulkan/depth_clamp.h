#pragma once
#include <cstdint>
#include <string>

namespace gfxvk::vk {

constexpr uint32_t kFarClipDisable = 1u << 27;
constexpr uint32_t kDepthClampShaderFlag = 64u;

inline bool depth_clamp_variant(bool deviceDepthClamp, uint32_t clipControl) {
    return !deviceDepthClamp && (clipControl & kFarClipDisable) != 0;
}

inline bool hardware_depth_clamp(bool deviceDepthClamp, uint32_t clipControl) {
    return deviceDepthClamp && (clipControl & kFarClipDisable) != 0;
}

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
