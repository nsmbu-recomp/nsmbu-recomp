// Host checks for the renderer ports: batched vertex-shader text, a colour-target subset,
// window-composite coverage, stripping a Metal depth output, and near-plane depth clamp.
#include "gfx/draw_batch.h"
#include "gfx/vulkan/batch_glsl.h"
#include "gfx/vulkan/pass_reuse.h"
#include "gfx/vulkan/present_trim.h"
#include "gfx/msl_depth_output.h"
#include "gfx/vulkan/depth_clamp.h"
#include <cstdio>
#include <cstdlib>
#include <string>

static int fails = 0;
static void check(bool ok, const char* what) {
    if (ok) return;
    std::fprintf(stderr, "fail: %s\n", what);
    ++fails;
}

static void test_rewrite() {
    const char* src =
        "#version 450\n"
        "#define gl_InstanceID gl_InstanceIndex\n"
        "layout(set = 0, binding = 0) uniform uniformBlockVS0 { vec4 uf_blockVS0[4]; };\n"
        "void main() { gl_Position = uf_blockVS0[0]; }\n";
    gfxvk::vk::batch::Variant v;
    v.blocks = 1;
    std::string out, why;
    check(gfxvk::vk::batch::rewrite(src, v, 65536, out, &why), why.c_str());
    check(v.pieces >= 2, "pieces");
    check(v.vec4s[0] == 4, "vec4s");
    check(out.find("#define gl_InstanceID 0") != std::string::npos, "instance id");
    check(out.find("uf_blockVS0_in[gl_InstanceIndex].v") != std::string::npos, "piece define");
    check(out.find("gl_InstanceID gl_InstanceIndex") == std::string::npos, "old instance define");
}

static void test_subset() {
    int a = 0, b = 0, depth = 0;
    gfxvk::pass_reuse::Targets pass{}, draw{};
    pass.colors = {&a, &b};
    draw.colors = {&a, nullptr};
    pass.addr[1] = 0x1000;
    pass.bytes[1] = 0x100;
    pass.width = draw.width = 64;
    pass.height = draw.height = 64;
    pass.depth = draw.depth = &depth;
    check(gfxvk::pass_reuse::subset_candidates(pass, draw) == 2u, "absent slot 1");
    uint32_t sampled = 0x1000;
    check(gfxvk::pass_reuse::subset_absent(pass, draw, &sampled, 1) == 0u, "sampled absent target");
    sampled = 0x2000;
    check(gfxvk::pass_reuse::subset_absent(pass, draw, &sampled, 1) == 2u, "other texture");
    check(gfxvk::pass_reuse::clear_mask(2u) == 0xF0u, "clear mask");
    draw.colors[0] = &b;
    check(gfxvk::pass_reuse::subset_candidates(pass, draw) == 0u, "different colour 0");
    check(gfxvk::pass_reuse::gpu_default(0x13B5, "Mali"), "mali on");
    check(!gfxvk::pass_reuse::gpu_default(0x8086, "Arc"), "desktop off");
    check(gfxvk::pass_reuse::target_bytes(10, 4, 2, 1, 4) == 32u, "target bytes");
}

static void test_cover() {
    using gfxvk::present_trim::Rect;
    const Rect screen{0, 0, 100, 100};
    const auto full = gfxvk::present_trim::pixels(0, 0, 100, 100, screen);
    check(full.x0 == 0 && full.y0 == 0 && full.x1 == 100 && full.y1 == 100, "full pixels");
    std::vector<Rect> opaque{full};
    check(gfxvk::present_trim::covers(opaque, 100, 100), "covers the window");
    check(gfxvk::present_trim::covers(opaque, Rect{10, 10, 20, 20}), "covers a quad");
    check(!gfxvk::present_trim::covers({}, 100, 100), "nothing covers");
    check(gfxvk::present_trim::plain_params(0, 1, 1), "plain params");
    check(!gfxvk::present_trim::plain_params(1, 1, 1), "aa is not plain");
    check(gfxvk::present_trim::default_mask(false) == (gfxvk::present_trim::kShader | gfxvk::present_trim::kClear | gfxvk::present_trim::kHidden),
          "trim on");
    check(gfxvk::present_trim::default_mask(true) == 0u, "trim off on classic Intel");
    check(!draw_batch::runs_blocked(nullptr, false), "runs stay on");
    check(draw_batch::runs_blocked(nullptr, true), "classic Intel blocks runs");
    check(!draw_batch::runs_blocked("1", true), "explicit runs stay on");
    check(!draw_batch::runs_blocked("0", false), "explicit off is not the classic block");
}

static void test_depth_clamp() {
    using gfxvk::vk::clamp_position_depth;
    using gfxvk::vk::depth_clamp_variant;
    using gfxvk::vk::hardware_depth_clamp;
    using gfxvk::vk::kFarClipDisable;
    std::string dx = "#define SET_POSITION(_v) gl_Position = _v\nvoid main() { SET_POSITION(finalPos); }\n";
    check(clamp_position_depth(dx), "dx define");
    check(dx.find("#define SET_POSITION(_v) gl_Position = _v; if (gl_Position.w > 0.0) gl_Position.z = max(gl_Position.z, 0.0)\n") == 0,
          "dx clamp");
    std::string half = "#define SET_POSITION(_v) gl_Position = _v; gl_Position.z = (gl_Position.z + gl_Position.w) / 2.0\r\n";
    check(clamp_position_depth(half), "half-z define");
    check(half.find("2.0; if (gl_Position.w > 0.0) gl_Position.z = max(gl_Position.z, 0.0)\r\n") != std::string::npos,
          "half-z clamp");
    std::string pack = "void main() { gl_Position = pos; }\n";
    check(!clamp_position_depth(pack), "pack has no define");
    check(pack.find("max(gl_Position.z") == std::string::npos, "pack text stays");
    check(!depth_clamp_variant(true, kFarClipDisable), "device clamp stays hardware");
    check(depth_clamp_variant(false, kFarClipDisable), "missing feature uses the variant");
    check(!depth_clamp_variant(false, 1u << 26), "near disable alone is not the variant");
    check(hardware_depth_clamp(true, kFarClipDisable), "hardware clamp");
    check(!hardware_depth_clamp(false, kFarClipDisable), "no hardware clamp");
}

static void test_depth() {
    std::string msl = "struct FragmentOut { float4 color [[color(0)]]; float passDepth [[depth(any)]]; };\n"
                      "void main() { out.passDepth = color.x; }\n";
    check(gfx::msl_depth::strip_depth_output(msl), "strip");
    check(msl.find("passDepth") == std::string::npos, "removed");
    std::string odd = "float passDepth = 1;\n";
    check(!gfx::msl_depth::strip_depth_output(odd), "unknown use");
    check(odd.find("passDepth") != std::string::npos, "left unchanged");
}

int main() {
    test_rewrite();
    test_subset();
    test_cover();
    test_depth();
    test_depth_clamp();
    if (fails) {
        std::fprintf(stderr, "%d checks failed\n", fails);
        return 1;
    }
    std::printf("wwhd ports ok\n");
    return 0;
}
