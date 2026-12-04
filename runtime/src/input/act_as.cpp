#include "input/input.h"

#include "core/env.h"
#include "core/runtime.h"

#include <atomic>
#include <cstring>

namespace input {

static ActAs act_from_env() {
    const char* e = env::PRO_CONTROLLER();
    if (!e || !*e || std::strcmp(e, "0") == 0) return ActAs::GamePad;
    if (std::strcmp(e, "2") == 0 || std::strcmp(e, "remote") == 0 || std::strcmp(e, "wiimote") == 0)
        return ActAs::Remote;
    return ActAs::Pro;
}

static std::atomic<int> g_act{(int)act_from_env()};

ActAs act_as() { return (ActAs)g_act.load(std::memory_order_relaxed); }

void set_act_as(ActAs kind) {
    g_act.store((int)kind, std::memory_order_relaxed);
    LOG("[input] keyboard/controller act as %s", act_as_name());
}

const char* act_as_name() {
    switch (act_as()) {
    case ActAs::Pro: return "Pro Controller";
    case ActAs::Remote: return "Wii Remote";
    default: return "GamePad";
    }
}

bool gamepad_controller() { return act_as() == ActAs::GamePad; }
bool pro_controller() { return act_as() == ActAs::Pro; }
void set_pro_controller(bool on) { set_act_as(on ? ActAs::Pro : ActAs::GamePad); }

int saved_controller_mode() {
    if (act_as() == ActAs::Pro) return 2;
    if (act_as() == ActAs::Remote) return 3;
    return 1;
}

void set_saved_controller(int mode) {
    if (mode == 1) set_act_as(ActAs::GamePad);
    else if (mode == 2) set_act_as(ActAs::Pro);
    else if (mode == 3) set_act_as(ActAs::Remote);
}

} // namespace input
