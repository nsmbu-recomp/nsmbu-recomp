#include "hooks/zoom_guard.h"

#include "core/runtime.h"
#include "ppc.h"

// Eight zero bytes, plus the fallback ZoomHioData at +0x10 when getZoomHioData's
// object itself is in the null page. Cleared on use so a save state cannot leave a value here.
constexpr uint32_t kZoomZero = mem::kFixedStart + 0xF000u;

static void clear_zoom_zero() {
    for (uint32_t i = 0; i < 0x20; i += 4) st32(kZoomZero + i, 0);
}

static void use_zero_flag(uint32_t& reg) {
    if (!zoom_guest_absent(reg)) return;
    clear_zoom_zero();
    reg = kZoomZero;
}

extern "C" void site_029B00D8(Cpu* c) { use_zero_flag(c->r[12]); }

extern "C" void site_029A9A48(Cpu* c) { use_zero_flag(c->r[31]); }

extern "C" void site_029ACB5C(Cpu* c) { use_zero_flag(c->r[22]); }

extern "C" void site_029B03C4(Cpu* c) { use_zero_flag(c->r[31]); }

extern "C" void site_029B03C8(Cpu* c) { use_zero_flag(c->r[3]); }
