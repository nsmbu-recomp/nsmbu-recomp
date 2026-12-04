#pragma once

#include "input/input.h"

#include <cstdint>

// A Wii Remote held sideways. calcRemote_Core_ keeps these low bits, and the
// game turns remote Up into screen Left. 2 jumps and 1 runs, the same actions
// as A and B on the GamePad. A core remote has no stick, so a stick push
// becomes the matching D-pad bit.
inline uint32_t remote_buttons(uint32_t v) {
    uint32_t out = 0;
    if (v & input::kUp) out |= 0x0002;
    if (v & input::kDown) out |= 0x0001;
    if (v & input::kLeft) out |= 0x0008;
    if (v & input::kRight) out |= 0x0004;
    if (v & input::kPlus) out |= 0x0010;
    if (v & input::kA) out |= 0x0100;
    if (v & input::kB) out |= 0x0200;
    if (v & input::kX) out |= 0x0400;
    if (v & input::kY) out |= 0x0800;
    if (v & input::kMinus) out |= 0x1000;
    if (v & input::kHome) out |= 0x8000;
    return out;
}

inline uint32_t remote_buttons(uint32_t buttons, float x, float y) {
    if (y >= 0.5f) buttons |= input::kUp;
    if (y <= -0.5f) buttons |= input::kDown;
    if (x <= -0.5f) buttons |= input::kLeft;
    if (x >= 0.5f) buttons |= input::kRight;
    return remote_buttons(buttons);
}
