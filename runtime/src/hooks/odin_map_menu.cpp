#include "core/odin_log.h"
#include "hooks/map_menu_settings.h"

#include <cmath>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void map_menu_tile_from_center(float cx, float cy, float w, float h, float* x, float* y, float* rw,
                                          float* rh);
extern "C" float map_menu_bottom_column(float current_x);
extern "C" void map_menu_column_tile(float col, float row_y, float* x, float* y, float* rw, float* rh);
extern "C" void map_menu_settings_tile(float* x, float* y, float* rw, float* rh);
extern "C" bool map_menu_overlap(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh);
extern "C" bool map_menu_contains(float rx, float ry, float rw, float rh, float x, float y);
extern "C" bool map_menu_window_to_screen(float nx, float ny, float win_w, float win_h, float ox, float oy, float ow,
                                          float oh, float* sx, float* sy);
#endif

namespace {

bool floats_agree(float cxx, float odin) {
    if (std::isnan(cxx) && std::isnan(odin))
        return true;
    if (std::isinf(cxx) && std::isinf(odin))
        return (cxx > 0.f) == (odin > 0.f);
    return std::fabs(cxx - odin) <= 1e-5f;
}

} // namespace

bool map_menu::odin_take_tile_from_center(float cx, float cy, float w, float h, float* x, float* y, float* rw,
                                          float* rh) {
#if NSMBU_HAS_ODIN
    if (!x || !y || !rw || !rh)
        return false;
    odin_only_log("tile_from_center");
    map_menu_tile_from_center(cx, cy, w, h, x, y, rw, rh);
    return true;
#else
    (void)cx;
    (void)cy;
    (void)w;
    (void)h;
    (void)x;
    (void)y;
    (void)rw;
    (void)rh;
    return false;
#endif
}

bool map_menu::odin_take_settings_tile(float* x, float* y, float* rw, float* rh) {
#if NSMBU_HAS_ODIN
    if (!x || !y || !rw || !rh)
        return false;
    odin_only_log("settings_tile");
    map_menu_settings_tile(x, y, rw, rh);
    return true;
#else
    (void)x;
    (void)y;
    (void)rw;
    (void)rh;
    return false;
#endif
}

bool map_menu::odin_take_column_tile(float col, float row_y, float* x, float* y, float* rw, float* rh) {
#if NSMBU_HAS_ODIN
    if (!x || !y || !rw || !rh)
        return false;
    odin_only_log("column_tile");
    map_menu_column_tile(col, row_y, x, y, rw, rh);
    return true;
#else
    (void)col;
    (void)row_y;
    (void)x;
    (void)y;
    (void)rw;
    (void)rh;
    return false;
#endif
}

bool map_menu::odin_take_bottom_column(float current_x, float* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("bottom_column");
    *out = map_menu_bottom_column(current_x);
    return true;
#else
    (void)current_x;
    (void)out;
    return false;
#endif
}

void map_menu::odin_compare_settings_tile(Rect cxx) {
#if NSMBU_HAS_ODIN
    float ox = 0.f, oy = 0.f, ow = 0.f, oh = 0.f;
    map_menu_settings_tile(&ox, &oy, &ow, &oh);
    if (!floats_agree(cxx.x, ox)) {
        
        return;
    }
    if (!floats_agree(cxx.y, oy)) {
        
        return;
    }
    if (!floats_agree(cxx.w, ow)) {
        
        return;
    }
    if (!floats_agree(cxx.h, oh)) {
        
        return;
    }
#else
    (void)cxx;
#endif
}

void map_menu::odin_compare_column_tile(float col, float row_y, Rect cxx) {
#if NSMBU_HAS_ODIN
    float ox = 0.f, oy = 0.f, ow = 0.f, oh = 0.f;
    map_menu_column_tile(col, row_y, &ox, &oy, &ow, &oh);
    if (!floats_agree(cxx.x, ox)) {
        
        return;
    }
    if (!floats_agree(cxx.y, oy)) {
        
        return;
    }
    if (!floats_agree(cxx.w, ow)) {
        
        return;
    }
    if (!floats_agree(cxx.h, oh)) {
        
        return;
    }
#else
    (void)col;
    (void)row_y;
    (void)cxx;
#endif
}

