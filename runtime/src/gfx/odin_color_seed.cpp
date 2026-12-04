#include "gfx/color_seed.h"

#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" bool gfx_seed_new_color_target(bool forRendering, bool isDepth, uint32_t slices, bool is2d, bool compressed,
                                          uint32_t guestWidth, uint32_t guestHeight, uint32_t texWidth,
                                          uint32_t texHeight);
#endif

void gfx::odin_compare_color_seed(bool forRendering, bool isDepth, uint32_t slices, bool is2d, bool compressed,
                                  uint32_t guestWidth, uint32_t guestHeight, uint32_t texWidth, uint32_t texHeight,
                                  bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = gfx_seed_new_color_target(forRendering, isDepth, slices, is2d, compressed, guestWidth, guestHeight,
                                                texWidth, texHeight);
    log_msg("[odin] seed_new_color_target forRendering=%d isDepth=%d slices=%u is2d=%d compressed=%d guest=%u x %u "
            "tex=%u x %u cpp=%d odin=%d %s",
            (int)forRendering, (int)isDepth, slices, (int)is2d, (int)compressed, guestWidth, guestHeight, texWidth,
            texHeight, (int)cxx, (int)odin, cxx == odin ? "match" : "differ");
#else
    log_msg("[odin] seed_new_color_target forRendering=%d isDepth=%d slices=%u is2d=%d compressed=%d guest=%u x %u "
            "tex=%u x %u cpp=%d odin=absent",
            (int)forRendering, (int)isDepth, slices, (int)is2d, (int)compressed, guestWidth, guestHeight, texWidth,
            texHeight, (int)cxx);
#endif
}
