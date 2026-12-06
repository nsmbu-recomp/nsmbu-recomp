#include "core/game_folder.h"

#include "core/env.h"
#include "core/odin_log.h"
#include "core/user_error.h"

#include <cstring>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace game_folder {
namespace {

namespace fs = std::filesystem;

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)tolower(c); });
    return s;
}

fs::path child_ci(const fs::path& at, const std::string& want) {
    std::error_code ec;
    const std::string target = lower(want);
    for (auto& e : fs::directory_iterator(at, ec)) {
        if (ec) break;
        if (lower(e.path().filename().string()) == target) return e.path();
    }
    return {};
}

fs::path resolve_ci(const fs::path& root, const std::vector<std::string>& parts) {
    fs::path at = root;
    for (const std::string& part : parts) {
        fs::path next = child_ci(at, part);
        if (next.empty()) return {};
        at = std::move(next);
    }
    return at;
}

bool file_ci(const fs::path& root, const std::vector<std::string>& parts) {
    const fs::path p = resolve_ci(root, parts);
    std::error_code ec;
    return !p.empty() && fs::is_regular_file(p, ec) && !ec;
}

std::string meta_title_id(const fs::path& root) {
    const fs::path meta = resolve_ci(root, {"meta", "meta.xml"});
    if (meta.empty()) return {};
    std::ifstream in(meta, std::ios::binary);
    if (!in) return {};
    std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const std::string key = "<title_id";
    const size_t tag = lower(data).find(key);
    if (tag == std::string::npos) return {};
    const size_t gt = data.find('>', tag);
    const size_t lt = gt == std::string::npos ? std::string::npos : data.find('<', gt + 1);
    if (gt == std::string::npos || lt == std::string::npos || lt <= gt + 1) return {};
    std::string id;
    for (size_t i = gt + 1; i < lt; i++) {
        const unsigned char c = (unsigned char)data[i];
        if (std::isxdigit(c)) id.push_back((char)tolower(c));
    }
    return id.size() == 16 ? id : std::string{};
}

std::string format_title_id(const std::string& id) {
    if (id.size() != 16) return id;
    return id.substr(0, 8) + "-" + id.substr(8);
}

const char kFix[] =
    "Use the full game with the 1.3.0 update merged into one folder.\n"
    "Do not point at an Update / 0005000e… folder alone.\n"
    "Run setup again with both the game and the update.";

const char kMissing[] = "Run setup again and choose your copy of the game.";

std::string with_path(const std::string& head, const std::string& root, const char* fix) {
    return head + "\n\nPath:\n" + root + "\n\n" + fix;
}

std::string shown_path(const fs::path& base) {
    std::error_code ec;
    const fs::path abs = fs::absolute(base, ec);
    if (ec || abs.empty()) return base.string();
    return abs.string();
}

}

std::string unusable_reason_cxx(const std::string& root) {
    const fs::path base(root);
    std::error_code ec;
    if (!fs::is_directory(base, ec) || ec) return with_path("Game folder not found.", shown_path(base), kMissing);
    if (!file_ci(base, {"code", "red-pro2.rpx"})) return with_path("Game folder is missing code/red-pro2.rpx.", root, kFix);
    if (resolve_ci(base, {"content"}).empty()) return with_path("Game folder is missing content/.", root, kFix);
    if (!file_ci(base, {"meta", "meta.xml"})) return with_path("Game folder is missing meta/meta.xml.", root, kFix);

    const std::string tid = meta_title_id(base);
    if (tid.size() == 16 && tid.compare(0, 8, "0005000e") == 0) {
        return with_path("This folder is only the 1.3.0 update (title " + format_title_id(tid) + "), not the full game.",
                         root, kFix);
    }
    if (!file_ci(base, {"content", "Common", "course_res_pack", "1-1.szs"})) {
        return with_path("This game folder is incomplete (missing content/Common/course_res_pack/1-1.szs).\n"
                         "That usually means only the update was installed.",
                         root, kFix);
    }
    return {};
}

#if NSMBU_HAS_ODIN
extern "C" void game_folder_reason(const char* root, char* out, int cap, int* out_n, int* overflow);
#endif

bool odin_take_unusable(const char* root, char* out, int cap, int* out_n) {
#if NSMBU_HAS_ODIN
    odin_only_log("unusable_reason");
    if (!root || !out || !out_n || cap < 2)
        return false;
    int overflow = 0;
    game_folder_reason(root, out, cap, out_n, &overflow);
    return overflow == 0 && *out_n >= 0 && *out_n < cap;
#else
    (void)root;
    (void)out;
    (void)cap;
    (void)out_n;
    return false;
#endif
}

void odin_compare_unusable(const char* root, const std::string& cxx) {
#if NSMBU_HAS_ODIN
    char out[4096];
    int n = 0;
    int overflow = 0;
    game_folder_reason(root, out, (int)sizeof out, &n, &overflow);
    if (overflow || n < 0 || n >= (int)sizeof out)
        return;
    if (cxx.size() != (size_t)n || std::memcmp(cxx.data(), out, (size_t)n) != 0)
        log_msg("[odin] DIFFER unusable_reason cpp=%zu odin=%d", cxx.size(), n);
#else
    (void)root;
    (void)cxx;
#endif
}

std::string unusable_reason(const std::string& root) {
    if (env::ODIN_ONLY.enabled() && root.size() <= 4000) {
        char out[4096];
        int n = 0;
        if (odin_take_unusable(root.c_str(), out, (int)sizeof out, &n))
            return std::string(out, (size_t)n);
    }
    const std::string cxx = unusable_reason_cxx(root);
    env::odin_only_note_fallback();
    if (root.size() <= 4000 && env::ODIN.enabled())
        odin_compare_unusable(root.c_str(), cxx);
    return cxx;
}

[[noreturn]] void fail(const std::string& reason) { user_error::fail(reason); }

}
