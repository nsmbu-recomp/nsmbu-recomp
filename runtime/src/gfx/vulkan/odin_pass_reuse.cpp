#include "core/odin_log.h"
#include "gfx/vulkan/pass_reuse.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

namespace {

const char* gpu_default_reason(int code) {
    switch (code) {
    case 0: return "ARM Mali";
    case 1: return "Imagination PowerVR";
    case 2: return "Mali by device name";
    case 3: return "PowerVR by device name";
    case 4: return "Qualcomm Adreno";
    case 5: return "Apple GPU / MoltenVK";
    case 6: return "not Mali or PowerVR";
    default: return nullptr;
    }
}

} // namespace

#if NSMBU_HAS_ODIN
extern "C" void gfx_gpu_default(uint32_t vendor, const char* name, bool* on, int* reason);
extern "C" void gfx_subset_candidates(void** pass_colors, uint32_t* pass_slices, uint32_t* pass_addr, void* pass_depth,
                                      uint32_t pass_depth_slice, uint32_t pass_w, uint32_t pass_h, void** draw_colors,
                                      uint32_t* draw_slices, void* draw_depth, uint32_t draw_depth_slice, uint32_t draw_w,
                                      uint32_t draw_h, uint32_t* absent);
extern "C" void gfx_subset_absent(void** pass_colors, uint32_t* pass_slices, uint32_t* pass_addr, uint32_t* pass_bytes,
                                  uint32_t* pass_mip_addr, void* pass_depth, uint32_t pass_depth_slice, uint32_t pass_w,
                                  uint32_t pass_h, void** draw_colors, uint32_t* draw_slices, void* draw_depth,
                                  uint32_t draw_depth_slice, uint32_t draw_w, uint32_t draw_h, const uint32_t* sampled,
                                  size_t sampled_count, uint32_t* absent);
extern "C" void gfx_target_bytes(uint32_t data_size, uint32_t pitch, uint32_t height, uint32_t slices,
                                 uint32_t bytes_per_block, uint32_t* out);
extern "C" void gfx_clear_mask(uint32_t absent, uint32_t* out);
#endif

namespace gfxvk::pass_reuse {

bool odin_take_gpu_default(uint32_t vendorID, const char* deviceName, bool* on, const char** why) {
#if NSMBU_HAS_ODIN
    bool odin_on = false;
    int reason = 0;
    int* reason_out = &reason;
    if (!on || !reason_out)
        return false;
    odin_only_log("gpu_default");
    gfx_gpu_default(vendorID, deviceName, &odin_on, reason_out);
    const char* reason_str = gpu_default_reason(reason);
    if (!reason_str)
        return false;
    *on = odin_on;
    if (why)
        *why = reason_str;
    return true;
#else
    (void)vendorID;
    (void)deviceName;
    (void)on;
    (void)why;
    return false;
#endif
}

void odin_compare_gpu_default(uint32_t vendorID, const char* deviceName, bool cxx_on, const char* cxx_why) {
#if NSMBU_HAS_ODIN
    bool odin_on = false;
    int reason = 0;
    gfx_gpu_default(vendorID, deviceName, &odin_on, &reason);
    if (cxx_on != odin_on) {
        char cpp_buf[32];
        char odin_buf[32];
        std::snprintf(cpp_buf, sizeof cpp_buf, "%d", static_cast<int>(cxx_on));
        std::snprintf(odin_buf, sizeof odin_buf, "%d", static_cast<int>(odin_on));
        log_msg("[odin] DIFFER gpu_default field=%s cpp=%s odin=%s", "on", cpp_buf, odin_buf);
        return;
    }
    const char* odin_why = gpu_default_reason(reason);
    if (!odin_why)
        odin_why = "";
    const char* cxx_str = cxx_why ? cxx_why : "";
    if (std::strcmp(cxx_str, odin_why) != 0)
        log_msg("[odin] DIFFER gpu_default field=%s cpp=%s odin=%s", "reason", cxx_str, odin_why);
#else
    (void)vendorID;
    (void)deviceName;
    (void)cxx_on;
    (void)cxx_why;
#endif
}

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

bool odin_take_target_bytes(uint32_t dataSize, uint32_t pitch, uint32_t height, uint32_t slices, uint32_t bytesPerBlock,
                            uint32_t* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("target_bytes");
    gfx_target_bytes(dataSize, pitch, height, slices, bytesPerBlock, out);
    return true;
#else
    (void)dataSize;
    (void)pitch;
    (void)height;
    (void)slices;
    (void)bytesPerBlock;
    (void)out;
    return false;
#endif
}

void odin_compare_target_bytes(uint32_t dataSize, uint32_t pitch, uint32_t height, uint32_t slices,
                               uint32_t bytesPerBlock, uint32_t cxx) {
#if NSMBU_HAS_ODIN
    uint32_t odin = 0;
    gfx_target_bytes(dataSize, pitch, height, slices, bytesPerBlock, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER target_bytes cpp=%u odin=%u", cxx, odin);
#else
    (void)dataSize;
    (void)pitch;
    (void)height;
    (void)slices;
    (void)bytesPerBlock;
    (void)cxx;
#endif
}

bool odin_take_clear_mask(uint32_t absent, uint32_t* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("clear_mask");
    gfx_clear_mask(absent, out);
    return true;
#else
    (void)absent;
    (void)out;
    return false;
#endif
}

void odin_compare_clear_mask(uint32_t absent, uint32_t cxx) {
#if NSMBU_HAS_ODIN
    uint32_t odin = 0;
    gfx_clear_mask(absent, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER clear_mask cpp=%u odin=%u", cxx, odin);
#else
    (void)absent;
    (void)cxx;
#endif
}

} // namespace gfxvk::pass_reuse