#pragma once

#include "core/env.h"

#include <cstdint>
#include <cstring>

namespace render {

constexpr int64_t kShaderWarmDiscoverMs = 1500;
constexpr int64_t kShaderWarmEmptyMs = 90000;
constexpr int64_t kShaderWarmStallMs = 60000;
constexpr int64_t kShaderWarmTailMs = 2000;
constexpr int64_t kShaderWarmCapMs = 15 * 60 * 1000;

struct ShaderWarmView {
    uint64_t seen = 0;
    uint64_t done = 0;
    bool compiling = false;
    bool stop = false;
    bool count_locked = false;
    int64_t elapsed_ms = 0;
    int64_t seen_stable_ms = 0;
    int64_t done_stable_ms = 0;
};

struct ShaderWarmDecision {
    uint64_t done = 0;
    uint64_t total = 0;
    bool finished = false;
    bool release = false;
    const char* detail = "Counting shaders";
};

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
