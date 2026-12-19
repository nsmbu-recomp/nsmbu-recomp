#pragma once

#include <string>

#include "input/input.h"

namespace scripting_ctl {

void init();
void shutdown();
void service();
void guest_service();
void guest_observe();
void apply_pad(input::PadState& pad, int player);
void apply_touch(input::PadState& pad);
bool active();

// One scripting command JSON object with numeric "id" and "cmd". Returns the reply line.
std::string exchange(const std::string& request_json, int timeout_ms);

}
