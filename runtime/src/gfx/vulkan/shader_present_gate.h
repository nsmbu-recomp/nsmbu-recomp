#pragma once
#include "core/env.h"
#include <algorithm>
#include <cstdint>

namespace gfxvk {
bool odin_take_period_or(int64_t periodNs, int64_t* out);
void odin_compare_period_or(int64_t periodNs, int64_t cxx);
bool odin_take_due(uint64_t frame, int64_t nextNs, uint64_t frameNow, int64_t nowNs, int64_t periodNs, uint64_t* out_frame, int64_t* out_next, bool* out_due);
void odin_compare_due(uint64_t frame, int64_t nextNs, uint64_t frameNow, int64_t nowNs, int64_t periodNs, bool cxx_due, uint64_t cxx_frame, int64_t cxx_next);
bool odin_take_presented(int64_t nowNs, int64_t periodNs, int64_t* out_next);
void odin_compare_presented(int64_t nowNs, int64_t periodNs, int64_t cxx_next);
bool odin_take_missed(int64_t nowNs, int64_t* out_next);
void odin_compare_missed(int64_t nowNs, int64_t cxx_next);
// When a shader or pipeline compile starts, wait one display period before repeating the last
// finished picture. A short compile then adds no extra present. Later repeats in that same frame
// stay on the display period.
struct ShaderPresentGate {
    uint64_t frame = ~uint64_t{0};
    int64_t nextNs = 0;
    static int64_t period_or_cxx(int64_t periodNs) { return periodNs < 1000000 ? 16666667 : periodNs; }
    static int64_t period_or(int64_t periodNs) {
        NSMBU_IF_ODIN(env::odin_bodies_on()) {
            int64_t odin = 0;
            if (odin_take_period_or(periodNs, &odin))
                return odin;
        }
        env::odin_only_note_fallback();
        const int64_t cxx = period_or_cxx(periodNs);
        NSMBU_IF_ODIN(env::odin_compare_on())
            odin_compare_period_or(periodNs, cxx);
        return cxx;
    }
    bool due_cxx(uint64_t frameNow, int64_t nowNs, int64_t periodNs) {
        periodNs = period_or_cxx(periodNs);
        if (frame != frameNow) {
            frame = frameNow;
            nextNs = std::max(nextNs, nowNs + periodNs);
        }
        return nowNs >= nextNs;
    }
    bool due(uint64_t frameNow, int64_t nowNs, int64_t periodNs) {
        const uint64_t savedFrame = frame;
        const int64_t savedNextNs = nextNs;
        NSMBU_IF_ODIN(env::odin_bodies_on()) {
            bool odinDue = false;
            uint64_t odinFrame = 0;
            int64_t odinNextNs = 0;
            if (odin_take_due(savedFrame, savedNextNs, frameNow, nowNs, periodNs, &odinFrame, &odinNextNs, &odinDue)) {
                frame = odinFrame;
                nextNs = odinNextNs;
                return odinDue;
            }
        }
        env::odin_only_note_fallback();
        const bool cxxDue = due_cxx(frameNow, nowNs, periodNs);
        NSMBU_IF_ODIN(env::odin_compare_on())
            odin_compare_due(savedFrame, savedNextNs, frameNow, nowNs, periodNs, cxxDue, frame, nextNs);
        return cxxDue;
    }
    void presented_cxx(int64_t nowNs, int64_t periodNs) { nextNs = nowNs + period_or_cxx(periodNs); }
    void presented(int64_t nowNs, int64_t periodNs) {
        NSMBU_IF_ODIN(env::odin_bodies_on()) {
            int64_t odinNext = 0;
            if (odin_take_presented(nowNs, periodNs, &odinNext)) {
                nextNs = odinNext;
                return;
            }
        }
        env::odin_only_note_fallback();
        presented_cxx(nowNs, periodNs);
        NSMBU_IF_ODIN(env::odin_compare_on())
            odin_compare_presented(nowNs, periodNs, nextNs);
    }
    void missed_cxx(int64_t nowNs) { nextNs = nowNs + 2000000; }
    void missed(int64_t nowNs) {
        NSMBU_IF_ODIN(env::odin_bodies_on()) {
            int64_t odinNext = 0;
            if (odin_take_missed(nowNs, &odinNext)) {
                nextNs = odinNext;
                return;
            }
        }
        env::odin_only_note_fallback();
        missed_cxx(nowNs);
        NSMBU_IF_ODIN(env::odin_compare_on())
            odin_compare_missed(nowNs, nextNs);
    }
};
}