#include "overlay/perf_average.h"
#include "overlay/android_telemetry.h"

#include "core/odin_log.h"

#include <cmath>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void perf_graph_ms(const double* times, const float* ms, int start, int count, int point, double now, float* out);
extern "C" void perf_line_ms(const float* line, int line_i, int point, float* out);
extern "C" void perf_history_compute(const double* times, const float* ms, const uint32_t* logic, int start, int count, double now, float* avg, float* worst, float* fps, float* low1, double* logic_rate);
extern "C" void perf_sample(int started, double since, double fps, double logic, uint64_t first_frames, uint64_t first_steps, uint64_t last_frames, uint64_t last_steps, int renderer, int mode, int target, float scale, double now, uint64_t frames, uint64_t steps, int api, int rate_mode, int rate, float resolution, int* out_started, double* out_since, double* out_fps, double* out_logic, uint64_t* out_first_frames, uint64_t* out_first_steps, uint64_t* out_last_frames, uint64_t* out_last_steps, int* out_renderer, int* out_mode, int* out_target, float* out_scale);
extern "C" void perf_percentile_ms(const float* ms, int n, float p, float* out);
extern "C" void android_read(const char* root, double* busy, char* names, double* values, int* count, int* overflow);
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

bool PerfAverage::odin_take_sample(double now, uint64_t frames, uint64_t steps, int api, int rate_mode, int rate, float resolution, int* out_started, double* out_since, double* out_fps, double* out_logic, uint64_t* out_first_frames, uint64_t* out_first_steps, uint64_t* out_last_frames, uint64_t* out_last_steps, int* out_renderer, int* out_mode, int* out_target, float* out_scale) const {
#if NSMBU_HAS_ODIN
    odin_only_log("sample");
    if (!out_started || !out_since || !out_fps || !out_logic || !out_first_frames || !out_first_steps || !out_last_frames || !out_last_steps || !out_renderer || !out_mode || !out_target || !out_scale)
        return false;
    perf_sample(started ? 1 : 0, since, fps, logic, first_frames, first_steps, last_frames, last_steps, renderer, mode, target, scale, now, frames, steps, api, rate_mode, rate, resolution, out_started, out_since, out_fps, out_logic, out_first_frames, out_first_steps, out_last_frames, out_last_steps, out_renderer, out_mode, out_target, out_scale);
    return true;
#else
    (void)now;
    (void)frames;
    (void)steps;
    (void)api;
    (void)rate_mode;
    (void)rate;
    (void)resolution;
    (void)out_started;
    (void)out_since;
    (void)out_fps;
    (void)out_logic;
    (void)out_first_frames;
    (void)out_first_steps;
    (void)out_last_frames;
    (void)out_last_steps;
    (void)out_renderer;
    (void)out_mode;
    (void)out_target;
    (void)out_scale;
    return false;
#endif
}

