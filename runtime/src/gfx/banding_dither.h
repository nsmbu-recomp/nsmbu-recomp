#pragma once

#include <cstdint>
#include <string>

namespace gfx::banding_dither {

// Cemu NSMBU Graphics pack shader 8d638f35cebd14dc ("Banding Fix") jitters UV by
// lineRand(gl_FragCoord)*0.0075 before sampling. Course clouds use a sibling
// hash (b1af090c03de3e39) with the same sample-then-light shape; apply the same
// host-pixel UV dither when resolution scale is above 1 (#69).
inline bool wants(uint64_t packBase) {
    switch (packBase) {
    case 0x8d638f35cebd14dcull:
    case 0xb1af090c03de3e39ull:
        return true;
    default:
        return false;
    }
}

inline int rewrite(std::string& src, bool msl) {
    if (msl || src.find("nsmbuLineRand") != std::string::npos) return 0;
    const std::string patterns[] = {
        "texture(textureUnitPS0, vec2(R3f.x,R3f.y))",
        "texture(textureUnitPS0, R3f.xy)",
    };
    const std::string replacements[] = {
        "texture(textureUnitPS0, vec2(R3f.x,R3f.y) - nsmbuLineRand(gl_FragCoord.xy) * 0.0075)",
        "texture(textureUnitPS0, R3f.xy - nsmbuLineRand(gl_FragCoord.xy) * 0.0075)",
    };
    int count = 0;
    for (int i = 0; i < 2; i++) {
        const size_t at = src.find(patterns[i]);
        if (at == std::string::npos) continue;
        src.replace(at, patterns[i].size(), replacements[i]);
        count = 1;
        break;
    }
    if (!count) return 0;
    static const char* const kGlsl =
        "// host-pixel UV dither for soft cloud shadows above 1x (#69)\n"
        "float nsmbuLineRand(vec2 co) {\n"
        "    float dt = dot(co.xy, vec2(12.9898, 78.233));\n"
        "    return fract(sin(mod(dt, 3.14)) * 43758.5453);\n"
        "}\n";
    const size_t main = src.find("void main(");
    if (main == std::string::npos) return 0;
    src.insert(main, kGlsl);
    return count;
}

}
