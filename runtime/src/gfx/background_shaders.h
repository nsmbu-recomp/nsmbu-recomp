





























#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>

namespace gfx {


struct TargetDrawHistory {
    bool valid = false;
    bool first_frame = false;
    uint64_t last_frame = 0;

    bool must_wait(uint64_t frame) const {
        if (!valid) return true;
        if (frame == last_frame) return first_frame;
        return frame < last_frame || frame - last_frame != 1;
    }
    void drawn(uint64_t frame) {
        first_frame = must_wait(frame);
        last_frame = frame;
        valid = true;
    }
};
}

namespace bgshaders {

constexpr const char* kSettingKey = "backgroundShaders";
constexpr double kDefaultWaitMs = 4.0;

enum Level : uint8_t { kLevelOff, kLevelFast, kLevels };
const char* level_name(Level l);
const char* level_value(Level l);
Level parse_level(const char* value);

const char* env_override();
Level level();
inline bool enabled() { return level() != kLevelOff; }
Level requested();
void set_level(Level l);
void start(Level saved);
void ensure_started();
double wait_budget_ms();



enum Verdict : uint8_t {
    kSkippable,
    kOff,
    kFirstFrame,

    kReadBack,
    kCopied,
    kVerdicts
};
const char* verdict_name(Verdict v);

constexpr uint64_t kQuietFrames = 120;
constexpr uint64_t kRegularFrames = 3;


constexpr uint64_t kFastWaitNs = 1000000;


struct TargetFacts {
    bool redrawn = false;
    bool regular = false;
    bool readBack = false;
    bool peeked = false;
    bool copiedOccasionally = false;
};



Verdict classify(Level level, const TargetFacts* colors, int colorCount, const TargetFacts* depth);


class Tracker {
public:
    void drawn(uint32_t addr, uint64_t frame);

    bool copied(uint32_t addr, uint64_t frame);
    void left_out(uint32_t addr, uint64_t frame) { use_[addr].leftOut = frame; }
    bool left_out_in(uint32_t addr, uint64_t frame) const {
        auto it = use_.find(addr);
        return it != use_.end() && it->second.leftOut == frame;
    }
    void read_back(uint32_t addr, uint64_t frame) { use_[addr].readBack = frame; }
    void peeked(uint32_t addr, uint64_t frame) { use_[addr].peeked = frame; }
    TargetFacts facts(uint32_t addr, uint64_t frame) const;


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


uint64_t budget_left_ns(uint64_t frame);
void spent(uint64_t frame, uint64_t ns, bool ranOut);
void skipped(uint64_t frame);
void note_omitted(uint64_t frame);
void exact(Verdict v);
bool skipped_in_frame(uint64_t frame);
void log_frame_omissions(uint64_t frame);
void peek_withheld();
struct Counters {
    uint64_t skipped = 0, skipFrames = 0, budgetWaits = 0, budgetRanOut = 0, budgetWaitNs = 0, peeksWithheld = 0;
    uint64_t copiesAfterSkip = 0;
    uint64_t exact[kVerdicts] = {};
};
Counters counters();
std::string report_line();
void reset_counters();

}
