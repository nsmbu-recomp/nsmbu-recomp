#include "overlay/gamepad_nav.h"

#include "core/odin_log.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void nav_pressed(int active, float value, float previous, int* out);
#endif

namespace overlay {

bool GamepadNavigation::odin_take_pressed(bool active, float value, float previous, int* out) const {
#if NSMBU_HAS_ODIN
    odin_only_log("pressed");
    if (!out)
        return false;
    nav_pressed(active ? 1 : 0, value, previous, out);
    return true;
#else
    (void)active;
    (void)value;
    (void)previous;
    (void)out;
    return false;
#endif
}

void GamepadNavigation::odin_compare_pressed(bool active, float value, float previous, int cxx) const {
#if NSMBU_HAS_ODIN
    int odin = 0;
    nav_pressed(active ? 1 : 0, value, previous, &odin);
    
#else
    (void)active;
    (void)value;
    (void)previous;
    (void)cxx;
#endif
}

}
