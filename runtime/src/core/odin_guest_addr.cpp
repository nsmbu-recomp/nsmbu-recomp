#include "guest_addr.h"

#include "core/odin_log.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void guest_code_valid_odin(uint32_t addr, uint32_t lo, uint32_t hi, const GuestChanged* ranges,
                                      unsigned count, int* out);
#endif

bool odin_take_guest_code_valid(uint32_t a, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("guest_code_valid");
    if (!out)
        return false;
    guest_code_valid_odin(a, g_guest_code_lo, g_guest_code_hi, g_guest_changed_code, g_guest_changed_code_count, out);
    return true;
#else
    (void)a;
    (void)out;
    return false;
#endif
}

void odin_compare_guest_code_valid(uint32_t a, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    guest_code_valid_odin(a, g_guest_code_lo, g_guest_code_hi, g_guest_changed_code, g_guest_changed_code_count, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER guest_code_valid addr=%08X cpp=%d odin=%d", a, cxx, odin);
#else
    (void)a;
    (void)cxx;
#endif
}
