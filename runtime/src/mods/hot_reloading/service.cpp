#include "mods/hot_reloading/archives.h"
#include "mods/hot_reloading/hot_reloading.h"

#include "hooks/interp.h"
#include "mods/packages.h"
#include "mods/sdk/nsmbu.h"

#include <cstdio>
#include <string>

namespace mods::hot_reloading {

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

struct LevelHardReload {
    enum Phase { Idle, Leave, WaitLeft, Enter, WaitCourse } phase = Idle;
    std::string pack;
    int area = 1;
    int entrance = -1;
    uint64_t started = 0;
};

LevelHardReload g_level_hard_reload;

bool in_live_course(const mods::scene::SceneReport& scene) {
    return scene.area || scene.scene == "CourseTask" || scene.scene == "Menu";
}

bool map_ready_for_open(const mods::scene::SceneReport& scene) {
    return scene.map && !scene.area && !scene.course;
}

void cancel() {
    g_level_reload = {};
    g_level_hard_reload = {};
}

void service_hard_reload() {
    if (mods::scene::level_open_busy()) return;
    if (g_level_hard_reload.phase == LevelHardReload::Idle) {
        std::string pack;
        if (!mods::packages::take_level_hard_reload(pack)) return;
        mods::scene::SceneReport scene;
        mods::scene::scene_report(scene);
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
    mods::scene::SceneReport scene;
    mods::scene::scene_report(scene);
    if (g_level_hard_reload.phase == LevelHardReload::Leave) {
        if (!in_live_course(scene)) {
            g_level_hard_reload.phase = LevelHardReload::WaitLeft;
        } else if (!mods::scene::leave_course(err)) {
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
        if (!mods::scene::open_place_at(g_level_hard_reload.pack, g_level_hard_reload.area,
                                        g_level_hard_reload.entrance, err)) {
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

void service_reload() {
    if (mods::scene::level_open_busy()) return;
    if (g_level_hard_reload.phase != LevelHardReload::Idle) return;
    if (g_level_reload.phase == LevelReload::Idle) snapshot_live_pack_archives();
    if (g_level_reload.phase == LevelReload::Idle) {
        std::string pack;
        if (!mods::packages::take_level_reload(pack)) return;
        mods::scene::SceneReport scene;
        mods::scene::scene_report(scene);
        if (!scene.course || scene.pack != pack) return;
        g_level_reload = {};
        g_level_reload.phase = LevelReload::Retry;
        g_level_reload.pack = pack;
        g_level_reload.started = interp::logic_steps();
    }
    mods::scene::SceneReport scene;
    mods::scene::scene_report(scene);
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

}
