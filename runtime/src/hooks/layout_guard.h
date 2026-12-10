#pragma once

#include <cstdint>

// A missing layout part is a null pointer. The file-select code then reads
// offset 0xAC and faults at guest address 0xAC (#101).
inline bool layout_guest_absent(uint32_t addr) { return addr < 0x10000u; }

// When the part is missing, the register loop must see a count of zero.
inline uint32_t layout_count_ptr(uint32_t layout, uint32_t count_ptr, uint32_t zero_count) {
    return layout_guest_absent(layout) ? zero_count : count_ptr;
}

// File select then loads a flag at offset 0x44 and faults at guest address 0x44 (#126).
inline uint32_t layout_flag_base(uint32_t obj, uint32_t stand_in) {
    return layout_guest_absent(obj) ? stand_in : obj;
}
