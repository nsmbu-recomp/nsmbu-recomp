#include "core/odin_log.h"
#include "save/portable_state.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" uint32_t pstate_crc32(const uint8_t* data, size_t n, uint32_t crc);
extern "C" void pstate_seal_savedata(uint8_t* block, size_t n);
extern "C" void pstate_seal_nsmbu_savedata(uint8_t* block, size_t n);
extern "C" bool pstate_nsmbu_savedata_ok(const uint8_t* data, size_t n);
extern "C" bool pstate_blob_check(const char* text, char* why, size_t why_cap);
extern "C" void pstate_savedata_ok(const uint8_t* block, size_t n, int* out);
#endif

bool pstate::odin_take_crc32(const void* data, size_t n, uint32_t crc, uint32_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("crc32");
    const uint8_t* bytes = n != 0 ? static_cast<const uint8_t*>(data) : nullptr;
    *out = pstate_crc32(bytes, n, crc);
    return true;
#else
    (void)data;
    (void)n;
    (void)crc;
    (void)out;
    return false;
#endif
}

bool pstate::odin_take_seal_savedata(std::vector<uint8_t>& block) {
#if NSMBU_HAS_ODIN
    odin_only_log("seal_savedata");
    pstate_seal_savedata(block.empty() ? nullptr : block.data(), block.size());
    return true;
#else
    (void)block;
    return false;
#endif
}

bool pstate::odin_take_savedata_ok(const uint8_t* data, size_t n, int* out) {
#if NSMBU_HAS_ODIN
    if (!out) return false;
    odin_only_log("savedata_checksum_ok");
    pstate_savedata_ok(data, n, out);
    return true;
#else
    (void)data;
    (void)n;
    (void)out;
    return false;
#endif
}

void pstate::odin_compare_savedata_ok(const uint8_t* data, size_t n, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    pstate_savedata_ok(data, n, &odin);
    if (odin != cxx) log_msg("[odin] DIFFER savedata_checksum_ok cpp=%d odin=%d", cxx, odin);
#else
    (void)data;
    (void)n;
    (void)cxx;
#endif
}

bool pstate::odin_take_seal_nsmbu_savedata(std::vector<uint8_t>& block) {
#if NSMBU_HAS_ODIN
    odin_only_log("seal_nsmbu_savedata");
    pstate_seal_nsmbu_savedata(block.empty() ? nullptr : block.data(), block.size());
    return true;
#else
    (void)block;
    return false;
#endif
}

bool pstate::odin_take_nsmbu_savedata_ok(const uint8_t* data, size_t n, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("nsmbu_savedata_ok");
    *out = pstate_nsmbu_savedata_ok(data, n);
    return true;
#else
    (void)data;
    (void)n;
    (void)out;
    return false;
#endif
}

bool pstate::odin_take_blob_check(const char* text, bool* ok, std::string& why) {
#if NSMBU_HAS_ODIN
    odin_only_log("blob_check");
    char why_buf[256] = {};
    *ok = pstate_blob_check(text != nullptr ? text : "", why_buf, sizeof why_buf);
    if (!*ok)
        why = why_buf;
    return true;
#else
    (void)text;
    (void)ok;
    (void)why;
    return false;
#endif
}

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

