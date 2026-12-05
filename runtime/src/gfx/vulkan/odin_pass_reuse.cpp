#include "core/odin_log.h"
#include "gfx/vulkan/pass_reuse.h"

#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_subset_candidates(void** pass_colors, uint32_t* pass_slices, uint32_t* pass_addr, void* pass_depth,
                                      uint32_t pass_depth_slice, uint32_t pass_w, uint32_t pass_h, void** draw_colors,
                                      uint32_t* draw_slices, void* draw_depth, uint32_t draw_depth_slice, uint32_t draw_w,
                                      uint32_t draw_h, uint32_t* absent);
extern "C" void gfx_subset_absent(void** pass_colors, uint32_t* pass_slices, uint32_t* pass_addr, uint32_t* pass_bytes,
                                  uint32_t* pass_mip_addr, void* pass_depth, uint32_t pass_depth_slice, uint32_t pass_w,
                                  uint32_t pass_h, void** draw_colors, uint32_t* draw_slices, void* draw_depth,
                                  uint32_t draw_depth_slice, uint32_t draw_w, uint32_t draw_h, const uint32_t* sampled,
                                  size_t sampled_count, uint32_t* absent);
#endif

namespace gfxvk::pass_reuse {

static void call_gfx_subset_candidates(const Targets& pass, const Targets& draw, uint32_t* absent) {
#if NSMBU_HAS_ODIN
    void* pass_colors[8];
    void* draw_colors[8];
    for (int i = 0; i < 8; i++) {
        pass_colors[i] = const_cast<void*>(pass.colors[i]);
        draw_colors[i] = const_cast<void*>(draw.colors[i]);
    }
    gfx_subset_candidates(pass_colors, const_cast<uint32_t*>(pass.slices.data()),
                          const_cast<uint32_t*>(pass.addr.data()), const_cast<void*>(pass.depth),
                          pass.depthSlice, pass.width, pass.height, draw_colors,
                          const_cast<uint32_t*>(draw.slices.data()),
                          const_cast<void*>(draw.depth), draw.depthSlice, draw.width, draw.height, absent);
#else
    (void)pass;
    (void)draw;
    (void)absent;
#endif
}

bool odin_take_subset_candidates(const Targets& pass, const Targets& draw, uint32_t* absent) {
#if NSMBU_HAS_ODIN
    if (!absent)
        return false;
    odin_only_log("subset_candidates");
    call_gfx_subset_candidates(pass, draw, absent);
    return true;
#else
    (void)pass;
    (void)draw;
    (void)absent;
    return false;
#endif
}

void odin_compare_subset_candidates(const Targets& pass, const Targets& draw, uint32_t cxx) {
#if NSMBU_HAS_ODIN
    uint32_t odin = 0;
    call_gfx_subset_candidates(pass, draw, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER subset_candidates cpp=%08x odin=%08x", cxx, odin);
#else
    (void)pass;
    (void)draw;
    (void)cxx;
#endif
}

static void call_gfx_subset_absent(const Targets& pass, const Targets& draw, const uint32_t* sampled, size_t sampledCount,
                                   uint32_t* absent) {
#if NSMBU_HAS_ODIN
    void* pass_colors[8];
    void* draw_colors[8];
    for (int i = 0; i < 8; i++) {
        pass_colors[i] = const_cast<void*>(pass.colors[i]);
        draw_colors[i] = const_cast<void*>(draw.colors[i]);
    }
    gfx_subset_absent(pass_colors, const_cast<uint32_t*>(pass.slices.data()), const_cast<uint32_t*>(pass.addr.data()),
                      const_cast<uint32_t*>(pass.bytes.data()), const_cast<uint32_t*>(pass.mipAddr.data()),
                      const_cast<void*>(pass.depth), pass.depthSlice, pass.width, pass.height, draw_colors,
                      const_cast<uint32_t*>(draw.slices.data()), const_cast<void*>(draw.depth), draw.depthSlice,
                      draw.width, draw.height, sampled, sampledCount, absent);
#else
    (void)pass;
    (void)draw;
    (void)sampled;
    (void)sampledCount;
    (void)absent;
#endif
}

bool odin_take_subset_absent(const Targets& pass, const Targets& draw, const uint32_t* sampled, size_t sampledCount,
                             uint32_t* absent) {
#if NSMBU_HAS_ODIN
    if (!absent)
        return false;
    odin_only_log("subset_absent");
    call_gfx_subset_absent(pass, draw, sampled, sampledCount, absent);
    return true;
#else
    (void)pass;
    (void)draw;
    (void)sampled;
    (void)sampledCount;
    (void)absent;
    return false;
#endif
}

void odin_compare_subset_absent(const Targets& pass, const Targets& draw, const uint32_t* sampled, size_t sampledCount,
                                uint32_t cxx) {
#if NSMBU_HAS_ODIN
    uint32_t odin = 0;
    call_gfx_subset_absent(pass, draw, sampled, sampledCount, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER subset_absent cpp=%08x odin=%08x", cxx, odin);
#else
    (void)pass;
    (void)draw;
    (void)sampled;
    (void)sampledCount;
    (void)cxx;
#endif
}

} // namespace gfxvk::pass_reuse