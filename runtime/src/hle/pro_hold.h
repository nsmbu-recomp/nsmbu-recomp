#pragma once

#include <cstdint>

// SysController::calcRemote_URCC_ reads the sead hold and ORs the Pro style table
// into the output. That table already copies directions and A, B, X, and Y the
// same way the GamePad table does. calcRemote_Core_ rotates a Wiimote's directions.
// A Pro Controller does not use that rotation. Applying it here makes Up into
// Up and Left, and the other directions move with it.
//
// The Pro table leaves two GamePad results clear. L also sets A. ZL and ZR also
// set X and ZR. Add those bits. The style table supplies the rest.
inline uint32_t pro_button_hold(uint32_t s) {
    uint32_t r = 0;
    if (s & 0x2000) r |= 0x1;
    if (s & 0x24) r |= 0x28;
    return r;
}

// calcRemote_URCC_ reads these source bits after the style table.
// It copies them onto the movement directions and marks that movement analog.
// The D-pad already owns 0x00010000, 0x00020000, 0x00040000, and 0x00080000.
// A stick push must not set those bits.
// The Pro and GamePad style tables set Jump (0x40) from A and from B.
// Decide (0x800) is A only, and Back (0x1000) is B only.
// A menu that accepts on Jump then treats east as accept.
// In a menu, a hold that is Back and not Decide drops Jump, so east goes back.
// In a level the hold is left alone, so east still jumps.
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
