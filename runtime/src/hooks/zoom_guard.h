#pragma once

#include <cstdint>

#include "guest_low_page.h"

inline uint32_t zoom_flag_ptr(uint32_t ptr, uint32_t zero_base) {
    return guest_low_page_unmapped(ptr) ? zero_base : ptr;
}