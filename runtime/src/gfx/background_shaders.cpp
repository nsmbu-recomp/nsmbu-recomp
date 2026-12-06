// Shader compile levels (background_shaders.h).
#include "gfx/background_shaders.h"

#include "core/env.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

void log_msg(const char* fmt, ...);
#define LOG(...) log_msg(__VA_ARGS__)

namespace bgshaders {

namespace {
std::atomic<uint8_t> g_requested{kLevelOff};
std::mutex g_counterMutex;
Counters g_counters;
uint64_t g_budgetFrame = ~uint64_t{0}, g_budgetSpent = 0;
uint64_t g_skipFrame = ~uint64_t{0};
uint64_t g_reportFrame = ~uint64_t{0};
}

bool odin_take_level_name(uint8_t level, const char** out);
void odin_compare_level_name(uint8_t level, const char* cxx);

const char* level_name_cxx(Level l) { return l == kLevelFast ? "fast" : "off"; }

const char* level_name(Level l) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        const char* odin = nullptr;
        if (odin_take_level_name(uint8_t(l), &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const char* cxx = level_name_cxx(l);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_level_name(uint8_t(l), cxx);
    return cxx;
}
bool odin_take_level_value(uint8_t level, const char** out);
void odin_compare_level_value(uint8_t level, const char* cxx);

const char* level_value_cxx(Level l) { return l == kLevelFast ? "fast" : "0"; }

const char* level_value(Level l) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        const char* odin = nullptr;
        if (odin_take_level_value(uint8_t(l), &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const char* cxx = level_value_cxx(l);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_level_value(uint8_t(l), cxx);
    return cxx;
}
bool odin_take_parse_level(const char* v, uint8_t* out);
void odin_compare_parse_level(const char* v, uint8_t cxx);

Level parse_level_cxx(const char* v) { return v && !strcmp(v, "fast") ? kLevelFast : kLevelOff; }

Level parse_level(const char* v) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint8_t odin = 0;
        if (odin_take_parse_level(v, &odin))
            return Level(odin);
    }
    env::odin_only_note_fallback();
    const Level cxx = parse_level_cxx(v);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_parse_level(v, uint8_t(cxx));
    return cxx;
}
const char* env_override() {
    static const char* const e = env::BG_SHADERS();
    return e && *e ? e : nullptr;
}
static std::string source() {
    return env_override() ? std::string("NSMBU_BG_SHADERS=") + env_override() : std::string("setting");
}
Level requested() { return Level(g_requested.load(std::memory_order_relaxed)); }
Level level() { return env_override() ? parse_level(env_override()) : requested(); }
void set_level(Level l) {
    if (l >= kLevels) l = kLevelOff;
    if (Level(g_requested.exchange(l)) == l) return;
    if (env_override())
        LOG("[shaders] shader compile: setting %s; %s decides for this start", level_name(l), source().c_str());
    else
        LOG("[shaders] shader compile %s (setting)", level_name(l));
}
void start(Level saved) {
    g_requested = saved < kLevels ? saved : kLevelOff;
    if (env_override() && !strcmp(env_override(), "safe"))
        LOG("[shaders] NSMBU_BG_SHADERS=safe: the Safe level was removed; using 0 (Off)");
    LOG("[shaders] shader compile %s (%s); wait budget %.1f ms per frame", level_name(level()), source().c_str(),
        wait_budget_ms());
}
void ensure_started() {
    static const bool once = (start(kLevelOff), true);
    (void)once;
}
bool odin_take_wait_budget(const char* text, double* out);
void odin_compare_wait_budget(const char* text, double cxx);

double wait_budget_ms_cxx(const char* e) {
    const double v = e && *e ? atof(e) : kDefaultWaitMs;
    return v < 0 ? 0.0 : v > 1000 ? 1000.0 : v;
}

double wait_budget_ms() {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        double odin = 0;
        if (odin_take_wait_budget(env::BG_SHADER_WAIT_MS(), &odin))
            return odin;
    }
    static const double ms = wait_budget_ms_cxx(env::BG_SHADER_WAIT_MS());
    env::odin_only_note_fallback();
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_wait_budget(env::BG_SHADER_WAIT_MS(), ms);
    return ms;
}

bool odin_take_verdict_name(uint8_t v, const char** out);
void odin_compare_verdict_name(uint8_t v, const char* cxx);

const char* verdict_name_cxx(Verdict v) {
    static const char* const names[kVerdicts] = {"left out", "option off", "new or one-off target", "read back",
                                                 "copied"};
    return v < kVerdicts ? names[v] : "?";
}

