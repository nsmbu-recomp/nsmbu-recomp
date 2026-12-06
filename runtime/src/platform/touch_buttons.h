#pragma once
#include <atomic>
#include <chrono>
#include <cstdint>

#include "core/env.h"

namespace touch_buttons {
enum Mode { Automatic, AlwaysShow, Hide };
bool odin_take_touch_visible(int mode, bool controller, bool revealed, int* out);
void odin_compare_touch_visible(int mode, bool controller, bool revealed, int cxx);

inline bool visible_cxx(int mode, bool controller, bool revealed) {
    return revealed || mode == AlwaysShow || (mode == Automatic && !controller);
}

inline bool visible(int mode, bool controller, bool revealed) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = 0;
        if (odin_take_touch_visible(mode, controller, revealed, &odin))
            return odin != 0;
    }
    env::odin_only_note_fallback();
    const bool cxx = visible_cxx(mode, controller, revealed);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_touch_visible(mode, controller, revealed, cxx ? 1 : 0);
    return cxx;
}

inline std::atomic<int> mode{Automatic};
inline std::atomic<bool> controller{false}, controls{true};
inline std::atomic<int64_t> reveal_until{0};

inline int64_t now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline bool visible_now() { return visible(mode, controller, now_ms() < reveal_until); }
inline void reveal() { reveal_until = now_ms() + 5000; }
}
