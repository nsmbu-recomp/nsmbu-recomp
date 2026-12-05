#include "core/env.h"
#include "hooks/interp_picture.h"

#include <cassert>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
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

static void put_env(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

static void clear_env(const char* name) {
#ifdef _WIN32
    _putenv_s(name, "");
#else
    unsetenv(name);
#endif
}

using interp::picture::Submitted;
using interp::picture::copied_is;
using interp::picture::snapshot;

int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());

    std::vector<uint8_t> live = {1, 2, 3, 4, 5, 6, 7, 8};
    const std::vector<uint8_t> submitted = live;
    Submitted pic;
    snapshot(pic, live.data(), live.size());
    for (uint8_t& b : live) b = static_cast<uint8_t>(b + 10);
    assert(copied_is(pic, submitted.data(), submitted.size()));
    assert(!copied_is(pic, live.data(), live.size()));

    const std::vector<uint8_t> next = live;
    snapshot(pic, live.data(), live.size());
    live[0] = 0;
    assert(copied_is(pic, next.data(), next.size()));
    assert(!copied_is(pic, live.data(), live.size()));

    snapshot(pic, nullptr, live.size());
    assert(pic.bytes.empty());
    assert(!copied_is(pic, next.data(), next.size()));

    const std::vector<uint8_t> odin_live = {1, 2, 3, 4, 5, 6, 7, 8};

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    snapshot(pic, odin_live.data(), odin_live.size());
    snapshot(pic, nullptr, 8);
    snapshot(pic, odin_live.data(), 0);
    assert(g_logs.empty());

    g_logs.clear();
    (void)copied_is(pic, odin_live.data(), odin_live.size());
    (void)copied_is(pic, nullptr, odin_live.size());
    (void)copied_is(pic, odin_live.data(), odin_live.size() + 1);
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    snapshot(pic, odin_live.data(), odin_live.size());
    (void)copied_is(pic, odin_live.data(), odin_live.size());
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    puts("interp_picture_test: ok");
    return 0;
}