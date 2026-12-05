#include "core/odin_log.h"
#include "gfx/vulkan/present_trim.h"

#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_present_covers(const int* opaque, int opaque_count, int rx0, int ry0, int rx1, int ry1, bool* out);
extern "C" void gfx_present_pixels(float x, float y, float w, float h, int sx0, int sy0, int sx1, int sy1, int* ox0,
                                   int* oy0, int* ox1, int* oy1);
extern "C" void gfx_present_outer_pixels(float x, float y, float w, float h, int sx0, int sy0, int sx1, int sy1,
                                         int* ox0, int* oy0, int* ox1, int* oy1);
extern "C" void gfx_plain_params(int aa, float sharp, float foot, bool* out);
#endif

namespace gfxvk::present_trim {

#if NSMBU_HAS_ODIN
static void call_gfx_plain_params(int aa, float sharp, float foot, bool* out) {
    gfx_plain_params(aa, sharp, foot, out);
}
#endif

bool odin_take_plain_params(int aa, float sharp, float foot, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out) return false;
    odin_only_log("plain_params");
    call_gfx_plain_params(aa, sharp, foot, out);
    return true;
#else
    (void)aa;
    (void)sharp;
    (void)foot;
    (void)out;
    return false;
#endif
}

void odin_compare_plain_params(int aa, float sharp, float foot, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    call_gfx_plain_params(aa, sharp, foot, &odin);
    if (cxx != odin) log_msg("[odin] DIFFER plain_params cpp=%d odin=%d", int(cxx), int(odin));
#else
    (void)aa;
    (void)sharp;
    (void)foot;
    (void)cxx;
#endif
}

static void call_gfx_present_covers(const std::vector<Rect>& opaque, const Rect& region, bool* out) {
#if NSMBU_HAS_ODIN
    std::vector<int> packed;
    packed.reserve(opaque.size() * 4);
    for (const Rect& r : opaque) {
        packed.push_back(r.x0);
        packed.push_back(r.y0);
        packed.push_back(r.x1);
        packed.push_back(r.y1);
    }
    gfx_present_covers(packed.data(), int(opaque.size()), region.x0, region.y0, region.x1, region.y1, out);
#else
    (void)opaque;
    (void)region;
    (void)out;
#endif
}

bool odin_take_covers(const std::vector<Rect>& opaque, const Rect& region, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out) return false;
    odin_only_log("covers");
    call_gfx_present_covers(opaque, region, out);
    return true;
#else
    (void)opaque;
    (void)region;
    (void)out;
    return false;
#endif
}

void odin_compare_covers(const std::vector<Rect>& opaque, const Rect& region, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    call_gfx_present_covers(opaque, region, &odin);
    if (cxx != odin) log_msg("[odin] DIFFER covers cpp=%d odin=%d", int(cxx), int(odin));
#else
    (void)opaque;
    (void)region;
    (void)cxx;
#endif
}

static void call_gfx_present_pixels(float x, float y, float w, float h, const Rect& scissor, int* ox0, int* oy0,
                                    int* ox1, int* oy1) {
#if NSMBU_HAS_ODIN
    gfx_present_pixels(x, y, w, h, scissor.x0, scissor.y0, scissor.x1, scissor.y1, ox0, oy0, ox1, oy1);
#else
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)scissor;
    (void)ox0;
    (void)oy0;
    (void)ox1;
    (void)oy1;
#endif
}

bool odin_take_pixels(float x, float y, float w, float h, const Rect& scissor, Rect* out) {
#if NSMBU_HAS_ODIN
    if (!out) return false;
    odin_only_log("pixels");
    call_gfx_present_pixels(x, y, w, h, scissor, &out->x0, &out->y0, &out->x1, &out->y1);
    return true;
#else
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)scissor;
    (void)out;
    return false;
#endif
}

static void compare_pixels_field(const char* field, int cpp, int odin) {
    log_msg("[odin] DIFFER pixels field=%s cpp=%d odin=%d", field, cpp, odin);
}

void odin_compare_pixels(float x, float y, float w, float h, const Rect& scissor, const Rect& cxx) {
#if NSMBU_HAS_ODIN
    Rect odin{};
    call_gfx_present_pixels(x, y, w, h, scissor, &odin.x0, &odin.y0, &odin.x1, &odin.y1);
    if (cxx.x0 != odin.x0) {
        compare_pixels_field("x0", cxx.x0, odin.x0);
        return;
    }
    if (cxx.y0 != odin.y0) {
        compare_pixels_field("y0", cxx.y0, odin.y0);
        return;
    }
    if (cxx.x1 != odin.x1) {
        compare_pixels_field("x1", cxx.x1, odin.x1);
        return;
    }
    if (cxx.y1 != odin.y1) compare_pixels_field("y1", cxx.y1, odin.y1);
#else
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)scissor;
    (void)cxx;
#endif
}

static void call_gfx_present_outer_pixels(float x, float y, float w, float h, const Rect& scissor, int* ox0, int* oy0,
                                          int* ox1, int* oy1) {
#if NSMBU_HAS_ODIN
    gfx_present_outer_pixels(x, y, w, h, scissor.x0, scissor.y0, scissor.x1, scissor.y1, ox0, oy0, ox1, oy1);
#else
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)scissor;
    (void)ox0;
    (void)oy0;
    (void)ox1;
    (void)oy1;
#endif
}

bool odin_take_outer_pixels(float x, float y, float w, float h, const Rect& scissor, Rect* out) {
#if NSMBU_HAS_ODIN
    if (!out) return false;
    odin_only_log("outer_pixels");
    call_gfx_present_outer_pixels(x, y, w, h, scissor, &out->x0, &out->y0, &out->x1, &out->y1);
    return true;
#else
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)scissor;
    (void)out;
    return false;
#endif
}

static void compare_outer_pixels_field(const char* field, int cpp, int odin) {
    log_msg("[odin] DIFFER outer_pixels field=%s cpp=%d odin=%d", field, cpp, odin);
}

void odin_compare_outer_pixels(float x, float y, float w, float h, const Rect& scissor, const Rect& cxx) {
#if NSMBU_HAS_ODIN
    Rect odin{};
    call_gfx_present_outer_pixels(x, y, w, h, scissor, &odin.x0, &odin.y0, &odin.x1, &odin.y1);
    if (cxx.x0 != odin.x0) {
        compare_outer_pixels_field("x0", cxx.x0, odin.x0);
        return;
    }
    if (cxx.y0 != odin.y0) {
        compare_outer_pixels_field("y0", cxx.y0, odin.y0);
        return;
    }
    if (cxx.x1 != odin.x1) {
        compare_outer_pixels_field("x1", cxx.x1, odin.x1);
        return;
    }
    if (cxx.y1 != odin.y1) compare_outer_pixels_field("y1", cxx.y1, odin.y1);
#else
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)scissor;
    (void)cxx;
#endif
}

}  // namespace gfxvk::present_trim