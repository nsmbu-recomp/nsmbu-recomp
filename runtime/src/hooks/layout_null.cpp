#include "hooks/layout_guard.h"

#include "core/runtime.h"
#include "ppc.h"

#include <atomic>

constexpr uint32_t kLayoutZero = mem::kFixedStart + 0xF200u;
constexpr uint32_t kLayoutZeroBytes = 0xB0u;
constexpr uint32_t kLayoutCountZero = mem::kFixedStart + 0xF300u;

static void clear_layout_zero() {
    for (uint32_t i = 0; i < kLayoutZeroBytes; i += 4) st32(kLayoutZero + i, 0);
}

static void note_missing_part() {
    static std::atomic<int> logged{0};
    if (logged.exchange(1) == 0)
        LOG("[layout] missing parts layout; skip pane register");
}

extern "C" void site_0267236C(Cpu* c) {
    if (!guest_low_page_unmapped(c->r[3])) return;
    clear_layout_zero();
    c->r[3] = kLayoutZero;
}

extern "C" void site_02672514(Cpu* c) {
    if (!guest_low_page_unmapped(c->r[3])) return;
    note_missing_part();
    clear_layout_zero();
    c->r[3] = kLayoutZero;
}

static void skip_missing_part_list(Cpu* c) {
    if (!guest_low_page_unmapped(c->r[3])) return;
    note_missing_part();
    uint32_t n = 0;
    if (!guest_low_page_unmapped(c->r[29])) n = ld32(c->r[29]);
    if (n > 64) n = 64;
    if (!guest_low_page_unmapped(c->r[30])) {
        for (uint32_t i = 0; i < n; i++) st32(c->r[30] + i * 4, 0);
    }
    st32(kLayoutCountZero, 0);
    c->r[29] = kLayoutCountZero;
}

extern "C" void site_02672568(Cpu* c) { skip_missing_part_list(c); }
extern "C" void site_026725DC(Cpu* c) { skip_missing_part_list(c); }
extern "C" void site_02672650(Cpu* c) { skip_missing_part_list(c); }
extern "C" void site_026726C4(Cpu* c) { skip_missing_part_list(c); }

constexpr uint32_t kFlagObj = mem::kFixedStart + 0xF400u;

static void note_missing_flag() {
    static std::atomic<int> logged{0};
    if (logged.exchange(1) == 0)
        LOG("[layout] missing menu part; skip its flag");
}

static void stand_in_for_flag(Cpu* c, int reg) {
    uint32_t base = layout_flag_base(c->r[reg], kFlagObj);
    if (base == c->r[reg]) return;
    note_missing_flag();
    st8(kFlagObj + 0x44u, 0);
    c->r[reg] = base;
}

extern "C" void site_02631DD4(Cpu* c) { stand_in_for_flag(c, 10); }
