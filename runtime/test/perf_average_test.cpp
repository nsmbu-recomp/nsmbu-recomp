#include "overlay/perf_average.h"
#include "overlay/android_telemetry.h"
#include <cassert>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

static std::vector<std::string> logs;
void log_msg(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    logs.emplace_back(buf);
    std::fprintf(stderr, "%s\n", buf);
}
int main() {
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());
    overlay::PerfAverage a;
    a.sample(0, 100, 50, 0, 0, 30, 1);
    a.sample(2, 160, 110, 0, 0, 30, 1);
    assert(a.fps == 30 && a.logic == 30);
    a.sample(4, 340, 170, 0, 0, 30, 1);
    assert(a.fps == 60 && a.logic == 30);
    for (int change = 0; change < 4; ++change) {
        a.sample(5 + change, 400, 200, change > 0, change > 1, change > 2 ? 120 : 30, 2);
        assert(a.fps == 0 && a.logic == 0);
    }
    a.sample(10, 640, 320, 1, 1, 120, 2);
    assert(a.fps == 120 && a.logic == 60);
    a.sample(11, 0, 0, 1, 1, 120, 2);
    assert(a.fps == 0);
    {
        overlay::PerfAverage b;
        setenv(env::ODIN.name(), "1", 1);
        logs.clear();
        b.sample(0, 100, 50, 0, 0, 30, 1);
        b.sample(2, 160, 110, 0, 0, 30, 1);
        assert(b.fps == 30 && b.logic == 30);
        b.sample(4, 340, 170, 0, 0, 30, 1);
        assert(b.fps == 60 && b.logic == 30);
        for (int change = 0; change < 4; ++change) {
            b.sample(5 + change, 400, 200, change > 0, change > 1, change > 2 ? 120 : 30, 2);
            assert(b.fps == 0 && b.logic == 0);
        }
        b.sample(10, 640, 320, 1, 1, 120, 2);
        assert(b.fps == 120 && b.logic == 60);
        b.sample(11, 0, 0, 1, 1, 120, 2);
        assert(b.fps == 0);
        assert(logs.empty());
        unsetenv(env::ODIN.name());
        setenv(env::ODIN_ONLY.name(), "1", 1);
        env::odin_only_fallback_count() = 0;
        logs.clear();
        b.sample(12, 10, 4, 1, 1, 120, 2);
#if NSMBU_HAS_ODIN
        assert(b.fps == 10 && b.logic == 4 && b.started);
        assert(!logs.empty());
        for (const std::string& line : logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(logs.empty());
#endif
        unsetenv(env::ODIN_ONLY.name());
    }
    {
        const float samples[] = {50.f, 0.f, 10.f, 20.f, 30.f};
        const float idle[] = {0.f, -1.f};
        setenv(env::ODIN.name(), "1", 1);
        logs.clear();
        assert(overlay::FrameHistory::percentile_ms(samples, 5, 0.99f) == 50.f);
        assert(overlay::FrameHistory::percentile_ms(nullptr, 0, 0.99f) == 0.f);
        assert(overlay::FrameHistory::percentile_ms(idle, 2, 0.99f) == 0.f);
        assert(logs.empty());
        unsetenv(env::ODIN.name());
        setenv(env::ODIN_ONLY.name(), "1", 1);
        env::odin_only_fallback_count() = 0;
        logs.clear();
        assert(overlay::FrameHistory::percentile_ms(samples, 5, 0.99f) == 50.f);
#if NSMBU_HAS_ODIN
        assert(!logs.empty());
        for (const std::string& line : logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(logs.empty());
#endif
        unsetenv(env::ODIN_ONLY.name());
    }
    overlay::FrameHistory h;
    for (int i = 0; i < 120; ++i) h.push(1.0 + i * (overlay::FrameHistory::kWindowSec / 120.0), 1000.0f / 60.0f, 1);
    float avg_ms = 0, worst = 0, fps = 0, low1 = 0;
    double logic_rate = 0;
    h.compute(3.0, avg_ms, worst, fps, logic_rate, low1);
    assert(fps > 59.9f && fps < 60.1f);
    assert(logic_rate > 59.9 && logic_rate < 60.1);
    h.reset();
    for (int i = 0; i < 119; ++i) h.push(10.0 + i / 60.0, 1000.0f / 60.0f, 1);
    h.compute(10.0 + 118 / 60.0 + 0.001, avg_ms, worst, fps, logic_rate, low1);
    assert(fps > 59.9f && fps < 60.1f);
    assert(logic_rate > 59.9 && logic_rate < 60.1);
    assert(low1 > 59.9f && low1 < 60.1f);
    h.reset();
    for (int i = 0; i < 10; ++i) h.push(1.1 + i * 0.01, 50.0f, 1);
    h.compute(1.2, avg_ms, worst, fps, logic_rate, low1);
    assert(low1 > 19.9f && low1 < 20.1f);
    assert(h.graph_ms(overlay::FrameHistory::kGraphPoints - 1, 1.2) > 49.0f);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    assert(h.graph_ms(overlay::FrameHistory::kGraphPoints - 1, 1.2) > 49.0f);
    overlay::FrameHistory empty;
    assert(empty.graph_ms(0, 1.0) == 0);
    assert(h.graph_ms(-1, 1.2) == 0);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(h.graph_ms(overlay::FrameHistory::kGraphPoints - 1, 1.2) > 49.0f);
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    h.reset();
    for (int i = 0; i < 119; ++i) h.push(1.0 + i * 0.001, 16.0f, 1);
    h.push(2.0, 50.0f, 1);
    assert(h.line_ms(119) > 49.0f);
    h.push(2.001, 16.0f, 1);
    assert(h.line_ms(118) > 49.0f && h.line_ms(119) < 20.0f);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    assert(h.line_ms(118) > 49.0f && h.line_ms(119) < 20.0f);
    assert(empty.line_ms(0) == 0);
    assert(h.line_ms(-1) == 0);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(h.line_ms(119) < 20.0f);
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    {
        overlay::FrameHistory paced;
        for (int i = 0; i < 120; ++i)
            paced.push(1.0 + i * (overlay::FrameHistory::kWindowSec / 120.0), 1000.0f / 60.0f, 1);
        overlay::FrameHistory ten;
        for (int i = 0; i < 10; ++i)
            ten.push(1.1 + i * 0.01, 50.0f, 1);
        float avg2 = 0, worst2 = 0, fps2 = 0, low2 = 0;
        double logic2 = 0;
        setenv(env::ODIN.name(), "1", 1);
        logs.clear();
        paced.compute(3.0, avg2, worst2, fps2, logic2, low2);
        assert(fps2 > 59.9f && fps2 < 60.1f);
        assert(logic2 > 59.9 && logic2 < 60.1);
        ten.compute(1.2, avg2, worst2, fps2, logic2, low2);
        assert(low2 > 19.9f && low2 < 20.1f);
        overlay::FrameHistory none;
        none.compute(1.0, avg2, worst2, fps2, logic2, low2);
        assert(avg2 == 0 && worst2 == 0 && fps2 == 0 && logic2 == 0 && low2 == 0);
        assert(logs.empty());
        unsetenv(env::ODIN.name());
        setenv(env::ODIN_ONLY.name(), "1", 1);
        env::odin_only_fallback_count() = 0;
        logs.clear();
        paced.compute(3.0, avg2, worst2, fps2, logic2, low2);
#if NSMBU_HAS_ODIN
        assert(fps2 > 59.9f && fps2 < 60.1f);
        assert(!logs.empty());
        for (const std::string& line : logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(logs.empty());
#endif
        unsetenv(env::ODIN_ONLY.name());
    }
    a.reset();
    assert(!a.started);
    auto root = std::filesystem::temp_directory_path() / "nsmbu-telemetry-test";
    std::filesystem::create_directories(root / "class/kgsl/kgsl-3d0");
    std::ofstream(root / "class/kgsl/kgsl-3d0/gpubusy") << "25 100";
    overlay::AndroidTelemetry telemetry;
    telemetry.read(root);
    assert(telemetry.busy == 25);
    std::ofstream(root / "class/kgsl/kgsl-3d0/gpubusy") << "25 0";
    telemetry.read(root);
    assert(telemetry.busy == -1);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    std::ofstream(root / "class/kgsl/kgsl-3d0/gpubusy") << "25 100";
    telemetry.read(root);
    assert(telemetry.busy == 25);
    std::ofstream(root / "class/kgsl/kgsl-3d0/gpubusy") << "25 0";
    telemetry.read(root);
    assert(telemetry.busy == -1);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    std::ofstream(root / "class/kgsl/kgsl-3d0/gpubusy") << "25 100";
    telemetry.read(root);
#if NSMBU_HAS_ODIN
    assert(telemetry.busy == 25);
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    std::filesystem::remove_all(root);
}
