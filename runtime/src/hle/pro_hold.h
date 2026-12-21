#pragma once

#include <cstdint>

inline uint32_t pro_button_hold(uint32_t s) {
    uint32_t r = 0;
    if (s & 0x2000) r |= 0x1;
    if (s & 0x24) r |= 0x28;
    return r;
}

inline uint32_t menu_back_hold(uint32_t hold, bool menu) {
    if (menu && (hold & 0x1000) && !(hold & 0x800)) hold &= ~0x40u;
    return hold;
}

inline uint32_t pro_analog_dirs(float x, float y) {
    uint32_t r = 0;
    if (y >= 0.5f) r |= 0x00100000;
    if (y <= -0.5f) r |= 0x00200000;
    if (x <= -0.5f) r |= 0x00400000;
    if (x >= 0.5f) r |= 0x00800000;
    return r;
}
