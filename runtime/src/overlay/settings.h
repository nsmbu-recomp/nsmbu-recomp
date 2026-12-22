#pragma once

#include <string>

namespace settings {

bool env_locks(const char* key);
bool apply_live(const char* key, const std::string& value);
bool apply(const char* key, const std::string& value);
bool apply_saved(const char* key);

}
