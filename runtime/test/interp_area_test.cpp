#include "core/env.h"
#include "hooks/interp_area.h"

#include <cassert>
#include <cstdarg>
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

int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());

    using interp::area_camera_layers_ready;
    assert(!area_camera_layers_ready(0, 0, 0));
    assert(!area_camera_layers_ready(0x17, 0x10000000, 0x10000000));
    assert(!area_camera_layers_ready(0x18, 0, 0x10000000));
    assert(!area_camera_layers_ready(0x18, 0x10000000, 0));
    assert(area_camera_layers_ready(0x1F, 0x10000000, 0x20000000));

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    (void)area_camera_layers_ready(0, 0, 0);
    (void)area_camera_layers_ready(0x17, 0x10000000, 0x10000000);
    (void)area_camera_layers_ready(0x18, 0, 0x10000000);
    (void)area_camera_layers_ready(0x18, 0x10000000, 0);
    (void)area_camera_layers_ready(0x1F, 0x10000000, 0x20000000);
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    (void)area_camera_layers_ready(0x1F, 0x10000000, 0x20000000);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    puts("interp_area_test: ok");
    return 0;
}