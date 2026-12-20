#include "nsmbu.h"
#include "mods/guest_mem.h"
#include "mods/pad_inject.h"
#include "mods/packages.h"
#include "mods/content.h"
#include "guest_addr.h"
#include "hle/guest_pad.h"
#include "hooks/cheats.h"
#include "hooks/interp.h"
#include "input/input.h"
#include "core/runtime.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <vector>

extern "C" void nsmbu_fill_course_banner_digits(void);
extern "C" void nsmbu_banner_entry_arm(void);
extern "C" void nsmbu_mark_course_left(void);
extern "C" void nsmbu_directed_open(uint8_t world, uint8_t course);
extern "C" void nsmbu_arm_story_checkpoint(uint8_t world, uint8_t course);
extern "C" void nsmbu_set_story_entrance(uint8_t file, uint8_t goto_no);
extern "C" void nsmbu_map_pose_tick(void);

namespace mods::scene {
std::atomic<bool> g_story_leave_queued{false};
std::atomic<uint64_t> g_story_load_generation{0};
namespace {

const uint32_t kCourseTimerSingleton = GD(0x101D15F4);
const uint32_t kFieldGameSingleton = GD(0x101D1604);
const uint32_t kPlayerMgrSingleton = GD(0x101E6994);
const uint32_t kActorMgrSingleton = GD(0x101C30C8);
const uint32_t kActorCreateMgrSingleton = GD(0x101C30C0);
const uint32_t kProfileList = GD(0x101ED8DC);
const uint32_t kActorMgrCreateLater = GC(0x02009954);
const uint32_t kActorMgrDestroy = GC(0x020098A8);
const uint32_t kActorCreateForAreaEnter = GC(0x0200684C);
const uint32_t kActorCreateForAreaEnterB = GC(0x02006F18);
constexpr uint32_t kCourseInfoEnterPathOff = 0x18u;
const uint32_t kBossStartBattleEdDemo = GC(0x0202BFBC);
const uint32_t kActorStatus = GD(0x101C30D0);
const uint32_t kTypeInfoActor = GD(0x101E9CC0);
const uint32_t kCourseSelectInstance = GD(0x101CC96C);
const uint32_t kCourseTaskInstance = GD(0x101D15F0);
const uint32_t kSceneSingleton = GD(0x101E7B28);
const uint32_t kSetNextScene = GC(0x02994164);
const uint32_t kSetCourseStory = GC(0x029941D0);
const uint32_t kSubjectSelectFile = GC(0x024CE594);
const uint32_t kAppEnterFileState = GC(0x0297D268);
const uint32_t kAppConfirmFile = GC(0x0297EC3C);
const uint32_t kOpenFirstSave = GC(0x029872BC);
const uint32_t kApplySaveFile = GC(0x029D7648);
const uint32_t kMainGame = GD(0x101E7D7C);
constexpr uint32_t kSinglePlayerDrc = 0x14u;
constexpr uint32_t kNewGameOff = 0x1Cu;
constexpr uint32_t kEmptyRecordWordOff = 0x21E0Au;
constexpr uint32_t kSaveSlotSize = 0x204u;
constexpr uint32_t kRecordBaseOff = 0x10u;
constexpr uint32_t kFieldDataOff = 0x10u;
constexpr uint32_t kFieldModeOff = 0x15Cu;
constexpr uint32_t kPlayerTableOff = 0x14u;
constexpr uint32_t kPlayerSlotSize = 0x48u;
constexpr uint32_t kPlayerModeOff = 0x08u;
constexpr uint32_t kPlayerCharOff = 0x0Cu;
constexpr uint32_t kPlayerCharNumCore = 4u;
const uint32_t kSaveMgr = GD(0x101E7DA4);
const uint32_t kSaveApplyFlag = GD(0x101E7D9C);
const uint32_t kCourseInfo = GD(0x101D18EC);
constexpr uint32_t kSaveFileCount = 3u;
constexpr uint32_t kSaveApplyFlagOff = 0x11u;
const uint32_t kFaderBusy = GC(0x02983B28);
const uint32_t kSubjectMgr = GD(0x101D1874);

const uint32_t kAreaTaskInstance = GD(0x101D1598);
const uint32_t kCourseSelectMgr = GD(0x101CBE14);
const uint32_t kRequestCourseOut = GC(0x024B77DC);
const uint32_t kCourseDataInstance = GD(0x101DB048);
const uint32_t kBgUnitTableMgrInstance = GD(0x101DAFC0);
const uint32_t kCourseDataFileParse = GC(0x0269972C);
const uint32_t kCourseDataLoadRecordCourseFiles = GC(0x0269A244);
const uint32_t kResMgrInstance = GD(0x101E7D94);
const uint32_t kResMgrGetArchiveRes = GC(0x029D3CA0);
const uint32_t kSafeStringVtbl = GD(0x100B703C);
const uint32_t kModelResourceMgrInstance = GD(0x101D2D50);
const uint32_t kModelResourceMgrGetResource = GC(0x024F60EC);
const uint32_t kModelResourceMgrLoadResFile = GC(0x024F6140);
const uint32_t kModelResourceMgrRemove = GC(0x024F72D0);
const uint32_t kModelResourceDtor = GC(0x024F5684);
const uint32_t kBgTexMgrInstance = GD(0x101DB014);
const uint32_t kBgTexMgrInitialize = GC(0x02693A24);
const uint32_t kAreaTaskSetLoopType = GC(0x024B5B20);
const uint32_t kBgUnitTableMgrInitialize = GC(0x0268E888);
const uint32_t kHeapFree = GC(0x029F1748);
const uint32_t kHeapFindContain = GC(0x02A0D45C);
const uint32_t kHeapMgrInstance = GD(0x101E8040);
const uint32_t kHeapAlloc = GC(0x029F1858);
constexpr uint32_t kCourseDataFileBaseOff = 0x10u;
constexpr uint32_t kCourseDataFileStride = 0x3B8u;
constexpr uint32_t kBgUnitTableMgrFlatOff = 0x3B0u;
constexpr uint32_t kBgUnitTableMgrGridOff = 0x40u;
constexpr uint32_t kBgUnitTableMgrFileStride = 0xCu;
constexpr uint32_t kBgUnitTableMgrLayerStride = 0x4u;
constexpr uint32_t kMapPlayerProfile = 854u;
constexpr uint32_t kPathNodeSize = 0x68u;
const uint32_t kFlowVtbl = GD(0x10177E4C);
const uint32_t kMenuVtbl = GD(0x10175F88);
constexpr uint32_t kSceneNowCreatorOff = 0x58u;
constexpr uint32_t kSceneNextTypeOff = 0x5Cu;
constexpr uint32_t kSceneTaskMgrOff = 0x64u;
constexpr uint32_t kSceneFaderOff = 0x68u;
constexpr uint32_t kTaskParentOff = 0x0u;
constexpr uint32_t kTaskChildOff = 0x4u;
constexpr uint32_t kTaskSiblingOff = 0x8u;
constexpr uint32_t kTaskListNextOff = 0x4u;
constexpr uint32_t kTaskListDataOff = 0x8u;
constexpr uint32_t kTaskMgrPrepareOff = 0x48u;
constexpr uint32_t kTaskMgrPrepareDoneOff = 0x54u;
constexpr uint32_t kTaskMgrActiveOff = 0x60u;
constexpr uint32_t kTaskMgrStaticOff = 0x6Cu;
constexpr uint32_t kTaskMgrRootOff = 0xB0u;
constexpr uint32_t kTaskClassFactoryOff = 0x6Cu;
constexpr uint32_t kTaskVtblOff = 0x70u;
constexpr uint32_t kSubjectFileOff = 0x1E7Eu;
constexpr uint32_t kSubjectModeOff = 0x1E7Fu;
constexpr uint8_t kSubjectModeActive = 1;
constexpr uint32_t kAppStateMethodOff = 0x1DCu;
constexpr uint32_t kAppGateSelect = 0xDB1u;
constexpr uint32_t kAppGateStory = 0xDB2u;
constexpr uint32_t kSaveDataOff = 0x24u;
constexpr uint32_t kLastFileOff = 0x07u;
constexpr uint32_t kCourseInfoNextWorldOff = 0x1Cu;
constexpr uint32_t kCourseInfoNextCourseOff = 0x1Du;
constexpr uint32_t kCourseTaskSrcOff = 0x10u;
const uint32_t kCreatorBoot = GC(0x0202930C);
const uint32_t kCreatorFlow = GC(0x0297B9F8);
const uint32_t kCreatorFileSelect = GC(0x0298AD3C);
const uint32_t kCreatorSaveSelect = GC(0x024C11F4);
const uint32_t kCreatorTitle = GC(0x0202B51C);
const uint32_t kCreatorMenu = GC(0x0202B61C);
const uint32_t kCreatorMap = GC(0x020292B8);
const uint32_t kCreatorCourseTask = GC(0x0202B4C8);
const uint32_t kCreatorCourseSelect = GC(0x0202B86C);
constexpr uint32_t kClassIdTask = 0x00000002u;

constexpr uint32_t kActorMgrPtrCache = 0x6A20u;
constexpr uint32_t kActorIdxToPtr = 0x4u;
constexpr uint32_t kCacheArraySize = 0x0u;
constexpr uint32_t kCacheArray = 0x4u;
constexpr uint32_t kCacheLiveEnd = 0xCu;
constexpr uint32_t kActorId = 0x4u;
constexpr uint32_t kActorProfile = 0x8u;
constexpr uint32_t kActorIsMap = 0xDu;
constexpr uint32_t kActorIsActive = 0xEu;
constexpr uint32_t kActorDeleteFlag = 0xFu;
constexpr uint32_t kActorParam0 = 0x10u;
constexpr uint32_t kActorParam1 = 0x14u;
constexpr uint32_t kActorVptr = 0x4Cu;
constexpr uint32_t kDerivedCheckSlot = 0xCu;
constexpr uint32_t kTimerTime = 0x14u;
constexpr uint32_t kCourseCoinNum = 0x144u;
constexpr uint32_t kCurrentScore = 0x148u;
constexpr uint32_t kPlayerData0 = 0x24u;
constexpr uint32_t kPlayerDataSize = 0x48u;
constexpr uint32_t kEntryOff = 0x0u;
constexpr uint32_t kLifeOff = 0x4u;
constexpr uint32_t kModeOff = 0x8u;
constexpr uint32_t kCoinOff = 0x34u;
constexpr uint32_t kPlayerObjects = 0x20u;
constexpr uint32_t kPlayerNo = 0x54u;
constexpr uint32_t kLayer = 0x56u;
constexpr uint32_t kPosX = 0x6Cu;
constexpr uint32_t kPosY = 0x70u;
constexpr uint32_t kPosZ = 0x74u;
constexpr uint32_t kSpeedX = 0x78u;
constexpr uint32_t kSpeedY = 0x7Cu;
constexpr uint32_t kSpeedZ = 0x80u;
constexpr uint32_t kScaleX = 0x90u;
constexpr uint32_t kScaleY = 0x94u;
constexpr uint32_t kScaleZ = 0x98u;
constexpr uint32_t kActorMode = 0x500u;
constexpr uint32_t kNowBgCross = 0x1AC8u;
constexpr uint32_t kBgCrossIsFoot = 1u;
constexpr uint32_t kBossLifeHP = 0x1880u;
constexpr uint32_t kBossDemoIsBattleEd = 0x17CAu;
constexpr uint32_t kBossDemoIsClear = 0x17CBu;
constexpr uint32_t kBossDemoStateId = 0x17ACu;
constexpr uint32_t kBossDemoEdState = 0x17D0u;
constexpr uint32_t kBossDemoIdleTimer = 0x17D8u;
constexpr uint32_t kFinalKoopaDemoPhase = 0x182Cu;
constexpr uint32_t kFinalKoopaDemoFlag0 = 0x1840u;
constexpr uint32_t kFinalKoopaDemoFlag1 = 0x1841u;
constexpr uint32_t kActorStatusDemoOff = 0x18u;
constexpr uint32_t kFinalKoopaDemoProfile = 691u;

constexpr int kPlayerCount = 4;
constexpr uint32_t kActorArraySize = 520;

thread_local Cpu* t_guest_cpu = nullptr;
bool g_actor_shape_warned = false;

bool guest_ok(uint32_t addr, size_t size, std::string& err) {
    return guest::check(addr, size, err);
}

bool read_ptr(uint32_t addr, uint32_t& out, std::string& err) {
    uint32_t p = 0;
    if (!guest::read_u32(addr, p, err)) return false;
    if (p == 0 || !guest_ok(p, 4, err)) {
        err = "not available";
        return false;
    }
    out = p;
    return true;
}

bool singleton(uint32_t addr, uint32_t& out, std::string& err) {
    return read_ptr(addr, out, err);
}

bool field_game(uint32_t& out, std::string& err) {
    return singleton(kFieldGameSingleton, out, err);
}

bool player_mgr(uint32_t& out, std::string& err) {
    return singleton(kPlayerMgrSingleton, out, err);
}

bool slot_addr(int index, uint32_t& out, std::string& err) {
    if (index < 0 || index >= kPlayerCount) {
        err = "bad player index";
        return false;
    }
    uint32_t field = 0;
    if (!field_game(field, err)) return false;
    out = field + kPlayerData0 + (uint32_t)index * kPlayerDataSize;
    return true;
}

bool actor_addr(int index, uint32_t& out, std::string& err) {
    if (index < 0 || index >= kPlayerCount) {
        err = "bad player index";
        return false;
    }
    uint32_t mgr = 0;
    if (!player_mgr(mgr, err)) return false;
    uint32_t actor = 0;
    if (!guest::read_u32(mgr + kPlayerObjects + (uint32_t)index * 4u, actor, err)) return false;
    if (actor == 0 || !guest_ok(actor, 4, err)) {
        err = "no player actor";
        return false;
    }
    out = actor;
    return true;
}

bool player_entered(int index, bool& out, std::string& err) {
    uint32_t slot = 0;
    if (!slot_addr(index, slot, err)) return false;
    uint8_t entry = 0;
    if (!guest::read_u8(slot + kEntryOff, entry, err)) return false;
    out = entry != 0;
    return true;
}

bool read_vec3(uint32_t base, uint32_t ox, uint32_t oy, uint32_t oz, float& x, float& y, float& z,
               std::string& err) {
    if (!guest::read_f32(base + ox, x, err)) return false;
    if (!guest::read_f32(base + oy, y, err)) return false;
    if (!guest::read_f32(base + oz, z, err)) return false;
    return true;
}

bool actor_mgr(uint32_t& out, std::string& err) {
    return read_ptr(kActorMgrSingleton, out, err);
}

bool live_actor_range(uint32_t& begin, uint32_t& end, std::string& err) {
    uint32_t mgr = 0;
    if (!actor_mgr(mgr, err)) return false;
    uint32_t cache = mgr + kActorMgrPtrCache;
    uint32_t array = 0, size = 0, live = 0;
    if (!guest::read_u32(cache + kCacheArray, array, err)) return false;
    if (!guest::read_u32(cache + kCacheArraySize, size, err)) return false;
    if (!guest::read_u32(cache + kCacheLiveEnd, live, err)) return false;
    if (size != kActorArraySize || array == 0 || !guest_ok(array, size * 4, err)) {
        if (!g_actor_shape_warned) {
            g_actor_shape_warned = true;
            fprintf(stderr, "[mods] nsmbu.level actor cache mismatch: mgr=%08x array=%08x size=%u live=%08x\n",
                    mgr, array, size, live);
        }
        err = "actor array not ready";
        return false;
    }
    if (live < array || live > array + size * 4 || ((live - array) & 3)) {
        err = "actor array not ready";
        return false;
    }
    begin = array;
    end = live;
    return true;
}

bool actor_profile_id(uint32_t actor, uint32_t& out, std::string& err) {
    uint32_t profile = 0;
    if (!guest::read_u32(actor + kActorProfile, profile, err)) return false;
    if (profile == 0 || !guest_ok(profile, 0x14, err)) {
        err = "actor gone";
        return false;
    }
    if (!guest::read_u32(profile + kActorId, out, err)) return false;
    return true;
}

bool actor_is_actor(uint32_t actor, bool& out, std::string& err) {
    if (!t_guest_cpu) {
        err = "no guest cpu";
        return false;
    }
    uint32_t vt = 0;
    if (!guest::read_u32(actor + kActorVptr, vt, err)) return false;
    if (vt == 0 || !guest_ok(vt, kDerivedCheckSlot + 4, err)) {
        out = false;
        return true;
    }
    uint32_t fn = 0;
    if (!guest::read_u32(vt + kDerivedCheckSlot, fn, err)) return false;
    if (fn == 0 || !guest_code_valid(fn)) {
        out = false;
        return true;
    }
    out = guest_call(t_guest_cpu, fn, {actor, kTypeInfoActor}) != 0;
    return true;
}

bool scene_object(uint32_t& out, std::string& err) {
    uint32_t scene = 0;
    if (!guest::read_u32(kSceneSingleton, scene, err)) return false;
    if (scene == 0) {
        err = "scene not ready";
        return false;
    }
    out = scene;
    return true;
}

bool scene_now_creator(uint32_t& out, std::string& err) {
    uint32_t scene = 0;
    if (!scene_object(scene, err)) return false;
    uint32_t creator = 0;
    if (!guest::read_u32(scene + kSceneNowCreatorOff, creator, err)) return false;
    if (creator == 0) {
        err = "scene not ready";
        return false;
    }
    out = creator;
    return true;
}

uint32_t g_scene_request_src = 0;
uint32_t g_match_factory = 0;

extern "C" void nsmbu_note_scene_src(uint32_t src, uint32_t factory) {
    if (src == 0) return;
    if (factory == kCreatorTitle || factory == kCreatorFileSelect || factory == kCreatorFlow ||
        factory == kCreatorMenu)
        g_scene_request_src = src;
}

bool task_is_flow(uint32_t task, bool& match, std::string& err) {
    match = false;
    uint32_t vt = 0;
    if (!guest::read_u32(task + kTaskVtblOff, vt, err)) return false;
    if (vt == kFlowVtbl) {
        match = true;
        return true;
    }
    uint32_t factory = 0;
    if (!guest::read_u32(task + kTaskClassFactoryOff, factory, err)) return false;
    match = factory == kCreatorFlow;
    return true;
}

bool task_is_menu(uint32_t task, bool& match, std::string& err) {
    match = false;
    uint32_t vt = 0;
    if (!guest::read_u32(task + kTaskVtblOff, vt, err)) return false;
    if (vt == kMenuVtbl) {
        match = true;
        return true;
    }
    uint32_t factory = 0;
    if (!guest::read_u32(task + kTaskClassFactoryOff, factory, err)) return false;
    match = factory == kCreatorMenu;
    return true;
}

bool find_task_in_tree(uint32_t start, bool (*is_match)(uint32_t, bool&, std::string&), uint32_t& out,
                      std::string& err) {
    if (start == 0) return false;
    uint32_t root = start;
    for (int i = 0; i < 16; i++) {
        uint32_t parent = 0;
        if (!guest::read_u32(root + kTaskParentOff, parent, err)) return false;
        if (parent == 0 || parent == root) break;
        root = parent;
    }
    uint32_t stack[48];
    uint32_t seen[48];
    int n = 0;
    int sn = 0;
    stack[n++] = root;
    while (n > 0) {
        uint32_t task = stack[--n];
        bool dup = false;
        for (int i = 0; i < sn; i++) {
            if (seen[i] == task) dup = true;
        }
        if (dup) continue;
        if (sn < 48) seen[sn++] = task;
        bool match = false;
        if (!is_match(task, match, err)) return false;
        if (match) {
            out = task;
            return true;
        }
        uint32_t child = 0;
        uint32_t sibling = 0;
        if (!guest::read_u32(task + kTaskChildOff, child, err)) return false;
        if (!guest::read_u32(task + kTaskSiblingOff, sibling, err)) return false;
        if (sibling != 0 && n < 48) stack[n++] = sibling;
        if (child != 0 && n < 48) stack[n++] = child;
    }
    return false;
}

bool find_flow_in_tree(uint32_t start, uint32_t& out, std::string& err) {
    return find_task_in_tree(start, task_is_flow, out, err);
}

bool find_menu_in_tree(uint32_t start, uint32_t& out, std::string& err) {
    return find_task_in_tree(start, task_is_menu, out, err);
}

bool find_task_in_list(uint32_t sentinel, bool (*is_match)(uint32_t, bool&, std::string&), uint32_t prefer,
                      uint32_t& out, bool& saw_prefer, std::string& err) {
    uint32_t node = 0;
    if (!guest::read_u32(sentinel + kTaskListNextOff, node, err)) return false;
    for (int i = 0; i < 64; i++) {
        if (node == 0 || node == sentinel) return false;
        uint32_t task = 0;
        if (!guest::read_u32(node + kTaskListDataOff, task, err)) return false;
        if (task != 0) {
            bool match = false;
            if (!is_match(task, match, err)) return false;
            if (match) {
                out = task;
                return true;
            }
            if (task == prefer) saw_prefer = true;
        }
        if (!guest::read_u32(node + kTaskListNextOff, node, err)) return false;
    }
    return false;
}

bool find_flow_in_list(uint32_t sentinel, uint32_t prefer, uint32_t& out, bool& saw_prefer, std::string& err) {
    return find_task_in_list(sentinel, task_is_flow, prefer, out, saw_prefer, err);
}

bool find_menu_in_list(uint32_t sentinel, uint32_t prefer, uint32_t& out, bool& saw_prefer, std::string& err) {
    return find_task_in_list(sentinel, task_is_menu, prefer, out, saw_prefer, err);
}

bool scene_app_object(uint32_t& out, std::string& err) {
    uint32_t scene = 0;
    if (!scene_object(scene, err)) return false;
    uint32_t mgr = 0;
    if (!guest::read_u32(scene + kSceneTaskMgrOff, mgr, err)) return false;
    bool saw_prefer = false;
    if (mgr != 0) {
        const uint32_t lists[] = {
            kTaskMgrPrepareOff, kTaskMgrPrepareDoneOff, kTaskMgrActiveOff, kTaskMgrStaticOff,
        };
        for (uint32_t off : lists) {
            if (find_flow_in_list(mgr + off, g_scene_request_src, out, saw_prefer, err)) return true;
            if (!err.empty()) return false;
        }
        uint32_t root = 0;
        if (!guest::read_u32(mgr + kTaskMgrRootOff, root, err)) return false;
        if (find_flow_in_tree(root, out, err)) return true;
        if (!err.empty()) return false;
    }
    uint32_t area = 0;
    if (!guest::read_u32(kAreaTaskInstance, area, err)) return false;
    if (find_flow_in_tree(area, out, err)) return true;
    if (!err.empty()) return false;
    if (saw_prefer && g_scene_request_src != 0) {
        out = g_scene_request_src;
        return true;
    }
    err = "flow task missing";
    return false;
}

bool scene_menu_object(uint32_t& out, std::string& err) {
    uint32_t scene = 0;
    if (!scene_object(scene, err)) return false;
    uint32_t mgr = 0;
    if (!guest::read_u32(scene + kSceneTaskMgrOff, mgr, err)) return false;
    bool saw_prefer = false;
    if (mgr != 0) {
        const uint32_t lists[] = {
            kTaskMgrPrepareOff, kTaskMgrPrepareDoneOff, kTaskMgrActiveOff, kTaskMgrStaticOff,
        };
        for (uint32_t off : lists) {
            if (find_menu_in_list(mgr + off, 0, out, saw_prefer, err)) return true;
            if (!err.empty()) return false;
        }
        uint32_t root = 0;
        if (!guest::read_u32(mgr + kTaskMgrRootOff, root, err)) return false;
        if (find_menu_in_tree(root, out, err)) return true;
        if (!err.empty()) return false;
    }
    uint32_t area = 0;
    if (!guest::read_u32(kAreaTaskInstance, area, err)) return false;
    if (find_menu_in_tree(area, out, err)) return true;
    if (!err.empty()) return false;
    err = "menu missing";
    return false;
}

bool menu_state_ready(uint32_t menu, std::string& err) {
    uint32_t factory = 0;
    if (!guest::read_u32(menu + kAppStateMethodOff, factory, err)) return false;
    if (factory == 0) {
        err = "state not ready";
        return false;
    }
    uint32_t factory_vt = 0;
    if (!guest::read_u32(factory, factory_vt, err)) return false;
    if (factory_vt == 0) {
        err = "state not ready";
        return false;
    }
    uint32_t state = 0;
    if (!guest::read_u32(menu + kAppStateMethodOff + 8, state, err)) return false;
    if (state != 0) {
        uint32_t state_vt = 0;
        if (!guest::read_u32(state, state_vt, err)) return false;
        if (state_vt == 0) {
            err = "state not ready";
            return false;
        }
    }
    return true;
}

bool scene_change_open(std::string& err) {
    if (!t_guest_cpu) {
        err = "no guest cpu";
        return false;
    }
    uint32_t scene = 0;
    if (!scene_object(scene, err)) return false;
    uint32_t next_type = 0;
    if (!guest::read_u32(scene + kSceneNextTypeOff, next_type, err)) return false;
    if (next_type != 0) {
        char buf[64];
        snprintf(buf, sizeof buf, "scene busy next=%08X", next_type);
        err = buf;
        return false;
    }
    uint32_t fader = 0;
    if (!guest::read_u32(scene + kSceneFaderOff, fader, err)) return false;
    if (fader == 0) {
        err = "scene busy fader=none";
        return false;
    }
    uint32_t busy = guest_call(t_guest_cpu, kFaderBusy, {fader});
    if (busy != 0) {
        char buf[64];
        snprintf(buf, sizeof buf, "scene busy fader=%08X", busy);
        err = buf;
        return false;
    }
    return true;
}

bool scene_transition(uint32_t creator, uint32_t fader, std::string& err) {
    if (!scene_change_open(err)) return false;
    uint32_t scene = 0;
    uint32_t app = 0;
    if (!scene_object(scene, err)) return false;
    if (!scene_app_object(app, err)) return false;
    uint32_t pair = mem::host_alloc(8, 4);
    st32(pair, kClassIdTask);
    st32(pair + 4, creator);
    if (guest_call(t_guest_cpu, kSetNextScene, {scene, app, pair, fader, 0}) == 0) {
        err = "scene busy";
        return false;
    }
    return true;
}

bool continue_source(uint32_t& out, std::string& err) {
    uint32_t course = 0;
    if (!guest::read_u32(kCourseTaskInstance, course, err)) return false;
    if (course != 0) {
        uint32_t head = 0;
        if (!guest::read_u32(course, head, err)) return false;
        if (head != 0) {
            uint32_t src = 0;
            if (!guest::read_u32(head + kCourseTaskSrcOff, src, err)) return false;
            if (src != 0) {
                out = src;
                return true;
            }
        }
    }
    return scene_app_object(out, err);
}

bool apply_save_file(uint32_t file, int32_t world, int32_t course, bool entry, std::string& err) {
    if (!scene_change_open(err)) return false;
    uint32_t mgr = 0;
    if (!guest::read_u32(kSaveMgr, mgr, err)) return false;
    if (mgr == 0) {
        err = "file not ready";
        return false;
    }
    uint32_t savedata = 0;
    if (!guest::read_u32(mgr + kSaveDataOff, savedata, err)) return false;
    if (savedata == 0) {
        err = "file not ready";
        return false;
    }
    if (!guest::write_u8(savedata + kLastFileOff, (uint8_t)file, err)) return false;
    uint32_t field = 0;
    if (!guest::read_u32(kFieldGameSingleton, field, err)) return false;
    if (field == 0) {
        err = "file not ready";
        return false;
    }
    if (entry) {
        uint32_t info = 0;
        if (!guest::read_u32(kCourseInfo, info, err)) return false;
        if (info == 0) {
            err = "file not ready";
            return false;
        }
        if (!guest::write_u8(info + kCourseInfoNextWorldOff, (uint8_t)world, err)) return false;
        if (!guest::write_u8(info + kCourseInfoNextCourseOff, (uint8_t)course, err)) return false;
        ::nsmbu_banner_entry_arm();
    }
    uint32_t gate = 0;
    if (!guest::read_u32(kSaveApplyFlag, gate, err)) return false;
    if (gate != 0 && !guest::write_u8(gate + kSaveApplyFlagOff, 0, err)) return false;
    if (!dispatch::lookup(kApplySaveFile)) {
        err = "applySaveFile is not in this build; install the matching 1.3.0 update";
        return false;
    }
    guest_call(t_guest_cpu, kApplySaveFile, {mgr, file});
    uint32_t game = 0;
    if (!guest::read_u32(kMainGame, game, err)) return false;
    if (game == 0) {
        err = "file not ready";
        return false;
    }
    uint8_t exists = 0;
    const uint32_t record = savedata + kRecordBaseOff + file * kSaveSlotSize;
    if (!guest::read_u8(record, exists, err)) return false;
    if (exists == 0) {
        if (!guest::write_u8(game + kNewGameOff, 1, err)) return false;
        if (!guest::write_u16(game + kEmptyRecordWordOff, 0, err)) return false;
    } else if (!guest::write_u8(game + kNewGameOff, 0, err)) {
        return false;
    }
    if (!guest::write_u32(field + kFieldDataOff + kFieldModeOff, 0, err)) return false;
    for (uint32_t slot = 0; slot < 4u; slot++) {
        const uint32_t player = field + kFieldDataOff + kPlayerTableOff + slot * kPlayerSlotSize;
        uint8_t entered = 0;
        uint32_t character = 0;
        if (!guest::read_u8(player, entered, err)) return false;
        if (entered == 0) continue;
        if (!guest::read_u32(player + kPlayerCharOff, character, err)) return false;
        if (character == kPlayerCharNumCore && !guest::write_u32(player + kPlayerModeOff, 1, err)) return false;
    }
    // Directed open skips the boot cards. Start as 1 Player / GamePad.
    if (!guest::write_u8(game + kSinglePlayerDrc, 1, err)) return false;
    uint32_t play_log = 0;
    if (!guest::read_u32(GD(0x101D4D70), play_log, err)) return false;
    if (play_log == 0) {
        const uint32_t create = GC(0x025756D8);
        const uint32_t current_heap_fn = GC(0x02A0D554);
        if (!t_guest_cpu || !dispatch::lookup(create)) {
            err = "play log is not ready";
            return false;
        }
        // Create takes the heap in r3. The current heap at directed open can
        // be too small for the play log, and then alloc returns 0.
        const uint32_t play_log_size =
            guest_has_pro_controller() ? 0xA1780u : 0xA09D0u;
        const uint32_t alloc_fn = GC(0x029F18DC);
        uint32_t heap = 0;
        if (dispatch::lookup(current_heap_fn))
            heap = guest_call(t_guest_cpu, current_heap_fn, {});
        if (heap == 0) {
            uint32_t heap_mgr = 0;
            if (!guest::read_u32(kHeapMgrInstance, heap_mgr, err)) return false;
            if (heap_mgr != 0 && game != 0)
                heap = guest_call(t_guest_cpu, kHeapFindContain, {heap_mgr, game});
        }
        uint32_t chosen = 0;
        uint32_t probe = 0;
        for (int depth = 0; depth < 8 && heap != 0; depth++) {
            probe = 0;
            if (dispatch::lookup(alloc_fn)) {
                probe = guest_call(t_guest_cpu, alloc_fn, {play_log_size, heap, 4u});
                if (probe != 0) guest_call(t_guest_cpu, kHeapFree, {probe});
            }
            uint32_t parent = 0;
            if (!guest::read_u32(heap + 0x20u, parent, err)) return false;
            LOG("[pad] directed open: play log heap=%08X parent=%08X probe=%08X",
                heap, parent, probe);
            if (probe != 0) {
                chosen = heap;
                break;
            }
            if (parent == 0 || parent == heap) break;
            heap = parent;
        }
        heap = chosen;
        const uint32_t created = heap != 0 ? guest_call(t_guest_cpu, create, {heap}) : 0;
        uint32_t owner = 0;
        if (!guest::read_u32(GD(0x101D4D74), owner, err)) return false;
        if (!guest::read_u32(GD(0x101D4D70), play_log, err)) return false;
        LOG("[pad] directed open: created play log ptr=%08X owner=%08X heap=%08X probe=%08X r3=%08X",
            play_log, owner, heap, probe, created);
    }
    if (play_log == 0) {
        err = "play log is not ready";
        return false;
    }
    if (!guest::write_u8(play_log + guest_play_log_drc_off(), 1, err)) return false;
    LOG("[pad] directed open: GamePad player play-log=%08X", play_log);
    return true;
}

bool leave_course_impl(std::string& err) {
    if (!t_guest_cpu) {
        err = "no guest cpu";
        return false;
    }
    uint32_t area = 0;
    if (!guest::read_u32(kAreaTaskInstance, area, err)) return false;
    if (area == 0) {
        err = "no course";
        return false;
    }
    guest_call(t_guest_cpu, kRequestCourseOut, {area});
    nsmbu_mark_course_left();
    return true;
}

bool scene_story_bounds(int32_t world, int32_t course) {
    return world >= 0 && world <= 8 && course >= 0 && course <= 255;
}

bool parse_course_pack(const char* s, size_t len, int32_t& world, int32_t& course) {
    if (len == 0) return false;
    size_t i = 0;
    if (s[i] < '1' || s[i] > '9') return false;
    int w = s[i++] - '0';
    if (i >= len || s[i++] != '-') return false;
    if (i >= len || s[i] < '1' || s[i] > '9') return false;
    int p = s[i++] - '0';
    while (i < len) {
        if (s[i] < '0' || s[i] > '9') return false;
        if (p > 256) return false;
        p = p * 10 + (s[i++] - '0');
    }
    if (p < 1 || p > 256) return false;
    world = w - 1;
    course = p - 1;
    return scene_story_bounds(world, course);
}

bool task_factory_match(uint32_t task, bool& match, std::string& err) {
    match = false;
    uint32_t factory = 0;
    if (!guest::read_u32(task + kTaskClassFactoryOff, factory, err)) return false;
    match = factory != 0 && factory == g_match_factory;
    return true;
}

bool singleton_task(uint32_t addr, uint32_t& out, std::string& err) {
    uint32_t task = 0;
    if (!guest::read_u32(addr, task, err)) return false;
    if (task == 0) return false;
    uint32_t vt = 0;
    if (!guest::read_u32(task + kTaskVtblOff, vt, err)) return false;
    if (vt == 0) return false;
    out = task;
    return true;
}

bool scene_story_source(uint32_t& out, std::string& err) {
    if (scene_app_object(out, err)) return true;
    if (err != "flow task missing") return false;
    err.clear();
    uint32_t scene = 0;
    if (!scene_object(scene, err)) return false;
    uint32_t creator = 0;
    if (!guest::read_u32(scene + kSceneNowCreatorOff, creator, err)) return false;
    if (creator == kCreatorCourseSelect && singleton_task(kCourseSelectInstance, out, err)) return true;
    if (!err.empty()) return false;
    if (creator == kCreatorCourseTask && singleton_task(kCourseTaskInstance, out, err)) return true;
    if (!err.empty()) return false;
    if (creator != 0) {
        g_match_factory = creator;
        uint32_t mgr = 0;
        if (!guest::read_u32(scene + kSceneTaskMgrOff, mgr, err)) return false;
        bool saw = false;
        if (mgr != 0) {
            const uint32_t lists[] = {
                kTaskMgrPrepareOff, kTaskMgrPrepareDoneOff, kTaskMgrActiveOff, kTaskMgrStaticOff,
            };
            for (uint32_t off : lists) {
                if (find_task_in_list(mgr + off, task_factory_match, 0, out, saw, err)) return true;
                if (!err.empty()) return false;
            }
            uint32_t root = 0;
            if (!guest::read_u32(mgr + kTaskMgrRootOff, root, err)) return false;
            if (find_task_in_tree(root, task_factory_match, out, err)) return true;
            if (!err.empty()) return false;
        }
        uint32_t area = 0;
        if (!guest::read_u32(kAreaTaskInstance, area, err)) return false;
        if (find_task_in_tree(area, task_factory_match, out, err)) return true;
        if (!err.empty()) return false;
    }
    if (singleton_task(kCourseSelectInstance, out, err)) return true;
    if (!err.empty()) return false;
    if (singleton_task(kCourseTaskInstance, out, err)) return true;
    if (!err.empty()) return false;
    err = "flow task missing";
    return false;
}

bool scene_load_story_transition(int32_t world, int32_t course, std::string& err) {
    if (!t_guest_cpu) {
        err = "no guest cpu";
        return false;
    }
    uint32_t live_course = 0;
    std::string live_err;
    uint32_t creator_now = 0;
    // The world map keeps a course-task object. Only a CourseTask scene has to leave first.
    const bool in_course_scene = scene_now_creator(creator_now, live_err) && creator_now == kCreatorCourseTask;
    guest::read_u32(kCourseTaskInstance, live_course, live_err);
    if (in_course_scene && live_course != 0) {
        if (!g_story_leave_queued.load(std::memory_order_acquire)) {
            if (!scene_change_open(err)) return false;
            uint32_t scene = 0;
            uint32_t app = 0;
            if (!scene_object(scene, err)) return false;
            if (!scene_story_source(app, err)) return false;
            if (app == 0) {
                err = "flow task missing";
                return false;
            }
            uint32_t pair = mem::host_alloc(8, 4);
            st32(pair, kClassIdTask);
            st32(pair + 4, kCreatorTitle);
            if (guest_call(t_guest_cpu, kSetNextScene, {scene, app, pair, 0, 0}) == 0) {
                err = "scene busy";
                return false;
            }
            g_story_leave_queued.store(true, std::memory_order_release);
        }
        err = "leaving course";
        return false;
    }
    if (!scene_change_open(err)) return false;
    uint32_t scene = 0;
    uint32_t app = 0;
    if (!scene_object(scene, err)) return false;
    if (!scene_story_source(app, err)) return false;
    if (app == 0) {
        err = "flow task missing";
        return false;
    }
    g_story_leave_queued.store(false, std::memory_order_release);
    if (scene_story_bounds(world, course)) nsmbu_arm_story_checkpoint((uint8_t)world, (uint8_t)course);
    uint32_t info = ld32(GD(0x101D18EC));
    if (info != 0) {
        st8(info + 0x1C, ld8(info + 0x10));
        st8(info + 0x1D, ld8(info + 0x11));
    }
    if (guest_call(t_guest_cpu, kSetCourseStory, {scene, app, (uint32_t)world, (uint32_t)course}) == 0) {
        err = "scene busy";
        return false;
    }
    g_story_load_generation.fetch_add(1, std::memory_order_acq_rel);
    ::nsmbu_banner_entry_arm();
    ::nsmbu_fill_course_banner_digits();
    if (world >= 0 && world <= 8 && course >= 0 && course <= 255) nsmbu_directed_open((uint8_t)world, (uint8_t)course);
    return true;
}

struct NativeSkip {
    bool active = false;
    bool done = false;
    bool opened = false;
    bool requested = false;
    int file_select_steps = 0;
    int map_wait = 0;
    int area_seen = 0;
    int retries = 0;
    int popup_pulses = 0;
    uint8_t world = 0;
    uint8_t course = 0;
    std::string last;
};

NativeSkip g_native_skip;
char g_native_skip_owner;

void native_note(uint64_t step, const std::string& message) {
    if (message == g_native_skip.last) return;
    g_native_skip.last = message;
    LOG("[open] step %llu %s", (unsigned long long)step, message.c_str());
}

bool course_area_live() {
    uint32_t area = 0;
    std::string err;
    if (!guest::read_u32(kAreaTaskInstance, area, err)) return false;
    return area != 0;
}

void native_intro_skip_tick_impl(uint64_t step) {
    static const std::string pack = mods::packages::open_pack_value();
    static const uint32_t file = mods::packages::open_file_value();
    if (pack.empty()) return;
    if (!g_native_skip.active) {
        int world = 0;
        int course = 0;
        if (std::sscanf(pack.c_str(), "%d-%d", &world, &course) != 2) return;
        if (world < 1 || world > 9 || course < 1 || course > 256) return;
        g_native_skip.active = true;
        g_native_skip.world = (uint8_t)(world - 1);
        g_native_skip.course = (uint8_t)(course - 1);
        native_note(step, "wait boot");
    }
    if (g_native_skip.done) return;

    uint32_t creator = 0;
    std::string err;
    if (!scene_now_creator(creator, err)) {
        native_note(step, "wait scene");
        return;
    }
    if (creator == kCreatorSaveSelect) {
        g_native_skip.done = true;
        native_note(step, "unexpected challenge select");
        return;
    }
    if (g_native_skip.requested) {
        const bool area = course_area_live();
        if (creator == kCreatorCourseTask) {
            g_native_skip.done = true;
            native_note(step, "course up");
            return;
        }
        // The course can stay on screen while the scene id is still the map.
        // A second load in that window builds a layout on the live course heap.
        if (area) {
            g_native_skip.map_wait = 0;
            g_native_skip.area_seen++;
            if (g_native_skip.area_seen >= 30) {
                g_native_skip.done = true;
                native_note(step, "course up");
            }
            return;
        }
        g_native_skip.area_seen = 0;
        // A load during boot can be accepted and still finish on the idle map.
        if (creator == kCreatorMap) {
            std::string busy;
            if (!scene_change_open(busy)) {
                g_native_skip.map_wait = 0;
                return;
            }
            g_native_skip.map_wait++;
            if (g_native_skip.map_wait >= 120 && g_native_skip.retries < 3) {
                g_native_skip.requested = false;
                g_native_skip.retries++;
                g_native_skip.map_wait = 0;
                native_note(step, "retry load from map");
            }
        }
        return;
    }
    if (creator == kCreatorBoot) {
        native_note(step, "wait boot");
        return;
    }
    if (creator == kCreatorFileSelect) {
        g_native_skip.file_select_steps++;
        if (g_native_skip.popup_pulses < 4) {
            if (g_native_skip.file_select_steps % 30 == 0) {
                pad_inject::press(&g_native_skip_owner, input::kA, 3, step);
                g_native_skip.popup_pulses++;
                native_note(step, "press A file_select");
            }
        } else {
            std::string title_err;
            if (scene_transition(kCreatorTitle, 0, title_err)) native_note(step, "open_title");
            else native_note(step, "open_title " + title_err);
        }
        return;
    }
    g_native_skip.file_select_steps = 0;
    if (!g_native_skip.opened) {
        std::string save_err;
        if (!apply_save_file(file, g_native_skip.world, g_native_skip.course, true, save_err)) {
            native_note(step, "apply_save " + save_err);
            return;
        }
        g_native_skip.opened = true;
        char message[64];
        std::snprintf(message, sizeof message, "apply save %u entry %d-%d",
                      file + 1, g_native_skip.world + 1, g_native_skip.course + 1);
        native_note(step, message);
    }
    if (!g_native_skip.requested) {
        std::string load_err;
        if (!scene_load_story_transition(g_native_skip.world, g_native_skip.course, load_err)) {
            native_note(step, "load_pack " + load_err);
            return;
        }
        g_native_skip.requested = true;
        char message[64];
        std::snprintf(message, sizeof message, "load_pack %d-%d",
                      g_native_skip.world + 1, g_native_skip.course + 1);
        native_note(step, message);
    }
}

}

std::atomic<int> g_load_story{-1};
std::mutex g_load_story_mu;
std::string g_load_story_status;

bool story_leave_pending() {
    return g_story_leave_queued.load(std::memory_order_acquire);
}

uint64_t story_load_generation() {
    return g_story_load_generation.load(std::memory_order_acquire);
}

void native_intro_skip_tick(uint64_t step) {
    native_intro_skip_tick_impl(step);
    nsmbu_map_pose_tick();
}

namespace {

bool pack_bytes(uint8_t world, uint8_t course) {
    return world <= 8 && course <= 255;
}

void format_pack(uint8_t world, uint8_t course, std::string& out) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%u-%u", unsigned(world) + 1u, unsigned(course) + 1u);
    out = buf;
}

bool read_ident(uint32_t ea, std::string& out) {
    out.clear();
    for (uint32_t i = 0; i < 16; i++) {
        uint8_t c = 0;
        std::string err;
        if (!guest::read_u8(ea + i, c, err)) return false;
        if (c == 0) break;
        const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
        if (!ok) break;
        out.push_back((char)c);
    }
    return !out.empty();
}

void fill_map_place(SceneReport& out) {
    std::string err;
    uint32_t area = 0;
    if (guest::read_u32(kAreaTaskInstance, area, err)) {
        out.area_known = true;
        out.area = area != 0;
    }
    if (!out.map || !out.world_known || !out.node_known) return;
    uint32_t cs = 0;
    err.clear();
    if (guest::read_u32(kCourseSelectInstance, cs, err) && cs != 0) {
        uint8_t lock = 0;
        err.clear();
        if (guest::read_u8(cs + 0xDC9u, lock, err)) {
            out.map_lock_known = true;
            out.map_lock = lock;
        }
    }
    uint32_t game = 0;
    err.clear();
    if (!guest::read_u32(kMainGame, game, err) || game == 0) return;
    int32_t section = 0;
    err.clear();
    if (!guest::read_s32(game + 0x1A0u, section, err)) return;
    if (out.world < 0 || section < 0 || section > 1 || out.node < 0 || out.node > 255) return;
    uint32_t mgr = 0;
    err.clear();
    if (!guest::read_u32(kCourseSelectMgr, mgr, err) || mgr == 0) return;
    uint32_t path = 0;
    err.clear();
    const uint32_t path_off = 0x60u + (uint32_t)(out.world * 2 + section) * 4u;
    if (!guest::read_u32(mgr + path_off, path, err) || path == 0) return;
    const uint32_t base = path + 0x10u + (uint32_t)out.node * kPathNodeSize;
    uint32_t name_ptr = 0;
    err.clear();
    if (!guest::read_u32(base, name_ptr, err) || name_ptr == 0) return;
    std::string name;
    if (!read_ident(name_ptr, name)) return;
    float nx = 0;
    float ny = 0;
    err.clear();
    if (!guest::read_f32(base + 0x44u, nx, err)) return;
    err.clear();
    if (!guest::read_f32(base + 0x48u, ny, err)) return;
    int32_t title = -1;
    err.clear();
    guest::read_s32(base + 0x50u, title, err);
    out.node_name = std::move(name);
    out.node_pos_known = true;
    out.node_x = nx;
    out.node_y = ny;
    out.map_title_known = true;
    out.map_title = title;

    uint32_t begin = 0;
    uint32_t end = 0;
    err.clear();
    if (!live_actor_range(begin, end, err)) return;
    int players = 0;
    bool got = false;
    float px = 0;
    float py = 0;
    for (uint32_t slot = begin; slot < end; slot += kActorIdxToPtr) {
        uint32_t actor = 0;
        err.clear();
        if (!guest::read_u32(slot, actor, err) || actor == 0) continue;
        uint32_t id = 0;
        if (!actor_profile_id(actor, id, err) || id != kMapPlayerProfile) continue;
        players++;
        if (got) continue;
        float x = 0;
        float y = 0;
        err.clear();
        if (!guest::read_f32(actor + 0x50u, x, err)) continue;
        err.clear();
        if (!guest::read_f32(actor + 0x54u, y, err)) continue;
        px = x;
        py = y;
        got = true;
    }
    out.map_players_known = true;
    out.map_players = players;
    if (got) {
        out.map_player_known = true;
        out.map_x = px;
        out.map_y = py;
    }
}

}

