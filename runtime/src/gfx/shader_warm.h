#pragma once

#include "core/env.h"

#include <cstdint>
#include <cstring>

namespace render {

// How long the scene must go without a new shader before the count is fixed.
constexpr int64_t kShaderWarmDiscoverMs = 1500;
// No shader requested: leave the step instead of waiting on a silent game.
constexpr int64_t kShaderWarmEmptyMs = 90000;
// The count is fixed and compiles have stopped: leave with the shaders that finished.
constexpr int64_t kShaderWarmStallMs = 60000;
// After the last shader is ready, keep drawing briefly so pipelines can be saved.
constexpr int64_t kShaderWarmTailMs = 2000;
constexpr int64_t kShaderWarmCapMs = 15 * 60 * 1000;

struct ShaderWarmView {
    uint64_t seen = 0;
    uint64_t done = 0;
    bool compiling = false;
    bool stop = false;
    // True after the scene count has already been fixed. Later shaders update the total.
    bool count_locked = false;
    int64_t elapsed_ms = 0;
    int64_t seen_stable_ms = 0;
    int64_t done_stable_ms = 0;
};

struct ShaderWarmDecision {
    uint64_t done = 0;
    uint64_t total = 0;
    bool finished = false;
    // True once the count is fixed. The caller starts the compiles that were held back.
    bool release = false;
    // nullptr: the caller prints "done of total shaders".
    const char* detail = "Counting shaders";
};

// The scene's shader count is fixed once `seen` stops growing. `release` then
// starts those compiles, and later progress uses that total. A stop, a stall,
// an empty run, or the time limit ends the step.
// ShaderWarm.finished in the Android app matches these detail strings.
inline ShaderWarmDecision decide_shader_warm(const ShaderWarmView& v) {
    ShaderWarmDecision d;
    const uint64_t seen = v.seen;
    const uint64_t done = v.done > seen ? seen : v.done;
    d.done = done;
    auto finish = [&](const char* detail) {
        d.total = seen;
        d.finished = true;
        d.detail = detail;
        return d;
    };
    if (v.stop) return finish("Stopped");
    if (v.elapsed_ms >= kShaderWarmCapMs) return finish("Stopped after the time limit");
    const bool known = v.count_locked || (seen > 0 && v.seen_stable_ms >= kShaderWarmDiscoverMs);
    if (!known) {
        if (seen == 0 && v.elapsed_ms >= kShaderWarmEmptyMs) {
            d.detail = "No shaders to compile";
            d.finished = true;
            return d;
        }
        d.detail = "Counting shaders";
        return d;
    }
    d.total = seen;
    d.release = true;
    if (done >= seen && !v.compiling && v.done_stable_ms >= kShaderWarmTailMs)
        return finish("Shaders compiled");
    if (done < seen && v.done_stable_ms >= kShaderWarmStallMs)
        return finish("Some shaders are still not compiled");
    d.detail = nullptr;
    return d;
}

inline bool shader_warm_active() {
    const char* spec = env::SHADER_WARM();
    return spec && *spec && std::strcmp(spec, "0") != 0;
}

}
