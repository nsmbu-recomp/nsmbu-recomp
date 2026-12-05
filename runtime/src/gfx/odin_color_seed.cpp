#include "core/odin_log.h"
#include "gfx/color_seed.h"

#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" bool gfx_seed_new_color_target(bool forRendering, bool isDepth, uint32_t slices, bool is2d, bool compressed,
                                          uint32_t guestWidth, uint32_t guestHeight, uint32_t texWidth,
                                          uint32_t texHeight);
#endif

bool gfx::odin_take_color_seed(bool forRendering, bool isDepth, uint32_t slices, bool is2d, bool compressed,
                               uint32_t guestWidth, uint32_t guestHeight, uint32_t texWidth, uint32_t texHeight,
                               bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("color_seed");
    *out = gfx_seed_new_color_target(forRendering, isDepth, slices, is2d, compressed, guestWidth, guestHeight, texWidth,
                                     texHeight);
    return true;
#else
    (void)forRendering;
    (void)isDepth;
    (void)slices;
    (void)is2d;
    (void)compressed;
    (void)guestWidth;
    (void)guestHeight;
    (void)texWidth;
    (void)texHeight;
    (void)out;
    return false;
#endif
}

void gfx::odin_compare_color_seed(bool forRendering, bool isDepth, uint32_t slices, bool is2d, bool compressed,
                                  uint32_t guestWidth, uint32_t guestHeight, uint32_t texWidth, uint32_t texHeight,
                                  bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = gfx_seed_new_color_target(forRendering, isDepth, slices, is2d, compressed, guestWidth, guestHeight,
                                                texWidth, texHeight);
    if (cxx != odin) {
        log_msg("[odin] DIFFER seed_new_color_target forRendering=%d isDepth=%d slices=%u is2d=%d compressed=%d "
                "guest=%u x %u tex=%u x %u cpp=%d odin=%d",
                (int)forRendering, (int)isDepth, slices, (int)is2d, (int)compressed, guestWidth, guestHeight, texWidth,
                texHeight, (int)cxx, (int)odin);
    }
#else
    (void)forRendering;
    (void)isDepth;
    (void)slices;
    (void)is2d;
    (void)compressed;
    (void)guestWidth;
    (void)guestHeight;
    (void)texWidth;
    (void)texHeight;
    (void)cxx;
#endif
}
