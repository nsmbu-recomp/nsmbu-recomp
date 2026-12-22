#pragma once

#include "core/env.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace gfx::banding_dither {

inline bool probe_all_ps() {
    const char* e = env::CLOUD69_PROBE_PS();
    return e && e[0] == '1';
}

inline bool probe_hash_match(uint64_t packBase) {
    const char* e = env::CLOUD69_PROBE_HASH();
    if (!e || !*e) return false;
    char buf[512];
    std::snprintf(buf, sizeof buf, "%s", e);
    for (char* tok = std::strtok(buf, ",; \t"); tok; tok = std::strtok(nullptr, ",; \t")) {
        while (*tok == '0' && (tok[1] == 'x' || tok[1] == 'X')) tok += 2;
        char* end = nullptr;
        const unsigned long long v = std::strtoull(tok, &end, 16);
        if (end != tok && v == packBase) return true;
    }
    return false;
}

inline bool probing(uint64_t packBase) {
    if (packBase == 0x2802e519ac163806ull) return false;
    if (packBase == 0x50e29e8929cea348ull) return false;
    if (probe_hash_match(packBase)) return true;
    if (probe_all_ps()) return true;
    return false;
}

inline bool wants(uint64_t packBase) {
    if (probing(packBase)) return true;
    switch (packBase) {
    case 0x50e29e8929cea348ull:
    case 0x0cb14f0a62ebc460ull:
    case 0x9e3673a571c9d4a2ull:
        return true;
    default:
        return false;
    }
}

inline bool wants_aa_scale(uint64_t packBase) {
    if (probing(packBase)) return false;
    return packBase == 0x50e29e8929cea348ull;
}

inline bool wants_cloud_lod(uint64_t packBase) {
    if (probing(packBase)) return false;
    const char* off = env::CLOUD69_DISABLE();
    if (off && off[0] == '1') return false;
    return packBase == 0x0cb14f0a62ebc460ull || packBase == 0x9e3673a571c9d4a2ull;
}

inline bool wants_cloud_composite(uint64_t) {
    return false;
}

inline int rewrite_aa_scale(std::string& src, bool msl) {
    if (src.find("nsmbuAaResScale") != std::string::npos) return 0;
    const std::string needle = msl ? "as_type<float>(supportBuffer.remapped[2]."
                                   : "intBitsToFloat(uf_remappedPS[2].";
    int count = 0;
    for (size_t at = 0; (at = src.find(needle, at)) != std::string::npos;) {
        const size_t close = src.find(')', at + needle.size());
        if (close == std::string::npos) break;
        const std::string expr = src.substr(at, close - at + 1);
        const std::string repl = "(" + expr + "/nsmbuAaResScale)";
        src.replace(at, close - at + 1, repl);
        at += repl.size();
        count++;
    }
    if (!count) return 0;
    const size_t mainAt = src.find(msl ? "fragment FragmentOut main0" : "void main(");
    if (mainAt == std::string::npos) return 0;
    const size_t brace = src.find('{', mainAt);
    if (brace == std::string::npos) return 0;
    static const char* const kGlsl =
        "\n// Cemu Scaling Anti-Aliasing: keep multi-tap offsets in host texels (#69)\n"
        "float nsmbuAaResScale = max(float(textureSize(textureUnitPS0, 0).x) / 1280.0, 1.0);\n";
    static const char* const kMsl =
        "\n// Cemu Scaling Anti-Aliasing: keep multi-tap offsets in host texels (#69)\n"
        "float nsmbuAaResScale = max(float(tex0.get_width()) / 1280.0, 1.0);\n";
    src.insert(brace + 1, msl ? kMsl : kGlsl);
    return count;
}

inline float g_last_cloud_bias = 0.f;
inline float g_last_cloud_tap = 0.f;
inline const char* g_last_cloud_mode = "";

inline std::string cloud_sample(bool msl, int unit, int rx, int ry) {
    const std::string n = std::to_string(unit);
    const std::string a = std::to_string(rx);
    const std::string b = std::to_string(ry);
    if (msl)
        return "tex" + n + ".sample(samplr" + n + ", float2(as_type<float>(R" + a + "i.x),as_type<float>(R" + b +
               "i.y)))";
    return "texture(textureUnitPS" + n + ", vec2(intBitsToFloat(R" + a + "i.x),intBitsToFloat(R" + b + "i.y)))";
}

inline size_t find_cloud_sample(const std::string& src, const std::string& sample, size_t& len) {
    size_t at = src.find(sample);
    if (at == std::string::npos) return at;
    len = sample.size();
    if (at + len < src.size() && src[at + len] == '*') {
        const size_t extra = src.find(')', at + len);
        if (extra != std::string::npos) len = extra - at + 1;
    }
    return at;
}

inline size_t find_unit_sample(const std::string& src, bool msl, int unit, size_t& len, std::string& uv) {
    const std::string n = std::to_string(unit);
    const std::string prefix =
        msl ? "tex" + n + ".sample(samplr" + n + ", " : "texture(textureUnitPS" + n + ", ";
    const size_t at = src.find(prefix);
    if (at == std::string::npos) return at;
    const size_t uvAt = at + prefix.size();
    int depth = 1;
    size_t i = uvAt;
    for (; i < src.size(); ++i) {
        if (src[i] == '(') depth++;
        else if (src[i] == ')') {
            depth--;
            if (depth == 0) break;
        }
    }
    if (i >= src.size() || depth != 0) return std::string::npos;
    uv = src.substr(uvAt, i - uvAt);
    len = i - at + 1;
    return at;
}

