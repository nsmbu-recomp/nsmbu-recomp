#pragma once

#include "guest_addr.h"
#include "input/input.h"
#include "ppc.h"

// True while a directed course return wants MainGame+0x14 left clear.
// The set flag draws a second picture on the TV when the GamePad screen is off.
extern "C" bool nsmbu_hold_gamepad_clear();

// MainGame + 0x14 is the game's single-player GamePad flag (SysController id 0).
// Non-zero: id 0 is the GamePad, and ids 1..3 are controller channels 1..3.
// Zero: ids 0..3 are controller channels 0..3, and the GamePad is not a player.
// The game clears the flag while the GamePad screen is off. Player 1 then arrives
// on a controller channel, so the boot popup sees the wrong buttons and stick.
// Put the flag back while this port is set to the GamePad.
inline void restore_host_gamepad() {
    if (!input::gamepad_controller() || nsmbu_hold_gamepad_clear()) return;
    const uint32_t game = ld32(GD(0x101E7D7C));
    if (game && ld8(game + 0x14) == 0) st8(game + 0x14, 1);
}

inline bool gamepad_is_player_one() {
    const uint32_t game = ld32(GD(0x101E7D7C));
    if (!input::gamepad_controller()) {
        if (game && ld8(game + 0x14)) st8(game + 0x14, 0);
        return false;
    }
    restore_host_gamepad();
    if (!game) return true;
    return ld8(game + 0x14) != 0;
}

// Host player for a KPAD channel. -1 means that channel stays disconnected.
inline int kpad_player(uint32_t chan, bool gamepad_player) {
    if (chan >= (uint32_t)input::kMaxPlayers) return -1;
    if (gamepad_player && chan == 0) return -1;
    return (int)chan;
}
