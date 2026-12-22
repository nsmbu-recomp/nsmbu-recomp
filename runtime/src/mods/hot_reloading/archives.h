#pragma once

#include <cstdint>
#include <string>

namespace mods::hot_reloading {

void snapshot_live_pack_archives();
void wait_pack_snapshot();
bool refresh_course_pack_archives(uint32_t heap, uint32_t course_info, std::string& err);
bool tileset_reloaded();

}