bool leave_course(std::string& err) {
    return leave_course_impl(err);
}

// clearTables_ / buildLayerGrids_ overwrite slot pointers without freeing.
bool free_bg_unit_table_mgr_slots_(uint32_t mgr, uint32_t table_off, std::string& err) {
    for (uint32_t layer = 0; layer < 3u; ++layer) {
        for (uint32_t file = 0; file < 4u; ++file) {
            const uint32_t slot =
                mgr + table_off + file * kBgUnitTableMgrFileStride + layer * kBgUnitTableMgrLayerStride;
            uint32_t ptr = 0;
            if (!guest::read_u32(slot, ptr, err)) return false;
            if (ptr == 0) continue;
            guest_call(t_guest_cpu, kHeapFree, {ptr});
            if (!guest::write_u32(slot, 0, err)) return false;
        }
    }
    return true;
}

// clearTables_ with param==0 uses HeapMgr current-heap (0x02A0D554). That is
// often null on the scripting guest_call thread, so alloc returns 0 and the
// zero-loop stores to EA 0. Pass the heap that owns a live flat mirror instead.
bool bg_unit_table_mgr_heap_(uint32_t mgr, uint32_t& heap, std::string& err) {
    heap = 0;
    uint32_t heap_mgr = 0;
    if (!guest::read_u32(kHeapMgrInstance, heap_mgr, err) || heap_mgr == 0) {
        err = "no heap mgr";
        return false;
    }
    for (uint32_t layer = 0; layer < 3u; ++layer) {
        for (uint32_t file = 0; file < 4u; ++file) {
            const uint32_t slot =
                mgr + kBgUnitTableMgrFlatOff + file * kBgUnitTableMgrFileStride +
                layer * kBgUnitTableMgrLayerStride;
            uint32_t ptr = 0;
            if (!guest::read_u32(slot, ptr, err)) return false;
            if (ptr == 0) continue;
            const uint32_t found = guest_call(t_guest_cpu, kHeapFindContain, {heap_mgr, ptr});
            if (found == 0) continue;
            heap = found;
            return true;
        }
    }
    err = "no bg flat heap";
    return false;
}

