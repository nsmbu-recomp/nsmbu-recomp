// Shader compile (background_shaders.h): which draws Fast may leave out while their shaders compile
// (classify, Tracker), the setting (Off by default, switched at once, NSMBU_BG_SHADERS wins, the
// removed "safe" reads as Off), the 4 ms wait budget, and the log line for an omitted draw.
// Run as: background_shaders_test (setting), ... env-fast, ... env-off, ... env-safe, ... budget.
#include "core/env.h"
#include "gfx/background_shaders.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static void set_env(const char* key, const char* value) {
    if (value) setenv(key, value, 1);
    else unsetenv(key);
}

static std::vector<std::string> logs;
void log_msg(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    logs.push_back(buf);
}
static bool logged(const char* text) {
    for (const auto& l : logs)
        if (l.find(text) != std::string::npos) return true;
    return false;
}
static bool has(const std::string& s, const char* text) { return s.find(text) != std::string::npos; }

using namespace bgshaders;

static void test_classify() {
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());
    TargetFacts color, depth, texture, shadow;
    color.redrawn = color.regular = true;
    depth.redrawn = depth.regular = true;
    texture.redrawn = texture.regular = true;
    shadow = texture;
    assert(classify(kLevelOff, &color, 1, &depth) == kOff);
    assert(classify(kLevelFast, &color, 1, &depth) == kSkippable);
    assert(classify(kLevelFast, &color, 1, nullptr) == kSkippable);
    assert(classify(kLevelFast, &texture, 1, nullptr) == kSkippable);
    assert(classify(kLevelFast, nullptr, 0, &shadow) == kSkippable);
    TargetFacts mrt[2] = {color, texture};
    assert(classify(kLevelFast, mrt, 2, &depth) == kSkippable);
    // A depth fact marked peeked stays exact. NSMBU does not set that ahead of a CPU read.
    TargetFacts peeked = depth;
    peeked.peeked = true;
    assert(classify(kLevelFast, &color, 1, &peeked) == kReadBack);
    assert(classify(kLevelFast, &color, 1, nullptr) == kSkippable);
    TargetFacts afterLoad = color;
    afterLoad.redrawn = false;
    assert(classify(kLevelFast, &afterLoad, 1, &depth) == kSkippable);
    TargetFacts oneOff = texture;
    oneOff.redrawn = oneOff.regular = false;
    assert(classify(kLevelFast, &oneOff, 1, nullptr) == kFirstFrame);
    assert(classify(kLevelFast, nullptr, 0, &oneOff) == kFirstFrame);
    TargetFacts mixed[2] = {color, oneOff};
    assert(classify(kLevelFast, mixed, 2, &depth) == kFirstFrame);
    TargetFacts drawnLastFrame = oneOff;
    drawnLastFrame.redrawn = true;
    assert(classify(kLevelFast, &drawnLastFrame, 1, nullptr) == kSkippable);
    TargetFacts read = texture;
    read.readBack = true;
    assert(classify(kLevelFast, &read, 1, nullptr) == kReadBack);
    TargetFacts readDepth = depth;
    readDepth.readBack = true;
    assert(classify(kLevelFast, nullptr, 0, &readDepth) == kReadBack);
    TargetFacts copied = color;
    copied.copiedOccasionally = true;
    assert(classify(kLevelFast, &copied, 1, &depth) == kCopied);
    TargetFacts copiedDepth = depth;
    copiedDepth.copiedOccasionally = true;
    assert(classify(kLevelFast, &color, 1, &copiedDepth) == kCopied);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    assert(classify(kLevelOff, &color, 1, &depth) == kOff);
    assert(classify(kLevelFast, &color, 1, &depth) == kSkippable);
    assert(classify(kLevelFast, &oneOff, 1, nullptr) == kFirstFrame);
    assert(classify(kLevelFast, &read, 1, nullptr) == kReadBack);
    assert(classify(kLevelFast, &copied, 1, &depth) == kCopied);
    assert(classify(kLevelFast, mixed, 2, &depth) == kFirstFrame);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(classify(kLevelFast, &color, 1, &depth) == kSkippable);
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    for (int v = 0; v < kVerdicts; v++) assert(strcmp(verdict_name(Verdict(v)), "?") != 0);
}

