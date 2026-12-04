#pragma once

#include "guest_addr.h"

#include <cstring>

// USA_V0 and EU_V0 are the original discs. They have no Pro Controller path.
// A combo pack is title version 0 and still has that path, so the name decides.
inline bool guest_has_pro_controller() {
    const char* name = g_guest_build_name;
    return std::strcmp(name, "USA_V0") != 0 && std::strcmp(name, "EU_V0") != 0;
}
