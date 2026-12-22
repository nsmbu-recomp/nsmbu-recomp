#include "mods/hot_reloading/archives.h"
#include "mods/hot_reloading/hot_reloading.h"

#include "hooks/interp.h"
#include "mods/packages.h"
#include "mods/sdk/leave_enter.h"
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
bool g_hard_reload_busy = false;

void cancel() {
    g_level_reload = {};
    g_hard_reload_busy = false;
    mods::scene::cancel_leave_enter();
}

void service_hard_reload() {
    if (g_hard_reload_busy && !mods::scene::leave_enter_busy()) g_hard_reload_busy = false;
    if (mods::scene::level_open_busy()) return;
    std::string pack;
    if (!mods::packages::take_level_hard_reload(pack)) return;
    mods::scene::SceneReport scene;
    mods::scene::scene_report(scene);
    if (!scene.course || scene.pack != pack) return;
    g_level_reload = {};
    mods::scene::LeaveEnterRequest req;
    req.pack = pack;
    req.area = scene.course_file_known && scene.course_file >= 1 && scene.course_file <= 4
                   ? scene.course_file
                   : 1;
    req.entrance = scene.entrance_known ? scene.entrance : -1;
    req.done = "hard reloaded level";
    req.timeout = "hard reload timed out";
    req.leave_fail = "hard reload leave failed";
    req.enter_fail = "hard reload enter failed";
    if (!mods::scene::request_leave_enter(req)) return;
    g_hard_reload_busy = true;
}

void service_reload() {
    if (mods::scene::level_open_busy()) return;
    if (g_hard_reload_busy) return;
    if (g_level_reload.phase == LevelReload::Idle && mods::packages::any_level_watch())
        snapshot_live_pack_archives();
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
    wait_pack_snapshot();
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
