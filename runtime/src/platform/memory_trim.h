// SPDX-License-Identifier: MPL-2.0
// Low memory (Android). Any thread may request a trim. The render thread takes the strongest
// request once per frame and frees CPU-written guest-size color images that can be uploaded again.
// MemoryPressure.java sends the Android trim level and, while the game is in front, the free-memory
// headroom. The level map lives here so one host test covers it.
#pragma once
#include <atomic>
#include <cstdint>

namespace memory_trim {

enum Level : int { kNone = 0, kLight = 1, kFull = 2 };

// ComponentCallbacks2.TRIM_MEMORY_* (Android 14 no longer sends the running levels).
constexpr int kRunningModerate = 5;
constexpr int kRunningLow = 10;
constexpr int kUiHidden = 20;
constexpr int kBackground = 40;
constexpr int kSourceCheck = -1;  // a trim from the free-memory check, not an Android level
constexpr long long kMarginBytes = 256LL << 20;
constexpr long long kCheckTrimIntervalMs = 30000;

inline std::atomic<int> g_requested{kNone};
inline std::atomic<int> g_source{0};

inline void request(Level level, int source) {
    int current = g_requested.load(std::memory_order_relaxed);
    while (level > current && !g_requested.compare_exchange_weak(current, level, std::memory_order_acq_rel)) {}
    if (level >= current) g_source.store(source, std::memory_order_relaxed);
}

inline Level take(int& source) {
    const int level = g_requested.exchange(kNone, std::memory_order_acq_rel);
    source = g_source.load(std::memory_order_relaxed);
    return Level(level);
}

// Light frees images idle for this many frames. Full keeps only the last few frames.
constexpr unsigned kLightIdleFrames = 600;
constexpr unsigned kFullIdleFrames = 3;

inline std::atomic<int> g_headroom_mb{-1};

inline void set_headroom(int headroomMb) {
    g_headroom_mb.store(headroomMb < 0 ? -1 : headroomMb, std::memory_order_relaxed);
}
// -1: unknown (every desktop run, or no figure yet). An unknown headroom never refuses a save.
inline int headroom_mb() { return g_headroom_mb.load(std::memory_order_relaxed); }

constexpr int kSaveMinHeadroomMb = 96;
inline bool save_refused(int headroomMb, int minimumMb) { return headroomMb >= 0 && headroomMb < minimumMb; }

// Light at running-moderate and UI-hidden. Full at running-low (and running-critical) and the background levels.
inline Level level_for(int trimLevel) {
    if (trimLevel >= kBackground) return kFull;
    if (trimLevel >= kUiHidden) return kLight;
    if (trimLevel >= kRunningLow) return kFull;
    if (trimLevel >= kRunningModerate) return kLight;
    return kNone;
}

inline bool low(bool systemLow, long long availBytes, long long thresholdBytes) {
    return systemLow || (availBytes > 0 && availBytes < thresholdBytes + kMarginBytes);
}

inline int headroom_of(long long availBytes, long long thresholdBytes) {
    if (availBytes <= 0 || thresholdBytes < 0) return -1;
    long long mb = (availBytes - thresholdBytes) >> 20;
    if (mb < 0) mb = 0;
    if (mb > 0x7fffffffLL) mb = 0x7fffffffLL;
    return int(mb);
}

struct Spacing {
    long long last = 0;
    bool any = false;
    bool allow(long long now) {
        if (any && now - last < kCheckTrimIntervalMs) return false;
        any = true;
        last = now;
        return true;
    }
};

inline void note_android_trim(int androidLevel) {
    const Level level = level_for(androidLevel);
    if (level != kNone) request(level, androidLevel);
}

// Records headroom. When memory is low, requests one full trim per interval.
inline void note_memory(bool systemLow, long long availBytes, long long thresholdBytes, long long nowMs, Spacing& spacing) {
    set_headroom(headroom_of(availBytes, thresholdBytes));
    if (low(systemLow, availBytes, thresholdBytes) && spacing.allow(nowMs))
        request(kFull, kSourceCheck);
}

}  // namespace memory_trim
