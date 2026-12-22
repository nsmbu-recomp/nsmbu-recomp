#pragma once

#include <cstdint>

#include "guest_low_page.h"

inline uint32_t layout_count_ptr(uint32_t layout, uint32_t count_ptr, uint32_t zero_count) {
    return guest_low_page_unmapped(layout) ? zero_count : count_ptr;
}

inline uint32_t layout_flag_base(uint32_t obj, uint32_t stand_in) {
    return guest_low_page_unmapped(obj) ? stand_in : obj;
}