void PerfAverage::odin_compare_sample(bool started0, double since0, double fps0, double logic0, uint64_t first_frames0, uint64_t first_steps0, uint64_t last_frames0, uint64_t last_steps0, int renderer0, int mode0, int target0, float scale0, double now, uint64_t frames, uint64_t steps, int api, int rate_mode, int rate, float resolution) const {
#if NSMBU_HAS_ODIN
    int out_started = 0, out_renderer = 0, out_mode = 0, out_target = 0;
    double out_since = 0, out_fps = 0, out_logic = 0;
    uint64_t out_first_frames = 0, out_first_steps = 0, out_last_frames = 0, out_last_steps = 0;
    float out_scale = 0;
    perf_sample(started0 ? 1 : 0, since0, fps0, logic0, first_frames0, first_steps0, last_frames0, last_steps0, renderer0, mode0, target0, scale0, now, frames, steps, api, rate_mode, rate, resolution, &out_started, &out_since, &out_fps, &out_logic, &out_first_frames, &out_first_steps, &out_last_frames, &out_last_steps, &out_renderer, &out_mode, &out_target, &out_scale);
    const auto near = [](double a, double b) {
        return (std::isnan(a) && std::isnan(b)) || std::fabs(a - b) <= 1e-5;
    };
    if ((started ? 1 : 0) != out_started || !near(since, out_since) || !near(fps, out_fps) || !near(logic, out_logic) || first_frames != out_first_frames || first_steps != out_first_steps || last_frames != out_last_frames || last_steps != out_last_steps || renderer != out_renderer || mode != out_mode || target != out_target || !near(scale, out_scale))
        log_msg("[odin] DIFFER sample now=%.6f cpp_fps=%.6f odin_fps=%.6f cpp_logic=%.6f odin_logic=%.6f", now, fps, out_fps, logic, out_logic);
#else
    (void)started0;
    (void)since0;
    (void)fps0;
    (void)logic0;
    (void)first_frames0;
    (void)first_steps0;
    (void)last_frames0;
    (void)last_steps0;
    (void)renderer0;
    (void)mode0;
    (void)target0;
    (void)scale0;
    (void)now;
    (void)frames;
    (void)steps;
    (void)api;
    (void)rate_mode;
    (void)rate;
    (void)resolution;
#endif
}

bool FrameHistory::odin_take_percentile(const float* ms, int n, float p, float* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("percentile_ms");
    if (!out || n < 0 || n > kCap || (n > 0 && !ms))
        return false;
    perf_percentile_ms(ms, n, p, out);
    return true;
#else
    (void)ms;
    (void)n;
    (void)p;
    (void)out;
    return false;
#endif
}

void FrameHistory::odin_compare_percentile(const float* ms, int n, float p, float cxx) {
#if NSMBU_HAS_ODIN
    if (n < 0 || n > kCap || (n > 0 && !ms))
        return;
    float odin = 0;
    perf_percentile_ms(ms, n, p, &odin);
    const bool same = (std::isnan(cxx) && std::isnan(odin)) || std::fabs(cxx - odin) <= 1e-5f;
    if (!same)
        log_msg("[odin] DIFFER percentile_ms n=%d p=%.6f cpp=%.6f odin=%.6f", n, p, cxx, odin);
#else
    (void)ms;
    (void)n;
    (void)p;
    (void)cxx;
#endif
}

bool AndroidTelemetry::odin_take_read(const char* root, double* busy, char names[][80], double* values, int* count) const {
#if NSMBU_HAS_ODIN
    odin_only_log("read");
    if (!root || !busy || !names || !values || !count)
        return false;
    int overflow = 0;
    android_read(root, busy, &names[0][0], values, count, &overflow);
    return overflow == 0 && *count >= 0 && *count <= 8;
#else
    (void)root;
    (void)busy;
    (void)names;
    (void)values;
    (void)count;
    return false;
#endif
}

void AndroidTelemetry::odin_compare_read(const char* root, double busy, const std::vector<std::pair<std::string, double>>& temperatures) const {
#if NSMBU_HAS_ODIN
    if (!root)
        return;
    double odin_busy = -1;
    char names[8][80] = {};
    double values[8] = {};
    int count = 0;
    int overflow = 0;
    android_read(root, &odin_busy, &names[0][0], values, &count, &overflow);
    if (overflow || count < 0 || count > 8)
        return;
    const auto near = [](double a, double b) {
        return (std::isnan(a) && std::isnan(b)) || std::fabs(a - b) <= 1e-5;
    };
    bool same = near(busy, odin_busy) && count == (int)temperatures.size();
    for (int i = 0; same && i < count; ++i)
        same = temperatures[i].first == names[i] && near(temperatures[i].second, values[i]);
    if (!same)
        log_msg("[odin] DIFFER read busy=%.6f odin=%.6f temps=%d odin_temps=%d", busy, odin_busy, (int)temperatures.size(), count);
#else
    (void)root;
    (void)busy;
    (void)temperatures;
#endif
}

}
