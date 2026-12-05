#include "platform/touch_buttons.h"

#include "core/odin_log.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void touch_buttons_visible(int mode, bool controller, bool revealed, int* out);
#endif

namespace touch_buttons {

bool odin_take_touch_visible(int mode, bool controller, bool revealed, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("visible");
    if (!out)
        return false;
    touch_buttons_visible(mode, controller, revealed, out);
    return true;
#else
    (void)mode;
    (void)controller;
    (void)revealed;
    (void)out;
    return false;
#endif
}

void odin_compare_touch_visible(int mode, bool controller, bool revealed, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    touch_buttons_visible(mode, controller, revealed, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER visible mode=%d controller=%d revealed=%d cpp=%d odin=%d",
                mode, controller ? 1 : 0, revealed ? 1 : 0, cxx, odin);
#else
    (void)mode;
    (void)controller;
    (void)revealed;
    (void)cxx;
#endif
}

}  // namespace touch_buttons
