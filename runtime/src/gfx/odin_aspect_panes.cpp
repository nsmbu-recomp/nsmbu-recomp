#include "gfx/aspect.h"
#include "gfx/aspect_panes.h"

#include "core/odin_log.h"

#include <cmath>
#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void aspect_pane_fill(const uint8_t* name, int n, bool leaf, float x, float y, float w, float h, bool* out);
extern "C" void aspect_pane_transform(int role, float x, float y, float sx, float sy, float kx, float ky, float* ox,
                                      float* oy, float* osx, float* osy);
extern "C" void aspect_pane_clip(uint32_t w, uint32_t h, float kx, float ky, uint32_t* x, uint32_t* y, uint32_t* ex,
                                 uint32_t* ey);
extern "C" void aspect_pane_parked(float x, float y, bool* out);
extern "C" void aspect_pane_projected(const uint8_t* name, int n, bool* out);
extern "C" void aspect_pane_edge(const uint8_t* name, int n, bool* out);
extern "C" void aspect_mode_from_text(const char* text, float* custom, int* out);
extern "C" void aspect_text_from_mode(int mode, float custom, char* out, size_t n);
#endif

namespace aspect::panes {

bool odin_take_fill(std::string_view name, bool leaf, float x, float y, float w, float h, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("fill");
    if (!out)
        return false;
    const auto* bytes = reinterpret_cast<const uint8_t*>(name.data());
    aspect_pane_fill(name.empty() ? nullptr : bytes, int(name.size()), leaf, x, y, w, h, out);
    return true;
#else
    (void)name;
    (void)leaf;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)out;
    return false;
#endif
}

void odin_compare_fill(std::string_view name, bool leaf, float x, float y, float w, float h, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    const auto* bytes = reinterpret_cast<const uint8_t*>(name.data());
    aspect_pane_fill(name.empty() ? nullptr : bytes, int(name.size()), leaf, x, y, w, h, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER fill field=fill cpp=%d odin=%d", int(cxx), int(odin));
#else
    (void)name;
    (void)leaf;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)cxx;
#endif
}

bool odin_take_transform(int role, float x, float y, float sx, float sy, float kx, float ky, Transform* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("transform");
    if (!out)
        return false;
    aspect_pane_transform(role, x, y, sx, sy, kx, ky, &out->x, &out->y, &out->sx, &out->sy);
    return true;
#else
    (void)role;
    (void)x;
    (void)y;
    (void)sx;
    (void)sy;
    (void)kx;
    (void)ky;
    (void)out;
    return false;
#endif
}

void odin_compare_transform(int role, float x, float y, float sx, float sy, float kx, float ky, const Transform& cxx) {
#if NSMBU_HAS_ODIN
    Transform odin{};
    aspect_pane_transform(role, x, y, sx, sy, kx, ky, &odin.x, &odin.y, &odin.sx, &odin.sy);
    const float fields[4][2] = {{cxx.x, odin.x}, {cxx.y, odin.y}, {cxx.sx, odin.sx}, {cxx.sy, odin.sy}};
    const char* names[4] = {"x", "y", "sx", "sy"};
    for (int i = 0; i < 4; ++i) {
        if (std::fabs(fields[i][0] - fields[i][1]) > 1e-5f) {
            log_msg("[odin] DIFFER transform field=%s cpp=%g odin=%g", names[i], fields[i][0], fields[i][1]);
            return;
        }
    }
#else
    (void)role;
    (void)x;
    (void)y;
    (void)sx;
    (void)sy;
    (void)kx;
    (void)ky;
    (void)cxx;
#endif
}

bool odin_take_clip(uint32_t w, uint32_t h, float kx, float ky, uint32_t* x, uint32_t* y, uint32_t* ex, uint32_t* ey) {
#if NSMBU_HAS_ODIN
    odin_only_log("clip");
    if (!x || !y || !ex || !ey)
        return false;
    aspect_pane_clip(w, h, kx, ky, x, y, ex, ey);
    return true;
#else
    (void)w;
    (void)h;
    (void)kx;
    (void)ky;
    (void)x;
    (void)y;
    (void)ex;
    (void)ey;
    return false;
#endif
}

