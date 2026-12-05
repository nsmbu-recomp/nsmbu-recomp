#include "core/env.h"
#include "gfx/vulkan/device_choice.h"

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

static int failures = 0;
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

static void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

static gfxvk::GpuCandidate gpu(const char* name, const char* id, int kind, int rank = 0, const char* unavailable = "") {
    gfxvk::GpuCandidate g;
    g.name = name;
    g.identity = id;
    g.kind = kind;
    g.rank = rank;
    g.unavailable = unavailable;
    return g;
}

int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());
    using namespace gfxvk;
    const std::vector<GpuCandidate> both = {
        gpu("Intel UHD", "8086:9a49", kGpuIntegrated),
        gpu("NVIDIA GTX 1660 Ti", "10de:2184", kGpuDiscrete),
    };
    auto dedicated = choose_gpu(both, "", "");
    check(dedicated.index == 1 && dedicated.reason == "dedicated", "issue 34 prefers the dedicated GPU");
    auto integrated = choose_gpu(both, "integrated", "");
    check(integrated.index == 0 && integrated.reason == "integrated", "saved integrated");
    auto named = choose_gpu(both, "10de:2184", "");
    check(named.index == 1 && named.reason == "setting", "saved identity");
    auto env_pick = choose_gpu(both, "10de:2184", "integrated");
    check(env_pick.index == 0 && env_pick.reason == "env", "env overrides the saved card");
    auto fragment = choose_gpu(both, "", "gtx");
    check(fragment.index == 1 && fragment.reason == "env", "env matches the name");

    const std::vector<GpuCandidate> only = {gpu("Intel UHD", "8086:9a49", kGpuIntegrated)};
    auto fallback = choose_gpu(only, "", "");
    check(fallback.index == 0 && fallback.reason == "dedicated unavailable", "dedicated falls back to the only GPU");

    const std::vector<GpuCandidate> missing = both;
    auto gone = choose_gpu(missing, "1002:73bf", "");
    check(gone.index == 1 && !gone.fallback.empty(), "missing card falls back to dedicated");

    const std::vector<GpuCandidate> ranks = {
        gpu("Intel UHD", "8086:9a49", kGpuIntegrated, 0),
        gpu("Old discrete", "10de:1c82", kGpuDiscrete, 1),
    };
    auto older = choose_gpu(ranks, "dedicated", "");
    check(older.index == 1, "a dedicated GPU wins over a newer integrated GPU");

    check(!gpu_restart_pending("", "10de:2184", kGpuDiscrete, true, true), "dedicated in use needs no restart");
    check(gpu_restart_pending("integrated", "10de:2184", kGpuDiscrete, true, true), "integrated choice waits for restart");
    check(gpu_restart_pending("8086:9a49", "10de:2184", kGpuDiscrete, true, true), "another card waits for restart");
    check(!gpu_restart_pending("dedicated", "8086:9a49", kGpuIntegrated, false, true), "no dedicated GPU stays on integrated");

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    dedicated = choose_gpu(both, "", "");
    check(dedicated.index == 1 && dedicated.reason == "dedicated", "odin shadow dedicated");
    integrated = choose_gpu(both, "integrated", "");
    check(integrated.index == 0 && integrated.reason == "integrated", "odin shadow saved integrated");
    named = choose_gpu(both, "10de:2184", "");
    check(named.index == 1 && named.reason == "setting", "odin shadow saved identity");
    env_pick = choose_gpu(both, "10de:2184", "integrated");
    check(env_pick.index == 0 && env_pick.reason == "env", "odin shadow env overrides saved");
    fragment = choose_gpu(both, "", "gtx");
    check(fragment.index == 1 && fragment.reason == "env", "odin shadow env matches name");
    fallback = choose_gpu(only, "", "");
    check(fallback.index == 0 && fallback.reason == "dedicated unavailable", "odin shadow dedicated fallback");
    gone = choose_gpu(missing, "1002:73bf", "");
    check(gone.index == 1 && !gone.fallback.empty(), "odin shadow missing card");
    older = choose_gpu(ranks, "dedicated", "");
    check(older.index == 1, "odin shadow dedicated rank");
    check(!gpu_restart_pending("", "10de:2184", kGpuDiscrete, true, true), "odin shadow dedicated in use needs no restart");
    check(gpu_restart_pending("integrated", "10de:2184", kGpuDiscrete, true, true),
          "odin shadow integrated choice waits for restart");
    check(gpu_restart_pending("8086:9a49", "10de:2184", kGpuDiscrete, true, true),
          "odin shadow another card waits for restart");
    check(!gpu_restart_pending("dedicated", "8086:9a49", kGpuIntegrated, false, true),
          "odin shadow no dedicated GPU stays on integrated");
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    dedicated = choose_gpu(both, "", "");
    check(dedicated.index == 1 && dedicated.reason == "dedicated", "odin only dedicated");
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    check(gpu_restart_pending("integrated", "10de:2184", kGpuDiscrete, true, true), "odin only gpu_restart_pending");
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    std::puts("gpu_choice_test: ok");
    return failures ? 1 : 0;
}