#include "hle/pad_players.h"

#include "core/log_detail.h"
#include "core/runtime.h"
#include "guest_addr.h"
#include "hle/guest_pad.h"

#include <cstdio>

namespace {

const uint32_t kMainGame = GD(0x101E7D7C);
const uint32_t kPlayLog = GD(0x101D4D70);
const uint32_t kPlayLogOwner = GD(0x101D4D74);
const uint32_t kFieldGame = GD(0x101D1604);
constexpr uint32_t kPlayerTable = 0x24;
constexpr uint32_t kPlayerSlot = 0x48;

bool guest_ptr(uint32_t ea) {
    if (ea >= mem::kMem2Start && ea < mem::kMem2End) return true;
    if (ea >= mem::kFgBucket && ea < mem::kFgBucket + mem::kFgBucketSize) return true;
    if (ea >= mem::kMem1 && ea < mem::kMem1 + mem::kMem1Size) return true;
    return false;
}

int play_log_choice() {
    const uint32_t slot = kPlayLog;
    if (!guest_ptr(slot)) return -1;
    const uint32_t log = ld32(slot);
    const uint32_t owner_slot = kPlayLogOwner;
    const uint32_t owner = guest_ptr(owner_slot) ? ld32(owner_slot) : 0;
    static uint32_t last_log = 0xFFFFFFFFu;
    static uint32_t last_owner = 0xFFFFFFFFu;
    if (log != last_log || owner != last_owner) {
        LOG("[pad] play-log ptr=%08X owner=%08X", log, owner);
        last_log = log;
        last_owner = owner;
    }
    static int last_known = -1;
    if (!guest_ptr(log)) return last_known;
    const uint32_t off = guest_play_log_drc_off();
    if (!guest_ptr(log + off)) return last_known;
    const int choice = ld8(log + off) != 0 ? 1 : 0;
    static int last_choice = -2;
    if (choice != last_choice) {
        LOG("[pad] play-log choice=%d", choice);
        last_choice = choice;
    }
    last_known = choice;
    return choice;
}

void store_play_log_choice(int choice) {
    const uint32_t slot = kPlayLog;
    if (!guest_ptr(slot)) return;
    const uint32_t log = ld32(slot);
    const uint32_t off = guest_play_log_drc_off();
    if (!guest_ptr(log + off)) return;
    st8(log + off, choice != 0 ? 1 : 0);
    LOG("[pad] play-log store choice=%d", choice != 0 ? 1 : 0);
}

int entered_players() {
    const uint32_t slot = kFieldGame;
    if (!guest_ptr(slot)) return 0;
    const uint32_t field = ld32(slot);
    if (!guest_ptr(field)) return 0;
    int n = 0;
    for (uint32_t i = 0; i < 4; i++) {
        const uint32_t player = field + kPlayerTable + i * kPlayerSlot;
        if (!guest_ptr(player)) break;
        if (ld8(player) != 0) n++;
    }
    return n;
}

uint32_t guest_load(uint32_t mapped) {
    if (!guest_ptr(mapped)) return 0;
    const uint32_t value = ld32(mapped);
    return guest_ptr(value) ? value : 0;
}

uint32_t state_at(uint32_t object, uint32_t method_off) {
    // mState is StateMethod+0x08. The first word of that object is the vtable.
    const uint32_t field = object + method_off + 0x08;
    if (!guest_ptr(field)) return 0;
    const uint32_t state = ld32(field);
    if (!guest_ptr(state)) return 0;
    return ld32(state);
}

uint32_t state_id_at(uint32_t object, uint32_t method_off) {
    // FState+0x08 is the StateID.
    const uint32_t field = object + method_off + 0x08;
    if (!guest_ptr(field)) return 0;
    const uint32_t state = ld32(field);
    if (!guest_ptr(state + 0x08)) return 0;
    const uint32_t id = ld32(state + 0x08);
    return guest_ptr(id) ? id : 0;
}

void read_wrapper(uint32_t wrapper, uint32_t* trig, uint32_t* hold, int* id, int* type) {
    *trig = 0;
    *hold = 0;
    *id = -1;
    *type = -1;
    if (!guest_ptr(wrapper + 0x140)) return;
    *trig = ld32(wrapper);
    *hold = ld32(wrapper + 0x10C);
    const uint32_t ctrl = ld32(wrapper + 0x140);
    if (!guest_ptr(ctrl)) return;
    *type = ld8(ctrl + 0x160);
    *id = (int)ld32(ctrl + 0x168);
}

void log_change_controller() {
    const uint32_t pause = guest_load(GD(0x101D830C));
    const uint32_t windows = guest_load(GD(0x101D15E8));
    const uint32_t game = guest_load(kMainGame);
    const int flag = game ? (ld8(game + 0x14) != 0 ? 1 : 0) : -1;

    int open = -1;
    int draw = -1;
    int pickup = -1;
    int dl = -1;
    uint32_t pause_state = 0;
    int picture[4] = {-1, -1, -1, -1};
    uint32_t trig[5] = {};
    uint32_t hold[5] = {};
    int ids[5] = {-1, -1, -1, -1, -1};
    int types[5] = {-1, -1, -1, -1, -1};
    if (pause) {
        open = ld8(pause + 0xA90);
        draw = ld8(pause + 0xA91);
        pickup = ld8(pause + 0xA92);
        dl = ld8(pause + 0xA94);
        pause_state = state_at(pause, 0x220);
        for (int i = 0; i < 4; i++) picture[i] = ld8(pause + 0xA84 + (uint32_t)i);
        for (int i = 0; i < 5; i++) {
            read_wrapper(pause + 0x2A0 + (uint32_t)i * 0x194, &trig[i], &hold[i], &ids[i],
                         &types[i]);
        }
    }

    int win_active = -1;
    int win_type = -1;
    int win_open = -1;
    int win_visible = -1;
    int win_ctrl = -1;
    int win_pro = -1;
    uint32_t win_trig = 0;
    uint32_t win_hold = 0;
    int win_id = -1;
    int win_wrap_type = -1;
    if (windows) {
        const uint32_t window = windows + 0x10;
        win_active = ld8(windows + 0x22B4);
        win_type = (int)ld32(window + 0x1A90);
        win_open = ld8(window + 0x1AA8);
        win_visible = ld8(window + 0x1AA9);
        win_ctrl = (int)ld32(window + 0x1AA4);
        win_pro = ld8(window + 0x1AB7);
        const int slot = win_ctrl >= 0 && win_ctrl < 5 ? win_ctrl : 0;
        read_wrapper(window + 0x12AC + (uint32_t)slot * 0x194, &win_trig, &win_hold, &win_id,
                     &win_wrap_type);
    }

    static uint32_t last_pause = 0xFFFFFFFFu;
    static uint32_t last_windows = 0xFFFFFFFFu;
    static int last_flag = -3;
    static int last_open = -3;
    static int last_draw = -3;
    static int last_pickup = -3;
    static int last_dl = -3;
    static uint32_t last_state = 0xFFFFFFFFu;
    static int last_picture[4] = {-3, -3, -3, -3};
    static uint32_t last_trig[5] = {0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu};
    static uint32_t last_hold[5] = {0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu};
    static int last_win_active = -3;
    static int last_win_type = -3;
    static int last_win_open = -3;
    static int last_win_visible = -3;
    static int last_win_ctrl = -3;
    static int last_win_pro = -3;
    static uint32_t last_win_trig = 0xFFFFFFFFu;
    static uint32_t last_win_hold = 0xFFFFFFFFu;
    bool changed = pause != last_pause || windows != last_windows || flag != last_flag ||
                   open != last_open || draw != last_draw || pickup != last_pickup ||
                   dl != last_dl || pause_state != last_state || win_active != last_win_active ||
                   win_type != last_win_type || win_open != last_win_open ||
                   win_visible != last_win_visible || win_ctrl != last_win_ctrl ||
                   win_pro != last_win_pro || win_trig != last_win_trig || win_hold != last_win_hold;
    for (int i = 0; i < 4; i++) {
        if (picture[i] != last_picture[i]) changed = true;
    }
    for (int i = 0; i < 5; i++) {
        if (trig[i] != last_trig[i] || hold[i] != last_hold[i]) changed = true;
    }
    if (!changed) return;
    LOG("[pad] pause %08X open=%d draw=%d pickup=%d dl=%d state=%08X flag=%d "
        "pic=%d%d%d%d w0=%08X/%08X id=%d t=%02X w1=%08X/%08X id=%d t=%02X "
        "w4=%08X/%08X id=%d t=%02X win=%08X active=%d type=%d open=%d vis=%d "
        "ctrl=%d pro=%d trig=%08X/%08X id=%d t=%02X",
        pause, open, draw, pickup, dl, pause_state, flag, picture[0], picture[1], picture[2],
        picture[3], trig[0], hold[0], ids[0], types[0] < 0 ? 0 : types[0], trig[1], hold[1],
        ids[1], types[1] < 0 ? 0 : types[1], trig[4], hold[4], ids[4],
        types[4] < 0 ? 0 : types[4], windows, win_active, win_type, win_open, win_visible,
        win_ctrl, win_pro, win_trig, win_hold, win_id, win_wrap_type < 0 ? 0 : win_wrap_type);
    last_pause = pause;
    last_windows = windows;
    last_flag = flag;
    last_open = open;
    last_draw = draw;
    last_pickup = pickup;
    last_dl = dl;
    last_state = pause_state;
    for (int i = 0; i < 4; i++) last_picture[i] = picture[i];
    for (int i = 0; i < 5; i++) {
        last_trig[i] = trig[i];
        last_hold[i] = hold[i];
    }
    last_win_active = win_active;
    last_win_type = win_type;
    last_win_open = win_open;
    last_win_visible = win_visible;
    last_win_ctrl = win_ctrl;
    last_win_pro = win_pro;
    last_win_trig = win_trig;
    last_win_hold = win_hold;
}

void log_change_style() {
    const uint32_t style = guest_load(GD(0x101D4264));
    int flags[4] = {-1, -1, -1, -1};
    int done = -1;
    int cancel = -1;
    int shown = -1;
    int pro = -1;
    int timer = -1;
    uint32_t state = 0;
    uint32_t state_id = 0;
    uint32_t trig0 = 0, hold0 = 0, trig1 = 0, hold1 = 0;
    int id0 = -1, type0 = -1, id1 = -1, type1 = -1;
    if (style) {
        for (int i = 0; i < 4; i++) flags[i] = ld8(style + 0x1FC + (uint32_t)i);
        done = ld8(style + 0x3EE);
        cancel = ld8(style + 0x3F1);
        shown = ld8(style + 0x3F2);
        pro = ld8(style + 0x3F8);
        timer = (int)ld32(style + 0x3F4);
        state = state_at(style, 0x214);
        state_id = state_id_at(style, 0x214);
        read_wrapper(style + 0x50, &trig0, &hold0, &id0, &type0);
        read_wrapper(style + 0x228, &trig1, &hold1, &id1, &type1);
    }
    static uint32_t last_style = 0xFFFFFFFFu;
    static uint32_t last_state = 0xFFFFFFFFu;
    static uint32_t last_state_id = 0xFFFFFFFFu;
    static int last_timer = -3;
    static int last_done = -3;
    static int last_cancel = -3;
    static int last_shown = -3;
    static int last_pro = -3;
    static int last_flags[4] = {-3, -3, -3, -3};
    static uint32_t last_trig0 = 0xFFFFFFFFu;
    static uint32_t last_hold0 = 0xFFFFFFFFu;
    static uint32_t last_trig1 = 0xFFFFFFFFu;
    static uint32_t last_hold1 = 0xFFFFFFFFu;
    const bool timer_mark = timer != last_timer &&
                            (timer == 90 || timer == 0 || (timer < 0 && last_timer >= 0) ||
                             timer > last_timer);
    bool changed = style != last_style || state != last_state || state_id != last_state_id ||
                   timer_mark || done != last_done || cancel != last_cancel ||
                   shown != last_shown || pro != last_pro || trig0 != last_trig0 ||
                   hold0 != last_hold0 || trig1 != last_trig1 || hold1 != last_hold1;
    for (int i = 0; i < 4; i++) {
        if (flags[i] != last_flags[i]) changed = true;
    }
    if (!changed) return;
    LOG("[pad] style %08X state=%08X id=%08X timer=%d done=%d cancel=%d show=%d pro=%d "
        "flags=%d%d%d%d w0=%08X/%08X id=%d t=%02X w1=%08X/%08X id=%d t=%02X",
        style, state, state_id, timer, done, cancel, shown, pro, flags[0], flags[1], flags[2],
        flags[3], trig0, hold0, id0, type0 < 0 ? 0 : type0, trig1, hold1, id1,
        type1 < 0 ? 0 : type1);
    last_style = style;
    last_state = state;
    last_state_id = state_id;
    last_timer = timer;
    last_done = done;
    last_cancel = cancel;
    last_shown = shown;
    last_pro = pro;
    last_trig0 = trig0;
    last_hold0 = hold0;
    last_trig1 = trig1;
    last_hold1 = hold1;
    for (int i = 0; i < 4; i++) last_flags[i] = flags[i];
}

void log_change_parent() {
    const uint32_t parent = guest_load(GD(0x101D1904));
    uint32_t state_id = 0;
    int mode = -1;
    int index = -1;
    int ready = -1;
    int result = -1;
    if (parent) {
        state_id = state_id_at(parent, 0x1048);
        mode = (int)ld32(parent + 0x18C);
        index = (int)ld32(parent + 0x04);
        const uint32_t child = parent + 0x58 + (uint32_t)(index >= 0 && index < 2 ? index : 0) * 0xEFC;
        if (guest_ptr(child + 0xEF5)) {
            ready = ld8(child + 0xEF5);
            result = (int)ld32(child + 0xEF0);
        }
    }
    static uint32_t last_parent = 0xFFFFFFFFu;
    static uint32_t last_state_id = 0xFFFFFFFFu;
    static int last_mode = -3;
    static int last_index = -3;
    static int last_ready = -3;
    static int last_result = -3;
    if (parent == last_parent && state_id == last_state_id && mode == last_mode &&
        index == last_index && ready == last_ready && result == last_result)
        return;
    LOG("[pad] parent %08X id=%08X mode=%d index=%d ready=%d result=%d", parent, state_id, mode,
        index, ready, result);
    last_parent = parent;
    last_state_id = state_id;
    last_mode = mode;
    last_index = index;
    last_ready = ready;
    last_result = result;
}

void log_cafe_pads() {
    const uint32_t slot = GD(0x101E7EFC);
    if (!guest_ptr(slot)) return;
    const uint32_t mgr = ld32(slot);
    if (!guest_ptr(mgr) || !guest_ptr(mgr + 0xE4)) return;
    const uint32_t count = ld32(mgr + 0xDC);
    const uint32_t array = ld32(mgr + 0xE4);
    if (!guest_ptr(array) || count > 32) return;
    const uint32_t remote_vt = GD(0x1018EAA4);
    const uint32_t sys_vt = GD(0x100BF504);
    int remote_n = 0;
    int sys_n = 0;
    for (uint32_t i = 0; i < count; i++) {
        const uint32_t entry = array + i * 4;
        if (!guest_ptr(entry)) break;
        const uint32_t ctrl = ld32(entry);
        if (!guest_ptr(ctrl) || !guest_ptr(ctrl + 0x168)) continue;
        const uint32_t vt = ld32(ctrl + 0x158);
        if (vt == remote_vt && remote_n < 4) {
            const int chan = (int)ld32(ctrl + 0x15C);
            const int type = ld8(ctrl + 0x160);
            const int last = ld8(ctrl + 0x161);
            const int on = ld8(ctrl + 0x162);
            static int last_chan[4] = {-3, -3, -3, -3};
            static int last_type[4] = {-3, -3, -3, -3};
            static int last_last[4] = {-3, -3, -3, -3};
            static int last_on[4] = {-3, -3, -3, -3};
            static uint32_t last_ptr[4] = {};
            if (ctrl != last_ptr[remote_n] || chan != last_chan[remote_n] ||
                type != last_type[remote_n] || last != last_last[remote_n] ||
                on != last_on[remote_n]) {
                LOG("[pad] remote %d ptr=%08X chan=%d type=%02X last=%02X on=%d", remote_n, ctrl,
                    chan, type, last, on);
                last_ptr[remote_n] = ctrl;
                last_chan[remote_n] = chan;
                last_type[remote_n] = type;
                last_last[remote_n] = last;
                last_on[remote_n] = on;
            }
            remote_n++;
        } else if (vt == sys_vt && sys_n < 5) {
            const int on = ld8(ctrl + 0x15C);
            const int type = ld8(ctrl + 0x160);
            const int id = (int)ld32(ctrl + 0x168);
            static int last_on[5] = {-3, -3, -3, -3, -3};
            static int last_type[5] = {-3, -3, -3, -3, -3};
            static int last_id[5] = {-3, -3, -3, -3, -3};
            static uint32_t last_ptr[5] = {};
            if (ctrl != last_ptr[sys_n] || on != last_on[sys_n] || type != last_type[sys_n] ||
                id != last_id[sys_n]) {
                LOG("[pad] sys %d ptr=%08X id=%d on=%d type=%02X", sys_n, ctrl, id, on, type);
                last_ptr[sys_n] = ctrl;
                last_on[sys_n] = on;
                last_type[sys_n] = type;
                last_id[sys_n] = id;
            }
            sys_n++;
        }
    }
}

void log_role(int flag, int choice, int entered, bool gamepad_player, bool restored) {
    static int last_flag = -2;
    static int last_choice = -2;
    static int last_entered = -1;
    static int last_player = -1;
    if (flag == last_flag && choice == last_choice && entered == last_entered &&
        (int)gamepad_player == last_player && !restored)
        return;
    LOG("[pad] role %s flag=%d play-log=%d entered=%d%s",
        gamepad_player ? "GamePad player" : "Boost Mode", flag, choice, entered,
        restored ? " restored" : "");
    last_flag = flag;
    last_choice = choice;
    last_entered = entered;
    last_player = gamepad_player ? 1 : 0;
}

} // namespace

