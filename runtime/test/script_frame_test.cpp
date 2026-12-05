#include "core/env.h"
#include "test/script_frame.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

static std::vector<std::string> logs;
void log_msg(const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    logs.push_back(buf);
    fprintf(stderr, "%s\n", buf);
}

static int failures = 0;

static void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

int main() {
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());
    using namespace script_frame;

    check(!enabled_value(nullptr), "null is off");
    check(!enabled_value(""), "empty is off");
    check(!enabled_value("0"), "zero is off");
    check(enabled_value("1"), "one is on");
    check(enabled_value("yes"), "text is on");
    check(enabled_value("00"), "00 is on");

    check(rebase(500, -1) == 500, "no anchor keeps the tv frame");
    check(rebase(99, 100) == 99, "before the anchor keeps the tv frame");
    check(rebase(100, 100) == kAlignFrame, "anchor frame counts as the align frame");
    check(rebase(160, 100) == kAlignFrame + 60, "frames after the anchor are relative");
    check(rebase(5000, 4000) == kAlignFrame + 1000, "a longer boot gives the same script frame");
    check(rebase(3000, 2000) == rebase(4000, 3000), "two boot lengths agree one second in");
    check(rebase(0, 0) == kAlignFrame, "anchor at frame zero");

    const bool expect = enabled_value(std::getenv("NSMBU_TEST_FIXED_SEED"));
    check(enabled() == expect, "switch follows NSMBU_TEST_FIXED_SEED");
    check(frame(1234) == 1234, "frame is the tv frame before the anchor");
    check(!aligned(), "not aligned at start");
    set_align_frame(500);
    check(aligned(), "aligned after set");
    set_align_frame(900);
    check(frame(500) == (expect ? kAlignFrame : 500), "first anchor wins");
    check(frame(499) == 499, "before the anchor keeps the tv frame");
    check(frame(560) == (expect ? kAlignFrame + 60 : 560), "after the anchor");

    const uint64_t tvs[] = {500, 99, 100, 160, 5000, 3000, 0};
    const int64_t anchors[] = {-1, 100, 100, 100, 4000, 2000, 0};
    uint64_t saved[7];
    for (int i = 0; i < 7; i++)
        saved[i] = rebase(tvs[i], anchors[i]);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int i = 0; i < 7; i++)
        check(rebase(tvs[i], anchors[i]) == saved[i], "odin rebase");
    if (!logs.empty())
        failures++;
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    check(rebase(160, 100) == kAlignFrame + 60, "odin only rebase");
#if NSMBU_HAS_ODIN
    if (logs.empty() || env::odin_only_fallback_count() != 0)
        failures++;
    for (const std::string& line : logs)
        if (line.compare(0, 12, "[odin] ONLY ") != 0)
            failures++;
#else
    if (!logs.empty())
        failures++;
#endif
    unsetenv(env::ODIN_ONLY.name());

    const char* flags[] = {nullptr, "", "0", "1", "yes", "00", "0x"};
    bool flag_saved[7];
    for (int i = 0; i < 7; i++)
        flag_saved[i] = enabled_value(flags[i]);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int i = 0; i < 7; i++)
        check(enabled_value(flags[i]) == flag_saved[i], "odin enabled_value");
    if (!logs.empty())
        failures++;
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    check(enabled_value("yes"), "odin only enabled_value");
#if NSMBU_HAS_ODIN
    if (logs.empty() || env::odin_only_fallback_count() != 0)
        failures++;
    for (const std::string& line : logs)
        if (line.compare(0, 12, "[odin] ONLY ") != 0)
            failures++;
#else
    if (!logs.empty())
        failures++;
#endif
    unsetenv(env::ODIN_ONLY.name());

    if (failures) return 1;
    std::printf("script_frame_test: all checks passed\n");
    return 0;
}
