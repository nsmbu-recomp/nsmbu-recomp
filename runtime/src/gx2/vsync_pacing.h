// Virtual vsync flip timing without game state. gx2_core.cpp uses it.
// A frame that is ready on time flips on its tick. A frame that is ready after that tick flips then:
// lateness under one 59.94 Hz vsync keeps the grid, and more lateness moves the grid to that flip.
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

// A flip executes at time t (ready, and its due tick has come: t >= time(due)). Returns the tick
// it counts as executed on and updates shift. Less than one 59.94 Hz vsync late keeps the grid
// (due). Later moves the grid so t is a granule boundary.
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

// Two steps late or more starts a new schedule one frame after the flip. Less than that keeps
// the next slot one step after this one.
inline int64_t next_slot(int64_t slot, int64_t t, int64_t step, int64_t frame) {
    return t - slot < 2 * step ? slot + step : t + frame;
}

}
