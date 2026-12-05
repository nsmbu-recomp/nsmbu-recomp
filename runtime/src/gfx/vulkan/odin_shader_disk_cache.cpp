#include "core/odin_log.h"
#include "gfx/vulkan/shader_disk_cache.h"

#include <climits>
#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_disk_checksum(const uint8_t* p, int n, uint64_t* out);
#endif

namespace gfxvk::vk::diskcache {

bool odin_take_checksum(const uint8_t* p, size_t n, uint64_t* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    if (!p && n > 0)
        return false;
    if (n > static_cast<size_t>(INT_MAX))
        return false;
    odin_only_log("checksum");
    gfx_disk_checksum(p, static_cast<int>(n), out);
    return true;
#else
    (void)p;
    (void)n;
    (void)out;
    return false;
#endif
}

void odin_compare_checksum(const uint8_t* p, size_t n, uint64_t cxx) {
#if NSMBU_HAS_ODIN
    if (!p && n > 0)
        return;
    if (n > static_cast<size_t>(INT_MAX))
        return;
    uint64_t odin = 0;
    gfx_disk_checksum(p, static_cast<int>(n), &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER checksum cpp=%llu odin=%llu", (unsigned long long)cxx, (unsigned long long)odin);
#else
    (void)p;
    (void)n;
    (void)cxx;
#endif
}

} // namespace gfxvk::vk::diskcache