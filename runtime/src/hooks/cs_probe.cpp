#include "core/runtime.h"
#include "hooks/cannon_guard.h"
#include "hooks/interp.h"
#include "hooks/mii_draw.h"
#include "mods/packages.h"
#include "mods/pad_inject.h"
#include "mods/sdk/nsmbu.h"
#include "guest_addr.h"
#include "gfx/display_modes.h"
#include "input/input.h"
#include "input/input_map.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

extern "C" void f_02994164_orig(Cpu* c);
extern "C" void nsmbu_note_scene_src(uint32_t src, uint32_t factory);
extern "C" void f_0226FBC4_orig(Cpu* c);
extern "C" void f_021E0288_orig(Cpu* c);
extern "C" void f_024BD86C_orig(Cpu* c);
extern "C" void f_024BE4FC_orig(Cpu* c);
extern "C" void f_024BFA50_orig(Cpu* c);
extern "C" void f_0252F900_orig(Cpu* c);
extern "C" void f_0252D9C0_orig(Cpu* c);
extern "C" void f_025CF020_orig(Cpu* c);
extern "C" void f_024E25F4_orig(Cpu* c);
extern "C" void f_024E29B8_orig(Cpu* c);
extern "C" void f_024EFE58_orig(Cpu* c);
extern "C" void f_024F009C_orig(Cpu* c);
extern "C" void f_02091C80_orig(Cpu* c);
extern "C" void f_02093FB8_orig(Cpu* c);
extern "C" void f_0202E5B8_orig(Cpu* c);
extern "C" void f_029C4AF0_orig(Cpu* c);

static const uint32_t kAreaTask = GD(0x101D1598);
static const uint32_t kMiiCentral = GD(0x101D2CC4);
static const uint32_t kCourseInfo = GD(0x101D18EC);
static const uint32_t kCourseSelectMgr = GD(0x101CBE14);
static const uint32_t kCourseSelectMap = GD(0x101CBD34);
static const uint32_t kFieldGame = GD(0x101D1604);
static const uint32_t kMainGame = GD(0x101E7D7C);
static const uint32_t kSaveMgr = GD(0x101E7DA4);
static const uint32_t kAglRenderer = GD(0x101E8A2C);
static const uint32_t kCourseSelectTask = GD(0x101CC96C);
static const uint32_t kMapScreen = GD(0x101D2E40);
static const uint32_t kMapClearState = GD(0x101FD3C8);
static const uint32_t kActorMgr = GD(0x101C30C8);
static const uint32_t kMapPlayerProfile = 854u;
static const uint32_t kActorArraySize = 520u;
static const uint32_t kSaveSlotSize = 0x204u;
static const uint32_t kPathNodeSize = 0x68;

static bool course_pair_ok(uint8_t world, uint8_t course) {
    return world != 0xFFu && world <= 8u && course != 0xFFu;
}

static bool read_course_info(uint8_t* world_out, uint8_t* course_out) {
    uint32_t info = ld32(kCourseInfo);
    if (info == 0) return false;
    uint8_t world = ld8(info + 0x10);
    uint8_t course = ld8(info + 0x11);
    uint8_t next_world = ld8(info + 0x1C);
    uint8_t next_course = ld8(info + 0x1D);
    if (course_pair_ok(next_world, next_course) && (next_world != world || next_course != course)) {
        world = next_world;
        course = next_course;
    }
    if (world == 0xFFu || course == 0xFFu) {
        const uint8_t now_world = ld8(info + 0x00);
        const uint8_t now_course = ld8(info + 0x01);
        if ((world == 0xFFu || world > 8u) && now_world != 0xFFu) world = now_world;
        if (course == 0xFFu && now_course != 0xFFu) course = now_course;
    }
    if (world_out) *world_out = world;
    if (course_out) *course_out = course;
    return true;
}

static bool course_banner_state(uint8_t g[3], uint8_t* world_out, uint8_t* course_out) {
    uint8_t world = 0;
    uint8_t course = 0;
    if (!read_course_info(&world, &course)) return false;
    int display = (int)course + 1;
    if (display < 1 || display > 999) return false;
    char buf[4];
    int n = snprintf(buf, sizeof(buf), "%d", display);
    if (n < 1 || n > 3) return false;
    g[0] = g[1] = g[2] = 0xFF;
    for (int i = 0; i < n; i++) {
        int d = buf[i] - '0';
        g[i] = (d >= 1 && d <= 5) ? (uint8_t)(d - 1) : 0xFF;
    }
    if (world_out) *world_out = world;
    if (course_out) *course_out = course;
    return true;
}

static bool in_mem2(uint32_t ea) {
    return ea >= mem::kMem2Start && ea < mem::kMem2End;
}

static bool checkpoint_missing() {
    uint32_t field_game = ld32(kFieldGame);
    if (field_game == 0) return true;
    return (int32_t)ld32(field_game + 0x10) < 0;
}

static uint32_t cs_get_path(uint32_t mgr, uint32_t world, uint32_t section) {
    uint32_t idx = (world << 1) + section;
    if (idx >= 0x12u) return 0;
    return ld32(mgr + 0x60u + idx * 4u);
}

