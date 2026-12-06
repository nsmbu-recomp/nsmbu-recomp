#pragma once
#include "core/env.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace overlay {

struct FrameHistory {
    struct Sample {
        double t = 0;
        float ms = 0;
        uint32_t logic = 0;
    };
    static constexpr int kGraphPoints = 120;
    static constexpr int kCap = 512;
    static constexpr double kWindowSec = 2.0;

    Sample ring[kCap]{};
    int start = 0;
    int count = 0;
    bool undo_ready = false;
    Sample undo{};
    float line[kGraphPoints]{};
    int line_i = 0;

    static double bucket_sec() { return kWindowSec / kGraphPoints; }

    void reset() {
        start = count = 0;
        line_i = 0;
        undo_ready = false;
        std::memset(ring, 0, sizeof ring);
        std::memset(line, 0, sizeof line);
    }

    void prune(double now) {
        const double min_t = now - kWindowSec;
        while (count && ring[start].t < min_t) {
            start = (start + 1) % kCap;
            --count;
        }
    }

    void push(double t, float ms, uint32_t logic) {
        prune(t);
        if (count == kCap) {
            start = (start + 1) % kCap;
            --count;
        }
        const int i = (start + count) % kCap;
        ring[i] = {t, ms, logic};
        ++count;
        undo = ring[i];
        undo_ready = true;
        line[line_i] = ms;
        line_i = (line_i + 1) % kGraphPoints;
    }

    void undo_push() {
        if (!undo_ready || !count) return;
        const int last = (start + count - 1) % kCap;
        if (ring[last].t != undo.t || ring[last].ms != undo.ms) return;
        --count;
        line_i = (line_i - 1 + kGraphPoints) % kGraphPoints;
        undo_ready = false;
    }

    float line_ms_cxx(int point) const {
        if (point < 0 || point >= kGraphPoints) return 0;
        return line[(line_i + point) % kGraphPoints];
    }

    bool odin_take_line_ms(int point, float* out) const;
    void odin_compare_line_ms(int point, float cxx) const;

    float line_ms(int point) const {
        NSMBU_IF_ODIN(env::odin_bodies_on()) {
            float odin = 0;
            if (odin_take_line_ms(point, &odin))
                return odin;
        }
        const float cxx = line_ms_cxx(point);
        env::odin_only_note_fallback();
        NSMBU_IF_ODIN(env::odin_compare_on())
            odin_compare_line_ms(point, cxx);
        return cxx;
    }

    float graph_ms_cxx(int point, double now) const {
        if (point < 0 || point >= kGraphPoints || count <= 0) return 0;
        const double step = bucket_sec();
        const double t0 = now - kWindowSec + point * step;
        const double t1 = t0 + step;
        float peak = 0;
        for (int n = 0; n < count; ++n) {
            const Sample& s = ring[(start + n) % kCap];
            if (s.t >= t0 && s.t < t1) peak = std::max(peak, s.ms);
        }
        return peak;
    }

    bool odin_take_graph_ms(int point, double now, float* out) const;
    void odin_compare_graph_ms(int point, double now, float cxx) const;

    float graph_ms(int point, double now) const {
        NSMBU_IF_ODIN(env::odin_bodies_on()) {
            float odin = 0;
            if (odin_take_graph_ms(point, now, &odin))
                return odin;
        }
        const float cxx = graph_ms_cxx(point, now);
        env::odin_only_note_fallback();
        NSMBU_IF_ODIN(env::odin_compare_on())
            odin_compare_graph_ms(point, now, cxx);
        return cxx;
    }

    static float percentile_ms_cxx(const float* ms, int n, float p) {
        if (!n) return 0;
        float sorted[kCap];
        int m = 0;
        for (int i = 0; i < n; ++i)
            if (ms[i] > 0) sorted[m++] = ms[i];
        if (!m) return 0;
        std::sort(sorted, sorted + m);
        const int idx = std::max(0, (int)std::ceil(m * p) - 1);
        return sorted[idx];
    }

