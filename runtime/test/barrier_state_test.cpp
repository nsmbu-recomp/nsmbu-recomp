#include "core/env.h"
#include "gfx/vulkan/barrier_state.h"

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

using namespace gfxvk;
int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());
    constexpr auto transfer = VK_PIPELINE_STAGE_TRANSFER_BIT;
    constexpr auto vertex = VK_PIPELINE_STAGE_VERTEX_SHADER_BIT;
    constexpr auto fragment = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    constexpr auto compute = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
    ResourceUse u;
    auto d = derive_dependency(u, transfer, VK_ACCESS_TRANSFER_WRITE_BIT, true);
    assert(d.needed && d.source == VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT && !d.sourceAccess);
    d = derive_dependency(u, fragment, VK_ACCESS_SHADER_READ_BIT, true);
    assert(d.needed && (d.source & transfer) && d.sourceAccess == VK_ACCESS_TRANSFER_WRITE_BIT);
    assert(d.destination == fragment && d.destinationAccess == VK_ACCESS_SHADER_READ_BIT);
    d = derive_dependency(u, fragment, VK_ACCESS_SHADER_READ_BIT);
    assert(!d.needed);
    d = derive_dependency(u, vertex, VK_ACCESS_SHADER_READ_BIT);
    assert(d.needed && (d.source & transfer));
    d = derive_dependency(u, compute, VK_ACCESS_SHADER_WRITE_BIT);
    assert(d.needed && (d.source & fragment) && (d.source & vertex));
    assert(!(d.sourceAccess & VK_ACCESS_SHADER_READ_BIT));
    d = derive_dependency(u, transfer, VK_ACCESS_TRANSFER_WRITE_BIT);
    assert(d.needed && d.source == compute && d.sourceAccess == VK_ACCESS_SHADER_WRITE_BIT);
    u = {};
    assert(!derive_dependency(u, vertex, VK_ACCESS_SHADER_READ_BIT).needed);
    assert(!derive_dependency(u, fragment, VK_ACCESS_SHADER_READ_BIT).needed);
    d = derive_dependency(u, transfer, VK_ACCESS_TRANSFER_WRITE_BIT);
    assert(d.needed && d.source == (vertex | fragment) && !d.sourceAccess);
    u = {};
    derive_dependency(u, fragment, VK_ACCESS_SHADER_READ_BIT);
    d = derive_dependency(u, transfer, VK_ACCESS_TRANSFER_READ_BIT, true);
    assert(d.needed && (d.source & fragment) && !d.sourceAccess);
    d = derive_dependency(u, vertex, VK_ACCESS_SHADER_READ_BIT, true);
    assert(d.needed && (d.source & transfer));

    u = {};
    constexpr auto tests = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    derive_dependency(u, tests, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
    d = derive_dependency(u, fragment, VK_ACCESS_SHADER_READ_BIT, true);
    assert(d.source == tests && d.sourceAccess == VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);

    u = {};
    derive_dependency(u, compute, VK_ACCESS_SHADER_WRITE_BIT);
    derive_dependency(u, fragment, VK_ACCESS_SHADER_READ_BIT);
    derive_dependency(u, transfer, VK_ACCESS_TRANSFER_READ_BIT);
    assert(derive_dependency(u, fragment, VK_ACCESS_TRANSFER_READ_BIT).needed);

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    u = {};
    derive_dependency(u, transfer, VK_ACCESS_TRANSFER_WRITE_BIT, true);
    derive_dependency(u, fragment, VK_ACCESS_SHADER_READ_BIT);
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    u = {};
    derive_dependency(u, vertex, VK_ACCESS_SHADER_READ_BIT);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    std::puts("barrier derivation PASS (single queue; no ownership transfers)");
}
