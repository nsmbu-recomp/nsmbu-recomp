#include "core/odin_log.h"
#include "gfx/vulkan/shader_disk_cache.h"

#include <climits>
#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_disk_checksum(const uint8_t* p, int n, uint64_t* out);
extern "C" void gfx_disk_put(uint64_t value, int bytes, uint8_t* dst, int dst_cap, int* n);
extern "C" void gfx_disk_spirv_valid(const uint32_t* words, int count, bool* out);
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

bool odin_take_put(uint64_t value, size_t bytes, uint8_t* dst, size_t dst_cap, size_t* n) {
#if NSMBU_HAS_ODIN
    if (!n)
        return false;
    if (bytes > 8)
        return false;
    odin_only_log("put");
    int count = 0;
    gfx_disk_put(value, static_cast<int>(bytes), dst, static_cast<int>(dst_cap), &count);
    *n = static_cast<size_t>(count);
    return true;
#else
    (void)value;
    (void)bytes;
    (void)dst;
    (void)dst_cap;
    (void)n;
    return false;
#endif
}

void odin_compare_put(uint64_t value, size_t bytes, const uint8_t* cxx, size_t n) {
#if NSMBU_HAS_ODIN
    int odin_count = 0;
    uint8_t odin_buf[8];
    gfx_disk_put(value, static_cast<int>(bytes), odin_buf, 8, &odin_count);
    if (static_cast<size_t>(odin_count) != n) {
        log_msg("[odin] DIFFER put field=len cpp=%u odin=%u", unsigned(n), unsigned(odin_count));
        return;
    }
    for (size_t i = 0; i < n; ++i) {
        if (cxx[i] != odin_buf[i]) {
            log_msg("[odin] DIFFER put field=byte cpp=%u odin=%u", unsigned(cxx[i]), unsigned(odin_buf[i]));
            return;
        }
    }
#else
    (void)value;
    (void)bytes;
    (void)cxx;
    (void)n;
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

bool odin_take_spirv_valid(const std::vector<uint32_t>& words, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    if (words.size() > static_cast<size_t>(INT_MAX))
        return false;
    odin_only_log("spirv_valid");
    bool result = false;
    const uint32_t* p = words.empty() ? nullptr : words.data();
    gfx_disk_spirv_valid(p, static_cast<int>(words.size()), &result);
    *out = result;
    return true;
#else
    (void)words;
    (void)out;
    return false;
#endif
}

void odin_compare_spirv_valid(const std::vector<uint32_t>& words, bool cxx) {
#if NSMBU_HAS_ODIN
    if (words.size() > static_cast<size_t>(INT_MAX))
        return;
    bool odin = false;
    const uint32_t* p = words.empty() ? nullptr : words.data();
    gfx_disk_spirv_valid(p, static_cast<int>(words.size()), &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER spirv_valid cpp=%d odin=%d", cxx ? 1 : 0, odin ? 1 : 0);
#else
    (void)words;
    (void)cxx;
#endif
}

} // namespace gfxvk::vk::diskcache