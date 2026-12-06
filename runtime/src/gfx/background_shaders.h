// Settings > Graphics > "Shader compile" (both renderers): what a draw does when its shader or
// pipeline is still compiling.
//
// Off (the default): Vulkan waits for every compile, so every frame is complete (it repeats the last
//   finished picture meanwhile). Metal keeps its long-standing rule (metal_draw.mm): wait up to
//   NSMBU_COMPILE_WAIT_MS (default 25) per frame, then skip draws into targets redrawn every frame.
//   That knob is unchanged.
// Fast (NSMBU_BG_SHADERS=fast; not exact, like Cemu's async shader compile): a draw waits at most a
//   short budget per frame (NSMBU_BG_SHADER_WAIT_MS, default kDefaultWaitMs, shared by all draws of
//   the frame) and is then left out of this frame while the compile goes on in the background. It is
//   drawn normally once ready. The omission is logged.
//   Only what could change the game's behaviour or leave a lasting wrong picture keeps the exact wait
//   (classify): targets the CPU reads back, targets copied from now and then, and targets that are
//   new or drawn only now and then. Presentation and overlay never take this path.
//   The Wind Waker sun-depth rule (treat the main depth buffer as peeked before any peek) is not
//   applied. That exception stays in the Wind Waker tree.
//
// NSMBU targets the CPU reads back, kept on the exact wait for kQuietFrames after the read:
//   - Linear color render targets written to guest memory at GX2DrawDone
//     (write_back_linear_targets): one layer, a format the renderer can write back. The game reads
//     that memory (JPEG and similar pictures).
//   - The image write_back_linear_copy reads into guest memory after a GPU GX2CopySurface into a
//     linear destination.
//   - The 1280x720 main depth image when peek_z copies samples for the CPU.
// Copied targets: the GPU source of GX2CopySurface, when that copy is not every frame.
// One-off targets: a written target that is new or was not drawn in kRegularFrames consecutive frames.
//
// Saved as backgroundShaders ("0" or "fast"; never saved, and the removed level "safe", mean Off).
// NSMBU_BG_SHADERS=0|fast forces the level for that start (the setting is then not used; "safe" is
// read as 0, with a log line). A change applies at once: the choice is made per draw.
#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>

#include "core/env.h"

namespace gfx {
bool odin_take_must_wait(bool valid, bool first_frame, uint64_t last_frame, uint64_t frame, int* out);
void odin_compare_must_wait(bool valid, bool first_frame, uint64_t last_frame, uint64_t frame, int cxx);

// Every draw in a target's first frame must finish compiling: later draws may be
// the only opportunity to render into a target, even after an earlier draw ran.
struct TargetDrawHistory {
    bool valid = false;
    bool first_frame = false;
    uint64_t last_frame = 0;

    bool must_wait_cxx(uint64_t frame) const {
        if (!valid) return true;
        if (frame == last_frame) return first_frame;
        return frame < last_frame || frame - last_frame != 1;
    }
    bool must_wait(uint64_t frame) const {
        NSMBU_IF_ODIN(env::odin_bodies_on()) {
            int odin = 0;
            if (odin_take_must_wait(valid, first_frame, last_frame, frame, &odin))
                return odin != 0;
        }
        env::odin_only_note_fallback();
        const bool cxx = must_wait_cxx(frame);
        NSMBU_IF_ODIN(env::odin_compare_on())
            odin_compare_must_wait(valid, first_frame, last_frame, frame, cxx ? 1 : 0);
        return cxx;
    }
    void drawn(uint64_t frame) {
        first_frame = must_wait(frame);
        last_frame = frame;
        valid = true;
    }
};
}

namespace bgshaders {

constexpr const char* kSettingKey = "backgroundShaders";  // hostui setting: "0" (Off) or "fast"
constexpr double kDefaultWaitMs = 4.0;                     // Fast: the frame's wait budget

enum Level : uint8_t { kLevelOff, kLevelFast, kLevels };
const char* level_name(Level l);        // "off", "fast"
const char* level_value(Level l);       // what the setting saves: "0", "fast"
Level parse_level(const char* value);   // "fast" -> fast, anything else (missing, "0", "safe") off

const char* env_override();   // NSMBU_BG_SHADERS when set (it wins over the setting), else nullptr
Level level();                // in effect now: NSMBU_BG_SHADERS, else the setting (any thread)
bool odin_take_bg_enabled(uint8_t level, int* out);
void odin_compare_bg_enabled(uint8_t level, int cxx);
inline bool enabled() {
    const uint8_t now = uint8_t(level());
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = 0;
        if (odin_take_bg_enabled(now, &odin))
            return odin != 0;
    }
    env::odin_only_note_fallback();
    const bool cxx = now != kLevelOff;
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_bg_enabled(now, cxx ? 1 : 0);
    return cxx;
}
Level requested();            // the setting (what the Graphics tab shows when no override is set)
void set_level(Level l);      // the setting changed (any thread); applies to the next draw
void start(Level saved);      // start-up: the saved setting; logs the level
void ensure_started();        // first draw: saved Off, unless NSMBU_BG_SHADERS is set
double wait_budget_ms();      // NSMBU_BG_SHADER_WAIT_MS, else kDefaultWaitMs

