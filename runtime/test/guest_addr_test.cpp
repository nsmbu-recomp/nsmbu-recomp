// SPDX-License-Identifier: MPL-2.0
#include "guest_addr.h"
#include <cassert>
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

int main() {
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());
    assert(GC(0x02715310) == 0x02715310);
    assert(GD(0x101F84DC) == 0x101F84DC);
    assert(guest_code_valid(0x02593B18));
    assert(guest_code_valid(0x02593B10));
    assert(guest_data_valid(0x101F84DC));
    assert(guest_code_range_ok(0x02593B10, 0x02593B18));

    std::vector<uint32_t> addrs = {0u, 1u, 0x02593B10u, 0x02593B18u, 0xFFFFFFFFu, g_guest_code_lo, g_guest_code_hi};
    if (g_guest_code_hi > 0)
        addrs.push_back(g_guest_code_hi - 1);
    for (unsigned i = 0; i < g_guest_changed_code_count; i++) {
        const GuestChanged span = g_guest_changed_code[i];
        addrs.push_back(span.start);
        addrs.push_back(span.end);
        if (span.end > span.start + 1)
            addrs.push_back(span.start + (span.end - span.start) / 2);
    }
    std::vector<int> saved;
    saved.reserve(addrs.size());
    for (uint32_t addr : addrs)
        saved.push_back(guest_code_valid(addr));
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (size_t i = 0; i < addrs.size(); i++)
        assert(guest_code_valid(addrs[i]) == saved[i]);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(guest_code_valid(0x02593B18));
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