const char* verdict_name(Verdict v) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        const char* odin = nullptr;
        if (odin_take_verdict_name(uint8_t(v), &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const char* cxx = verdict_name_cxx(v);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_verdict_name(uint8_t(v), cxx);
    return cxx;
}

bool odin_take_classify(uint8_t level, const TargetFacts* colors, int color_count, const TargetFacts* depth,
                       uint8_t* out);
void odin_compare_classify(uint8_t level, const TargetFacts* colors, int color_count, const TargetFacts* depth,
                           uint8_t cxx);

Verdict classify_cxx(Level level, const TargetFacts* colors, int colorCount, const TargetFacts* depth) {
    if (level != kLevelFast) return kOff;
    auto check = [](const TargetFacts& t) {
        if (t.readBack || t.peeked) return kReadBack;
        if (t.copiedOccasionally) return kCopied;
        if (!t.redrawn && !t.regular) return kFirstFrame;
        return kSkippable;
    };
    for (int i = 0; i < colorCount; i++)
        if (Verdict v = check(colors[i]); v != kSkippable) return v;
    if (depth)
        if (Verdict v = check(*depth); v != kSkippable) return v;
    return kSkippable;
}

Verdict classify(Level level, const TargetFacts* colors, int colorCount, const TargetFacts* depth) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint8_t odin = 0;
        if (odin_take_classify((uint8_t)level, colors, colorCount, depth, &odin))
            return (Verdict)odin;
    }
    env::odin_only_note_fallback();
    const Verdict cxx = classify_cxx(level, colors, colorCount, depth);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_classify((uint8_t)level, colors, colorCount, depth, (uint8_t)cxx);
    return cxx;
}

void Tracker::drawn(uint32_t addr, uint64_t frame) {
    Use& u = use_[addr];
    const bool continues = u.history.valid && (u.history.last_frame == frame || u.history.last_frame + 1 == frame);
    if (!continues) u.drawRunStart = frame;
    u.history.drawn(frame);
    if (u.drawRunStart != kNever && frame - u.drawRunStart + 1 >= kRegularFrames) u.regular = true;
}
void Tracker::forget() {
    for (auto it = use_.begin(); it != use_.end();) {
        if (!it->second.regular) { it = use_.erase(it); continue; }
        it->second = Use{};
        it->second.regular = true;
        ++it;
    }
}
bool Tracker::copied(uint32_t addr, uint64_t frame) {
    Use& u = use_[addr];
    if (u.copied != frame) {
        if (u.copied == kNever || u.copied + 1 != frame) u.copyRunStart = frame;
        u.copied = frame;
    }
    const bool afterSkip = u.leftOut == frame;
    if (afterSkip) {
        std::lock_guard lock(g_counterMutex);
        g_counters.copiesAfterSkip++;
    }
    return afterSkip;
}
bool odin_take_facts(bool present, bool valid, bool first, uint64_t last, bool regular, uint64_t read_back,
                     uint64_t peeked, uint64_t copied, uint64_t copy_run, uint64_t frame, TargetFacts* out);
void odin_compare_facts(bool present, bool valid, bool first, uint64_t last, bool regular, uint64_t read_back,
                        uint64_t peeked, uint64_t copied, uint64_t copy_run, uint64_t frame, const TargetFacts& cxx);

TargetFacts Tracker::facts_cxx(uint32_t addr, uint64_t frame) const {
    TargetFacts f;
    auto it = use_.find(addr);
    if (it == use_.end()) return f;
    const Use& u = it->second;
    auto within = [frame](uint64_t at, uint64_t frames) { return at != kNever && at <= frame && frame - at <= frames; };
    f.redrawn = !u.history.must_wait_cxx(frame);
    f.readBack = within(u.readBack, kQuietFrames);
    f.peeked = within(u.peeked, kQuietFrames);
    f.regular = u.regular;
    const bool everyFrame = within(u.copied, 1) && u.copyRunStart != kNever && u.copyRunStart < u.copied;
    f.copiedOccasionally = within(u.copied, kQuietFrames) && !everyFrame;
    return f;
}

