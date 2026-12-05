#pragma once

#include <cstring>
#include <mutex>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

// One line the first time each Odin body runs under NSMBU_ODIN_ONLY.
inline void odin_only_log(const char* name) {
    static std::mutex mu;
    static const char* seen[96];
    static int n = 0;
    std::lock_guard<std::mutex> lock(mu);
    for (int i = 0; i < n; ++i)
        if (std::strcmp(seen[i], name) == 0)
            return;
    if (n < 96)
        seen[n++] = name;
    log_msg("[odin] ONLY %s", name);
}
