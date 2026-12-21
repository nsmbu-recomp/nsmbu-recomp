#pragma once
#include <algorithm>
#include <cstdint>

namespace vsync_pacing {

struct Clock {
    int64_t period;
    uint64_t perVsync;
    uint64_t index(int64_t t, int64_t shift) const { return t + shift <= 0 ? 0 : uint64_t(t + shift) * perVsync / uint64_t(period); }
    int64_t time(uint64_t tick, int64_t shift) const { return int64_t((tick * uint64_t(period) + perVsync - 1) / perVsync) - shift; }
    int64_t granule_ns(uint64_t granule) const { return int64_t(granule * uint64_t(period) / perVsync); }
};

inline uint64_t flip_executed(const Clock& c, int64_t& shift, uint64_t due, int64_t t, uint64_t granule) {
    const int64_t late = t - c.time(due, shift);
    if (late < c.period) return due;
    const uint64_t at = (c.index(t, shift) / granule + 1) * granule;
    shift += c.time(at, shift) - t;
    return at;
}

inline uint64_t slot_tick(const Clock& c, int64_t slot, int64_t shift, uint64_t granule) {
    const uint64_t tick = c.index(slot - 1, shift) + 1;
    return (tick + granule - 1) / granule * granule;
}

inline uint64_t step_due(const Clock& c, uint64_t due, int64_t slot, int64_t shift, uint64_t granule) {
    return slot < 0 ? due : std::max(due, slot_tick(c, slot, shift, granule));
}

inline int step_frames(const Clock& c, int64_t slot, int64_t step, int64_t shift, uint64_t granule) {
    const uint64_t a = slot_tick(c, slot, shift, granule), b = slot_tick(c, slot + step, shift, granule);
    return b > a ? int((b - a) / granule) : 1;
}

inline int64_t next_slot(int64_t slot, int64_t t, int64_t step, int64_t frame) {
    return t - slot < 2 * step ? slot + step : t + frame;
}

}
