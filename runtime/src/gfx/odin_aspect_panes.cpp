#include "gfx/aspect_panes.h"

#include "core/odin_log.h"

#include <cmath>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void aspect_pane_fill(const uint8_t* name, int n, bool leaf, float x, float y, float w, float h, bool* out);
extern "C" void aspect_pane_transform(int role, float x, float y, float sx, float sy, float kx, float ky, float* ox,
                                      float* oy, float* osx, float* osy);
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

}  // namespace aspect::panes
