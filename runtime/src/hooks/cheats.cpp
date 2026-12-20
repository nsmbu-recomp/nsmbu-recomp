#include "hooks/cheats.h"

#include "core/runtime.h"
#include "core/write_watch.h"
#include "guest_addr.h"
#include "input/input.h"

#include <atomic>
#include <cmath>
#include <cstring>

namespace cheats {
namespace {

std::atomic<bool> g_enabled{false};
std::atomic<bool> g_lives{false};
std::atomic<bool> g_freeze_time{false};
std::atomic<bool> g_rapid_fire{false};
std::atomic<bool> g_super_star{false};
std::atomic<bool> g_invincibility{false};
std::atomic<bool> g_noclip{false};
std::atomic<bool> g_force_boss_demo_land{false};
std::atomic<int> g_power_req{-1};
std::atomic<int> g_power{-1};
std::atomic<bool> g_yoshi_req{false};
bool g_super_star_active = false;

const uint32_t kCourse = GD(0x101D1598);
const uint32_t kCourseInfo = GD(0x101D18EC);
const uint32_t kCourseTask = GD(0x101D15F0);
const uint32_t kTimer = GD(0x101D15F4);
const uint32_t kField = GD(0x101D1604);
const uint32_t kActorStatus = GD(0x101C30D0);
const uint32_t kPlayerMgr = GD(0x101E6994);
const uint32_t kActorMgr = GD(0x101C30C8);
const uint32_t kProfileGet = GC(0x02019774);
const uint32_t kSetPlayerMode = GC(0x02924E98);
const uint32_t kSetStar = GC(0x0294FD04);
const uint32_t kEndStar = GC(0x0294FF9C);
const uint32_t kRemoveCollision = GC(0x020002CC);
const uint32_t kReviveCollision = GC(0x02000328);
const uint32_t kCreateLater = GC(0x02009954);

constexpr uint32_t kCourseNo = 0x11u;
constexpr uint8_t kTitleCourse = 0x26;
constexpr uint32_t kFieldData = 0x10u;
constexpr uint32_t kCourseData = 0x124u;
constexpr uint32_t kPlayerSlots = 0x14u;
constexpr uint32_t kPlayerDataSize = 0x48u;
constexpr uint32_t kLife = 0x4u;
constexpr uint32_t kCoin = 0x34u;
constexpr uint32_t kDataCoins = 0x134u;
constexpr uint32_t kTimerTime = 0x14u;
constexpr uint32_t kBgCheck = 0x508u;
constexpr uint32_t kBgEnable = 0x915u;
constexpr uint32_t kBodyArray = 0xF0u;
constexpr uint32_t kHeadAnim = 0x11Cu;
constexpr uint32_t kBodyId = 0x124u;
constexpr uint32_t kDirection = 0x50u;
constexpr uint32_t kSpeedF = 0x58u;
constexpr uint32_t kGravity = 0x64u;
constexpr uint32_t kPos = 0x6Cu;
constexpr uint32_t kSpeed = 0x78u;
constexpr uint32_t kMode = 0x500u;
constexpr uint32_t kModel = 0x275Cu;
constexpr uint32_t kStarTimer = 0x277Cu;
constexpr int kLives = 99;
constexpr int kStarKeep = 0x3c0;
constexpr uint32_t kStarSetDefault = 2u;
constexpr int kYoshiProfile = 442;
constexpr uint32_t kCreateParamSize = 0x2Cu;
constexpr uint32_t kParam0 = 0x00u;
constexpr uint32_t kParam1 = 0x04u;
constexpr uint32_t kProfile = 0x0Cu;
constexpr uint32_t kCreatePos = 0x10u;
constexpr uint32_t kCreateAngle = 0x1Cu;
constexpr uint32_t kCreateParamEx0 = 0x20u;
constexpr uint32_t kProfileLoaded = 0x0Cu;
constexpr float kYoshiSpawnOffset = 1.5f;
constexpr uint32_t kFireBallLandBase = 0x64u;
constexpr uint32_t kFireBallSwimBase = 0x84u;
constexpr uint32_t kFireBallPlayerStride = 8u;
constexpr uint32_t kFireBallActive = 0u;
constexpr uint32_t kFireBallCooldown = 4u;
constexpr int kFireBallPlayers = 4;
constexpr float kFlySpeed = 6.f;
constexpr float kDefaultGravity = -0.1875f;

uint32_t course_timer() {
    const uint32_t inst = ld32(kTimer);
    if (!inst || !wwatch::readable(inst + kTimerTime, 4)) return 0;
    return inst;
}

// CourseInfo::isTitle. The title demo stands in the player slots.
// Noclip clears their motion, so they never run onto the hill.
bool title_course() {
    const uint32_t info = ld32(kCourseInfo);
    if (!info || !wwatch::readable(info + kCourseNo, 1)) return false;
    return ld8(info + kCourseNo) == kTitleCourse;
}

uint32_t player_actor(int player) {
    const uint32_t mgr = ld32(kPlayerMgr);
    const uint32_t slot = 0x20u + (uint32_t)player * 4u;
    if (!mgr || !wwatch::readable(mgr + slot, 4)) return 0;
    const uint32_t actor = ld32(mgr + slot);
    if (!actor || !wwatch::readable(actor + kStarTimer, 4)) return 0;
    return actor;
}

// A course copies the save record into CourseTask and shows that copy.
// Leaving the course copies it back. The buttons write both.
int player_records(uint32_t out[2]) {
    int n = 0;
    const uint32_t task = ld32(kCourseTask);
    if (task && wwatch::readable(task + kCourseData + kPlayerSlots, 4)) out[n++] = task + kCourseData;
    const uint32_t field = ld32(kField);
    if (field && wwatch::readable(field + kFieldData + kPlayerSlots, 4)) out[n++] = field + kFieldData;
    return n;
}

uint32_t player_slot(uint32_t data, int player) {
    return data + kPlayerSlots + (uint32_t)player * kPlayerDataSize;
}

void keep_lives() {
    uint32_t data[2];
    const int n = player_records(data);
    for (int i = 0; i < n; i++) {
        for (int player = 0; player < 4; player++) {
            const uint32_t slot = player_slot(data[i], player);
            if (!wwatch::readable(slot, kPlayerDataSize) || ld8(slot) == 0) continue;
            if ((int32_t)ld32(slot + kLife) < kLives) st32(slot + kLife, (uint32_t)kLives);
        }
    }
}

void add_lives_now(int count) {
    if (count == 0) return;
    uint32_t data[2];
    const int n = player_records(data);
    for (int i = 0; i < n; i++) {
        for (int player = 0; player < 4; player++) {
            const uint32_t slot = player_slot(data[i], player);
            if (!wwatch::readable(slot, kPlayerDataSize) || ld8(slot) == 0) continue;
            int life = (int)ld32(slot + kLife) + count;
            if (life < 0) life = 0;
            st32(slot + kLife, (uint32_t)life);
        }
    }
}

void add_coins_now(int count) {
    if (count == 0) return;
    uint32_t data[2];
    const int n = player_records(data);
    for (int i = 0; i < n; i++) {
        if (!wwatch::readable(data[i] + kDataCoins, 4)) continue;
        bool any = false;
        for (int player = 0; player < 4; player++) {
            const uint32_t slot = player_slot(data[i], player);
            if (!wwatch::readable(slot, kPlayerDataSize) || ld8(slot) == 0) continue;
            int coins = (int)ld32(slot + kCoin) + count;
            if (coins < 0) coins = 0;
            st32(slot + kCoin, (uint32_t)coins);
            any = true;
        }
        if (!any) continue;
        int course = (int)ld32(data[i] + kDataCoins) + count;
        if (course < 0) course = 0;
        st32(data[i] + kDataCoins, (uint32_t)course);
    }
}

uint32_t g_locked_time = 0;
bool g_time_capture = false;

void keep_time(bool on, bool course) {
    if (!course || !on) {
        g_time_capture = false;
        return;
    }
    const uint32_t inst = course_timer();
    if (!inst) return;
    if (!g_time_capture) {
        g_locked_time = ld32(inst + kTimerTime);
        g_time_capture = true;
    } else if (ld32(inst + kTimerTime) != g_locked_time) {
        st32(inst + kTimerTime, g_locked_time);
    }
}

void write_time(uint32_t ticks) {
    const uint32_t inst = course_timer();
    if (!inst) return;
    st32(inst + kTimerTime, ticks);
    if (g_freeze_time.load(std::memory_order_relaxed)) {
        g_locked_time = ticks;
        g_time_capture = true;
    }
}

void clear_fireball_cooldown(bool on, bool course) {
    if (!on || !course) return;
    const uint32_t inst = ld32(kActorStatus);
    const uint32_t end = kFireBallSwimBase + kFireBallPlayerStride * (uint32_t)kFireBallPlayers;
    if (!inst || !wwatch::readable(inst + kFireBallLandBase, end - kFireBallLandBase)) return;
    for (int player = 0; player < kFireBallPlayers; player++) {
        const uint32_t base = (uint32_t)player * kFireBallPlayerStride;
        st32(inst + kFireBallLandBase + base + kFireBallActive, 0);
        st32(inst + kFireBallLandBase + base + kFireBallCooldown, 0);
        st32(inst + kFireBallSwimBase + base + kFireBallActive, 0);
        st32(inst + kFireBallSwimBase + base + kFireBallCooldown, 0);
    }
}

bool grant_super_star(Cpu* cpu, uint32_t actor) {
    if (!actor || !ld32(actor + kModel)) return false;
    guest_call(cpu, kSetStar, {actor, kStarSetDefault, 0u});
    return true;
}

void end_super_star(Cpu* cpu, uint32_t actor) {
    guest_call(cpu, kEndStar, {actor});
}

void manage_super_star(Cpu* cpu, bool on, bool course) {
    if (!cpu) return;
    if (!course) {
        if (g_super_star_active) {
            for (int player = 0; player < 4; player++) {
                const uint32_t actor = player_actor(player);
                if (actor) end_super_star(cpu, actor);
            }
            g_super_star_active = false;
        }
        return;
    }
    if (on && !g_super_star_active) {
        bool any = false;
        for (int player = 0; player < 4; player++) {
            const uint32_t actor = player_actor(player);
            if (grant_super_star(cpu, actor)) any = true;
        }
        if (any) g_super_star_active = true;
    } else if (!on && g_super_star_active) {
        for (int player = 0; player < 4; player++) {
            const uint32_t actor = player_actor(player);
            if (actor) end_super_star(cpu, actor);
        }
        g_super_star_active = false;
    } else if (on && g_super_star_active) {
        for (int player = 0; player < 4; player++) {
            const uint32_t actor = player_actor(player);
            if (!actor) continue;
            if ((int32_t)ld32(actor + kStarTimer) < kStarKeep) st32(actor + kStarTimer, (uint32_t)kStarKeep);
        }
    }
}

void give_power(Cpu* cpu, bool course) {
    const int want = g_power_req.load(std::memory_order_relaxed);
    if (!course) return;
    const uint32_t actor = player_actor(0);
    if (!actor) return;
    const int mode = (int32_t)ld32(actor + kMode);
    if (mode >= 0 && mode <= 8) g_power.store(mode, std::memory_order_relaxed);
    if (want < 0 || want > 8) return;
    if (mode == want) {
        int expected = want;
        g_power_req.compare_exchange_strong(expected, -1, std::memory_order_relaxed);
        return;
    }
    if (!ld32(actor + kModel)) return;
    guest_call(cpu, kSetPlayerMode, {actor, (uint32_t)want, 0});
    int expected = want;
    if (g_power_req.compare_exchange_strong(expected, -1, std::memory_order_relaxed))
        g_power.store(want, std::memory_order_relaxed);
}

uint32_t fbits(float v) {
    uint32_t u = 0;
    memcpy(&u, &v, sizeof u);
    return u;
}

float fval(uint32_t u) {
    float v = 0;
    memcpy(&v, &u, sizeof v);
    return v;
}

struct Fly {
    bool on = false;
    bool bg_saved = false;
    uint8_t bg = 0;
    float gravity = kDefaultGravity;
    float x = 0;
    float y = 0;
    float z = 0;
};

Fly g_fly[4];

void zero_motion(uint32_t actor) {
    st32(actor + kGravity, 0);
    st32(actor + kSpeedF, 0);
    st32(actor + kSpeed, 0);
    st32(actor + kSpeed + 4, 0);
    st32(actor + kSpeed + 8, 0);
}

void restore_bg(uint32_t actor, int player) {
    if (!g_fly[player].bg_saved || !actor) return;
    const uint32_t flag = actor + kBgCheck + kBgEnable;
    if (wwatch::readable(flag, 1)) st8(flag, g_fly[player].bg);
    g_fly[player].bg_saved = false;
}

void release_noclip(Cpu* cpu, int player) {
    if (!g_fly[player].on) return;
    const uint32_t actor = player_actor(player);
    if (actor) {
        restore_bg(actor, player);
        st32(actor + kGravity, fbits(g_fly[player].gravity));
        if (cpu) guest_call(cpu, kReviveCollision, {actor});
    }
    g_fly[player].on = false;
}

void shift_model(uint32_t model, float dx, float dy, float dz) {
    if (!model || !wwatch::readable(model + 0x40, 4)) return;
    const uint32_t obj = ld32(model + 0x40);
    if (!obj || !wwatch::readable(obj, 0x20)) return;
    const uint32_t res = ld32(obj);
    const uint32_t mtx = ld32(obj + 0x10);
    if (!res || !mtx || !wwatch::readable(res + 8, 2)) return;
    const uint32_t n = ld16(res + 8);
    if (n == 0 || n > 64 || !wwatch::readable(mtx, n * 0x30)) return;
    for (uint32_t bone = 0; bone < n; bone++) {
        const uint32_t b = mtx + bone * 0x30;
        st32(b + 0x0C, fbits(fval(ld32(b + 0x0C)) + dx));
        st32(b + 0x1C, fbits(fval(ld32(b + 0x1C)) + dy));
        st32(b + 0x2C, fbits(fval(ld32(b + 0x2C)) + dz));
    }
}

void shift_player(uint32_t actor, float dx, float dy, float dz) {
    if (dx == 0.f && dy == 0.f && dz == 0.f) return;
    const uint32_t pm = ld32(actor + kModel);
    if (!pm || !wwatch::readable(pm + kBodyId, 4)) return;
    const int body = (int)ld32(pm + kBodyId);
    if (body >= 0 && body < 5) {
        const uint32_t anim = ld32(pm + kBodyArray + (uint32_t)body * 4u);
        if (anim && wwatch::readable(anim, 4)) shift_model(ld32(anim), dx, dy, dz);
    }
    const uint32_t head = ld32(pm + kHeadAnim);
    if (head && wwatch::readable(head, 4)) shift_model(ld32(head), dx, dy, dz);
}

void place_fly(uint32_t actor, int player, float x, float y) {
    const float len = std::sqrt(x * x + y * y);
    if (len > 1.f) {
        x /= len;
        y /= len;
    }
    g_fly[player].x = fval(ld32(actor + kPos)) + x * kFlySpeed;
    g_fly[player].y = fval(ld32(actor + kPos + 4)) + y * kFlySpeed;
    g_fly[player].z = fval(ld32(actor + kPos + 8));
    st32(actor + kPos, fbits(g_fly[player].x));
    st32(actor + kPos + 4, fbits(g_fly[player].y));
    st32(actor + kPos + 8, fbits(g_fly[player].z));
    if (x < -0.2f) st32(actor + kDirection, 1);
    else if (x > 0.2f) st32(actor + kDirection, 0);
}

void fly_axes(int player, float& x, float& y) {
    const input::PadState pad = input::read(player);
    x = pad.lx;
    y = pad.ly;
    if (pad.buttons & input::kLeft) x = -1.f;
    else if (pad.buttons & input::kRight) x = 1.f;
    if (pad.buttons & input::kDown) y = -1.f;
    else if (pad.buttons & input::kUp) y = 1.f;
}

void noclip_before(Cpu* cpu, bool on, bool course) {
    if (!on || !course) {
        for (int player = 0; player < 4; player++) release_noclip(cpu, player);
        return;
    }
    for (int player = 0; player < 4; player++) {
        const uint32_t actor = player_actor(player);
        if (!actor) {
            g_fly[player].on = false;
            continue;
        }
        if (!g_fly[player].on) {
            g_fly[player].gravity = fval(ld32(actor + kGravity));
            g_fly[player].on = true;
        }
        float x = 0.f, y = 0.f;
        fly_axes(player, x, y);
        place_fly(actor, player, x, y);
        zero_motion(actor);
        const uint32_t flag = actor + kBgCheck + kBgEnable;
        if (wwatch::readable(flag, 1)) {
            if (!g_fly[player].bg_saved) {
                g_fly[player].bg = ld8(flag);
                g_fly[player].bg_saved = true;
            }
            st8(flag, 0);
        }
        guest_call(cpu, kRemoveCollision, {actor});
    }
}

void noclip_after(Cpu* cpu, bool on, bool course) {
    (void)cpu;
    if (!on || !course) return;
    for (int player = 0; player < 4; player++) {
        if (!g_fly[player].on) continue;
        const uint32_t actor = player_actor(player);
        if (!actor) continue;
        const float dx = g_fly[player].x - fval(ld32(actor + kPos));
        const float dy = g_fly[player].y - fval(ld32(actor + kPos + 4));
        const float dz = g_fly[player].z - fval(ld32(actor + kPos + 8));
        st32(actor + kPos, fbits(g_fly[player].x));
        st32(actor + kPos + 4, fbits(g_fly[player].y));
        st32(actor + kPos + 8, fbits(g_fly[player].z));
        shift_player(actor, dx, dy, dz);
        zero_motion(actor);
    }
}

void spawn_yoshi_now(Cpu* cpu, bool course) {
    if (!course) return;
    const uint32_t mgr = ld32(kActorMgr);
    if (!mgr) return;
    const uint32_t actor = player_actor(0);
    if (!actor) return;
    // Profile::get keeps the list address inside the game, so each build reads
    // its own list. A mapped list address was wrong on a base disc.
    const uint32_t profile = guest_call(cpu, kProfileGet, {(uint32_t)kYoshiProfile});
    if (!profile) return;
    // A course that never draws a Yoshi can have its model archive out of memory.
    // Creating the actor there reaches animation code with no resource and stops
    // the game, so wait for a state that has it.
    if (!ld8(profile + kProfileLoaded)) {
        LOG("[cheats] Yoshi resources are not loaded yet");
        return;
    }
    const uint32_t param = mem::host_alloc(kCreateParamSize, 4);
    if (!param) return;
    for (uint32_t off = 0; off < kCreateParamSize; off += 4) st32(param + off, 0);
    const bool left = ld32(actor + kDirection) == 1;
    const float x = fval(ld32(actor + kPos)) + (left ? -kYoshiSpawnOffset : kYoshiSpawnOffset);
    st32(param + kParam0, 0);
    st32(param + kParam1, 0);
    st32(param + kProfile, profile);
    st32(param + kCreatePos, fbits(x));
    st32(param + kCreatePos + 4, ld32(actor + kPos + 4));
    st32(param + kCreatePos + 8, ld32(actor + kPos + 8));
    st32(param + kCreateAngle, 0);
    st32(param + kCreateParamEx0, 0);
    guest_call(cpu, kCreateLater, {mgr, param});
    LOG("[cheats] spawn Yoshi at %.1f, %.1f, %.1f", x, fval(ld32(param + kCreatePos + 4)), fval(ld32(param + kCreatePos + 8)));
}

}

bool enabled() { return g_enabled.load(std::memory_order_relaxed); }
void set_enabled(bool on) { g_enabled.store(on, std::memory_order_relaxed); }
bool infinite_lives() { return g_lives.load(std::memory_order_relaxed); }
void set_infinite_lives(bool on) { g_lives.store(on, std::memory_order_relaxed); }
void add_lives(int count) {
    if (!g_enabled.load(std::memory_order_relaxed)) return;
    add_lives_now(count);
}
void add_coins(int count) {
    if (!g_enabled.load(std::memory_order_relaxed)) return;
    add_coins_now(count);
}
bool infinite_time() { return g_freeze_time.load(std::memory_order_relaxed); }
void set_infinite_time(bool on) {
    g_freeze_time.store(on, std::memory_order_relaxed);
    if (!on) g_time_capture = false;
}
void set_time_seconds(int seconds) {
    if (!g_enabled.load(std::memory_order_relaxed) || seconds < 0) return;
    write_time((uint32_t)seconds << 12);
}
void add_time_seconds(int seconds) {
    if (!g_enabled.load(std::memory_order_relaxed) || seconds == 0) return;
    const uint32_t inst = course_timer();
    if (!inst) return;
    uint32_t now = ld32(inst + kTimerTime);
    if (g_freeze_time.load(std::memory_order_relaxed) && g_time_capture) now = g_locked_time;
    const int64_t next = (int64_t)now + ((int64_t)seconds << 12);
    if (next < 0) write_time(0);
    else if (next > 0xFFFFFFFFLL) write_time(0xFFFFFFFFu);
    else write_time((uint32_t)next);
}
bool rapid_fire() { return g_rapid_fire.load(std::memory_order_relaxed); }
void set_rapid_fire(bool on) { g_rapid_fire.store(on, std::memory_order_relaxed); }
bool super_star() { return g_super_star.load(std::memory_order_relaxed); }
void set_super_star(bool on) { g_super_star.store(on, std::memory_order_relaxed); }
bool invincibility() { return g_invincibility.load(std::memory_order_relaxed); }
void set_invincibility(bool on) { g_invincibility.store(on, std::memory_order_relaxed); }
bool noclip() { return g_noclip.load(std::memory_order_relaxed); }
void set_noclip(bool on) { g_noclip.store(on, std::memory_order_relaxed); }
bool force_boss_demo_land() { return g_force_boss_demo_land.load(std::memory_order_relaxed); }
void set_force_boss_demo_land(bool on) {
    g_force_boss_demo_land.store(on, std::memory_order_relaxed);
}

bool teleport(float x, float y, float z, int player) {
    if (player < 0 || player > 3) return false;
    const uint32_t actor = player_actor(player);
    if (!actor) return false;
    const float dx = x - fval(ld32(actor + kPos));
    const float dy = y - fval(ld32(actor + kPos + 4));
    const float dz = z - fval(ld32(actor + kPos + 8));
    st32(actor + kPos, fbits(x));
    st32(actor + kPos + 4, fbits(y));
    st32(actor + kPos + 8, fbits(z));
    shift_player(actor, dx, dy, dz);
    zero_motion(actor);
    if (g_fly[player].on) {
        g_fly[player].x = x;
        g_fly[player].y = y;
        g_fly[player].z = z;
    }
    return true;
}

void request_power(int mode) {
    if (mode < 0 || mode > 8) return;
    g_power_req.store(mode, std::memory_order_relaxed);
}
void spawn_yoshi() {
    if (!g_enabled.load(std::memory_order_relaxed)) return;
    g_yoshi_req.store(true, std::memory_order_relaxed);
}
int pending_power() { return g_power_req.load(std::memory_order_relaxed); }
int power() { return g_power.load(std::memory_order_relaxed); }

void before_logic(Cpu* cpu) {
    if (!cpu) return;
    uint32_t gpr[13];
    for (int i = 0; i < 13; i++) gpr[i] = cpu->r[i];
    const bool course = ld32(kCourse) != 0;
    const bool cheats_on = g_enabled.load(std::memory_order_relaxed);
    const bool star_on = cheats_on && g_super_star.load(std::memory_order_relaxed);
    const bool fly = cheats_on && g_noclip.load(std::memory_order_relaxed) && course && !title_course();
    manage_super_star(cpu, star_on, course);
    noclip_before(cpu, fly, course);
    if (!cheats_on) {
        for (int i = 0; i < 13; i++) cpu->r[i] = gpr[i];
        return;
    }
    if (g_lives.load(std::memory_order_relaxed)) keep_lives();
    keep_time(g_freeze_time.load(std::memory_order_relaxed), course);
    clear_fireball_cooldown(g_rapid_fire.load(std::memory_order_relaxed), course);
    if (g_yoshi_req.exchange(false, std::memory_order_relaxed)) spawn_yoshi_now(cpu, course);
    give_power(cpu, course);
    for (int i = 0; i < 13; i++) cpu->r[i] = gpr[i];
}

void after_logic(Cpu* cpu) {
    if (!cpu) return;
    uint32_t gpr[13];
    for (int i = 0; i < 13; i++) gpr[i] = cpu->r[i];
    const bool course = ld32(kCourse) != 0 && !title_course();
    const bool fly = g_enabled.load(std::memory_order_relaxed) && g_noclip.load(std::memory_order_relaxed);
    noclip_after(cpu, fly, course);
    for (int i = 0; i < 13; i++) cpu->r[i] = gpr[i];
}

bool noclip_fly_guards(uint32_t actor) {
    if (!actor) return false;
    if (!g_enabled.load(std::memory_order_relaxed)) return false;
    if (!g_noclip.load(std::memory_order_relaxed)) return false;
    if (!ld32(kCourse) || title_course()) return false;
    for (int player = 0; player < 4; player++) {
        if (!g_fly[player].on) continue;
        if (player_actor(player) == actor) return true;
    }
    return false;
}

bool invincibility_guards(uint32_t actor) {
    if (!actor) return false;
    if (!g_enabled.load(std::memory_order_relaxed)) return false;
    if (!g_invincibility.load(std::memory_order_relaxed)) return false;
    if (!ld32(kCourse) || title_course()) return false;
    for (int player = 0; player < 4; player++) {
        if (player_actor(player) == actor) return true;
    }
    return false;
}

// Super Star is a different cheat. These paths must not call setStar.
bool damage_immune(uint32_t actor) {
    return noclip_fly_guards(actor) || invincibility_guards(actor);
}

}

extern "C" void f_02930858_orig(Cpu* c);
extern "C" void f_029376B8_orig(Cpu* c);
extern "C" void f_02900B68_orig(Cpu* c);

// setDamage, lava, and crush all land in setDamage2. Return 0 means the hit missed.
extern "C" void hook_02930858(Cpu* c) {
    if (cheats::damage_immune(c->r[3])) {
        c->r[3] = 0;
        return;
    }
    f_02930858_orig(c);
}

// The pit below the screen does not ask setDamage2. Skip that demo while immune.
extern "C" void hook_029376B8(Cpu* c) {
    if (cheats::damage_immune(c->r[3])) return;
    f_029376B8_orig(c);
}

// FinalKoopa BattleEd phase 2 waits on isBossDemoLand; Noclip fails that gate.
extern "C" void hook_02900B68(Cpu* c) {
    if (cheats::force_boss_demo_land()) {
        c->r[3] = 1;
        return;
    }
    f_02900B68_orig(c);
}
