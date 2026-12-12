#pragma once
// A GPU named by the player setting or NSMBU_VK_GPU that cannot show the picture must not fail
// every start. dedicated, discrete, integrated, and an empty setting stay automatic and are not
// armed. backend.cpp passes only a named identity as StartInput.saved.
//
// Before the first picture, a lost surface (or the same class of present error) is retried once
// with a new surface. When that fails too, the saved GPU is cleared, the game restarts, and the
// next start shows the notice once. Windows and iOS cannot restart, so they show the notice and stop.
// A start that dies before any picture does not keep that GPU.
//
// Settings keys, next to gpu: gpuStarting, gpuFailed.
// NSMBU_VK_GPU_FAILED is set only for the game's own relaunch.
//
// Pure decisions, without Vulkan or SDL (runtime/test/gpu_start_guard_test.cpp).
#include <cstdint>
#include <string>

namespace gfxvk::gpu_guard {

inline constexpr const char* kStartingKey = "gpuStarting";
inline constexpr const char* kFailedKey = "gpuFailed";
inline constexpr const char* kRelaunchEnv = "NSMBU_VK_GPU_FAILED";
inline constexpr const char* kTestLossEnv = "NSMBU_TEST_GPU_SURFACE_LOSS";
inline constexpr const char* kNotice =
    "Your chosen GPU couldn't show the picture, so the game is using the automatic choice again.";
inline constexpr const char* kNoticeUnfinished =
    "Your chosen GPU didn't show a picture at the last start, so the game is using the automatic choice again.";

struct StartInput {
    std::string saved;           // a named GPU ("": automatic)
    std::string starting;        // gpuStarting
    std::string failed;          // gpuFailed
    std::string relaunchFailed;  // NSMBU_VK_GPU_FAILED
};
struct StartPlan {
    std::string use;             // the GPU for this start ("": automatic)
    bool resetSetting = false;   // save the player GPU setting as automatic
    bool clearFailed = false;    // gpuFailed -> ""
    bool clearStarting = false;  // gpuStarting -> "" (unless this start writes it again)
    std::string notice;          // once, for the player ("": none)
    std::string reason;          // for the log
};

inline StartPlan plan_start(const StartInput& in) {
    StartPlan p;
    p.use = in.saved;
    if (!in.failed.empty()) {
        p.clearFailed = true;
        p.notice = kNotice;
        p.reason = "the chosen GPU (" + in.failed + ") could not show the picture at the last start";
    }
    if (!in.saved.empty() && in.relaunchFailed == in.saved) {
        p.use.clear();
        p.resetSetting = true;
        p.notice = kNotice;
        p.reason = "the chosen GPU (" + in.saved + ") could not show the picture before this restart";
    } else if (!in.saved.empty() && in.starting == in.saved) {
        p.use.clear();
        p.resetSetting = true;
        if (p.notice.empty()) p.notice = kNoticeUnfinished;
        p.reason = "the last start with the chosen GPU (" + in.saved + ") ended before it showed a picture";
    }
    p.clearStarting = !in.starting.empty();
    return p;
}

struct FirstPicture {
    bool armed = false;
    bool retried[2] = {};
    bool fallingBack = false;
};
enum class FailureAction {
    Report,
    Retry,
    FallBack,
    Wait,
};
// `surfaceClass`: a lost surface, an incompatible display, a window in use, or an initialization error.
// `presented`: pictures presented so far.
inline FailureAction on_failure(FirstPicture& g, int screen, bool surfaceClass, uint64_t presented) {
    if (g.fallingBack) return FailureAction::Wait;
    if (!g.armed || !surfaceClass || presented) return FailureAction::Report;
    if (screen < 0 || screen > 1) screen = 0;
    if (!g.retried[screen]) {
        g.retried[screen] = true;
        return FailureAction::Retry;
    }
    g.fallingBack = true;
    return FailureAction::FallBack;
}

}  // namespace gfxvk::gpu_guard
