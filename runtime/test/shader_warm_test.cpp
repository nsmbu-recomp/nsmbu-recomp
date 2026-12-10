#include "gfx/shader_warm.h"

#include <cassert>
#include <cstdio>
#include <cstring>

static render::ShaderWarmView view(uint64_t seen, uint64_t done, int64_t elapsed, int64_t seen_stable,
                                   int64_t done_stable, bool compiling = false, bool stop = false,
                                   bool count_locked = false) {
    render::ShaderWarmView v;
    v.seen = seen;
    v.done = done;
    v.elapsed_ms = elapsed;
    v.seen_stable_ms = seen_stable;
    v.done_stable_ms = done_stable;
    v.compiling = compiling;
    v.stop = stop;
    v.count_locked = count_locked;
    return v;
}

static void expect_detail(const render::ShaderWarmDecision& d, const char* detail) {
    assert(d.detail != nullptr);
    assert(std::strcmp(d.detail, detail) == 0);
}

int main() {
    using render::decide_shader_warm;
    using render::kShaderWarmCapMs;
    using render::kShaderWarmDiscoverMs;
    using render::kShaderWarmEmptyMs;
    using render::kShaderWarmStallMs;
    using render::kShaderWarmTailMs;

    auto counting = decide_shader_warm(view(0, 0, 1000, 1000, 1000));
    assert(!counting.finished);
    assert(counting.total == 0);
    assert(!counting.release);
    expect_detail(counting, "Counting shaders");

    auto early = decide_shader_warm(view(40, 3, 500, kShaderWarmDiscoverMs - 1, 100));
    assert(!early.finished);
    assert(early.total == 0);
    assert(!early.release);
    expect_detail(early, "Counting shaders");

    auto planned = decide_shader_warm(view(40, 3, 4000, kShaderWarmDiscoverMs, 100, true));
    assert(!planned.finished);
    assert(planned.total == 40);
    assert(planned.done == 3);
    assert(planned.release);
    assert(planned.detail == nullptr);

    auto late = decide_shader_warm(view(41, 3, 5000, 0, 100, true, false, true));
    assert(!late.finished);
    assert(late.total == 41);
    assert(late.done == 3);
    assert(late.release);
    assert(late.detail == nullptr);

    auto tail = decide_shader_warm(view(40, 40, 5000, kShaderWarmDiscoverMs, kShaderWarmTailMs - 1));
    assert(!tail.finished);
    assert(tail.total == 40);

    auto done = decide_shader_warm(view(40, 40, 8000, kShaderWarmDiscoverMs, kShaderWarmTailMs));
    assert(done.finished);
    assert(done.total == 40);
    assert(done.done == 40);
    expect_detail(done, "Shaders compiled");

    auto still = decide_shader_warm(view(40, 40, 8000, kShaderWarmDiscoverMs, kShaderWarmTailMs, true));
    assert(!still.finished);
    assert(still.total == 40);

    auto stall = decide_shader_warm(view(40, 10, 70000, kShaderWarmStallMs, kShaderWarmStallMs, true));
    assert(stall.finished);
    assert(stall.done == 10);
    assert(stall.total == 40);
    expect_detail(stall, "Some shaders are still not compiled");

    auto empty = decide_shader_warm(view(0, 0, kShaderWarmEmptyMs, kShaderWarmEmptyMs, kShaderWarmEmptyMs));
    assert(empty.finished);
    assert(empty.total == 0);
    expect_detail(empty, "No shaders to compile");

    auto stopped = decide_shader_warm(view(12, 4, 100, 0, 0, true, true));
    assert(stopped.finished);
    assert(stopped.done == 4);
    assert(stopped.total == 12);
    expect_detail(stopped, "Stopped");

    auto capped = decide_shader_warm(view(8, 1, kShaderWarmCapMs, 0, 0, true));
    assert(capped.finished);
    assert(capped.total == 8);

    auto clamped = decide_shader_warm(view(5, 9, 3000, kShaderWarmDiscoverMs, kShaderWarmTailMs));
    assert(clamped.done == 5);
    assert(clamped.finished);

    std::puts("shader_warm_test ok");
    return 0;
}
