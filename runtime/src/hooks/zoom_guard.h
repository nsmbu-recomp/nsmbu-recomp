#pragma once

#include <cstdint>

// Course-select zoom reads a flag at pointer+1. Pointer 0x11D faults at 0x11E (#102).
inline bool zoom_guest_absent(uint32_t addr) { return addr < 0x10000u; }

inline uint32_t zoom_flag_ptr(uint32_t ptr, uint32_t zero_base) {
    return zoom_guest_absent(ptr) ? zero_base : ptr;
}