// Mid-session loadCourseResPack needs ~48 MiB free on the course heap (outer
// SZS still resident). Host-inject courseN.bin instead: read the live .szs,
// Yaz0+SARC extract, guest_alloc + CourseDataFile::parse. Pa*/actor tree
// holders stay (isArchiveResLoaded); bgdat layers stay until ResMgr unload.
std::vector<uint8_t> yaz0_decode_(const std::vector<uint8_t>& in) {
    if (in.size() < 16 || std::memcmp(in.data(), "Yaz0", 4) != 0) return in;
    const size_t size =
        (size_t)in[4] << 24 | (size_t)in[5] << 16 | (size_t)in[6] << 8 | (size_t)in[7];
    std::vector<uint8_t> out;
    out.reserve(size);
    size_t i = 16;
    while (out.size() < size && i < in.size()) {
        const uint8_t code = in[i++];
        for (int b = 0; b < 8 && out.size() < size; ++b) {
            if (code & (0x80 >> b)) {
                if (i >= in.size()) return {};
                out.push_back(in[i++]);
                continue;
            }
            if (i + 1 >= in.size()) return {};
            const size_t dist = ((in[i] & 15) << 8 | in[i + 1]) + 1;
            size_t len = in[i] >> 4;
            i += 2;
            if (!len) {
                if (i >= in.size()) return {};
                len = in[i++] + 0x12;
            } else {
                len += 2;
            }
            if (dist > out.size()) return {};
            for (size_t k = 0; k < len && out.size() < size; ++k)
                out.push_back(out[out.size() - dist]);
        }
    }
    return out;
}

