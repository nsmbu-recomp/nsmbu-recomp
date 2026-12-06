#pragma once
#include "core/env.h"
#include <cstdint>

namespace script_frame {

constexpr uint64_t kAlignFrame = 1800;

bool odin_take_enabled_value(const char* v, int* out);
void odin_compare_enabled_value(const char* v, int cxx);

inline bool enabled_value_cxx(const char* v) { return v && *v && !(v[0] == '0' && v[1] == 0); }

inline bool enabled_value(const char* v) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = 0;
        if (odin_take_enabled_value(v, &odin))
            return odin != 0;
    }
    env::odin_only_note_fallback();
    const bool cxx = enabled_value_cxx(v);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_enabled_value(v, cxx ? 1 : 0);
    return cxx;
}

bool odin_take_rebase(uint64_t tv, int64_t align_tv, uint64_t* out);
void odin_compare_rebase(uint64_t tv, int64_t align_tv, uint64_t cxx);

inline uint64_t rebase_cxx(uint64_t tv, int64_t align_tv) {
    if (align_tv < 0 || tv < uint64_t(align_tv)) return tv;
    return tv - uint64_t(align_tv) + kAlignFrame;
}

inline uint64_t rebase(uint64_t tv, int64_t align_tv) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint64_t odin = 0;
        if (odin_take_rebase(tv, align_tv, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const uint64_t cxx = rebase_cxx(tv, align_tv);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_rebase(tv, align_tv, cxx);
    return cxx;
}

bool enabled();
void set_align_frame(uint64_t tv);
bool aligned();
uint64_t frame(uint64_t tv);

}
