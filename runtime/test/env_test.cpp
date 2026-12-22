#include "core/env.h"
#include "gfx/host_graphics.h"

static_assert(host_graphics::kPresentFifo == 0);
static_assert(host_graphics::kPresentImmediate != host_graphics::kPresentFifo);

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

static int failures = 0;

static void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

static void put_env(const char* name, const char* value, int overwrite) {
#ifdef _WIN32
    if (!overwrite && std::getenv(name)) return;
    _putenv_s(name, value);
#else
    setenv(name, value, overwrite);
#endif
}

int main() {
    check(std::strcmp(env::NO_HOST_INPUT.name(), "NSMBU_NO_HOST_INPUT") == 0, "no_host_input name");
    check(std::strcmp(env::VK_STATS.name(), "NSMBU_VK_STATS") == 0, "vk_stats name");

    env::unset(env::NO_HOST_INPUT);
    put_env(env::NO_HOST_INPUT.name(), "first", 0);
    check(env::NO_HOST_INPUT() && std::strcmp(env::NO_HOST_INPUT(), "first") == 0, "set initial");
    put_env(env::NO_HOST_INPUT.name(), "second", 0);
    check(std::strcmp(env::NO_HOST_INPUT(), "first") == 0, "set no overwrite");
    put_env(env::NO_HOST_INPUT.name(), "second", 1);
    check(std::strcmp(env::NO_HOST_INPUT(), "second") == 0, "set overwrite");
    env::unset(env::NO_HOST_INPUT);
    check(env::NO_HOST_INPUT() == nullptr, "unset");

    check(std::strcmp(env::expand_path("/abs"), "/abs") == 0, "expand absolute");
#ifdef _WIN32
    put_env("USERPROFILE", "C:/home/test", 1);
    check(std::strcmp(env::expand_path("~/git/foo"), "C:/home/test/git/foo") == 0, "expand tilde");
    put_env(env::RECORD_INPUT.name(), "~/rec.txt", 1);
    check(std::strcmp(env::path(env::RECORD_INPUT), "C:/home/test/rec.txt") == 0, "path from env");
#else
    put_env("HOME", "/home/test", 1);
    check(std::strcmp(env::expand_path("~/git/foo"), "/home/test/git/foo") == 0, "expand tilde");
    put_env(env::RECORD_INPUT.name(), "~/rec.txt", 1);
    check(std::strcmp(env::path(env::RECORD_INPUT), "/home/test/rec.txt") == 0, "path from env");
#endif
    env::unset(env::RECORD_INPUT);

    env::unset(env::VK_PRESENT_MODE);
    check(!env::VK_PRESENT_MODE.present(), "issue 59 present mode is not forced");

    const env::Row* rows = env::catalog();
    check(rows != nullptr, "catalog");
    static const char* kPlaced[] = {
        "NSMBU_LANGUAGE",
        "NSMBU_RENDERER_RUNTIME",
        "NSMBU_RUN_IN_BACKGROUND",
        "NSMBU_HEAT_GUARD",
        "NSMBU_AVOID_FASTEST_CORES",
        "NSMBU_FULLSCREEN",
        "NSMBU_DRC_MODE",
        "NSMBU_DRC_PIP",
        "NSMBU_ASPECT",
        "NSMBU_ASPECT_STRETCH",
        "NSMBU_RES_SCALE",
        "NSMBU_SCALE_FILTER",
        "NSMBU_ANISO",
        "NSMBU_FXAA",
        "NSMBU_SHARPEN",
        "NSMBU_VIBRANCE",
        "NSMBU_UNCAPPED",
        "NSMBU_COLLISION_VIEWER",
        "NSMBU_PRO_CONTROLLER",
        "NSMBU_GYRO",
        "NSMBU_RUMBLE",
        "NSMBU_PHONE_RUMBLE",
        "NSMBU_NO_AUDIO",
        "NSMBU_AUDIO_OUTPUT",
        "NSMBU_AUDIO_VOLUME",
        "NSMBU_INTERP",
        "NSMBU_INTERP_FPS",
        "NSMBU_FULL_SAVE_STATES",
        "NSMBU_CRASH_RECOVERY",
        "NSMBU_SCREENSHOT_GAMEPAD",
        "NSMBU_VK_GPU",
        "NSMBU_VK_PRESENT_MODE",
    };
    constexpr int kPlacedCount = int(sizeof kPlaced / sizeof kPlaced[0]);
    static const char* kDebugCatalog[] = {
        "NSMBU_NO_GAMEPAD",
        "NSMBU_SHOW_CONTROLS",
        "NSMBU_ANDROID_KEYBOARD",
        "NSMBU_STATE_DEBUG",
        "NSMBU_STATE_RESIDENT_OFF",
        "NSMBU_DUMP_PRESENT",
        "NSMBU_VK_VALIDATION",
    };
    constexpr int kDebugCatalogCount = int(sizeof kDebugCatalog / sizeof kDebugCatalog[0]);
    int cpu_rows = 0;
    int placed_rows = 0;
    int debug_rows = 0;
    bool saw_batch_chunk = false;
    auto index_of = [&](const char* name) {
        for (int i = 0; i < env::catalog_count; i++) {
            if (std::strcmp(rows[i].var->name(), name) == 0) return i;
        }
        return -1;
    };
    for (int i = 0; i < env::catalog_count; i++) {
        const env::Row& row = rows[i];
        if (row.kind == env::Kind::Flag && (!row.label || !row.label[0])) {
            std::fprintf(stderr, "FAIL: flag has an empty label: %s\n", row.var->name());
            failures++;
        }
        if (row.tags & env::Tag_cpu) cpu_rows++;
        if (row.tags & env::Tag_placed) placed_rows++;
        if (row.tags & env::Tag_debug) {
            debug_rows++;
            if (row.group == env::Group::Tests) {
                std::fprintf(stderr, "FAIL: Tests row has a debug tag: %s\n", row.var->name());
                failures++;
            }
        }
        if (std::strcmp(row.var->name(), "NSMBU_TEST_BATCH_CHUNK") == 0) {
            saw_batch_chunk = true;
            check(row.kind == env::Kind::Value, "batch chunk is a value");
            check(row.group == env::Group::Tests, "batch chunk group");
        }
        if (row.tags & env::Tag_placed) {
            bool listed = false;
            for (int p = 0; p < kPlacedCount; p++)
                if (std::strcmp(row.var->name(), kPlaced[p]) == 0) listed = true;
            if (!listed) {
                std::fprintf(stderr, "FAIL: placed row is not a Settings control: %s\n", row.var->name());
                failures++;
            }
        }
    }
    for (int p = 0; p < kPlacedCount; p++) {
        const int index = index_of(kPlaced[p]);
        if (index < 0 || (rows[index].tags & env::Tag_placed) == 0) {
            std::fprintf(stderr, "FAIL: Settings control still listed on Debug: %s\n", kPlaced[p]);
            failures++;
        }
    }
    check(saw_batch_chunk, "TEST_BATCH_CHUNK row");
    check(cpu_rows == env::vulkan_cpu_path_count, "cpu row count");
    check(env::vulkan_cpu_path_count == 15, "15 cpu paths");
    check(placed_rows == kPlacedCount, "placed row count");
    check(debug_rows == kDebugCatalogCount, "debug catalog row count");
    for (int d = 0; d < kDebugCatalogCount; d++) {
        const int index = index_of(kDebugCatalog[d]);
        check(index >= 0 && (rows[index].tags & env::Tag_debug) != 0, "debug catalog member");
    }
    for (int i = 0; i < env::vulkan_cpu_path_count; i++) {
        const int index = index_of(env::vulkan_cpu_paths[i].name());
        check(index >= 0 && (rows[index].tags & env::Tag_cpu) != 0, "cpu path tag");
    }

#ifndef NSMBU_SOURCE_DIR
    check(false, "NSMBU_SOURCE_DIR is not set");
#else
    const std::filesystem::path root = std::filesystem::path(NSMBU_SOURCE_DIR) / "runtime/src";
    check(std::filesystem::is_directory(root), "runtime/src exists");
    if (std::filesystem::is_directory(root)) {
        for (const auto& ent : std::filesystem::recursive_directory_iterator(root)) {
            if (!ent.is_regular_file() || ent.path().filename() == "env.cpp") continue;
            const std::string ext = ent.path().extension().string();
            if (ext != ".h" && ext != ".hpp" && ext != ".cpp" && ext != ".mm" && ext != ".c") continue;
            std::ifstream in(ent.path());
            std::string line;
            int number = 0;
            while (std::getline(in, line)) {
                number++;
                const auto slash = line.find("//");
                if (slash != std::string::npos) line.resize(slash);
                for (size_t hit = line.find("getenv"); hit != std::string::npos; hit = line.find("getenv", hit + 6)) {
                    const char* s = line.c_str() + hit;
                    if (std::strncmp(s, "getenv", 6) != 0) continue;
                    const char* p = s + 6;
                    while (*p == ' ' || *p == '\t') p++;
                    if (*p != '(') continue;
                    p++;
                    while (*p == ' ' || *p == '\t') p++;
                    if (std::strncmp(p, "\"NSMBU_", 7) != 0) continue;
                    std::fprintf(stderr, "FAIL: getenv of an NSMBU_ name: %s:%d\n", ent.path().c_str(), number);
                    failures++;
                }
            }
        }
    }
#endif

    env::unset(env::SHADOW_SCALE);
    env::unset(env::FXAA);
    env::unset(env::VK_STATS);
    env::unset(env::VK_FETCH_MEMO);
    env::unset(env::NO_HOST_INPUT);
    const std::string saved = (std::filesystem::temp_directory_path() / "nsmbu-env-test-settings.ini").string();
    put_env(env::SETTINGS.name(), saved.c_str(), 1);
    put_env(env::VK_STATS.name(), "shell", 1);
    {
        std::ofstream out(saved, std::ios::trunc);
        out << "# comment\nkeep=yes\ndbg.NSMBU_SHADOW_SCALE=1\ndbg.NSMBU_FXAA=1\ndbg.NSMBU_VK_FETCH_MEMO=0\ndbg.NSMBU_VK_STATS=9\n";
        check(static_cast<bool>(out), "write settings");
    }
    env::apply_saved();
    const int shadow = index_of("NSMBU_SHADOW_SCALE");
    const int fxaa = index_of("NSMBU_FXAA");
    const int stats = index_of("NSMBU_VK_STATS");
    const int fetch = index_of("NSMBU_VK_FETCH_MEMO");
    check(shadow >= 0 && env::SHADOW_SCALE() && std::strcmp(env::SHADOW_SCALE(), "1") == 0, "saved shadow scale");
    check(shadow >= 0 && !env::launch_locked(shadow), "shadow scale not locked");
    check(fxaa >= 0 && !env::FXAA.present(), "saved FXAA stays with Graphics");
    check(fetch >= 0 && env::VK_FETCH_MEMO() && std::strcmp(env::VK_FETCH_MEMO(), "0") == 0, "cpu saved 0");
    check(stats >= 0 && std::strcmp(env::VK_STATS(), "shell") == 0, "shell wins");
    check(stats >= 0 && env::launch_locked(stats), "vk stats locked");
    {
        std::ofstream out(saved, std::ios::trunc);
        out << "keep=yes\ndbg.NSMBU_SHADOW_SCALE=9\ndbg.NSMBU_FXAA=1\ndbg.NSMBU_VK_FETCH_MEMO=0\ndbg.NSMBU_VK_STATS=9\n";
    }
    env::apply_saved();
    check(env::SHADOW_SCALE() && std::strcmp(env::SHADOW_SCALE(), "1") == 0, "saved value does not overwrite");
    check(shadow >= 0 && env::launch_locked(shadow), "shadow scale locks on the next apply");
    check(!env::FXAA.present(), "FXAA stays unset after a second apply");
    env::store_saved("dbg.NSMBU_SHADOW_SCALE", "2");
    {
        std::ifstream in(saved);
        std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        check(text.find("keep=yes") != std::string::npos, "store keeps other keys");
        check(text.find("dbg.NSMBU_SHADOW_SCALE=2") != std::string::npos, "store writes the key");
    }
    env::store_saved("dbg.NSMBU_SHADOW_SCALE", nullptr);
    {
        std::ifstream in(saved);
        std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        check(text.find("keep=yes") != std::string::npos, "clear keeps other keys");
        check(text.find("dbg.NSMBU_SHADOW_SCALE=") == std::string::npos, "clear removes the key");
    }
    std::filesystem::remove(saved);
    env::unset(env::SHADOW_SCALE);
    env::unset(env::FXAA);
    env::unset(env::VK_STATS);
    env::unset(env::VK_FETCH_MEMO);
    env::unset(env::SETTINGS);

    if (failures) return 1;
    std::printf("env_test: all checks passed\n");
    return 0;
}
