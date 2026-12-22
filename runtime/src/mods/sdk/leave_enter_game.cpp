#include "mods/sdk/leave_enter.h"

#include "hooks/interp.h"
#include "mods/sdk/nsmbu.h"

#include <cstdio>

namespace mods::scene {
namespace {

void fill_scene(const SceneReport& report, LeaveEnterScene& out) {
    out.area = report.area;
    out.course = report.course;
    out.map = report.map;
    out.scene = report.scene;
    out.pack = report.pack;
    out.course_file_known = report.course_file_known;
    out.course_file = report.course_file;
    out.entrance_known = report.entrance_known;
    out.entrance = report.entrance;
}

class GameLeaveEnterHost : public LeaveEnterHost {
public:
    uint64_t steps() override { return interp::logic_steps(); }
    void scene(LeaveEnterScene& out) override {
        SceneReport report;
        scene_report(report);
        fill_scene(report, out);
    }
    bool leave(std::string& err) override { return leave_course(err); }
    bool enter(const std::string& pack, int area, int entrance, std::string& err) override {
        return open_place_at(pack, area, entrance, err);
    }
    bool player_ready() override {
        interp::PlayerSnapshot snap;
        return interp::player_snapshot(snap, 0);
    }
    void log(const char* line) override { std::fprintf(stderr, "%s\n", line); }
};

GameLeaveEnterHost g_game_host;

}

bool request_leave_enter(const LeaveEnterRequest& req) {
    return request_leave_enter(g_game_host, req);
}

void service_leave_enter() {
    service_leave_enter(g_game_host);
}

}
