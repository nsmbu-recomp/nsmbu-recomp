#include "core/env.h"
#include "overlay/gamepad_nav.h"
#include "input/input_map.h"

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

static std::vector<std::string> logs;

void log_msg(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    logs.emplace_back(buf);
    std::fprintf(stderr, "%s\n", buf);
}

static int g_pass = 0, g_fail = 0;

static void check(bool ok, const char* msg) {
    if (ok) ++g_pass;
    else {
        ++g_fail;
        std::printf("FAIL: %s\n", msg);
    }
}

int main() {
    overlay::GamepadNavigation nav;
    float v[input_map::kPadCount] = {}, p[input_map::kPadCount] = {};
    check(!nav.pressed(v, p, input_map::kPadA), "idle");
    v[input_map::kPadA] = 1;
    check(nav.pressed(v, p, input_map::kPadA), "A edge");
    p[input_map::kPadA] = 1;
    check(!nav.pressed(v, p, input_map::kPadA), "A held");
    nav.reset();
    check(nav.controller_active(), "controller active after reset");
    std::printf("gamepad_nav_test: %d passed, %d failed\n", g_pass, g_fail);
    if (g_fail)
        return 1;

    overlay::GamepadNavigation edge;
    float values[input_map::kPadCount] = {};
    float previous[input_map::kPadCount] = {};
    const int button = input_map::kPadA;
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    assert(!edge.pressed(values, previous, button));
    values[button] = 0.5f;
    assert(!edge.pressed(values, previous, button));
    values[button] = 0.51f;
    previous[button] = 0.5f;
    assert(edge.pressed(values, previous, button));
    previous[button] = 0.51f;
    assert(!edge.pressed(values, previous, button));
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    previous[button] = 0.5f;
    assert(edge.pressed(values, previous, button));
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    return 0;
}
