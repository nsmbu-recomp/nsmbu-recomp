#include "core/install_paths.h"

#include <string>

namespace config {
extern std::string game_dir;
extern std::string save_dir;
constexpr const char kRpxName[] = "red-pro2.rpx";
}  // namespace config

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#ifndef _WIN32
#include <stdlib.h>
#endif

namespace fs = std::filesystem;
namespace config {
std::string game_dir = "game";
std::string save_dir = "nsmbu/save";
}  // namespace config

static int g_failed = 0;

static void check(bool ok, const char* msg) {
    if (!ok) {
        std::fprintf(stderr, "install_paths_test: %s\n", msg);
        g_failed++;
    }
}

int main() {
    const fs::path root = fs::temp_directory_path() / "nsmbu-install-paths-test";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root / "game" / "usa-1.3.0" / "code", ec);
    {
        std::ofstream out(root / "game" / "usa-1.3.0" / "code" / config::kRpxName);
        out << "stub";
    }
    {
        std::ofstream out(root / "game" / "active");
        out << "usa-1.3.0\n";
    }
    const auto prev = fs::current_path(ec);
    fs::current_path(root, ec);

#ifdef _WIN32
    _putenv_s("NSMBU_GAME_DIR", "");
    _putenv_s("NSMBU_SAVE_DIR", "");
#else
    unsetenv("NSMBU_GAME_DIR");
    unsetenv("NSMBU_SAVE_DIR");
#endif

    config::game_dir = "game";
    config::save_dir = "nsmbu/save";
    install_paths::bootstrap();
    check(config::game_dir.find("usa-1.3.0") != std::string::npos, "active dump under game/ is chosen");

    fs::current_path(prev, ec);
    fs::remove_all(root, ec);
    if (g_failed) {
        std::fprintf(stderr, "install_paths_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("install_paths_test: all checks passed\n");
    return 0;
}