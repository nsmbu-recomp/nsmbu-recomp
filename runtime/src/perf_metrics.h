#pragma once
#include "core/env.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <string>

namespace perf {
bool odin_take_average(unsigned count, double total, double* out);
void odin_compare_average(unsigned count, double total, double cxx);
struct Metric {
    static constexpr unsigned capacity = 120;
    std::array<double, capacity> values{};
    unsigned count = 0, next = 0;
    double current = -1, total = 0;
    void add(double ms) {
        if (!std::isfinite(ms) || ms < 0) return;
        current = ms;
        if (count == capacity) total -= values[next]; else ++count;
        total += values[next] = ms;
        next = (next + 1) % capacity;
    }
    double average() const {
        NSMBU_IF_ODIN(env::odin_bodies_on()) {
            double odin = 0;
            if (odin_take_average(count, total, &odin))
                return odin;
        }
        env::odin_only_note_fallback();
        const double cxx = count ? total / count : -1;
        NSMBU_IF_ODIN(env::odin_compare_on())
            odin_compare_average(count, total, cxx);
        return cxx;
    }
};
struct Snapshot { Metric game, render, gpu, shader_recomp; };
void set_demand(bool overlay, bool report);
bool enabled();
void reset();
uint64_t generation();
void game_frame();
void render_frame();
uint64_t gpu_begin(uint64_t frame);
void gpu_complete(uint64_t frame, uint64_t token, double ns);
void gpu_advance(uint64_t frame);
void shader_recomp(double ms);
Snapshot snapshot();
std::string format(const Snapshot&);
std::string summary();
void timestamp_read(uint64_t age);
void timestamp_write();
struct Counters { uint64_t gpu_submissions = 0, cpu_reads = 0, timestamp_writes = 0, query_reads = 0, minimum_query_age = UINT64_MAX; };
Counters counters();
}
