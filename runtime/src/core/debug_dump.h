#pragma once

#include <string>

namespace debug_dump {

// Queue a dump from the input thread. Guest memory is read on the next game tick.
void request();

// Write dump.txt now. Call only on the game thread after mods::scene::set_cpu.
// Returns the cwd path written, or empty on failure.
std::string write_now();

// Write pending dump.txt on the game thread (after mods::scene::set_cpu).
void service();

}
