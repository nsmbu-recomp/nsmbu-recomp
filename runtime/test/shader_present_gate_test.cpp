#include "core/env.h"
#include "gfx/vulkan/shader_present_gate.h"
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

static int fails = 0;
static void check(bool cond, const char* what) {
    if (cond) return;
    std::fprintf(stderr, "FAIL %s\n", what);
    ++fails;
}

int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());

    gfxvk::ShaderPresentGate gate;
    const int64_t period = 16666667;
    check(!gate.due(1, 1000, period), "first demand in a frame waits one period");
    check(!gate.due(1, 1000 + period - 1, period), "still inside the first period");
    check(gate.due(1, 1000 + period, period), "due after one period");
    gate.presented(1000 + period, period);
    check(!gate.due(1, 1000 + period, period), "a present starts the next period");
    check(gate.due(1, 1000 + period * 2, period), "the next repeat is one period later");
    gate.missed(5000);
    check(!gate.due(1, 5000, period), "a missed present waits before retrying");
    check(gate.due(1, 5000 + 2000000, period), "a missed present retries after 2 ms");
    check(!gate.due(2, 9000, period), "a new frame waits a fresh period");
    check(gate.due(2, 9000 + period, period), "the new frame is due after that period");
    gfxvk::ShaderPresentGate fallback;
    check(!fallback.due(3, 0, 0), "a missing period uses one 60 Hz frame");
    check(fallback.due(3, 16666667, 0), "the 60 Hz fallback elapses");

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    assert(gfxvk::ShaderPresentGate::period_or(0) == 16666667);
    assert(gfxvk::ShaderPresentGate::period_or(999999) == 16666667);
    assert(gfxvk::ShaderPresentGate::period_or(-1) == 16666667);
    assert(gfxvk::ShaderPresentGate::period_or(1000000) == 1000000);
    assert(gfxvk::ShaderPresentGate::period_or(16666667) == 16666667);
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert(gfxvk::ShaderPresentGate::period_or(0) == 16666667);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    {
        gfxvk::ShaderPresentGate gate;
        const int64_t period = 16666667;
        check(!gate.due(1, 1000, period), "first demand in a frame waits one period");
        check(!gate.due(1, 1000 + period - 1, period), "still inside the first period");
        check(gate.due(1, 1000 + period, period), "due after one period");
        gate.presented(1000 + period, period);
        check(!gate.due(1, 1000 + period, period), "a present starts the next period");
        check(gate.due(1, 1000 + period * 2, period), "the next repeat is one period later");
        gate.missed(5000);
        check(!gate.due(1, 5000, period), "a missed present waits before retrying");
        check(gate.due(1, 5000 + 2000000, period), "a missed present retries after 2 ms");
        check(!gate.due(2, 9000, period), "a new frame waits a fresh period");
        check(gate.due(2, 9000 + period, period), "the new frame is due after that period");
    }
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        gfxvk::ShaderPresentGate gate;
        const int64_t period = 16666667;
        check(!gate.due(1, 1000, period), "odin only due waits one period");
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
    }
    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    {
        gfxvk::ShaderPresentGate gate;
        gate.presented(1000 + 16666667, 16666667);
        check(gate.nextNs == 1000 + 16666667 + 16666667, "presented shadow advances one period");
        gate.presented(50, 0);
        check(gate.nextNs == 50 + 16666667, "presented shadow uses 60 Hz when period is tiny");
    }
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        gfxvk::ShaderPresentGate gate;
        gate.presented(1000, 16666667);
        check(gate.nextNs == 1000 + 16666667, "odin only presented sets nextNs");
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
    }
    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    {
        gfxvk::ShaderPresentGate gate;
        gate.missed(5000);
        check(gate.nextNs == 5000 + 2000000, "missed shadow adds 2 ms");
        gate.missed(0);
        check(gate.nextNs == 2000000, "missed shadow overwrites nextNs");
    }
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        gfxvk::ShaderPresentGate gate;
        gate.missed(5000);
        check(gate.nextNs == 5000 + 2000000, "odin only missed sets nextNs");
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
    }
    clear_env(env::ODIN_ONLY.name());

    if (fails) {
        std::fprintf(stderr, "%d shader present gate checks failed\n", fails);
        return 1;
    }
    std::printf("shader present gate checks passed\n");
    return 0;
}