void map_menu::odin_compare_bottom_column(float current_x, float cxx) {
#if NSMBU_HAS_ODIN
    const float odin = map_menu_bottom_column(current_x);
    
#else
    (void)current_x;
    (void)cxx;
#endif
}

bool map_menu::odin_take_overlap(Rect a, Rect b, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("overlap");
    *out = map_menu_overlap(a.x, a.y, a.w, a.h, b.x, b.y, b.w, b.h);
    return true;
#else
    (void)a;
    (void)b;
    (void)out;
    return false;
#endif
}

void map_menu::odin_compare_overlap(Rect a, Rect b, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = map_menu_overlap(a.x, a.y, a.w, a.h, b.x, b.y, b.w, b.h);
    
#else
    (void)a;
    (void)b;
    (void)cxx;
#endif
}

bool map_menu::odin_take_contains(Rect r, float x, float y, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("contains");
    *out = map_menu_contains(r.x, r.y, r.w, r.h, x, y);
    return true;
#else
    (void)r;
    (void)x;
    (void)y;
    (void)out;
    return false;
#endif
}

void map_menu::odin_compare_contains(Rect r, float x, float y, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = map_menu_contains(r.x, r.y, r.w, r.h, x, y);
    
#else
    (void)r;
    (void)x;
    (void)y;
    (void)cxx;
#endif
}

bool map_menu::odin_take_window_to_screen(float nx, float ny, float win_w, float win_h, float ox, float oy, float ow,
                                          float oh, bool* ok, float* sx, float* sy) {
#if NSMBU_HAS_ODIN
    if (!ok || !sx || !sy)
        return false;
    odin_only_log("window_to_screen");
    *ok = map_menu_window_to_screen(nx, ny, win_w, win_h, ox, oy, ow, oh, sx, sy);
    return true;
#else
    (void)nx;
    (void)ny;
    (void)win_w;
    (void)win_h;
    (void)ox;
    (void)oy;
    (void)ow;
    (void)oh;
    (void)ok;
    (void)sx;
    (void)sy;
    return false;
#endif
}

void map_menu::odin_compare_window_to_screen(float nx, float ny, float win_w, float win_h, float ox, float oy,
                                               float ow, float oh, bool cxx_ok, float cxx_sx, float cxx_sy) {
#if NSMBU_HAS_ODIN
    float odin_sx = 0.f, odin_sy = 0.f;
    const bool odin_ok =
        map_menu_window_to_screen(nx, ny, win_w, win_h, ox, oy, ow, oh, &odin_sx, &odin_sy);
    if (cxx_ok != odin_ok) {
        
        return;
    }
    if (!cxx_ok)
        return;
    
#else
    (void)nx;
    (void)ny;
    (void)win_w;
    (void)win_h;
    (void)ox;
    (void)oy;
    (void)ow;
    (void)oh;
    (void)cxx_ok;
    (void)cxx_sx;
    (void)cxx_sy;
#endif
}

void map_menu::odin_compare_tile_from_center(float cx, float cy, float w, float h, Rect cxx) {
#if NSMBU_HAS_ODIN
    float ox = 0.f, oy = 0.f, ow = 0.f, oh = 0.f;
    map_menu_tile_from_center(cx, cy, w, h, &ox, &oy, &ow, &oh);
    if (!floats_agree(cxx.x, ox)) {
        
        return;
    }
    if (!floats_agree(cxx.y, oy)) {
        
        return;
    }
    if (!floats_agree(cxx.w, ow)) {
        
        return;
    }
    if (!floats_agree(cxx.h, oh)) {
        
        return;
    }
#else
    (void)cx;
    (void)cy;
    (void)w;
    (void)h;
    (void)cxx;
#endif
}