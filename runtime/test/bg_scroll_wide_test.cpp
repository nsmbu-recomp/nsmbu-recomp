#include "gfx/bg_scroll_wide.h"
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
static void put_env(const char* name, const char* value) { setenv(name, value, 1); }
static void clear_env(const char* name) { unsetenv(name); }

static void check(bool ok) {
    if (!ok) {
        std::fprintf(stderr, "bg_scroll_wide check failed\n");
        std::exit(1);
    }
}

static bool same(float a, float b) { return std::fabs(a - b) <= 1e-4f * std::fmax(1.0f, std::fabs(a)); }

int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());
    using aspect::scroll::Edges;
    using aspect::scroll::widen;

    Edges unit = widen(-320.0f, 320.0f, 0.0f, 1.0f);
    check(unit.left == -320.0f && unit.right == 320.0f && unit.width == 640.0f);

    const float kx = 4.0f / 3.0f;
    Edges wide = widen(-640.0f, 640.0f, 0.0f, kx);
    check(same(wide.left, -853.333333f) && same(wide.right, 853.333333f));
    check(same(wide.width, wide.right - wide.left));

    const float pivot = 80.0f;
    Edges skew = widen(0.0f, 100.0f, pivot, 2.0f);
    check(same(skew.left, pivot + (0.0f - pivot) * 2.0f));
    check(same(skew.right, pivot + (100.0f - pivot) * 2.0f));
    check(!same((skew.left + skew.right) * 0.5f, pivot));

    Edges narrow = widen(-400.0f, 400.0f, 0.0f, 0.75f);
    check(narrow.left == -400.0f && narrow.right == 400.0f && narrow.width == 800.0f);

    const float base_w = 796.444458f;
    const float base_h = 448.0f;
    check(aspect::scroll::should_widen(base_w, base_h, kx));
    check(!aspect::scroll::should_widen(base_w * kx, base_h, kx));
    check(!aspect::scroll::should_widen(base_w, base_h, 1.0f));
    check(!aspect::scroll::should_widen(200.0f, 448.0f, kx));

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    Edges shadow_unit = widen(-320.0f, 320.0f, 0.0f, 1.0f);
    check(shadow_unit.left == -320.0f && shadow_unit.right == 320.0f && shadow_unit.width == 640.0f);
    Edges shadow_wide = widen(-640.0f, 640.0f, 0.0f, kx);
    check(same(shadow_wide.left, -853.333333f) && same(shadow_wide.right, 853.333333f));
    Edges shadow_skew = widen(0.0f, 100.0f, 80.0f, 2.0f);
    check(same(shadow_skew.left, 80.0f + (0.0f - 80.0f) * 2.0f));
    Edges shadow_narrow = widen(-400.0f, 400.0f, 0.0f, 0.75f);
    check(shadow_narrow.left == -400.0f && shadow_narrow.width == 800.0f);
    check(aspect::scroll::should_widen(796.444458f, 448.0f, kx));
    check(!aspect::scroll::should_widen(796.444458f * kx, 448.0f, kx));
    check(!aspect::scroll::should_widen(796.444458f, 448.0f, 1.0f));
    check(!aspect::scroll::should_widen(200.0f, 448.0f, kx));
    check(g_logs.empty());
    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    Edges only_wide = widen(-640.0f, 640.0f, 0.0f, kx);
    check(same(only_wide.left, -853.333333f) && same(only_wide.right, 853.333333f));
#if NSMBU_HAS_ODIN
    check(!g_logs.empty());
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0);
    check(env::odin_only_fallback_count() == 0);
#else
    check(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    check(aspect::scroll::should_widen(796.444458f, 448.0f, kx));
#if NSMBU_HAS_ODIN
    check(!g_logs.empty());
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0);
    check(env::odin_only_fallback_count() == 0);
#else
    check(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    return 0;
}
