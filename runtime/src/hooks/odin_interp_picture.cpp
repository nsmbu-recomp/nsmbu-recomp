#include "core/odin_log.h"
#include "hooks/interp_picture.h"

#include <cstdint>
#include <cstring>
#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" bool interp_picture_snapshot(const uint8_t* live, size_t n, uint8_t* dst, size_t dst_cap, size_t* out_n);
extern "C" bool interp_picture_copied_is(const uint8_t* bytes, size_t bytes_n, const uint8_t* submitted, size_t n);
#endif

bool interp::picture::odin_take_snapshot(const void* live, size_t n, uint8_t* dst, size_t dst_cap, size_t* out_n) {
#if NSMBU_HAS_ODIN
    if (!out_n)
        return false;
    odin_only_log("snapshot");
    return interp_picture_snapshot(static_cast<const uint8_t*>(live), n, dst, dst_cap, out_n);
#else
    (void)live;
    (void)n;
    (void)dst;
    (void)dst_cap;
    (void)out_n;
    return false;
#endif
}

void interp::picture::odin_compare_snapshot(const void* live, size_t n, const uint8_t* cxx, size_t cxx_n) {
#if NSMBU_HAS_ODIN
    size_t odin_n = 0;
    std::vector<uint8_t> odin_buf(n);
    if (!interp_picture_snapshot(static_cast<const uint8_t*>(live), n, odin_buf.data(), odin_buf.size(), &odin_n) ||
        odin_n != cxx_n || (cxx_n != 0 && !cxx) ||
        (cxx_n != 0 && std::memcmp(cxx, odin_buf.data(), cxx_n) != 0))
        log_msg("[odin] DIFFER snapshot n=%zu cxx_n=%zu odin_n=%zu", n, cxx_n, odin_n);
#else
    (void)live;
    (void)n;
    (void)cxx;
    (void)cxx_n;
#endif
}

bool interp::picture::odin_take_copied_is(const uint8_t* bytes, size_t bytes_n, const void* submitted, size_t n,
                                            bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("copied_is");
    *out = interp_picture_copied_is(bytes, bytes_n, static_cast<const uint8_t*>(submitted), n);
    return true;
#else
    (void)bytes;
    (void)bytes_n;
    (void)submitted;
    (void)n;
    (void)out;
    return false;
#endif
}

void interp::picture::odin_compare_copied_is(const uint8_t* bytes, size_t bytes_n, const void* submitted, size_t n,
                                              bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = interp_picture_copied_is(bytes, bytes_n, static_cast<const uint8_t*>(submitted), n);
    if (odin != cxx)
        log_msg("[odin] DIFFER copied_is bytes_n=%zu n=%zu cpp=%d odin=%d", bytes_n, n, cxx ? 1 : 0, odin ? 1 : 0);
#else
    (void)bytes;
    (void)bytes_n;
    (void)submitted;
    (void)n;
    (void)cxx;
#endif
}