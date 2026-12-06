#pragma once

#include "core/env.h"

namespace map_menu {

constexpr float kBtnW = 416.f;
constexpr float kBtnH = 268.f;
constexpr float kColLeft = -424.f;
constexpr float kColMid = 0.f;
constexpr float kColRight = 424.f;
constexpr float kRowTopY = 114.f;
constexpr float kRowBotY = -114.f;
constexpr float kGroupX = 0.f;
constexpr float kGroupY = 25.f;

struct Rect {
    float x, y, w, h;
};

inline Rect tile_from_center_cxx(float cx, float cy, float w, float h) {
    Rect r;
    r.w = w;
    r.h = h;
    r.x = (cx + 640.f) - w * 0.5f;
    r.y = (360.f - cy) - h * 0.5f;
    return r;
}

bool odin_take_tile_from_center(float cx, float cy, float w, float h, float* x, float* y, float* rw, float* rh);
void odin_compare_tile_from_center(float cx, float cy, float w, float h, Rect cxx);

inline Rect tile_from_center(float cx, float cy, float w, float h) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        float ox = 0.f, oy = 0.f, ow = 0.f, oh = 0.f;
        if (odin_take_tile_from_center(cx, cy, w, h, &ox, &oy, &ow, &oh)) {
            Rect r;
            r.x = ox;
            r.y = oy;
            r.w = ow;
            r.h = oh;
            return r;
        }
    }
    env::odin_only_note_fallback();
    const Rect cxx = tile_from_center_cxx(cx, cy, w, h);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_tile_from_center(cx, cy, w, h, cxx);
    return cxx;
}

inline float bottom_column_cxx(float current_x) {
    return current_x < -50.f ? kColLeft : kColMid;
}

bool odin_take_bottom_column(float current_x, float* out);
void odin_compare_bottom_column(float current_x, float cxx);

inline float bottom_column(float current_x) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        float o = 0.f;
        if (odin_take_bottom_column(current_x, &o))
            return o;
    }
    env::odin_only_note_fallback();
    const float cxx = bottom_column_cxx(current_x);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_bottom_column(current_x, cxx);
    return cxx;
}

inline Rect column_tile_cxx(float col, float row_y) {
    return tile_from_center_cxx(kGroupX + col, kGroupY + row_y, kBtnW, kBtnH);
}

bool odin_take_column_tile(float col, float row_y, float* x, float* y, float* rw, float* rh);
void odin_compare_column_tile(float col, float row_y, Rect cxx);

inline Rect column_tile(float col, float row_y) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        float ox = 0.f, oy = 0.f, ow = 0.f, oh = 0.f;
        if (odin_take_column_tile(col, row_y, &ox, &oy, &ow, &oh)) {
            Rect r;
            r.x = ox;
            r.y = oy;
            r.w = ow;
            r.h = oh;
            return r;
        }
    }
    env::odin_only_note_fallback();
    const Rect cxx = column_tile_cxx(col, row_y);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_column_tile(col, row_y, cxx);
    return cxx;
}

inline Rect settings_tile_cxx() { return column_tile_cxx(kColRight, kRowBotY); }

bool odin_take_settings_tile(float* x, float* y, float* rw, float* rh);
void odin_compare_settings_tile(Rect cxx);

inline Rect settings_tile() {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        float ox = 0.f, oy = 0.f, ow = 0.f, oh = 0.f;
        if (odin_take_settings_tile(&ox, &oy, &ow, &oh)) {
            Rect r;
            r.x = ox;
            r.y = oy;
            r.w = ow;
            r.h = oh;
            return r;
        }
    }
    env::odin_only_note_fallback();
    const Rect cxx = settings_tile_cxx();
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_settings_tile(cxx);
    return cxx;
}

inline bool overlap_cxx(Rect a, Rect b) {
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

bool odin_take_overlap(Rect a, Rect b, bool* out);
void odin_compare_overlap(Rect a, Rect b, bool cxx);

inline bool overlap(Rect a, Rect b) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool o = false;
        if (odin_take_overlap(a, b, &o))
            return o;
    }
    env::odin_only_note_fallback();
    const bool cxx = overlap_cxx(a, b);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_overlap(a, b, cxx);
    return cxx;
}

inline bool contains_cxx(Rect r, float x, float y) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

bool odin_take_contains(Rect r, float x, float y, bool* out);
void odin_compare_contains(Rect r, float x, float y, bool cxx);

inline bool contains(Rect r, float x, float y) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool o = false;
        if (odin_take_contains(r, x, y, &o))
            return o;
    }
    env::odin_only_note_fallback();
    const bool cxx = contains_cxx(r, x, y);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_contains(r, x, y, cxx);
    return cxx;
}

inline bool window_to_screen_cxx(float nx, float ny, float win_w, float win_h, float ox, float oy, float ow, float oh,
                                 float& sx, float& sy) {
    if (!(win_w > 1.f && win_h > 1.f && ow > 1.f && oh > 1.f)) return false;
    const float px = nx * win_w;
    const float py = ny * win_h;
    if (px < ox || py < oy || px >= ox + ow || py >= oy + oh) return false;
    sx = (px - ox) / ow * 1280.f;
    sy = (py - oy) / oh * 720.f;
    return true;
}

bool odin_take_window_to_screen(float nx, float ny, float win_w, float win_h, float ox, float oy, float ow, float oh,
                                bool* ok, float* sx, float* sy);
void odin_compare_window_to_screen(float nx, float ny, float win_w, float win_h, float ox, float oy, float ow,
                                   float oh, bool cxx_ok, float cxx_sx, float cxx_sy);

inline bool window_to_screen(float nx, float ny, float win_w, float win_h, float ox, float oy, float ow, float oh,
                             float& sx, float& sy) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool o = false;
        float osx = 0.f, osy = 0.f;
        if (odin_take_window_to_screen(nx, ny, win_w, win_h, ox, oy, ow, oh, &o, &osx, &osy)) {
            if (o) {
                sx = osx;
                sy = osy;
            }
            return o;
        }
    }
    env::odin_only_note_fallback();
    const bool cxx = window_to_screen_cxx(nx, ny, win_w, win_h, ox, oy, ow, oh, sx, sy);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_window_to_screen(nx, ny, win_w, win_h, ox, oy, ow, oh, cxx, sx, sy);
    return cxx;
}

struct ButtonProbe {
    int index = -1;
    bool selected = false;
    bool rect = false;
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    char name[48] = {};
};

struct MenuProbe {
    bool open = false;
    int cursor = -1;
    int count = 0;
    ButtonProbe buttons[16];
};

void probe(MenuProbe& out);

bool enabled();
void set_enabled(bool on);

bool visible();
void prepare(float win_w, float win_h, bool overlay_open);
void draw();
bool take_open();
bool pointer(float nx, float ny);
bool click();

}
