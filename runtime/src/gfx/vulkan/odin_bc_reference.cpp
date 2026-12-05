#include "core/odin_log.h"
#include "gfx/vulkan/bc_reference.h"

#include <cstdint>
#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_bc_pixel(const uint8_t* block, int block_len, unsigned type, bool sign, unsigned pixel,
                             uint8_t* out);
extern "C" void gfx_bc_channel(const uint8_t* block, int block_len, unsigned pixel, bool sign, int* out);
extern "C" void gfx_bc_decode(const uint8_t* blocks, int blocks_len, unsigned w, unsigned h, unsigned slices,
                              unsigned mode, uint8_t* out, int out_cap, int* out_len, int* status);
extern "C" void gfx_bc_block_bytes(unsigned bc_type, unsigned* out);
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

bool odin_take_decode(const std::vector<uint8_t>& blocks, unsigned w, unsigned h, unsigned slices, unsigned mode,
                      std::vector<uint8_t>* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("decode");
    const uint8_t* data = blocks.empty() ? nullptr : blocks.data();
    const int blocks_len = static_cast<int>(blocks.size());
    int odin_len = 0;
    int odin_status = 0;
    gfx_bc_decode(data, blocks_len, w, h, slices, mode, nullptr, 0, &odin_len, &odin_status);
    if (odin_status != 0)
        return true;
    out->resize(static_cast<size_t>(odin_len));
    gfx_bc_decode(data, blocks_len, w, h, slices, mode, out->data(), static_cast<int>(out->size()), &odin_len,
                  &odin_status);
    if (odin_status != 0) {
        out->clear();
        return true;
    }
    return true;
#else
    (void)blocks;
    (void)w;
    (void)h;
    (void)slices;
    (void)mode;
    (void)out;
    return false;
#endif
}

void odin_compare_decode(const std::vector<uint8_t>& blocks, unsigned w, unsigned h, unsigned slices, unsigned mode,
                         int cxx_status, const std::vector<uint8_t>& cxx) {
#if NSMBU_HAS_ODIN
    const uint8_t* data = blocks.empty() ? nullptr : blocks.data();
    const int blocks_len = static_cast<int>(blocks.size());
    int odin_len = 0;
    int odin_status = 0;
    gfx_bc_decode(data, blocks_len, w, h, slices, mode, nullptr, 0, &odin_len, &odin_status);
    if (cxx_status != odin_status) {
        log_msg("[odin] DIFFER decode field=status cpp=%u odin=%u", static_cast<unsigned>(cxx_status),
                static_cast<unsigned>(odin_status));
        return;
    }
    if (cxx_status != 0)
        return;
    if (cxx.size() != static_cast<size_t>(odin_len)) {
        log_msg("[odin] DIFFER decode field=len cpp=%u odin=%u", static_cast<unsigned>(cxx.size()),
                static_cast<unsigned>(odin_len));
        return;
    }
    std::vector<uint8_t> odin_buf(cxx.size());
    gfx_bc_decode(data, blocks_len, w, h, slices, mode, odin_buf.data(), static_cast<int>(odin_buf.size()), &odin_len,
                  &odin_status);
    for (size_t i = 0; i < cxx.size(); ++i) {
        if (cxx[i] != odin_buf[i]) {
            log_msg("[odin] DIFFER decode field=byte %u cpp=%u odin=%u", static_cast<unsigned>(i),
                    static_cast<unsigned>(cxx[i]), static_cast<unsigned>(odin_buf[i]));
            return;
        }
    }
#else
    (void)blocks;
    (void)w;
    (void)h;
    (void)slices;
    (void)mode;
    (void)cxx_status;
    (void)cxx;
#endif
}

bool odin_take_block_bytes(unsigned type, unsigned* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("block_bytes");
    unsigned val = 0;
    gfx_bc_block_bytes(type, &val);
    *out = val;
    return true;
#else
    (void)type;
    (void)out;
    return false;
#endif
}

void odin_compare_block_bytes(unsigned type, unsigned cxx) {
#if NSMBU_HAS_ODIN
    unsigned odin_val = 0;
    gfx_bc_block_bytes(type, &odin_val);
    if (cxx != odin_val)
        log_msg("[odin] DIFFER block_bytes cpp=%u odin=%u", cxx, odin_val);
#else
    (void)type;
    (void)cxx;
#endif
}

} // namespace gfxvk::bc