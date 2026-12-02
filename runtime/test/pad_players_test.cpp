#include <cassert>
#include <cstdint>
#include "hle/pad_players.h"
#include "hle/pro_hold.h"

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
    return 0;
}
