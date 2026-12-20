#include "core/runtime.h"
#include "ppc.h"

#include <cstdint>
#include <vector>

// Area enter and the per-frame MapActor walk create actors in MapActor index
// order. A ground enemy then snaps to the tiles before a later platform exists.
// Hold those non-MapObj spawns until the MapObj actors from the same walk exist.

extern "C" void f_02004C84_orig(Cpu* c);

namespace {

constexpr uint32_t kCreateInfoFlagOff = 0x20u;
constexpr uint16_t kFlagMapObj = 1u << 3;

struct PendingSpawn {
    uint32_t self;
    uint32_t spawn_flag;
    uint32_t entry;
    uint32_t create_info;
    uint32_t parent;
};

thread_local int g_defer_depth = 0;
thread_local std::vector<PendingSpawn> g_pending;

bool is_map_obj(uint32_t create_info) {
    if (create_info == 0) return false;
    return (ld16(create_info + kCreateInfoFlagOff) & kFlagMapObj) != 0;
}

void flush_pending(Cpu* c) {
    if (g_pending.empty()) return;
    std::vector<PendingSpawn> pending;
    pending.swap(g_pending);
    for (const PendingSpawn& spawn : pending) {
        c->r[3] = spawn.self;
        c->r[4] = spawn.spawn_flag;
        c->r[5] = spawn.entry;
        c->r[6] = spawn.create_info;
        c->r[7] = spawn.parent;
        f_02004C84_orig(c);
    }
}

void run_deferred(Cpu* c, void (*orig)(Cpu*)) {
    ++g_defer_depth;
    orig(c);
    --g_defer_depth;
    if (g_defer_depth == 0) flush_pending(c);
}

}  // namespace

extern "C" void hook_02004C84(Cpu* c) {
    if (g_defer_depth > 0 && !is_map_obj(c->r[6])) {
        g_pending.push_back({c->r[3], c->r[4], c->r[5], c->r[6], c->r[7]});
        c->r[3] = 0;
        return;
    }
    f_02004C84_orig(c);
}

extern "C" void f_0200684C_orig(Cpu* c);
extern "C" void hook_0200684C(Cpu* c) {
    run_deferred(c, f_0200684C_orig);
}

extern "C" void f_02006F18_orig(Cpu* c);
extern "C" void hook_02006F18(Cpu* c) {
    run_deferred(c, f_02006F18_orig);
}

extern "C" void f_02007A5C_orig(Cpu* c);
extern "C" void hook_02007A5C(Cpu* c) {
    run_deferred(c, f_02007A5C_orig);
}