bool change_controller_busy() {
    const uint32_t style = guest_load(GD(0x101D4264));
    if (!style) return false;
    // Idle style id. Change Controller moves off this id until the switch finishes.
    // The world map can set style+0x1FD while that idle id stays current.
    const uint32_t id = state_id_at(style, 0x214);
    return id && id != GD(0x1020DAC0);
}

void restore_host_gamepad() {
    static bool logged_disc = false;
    if (!logged_disc) {
        LOG("[pad] disc controllers: %s", guest_has_pro_controller() ? "Pro Controller" : "Wii Remote");
        logged_disc = true;
    }
    const uint32_t game = ld32(kMainGame);
    if (!guest_ptr(game)) return;
    int choice = play_log_choice();
    const int entered = entered_players();
    const bool hold = nsmbu_hold_gamepad_clear();
    const bool flag_set = ld8(game + 0x14) != 0;
    // Change Controller XORs the live flag. Store that choice before restore
    // puts the GamePad player back from the old play-log byte.
    if (choice >= 0 && change_controller_busy()) {
        const int live = flag_set ? 1 : 0;
        if (live != choice) {
            store_play_log_choice(live);
            choice = live;
        }
    }
    if (!flag_set) {
        static int last_clear_choice = -2;
        static int last_clear_entered = -1;
        if (choice != last_clear_choice || entered != last_clear_entered) {
            LOG("[pad] flag clear play-log=%d entered=%d hold=%d", choice, entered, hold ? 1 : 0);
            last_clear_choice = choice;
            last_clear_entered = entered;
        }
    }
    // Before the play log exists, keep the GamePad player so the title accepts A.
    // The map can drop that object. Keep the last boot-card or Change Controller choice.
    const bool want_gamepad = choice < 0 ? true : choice != 0;
    const bool restored = should_restore_gamepad(want_gamepad, flag_set, entered, hold);
    if (restored) st8(game + 0x14, 1);
    const int flag = ld8(game + 0x14) != 0 ? 1 : 0;
    log_role(flag, choice, entered, flag != 0, restored);
}

void probe_pad_logs() {
    if (!log_detail::on(log_detail::kInput)) return;
    log_change_controller();
    log_change_style();
    log_change_parent();
    log_cafe_pads();
}

bool gamepad_is_player_one() {
    restore_host_gamepad();
    const uint32_t game = ld32(kMainGame);
    if (!guest_ptr(game)) return true;
    return ld8(game + 0x14) != 0;
}
