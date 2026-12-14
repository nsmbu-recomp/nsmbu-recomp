#pragma once

// Loopback command listener for `just scripting`. A debug build starts it from scripting_ctl::init.
namespace scripting_listener {

void start();
void stop();

}
