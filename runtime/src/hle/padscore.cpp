#include "mods/mods.h"

#include "crash/crashrec.h"
#include "core/env.h"
#include "core/runtime.h"
#include "hle/guest_pad.h"
#include "hle/pad_players.h"
#include "hle/remote_hold.h"
#include "input/input.h"
#include "input/input_map.h"
#include "../input/motion/motion.h"
#include "input/rumble.h"
#include "../mods/pad_inject.h"

namespace interp { bool repeat_input(); uint64_t logic_steps(); }

namespace {
constexpr int32_t kWpadErrNone = 0, kWpadErrNoController = -1;
constexpr int32_t kKpadErrNone = 0, kKpadErrNoController = -2;
constexpr uint8_t kDevCore = 0, kDevURCC = 31, kDevNone = 253, kFormatCore = 0, kFormatURCC = 22;

int player_for_channel(uint32_t chan) {
    const bool gamepad_player = gamepad_is_player_one();
    const int player = kpad_player(chan, gamepad_player);
    static int last_map[4] = {-2, -2, -2, -2};
    if (chan < 4 && last_map[chan] != player) {
        LOG("[pad] kpad channel %u -> player %d (%s)", chan, player,
            gamepad_player ? "GamePad player" : "Boost Mode");
        last_map[chan] = player;
    }
    return player;
}

int source_for_channel(uint32_t chan) {
    const bool gamepad_player = gamepad_is_player_one();
    const bool pickup = gamepad_player && change_controller_busy();
    const int player = kpad_source(chan, gamepad_player, pickup);
    static int last_source[4] = {-2, -2, -2, -2};
    if (chan < 4 && last_source[chan] != player) {
        LOG("[pad] kpad channel %u reads player %d (%s)", chan, player,
            gamepad_player ? "GamePad player" : "Boost Mode");
        last_source[chan] = player;
    }
    return player;
}

bool connected(uint32_t chan) {
    const int player = source_for_channel(chan);
    if (player < 0) return false;
    if (player == 0) return true;
    return input::controller_connected(player);
}

uint32_t pro_buttons(uint32_t v) {
    static const uint32_t map[][2] = {
        {input::kUp, 0x1},     {input::kLeft, 0x2},    {input::kZR, 0x4},     {input::kX, 0x8},
        {input::kA, 0x10},     {input::kY, 0x20},      {input::kB, 0x40},     {input::kZL, 0x80},
        {input::kR, 0x200},    {input::kPlus, 0x400},  {input::kHome, 0x800}, {input::kMinus, 0x1000},
        {input::kL, 0x2000},   {input::kDown, 0x4000}, {input::kRight, 0x8000},
        {input::kStickR, 0x10000}, {input::kStickL, 0x20000},
    };
    uint32_t out = 0;
    for (auto& m : map)
        if (v & m[0]) out |= m[1];
    return out;
}

bool kpad_is_remote() {
    const char* forced = env::PRO_CONTROLLER();
    if (forced && (std::strcmp(forced, "2") == 0 || std::strcmp(forced, "remote") == 0 ||
                   std::strcmp(forced, "wiimote") == 0))
        return true;
    return !guest_has_pro_controller();
}
}

HLE(padscore, KPADInitEx) {}
HLE(padscore, KPADGetMplsWorkSize) { ret(c, 0x5FE0); }
HLE(padscore, KPADSetMplsWorkarea) {}
HLE(padscore, WPADEnableURCC) {}
HLE(padscore, WPADEnableWiiRemote) {}
HLE(padscore, WPADDisconnect) {}

