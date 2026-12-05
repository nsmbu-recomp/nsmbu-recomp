
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>
#include "core/env.h"
#include "text/game_languages.h"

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

namespace config {
std::string game_dir, save_dir;
}

namespace fs = std::filesystem;

int main(int argc, char** argv) {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());
    assert(argc == 2);
    assert(std::string(game_lang::name(1)) == "English" && std::string(game_lang::name(11)) == "Chinese (Taiwan)" &&
           std::string(game_lang::name(12)) == "?" && std::string(game_lang::name(-1)) == "?");
    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    assert(std::strcmp(game_lang::name(1), "English") == 0);
    assert(std::strcmp(game_lang::name(11), "Chinese (Taiwan)") == 0);
    assert(std::strcmp(game_lang::name(0), "Japanese") == 0);
    assert(std::strcmp(game_lang::name(12), "?") == 0);
    assert(std::strcmp(game_lang::name(-1), "?") == 0);
    assert(g_logs.empty());
    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert(std::strcmp(game_lang::name(1), "English") == 0);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    const fs::path root = fs::path(argv[1]);
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root / "content" / "US" / "English", ec);
    fs::create_directories(root / "content" / "US" / "French", ec);
    fs::create_directories(root / "content" / "US" / "font", ec);
    fs::create_directories(root / "content" / "US" / "timestamp", ec);
    config::game_dir = root.string();

    assert(game_lang::carried(1) && game_lang::carried(2) && !game_lang::carried(5) && !game_lang::carried(3));
    assert(game_lang::usable(2) == 2 && game_lang::usable(5) == 1 && game_lang::usable(3) == 1 &&
           game_lang::usable(12) == 1 && game_lang::usable(-1) == 1);
    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    assert(game_lang::usable(2) == 2 && game_lang::usable(5) == 1 && game_lang::usable(12) == 1 &&
           game_lang::usable(-1) == 1);
    assert(g_logs.empty());
    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert(game_lang::usable(2) == 2);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());
    assert(game_lang::choose(7).language == 1);
    assert(game_lang::choose(2).language == 2);
    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    assert(game_lang::choose(7).language == 1);
    assert(game_lang::choose(2).language == 2);
    assert(g_logs.empty());
    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert(game_lang::choose(2).language == 2);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    const fs::path empty = root / "empty";
    fs::create_directories(empty, ec);
    config::game_dir = empty.string();
    assert(game_lang::carried(1) && !game_lang::carried(2) && game_lang::usable(2) == 1);

    assert(game_lang::started() == -1);
    game_lang::set_started(5);
    assert(game_lang::started() == 5);
    assert(game_lang::current().language == 5);

    fs::remove_all(root, ec);
    puts("game_languages_test: language names, disc carried, fallback to English, started state passed");
}
