#include "hostui.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#ifdef __APPLE__
#include <TargetConditionals.h>
#endif

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <spawn.h>
#include <unistd.h>
extern char** environ;
#endif

namespace fs = std::filesystem;

namespace hostui {
namespace {

bool exists_file(const fs::path& path) {
    std::error_code ec;
    return fs::is_regular_file(path, ec) && !ec;
}

std::string find_on_path(const char* name) {
#ifdef _WIN32
    char found[MAX_PATH]{};
    DWORD n = SearchPathA(nullptr, name, ".exe", MAX_PATH, found, nullptr);
    if (n > 0 && n < MAX_PATH) return found;
    n = SearchPathA(nullptr, name, nullptr, MAX_PATH, found, nullptr);
    if (n > 0 && n < MAX_PATH) return found;
    return {};
#else
    const char* path = std::getenv("PATH");
    if (!path || !*path) return {};
    std::string walk = path;
    size_t start = 0;
    while (start <= walk.size()) {
        size_t end = walk.find(':', start);
        if (end == std::string::npos) end = walk.size();
        auto dir = walk.substr(start, end - start);
        if (!dir.empty()) {
            auto candidate = fs::path(dir) / name;
            if (exists_file(candidate)) return candidate.string();
#ifdef __APPLE__
            auto app = fs::path(dir) / (std::string(name) + ".app");
            if (fs::is_directory(app)) return app.string();
#endif
        }
        if (end == walk.size()) break;
        start = end + 1;
    }
    return {};
#endif
}

std::string desktop_exec(const fs::path& desktop) {
    std::ifstream in(desktop);
    if (!in) return {};
    std::string line;
    while (std::getline(in, line)) {
        if (line.rfind("Exec=", 0) != 0) continue;
        auto exec = line.substr(5);
        std::string out;
        bool quoted = false;
        for (size_t i = 0; i < exec.size(); ++i) {
            char c = exec[i];
            if (c == '"') {
                quoted = !quoted;
                continue;
            }
            if (!quoted && c == ' ') break;
            if (c == '%' && i + 1 < exec.size()) {
                ++i;
                continue;
            }
            out += c;
        }
        return out;
    }
    return {};
}

std::string find_desktop_or_appimage() {
    std::vector<fs::path> roots;
    if (const char* home = std::getenv("HOME")) {
        roots.push_back(fs::path(home) / ".local/share/applications");
        roots.push_back(fs::path(home) / ".local/bin");
        roots.push_back(fs::path(home) / "Applications");
        roots.push_back(fs::path(home) / "bin");
    }
    roots.push_back("/usr/share/applications");
    roots.push_back("/usr/local/share/applications");
    const char* names[] = {"pyamoto.desktop", "Pyamoto.desktop", "miyamoto.desktop"};
    for (const auto& root : roots) {
        std::error_code ec;
        if (!fs::is_directory(root, ec)) continue;
        for (const auto* name : names) {
            auto desktop = root / name;
            if (!exists_file(desktop)) continue;
            auto exec = desktop_exec(desktop);
            if (!exec.empty() && (exists_file(exec) || fs::is_directory(exec))) return exec;
        }
        for (const auto& entry : fs::directory_iterator(root, ec)) {
            if (ec || !entry.is_regular_file()) continue;
            auto file = entry.path().filename().string();
            auto lower = file;
            for (char& c : lower)
                if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
            if (lower.find("pyamoto") == std::string::npos && lower.find("miyamoto") == std::string::npos) continue;
            if (lower.ends_with(".desktop")) {
                auto exec = desktop_exec(entry.path());
                if (!exec.empty() && (exists_file(exec) || fs::is_directory(exec))) return exec;
            }
            if (lower.ends_with(".appimage") || lower == "pyamoto" || lower == "miyamoto")
                return entry.path().string();
        }
    }
    return {};
}

std::string resolve_editor() {
    std::string saved;
    if (get("pyamotoPath", saved) && !saved.empty() && (exists_file(saved) || fs::is_directory(saved)))
        return saved;
    if (auto path = find_on_path("pyamoto"); !path.empty()) return path;
    if (auto path = find_on_path("Pyamoto"); !path.empty()) return path;
#ifdef __APPLE__
    if (exists_file("/Applications/Pyamoto.app") || fs::is_directory("/Applications/Pyamoto.app"))
        return "/Applications/Pyamoto.app";
    if (const char* home = std::getenv("HOME")) {
        auto app = fs::path(home) / "Applications/Pyamoto.app";
        if (fs::is_directory(app)) return app.string();
    }
#endif
    return find_desktop_or_appimage();
}

bool spawn_editor(const std::string& editor, const std::string& level, std::string& error) {
#ifdef _WIN32
    std::string command = "\"" + editor + "\" -level \"" + level + "\"";
    STARTUPINFOA si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    std::vector<char> mutable_command(command.begin(), command.end());
    mutable_command.push_back(0);
    if (!CreateProcessA(nullptr, mutable_command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        error = "Cannot start Pyamoto";
        return false;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
#else
    std::string binary = editor;
#ifdef __APPLE__
    if (fs::is_directory(editor) && editor.size() >= 4 && editor.substr(editor.size() - 4) == ".app") {
        auto mac = fs::path(editor) / "Contents/MacOS";
        std::error_code ec;
        if (fs::is_directory(mac, ec)) {
            for (const auto& entry : fs::directory_iterator(mac, ec)) {
                if (entry.is_regular_file()) {
                    binary = entry.path().string();
                    break;
                }
            }
        }
    }
#endif
    std::vector<char*> argv;
    argv.push_back(binary.data());
    std::string flag = "-level";
    std::string path = level;
    argv.push_back(flag.data());
    argv.push_back(path.data());
    argv.push_back(nullptr);
    pid_t pid = 0;
    int rc = posix_spawn(&pid, binary.c_str(), nullptr, nullptr, argv.data(), environ);
    if (rc != 0) {
        error = "Cannot start Pyamoto";
        return false;
    }
    return true;
#endif
}

}  // namespace

bool launch_editor(const std::string& level_path, std::string& error) {
    error.clear();
#if defined(__ANDROID__) || (defined(__APPLE__) && TARGET_OS_IPHONE)
    (void)level_path;
    error = "Pyamoto launch is desktop only";
    return false;
#else
    if (level_path.empty()) {
        error = "Level file is missing";
        return false;
    }
    std::error_code ec;
    auto absolute = fs::absolute(level_path, ec);
    auto level = ec ? level_path : absolute.string();
    if (!exists_file(level)) {
        error = "Level file is missing";
        return false;
    }
    auto editor = resolve_editor();
    if (editor.empty()) {
        error = "Pyamoto was not found";
        return false;
    }
    std::fprintf(stderr, "[editor] launch %s\n", level.c_str());
    return spawn_editor(editor, level, error);
#endif
}

}  // namespace hostui
