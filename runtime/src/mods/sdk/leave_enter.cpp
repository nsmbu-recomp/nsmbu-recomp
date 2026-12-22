#include "mods/sdk/leave_enter.h"

#include <cstdio>

namespace mods::scene {
namespace {

struct LeaveEnter {
    enum Phase { Idle, Leave, WaitLeft, Enter, WaitCourse } phase = Idle;
    std::string pack;
    int area = 0;
    int entrance = -1;
    uint64_t started = 0;
    const char* done = "opened level";
    const char* timeout = "level open timed out";
    const char* leave_fail = "level open leave failed";
    const char* enter_fail = "level open enter failed";
};

LeaveEnter g_leave_enter;

bool retry_enter(const std::string& err) {
    return err.rfind("scene busy", 0) == 0 || err == "leaving course" || err == "flow task missing";
}

}

bool in_live_course(const LeaveEnterScene& scene) {
    return scene.area || scene.scene == "CourseTask" || scene.scene == "Menu";
}

bool map_ready_for_open(const LeaveEnterScene& scene) {
    return scene.map && !scene.area && !scene.course;
}

bool request_leave_enter(LeaveEnterHost& host, const LeaveEnterRequest& req) {
    if (g_leave_enter.phase != LeaveEnter::Idle || req.pack.empty()) return false;
    LeaveEnterScene scene;
    host.scene(scene);
    g_leave_enter = {};
    g_leave_enter.pack = req.pack;
    g_leave_enter.area = req.area;
    g_leave_enter.entrance = req.entrance;
    g_leave_enter.started = host.steps();
    g_leave_enter.done = req.done;
    g_leave_enter.timeout = req.timeout;
    g_leave_enter.leave_fail = req.leave_fail;
    g_leave_enter.enter_fail = req.enter_fail;
    g_leave_enter.phase = in_live_course(scene) ? LeaveEnter::Leave : LeaveEnter::Enter;
    return true;
}

void service_leave_enter(LeaveEnterHost& host) {
    if (g_leave_enter.phase == LeaveEnter::Idle) return;
    if (host.steps() - g_leave_enter.started > 60ull * 180ull) {
        char line[160];
        std::snprintf(line, sizeof line, "[mod-manager] %s for %s", g_leave_enter.timeout,
                      g_leave_enter.pack.c_str());
        host.log(line);
        g_leave_enter.phase = LeaveEnter::Idle;
        return;
    }
    std::string err;
    LeaveEnterScene scene;
    host.scene(scene);
    if (g_leave_enter.phase == LeaveEnter::Leave) {
        if (!in_live_course(scene)) {
            g_leave_enter.phase = LeaveEnter::WaitLeft;
        } else if (!host.leave(err)) {
            if (err.rfind("scene busy", 0) == 0) return;
            if (err == "no course") {
                g_leave_enter.phase = LeaveEnter::WaitLeft;
            } else {
                char line[192];
                std::snprintf(line, sizeof line, "[mod-manager] %s: %s", g_leave_enter.leave_fail,
                              err.c_str());
                host.log(line);
                g_leave_enter.phase = LeaveEnter::Idle;
                return;
            }
        } else {
            g_leave_enter.phase = LeaveEnter::WaitLeft;
            return;
        }
    }
    if (g_leave_enter.phase == LeaveEnter::WaitLeft) {
        if (in_live_course(scene) || !map_ready_for_open(scene)) return;
        g_leave_enter.phase = LeaveEnter::Enter;
    }
    if (g_leave_enter.phase == LeaveEnter::Enter) {
        if (!host.enter(g_leave_enter.pack, g_leave_enter.area, g_leave_enter.entrance, err)) {
            if (retry_enter(err)) return;
            char line[192];
            std::snprintf(line, sizeof line, "[mod-manager] %s: %s", g_leave_enter.enter_fail,
                          err.c_str());
            host.log(line);
            g_leave_enter.phase = LeaveEnter::Idle;
            return;
        }
        g_leave_enter.phase = LeaveEnter::WaitCourse;
        return;
    }
    if (g_leave_enter.phase == LeaveEnter::WaitCourse) {
        if (!scene.course || scene.pack != g_leave_enter.pack || !host.player_ready()) return;
        char line[160];
        std::snprintf(line, sizeof line, "[mod-manager] %s %s", g_leave_enter.done,
                      g_leave_enter.pack.c_str());
        host.log(line);
        g_leave_enter.phase = LeaveEnter::Idle;
    }
}

bool leave_enter_busy() {
    return g_leave_enter.phase != LeaveEnter::Idle;
}

void cancel_leave_enter() {
    g_leave_enter = {};
}

}
