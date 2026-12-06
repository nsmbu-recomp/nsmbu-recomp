#include "gfx/background_shaders.h"

#include "core/odin_log.h"

#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void bg_classify(uint8_t level, const bgshaders::TargetFacts* colors, int color_count,
                            const bgshaders::TargetFacts* depth, uint8_t* out);
extern "C" void bg_parse_level(const char* text, uint8_t* out);
extern "C" void bg_verdict_name(uint8_t verdict, const char** out);
extern "C" void bg_level_name(uint8_t level, const char** out);
extern "C" void bg_level_value(uint8_t level, const char** out);
extern "C" void bg_must_wait(bool valid, bool first_frame, uint64_t last_frame, uint64_t frame, int* out);
extern "C" void bg_left_out(bool present, uint64_t left, uint64_t frame, int* out);
extern "C" void bg_skipped_frame(uint64_t skip_frame, uint64_t frame, int* out);
extern "C" void bg_budget_left(uint64_t spent, uint64_t budget, uint64_t* out);
extern "C" void bg_wait_budget(const char* text, double* out);
extern "C" void bg_enabled(uint8_t level, int* out);
extern "C" void bg_report_line(const char* level_name, const char* source, uint64_t skipped, uint64_t skip_frames,
                               uint64_t budget_waits, uint64_t budget_wait_ns, uint64_t budget_ran_out, uint64_t peeks,
                               uint64_t copies, const uint64_t* exact, int exact_n, uint8_t* out, int cap, int* out_n);
extern "C" void bg_facts(bool present, bool valid, bool first, uint64_t last, bool regular, uint64_t read_back,
                         uint64_t peeked, uint64_t copied, uint64_t copy_run, uint64_t frame,
                         bgshaders::TargetFacts* out);
#endif