inline int rewrite_cloud_show(std::string& src, bool msl, const char* showMode, float bias) {
    if (src.find("nsmbuShowUv0") != std::string::npos) return 0;
    const size_t mainAt = src.find(msl ? "fragment FragmentOut main0" : "void main(");
    if (mainAt == std::string::npos) return 0;
    const size_t brace = src.find('{', mainAt);
    if (brace == std::string::npos) return 0;

    auto capture_uv = [&](int unit, const char* name) -> bool {
        size_t sample_len = 0;
        std::string uv;
        const size_t at = find_unit_sample(src, msl, unit, sample_len, uv);
        if (at == std::string::npos) return false;
        size_t line = src.rfind('\n', at);
        line = line == std::string::npos ? 0 : line + 1;
        const std::string stmt = msl ? std::string(name) + " = " + uv + ";\n"
                                     : std::string(name) + " = " + uv + ";\n";
        src.insert(line, stmt);
        return true;
    };

    src.insert(brace + 1, msl ? "\nfloat2 nsmbuShowUv0 = float2(0.0);\nfloat2 nsmbuShowUv1 = float2(0.0);\n"
                                "float2 nsmbuShowUv2 = float2(0.0);\n"
                              : "\nvec2 nsmbuShowUv0 = vec2(0.0);\nvec2 nsmbuShowUv1 = vec2(0.0);\n"
                                "vec2 nsmbuShowUv2 = vec2(0.0);\n");
    int count = 0;
    if (capture_uv(2, "nsmbuShowUv2")) count++;
    if (capture_uv(1, "nsmbuShowUv1")) count++;
    if (capture_uv(0, "nsmbuShowUv0")) count++;
    if (!count) return 0;
    if (std::strcmp(showMode, "nops1") == 0) {
        size_t sample_len = 0;
        std::string uv;
        const size_t at = find_unit_sample(src, msl, 1, sample_len, uv);
        if (at != std::string::npos)
            src.replace(at, sample_len, msl ? "float4(0.5)" : "vec4(0.5)");
    }

    const std::string key = msl ? "out.passPixelColor0 = " : "passPixelColor0 = ";
    const size_t at = src.find(key);
    if (at == std::string::npos) return 0;
    const size_t semi = src.find(';', at);
    if (semi == std::string::npos) return 0;

    std::string expr;
    if (std::strcmp(showMode, "lod") == 0) {
        expr = msl ? "float4(clamp((tex0.calculate_unclamped_lod(samplr0, nsmbuShowUv0) + 4.0) / 8.0, 0.0, 1.0), "
                     "tex0.calculate_unclamped_lod(samplr0, nsmbuShowUv0) < 0.0 ? 1.0 : 0.0, "
                     "clamp(tex0.calculate_unclamped_lod(samplr0, nsmbuShowUv0) + 0.5, 0.0, 1.0), 1.0)"
                   : "vec4(clamp((textureQueryLod(textureUnitPS0, nsmbuShowUv0).y + 4.0) / 8.0, 0.0, 1.0), "
                     "textureQueryLod(textureUnitPS0, nsmbuShowUv0).y < 0.0 ? 1.0 : 0.0, "
                     "clamp(textureQueryLod(textureUnitPS0, nsmbuShowUv0).y + 0.5, 0.0, 1.0), 1.0)";
    } else if (std::strcmp(showMode, "lod2") == 0) {
        expr = msl ? "float4(clamp((tex2.calculate_unclamped_lod(samplr2, nsmbuShowUv2) + 4.0) / 8.0, 0.0, 1.0), "
                     "tex2.calculate_unclamped_lod(samplr2, nsmbuShowUv2) < 0.0 ? 1.0 : 0.0, "
                     "clamp(tex2.calculate_unclamped_lod(samplr2, nsmbuShowUv2) + 0.5, 0.0, 1.0), 1.0)"
                   : "vec4(clamp((textureQueryLod(textureUnitPS2, nsmbuShowUv2).y + 4.0) / 8.0, 0.0, 1.0), "
                     "textureQueryLod(textureUnitPS2, nsmbuShowUv2).y < 0.0 ? 1.0 : 0.0, "
                     "clamp(textureQueryLod(textureUnitPS2, nsmbuShowUv2).y + 0.5, 0.0, 1.0), 1.0)";
    } else if (std::strcmp(showMode, "ps1") == 0) {
        expr = msl ? "tex1.sample(samplr1, nsmbuShowUv1)" : "texture(textureUnitPS1, nsmbuShowUv1)";
    } else if (std::strcmp(showMode, "ps0u") == 0) {
        expr = msl ? "float4(float3(fract(nsmbuShowUv0.x * 8.0)), 1.0)"
                   : "vec4(vec3(fract(nsmbuShowUv0.x * 8.0)), 1.0)";
    } else if (std::strcmp(showMode, "ps0v") == 0) {
        expr = msl ? "float4(float3(fract(nsmbuShowUv0.y * 8.0)), 1.0)"
                   : "vec4(vec3(fract(nsmbuShowUv0.y * 8.0)), 1.0)";
    } else if (std::strcmp(showMode, "ps2") == 0) {
        expr = msl ? "tex2.sample(samplr2, nsmbuShowUv2)" : "texture(textureUnitPS2, nsmbuShowUv2)";
    } else if (std::strcmp(showMode, "ps2lod2") == 0) {
        expr = msl ? "tex2.sample(samplr2, nsmbuShowUv2, level(2.0))"
                   : "textureLod(textureUnitPS2, nsmbuShowUv2, 2.0)";
    } else if (std::strcmp(showMode, "ps2levels") == 0) {
        expr = msl ? "float4(float(tex2.get_num_mip_levels()) / 16.0, tex2.get_num_mip_levels() <= 1 ? 1.0 : 0.0, 0.0, 1.0)"
                   : "vec4(float(textureQueryLevels(textureUnitPS2)) / 16.0, textureQueryLevels(textureUnitPS2) <= 1 ? 1.0 : 0.0, 0.0, 1.0)";
    } else if (std::strcmp(showMode, "ps0levels") == 0) {
        expr = msl ? "float4(float(tex0.get_num_mip_levels()) / 16.0, tex0.get_num_mip_levels() <= 1 ? 1.0 : 0.0, 0.0, 1.0)"
                   : "vec4(float(textureQueryLevels(textureUnitPS0)) / 16.0, textureQueryLevels(textureUnitPS0) <= 1 ? 1.0 : 0.0, 0.0, 1.0)";
    } else if (std::strcmp(showMode, "ps2uv") == 0) {
        expr = msl ? "float4(fract(nsmbuShowUv2 * float2(tex2.get_width(0), tex2.get_height(0))), 0.0, 1.0)"
                   : "vec4(fract(nsmbuShowUv2 * vec2(textureSize(textureUnitPS2, 0))), 0.0, 1.0)";
    } else if (std::strcmp(showMode, "ps2u") == 0) {
        expr = msl ? "float4(float3(nsmbuShowUv2.x), 1.0)" : "vec4(vec3(nsmbuShowUv2.x), 1.0)";
    } else if (std::strcmp(showMode, "ps2v") == 0) {
        expr = msl ? "float4(float3(nsmbuShowUv2.y), 1.0)" : "vec4(vec3(nsmbuShowUv2.y), 1.0)";
    } else if (std::strcmp(showMode, "ps2sem") == 0) {
        expr = msl ? "float4(fract(passParameterSem5.xy * float2(tex2.get_width(0), tex2.get_height(0))), 0.0, 1.0)"
                   : "vec4(fract(passParameterSem5.xy * vec2(textureSize(textureUnitPS2, 0))), 0.0, 1.0)";
    } else if (std::strcmp(showMode, "ps2lody") == 0) {
        expr = msl ? "float4(clamp((tex2.calculate_unclamped_lod(samplr2, nsmbuShowUv2) + 4.0) / 8.0, 0.0, 1.0), "
                     "tex2.calculate_unclamped_lod(samplr2, nsmbuShowUv2) < 0.0 ? 1.0 : 0.0, "
                     "clamp(tex2.calculate_unclamped_lod(samplr2, nsmbuShowUv2) + 0.5, 0.0, 1.0), 1.0)"
                   : "vec4(clamp((textureQueryLod(textureUnitPS2, nsmbuShowUv2).y + 4.0) / 8.0, 0.0, 1.0), "
                     "textureQueryLod(textureUnitPS2, nsmbuShowUv2).y < 0.0 ? 1.0 : 0.0, "
                     "clamp(textureQueryLod(textureUnitPS2, nsmbuShowUv2).y + 0.5, 0.0, 1.0), 1.0)";
    } else if (std::strcmp(showMode, "ps2lodiff") == 0) {
        expr = msl ? "float4(abs(tex2.sample(samplr2, nsmbuShowUv2).rgb - "
                     "tex2.sample(samplr2, nsmbuShowUv2, level(2.0)).rgb) * 8.0, 1.0)"
                   : "vec4(abs(texture(textureUnitPS2, nsmbuShowUv2).rgb - "
                     "textureLod(textureUnitPS2, nsmbuShowUv2, 2.0).rgb) * 8.0, 1.0)";
    } else if (std::strcmp(showMode, "ps2duv8") == 0) {
        expr = msl ? "float4(clamp(length(dfdx(nsmbuShowUv2) * float2(tex2.get_width(0), tex2.get_height(0))) * 8.0, 0.0, 1.0), "
                     "clamp(length(dfdy(nsmbuShowUv2) * float2(tex2.get_width(0), tex2.get_height(0))) * 8.0, 0.0, 1.0), "
                     "0.0, 1.0)"
                   : "vec4(clamp(length(dFdx(nsmbuShowUv2) * vec2(textureSize(textureUnitPS2, 0))) * 8.0, 0.0, 1.0), "
                     "clamp(length(dFdy(nsmbuShowUv2) * vec2(textureSize(textureUnitPS2, 0))) * 8.0, 0.0, 1.0), "
                     "0.0, 1.0)";
    } else if (std::strcmp(showMode, "ps0duv") == 0) {
        expr = msl ? "float4(clamp(length(dfdx(nsmbuShowUv0) * float2(tex0.get_width(0), tex0.get_height(0))), 0.0, 1.0), "
                     "clamp(length(dfdy(nsmbuShowUv0) * float2(tex0.get_width(0), tex0.get_height(0))), 0.0, 1.0), "
                     "0.0, 1.0)"
                   : "vec4(clamp(length(dFdx(nsmbuShowUv0) * vec2(textureSize(textureUnitPS0, 0))), 0.0, 1.0), "
                     "clamp(length(dFdy(nsmbuShowUv0) * vec2(textureSize(textureUnitPS0, 0))), 0.0, 1.0), "
                     "0.0, 1.0)";
    } else if (std::strcmp(showMode, "ps2duv") == 0) {
        expr = msl ? "float4(clamp(length(dfdx(nsmbuShowUv2) * float2(tex2.get_width(0), tex2.get_height(0))) / 2.0, 0.0, 1.0), "
                     "clamp(length(dfdy(nsmbuShowUv2) * float2(tex2.get_width(0), tex2.get_height(0))) / 2.0, 0.0, 1.0), "
                     "0.0, 1.0)"
                   : "vec4(clamp(length(dFdx(nsmbuShowUv2) * vec2(textureSize(textureUnitPS2, 0))) / 2.0, 0.0, 1.0), "
                     "clamp(length(dFdy(nsmbuShowUv2) * vec2(textureSize(textureUnitPS2, 0))) / 2.0, 0.0, 1.0), "
                     "0.0, 1.0)";
    } else if (std::strcmp(showMode, "ps2bias") == 0) {
        char buf[768];
        if (msl) {
            std::snprintf(buf, sizeof buf, "tex2.sample(samplr2, nsmbuShowUv2, bias(%.6f))", bias);
        } else {
            std::snprintf(buf, sizeof buf,
                          "mix(textureLod(textureUnitPS2, nsmbuShowUv2, floor(clamp(textureQueryLod(textureUnitPS2, nsmbuShowUv2).x + %.6f, 0.0, max(float(textureQueryLevels(textureUnitPS2)) - 1.0, 0.0)))), "
                          "textureLod(textureUnitPS2, nsmbuShowUv2, min(floor(clamp(textureQueryLod(textureUnitPS2, nsmbuShowUv2).x + %.6f, 0.0, max(float(textureQueryLevels(textureUnitPS2)) - 1.0, 0.0))) + 1.0, max(float(textureQueryLevels(textureUnitPS2)) - 1.0, 0.0))), "
                          "fract(clamp(textureQueryLod(textureUnitPS2, nsmbuShowUv2).x + %.6f, 0.0, max(float(textureQueryLevels(textureUnitPS2)) - 1.0, 0.0))))",
                          bias, bias, bias);
        }
        expr = buf;
    } else if (std::strcmp(showMode, "ps0lod0") == 0) {
        expr = msl ? "tex0.sample(samplr0, nsmbuShowUv0, level(0.0))"
                   : "textureLod(textureUnitPS0, nsmbuShowUv0, 0.0)";
    } else if (std::strcmp(showMode, "ps0lod2") == 0) {
        expr = msl ? "tex0.sample(samplr0, nsmbuShowUv0, level(2.0))"
                   : "textureLod(textureUnitPS0, nsmbuShowUv0, 2.0)";
    } else if (std::strcmp(showMode, "ps0match") == 0) {
        expr = msl ? "tex0.sample(samplr0, nsmbuShowUv0, level(tex0.calculate_unclamped_lod(samplr0, nsmbuShowUv0) + 1.5849625))"
                   : "textureLod(textureUnitPS0, nsmbuShowUv0, textureQueryLod(textureUnitPS0, nsmbuShowUv0).y + 1.5849625)";
    } else if (std::strcmp(showMode, "ps0lod3") == 0) {
        expr = msl ? "tex0.sample(samplr0, nsmbuShowUv0, level(3.0))"
                   : "textureLod(textureUnitPS0, nsmbuShowUv0, 3.0)";
    } else if (std::strcmp(showMode, "ps0lod4") == 0) {
        expr = msl ? "tex0.sample(samplr0, nsmbuShowUv0, level(4.0))"
                   : "textureLod(textureUnitPS0, nsmbuShowUv0, 4.0)";
    } else if (std::strcmp(showMode, "ps0fetch0") == 0) {
        expr = msl ? "tex0.read(uint2(nsmbuShowUv0 * float2(tex0.get_width(0), tex0.get_height(0))), 0)"
                   : "texelFetch(textureUnitPS0, ivec2(nsmbuShowUv0 * vec2(textureSize(textureUnitPS0, 0))), 0)";
    } else if (std::strcmp(showMode, "ps0fetch2") == 0) {
        expr = msl ? "tex0.read(uint2(nsmbuShowUv0 * float2(tex0.get_width(2), tex0.get_height(2))), 2)"
                   : "texelFetch(textureUnitPS0, ivec2(nsmbuShowUv0 * vec2(textureSize(textureUnitPS0, 2))), 2)";
    } else if (std::strcmp(showMode, "lodiff") == 0) {
        expr = msl ? "float4(abs(tex0.sample(samplr0, nsmbuShowUv0, level(0.0)).rgb - "
                     "tex0.sample(samplr0, nsmbuShowUv0, level(2.0)).rgb) * 8.0, 1.0)"
                   : "vec4(abs(textureLod(textureUnitPS0, nsmbuShowUv0, 0.0).rgb - "
                     "textureLod(textureUnitPS0, nsmbuShowUv0, 2.0).rgb) * 8.0, 1.0)";
    } else if (std::strcmp(showMode, "alpha") == 0) {
        expr = msl ? "float4(float3(tex0.sample(samplr0, nsmbuShowUv0).a), 1.0)"
                   : "vec4(vec3(texture(textureUnitPS0, nsmbuShowUv0).a), 1.0)";
    } else {
        expr = msl ? "tex0.sample(samplr0, nsmbuShowUv0)" : "texture(textureUnitPS0, nsmbuShowUv0)";
    }
    src.replace(at, semi - at, key + expr);
    return count;
}

