#pragma once

#include "core/env.h"

#include <atomic>
#include <cstring>

// Extra nsmbu.log detail. Off until Settings → Debug → Logs, or an environment
// variable for that group, turns it on. The lines are frequent and the game runs slower.
namespace log_detail {

enum Category : int { kPerformance = 0, kGraphics = 1, kInput = 2, kAudio = 3, kStalls = 4, kCount = 5 };

inline const char* setting_key(Category c) {
    static const char* const keys[kCount] = {"logPerformance", "logGraphics", "logInput", "logAudio", "logStalls"};
    return keys[c];
}

inline const char* label(Category c) {
    static const char* const names[kCount] = {"Performance", "Graphics", "Input", "Audio", "Stalls"};
    return names[c];
}

inline std::atomic<bool>& chosen(Category c) {
    static std::atomic<bool> flags[kCount];
    return flags[c];
}

inline bool env_forced(Category c) {
    static const bool forced[kCount] = {
        env::VK_STATS() != nullptr ||
            (env::PROFILE() && std::strcmp(env::PROFILE(), "1") == 0) ||
            env::LOG_SLOW_SWAP.real_or(0) > 0,
        env::LOG_TEXCHECK() != nullptr || env::LOG_INVALIDATE() != nullptr || env::LOG_RESCALE() != nullptr,
        env::LOG_BUTTONS() != nullptr || env::GYRO_LOG() != nullptr || env::LOG_RUMBLE() != nullptr ||
            env::RUMBLE_LOG() != nullptr,
        env::TRACE_VOICE() != nullptr || env::VOICE_RATE() != nullptr || env::SOUND_TRACE() != nullptr,
        env::LOG_LONGWAIT() != nullptr || env::LOG_VSYNC() != nullptr,
    };
    return forced[c];
}

inline bool on(Category c) {
    return chosen(c).load(std::memory_order_relaxed) || env_forced(c);
}

inline void set_chosen(Category c, bool value) {
    chosen(c).store(value, std::memory_order_relaxed);
}

}
