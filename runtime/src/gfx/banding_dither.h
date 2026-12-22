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
    return packBase == 0x0cb14f0a62ebc460ull;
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

inline int rewrite_cloud_lod(std::string& src, float resScale, bool msl) {
    if (src.find("nsmbuCloudAtlasSample") != std::string::npos) return 0;
    const std::string ps0 = cloud_sample(msl, 0, 4, 4);
    const std::string ps1 = cloud_sample(msl, 1, 3, 3);
    const std::string ps2 = cloud_sample(msl, 2, 4, 4);
    size_t ps0_len = 0;
    if (find_cloud_sample(src, ps0, ps0_len) == std::string::npos) return 0;

    const bool flatRgb = [] {
        const char* e = env::CLOUD69_FLAT_RGB();
        return e && e[0] == '1';
    }();
    const char* blurMode = [] {
        const char* e = env::CLOUD69_BLUR_MODE();
        if (e && e[0]) return e;
        return "grad";
    }();

    const float scale = resScale > 1.01f ? resScale : 1.f;
    float biasMul = 2.f;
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
    g_last_cloud_mode = flatRgb ? "flat-rgb" : blurMode;

    const size_t mainAt = src.find(msl ? "fragment FragmentOut main0" : "void main(");
    if (mainAt == std::string::npos) return 0;

    char helper[2800];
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

    if (!flatRgb && std::strcmp(blurMode, "grad") == 0) {
        const std::string loadR2 = msl ? "R2i = as_type<int4>(in.passParameterSem3);"
                                       : "R2i = floatBitsToInt(passParameterSem3);";
        if (size_t at = src.find(loadR2); at != std::string::npos) {
            const std::string pin = msl ? loadR2 + "\nnsmbuCloudGradUv = in.passParameterSem3.xy;"
                                        : loadR2 + "\nnsmbuCloudGradUv = passParameterSem3.xy;";
            src.replace(at, loadR2.size(), pin);
        }
    }

    auto atlas_call = [&](int unit, int rx, int ry, const char* fn) {
        const std::string n = std::to_string(unit);
        const std::string a = std::to_string(rx);
        const std::string b = std::to_string(ry);
        if (msl)
            return std::string(fn) + "(tex" + n + ", samplr" + n + ", float2(as_type<float>(R" + a +
                   "i.x),as_type<float>(R" + b + "i.y)))";
        return std::string(fn) + "(textureUnitPS" + n + ", vec2(intBitsToFloat(R" + a +
               "i.x),intBitsToFloat(R" + b + "i.y)))";
    };

    int count = 0;
    size_t sample_len = 0;
    if (filterPs1) {
        if (size_t at = find_cloud_sample(src, ps1, sample_len); at != std::string::npos) {
            src.replace(at, sample_len, atlas_call(1, 3, 3, "nsmbuCloudPs1Sample"));
            count++;
        }
    }
    if (size_t at = find_cloud_sample(src, ps2, sample_len); at != std::string::npos) {
        if (flatRgb) {
            src.replace(at, sample_len, atlas_call(2, 4, 4, "nsmbuCloudPs2Sample"));
            count++;
        } else if (std::strcmp(blurMode, "ps1") != 0) {
            src.replace(at, sample_len, atlas_call(2, 4, 4, "nsmbuCloudAtlasSample"));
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
            src.replace(at, sample_len, atlas_call(0, 4, 4, "nsmbuCloudAtlasSample"));
            count++;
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
    if (wants_cloud_lod(packBase)) return rewrite_cloud_lod(src, resScale, msl);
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
