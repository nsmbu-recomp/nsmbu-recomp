#include "core/env.h"
#include "overlay/controller_shortcuts.h"
#include "input/input_map.h"
#include "platform/keycodes.h"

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
    using namespace overlay_shortcuts;
    check(!settings_controller_press(false, false), "idle");
    check(settings_controller_press(true, false), "home");
    check(settings_controller_press(false, true), "r3");
    check(settings_controller_press(true, true), "both");

    check(!combo_edge(false, false, false, false), "idle");
    check(combo_edge(true, true, false, false), "both pressed");
    check(!combo_edge(true, true, true, true), "both held");
    check(combo_edge(true, true, true, false), "second button joins");
    check(!combo_edge(true, false, false, false), "start only");

    const input_map::Mapping m = input_map::Mapping::defaults();
    bool keys[256] = {};
    check(!keyboard_start_select(m, keys), "no keys");
    keys[kVK_Return] = true;
    check(!keyboard_start_select(m, keys), "start key only");
    keys[kVK_Tab] = true;
    check(!keyboard_start_select(m, keys), "tab is not bubble");

    std::printf("controller_shortcuts_test: %d passed, %d failed\n", g_pass, g_fail);
    if (g_fail)
        return 1;

    const bool pairs[5][4] = {
        {false, false, false, false},
        {true, true, false, false},
        {true, true, true, true},
        {true, true, true, false},
        {true, false, false, false},
    };
    const bool want[5] = {false, true, false, true, false};
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int i = 0; i < 5; i++)
        assert(overlay_shortcuts::combo_edge(pairs[i][0], pairs[i][1], pairs[i][2], pairs[i][3]) == want[i]);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    for (int i = 0; i < 5; i++)
        assert(overlay_shortcuts::combo_edge(pairs[i][0], pairs[i][1], pairs[i][2], pairs[i][3]) == want[i]);
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());

    input_map::Mapping both = m;
    both.keys[input_map::kMinus][0] = kVK_Tab;
    bool down[256] = {};
    down[kVK_Return] = true;
    down[kVK_Tab] = true;
    unsetenv(env::ODIN.name());
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    assert(!overlay_shortcuts::keyboard_start_select(m, keys));
    assert(!overlay_shortcuts::keyboard_start_select(m, down));
    assert(overlay_shortcuts::keyboard_start_select(both, down));
    down[kVK_Return] = false;
    assert(!overlay_shortcuts::keyboard_start_select(both, down));
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    down[kVK_Return] = true;
    assert(overlay_shortcuts::keyboard_start_select(both, down));
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());

    const bool press[4][2] = {{false, false}, {true, false}, {false, true}, {true, true}};
    const bool press_want[4] = {false, true, true, true};
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int i = 0; i < 4; i++)
        assert(overlay_shortcuts::settings_controller_press(press[i][0], press[i][1]) == press_want[i]);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    for (int i = 0; i < 4; i++)
        assert(overlay_shortcuts::settings_controller_press(press[i][0], press[i][1]) == press_want[i]);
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
