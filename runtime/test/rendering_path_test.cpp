#include "core/env.h"
#include "gfx/vulkan/rendering_path.h"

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
    put_env(env::ODIN.name(), "1");

    using namespace gfxvk;
    RenderingCapabilities caps;
    caps.api = VK_API_VERSION_1_3;
    caps.core = true;
    const uint32_t hd520 = intel_windows_driver(101, 2115);
    const uint32_t newer = intel_windows_driver(101, 5762);
    const auto oldIntel = choose_rendering_path(caps, 0x8086, hd520, true, nullptr);
    assert(oldIntel.path == RenderingPath::RenderPass);
    assert(choose_rendering_path(caps, 0x8086, intel_windows_driver(101, 4999), true, nullptr).path ==
           RenderingPath::RenderPass);
    assert(choose_rendering_path(caps, 0x8086, intel_windows_driver(101, 5000), true, nullptr).path ==
           RenderingPath::Core);
    assert(choose_rendering_path(caps, 0x8086, newer, true, nullptr).path == RenderingPath::Core);
    assert(choose_rendering_path(caps, 0x8086, hd520, false, nullptr).path == RenderingPath::Core);
    assert(choose_rendering_path(caps, 0x10DE, hd520, true, nullptr).path == RenderingPath::Core);
    assert(choose_rendering_path(caps, 0x10DE, hd520, true, "1").path == RenderingPath::RenderPass);
    assert(choose_rendering_path(caps, 0x8086, hd520, true, "0").path == RenderingPath::Core);
    caps.api = VK_API_VERSION_1_1;
    caps.core = false;
    caps.khr = false;
    assert(choose_rendering_path(caps, 0, 0, false, nullptr).path == RenderingPath::RenderPass);
    caps.api = VK_API_VERSION_1_2;
    assert(choose_rendering_path(caps, 0, 0, false, nullptr).path == RenderingPath::RenderPass);
    assert(choose_rendering_path(caps, 0, 0, false, "0").path == RenderingPath::None);
    caps.khr = true;
    assert(choose_rendering_path(caps, 0, 0, false, nullptr).path == RenderingPath::KHR);
    caps.api = VK_API_VERSION_1_0;
    caps.khr = false;
    assert(choose_rendering_path(caps, 0x8086, hd520, true, nullptr).path == RenderingPath::None);
    assert(g_logs.empty());

    caps.api = VK_API_VERSION_1_3;
    caps.core = true;
    caps.khr = false;

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    (void)choose_rendering_path(caps, 0x8086, hd520, true, nullptr);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    std::puts("rendering_path_test: ok");
    return 0;
}