    static bool odin_take_percentile(const float* ms, int n, float p, float* out);
    static void odin_compare_percentile(const float* ms, int n, float p, float cxx);

    static float percentile_ms(const float* ms, int n, float p) {
        NSMBU_IF_ODIN(env::odin_bodies_on() && n >= 0 && n <= kCap) {
            float odin = 0;
            if (odin_take_percentile(ms, n, p, &odin))
                return odin;
        }
        const float cxx = percentile_ms_cxx(ms, n, p);
        env::odin_only_note_fallback();
        NSMBU_IF_ODIN(n >= 0 && n <= kCap && env::odin_compare_on())
            odin_compare_percentile(ms, n, p, cxx);
        return cxx;
    }

    void compute_cxx(double now, float& avg_ms, float& worst_ms, float& fps, double& logic_rate, float& low1_fps) const {
        avg_ms = worst_ms = fps = low1_fps = 0;
        logic_rate = 0;
        if (count <= 0) return;
        const double min_t = now - kWindowSec;
        double sum = 0;
        uint64_t logic_sum = 0;
        int frames = 0;
        float scratch[kCap];
        int scratch_n = 0;
        worst_ms = 0;
        double first_t = 0, last_t = 0;
        uint32_t first_logic = 0;
        for (int n = 0; n < count; ++n) {
            const Sample& s = ring[(start + n) % kCap];
            if (s.t < min_t) continue;
            if (!frames) {
                first_t = s.t;
                first_logic = s.logic;
            }
            last_t = s.t;
            sum += s.ms;
            worst_ms = std::max(worst_ms, s.ms);
            logic_sum += s.logic;
            ++frames;
            if (scratch_n < kCap) scratch[scratch_n++] = s.ms;
        }
        if (!frames) return;
        avg_ms = (float)(sum / frames);
        const double span = last_t - first_t;
        if (frames >= 2 && span > 1e-6) {
            fps = (float)((frames - 1) / span);
            logic_rate = double(logic_sum - first_logic) / span;
        }
        const float p99 = percentile_ms_cxx(scratch, scratch_n, 0.99f);
        if (p99 > 0) low1_fps = 1000.0f / p99;
    }

    bool odin_take_compute(double now, float* avg_ms, float* worst_ms, float* fps, double* logic_rate, float* low1_fps) const;
    void odin_compare_compute(double now, float avg_ms, float worst_ms, float fps, double logic_rate, float low1_fps) const;

    void compute(double now, float& avg_ms, float& worst_ms, float& fps, double& logic_rate, float& low1_fps) const {
        NSMBU_IF_ODIN(env::odin_bodies_on()) {
            float avg = 0, worst = 0, rate = 0, low1 = 0;
            double logic = 0;
            if (odin_take_compute(now, &avg, &worst, &rate, &logic, &low1)) {
                avg_ms = avg;
                worst_ms = worst;
                fps = rate;
                logic_rate = logic;
                low1_fps = low1;
                return;
            }
        }
        compute_cxx(now, avg_ms, worst_ms, fps, logic_rate, low1_fps);
        env::odin_only_note_fallback();
        NSMBU_IF_ODIN(env::odin_compare_on())
            odin_compare_compute(now, avg_ms, worst_ms, fps, logic_rate, low1_fps);
    }
};

struct FrameHistoryAverages {
    static constexpr int kFrames = FrameHistory::kGraphPoints;
    static float low1_fps(const float ms[kFrames]) {
        return FrameHistory::percentile_ms(ms, kFrames, 0.99f) > 0
                   ? 1000.0f / FrameHistory::percentile_ms(ms, kFrames, 0.99f)
                   : 0;
    }
    static void compute(const float ms[kFrames], const uint32_t logic[kFrames], float& avg_ms, float& worst_ms,
                        float& fps, double& logic_rate) {
        double sum = 0;
        uint64_t logic_sum = 0;
        worst_ms = 0;
        int frames = 0;
        for (int i = 0; i < kFrames; ++i) {
            if (ms[i] <= 0) continue;
            sum += ms[i];
            worst_ms = std::max(worst_ms, ms[i]);
            logic_sum += logic[i];
            ++frames;
        }
        avg_ms = frames ? (float)(sum / frames) : 0;
        fps = frames ? (float)(frames / FrameHistory::kWindowSec) : 0;
        logic_rate = frames ? logic_sum / FrameHistory::kWindowSec : 0;
    }
};

