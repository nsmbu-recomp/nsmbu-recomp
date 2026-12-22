#include "mods/sdk/leave_enter.h"

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace {

int g_failed = 0;

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            g_failed++;                                                                  \
        }                                                                                \
    } while (0)

class FakeHost : public mods::scene::LeaveEnterHost {
public:
    uint64_t now = 10;
    mods::scene::LeaveEnterScene live;
    bool leave_ok = true;
    std::string leave_err;
    bool enter_ok = true;
    std::string enter_err;
    bool player = true;
    int leave_calls = 0;
    int enter_calls = 0;
    std::string last_pack;
    int last_area = 0;
    int last_entrance = -1;
    std::vector<std::string> logs;

    uint64_t steps() override { return now; }
    void scene(mods::scene::LeaveEnterScene& out) override { out = live; }
    bool leave(std::string& err) override {
        ++leave_calls;
        if (!leave_ok) {
            err = leave_err;
            return false;
        }
        live.area = false;
        live.course = false;
        live.map = true;
        live.scene = "CourseSelect";
        live.pack.clear();
        return true;
    }
    bool enter(const std::string& pack, int area, int entrance, std::string& err) override {
        ++enter_calls;
        last_pack = pack;
        last_area = area;
        last_entrance = entrance;
        if (!enter_ok) {
            err = enter_err;
            return false;
        }
        live.area = true;
        live.course = true;
        live.map = false;
        live.scene = "CourseTask";
        live.pack = pack;
        return true;
    }
    bool player_ready() override { return player; }
    void log(const char* line) override { logs.emplace_back(line); }
};

void course_live(FakeHost& host) {
    host.live.area = true;
    host.live.course = true;
    host.live.map = false;
    host.live.scene = "CourseTask";
    host.live.pack = "1-1";
    host.live.course_file_known = true;
    host.live.course_file = 2;
    host.live.entrance_known = true;
    host.live.entrance = 5;
}

}

int main() {
    using mods::scene::LeaveEnterRequest;
    using mods::scene::cancel_leave_enter;
    using mods::scene::leave_enter_busy;
    using mods::scene::request_leave_enter;
    using mods::scene::service_leave_enter;

    FakeHost host;
    course_live(host);
    LeaveEnterRequest req;
    req.pack = "1-1";
    req.area = 2;
    req.entrance = 5;
    req.done = "hard reloaded level";
    CHECK(request_leave_enter(host, req));
    CHECK(leave_enter_busy());
    CHECK(!request_leave_enter(host, req));
    service_leave_enter(host);
    CHECK(host.leave_calls == 1);
    CHECK(leave_enter_busy());
    service_leave_enter(host);
    CHECK(host.enter_calls == 1);
    CHECK(host.last_pack == "1-1");
    CHECK(host.last_area == 2);
    CHECK(host.last_entrance == 5);
    service_leave_enter(host);
    CHECK(!leave_enter_busy());
    CHECK(!host.logs.empty());
    CHECK(host.logs.back().find("hard reloaded level 1-1") != std::string::npos);

    cancel_leave_enter();
    host = {};
    host.live.map = true;
    host.live.scene = "CourseSelect";
    req = {};
    req.pack = "1-2";
    CHECK(request_leave_enter(host, req));
    service_leave_enter(host);
    CHECK(host.leave_calls == 0);
    CHECK(host.enter_calls == 1);
    CHECK(host.last_pack == "1-2");
    service_leave_enter(host);
    CHECK(!leave_enter_busy());

    cancel_leave_enter();
    host = {};
    course_live(host);
    host.enter_ok = false;
    host.enter_err = "scene busy";
    req.pack = "1-1";
    CHECK(request_leave_enter(host, req));
    service_leave_enter(host);
    service_leave_enter(host);
    CHECK(host.enter_calls == 1);
    CHECK(leave_enter_busy());
    host.enter_ok = true;
    service_leave_enter(host);
    CHECK(host.enter_calls == 2);
    service_leave_enter(host);
    CHECK(!leave_enter_busy());

    cancel_leave_enter();
    host = {};
    course_live(host);
    req.pack = "1-1";
    req.timeout = "hard reload timed out";
    CHECK(request_leave_enter(host, req));
    host.now += 60ull * 180ull + 1;
    service_leave_enter(host);
    CHECK(!leave_enter_busy());
    CHECK(!host.logs.empty());
    CHECK(host.logs.back().find("hard reload timed out for 1-1") != std::string::npos);

    if (g_failed) {
        std::fprintf(stderr, "leave_enter_test: %d checks failed\n", g_failed);
        return 1;
    }
    std::puts("leave_enter_test: all checks passed");
    return 0;
}
