#pragma once

#include <cstdint>

#include "core/env.h"

// A guest pointer in the first 64 KiB is the null page.
// The World 1 castle cannon passes those pointers into light copies and course teardown (#82).
inline bool cannon_guest_absent_cxx(uint32_t addr) { return addr < 0x10000u; }

bool odin_take_cannon_guest_absent(uint32_t addr, bool* out);
void odin_compare_cannon_guest_absent(uint32_t addr, bool cxx);

inline bool cannon_guest_absent(uint32_t addr) {
    if (env::ODIN_ONLY.enabled()) {
        bool odin = false;
        if (odin_take_cannon_guest_absent(addr, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = cannon_guest_absent_cxx(addr);
    if (env::ODIN.enabled())
        odin_compare_cannon_guest_absent(addr, cxx);
    return cxx;
}