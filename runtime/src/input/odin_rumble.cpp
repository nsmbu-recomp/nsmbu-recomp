#include "input/rumble.h"

#include "core/odin_log.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void rumble_active(int pro_on, uint64_t pro_time, uint32_t nbits, uint64_t start, uint64_t now, int* out);
extern "C" void rumble_level(int pro_on, uint64_t pro_time, uint32_t nbits, uint64_t start, const uint8_t* pattern,
                             uint64_t now, uint64_t window, float* out);
#endif

namespace rumble {

bool odin_take_active(bool pro_on, uint64_t pro_time, uint32_t nbits, uint64_t start, uint64_t now, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("active");
    if (!out)
        return false;
    rumble_active(pro_on ? 1 : 0, pro_time, nbits, start, now, out);
    return true;
#else
    (void)pro_on;
    (void)pro_time;
    (void)nbits;
    (void)start;
    (void)now;
    (void)out;
    return false;
#endif
}

void odin_compare_active(bool pro_on, uint64_t pro_time, uint32_t nbits, uint64_t start, uint64_t now, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    rumble_active(pro_on ? 1 : 0, pro_time, nbits, start, now, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER active cpp=%d odin=%d", cxx, odin);
#else
    (void)pro_on;
    (void)pro_time;
    (void)nbits;
    (void)start;
    (void)now;
    (void)cxx;
#endif
}

bool odin_take_level(bool pro_on, uint64_t pro_time, uint32_t nbits, uint64_t start, const uint8_t* pattern, uint64_t now,
                     uint64_t window, float* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("level");
    if (!out)
        return false;
    rumble_level(pro_on ? 1 : 0, pro_time, nbits, start, pattern, now, window, out);
    return true;
#else
    (void)pro_on;
    (void)pro_time;
    (void)nbits;
    (void)start;
    (void)pattern;
    (void)now;
    (void)window;
    (void)out;
    return false;
#endif
}

void odin_compare_level(bool pro_on, uint64_t pro_time, uint32_t nbits, uint64_t start, const uint8_t* pattern,
                        uint64_t now, uint64_t window, float cxx) {
#if NSMBU_HAS_ODIN
    float odin = 0;
    rumble_level(pro_on ? 1 : 0, pro_time, nbits, start, pattern, now, window, &odin);
    const bool nan = cxx != cxx && odin != odin;
    const float gap = cxx > odin ? cxx - odin : odin - cxx;
    if (!nan && gap > 1e-5f)
        log_msg("[odin] DIFFER level cpp=%.6f odin=%.6f", cxx, odin);
#else
    (void)pro_on;
    (void)pro_time;
    (void)nbits;
    (void)start;
    (void)pattern;
    (void)now;
    (void)window;
    (void)cxx;
#endif
}

}