static uint32_t cs_get_node(uint32_t path, uint32_t node_idx) {
    if (path == 0 || node_idx >= 0x100u) return 0;
    return path + 0x10u + node_idx * kPathNodeSize;
}

static bool node_name_matches(uint32_t node, const char* want) {
    if (!in_mem2(node)) return false;
    uint32_t p = ld32(node);
    if (!in_mem2(p) || ld8(p) < 0x20 || ld8(p) >= 0x7F) return false;
    return mem::read_cstr(p) == want;
}

static bool find_course_map_node(uint8_t world, uint8_t course, uint32_t* section_out,
                                 uint32_t* node_idx_out, uint32_t* cp_index_out) {
    uint32_t mgr = ld32(kCourseSelectMgr);
    if (mgr == 0) return false;
    char want[8];
    snprintf(want, sizeof(want), "W%u%02u", (unsigned)world + 1u, (unsigned)course + 1u);
    for (uint32_t section = 0; section < 2u; section++) {
        uint32_t path = cs_get_path(mgr, world, section);
        if (path == 0 || !in_mem2(path)) continue;
        for (uint32_t node_idx = 0; node_idx < 0x100u; node_idx++) {
            uint32_t node = cs_get_node(path, node_idx);
            if (!in_mem2(node) || node + kPathNodeSize > mem::kMem2End) break;
            if (!node_name_matches(node, want)) continue;
            if (section_out) *section_out = section;
            if (node_idx_out) *node_idx_out = node_idx;
            if (cp_index_out) *cp_index_out = node_idx;
            return true;
        }
    }
    return false;
}

static void write_checkpoint(uint32_t data, int32_t index, uint8_t world, uint8_t course,
                             uint8_t file, uint8_t goto_no, const uint8_t banner[3]) {
    st32(data + 0x00u, (uint32_t)index);
    st8(data + 0x04u, world);
    st8(data + 0x05u, course);
    st8(data + 0x06u, file);
    st8(data + 0x07u, goto_no);
    st32(data + 0x08u, 0);
    st8(data + 0x0Cu, 0xFF);
    st8(data + 0x0Du, 0xFF);
    st8(data + 0x0Eu, 0xFF);
    st8(data + 0x0Fu, 0xFF);
    const uint32_t slot = (uint32_t)index < 2u ? (uint32_t)index : 0u;
    st8(data + 0x0Eu + slot, 0);
    for (int i = 0; i < 3; i++) st8(data + 0x10u + (uint32_t)i, banner[i]);
}

static void seed_player_map_fields(uint32_t player, uint32_t node, uint8_t world, uint32_t section,
                                   uint32_t course_slot, bool pack_create_pos) {
    if (player == 0 || !in_mem2(player)) return;
    st32(player + 0xF0u, world);
    st32(player + 0xF4u, section);
    st32(player + 0xF8u, 0);
    st32(player + 0xFCu, course_slot);
    if (node == 0 || !in_mem2(node) || node + 0x4Cu >= mem::kMem2End) return;
    const double x = ldf32(node + 0x44u);
    const double y = ldf32(node + 0x48u);
    const double z = ldf32(node + 0x4Cu);
    if (player + 0x58u < mem::kMem2End) {
        stf32(player + 0x50u, x);
        stf32(player + 0x54u, y);
        stf32(player + 0x58u, z);
    }
    if (pack_create_pos && player + 0x118u < mem::kMem2End) {
        stf32(player + 0x110u, x);
        stf32(player + 0x114u, y);
        stf32(player + 0x118u, z);
    }
}

static bool g_left_course = false;
static bool g_return_camera_set = false;
static bool g_map_unlock_sent = false;
static bool g_open_return_seeded = false;
static void sync_directed_controller();
static bool g_directed_pose = false;
static bool g_have_pack = false;
static uint8_t g_directed_world = 0;
static uint8_t g_directed_course = 0;
static bool g_banner_entry_armed = false;

static bool map_pose_override_active() {
    return g_left_course || g_directed_pose;
}

static bool banner_digits_for_course(uint8_t course, uint8_t banner[3]) {
    int display = (int)course + 1;
    if (display < 1 || display > 999) return false;
    char buf[4];
    int n = snprintf(buf, sizeof(buf), "%d", display);
    if (n < 1 || n > 3) return false;
    banner[0] = banner[1] = banner[2] = 0xFF;
    for (int i = 0; i < n; i++) {
        int d = buf[i] - '0';
        banner[i] = (d >= 1 && d <= 5) ? (uint8_t)(d - 1) : 0xFF;
    }
    return true;
}

static void write_field_banner_digits(uint8_t course) {
    uint8_t banner[3];
    if (!banner_digits_for_course(course, banner)) return;
    uint32_t field_game = ld32(kFieldGame);
    if (field_game == 0 || !in_mem2(field_game)) return;
    const uint32_t base = field_game + 0x10u + 0x13Du;
    if (base + 3u > mem::kMem2End) return;
    for (int i = 0; i < 3; i++) st8(base + (uint32_t)i, banner[i]);
}

static bool override_course(uint8_t* world, uint8_t* course) {
    if (g_have_pack && (g_directed_pose || g_left_course)) {
        *world = g_directed_world;
        *course = g_directed_course;
        return course_pair_ok(*world, *course);
    }
    return read_course_info(world, course);
}

