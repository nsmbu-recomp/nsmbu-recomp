#include "gfx/color_seed.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

static int g_failed = 0;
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

#define CHECK(cond)                                                                                        \
    do {                                                                                                   \
        if (!(cond)) {                                                                                     \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);                  \
            g_failed++;                                                                                    \
        }                                                                                                  \
    } while (0)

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

static void check_cases() {
    CHECK(gfx::seed_new_color_target(true, false, 1, true, false, 1280, 720, 1920, 1080));
    CHECK(!gfx::seed_new_color_target(true, true, 1, true, false, 1280, 720, 1920, 1080));
    CHECK(!gfx::seed_new_color_target(true, false, 2, true, false, 1280, 720, 1920, 1080));
    CHECK(!gfx::seed_new_color_target(true, false, 0, true, false, 1280, 720, 1920, 1080));
    CHECK(!gfx::seed_new_color_target(true, false, 1, false, false, 1280, 720, 1920, 1080));
    CHECK(!gfx::seed_new_color_target(true, false, 1, true, true, 1280, 720, 1920, 1080));
    CHECK(!gfx::seed_new_color_target(false, false, 1, true, false, 1280, 720, 1920, 1080));
    CHECK(!gfx::seed_new_color_target(true, false, 1, true, false, 0, 720, 1920, 1080));
    CHECK(!gfx::seed_new_color_target(true, false, 1, true, false, 1280, 0, 1920, 1080));
    CHECK(!gfx::seed_new_color_target(true, false, 1, true, false, 1280, 720, 0, 1080));
    CHECK(!gfx::seed_new_color_target(true, false, 1, true, false, 1280, 720, 1920, 0));
}

int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());
    check_cases();
    CHECK(g_logs.empty());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    check_cases();
    CHECK(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    check_cases();
#if NSMBU_HAS_ODIN
    CHECK(!g_logs.empty());
    for (const std::string& line : g_logs)
        CHECK(line.compare(0, 12, "[odin] ONLY ") == 0);
    CHECK(env::odin_only_fallback_count() == 0);
#else
    CHECK(g_logs.empty());
#endif

    if (g_failed) {
        std::fprintf(stderr, "color_seed_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("color_seed_test: all checks passed\n");
    return 0;
}
