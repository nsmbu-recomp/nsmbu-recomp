#pragma once

#include "guest_addr.h"
#include "ppc.h"

#include <cstdint>

namespace guest_view {

constexpr uint32_t kPlayerTable = 0x24;
constexpr uint32_t kPlayerSlotSize = 0x48;
constexpr uint32_t kPlayerActorBase = 0x20;
constexpr uint32_t kLives = 0x4;
constexpr uint32_t kCoins = 0x34;
constexpr uint32_t kCourseCoins = 0x144;
constexpr uint32_t kMode = 0x8;
constexpr uint32_t kActorMode = 0x500;
constexpr uint32_t kPosX = 0x6C;
constexpr uint32_t kPosY = 0x70;
constexpr uint32_t kPosZ = 0x74;

inline uint32_t field_game_slot() { return GD(0x101D1604); }
inline uint32_t player_mgr_slot() { return GD(0x101E6994); }
inline uint32_t area_task_slot() { return GD(0x101D1598); }
inline uint32_t course_info_slot() { return GD(0x101D18EC); }
inline uint32_t course_task_slot() { return GD(0x101D15F0); }
inline uint32_t timer_slot() { return GD(0x101D15F4); }
inline uint32_t field_game() { return ld32(field_game_slot()); }
inline uint32_t player_mgr() { return ld32(player_mgr_slot()); }
inline uint32_t area_task() { return ld32(area_task_slot()); }
inline uint32_t course_info() { return ld32(course_info_slot()); }
inline uint32_t course_task() { return ld32(course_task_slot()); }
inline uint32_t timer() { return ld32(timer_slot()); }
inline bool course_play_active() { return area_task() != 0; }

inline uint32_t field_player_slot(uint32_t field, int player) {
    return field + kPlayerTable + (uint32_t)player * kPlayerSlotSize;
}

inline uint32_t player_actor(int player) {
    const uint32_t mgr = player_mgr();
    if (!mgr || player < 0 || player > 3) return 0;
    return ld32(mgr + kPlayerActorBase + (uint32_t)player * 4u);
}

struct PlayerSnapshot {
    int player = 0;
    int32_t lives = 0;
    int32_t coins = 0;
    int32_t course_coins = 0;
    int32_t mode = 0;
    float x = 0;
    float y = 0;
    float z = 0;
};

inline bool player_snapshot(PlayerSnapshot& out, int player = 0) {
    if (player < 0 || player > 3) return false;
    const uint32_t field = field_game();
    if (!field) return false;
    const uint32_t mgr = player_mgr();
    if (!mgr) return false;
    const uint32_t slot = field_player_slot(field, player);
    const uint32_t actor = ld32(mgr + kPlayerActorBase + (uint32_t)player * 4u);
    if (!actor) return false;
    out.player = player;
    out.lives = (int32_t)ld32(slot + kLives);
    out.coins = (int32_t)ld32(slot + kCoins);
    out.course_coins = (int32_t)ld32(field + kCourseCoins);
    int32_t mode = (int32_t)ld32(slot + kMode);
    const int32_t actor_mode = (int32_t)ld32(actor + kActorMode);
    if (actor_mode >= 0 && actor_mode <= 8) mode = actor_mode;
    out.mode = mode;
    out.x = ldf32(actor + kPosX);
    out.y = ldf32(actor + kPosY);
    out.z = ldf32(actor + kPosZ);
    return true;
}

inline bool set_player_mode(int player, int mode) {
    if (player < 0 || player > 3 || mode < 0 || mode > 8) return false;
    const uint32_t field = field_game();
    if (!field) return false;
    const uint32_t actor = player_actor(player);
    if (!actor) return false;
    const uint32_t slot = field_player_slot(field, player);
    st32(slot + kMode, (uint32_t)mode);
    st32(actor + kActorMode, (uint32_t)mode);
    return true;
}

}
