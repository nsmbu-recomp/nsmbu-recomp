#pragma once

#include <cstdint>
#include <string>

struct Cpu;

namespace mods::scene {

void set_cpu(Cpu* c);
Cpu* cpu();
void request_load_story(int world, int course);
std::string load_story_status();
bool story_leave_pending();
uint64_t story_load_generation();
void native_intro_skip_tick(uint64_t step);

struct SceneReport {
    std::string scene;
    bool map_known = false;
    bool map = false;
    bool course_known = false;
    bool course = false;
    std::string pack;
    std::string entering;
    bool file_known = false;
    int file = 0;
    bool cp_known = false;
    int32_t cp = 0;
    bool world_known = false;
    int32_t world = 0;
    bool node_known = false;
    int32_t node = 0;
    bool area_known = false;
    bool area = false;
    std::string node_name;
    bool node_pos_known = false;
    float node_x = 0;
    float node_y = 0;
    bool map_player_known = false;
    float map_x = 0;
    float map_y = 0;
    bool map_lock_known = false;
    int map_lock = 0;
    bool map_title_known = false;
    int32_t map_title = -1;
    bool map_players_known = false;
    int map_players = 0;
    bool banner_known = false;
    uint8_t banner[3] = {};
    // CourseInfo::mCourseNow (courseN.bin index, NextGoto id, in-file area).
    bool course_file_known = false;
    int course_file = 0;  // 1..4 = course1.bin .. course4.bin
    bool entrance_known = false;
    int entrance = 0;  // NextGoto id
    bool area_no_known = false;
    int area_no = 0;
};

void scene_report(SceneReport& out);
bool leave_course(std::string& err);
// Phase 2b in-place soft reload: host-inject courseN.bin from the live
// course_res_pack/<pack>.szs, destroy non-player actors, rebuild Bg, MapActor
// area-enter. Keeps CourseTask / AreaTask (no world-map leave). Nested ResMgr
// tree holders / bgdat may stay stale (isArchiveResLoaded).
bool soft_reload_inplace(std::string& err);
void service_level_reload();
void service_level_hard_reload();
void service_level_open();
bool load_story_course(int32_t world, int32_t course, std::string& err);
bool open_course_select(std::string& err);
bool open_place(const std::string& place, std::string& err);
// area is 1-based courseN.bin (1-4). entrance is the NextGoto id. Pass entrance < 0 to skip.
bool open_place_at(const std::string& place, int area, int entrance, std::string& err);

struct ActorRow {
    uint32_t profile = 0;
    float x = 0, y = 0, z = 0;
    float vx = 0, vy = 0, vz = 0;
};

struct ActorProbe {
    bool power_known = false;
    int power = 0;
    char power_name[16] = {};
    int count = 0;
    ActorRow rows[64];
};

bool probe_actors(int limit, float radius, ActorProbe& out, std::string& err);

// Zero Boss::mLifeHP and set BossDemo mIsBattleEdDemo so BattleIn can enter
// BattleEdDemo on its own (do not force changeState from a guest job).
bool force_boss_end(uint32_t profile, std::string& err);

struct BossDemoSnap {
    uint32_t demo = 0;
    uint32_t state_id = 0;
    uint32_t phase = 0;
    uint32_t ed_state = 0;
    uint8_t flag = 0;
};

// Read FinalKoopaDemo BattleEd fields (profile 691).
bool read_boss_demo(BossDemoSnap& out, std::string& err);
// Write mDemoPhase (+0x182C). Use after BattleIn has entered BattleEd to skip
// the isBossDemoLand gate at phase 2 when Mario cannot stay grounded.
bool set_boss_demo_phase(uint32_t phase, std::string& err);
// Skip BattleEd phases 2–3 land/clear gates: set mIsClear, +0x1840/+0x1841,
// idle timer, and mDemoPhase to 4 so the end script can continue without a
// grounded Mario (Jr clown path).
bool skip_boss_demo_land(std::string& err);

}
