#include "hle/pad_players.h"

#include "core/runtime.h"
#include "hle/guest_pad.h"

#include <cstdio>

namespace {

constexpr uint32_t kMainGame = 0x101E7D7C;
constexpr uint32_t kPlayLog = 0x101D4D70;
constexpr uint32_t kPlayLogOwner = 0x101D4D74;
constexpr uint32_t kFieldGame = 0x101D1604;
constexpr uint32_t kPlayerTable = 0x24;
constexpr uint32_t kPlayerSlot = 0x48;

bool guest_ptr(uint32_t ea) {
    if (ea >= mem::kMem2Start && ea < mem::kMem2End) return true;
    if (ea >= mem::kFgBucket && ea < mem::kFgBucket + mem::kFgBucketSize) return true;
    if (ea >= mem::kMem1 && ea < mem::kMem1 + mem::kMem1Size) return true;
    return false;
}

int play_log_choice() {
    const uint32_t slot = GD(kPlayLog);
    if (!guest_ptr(slot)) return -1;
    const uint32_t log = ld32(slot);
    const uint32_t owner_slot = GD(kPlayLogOwner);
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

int entered_players() {
    const uint32_t slot = GD(kFieldGame);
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

uint32_t guest_load(uint32_t slot) {
    const uint32_t mapped = GD(slot);
    if (!guest_ptr(mapped)) return 0;
    const uint32_t value = ld32(mapped);
    return guest_ptr(value) ? value : 0;
}

uint32_t state_id(uint32_t object) {
    if (!guest_ptr(object + 0x1C)) return 0;
    const uint32_t state = ld32(object + 0x1C);
    if (!guest_ptr(state)) return 0;
    return ld32(state);
}

void dump_controllers(uint32_t mgr, char* out, size_t out_size, int* count) {
    *count = -1;
    out[0] = 0;
    if (!guest_ptr(mgr)) return;
    *count = (int)ld32(mgr + 0xDC);
    const uint32_t array = ld32(mgr + 0xE4);
    int n = 0;
    for (int i = 0; i < *count && i < 8 && guest_ptr(array + (uint32_t)i * 4); i++) {
        const uint32_t one = ld32(array + (uint32_t)i * 4);
        const int one_type = guest_ptr(one) ? ld8(one + 0x160) : -1;
        const int one_id = guest_ptr(one) ? (int)ld32(one + 0x168) : -1;
        n += snprintf(out + n, out_size - (size_t)n, "%s%d:%02X", i ? "," : "",
                      one_id, one_type < 0 ? 0xFF : one_type);
        if (n < 0 || (size_t)n >= out_size) break;
    }
}

void log_change_controller() {
    const uint32_t course = guest_load(0x101D15F0);
    if (!course) return;
    const uint32_t pause_menu = guest_ptr(course + 0xD8) ? ld32(course + 0xD8) : 0;
    const uint32_t sheet_e4 = guest_ptr(course + 0xE4) ? ld32(course + 0xE4) : 0;
    const uint32_t sheet_e8 = guest_ptr(course + 0xE8) ? ld32(course + 0xE8) : 0;
    const uint32_t sheet_ec = guest_ptr(course + 0xEC) ? ld32(course + 0xEC) : 0;
    const uint32_t change = guest_ptr(course + 0x100) ? ld32(course + 0x100) : 0;

    const int menu_open = guest_ptr(pause_menu) ? ld8(pause_menu + 0xEDC) : -1;
    const int menu_draw = guest_ptr(pause_menu) ? ld8(pause_menu + 0xEDD) : -1;
    const uint32_t menu_state = guest_ptr(pause_menu) ? state_id(pause_menu) : 0;
    const int e4_open = guest_ptr(sheet_e4) ? ld8(sheet_e4 + 0xED8) : -1;
    const int e8_open = guest_ptr(sheet_e8) ? ld8(sheet_e8 + 0xED8) : -1;
    const int ec_open = guest_ptr(sheet_ec) ? ld8(sheet_ec + 0xED8) : -1;
    const int change_open = guest_ptr(change) ? ld8(change + 0x20D0) : -1;
    const int change_draw = guest_ptr(change) ? ld8(change + 0x20D1) : -1;
    const int change_index = guest_ptr(change) ? (int)ld32(change + 0x20CC) : -1;
    const int change_choice = guest_ptr(change) ? (int)ld32(change + 0x1148) : -1;
    const uint32_t change_state = guest_ptr(change) ? state_id(change) : 0;

    uint32_t trig[5] = {};
    uint32_t hold[5] = {};
    int ids[5] = {-1, -1, -1, -1, -1};
    int types[5] = {-1, -1, -1, -1, -1};
    if (guest_ptr(change)) {
        for (int i = 0; i < 5; i++) {
            const uint32_t wrapper = change + 0x20D4 + (uint32_t)i * 0x194;
            if (!guest_ptr(wrapper + 0x140)) continue;
            trig[i] = ld32(wrapper);
            hold[i] = ld32(wrapper + 0x10C);
            const uint32_t ctrl = ld32(wrapper + 0x140);
            if (!guest_ptr(ctrl)) continue;
            types[i] = ld8(ctrl + 0x160);
            ids[i] = (int)ld32(ctrl + 0x168);
        }
    }

    const uint32_t input_mgr = guest_load(0x101D2DF8);
    const uint32_t cafe_mgr = guest_load(0x101E7EFC);
    int input_count = -1;
    int cafe_count = -1;
    char input[80] = {};
    char cafe[80] = {};
    dump_controllers(input_mgr, input, sizeof input, &input_count);
    dump_controllers(cafe_mgr, cafe, sizeof cafe, &cafe_count);

    static int last_menu_open = -3;
    static int last_menu_draw = -3;
    static uint32_t last_menu_state = 0xFFFFFFFFu;
    static int last_e4 = -3;
    static int last_e8 = -3;
    static int last_ec = -3;
    static int last_change_open = -3;
    static int last_change_draw = -3;
    static int last_change_index = -3;
    static int last_change_choice = -3;
    static uint32_t last_change_state = 0xFFFFFFFFu;
    static uint32_t last_trig[5] = {0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu};
    static uint32_t last_hold[5] = {0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu};
    bool changed = menu_open != last_menu_open || menu_draw != last_menu_draw ||
                   menu_state != last_menu_state || e4_open != last_e4 || e8_open != last_e8 ||
                   ec_open != last_ec || change_open != last_change_open ||
                   change_draw != last_change_draw || change_index != last_change_index ||
                   change_choice != last_change_choice || change_state != last_change_state;
    for (int i = 0; i < 5; i++) {
        if (trig[i] != last_trig[i] || hold[i] != last_hold[i]) changed = true;
    }
    if (!changed) return;
    LOG("[pad] change ui menu=%d/%d state=%08X e4=%d e8=%d ec=%d "
        "sheet=%d/%d index=%d choice=%d state=%08X "
        "w0=%08X/%08X id=%d t=%02X w1=%08X/%08X id=%d t=%02X w4=%08X/%08X id=%d t=%02X "
        "input=%d [%s] cafe=%d [%s]",
        menu_open, menu_draw, menu_state, e4_open, e8_open, ec_open,
        change_open, change_draw, change_index, change_choice, change_state,
        trig[0], hold[0], ids[0], types[0] < 0 ? 0 : types[0],
        trig[1], hold[1], ids[1], types[1] < 0 ? 0 : types[1],
        trig[4], hold[4], ids[4], types[4] < 0 ? 0 : types[4],
        input_count, input, cafe_count, cafe);
    last_menu_open = menu_open;
    last_menu_draw = menu_draw;
    last_menu_state = menu_state;
    last_e4 = e4_open;
    last_e8 = e8_open;
    last_ec = ec_open;
    last_change_open = change_open;
    last_change_draw = change_draw;
    last_change_index = change_index;
    last_change_choice = change_choice;
    last_change_state = change_state;
    for (int i = 0; i < 5; i++) {
        last_trig[i] = trig[i];
        last_hold[i] = hold[i];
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

void restore_host_gamepad() {
    static bool logged_disc = false;
    if (!logged_disc) {
        LOG("[pad] disc controllers: %s", guest_has_pro_controller() ? "Pro Controller" : "Wii Remote");
        logged_disc = true;
    }
    const uint32_t game = ld32(GD(kMainGame));
    if (!guest_ptr(game)) return;
    const int choice = play_log_choice();
    const int entered = entered_players();
    const bool hold = nsmbu_hold_gamepad_clear();
    const bool flag_set = ld8(game + 0x14) != 0;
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
    log_change_controller();
}

bool gamepad_is_player_one() {
    restore_host_gamepad();
    const uint32_t game = ld32(GD(kMainGame));
    if (!guest_ptr(game)) return true;
    return ld8(game + 0x14) != 0;
}
