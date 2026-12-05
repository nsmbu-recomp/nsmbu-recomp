#include "guest_addr.h"

#include "core/odin_log.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void guest_code_valid_odin(uint32_t addr, uint32_t lo, uint32_t hi, const GuestChanged* ranges,
                                      unsigned count, int* out);
extern "C" void guest_shift_odin(const GuestStep* steps, unsigned n, uint32_t canon, uint32_t* out);
extern "C" void guest_data_valid_odin(uint32_t addr, uint32_t lo, uint32_t hi, int* out);
extern "C" void guest_code_range_odin(uint32_t canon_lo, uint32_t canon_hi, uint32_t code_lo, uint32_t code_hi,
                                     const GuestChanged* ranges, unsigned range_count, const GuestStep* steps,
                                     unsigned step_count, int* out);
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

bool odin_take_guest_shift(const GuestStep* steps, unsigned n, uint32_t canon, uint32_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("guest_shift");
    if (!out)
        return false;
    guest_shift_odin(steps, n, canon, out);
    return true;
#else
    (void)steps;
    (void)n;
    (void)canon;
    (void)out;
    return false;
#endif
}

void odin_compare_guest_shift(const GuestStep* steps, unsigned n, uint32_t canon, uint32_t cxx) {
#if NSMBU_HAS_ODIN
    uint32_t odin = 0;
    guest_shift_odin(steps, n, canon, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER guest_shift canon=%08X cpp=%08X odin=%08X", canon, cxx, odin);
#else
    (void)steps;
    (void)n;
    (void)canon;
    (void)cxx;
#endif
}

bool odin_take_guest_code_range(uint32_t canon_lo, uint32_t canon_hi, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("guest_code_range_ok");
    if (!out)
        return false;
    guest_code_range_odin(canon_lo, canon_hi, g_guest_code_lo, g_guest_code_hi, g_guest_changed_code,
                          g_guest_changed_code_count, g_guest_code_steps, g_guest_code_step_count, out);
    return true;
#else
    (void)canon_lo;
    (void)canon_hi;
    (void)out;
    return false;
#endif
}

void odin_compare_guest_code_range(uint32_t canon_lo, uint32_t canon_hi, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    guest_code_range_odin(canon_lo, canon_hi, g_guest_code_lo, g_guest_code_hi, g_guest_changed_code,
                          g_guest_changed_code_count, g_guest_code_steps, g_guest_code_step_count, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER guest_code_range_ok lo=%08X hi=%08X cpp=%d odin=%d", canon_lo, canon_hi, cxx, odin);
#else
    (void)canon_lo;
    (void)canon_hi;
    (void)cxx;
#endif
}

bool odin_take_guest_data_valid(uint32_t a, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("guest_data_valid");
    if (!out)
        return false;
    guest_data_valid_odin(a, g_guest_data_lo, g_guest_data_hi, out);
    return true;
#else
    (void)a;
    (void)out;
    return false;
#endif
}

void odin_compare_guest_data_valid(uint32_t a, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    guest_data_valid_odin(a, g_guest_data_lo, g_guest_data_hi, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER guest_data_valid addr=%08X cpp=%d odin=%d", a, cxx, odin);
#else
    (void)a;
    (void)cxx;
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