bool sarc_read_be_(const uint8_t* h, size_t n) {
    return n >= 8 && h[6] == 0xFE;
}

uint16_t sarc_u16_(const uint8_t* h, size_t n, size_t at, bool be) {
    if (at + 2 > n) return 0;
    return be ? (uint16_t)(h[at] << 8 | h[at + 1]) : (uint16_t)(h[at + 1] << 8 | h[at]);
}

uint32_t sarc_u32_(const uint8_t* h, size_t n, size_t at, bool be) {
    if (at + 4 > n) return 0;
    return be ? (uint32_t)h[at] << 24 | (uint32_t)h[at + 1] << 16 | (uint32_t)h[at + 2] << 8 |
                    (uint32_t)h[at + 3]
              : (uint32_t)h[at + 3] << 24 | (uint32_t)h[at + 2] << 16 | (uint32_t)h[at + 1] << 8 |
                    (uint32_t)h[at];
}

bool sarc_find_(const uint8_t* h, size_t n, const char* name, size_t* off, size_t* len) {
    if (n < 0x20 || std::memcmp(h, "SARC", 4) != 0) return false;
    const bool be = sarc_read_be_(h, n);
    const uint32_t data = sarc_u32_(h, n, 0x0C, be);
    const uint16_t count = sarc_u16_(h, n, 0x1A, be);
    const size_t names = 0x20 + (size_t)count * 16 + 8;
    const size_t name_len = std::strlen(name);
    for (uint16_t k = 0; k < count; ++k) {
        const size_t e = 0x20 + (size_t)k * 16;
        const uint32_t attr = sarc_u32_(h, n, e + 4, be);
        const uint32_t begin = sarc_u32_(h, n, e + 8, be);
        const uint32_t end = sarc_u32_(h, n, e + 12, be);
        const size_t at = names + (attr & 0xFFFFu) * 4;
        if (at + name_len + 1 > n || std::memcmp(h + at, name, name_len + 1) != 0) continue;
        if (end < begin) return false;
        *off = (size_t)data + begin;
        *len = end - begin;
        return true;
    }
    return false;
}

