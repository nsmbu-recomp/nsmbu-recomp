#pragma once
#include <algorithm>
#include <cstdint>

namespace gfxvk {
struct ShaderPresentGate {
    uint64_t frame = ~uint64_t{0};
    int64_t nextNs = 0;
    static int64_t period_or(int64_t periodNs) {
        return periodNs < 1000000 ? 16666667 : periodNs;
    }
    bool due(uint64_t frameNow, int64_t nowNs, int64_t periodNs) {
        periodNs = period_or(periodNs);
        if (frame != frameNow) {
            frame = frameNow;
            nextNs = std::max(nextNs, nowNs + periodNs);
        }
        return nowNs >= nextNs;
    }
    void presented(int64_t nowNs, int64_t periodNs) { nextNs = nowNs + period_or(periodNs); }
    void missed(int64_t nowNs) { nextNs = nowNs + 2000000; }
};
}
