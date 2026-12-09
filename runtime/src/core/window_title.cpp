#include "core/window_title.h"

#include "app_title.h"
#include "core/build_info.h"
#include "core/env.h"
#include "guest_addr.h"

#include <cstdio>
#include <cstring>

namespace window_title {

static void release_label(char* out, size_t cap) {
    const char* v = build::version();
    if (!out || cap <= 1 || !v || !*v) {
        if (out && cap)
            out[0] = 0;
        return;
    }
    if (std::strncmp(v, "dev", 3) == 0) {
        std::snprintf(out, cap, "dev git");
        return;
    }
    const char* plus = std::strchr(v, '+');
    if (plus) {
        const char* base = v;
        size_t n = (size_t)(plus - v);
        if (n > 0 && *base == 'v') {
            base++;
            n--;
        }
        std::snprintf(out, cap, "%.*s git", (int)n, base);
        return;
    }
    std::snprintf(out, cap, "%s", v);
}

void format_settings_banner(char* out, size_t cap) {
    if (!out || cap <= 1) {
        if (out && cap)
            out[0] = 0;
        return;
    }
    char release[48];
    release_label(release, sizeof release);
    const char* rel = release;
    if (rel[0] == 'v' && rel[1] >= '0' && rel[1] <= '9')
        rel++;
    const char* game = g_guest_build_label;
    if (!game || !*game)
        game = g_guest_build_name;
    if (!game || !*game) {
        std::snprintf(out, cap, "%s", rel);
        return;
    }
    std::snprintf(out, cap, "%s %s", rel, game);
}

void format_game_label(char* out, size_t cap) {
    const char* name = g_guest_build_name;
    if (!out || cap <= 1 || !name || !*name) {
        if (out && cap)
            out[0] = 0;
        return;
    }
    const char* v0 = std::strstr(name, "_V0");
    if (v0 && v0[3] == '\0') {
        std::snprintf(out, cap, "%.*s v0", (int)(v0 - name), name);
        return;
    }
    if (std::strncmp(name, "NSMBU_NSLU_", 11) == 0) {
        std::snprintf(out, cap, "NSMBU+NSLU %s v%d", name + 11, g_guest_build_title_version);
        return;
    }
    std::snprintf(out, cap, "%s v%d", name, g_guest_build_title_version);
}

void format_base(char* out, size_t cap) {
    if (!out || cap <= 1) {
        if (out && cap)
            out[0] = 0;
        return;
    }
    std::snprintf(out, cap, "%s", app_title::kName);
    const char* session = env::SESSION();
    if (!session || !*session || std::strcmp(session, "default") == 0) return;
    std::snprintf(out + std::strlen(out), cap - std::strlen(out), " [%s]", session);
}

}
