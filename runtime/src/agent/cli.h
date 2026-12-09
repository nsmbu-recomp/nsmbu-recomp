#pragma once

// Loopback command listener for tools/run/cli.py. A debug build starts it from agent_ctl::init.
namespace agent_cli {

void start();
void stop();

}
