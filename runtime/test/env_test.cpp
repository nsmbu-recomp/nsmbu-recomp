#include "core/env.h"
#include "gfx/vulkan/settings.h"

static_assert(gfxvk::kPresentFifo == 0);
static_assert(gfxvk::kPresentImmediate != gfxvk::kPresentFifo);

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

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
    env::unset(env::ODIN);
    env::unset(env::ODIN_ONLY);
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
#ifdef _WIN32
    const char* home = "C:/home/test";
    const char* git = "C:/home/test/git/foo";
#else
    const char* home = "/home/test";
    const char* git = "/home/test/git/foo";
#endif
    put_env(env::ODIN.name(), "1", 1);
    g_logs.clear();
    check(std::strcmp(env::expand_path("/abs"), "/abs") == 0, "odin shadow absolute");
    check(std::strcmp(env::expand_path("~/git/foo"), git) == 0, "odin shadow tilde");
    check(std::strcmp(env::expand_path("~"), home) == 0, "odin shadow home");
    check(std::strcmp(env::expand_path("~foo"), "~foo") == 0, "odin shadow bare tilde");
    check(env::expand_path(nullptr) == nullptr, "odin shadow empty");
    check(g_logs.empty(), "odin shadow logs");
    env::unset(env::ODIN);
    put_env(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    check(std::strcmp(env::expand_path("~/git/foo"), git) == 0, "odin only tilde");
#if NSMBU_HAS_ODIN
    check(!g_logs.empty(), "odin only log");
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0, "odin only prefix");
    check(env::odin_only_fallback_count() == 0, "odin only no fallback");
#else
    check(g_logs.empty(), "odin absent");
#endif
    env::unset(env::ODIN_ONLY);
    env::unset(env::RECORD_INPUT);

    env::unset(env::VK_PRESENT_MODE);
    check(!env::VK_PRESENT_MODE.present(), "issue 59 present mode is not forced");

    if (failures) return 1;
    std::printf("env_test: all checks passed\n");
    return 0;
}
