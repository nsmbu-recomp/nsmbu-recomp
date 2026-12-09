#pragma once

// HTTP MCP on 127.0.0.1. A debug build starts it from agent_ctl::init.
namespace agent_mcp {

void start();
void stop();

}
