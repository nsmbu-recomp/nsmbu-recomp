#pragma once

#include "guest_addr.h"
#include "input/input.h"
#include "ppc.h"

extern "C" bool nsmbu_hold_gamepad_clear();

void restore_host_gamepad();
void probe_pad_logs();
bool gamepad_is_player_one();
bool change_controller_busy();

inline bool should_restore_gamepad(bool play_log_gamepad, bool flag_set, int entered, bool hold) {
    if (hold || flag_set || entered > 1) return false;
    return play_log_gamepad;
}

inline int kpad_player(uint32_t chan, bool gamepad_player) {
    if (chan >= (uint32_t)input::kMaxPlayers) return -1;
    if (gamepad_player && chan == 0) return -1;
    return (int)chan;
}

inline int kpad_source(uint32_t chan, bool gamepad_player, bool pickup = false) {
    if (chan >= (uint32_t)input::kMaxPlayers) return -1;
    if (gamepad_player && chan == 0) return pickup ? 0 : -1;
    return kpad_player(chan, gamepad_player);
}
