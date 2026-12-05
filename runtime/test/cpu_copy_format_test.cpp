#include "core/env.h"
#include "formats.h"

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

    using namespace gfxvk;
    auto f823 = cpu_copy_format(0x823);
    assert(f823.pixel == VK_FORMAT_R32G32B32A32_SFLOAT);
    assert(f823.bytesPerBlock == 16);
    assert(f823.compressed == false);
    auto f806 = cpu_copy_format(0x806);
    assert(f806.pixel == VK_FORMAT_R16_SFLOAT);
    assert(f806.bytesPerBlock == 2);
    auto f810 = cpu_copy_format(0x810);
    assert(f810.pixel == VK_FORMAT_R16G16_SFLOAT);
    assert(f810.bytesPerBlock == 4);
    auto f81E = cpu_copy_format(0x81E);
    assert(f81E.pixel == VK_FORMAT_R32G32_SFLOAT);
    assert(f81E.bytesPerBlock == 8);
    auto f820 = cpu_copy_format(0x820);
    assert(f820.pixel == VK_FORMAT_R16G16B16A16_SFLOAT);
    assert(f820.bytesPerBlock == 8);
    auto f1A = cpu_copy_format(0x1A);
    assert(f1A.pixel == VK_FORMAT_R8G8B8A8_UNORM);
    assert(f1A.bytesPerBlock == 4);
    assert(format_info(0x823, true).pixel == VK_FORMAT_UNDEFINED);

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    (void)cpu_copy_format(0x823);
    (void)cpu_copy_format(0x806);
    (void)cpu_copy_format(0x810);
    (void)cpu_copy_format(0x81E);
    (void)cpu_copy_format(0x820);
    (void)cpu_copy_format(0x1A);
    (void)format_info(0x823, true);
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    (void)format_info(0x1A, false);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    std::puts("cpu_copy_format_test: ok");
    return 0;
}