inline int rewrite_cloud_lod(std::string& src, float resScale, bool msl, uint64_t packBase = 0) {
    if (src.find("nsmbuCloudAtlasSample") != std::string::npos) return 0;
    const std::string ps0 = cloud_sample(msl, 0, 4, 4);
    const std::string ps1 = cloud_sample(msl, 1, 3, 3);
    const std::string ps2 = cloud_sample(msl, 2, 4, 4);
    size_t ps0_len = 0;
    std::string ps0_uv;
    if (find_cloud_sample(src, ps0, ps0_len) == std::string::npos &&
        find_unit_sample(src, msl, 0, ps0_len, ps0_uv) == std::string::npos)
        return 0;
    const char* showMode = [] {
        const char* e = env::CLOUD69_SHOW();
        return (e && e[0]) ? e : "";
    }();
    const bool showing = showMode[0] != 0;
    if (resScale <= 1.01f && !showing) return 0;

    const bool flatRgb = [] {
        const char* e = env::CLOUD69_FLAT_RGB();
        return e && e[0] == '1';
    }() && !showing;
    const char* blurMode = [] {
        const char* e = env::CLOUD69_BLUR_MODE();
        if (e && e[0]) return e;
        return "bias";
    }();

    const float scale = resScale > 1.01f ? resScale : 1.f;
    float biasMul = 1.f;
    if (const char* e = env::CLOUD69_BIAS_MUL()) {
        const float v = std::strtof(e, nullptr);
        if (v > 0.f) biasMul = v;
    }
    const float bias = scale > 1.01f ? biasMul * std::log2(scale) : 0.f;
    float tap = scale > 1.01f ? 4.f * scale : 1.f;
    if (const char* e = env::CLOUD69_TAP()) {
        const float v = std::strtof(e, nullptr);
        if (v > 0.f) tap = v;
    }
    g_last_cloud_bias = bias;
    g_last_cloud_tap = tap;
    g_last_cloud_mode = showing ? showMode : (flatRgb ? "flat-rgb" : blurMode);

    const size_t mainAt = src.find(msl ? "fragment FragmentOut main0" : "void main(");
    if (mainAt == std::string::npos) return 0;
    if (showing) return rewrite_cloud_show(src, msl, showMode, bias);

    char helper[3600];
    if (flatRgb) {
        if (msl) {
            std::snprintf(
                helper, sizeof helper,
                "// Soft-cloud FLAT RGB+PS2 keep alpha (#69 isolation)\n"
                "constant float nsmbuCloudLodBias = %.6f;\n"
                "float4 nsmbuCloudAtlasSample(texture2d<float> t, sampler s, float2 uv) {\n"
                "    float a = t.sample(s, uv, bias(nsmbuCloudLodBias)).a;\n"
                "    return float4(0.85, 0.85, 0.90, a);\n"
                "}\n"
                "float4 nsmbuCloudPs2Sample(texture2d<float>, sampler, float2) {\n"
                "    return float4(1.0);\n"
                "}\n",
                bias);
        } else {
            std::snprintf(
                helper, sizeof helper,
                "// Soft-cloud FLAT RGB+PS2 keep alpha (#69 isolation)\n"
                "const float nsmbuCloudLodBias = %.6f;\n"
                "vec4 nsmbuCloudAtlasSample(sampler2D t, vec2 uv) {\n"
                "    float a = texture(t, uv, nsmbuCloudLodBias).a;\n"
                "    return vec4(0.85, 0.85, 0.90, a);\n"
                "}\n"
                "vec4 nsmbuCloudPs2Sample(sampler2D t, vec2 uv) {\n"
                "    return vec4(1.0);\n"
                "}\n",
                bias);
        }
    } else if (std::strcmp(blurMode, "bias") == 0) {
        if (msl) {
            std::snprintf(
                helper, sizeof helper,
                "// Soft-cloud BC atlas: reconstruct the 720p pixel footprint (#69)\n"
                "constant float nsmbuCloudLodBias = %.6f;\n"
                "constant float nsmbuCloudResScale = %.6f;\n"
                "float4 nsmbuCloudAtlasSample(texture2d<float> t, sampler s, float2 uv, float2 dx, float2 dy) {\n"
                "    float2 tex = float2(t.get_width(0), t.get_height(0));\n"
                "    float lod = t.calculate_unclamped_lod(s, uv);\n"
                "    float rho = exp2(lod);\n"
                "    float rhoD = max(length(dx * tex), length(dy * tex));\n"
                "    float fit = clamp(rho / max(rhoD, 1.0e-4), 0.25, 16.0);\n"
                "    float maxLod = max(float(t.get_num_mip_levels()) - 1.0, 0.0);\n"
                "    float sampleLod = clamp(lod + log2(nsmbuCloudResScale), 0.0, maxLod);\n"
                "    float2 fdx = dx * fit * nsmbuCloudResScale;\n"
                "    float2 fdy = dy * fit * nsmbuCloudResScale;\n"
                "    float4 sum = float4(0.0);\n"
                "    for (int y = 0; y < 4; ++y) {\n"
                "        for (int x = 0; x < 4; ++x) {\n"
                "            float2 tap = uv + fdx * ((float(x) + 0.5) * 0.25 - 0.5) + fdy * ((float(y) + 0.5) * 0.25 - 0.5);\n"
                "            sum += t.sample(s, tap, level(sampleLod));\n"
                "        }\n"
                "    }\n"
                "    return sum * (1.0 / 16.0);\n"
                "}\n",
                bias, scale);
        } else {
            std::snprintf(
                helper, sizeof helper,
                "// Soft-cloud BC atlas: reconstruct the 720p pixel footprint (#69)\n"
                "const float nsmbuCloudLodBias = %.6f;\n"
                "const float nsmbuCloudResScale = %.6f;\n"
                "vec4 nsmbuCloudAtlasSample(sampler2D t, vec2 uv, vec2 dx, vec2 dy) {\n"
                "    vec2 tex = vec2(textureSize(t, 0));\n"
                "    float lod = textureQueryLod(t, uv).y;\n"
                "    float rho = exp2(lod) * nsmbuCloudResScale;\n"
                "    float maxLod = max(float(textureQueryLevels(t)) - 1.0, 0.0);\n"
                "    float sampleLod = clamp(lod + log2(nsmbuCloudResScale), 0.0, maxLod);\n"
                "    vec2 step = vec2(rho) / tex;\n"
                "    vec4 sum = vec4(0.0);\n"
                "    for (int y = 0; y < 4; ++y) {\n"
                "        for (int x = 0; x < 4; ++x) {\n"
                "            vec2 tap = uv + step * vec2((float(x) + 0.5) * 0.25 - 0.5, (float(y) + 0.5) * 0.25 - 0.5);\n"
                "            sum += textureLod(t, tap, sampleLod);\n"
                "        }\n"
                "    }\n"
                "    return sum * (1.0 / 16.0) + (dx.x + dy.y) * 0.0;\n"
                "}\n",
                bias, scale);
        }
    } else if (std::strcmp(blurMode, "match") == 0) {
        if (msl) {
            std::snprintf(
                helper, sizeof helper,
                "// Soft-cloud PS0: sample at the 720p LOD (#69)\n"
                "constant float nsmbuCloudResScale = %.6f;\n"
                "float4 nsmbuCloudAtlasSample(texture2d<float> t, sampler s, float2 uv) {\n"
                "    float maxLod = max(float(t.get_num_mip_levels()) - 1.0, 0.0);\n"
                "    float lod = clamp(t.calculate_unclamped_lod(s, uv) + log2(nsmbuCloudResScale), 0.0, maxLod);\n"
                "    return t.sample(s, uv, level(lod));\n"
                "}\n",
                scale);
        } else {
            std::snprintf(
                helper, sizeof helper,
                "// Soft-cloud PS0: sample at the 720p LOD (#69)\n"
                "const float nsmbuCloudResScale = %.6f;\n"
                "vec4 nsmbuCloudAtlasSample(sampler2D t, vec2 uv) {\n"
                "    float maxLod = max(float(textureQueryLevels(t)) - 1.0, 0.0);\n"
                "    float lod = clamp(textureQueryLod(t, uv).y + log2(nsmbuCloudResScale), 0.0, maxLod);\n"
                "    return textureLod(t, uv, lod);\n"
                "}\n",
                scale);
        }
    } else if (std::strcmp(blurMode, "cubic") == 0) {
        if (msl) {
            std::snprintf(
                helper, sizeof helper,
                "// Soft-cloud BC atlas: 720p LOD with cubic magnification (#69)\n"
                "constant float nsmbuCloudLodBias = %.6f;\n"
                "float nsmbuCloudCubicW(float x) {\n"
                "    x = abs(x);\n"
                "    if (x < 1.0) return 1.5 * x * x * x - 2.5 * x * x + 1.0;\n"
                "    if (x < 2.0) return -0.5 * x * x * x + 2.5 * x * x - 4.0 * x + 2.0;\n"
                "    return 0.0;\n"
                "}\n"
                "float4 nsmbuCloudAtlasSample(texture2d<float> t, sampler s, float2 uv) {\n"
                "    float maxLod = max(float(t.get_num_mip_levels()) - 1.0, 0.0);\n"
                "    float lod = clamp(t.calculate_unclamped_lod(s, uv) + nsmbuCloudLodBias, 0.0, maxLod);\n"
                "    int level = int(floor(lod + 0.5));\n"
                "    int2 sz = int2(t.get_width(uint(level)), t.get_height(uint(level)));\n"
                "    float2 p = uv * float2(sz) - 0.5;\n"
                "    int2 i0 = int2(floor(p));\n"
                "    float2 f = fract(p);\n"
                "    float4 sum = float4(0.0);\n"
                "    float wsum = 0.0;\n"
                "    for (int y = -1; y <= 2; ++y) {\n"
                "        float wy = nsmbuCloudCubicW(float(y) - f.y);\n"
                "        for (int x = -1; x <= 2; ++x) {\n"
                "            float w = wy * nsmbuCloudCubicW(float(x) - f.x);\n"
                "            int2 c = clamp(i0 + int2(x, y), int2(0), sz - 1);\n"
                "            sum += w * t.read(uint2(c), uint(level));\n"
                "            wsum += w;\n"
                "        }\n"
                "    }\n"
                "    return sum / max(wsum, 1e-5);\n"
                "}\n",
                bias);
        } else {
            std::snprintf(
                helper, sizeof helper,
                "// Soft-cloud BC atlas: 720p LOD with cubic magnification (#69)\n"
                "const float nsmbuCloudLodBias = %.6f;\n"
                "float nsmbuCloudCubicW(float x) {\n"
                "    x = abs(x);\n"
                "    if (x < 1.0) return 1.5 * x * x * x - 2.5 * x * x + 1.0;\n"
                "    if (x < 2.0) return -0.5 * x * x * x + 2.5 * x * x - 4.0 * x + 2.0;\n"
                "    return 0.0;\n"
                "}\n"
                "vec4 nsmbuCloudAtlasSample(sampler2D t, vec2 uv) {\n"
                "    float maxLod = max(float(textureQueryLevels(t)) - 1.0, 0.0);\n"
                "    float lod = clamp(textureQueryLod(t, uv).x + nsmbuCloudLodBias, 0.0, maxLod);\n"
                "    int level = int(floor(lod + 0.5));\n"
                "    ivec2 sz = textureSize(t, level);\n"
                "    vec2 p = uv * vec2(sz) - 0.5;\n"
                "    ivec2 i0 = ivec2(floor(p));\n"
                "    vec2 f = fract(p);\n"
                "    vec4 sum = vec4(0.0);\n"
                "    float wsum = 0.0;\n"
                "    for (int y = -1; y <= 2; ++y) {\n"
                "        float wy = nsmbuCloudCubicW(float(y) - f.y);\n"
                "        for (int x = -1; x <= 2; ++x) {\n"
                "            float w = wy * nsmbuCloudCubicW(float(x) - f.x);\n"
                "            ivec2 c = clamp(i0 + ivec2(x, y), ivec2(0), sz - 1);\n"
                "            sum += w * texelFetch(t, c, level);\n"
                "            wsum += w;\n"
                "        }\n"
                "    }\n"
                "    return sum / max(wsum, 1e-5);\n"
                "}\n",
                bias);
        }
    } else if (std::strcmp(blurMode, "grad") == 0) {
        if (msl) {
            std::snprintf(
                helper, sizeof helper,
                "// Soft-cloud BC atlas: textureGrad from sem3 + res-scale bias (#69)\n"
                "constant float nsmbuCloudLodBias = %.6f;\n"
                "float2 nsmbuCloudGradUv = float2(0.0);\n"
                "float4 nsmbuCloudAtlasSample(texture2d<float> t, sampler s, float2 uv) {\n"
                "    float e = exp2(nsmbuCloudLodBias);\n"
                "    return t.sample(s, uv, gradient2d(dfdx(nsmbuCloudGradUv) * e, dfdy(nsmbuCloudGradUv) * e));\n"
                "}\n",
                bias);
        } else {
            std::snprintf(
                helper, sizeof helper,
                "// Soft-cloud BC atlas: textureGrad from sem3 + res-scale bias (#69)\n"
                "const float nsmbuCloudLodBias = %.6f;\n"
                "vec2 nsmbuCloudGradUv = vec2(0.0);\n"
                "vec4 nsmbuCloudAtlasSample(sampler2D t, vec2 uv) {\n"
                "    float e = exp2(nsmbuCloudLodBias);\n"
                "    return textureGrad(t, uv, dFdx(nsmbuCloudGradUv) * e, dFdy(nsmbuCloudGradUv) * e);\n"
                "}\n",
                bias);
        }
    } else if (std::strcmp(blurMode, "alpha") == 0) {
        if (msl) {
            std::snprintf(
                helper, sizeof helper,
                "// Soft-cloud BC atlas: mip bias + alpha-only atlas box (#69)\n"
                "constant float nsmbuCloudLodBias = %.6f;\n"
                "constant float nsmbuCloudTap = %.6f;\n"
                "float4 nsmbuCloudAtlasSample(texture2d<float> t, sampler s, float2 uv) {\n"
                "    float4 c = t.sample(s, uv, bias(nsmbuCloudLodBias));\n"
                "    if (nsmbuCloudTap <= 1.001)\n"
                "        return c;\n"
                "    float2 tex = max(float2(t.get_width(), t.get_height()), float2(1.0));\n"
                "    float2 step = nsmbuCloudTap / tex;\n"
                "    float sum = 0.0;\n"
                "    for (float j = -1.5; j <= 1.5; j += 1.0)\n"
                "        for (float i = -1.5; i <= 1.5; i += 1.0)\n"
                "            sum += t.sample(s, uv + step * float2(i, j), bias(nsmbuCloudLodBias)).a;\n"
                "    return float4(c.rgb, sum / 16.0);\n"
                "}\n",
                bias, tap);
        } else {
            std::snprintf(
                helper, sizeof helper,
                "// Soft-cloud BC atlas: mip bias + alpha-only atlas box (#69)\n"
                "const float nsmbuCloudLodBias = %.6f;\n"
                "const float nsmbuCloudTap = %.6f;\n"
                "vec4 nsmbuCloudAtlasSample(sampler2D t, vec2 uv) {\n"
                "    vec4 c = texture(t, uv, nsmbuCloudLodBias);\n"
                "    if (nsmbuCloudTap <= 1.001)\n"
                "        return c;\n"
                "    vec2 tex = max(vec2(textureSize(t, 0)), vec2(1.0));\n"
                "    vec2 step = nsmbuCloudTap / tex;\n"
                "    float sum = 0.0;\n"
                "    for (float j = -1.5; j <= 1.5; j += 1.0)\n"
                "        for (float i = -1.5; i <= 1.5; i += 1.0)\n"
                "            sum += texture(t, uv + step * vec2(i, j), nsmbuCloudLodBias).a;\n"
                "    return vec4(c.rgb, sum / 16.0);\n"
                "}\n",
                bias, tap);
        }
    } else if (std::strcmp(blurMode, "rgba") == 0) {
        if (msl) {
            std::snprintf(
                helper, sizeof helper,
                "// Soft-cloud BC atlas: mip bias + full RGBA atlas box (#69)\n"
                "constant float nsmbuCloudLodBias = %.6f;\n"
                "constant float nsmbuCloudTap = %.6f;\n"
                "float4 nsmbuCloudAtlasSample(texture2d<float> t, sampler s, float2 uv) {\n"
                "    if (nsmbuCloudTap <= 1.001)\n"
                "        return t.sample(s, uv, bias(nsmbuCloudLodBias));\n"
                "    float2 tex = max(float2(t.get_width(), t.get_height()), float2(1.0));\n"
                "    float2 step = nsmbuCloudTap / tex;\n"
                "    float4 sum = float4(0.0);\n"
                "    for (float j = -1.5; j <= 1.5; j += 1.0)\n"
                "        for (float i = -1.5; i <= 1.5; i += 1.0)\n"
                "            sum += t.sample(s, uv + step * float2(i, j), bias(nsmbuCloudLodBias));\n"
                "    return sum / 16.0;\n"
                "}\n",
                bias, tap);
        } else {
            std::snprintf(
                helper, sizeof helper,
                "// Soft-cloud BC atlas: mip bias + full RGBA atlas box (#69)\n"
                "const float nsmbuCloudLodBias = %.6f;\n"
                "const float nsmbuCloudTap = %.6f;\n"
                "vec4 nsmbuCloudAtlasSample(sampler2D t, vec2 uv) {\n"
                "    if (nsmbuCloudTap <= 1.001)\n"
                "        return texture(t, uv, nsmbuCloudLodBias);\n"
                "    vec2 tex = max(vec2(textureSize(t, 0)), vec2(1.0));\n"
                "    vec2 step = nsmbuCloudTap / tex;\n"
                "    vec4 sum = vec4(0.0);\n"
                "    for (float j = -1.5; j <= 1.5; j += 1.0)\n"
                "        for (float i = -1.5; i <= 1.5; i += 1.0)\n"
                "            sum += texture(t, uv + step * vec2(i, j), nsmbuCloudLodBias);\n"
                "    return sum / 16.0;\n"
                "}\n",
                bias, tap);
        }
    } else if (msl) {
        std::snprintf(
            helper, sizeof helper,
            "// Soft-cloud BC atlas: mip bias + RGB-only atlas box (#69)\n"
            "constant float nsmbuCloudLodBias = %.6f;\n"
            "constant float nsmbuCloudTap = %.6f;\n"
            "float4 nsmbuCloudAtlasSample(texture2d<float> t, sampler s, float2 uv) {\n"
            "    float4 c = t.sample(s, uv, bias(nsmbuCloudLodBias));\n"
            "    if (nsmbuCloudTap <= 1.001)\n"
            "        return c;\n"
            "    float2 tex = max(float2(t.get_width(), t.get_height()), float2(1.0));\n"
            "    float2 step = nsmbuCloudTap / tex;\n"
            "    float3 sum = float3(0.0);\n"
            "    for (float j = -1.5; j <= 1.5; j += 1.0)\n"
            "        for (float i = -1.5; i <= 1.5; i += 1.0)\n"
            "            sum += t.sample(s, uv + step * float2(i, j), bias(nsmbuCloudLodBias)).rgb;\n"
            "    return float4(sum / 16.0, c.a);\n"
            "}\n",
            bias, tap);
    } else {
        std::snprintf(
            helper, sizeof helper,
            "// Soft-cloud BC atlas: mip bias + RGB-only atlas box (#69)\n"
            "const float nsmbuCloudLodBias = %.6f;\n"
            "const float nsmbuCloudTap = %.6f;\n"
            "vec4 nsmbuCloudAtlasSample(sampler2D t, vec2 uv) {\n"
            "    vec4 c = texture(t, uv, nsmbuCloudLodBias);\n"
            "    if (nsmbuCloudTap <= 1.001)\n"
            "        return c;\n"
            "    vec2 tex = max(vec2(textureSize(t, 0)), vec2(1.0));\n"
            "    vec2 step = nsmbuCloudTap / tex;\n"
            "    vec3 sum = vec3(0.0);\n"
            "    for (float j = -1.5; j <= 1.5; j += 1.0)\n"
            "        for (float i = -1.5; i <= 1.5; i += 1.0)\n"
            "            sum += texture(t, uv + step * vec2(i, j), nsmbuCloudLodBias).rgb;\n"
            "    return vec4(sum / 16.0, c.a);\n"
            "}\n",
            bias, tap);
    }

    const bool filterPs1 =
        !flatRgb && (std::strcmp(blurMode, "ps1") == 0 || std::strcmp(blurMode, "ps1rgb") == 0);
    if (filterPs1) {
        char ps1Helper[900];
        if (msl) {
            std::snprintf(
                ps1Helper, sizeof ps1Helper,
                "// Soft-cloud PS1 UV-warp filter (#69)\n"
                "constant float nsmbuCloudPs1Bias = %.6f;\n"
                "constant float nsmbuCloudPs1Tap = %.6f;\n"
                "float4 nsmbuCloudPs1Sample(texture2d<float> t, sampler s, float2 uv) {\n"
                "    float4 c = t.sample(s, uv, bias(nsmbuCloudPs1Bias));\n"
                "    if (nsmbuCloudPs1Tap <= 1.001)\n"
                "        return c;\n"
                "    float2 tex = max(float2(t.get_width(), t.get_height()), float2(1.0));\n"
                "    float2 step = nsmbuCloudPs1Tap / tex;\n"
                "    float4 sum = float4(0.0);\n"
                "    for (float j = -1.5; j <= 1.5; j += 1.0)\n"
                "        for (float i = -1.5; i <= 1.5; i += 1.0)\n"
                "            sum += t.sample(s, uv + step * float2(i, j), bias(nsmbuCloudPs1Bias));\n"
                "    return sum / 16.0;\n"
                "}\n",
                bias, tap);
        } else {
            std::snprintf(
                ps1Helper, sizeof ps1Helper,
                "// Soft-cloud PS1 UV-warp filter (#69)\n"
                "const float nsmbuCloudPs1Bias = %.6f;\n"
                "const float nsmbuCloudPs1Tap = %.6f;\n"
                "vec4 nsmbuCloudPs1Sample(sampler2D t, vec2 uv) {\n"
                "    vec4 c = texture(t, uv, nsmbuCloudPs1Bias);\n"
                "    if (nsmbuCloudPs1Tap <= 1.001)\n"
                "        return c;\n"
                "    vec2 tex = max(vec2(textureSize(t, 0)), vec2(1.0));\n"
                "    vec2 step = nsmbuCloudPs1Tap / tex;\n"
                "    vec4 sum = vec4(0.0);\n"
                "    for (float j = -1.5; j <= 1.5; j += 1.0)\n"
                "        for (float i = -1.5; i <= 1.5; i += 1.0)\n"
                "            sum += texture(t, uv + step * vec2(i, j), nsmbuCloudPs1Bias);\n"
                "    return sum / 16.0;\n"
                "}\n",
                bias, tap);
        }
        src.insert(mainAt, ps1Helper);
    }
    src.insert(mainAt, helper);
    const bool passCloudGrad = !flatRgb && std::strcmp(blurMode, "bias") == 0;
    if (passCloudGrad) {
        const size_t mainNow = src.find(msl ? "fragment FragmentOut main0" : "void main(");
        const size_t brace = mainNow == std::string::npos ? std::string::npos : src.find('{', mainNow);
        if (brace != std::string::npos) {
            src.insert(brace + 1, msl ? "\nfloat2 nsmbuCloudUv = float2(0.0);\nfloat2 nsmbuCloudDx = float2(0.0);\n"
                                        "float2 nsmbuCloudDy = float2(0.0);\n"
                                      : "\nvec2 nsmbuCloudUv = vec2(0.0);\nvec2 nsmbuCloudDx = vec2(0.0);\n"
                                        "vec2 nsmbuCloudDy = vec2(0.0);\n");
        }
    }

    if (!flatRgb && std::strcmp(blurMode, "grad") == 0) {
        const std::string loadR2 = msl ? "R2i = as_type<int4>(in.passParameterSem3);"
                                       : "R2i = floatBitsToInt(passParameterSem3);";
        if (size_t at = src.find(loadR2); at != std::string::npos) {
            const std::string pin = msl ? loadR2 + "\nnsmbuCloudGradUv = in.passParameterSem3.xy;"
                                        : loadR2 + "\nnsmbuCloudGradUv = passParameterSem3.xy;";
            src.replace(at, loadR2.size(), pin);
        }
    }

    auto atlas_call_uv = [&](int unit, const std::string& uv, const char* fn) {
        const std::string n = std::to_string(unit);
        if (passCloudGrad && std::strcmp(fn, "nsmbuCloudAtlasSample") == 0) {
            if (msl)
                return std::string(fn) + "(tex" + n + ", samplr" + n +
                       ", nsmbuCloudUv, nsmbuCloudDx, nsmbuCloudDy)";
            return std::string(fn) + "(textureUnitPS" + n + ", nsmbuCloudUv, nsmbuCloudDx, nsmbuCloudDy)";
        }
        if (msl) return std::string(fn) + "(tex" + n + ", samplr" + n + ", " + uv + ")";
        return std::string(fn) + "(textureUnitPS" + n + ", " + uv + ")";
    };
    auto atlas_call = [&](int unit, int rx, int ry, const char* fn) {
        const std::string a = std::to_string(rx);
        const std::string b = std::to_string(ry);
        const std::string uv = msl ? "float2(as_type<float>(R" + a + "i.x),as_type<float>(R" + b + "i.y))"
                                   : "vec2(intBitsToFloat(R" + a + "i.x),intBitsToFloat(R" + b + "i.y))";
        return atlas_call_uv(unit, uv, fn);
    };
    auto replace_cloud_sample = [&](size_t at, size_t len, const std::string& uv, const std::string& call) {
        if (passCloudGrad && call.find("nsmbuCloudAtlasSample") != std::string::npos) {
            size_t line = src.rfind('\n', at);
            line = line == std::string::npos ? 0 : line + 1;
            const std::string hoist =
                msl ? "nsmbuCloudUv = " + uv + ";\nnsmbuCloudDx = dfdx(nsmbuCloudUv);\n"
                      "nsmbuCloudDy = dfdy(nsmbuCloudUv);\n"
                    : "nsmbuCloudUv = " + uv + ";\nnsmbuCloudDx = dFdx(nsmbuCloudUv);\n"
                      "nsmbuCloudDy = dFdy(nsmbuCloudUv);\n";
            src.insert(line, hoist);
            at += hoist.size();
        }
        src.replace(at, len, call);
    };

    int count = 0;
    size_t sample_len = 0;
    if (filterPs1) {
        if (size_t at = find_cloud_sample(src, ps1, sample_len); at != std::string::npos) {
            src.replace(at, sample_len, atlas_call(1, 3, 3, "nsmbuCloudPs1Sample"));
            count++;
        }
    } else if (!flatRgb && std::strcmp(blurMode, "bias") == 0) {
        std::string uv;
        if (size_t at = find_cloud_sample(src, ps1, sample_len); at != std::string::npos) {
            uv = msl ? "float2(as_type<float>(R3i.x),as_type<float>(R3i.y))"
                     : "vec2(intBitsToFloat(R3i.x),intBitsToFloat(R3i.y))";
            replace_cloud_sample(at, sample_len, uv, atlas_call(1, 3, 3, "nsmbuCloudAtlasSample"));
            count++;
        } else if (size_t at = find_unit_sample(src, msl, 1, sample_len, uv); at != std::string::npos) {
            replace_cloud_sample(at, sample_len, uv, atlas_call_uv(1, uv, "nsmbuCloudAtlasSample"));
            count++;
        }
    }
    std::string found_uv;
    if (size_t at = find_cloud_sample(src, ps2, sample_len); at != std::string::npos) {
        if (flatRgb) {
            src.replace(at, sample_len, atlas_call(2, 4, 4, "nsmbuCloudPs2Sample"));
            count++;
        } else if (std::strcmp(blurMode, "ps1") != 0) {
            found_uv = msl ? "float2(as_type<float>(R4i.x),as_type<float>(R4i.y))"
                           : "vec2(intBitsToFloat(R4i.x),intBitsToFloat(R4i.y))";
            replace_cloud_sample(at, sample_len, found_uv, atlas_call(2, 4, 4, "nsmbuCloudAtlasSample"));
            count++;
        }
    } else if (size_t at = find_unit_sample(src, msl, 2, sample_len, found_uv); at != std::string::npos) {
        if (flatRgb) {
            src.replace(at, sample_len, atlas_call_uv(2, found_uv, "nsmbuCloudPs2Sample"));
            count++;
        } else if (std::strcmp(blurMode, "ps1") != 0) {
            replace_cloud_sample(at, sample_len, found_uv, atlas_call_uv(2, found_uv, "nsmbuCloudAtlasSample"));
            count++;
        }
    }
    if (size_t at = find_cloud_sample(src, ps0, sample_len); at != std::string::npos) {
        if (std::strcmp(blurMode, "ps1") == 0) {
            src.replace(at, sample_len,
                        msl ? "tex0.sample(samplr0, float2(as_type<float>(R4i.x),as_type<float>(R4i.y)), "
                              "bias(nsmbuCloudLodBias))"
                            : "texture(textureUnitPS0, "
                              "vec2(intBitsToFloat(R4i.x),intBitsToFloat(R4i.y)), "
                              "nsmbuCloudLodBias)");
            count++;
        } else {
            found_uv = msl ? "float2(as_type<float>(R4i.x),as_type<float>(R4i.y))"
                           : "vec2(intBitsToFloat(R4i.x),intBitsToFloat(R4i.y))";
            replace_cloud_sample(at, sample_len, found_uv, atlas_call(0, 4, 4, "nsmbuCloudAtlasSample"));
            count++;
        }
    } else if (size_t at = find_unit_sample(src, msl, 0, sample_len, found_uv); at != std::string::npos) {
        replace_cloud_sample(at, sample_len, found_uv, atlas_call_uv(0, found_uv, "nsmbuCloudAtlasSample"));
        count++;
    }
    if (packBase == 0x9e3673a571c9d4a2ull && !flatRgb && std::strcmp(blurMode, "bias") == 0) {
        for (int unit : {1, 3}) {
            std::string uv;
            if (size_t at = find_unit_sample(src, msl, unit, sample_len, uv); at != std::string::npos) {
                replace_cloud_sample(at, sample_len, uv, atlas_call_uv(unit, uv, "nsmbuCloudAtlasSample"));
                count++;
            }
        }
    }
    if (const char* dump = env::CLOUD69_DUMP()) {
        if (dump[0] == '1') {
            if (FILE* f = std::fopen("/tmp/nsmbu-recomp/cloud69_soft_ps.glsl", "w")) {
                std::fwrite(src.data(), 1, src.size(), f);
                std::fclose(f);
            }
        }
    }
    return count;
}

