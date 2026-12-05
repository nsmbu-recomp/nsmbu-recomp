// Host checks for the renderer ports: batched vertex-shader text, a colour-target subset,
// window-composite coverage, and stripping a Metal depth output.
#include "core/env.h"
#include "gfx/vulkan/batch_glsl.h"
#include "gfx/vulkan/pass_reuse.h"
#include "gfx/vulkan/present_trim.h"
#include "gfx/msl_depth_output.h"
#include <cassert>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

static std::vector<std::string> g_logs;

void log_msg(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    g_logs.emplace_back(buf);
    std::fprintf(stderr, "%s\n", buf);
}

static void put_env(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

static void clear_env(const char* name) {
#ifdef _WIN32
    _putenv_s(name, "");
#else
    unsetenv(name);
#endif
}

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
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());
    test_rewrite();
    test_subset();
    {
        int a = 0, b = 0, depth = 0;
        gfxvk::pass_reuse::Targets pass{}, draw{};
        pass.colors = {&a, &b};
        draw.colors = {&a, nullptr};
        pass.addr[1] = 0x1000;
        pass.width = draw.width = 64;
        pass.height = draw.height = 64;
        pass.depth = draw.depth = &depth;
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        check(gfxvk::pass_reuse::subset_candidates(pass, draw) == 2u, "odin shadow absent slot 1");
        draw.colors[0] = &b;
        check(gfxvk::pass_reuse::subset_candidates(pass, draw) == 0u, "odin shadow different colour 0");
        assert(g_logs.empty());
        clear_env(env::ODIN.name());
        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        pass.colors = {&a, &b};
        draw.colors = {&a, nullptr};
        pass.addr[1] = 0x1000;
        pass.width = draw.width = 64;
        pass.height = draw.height = 64;
        pass.depth = draw.depth = &depth;
        check(gfxvk::pass_reuse::subset_candidates(pass, draw) == 2u, "odin only absent slot 1");
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }
    {
        int a = 0, b = 0, depth = 0;
        gfxvk::pass_reuse::Targets pass{}, draw{};
        pass.colors = {&a, &b};
        draw.colors = {&a, nullptr};
        pass.addr[1] = 0x1000;
        pass.bytes[1] = 0x100;
        pass.width = draw.width = 64;
        pass.height = draw.height = 64;
        pass.depth = draw.depth = &depth;
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        uint32_t sampled = 0x1000;
        check(gfxvk::pass_reuse::subset_absent(pass, draw, &sampled, 1) == 0u, "odin shadow sampled absent target");
        sampled = 0x2000;
        check(gfxvk::pass_reuse::subset_absent(pass, draw, &sampled, 1) == 2u, "odin shadow other texture");
        assert(g_logs.empty());
        clear_env(env::ODIN.name());
        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        sampled = 0x2000;
        check(gfxvk::pass_reuse::subset_absent(pass, draw, &sampled, 1) == 2u, "odin only other texture");
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }
    {
        using gfxvk::present_trim::Rect;
        const Rect screen{0, 0, 100, 100};
        const auto full = gfxvk::present_trim::pixels(0, 0, 100, 100, screen);
        std::vector<Rect> opaque{full};
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        check(gfxvk::present_trim::covers(opaque, 100, 100), "odin shadow covers window");
        check(gfxvk::present_trim::covers(opaque, Rect{10, 10, 20, 20}), "odin shadow covers quad");
        check(!gfxvk::present_trim::covers({}, 100, 100), "odin shadow nothing covers");
        assert(g_logs.empty());
        clear_env(env::ODIN.name());
        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        check(gfxvk::present_trim::covers(opaque, 100, 100), "odin only covers window");
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }
    {
        using gfxvk::present_trim::Rect;
        Rect screen{0, 0, 100, 100};
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        {
            const Rect r = gfxvk::present_trim::pixels(0, 0, 100, 100, screen);
            check(r.x0 == 0 && r.y0 == 0 && r.x1 == 100 && r.y1 == 100, "odin shadow pixels full");
        }
        {
            const Rect r = gfxvk::present_trim::pixels(static_cast<float>(NAN), 0, 10, 10, screen);
            check(r.x0 == 0 && r.y0 == 0 && r.x1 == 0 && r.y1 == 0, "odin shadow pixels nan");
        }
        {
            const Rect r = gfxvk::present_trim::pixels(200, 200, 10, 10, screen);
            check(r.x0 == 0 && r.y0 == 0 && r.x1 == 0 && r.y1 == 0, "odin shadow pixels outside");
        }
        assert(g_logs.empty());
        clear_env(env::ODIN.name());
        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        {
            const Rect r = gfxvk::present_trim::pixels(0, 0, 100, 100, screen);
            check(r.x0 == 0 && r.y0 == 0 && r.x1 == 100 && r.y1 == 100, "odin only pixels full");
        }
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }
    {
        using gfxvk::present_trim::Rect;
        Rect screen{0, 0, 100, 100};
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        {
            const Rect r = gfxvk::present_trim::outer_pixels(0, 0, 100, 100, screen);
            check(r.x0 == 0 && r.y0 == 0 && r.x1 == 100 && r.y1 == 100, "odin shadow outer_pixels full");
        }
        {
            const Rect r = gfxvk::present_trim::outer_pixels(10.2f, 10.2f, 5, 5, screen);
            check(r.x0 == 9 && r.y0 == 9 && r.x1 == 17 && r.y1 == 17, "odin shadow outer_pixels fractional");
        }
        {
            const Rect r = gfxvk::present_trim::outer_pixels(static_cast<float>(NAN), 0, 10, 10, screen);
            check(r.x0 == 0 && r.y0 == 0 && r.x1 == 0 && r.y1 == 0, "odin shadow outer_pixels nan");
        }
        {
            const Rect r = gfxvk::present_trim::outer_pixels(0, 0, 0, 10, screen);
            check(r.x0 == 0 && r.y0 == 0 && r.x1 == 0 && r.y1 == 0, "odin shadow outer_pixels zero w");
        }
        {
            const Rect r = gfxvk::present_trim::outer_pixels(200, 200, 10, 10, screen);
            check(r.x0 == 0 && r.y0 == 0 && r.x1 == 0 && r.y1 == 0, "odin shadow outer_pixels outside");
        }
        {
            const Rect r = gfxvk::present_trim::outer_pixels(-5, -5, 10, 10, screen);
            check(r.x0 == 0 && r.y0 == 0 && r.x1 == 6 && r.y1 == 6, "odin shadow outer_pixels partial clip");
        }
        assert(g_logs.empty());
        clear_env(env::ODIN.name());
        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        {
            const Rect r = gfxvk::present_trim::outer_pixels(0, 0, 100, 100, screen);
            check(r.x0 == 0 && r.y0 == 0 && r.x1 == 100 && r.y1 == 100, "odin only outer_pixels full");
        }
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }
    {
        const char* src =
            "#version 450\n"
            "#define gl_InstanceID gl_InstanceIndex\n"
            "layout(set = 0, binding = 0) uniform uniformBlockVS0 { vec4 uf_blockVS0[4]; };\n"
            "void main() { gl_Position = uf_blockVS0[0]; }\n";
        gfxvk::vk::batch::Variant v;
        v.blocks = 1;
        std::string out, why;
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        check(gfxvk::vk::batch::rewrite(src, v, 65536, out, &why), why.c_str());
        check(v.vec4s[0] == 4, "odin shadow rewrite vec4s");
        check(v.pieces >= 2, "odin shadow rewrite pieces");
        assert(g_logs.empty());
        clear_env(env::ODIN.name());
        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        v.blocks = 1;
        v.pieces = 0;
        check(gfxvk::vk::batch::rewrite(src, v, 65536, out, &why), why.c_str());
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }
    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        check(gfxvk::pass_reuse::gpu_default(0x13B5, "Mali"), "odin shadow gpu mali vendor");
        check(!gfxvk::pass_reuse::gpu_default(0x8086, "Arc"), "odin shadow gpu arc off");
        check(gfxvk::pass_reuse::gpu_default(0x1010, "x"), "odin shadow gpu imagination");
        check(gfxvk::pass_reuse::gpu_default(0, "Mali"), "odin shadow gpu mali name");
        check(gfxvk::pass_reuse::gpu_default(0, "PowerVR"), "odin shadow gpu powervr name");
        check(gfxvk::pass_reuse::gpu_default(0x5143, "Mali"), "odin shadow gpu adreno vendor mali name");
        check(!gfxvk::pass_reuse::gpu_default(0x5143, "Adreno"), "odin shadow gpu adreno off");
        check(!gfxvk::pass_reuse::gpu_default(0x106B, nullptr), "odin shadow gpu apple off");
        assert(g_logs.empty());
        clear_env(env::ODIN.name());
        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        check(gfxvk::pass_reuse::gpu_default(0x13B5, "Mali"), "odin only gpu mali vendor");
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }
    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        check(gfxvk::pass_reuse::target_bytes(10, 4, 2, 1, 4) == 32u, "odin shadow target bytes geometry");
        check(gfxvk::pass_reuse::target_bytes(100, 4, 2, 1, 4) == 100u, "odin shadow target bytes data size");
        check(gfxvk::pass_reuse::target_bytes(0, 0xFFFFFFFF, 0xFFFFFFFF, 2, 2) == 0xFFFFFFFFu,
              "odin shadow target bytes clamp");
        assert(g_logs.empty());
        clear_env(env::ODIN.name());
        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        check(gfxvk::pass_reuse::target_bytes(10, 4, 2, 1, 4) == 32u, "odin only target bytes");
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }
    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        check(gfxvk::pass_reuse::clear_mask(2u) == 0xF0u, "odin shadow clear mask bit 1");
        check(gfxvk::pass_reuse::clear_mask(0u) == 0u, "odin shadow clear mask none");
        check(gfxvk::pass_reuse::clear_mask(0xFFu) == 0xFFFFFFFFu, "odin shadow clear mask all");
        assert(g_logs.empty());
        clear_env(env::ODIN.name());
        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        check(gfxvk::pass_reuse::clear_mask(2u) == 0xF0u, "odin only clear mask");
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }
    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        check(gfxvk::present_trim::plain_params(0, 1, 1), "odin shadow plain params true");
        check(!gfxvk::present_trim::plain_params(1, 1, 1), "odin shadow plain params aa");
        check(!gfxvk::present_trim::plain_params(0, 1.25, 1), "odin shadow plain params sharp");
        check(gfxvk::present_trim::plain_params(0, 1, 1.25), "odin shadow plain params foot");
        assert(g_logs.empty());
        clear_env(env::ODIN.name());
        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        check(gfxvk::present_trim::plain_params(0, 1, 1), "odin only plain params");
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }
    {
        const std::string good =
            "struct FragmentOut { float4 color [[color(0)]]; float passDepth [[depth(any)]]; };\n"
            "void main() { out.passDepth = color.x; }\n";
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        {
            std::string msl = good;
            check(gfx::msl_depth::strip_depth_output(msl), "odin shadow strip");
            check(msl.find("passDepth") == std::string::npos, "odin shadow removed");
        }
        {
            std::string odd = "float passDepth = 1;\n";
            check(!gfx::msl_depth::strip_depth_output(odd), "odin shadow unknown use");
        }
        {
            std::string empty;
            check(!gfx::msl_depth::strip_depth_output(empty), "odin shadow empty");
        }
        {
            std::string two = "float passDepth [[depth(any)]]; float passDepth [[depth(any)]];\n";
            check(!gfx::msl_depth::strip_depth_output(two), "odin shadow two members");
        }
        {
            std::string nosemi = "float passDepth [[depth(any)]];\nout.passDepth = R1f.x";
            check(!gfx::msl_depth::strip_depth_output(nosemi), "odin shadow no semicolon");
        }
        check(gfx::msl_depth::has_depth_output(good), "odin shadow has depth");
        check(!gfx::msl_depth::has_depth_output("float passDepth = 1;\n"), "odin shadow no member");
        check(!gfx::msl_depth::has_depth_output(""), "odin shadow empty has");
        assert(g_logs.empty());
        clear_env(env::ODIN.name());
        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        {
            std::string msl = good;
            check(gfx::msl_depth::strip_depth_output(msl), "odin only strip");
            check(msl.find("passDepth") == std::string::npos, "odin only removed");
        }
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        check(gfx::msl_depth::has_depth_output(good), "odin only has depth");
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }
    test_cover();
    test_depth();
    if (fails) {
        std::fprintf(stderr, "%d checks failed\n", fails);
        return 1;
    }
    std::printf("wwhd ports ok\n");
    return 0;
}
