#pragma once

#include <cstdint>

namespace status_log {

// Emit a single [status] line to nsmbu.log when scene, level, or UI fields change.
void on_logic_step(uint64_t step);

} // namespace status_log
