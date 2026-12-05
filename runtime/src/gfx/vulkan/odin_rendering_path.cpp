#include "core/odin_log.h"
#include "gfx/vulkan/rendering_path.h"

#include <cstdint>
#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_choose_rendering_path(uint32_t api, bool core, bool khr, uint32_t vendor, uint32_t driver,
        bool windows, const char* force, uint32_t* path_out, int* reason_out);
#endif

namespace {

const char* choose_rendering_path_reason(int code) {
    switch (code) {
    case 0: return "Vulkan older than 1.1";
    case 1: return "NSMBU_VK_FORCE_RENDERPASS=1";
    case 2: return "driver rule: Intel Windows < 101.5000";
    case 3: return "NSMBU_VK_FORCE_RENDERPASS=0";
    case 4: return "Vulkan 1.3 dynamic rendering";
    case 5: return "NSMBU_VK_FORCE_RENDERPASS=0";
    case 6: return "VK_KHR_dynamic_rendering";
    case 7: return "NSMBU_VK_FORCE_RENDERPASS=0 but dynamic rendering unavailable";
    case 8: return "dynamic rendering unavailable";
    default: return nullptr;
    }
}

} // namespace

bool gfxvk::odin_take_choose_rendering_path(RenderingCapabilities caps, uint32_t vendor, uint32_t driver, bool windows,
        const char* force, RenderingChoice* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("choose_rendering_path");
    uint32_t path = 0;
    int reason = 0;
    gfx_choose_rendering_path(caps.api, caps.core, caps.khr, vendor, driver, windows, force, &path, &reason);
    const char* reason_str = choose_rendering_path_reason(reason);
    if (!reason_str)
        return false;
    out->path = static_cast<RenderingPath>(path);
    out->reason = reason_str;
    return true;
#else
    (void)caps;
    (void)vendor;
    (void)driver;
    (void)windows;
    (void)force;
    (void)out;
    return false;
#endif
}

void gfxvk::odin_compare_choose_rendering_path(RenderingCapabilities caps, uint32_t vendor, uint32_t driver, bool windows,
        const char* force, const RenderingChoice& cxx) {
#if NSMBU_HAS_ODIN
    uint32_t odin_path = 0;
    int odin_reason = 0;
    gfx_choose_rendering_path(caps.api, caps.core, caps.khr, vendor, driver, windows, force, &odin_path, &odin_reason);
    const uint32_t cxx_path = static_cast<uint32_t>(cxx.path);
    if (cxx_path != odin_path) {
        log_msg("[odin] DIFFER choose_rendering_path field=%s cpp=%u odin=%u", "path", cxx_path, odin_path);
        return;
    }
    const char* odin_reason_str = choose_rendering_path_reason(odin_reason);
    const char* cxx_reason = cxx.reason;
    if (!cxx_reason || !odin_reason_str || std::strcmp(cxx_reason, odin_reason_str) != 0) {
        log_msg("[odin] DIFFER choose_rendering_path field=%s cpp=%s odin=%s", "reason",
                cxx_reason ? cxx_reason : "(null)", odin_reason_str ? odin_reason_str : "(null)");
    }
#else
    (void)caps;
    (void)vendor;
    (void)driver;
    (void)windows;
    (void)force;
    (void)cxx;
#endif
}