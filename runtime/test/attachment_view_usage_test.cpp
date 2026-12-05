#include "core/env.h"
#include "gfx/vulkan/attachment_view_usage.h"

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
    assert(attachment_view_usage_wanted(0x8086, nullptr));
    assert(!attachment_view_usage_wanted(0x10DE, nullptr));
    assert(!attachment_view_usage_wanted(0x1002, nullptr));
    assert(!attachment_view_usage_wanted(0x106B, ""));
    assert(attachment_view_usage_wanted(0x10DE, "1"));
    assert(!attachment_view_usage_wanted(0x8086, "0"));
    assert(attachment_view_usage_wanted(0x8086, "auto"));
    assert(!attachment_view_usage_wanted(0x10DE, "auto"));
    const VkImageUsageFlags base =
        VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    assert(attachment_view_usage(base | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, true) ==
           VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
    assert(attachment_view_usage(base | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, false) ==
           VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
    assert(attachment_view_usage(base, true) == 0);
    assert(attachment_view_usage(base, false) == 0);
    assert(attachment_view_usage(base | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, true) == 0);
    assert(attachment_view_usage(base | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, false) == 0);

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    assert(attachment_view_usage_wanted(0x8086, nullptr));
    assert(!attachment_view_usage_wanted(0x10DE, nullptr));
    assert(!attachment_view_usage_wanted(0x1002, nullptr));
    assert(!attachment_view_usage_wanted(0x106B, ""));
    assert(attachment_view_usage_wanted(0x10DE, "1"));
    assert(!attachment_view_usage_wanted(0x8086, "0"));
    assert(attachment_view_usage_wanted(0x8086, "auto"));
    assert(!attachment_view_usage_wanted(0x10DE, "auto"));
    g_logs.clear();
    assert(attachment_view_usage(base | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, true) ==
           VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
    assert(attachment_view_usage(base | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, false) ==
           VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
    assert(attachment_view_usage(base, true) == 0);
    assert(attachment_view_usage(base, false) == 0);
    assert(attachment_view_usage(base | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, true) == 0);
    assert(attachment_view_usage(base | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, false) == 0);
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    const VkImageUsageFlags base_only =
        VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    (void)attachment_view_usage(base_only | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, false);
    (void)attachment_view_usage_wanted(0x8086, nullptr);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    puts("attachment_view_usage_test: ok");
    return 0;
}