#include "save/full_state_header.h"

#include "core/odin_log.h"

#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void save_restored_pro(int mode, bool current, int* out);
extern "C" void save_controller_label(int mode, const char** out);
#endif

namespace ss {

bool odin_take_restored_pro(int mode, bool current, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("restored_pro_controller");
    if (!out)
        return false;
    save_restored_pro(mode, current, out);
    return true;
#else
    (void)mode;
    (void)current;
    (void)out;
    return false;
#endif
}

void odin_compare_restored_pro(int mode, bool current, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    save_restored_pro(mode, current, &odin);
    
#else
    (void)mode;
    (void)current;
    (void)cxx;
#endif
}

bool odin_take_controller_label(int mode, const char** out) {
#if NSMBU_HAS_ODIN
    odin_only_log("controller_label");
    if (!out)
        return false;
    save_controller_label(mode, out);
    return true;
#else
    (void)mode;
    (void)out;
    return false;
#endif
}

void odin_compare_controller_label(int mode, const char* cxx) {
#if NSMBU_HAS_ODIN
    const char* odin = nullptr;
    save_controller_label(mode, &odin);
    
#else
    (void)mode;
    (void)cxx;
#endif
}

}  // namespace ss
