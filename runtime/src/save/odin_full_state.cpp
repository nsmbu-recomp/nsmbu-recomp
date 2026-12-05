#include "save/full_state_header.h"

#include "core/odin_log.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void save_restored_pro(int mode, bool current, int* out);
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
    if (cxx != odin)
        log_msg("[odin] DIFFER restored_pro_controller mode=%d current=%d cpp=%d odin=%d", mode,
                current ? 1 : 0, cxx, odin);
#else
    (void)mode;
    (void)current;
    (void)cxx;
#endif
}

}  // namespace ss
