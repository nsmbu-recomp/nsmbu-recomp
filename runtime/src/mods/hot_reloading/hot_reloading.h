#pragma once

#include <string>

namespace mods::hot_reloading {

bool soft_reload_inplace(std::string& err);
void service_reload();
void service_hard_reload();
void cancel();

}
