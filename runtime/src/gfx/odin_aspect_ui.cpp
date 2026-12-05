#include "gfx/aspect_ui.h"

#include "core/odin_log.h"

#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void aspect_ui_screen_matrix(const float* values, int count, float width, float height, bool* out);
#endif

namespace aspect::ui {

bool odin_take_screen_matrix(const float* values, size_t count, float width, float height, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("screen_matrix");
    if (!out || count > size_t(INT32_MAX))
        return false;
    aspect_ui_screen_matrix(values, int(count), width, height, out);
    return true;
#else
    (void)values;
    (void)count;
    (void)width;
    (void)height;
    (void)out;
    return false;
#endif
}

void odin_compare_screen_matrix(const float* values, size_t count, float width, float height, bool cxx) {
#if NSMBU_HAS_ODIN
    if (count > size_t(INT32_MAX))
        return;
    bool odin = false;
    aspect_ui_screen_matrix(values, int(count), width, height, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER screen_matrix field=screen cpp=%d odin=%d", int(cxx), int(odin));
#else
    (void)values;
    (void)count;
    (void)width;
    (void)height;
    (void)cxx;
#endif
}

}  // namespace aspect::ui
