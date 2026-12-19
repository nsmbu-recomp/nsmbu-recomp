#pragma once

#include "guest_addr.h"
#include "input/input.h"
#include "ppc.h"

// True while a directed course return wants MainGame+0x14 left clear.
// The set flag draws a second picture on the TV when the GamePad screen is off.
extern "C" bool nsmbu_hold_gamepad_clear();

// MainGame + 0x14 is the game's single-player GamePad flag (SysController id 0).
// Non-zero: id 0 is the GamePad, and ids 1..3 are controller channels 1..3.
// Zero: ids 0..3 are controller channels 0..3, and the GamePad is Boost Mode.
// The play-log byte is the choice from the boot cards and Change Controller.
// A door, the world map, or GamePad screen Off can clear the live flag while
// that choice is still GamePad. Put the live flag back only in that case.
// The map can drop the play-log object. Keep the last known choice then.
void restore_host_gamepad();
void probe_pad_logs();
bool gamepad_is_player_one();
bool change_controller_busy();

// Restore the live flag when the stored choice is GamePad, the flag is clear,
// and no second player has joined. A hold leaves a directed return clear.
inline bool should_restore_gamepad(bool play_log_gamepad, bool flag_set, int entered, bool hold) {
    if (hold || flag_set || entered > 1) return false;
    return play_log_gamepad;
}

// Host player for a KPAD channel. -1 means that channel is not a character pad.
inline int kpad_player(uint32_t chan, bool gamepad_player) {
    if (chan >= (uint32_t)input::kMaxPlayers) return -1;
    if (gamepad_player && chan == 0) return -1;
    return (int)chan;
}

// Host player whose buttons a KPAD channel reads.
// Channel 0 stays disconnected while the GamePad is player one.
// Change Controller moves the style off the idle id. Channel 0 then
// reads player 0 so the game can see a Wii Remote or Pro Controller button.
inline int kpad_source(uint32_t chan, bool gamepad_player, bool pickup = false) {
    if (chan >= (uint32_t)input::kMaxPlayers) return -1;
    if (gamepad_player && chan == 0) return pickup ? 0 : -1;
    return kpad_player(chan, gamepad_player);
}
