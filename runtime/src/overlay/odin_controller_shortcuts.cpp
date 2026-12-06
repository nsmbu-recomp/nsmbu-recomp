#include "overlay/controller_shortcuts.h"

#include "core/odin_log.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void shortcut_combo_edge(int a, int b, int prev_a, int prev_b, int* out);
#endif

namespace overlay_shortcuts {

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
