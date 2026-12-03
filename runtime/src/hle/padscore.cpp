#include "mods/mods.h"

#include "crash/crashrec.h"
#include "core/runtime.h"
#include "hle/pad_players.h"
#include "input/input.h"
#include "../input/motion/motion.h"
#include "input/rumble.h"
#include "../mods/pad_inject.h"

namespace interp { bool repeat_input(); uint64_t logic_steps(); }

namespace {
constexpr int32_t kWpadErrNone = 0, kWpadErrNoController = -1;
constexpr int32_t kKpadErrNone = 0, kKpadErrNoController = -2;
constexpr uint8_t kDevURCC = 31, kDevNone = 253, kFormatURCC = 22;

int player_for_channel(uint32_t chan) {
    return kpad_player(chan, gamepad_is_player_one());
}

bool connected(uint32_t chan) {
    const int player = player_for_channel(chan);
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
}

HLE(padscore, KPADInitEx) {}
HLE(padscore, KPADGetMplsWorkSize) { ret(c, 0x5FE0); }
HLE(padscore, KPADSetMplsWorkarea) {}
HLE(padscore, WPADEnableURCC) {}
HLE(padscore, WPADEnableWiiRemote) {}
HLE(padscore, WPADDisconnect) {}

HLE(padscore, WPADControlMotor) {
    uint32_t chan = arg(c, 0), cmd = arg(c, 1);
    if (connected(chan)) {
        TRACE("[pad] WPADControlMotor(%u, %u) -> %s", chan, cmd, cmd ? "rumble" : "stop");
        rumble::pro_motor((uint32_t)player_for_channel(chan), cmd != 0);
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
    if (chan < 4) {
        static int seen[4] = {-1, -1, -1, -1};
        const int now = on ? 1 : 0;
        if (seen[chan] != now) {
            const int player = player_for_channel(chan);
            LOG("[pad] probe chan=%u %s host_player=%d", chan, on ? "connected" : "absent", player >= 0 ? player + 1 : 0);
            seen[chan] = now;
        }
    }
    TRACE("[pad] WPADProbe(%u) -> %s", chan, on ? "pro" : "none");
    if (type) st32(type, on ? kDevURCC : kDevNone);
    ret(c, (uint32_t)(on ? kWpadErrNone : kWpadErrNoController));
}

HLE(padscore, KPADReadEx) {

    uint32_t chan = arg(c, 0), st = arg(c, 1), count = arg(c, 2), err = arg(c, 3);
    const int player = player_for_channel(chan);
    TRACE("[pad] KPADReadEx(%u, %08X, %u) connected=%d", chan, st, count, connected(chan));
    if (!connected(chan) || !st || (int32_t)count <= 0) {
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
    uint32_t hold = pro_buttons(p.buttons);
    memset(mem::ptr(st), 0, 0xF0);
    st8(st + 0x5C, kDevURCC);
    st8(st + 0x5D, 0);
    st8(st + 0x5F, kFormatURCC);
    st32(st + 0x60, hold);
    st32(st + 0x64, hold & ~last[chan]);
    st32(st + 0x68, last[chan] & ~hold);
    last[chan] = hold;
    stf32(st + 0x6C, p.lx); stf32(st + 0x70, p.ly);
    stf32(st + 0x74, p.rx); stf32(st + 0x78, p.ry);
    if (chan < (uint32_t)input::kMaxPlayers) {
        auto side = [](float v) { return v >= 0.5f ? 1 : v <= -0.5f ? -1 : 0; };
        const int bucket = side(p.lx) | (side(p.ly) << 2) | (side(p.rx) << 4) | (side(p.ry) << 6);
        static uint32_t seen_hold[input::kMaxPlayers]{};
        static int seen_bucket[input::kMaxPlayers]{};
        static uint8_t seen_init[input::kMaxPlayers]{};
        if (!seen_init[chan] || hold != seen_hold[chan] || bucket != seen_bucket[chan]) {
            const uint32_t game = ld32(GD(0x101E7D7C));
            const int flag = game ? ld8(game + 0x14) : -1;
            LOG("[pad] kpad chan=%u host_player=%d gamepad_flag=%d hold=%08X buttons=%08X lx=%.2f ly=%.2f rx=%.2f ry=%.2f",
                chan, player >= 0 ? player + 1 : 0, flag, hold, p.buttons, p.lx, p.ly, p.rx, p.ry);
            seen_hold[chan] = hold;
            seen_bucket[chan] = bucket;
            seen_init[chan] = 1;
        }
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