struct PerfAverage {
    bool started = false;
    double since = 0, fps = 0, logic = 0;
    uint64_t first_frames = 0, first_steps = 0, last_frames = 0, last_steps = 0;
    int renderer = 0, mode = 0, target = 0;
    float scale = 0;
    void reset() { started = false; fps = logic = 0; }
    void sample_cxx(double now, uint64_t frames, uint64_t steps, int api, int rate_mode, int rate, float resolution) {
        if (!started || api != renderer || rate_mode != mode || rate != target || resolution != scale ||
            frames < last_frames || steps < last_steps || now < since) {
            started = true;
            since = now;
            first_frames = frames;
            first_steps = steps;
            renderer = api;
            mode = rate_mode;
            target = rate;
            scale = resolution;
            fps = logic = 0;
        } else if (now > since) {
            fps = double(frames - first_frames) / (now - since);
            logic = double(steps - first_steps) / (now - since);
        }
        last_frames = frames;
        last_steps = steps;
    }

    bool odin_take_sample(double now, uint64_t frames, uint64_t steps, int api, int rate_mode, int rate, float resolution, int* out_started, double* out_since, double* out_fps, double* out_logic, uint64_t* out_first_frames, uint64_t* out_first_steps, uint64_t* out_last_frames, uint64_t* out_last_steps, int* out_renderer, int* out_mode, int* out_target, float* out_scale) const;
    void odin_compare_sample(bool started0, double since0, double fps0, double logic0, uint64_t first_frames0, uint64_t first_steps0, uint64_t last_frames0, uint64_t last_steps0, int renderer0, int mode0, int target0, float scale0, double now, uint64_t frames, uint64_t steps, int api, int rate_mode, int rate, float resolution) const;

    void sample(double now, uint64_t frames, uint64_t steps, int api, int rate_mode, int rate, float resolution) {
        NSMBU_IF_ODIN(env::odin_bodies_on()) {
            int out_started = 0, out_renderer = 0, out_mode = 0, out_target = 0;
            double out_since = 0, out_fps = 0, out_logic = 0;
            uint64_t out_first_frames = 0, out_first_steps = 0, out_last_frames = 0, out_last_steps = 0;
            float out_scale = 0;
            if (odin_take_sample(now, frames, steps, api, rate_mode, rate, resolution, &out_started, &out_since, &out_fps, &out_logic, &out_first_frames, &out_first_steps, &out_last_frames, &out_last_steps, &out_renderer, &out_mode, &out_target, &out_scale)) {
                started = out_started != 0;
                since = out_since;
                fps = out_fps;
                logic = out_logic;
                first_frames = out_first_frames;
                first_steps = out_first_steps;
                last_frames = out_last_frames;
                last_steps = out_last_steps;
                renderer = out_renderer;
                mode = out_mode;
                target = out_target;
                scale = out_scale;
                return;
            }
        }
        const bool started0 = started;
        const double since0 = since, fps0 = fps, logic0 = logic;
        const uint64_t first_frames0 = first_frames, first_steps0 = first_steps, last_frames0 = last_frames, last_steps0 = last_steps;
        const int renderer0 = renderer, mode0 = mode, target0 = target;
        const float scale0 = scale;
        sample_cxx(now, frames, steps, api, rate_mode, rate, resolution);
        env::odin_only_note_fallback();
        NSMBU_IF_ODIN(env::odin_compare_on())
            odin_compare_sample(started0, since0, fps0, logic0, first_frames0, first_steps0, last_frames0, last_steps0, renderer0, mode0, target0, scale0, now, frames, steps, api, rate_mode, rate, resolution);
    }
};
}
