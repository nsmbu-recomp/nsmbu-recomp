

#include "input/input.h"
#include "input/input_map.h"
#include "input/motion/motion.h"
#include "core/runtime.h"
#include "hle/pad_players.h"
#include "hle/pro_hold.h"
#include "hle/remote_hold.h"

// The shake check runs after the hold is filled. A Spin button sets the shake
// bit on that hold. The id at +0x168 is the controller channel.
extern "C" void site_02512DB0(Cpu* c) {
    uint32_t self = c->r[3];
    if (!self) return;
    const uint32_t id = ld32(self + 0x168);
    if (!remote_spin_held(id)) return;
    st32(self + 0x10c, remote_with_shake(ld32(self + 0x10c), true));
}

// ControllerWrapper reads the style-table hold here. Drop Jump on a Back press
// before that read, so a menu does not treat east as accept.
extern "C" void site_029F3B24(Cpu* c) {
    uint32_t ctrl = c->r[7];
    if (!ctrl) return;
    st32(ctrl + 0x10c, menu_back_hold(ld32(ctrl + 0x10c), input_map::menu_navigation()));
}

extern "C" void site_02512088(Cpu* c) {
    uint32_t dst = c->r[3], src = c->r[4];
    if (!dst || !src) return;
    const uint32_t analog = pro_analog_dirs((float)ldf32(src + 0x118), (float)ldf32(src + 0x11c));
    st32(src + 0x10c, ld32(src + 0x10c) | analog);
    st32(dst + 0x10c, ld32(dst + 0x10c) | pro_button_hold(ld32(src + 0x10c)));
}

extern "C" void site_0261864C(Cpu* c) {
    if (c->r[3] != 0 && !gamepad_is_player_one() && motion::drives_gamepad()) c->r[3] = 0;
}

extern "C" void f_0250ECAC_orig(Cpu* c);
extern "C" void hook_0250ECAC(Cpu* c) {
    int16_t angle = 0;
    if (c->r[3] && motion::platform_tilt(angle)) st16(c->r[3] + 0x130, (uint16_t)angle);
    f_0250ECAC_orig(c);
}
