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
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = 0;
        if (odin_take_combo_edge(a, b, prev_a, prev_b, &odin))
            return odin != 0;
    }
    env::odin_only_note_fallback();
    const bool cxx = combo_edge_cxx(a, b, prev_a, prev_b);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_combo_edge(a, b, prev_a, prev_b, cxx ? 1 : 0);
    return cxx;
}

inline bool action_down(const input_map::Mapping& m, int action, const bool keys[256]) {
    if (action < 0 || action >= input_map::kActionCount) return false;
    for (int k : m.keys[action])
        if (k >= 0 && k < 256 && keys[k]) return true;
    return false;
}

inline bool keyboard_start_select_cxx(const input_map::Mapping& m, const bool keys[256]) {
    return action_down(m, input_map::kPlus, keys) && action_down(m, input_map::kMinus, keys);
}

bool odin_take_keyboard_start_select(const int* table, int actions, int per, int plus, int minus, const bool keys[256],
                                     int* out);
void odin_compare_keyboard_start_select(const int* table, int actions, int per, int plus, int minus,
                                        const bool keys[256], int cxx);

inline bool keyboard_start_select(const input_map::Mapping& m, const bool keys[256]) {
    const int* table = &m.keys[0][0];
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = 0;
        if (odin_take_keyboard_start_select(table, input_map::kActionCount, input_map::kKeysPerAction, input_map::kPlus,
                                            input_map::kMinus, keys, &odin))
            return odin != 0;
    }
    env::odin_only_note_fallback();
    const bool cxx = keyboard_start_select_cxx(m, keys);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_keyboard_start_select(table, input_map::kActionCount, input_map::kKeysPerAction, input_map::kPlus,
                                           input_map::kMinus, keys, cxx ? 1 : 0);
    return cxx;
}

inline bool settings_controller_press_cxx(bool home_edge, bool r3_edge) { return home_edge || r3_edge; }

bool odin_take_settings_press(bool home_edge, bool r3_edge, int* out);
void odin_compare_settings_press(bool home_edge, bool r3_edge, int cxx);

inline bool settings_controller_press(bool home_edge, bool r3_edge) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = 0;
        if (odin_take_settings_press(home_edge, r3_edge, &odin))
            return odin != 0;
    }
    env::odin_only_note_fallback();
    const bool cxx = settings_controller_press_cxx(home_edge, r3_edge);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_settings_press(home_edge, r3_edge, cxx ? 1 : 0);
    return cxx;
}

}