static void test_tracker() {
    Tracker t;
    const uint32_t scene = 0x10000000, photo = 0x30000000, linear = 0x40000000, every = 0x50000000;
    TargetFacts f = t.facts(scene, 10);
    assert(!f.redrawn && !f.regular && !f.readBack && !f.peeked && !f.copiedOccasionally);
    t.drawn(scene, 1);
    t.drawn(scene, 2);
    assert(t.facts(scene, 3).redrawn && !t.facts(scene, 3).regular);
    t.drawn(scene, 3);
    t.drawn(scene, 3);
    assert(t.facts(scene, 4).regular && t.facts(scene, 4).redrawn);
    assert(!t.facts(scene, 6).redrawn && t.facts(scene, 6).regular);
    for (uint64_t frame = 10; frame < 30; frame += 2) t.drawn(every, frame);
    assert(!t.facts(every, 31).regular);
    for (uint64_t frame = 20; frame < 24; frame++) {
        t.drawn(scene, frame);
        assert(!t.copied(scene, frame));
    }
    f = t.facts(scene, 24);
    assert(f.redrawn && !f.copiedOccasionally);
    for (uint64_t frame = 30; frame < 40; frame++) t.drawn(photo, frame);
    t.copied(photo, 39);
    for (uint64_t frame = 40; frame < 39 + kQuietFrames; frame++) {
        t.drawn(photo, frame);
        assert(t.facts(photo, frame + 1).copiedOccasionally);
    }
    assert(!t.facts(photo, 40 + kQuietFrames).copiedOccasionally);
    t.copied(photo, 300);
    assert(t.facts(photo, 301).copiedOccasionally);
    reset_counters();
    t.left_out(photo, 302);
    assert(t.left_out_in(photo, 302) && !t.left_out_in(photo, 303) && !t.left_out_in(linear, 302));
    assert(t.copied(photo, 302));
    assert(counters().copiesAfterSkip == 1);
    assert(!t.copied(photo, 303));
    t.drawn(linear, 50);
    t.read_back(linear, 50);
    assert(t.facts(linear, 51).readBack && t.facts(linear, 50 + kQuietFrames).readBack);
    assert(!t.facts(linear, 51 + kQuietFrames).readBack);
    t.peeked(scene, 60);
    assert(t.facts(scene, 61).peeked && !t.facts(scene, 61 + kQuietFrames).peeked);
    t.peeked(scene, 400);
    t.forget();
    f = t.facts(scene, 500);
    assert(f.regular && !f.redrawn && !f.peeked);
    assert(!t.facts(linear, 51).readBack && !t.facts(every, 31).redrawn);
    TargetFacts picture = f;
    assert(classify(kLevelFast, &picture, 1, nullptr) == kSkippable);
    const uint32_t seen[] = {scene, photo, linear, every, 1u};
    const uint64_t frames[] = {3, 4, 24, 31, 51, 500};
    TargetFacts saved_facts[30];
    int n = 0;
    for (uint32_t addr : seen)
        for (uint64_t frame : frames)
            saved_facts[n++] = t.facts(addr, frame);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    n = 0;
    for (uint32_t addr : seen)
        for (uint64_t frame : frames) {
            const TargetFacts got = t.facts(addr, frame);
            const TargetFacts want = saved_facts[n++];
            assert(got.redrawn == want.redrawn && got.regular == want.regular && got.readBack == want.readBack &&
                   got.peeked == want.peeked && got.copiedOccasionally == want.copiedOccasionally);
        }
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    const TargetFacts only = t.facts(scene, 500);
    assert(only.regular && !only.redrawn && !only.peeked);
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    const uint32_t left_addrs[] = {photo, linear, scene, 1u};
    const uint64_t left_frames[] = {0, 302, 303};
    bool saved_left[12];
    int left_n = 0;
    for (uint32_t addr : left_addrs)
        for (uint64_t frame : left_frames)
            saved_left[left_n++] = t.left_out_in(addr, frame);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    left_n = 0;
    for (uint32_t addr : left_addrs)
        for (uint64_t frame : left_frames)
            assert(t.left_out_in(addr, frame) == saved_left[left_n++]);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(t.left_out_in(photo, 302) == t.left_out_in_cxx(photo, 302));
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
}

