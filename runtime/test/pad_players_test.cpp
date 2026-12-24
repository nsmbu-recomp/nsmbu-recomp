#include <cassert>
#include <cstdint>
#include "hle/pad_players.h"
#include "hle/pro_hold.h"
#include "hle/remote_hold.h"

int main() {
    assert(kpad_player(0, true) == -1);
    assert(kpad_player(1, true) == 1);
    assert(kpad_player(2, true) == 2);
    assert(kpad_player(3, true) == 3);
    assert(kpad_player(4, true) == -1);
    assert(kpad_player(0, false) == 0);
    assert(kpad_player(1, false) == 1);
    assert(kpad_player(2, false) == 2);
    assert(kpad_player(3, false) == 3);
    assert(kpad_player(4, false) == -1);

    assert(kpad_source(0, true) == -1);
    assert(kpad_source(0, true, true) == 0);
    assert(kpad_source(1, true) == 1);
    assert(kpad_source(0, false) == 0);
    assert(kpad_source(4, true) == -1);

    assert(should_restore_gamepad(true, false, 0, false));
    assert(should_restore_gamepad(true, false, 1, false));
    assert(!should_restore_gamepad(true, true, 1, false));
    assert(!should_restore_gamepad(true, false, 2, false));
    assert(!should_restore_gamepad(true, false, 1, true));
    assert(!should_restore_gamepad(false, false, 1, false));

    assert(pro_button_hold(0) == 0);
    assert(pro_button_hold(0x1) == 0);
    assert(pro_button_hold(0x10000) == 0);
    assert(pro_button_hold(0x20000) == 0);
    assert(pro_button_hold(0x40000) == 0);
    assert(pro_button_hold(0x80000) == 0);
    assert(pro_button_hold(0x2000) == 0x1);
    assert(pro_button_hold(0x4) == 0x28);
    assert(pro_button_hold(0x20) == 0x28);
    assert(pro_button_hold(0x2004) == 0x29);
    assert(menu_back_hold(0x1040, false) == 0x1040);
    assert(menu_back_hold(0x1040, true) == 0x1000);
    assert(menu_back_hold(0x840, true) == 0x840);
    assert(menu_back_hold(0x1840, true) == 0x1840);
    assert(menu_back_hold(0x1090, true) == 0x1090);
    assert(menu_back_hold(0x40, true) == 0x40);

    assert(pro_analog_dirs(0, 0) == 0);
    assert(pro_analog_dirs(0.4f, 0.4f) == 0);
    assert(pro_analog_dirs(0, 1) == 0x00100000);
    assert(pro_analog_dirs(0, -1) == 0x00200000);
    assert(pro_analog_dirs(-1, 0) == 0x00400000);
    assert(pro_analog_dirs(1, 0) == 0x00800000);
    assert((pro_analog_dirs(1, 1) & 0x000F0000) == 0);

    assert(remote_buttons(input::kUp) == 0x0002);
    assert(remote_buttons(input::kDown) == 0x0001);
    assert(remote_buttons(input::kLeft) == 0x0008);
    assert(remote_buttons(input::kRight) == 0x0004);
    assert(remote_buttons(input::kPlus) == 0x0010);
    assert(remote_buttons(input::kA) == 0x0100);
    assert(remote_buttons(input::kB) == 0x0100);
    assert(remote_buttons(input::kA | input::kB) == 0x0100);
    assert(remote_buttons(input::kB, true) == 0x0200);
    assert(remote_buttons(input::kA, true) == 0x0100);
    assert(remote_buttons(input::kB | input::kX) == (0x0100 | 0x0200));
    assert(remote_buttons(input::kB | input::kX, true) == 0x0200);
    assert(remote_buttons(input::kX) == 0x0200);
    assert(remote_buttons(input::kY) == 0x0200);
    assert(remote_buttons(input::kX | input::kY) == 0x0200);
    assert(remote_buttons(input::kMinus) == 0x1000);
    assert(remote_buttons(input::kHome) == 0x8000);
    assert(remote_buttons(0, 0.f, 1.f) == 0x0002);
    assert(remote_buttons(0, 0.f, -1.f) == 0x0001);
    assert(remote_buttons(0, -1.f, 0.f) == 0x0008);
    assert(remote_buttons(0, 1.f, 0.f) == 0x0004);
    assert(remote_buttons(0, 0.4f, 0.4f) == 0);
    assert(remote_buttons(input::kA, 1.f, 0.f) == (0x0100 | 0x0004));
    assert(remote_buttons(input::kL) == 0);
    assert(remote_buttons(input::kR) == 0);
    assert(remote_buttons(input::kZL) == 0);
    assert(remote_buttons(input::kZR) == 0);
    assert(remote_buttons(input::kStickL) == 0);
    assert(remote_buttons(input::kStickR) == 0);

    assert(!remote_spin_button(0));
    assert(!remote_spin_button(input::kA));
    assert(remote_spin_button(input::kL));
    assert(remote_spin_button(input::kR));
    assert(remote_spin_button(input::kZL));
    assert(remote_spin_button(input::kZR));
    assert(remote_with_shake(0x0100, false) == 0x0100);
    assert(remote_with_shake(0x0100, true) == (0x0100 | 0x8));
    remote_set_spin(0, false);
    remote_set_spin(1, true);
    remote_set_spin(4, true);
    assert(!remote_spin_held(0));
    assert(remote_spin_held(1));
    assert(!remote_spin_held(4));
    remote_set_spin(1, false);
    return 0;
}
