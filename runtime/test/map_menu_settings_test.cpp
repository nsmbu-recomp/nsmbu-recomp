#include "core/env.h"
#include "hooks/map_menu_settings.h"

#include <cstdarg>
#include <cmath>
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
static void check(bool cond, const char* what) {
    if (cond) return;
    std::fprintf(stderr, "FAIL %s\n", what);
    ++fails;
}

static bool near(float a, float b) { return std::fabs(a - b) < 0.5f; }

int main() {
    using namespace map_menu;
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());

    const Rect star = column_tile(kColLeft, kRowTopY);
    const Rect players = column_tile(kColMid, kRowTopY);
    const Rect controller = column_tile(kColRight, kRowTopY);
    const Rect save = column_tile(kColLeft, kRowBotY);
    const Rect main_menu = column_tile(kColMid, kRowBotY);
    const Rect settings = settings_tile();

    check(near(settings.x + settings.w * 0.5f, controller.x + controller.w * 0.5f),
          "Settings sits under Change Controller");
    check(near(save.x + save.w * 0.5f, star.x + star.w * 0.5f), "Quick Save sits under Star Coins");
    check(near(main_menu.x + main_menu.w * 0.5f, players.x + players.w * 0.5f),
          "Main Menu sits under Number of Players");
    check(!overlap(save, main_menu) && !overlap(main_menu, settings) && !overlap(save, settings),
          "the bottom row does not overlap");
    check(!overlap(star, players) && !overlap(players, controller), "the top row does not overlap");
    check(settings.y > controller.y, "Settings is below Change Controller");
    check(bottom_column(-213.f) == kColLeft && bottom_column(-424.f) == kColLeft, "Quick Save stays in the left column");
    check(bottom_column(212.f) == kColMid && bottom_column(0.f) == kColMid, "Main Menu stays in the middle column");

    float sx = 0, sy = 0;
    const float cx = settings.x + settings.w * 0.5f;
    const float cy = settings.y + settings.h * 0.5f;
    check(window_to_screen(cx / 1280.f, cy / 720.f, 1280.f, 720.f, 0, 0, 1280.f, 720.f, sx, sy),
          "the settings center maps into the picture");
    check(contains(settings, sx, sy), "a click on the settings center hits the tile");
    check(!contains(settings, star.x + 8.f, star.y + 8.f), "Star Coins is not the settings tile");

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    (void)tile_from_center(0.f, 0.f, 416.f, 268.f);
    (void)tile_from_center(-424.f, 114.f, 416.f, 268.f);
    check(g_logs.empty(), "tile_from_center agrees");

    g_logs.clear();
    (void)bottom_column(-213.f);
    (void)bottom_column(-50.f);
    (void)bottom_column(-49.f);
    (void)bottom_column(0.f);
    check(g_logs.empty(), "bottom_column agrees");

    g_logs.clear();
    (void)column_tile(-424.f, 114.f);
    (void)column_tile(424.f, -114.f);
    check(g_logs.empty(), "column_tile agrees");

    g_logs.clear();
    (void)settings_tile();
    check(g_logs.empty(), "settings_tile agrees");

    g_logs.clear();
    (void)overlap(settings_tile(), settings_tile());
    (void)overlap(settings_tile(), column_tile(-424.f, 114.f));
    check(g_logs.empty(), "overlap agrees");

    g_logs.clear();
    {
        const Rect r = settings_tile();
        (void)contains(r, r.x, r.y);
        (void)contains(r, r.x + r.w, r.y);
        (void)contains(r, r.x - 1.f, r.y);
    }
    check(g_logs.empty(), "contains agrees");

    g_logs.clear();
    {
        float wsx = 0.f, wsy = 0.f;
        (void)window_to_screen(0.5f, 0.5f, 1280.f, 720.f, 0.f, 0.f, 1280.f, 720.f, wsx, wsy);
        (void)window_to_screen(0.5f, 0.5f, 1.f, 720.f, 0.f, 0.f, 1280.f, 720.f, wsx, wsy);
    }
    check(g_logs.empty(), "window_to_screen agrees");

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    (void)tile_from_center(0.f, 0.f, 416.f, 268.f);
    (void)bottom_column(-213.f);
    (void)column_tile(-424.f, 114.f);
    (void)settings_tile();
    (void)overlap(settings_tile(), settings_tile());
    (void)contains(settings_tile(), 0.f, 0.f);
    {
        float wsx = 0.f, wsy = 0.f;
        (void)window_to_screen(0.5f, 0.5f, 1280.f, 720.f, 0.f, 0.f, 1280.f, 720.f, wsx, wsy);
    }
#if NSMBU_HAS_ODIN
    check(!g_logs.empty(), "tile_from_center odin-only logs");
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0, "tile_from_center odin-only prefix");
    check(env::odin_only_fallback_count() == 0, "tile_from_center odin-only no fallback");
#else
    check(g_logs.empty(), "tile_from_center odin-only without odin");
#endif

    if (fails) {
        std::fprintf(stderr, "%d map menu settings checks failed\n", fails);
        return 1;
    }
    std::printf("map menu settings checks passed\n");
    return 0;
}
