#pragma once

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace gfx::banding_dither {

// Soft-cloud hatch above 1x (#69): pack 0cb14f0a62ebc460.
// Draw target is scaled (sx=resScale) to the TV size; atlas is BC3 512x256.
// Atlas UV is rebuilt from PS1 (.xw) via *255/RESINFO + sem3 — not raw varyings.
// Implicit LOD from texture(PS0, rebuiltUv) is wrong: rebuiltUv depends on a
// texture sample, so dFdx(rebuiltUv) is not the interpolator footprint.
// Default fix: textureGrad with dFdx/dFdy(passParameterSem3.xy) * exp2(bias).
//
// Isolation: NSMBU_CLOUD69_PROBE_HASH / PROBE_PS → medium magenta.
// NSMBU_CLOUD69_BLUR_MODE: grad (default) | rgb | alpha | rgba | ps1 | ps1rgb

inline bool probe_all_ps() {
    const char* e = std::getenv("NSMBU_CLOUD69_PROBE_PS");
    return e && e[0] == '1';
}

inline bool probe_hash_match(uint64_t packBase) {
    const char* e = std::getenv("NSMBU_CLOUD69_PROBE_HASH");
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
    const char* off = std::getenv("NSMBU_CLOUD69_DISABLE");
    if (off && off[0] == '1') return false;
    return packBase == 0x0cb14f0a62ebc460ull;
}

inline bool wants_cloud_composite(uint64_t) {
    return false;
}

inline int rewrite_aa_scale(std::string& src) {
    if (src.find("nsmbuAaResScale") != std::string::npos) return 0;
    const std::string needle = "intBitsToFloat(uf_remappedPS[2].";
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
    const size_t mainAt = src.find("void main(");
    if (mainAt == std::string::npos) return 0;
    const size_t brace = src.find('{', mainAt);
    if (brace == std::string::npos) return 0;
    static const char* const kGlsl =
        "\n// Cemu Scaling Anti-Aliasing: keep multi-tap offsets in host texels (#69)\n"
        "float nsmbuAaResScale = max(float(textureSize(textureUnitPS0, 0).x) / 1280.0, 1.0);\n";
    src.insert(brace + 1, kGlsl);
    return count;
}

// Last baked soft-cloud params (for cloud-lod log).
inline float g_last_cloud_bias = 0.f;
inline float g_last_cloud_tap = 0.f;
inline const char* g_last_cloud_mode = "";

inline int rewrite_cloud_lod(std::string& src, float resScale) {
    if (src.find("nsmbuCloudAtlasSample") != std::string::npos) return 0;
    const std::string ps0 =
        "texture(textureUnitPS0, vec2(intBitsToFloat(R4i.x),intBitsToFloat(R4i.y)))";
    const std::string ps1 =
        "texture(textureUnitPS1, vec2(intBitsToFloat(R3i.x),intBitsToFloat(R3i.y)))";
    const std::string ps2 =
        "texture(textureUnitPS2, vec2(intBitsToFloat(R4i.x),intBitsToFloat(R4i.y)))";
    if (src.find(ps0) == std::string::npos) return 0;

    const bool flatRgb = [] {
        const char* e = std::getenv("NSMBU_CLOUD69_FLAT_RGB");
        return e && e[0] == '1';
    }();
    const char* blurMode = [] {
        const char* e = std::getenv("NSMBU_CLOUD69_BLUR_MODE");
        if (e && e[0]) return e;
        return "grad";
    }();

    const float scale = resScale > 1.01f ? resScale : 1.f;
    float biasMul = 2.f;
    if (const char* e = std::getenv("NSMBU_CLOUD69_BIAS_MUL")) {
        const float v = std::strtof(e, nullptr);
        if (v > 0.f) biasMul = v;
    }
    const float bias = scale > 1.01f ? biasMul * std::log2(scale) : 0.f;
    float tap = scale > 1.01f ? 4.f * scale : 1.f;
    if (const char* e = std::getenv("NSMBU_CLOUD69_TAP")) {
        const float v = std::strtof(e, nullptr);
        if (v > 0.f) tap = v;
    }
    g_last_cloud_bias = bias;
    g_last_cloud_tap = tap;
    g_last_cloud_mode = flatRgb ? "flat-rgb" : blurMode;

    const size_t mainAt = src.find("void main(");
    if (mainAt == std::string::npos) return 0;

    char helper[2200];
    if (flatRgb) {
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
    } else if (std::strcmp(blurMode, "grad") == 0) {
        // Gradients from base varying (sem3), not from PS1-rebuilt UV.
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
    } else if (std::strcmp(blurMode, "alpha") == 0) {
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
    } else if (std::strcmp(blurMode, "rgba") == 0) {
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
    } else {
        // rgb / ps1 / ps1rgb: RGB-only atlas box (+ optional PS1 filter below).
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
        src.insert(mainAt, ps1Helper);
    }
    src.insert(mainAt, helper);

    // Capture base UV varying for grad mode (before R2i is reused).
    if (!flatRgb && std::strcmp(blurMode, "grad") == 0) {
        const std::string loadR2 = "R2i = floatBitsToInt(passParameterSem3);";
        if (size_t at = src.find(loadR2); at != std::string::npos) {
            const std::string pin = loadR2 + "\nnsmbuCloudGradUv = passParameterSem3.xy;";
            src.replace(at, loadR2.size(), pin);
        }
    }

    int count = 0;
    if (filterPs1) {
        if (size_t at = src.find(ps1); at != std::string::npos) {
            src.replace(at, ps1.size(),
                        "nsmbuCloudPs1Sample(textureUnitPS1, "
                        "vec2(intBitsToFloat(R3i.x),intBitsToFloat(R3i.y)))");
            count++;
        }
    }
    if (size_t at = src.find(ps2); at != std::string::npos) {
        if (flatRgb) {
            src.replace(at, ps2.size(),
                        "nsmbuCloudPs2Sample(textureUnitPS2, "
                        "vec2(intBitsToFloat(R4i.x),intBitsToFloat(R4i.y)))");
            count++;
        } else if (std::strcmp(blurMode, "ps1") != 0) {
            src.replace(at, ps2.size(),
                        "nsmbuCloudAtlasSample(textureUnitPS2, "
                        "vec2(intBitsToFloat(R4i.x),intBitsToFloat(R4i.y)))");
            count++;
        }
    }
    if (size_t at = src.find(ps0); at != std::string::npos) {
        if (std::strcmp(blurMode, "ps1") == 0) {
            src.replace(at, ps0.size(),
                        "texture(textureUnitPS0, "
                        "vec2(intBitsToFloat(R4i.x),intBitsToFloat(R4i.y)), "
                        "nsmbuCloudLodBias)");
            count++;
        } else {
            src.replace(at, ps0.size(),
                        "nsmbuCloudAtlasSample(textureUnitPS0, "
                        "vec2(intBitsToFloat(R4i.x),intBitsToFloat(R4i.y)))");
            count++;
        }
    }
    if (const char* dump = std::getenv("NSMBU_CLOUD69_DUMP")) {
        if (dump[0] == '1') {
            if (FILE* f = std::fopen("/tmp/nsmbu-recomp/cloud69_soft_ps.glsl", "w")) {
                std::fwrite(src.data(), 1, src.size(), f);
                std::fclose(f);
            }
        }
    }
    return count;
}

inline int rewrite_probe_magenta(std::string& src) {
    if (src.find("nsmbuCloudProbe") != std::string::npos) return 0;
    const std::string key = "passPixelColor0 = ";
    const size_t at = src.find(key);
    if (at == std::string::npos) return 0;
    const size_t semi = src.find(';', at);
    if (semi == std::string::npos) return 0;
    src.replace(at, semi - at,
                "passPixelColor0 = vec4(0.55, 0.0, 0.55, 1.0); // nsmbuCloudProbe medium magenta");
    return 1;
}

inline int rewrite(std::string& src, bool msl, float resScale = 1.f, uint64_t packBase = 0) {
    if (msl) return 0;
    if (probing(packBase)) return rewrite_probe_magenta(src);
    if (wants_cloud_lod(packBase)) return rewrite_cloud_lod(src, resScale);
    if (src.find("uf_remappedPS[2]") != std::string::npos &&
        src.find("textureGather") != std::string::npos)
        return rewrite_aa_scale(src);
    return 0;
}

}