static bool opened_node(uint32_t* node_out) {
    uint8_t world = 0;
    uint8_t course = 0;
    if (!override_course(&world, &course)) return false;
    uint32_t section = 0;
    uint32_t node_idx = 0;
    if (!find_course_map_node(world, course, &section, &node_idx, nullptr)) return false;
    uint32_t mgr = ld32(kCourseSelectMgr);
    uint32_t path = mgr != 0 ? cs_get_path(mgr, world, section) : 0;
    uint32_t node = cs_get_node(path, node_idx);
    if (node == 0 || !in_mem2(node) || node + 0x60u >= mem::kMem2End) return false;
    if (node_out) *node_out = node;
    return true;
}

static int camera_rail_index(uint32_t world, uint32_t section, const char* want) {
    uint32_t mgr = ld32(kCourseSelectMgr);
    if (!in_mem2(mgr)) return -1;
    uint32_t idx = (world << 1) + section;
    if (idx >= 0x12u) return -1;
    uint32_t path = ld32(mgr + 0x18u + idx * 4u);
    if (!in_mem2(path)) return -1;
    uint32_t count = ld32(path + 0x1Cu);
    if (count > 64u) count = 64u;
    for (uint32_t i = 0; i < count; i++) {
        uint32_t entry = path + 0x28u + i * 0x448u;
        if (!in_mem2(entry) || entry + 0xC0u >= mem::kMem2End) break;
        auto name_eq = [](uint32_t ea, const char* s) {
            int len = 0;
            for (; s[len] != 0; len++) {
                if (!in_mem2(ea + (uint32_t)len) || ld8(ea + (uint32_t)len) != (uint8_t)s[len]) return false;
            }
            return in_mem2(ea + (uint32_t)len) && ld8(ea + (uint32_t)len) == 0;
        };
        uint32_t text = ld32(entry + 0xB4u);
        if (in_mem2(text) && name_eq(text, want)) return (int)i;
        if (name_eq(entry + 0xB4u, want)) return (int)i;
    }
    return -1;
}

static bool find_named_map_node(const char* want, uint32_t* node_out) {
    uint32_t mgr = ld32(kCourseSelectMgr);
    if (mgr == 0 || !in_mem2(mgr)) return false;
    for (uint32_t slot = 0; slot < 0x12u; slot++) {
        uint32_t path = ld32(mgr + 0x60u + slot * 4u);
        if (!in_mem2(path)) continue;
        for (uint32_t node_idx = 0; node_idx < 0x100u; node_idx++) {
            uint32_t node = cs_get_node(path, node_idx);
            if (!in_mem2(node) || node + kPathNodeSize > mem::kMem2End) break;
            if (!node_name_matches(node, want)) continue;
            if (node_out) *node_out = node;
            return true;
        }
    }
    return false;
}

static float guest_f(uint32_t ea) {
    return (float)ldf32(ea);
}

static bool world_coord(float v) {
    return v > -100000.f && v < 100000.f;
}

static void write_map_camera_pose(uint32_t game, uint32_t world, uint32_t section, uint32_t node_idx) {
    if (game + 0x1ECu > mem::kMem2End) return;
    st32(game + 0x1ACu, world);
    st32(game + 0x1B0u, section);
    st32(game + 0x1B4u, node_idx);
    st32(game + 0x1C8u, world);
    st32(game + 0x1CCu, section);
    st32(game + 0x1D0u, node_idx);
    st32(game + 0x1D4u, world);
    st32(game + 0x1D8u, section);
    st32(game + 0x1DCu, node_idx);
    st32(game + 0x1E0u, world);
    st32(game + 0x1E4u, section);
    st32(game + 0x1E8u, node_idx);
}