void odin_compare_clip(uint32_t w, uint32_t h, float kx, float ky, uint32_t ix, uint32_t iy, uint32_t iex, uint32_t iey,
                       uint32_t x, uint32_t y, uint32_t ex, uint32_t ey) {
#if NSMBU_HAS_ODIN
    uint32_t ox = ix, oy = iy, oex = iex, oey = iey;
    aspect_pane_clip(w, h, kx, ky, &ox, &oy, &oex, &oey);
    if (x != ox || y != oy || ex != oex || ey != oey)
        log_msg("[odin] DIFFER clip field=rect cpp=%u,%u,%u,%u odin=%u,%u,%u,%u", x, y, ex, ey, ox, oy, oex, oey);
#else
    (void)w;
    (void)h;
    (void)kx;
    (void)ky;
    (void)ix;
    (void)iy;
    (void)iex;
    (void)iey;
    (void)x;
    (void)y;
    (void)ex;
    (void)ey;
#endif
}

bool odin_take_parked_hud(float x, float y, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("parked_hud");
    if (!out)
        return false;
    aspect_pane_parked(x, y, out);
    return true;
#else
    (void)x;
    (void)y;
    (void)out;
    return false;
#endif
}

void odin_compare_parked_hud(float x, float y, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    aspect_pane_parked(x, y, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER parked_hud field=parked cpp=%d odin=%d", int(cxx), int(odin));
#else
    (void)x;
    (void)y;
    (void)cxx;
#endif
}

bool odin_take_projected_root(std::string_view name, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("projected_root_name");
    if (!out)
        return false;
    const auto* bytes = reinterpret_cast<const uint8_t*>(name.data());
    aspect_pane_projected(name.empty() ? nullptr : bytes, int(name.size()), out);
    return true;
#else
    (void)name;
    (void)out;
    return false;
#endif
}

void odin_compare_projected_root(std::string_view name, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    const auto* bytes = reinterpret_cast<const uint8_t*>(name.data());
    aspect_pane_projected(name.empty() ? nullptr : bytes, int(name.size()), &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER projected_root_name field=root cpp=%d odin=%d", int(cxx), int(odin));
#else
    (void)name;
    (void)cxx;
#endif
}

bool odin_take_edge_anchor(std::string_view name, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("edge_anchor");
    if (!out)
        return false;
    const auto* bytes = reinterpret_cast<const uint8_t*>(name.data());
    aspect_pane_edge(name.empty() ? nullptr : bytes, int(name.size()), out);
    return true;
#else
    (void)name;
    (void)out;
    return false;
#endif
}

void odin_compare_edge_anchor(std::string_view name, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    const auto* bytes = reinterpret_cast<const uint8_t*>(name.data());
    aspect_pane_edge(name.empty() ? nullptr : bytes, int(name.size()), &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER edge_anchor field=edge cpp=%d odin=%d", int(cxx), int(odin));
#else
    (void)name;
    (void)cxx;
#endif
}

}  // namespace aspect::panes

namespace aspect {

bool odin_take_mode_from_text(const char* text, float* custom, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("mode_from_text");
    if (!custom || !out)
        return false;
    aspect_mode_from_text(text, custom, out);
    return true;
#else
    (void)text;
    (void)custom;
    (void)out;
    return false;
#endif
}

void odin_compare_mode_from_text(const char* text, float before, float custom, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    float value = before;
    aspect_mode_from_text(text, &value, &odin);
    if (cxx != odin) {
        log_msg("[odin] DIFFER mode_from_text field=mode cpp=%d odin=%d", cxx, odin);
        return;
    }
    if (cxx == kCustom && std::fabs(custom - value) > 1e-5f)
        log_msg("[odin] DIFFER mode_from_text field=custom cpp=%g odin=%g", custom, value);
#else
    (void)text;
    (void)before;
    (void)custom;
    (void)cxx;
#endif
}

bool odin_take_text_from_mode(int mode, float custom, char* out, size_t n) {
#if NSMBU_HAS_ODIN
    odin_only_log("text_from_mode");
    aspect_text_from_mode(mode, custom, out, n);
    return true;
#else
    (void)mode;
    (void)custom;
    (void)out;
    (void)n;
    return false;
#endif
}

void odin_compare_text_from_mode(int mode, float custom, const char* cxx, size_t n) {
#if NSMBU_HAS_ODIN
    if (!cxx || n == 0)
        return;
    std::vector<char> odin(n);
    aspect_text_from_mode(mode, custom, odin.data(), n);
    if (std::strcmp(cxx, odin.data()) != 0)
        log_msg("[odin] DIFFER text_from_mode field=text cpp=%s odin=%s", cxx, odin.data());
#else
    (void)mode;
    (void)custom;
    (void)cxx;
    (void)n;
#endif
}

}  // namespace aspect
