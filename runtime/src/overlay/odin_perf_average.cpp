#include "overlay/perf_average.h"

#include "core/odin_log.h"

#include <cmath>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void perf_graph_ms(const double* times, const float* ms, int start, int count, int point, double now, float* out);
extern "C" void perf_line_ms(const float* line, int line_i, int point, float* out);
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

}