static bool seed_map_return_pose(uint32_t player, bool pack_create_pos) {
    if (!map_pose_override_active()) return false;
    uint8_t world = 0;
    uint8_t course = 0;
    if (!override_course(&world, &course)) return false;
    if (!course_pair_ok(world, course)) return false;
    uint32_t section = 0;
    uint32_t node_idx = 0;
    if (!find_course_map_node(world, course, &section, &node_idx, nullptr)) return false;
    uint32_t course_slot = 0;
    uint32_t game = ld32(kMainGame);
    if (game == 0) return false;
    st32(game + 0x19Cu, world);
    st32(game + 0x1A0u, section);
    st32(game + 0x1A4u, node_idx);
    st32(game + 0x1A8u, course);
    write_map_camera_pose(game, world, section, node_idx);
    char rail_name[8];
    snprintf(rail_name, sizeof(rail_name), "W%u%02u", (unsigned)world + 1u, (unsigned)course + 1u);
    int rail = camera_rail_index(world, section, rail_name);
    if (rail >= 0) st32(game + 0x1B4u, (uint32_t)rail);
    {
        uint8_t banner[3];
        uint8_t bw = 0;
        uint8_t bc = 0;
        if (!course_banner_state(banner, &bw, &bc)) {
            banner[0] = banner[1] = banner[2] = 0xFF;
        }
        uint32_t field_game = ld32(kFieldGame);
        if (field_game != 0 && (checkpoint_missing() || map_pose_override_active())) {
            uint32_t info = ld32(kCourseInfo);
            uint8_t file = info != 0 ? ld8(info + 0x12) : 0;
            uint32_t data = field_game + 0x10u;
            int32_t cur = (int32_t)ld32(data);
            // 0x0259A6B4 shows the red midway mark when this index is >= 0.
            // Slots 0 and 1 are a flag the course collected. The map node is not.
            bool collected = cur >= 0 && cur < 2 && cur != (int32_t)node_idx &&
                             ld8(data + 0x04u) == world && ld8(data + 0x05u) == course;
            if (!collected) write_checkpoint(data, -1, world, course, file, 0xFF, banner);
        }
    }
    uint32_t mgr = ld32(kCourseSelectMgr);
    uint32_t path = mgr != 0 ? cs_get_path(mgr, world, section) : 0;
    uint32_t node = cs_get_node(path, node_idx);
    uint32_t save_mgr = ld32(kSaveMgr);
    uint32_t savedata = save_mgr != 0 ? ld32(save_mgr + 0x24u) : 0;
    if (in_mem2(savedata) && savedata + 0x10u + 3u * kSaveSlotSize < mem::kMem2End) {
        uint8_t file = ld8(savedata + 0x07u);
        if (file >= 3u) file = 0;
        uint32_t slot = savedata + 0x10u + (uint32_t)file * kSaveSlotSize;
        st8(slot + 0x04u, (uint8_t)(world + 1u));
        st8(slot + 0x05u, (uint8_t)section);
        st8(slot + 0x06u, (uint8_t)node_idx);
        st8(slot + 0x43u, (uint8_t)node_idx);
    }
    if (node != 0 && in_mem2(node)) {
        int32_t slot = (int32_t)ld32(node + 0x58u);
        if (slot >= 0) course_slot = (uint32_t)slot;
    }
    seed_player_map_fields(player, node, world, section, course_slot, pack_create_pos);
    return rail >= 0;
}

// Directed open can start at a CourseData file + NextGoto instead of course1.
// file is the 0-based CourseData::getFile index (course3.bin → 2).
// goto_no is the NextGoto id inside that file (8-43 FinalBoss → 7).
// setCourse_Story copies these when the checkpoint index is not -1.
static bool g_story_entrance_set = false;
static uint8_t g_story_entrance_file = 0;
static uint8_t g_story_entrance_goto = 0xFF;

extern "C" void nsmbu_set_story_entrance(uint8_t file, uint8_t goto_no) {
    g_story_entrance_set = true;
    g_story_entrance_file = file;
    g_story_entrance_goto = goto_no;
}

extern "C" void nsmbu_arm_story_checkpoint(uint8_t world, uint8_t course) {
    if (world > 8u) return;
    uint32_t field_game = ld32(kFieldGame);
    if (field_game == 0 || !in_mem2(field_game) || field_game + 0x24u >= mem::kMem2End) return;
    uint32_t data = field_game + 0x10u;
    uint8_t banner[3] = {0xFF, 0xFF, 0xFF};
    banner_digits_for_course(course, banner);
    if (g_story_entrance_set) {
        // Index 0 makes getCheckPointIndexIfMatches return non -1 so
        // setCourse_Story applies file/goto and enter type 2.
        write_checkpoint(data, 0, world, course, g_story_entrance_file, g_story_entrance_goto, banner);
        g_story_entrance_set = false;
        return;
    }
    int32_t index = (int32_t)ld32(data);
    if (index >= 0 && index < 2 && ld8(data + 0x04u) == world && ld8(data + 0x05u) == course) return;
    uint8_t file = 0;
    uint32_t save_mgr = ld32(kSaveMgr);
    uint32_t savedata = save_mgr != 0 ? ld32(save_mgr + 0x24u) : 0;
    if (in_mem2(savedata)) {
        file = ld8(savedata + 0x07u);
        if (file >= 3u) file = 0;
    }
    write_checkpoint(data, -1, world, course, file, 0xFF, banner);
}

