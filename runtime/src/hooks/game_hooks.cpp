

#include "input/input.h"
#include "input/motion/motion.h"
#include "core/runtime.h"
#include "hle/pro_hold.h"

extern "C" void site_02512088(Cpu* c) {
    uint32_t dst = c->r[3], src = c->r[4];
    if (!dst || !src) return;
    const float sx = ldf32(src + 0x118), sy = ldf32(src + 0x11c);
    const uint32_t src_before = ld32(src + 0x10c);
    const uint32_t analog = pro_analog_dirs(sx, sy);
    const uint32_t dst_before = ld32(dst + 0x10c);
    st32(src + 0x10c, src_before | analog);
    const uint32_t added = pro_button_hold(ld32(src + 0x10c));
    st32(dst + 0x10c, dst_before | added);
    struct Seen { uint32_t dst; uint32_t src; uint32_t analog; uint32_t added; uint32_t dst_hold; int bucket; };
    static Seen seen[4]{};
    auto side = [](float v) { return v >= 0.5f ? 1 : v <= -0.5f ? -1 : 0; };
    const int bucket = side(sx) | (side(sy) << 2);
    Seen* slot = &seen[0];
    for (Seen& s : seen) if (s.dst == dst || s.dst == 0) { slot = &s; break; }
    const uint32_t dst_after = dst_before | added;
    if (slot->dst == dst && slot->src == src_before && slot->analog == analog && slot->added == added &&
        slot->dst_hold == dst_after && slot->bucket == bucket)
        return;
    LOG("[pad] urcc dst=%08X src_hold=%08X analog=%08X add=%08X dst_before=%08X dst_after=%08X stick=%.2f,%.2f",
        dst, src_before, analog, added, dst_before, dst_after, sx, sy);
    *slot = {dst, src_before, analog, added, dst_after, bucket};
}

extern "C" void site_0261864C(Cpu* c) {
    if (c->r[3] != 0 && input::pro_controller() && motion::drives_gamepad()) c->r[3] = 0;
}

extern "C" void f_0250ECAC_orig(Cpu* c);
extern "C" void hook_0250ECAC(Cpu* c) {
    int16_t angle = 0;
    if (c->r[3] && motion::platform_tilt(angle)) st16(c->r[3] + 0x130, (uint16_t)angle);
    f_0250ECAC_orig(c);
}
