#pragma once

#include "input/input_map.h"

namespace overlay_shortcuts {

// Shortest hold that still leaves a tap window for Settings on chord release.
constexpr double kQuitHoldSeconds = 0.5;
// Brief Start+Select gaps do not restart the quit hold timer.
constexpr double kChordReleaseGraceSeconds = 0.2;

inline bool combo_edge(bool a, bool b, bool prev_a, bool prev_b) {
    const bool now = a && b;
    const bool prev = prev_a && prev_b;
    return now && !prev;
}

inline bool action_down(const input_map::Mapping& m, int action, const bool keys[256]) {
    if (action < 0 || action >= input_map::kActionCount) return false;
    for (int k : m.keys[action])
        if (k >= 0 && k < 256 && keys[k]) return true;
    return false;
}

inline bool keyboard_start_select(const input_map::Mapping& m, const bool keys[256]) {
    return action_down(m, input_map::kPlus, keys) && action_down(m, input_map::kMinus, keys);
}

inline bool pad_down(const input_map::Mapping& m, int action, int default_pad, const float* values) {
    int p = m.pad[action];
    if (p == input_map::kPadNone) p = default_pad;
    return p > input_map::kPadNone && p < input_map::kPadCount && values[p] > 0.5f;
}

inline bool controller_start_select(const input_map::Mapping& m, const float* values) {
    using namespace input_map;
    return pad_down(m, kPlus, kPadMenu, values) && pad_down(m, kMinus, kPadOptions, values);
}

// Physical Start + Select (SDL Menu + Back), for host quit/settings regardless of Plus/Minus binds.
inline bool physical_start_select(const float* values) {
    using namespace input_map;
    return values[kPadMenu] > 0.5f && values[kPadOptions] > 0.5f;
}

inline bool quit_hold_chord(const input_map::Mapping& m, const float* values) {
    if (!values) return false;
    if (physical_start_select(values)) return true;
    if (controller_start_select(m, values)) return true;
    const input::PadState s = input_map::controller_state(m, values);
    return (s.buttons & input::kPlus) != 0 && (s.buttons & input::kMinus) != 0;
}

inline bool settings_controller_press(bool home_edge, bool r3_edge) { return home_edge || r3_edge; }

inline bool buttons_hold(bool a, bool b, double now, double& since, double seconds = 1.0) {
    if (a && b) {
        if (since < 0) since = now;
        return now - since >= seconds;
    }
    since = -1;
    return false;
}

}
