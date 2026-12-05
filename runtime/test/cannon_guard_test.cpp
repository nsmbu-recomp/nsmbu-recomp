#include "core/env.h"
#include "hooks/cannon_guard.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

// Issue #82: the World 1 castle cannon passes a null-page pointer and the game closes.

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

    CHECK(cannon_guest_absent(0));
    CHECK(cannon_guest_absent(0x11E));
    CHECK(cannon_guest_absent(0xFFFF));
    CHECK(!cannon_guest_absent(0x10000));
    CHECK(!cannon_guest_absent(0x024E25F4));

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    CHECK(cannon_guest_absent(0));
    CHECK(cannon_guest_absent(0x11E));
    CHECK(cannon_guest_absent(0xFFFF));
    CHECK(!cannon_guest_absent(0x10000));
    CHECK(!cannon_guest_absent(0x024E25F4));
    CHECK(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    (void)cannon_guest_absent(0);
#if NSMBU_HAS_ODIN
    CHECK(!g_logs.empty());
    for (const std::string& line : g_logs)
        CHECK(line.compare(0, 12, "[odin] ONLY ") == 0);
    CHECK(env::odin_only_fallback_count() == 0);
#else
    CHECK(g_logs.empty());
#endif

    if (g_failed) {
        std::fprintf(stderr, "cannon_guard_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("cannon_guard_test: all checks passed\n");
    return 0;
}