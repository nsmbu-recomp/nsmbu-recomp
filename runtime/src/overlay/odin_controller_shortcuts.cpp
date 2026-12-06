#include "overlay/controller_shortcuts.h"

#include "core/odin_log.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void shortcut_combo_edge(int a, int b, int prev_a, int prev_b, int* out);
extern "C" void shortcut_settings_press(int home_edge, int r3_edge, int* out);
extern "C" void shortcut_start_select(const int* table, int actions, int per, int plus, int minus, const uint8_t* keys,
                                     int* out);
#endif

namespace overlay_shortcuts {

bool odin_take_settings_press(bool home_edge, bool r3_edge, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("settings_controller_press");
    if (!out)
        return false;
    shortcut_settings_press(home_edge ? 1 : 0, r3_edge ? 1 : 0, out);
    return true;
#else
    (void)home_edge;
    (void)r3_edge;
    (void)out;
    return false;
#endif
}

void odin_compare_settings_press(bool home_edge, bool r3_edge, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    shortcut_settings_press(home_edge ? 1 : 0, r3_edge ? 1 : 0, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER settings_controller_press home=%d r3=%d cpp=%d odin=%d", home_edge ? 1 : 0,
                r3_edge ? 1 : 0, cxx, odin);
#else
    (void)home_edge;
    (void)r3_edge;
    (void)cxx;
#endif
}

bool odin_take_keyboard_start_select(const int* table, int actions, int per, int plus, int minus, const bool keys[256],
                                     int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("keyboard_start_select");
    if (!out || !table || !keys)
        return false;
    shortcut_start_select(table, actions, per, plus, minus, reinterpret_cast<const uint8_t*>(keys), out);
    return true;
#else
    (void)table;
    (void)actions;
    (void)per;
    (void)plus;
    (void)minus;
    (void)keys;
    (void)out;
    return false;
#endif
}

void odin_compare_keyboard_start_select(const int* table, int actions, int per, int plus, int minus,
                                        const bool keys[256], int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    shortcut_start_select(table, actions, per, plus, minus, reinterpret_cast<const uint8_t*>(keys), &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER keyboard_start_select cpp=%d odin=%d", cxx, odin);
#else
    (void)table;
    (void)actions;
    (void)per;
    (void)plus;
    (void)minus;
    (void)keys;
    (void)cxx;
#endif
}


bool odin_take_combo_edge(bool a, bool b, bool prev_a, bool prev_b, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("combo_edge");
    if (!out)
        return false;
    shortcut_combo_edge(a ? 1 : 0, b ? 1 : 0, prev_a ? 1 : 0, prev_b ? 1 : 0, out);
    return true;
#else
    (void)a;
    (void)b;
    (void)prev_a;
    (void)prev_b;
    (void)out;
    return false;
#endif
}

void odin_compare_combo_edge(bool a, bool b, bool prev_a, bool prev_b, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    shortcut_combo_edge(a ? 1 : 0, b ? 1 : 0, prev_a ? 1 : 0, prev_b ? 1 : 0, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER combo_edge a=%d b=%d prev_a=%d prev_b=%d cpp=%d odin=%d", a ? 1 : 0, b ? 1 : 0,
                prev_a ? 1 : 0, prev_b ? 1 : 0, cxx, odin);
#else
    (void)a;
    (void)b;
    (void)prev_a;
    (void)prev_b;
    (void)cxx;
#endif
}

}
