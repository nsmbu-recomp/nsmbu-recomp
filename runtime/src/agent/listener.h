#pragma once

// Loopback command listener for `just scripting`. A debug build starts it from agent_ctl::init.
namespace agent_listener {

void start();
void stop();

}