bool read_file_bytes_(const std::string& path, std::vector<uint8_t>& out, std::string& err) {
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) {
        err = "can't open " + path;
        return false;
    }
    if (std::fseek(f, 0, SEEK_END) != 0) {
        std::fclose(f);
        err = "seek failed " + path;
        return false;
    }
    const long sz = std::ftell(f);
    if (sz < 0 || sz > (64L << 20)) {
        std::fclose(f);
        err = "bad size " + path;
        return false;
    }
    if (std::fseek(f, 0, SEEK_SET) != 0) {
        std::fclose(f);
        err = "rewind failed " + path;
        return false;
    }
    out.resize((size_t)sz);
    if (sz > 0 && std::fread(out.data(), 1, (size_t)sz, f) != (size_t)sz) {
        std::fclose(f);
        err = "read failed " + path;
        return false;
    }
    std::fclose(f);
    return true;
}

// Retail packs nest courseN.bin under a pack-named inner SARC; some edited
// packs put course/courseN.bin at the outer SARC root.
bool course_sarc_bytes_(const std::vector<uint8_t>& outer, const std::string& pack,
                        std::vector<uint8_t>& course_sarc, std::string& err) {
    if (outer.size() < 0x20 || std::memcmp(outer.data(), "SARC", 4) != 0) {
        err = "pack is not SARC";
        return false;
    }
    size_t off = 0, len = 0;
    if (sarc_find_(outer.data(), outer.size(), "course/course1.bin", &off, &len)) {
        course_sarc = outer;
        return true;
    }
    if (!sarc_find_(outer.data(), outer.size(), pack.c_str(), &off, &len) ||
        off > outer.size() || len > outer.size() - off) {
        err = "no course archive in pack";
        return false;
    }
    std::vector<uint8_t> nested(outer.begin() + (std::ptrdiff_t)off,
                                outer.begin() + (std::ptrdiff_t)(off + len));
    nested = yaz0_decode_(nested);
    if (nested.size() < 0x20 || std::memcmp(nested.data(), "SARC", 4) != 0) {
        err = "nested course archive is not SARC";
        return false;
    }
    course_sarc = std::move(nested);
    return true;
}

constexpr uint32_t kArchiveRawDataOff = 0x14u;
constexpr uint32_t kArchiveRawSizeOff = 0x18u;
constexpr uint32_t kArchiveBufferSizeOff = 0x1Cu;
constexpr uint32_t kSharcHeaderOff = 0x28u;
constexpr uint32_t kSharcFatOff = 0x2Cu;
constexpr uint32_t kSharcFntOff = 0x30u;
constexpr uint32_t kSharcFatSizeOff = 0x34u;
constexpr uint32_t kSharcFatPtrOff = 0x38u;
constexpr uint32_t kSharcDataBlockOff = 0x3Cu;
constexpr uint32_t kResMgrCourseArchiveOff = 0x10u;

bool rebind_sarc_archive_(uint32_t archive, const uint8_t* bytes, size_t len, uint32_t heap,
                          std::string& err) {
    if (archive == 0 || bytes == nullptr || len < 0x20 || std::memcmp(bytes, "SARC", 4) != 0) {
        err = "archive rebind needs a SARC";
        return false;
    }
    if (!sarc_read_be_(bytes, len)) {
        err = "archive rebind needs a big-endian SARC";
        return false;
    }
    const uint16_t header_size = sarc_u16_(bytes, len, 4, true);
    const uint32_t data_off = sarc_u32_(bytes, len, 0x0C, true);
    const uint16_t count = sarc_u16_(bytes, len, 0x1A, true);
    if (header_size != 0x14 || data_off < 0x20 || data_off > len) {
        err = "archive SARC header is bad";
        return false;
    }
    uint32_t raw = 0;
    uint32_t raw_size = 0;
    uint32_t buffer_size = 0;
    if (!guest::read_u32(archive + kArchiveRawDataOff, raw, err)) return false;
    if (!guest::read_u32(archive + kArchiveRawSizeOff, raw_size, err)) return false;
    if (!guest::read_u32(archive + kArchiveBufferSizeOff, buffer_size, err)) return false;
    if (raw == 0) {
        err = "archive has no data";
        return false;
    }
    uint8_t magic[4] = {};
    std::string raw_bytes;
    if (!guest::read_bytes(raw, 4, raw_bytes, err) || raw_bytes.size() != 4 ||
        std::memcmp(raw_bytes.data(), "SARC", 4) != 0) {
        err = "live archive data is not SARC";
        return false;
    }
    uint32_t dest = raw;
    if (len > buffer_size) {
        dest = guest_call(t_guest_cpu, kHeapAlloc, {(uint32_t)len, heap, 0x2000u});
        if (dest == 0) {
            err = "archive alloc failed";
            return false;
        }
        if (!guest::write_u32(archive + kArchiveRawDataOff, dest, err)) return false;
        if (!guest::write_u32(archive + kArchiveBufferSizeOff, (uint32_t)len, err)) return false;
    }
    for (size_t at = 0; at < len;) {
        const size_t chunk = std::min(len - at, size_t(1u << 20));
        if (!guest::write_bytes(dest + (uint32_t)at, bytes + at, chunk, err)) return false;
        at += chunk;
    }
    if (!guest::write_u32(archive + kArchiveRawSizeOff, (uint32_t)len, err)) return false;
    const uint32_t fat = dest + header_size;
    const uint32_t fat_entries = fat + 0x0Cu;
    const uint32_t fnt = fat_entries + (uint32_t)count * 16u + 8u;
    if (!guest::write_u32(archive + kSharcHeaderOff, dest, err)) return false;
    if (!guest::write_u32(archive + kSharcFatOff, fat, err)) return false;
    if (!guest::write_u32(archive + kSharcFntOff, fnt, err)) return false;
    if (!guest::write_u32(archive + kSharcFatSizeOff, count, err)) return false;
    if (!guest::write_u32(archive + kSharcFatPtrOff, fat_entries, err)) return false;
    if (!guest::write_u32(archive + kSharcDataBlockOff, dest + data_off, err)) return false;
    return true;
}

bool guest_safe_string_(uint32_t heap, const std::string& text, uint32_t& out, std::string& err) {
    const uint32_t cstr = guest_call(t_guest_cpu, kHeapAlloc, {(uint32_t)text.size() + 1u, heap, 4u});
    const uint32_t obj = guest_call(t_guest_cpu, kHeapAlloc, {8u, heap, 4u});
    if (cstr == 0 || obj == 0) {
        err = "safe string alloc failed";
        return false;
    }
    if (!guest::write_bytes(cstr, text.c_str(), text.size() + 1u, err)) return false;
    if (!guest::write_u32(obj, cstr, err)) return false;
    if (!guest::write_u32(obj + 4u, kSafeStringVtbl, err)) return false;
    out = obj;
    return true;
}

uint64_t hash_bytes_(const uint8_t* bytes, size_t len) {
    uint64_t hash = 1469598103934665603ull;
    for (size_t i = 0; i < len; ++i) {
        hash ^= bytes[i];
        hash *= 1099511628211ull;
    }
    return hash;
}

struct PackArchiveSnap {
    std::string pack;
    std::map<std::string, uint64_t> hashes;
};

PackArchiveSnap g_pack_snap;
bool g_tileset_reloaded = false;

bool live_pack_path_(uint32_t course_info, std::string& pack, std::string& path, std::string& err) {
    uint8_t world = 0;
    uint8_t course = 0;
    if (!guest::read_u8(course_info + 0x10u, world, err)) return false;
    if (!guest::read_u8(course_info + 0x11u, course, err)) return false;
    if (!pack_bytes(world, course)) {
        err = "bad pack";
        return false;
    }
    format_pack(world, course, pack);
    const std::string guest = "Common/course_res_pack/" + pack + ".szs";
    path = mods::content::replacement(guest);
    if (path.empty()) path = config::game_dir + "/content/" + guest;
    return true;
}

bool read_pack_archive_hashes_(const std::string& pack, const std::string& path,
                               std::map<std::string, uint64_t>& hashes, std::string& err) {
    std::vector<uint8_t> raw;
    if (!read_file_bytes_(path, raw, err)) return false;
    std::vector<uint8_t> outer = yaz0_decode_(raw);
    if (outer.size() < 0x20 || std::memcmp(outer.data(), "SARC", 4) != 0) {
        err = "pack is not SARC";
        return false;
    }
    const bool be = sarc_read_be_(outer.data(), outer.size());
    const uint16_t count = sarc_u16_(outer.data(), outer.size(), 0x1A, be);
    const uint32_t data = sarc_u32_(outer.data(), outer.size(), 0x0C, be);
    const size_t names = 0x20 + (size_t)count * 16 + 8;
    hashes.clear();
    for (uint16_t k = 0; k < count; ++k) {
        const size_t e = 0x20 + (size_t)k * 16;
        const uint32_t attr = sarc_u32_(outer.data(), outer.size(), e + 4, be);
        const uint32_t begin = sarc_u32_(outer.data(), outer.size(), e + 8, be);
        const uint32_t end = sarc_u32_(outer.data(), outer.size(), e + 12, be);
        const size_t at = names + (attr & 0xFFFFu) * 4;
        if (at >= outer.size()) {
            err = "pack name bounds";
            return false;
        }
        size_t nend = at;
        while (nend < outer.size() && outer[nend] != 0) ++nend;
        if (nend >= outer.size() || end < begin || (size_t)data + end > outer.size()) {
            err = "pack entry bounds";
            return false;
        }
        std::string name(reinterpret_cast<const char*>(outer.data() + at), nend - at);
        std::vector<uint8_t> payload(outer.begin() + (std::ptrdiff_t)((size_t)data + begin),
                                     outer.begin() + (std::ptrdiff_t)((size_t)data + end));
        payload = yaz0_decode_(payload);
        hashes[name] = hash_bytes_(payload.data(), payload.size());
    }
    (void)pack;
    return true;
}

void snapshot_live_pack_archives_() {
    std::string err;
    uint32_t course_info = 0;
    if (!guest::read_u32(kCourseInfo, course_info, err) || course_info == 0) {
        g_pack_snap = {};
        return;
    }
    uint32_t area = 0;
    if (!guest::read_u32(kAreaTaskInstance, area, err) || area == 0) {
        g_pack_snap = {};
        return;
    }
    std::string pack;
    std::string path;
    if (!live_pack_path_(course_info, pack, path, err)) return;
    if (g_pack_snap.pack == pack && !g_pack_snap.hashes.empty()) return;
    std::map<std::string, uint64_t> hashes;
    if (!read_pack_archive_hashes_(pack, path, hashes, err)) return;
    g_pack_snap.pack = pack;
    g_pack_snap.hashes = std::move(hashes);
}

bool archive_has_model_(const std::vector<uint8_t>& payload, const std::string& name) {
    if (payload.size() < 0x20 || std::memcmp(payload.data(), "SARC", 4) != 0) return false;
    const std::string file = name + ".bfres";
    size_t off = 0, len = 0;
    return sarc_find_(payload.data(), payload.size(), file.c_str(), &off, &len);
}

bool reload_pack_archive_(uint32_t heap, uint32_t res_mgr, const std::string& name,
                          const std::vector<uint8_t>& payload, std::string& err) {
    uint32_t key = 0;
    if (!guest_safe_string_(heap, name, key, err)) return false;
    const uint32_t archive = guest_call(t_guest_cpu, kResMgrGetArchiveRes, {res_mgr, key});
    if (archive == 0) {
        err = "no live archive " + name;
        return false;
    }
    uint32_t model_mgr = 0;
    if (!guest::read_u32(kModelResourceMgrInstance, model_mgr, err)) return false;
    uint32_t model = 0;
    if (model_mgr != 0) model = guest_call(t_guest_cpu, kModelResourceMgrGetResource, {model_mgr, key});
    // ModelResource still points into the live archive, so drop it before the
    // bytes change. Actor and tileset archives are relocated after load, so the
    // new disk bytes are written back through the live SharcArchiveRes.
    if (model != 0) {
        guest_call(t_guest_cpu, kModelResourceDtor, {model, 1u});
        guest_call(t_guest_cpu, kModelResourceMgrRemove, {model_mgr, key});
    }
    if (!rebind_sarc_archive_(archive, payload.data(), payload.size(), heap, err)) {
        err = name + ": " + err;
        return false;
    }
    if (model_mgr != 0 && archive_has_model_(payload, name)) {
        if (guest_call(t_guest_cpu, kModelResourceMgrLoadResFile, {model_mgr, key, key, heap}) == 0 &&
            guest_call(t_guest_cpu, kModelResourceMgrGetResource, {model_mgr, key}) == 0) {
            err = "load model failed " + name;
            return false;
        }
    }
    std::fprintf(stderr, "[soft_reload] reload archive %s ea=%08x len=%zu model=%d\n", name.c_str(),
                 archive, payload.size(), model != 0 ? 1 : 0);
    return true;
}