void pstate::odin_compare_seal_savedata(const uint8_t* before, size_t before_n, const uint8_t* after,
                                        size_t after_n) {
#if NSMBU_HAS_ODIN
    std::vector<uint8_t> odin;
    if (before == nullptr || before_n == 0) {
        pstate_seal_savedata(nullptr, 0);
    } else {
        odin.assign(before, before + before_n);
        pstate_seal_savedata(odin.data(), odin.size());
    }

    if (after_n != 0 && after == nullptr) {
        log_msg("[odin] DIFFER seal_savedata n=%zu cpp0=00 odin0=00", before_n);
        return;
    }

    const size_t odin_n = odin.size();
    const size_t max_n = std::max(after_n, odin_n);
    uint8_t cpp0 = 0;
    uint8_t odin0 = 0;
    bool differ = before_n != after_n;

    for (size_t i = 0; i < max_n; i++) {
        const uint8_t c = i < after_n ? after[i] : 0;
        const uint8_t o = i < odin_n ? odin[i] : 0;
        if (c != o) {
            differ = true;
            cpp0 = i < after_n ? after[i] : 0;
            odin0 = i < odin_n ? odin[i] : 0;
            break;
        }
    }

    if (differ && cpp0 == 0 && odin0 == 0 && before_n != after_n) {
        const size_t i = std::min(after_n, odin_n);
        if (after_n > odin_n)
            cpp0 = after[i];
        else if (odin_n > after_n)
            odin0 = odin[i];
    }

    if (differ) {
        log_msg("[odin] DIFFER seal_savedata n=%zu cpp0=%02X odin0=%02X", before_n, cpp0, odin0);
    }
#else
    (void)before;
    (void)before_n;
    (void)after;
    (void)after_n;
#endif
}

void pstate::odin_compare_seal_nsmbu_savedata(const uint8_t* before, size_t before_n, const uint8_t* after,
                                                size_t after_n) {
#if NSMBU_HAS_ODIN
    std::vector<uint8_t> odin;
    if (before == nullptr || before_n == 0) {
        pstate_seal_nsmbu_savedata(nullptr, 0);
    } else {
        odin.assign(before, before + before_n);
        pstate_seal_nsmbu_savedata(odin.data(), odin.size());
    }

    if (after_n != 0 && after == nullptr) {
        log_msg("[odin] DIFFER seal_nsmbu_savedata n=%zu cpp0=00 odin0=00", before_n);
        return;
    }

    const size_t odin_n = odin.size();
    const size_t max_n = std::max(after_n, odin_n);
    uint8_t cpp0 = 0;
    uint8_t odin0 = 0;
    bool differ = before_n != after_n;

    for (size_t i = 0; i < max_n; i++) {
        const uint8_t c = i < after_n ? after[i] : 0;
        const uint8_t o = i < odin_n ? odin[i] : 0;
        if (c != o) {
            differ = true;
            cpp0 = i < after_n ? after[i] : 0;
            odin0 = i < odin_n ? odin[i] : 0;
            break;
        }
    }

    if (differ && cpp0 == 0 && odin0 == 0 && before_n != after_n) {
        const size_t i = std::min(after_n, odin_n);
        if (after_n > odin_n)
            cpp0 = after[i];
        else if (odin_n > after_n)
            odin0 = odin[i];
    }

    if (differ) {
        log_msg("[odin] DIFFER seal_nsmbu_savedata n=%zu cpp0=%02X odin0=%02X", before_n, cpp0, odin0);
    }
#else
    (void)before;
    (void)before_n;
    (void)after;
    (void)after_n;
#endif
}

void pstate::odin_compare_nsmbu_savedata_ok(const uint8_t* data, size_t n, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = pstate_nsmbu_savedata_ok(data, n);
    if (cxx != odin) {
        log_msg("[odin] DIFFER nsmbu_savedata_ok n=%zu cpp=%d odin=%d", n, cxx ? 1 : 0, odin ? 1 : 0);
    }
#else
    (void)data;
    (void)n;
    (void)cxx;
#endif
}

void pstate::odin_compare_blob_check(const char* text, bool cxx, const char* cxx_why) {
#if NSMBU_HAS_ODIN
    char why_buf[256] = {};
    const bool odin = pstate_blob_check(text != nullptr ? text : "", why_buf, sizeof why_buf);
    const char* why = cxx_why != nullptr ? cxx_why : "";
    bool differ = cxx != odin;
    if (!differ && !cxx && std::strcmp(why, why_buf) != 0) differ = true;
    if (differ) {
        log_msg("[odin] DIFFER blob_check cpp=%d odin=%d why=%s odin_why=%s", cxx ? 1 : 0, odin ? 1 : 0, why,
                why_buf);
    }
#else
    (void)text;
    (void)cxx;
    (void)cxx_why;
#endif
}
