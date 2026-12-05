#include "core/build_info.h"
#include "core/env.h"
#include "core/window_title.h"
#include "guest_addr.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
static std::vector<std::string> g_logs;
void log_msg(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    g_logs.emplace_back(buf);
    std::fprintf(stderr, "%s\n", buf);
}
static void put_env(const char* name, const char* value) { setenv(name, value, 1); }
static void clear_env(const char* name) { unsetenv(name); }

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
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());
    char buf[window_title::kCap];
    char game[window_title::kCap];
    window_title::format_base(buf, sizeof buf);
    window_title::format_game_label(game, sizeof game);
    check(std::strstr(buf, "New Super Mario Bros. U") != nullptr, "app name");
    check(std::strstr(buf, game) != nullptr, "game label");
    check(std::strstr(buf, "Europe") == nullptr && std::strstr(buf, "European") == nullptr, "no region prose");
    check(ascii_only(buf), "ascii only");
    if (build::dev()) {
        check(std::strstr(buf, " git") != nullptr, "local build label");
        check(std::strchr(buf, '+') == nullptr, "no git describe suffix");
    } else
        check(std::strstr(buf, build::version()) != nullptr, "release version");

    char saved_base[window_title::kCap];
    char saved[window_title::kCap];
    std::snprintf(saved_base, sizeof saved_base, "%s", buf);
    std::snprintf(saved, sizeof saved, "%s", game);
    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    window_title::format_game_label(game, sizeof game);
    check(std::strcmp(game, saved) == 0, "odin shadow game label");
    check(g_logs.empty(), "odin shadow logs");
    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    window_title::format_game_label(game, sizeof game);
    check(std::strcmp(game, saved) == 0, "odin only game label");
#if NSMBU_HAS_ODIN
    check(!g_logs.empty(), "odin only log");
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0, "odin only prefix");
    check(env::odin_only_fallback_count() == 0, "odin only no fallback");
#else
    check(g_logs.empty(), "odin absent");
#endif
    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    window_title::format_base(buf, sizeof buf);
    check(std::strcmp(buf, saved_base) == 0, "odin shadow base");
    check(g_logs.empty(), "odin shadow base logs");
    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    window_title::format_base(buf, sizeof buf);
    check(std::strcmp(buf, saved_base) == 0, "odin only base");
#if NSMBU_HAS_ODIN
    check(!g_logs.empty(), "odin only base log");
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0, "odin only base prefix");
    check(env::odin_only_fallback_count() == 0, "odin only base no fallback");
#else
    check(g_logs.empty(), "odin base absent");
#endif
    clear_env(env::ODIN_ONLY.name());

    return failures ? 1 : 0;
}