bool refresh_course_pack_archives_(uint32_t heap, uint32_t course_info, std::string& err) {
    g_tileset_reloaded = false;
    if (heap == 0) {
        err = "course pack refresh needs heap";
        return false;
    }
    std::string pack;
    std::string path;
    if (!live_pack_path_(course_info, pack, path, err)) return false;

    std::vector<uint8_t> raw;
    if (!read_file_bytes_(path, raw, err)) return false;
    std::vector<uint8_t> outer = yaz0_decode_(raw);
    if (outer.size() < 0x20 || std::memcmp(outer.data(), "SARC", 4) != 0) {
        err = "pack is not SARC";
        return false;
    }

    uint32_t res_mgr = 0;
    if (!guest::read_u32(kResMgrInstance, res_mgr, err) || res_mgr == 0) {
        err = "no res mgr";
        return false;
    }
    uint32_t course_archive = 0;
    if (!guest::read_u32(res_mgr + kResMgrCourseArchiveOff, course_archive, err) ||
        course_archive == 0) {
        err = "no course archive";
        return false;
    }

    std::vector<uint8_t> course_sarc;
    if (!course_sarc_bytes_(outer, pack, course_sarc, err)) return false;
    // The course archive is a SARC of course bins and bgdat layers. Actor and
    // tileset archives are relocated after load, so those reload through ResMgr.
    if (!rebind_sarc_archive_(course_archive, course_sarc.data(), course_sarc.size(), heap, err)) {
        err = pack + ": " + err;
        return false;
    }
    std::fprintf(stderr, "[soft_reload] refresh course archive %s ea=%08x len=%zu\n", pack.c_str(),
                 course_archive, course_sarc.size());

    const bool have_snap = g_pack_snap.pack == pack && !g_pack_snap.hashes.empty();
    const bool be = sarc_read_be_(outer.data(), outer.size());
    const uint16_t count = sarc_u16_(outer.data(), outer.size(), 0x1A, be);
    const uint32_t data = sarc_u32_(outer.data(), outer.size(), 0x0C, be);
    const size_t names = 0x20 + (size_t)count * 16 + 8;
    std::map<std::string, uint64_t> hashes;
    for (uint16_t k = 0; k < count; ++k) {
        const size_t e = 0x20 + (size_t)k * 16;
        const uint32_t attr = sarc_u32_(outer.data(), outer.size(), e + 4, be);
        const uint32_t begin = sarc_u32_(outer.data(), outer.size(), e + 8, be);
        const uint32_t end = sarc_u32_(outer.data(), outer.size(), e + 12, be);
        const size_t at = names + (attr & 0xFFFFu) * 4;
        if (at >= outer.size()) {
            err = "pack name bounds";
            return false;
        }
        size_t nend = at;
        while (nend < outer.size() && outer[nend] != 0) ++nend;
        if (nend >= outer.size() || end < begin || (size_t)data + end > outer.size()) {
            err = "pack entry bounds";
            return false;
        }
        std::string name(reinterpret_cast<const char*>(outer.data() + at), nend - at);
        std::vector<uint8_t> payload(outer.begin() + (std::ptrdiff_t)((size_t)data + begin),
                                     outer.begin() + (std::ptrdiff_t)((size_t)data + end));
        payload = yaz0_decode_(payload);
        const uint64_t hash = hash_bytes_(payload.data(), payload.size());
        hashes[name] = hash;
        if (name == pack) continue;
        if (payload.size() < 0x20 || std::memcmp(payload.data(), "SARC", 4) != 0) continue;
        const auto old = g_pack_snap.hashes.find(name);
        const bool changed = !have_snap || old == g_pack_snap.hashes.end() || old->second != hash;
        if (!changed) continue;
        uint32_t key = 0;
        if (!guest_safe_string_(heap, name, key, err)) return false;
        if (guest_call(t_guest_cpu, kResMgrGetArchiveRes, {res_mgr, key}) == 0) continue;
        if (!reload_pack_archive_(heap, res_mgr, name, payload, err)) return false;
        if (name.rfind("Pa", 0) == 0) g_tileset_reloaded = true;
    }
    g_pack_snap.pack = pack;
    g_pack_snap.hashes = std::move(hashes);
    return true;
}

bool inject_course_bins_from_disk_(uint32_t heap, uint32_t course_data, uint32_t course_info,
                                   std::string& err) {
    if (heap == 0) {
        err = "course bin inject needs heap";
        return false;
    }
    uint8_t world = 0;
    uint8_t course = 0;
    if (!guest::read_u8(course_info + 0x10u, world, err)) return false;
    if (!guest::read_u8(course_info + 0x11u, course, err)) return false;
    if (!pack_bytes(world, course)) {
        err = "bad pack";
        return false;
    }
    std::string pack;
    format_pack(world, course, pack);
    const std::string guest = "Common/course_res_pack/" + pack + ".szs";
    std::string path = mods::content::replacement(guest);
    if (path.empty()) path = config::game_dir + "/content/" + guest;

    std::vector<uint8_t> raw;
    if (!read_file_bytes_(path, raw, err)) return false;
    std::vector<uint8_t> outer = yaz0_decode_(raw);
    if (outer.empty()) {
        err = "yaz0 decode failed";
        return false;
    }
    std::vector<uint8_t> course_sarc;
    if (!course_sarc_bytes_(outer, pack, course_sarc, err)) return false;

    uint32_t parsed = 0;
    for (uint32_t i = 0; i < 4u; ++i) {
        char name[32];
        std::snprintf(name, sizeof(name), "course/course%u.bin", i + 1u);
        size_t off = 0, len = 0;
        if (!sarc_find_(course_sarc.data(), course_sarc.size(), name, &off, &len)) continue;
        if (off > course_sarc.size() || len == 0 || len > course_sarc.size() - off) {
            err = std::string(name) + " bounds";
            return false;
        }
        if (len > (4u << 20)) {
            err = std::string(name) + " too large";
            return false;
        }
        const uint32_t image_ea =
            guest_call(t_guest_cpu, kHeapAlloc, {(uint32_t)len, heap, 4u});
        if (image_ea == 0) {
            err = std::string(name) + " alloc failed";
            return false;
        }
        if (!guest::write_bytes(image_ea, course_sarc.data() + off, len, err)) {
            guest_call(t_guest_cpu, kHeapFree, {image_ea});
            return false;
        }
        const uint32_t file_ea = course_data + kCourseDataFileBaseOff + i * kCourseDataFileStride;
        // loadCourseBin stores mIndex then parse; match that so getFile stays sane.
        if (!guest::write_u32(file_ea, i, err)) {
            guest_call(t_guest_cpu, kHeapFree, {image_ea});
            return false;
        }
        guest_call(t_guest_cpu, kCourseDataFileParse, {file_ea, image_ea});
        ++parsed;
        std::fprintf(stderr, "[soft_reload] inject %s ea=%08x len=%zu\n", name, image_ea, len);
    }
    if (parsed == 0) {
        err = "no courseN.bin in pack";
        return false;
    }
    std::fprintf(stderr, "[soft_reload] pack=%s path=%s parsed=%u\n", pack.c_str(), path.c_str(),
                 parsed);
    return true;
}

bool soft_reload_inplace(std::string& err) {
    if (!t_guest_cpu) {
        err = "no guest cpu";
        return false;
    }
    uint32_t area = 0;
    if (!guest::read_u32(kAreaTaskInstance, area, err)) return false;
    if (area == 0) {
        err = "no course";
        return false;
    }
    uint32_t course = 0;
    if (!guest::read_u32(kCourseTaskInstance, course, err)) return false;
    if (course == 0) {
        err = "no course task";
        return false;
    }
    uint32_t course_data = 0;
    if (!guest::read_u32(kCourseDataInstance, course_data, err)) return false;
    if (course_data == 0) {
        err = "no course data";
        return false;
    }
    uint32_t bg_mgr = 0;
    if (!guest::read_u32(kBgUnitTableMgrInstance, bg_mgr, err)) return false;
    if (bg_mgr == 0) {
        err = "no bg unit table mgr";
        return false;
    }
    uint32_t bg_heap = 0;
    if (!bg_unit_table_mgr_heap_(bg_mgr, bg_heap, err)) return false;
    uint32_t actor_mgr = 0;
    if (!guest::read_u32(kActorMgrSingleton, actor_mgr, err) || actor_mgr == 0) {
        err = "no actor mgr";
        return false;
    }
    uint32_t actor_create = 0;
    if (!guest::read_u32(kActorCreateMgrSingleton, actor_create, err) || actor_create == 0) {
        err = "no actor create mgr";
        return false;
    }
    uint32_t course_info = 0;
    if (!guest::read_u32(kCourseInfo, course_info, err) || course_info == 0) {
        err = "no course info";
        return false;
    }
    uint32_t enter_path = 0;
    if (!guest::read_u32(course_info + kCourseInfoEnterPathOff, enter_path, err)) return false;

    // Drop live actors and Bg first. Those objects still point into the course,
    // tileset, and actor archives, so the archive bytes cannot change under them.
    guest_call(t_guest_cpu, kActorMgrDestroy, {actor_mgr});
    guest_call(t_guest_cpu, kAreaTaskSetLoopType, {area});
    // Free live flats (+0x3B0) and grid roots (+0x40), then initialize with the
    // owning heap so clearTables_ does not take the null current-heap path.
    // Nested grid block buffers still leak until a proper grid dtor exists.
    if (!free_bg_unit_table_mgr_slots_(bg_mgr, kBgUnitTableMgrFlatOff, err)) return false;
    if (!free_bg_unit_table_mgr_slots_(bg_mgr, kBgUnitTableMgrGridOff, err)) return false;
    // Host-read disk .szs and rebind the live archives. Mid-session
    // loadCourseResPack needs the outer SZS resident and OOMs on the live
    // course heap. Then reparse course bins, rebuild Bg from the new bgdat
    // layers, and respawn MapActors.
    if (!refresh_course_pack_archives_(bg_heap, course_info, err)) return false;
    guest_call(t_guest_cpu, kCourseDataLoadRecordCourseFiles, {course_data});
    std::fprintf(stderr, "[soft_reload] reparsed course files\n");
    guest_call(t_guest_cpu, kBgUnitTableMgrInitialize, {bg_mgr, bg_heap});
    if (g_tileset_reloaded) {
        uint8_t file_no = 0;
        if (!guest::read_u8(course_info + 0x12u, file_no, err)) return false;
        uint32_t bg_tex = 0;
        if (!guest::read_u32(kBgTexMgrInstance, bg_tex, err) || bg_tex == 0) {
            err = "no bg tex mgr";
            return false;
        }
        guest_call(t_guest_cpu, kBgTexMgrInitialize, {bg_tex, file_no, bg_heap});
        std::fprintf(stderr, "[soft_reload] reloaded tileset textures file=%u\n", file_no);
    }
    // Retail AreaTask prepare picks B when CourseInfo+0x18 == 3, else A.
    if (enter_path == 3u)
        guest_call(t_guest_cpu, kActorCreateForAreaEnterB, {actor_create});
    else
        guest_call(t_guest_cpu, kActorCreateForAreaEnter, {actor_create});
    return true;
}