extern "C" bool nsmbu_apply_map_pose(int32_t world, int32_t section, int32_t node, int32_t course) {
    if (world < 0 || world > 8 || section < 0 || section > 1 || node < 0 || node > 255) return false;
    uint32_t game = ld32(kMainGame);
    if (game == 0 || !in_mem2(game)) return false;
    st32(game + 0x19Cu, (uint32_t)world);
    st32(game + 0x1A0u, (uint32_t)section);
    st32(game + 0x1A4u, (uint32_t)node);
    st32(game + 0x1A8u, (uint32_t)course);
    write_map_camera_pose(game, (uint32_t)world, (uint32_t)section, (uint32_t)node);
    if (course >= 0 && course <= 255) {
        char rail_name[8];
        snprintf(rail_name, sizeof(rail_name), "W%u%02u", (unsigned)world + 1u, (unsigned)course + 1u);
        int rail = camera_rail_index((uint32_t)world, (uint32_t)section, rail_name);
        if (rail >= 0) st32(game + 0x1B4u, (uint32_t)rail);
    }
    st32(game + 0x2Cu, ld32(game + 0x2Cu) | 8u);
    uint8_t banner[3] = {0xFF, 0xFF, 0xFF};
    if (course >= 0 && course <= 255) {
        int display = (int)course + 1;
        char buf[4];
        int n = snprintf(buf, sizeof buf, "%d", display);
        if (n >= 1 && n <= 3) {
            for (int i = 0; i < n; i++) {
                int d = buf[i] - '0';
                banner[i] = (d >= 1 && d <= 5) ? (uint8_t)(d - 1) : 0xFF;
            }
        }
    }
    uint32_t field_game = ld32(kFieldGame);
    if (field_game != 0 && in_mem2(field_game)) {
        uint32_t info = ld32(kCourseInfo);
        uint8_t file = info != 0 ? ld8(info + 0x12) : 0;
        uint8_t course_b = course < 0 ? 0 : (uint8_t)course;
        write_checkpoint(field_game + 0x10, node, (uint8_t)world, course_b, file, 0xFF, banner);
    }
    uint32_t save_mgr = ld32(kSaveMgr);
    uint32_t savedata = save_mgr != 0 ? ld32(save_mgr + 0x24u) : 0;
    if (in_mem2(savedata) && savedata + 0x10u + 3u * kSaveSlotSize < mem::kMem2End) {
        uint8_t file = ld8(savedata + 0x07u);
        if (file < 3u) {
            uint32_t slot = savedata + 0x10u + (uint32_t)file * kSaveSlotSize;
            st8(slot + 0x04u, (uint8_t)(world + 1));
            st8(slot + 0x05u, (uint8_t)section);
            st8(slot + 0x06u, (uint8_t)node);
            st8(slot + 0x43u, (uint8_t)node);
        }
    }
    return true;
}

extern "C" void nsmbu_banner_entry_arm(void) {
    g_banner_entry_armed = true;
}

extern "C" void nsmbu_fill_course_banner_digits(void) {
    if (!g_banner_entry_armed) return;
    g_banner_entry_armed = false;
    uint8_t world = 0;
    uint8_t course = 0;
    if (!override_course(&world, &course)) return;
    write_field_banner_digits(course);
}

extern "C" void nsmbu_directed_open(uint8_t world, uint8_t course) {
    if (!course_pair_ok(world, course)) return;
    g_directed_world = world;
    g_directed_course = course;
    g_directed_pose = true;
    g_have_pack = true;
    uint32_t game = ld32(kMainGame);
    if (game != 0 && in_mem2(game)) {
        st32(game + 0x19Cu, world);
        st32(game + 0x1A8u, course);
    }
    write_field_banner_digits(course);
    if (g_banner_entry_armed) nsmbu_fill_course_banner_digits();
}

extern "C" void nsmbu_map_pose_tick(void) {
    if (!g_directed_pose) return;
    if (ld32(kAreaTask) != 0) return;
    static int logged = 0;
    if (logged >= 1) return;
    uint32_t course_node = 0;
    uint32_t start_node = 0;
    if (!opened_node(&course_node) || !find_named_map_node("W2M0", &start_node)) return;
    uint32_t renderer = ld32(kAglRenderer);
    if (!in_mem2(renderer)) return;
    uint32_t count = ld32(renderer + 0xDA8u);
    uint32_t table = ld32(renderer + 0xDACu);
    if (7u >= count || !in_mem2(table)) return;
    (void)count;
    (void)table;
    logged++;
    uint32_t map = ld32(kCourseSelectMap);
    if (!in_mem2(map)) {
        LOG("[map] no course select map");
        return;
    }
    uint32_t list = map + 0x20u;
    int models = (int)ld32(list + 0x08u);
    uint32_t tail = ld32(list + 0x04u);
    uint32_t off = ld32(list + 0x0Cu);
    LOG("[map] world2 models %d tail %08X off %X", models, tail, off);
    if (models <= 0 || !in_mem2(tail) || off > tail) return;
    uint32_t item = tail - off;
    uint32_t holder = in_mem2(item) ? ld32(item + 0x04u) : 0;
    uint32_t model = in_mem2(holder) ? ld32(holder) : 0;
    LOG("[map] model %08X holder %08X", model, holder);
    if (!in_mem2(model) || model + 0x40u >= mem::kMem2End) return;
    uint32_t obj = ld32(model + 0x28u + 0x18u);
    uint32_t block = in_mem2(obj) ? ld32(obj + 0x10u) : 0;
    LOG("[map] g3d %08X block %08X", obj, block);
    if (!in_mem2(block)) return;
    int hits = 0;
    for (uint32_t i = 0; i < 120u && hits < 24; i++) {
        uint32_t mtx = block + i * 0x30u;
        if (mtx + 0x30u >= mem::kMem2End) break;
        float x = guest_f(mtx + 0x0Cu);
        float y = guest_f(mtx + 0x1Cu);
        float z = guest_f(mtx + 0x2Cu);
        bool band = (z > 400.f && z < 500.f) || (z > 700.f && z < 800.f);
        if (!band || !world_coord(x) || !world_coord(y)) continue;
        LOG("[map] bone %u (%.0f, %.0f, %.0f) fwd (%.2f, %.2f, %.2f)", i, x, y, z,
            guest_f(mtx + 0x08u), guest_f(mtx + 0x18u), guest_f(mtx + 0x28u));
        hits++;
    }
    if (hits == 0) LOG("[map] no bone near the course");
}

