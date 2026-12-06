#include "core/env.h"
#include "perf_metrics.h"

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <thread>
#include <iostream>
#include <vector>

static std::vector<std::string> logs;

void log_msg(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    logs.emplace_back(buf);
    std::fprintf(stderr, "%s\n", buf);
}
static uint64_t cpu = 1000000, reads = 0;
namespace rprof { uint64_t thread_cpu_ns() { ++reads; return cpu; } }
int main() {
    perf::Metric m;
    assert(m.average() == -1);
    m.add(-1); m.add(std::numeric_limits<double>::quiet_NaN());
    assert(m.count == 0);
    for (int i = 1; i <= 121; ++i) m.add(i);
    assert(m.count == 120 && m.current == 121 && m.average() == 61.5);
    assert(perf::format({}).find("GPU interval: n/a") != std::string::npos);
    assert(perf::format({}).find("Shader recomp: n/a") != std::string::npos);
    perf::set_demand(false, false);
    auto before = perf::counters();
    for (int i = 0; i < 10000; ++i) {
        perf::game_frame(); perf::render_frame();
        assert(perf::gpu_begin(i) == 0);
        perf::gpu_advance(i + 1);
    }
    assert(reads == 0 && perf::counters().cpu_reads == before.cpu_reads);
    assert(perf::counters().gpu_submissions == before.gpu_submissions);
    perf::set_demand(true, false);
    perf::game_frame(); cpu += 3000000; perf::game_frame();
    assert(perf::snapshot().game.current == 3);
    std::thread render([] { perf::render_frame(); cpu += 5000000; perf::render_frame(); }); render.join();
    assert(perf::snapshot().render.current == 5);
    auto a = perf::gpu_begin(10), b = perf::gpu_begin(10);
    perf::gpu_complete(10, b, 2000000);
    perf::gpu_advance(11);
    assert(perf::snapshot().gpu.count == 0);
    perf::gpu_complete(10, a, 1000000);
    assert(perf::snapshot().gpu.current == 3);
    auto token = perf::gpu_begin(11);
    perf::gpu_complete(11, token, 7000000);
    assert(perf::snapshot().gpu.current == 3);
    perf::gpu_advance(12);
    assert(perf::snapshot().gpu.current == 7 && perf::snapshot().gpu.average() == 5);
    perf::shader_recomp(2.5);
    assert(perf::snapshot().shader_recomp.current == 2.5);
    std::string report = perf::summary();
    assert(report.find("Game CPU: 3.00 ms (avg 3.00)") != std::string::npos);
    assert(report.find("Render CPU: 5.00 ms (avg 5.00)") != std::string::npos);
    assert(report.find("GPU interval: 7.00 ms (avg 5.00)") != std::string::npos);
    assert(report.find("Shader recomp: 2.50 ms (avg 2.50)") != std::string::npos);
    auto old = perf::gpu_begin(12);
    perf::set_demand(false, false);
    cpu += 1000000000;
    perf::set_demand(false, true);
    perf::game_frame();
    assert(perf::snapshot().game.count == 0);
    perf::gpu_complete(12, old, 999000000); perf::gpu_advance(13);
    assert(perf::snapshot().gpu.count == 0);
    token = perf::gpu_begin(13);
    perf::gpu_complete(13, token, 0); perf::gpu_advance(14);
    assert(perf::snapshot().gpu.count == 0);
    token = perf::gpu_begin(14);
    auto token2 = perf::gpu_begin(78);
    perf::gpu_complete(14, token, 1000000);
    perf::gpu_complete(78, token2, 2000000); perf::gpu_advance(79);
    assert(perf::snapshot().gpu.current == 2);
    old = perf::gpu_begin(79);
    perf::reset();
    perf::gpu_complete(79, old, 99000000); perf::gpu_advance(80);
    perf::game_frame();
    assert(perf::snapshot().gpu.count == 0 && perf::snapshot().game.count == 0);
    perf::set_demand(false, false);
    before = perf::counters();
    perf::game_frame(); perf::render_frame(); assert(perf::gpu_begin(80) == 0);
    assert(perf::counters().cpu_reads == before.cpu_reads);
    assert(perf::counters().gpu_submissions == before.gpu_submissions);
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());
    perf::Snapshot filled;
    filled.game.count = 1;
    filled.game.current = 3;
    filled.game.total = 3;
    filled.render.count = 1;
    filled.render.current = 5;
    filled.render.total = 5;
    filled.gpu.count = 2;
    filled.gpu.current = 7;
    filled.gpu.total = 10;
    filled.shader_recomp.count = 1;
    filled.shader_recomp.current = 2.5;
    filled.shader_recomp.total = 2.5;
    const std::string want = perf::format(filled);
    assert(want.find("Game CPU: 3.00 ms (avg 3.00)") != std::string::npos);
    assert(want.find("Render CPU: 5.00 ms (avg 5.00)") != std::string::npos);
    assert(want.find("GPU interval: 7.00 ms (avg 5.00)") != std::string::npos);
    assert(want.find("Shader recomp: 2.50 ms (avg 2.50)") != std::string::npos);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    const std::string empty = perf::format({});
    assert(empty.find("GPU interval: n/a") != std::string::npos);
    assert(empty.find("Shader recomp: n/a") != std::string::npos);
    assert(perf::format(filled) == want);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(perf::format(filled) == want);
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    assert(m.average() == 61.5);
    perf::Metric none;
    assert(none.average() == -1);
    none.total = 2.5;
    none.count = 1;
    assert(none.average() == 2.5);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(m.average() == 61.5);
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    std::cout << "perf_metrics: formatting, rolling averages, deferred GPU sums, reactivation, hidden counters PASS\n";
}
