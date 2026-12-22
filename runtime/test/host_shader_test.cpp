#include "gfx/host_shader.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>

namespace {

int g_failed = 0;

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            g_failed++;                                                                  \
        }                                                                                \
    } while (0)

constexpr uint64_t kCloudPack = 0x0cb14f0a62ebc460ull;
constexpr uint64_t kAaPack = 0x50e29e8929cea348ull;

std::string glsl_cloud() {
    return "void main() {\n"
           "R2i = floatBitsToInt(passParameterSem3);\n"
           "vec4 a = texture(textureUnitPS0, vec2(intBitsToFloat(R4i.x),intBitsToFloat(R4i.y)));\n"
           "vec4 b = texture(textureUnitPS1, vec2(intBitsToFloat(R3i.x),intBitsToFloat(R3i.y)));\n"
           "vec4 c = texture(textureUnitPS2, vec2(intBitsToFloat(R4i.x),intBitsToFloat(R4i.y)));\n"
           "passPixelColor0 = a;\n"
           "}\n";
}

std::string msl_cloud() {
    return "fragment FragmentOut main0 {\n"
           "R2i = as_type<int4>(in.passParameterSem3);\n"
           "float4 a = tex0.sample(samplr0, float2(as_type<float>(R4i.x),as_type<float>(R4i.y)));\n"
           "float4 b = tex1.sample(samplr1, float2(as_type<float>(R3i.x),as_type<float>(R3i.y)));\n"
           "float4 c = tex2.sample(samplr2, float2(as_type<float>(R4i.x),as_type<float>(R4i.y)));\n"
           "out.passPixelColor0 = a;\n"
           "}\n";
}

void test_pack_frag_coord() {
    float packed[4] = {};
    gfx::host_shader::pack_frag_coord(packed, 2.f, 4.f, 3.f, 3.f);
    CHECK(std::fabs(packed[0] - 0.5f) < 1e-6f);
    CHECK(std::fabs(packed[1] - 0.25f) < 1e-6f);
    CHECK(packed[2] == 3.f);
    CHECK(packed[3] == 3.f);
    gfx::host_shader::pack_frag_coord(packed, 0.f, 0.f, 1.5f, 2.5f);
    CHECK(packed[0] == 1.f);
    CHECK(packed[1] == 1.f);
    CHECK(packed[2] == 1.5f);
    CHECK(packed[3] == 2.5f);
}

void test_unrelated_pack_is_noop() {
    std::string glsl = glsl_cloud();
    const auto gl = gfx::host_shader::rewrite(glsl, gfx::host_shader::Dialect::Glsl, 0, 1, 3.f);
    CHECK(gl.area_taps == 0);
    CHECK(gl.banding == 0);
    CHECK(glsl.find("nsmbuCloudAtlasSample") == std::string::npos);

    std::string msl = msl_cloud();
    const auto ms = gfx::host_shader::rewrite(msl, gfx::host_shader::Dialect::Msl, 0, 1, 3.f);
    CHECK(ms.area_taps == 0);
    CHECK(ms.banding == 0);
    CHECK(msl.find("nsmbuCloudAtlasSample") == std::string::npos);
}

void test_cloud_rewrite_both_dialects() {
    std::string glsl = glsl_cloud();
    const auto gl = gfx::host_shader::rewrite(glsl, gfx::host_shader::Dialect::Glsl, 0, kCloudPack, 3.f);
    CHECK(gl.banding > 0);
    CHECK(glsl.find("nsmbuCloudAtlasSample") != std::string::npos);
    CHECK(glsl.find("nsmbuCloudGradUv") != std::string::npos);
    CHECK(glsl.find("textureGrad") != std::string::npos);

    std::string msl = msl_cloud();
    const auto ms = gfx::host_shader::rewrite(msl, gfx::host_shader::Dialect::Msl, 0, kCloudPack, 3.f);
    CHECK(ms.banding > 0);
    CHECK(msl.find("nsmbuCloudAtlasSample") != std::string::npos);
    CHECK(msl.find("nsmbuCloudGradUv") != std::string::npos);
    CHECK(msl.find("gradient2d") != std::string::npos);
}

void test_aa_scale_both_dialects() {
    std::string glsl =
        "void main() {\n"
        "float x = intBitsToFloat(uf_remappedPS[2].x);\n"
        "vec4 g = textureGather(textureUnitPS0, vec2(0.0));\n"
        "}\n";
    const auto gl = gfx::host_shader::rewrite(glsl, gfx::host_shader::Dialect::Glsl, 0, kAaPack, 2.f);
    CHECK(gl.banding > 0);
    CHECK(glsl.find("nsmbuAaResScale") != std::string::npos);

    std::string msl =
        "fragment FragmentOut main0 {\n"
        "float x = as_type<float>(supportBuffer.remapped[2].x);\n"
        "float4 g = tex0.gather(samplr0, float2(0.0));\n"
        "}\n";
    const auto ms = gfx::host_shader::rewrite(msl, gfx::host_shader::Dialect::Msl, 0, kAaPack, 2.f);
    CHECK(ms.banding > 0);
    CHECK(msl.find("nsmbuAaResScale") != std::string::npos);
}

}

int main() {
    test_pack_frag_coord();
    test_unrelated_pack_is_noop();
    test_cloud_rewrite_both_dialects();
    test_aa_scale_both_dialects();
    if (g_failed) {
        std::fprintf(stderr, "host_shader_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("host_shader_test: all checks passed\n");
    return 0;
}
