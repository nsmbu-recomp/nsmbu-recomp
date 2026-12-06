#pragma once
#include "core/env.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace interp::picture {

struct Submitted {
    std::vector<uint8_t> bytes;
};

inline void snapshot_cxx(Submitted& pic, const void* live, size_t n) {
    const auto* p = static_cast<const uint8_t*>(live);
    if (!p || n == 0) {
        pic.bytes.clear();
        return;
    }
    pic.bytes.assign(p, p + n);
}

bool odin_take_snapshot(const void* live, size_t n, uint8_t* dst, size_t dst_cap, size_t* out_n);
void odin_compare_snapshot(const void* live, size_t n, const uint8_t* cxx, size_t cxx_n);

inline void snapshot(Submitted& pic, const void* live, size_t n) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        std::vector<uint8_t> buf(n);
        size_t out_n = 0;
        if (odin_take_snapshot(live, n, buf.data(), buf.size(), &out_n)) {
            if (out_n == 0)
                pic.bytes.clear();
            else
                pic.bytes.assign(buf.data(), buf.data() + out_n);
            return;
        }
    }
    env::odin_only_note_fallback();
    snapshot_cxx(pic, live, n);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_snapshot(live, n, pic.bytes.data(), pic.bytes.size());
}

inline bool copied_is_cxx(const Submitted& pic, const void* submitted, size_t n) {
    if (!submitted || pic.bytes.size() != n) return false;
    return std::memcmp(pic.bytes.data(), submitted, n) == 0;
}

bool odin_take_copied_is(const uint8_t* bytes, size_t bytes_n, const void* submitted, size_t n, bool* out);
void odin_compare_copied_is(const uint8_t* bytes, size_t bytes_n, const void* submitted, size_t n, bool cxx);

inline bool copied_is(const Submitted& pic, const void* submitted, size_t n) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_copied_is(pic.bytes.data(), pic.bytes.size(), submitted, n, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = copied_is_cxx(pic, submitted, n);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_copied_is(pic.bytes.data(), pic.bytes.size(), submitted, n, cxx);
    return cxx;
}

}