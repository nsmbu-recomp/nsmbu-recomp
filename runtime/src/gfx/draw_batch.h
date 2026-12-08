// Same-state draw runs. A run of one-instance draws that differ only in vertex-shader
// uniform block addresses is handed to the renderer as one draw. NSMBU_VK_BATCH_RUNS=0
// turns that off. NSMBU_VK_INDEX_RUNS=0 turns off joining consecutive indexed draws.
// Render thread only.
#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace draw_batch {

constexpr uint32_t kMaxPieces = 1024;
struct Batch {
    uint32_t count = 0;
    uint32_t blocks = 0;
    uint32_t addrs[kMaxPieces][16];
};
inline thread_local const Batch* t_current = nullptr;
inline const Batch*& current() { return t_current; }
inline thread_local bool t_consumed = false;
inline bool& consumed() { return t_consumed; }
using CanHold = bool (*)(const uint32_t* regs);
inline CanHold g_canHold = nullptr;
inline CanHold& can_hold() { return g_canHold; }

inline bool env_on(const char* name) {
    const char* e = std::getenv(name);
    return !(e && *e && std::strcmp(e, "0") == 0);
}
inline bool runs_on() {
    static const bool on = env_on("NSMBU_VK_BATCH_RUNS");
    return on;
}
// An explicit NSMBU_VK_BATCH_RUNS value wins. Unset keeps runs off on an old Intel
// Windows driver: its compiler crashes on the instanced vertex shader.
inline bool runs_blocked(const char* env, bool classicIntel) {
    if (env && *env) return false;
    return classicIntel;
}
inline bool index_runs_on() {
    static const bool on = env_on("NSMBU_VK_INDEX_RUNS");
    return on;
}

}  // namespace draw_batch
