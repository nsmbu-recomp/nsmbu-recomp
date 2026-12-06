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
        
        return;
    }
    if (cxx.bytesPerBlock != bytesPerBlock) {
        
        return;
    }
    if (cxx.hostBytesPerBlock != hostBytesPerBlock) {
        
        return;
    }
    if (cxx.compressed != compressed) {
        
        return;
    }
    if (cxx.depth != depth) {
        
        return;
    }
    if (cxx.stencil != stencil) {
        
        return;
    }
    if (static_cast<uint8_t>(cxx.convert) != convert) {
        
        return;
    }
    if (static_cast<uint8_t>(cxx.kind) != kind) {
        
        return;
    }
#else
    (void)fmt;
    (void)isDepth;
    (void)cxx;
#endif
}

} // namespace gfxvk