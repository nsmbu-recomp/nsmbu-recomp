#include "save/portable_state.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" uint32_t pstate_crc32(const uint8_t* data, size_t n, uint32_t crc);
extern "C" bool pstate_blob_check(const char* text, char* why, size_t why_cap);
#endif

void pstate::odin_compare_crc32(const void* data, size_t n, uint32_t crc, uint32_t cxx) {
#if NSMBU_HAS_ODIN
    const uint8_t* bytes = nullptr;
    if (n != 0)
        bytes = static_cast<const uint8_t*>(data);
    const uint32_t odin = pstate_crc32(bytes, n, crc);
    if (cxx != odin) {
        log_msg("[odin] DIFFER crc32 n=%zu crc=%08X cpp=%08X odin=%08X", n, crc, cxx, odin);
    }
#else
    (void)data;
    (void)n;
    (void)crc;
    (void)cxx;
#endif
}
