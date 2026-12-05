#include "core/odin_log.h"
#include "gfx/vulkan/present_trim.h"

#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_present_covers(const int* opaque, int opaque_count, int rx0, int ry0, int rx1, int ry1, bool* out);
#endif

namespace gfxvk::present_trim {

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

}  // namespace gfxvk::present_trim