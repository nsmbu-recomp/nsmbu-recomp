#pragma once
#include <string>
#include <string_view>

namespace mods::packages {

// English course titles keyed by pack token. Unknown packs return empty.
std::string_view course_english_name(std::string_view pack);

}
