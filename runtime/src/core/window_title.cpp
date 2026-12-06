#include "core/window_title.h"

#include "app_title.h"
#include "core/build_info.h"
#include "core/env.h"
#include "core/odin_log.h"
#include "guest_addr.h"

#include <cstdio>
#include <cstring>

namespace window_title {

bool odin_take_game_label(const char* name, int version, char* out, size_t cap);
void odin_compare_game_label(const char* name, int version, const char* cxx, size_t cap);
bool odin_take_base(const char* version, const char* app, const char* game_name, int game_version, char* out,
                    size_t cap);
void odin_compare_base(const char* version, const char* app, const char* game_name, int game_version, const char* cxx,
                       size_t cap);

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

void format_game_label_cxx(char* out, size_t cap) {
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

void format_game_label(char* out, size_t cap) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        if (odin_take_game_label(g_guest_build_name, g_guest_build_title_version, out, cap))
            return;
    }
    env::odin_only_note_fallback();
    format_game_label_cxx(out, cap);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_game_label(g_guest_build_name, g_guest_build_title_version, out, cap);
}

bool odin_take_base(const char* version, const char* app, const char* game_name, int game_version, char* out,
                    size_t cap);
void odin_compare_base(const char* version, const char* app, const char* game_name, int game_version, const char* cxx,
                       size_t cap);

void format_base_cxx(char* out, size_t cap) {
    if (!out || !cap)
        return;
    char release[48];
    char game[48];
    release_label(release, sizeof release);
    format_game_label_cxx(game, sizeof game);
    std::snprintf(out, cap, "%s - %s - %s", app_title::kName, release, game);
}

void format_base(char* out, size_t cap) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        if (odin_take_base(build::version(), app_title::kName, g_guest_build_name, g_guest_build_title_version, out,
                           cap))
            return;
    }
    env::odin_only_note_fallback();
    format_base_cxx(out, cap);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_base(build::version(), app_title::kName, g_guest_build_name, g_guest_build_title_version, out,
                          cap);
}

}
