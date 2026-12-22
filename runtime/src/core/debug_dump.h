#pragma once

#include <string>

namespace debug_dump {


void queue_from_input_thread();

std::string write_snapshot_on_game_thread();

void flush_queued_on_game_tick();

}
