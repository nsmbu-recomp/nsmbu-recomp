#include "core/env.h"
#include "hooks/mii_draw.h"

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

static int g_failed = 0;
#define CHECK(cond)                                                                \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            g_failed++;                                                            \
        }                                                                          \
    } while (0)

int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());

    CHECK(kMiiShaderProgram == kMiiShaderObject + 4);
    CHECK(mii_model_draw_ready(0x1000, 0x2000));
    CHECK(!mii_model_draw_ready(0, 0x2000));
    CHECK(!mii_model_draw_ready(0x1000, 0));
    CHECK(!mii_model_draw_ready(0, 0));

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    CHECK(mii_model_draw_ready(0x1000, 0x2000));
    CHECK(!mii_model_draw_ready(0, 0x2000));
    CHECK(!mii_model_draw_ready(0x1000, 0));
    CHECK(!mii_model_draw_ready(0, 0));
    CHECK(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    (void)mii_model_draw_ready(0x1000, 0x2000);
#if NSMBU_HAS_ODIN
    CHECK(!g_logs.empty());
    for (const std::string& line : g_logs)
        CHECK(line.compare(0, 12, "[odin] ONLY ") == 0);
    CHECK(env::odin_only_fallback_count() == 0);
#else
    CHECK(g_logs.empty());
#endif

    if (g_failed) {
        std::fprintf(stderr, "mii_draw_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("mii_draw_test: all checks passed\n");
    return 0;
}