TargetFacts Tracker::facts(uint32_t addr, uint64_t frame) const {
    auto it = use_.find(addr);
    const bool present = it != use_.end();
    const Use empty;
    const Use& u = present ? it->second : empty;
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        TargetFacts odin;
        if (odin_take_facts(present, u.history.valid, u.history.first_frame, u.history.last_frame, u.regular,
                            u.readBack, u.peeked, u.copied, u.copyRunStart, frame, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const TargetFacts cxx = facts_cxx(addr, frame);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_facts(present, u.history.valid, u.history.first_frame, u.history.last_frame, u.regular,
                           u.readBack, u.peeked, u.copied, u.copyRunStart, frame, cxx);
    return cxx;
}
Tracker& tracker() {
    static Tracker t;
    return t;
}

bool odin_take_budget_left(uint64_t spent, uint64_t budget, uint64_t* out);
void odin_compare_budget_left(uint64_t spent, uint64_t budget, uint64_t cxx);

uint64_t budget_left_ns_cxx(uint64_t spent, uint64_t budget) {
    return spent >= budget ? 0 : budget - spent;
}

uint64_t budget_left_ns(uint64_t frame) {
    if (g_budgetFrame != frame) { g_budgetFrame = frame; g_budgetSpent = 0; }
    const uint64_t budget = uint64_t(wait_budget_ms() * 1e6);
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint64_t odin = 0;
        if (odin_take_budget_left(g_budgetSpent, budget, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const uint64_t cxx = budget_left_ns_cxx(g_budgetSpent, budget);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_budget_left(g_budgetSpent, budget, cxx);
    return cxx;
}
void spent(uint64_t frame, uint64_t ns, bool ranOut) {
    if (g_budgetFrame != frame) { g_budgetFrame = frame; g_budgetSpent = 0; }
    if (ranOut || ns >= kFastWaitNs) g_budgetSpent += ns;
    std::lock_guard lock(g_counterMutex);
    g_counters.budgetWaits++;
    g_counters.budgetWaitNs += ns;
    if (ranOut) g_counters.budgetRanOut++;
}
void skipped(uint64_t frame) {
    std::lock_guard lock(g_counterMutex);
    g_counters.skipped++;
    if (g_skipFrame != frame) { g_skipFrame = frame; g_counters.skipFrames++; }
}
void note_omitted(uint64_t frame) {
    uint64_t n = 0;
    {
        std::lock_guard lock(g_counterMutex);
        g_counters.skipped++;
        if (g_skipFrame != frame) { g_skipFrame = frame; g_counters.skipFrames++; }
        n = g_counters.skipped;
    }
    LOG("[shaders] frame %llu: left out a draw while its shader compiles (%llu)",
        (unsigned long long)frame, (unsigned long long)n);
}
bool odin_take_skipped_frame(uint64_t skip_frame, uint64_t frame, int* out);
void odin_compare_skipped_frame(uint64_t skip_frame, uint64_t frame, int cxx);

bool skipped_in_frame_cxx(uint64_t frame) { return g_skipFrame == frame; }

bool skipped_in_frame(uint64_t frame) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = 0;
        if (odin_take_skipped_frame(g_skipFrame, frame, &odin))
            return odin != 0;
    }
    env::odin_only_note_fallback();
    const bool cxx = skipped_in_frame_cxx(frame);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_skipped_frame(g_skipFrame, frame, cxx ? 1 : 0);
    return cxx;
}
void log_frame_omissions(uint64_t frame) {
    if (!skipped_in_frame(frame) || g_reportFrame == frame) return;
    g_reportFrame = frame;
    const std::string line = report_line();
    LOG("[shaders] %s", line.c_str());
}
void peek_withheld() {
    std::lock_guard lock(g_counterMutex);
    g_counters.peeksWithheld++;
}
void exact(Verdict v) {
    if (v >= kVerdicts) return;
    std::lock_guard lock(g_counterMutex);
    g_counters.exact[v]++;
}
Counters counters() {
    std::lock_guard lock(g_counterMutex);
    return g_counters;
}
void reset_counters() {
    std::lock_guard lock(g_counterMutex);
    g_counters = {};
    g_budgetFrame = g_skipFrame = g_reportFrame = ~uint64_t{0};
    g_budgetSpent = 0;
}
bool odin_take_report_line(const Counters& c, const char* level, const char* source, char* out, int cap);
void odin_compare_report_line(const Counters& c, const char* level, const char* source, const std::string& cxx);

std::string report_line_cxx() {
    const Counters c = counters();
    char buf[512];
    int n = snprintf(buf, sizeof buf,
        "Shader compile: %s (%s). Draws left out while compiling: %llu in %llu frames; "
        "budget waits %llu (%.0f ms, %llu ran out); depth peeks kept: %llu; copies after a left-out draw: %llu. "
        "Exact waits:",
        level_name_cxx(level()), source().c_str(), (unsigned long long)c.skipped, (unsigned long long)c.skipFrames,
        (unsigned long long)c.budgetWaits, c.budgetWaitNs / 1e6, (unsigned long long)c.budgetRanOut,
        (unsigned long long)c.peeksWithheld, (unsigned long long)c.copiesAfterSkip);
    std::string line(buf, n > 0 && n < int(sizeof buf) ? size_t(n) : strlen(buf));
    bool any = false;
    for (int v = kOff; v < kVerdicts; v++)
        if (c.exact[v]) {
            line += std::string(any ? ", " : " ") + verdict_name_cxx(Verdict(v)) + " " + std::to_string(c.exact[v]);
            any = true;
        }
    if (!any) line += " none";
    return line + "\n";
}

std::string report_line() {
    const Counters c = counters();
    const char* level_text = level_name_cxx(level());
    const std::string src = source();
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        char buf[1024];
        if (odin_take_report_line(c, level_text, src.c_str(), buf, int(sizeof buf)))
            return buf;
    }
    env::odin_only_note_fallback();
    const std::string cxx = report_line_cxx();
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_report_line(c, level_text, src.c_str(), cxx);
    return cxx;
}

}  // namespace bgshaders