HLE(padscore, WPADControlMotor) {
    uint32_t chan = arg(c, 0), cmd = arg(c, 1);
    const int player = player_for_channel(chan);
    if (player >= 0 && connected(chan)) {
        TRACE("[pad] WPADControlMotor(%u, %u) -> %s", chan, cmd, cmd ? "rumble" : "stop");
        rumble::pro_motor((uint32_t)player, cmd != 0);
    }
    ret(c, (uint32_t)kWpadErrNone);
}
HLE(padscore, WPADGetBatteryLevel) { ret(c, 4); }
HLE(padscore, WPADCanSendStreamData) { ret(c, 0); }
HLE(padscore, WPADSendStreamData) { ret(c, (uint32_t)kWpadErrNoController); }
HLE(padscore, WPADControlSpeaker) { ret(c, (uint32_t)kWpadErrNoController); }

HLE(padscore, WPADProbe) {

    uint32_t chan = arg(c, 0), type = arg(c, 1);
    bool on = connected(chan);
    const bool remote = on && kpad_is_remote();
    TRACE("[pad] WPADProbe(%u) -> %s", chan, on ? (remote ? "remote" : "pro") : "none");
    if (type) st32(type, on ? (remote ? kDevCore : kDevURCC) : kDevNone);
    ret(c, (uint32_t)(on ? kWpadErrNone : kWpadErrNoController));
}

HLE(padscore, KPADReadEx) {

    uint32_t chan = arg(c, 0), st = arg(c, 1), count = arg(c, 2), err = arg(c, 3);
    const int player = source_for_channel(chan);
    TRACE("[pad] KPADReadEx(%u, %08X, %u) connected=%d", chan, st, count, connected(chan));
    if (!connected(chan) || !st || (int32_t)count <= 0) {
        remote_set_spin(chan, false);
        if (err) st32(err, (uint32_t)(connected(chan) ? kKpadErrNone : kKpadErrNoController));
        ret(c, 0);
        return;
    }
    static uint32_t last[input::kMaxPlayers] = {};
    static input::PadState last_p[input::kMaxPlayers];
    const bool repeat = interp::repeat_input();
    input::PadState p = repeat ? last_p[chan] : crashrec::read(1 + (int)chan, player);
    if (!repeat) p.buttons |= mods::pad_inject::active(interp::logic_steps());
    last_p[chan] = p;
    if (!repeat && player == 0) motion::right_stick(p.rx, p.ry);
    const bool remote = kpad_is_remote();
    remote_set_spin(chan, remote && remote_spin_button(p.buttons));
    uint32_t hold = remote ? remote_buttons(p.buttons, p.lx, p.ly, input_map::menu_navigation())
                           : pro_buttons(p.buttons);
    const uint32_t pressed = hold & ~last[chan];
    const uint32_t released = last[chan] & ~hold;
    if (chan < 4 && pressed != 0) {
        LOG("[pad] kpad channel %u press %08X player %d", chan, pressed, player);
    }
    memset(mem::ptr(st), 0, 0xF0);
    st8(st + 0x5C, remote ? kDevCore : kDevURCC);
    st8(st + 0x5D, 0);
    st8(st + 0x5F, remote ? kFormatCore : kFormatURCC);
    st32(st + 0x00, hold);
    st32(st + 0x04, pressed);
    st32(st + 0x08, released);
    st32(st + 0x60, hold);
    st32(st + 0x64, pressed);
    st32(st + 0x68, released);
    last[chan] = hold;
    if (!remote) {
        stf32(st + 0x6C, p.lx); stf32(st + 0x70, p.ly);
        stf32(st + 0x74, p.rx); stf32(st + 0x78, p.ry);
    }
    st32(st + 0x7C, 1);
    st32(st + 0x80, 1);
    if (err) st32(err, kKpadErrNone);
    ret(c, 1);
}

HLE(padscore, KPADDisableDPD) {}
HLE(padscore, WENCGetEncodeData) { ret(c, (uint32_t)kWpadErrNoController); }
HLE(padscore, WPADGetSpeakerVolume) { ret(c, 0); }
HLE(padscore, WPADResetAutoSleepTimeCount) {}
HLE(padscore, WPADSetAutoSleepTime) {}