// A pause-menu quit does not pass the course-out site, so g_left_course stays
// clear and the save-start node is still in the live actor. The first world
// map after --open is that return. Put Mario on the opened node while the
// map lock is set, then ask the locked state to clear. A clear lock is the stick.
static void hold_open_player_on_course_node() {
    if (!g_have_pack) return;
    if (ld32(kAreaTask) != 0) return;
    uint32_t task = ld32(kCourseSelectTask);
    if (!in_mem2(task) || task + 0xE8u >= mem::kMem2End) return;
    g_left_course = true;
    if (!g_open_return_seeded) g_open_return_seeded = seed_map_return_pose(0, false);
    if (ld8(task + 0xDC9u) == 0) return;
    uint32_t node = 0;
    if (!opened_node(&node)) return;
    if (node + 0x4Cu >= mem::kMem2End) return;
    const double nx = ldf32(node + 0x44u);
    const double ny = ldf32(node + 0x48u);
    const double nz = ldf32(node + 0x4Cu);
    uint32_t mgr = ld32(kActorMgr);
    if (!in_mem2(mgr) || mgr + 0x6A30u >= mem::kMem2End) return;
    uint32_t cache = mgr + 0x6A20u;
    uint32_t array = ld32(cache + 0x4u);
    uint32_t size = ld32(cache + 0x0u);
    uint32_t live = ld32(cache + 0xCu);
    if (size != kActorArraySize || !in_mem2(array)) return;
    if (live < array || live > array + size * 4u || ((live - array) & 3u) != 0) return;
    bool saw = false;
    bool on_node = true;
    for (uint32_t slot = array; slot < live; slot += 4u) {
        if (slot + 4u > mem::kMem2End) break;
        uint32_t actor = ld32(slot);
        if (!in_mem2(actor) || actor + 0x58u >= mem::kMem2End) continue;
        uint32_t profile = ld32(actor + 0x8u);
        if (!in_mem2(profile) || ld32(profile + 0x4u) != kMapPlayerProfile) continue;
        saw = true;
        const double dx = ldf32(actor + 0x50u) - nx;
        const double dy = ldf32(actor + 0x54u) - ny;
        const double dz = ldf32(actor + 0x58u) - nz;
        if (dx * dx + dy * dy + dz * dz <= 1.0) continue;
        stf32(actor + 0x50u, nx);
        stf32(actor + 0x54u, ny);
        stf32(actor + 0x58u, nz);
        on_node = false;
    }
    if (!saw || !on_node || g_map_unlock_sent) return;
    if (ld32(task + 0xE4u) != kMapClearState) return;
    if (ld8(task + 0xDCAu) != 0) return;
    st8(task + 0xDCAu, 1);
    g_map_unlock_sent = true;
}

// Map View lives on the course-select manager, not the pointer at 0x101D2E40.
// Enter (0x0259BA30) sets byte 0x2bea. Leave (0x0259C24C) clears it, but calling
// that leave from this hook dumps the game to the title. Retail B already leaves
// the zoom, and a second L does not: the L case only succeeds in states 6 and 7.
// This hook runs after guest logic, so the exit is a B press on the following
// frames. The L that opened the view is not an exit.
// Pan copies bits 20-21 (0xC00) of the hold words into 0x2de4/0x2de8. A stuck
// 0x800 there makes the view scroll and play the scroll sound with no input.
static constexpr float kMapViewPanDeadzone = 0.35f;
static constexpr uint32_t kMapUiOff = 0xB3Cu;
static constexpr uint32_t kMapPanMask = 0x00000C00u;

static uint32_t map_ui() {
    uint32_t mgr = ld32(kCourseSelectMgr);
    if (!in_mem2(mgr) || mgr + kMapUiOff + 0x2E21u >= mem::kMem2End) return 0;
    return mgr + kMapUiOff;
}

static void clear_map_view_pan(uint32_t screen) {
    st32(screen + 0x2de4u, 0);
    st32(screen + 0x2de8u, 0);
    if (screen + 0x14a8u < mem::kMem2End)
        st32(screen + 0x14a4u, ld32(screen + 0x14a4u) & ~kMapPanMask);
    if (screen + 0x163cu < mem::kMem2End)
        st32(screen + 0x1638u, ld32(screen + 0x1638u) & ~kMapPanMask);
}

static void clamp_map_view_pan(uint32_t screen, const input::PadState& pad) {
    const bool dpad = (pad.buttons & (input::kUp | input::kDown | input::kLeft | input::kRight)) != 0;
    const bool stick =
        std::fabs(pad.lx) > kMapViewPanDeadzone || std::fabs(pad.ly) > kMapViewPanDeadzone;
    if (stick || dpad) return;
    clear_map_view_pan(screen);
}

static void log_map_view(const char* what, uint32_t screen, const input::PadState& pad) {
    LOG("[mapview] %s ui=%08X glob=%08X bea=%u e0c=%u e0d=%u e16=%u e1d=%u 1274=%u state=%u "
        "hold=%08X/%08X pan=%08X/%08X stick=%.2f,%.2f btn=%04X",
        what, screen, ld32(kMapScreen), ld8(screen + 0x2beau), ld8(screen + 0x2e0cu),
        ld8(screen + 0x2e0du), ld8(screen + 0x2e16u), ld8(screen + 0x2e1du), ld8(screen + 0x1274u),
        ld32(screen + 0x12d4u), ld32(screen + 0x14a4u), ld32(screen + 0x1638u), ld32(screen + 0x2de4u),
        ld32(screen + 0x2de8u), pad.lx, pad.ly, pad.buttons);
}

