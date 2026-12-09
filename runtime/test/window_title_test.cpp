#include "app_title.h"
#include "core/window_title.h"
#include "guest_addr.h"

#include <cstdio>
#include <cstring>

static int failures = 0;

static void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

static bool ascii_only(const char* s) {
    for (; *s; ++s) {
        if ((unsigned char)*s > 127)
            return false;
    }
    return true;
}

int main() {
    char buf[window_title::kCap];
    char game[window_title::kCap];
    window_title::format_base(buf, sizeof buf);
    window_title::format_game_label(game, sizeof game);
    char banner[window_title::kCap];
    window_title::format_settings_banner(banner, sizeof banner);
    check(std::strstr(banner, g_guest_build_label) != nullptr, "settings banner game label");
    check(ascii_only(banner), "settings banner ascii");
    check(std::strcmp(buf, app_title::kName) == 0, "window title is app name only");
    check(std::strstr(buf, game) == nullptr, "no game label in window title");
    check(ascii_only(buf), "ascii only");
    check(game[0] != 0, "game label helper");
    return failures ? 1 : 0;
}
