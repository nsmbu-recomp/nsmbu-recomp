#include "core/odin_log.h"
#include "hooks/cannon_guard.h"

#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" bool interp_cannon_guest_absent(uint32_t addr);
#endif

bool odin_take_cannon_guest_absent(uint32_t addr, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("cannon_guest_absent");
    *out = interp_cannon_guest_absent(addr);
    return true;
#else
    (void)addr;
    (void)out;
    return false;
#endif
}

void odin_compare_cannon_guest_absent(uint32_t addr, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = interp_cannon_guest_absent(addr);
    if (cxx != odin)
        log_msg("[odin] DIFFER cannon_guest_absent addr=%08x cpp=%d odin=%d", addr, (int)cxx, (int)odin);
#else
    (void)addr;
    (void)cxx;
#endif
}