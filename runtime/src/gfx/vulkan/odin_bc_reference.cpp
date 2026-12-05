#include "core/odin_log.h"
#include "gfx/vulkan/bc_reference.h"

#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_bc_pixel(const uint8_t* block, int block_len, unsigned type, bool sign, unsigned pixel,
                             uint8_t* out);
extern "C" void gfx_bc_channel(const uint8_t* block, int block_len, unsigned pixel, bool sign, int* out);
#endif

namespace gfxvk::bc {

static int pixel_span(unsigned type) {
    if (type == 1 || (type >= 4 && type != 5))
        return 8;
    return 16;
}

bool odin_take_pixel(const uint8_t* block, unsigned type, bool sign, unsigned pixel, std::array<uint8_t, 4>* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    if (!block)
        return false;
    odin_only_log("pixel");
    uint8_t buf[4]{};
    gfx_bc_pixel(block, pixel_span(type), type, sign, pixel, buf);
    *out = {buf[0], buf[1], buf[2], buf[3]};
    return true;
#else
    (void)block;
    (void)type;
    (void)sign;
    (void)pixel;
    (void)out;
    return false;
#endif
}

void odin_compare_pixel(const uint8_t* block, unsigned type, bool sign, unsigned pixel,
                        const std::array<uint8_t, 4>& cxx) {
#if NSMBU_HAS_ODIN
    if (!block)
        return;
    uint8_t buf[4]{};
    gfx_bc_pixel(block, pixel_span(type), type, sign, pixel, buf);
    for (unsigned n = 0; n < 4; ++n) {
        if (cxx[n] != buf[n]) {
            log_msg("[odin] DIFFER pixel n=%u cpp=%u odin=%u", n, cxx[n], buf[n]);
            return;
        }
    }
#else
    (void)block;
    (void)type;
    (void)sign;
    (void)pixel;
    (void)cxx;
#endif
}

bool odin_take_channel(const uint8_t* p, unsigned pixel, bool sign, int* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    if (!p)
        return false;
    odin_only_log("channel");
    int val = 0;
    gfx_bc_channel(p, 8, pixel, sign, &val);
    *out = val;
    return true;
#else
    (void)p;
    (void)pixel;
    (void)sign;
    (void)out;
    return false;
#endif
}

void odin_compare_channel(const uint8_t* p, unsigned pixel, bool sign, int cxx) {
#if NSMBU_HAS_ODIN
    if (!p)
        return;
    int odin_val = 0;
    gfx_bc_channel(p, 8, pixel, sign, &odin_val);
    if (cxx != odin_val)
        log_msg("[odin] DIFFER channel cpp=%d odin=%d", cxx, odin_val);
#else
    (void)p;
    (void)pixel;
    (void)sign;
    (void)cxx;
#endif
}

} // namespace gfxvk::bc