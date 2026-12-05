#include "gfx/picture_box.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

static int failures = 0;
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

static void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

static bool near(float a, float b) { return std::fabs(a - b) <= 1.5f; }

int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());
    float scale = 0;
    const float wide = 64.0f / 27.0f;
    gfx::Box tv = gfx::tv_picture(1920, 1080, 1280, 720, true, false, wide, 0, &scale);
    check(near(tv.w, 1920) && near(tv.h, 810), "21:9 TV box in a 16:9 window");
    check(std::fabs(tv.w / tv.h - wide) < 0.01f, "TV box is 21:9");
    check(tv.y > 100, "TV box sits inside the window");

    gfx::Box pad = gfx::fit_picture(1920, 1080, 854, 480, 0, &scale);
    check(std::fabs(pad.w / pad.h - 854.0f / 480.0f) < 0.02f, "GamePad picture keeps its shape");
    check(pad.h > 1000, "GamePad picture uses the window height");

    gfx::Box original = gfx::tv_picture(2560, 1080, 1280, 720, true, false, 16.0f / 9.0f, 0, &scale);
    check(near(original.w, 1920) && near(original.h, 1080), "16:9 choice stays 16:9 on a wide window");

    gfx::Box matched = gfx::tv_picture(2560, 1080, 1280, 720, true, true, 16.0f / 9.0f, 0, &scale);
    check(near(matched.w, 2560) && near(matched.h, 1080), "match window fills the TV window");

    gfx::Box fitted = gfx::tv_picture(1920, 1080, 1707, 720, false, false, wide, 0, &scale);
    check(near(fitted.w, 1920) && near(fitted.h, 810), "stretch off fits the wide TV picture");

    gfx::Box tall = gfx::tv_picture(1920, 1080, 1280, 720, true, false, 16.0f / 10.0f, 0, &scale);
    check(near(tall.w, 1728) && near(tall.h, 1080), "16:10 TV box is taller than 16:9");

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    gfx::Box fitted_pad = gfx::fit_picture(1920, 1080, 854, 480, 0, &scale);
    check(std::fabs(fitted_pad.w / fitted_pad.h - 854.0f / 480.0f) < 0.02f, "odin shadow gamepad shape");
    gfx::Box integer = gfx::fit_picture(1920, 1080, 854, 480, gfx::kInteger, &scale);
    check(near(integer.w, 1708) && near(integer.h, 960), "odin shadow integer fit");
    const float wide_aspect = 64.0f / 27.0f;
    gfx::Box wide_box = gfx::tv_picture(1920, 1080, 1280, 720, true, false, wide_aspect, 0, &scale);
    check(near(wide_box.w, 1920) && near(wide_box.h, 810), "odin shadow wide tv");
    gfx::Box base_box = gfx::tv_picture(2560, 1080, 1280, 720, true, false, 16.0f / 9.0f, 0, &scale);
    check(near(base_box.w, 1920) && near(base_box.h, 1080), "odin shadow 16:9");
    gfx::Box filled = gfx::tv_picture(2560, 1080, 1280, 720, true, true, 16.0f / 9.0f, 0, &scale);
    check(near(filled.w, 2560) && near(filled.h, 1080), "odin shadow match window");
    gfx::Box stretch_off = gfx::tv_picture(1920, 1080, 1707, 720, false, false, wide_aspect, 0, &scale);
    check(near(stretch_off.w, 1920) && near(stretch_off.h, 810), "odin shadow stretch off");
    gfx::Box tall_box = gfx::tv_picture(1920, 1080, 1280, 720, true, false, 16.0f / 10.0f, 0, &scale);
    check(near(tall_box.w, 1728) && near(tall_box.h, 1080), "odin shadow 16:10");
    check(failures == 0 && g_logs.empty(), "odin shadow fit logs");
    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    fitted_pad = gfx::fit_picture(1920, 1080, 854, 480, 0, &scale);
    check(std::fabs(fitted_pad.w / fitted_pad.h - 854.0f / 480.0f) < 0.02f, "odin only gamepad shape");
#if NSMBU_HAS_ODIN
    check(!g_logs.empty(), "odin only fit log");
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0, "odin only prefix");
    check(env::odin_only_fallback_count() == 0, "odin only no fallback");
#else
    check(g_logs.empty(), "odin absent");
#endif
    clear_env(env::ODIN_ONLY.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    wide_box = gfx::tv_picture(1920, 1080, 1280, 720, true, false, 64.0f / 27.0f, 0, &scale);
    check(near(wide_box.w, 1920) && near(wide_box.h, 810), "odin only wide tv");
#if NSMBU_HAS_ODIN
    check(!g_logs.empty(), "odin only tv log");
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0, "odin only tv prefix");
    check(env::odin_only_fallback_count() == 0, "odin only tv no fallback");
#else
    check(g_logs.empty(), "odin tv absent");
#endif
    clear_env(env::ODIN_ONLY.name());

    return failures ? 1 : 0;
}
