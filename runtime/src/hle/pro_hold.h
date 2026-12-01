#pragma once

#include <cstdint>

// SysController::calcRemote_Core_ rewrites the sead hold before the style table.
// A Pro Controller skips that rewrite. Its up bit is then the GamePad's right bit,
// and A, B, X, and Y land on the wrong actions.
inline uint32_t core_remote_hold(uint32_t s) {
    uint32_t r = s;
    if (s & 0x80) r |= 0x10;
    if (s & 0x40) r |= 0x800;
    else r &= ~0x800u;
    if (s & 0x80) r |= 0x1000;
    else r &= ~0x1000u;
    if (s & 0x2) r |= 0x4;
    else r &= ~0x4u;
    if (s & 0x80000) r |= 0x10000;
    else r &= ~0x10000u;
    if (s & 0x40000) r |= 0x20000;
    else r &= ~0x20000u;
    if (s & 0x10000) r |= 0x40000;
    else r &= ~0x40000u;
    if (s & 0x20000) r |= 0x80000;
    else r &= ~0x80000u;
    return r;
}

// The GamePad style table also sets bit 0 from L, and the shoulder bits from C and Z.
// The Pro table leaves those clear. Add them before that table runs.
inline uint32_t pro_button_hold(uint32_t s) {
    uint32_t r = core_remote_hold(s);
    if (s & 0x2000) r |= 0x1;
    if (s & 0x24) r |= 0x28;
    return r;
}
