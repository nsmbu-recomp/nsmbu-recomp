#include "gfx/background_shaders.h"

#include "core/odin_log.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void bg_classify(uint8_t level, const bgshaders::TargetFacts* colors, int color_count,
                            const bgshaders::TargetFacts* depth, uint8_t* out);
#endif

namespace bgshaders {

bool odin_take_classify(uint8_t level, const TargetFacts* colors, int color_count, const TargetFacts* depth,
                        uint8_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("classify");
    if (!out)
        return false;
    bg_classify(level, colors, color_count, depth, out);
    return true;
#else
    (void)level;
    (void)colors;
    (void)color_count;
    (void)depth;
    (void)out;
    return false;
#endif
}

void odin_compare_classify(uint8_t level, const TargetFacts* colors, int color_count, const TargetFacts* depth,
                           uint8_t cxx) {
#if NSMBU_HAS_ODIN
    uint8_t odin = 0xFF;
    bg_classify(level, colors, color_count, depth, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER classify field=verdict cpp=%u odin=%u", cxx, odin);
#else
    (void)level;
    (void)colors;
    (void)color_count;
    (void)depth;
    (void)cxx;
#endif
}

}  // namespace bgshaders
