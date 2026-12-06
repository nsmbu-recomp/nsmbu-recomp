#include "overlay/perf_average.h"

#include "core/odin_log.h"

#include <cmath>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void perf_graph_ms(const double* times, const float* ms, int start, int count, int point, double now, float* out);
extern "C" void perf_line_ms(const float* line, int line_i, int point, float* out);
extern "C" void perf_history_compute(const double* times, const float* ms, const uint32_t* logic, int start, int count, double now, float* avg, float* worst, float* fps, float* low1, double* logic_rate);
#endif

namespace overlay {

bool FrameHistory::odin_take_graph_ms(int point, double now, float* out) const {
#if NSMBU_HAS_ODIN
    odin_only_log("graph_ms");
    if (!out || count < 0 || count > kCap || start < 0 || start >= kCap)
        return false;
    double times[kCap];
    float samples[kCap];
    for (int i = 0; i < kCap; ++i) {
        times[i] = ring[i].t;
        samples[i] = ring[i].ms;
    }
    perf_graph_ms(times, samples, start, count, point, now, out);
    return true;
#else
    (void)point;
    (void)now;
    (void)out;
    return false;
#endif
}

void FrameHistory::odin_compare_graph_ms(int point, double now, float cxx) const {
#if NSMBU_HAS_ODIN
    if (count < 0 || count > kCap || start < 0 || start >= kCap)
        return;
    double times[kCap];
    float samples[kCap];
    for (int i = 0; i < kCap; ++i) {
        times[i] = ring[i].t;
        samples[i] = ring[i].ms;
    }
    float odin = 0;
    perf_graph_ms(times, samples, start, count, point, now, &odin);
    const bool same = (std::isnan(cxx) && std::isnan(odin)) || std::fabs(cxx - odin) <= 1e-5f;
    if (!same)
        log_msg("[odin] DIFFER graph_ms point=%d now=%.6f cpp=%.6f odin=%.6f", point, now, cxx, odin);
#else
    (void)point;
    (void)now;
    (void)cxx;
#endif
}

bool FrameHistory::odin_take_line_ms(int point, float* out) const {
#if NSMBU_HAS_ODIN
    odin_only_log("line_ms");
    if (!out || line_i < 0 || line_i >= kGraphPoints)
        return false;
    perf_line_ms(line, line_i, point, out);
    return true;
#else
    (void)point;
    (void)out;
    return false;
#endif
}

void FrameHistory::odin_compare_line_ms(int point, float cxx) const {
#if NSMBU_HAS_ODIN
    if (line_i < 0 || line_i >= kGraphPoints)
        return;
    float odin = 0;
    perf_line_ms(line, line_i, point, &odin);
    const bool same = (std::isnan(cxx) && std::isnan(odin)) || std::fabs(cxx - odin) <= 1e-5f;
    if (!same)
        log_msg("[odin] DIFFER line_ms point=%d cpp=%.6f odin=%.6f", point, cxx, odin);
#else
    (void)point;
    (void)cxx;
#endif
}

bool FrameHistory::odin_take_compute(double now, float* avg_ms, float* worst_ms, float* fps, double* logic_rate, float* low1_fps) const {
#if NSMBU_HAS_ODIN
    odin_only_log("compute");
    if (!avg_ms || !worst_ms || !fps || !logic_rate || !low1_fps || count < 0 || count > kCap || start < 0 || start >= kCap)
        return false;
    double times[kCap];
    float samples[kCap];
    uint32_t steps[kCap];
    for (int i = 0; i < kCap; ++i) {
        times[i] = ring[i].t;
        samples[i] = ring[i].ms;
        steps[i] = ring[i].logic;
    }
    perf_history_compute(times, samples, steps, start, count, now, avg_ms, worst_ms, fps, low1_fps, logic_rate);
    return true;
#else
    (void)now;
    (void)avg_ms;
    (void)worst_ms;
    (void)fps;
    (void)logic_rate;
    (void)low1_fps;
    return false;
#endif
}

void FrameHistory::odin_compare_compute(double now, float avg_ms, float worst_ms, float fps, double logic_rate, float low1_fps) const {
#if NSMBU_HAS_ODIN
    if (count < 0 || count > kCap || start < 0 || start >= kCap)
        return;
    double times[kCap];
    float samples[kCap];
    uint32_t steps[kCap];
    for (int i = 0; i < kCap; ++i) {
        times[i] = ring[i].t;
        samples[i] = ring[i].ms;
        steps[i] = ring[i].logic;
    }
    float avg = 0, worst = 0, rate = 0, low1 = 0;
    double logic = 0;
    perf_history_compute(times, samples, steps, start, count, now, &avg, &worst, &rate, &low1, &logic);
    const auto near = [](double a, double b) {
        return (std::isnan(a) && std::isnan(b)) || std::fabs(a - b) <= 1e-5;
    };
    if (!near(avg_ms, avg) || !near(worst_ms, worst) || !near(fps, rate) || !near(logic_rate, logic) || !near(low1_fps, low1))
        log_msg("[odin] DIFFER compute now=%.6f cpp_fps=%.6f odin_fps=%.6f cpp_low=%.6f odin_low=%.6f", now, fps, rate, low1_fps, low1);
#else
    (void)now;
    (void)avg_ms;
    (void)worst_ms;
    (void)fps;
    (void)logic_rate;
    (void)low1_fps;
#endif
}

}
