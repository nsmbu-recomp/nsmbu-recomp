#include "mods/hot_reloading/pack.h"

#include "core/runtime.h"
#include "mods/content.h"
#include "mods/guest_mem.h"

namespace mods::hot_reloading {

bool live_pack_path(uint32_t course_info, std::string& pack, std::string& path, std::string& err) {
    uint8_t world = 0;
    uint8_t course = 0;
    if (!guest::read_u8(course_info + 0x10u, world, err)) return false;
    if (!guest::read_u8(course_info + 0x11u, course, err)) return false;
    if (!pack_bytes(world, course)) {
        err = "bad pack";
        return false;
    }
    format_pack(world, course, pack);
    const std::string guest = "Common/course_res_pack/" + pack + ".szs";
    path = mods::content::replacement(guest);
    if (path.empty()) path = config::game_dir + "/content/" + guest;
    return true;
}

}
