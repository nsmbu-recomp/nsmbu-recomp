#pragma once

#include <stdint.h>

static inline int guest_low_page_absent(uint32_t addr) { return addr < 0x10000u; }

#ifdef __cplusplus
inline bool guest_low_page_unmapped(uint32_t addr) { return guest_low_page_absent(addr) != 0; }
#endif