static char g_map_view_back;

static void request_map_view_back() {
    mods::pad_inject::press(&g_map_view_back, input::kB, 20, interp::logic_steps());
}

static void cancel_map_view_back() {
    mods::pad_inject::drop(&g_map_view_back);
}

static void release_map_view_on_shoulder(Cpu*) {
    static bool had_l = false;
    static bool was_in_zoom = false;
    if (interp::course_play_active() || !ld32(kCourseSelectTask)) {
        had_l = false;
        was_in_zoom = false;
        cancel_map_view_back();
        return;
    }
    uint32_t screen = map_ui();
    if (!screen) {
        was_in_zoom = false;
        cancel_map_view_back();
        return;
    }

    const input::PadState pad = input::read(0);
    const bool l = (pad.buttons & input::kL) != 0;
    const bool in_zoom = ld8(screen + 0x2beau) != 0;

    if (!in_zoom) {
        had_l = l;
        if (was_in_zoom) cancel_map_view_back();
        was_in_zoom = false;
        return;
    }
    if (!was_in_zoom) {
        had_l = l;
        was_in_zoom = true;
        log_map_view("open", screen, pad);
    }

    clamp_map_view_pan(screen, pad);

    const bool edge = l && !had_l;
    had_l = l;
    if (!edge) return;

    log_map_view("leave", screen, pad);
    request_map_view_back();
}

extern "C" void nsmbu_align_map_camera(Cpu* c) {
    release_map_view_on_shoulder(c);
    hold_open_player_on_course_node();
}

extern "C" void hook_02994164(Cpu* c) {
    uint32_t factory = ld32(c->r[5] + 4);
    if (factory == GC(0x0202B4C8)) {
        g_left_course = false;
        g_directed_pose = false;
        g_open_return_seeded = false;
        g_map_unlock_sent = false;
    }
    if (factory == GC(0x0298AD3C))
        LOG("[scene] FileSelect (controller %s)", input::act_as_name());
    else if (factory == GC(0x0202B570))
        LOG("[scene] empty save -> Begin Story Mode (controller %s)", input::act_as_name());
    else if (factory == GC(0x0202B86C))
        LOG("[scene] CourseSelect from save (controller %s)", input::act_as_name());
    nsmbu_note_scene_src(c->r[4], factory);
    input_map::set_menu_navigation(factory != GC(0x0202B4C8));
    f_02994164_orig(c);
    mods::packages::scene_change(factory);
}

extern "C" void hook_029CBBB4(Cpu*) {}

extern "C" void hook_02632418(Cpu*) {}

extern "C" void hook_024BD86C(Cpu* c) {
    if (mods::scene::story_leave_pending()) return;
    interp::begin_course_setup();
    f_024BD86C_orig(c);
    interp::end_course_setup();
}

// CourseTask enter steps after setup. The task manager still calls them when setup is skipped.
extern "C" void hook_024BE4FC(Cpu* c) {
    if (mods::scene::story_leave_pending()) return;
    f_024BE4FC_orig(c);
}

extern "C" void hook_024BFA50(Cpu* c) {
    if (mods::scene::story_leave_pending()) return;
    f_024BFA50_orig(c);
}

extern "C" void hook_025CF020(Cpu* c) {
    if (ld32(kAreaTask) == 0) {
        c->r[3] = 0;
        return;
    }
    f_025CF020_orig(c);
}

extern "C" void hook_0252F900(Cpu* c) {
    if (ld32(kAreaTask) == 0) return;
    f_0252F900_orig(c);
}

extern "C" void hook_0252D9C0(Cpu* c) {
    if (ld32(kAreaTask) == 0) return;
    f_0252D9C0_orig(c);
}

// Optional light pointers in the null page are absent. The copies compare
// with zero and then skip the loads.
extern "C" void hook_024E25F4(Cpu* c) {
    if (!std::getenv("CANNON_RAW")) {
        for (int i = 4; i <= 10; i++) {
            if (cannon_guest_absent(c->r[i])) c->r[i] = 0;
        }
    }
    f_024E25F4_orig(c);
}

// Course exit can pass the null page to this teardown. The original returns
// only when the object is exactly zero.
extern "C" void hook_024E29B8(Cpu* c) {
    if (!std::getenv("CANNON_RAW") && cannon_guest_absent(c->r[3])) return;
    f_024E29B8_orig(c);
}

static bool mii_model_drawable() {
    uint32_t central = ld32(kMiiCentral);
    if (!central) return false;
    return mii_model_draw_ready(central, ld32(central + kMiiShaderProgram));
}

extern "C" void hook_024EFE58(Cpu* c) {
    if (!mii_model_drawable()) return;
    f_024EFE58_orig(c);
}

extern "C" void hook_024F009C(Cpu* c) {
    if (!mii_model_drawable()) return;
    f_024F009C_orig(c);
}

