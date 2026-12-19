#pragma once

#include "guest_addr.h"

#include <cstring>

// USA_V0 and EU_V0 are the original discs. They have no Pro Controller path.
// A combo pack is title version 0 and still has that path, so the name decides.
inline bool guest_has_pro_controller() {
    const char* name = g_guest_build_name;
    return std::strcmp(name, "USA_V0") != 0 && std::strcmp(name, "EU_V0") != 0;
}

// Play-log byte copied into MainGame+0x14. Base discs use a shorter object.
inline uint32_t guest_play_log_drc_off() {
    const char* name = g_guest_build_name;
    if (std::strcmp(name, "USA_V0") == 0 || std::strcmp(name, "EU_V0") == 0) return 0xA09C2u;
    return 0xA1772u;
}
