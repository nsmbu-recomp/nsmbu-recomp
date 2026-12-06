#include "core/env.h"
#include "crash/crash_redact.h"

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

static std::string result;
static std::vector<std::string> logs;

void log_msg(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    logs.emplace_back(buf);
    std::fprintf(stderr, "%s\n", buf);
}

static void out(int, const char* p, size_t n) { result.append(p, n); }

static void check_cases(const crash_context::Redactor& redactor, const crash_context::Redactor& windows) {
    result.clear();
    redactor.write(0, "HOME=/Users/alice/cache\nuser=alice\n/home/bob/file\nC:\\Users\\bob\\file\n", out);
    assert(result == "HOME=~/cache\nuser=<user>\n~/file\n~\\file\n");
    result.clear();
    redactor.write(0, std::string(4000, 'x') + "/Users/alice/end", out);
    assert(result == std::string(4000, 'x') + "~/end");
    result.clear();
    windows.write(0, "C:/users/ALICE/game D:\\USERS\\Other Person\\save", out);
    assert(result == "~/game ~\\save");
    result.clear();
    redactor.write(0, "/Users/alice2/game /home/Bob Smith/save", out);
    assert(result == "~/game ~/save");
}

int main() {
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());
    crash_context::Redactor redactor;
    redactor.initialize("/Users/alice", "alice");
    crash_context::Redactor windows;
    windows.initialize("C:\\Users\\Alice", "Alice");
    check_cases(redactor, windows);

    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    check_cases(redactor, windows);
    assert(logs.empty());
    unsetenv(env::ODIN.name());

    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    check_cases(redactor, windows);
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
