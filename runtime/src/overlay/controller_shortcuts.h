#pragma once

#include "core/env.h"
#include "input/input_map.h"

namespace overlay_shortcuts {

inline bool combo_edge_cxx(bool a, bool b, bool prev_a, bool prev_b) {
    const bool now = a && b;
    const bool prev = prev_a && prev_b;
    return now && !prev;
}

bool odin_take_combo_edge(bool a, bool b, bool prev_a, bool prev_b, int* out);
void odin_compare_combo_edge(bool a, bool b, bool prev_a, bool prev_b, int cxx);

inline bool combo_edge(bool a, bool b, bool prev_a, bool prev_b) {
    if (env::ODIN_ONLY.enabled()) {
        int odin = 0;
        if (odin_take_combo_edge(a, b, prev_a, prev_b, &odin))
            return odin != 0;
    }
    env::odin_only_note_fallback();
    const bool cxx = combo_edge_cxx(a, b, prev_a, prev_b);
    if (env::ODIN.enabled())
        odin_compare_combo_edge(a, b, prev_a, prev_b, cxx ? 1 : 0);
    return cxx;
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

inline bool settings_controller_press(bool home_edge, bool r3_edge) { return home_edge || r3_edge; }

}
