#include "perf_metrics.h"

#include "core/odin_log.h"

#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void perf_average(unsigned count, double total, double* out);
extern "C" void perf_format(unsigned game_count, double game_current, double game_total, unsigned render_count,
                            double render_current, double render_total, unsigned gpu_count, double gpu_current,
                            double gpu_total, unsigned shader_count, double shader_current, double shader_total,
                            char* out, int cap, int* out_n);
#endif

namespace perf {

bool odin_take_average(unsigned count, double total, double* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("average");
    if (!out)
        return false;
    perf_average(count, total, out);
    return true;
#else
    (void)count;
    (void)total;
    (void)out;
    return false;
#endif
}

void odin_compare_average(unsigned count, double total, double cxx) {
#if NSMBU_HAS_ODIN
    double odin = 0;
    perf_average(count, total, &odin);
    const bool nan = cxx != cxx && odin != odin;
    const double gap = cxx > odin ? cxx - odin : odin - cxx;
    if (!nan && gap > 1e-5)
        log_msg("[odin] DIFFER average count=%u cpp=%.6f odin=%.6f", count, cxx, odin);
#else
    (void)count;
    (void)total;
    (void)cxx;
#endif
}

bool odin_take_format(const Snapshot& s, char* out, int cap, int* out_n) {
#if NSMBU_HAS_ODIN
    odin_only_log("format");
    if (!out || !out_n || cap < 1)
        return false;
    perf_format(s.game.count, s.game.current, s.game.total, s.render.count, s.render.current, s.render.total,
                s.gpu.count, s.gpu.current, s.gpu.total, s.shader_recomp.count, s.shader_recomp.current,
                s.shader_recomp.total, out, cap, out_n);
    return *out_n >= 0 && *out_n <= cap;
#else
    (void)s;
    (void)out;
    (void)cap;
    (void)out_n;
    return false;
#endif
}

void odin_compare_format(const Snapshot& s, const std::string& cxx) {
#if NSMBU_HAS_ODIN
    char buf[512];
    int n = -1;
    perf_format(s.game.count, s.game.current, s.game.total, s.render.count, s.render.current, s.render.total,
                s.gpu.count, s.gpu.current, s.gpu.total, s.shader_recomp.count, s.shader_recomp.current,
                s.shader_recomp.total, buf, (int)sizeof buf, &n);
    const bool same = n >= 0 && (size_t)n == cxx.size() && std::memcmp(buf, cxx.data(), cxx.size()) == 0;
    if (!same)
        log_msg("[odin] DIFFER format cpp=%s odin=%s", cxx.c_str(), n >= 0 ? buf : "(overflow)");
#else
    (void)s;
    (void)cxx;
#endif
}

}