static void test_budget_and_counters() {
    reset_counters();
    const uint64_t budget = uint64_t(wait_budget_ms() * 1e6);
    assert(budget_left_ns(7) == budget);
    spent(7, kFastWaitNs / 2, false);
    assert(budget_left_ns(7) == budget);
    spent(7, budget / 2, false);
    assert(budget_left_ns(7) == budget - budget / 2);
    spent(7, budget, true);
    assert(budget_left_ns(7) == 0);
    assert(budget_left_ns(8) == budget);
    assert(!skipped_in_frame(8));
    skipped(8);
    skipped(8);
    skipped(9);
    assert(skipped_in_frame(9) && !skipped_in_frame(8));
    const uint64_t skip_frames[] = {0, 7, 8, 9};
    bool saved_skip[4];
    for (int i = 0; i < 4; i++)
        saved_skip[i] = skipped_in_frame(skip_frames[i]);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int i = 0; i < 4; i++)
        assert(skipped_in_frame(skip_frames[i]) == saved_skip[i]);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(skipped_in_frame(9));
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    peek_withheld();
    exact(kFirstFrame);
    exact(kReadBack);
    exact(kReadBack);
    const Counters c = counters();
    assert(c.skipped == 3 && c.skipFrames == 2 && c.budgetWaits == 3 && c.budgetRanOut == 1 && c.peeksWithheld == 1);
    assert(c.exact[kFirstFrame] == 1 && c.exact[kReadBack] == 2);
    const std::string line = report_line();
    assert(has(line, "Draws left out while compiling: 3 in 2 frames"));
    assert(has(line, "read back 2") && has(line, "new or one-off target 1") && has(line, "depth peeks kept: 1"));
    const std::string saved_report = report_line();
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    assert(report_line() == saved_report);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(has(report_line(), "3 in 2 frames"));
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line_only : logs)
        assert(line_only.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    spent(8, budget / 2, false);
    const uint64_t saved_left = budget_left_ns(8);
    assert(saved_left == budget - budget / 2);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    assert(budget_left_ns(8) == saved_left);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(budget_left_ns(8) == saved_left);
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line_only : logs)
        assert(line_only.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    reset_counters();
    assert(has(report_line(), "Exact waits: none"));
    logs.clear();
    note_omitted(4);
    note_omitted(4);
    note_omitted(5);
    assert(counters().skipped == 3 && counters().skipFrames == 2);
    assert(logged("frame 4: left out a draw while its shader compiles"));
    assert(logged("frame 5: left out a draw while its shader compiles"));
    log_frame_omissions(5);
    assert(logged("Draws left out while compiling: 3 in 2 frames"));
    log_frame_omissions(5);
    log_frame_omissions(4);
}