void scene_report(SceneReport& out) {
    out = {};
    std::string err;
    uint32_t creator = 0;
    if (scene_now_creator(creator, err)) {
        if (creator == kCreatorBoot) out.scene = "Boot";
        else if (creator == kCreatorFlow) out.scene = "Flow";
        else if (creator == kCreatorFileSelect) out.scene = "FileSelect";
        else if (creator == kCreatorSaveSelect) out.scene = "SaveSelect";
        else if (creator == kCreatorTitle) out.scene = "Title";
        else if (creator == kCreatorMenu) out.scene = "Menu";
        else if (creator == kCreatorMap) out.scene = "Map";
        else if (creator == kCreatorCourseTask) out.scene = "CourseTask";
        else if (creator == kCreatorCourseSelect) out.scene = "CourseSelect";
    }

    uint32_t map = 0;
    err.clear();
    if (guest::read_u32(kCourseSelectInstance, map, err)) {
        out.map_known = true;
        out.map = map != 0;
    }
    uint32_t course = 0;
    err.clear();
    if (guest::read_u32(kCourseTaskInstance, course, err)) {
        out.course_known = true;
        out.course = course != 0;
        if (course != 0) {
            uint8_t a = 0, b = 0, c = 0;
            err.clear();
            if (guest::read_u8(course + 0x134u, a, err) && guest::read_u8(course + 0x135u, b, err) &&
                guest::read_u8(course + 0x136u, c, err)) {
                out.banner_known = true;
                out.banner[0] = a;
                out.banner[1] = b;
                out.banner[2] = c;
            }
        }
    }

    uint32_t info = 0;
    err.clear();
    if (guest::read_u32(kCourseInfo, info, err) && info != 0) {
        uint8_t now_w = 0, now_c = 0, next_w = 0, next_c = 0;
        err.clear();
        const bool now_ok = guest::read_u8(info + 0x10u, now_w, err) && guest::read_u8(info + 0x11u, now_c, err);
        err.clear();
        const bool next_ok = guest::read_u8(info + kCourseInfoNextWorldOff, next_w, err) &&
                             guest::read_u8(info + kCourseInfoNextCourseOff, next_c, err);
        const bool now_pack = now_ok && pack_bytes(now_w, now_c);
        const bool next_pack = next_ok && pack_bytes(next_w, next_c);
        if (now_pack) format_pack(now_w, now_c, out.pack);
        if (now_pack && next_pack && (next_w != now_w || next_c != now_c))
            format_pack(next_w, next_c, out.entering);
        uint8_t file_no = 0;
        uint8_t goto_no = 0;
        uint32_t area_no = 0;
        err.clear();
        if (guest::read_u8(info + 0x12u, file_no, err)) {
            out.course_file_known = true;
            out.course_file = int(file_no) + 1;
        }
        err.clear();
        if (guest::read_u8(info + 0x13u, goto_no, err)) {
            out.entrance_known = true;
            out.entrance = goto_no;
        }
        err.clear();
        if (guest::read_u32(info + 0x14u, area_no, err)) {
            out.area_no_known = true;
            out.area_no = int(area_no);
        }
    }

    uint32_t mgr = 0;
    err.clear();
    if (guest::read_u32(kSubjectMgr, mgr, err) && mgr != 0) {
        uint8_t mode = 0;
        uint8_t file = 0;
        err.clear();
        if (guest::read_u8(mgr + kSubjectModeOff, mode, err) && mode == kSubjectModeActive &&
            guest::read_u8(mgr + kSubjectFileOff, file, err)) {
            out.file_known = true;
            out.file = file;
        }
    }

    uint32_t field = 0;
    err.clear();
    if (guest::read_u32(kFieldGameSingleton, field, err) && field != 0) {
        int32_t cp = 0;
        err.clear();
        if (guest::read_s32(field + 0x10u, cp, err)) {
            out.cp_known = true;
            out.cp = cp;
        }
    }

    if (out.map) {
        uint32_t game = 0;
        err.clear();
        if (guest::read_u32(kMainGame, game, err) && game != 0) {
            int32_t world = 0;
            int32_t node = 0;
            err.clear();
            if (guest::read_s32(game + 0x19Cu, world, err)) {
                out.world_known = true;
                out.world = world;
            }
            err.clear();
            if (guest::read_s32(game + 0x1A4u, node, err)) {
                out.node_known = true;
                out.node = node;
            }
        }
    }
    fill_map_place(out);
}

void request_load_story(int world, int course) {
    if (world < 0 || world > 8 || course < 0 || course > 255) return;
    {
        std::lock_guard<std::mutex> lk(g_load_story_mu);
        g_load_story_status.clear();
    }
    g_load_story.store((world << 8) | course, std::memory_order_release);
    LOG("[overlay] load story requested %d-%d", world + 1, course + 1);
}

void drain_load_story() {
    const int req = g_load_story.exchange(-1, std::memory_order_acq_rel);
    if (req < 0) return;
    std::string err;
    const int world = req >> 8;
    const int course = req & 0xff;
    if (!scene_load_story_transition(world, course, err)) {
        int expected = -1;
        g_load_story.compare_exchange_strong(expected, req, std::memory_order_acq_rel);
        std::lock_guard<std::mutex> lk(g_load_story_mu);
        if (g_load_story_status != err) {
            g_load_story_status = err;
            LOG("[overlay] load story %d-%d: %s", world + 1, course + 1, err.c_str());
        }
        return;
    }
    std::lock_guard<std::mutex> lk(g_load_story_mu);
    g_load_story_status.clear();
    LOG("[overlay] load story %d-%d", world + 1, course + 1);
}

std::string load_story_status() {
    std::lock_guard<std::mutex> lk(g_load_story_mu);
    return g_load_story_status;
}

void set_cpu(Cpu* c) {
    t_guest_cpu = c;
    if (c) drain_load_story();
}

Cpu* cpu() {
    return t_guest_cpu;
}

bool load_story_course(int32_t world, int32_t course, std::string& err) {
    return scene_load_story_transition(world, course, err);
}

bool open_course_select(std::string& err) {
    return scene_transition(kCreatorCourseSelect, 0x000A000Au, err);
}

bool open_title(std::string& err) {
    return scene_transition(kCreatorTitle, 0, err);
}

bool open_file_select(std::string& err) {
    if (!t_guest_cpu) {
        err = "no guest cpu";
        return false;
    }
    if (!scene_change_open(err)) return false;
    uint32_t menu = 0;
    if (!scene_menu_object(menu, err)) return false;
    if (!menu_state_ready(menu, err)) return false;
    uint32_t mgr = 0;
    if (!guest::read_u32(kSubjectMgr, mgr, err)) return false;
    if (mgr == 0) {
        err = "file not ready";
        return false;
    }
    if (guest_call(t_guest_cpu, kSubjectSelectFile, {mgr, 0}) == 0) {
        err = "file not ready";
        return false;
    }
    guest_call(t_guest_cpu, kAppEnterFileState, {menu});
    return true;
}

bool open_first_save(uint32_t file, std::string& err) {
    if (!t_guest_cpu) {
        err = "no guest cpu";
        return false;
    }
    if (!apply_save_file(file, 0, 0, false, err)) return false;
    uint32_t src = 0;
    if (!continue_source(src, err)) return false;
    guest_call(t_guest_cpu, kOpenFirstSave, {src});
    return true;
}

bool open_place(const std::string& place, std::string& err) {
    return open_place_at(place, 0, -1, err);
}

bool open_place_at(const std::string& place, int area, int entrance, std::string& err) {
    if (place == "title") return open_title(err);
    if (place == "file" || place == "fileselect") return open_file_select(err);
    if (place == "map" || place == "courseselect") return open_first_save(mods::packages::open_file_value(), err);
    int32_t world = 0;
    int32_t course = 0;
    if (!parse_course_pack(place.c_str(), place.size(), world, course)) {
        err = "unknown place";
        return false;
    }
    if (entrance >= 0) {
        int area_n = area > 0 ? area : 1;
        if (area_n < 1 || area_n > 4) {
            err = "area must be 1-4";
            return false;
        }
        if (entrance > 255) {
            err = "entrance must be 0-255";
            return false;
        }
        nsmbu_set_story_entrance(static_cast<uint8_t>(area_n - 1), static_cast<uint8_t>(entrance));
    }
    return scene_load_story_transition(world, course, err);
}

namespace {
struct LevelReload {
    enum Phase { Idle, Retry } phase = Idle;
    std::string pack;
    uint64_t started = 0;
    uint64_t last_try = 0;
};

bool reload_file_not_ready(const std::string& err) {
    return err.rfind("can't open ", 0) == 0 || err.rfind("read failed ", 0) == 0 ||
           err.rfind("seek failed ", 0) == 0 || err.rfind("rewind failed ", 0) == 0 ||
           err.rfind("bad size ", 0) == 0 || err == "yaz0 decode failed" || err == "pack is not SARC" ||
           err == "nested course archive is not SARC" || err == "no course archive in pack" ||
           err == "no courseN.bin in pack" || err.find(" bounds") != std::string::npos ||
           err == "no course" || err == "no course task" || err == "no course data" ||
           err == "no bg unit table mgr" || err == "no actor mgr" || err == "no actor create mgr" ||
           err == "no course info";
}
LevelReload g_level_reload;

struct LevelOpen {
    enum Phase { Idle, Leave, WaitLeft, Enter, WaitCourse } phase = Idle;
    std::string pack;
    uint64_t started = 0;
};
LevelOpen g_level_open;

struct LevelHardReload {
    enum Phase { Idle, Leave, WaitLeft, Enter, WaitCourse } phase = Idle;
    std::string pack;
    int area = 1;
    int entrance = -1;
    uint64_t started = 0;
};
LevelHardReload g_level_hard_reload;

bool in_live_course(const SceneReport& scene) {
    return scene.area || scene.scene == "CourseTask" || scene.scene == "Menu";
}

bool map_ready_for_open(const SceneReport& scene) {
    return scene.map && !scene.area && !scene.course;
}
}

void service_level_open() {
    if (g_level_open.phase == LevelOpen::Idle) {
        std::string pack;
        if (!mods::packages::take_level_open(pack)) return;
        g_level_reload = {};
        g_level_hard_reload = {};
        g_level_open = {};
        g_level_open.phase = LevelOpen::Enter;
        g_level_open.pack = pack;
        g_level_open.started = interp::logic_steps();
        SceneReport scene;
        scene_report(scene);
        if (in_live_course(scene)) {
            g_level_open.phase = LevelOpen::Leave;
            return;
        }
    }
    if (interp::logic_steps() - g_level_open.started > 60ull * 180ull) {
        std::fprintf(stderr, "[mod-manager] level open timed out for %s\n", g_level_open.pack.c_str());
        g_level_open.phase = LevelOpen::Idle;
        return;
    }
    std::string err;
    SceneReport scene;
    scene_report(scene);
    if (g_level_open.phase == LevelOpen::Leave) {
        if (!in_live_course(scene)) {
            g_level_open.phase = LevelOpen::WaitLeft;
        } else if (!leave_course(err)) {
            if (err.rfind("scene busy", 0) == 0) return;
            if (err == "no course") {
                g_level_open.phase = LevelOpen::WaitLeft;
            } else {
                std::fprintf(stderr, "[mod-manager] level open leave failed: %s\n", err.c_str());
                g_level_open.phase = LevelOpen::Idle;
                return;
            }
        } else {
            g_level_open.phase = LevelOpen::WaitLeft;
            return;
        }
    }
    if (g_level_open.phase == LevelOpen::WaitLeft) {
        if (in_live_course(scene) || !map_ready_for_open(scene)) return;
        g_level_open.phase = LevelOpen::Enter;
    }
    if (g_level_open.phase == LevelOpen::Enter) {
        if (!open_place(g_level_open.pack, err)) {
            if (err.rfind("scene busy", 0) == 0 || err == "leaving course" || err == "flow task missing")
                return;
            std::fprintf(stderr, "[mod-manager] level open enter failed: %s\n", err.c_str());
            g_level_open.phase = LevelOpen::Idle;
            return;
        }
        g_level_open.phase = LevelOpen::WaitCourse;
        return;
    }
    if (g_level_open.phase == LevelOpen::WaitCourse) {
        interp::PlayerSnapshot snap;
        if (!scene.course || scene.pack != g_level_open.pack || !interp::player_snapshot(snap, 0)) return;
        std::fprintf(stderr, "[mod-manager] opened level %s\n", g_level_open.pack.c_str());
        g_level_open.phase = LevelOpen::Idle;
    }
}

void service_level_hard_reload() {
    if (g_level_open.phase != LevelOpen::Idle) return;
    if (g_level_hard_reload.phase == LevelHardReload::Idle) {
        std::string pack;
        if (!mods::packages::take_level_hard_reload(pack)) return;
        SceneReport scene;
        scene_report(scene);
        if (!scene.course || scene.pack != pack) return;
        g_level_reload = {};
        g_level_hard_reload = {};
        g_level_hard_reload.phase = LevelHardReload::Leave;
        g_level_hard_reload.pack = pack;
        g_level_hard_reload.area = scene.course_file_known && scene.course_file >= 1 && scene.course_file <= 4
                                       ? scene.course_file
                                       : 1;
        g_level_hard_reload.entrance = scene.entrance_known ? scene.entrance : -1;
        g_level_hard_reload.started = interp::logic_steps();
    }
    if (interp::logic_steps() - g_level_hard_reload.started > 60ull * 180ull) {
        std::fprintf(stderr, "[mod-manager] hard reload timed out for %s\n", g_level_hard_reload.pack.c_str());
        g_level_hard_reload.phase = LevelHardReload::Idle;
        return;
    }
    std::string err;
    SceneReport scene;
    scene_report(scene);
    if (g_level_hard_reload.phase == LevelHardReload::Leave) {
        if (!in_live_course(scene)) {
            g_level_hard_reload.phase = LevelHardReload::WaitLeft;
        } else if (!leave_course(err)) {
            if (err.rfind("scene busy", 0) == 0) return;
            if (err == "no course") {
                g_level_hard_reload.phase = LevelHardReload::WaitLeft;
            } else {
                std::fprintf(stderr, "[mod-manager] hard reload leave failed: %s\n", err.c_str());
                g_level_hard_reload.phase = LevelHardReload::Idle;
                return;
            }
        } else {
            g_level_hard_reload.phase = LevelHardReload::WaitLeft;
            return;
        }
    }
    if (g_level_hard_reload.phase == LevelHardReload::WaitLeft) {
        if (in_live_course(scene) || !map_ready_for_open(scene)) return;
        g_level_hard_reload.phase = LevelHardReload::Enter;
    }
    if (g_level_hard_reload.phase == LevelHardReload::Enter) {
        if (!open_place_at(g_level_hard_reload.pack, g_level_hard_reload.area, g_level_hard_reload.entrance, err)) {
            if (err.rfind("scene busy", 0) == 0 || err == "leaving course" || err == "flow task missing")
                return;
            std::fprintf(stderr, "[mod-manager] hard reload enter failed: %s\n", err.c_str());
            g_level_hard_reload.phase = LevelHardReload::Idle;
            return;
        }
        g_level_hard_reload.phase = LevelHardReload::WaitCourse;
        return;
    }
    if (g_level_hard_reload.phase == LevelHardReload::WaitCourse) {
        interp::PlayerSnapshot snap;
        if (!scene.course || scene.pack != g_level_hard_reload.pack || !interp::player_snapshot(snap, 0)) return;
        std::fprintf(stderr, "[mod-manager] hard reloaded level %s\n", g_level_hard_reload.pack.c_str());
        g_level_hard_reload.phase = LevelHardReload::Idle;
    }
}

