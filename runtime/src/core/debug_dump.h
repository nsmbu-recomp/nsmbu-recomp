#pragma once

#include <string>

namespace debug_dump {

// Queue a dump from the input thread. Guest memory is read on the next game tick.
void request();

// Write logs/debug.txt now. Call only on the game thread after mods::scene::set_cpu.
// Returns the path written, or empty on failure.
std::string write_now();

// Write a pending dump on the game thread (after mods::scene::set_cpu).
void service();

}
