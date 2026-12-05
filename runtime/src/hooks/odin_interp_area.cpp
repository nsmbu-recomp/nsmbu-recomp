#include "core/odin_log.h"
#include "hooks/interp_area.h"

#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" bool interp_area_camera_layers_ready(uint32_t count, uint32_t tv, uint32_t drc);
#endif

bool interp::odin_take_area_camera_layers_ready(uint32_t count, uint32_t tv, uint32_t drc, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("area_camera_layers_ready");
    *out = interp_area_camera_layers_ready(count, tv, drc);
    return true;
#else
    (void)count;
    (void)tv;
    (void)drc;
    (void)out;
    return false;
#endif
}

void interp::odin_compare_area_camera_layers_ready(uint32_t count, uint32_t tv, uint32_t drc, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = interp_area_camera_layers_ready(count, tv, drc);
    if (cxx != odin)
        log_msg("[odin] DIFFER area_camera_layers_ready count=%u tv=%08x drc=%08x cpp=%d odin=%d", count, tv, drc,
                (int)cxx, (int)odin);
#else
    (void)count;
    (void)tv;
    (void)drc;
    (void)cxx;
#endif
}