inline int rewrite_probe_magenta(std::string& src, bool msl) {
    if (src.find("nsmbuCloudProbe") != std::string::npos) return 0;
    const std::string key = msl ? "out.passPixelColor0 = " : "passPixelColor0 = ";
    const size_t at = src.find(key);
    if (at == std::string::npos) return 0;
    const size_t semi = src.find(';', at);
    if (semi == std::string::npos) return 0;
    src.replace(at, semi - at,
                msl ? "out.passPixelColor0 = float4(0.55, 0.0, 0.55, 1.0); // nsmbuCloudProbe medium magenta"
                    : "passPixelColor0 = vec4(0.55, 0.0, 0.55, 1.0); // nsmbuCloudProbe medium magenta");
    return 1;
}

inline int rewrite(std::string& src, bool msl, float resScale = 1.f, uint64_t packBase = 0) {
    if (probing(packBase)) return rewrite_probe_magenta(src, msl);
    if (wants_cloud_lod(packBase)) {
        const char* show = env::CLOUD69_SHOW();
        if (show && show[0]) {
            const char* want = env::CLOUD69_SHOW_PACK();
            uint64_t only = 0x9e3673a571c9d4a2ull;
            if (want && want[0]) {
                const char* hex = want;
                if (hex[0] == '0' && (hex[1] == 'x' || hex[1] == 'X')) hex += 2;
                only = std::strtoull(hex, nullptr, 16);
            }
            if (packBase != only) return 0;
        }
        return rewrite_cloud_lod(src, resScale, msl, packBase);
    }
    if (msl) {
        if (src.find("supportBuffer.remapped[2]") != std::string::npos && src.find(".gather") != std::string::npos)
            return rewrite_aa_scale(src, true);
        return 0;
    }
    if (src.find("uf_remappedPS[2]") != std::string::npos && src.find("textureGather") != std::string::npos)
        return rewrite_aa_scale(src, false);
    return 0;
}

}
