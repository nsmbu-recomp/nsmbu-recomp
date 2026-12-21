#pragma once

#include "input/input.h"

#include <cstdint>

inline uint32_t remote_buttons(uint32_t v, bool menu = false) {
    uint32_t out = 0;
    if (v & input::kUp) out |= 0x0002;
    if (v & input::kDown) out |= 0x0001;
    if (v & input::kLeft) out |= 0x0008;
    if (v & input::kRight) out |= 0x0004;
    if (v & input::kPlus) out |= 0x0010;
    if (v & input::kA) out |= 0x0100;
    if (v & input::kB) out |= menu ? 0x0200 : 0x0100;
    if (v & input::kX) out |= 0x0200;
    if (v & input::kY) out |= 0x0200;
    if (v & input::kMinus) out |= 0x1000;
    if (v & input::kHome) out |= 0x8000;
    return out;
}

inline uint32_t remote_buttons(uint32_t buttons, float x, float y, bool menu = false) {
    if (y >= 0.5f) buttons |= input::kUp;
    if (y <= -0.5f) buttons |= input::kDown;
    if (x <= -0.5f) buttons |= input::kLeft;
    if (x >= 0.5f) buttons |= input::kRight;
    return remote_buttons(buttons, menu);
}

inline constexpr uint32_t kRemoteShake = 0x8;

inline bool remote_spin_button(uint32_t buttons) {
    return (buttons & (input::kL | input::kR | input::kZL | input::kZR)) != 0;
}

inline uint32_t remote_with_shake(uint32_t hold, bool spin) {
    if (spin) hold |= kRemoteShake;
    return hold;
}

inline bool* remote_spin_down() {
    static bool down[4] = {};
    return down;
}

inline void remote_set_spin(uint32_t chan, bool on) {
    if (chan < 4) remote_spin_down()[chan] = on;
}

inline bool remote_spin_held(uint32_t chan) {
    return chan < 4 && remote_spin_down()[chan];
}