void service_level_reload() {
    if (g_level_open.phase != LevelOpen::Idle) return;
    if (g_level_hard_reload.phase != LevelHardReload::Idle) return;
    if (g_level_reload.phase == LevelReload::Idle) snapshot_live_pack_archives_();
    if (g_level_reload.phase == LevelReload::Idle) {
        std::string pack;
        if (!mods::packages::take_level_reload(pack)) return;
        SceneReport scene;
        scene_report(scene);
        if (!scene.course || scene.pack != pack) return;
        g_level_reload = {};
        g_level_reload.phase = LevelReload::Retry;
        g_level_reload.pack = pack;
        g_level_reload.started = interp::logic_steps();
    }
    SceneReport scene;
    scene_report(scene);
    if (!scene.course || scene.pack != g_level_reload.pack) {
        g_level_reload.phase = LevelReload::Idle;
        return;
    }
    const uint64_t now = interp::logic_steps();
    if (g_level_reload.last_try && now - g_level_reload.last_try < 6) return;
    g_level_reload.last_try = now;
    std::string err;
    if (soft_reload_inplace(err)) {
        std::fprintf(stderr, "[mod-manager] reloaded level %s in place\n", g_level_reload.pack.c_str());
        g_level_reload.phase = LevelReload::Idle;
        return;
    }
    if (reload_file_not_ready(err) && now - g_level_reload.started <= 60ull * 3ull) return;
    std::fprintf(stderr, "[mod-manager] in-place reload failed for %s: %s\n", g_level_reload.pack.c_str(),
                 err.c_str());
    g_level_reload.phase = LevelReload::Idle;
}

const char* player_mode_name(int mode) {
    switch (mode) {
    case 0: return "small";
    case 1: return "normal";
    case 2: return "fire";
    case 3: return "mini";
    case 4: return "propeller";
    case 5: return "penguin";
    case 6: return "ice";
    case 7: return "squirrel";
    case 8: return "p-squirrel";
    default: return "";
    }
}

bool probe_actors(int limit, float radius, ActorProbe& out, std::string& err) {
    out = {};
    if (limit < 1) limit = 1;
    if (limit > 64) limit = 64;
    std::string local;
    bool entered = false;
    if (player_entered(0, entered, local) && entered) {
        uint32_t slot = 0;
        int32_t mode = 0;
        if (slot_addr(0, slot, local) && guest::read_s32(slot + kModeOff, mode, local)) {
            out.power_known = true;
            out.power = mode;
            const char* name = player_mode_name(mode);
            if (name[0]) std::snprintf(out.power_name, sizeof out.power_name, "%s", name);
        }
    }
    float px = 0, py = 0, pz = 0;
    bool have = false;
    uint32_t player = 0;
    if (entered && actor_addr(0, player, local) && read_vec3(player, kPosX, kPosY, kPosZ, px, py, pz, local))
        have = true;
    uint32_t begin = 0, end = 0;
    if (!live_actor_range(begin, end, err)) {
        if (!out.power_known) return false;
        err.clear();
        return true;
    }
    struct Cand {
        ActorRow row;
        float dist;
    };
    Cand cand[520];
    int n = 0;
    for (uint32_t slot = begin; slot < end && n < 520; slot += kActorIdxToPtr) {
        uint32_t actor = 0;
        local.clear();
        if (!guest::read_u32(slot, actor, local) || actor == 0 || actor == player) continue;
        if (!guest_ok(actor, kActorVptr + 4, local)) continue;
        bool is_actor_value = false;
        if (!actor_is_actor(actor, is_actor_value, local) || !is_actor_value) continue;
        uint32_t profile = 0;
        float x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0;
        if (!actor_profile_id(actor, profile, local)) continue;
        if (!read_vec3(actor, kPosX, kPosY, kPosZ, x, y, z, local)) continue;
        local.clear();
        if (!read_vec3(actor, kSpeedX, kSpeedY, kSpeedZ, vx, vy, vz, local)) {
            vx = vy = vz = 0;
        }
        float dist = 0;
        if (have) {
            const float dx = x - px, dy = y - py, dz = z - pz;
            dist = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (radius > 0.f && dist > radius) continue;
        }
        cand[n].row.profile = profile;
        cand[n].row.x = x;
        cand[n].row.y = y;
        cand[n].row.z = z;
        cand[n].row.vx = vx;
        cand[n].row.vy = vy;
        cand[n].row.vz = vz;
        cand[n].dist = dist;
        n++;
    }
    if (have) {
        std::sort(cand, cand + n, [](const Cand& a, const Cand& b) { return a.dist < b.dist; });
    }
    if (n > limit) n = limit;
    out.count = n;
    for (int i = 0; i < n; i++) out.rows[i] = cand[i].row;
    err.clear();
    return true;
}

bool find_live_profile(uint32_t profile, uint32_t need_bytes, uint32_t& out, std::string& err) {
    out = 0;
    uint32_t begin = 0, end = 0;
    if (!live_actor_range(begin, end, err)) return false;
    for (uint32_t slot = begin; slot < end; slot += kActorIdxToPtr) {
        uint32_t actor = 0;
        std::string local;
        if (!guest::read_u32(slot, actor, local) || actor == 0) continue;
        if (!guest_ok(actor, need_bytes, local)) continue;
        bool is_actor_value = false;
        if (!actor_is_actor(actor, is_actor_value, local) || !is_actor_value) continue;
        uint32_t id = 0;
        if (!actor_profile_id(actor, id, local) || id != profile) continue;
        out = actor;
        return true;
    }
    err = "actor not found";
    return false;
}

bool force_boss_end(uint32_t profile, std::string& err) {
    if (!t_guest_cpu) {
        err = "no guest cpu";
        return false;
    }
    if (profile == 0) {
        err = "profile required";
        return false;
    }
    uint32_t boss = 0;
    if (!find_live_profile(profile, kBossLifeHP + 4, boss, err)) return false;
    if (!guest::write_s32(boss + kBossLifeHP, 0, err)) return false;

    // Flag only. BattleIn polls mIsBattleEdDemo and changeStates itself — forcing
    // changeState/init from a guest job re-enters BattleEd mid-frame and soft-locks
    // on the blur (phase script never advances). Also skip fumiProc: DieFumi leaves
    // a stuck hit flash when BattleEd does not take over.
    guest_call(t_guest_cpu, kBossStartBattleEdDemo, {boss});

    uint32_t demo = 0;
    uint32_t status = 0;
    std::string local;
    if (guest::read_u32(kActorStatus, status, local) && status != 0)
        guest::read_u32(status + kActorStatusDemoOff, demo, local);
    if (demo == 0 || !guest_ok(demo, kFinalKoopaDemoPhase + 4, local)) {
        if (!find_live_profile(kFinalKoopaDemoProfile, kFinalKoopaDemoPhase + 4, demo, err))
            return false;
    }
    if (!guest::write_u8(demo + kBossDemoIsBattleEd, 1, err)) return false;
    // BattleStDemo leaves mDemoPhase high (often 9). BattleEd execute switches on
    // that field: phase 0 is a no-op, phase 9 waits on +0x1842. Init seeds 1;
    // seed 1 here too so a missed init cannot jump mid-script or stall at 0.
    if (!guest::write_u32(demo + kFinalKoopaDemoPhase, 1, err)) return false;

    uint32_t phase = 0;
    uint32_t state_id = 0;
    uint8_t flag = 0;
    guest::read_u32(demo + kFinalKoopaDemoPhase, phase, local);
    guest::read_u32(demo + kBossDemoStateId, state_id, local);
    guest::read_u8(demo + kBossDemoIsBattleEd, flag, local);
    std::fprintf(stderr,
        "[force_boss_end] boss=%08x demo=%08x flag=%u phase=%u state=%08x\n",
        boss, demo, flag, phase, state_id);
    err.clear();
    return true;
}

bool resolve_final_koopa_demo(uint32_t& demo, std::string& err) {
    demo = 0;
    uint32_t status = 0;
    std::string local;
    if (guest::read_u32(kActorStatus, status, local) && status != 0)
        guest::read_u32(status + kActorStatusDemoOff, demo, local);
    if (demo != 0 && guest_ok(demo, kFinalKoopaDemoPhase + 4, local)) {
        err.clear();
        return true;
    }
    return find_live_profile(kFinalKoopaDemoProfile, kFinalKoopaDemoPhase + 4, demo, err);
}

bool read_boss_demo(BossDemoSnap& out, std::string& err) {
    out = {};
    uint32_t demo = 0;
    if (!resolve_final_koopa_demo(demo, err)) return false;
    std::string local;
    out.demo = demo;
    guest::read_u32(demo + kBossDemoStateId, out.state_id, local);
    guest::read_u32(demo + kFinalKoopaDemoPhase, out.phase, local);
    guest::read_u32(demo + kBossDemoEdState, out.ed_state, local);
    guest::read_u8(demo + kBossDemoIsBattleEd, out.flag, local);
    err.clear();
    return true;
}

bool set_boss_demo_phase(uint32_t phase, std::string& err) {
    uint32_t demo = 0;
    if (!resolve_final_koopa_demo(demo, err)) return false;
    if (!guest::write_u32(demo + kFinalKoopaDemoPhase, phase, err)) return false;
    std::fprintf(stderr, "[boss_demo] demo=%08x phase=%u\n", demo, phase);
    err.clear();
    return true;
}

bool skip_boss_demo_land(std::string& err) {
    uint32_t demo = 0;
    if (!resolve_final_koopa_demo(demo, err)) return false;
    // Keep mDemoPhase on the real script. Force land + camera-arrive helpers so
    // BattleEd phases 2–3 can advance without a grounded Mario or finished lerp.
    cheats::set_force_boss_demo_land(true);
    if (!guest::write_u32(demo + kBossDemoIdleTimer, 0u, err)) return false;
    uint32_t phase = 0;
    std::string local;
    guest::read_u32(demo + kFinalKoopaDemoPhase, phase, local);
    // Phase 3 needs mIsClear / flag0 / lerp snaps. Do not set mIsClear before
    // phase 3 — that can dump the course as if the fight already cleared.
    if (phase >= 3) {
        if (!guest::write_u8(demo + kBossDemoIsClear, 1, err)) return false;
        if (!guest::write_u8(demo + kFinalKoopaDemoFlag0, 1, err)) return false;
        constexpr float kBattleEdPhase3ZTarget = 1.55f;
        if (!guest::write_f32(demo + 0x1818u, kBattleEdPhase3ZTarget, err)) return false;
        float target = 0.f;
        if (guest::read_f32(demo + 0x1804u, target, local))
            guest::write_f32(demo + 0x17FCu, target, local);
        if (guest::read_f32(demo + 0x1808u, target, local))
            guest::write_f32(demo + 0x1800u, target, local);
        // Large step so one execute finishes any residual approach.
        guest::write_f32(demo + 0x180Cu, 1000.f, local);
        guest::write_f32(demo + 0x1810u, 1000.f, local);
    }
    // Late BattleEd gates (USA 1.3.0 execute 0x020933A0). Flag/phase only —
    // never teleport Mario; BattleEd's own setControlDemoWalk owns position.
    //   9: +0x1842, then phase=10
    //  10: +0x1843, then phase=11
    //  11: one-shot → 12; 12: walk targets → 13
    if (phase == 9) {
        if (!guest::write_u8(demo + 0x1842u, 1, err)) return false;
        if (!guest::write_u32(demo + kFinalKoopaDemoPhase, 10u, err)) return false;
        phase = 10;
    }
    if (phase == 10) {
        if (!guest::write_u8(demo + 0x1843u, 1, err)) return false;
        if (!guest::write_u32(demo + kFinalKoopaDemoPhase, 11u, err)) return false;
        phase = 11;
    }
    if (phase == 11) {
        if (!guest::write_u32(demo + kFinalKoopaDemoPhase, 12u, err)) return false;
        phase = 12;
    }
    if (phase == 12) {
        uint32_t mgr = 0;
        uint32_t player = 0;
        if (guest::read_u32(kPlayerMgrSingleton, mgr, local) && mgr != 0 &&
            guest::read_u32(mgr + 0x20u, player, local) && player != 0) {
            uint32_t bits = 0;
            if (guest::read_u32(player + 0x1accu, bits, local))
                guest::write_u32(player + 0x1accu, bits | 1u, local);
        }
        if (!guest::write_u32(demo + kFinalKoopaDemoPhase, 13u, err)) return false;
        phase = 13;
    }
    std::fprintf(
        stderr,
        "[boss_demo] skip_land demo=%08x phase=%u land=force clear=%u\n",
        demo,
        phase,
        phase >= 3 ? 1u : 0u);
    err.clear();
    return true;
}

}
