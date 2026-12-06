
#pragma once
#include "core/env.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace aspect::panes {
enum class Role { Content, Fill, Hud, Projected };
struct Transform { float x, y, sx, sy; };
bool odin_take_transform(int role, float x, float y, float sx, float sy, float kx, float ky, Transform* out);
void odin_compare_transform(int role, float x, float y, float sx, float sy, float kx, float ky, const Transform& cxx);
inline Transform transform_cxx(Role role, float x, float y, float sx, float sy, float kx, float ky) {
    Transform t{x,y,sx,sy};
    if (role == Role::Fill) { t.sx *= kx; t.sy *= ky; }
    if (role == Role::Projected) { t.x *= kx; t.y *= ky; }
    if (role == Role::Hud) {
        if (x <= -300) t.x -= 640*(kx-1);
        if (x >= 300) t.x += 640*(kx-1);
        if (y <= -200) t.y -= 360*(ky-1);
        if (y >= 200) t.y += 360*(ky-1);
    }
    return t;
}

inline Transform transform(Role role, float x, float y, float sx, float sy, float kx, float ky) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        Transform odin{};
        if (odin_take_transform(int(role), x, y, sx, sy, kx, ky, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const Transform cxx = transform_cxx(role, x, y, sx, sy, kx, ky);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_transform(int(role), x, y, sx, sy, kx, ky, cxx);
    return cxx;
}
inline bool fill_name(std::string_view name) {

    constexpr std::string_view names[] = {
        "PF_PauseTV_00", "PF_PauseDRC_00", "BootBase_00", "BootDeco_00",
        "P_Base_00", "P_Base_01", "PF_BG_00", "P_BG_00", "W_BG_00",
        "P_NoDataBG_00", "P_Dark_00", "P_Dark_01", "P_Light_00", "P_Light_01",
        "P_Wave00", "P_Wave_01", "P_OpeningPic_00", "W_Wipe_00",
        "P_BgPattern_00", "W_Shutter_00", "W_FadeWipe_00", "W_FadeWipe_01", "P_FadeWipe_00"};
    for (auto n : names) if (name == n) return true;
    return false;
}
bool odin_take_fill(std::string_view name, bool leaf, float x, float y, float w, float h, bool* out);
void odin_compare_fill(std::string_view name, bool leaf, float x, float y, float w, float h, bool cxx);

inline bool fill_cxx(std::string_view name, bool leaf, float x, float y, float w, float h) {
    return leaf && fill_name(name) && std::fabs(x) < 8 && std::fabs(y) < 8 && w >= 1270 && h >= 710;
}

inline bool fill(std::string_view name, bool leaf, float x, float y, float w, float h) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_fill(name, leaf, x, y, w, h, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = fill_cxx(name, leaf, x, y, w, h);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_fill(name, leaf, x, y, w, h, cxx);
    return cxx;
}
bool odin_take_parked_hud(float x, float y, bool* out);
void odin_compare_parked_hud(float x, float y, bool cxx);

inline bool parked_hud_cxx(float x, float y) {
    return std::fabs(x) > 672 || std::fabs(y) > 392;
}

inline bool parked_hud(float x, float y) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_parked_hud(x, y, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = parked_hud_cxx(x, y);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_parked_hud(x, y, cxx);
    return cxx;
}
bool odin_take_projected_root(std::string_view name, bool* out);
void odin_compare_projected_root(std::string_view name, bool cxx);

inline bool projected_root_name_cxx(std::string_view name) {
    return name == "N_EnemyHP_00" || name == "T_CommandA_00" || name == "P_SetSeatASpecial_00";
}

inline bool projected_root_name(std::string_view name) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_projected_root(name, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = projected_root_name_cxx(name);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_projected_root(name, cxx);
    return cxx;
}
bool odin_take_edge_anchor(std::string_view name, bool* out);
void odin_compare_edge_anchor(std::string_view name, bool cxx);

inline bool edge_anchor_cxx(std::string_view name) {
    constexpr std::string_view names[] = {
        "N_L_00", "N_R_00",
        "P_ArrowL_00", "P_ArrowR_00", "P_ArrowT_00", "P_ArrowU_00",
        "N_ZankiAll_00", "N_Coin_00", "N_TimerScore_00", "N_Scroll_00",
        "N_Free_00", "N_VSPlayer_00", "N_FreeZanki_00"};
    for (auto n : names) if (name == n) return true;
    return false;
}

inline bool edge_anchor(std::string_view name) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_edge_anchor(name, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = edge_anchor_cxx(name);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_edge_anchor(name, cxx);
    return cxx;
}

bool odin_take_clip(uint32_t w, uint32_t h, float kx, float ky, uint32_t* x, uint32_t* y, uint32_t* ex, uint32_t* ey);
void odin_compare_clip(uint32_t w, uint32_t h, float kx, float ky, uint32_t ix, uint32_t iy, uint32_t iex, uint32_t iey,
                       uint32_t x, uint32_t y, uint32_t ex, uint32_t ey);

inline void clip_cxx(uint32_t w, uint32_t h, float kx, float ky, uint32_t& x, uint32_t& y, uint32_t& ex, uint32_t& ey) {
    if (kx == 1 && ky == 1) return;

    uint32_t left = uint32_t(std::ceil((w - w / kx) * .5f - .01f));
    uint32_t top = uint32_t(std::ceil((h - h / ky) * .5f - .01f));
    x = std::max(x, left); y = std::max(y, top);
    ex = std::min(ex, w - left); ey = std::min(ey, h - top);
}

inline void clip(uint32_t w, uint32_t h, float kx, float ky, uint32_t& x, uint32_t& y, uint32_t& ex, uint32_t& ey) {
    const uint32_t ix = x, iy = y, iex = ex, iey = ey;
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint32_t ox = ix, oy = iy, oex = iex, oey = iey;
        if (odin_take_clip(w, h, kx, ky, &ox, &oy, &oex, &oey)) {
            x = ox;
            y = oy;
            ex = oex;
            ey = oey;
            return;
        }
    }
    env::odin_only_note_fallback();
    clip_cxx(w, h, kx, ky, x, y, ex, ey);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_clip(w, h, kx, ky, ix, iy, iex, iey, x, y, ex, ey);
}
}
