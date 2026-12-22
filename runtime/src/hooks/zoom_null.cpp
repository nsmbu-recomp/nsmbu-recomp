#include "hooks/zoom_guard.h"

#include "core/runtime.h"
#include "ppc.h"

constexpr uint32_t kZoomZero = mem::kFixedStart + 0xF000u;

static void clear_zoom_zero() {
    for (uint32_t i = 0; i < 0x20; i += 4) st32(kZoomZero + i, 0);
}

static void use_zero_flag(uint32_t& reg) {
    if (!guest_low_page_unmapped(reg)) return;
    clear_zoom_zero();
    reg = kZoomZero;
}

extern "C" void site_029B00D8(Cpu* c) { use_zero_flag(c->r[12]); }

extern "C" void site_029A9A48(Cpu* c) { use_zero_flag(c->r[31]); }

extern "C" void site_029ACB5C(Cpu* c) { use_zero_flag(c->r[22]); }

extern "C" void site_029B03C4(Cpu* c) { use_zero_flag(c->r[31]); }

extern "C" void site_029B03C8(Cpu* c) { use_zero_flag(c->r[3]); }
