#define ENV_KEEP_ROWS
#include "core/env.h"

#include "platform/host.h"

#include <algorithm>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#if defined(_WIN32)
#include <stdlib.h>
#endif

namespace env {
namespace {

#define ENV_CATALOG(id, lit, kind, group, label, tag) {&id, Kind::kind, Group::group, label, Tag_##tag},
const Row g_rows[] = {ENV_ROWS(ENV_CATALOG)};
#undef ENV_CATALOG
static_assert(sizeof(g_rows) / sizeof(g_rows[0]) == static_cast<size_t>(catalog_count), "catalog size");

bool g_locked[catalog_count];

#define ENV_CPU(id, lit, kind, group, label, tag) CPU_##tag(id)
#define CPU_none(id)
#define CPU_placed(id)
#define CPU_quit(id)
#define CPU_debug(id)
#define CPU_cpu(id) id,
#define ENV_CPU_N(id, lit, kind, group, label, tag) CPUN_##tag(id)
#define CPUN_none(id)
#define CPUN_placed(id)
#define CPUN_quit(id)
#define CPUN_debug(id)
#define CPUN_cpu(id) +1
static_assert((0 ENV_ROWS(ENV_CPU_N)) == vulkan_cpu_path_count, "cpu path rows");
#undef ENV_CPU_N
#undef CPUN_none
#undef CPUN_placed
#undef CPUN_quit
#undef CPUN_debug
#undef CPUN_cpu

std::string trim(std::string s) {
    size_t a = 0;
    while (a < s.size() && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r')) a++;
    size_t b = s.size();
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) b--;
    return s.substr(a, b - a);
}

std::string settings_path() {
    if (const char* e = SETTINGS()) return e;
    if (NO_HOST_INPUT()) return {};
    return host::config_dir() + "/settings.ini";
}

void load_items(const std::string& path, std::vector<std::pair<std::string, std::string>>& items) {
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = trim(line.substr(0, eq));
        if (key.empty()) continue;
        items.emplace_back(std::move(key), trim(line.substr(eq + 1)));
    }
}

bool write_items(const std::string& path, const std::vector<std::pair<std::string, std::string>>& items) {
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
    const std::string tmp = path + ".tmp";
    {
        std::ofstream out(tmp, std::ios::trunc);
        out << "# New Super Mario Bros. U settings (settings overlay, ` or F12)\n";
        for (const auto& item : items) out << item.first << '=' << item.second << '\n';
        if (!out) return false;
    }
    if (!host::replace_file(tmp, path)) return false;
    return true;
}

void put_new(const char* name, const char* value) {
#if defined(_WIN32)
    if (std::getenv(name)) return;
    _putenv_s(name, value);
#else
    setenv(name, value, 0);
#endif
}

int row_index(const char* name) {
    for (int i = 0; i < catalog_count; i++) {
        if (std::strcmp(g_rows[i].var->name(), name) == 0) return i;
    }
    return -1;
}

}  // namespace

const Var vulkan_cpu_paths[vulkan_cpu_path_count] = {ENV_ROWS(ENV_CPU)};
#undef ENV_CPU
#undef CPU_none
#undef CPU_placed
#undef CPU_quit
#undef CPU_debug
#undef CPU_cpu
#undef ENV_ROWS

const char* expand_path(const char* path) {
    if (!path || !path[0]) return path;
    if (path[0] != '~') return path;
    if (path[1] && path[1] != '/') return path;
    const char* home = nullptr;
#if defined(_WIN32)
    home = getenv("USERPROFILE");
    if (!home) home = getenv("HOME");
#else
    home = getenv("HOME");
#endif
    if (!home) home = ".";
    static thread_local std::string out;
    out = path[1] == '/' ? std::string(home) + (path + 1) : home;
    return out.c_str();
}

const char* path(const Var& var) {
    const char* e = var();
    return expand_path(e);
}

const Row* catalog() { return g_rows; }

const char* group_label(Group group) {
    switch (group) {
    case Group::Session: return "Session";
    case Group::Display: return "Display";
    case Group::Input: return "Input";
    case Group::Audio: return "Audio";
    case Group::Interpolation: return "Interpolation";
    case Group::Saves: return "Saves";
    case Group::Capture: return "Capture";
    case Group::Shaders: return "Shaders";
    case Group::Vulkan: return "Vulkan";
    case Group::Traces: return "Traces";
    case Group::Tests: return "Tests";
    }
    return "";
}

bool launch_locked(int index) {
    if (index < 0 || index >= catalog_count) return false;
    return g_locked[index];
}

void set(const Var& var, const char* value) {
    if (!value) {
        unset(var);
        return;
    }
#if defined(_WIN32)
    _putenv_s(var.name(), value);
#else
    setenv(var.name(), value, 1);
#endif
}

void unset(const Var& var) {
#if defined(_WIN32)
    _putenv_s(var.name(), "");
#else
    unsetenv(var.name());
#endif
}

void apply_saved() {
    for (int i = 0; i < catalog_count; i++) g_locked[i] = g_rows[i].var->present();
    const std::string path = settings_path();
    if (path.empty()) return;
    std::vector<std::pair<std::string, std::string>> items;
    load_items(path, items);
    for (const auto& item : items) {
        if (item.first.compare(0, 4, "dbg.") != 0) continue;
        if (item.second.empty()) continue;
        const int index = row_index(item.first.c_str() + 4);
        if (index < 0 || g_locked[index] || (g_rows[index].tags & Tag_placed)) continue;
        put_new(g_rows[index].var->name(), item.second.c_str());
    }
}

void store_saved(const char* key, const char* value) {
    if (!key || !*key) return;
    const std::string path = settings_path();
    if (path.empty()) return;
    std::vector<std::pair<std::string, std::string>> items;
    load_items(path, items);
    std::vector<std::pair<std::string, std::string>> next;
    bool wrote = false;
    for (const auto& item : items) {
        if (item.first != key) {
            next.push_back(item);
            continue;
        }
        if (value && !wrote) {
            next.emplace_back(key, value);
            wrote = true;
        }
    }
    if (value && !wrote) next.emplace_back(key, value);
    write_items(path, next);
}

}  // namespace env