// ---- which draws may be left out
// Why a draw keeps the exact wait (or kSkippable: it may be left out after the budget).
enum Verdict : uint8_t {
    kSkippable,
    kOff,           // the setting is Off
    kFirstFrame,    // a written target is new or drawn only now and then (never kRegularFrames frames
                    // in a row, and not drawn in the previous frame): a one-off result
    kReadBack,      // a written target was read by the CPU in the last kQuietFrames
    kCopied,        // a written target was copied from in the last kQuietFrames, but not every frame
    kVerdicts
};
const char* verdict_name(Verdict v);

constexpr uint64_t kQuietFrames = 120;  // how long a readback or an occasional copy keeps a target exact
constexpr uint64_t kRegularFrames = 3;  // drawn in this many consecutive frames = redrawn regularly
// A wait shorter than this does not use the frame's budget: a pipeline found in the driver's cache
// (a warm cache) is ready in well under a millisecond, so warm frames behave as with the option off.
constexpr uint64_t kFastWaitNs = 1000000;

// What the tracker knows about one written target (colour, or depth/stencil).
struct TargetFacts {
    bool redrawn = false;     // drawn in the previous frame too (not its first frame: TargetDrawHistory)
    bool regular = false;     // was drawn in kRegularFrames consecutive frames at some time
    bool readBack = false;    // read by the CPU in the last kQuietFrames
    bool peeked = false;      // depth-peeked in the last kQuietFrames (Wind Waker sun check; NSMBU does not set this ahead of a read)
    bool copiedOccasionally = false;  // copied from in the last kQuietFrames, without a copy every frame
};
// Pure rule (unit tested). colors: the written colour targets (write mask not zero); depth: the depth
// target when the draw writes depth or stencil, else nullptr. Fast: a draw may be left out unless a
// target it writes is read back by the CPU, copied from now and then, or new / drawn only now and then.
Verdict classify(Level level, const TargetFacts* colors, int colorCount, const TargetFacts* depth);

// Per guest surface address: what the game did with it, by frame. Render thread only.
bool odin_take_left_out(bool present, uint64_t left, uint64_t frame, int* out);
void odin_compare_left_out(bool present, uint64_t left, uint64_t frame, int cxx);

class Tracker {
public:
    void drawn(uint32_t addr, uint64_t frame);
    // a copy from the target; true when a draw into it was left out in this frame (counted)
    bool copied(uint32_t addr, uint64_t frame);
    void left_out(uint32_t addr, uint64_t frame) { use_[addr].leftOut = frame; }
    bool left_out_in_cxx(uint32_t addr, uint64_t frame) const {
        auto it = use_.find(addr);
        return it != use_.end() && it->second.leftOut == frame;
    }
    bool left_out_in(uint32_t addr, uint64_t frame) const {
        auto it = use_.find(addr);
        const bool present = it != use_.end();
        const uint64_t left = present ? it->second.leftOut : 0;
        NSMBU_IF_ODIN(env::odin_bodies_on()) {
            int odin = 0;
            if (odin_take_left_out(present, left, frame, &odin))
                return odin != 0;
        }
        env::odin_only_note_fallback();
        const bool cxx = left_out_in_cxx(addr, frame);
        NSMBU_IF_ODIN(env::odin_compare_on())
            odin_compare_left_out(present, left, frame, cxx ? 1 : 0);
        return cxx;
    }
    void read_back(uint32_t addr, uint64_t frame) { use_[addr].readBack = frame; }
    void peeked(uint32_t addr, uint64_t frame) { use_[addr].peeked = frame; }
    TargetFacts facts(uint32_t addr, uint64_t frame) const;
    TargetFacts facts_cxx(uint32_t addr, uint64_t frame) const;
    // save state loaded: surfaces were forgotten. What each frame did is dropped; which targets the
    // game redraws regularly is kept.
    void forget();
    size_t size() const { return use_.size(); }
private:
    static constexpr uint64_t kNever = ~uint64_t{0};
    struct Use {
        gfx::TargetDrawHistory history;
        uint64_t readBack = kNever, peeked = kNever, leftOut = kNever;
        uint64_t copied = kNever, copyRunStart = kNever;
        uint64_t drawRunStart = kNever;
        bool regular = false;
    };
    std::unordered_map<uint32_t, Use> use_;
};
Tracker& tracker();

// ---- the frame's wait budget and the counters
uint64_t budget_left_ns(uint64_t frame);
void spent(uint64_t frame, uint64_t ns, bool ranOut);
void skipped(uint64_t frame);          // a draw was left out
void note_omitted(uint64_t frame);     // skipped, and a log line (empty-cache first visit)
void exact(Verdict v);                 // a draw with a compile pending kept the exact wait (v: why)
bool skipped_in_frame(uint64_t frame); // a draw was left out in this frame
void log_frame_omissions(uint64_t frame);  // the report line, when this frame left a draw out
void peek_withheld();
struct Counters {
    uint64_t skipped = 0, skipFrames = 0, budgetWaits = 0, budgetRanOut = 0, budgetWaitNs = 0, peeksWithheld = 0;
    uint64_t copiesAfterSkip = 0;
    uint64_t exact[kVerdicts] = {};
};
Counters counters();
std::string report_line();
void reset_counters();

}  // namespace bgshaders
