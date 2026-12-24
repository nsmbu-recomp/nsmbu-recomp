#include "overlay/controller_shortcuts.h"
#include "input/input_map.h"
#include "platform/keycodes.h"

#include <algorithm>
#include <cstdio>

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
    check(keyboard_start_select(m, keys), "return+tab is start+select");

    float pad[input_map::kPadCount] = {};
    check(!controller_start_select(m, pad), "default pads idle");
    pad[input_map::kPadMenu] = 1;
    check(!controller_start_select(m, pad), "start only");
    pad[input_map::kPadOptions] = 1;
    check(controller_start_select(m, pad), "default start+back");
    auto rebound = m;
    rebound.pad[input_map::kPlus] = input_map::kPadLB;
    rebound.pad[input_map::kMinus] = input_map::kPadRB;
    std::fill(std::begin(pad), std::end(pad), 0.f);
    pad[input_map::kPadLB] = 1;
    pad[input_map::kPadRB] = 1;
    check(controller_start_select(rebound, pad), "rebound plus+minus pads");
    std::fill(std::begin(pad), std::end(pad), 0.f);
    pad[input_map::kPadMenu] = 1;
    pad[input_map::kPadOptions] = 1;
    check(physical_start_select(pad), "physical start+back");
    check(!controller_start_select(rebound, pad), "physical start+back is not rebound plus/minus");
    check(quit_hold_chord(m, pad), "quit chord physical");
    pad[input_map::kPadMenu] = 0;
    check(!quit_hold_chord(m, pad), "quit chord needs both");

    double since = -1;
    check(!buttons_hold(false, false, 0, since), "buttons up");
    check(!buttons_hold(true, false, 1, since), "one only");
    check(!buttons_hold(true, true, 0, since, overlay_shortcuts::kQuitHoldSeconds),
          "both pressed but not held long enough");
    check(since >= 0, "both pressed starts hold");
    check(!buttons_hold(true, true, overlay_shortcuts::kQuitHoldSeconds - 0.01, since,
                       overlay_shortcuts::kQuitHoldSeconds),
          "sub-threshold hold does not fire");
    check(buttons_hold(true, true, overlay_shortcuts::kQuitHoldSeconds, since, overlay_shortcuts::kQuitHoldSeconds),
          "hold at threshold fires");

    std::printf("controller_shortcuts_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
