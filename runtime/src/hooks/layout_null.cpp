#include "hooks/layout_guard.h"

#include "core/runtime.h"
#include "ppc.h"

#include <atomic>

// Stand-in for a missing parts layout. Offset 0xAC and 0xC stay zero, so the
// lookup returns null and a root-pane store writes null.
constexpr uint32_t kLayoutZero = mem::kFixedStart + 0xF200u;
constexpr uint32_t kLayoutZeroBytes = 0xB0u;
// A count word of zero skips the pane-register loop.
constexpr uint32_t kLayoutCountZero = mem::kFixedStart + 0xF300u;

static void clear_layout_zero() {
    for (uint32_t i = 0; i < kLayoutZeroBytes; i += 4) st32(kLayoutZero + i, 0);
}

static void note_missing_part() {
    static std::atomic<int> logged{0};
    if (logged.exchange(1) == 0)
        LOG("[layout] missing parts layout; skip pane register");
}

// Multi2D::getPartsLayoutObj_: lwz r30, 0xAC(r3) after a name lookup.
// A null result must take the function's own "not found" return.
extern "C" void site_0267236C(Cpu* c) {
    if (!layout_guest_absent(c->r[3])) return;
    clear_layout_zero();
    c->r[3] = kLayoutZero;
}

// Multi2D::PaRootPaneRegister: lwz r0, 0xC(r3) on the parts layout.
extern "C" void site_02672514(Cpu* c) {
    if (!layout_guest_absent(c->r[3])) return;
    note_missing_part();
    clear_layout_zero();
    c->r[3] = kLayoutZero;
}

// PaT, PaB, PaP, and PaN load the pane count, then walk the list on the layout.
// A missing layout makes that count read as zero and clears the output slots.
static void skip_missing_part_list(Cpu* c) {
    if (!layout_guest_absent(c->r[3])) return;
    note_missing_part();
    uint32_t n = 0;
    if (!layout_guest_absent(c->r[29])) n = ld32(c->r[29]);
    if (n > 64) n = 64;
    if (!layout_guest_absent(c->r[30])) {
        for (uint32_t i = 0; i < n; i++) st32(c->r[30] + i * 4, 0);
    }
    st32(kLayoutCountZero, 0);
    c->r[29] = kLayoutCountZero;
}

extern "C" void site_02672568(Cpu* c) { skip_missing_part_list(c); }
extern "C" void site_026725DC(Cpu* c) { skip_missing_part_list(c); }
extern "C" void site_02672650(Cpu* c) { skip_missing_part_list(c); }
extern "C" void site_026726C4(Cpu* c) { skip_missing_part_list(c); }

// Stand-in for a missing menu part's flag byte. The load reads 0, and the
// following store writes the flag here instead of the null page.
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

// lbz r0, 0x44(r10) in the file-select part loop.
extern "C" void site_02631DD4(Cpu* c) { stand_in_for_flag(c, 10); }
