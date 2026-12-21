#include "gfx/post_color.h"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

#ifdef WWHD_TEST_GLSL
#include <glslang/Public/ResourceLimits.h>
#include <glslang/Public/ShaderLang.h>
#include <glslang/SPIRV/GlslangToSpv.h>
#endif

using post_color::RGB;

namespace {
bool near_eq(float a, float b, float eps = 1e-5f) { return std::fabs(a - b) <= eps; }
bool same(RGB a, RGB b, float eps = 1e-5f) { return near_eq(a.r, b.r, eps) && near_eq(a.g, b.g, eps) && near_eq(a.b, b.b, eps); }
float luma(RGB c) { return c.r * 0.2126f + c.g * 0.7152f + c.b * 0.0722f; }
float sat(RGB c) { return post_color::max3(c) - post_color::min3(c); }
RGB colour(uint32_t& seed) {
    auto next = [&] {
        seed = seed * 1664525u + 1013904223u;
        return float(seed >> 8) / float(1u << 24);
    };
    const float r = next(), g = next(), b = next();
    return {r, g, b};
}

void test_sharpen() {
    RGB flat[9];
    for (auto& c : flat) c = {0.4f, 0.5f, 0.6f};
    for (float s : {0.0f, 0.5f, 1.0f}) assert(same(post_color::sharpen(flat, s), flat[4]));
    uint32_t seed = 1;
    for (int k = 0; k < 1000; k++) {
        RGB n[9];
        for (auto& c : n) c = colour(seed);
        assert(same(post_color::sharpen(n, 0.0f), n[4]));
    }
    RGB step[9];
    for (int y = 0; y < 3; y++)
        for (int x = 0; x < 3; x++) {
            const float v = 0.3f + 0.2f * x;
            step[y * 3 + x] = {v, v, v};
        }
    step[4] = {0.45f, 0.45f, 0.45f};
    const RGB half = post_color::sharpen(step, 0.5f), full = post_color::sharpen(step, 1.0f);
    assert(half.r < 0.45f && full.r < half.r);
    assert(full.r >= 0.3f);
    for (int k = 0; k < 20000; k++) {
        RGB n[9];
        for (auto& c : n) c = colour(seed);
        const float s = float(k % 11) / 10.0f;
        const RGB r = post_color::sharpen(n, s);
        auto range = [&](float RGB::*m, float v) {
            float lo = 1, hi = 0;
            for (auto& c : n) lo = std::fmin(lo, c.*m), hi = std::fmax(hi, c.*m);
            return v >= lo - 1e-6f && v <= hi + 1e-6f;
        };
        assert(range(&RGB::r, r.r) && range(&RGB::g, r.g) && range(&RGB::b, r.b));
        assert(std::isfinite(r.r) && std::isfinite(r.g) && std::isfinite(r.b));
    }
    RGB black[9] = {};
    assert(same(post_color::sharpen(black, 1.0f), black[4]));
    RGB bright[9];
    for (int i = 0; i < 9; i++) bright[i] = {1.5f + 0.1f * i, 2.0f, 3.0f};
    assert(same(post_color::sharpen(bright, 1.0f), bright[4]));
    std::printf("sharpen: identity at 0 and on flat areas, bounded by the 3x3 range\n");
}

void test_vibrance() {
    uint32_t seed = 7;
    for (int k = 0; k < 20000; k++) {
        const RGB c = colour(seed);
        assert(same(post_color::vibrance(c, 1.0f), c));
        const RGB grey = post_color::vibrance(c, 0.0f);
        assert(near_eq(grey.r, grey.g) && near_eq(grey.g, grey.b) && near_eq(grey.r, luma(c)));
        for (float v : {0.5f, 1.3f, 1.6f, 2.0f}) {
            const RGB r = post_color::vibrance(c, v);
            assert(r.r >= -1e-5f && r.g >= -1e-5f && r.b >= -1e-5f && r.r <= 1 + 1e-5f && r.g <= 1 + 1e-5f && r.b <= 1 + 1e-5f);
            assert(near_eq(luma(r), luma(c), 1e-4f));
            const float y = luma(c);
            const float dr = c.r - y, dg = c.g - y, db = c.b - y;
            const float big = std::fabs(dr) >= std::fabs(dg) && std::fabs(dr) >= std::fabs(db) ? dr : std::fabs(dg) >= std::fabs(db) ? dg : db;
            const float t = std::fabs(big) > 1e-4f ? ((big == dr ? r.r : big == dg ? r.g : r.b) - y) / big : 1.0f;
            assert(same(r, RGB{y + (c.r - y) * t, y + (c.g - y) * t, y + (c.b - y) * t}, 1e-4f));
            if (v > 1.0f) assert(sat(r) >= sat(c) - 1e-5f);
            if (v < 1.0f) assert(sat(r) <= sat(c) + 1e-5f);
        }
    }
    const RGB pale{0.55f, 0.5f, 0.45f}, strong{0.9f, 0.3f, 0.2f};
    const float palePlus = sat(post_color::vibrance(pale, 1.3f)) / sat(pale), strongPlus = sat(post_color::vibrance(strong, 1.3f)) / sat(strong);
    assert(palePlus > strongPlus && strongPlus >= 1.0f);
    assert(same(post_color::vibrance(RGB{1, 0, 0}, 2.0f), RGB{1, 0, 0}));
    std::printf("vibrance: identity at 100%%, grey at 0%%, in range, luma and hue kept\n");
}

void test_settings() {
    assert(post_color::clamp_sharpen(-1) == 0 && post_color::clamp_sharpen(2) == 1 && post_color::clamp_sharpen(NAN) == 0);
    assert(post_color::clamp_vibrance(-1) == 0 && post_color::clamp_vibrance(5) == 2 && post_color::clamp_vibrance(NAN) == 1);
    assert(!post_color::sharpen_on(0) && post_color::sharpen_on(0.01f));
    assert(!post_color::vibrance_on(1) && post_color::vibrance_on(post_color::kVivid));
}

#ifdef WWHD_TEST_GLSL
void test_glsl() {
    glslang::InitializeProcess();
    glslang::TShader shader(EShLangFragment);
    const char* src = WWHD_POST_COLOR_GLSL;
    shader.setStrings(&src, 1);
    shader.setEnvInput(glslang::EShSourceGlsl, EShLangFragment, glslang::EShClientVulkan, 100);
    shader.setEnvClient(glslang::EShClientVulkan, glslang::EShTargetVulkan_1_1);
    shader.setEnvTarget(glslang::EShTargetSpv, glslang::EShTargetSpv_1_3);
    if (!shader.parse(GetDefaultResources(), 100, false, EShMsgDefault)) {
        std::fprintf(stderr, "GLSL: %s\n", shader.getInfoLog());
        std::abort();
    }
    glslang::TProgram program;
    program.addShader(&shader);
    assert(program.link(EShMsgDefault));
    std::vector<unsigned int> spirv;
    glslang::GlslangToSpv(*program.getIntermediate(EShLangFragment), spirv);
    assert(!spirv.empty());
    glslang::FinalizeProcess();
    std::printf("GLSL: the Vulkan shader compiles (%zu SPIR-V words)\n", spirv.size());
}
#endif
}

int main() {
    test_settings();
    test_sharpen();
    test_vibrance();
#ifdef WWHD_TEST_GLSL
    test_glsl();
#endif
    return 0;
}
