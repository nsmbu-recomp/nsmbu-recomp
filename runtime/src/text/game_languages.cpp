
#include "text/game_languages.h"

#include "core/env.h"
#include "core/odin_log.h"

#include <atomic>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>

namespace config {
extern std::string game_dir;
}

namespace game_lang {
namespace {

const char* const kNames[kLanguages] = {"Japanese", "English", "French", "German", "Italian", "Spanish",
                                        "Chinese", "Korean", "Dutch", "Portuguese", "Russian", "Chinese (Taiwan)"};

std::mutex g_mu;
Start g_start;
std::atomic<bool> g_started{false};

std::string g_scanned_dir;
bool g_carried[kLanguages];

void ensure_scan() {
    if (g_scanned_dir == config::game_dir) return;
    g_scanned_dir = config::game_dir;
    std::memset(g_carried, 0, sizeof(g_carried));
    namespace fs = std::filesystem;
    std::error_code ec;
    bool any = false;
    for (const char* region : {"US", "EU", "JP"}) {
        const fs::path dir = fs::path(config::game_dir) / "content" / region;
        if (!fs::is_directory(dir, ec)) continue;
        for (fs::directory_iterator it(dir, ec), end; it != end; it.increment(ec)) {
            if (ec || !it->is_directory(ec)) continue;
            const std::string folder = it->path().filename().string();
            if (folder == "font" || folder == "timestamp") continue;
            for (int i = 0; i < kLanguages; i++) {
                if (folder == kNames[i]) {
                    g_carried[i] = true;
                    any = true;
                    break;
                }
            }
        }
    }
    if (!any) g_carried[1] = true;
}

}

const char* name_cxx(int language) { return language >= 0 && language < kLanguages ? kNames[language] : "?"; }

bool odin_take_name(int language, const char** out);
void odin_compare_name(int language, const char* cxx);

const char* name(int language) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        const char* odin = nullptr;
        if (odin_take_name(language, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const char* cxx = name_cxx(language);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_name(language, cxx);
    return cxx;
}

bool carried(int language) {
    if (language < 0 || language >= kLanguages) return false;
    ensure_scan();
    return g_carried[language];
}

bool odin_take_usable(int language, bool carried_flag, int* out);
void odin_compare_usable(int language, bool carried_flag, int cxx);

int usable_cxx(int language) { return carried(language) ? language : 1; }

int usable(int language) {
    const bool has = carried(language);
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = 1;
        if (odin_take_usable(language, has, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const int cxx = has ? language : 1;
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_usable(language, has, cxx);
    return cxx;
}

bool odin_take_choose(int language, bool carried_flag, int* out);
void odin_compare_choose(int language, bool carried_flag, int cxx);

Start choose_cxx(int language) {
    Start s;
    s.language = usable_cxx(language);
    return s;
}

Start choose(int language) {
    const bool has = carried(language);
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = 1;
        if (odin_take_choose(language, has, &odin)) {
            Start s;
            s.language = odin;
            return s;
        }
    }
    env::odin_only_note_fallback();
    const Start cxx = choose_cxx(language);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_choose(language, has, cxx.language);
    return cxx;
}

Start current() {
    std::lock_guard<std::mutex> lk(g_mu);
    return g_start;
}

void begin(const Start& start) {
    std::lock_guard<std::mutex> lk(g_mu);
    g_start = start;
    g_started.store(true, std::memory_order_release);
}

int started() { return g_started.load(std::memory_order_acquire) ? current().language : -1; }
void set_started(int language) {
    Start s;
    s.language = language;
    begin(s);
}

}
