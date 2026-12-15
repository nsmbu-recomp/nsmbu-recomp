#include "core/install_paths.h"

#include "core/env.h"
#include "mods/mod_json.h"

namespace config {
extern std::string game_dir;
extern std::string save_dir;
constexpr const char kRpxName[] = "red-pro2.rpx";
}  // namespace config
#include "platform/host.h"

#include <cctype>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

namespace install_paths {
namespace {

namespace fs = std::filesystem;

std::string trim(std::string s) {
    auto is_space = [](unsigned char c) { return std::isspace(c) != 0; };
    while (!s.empty() && is_space((unsigned char)s.front())) s.erase(s.begin());
    while (!s.empty() && is_space((unsigned char)s.back())) s.pop_back();
    return s;
}

std::string path_string(const fs::path& p) { return p.lexically_normal().string(); }

std::string abs_from_data(std::string path, const fs::path& data) {
    if (path.empty()) return {};
    const fs::path p = path;
    if (p.is_absolute()) return path_string(p);
    return path_string((data / p).lexically_normal());
}

bool has_rpx(const fs::path& root) {
    std::error_code ec;
    return fs::is_regular_file(root / "code" / config::kRpxName, ec) && !ec;
}

std::optional<fs::path> install_data_dir() {
    std::error_code ec;
    const fs::path bin = host::exe_dir();
    if (!bin.empty()) {
        const fs::path parent = bin.parent_path();
        if (fs::is_regular_file(parent / "install.json", ec) && !ec) return parent;
    }
    const fs::path cwd = fs::current_path(ec);
    if (!ec && fs::is_regular_file(cwd / "install.json", ec) && !ec) return cwd;
    return std::nullopt;
}

bool read_install_paths(const fs::path& data, std::string& game, std::string& save) {
    std::error_code ec;
    if (!fs::is_regular_file(data / "install.json", ec) || ec) return false;
    std::ifstream in(data / "install.json", std::ios::binary);
    if (!in) return false;
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    mods::json::Value doc;
    try {
        doc = mods::json::parse(text);
    } catch (...) {
        return false;
    }
    const std::string raw_game = doc.get("game_dir").string();
    if (!raw_game.empty()) game = abs_from_data(raw_game, data);
    save = path_string((data / "nsmbu" / "save").lexically_normal());
    return !game.empty();
}

bool reserved_version_name(const std::string& name) {
    if (name.empty() || name == "." || name == "..") return true;
    static const char* kReserved[] = {"active", "content", "meta", "code"};
    for (const char* r : kReserved) {
        if (name == r) return true;
    }
    return false;
}

std::string default_game_dir() {
    const fs::path game = "game";
    if (has_rpx(game)) return path_string(game);

    std::error_code ec;
    const fs::path active = game / "active";
    if (fs::is_regular_file(active, ec) && !ec) {
        std::ifstream in(active);
        std::string id;
        std::getline(in, id);
        id = trim(std::move(id));
        const fs::path chosen = game / id;
        if (!id.empty() && has_rpx(chosen)) return path_string(chosen.lexically_normal());
    }

    std::vector<fs::path> versions;
    if (fs::is_directory(game, ec) && !ec) {
        for (const auto& entry : fs::directory_iterator(game, ec)) {
            if (ec) break;
            if (!entry.is_directory()) continue;
            const std::string name = entry.path().filename().string();
            if (reserved_version_name(name)) continue;
            if (has_rpx(entry.path())) versions.push_back(entry.path());
        }
    }
    if (versions.size() == 1) return path_string(versions.front().lexically_normal());
    return "game";
}

}  // namespace

void bootstrap() {
    if (const char* e = env::path(env::GAME_DIR); e && *e) {
        config::game_dir = e;
    } else {
        std::string game;
        std::string save;
        if (const std::optional<fs::path> data = install_data_dir(); data && read_install_paths(*data, game, save))
            config::game_dir = game;
        else
            config::game_dir = default_game_dir();
    }

    if (const char* e = env::path(env::SAVE_DIR); e && *e) {
        config::save_dir = e;
    } else if (const std::optional<fs::path> data = install_data_dir()) {
        config::save_dir = path_string((*data / "nsmbu" / "save").lexically_normal());
    } else {
        config::save_dir = "nsmbu/save";
    }
}

}  // namespace install_paths