// apply_save writes the host GamePad flag into MainGame+0x14.
// A manual map leaves that flag clear. With the GamePad screen off, the set
// flag is the TV ghost. Keep the flag clear and leave the host pad alone.
static void sync_directed_controller() {
    uint32_t game = ld32(kMainGame);
    if (!in_mem2(game)) return;
    if (gfx::g_mode.load(std::memory_order_relaxed) != gfx::kDrcOff) return;
    st8(game + 0x14u, 0);
}

extern "C" bool nsmbu_map_return_active(void) {
    return false;
}

extern "C" bool nsmbu_hold_gamepad_clear() {
    if (!g_have_pack || !g_left_course || interp::course_play_active()) return false;
    return gfx::g_mode.load(std::memory_order_relaxed) == gfx::kDrcOff;
}

extern "C" void nsmbu_mark_course_left(void) {
    g_left_course = true;
    g_return_camera_set = false;
    g_map_unlock_sent = false;
    if (!g_have_pack) return;
    sync_directed_controller();
}

extern "C" void site_024B814C(Cpu*) {
    if (!g_have_pack) return;
    nsmbu_mark_course_left();
    seed_map_return_pose(0, false);
}

extern "C" void site_024B8324(Cpu* c) {
    nsmbu_mark_course_left();
    seed_map_return_pose(0, false);
}

// r3 is the tower actor (cobToride setup). It is not the map player.
// Writing the course node through it parks the doors on the node.
extern "C" void hook_0226FBC4(Cpu* c) {
    seed_map_return_pose(0, false);
    f_0226FBC4_orig(c);
    seed_map_return_pose(0, false);
}

extern "C" void hook_021E0288(Cpu* c) {
    if (!g_return_camera_set && seed_map_return_pose(0, false)) g_return_camera_set = true;
    f_021E0288_orig(c);
}

// Temp #77 inspection only — LOG, then call orig. Remove after the cutscene root cause is known.
extern "C" void hook_02091C80(Cpu* c) {
    static int last_step = -1;
    int step = (int)interp::logic_steps();
    if (step - last_step >= 60) {
        last_step = step;
        uint32_t self = c->r[3];
        // StateMethod at +0x17B0: mFactory/+0, mNewStateID/+4, mState/+8, mOldStateID/+C.
        // FState::mStateID sits at actor+0x17A8.
        uint32_t factory = self ? ld32(self + 0x17B0u) : 0;
        uint32_t new_id = self ? ld32(self + 0x17B4u) : 0;
        uint32_t mstate = self ? ld32(self + 0x17B8u) : 0;
        uint32_t state_id = self ? ld32(self + 0x17A8u) : 0;
        uint32_t actor_status = ld32(GD(0x101C30E8));
        uint32_t status_18 = actor_status ? ld32(actor_status + 0x18u) : 0;
        LOG("[demo] FinalKoopaDemo::execute self=%08X mState=%08X stateID=%08X newID=%08X factory=%08X status18=%08X step=%d",
            self, mstate, state_id, new_id, factory, status_18, step);
    }
    f_02091C80_orig(c);
}

// FinalKoopaDemo::initialize — mDemoScrollX = BgScrollMgr[+0xD0] + 176.
extern "C" void hook_02093FB8(Cpu* c) {
    uint32_t self = c->r[3];
    uint32_t scroll = ld32(GD(0x101E7C54));
    float d0 = scroll ? (float)ldf32(scroll + 0xD0u) : -1.f;
    f_02093FB8_orig(c);
    float line = self ? (float)ldf32(self + 0x1830u) : -1.f;
    LOG("[demo] FinalKoopaDemo init self=%08X scroll=%08X d0=%.1f mDemoScrollX=%.1f", self, scroll, d0, line);
}

// BossDemo tryStartBattleStDemoFromReady_ — rate-limited gate dump for #77.
extern "C" void hook_0202E5B8(Cpu* c) {
    uint32_t self = c->r[3];
    static int last_step = -1;
    static int calls = 0;
    calls++;
    int step = (int)interp::logic_steps();
    if (self && (calls <= 3 || step - last_step >= 30)) {
        last_step = step;
        float scroll_x = (float)ldf32(self + 0x1830u);
        float need = scroll_x - 48.f;
        uint32_t pos_tbl = ld32(GD(0x101E1E14));
        float px = -1.f;
        if (pos_tbl) {
            uint32_t pos = ld32(pos_tbl + 0x20u);
            if (pos) px = (float)ldf32(pos);
        }
        uint32_t boss_id = ld32(self + 0x17D4u);
        uint32_t state = ld32(self + 0x17B0u);
        LOG("[demo] Ready gate #%d self=%08X px=%.0f need=%.0f scrollX=%.0f bossId=%08X state=%08X", calls, self, px,
            need, scroll_x, boss_id, state);
    }
    f_0202E5B8_orig(c);
}

extern "C" void hook_029C4AF0(Cpu* c) {
    // Ready 0x101F0AA0, BattleStDemo 0x101F0AC4.
    if (c->r[4] == 0x101F0AA0u)
        LOG("[demo] -> Ready method=%08X", c->r[3]);
    if (c->r[4] == 0x101F0AC4u)
        LOG("[demo] -> BattleStDemo method=%08X", c->r[3]);
    f_029C4AF0_orig(c);
}
