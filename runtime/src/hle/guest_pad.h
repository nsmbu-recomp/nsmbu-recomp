#pragma once

#include "guest_addr.h"

#include <cstring>

inline bool guest_has_pro_controller() {
    const char* name = g_guest_build_name;
    return std::strcmp(name, "USA_V0") != 0 && std::strcmp(name, "EU_V0") != 0;
}

inline uint32_t guest_play_log_drc_off() {
    const char* name = g_guest_build_name;
    if (std::strcmp(name, "USA_V0") == 0 || std::strcmp(name, "EU_V0") == 0) return 0xA09C2u;
    return 0xA1772u;
}
