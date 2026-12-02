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
