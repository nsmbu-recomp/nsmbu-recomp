#include "core/env.h"
#include "platform/android_controller.h"

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

static std::vector<std::string> logs;

void log_msg(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    logs.emplace_back(buf);
    std::fprintf(stderr, "%s\n", buf);
}

static const char* kAxes = "leftx:a0,lefty:a1,rightx:a2,righty:a3,lefttrigger:a4,righttrigger:a5,";

static void check_cases() {
    const std::string old = "03000000,name,a:b0,b:b1,back:b4,start:b6,leftx:a0,lefty:a1,face:abxy,";
    assert(android_controller::mapping(0x045e, 0x111, old) == old);
    assert(android_controller::mapping(0x2020, 0x112, old) == old);
    const auto fixed = android_controller::mapping(0x2020, 0x0111, old);
    assert(fixed.find("a:b1,b:b0,x:b3,y:b2,face:bayx,") != std::string::npos);
    assert(fixed.find("back:b4,start:b6,leftx:a0,lefty:a1,") != std::string::npos);
    assert(fixed.find("a:b0,") == std::string::npos);
    assert(android_controller::mapping(0x2020, 0x0111, fixed) == fixed);
    const std::string bare = "03000000,name,a:b0,b:b1,face:abxy,";
    const auto axes = android_controller::mapping(0x2020, 0x0112, bare);
    assert(axes.find("leftx:a0,lefty:a1,rightx:a2,righty:a3,") != std::string::npos);
    assert(android_controller::mapping(0x2020, 0x0111, "nosecond") == std::string("nosecond,") + kAxes);
    assert(android_controller::mapping(0x2020, 0x0112, "") == kAxes);
    assert(android_controller::mapping(0x045e, 0x0111, "") == "");
    assert(android_controller::mapping(0x2020, 0x0111, "only,") == std::string("only,") + kAxes);
}

int main() {
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());
    check_cases();

    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    check_cases();
    assert(logs.empty());
    unsetenv(env::ODIN.name());

    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    check_cases();
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    return 0;
}
