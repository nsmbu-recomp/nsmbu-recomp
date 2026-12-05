#include "core/odin_log.h"
#include "gfx/vulkan/formats.h"

#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_format_info(uint32_t fmt, bool is_depth, uint32_t* pixel, uint32_t* bytes_per_block,
                                uint32_t* host_bytes, bool* compressed, bool* depth, bool* stencil, uint8_t* convert,
                                uint8_t* kind);
#endif

namespace gfxvk {

bool odin_take_format_info(uint32_t fmt, bool isDepth, FormatInfo* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("format_info");
    uint32_t pixel = 0;
    uint32_t bytesPerBlock = 0;
    uint32_t hostBytesPerBlock = 0;
    bool compressed = false;
    bool depth = false;
    bool stencil = false;
    uint8_t convert = 0;
    uint8_t kind = 0;
    gfx_format_info(fmt, isDepth, &pixel, &bytesPerBlock, &hostBytesPerBlock, &compressed, &depth, &stencil,
                    &convert, &kind);
    out->pixel = static_cast<VkFormat>(pixel);
    out->bytesPerBlock = bytesPerBlock;
    out->hostBytesPerBlock = hostBytesPerBlock;
    out->compressed = compressed;
    out->depth = depth;
    out->stencil = stencil;
    out->convert = static_cast<Convert>(convert);
    out->kind = static_cast<FormatInfo::Kind>(kind);
    return true;
#else
    (void)fmt;
    (void)isDepth;
    (void)out;
    return false;
#endif
}

void odin_compare_format_info(uint32_t fmt, bool isDepth, const FormatInfo& cxx) {
#if NSMBU_HAS_ODIN
    uint32_t pixel = 0;
    uint32_t bytesPerBlock = 0;
    uint32_t hostBytesPerBlock = 0;
    bool compressed = false;
    bool depth = false;
    bool stencil = false;
    uint8_t convert = 0;
    uint8_t kind = 0;
    gfx_format_info(fmt, isDepth, &pixel, &bytesPerBlock, &hostBytesPerBlock, &compressed, &depth, &stencil,
                    &convert, &kind);
    if (static_cast<uint32_t>(cxx.pixel) != pixel) {
        log_msg("[odin] DIFFER format_info field=%s cpp=%u odin=%u", "pixel", static_cast<uint32_t>(cxx.pixel), pixel);
        return;
    }
    if (cxx.bytesPerBlock != bytesPerBlock) {
        log_msg("[odin] DIFFER format_info field=%s cpp=%u odin=%u", "bytesPerBlock", cxx.bytesPerBlock,
                bytesPerBlock);
        return;
    }
    if (cxx.hostBytesPerBlock != hostBytesPerBlock) {
        log_msg("[odin] DIFFER format_info field=%s cpp=%u odin=%u", "hostBytesPerBlock", cxx.hostBytesPerBlock,
                hostBytesPerBlock);
        return;
    }
    if (cxx.compressed != compressed) {
        log_msg("[odin] DIFFER format_info field=%s cpp=%u odin=%u", "compressed", cxx.compressed ? 1 : 0,
                compressed ? 1 : 0);
        return;
    }
    if (cxx.depth != depth) {
        log_msg("[odin] DIFFER format_info field=%s cpp=%u odin=%u", "depth", cxx.depth ? 1 : 0, depth ? 1 : 0);
        return;
    }
    if (cxx.stencil != stencil) {
        log_msg("[odin] DIFFER format_info field=%s cpp=%u odin=%u", "stencil", cxx.stencil ? 1 : 0, stencil ? 1 : 0);
        return;
    }
    if (static_cast<uint8_t>(cxx.convert) != convert) {
        log_msg("[odin] DIFFER format_info field=%s cpp=%u odin=%u", "convert", static_cast<uint8_t>(cxx.convert),
                convert);
        return;
    }
    if (static_cast<uint8_t>(cxx.kind) != kind) {
        log_msg("[odin] DIFFER format_info field=%s cpp=%u odin=%u", "kind", static_cast<uint8_t>(cxx.kind), kind);
        return;
    }
#else
    (void)fmt;
    (void)isDepth;
    (void)cxx;
#endif
}

} // namespace gfxvk