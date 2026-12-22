#pragma once

#include <cstdint>
#include <string>

namespace mods::scene {

struct LeaveEnterScene {
    bool area = false;
    bool course = false;
    bool map = false;
    std::string scene;
    std::string pack;
    bool course_file_known = false;
    int course_file = 0;
    bool entrance_known = false;
    int entrance = 0;
};

class LeaveEnterHost {
public:
    virtual ~LeaveEnterHost() = default;
    virtual uint64_t steps() = 0;
    virtual void scene(LeaveEnterScene& out) = 0;
    virtual bool leave(std::string& err) = 0;
    virtual bool enter(const std::string& pack, int area, int entrance, std::string& err) = 0;
    virtual bool player_ready() = 0;
    virtual void log(const char* line) = 0;
};

struct LeaveEnterRequest {
    std::string pack;
    int area = 0;
    int entrance = -1;
    const char* done = "opened level";
    const char* timeout = "level open timed out";
    const char* leave_fail = "level open leave failed";
    const char* enter_fail = "level open enter failed";
};

bool in_live_course(const LeaveEnterScene& scene);
bool map_ready_for_open(const LeaveEnterScene& scene);
bool request_leave_enter(LeaveEnterHost& host, const LeaveEnterRequest& req);
void service_leave_enter(LeaveEnterHost& host);
bool leave_enter_busy();
void cancel_leave_enter();

bool request_leave_enter(const LeaveEnterRequest& req);
void service_leave_enter();

}