namespace bgshaders {

bool odin_take_classify(uint8_t level, const TargetFacts* colors, int color_count, const TargetFacts* depth,
                        uint8_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("classify");
    if (!out)
        return false;
    bg_classify(level, colors, color_count, depth, out);
    return true;
#else
    (void)level;
    (void)colors;
    (void)color_count;
    (void)depth;
    (void)out;
    return false;
#endif
}

void odin_compare_classify(uint8_t level, const TargetFacts* colors, int color_count, const TargetFacts* depth,
                           uint8_t cxx) {
#if NSMBU_HAS_ODIN
    uint8_t odin = 0xFF;
    bg_classify(level, colors, color_count, depth, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER classify field=verdict cpp=%u odin=%u", cxx, odin);
#else
    (void)level;
    (void)colors;
    (void)color_count;
    (void)depth;
    (void)cxx;
#endif
}

bool odin_take_parse_level(const char* v, uint8_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("parse_level");
    if (!out)
        return false;
    bg_parse_level(v, out);
    return true;
#else
    (void)v;
    (void)out;
    return false;
#endif
}

void odin_compare_parse_level(const char* v, uint8_t cxx) {
#if NSMBU_HAS_ODIN
    uint8_t odin = 0xFF;
    bg_parse_level(v, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER parse_level text=%s cpp=%u odin=%u", v ? v : "(nil)", cxx, odin);
#else
    (void)v;
    (void)cxx;
#endif
}

bool odin_take_verdict_name(uint8_t v, const char** out) {
#if NSMBU_HAS_ODIN
    odin_only_log("verdict_name");
    if (!out)
        return false;
    bg_verdict_name(v, out);
    return true;
#else
    (void)v;
    (void)out;
    return false;
#endif
}

void odin_compare_verdict_name(uint8_t v, const char* cxx) {
#if NSMBU_HAS_ODIN
    const char* odin = nullptr;
    bg_verdict_name(v, &odin);
    if (!cxx || !odin || std::strcmp(cxx, odin) != 0)
        log_msg("[odin] DIFFER verdict_name verdict=%u cpp=%s odin=%s", v, cxx ? cxx : "(nil)",
                odin ? odin : "(nil)");
#else
    (void)v;
    (void)cxx;
#endif
}

bool odin_take_level_name(uint8_t level, const char** out) {
#if NSMBU_HAS_ODIN
    odin_only_log("level_name");
    if (!out)
        return false;
    bg_level_name(level, out);
    return true;
#else
    (void)level;
    (void)out;
    return false;
#endif
}

void odin_compare_level_name(uint8_t level, const char* cxx) {
#if NSMBU_HAS_ODIN
    const char* odin = nullptr;
    bg_level_name(level, &odin);
    if (!cxx || !odin || std::strcmp(cxx, odin) != 0)
        log_msg("[odin] DIFFER level_name level=%u cpp=%s odin=%s", level, cxx ? cxx : "(nil)",
                odin ? odin : "(nil)");
#else
    (void)level;
    (void)cxx;
#endif
}

bool odin_take_level_value(uint8_t level, const char** out) {
#if NSMBU_HAS_ODIN
    odin_only_log("level_value");
    if (!out)
        return false;
    bg_level_value(level, out);
    return true;
#else
    (void)level;
    (void)out;
    return false;
#endif
}

void odin_compare_level_value(uint8_t level, const char* cxx) {
#if NSMBU_HAS_ODIN
    const char* odin = nullptr;
    bg_level_value(level, &odin);
    if (!cxx || !odin || std::strcmp(cxx, odin) != 0)
        log_msg("[odin] DIFFER level_value level=%u cpp=%s odin=%s", level, cxx ? cxx : "(nil)",
                odin ? odin : "(nil)");
#else
    (void)level;
    (void)cxx;
#endif
}

}  // namespace bgshaders

namespace gfx {

bool odin_take_must_wait(bool valid, bool first_frame, uint64_t last_frame, uint64_t frame, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("must_wait");
    if (!out)
        return false;
    bg_must_wait(valid, first_frame, last_frame, frame, out);
    return true;
#else
    (void)valid;
    (void)first_frame;
    (void)last_frame;
    (void)frame;
    (void)out;
    return false;
#endif
}

void odin_compare_must_wait(bool valid, bool first_frame, uint64_t last_frame, uint64_t frame, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    bg_must_wait(valid, first_frame, last_frame, frame, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER must_wait valid=%d first=%d last=%llu frame=%llu cpp=%d odin=%d",
                valid ? 1 : 0, first_frame ? 1 : 0,
                static_cast<unsigned long long>(last_frame), static_cast<unsigned long long>(frame), cxx, odin);
#else
    (void)valid;
    (void)first_frame;
    (void)last_frame;
    (void)frame;
    (void)cxx;
#endif
}

}  // namespace gfx

namespace bgshaders {

bool odin_take_bg_enabled(uint8_t level, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("enabled");
    if (!out)
        return false;
    bg_enabled(level, out);
    return true;
#else
    (void)level;
    (void)out;
    return false;
#endif
}

void odin_compare_bg_enabled(uint8_t level, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    bg_enabled(level, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER enabled level=%u cpp=%d odin=%d", level, cxx, odin);
#else
    (void)level;
    (void)cxx;
#endif
}

bool odin_take_wait_budget(const char* text, double* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("wait_budget_ms");
    if (!out)
        return false;
    bg_wait_budget(text, out);
    return true;
#else
    (void)text;
    (void)out;
    return false;
#endif
}

void odin_compare_wait_budget(const char* text, double cxx) {
#if NSMBU_HAS_ODIN
    double odin = 0;
    bg_wait_budget(text, &odin);
    const double gap = cxx > odin ? cxx - odin : odin - cxx;
    if (gap > 1e-5)
        log_msg("[odin] DIFFER wait_budget_ms text=%s cpp=%.6f odin=%.6f", text ? text : "(nil)", cxx, odin);
#else
    (void)text;
    (void)cxx;
#endif
}

bool odin_take_budget_left(uint64_t spent, uint64_t budget, uint64_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("budget_left_ns");
    if (!out)
        return false;
    bg_budget_left(spent, budget, out);
    return true;
#else
    (void)spent;
    (void)budget;
    (void)out;
    return false;
#endif
}

void odin_compare_budget_left(uint64_t spent, uint64_t budget, uint64_t cxx) {
#if NSMBU_HAS_ODIN
    uint64_t odin = 0;
    bg_budget_left(spent, budget, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER budget_left_ns spent=%llu budget=%llu cpp=%llu odin=%llu",
                static_cast<unsigned long long>(spent), static_cast<unsigned long long>(budget),
                static_cast<unsigned long long>(cxx), static_cast<unsigned long long>(odin));
#else
    (void)spent;
    (void)budget;
    (void)cxx;
#endif
}

bool odin_take_report_line(const Counters& c, const char* level, const char* source, char* out, int cap) {
#if NSMBU_HAS_ODIN
    odin_only_log("report_line");
    if (!out || cap < 2)
        return false;
    int n = -1;
    bg_report_line(level, source, c.skipped, c.skipFrames, c.budgetWaits, c.budgetWaitNs, c.budgetRanOut,
                   c.peeksWithheld, c.copiesAfterSkip, c.exact, kVerdicts, reinterpret_cast<uint8_t*>(out), cap, &n);
    return n >= 0;
#else
    (void)c;
    (void)level;
    (void)source;
    (void)out;
    (void)cap;
    return false;
#endif
}

void odin_compare_report_line(const Counters& c, const char* level, const char* source, const std::string& cxx) {
#if NSMBU_HAS_ODIN
    char odin[1024];
    int n = -1;
    bg_report_line(level, source, c.skipped, c.skipFrames, c.budgetWaits, c.budgetWaitNs, c.budgetRanOut,
                   c.peeksWithheld, c.copiesAfterSkip, c.exact, kVerdicts, reinterpret_cast<uint8_t*>(odin),
                   int(sizeof odin), &n);
    if (n < 0 || cxx != odin)
        log_msg("[odin] DIFFER report_line cpp=%s odin=%s", cxx.c_str(), n < 0 ? "(overflow)" : odin);
#else
    (void)c;
    (void)level;
    (void)source;
    (void)cxx;
#endif
}

bool odin_take_skipped_frame(uint64_t skip_frame, uint64_t frame, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("skipped_in_frame");
    if (!out)
        return false;
    bg_skipped_frame(skip_frame, frame, out);
    return true;
#else
    (void)skip_frame;
    (void)frame;
    (void)out;
    return false;
#endif
}

void odin_compare_skipped_frame(uint64_t skip_frame, uint64_t frame, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    bg_skipped_frame(skip_frame, frame, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER skipped_in_frame skip=%llu frame=%llu cpp=%d odin=%d",
                static_cast<unsigned long long>(skip_frame), static_cast<unsigned long long>(frame), cxx, odin);
#else
    (void)skip_frame;
    (void)frame;
    (void)cxx;
#endif
}

bool odin_take_left_out(bool present, uint64_t left, uint64_t frame, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("left_out_in");
    if (!out)
        return false;
    bg_left_out(present, left, frame, out);
    return true;
#else
    (void)present;
    (void)left;
    (void)frame;
    (void)out;
    return false;
#endif
}

void odin_compare_left_out(bool present, uint64_t left, uint64_t frame, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    bg_left_out(present, left, frame, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER left_out_in present=%d left=%llu frame=%llu cpp=%d odin=%d", present ? 1 : 0,
                static_cast<unsigned long long>(left), static_cast<unsigned long long>(frame), cxx, odin);
#else
    (void)present;
    (void)left;
    (void)frame;
    (void)cxx;
#endif
}

bool odin_take_facts(bool present, bool valid, bool first, uint64_t last, bool regular, uint64_t read_back,
                     uint64_t peeked, uint64_t copied, uint64_t copy_run, uint64_t frame, TargetFacts* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("facts");
    if (!out)
        return false;
    bg_facts(present, valid, first, last, regular, read_back, peeked, copied, copy_run, frame, out);
    return true;
#else
    (void)present;
    (void)valid;
    (void)first;
    (void)last;
    (void)regular;
    (void)read_back;
    (void)peeked;
    (void)copied;
    (void)copy_run;
    (void)frame;
    (void)out;
    return false;
#endif
}

void odin_compare_facts(bool present, bool valid, bool first, uint64_t last, bool regular, uint64_t read_back,
                        uint64_t peeked, uint64_t copied, uint64_t copy_run, uint64_t frame, const TargetFacts& cxx) {
#if NSMBU_HAS_ODIN
    TargetFacts odin{};
    bg_facts(present, valid, first, last, regular, read_back, peeked, copied, copy_run, frame, &odin);
    if (cxx.redrawn != odin.redrawn || cxx.regular != odin.regular || cxx.readBack != odin.readBack ||
        cxx.peeked != odin.peeked || cxx.copiedOccasionally != odin.copiedOccasionally)
        log_msg("[odin] DIFFER facts frame=%llu cpp=%d%d%d%d%d odin=%d%d%d%d%d",
                static_cast<unsigned long long>(frame), cxx.redrawn, cxx.regular, cxx.readBack, cxx.peeked,
                cxx.copiedOccasionally, odin.redrawn, odin.regular, odin.readBack, odin.peeked,
                odin.copiedOccasionally);
#else
    (void)present;
    (void)valid;
    (void)first;
    (void)last;
    (void)regular;
    (void)read_back;
    (void)peeked;
    (void)copied;
    (void)copy_run;
    (void)frame;
    (void)cxx;
#endif
}

}  // namespace bgshaders