int main(int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "budget") {
        unsetenv(env::ODIN.name());
        unsetenv(env::ODIN_ONLY.name());
        set_env("NSMBU_BG_SHADER_WAIT_MS", "2.5");
        assert(wait_budget_ms() == 2.5);
        setenv(env::ODIN.name(), "1", 1);
        logs.clear();
        assert(wait_budget_ms() == 2.5);
        assert(logs.empty());
        unsetenv(env::ODIN.name());
        setenv(env::ODIN_ONLY.name(), "1", 1);
        env::odin_only_fallback_count() = 0;
        logs.clear();
        assert(wait_budget_ms() == 2.5);
#if NSMBU_HAS_ODIN
        assert(!logs.empty());
        for (const std::string& line : logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(logs.empty());
#endif
        unsetenv(env::ODIN_ONLY.name());
        reset_counters();
        assert(budget_left_ns(1) == 2500000);
        return 0;
    }
    if (mode == "env-fast" || mode == "env-off" || mode == "env-safe") {
        const char* value = mode == "env-fast" ? "fast" : mode == "env-off" ? "0" : "safe";
        const Level want = mode == "env-fast" ? kLevelFast : kLevelOff;
        set_env("NSMBU_BG_SHADERS", value);
        start(want == kLevelFast ? kLevelOff : kLevelFast);
        assert(level() == want && env_override());
        assert(logged((std::string("shader compile ") + level_name(want) + " (NSMBU_BG_SHADERS=" + value).c_str()));
        if (mode == "env-safe") assert(logged("the Safe level was removed; using 0 (Off)"));
        set_level(want);
        set_level(want == kLevelFast ? kLevelOff : kLevelFast);
        assert(level() == want);
        assert(logged("decides for this start"));
        assert(has(report_line(), (std::string("Shader compile: ") + level_name(want) + " (NSMBU_BG_SHADERS=").c_str()));
        return 0;
    }
    set_env("NSMBU_BG_SHADERS", nullptr);
    set_env("NSMBU_BG_SHADER_WAIT_MS", nullptr);
    assert(!strcmp(kSettingKey, "backgroundShaders"));
    assert(parse_level("fast") == kLevelFast && parse_level("0") == kLevelOff);
    assert(parse_level("safe") == kLevelOff && parse_level("1") == kLevelOff);
    assert(parse_level(nullptr) == kLevelOff && parse_level("") == kLevelOff);
    for (int l = 0; l < kLevels; l++) assert(parse_level(level_value(Level(l))) == Level(l));
    assert(!env_override() && level() == kLevelOff && !enabled());
    assert(kDefaultWaitMs == 4.0);
    start(parse_level(nullptr));
    assert(level() == kLevelOff && logged("shader compile off (setting)"));
    assert(wait_budget_ms() == kDefaultWaitMs);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    assert(wait_budget_ms() == kDefaultWaitMs);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(wait_budget_ms() == kDefaultWaitMs);
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    logs.clear();
    set_level(kLevelFast);
    assert(level() == kLevelFast && enabled() && logged("shader compile fast (setting)"));
    set_level(kLevelFast);
    assert(logs.size() == 1);
    set_level(kLevelOff);
    assert(!enabled() && logged("shader compile off (setting)"));
    start(kLevelFast);
    assert(level() == kLevelFast && requested() == kLevelFast);
    start(kLevelOff);
    assert(!enabled());
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    assert(!enabled());
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    set_level(kLevelFast);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    assert(enabled());
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(enabled());
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    set_level(kLevelOff);
    test_classify();
    const char* texts[] = {nullptr, "", "0", "1", "safe", "fast", "FAST"};
    Level saved_level[7];
    for (int i = 0; i < 7; i++)
        saved_level[i] = parse_level(texts[i]);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int i = 0; i < 7; i++)
        assert(parse_level(texts[i]) == saved_level[i]);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(parse_level("fast") == kLevelFast);
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    const char* saved_name[kVerdicts + 1];
    for (int v = 0; v <= kVerdicts; v++)
        saved_name[v] = verdict_name(Verdict(v));
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int v = 0; v <= kVerdicts; v++)
        assert(!strcmp(verdict_name(Verdict(v)), saved_name[v]));
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(!strcmp(verdict_name(kCopied), "copied"));
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    const Level named[] = {kLevelOff, kLevelFast, Level(2), Level(255)};
    const char* saved_level_name[4];
    for (int i = 0; i < 4; i++)
        saved_level_name[i] = level_name(named[i]);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int i = 0; i < 4; i++)
        assert(!strcmp(level_name(named[i]), saved_level_name[i]));
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(!strcmp(level_name(kLevelFast), "fast"));
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    const Level valued[] = {kLevelOff, kLevelFast, Level(2), Level(255)};
    const char* saved_level_value[4];
    for (int i = 0; i < 4; i++)
        saved_level_value[i] = level_value(valued[i]);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int i = 0; i < 4; i++)
        assert(!strcmp(level_value(valued[i]), saved_level_value[i]));
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(!strcmp(level_value(kLevelOff), "0"));
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    struct WaitCase {
        bool valid, first;
        uint64_t last, frame;
    };
    const WaitCase waits[] = {
        {false, false, 0, 1}, {true, true, 5, 5}, {true, false, 5, 5}, {true, false, 5, 4},
        {true, false, 5, 6},  {true, false, 5, 7}, {true, true, 0, 0},
    };
    bool saved_wait[7];
    for (int i = 0; i < 7; i++) {
        gfx::TargetDrawHistory history;
        history.valid = waits[i].valid;
        history.first_frame = waits[i].first;
        history.last_frame = waits[i].last;
        saved_wait[i] = history.must_wait(waits[i].frame);
    }
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int i = 0; i < 7; i++) {
        gfx::TargetDrawHistory history;
        history.valid = waits[i].valid;
        history.first_frame = waits[i].first;
        history.last_frame = waits[i].last;
        assert(history.must_wait(waits[i].frame) == saved_wait[i]);
    }
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    gfx::TargetDrawHistory next;
    next.valid = true;
    next.first_frame = false;
    next.last_frame = 5;
    assert(!next.must_wait(6));
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    test_tracker();
    test_budget_and_counters();
    assert(has(report_line(), "Shader compile: off (setting)"));
    puts("background_shaders_test: ok");
    return 0;
}
