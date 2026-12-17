/* Differential check: the recompiled original and the decompiled body.
 * Same input. The return value, the changed guest bytes, and the calls must match.
 * Callees are mocked. Guest bytes are mapped at the guest address. */
#include <signal.h>
#include <sys/mman.h>
#include <ucontext.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "harness_api.h"
#include "vm.h"

/* Host stubs for Cafe mem helpers pulled in by sead MemUtil / Bitfield. */
extern "C" void* OSBlockSet(void* dst, int val, uint32_t size) {
    return memset(dst, val, size);
}
extern "C" void* OSBlockMove(void* dst, const void* src, uint32_t size, int) {
    return memmove(dst, src, size);
}

extern "C" void verify_bind_game_singletons(void* course_info, void* course_data,
                                            void* course_task, void* scroll_mgr)
    __attribute__((weak));
extern "C" void verify_bind_game_singletons(void* course_info, void* course_data,
                                            void* course_task, void* scroll_mgr)
{
    (void)course_info;
    (void)course_data;
    (void)course_task;
    (void)scroll_mgr;
}

struct Span {
    uint32_t addr;
    std::vector<uint8_t> data;
};

struct Page {
    uint8_t* mem;
    uint8_t initial[4096];
    uint8_t touched;
    uint8_t dirty;
};

struct CallRec {
    uint32_t target;
    uint32_t gpr[8];
    uint64_t fpr[8];
};

static std::vector<Span> g_spans;
/* Linux mmap_min_addr blocks identity maps below 0x10000; keep hashed bytes for low EAs. */
static uint8_t g_low_guest[0x10000];
static uint8_t g_low_guest_ready;
static std::unordered_map<uint32_t, Page> g_pages;
static std::vector<CallRec> g_calls;
static uint32_t g_bg_heap_bump = 0x7E420000u;
static int g_bg_renderer_heap_pin = 0;
static Cpu* g_cpu;
static uint64_t g_seed;
static uint32_t g_input;
static uint32_t g_last_u;
static float g_last_f;
static uint32_t g_trap;
static int g_candidate;
static volatile sig_atomic_t g_in_fault;
// Runaway decomp bodies can fault across guest space or record forever; cap
// so a single -n 100 trial cannot grow into multi-GB RSS.
static constexpr size_t kMaxGuestPages = 1u << 15; // 32k pages ≈ 256MB mapped
static constexpr size_t kMaxCallRecs = 1u << 20;    // ~1M call records

static uint64_t mix(uint64_t x) {
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

static uint64_t hash3(uint64_t a, uint64_t b, uint64_t c) { return mix(a ^ mix(b ^ mix(c))); }

static bool image_byte(uint32_t ea, uint8_t* out) {
    for (const Span& s : g_spans) {
        if (ea >= s.addr && ea - s.addr < s.data.size()) {
            *out = s.data[ea - s.addr];
            return true;
        }
    }
    return false;
}

static void fill_page(Page* p) {
    uint32_t base = (uint32_t)(uintptr_t)p->mem;
    for (int i = 0; i < 4096; i++) {
        uint32_t ea = base + (uint32_t)i;
        uint8_t b = 0;
        if (!image_byte(ea, &b)) {
            uint32_t w = (uint32_t)hash3(g_seed, g_input, ea & ~3u);
            b = (uint8_t)(w >> (8 * (3 - (ea & 3))));
        }
        p->initial[i] = b;
    }
    memcpy(p->mem, p->initial, 4096);
    p->touched = 0;
    p->dirty = 0;
}

static Page* materialize(uint32_t ea) {
    uint32_t page = ea & ~0xFFFu;
    auto it = g_pages.find(page);
    if (it != g_pages.end()) return &it->second;
    if (g_pages.size() >= kMaxGuestPages) {
        fprintf(stderr,
                "verify: guest page budget exceeded (%zu pages) at %08X — "
                "runaway body?\n",
                g_pages.size(), page);
        exit(1);
    }
    void* mem = mmap((void*)(uintptr_t)page, 4096, PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (mem != (void*)(uintptr_t)page) {
        fprintf(stderr, "verify: cannot mirror guest memory at %p\n", (void*)(uintptr_t)page);
        exit(1);
    }
    Page created{};
    created.mem = (uint8_t*)mem;
    auto placed = g_pages.emplace(page, created);
    Page* live = &placed.first->second;
    fill_page(live);
    return live;
}

static uint8_t* byte_at(uint32_t ea) {
    if (ea < 0x10000u) {
        return &g_low_guest[ea];
    }
    Page* p = materialize(ea);
    return p->mem + (ea & 0xFFF);
}

extern "C" uint8_t vm_ld8(uint32_t ea) { return *byte_at(ea); }

extern "C" void vm_st8(uint32_t ea, uint8_t v) {
    if (ea < 0x10000u) {
        g_low_guest[ea] = v;
        return;
    }
    Page* p = materialize(ea);
    p->touched = 1;
    if (g_candidate)
        p->dirty = 1;
    p->mem[ea & 0xFFF] = v;
}

extern "C" uint16_t vm_ld16(uint32_t ea) {
    return ((uint16_t)vm_ld8(ea) << 8) | vm_ld8(ea + 1);
}
extern "C" void vm_st16(uint32_t ea, uint16_t v) {
    vm_st8(ea, (uint8_t)(v >> 8));
    vm_st8(ea + 1, (uint8_t)v);
}
extern "C" uint32_t vm_ld32(uint32_t ea) {
    return ((uint32_t)vm_ld8(ea) << 24) | ((uint32_t)vm_ld8(ea + 1) << 16) |
           ((uint32_t)vm_ld8(ea + 2) << 8) | vm_ld8(ea + 3);
}
extern "C" void vm_st32(uint32_t ea, uint32_t v) {
    vm_st8(ea, (uint8_t)(v >> 24));
    vm_st8(ea + 1, (uint8_t)(v >> 16));
    vm_st8(ea + 2, (uint8_t)(v >> 8));
    vm_st8(ea + 3, (uint8_t)v);
}
extern "C" uint64_t vm_ld64(uint32_t ea) {
    return ((uint64_t)vm_ld32(ea) << 32) | vm_ld32(ea + 4);
}
extern "C" void vm_st64(uint32_t ea, uint64_t v) {
    vm_st32(ea, (uint32_t)(v >> 32));
    vm_st32(ea + 4, (uint32_t)v);
}
extern "C" double vm_ldf32(uint32_t ea) { return (double)u32_as_f32(vm_ld32(ea)); }
extern "C" double vm_ldf64(uint32_t ea) { return u64_as_f64(vm_ld64(ea)); }
extern "C" void vm_stf32(uint32_t ea, double d) { vm_st32(ea, f32_as_u32((float)d)); }
extern "C" void vm_stf64(uint32_t ea, double d) { vm_st64(ea, f64_as_u64(d)); }

extern "C" void vm_psq_load(Cpu* c, int fd, uint32_t ea, int w, int i) {
    uint32_t g = c->gqr[i], type = (g >> 16) & 7, scale = (g >> 24) & 0x3F;
    if (type < 4) {
        c->f[fd].ps0 = u32_as_f32(vm_ld32(ea));
        c->f[fd].ps1 = w ? 1.0 : (double)u32_as_f32(vm_ld32(ea + 4));
        return;
    }
    int sz = (type == 4 || type == 6) ? 1 : (type == 5 || type == 7) ? 2 : 4;
    uint32_t d0 = sz == 1 ? vm_ld8(ea) : sz == 2 ? vm_ld16(ea) : vm_ld32(ea);
    c->f[fd].ps0 = psq_dequant(d0, type, scale);
    if (w) c->f[fd].ps1 = 1.0;
    else {
        uint32_t d1 = sz == 1 ? vm_ld8(ea + 1) : sz == 2 ? vm_ld16(ea + 2) : vm_ld32(ea + 4);
        c->f[fd].ps1 = psq_dequant(d1, type, scale);
    }
}

extern "C" void vm_psq_store(Cpu* c, int fs, uint32_t ea, int w, int i) {
    uint32_t g = c->gqr[i], type = g & 7, scale = (g >> 8) & 0x3F;
    if (type < 4) {
        vm_st32(ea, f32_as_u32((float)c->f[fs].ps0));
        if (!w) vm_st32(ea + 4, f32_as_u32((float)c->f[fs].ps1));
        return;
    }
    int sz = (type == 4 || type == 6) ? 1 : (type == 5 || type == 7) ? 2 : 4;
    uint32_t d0 = psq_quant((float)c->f[fs].ps0, type, scale);
    if (sz == 1) vm_st8(ea, (uint8_t)d0);
    else if (sz == 2) vm_st16(ea, (uint16_t)d0);
    else vm_st32(ea, d0);
    if (!w) {
        uint32_t d1 = psq_quant((float)c->f[fs].ps1, type, scale);
        if (sz == 1) vm_st8(ea + 1, (uint8_t)d1);
        else if (sz == 2) vm_st16(ea + 2, (uint16_t)d1);
        else vm_st32(ea + 4, d1);
    }
}

extern "C" uint32_t vm_lwarx(Cpu* c, uint32_t ea) {
    c->res_addr = ea;
    c->res_val = vm_ld32(ea);
    return c->res_val;
}
extern "C" void vm_stwcx(Cpu* c, uint32_t ea, uint32_t v) {
    int ok = c->res_addr == ea && vm_ld32(ea) == c->res_val;
    if (ok) vm_st32(ea, v);
    c->res_addr = 0xFFFFFFFFu;
    c->cr[0] = 0;
    c->cr[1] = 0;
    c->cr[2] = (uint8_t)ok;
    c->cr[3] = c->xer_so;
}
extern "C" void vm_dcbz(uint32_t ea) {
    ea &= ~31u;
    for (int i = 0; i < 32; i++) vm_st8(ea + i, 0);
}

static bool record_harness_mock(Cpu* c, uint32_t target) {
    if (target == 0x0200595Cu) {
        const uint32_t course_info = vm_ld32(0x101D18ECu);
        const uint8_t course = vm_ld8(course_info + 0x11u);
        if (course < 0x3Au)
            c->r[3] = 0u;
        return true;
    }
    if (target == 0x024BC2DCu) {
        const uint32_t idx = c->r[4];
        c->r[3] = c->r[3] + 0x10u;
        if (idx >= 0xAu)
            c->r[3] += (uint32_t)((int32_t)idx * 2436);
        return true;
    }
    if (target == 0x02685078u || target == 0x02685378u || target == 0x0269A020u ||
        target == 0x029A6650u || target == 0x02896A64u) {
        c->r[3] = 0u;
        return true;
    }
    if (target == 0x02004880u) {
        const uint32_t mgr = c->r[3];
        for (uint32_t i = 0; i < 0x100u; ++i)
            vm_st8(mgr + 0x1360u + i, 0xFFu);
        vm_st32(mgr + 0x2Cu, 0u);
        return true;
    }
    if (target == 0x02004EC4u || target == 0x0200550Cu || target == 0x02005734u) {
        return true;
    }
    if (target == 0x02699C08u) {
        c->r[3] = 0u;
        return true;
    }
    if (target == 0x02699D00u) {
        c->r[3] = 0u;
        return true;
    }
    if (target == 0x02A2587Cu) {
        uint32_t size = c->r[4];
        if (size == 0u)
            size = c->r[3];
        if (size < 0x100u)
            size = 0x28000u;
        materialize(g_bg_heap_bump + size);
        c->r[3] = g_bg_heap_bump;
        g_bg_heap_bump += (size + 0xFFFu) & ~0xFFFu;
        return true;
    }
    if (target == 0x029F1E88u) {
        const uint32_t dst = c->r[3];
        const uint32_t size = c->r[4];
        const uint8_t val = static_cast<uint8_t>(c->r[5]);
        for (uint32_t i = 0; i < size; ++i)
            vm_st8(dst + i, val);
        c->r[3] = dst;
        return true;
    }
    if (target == 0x0269A2DCu) {
        materialize(0x7E610000u + 0xA4u);
        c->r[3] = 0x7E610000u;
        return true;
    }
    if (target == 0x0268E944u) {
        materialize(0x7E361000u);
        c->r[3] = 0x7E361000u;
        return true;
    }
    if (target == 0x026953B0u) {
        c->r[3] = 0x00000A0Au;
        return true;
    }
    if (target == 0x029F1858u) {
        materialize(0x7E3C0000u + 0x2500u);
        c->r[3] = 0x7E3C0000u;
        return true;
    }
    if (target == 0x029F18DCu) {
        const uint32_t size = c->r[3];
        uint32_t block = 0x7E3E0000u;
        if (size >= 0x2000u)
            block = 0x7E3C0000u;
        else if (size >= 0x500u)
            block = 0x7E3D0000u;
        materialize(block + (size > 0x200u ? size : 0x200u));
        c->r[3] = block;
        return true;
    }
    if (g_bg_renderer_heap_pin) {
        if (target == 0x024FE57Cu) {
            c->r[3] = 0x7E400000u;
            return true;
        }
        if (target == 0x02A245A8u) {
            c->r[3] = 0u;
            return true;
        }
    }
    if (target == 0x029F1594u) {
        uint32_t size = c->r[3];
        if (size == 0u)
            size = c->r[4];
        if (g_bg_renderer_heap_pin) {
            if (size < 0x100u)
                size = 0x200u;
            materialize(g_bg_heap_bump + size);
            c->r[3] = g_bg_heap_bump;
            g_bg_heap_bump += (size + 0xFFFu) & ~0xFFFu;
            return true;
        }
        uint32_t block = 0x7E3E0000u;
        if (size >= 0x2000u)
            block = 0x7E3C0000u;
        else if (size >= 0x500u)
            block = 0x7E3D0000u;
        materialize(block + (size > 0x1000u ? size : 0x1000u));
        c->r[3] = block;
        return true;
    }
    return false;
}

static void record(Cpu* c, uint32_t target) {
    if (g_calls.size() >= kMaxCallRecs) {
        fprintf(stderr,
                "verify: call-record budget exceeded (%zu) target %08X — "
                "runaway body?\n",
                g_calls.size(), target);
        exit(1);
    }
    CallRec rec{};
    rec.target = target;
    for (int i = 0; i < 8; i++) {
        rec.gpr[i] = c->r[3 + i];
        memcpy(&rec.fpr[i], &c->f[1 + i].ps0, 8);
    }
    g_calls.push_back(rec);
    if (record_harness_mock(c, target)) {
        for (int i = 0; i < 8; i++)
            g_calls.back().gpr[i] = c->r[3 + i];
        g_last_u = c->r[3];
        return;
    }
    uint64_t h = hash3(g_seed, g_calls.size(), target);
    g_last_u = (uint32_t)h;
    if (target == 0x0268ED74u) {
        g_last_u = 0u;
        c->r[3] = 0u;
    } else if (target == 0x0268E99Cu || target == 0x02695984u) {
        g_last_u = 0u;
        c->r[3] = 0u;
    }
    uint32_t bits = (uint32_t)(h >> 32);
    if ((bits & 0x7f800000u) == 0x7f800000u) bits = 0;
    memcpy(&g_last_f, &bits, 4);
    c->r[3] = g_last_u;
    c->f[1].ps0 = c->f[1].ps1 = g_last_f;
}

static void record_preserve(Cpu* c, uint32_t target) {
    if (g_calls.size() >= kMaxCallRecs) {
        fprintf(stderr,
                "verify: call-record budget exceeded (%zu) target %08X — "
                "runaway body?\n",
                g_calls.size(), target);
        exit(1);
    }
    CallRec rec{};
    rec.target = target;
    for (int i = 0; i < 8; i++) {
        rec.gpr[i] = c->r[3 + i];
        memcpy(&rec.fpr[i], &c->f[1 + i].ps0, 8);
    }
    g_calls.push_back(rec);
}

extern "C" void verify_record_guest_call(Cpu* c, uint32_t target) {
    if (g_candidate)
        record(c, target);
    else
        record_preserve(c, target);
}

/* Units may define vm_call_exec to run nested recompiled bodies before mock fallbacks. */
extern "C" void vm_call_exec(Cpu* c, uint32_t target) __attribute__((weak));
static bool vm_call_harness_mock(Cpu* c, uint32_t target) {
    if (!record_harness_mock(c, target))
        return false;
    /* Post-mock GPRs in the call log on both orig and cand (record() would
     * re-run mocks on cand; record_preserve + saved-restore left orig at
     * pre-mock inputs for heap alloc stubs). */
    record_preserve(c, target);
    g_last_u = c->r[3];
    return true;
}

extern "C" void vm_call(Cpu* c, uint32_t target) {
    if (target == 0x02A13780u && c->r[3] == 0u)
        c->r[3] = vm_ld32(0x101F806Cu);
    if (vm_call_harness_mock(c, target))
        return;
    if (vm_call_exec) {
        vm_call_exec(c, target);
        return;
    }
    record(c, target);
}
extern "C" void vm_import(Cpu* c, const char* name) {
    if (strcmp(name, "imp_coreinit_OSBlockSet") == 0) {
        const uint32_t dst = c->r[3];
        const uint8_t val = static_cast<uint8_t>(c->r[4]);
        const uint32_t size = c->r[5];
        for (uint32_t i = 0; i < size; ++i)
            vm_st8(dst + i, val);
        c->r[3] = dst;
        record(c, 0xF0D46869u);
        return;
    }
    if (strcmp(name, "imp_coreinit_OSBlockMove") == 0) {
        const uint32_t dst = c->r[3];
        const uint32_t src = c->r[4];
        const uint32_t size = c->r[5];
        for (uint32_t i = 0; i < size; ++i)
            vm_st8(dst + i, vm_ld8(src + i));
        c->r[3] = dst;
        record(c, 0xC0D0F722u);
        return;
    }
    uint32_t h = 2166136261u;
    for (const unsigned char* p = (const unsigned char*)name; *p; ++p)
        h = (h ^ *p) * 16777619u;
    vm_call(c, h | 0x80000000u);
}
extern "C" void vm_note_call(uint32_t target) {
    if (g_cpu) record(g_cpu, target);
}
extern "C" uint32_t vm_mock_u32(void) { return g_last_u; }
extern "C" float vm_mock_f32(void) { return g_last_f; }
extern "C" void vm_bind(Cpu* cpu) { g_cpu = cpu; }
extern "C" Cpu* vm_cpu(void) { return g_cpu; }
extern "C" uint32_t vm_guest_gpr(int index) {
    if (!g_cpu || index < 0 || index > 31) return 0;
    return g_cpu->r[index];
}

extern "C" void ppc_dispatch(Cpu* c) { vm_call(c, c->pc); }
extern "C" void ppc_unimplemented(Cpu* c, uint32_t addr, uint32_t insn) {
    (void)c;
    (void)insn;
    g_trap = addr ? addr : 1;
}
extern "C" void ppc_single_failed(uint32_t at, double v) {
    (void)v;
    g_trap = at ? at : 1;
}
extern "C" int g_ppc_trace;
int g_ppc_trace = 0;
extern "C" volatile int g_core_preempt[3];
volatile int g_core_preempt[3] = {0, 0, 0};
extern "C" void ppc_trace_enter(uint32_t addr) { (void)addr; }
extern "C" void ppc_preempt(Cpu* c) { (void)c; }

static void on_fault(int sig, siginfo_t* si, void* ctx) {
    if (g_in_fault) _exit(139);
    g_in_fault = 1;
    uintptr_t addr = (uintptr_t)si->si_addr;
    if (!g_candidate || addr < 0x10000 || addr >= 0x100000000ull) {
        fprintf(stderr, "verify: guest fault at %p (signal %d)\n", si->si_addr, sig);
        _exit(139);
    }
    ucontext_t* uc = (ucontext_t*)ctx;
    bool write = (uc->uc_mcontext.gregs[REG_ERR] & 2) != 0;
    uint32_t page = (uint32_t)(addr & ~0xFFFu);
    auto it = g_pages.find(page);
    if (it != g_pages.end() && !write) {
        fprintf(stderr, "verify: read fault at %p\n", si->si_addr);
        _exit(139);
    }
    Page* p = it == g_pages.end() ? materialize(page) : &it->second;
    if (write) {
        if (mprotect(p->mem, 4096, PROT_READ | PROT_WRITE) != 0) _exit(139);
        p->dirty = 1;
        g_in_fault = 0;
        return;
    }
    if (mprotect(p->mem, 4096, PROT_READ) != 0) _exit(139);
    g_in_fault = 0;
}

static void refill_low_guest() {
    if (!g_low_guest_ready) {
        memset(g_low_guest, 0, sizeof g_low_guest);
        g_low_guest_ready = 1;
    }
    for (uint32_t ea = 0; ea < 0x10000u; ea += 4u) {
        uint32_t w = (uint32_t)hash3(g_seed, g_input, ea);
        g_low_guest[ea] = (uint8_t)(w >> 24);
        g_low_guest[ea + 1u] = (uint8_t)(w >> 16);
        g_low_guest[ea + 2u] = (uint8_t)(w >> 8);
        g_low_guest[ea + 3u] = (uint8_t)w;
    }
}

static void load_image(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "verify: cannot read %s\n", path);
        exit(1);
    }
    for (;;) {
        uint32_t addr = 0, len = 0;
        if (fread(&addr, 4, 1, f) != 1) break;
        if (fread(&len, 4, 1, f) != 1) {
            fprintf(stderr, "verify: truncated image\n");
            exit(1);
        }
        Span s;
        s.addr = addr;
        s.data.resize(len);
        if (len && fread(s.data.data(), 1, len, f) != len) {
            fprintf(stderr, "verify: truncated image\n");
            exit(1);
        }
        g_spans.push_back(std::move(s));
    }
    fclose(f);
    materialize(0x10000000u);
}

static void refill_all() {
    refill_low_guest();
    for (auto& kv : g_pages) fill_page(&kv.second);
}
static void restore_all() {
    g_bg_heap_bump = 0x7E420000u;
    for (auto& kv : g_pages) {
        memcpy(kv.second.mem, kv.second.initial, 4096);
        kv.second.touched = 0;
        kv.second.dirty = 0;
    }
}
static void protect_read() {
    for (auto& kv : g_pages) {
        if (mprotect(kv.second.mem, 4096, PROT_READ) != 0) {
            perror("verify: mprotect");
            exit(1);
        }
    }
}
static void unprotect() {
    for (auto& kv : g_pages)
        mprotect(kv.second.mem, 4096, PROT_READ | PROT_WRITE);
}

static bool stack_byte(uint32_t ea, uint32_t sp) {
    // The callee writes its back chain below SP and the link register at SP+4.
    return sp >= 0x10000u && ea >= sp - 0x10000u && ea < sp + 8u;
}

static std::vector<std::pair<uint32_t, uint8_t>> diff_of(bool cand, uint32_t sp) {
    (void)cand;
    std::vector<std::pair<uint32_t, uint8_t>> out;
    for (auto& kv : g_pages) {
        Page& p = kv.second;
        uint32_t base = (uint32_t)(uintptr_t)p.mem;
        for (int i = 0; i < 4096; i++) {
            if (p.mem[i] == p.initial[i]) continue;
            uint32_t ea = base + (uint32_t)i;
            if (stack_byte(ea, sp)) continue;
            out.push_back({ea, p.mem[i]});
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

static void write_guest_be32(uint32_t ea, uint32_t value) {
    Page* page = materialize(ea);
    const uint32_t off = ea & 0xFFFu;
    const uint8_t be[4] = {(uint8_t)(value >> 24), (uint8_t)(value >> 16), (uint8_t)(value >> 8),
                           (uint8_t)value};
    for (int i = 0; i < 4; i++) {
        page->mem[off + (uint32_t)i] = be[i];
        page->initial[off + (uint32_t)i] = be[i];
    }
}

static void write_guest_f32(uint32_t ea, float value) {
    uint32_t bits;
    memcpy(&bits, &value, 4);
    write_guest_be32(ea, bits);
}

static void write_guest_f64(uint32_t ea, double value) {
    uint64_t bits;
    memcpy(&bits, &value, 8);
    write_guest_be32(ea, (uint32_t)(bits >> 32));
    write_guest_be32(ea + 4u, (uint32_t)bits);
}

static void write_guest_u8(uint32_t ea, uint8_t value) {
    Page* page = materialize(ea);
    const uint32_t off = ea & 0xFFFu;
    page->mem[off] = value;
    page->initial[off] = value;
}

static void write_guest_be16(uint32_t ea, uint16_t value) {
    Page* page = materialize(ea);
    const uint32_t off = ea & 0xFFFu;
    const uint8_t hi = (uint8_t)(value >> 8);
    const uint8_t lo = (uint8_t)value;
    page->mem[off] = hi;
    page->mem[off + 1u] = lo;
    page->initial[off] = hi;
    page->initial[off + 1u] = lo;
}

static bool bg_unit_grid_stamp_fixture_name(const char* name) {
    return strstr(name, "stampUnitCell_") != nullptr ||
           strstr(name, "stampStreamRowForward_") != nullptr ||
           strstr(name, "stampStreamRowReverse_") != nullptr ||
           strstr(name, "stampStreamSegmented_") != nullptr ||
           strstr(name, "stampStreamCells_") != nullptr ||
           strstr(name, "stampStreamCellsMode23_") != nullptr;
}

static bool bg_unit_grid_layer_fixture_name(const char* name) {
    return strstr(name, "commitApplyUnitHalfword_") != nullptr ||
           strstr(name, "rewriteLayeredPendingUnit_") != nullptr ||
           strstr(name, "precommitLayeredApply_") != nullptr ||
           strstr(name, "probeLayeredNeighbor") != nullptr ||
           strstr(name, "finishApplyStreamLight_") != nullptr ||
           strstr(name, "finishApplyStreamHeavy_") != nullptr;
}

static bool bg_unit_grid_packed_fixture_name(const char* name) {
    return strstr(name, "applyPackedTileWriter") != nullptr;
}

static bool bg_unit_grid_layer_slot_fixture_name(const char* name) {
    return strstr(name, "initApplyLayerSlots_") != nullptr ||
           strstr(name, "wireApplyLayerSlots_") != nullptr;
}

static bool actor_create_mgr_row(const char* name) {
    return strstr(name, "ActorCreateMgr::") != nullptr;
}

static void pin_actor_create_mgr_course_file0(uint32_t course_data_ea) {
    constexpr uint32_t kFileStride = 0x3B8u;
    constexpr uint32_t kFile0Off = 0x10u;
    constexpr uint32_t kAreaBlockIndex = 9u; /* cBlock_AreaData */
    constexpr uint32_t kMBlockOff = 4u;
    constexpr uint32_t kMBlockEntryNumOff = 0x7Cu;
    constexpr uint32_t kAreaTableCountOff = 0xA0u;
    const uint32_t file0_ea = course_data_ea + kFile0Off;
    const uint32_t area_stub_ea = course_data_ea + kFileStride * 4u;

    for (uint32_t off = 0; off < kFileStride; off += 0x1000u)
        materialize(file0_ea + off);
    materialize(area_stub_ea);
    for (uint32_t off = 0; off < kFileStride; off += 4u)
        write_guest_be32(file0_ea + off, 0u);
    write_guest_be32(file0_ea + kMBlockOff + kAreaBlockIndex * 4u, area_stub_ea);
    write_guest_be32(file0_ea + kMBlockEntryNumOff + kAreaBlockIndex * 4u, 0u);
    write_guest_be32(file0_ea + kAreaTableCountOff, 0u);
    write_guest_be32(file0_ea + 0x20u, 0u);
    write_guest_be32(file0_ea + 0x98u, 0u);
}

static uint32_t pin_actor_create_mgr_common(uint32_t n, Cpu& in) {
    constexpr uint32_t mgr_ea = 0x7E500000u;
    constexpr uint32_t course_info_ea = 0x7E510000u;
    constexpr uint32_t course_data_ea = 0x7E520000u;
    constexpr uint32_t course_task_ea = 0x7E540000u;
    constexpr uint32_t scroll_ea = 0x7E550000u;
    constexpr uint32_t touch_ea = 0x7E560000u;
    constexpr uint32_t actor_status_ea = 0x7E570000u;

    for (uint32_t off = 0; off < 0x1600u; off += 0x1000u)
        materialize(mgr_ea + off);
    materialize(course_info_ea);
    materialize(course_data_ea + 0x3BFu);
    materialize(course_task_ea + 0x2FFu);
    materialize(scroll_ea + 0x100u);
    materialize(touch_ea);
    materialize(actor_status_ea + 0x20u);
    pin_actor_create_mgr_course_file0(course_data_ea);

    write_guest_be32(0x101D18ECu, course_info_ea);
    write_guest_be32(0x101DB048u, course_data_ea);
    write_guest_be32(0x101D15E0u, course_data_ea);
    write_guest_be32(0x101D15F0u, course_task_ea);
    write_guest_be32(0x101E7C54u, scroll_ea);
    write_guest_be32(0x101E10C0u, touch_ea);
    write_guest_be32(0x101C30D0u, actor_status_ea);
    constexpr uint32_t mock_course_file_ea = 0x7E610000u;
    for (uint32_t page = 0; page < 0x300u; page += 0x1000u)
        materialize(mock_course_file_ea + page + 0xFFFu);
    for (uint32_t off = 0; off <= 0x2C0u; off += 4u)
        write_guest_be32(mock_course_file_ea + off, 0u);
    write_guest_u8(course_info_ea + 0x11u, 0u);
    write_guest_u8(course_info_ea + 0x12u, 0u);
    write_guest_u8(course_info_ea + 0x14u, 0u);
    const uint32_t file0_ea = course_data_ea + 0x10u;
    for (uint32_t off = 0; off < 0x984u; ++off)
        write_guest_u8(file0_ea + off, 0xFFu);
    write_guest_be32(course_task_ea + 0x280u, 0u);
    write_guest_u8(actor_status_ea + 0x14u, 0u);

    verify_bind_game_singletons((void*)(uintptr_t)course_info_ea,
                                (void*)(uintptr_t)course_data_ea,
                                (void*)(uintptr_t)course_task_ea,
                                (void*)(uintptr_t)scroll_ea);
    (void)n;
    in.r[3] = mgr_ea;
    return mgr_ea;
}

static void pin_actor_create_mgr_defer_flush(const VerifyRow& row, uint32_t n, Cpu& in) {
    const uint32_t mgr_ea = pin_actor_create_mgr_common(n, in);
    constexpr uint32_t defer_list_ea = 0x7E580000u;
    constexpr uint32_t slots_ea = 0x7E590000u;
    constexpr uint32_t triple_ea = 0x7E5A0000u;
    constexpr uint32_t entry_ea = 0x7E5B0000u;
    constexpr uint32_t profile_ea = 0x7E5B0100u;
    constexpr uint32_t flag_ea = 0x7E5B0200u;

    materialize(defer_list_ea + 0xFu);
    materialize(slots_ea);
    materialize(triple_ea + 0xFu);
    materialize(entry_ea + 0x1Fu);
    materialize(profile_ea + 0x2Fu);
    materialize(flag_ea);

    const bool is_high = strstr(row.name, "High_") != nullptr;
    const uint32_t count_off = is_high ? 0x24u : 0x20u;
    in.r[4] = defer_list_ea;
    in.r[5] = (uint32_t)(2u + ((hash3(g_seed, n, 201ull) & 1u) ? 2u : 0u));

    write_guest_be32(mgr_ea + count_off, 0u);
    write_guest_be32(defer_list_ea + 0u, 0u);
    write_guest_be32(defer_list_ea + 4u, 4u);
    write_guest_be32(defer_list_ea + 8u, slots_ea);
}

static void pin_area_task_map_actor(uint32_t n, Cpu& in) {
    constexpr uint32_t course_info_ea = 0x7E510000u;
    constexpr uint32_t course_data_ea = 0x7E520000u;
    constexpr uint32_t area_task_ea = 0x7E000000u;

    materialize(course_info_ea);
    materialize(course_data_ea + 0x3BFu);
    pin_actor_create_mgr_course_file0(course_data_ea);
    for (uint32_t off = 0; off < 0xC00u; off += 0x1000u)
        materialize(area_task_ea + off);

    write_guest_be32(0x101D18ECu, course_info_ea);
    write_guest_be32(0x101DB048u, course_data_ea);
    write_guest_u8(course_info_ea + 0x12u, 0u);
    write_guest_u8(course_info_ea + 0x14u, 0u);

    verify_bind_game_singletons((void*)(uintptr_t)course_info_ea,
                                (void*)(uintptr_t)course_data_ea, nullptr, nullptr);
    in.r[3] = area_task_ea;
    (void)n;
}

static void pin_bg_renderer_initialize(Cpu& in) {
    g_bg_renderer_heap_pin = 1;
    g_bg_heap_bump = 0x7E420000u;
    constexpr uint32_t renderer_ea = 0x7E3E0000u;
    constexpr uint32_t shader_holder_ea = 0x7E3F0000u;
    constexpr uint32_t fake_archive_ea = 0x7E400000u;
    constexpr uint32_t heap_ea = 0x7E410000u;
    constexpr uint32_t heap_vtable_ea = 0x7E411000u;

    for (uint32_t off = 0; off < 0x8000u; off += 0x1000u)
        materialize(renderer_ea + off);
    materialize(shader_holder_ea);
    materialize(fake_archive_ea + 0x40u);
    materialize(heap_ea + 0x40u);
    materialize(heap_vtable_ea + 0x40u);

    write_guest_be32(0x101D2D9Cu, shader_holder_ea);
    write_guest_be32(0x101F8040u, heap_ea);
    write_guest_be32(shader_holder_ea, shader_holder_ea);
    write_guest_be32(fake_archive_ea + 0x18u, 0u);
    write_guest_be32(fake_archive_ea + 0x1Cu, 0u);
    write_guest_be32(heap_vtable_ea + 0x34u, 0x02A2587Cu);
    write_guest_be32(heap_ea + 0xCu, heap_vtable_ea);
    write_guest_be32(heap_ea + 0x34u, 0x02A2587Cu);

    in.r[3] = renderer_ea;
    in.r[4] = in.r[4] & 0xFFu;
}

static bool bg_unit_grid_parse_fixture_name(const char* name) {
    return strstr(name, "setupCreateBuffers_") != nullptr ||
           strstr(name, "allocBlockUnitBuffer_") != nullptr ||
           strstr(name, "prepAreaBlockBuffers_") != nullptr ||
           strstr(name, "initParseArchive_") != nullptr ||
           strstr(name, "walkArchiveImage_") != nullptr ||
           strstr(name, "parseArchive_") != nullptr ||
           strstr(name, "BgUnitGrid::create") != nullptr ||
           strstr(name, "applyArchiveRecord_") != nullptr;
}

static void pin_bg_unit_grid_mgr_and_task(uint32_t grid_ea) {
    constexpr uint32_t mgr_ea = 0x7E390000u;
    constexpr uint32_t mirror_ea = 0x7E391000u;
    constexpr uint32_t course_info_ea = 0x7E392000u;
    constexpr uint32_t course_task_ea = 0x7E380000u;
    constexpr uint32_t mix_state_ea = 0x7E381000u;
    constexpr uint32_t kApplyOffFlatFile = 0xC20u;

    for (uint32_t off = 0; off < 0x400u; off += 0x1000u)
        materialize(mgr_ea + off);
    materialize(mirror_ea + 0x1FFFu);
    materialize(course_info_ea);
    materialize(course_task_ea + 0x2FFu);
    materialize(mix_state_ea);
    materialize(0x101DAFC0u);
    materialize(0x101D18ECu);
    materialize(0x101D15F0u);
    materialize(0x101F806Cu);
    materialize(0x100E5D08u);
    for (uint32_t nib = 0; nib < 16u; ++nib)
        write_guest_be16(0x100E5D08u + nib * 2u, 0u);
    materialize(0x100E5478u);
    materialize(0x100E54ACu);
    write_guest_be16(0x100E547Au, 0xFFFFu);

    write_guest_be32(0x101DAFC0u, mgr_ea);
    write_guest_be32(0x101D18ECu, course_info_ea);
    write_guest_u8(course_info_ea + 0x12u, 0u);
    write_guest_be32(0x101D15F0u, course_task_ea);
    write_guest_be32(course_task_ea + 0x280u, 0u);
    write_guest_u8(course_task_ea + 0x284u, 0u);
    write_guest_be32(0x101F806Cu, mix_state_ea);
    for (uint32_t layer = 0; layer < 3u; ++layer)
        write_guest_be32(mgr_ea + 0x3B0u + layer * 4u, mirror_ea);
    for (uint32_t off = 0; off < 0x200u; off += 2u)
        write_guest_be16(mirror_ea + off, 0u);
    write_guest_be32(grid_ea + 0x2418u, 0u);
}

static void pin_bg_unit_grid_block_buffer(uint32_t grid_ea, uint32_t apply_ctx_ea) {
    constexpr uint32_t block_buf_ea = 0x7E3A0000u;
    constexpr uint32_t kGridBlockKeyOff = 0x404u;
    constexpr uint32_t kApplyOffBlockIndex = 0xC0Au;
    constexpr uint32_t kApplyOffCellSubOffset = 0xC1Eu;
    constexpr uint32_t kApplyOffPendingUnit = 0xC10u;

    materialize(block_buf_ea + 0x1FFu);
    write_guest_be32(grid_ea + kGridBlockKeyOff, 0u);
    write_guest_be32(grid_ea + 0u, block_buf_ea);
    write_guest_be16(apply_ctx_ea + kApplyOffBlockIndex, 0u);
    write_guest_be16(apply_ctx_ea + kApplyOffCellSubOffset, 0u);
    write_guest_be16(apply_ctx_ea + kApplyOffPendingUnit, 0x0Au);
}

static uint32_t pin_bg_unit_grid_apply_fixture(Cpu& in, uint32_t n) {
    constexpr uint32_t grid_ea = 0x7E340000u;
    constexpr uint32_t apply_ctx_ea = 0x7E350000u;
    constexpr uint32_t archive_ea = 0x7E360000u;
    constexpr uint32_t stream_ea = 0x7E370000u;
    constexpr uint32_t stream_cursor_ea = 0x7E371000u;
    constexpr uint32_t kApplyOffUnitStream = 0xC00u;
    constexpr uint32_t kApplyOffCursorCol = 0xC0Cu;
    constexpr uint32_t kApplyOffCursorRow = 0xC0Eu;
    constexpr uint32_t kApplyOffBaseCol = 0xC16u;
    constexpr uint32_t kApplyOffBaseRow = 0xC18u;
    constexpr uint32_t kApplyOffMaxCol = 0xC1Au;
    constexpr uint32_t kApplyOffRecordCount = 0xC1Cu;
    constexpr uint32_t kApplyOffRemapKey = 0xC22u;

    for (uint32_t off = 0; off < 0x2500u; off += 0x1000u)
        materialize(grid_ea + off);
    for (uint32_t off = 0; off < 0xD00u; off += 0x1000u)
        materialize(apply_ctx_ea + off);
    materialize(archive_ea);
    materialize(stream_ea + 0xFFu);
    materialize(stream_cursor_ea);

    in.r[3] = grid_ea;
    in.r[4] = apply_ctx_ea;

    write_guest_be32(apply_ctx_ea + kApplyOffUnitStream, stream_ea);
    write_guest_be16(apply_ctx_ea + kApplyOffCursorCol, 0x400u);
    write_guest_be16(apply_ctx_ea + kApplyOffCursorRow, 0u);
    write_guest_be16(apply_ctx_ea + kApplyOffBaseCol, 0x400u);
    write_guest_be16(apply_ctx_ea + kApplyOffBaseRow, 0u);
    write_guest_be16(apply_ctx_ea + kApplyOffMaxCol, 0x401u);
    write_guest_be16(apply_ctx_ea + kApplyOffRecordCount, 1u);
    write_guest_u8(apply_ctx_ea + kApplyOffRemapKey, 0u);

    write_guest_be32(stream_cursor_ea, 0u);
    write_guest_u8(stream_ea + 0u, 0xFEu);
    write_guest_u8(stream_ea + 1u, 0u);
    write_guest_u8(stream_ea + 2u, 0u);
    write_guest_u8(stream_ea + 3u, 0xFFu);
    for (uint32_t i = 4; i < 0x40u; ++i) {
        const uint8_t b = (uint8_t)(hash3(g_seed, n, 200ull + i) & 0xFFu);
        write_guest_u8(stream_ea + i, b);
    }
    return stream_cursor_ea;
}

static void pin_bg_unit_grid_packed_fixture(Cpu& in) {
    constexpr uint32_t grid_ea = 0x7E340000u;
    constexpr uint32_t apply_ctx_ea = 0x7E350000u;
    constexpr uint32_t walk_step_ea = 0x7E345000u;
    constexpr uint32_t archive_ea = 0x7E360000u;
    constexpr uint32_t stream_ea = 0x7E370000u;
    constexpr uint32_t band_table_ea = 0x7E372000u;
    constexpr uint32_t kApplyOffUnitStream = 0xC00u;
    constexpr uint32_t kApplyOffBaseCol = 0xC16u;
    constexpr uint32_t kApplyOffBaseRow = 0xC18u;
    constexpr uint32_t kApplyOffMaxCol = 0xC1Au;
    constexpr uint32_t kApplyOffMaxRow = 0xC1Cu;

    for (uint32_t off = 0; off < 0x2500u; off += 0x1000u)
        materialize(grid_ea + off);
    for (uint32_t off = 0; off < 0xD00u; off += 0x1000u)
        materialize(apply_ctx_ea + off);
    materialize(walk_step_ea + 0x1Fu);
    materialize(archive_ea);
    materialize(stream_ea + 0xFFu);
    materialize(band_table_ea + 0x3Fu);

    in.r[3] = grid_ea;
    in.r[4] = apply_ctx_ea;
    in.r[5] = 0;
    in.r[6] = 0;
    in.r[7] = walk_step_ea;
    in.r[8] = archive_ea;

    write_guest_be32(apply_ctx_ea + kApplyOffUnitStream, stream_ea);
    write_guest_be16(apply_ctx_ea + kApplyOffBaseCol, 0x20u);
    write_guest_be16(apply_ctx_ea + kApplyOffBaseRow, 0x10u);
    write_guest_be16(apply_ctx_ea + kApplyOffMaxCol, 0x21u);
    write_guest_be16(apply_ctx_ea + kApplyOffMaxRow, 0x11u);
    write_guest_u8(stream_ea + 0u, 0xFFu);

    /* col_span / alt_reload_c past max_col so opcode 0x91 skips band loops when row_count=0. */
    write_guest_be32(walk_step_ea + 0u, band_table_ea);
    write_guest_be32(walk_step_ea + 4u, 0x40u);
    write_guest_be32(walk_step_ea + 8u, 0u);
    write_guest_be32(walk_step_ea + 0xCu, 0u);
    write_guest_be32(walk_step_ea + 0x10u, 0x40u);
    write_guest_be32(walk_step_ea + 0x14u, 0u);
    write_guest_be32(walk_step_ea + 0x18u, 0u);
    write_guest_be32(band_table_ea + 0u, 0u);
}

static void pin_bg_unit_grid_layer_slot_fixture(const VerifyRow& row, Cpu& in) {
    constexpr uint32_t layer_slots_ea = 0x7E348000u;
    constexpr uint32_t apply_ctx_ea = 0x7E350000u;
    constexpr uint32_t stream_ea = 0x7E370000u;
    constexpr uint32_t kApplyOffUnitStream = 0xC00u;

    materialize(layer_slots_ea + 0x2Fu);
    for (uint32_t off = 0; off < 0xD00u; off += 0x1000u)
        materialize(apply_ctx_ea + off);
    materialize(stream_ea + 0x3Fu);

    if (strstr(row.name, "wireApplyLayerSlots_") != nullptr) {
        in.r[3] = layer_slots_ea;
        in.r[4] = apply_ctx_ea;
    } else {
        in.r[3] = layer_slots_ea;
        in.r[4] = layer_slots_ea;
        in.r[5] = apply_ctx_ea;
    }

    for (uint32_t off = 0; off < 0xCu * 3u; off += 4u)
        write_guest_be32(layer_slots_ea + off, 0u);
    write_guest_be32(apply_ctx_ea + kApplyOffUnitStream, stream_ea);
    if (strstr(row.name, "wireApplyLayerSlots_") != nullptr)
        write_guest_u8(stream_ea + 0u, 0xFFu);
    else {
        write_guest_u8(stream_ea + 0u, 0xFEu);
        write_guest_u8(stream_ea + 1u, 0xFFu);
    }
}

static void pin_bg_unit_grid_root(uint32_t grid_ea) {
    for (uint32_t off = 0; off < 0x2500u; off += 0x1000u)
        materialize(grid_ea + off);
}

static void pin_bg_unit_course_data_no_areas() {
    constexpr uint32_t course_data_ea = 0x7E600000u;
    constexpr uint32_t course_file_ea = 0x7E610000u;
    materialize(0x101DB048u);
    materialize(course_data_ea + 0x4FFu);
    materialize(course_file_ea + 0xA4u);
    write_guest_be32(0x101DB048u, course_data_ea);
    write_guest_be32(course_data_ea + 0x10u, course_file_ea);
    write_guest_be32(course_file_ea + 0xA0u, 0u);
    write_guest_be32(course_file_ea + 0x28u, course_file_ea + 0x200u);
    materialize(0x100E5CF0u);
    materialize(0x100E5CF8u);
    materialize(0x100E5D00u);
    write_guest_f64(0x100E5CF0u, 256.0);
    write_guest_f64(0x100E5CF8u, 0.0);
    write_guest_f64(0x100E5D00u, 0.0);
}

static void pin_bg_unit_table_mgr_min() {
    constexpr uint32_t mgr_ea = 0x7E390000u;
    materialize(mgr_ea + 0x3FFu);
    materialize(0x101DAFC0u);
    write_guest_be32(0x101DAFC0u, mgr_ea);
}

static void pin_bg_unit_grid_parse_fixture(const VerifyRow& row, Cpu& in) {
    constexpr uint32_t grid_ea = 0x7E340000u;
    constexpr uint32_t apply_ctx_ea = 0x7E350000u;
    constexpr uint32_t archive_ea = 0x7E360000u;
    constexpr uint32_t stream_ea = 0x7E370000u;
    constexpr uint32_t bound_archive_ea = 0x7E361000u;
    constexpr uint32_t kApplyOffUnitStream = 0xC00u;
    constexpr uint32_t kGridFileOff = 0x241Cu;
    constexpr uint32_t kGridLayerOff = 0x2418u;

    if (strstr(row.name, "setupCreateBuffers_") != nullptr) {
        pin_bg_unit_grid_root(grid_ea);
        in.r[3] = grid_ea;
        in.r[4] = 0u;
        in.r[5] = 0u;
        return;
    }

    if (strstr(row.name, "allocBlockUnitBuffer_") != nullptr) {
        pin_bg_unit_grid_root(grid_ea);
        in.r[3] = grid_ea;
        in.r[4] = 0u;
        in.r[5] = archive_ea;
        materialize(archive_ea);
        materialize(0x7E3D0000u + 0x200u);
        write_guest_be16(grid_ea + 0x2404u, 0u);
        write_guest_be32(grid_ea + 0u, 0u);
        return;
    }

    if (strstr(row.name, "prepAreaBlockBuffers_") != nullptr ||
        strstr(row.name, "initParseArchive_") != nullptr) {
        pin_bg_unit_grid_root(grid_ea);
        pin_bg_unit_course_data_no_areas();
        in.r[3] = grid_ea;
        in.r[4] = archive_ea;
        materialize(archive_ea);
        write_guest_be32(grid_ea + kGridFileOff, 0u);
        return;
    }

    if (strstr(row.name, "walkArchiveImage_") != nullptr ||
        strstr(row.name, "parseArchive_") != nullptr) {
        pin_bg_unit_grid_root(grid_ea);
        if (strstr(row.name, "parseArchive_") != nullptr)
            pin_bg_unit_course_data_no_areas();
        pin_bg_unit_table_mgr_min();
        in.r[3] = grid_ea;
        in.r[4] = bound_archive_ea;
        in.r[5] = archive_ea;
        materialize(bound_archive_ea);
        write_guest_be16(bound_archive_ea + 0u, 0xFFFFu);
        write_guest_be16(archive_ea + 0u, 0xFFFFu);
        write_guest_be32(grid_ea + kGridLayerOff, 0u);
        if (strstr(row.name, "parseArchive_") != nullptr) {
            in.r[4] = archive_ea;
            in.r[5] = 0u;
            in.r[6] = 0u;
        }
        return;
    }

    if (strstr(row.name, "BgUnitGrid::create") != nullptr) {
        pin_bg_unit_grid_root(0x7E3C0000u);
        pin_bg_unit_course_data_no_areas();
        pin_bg_unit_table_mgr_min();
        materialize(0x7E3C0000u + 0x2500u);
        materialize(0x7E361000u);
        in.r[3] = archive_ea;
        in.r[4] = 0u;
        in.r[5] = 0u;
        materialize(archive_ea);
        write_guest_be16(bound_archive_ea + 0u, 0xFFFFu);
        write_guest_be16(archive_ea + 0u, 0xFFFFu);
        return;
    }

    if (strstr(row.name, "applyArchiveRecord_") != nullptr) {
        pin_bg_unit_grid_root(grid_ea);
        for (uint32_t off = 0; off < 0xD00u; off += 0x1000u)
            materialize(apply_ctx_ea + off);
        materialize(stream_ea + 0xFFu);
        materialize(archive_ea);
        in.r[3] = grid_ea;
        in.r[4] = apply_ctx_ea;
        in.r[5] = archive_ea;
        write_guest_be32(apply_ctx_ea + kApplyOffUnitStream, stream_ea);
        for (uint32_t off = 0xC06u; off <= 0xC22u; off += 2u)
            write_guest_be16(apply_ctx_ea + off, 0u);
        write_guest_be16(apply_ctx_ea + 0xC16u, 0x20u);
        write_guest_be16(apply_ctx_ea + 0xC18u, 0x10u);
        write_guest_be16(apply_ctx_ea + 0xC1Au, 0x21u);
        write_guest_be16(apply_ctx_ea + 0xC1Cu, 0u);
        write_guest_u8(stream_ea + 0u, 0x40u);
        write_guest_u8(stream_ea + 1u, 0u);
        write_guest_u8(stream_ea + 2u, 0u);
        write_guest_u8(stream_ea + 3u, 0xFFu);
    }
}

static bool same_calls(const std::vector<CallRec>& a, const std::vector<CallRec>& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); i++) {
        if (a[i].target != b[i].target) return false;
        // Host C++ bodies only set the BL argument GPRs (r3–r4 here).
        if (a[i].gpr[0] != b[i].gpr[0]) return false;
        if (a[i].target == 0x0268ED74u || a[i].target == 0x02A13780u)
            continue;
        /* BL sites that only pass r3 (retail may leave garbage in r4). */
        if (a[i].target == 0x02004880u || a[i].target == 0x029F1E88u ||
            a[i].target == 0x0269A2DCu || a[i].target == 0x029A6650u ||
            a[i].target == 0x02896A64u)
            continue;
        if (a[i].gpr[1] != b[i].gpr[1]) return false;
    }
    return true;
}

static Cpu make_cpu(const VerifyRow& row, uint32_t n) {
    Cpu c{};
    for (int i = 0; i < 32; i++) c.r[i] = (uint32_t)hash3(g_seed, n, (uint64_t)i);
    c.r[1] = 0x7F000000u;
    if (row.mask[0] && n < 4) {
        static const uint32_t edge[4] = {0u, 11u, 12u, 255u};
        c.r[3] = edge[n];
    }
    for (int i = 0; i < 8; i++)
        if (row.mask[i]) c.r[3 + i] &= row.mask[i];
    for (int i = 0; i < 32; i++) {
        int s = (int)(hash3(g_seed, n, 50 + (uint64_t)i) % 21) - 10;
        c.f[i].ps0 = c.f[i].ps1 = (double)s;
    }
    return c;
}

static bool returns_match(const VerifyRow& row, const Cpu& a, const Cpu& b) {
    if (row.ret_bits == 0) return true;
    if (row.ret_bits == -4) {
        return a.r[3] == b.r[3] && a.r[4] == b.r[4];
    }
    if (row.ret_bits < 0) {
        float x = (float)a.f[1].ps0, y = (float)b.f[1].ps0;
        uint32_t bx, by;
        memcpy(&bx, &x, 4);
        memcpy(&by, &y, 4);
        if ((bx & 0x7f800000u) == 0x7f800000u && (by & 0x7f800000u) == 0x7f800000u) return true;
        return bx == by;
    }
    uint32_t m = row.ret_bits >= 32 ? 0xFFFFFFFFu : (1u << row.ret_bits) - 1u;
    return (a.r[3] & m) == (b.r[3] & m);
}

static bool one_input(const VerifyRow& row, uint32_t n, int verbose, char* why, size_t why_n) {
    g_input = n;
    g_trap = 0;
    g_bg_renderer_heap_pin = 0;
    refill_all();
    Cpu in = make_cpu(row, n);
    if (strstr(row.name, "CourseTask::prepare") != nullptr) {
        constexpr uint32_t task_ea = 0x7E000000u;
        for (uint32_t off = 0; off < 0x600u; off += 0x1000u)
            materialize(task_ea + off);
        in.r[3] = task_ea;
    }
    if (strstr(row.name, "clearPersonalSavedata") != nullptr ||
        strstr(row.name, "setPersonalSavedataVersion") != nullptr ||
        strstr(row.name, "normalizePersonalSavedataVersion") != nullptr ||
        strstr(row.name, "startReadPersonalSavedata") != nullptr) {
        constexpr uint32_t personal_ea = 0x7E200000u;
        constexpr uint32_t save_mgr_ea = 0x7E210000u;
        materialize(personal_ea);
        materialize(save_mgr_ea);
        const uint32_t ptr_ea = save_mgr_ea + 0x28u;
        Page* ptr_page = materialize(ptr_ea);
        const uint32_t ptr_off = ptr_ea & 0xFFFu;
        const uint8_t be[4] = {(uint8_t)(personal_ea >> 24), (uint8_t)(personal_ea >> 16),
                               (uint8_t)(personal_ea >> 8), (uint8_t)personal_ea};
        for (int i = 0; i < 4; i++) {
            ptr_page->mem[ptr_off + (uint32_t)i] = be[i];
            ptr_page->initial[ptr_off + (uint32_t)i] = be[i];
        }
        in.r[3] = save_mgr_ea;

        if (strstr(row.name, "startReadPersonalSavedata") != nullptr) {
            constexpr uint32_t delegate_thread_ea = 0x7E220000u;
            constexpr uint32_t vtable_ea          = 0x7E230000u;
            constexpr uint32_t send_message_ea    = 0x021A0000u;
            materialize(delegate_thread_ea);
            materialize(vtable_ea);
            write_guest_be32(save_mgr_ea + 0x10u, delegate_thread_ea);
            write_guest_be32(delegate_thread_ea + 0x0Cu, vtable_ea);
            write_guest_be32(vtable_ea + 0x1Cu, send_message_ea);
            const uint32_t status = (hash3(g_seed, n, 99ull) & 1u) ? 1u : 0u;
            write_guest_be32(save_mgr_ea + 0x14u, status);
        }
    }
    /* Stock image.bin has 0 at CourseInfo::sInstance; pin a guest object so
     * bodies that lbz through that singleton can score (e.g. sub_024C2230).
     * Write into Page::initial so restore_all between orig and cand keeps it. */
    if (strstr(row.name, "sub_024C2230") != nullptr ||
        strstr(row.name, "FieldGameData::sub_024C2230") != nullptr) {
        constexpr uint32_t course_info_ea = 0x7E100000u;
        constexpr uint32_t course_info_slot = 0x101D18ECu;
        materialize(course_info_ea);
        Page* slot = materialize(course_info_slot);
        const uint32_t off = course_info_slot & 0xFFFu;
        const uint8_t be[4] = {
            (uint8_t)(course_info_ea >> 24), (uint8_t)(course_info_ea >> 16),
            (uint8_t)(course_info_ea >> 8), (uint8_t)course_info_ea};
        for (int i = 0; i < 4; i++) {
            slot->mem[off + (uint32_t)i] = be[i];
            slot->initial[off + (uint32_t)i] = be[i];
        }
    }
    if (strstr(row.name, "loadCourseGridMeta") != nullptr) {
        constexpr uint32_t mgr_ea = 0x7E600000u;
        constexpr uint32_t kGetFile = 0x0269A2DCu;
        constexpr uint32_t kCallsPerFile = 13u; /* getFile + 4 * (noop + prepare + OSBlockMove) */

        for (uint32_t off = 0; off < 0x500u; off += 0x1000u)
            materialize(mgr_ea + off);
        in.r[3] = mgr_ea;

        for (uint32_t file = 0; file < 4u; ++file) {
            const uint32_t call_idx = file * kCallsPerFile;
            const uint32_t file_ea = (uint32_t)hash3(g_seed, call_idx, kGetFile);
            const uint32_t image_base = 0x7E800000u + file * 0x200u;
            for (uint32_t page_off = 0; page_off < 0x200u; page_off += 0x1000u)
                materialize(image_base + page_off);
            write_guest_be32(file_ea + 4u, image_base);

            for (uint32_t layer = 0; layer < 4u; ++layer) {
                const uint32_t str_ea = image_base + layer * 0x20u;
                Page* str_page = materialize(str_ea);
                const uint32_t str_off = str_ea & 0xFFFu;
                const char fill = static_cast<char>('a' + (layer & 3u));
                str_page->mem[str_off] = (uint8_t)fill;
                str_page->initial[str_off] = (uint8_t)fill;
                str_page->mem[str_off + 1u] = 0u;
                str_page->initial[str_off + 1u] = 0u;

                const uint32_t slot_ea = mgr_ea + 0xf0u + file * 0xb0u + layer * 0x2cu;
                const uint32_t dest_ea = 0x7EA00000u + (file * 4u + layer) * 0x40u;
                materialize(dest_ea + 0x3fu);
                write_guest_be32(slot_ea + 0u, dest_ea);
                write_guest_be32(slot_ea + 8u, 0x40u);
            }
        }

        write_guest_be32(0x101DB048u, 0x7E610000u);
        materialize(0x7E610000u);
    }
    if (strstr(row.name, "AreaTask::setLoopType") != nullptr) {
        constexpr uint32_t area_task_ea = 0x7E000000u;
        constexpr uint32_t course_info_ea = 0x7E100000u;
        constexpr uint32_t course_data_ea = 0x7E300000u;
        constexpr uint32_t options_ea = 0x7E400000u;
        constexpr uint32_t area_block_ea = 0x7E410000u;

        for (uint32_t off = 0; off < 0xC00u; off += 0x1000u)
            materialize(area_task_ea + off);
        materialize(course_info_ea);
        for (uint32_t off = 0; off < 0xF00u; off += 0x1000u)
            materialize(course_data_ea + off);
        materialize(options_ea);
        materialize(area_block_ea);
        in.r[3] = area_task_ea;

        write_guest_be32(0x101D18ECu, course_info_ea);
        const uint32_t file_index = (uint32_t)(hash3(g_seed, n, 88ull) % 4u);
        {
            const uint32_t file_no_ea = course_info_ea + 0x12u;
            Page* info = materialize(file_no_ea);
            const uint32_t file_off = file_no_ea & 0xFFFu;
            const uint8_t file_byte = (uint8_t)file_index;
            info->mem[file_off] = file_byte;
            info->initial[file_off] = file_byte;
        }

        write_guest_be32(0x101DB048u, course_data_ea);

        const uint32_t file_ea = course_data_ea + 0x10u + file_index * 0x3B8u;
        materialize(file_ea + 0x28u);
        write_guest_be32(file_ea + 0x28u, area_block_ea);
        write_guest_be32(file_ea + 0x8u, options_ea);

        const uint16_t loop_val =
            (uint16_t)((hash3(g_seed, n, 89ull) & 1u) ? 0x0001u : 0x0000u);
        {
            const uint32_t loop_ea = options_ea + 8u;
            Page* opt = materialize(loop_ea);
            const uint32_t loop_off = loop_ea & 0xFFFu;
            opt->mem[loop_off] = (uint8_t)(loop_val >> 8);
            opt->mem[loop_off + 1u] = (uint8_t)loop_val;
            opt->initial[loop_off] = (uint8_t)(loop_val >> 8);
            opt->initial[loop_off + 1u] = (uint8_t)loop_val;
        }
    }
    if (strstr(row.name, "AreaTask::getLoopPosX") != nullptr) {
        constexpr uint32_t area_task_ea = 0x7E000000u;
        for (uint32_t off = 0; off < 0x800u; off += 0x1000u)
            materialize(area_task_ea + off);
        in.r[3] = area_task_ea;

        const uint32_t loop_type = (uint32_t)(hash3(g_seed, n, 90ull) % 2u);
        write_guest_be32(area_task_ea + 0x72Cu, loop_type);
        if (loop_type != 0u) {
            const float min_x =
                (float)((int32_t)(hash3(g_seed, n, 91ull) % 200u) - 100);
            const float span =
                10.0f + (float)(hash3(g_seed, n, 92ull) % 100u);
            write_guest_f32(area_task_ea + 0x71Cu, min_x);
            write_guest_f32(area_task_ea + 0x724u, min_x + span);
        }
    }
    if (strstr(row.name, "findAreaIdForOverlappingBox_") != nullptr) {
        constexpr uint32_t course_file_ea = 0x7E200000u;
        constexpr uint32_t table_ea = 0x7E210000u;
        constexpr uint32_t probe_box_ea = 0x7E220000u;
        constexpr uint32_t out_id_ea = 0x7E220010u;

        in.r[3] = course_file_ea;
        in.r[4] = out_id_ea;
        in.r[5] = probe_box_ea;
        in.f[1].ps0 = in.f[1].ps1 = 0.0;

        for (uint32_t off = 0; off < 0x400u; off += 0x1000u)
            materialize(course_file_ea + off);
        materialize(table_ea + 0x1Fu);
        materialize(out_id_ea);
        write_guest_be32(course_file_ea + 0x28u, table_ea);

        write_guest_f32(probe_box_ea + 0u, -50.0f);
        write_guest_f32(probe_box_ea + 4u, -50.0f);
        write_guest_f32(probe_box_ea + 8u, 50.0f);
        write_guest_f32(probe_box_ea + 12u, 50.0f);
        write_guest_be32(out_id_ea, 0u);

        const uint32_t scenario = (uint32_t)(hash3(g_seed, n, 77ull) % 3u);
        uint32_t count = 0u;
        if (scenario == 1u || scenario == 2u)
            count = 1u;
        write_guest_be32(course_file_ea + 0xA0u, count);
        if (count != 0u) {
            const uint32_t entry = table_ea;
            if (scenario == 1u) {
                write_guest_be16(entry + 0u, 0u);
                write_guest_be16(entry + 2u, 0u);
                write_guest_be16(entry + 4u, 10u);
                write_guest_be16(entry + 6u, 10u);
                write_guest_u8(entry + 0xCu, 0x2Au);
            } else {
                write_guest_be16(entry + 0u, 1000u);
                write_guest_be16(entry + 2u, 1000u);
                write_guest_be16(entry + 4u, 1u);
                write_guest_be16(entry + 6u, 1u);
                write_guest_u8(entry + 0xCu, 0x3Bu);
            }
        }
    }
    if (actor_create_mgr_row(row.name)) {
        if (strstr(row.name, "spawnDeferredWalkListMid_") != nullptr ||
            strstr(row.name, "spawnDeferredWalkListHigh_") != nullptr) {
            pin_actor_create_mgr_defer_flush(row, n, in);
        } else if (strstr(row.name, "walkMapActorsInBox_") != nullptr) {
            const uint32_t mgr_ea = pin_actor_create_mgr_common(n, in);
            in.r[4] = mgr_ea + 0x30u;
            in.r[5] = 0u;
            in.r[6] = 0u;
            in.r[7] = (uint32_t)(hash3(g_seed, n, 202ull) & 7u);
        } else if (strstr(row.name, "spawnAreaEnterCourseTaskTail_") != nullptr ||
                   strstr(row.name, "spawnAreaEnterCourseTaskTailA_") != nullptr ||
                   strstr(row.name, "spawnAreaEnterCourseTaskTailB_") != nullptr) {
            const uint32_t mgr_ea = pin_actor_create_mgr_common(n, in);
            constexpr uint32_t bg_ea = 0x7E580000u;
            materialize(bg_ea);
            write_guest_be32(0x101DAB94u, bg_ea);
            write_guest_u8(mgr_ea + 0x1360u, 0xFFu);
            if (strstr(row.name, "spawnAreaEnterCourseTaskTail_") != nullptr)
                in.r[4] = 2u;
        } else if (strstr(row.name, "createForAreaEnter_") != nullptr ||
                   strstr(row.name, "createForAreaEnterB_") != nullptr) {
            pin_actor_create_mgr_common(n, in);
            constexpr uint32_t enter_sp_base = 0x7EFFFC00u;
            for (uint32_t off = 0; off < 0x1400u; off += 0x1000u)
                materialize(enter_sp_base - off);
            if (strstr(row.name, "createForAreaEnterB_") != nullptr)
                in.r[1] = enter_sp_base - 0x8u;
            else
                in.r[1] = enter_sp_base;
        } else {
            pin_actor_create_mgr_common(n, in);
        }
    }
    if (strstr(row.name, "findMapActorAreaHook_1E6ForCurrentArea") != nullptr ||
        strstr(row.name, "AreaTask::setupMapActorAreaHook_1E6") != nullptr) {
        pin_area_task_map_actor(n, in);
    }
    if (strstr(row.name, "BgRenderer::initialize") != nullptr) {
        pin_bg_renderer_initialize(in);
    }
    if (strstr(row.name, "refreshUnitCell_") != nullptr ||
        strstr(row.name, "fillRefreshUnitCellScratch_") != nullptr) {
        constexpr uint32_t mgr_ea = 0x7E300000u;
        constexpr uint32_t course_info_ea = 0x7E310000u;
        constexpr uint32_t bg_ea = 0x7E320000u;
        constexpr uint32_t mirror_ea = 0x7E330000u;
        for (uint32_t off = 0; off < 0x400u; off += 0x1000u)
            materialize(mgr_ea + off);
        materialize(mirror_ea + 0x1FFFu);
        materialize(course_info_ea);
        materialize(bg_ea);
        materialize(0x101DAFC0u);
        materialize(0x101D18ECu);
        write_guest_be32(0x101DAFC0u, mgr_ea);
        write_guest_be32(0x101D18ECu, course_info_ea);
        write_guest_u8(course_info_ea + 0x12u, 0u);
        for (uint32_t layer = 0; layer < 3u; ++layer)
            write_guest_be32(mgr_ea + 0x3B0u + layer * 4u, mirror_ea);
        for (uint32_t off = 0; off < 0x2000u; off += 2u)
            write_guest_be16(mirror_ea + off, 0u);
        materialize(0x100E5D08u);
        in.r[3] = bg_ea;
        in.r[4] = 0x20u;
        in.r[5] = 0x10u;
        in.r[6] = 0u;
        if (strstr(row.name, "fillRefreshUnitCellScratch_") != nullptr) {
            constexpr uint32_t scratch_sp = 0x7F000000u - 0x18u;
            in.r[7] = scratch_sp + 8u;
            in.r[8] = scratch_sp + 0xCu;
            in.r[9] = scratch_sp + 0xAu;
        }
    }
    if (bg_unit_grid_stamp_fixture_name(row.name)) {
        const uint32_t stream_cursor_ea = pin_bg_unit_grid_apply_fixture(in, n);
        if (strstr(row.name, "stampUnitCell_") != nullptr) {
            in.r[5] = 0x7E360000u;
            in.r[6] &= 0x3Fu;
            in.r[7] &= 1u;
        } else if (strstr(row.name, "stampStreamRowForward_") != nullptr) {
            in.r[5] = (uint32_t)(int32_t)(in.r[5] & 3u);
            in.r[6] = 0x7E360000u;
            in.r[7] = 0u;
            in.r[8] = 0u;
        } else if (strstr(row.name, "stampStreamRowReverse_") != nullptr) {
            in.r[5] = (uint32_t)(int32_t)(-(int32_t)(in.r[5] & 3u) - 1);
            in.r[6] = 0x7E360000u;
            in.r[7] = 0xCu;
            in.r[8] = 0u;
        } else if (strstr(row.name, "stampStreamSegmented_") != nullptr) {
            in.r[5] = (uint32_t)(int32_t)(in.r[5] & 3u);
            in.r[6] = 0x7E360000u;
            in.r[7] = 3u;
            in.r[8] = 6u;
            in.r[9] = 0xCu;
            in.r[10] = 0u;
        } else if (strstr(row.name, "stampStreamCells_") != nullptr ||
                   strstr(row.name, "stampStreamCellsMode23_") != nullptr) {
            in.r[5] = stream_cursor_ea;
            in.r[6] = (uint32_t)(int32_t)(in.r[6] & 3u);
            in.r[7] = 0x7E360000u;
        }
    }
    if (bg_unit_grid_layer_fixture_name(row.name)) {
        constexpr uint32_t grid_ea = 0x7E340000u;
        constexpr uint32_t apply_ctx_ea = 0x7E350000u;
        constexpr uint32_t archive_ea = 0x7E360000u;
        constexpr uint32_t stream_ea = 0x7E370000u;
        constexpr uint32_t kApplyOffUnitStream = 0xC00u;
        constexpr uint32_t kApplyOffWalkMode = 0xC06u;
        constexpr uint32_t kApplyOffStreamIndex = 0xC08u;
        constexpr uint32_t kApplyOffCursorCol = 0xC0Cu;
        constexpr uint32_t kApplyOffCursorRow = 0xC0Eu;
        constexpr uint32_t kApplyOffPendingUnit = 0xC10u;
        constexpr uint32_t kApplyOffBaseCol = 0xC16u;
        constexpr uint32_t kApplyOffBaseRow = 0xC18u;
        constexpr uint32_t kApplyOffMaxCol = 0xC1Au;
        constexpr uint32_t kApplyOffRecordCount = 0xC1Cu;
        constexpr uint32_t kApplyOffFlatFile = 0xC20u;
        constexpr uint32_t kApplyOffRemapKey = 0xC22u;

        for (uint32_t off = 0; off < 0x2500u; off += 0x1000u)
            materialize(grid_ea + off);
        for (uint32_t off = 0; off < 0xD00u; off += 0x1000u)
            materialize(apply_ctx_ea + off);
        materialize(archive_ea);

        pin_bg_unit_grid_mgr_and_task(grid_ea);

        in.r[3] = grid_ea;
        in.r[4] = apply_ctx_ea;
        write_guest_be32(apply_ctx_ea + kApplyOffUnitStream, stream_ea);
        write_guest_u8(apply_ctx_ea + kApplyOffRemapKey, 0u);
        write_guest_be16(apply_ctx_ea + kApplyOffFlatFile, 0u);
        write_guest_be16(apply_ctx_ea + kApplyOffBaseCol, 0x20u);
        write_guest_be16(apply_ctx_ea + kApplyOffBaseRow, 0x10u);
        write_guest_be16(apply_ctx_ea + kApplyOffMaxCol, 0x21u);
        write_guest_be16(apply_ctx_ea + kApplyOffRecordCount, 1u);
        write_guest_be16(apply_ctx_ea + kApplyOffWalkMode, 0u);
        write_guest_be16(apply_ctx_ea + kApplyOffStreamIndex, 0u);

        write_guest_u8(stream_ea + 0u, 0u);
        write_guest_u8(stream_ea + 1u, 0u);
        write_guest_u8(stream_ea + 2u, 0u);
        write_guest_u8(stream_ea + 3u, 0xFEu);
        write_guest_u8(stream_ea + 4u, 0xFFu);
        for (uint32_t i = 5; i < 0x80u; ++i)
            write_guest_u8(stream_ea + i, 0xFFu);

        if (strstr(row.name, "finishApplyStream") != nullptr) {
            write_guest_be16(apply_ctx_ea + kApplyOffCursorCol, 0x400u);
            write_guest_be16(apply_ctx_ea + kApplyOffCursorRow, 0u);
            in.r[5] = archive_ea;
            in.r[6] = 0u;
        } else if (strstr(row.name, "probeLayeredNeighbor") != nullptr) {
            write_guest_be16(apply_ctx_ea + kApplyOffCursorCol, 0x3FFu);
            write_guest_be16(apply_ctx_ea + kApplyOffCursorRow, 0x1FFu);
            write_guest_be16(apply_ctx_ea + kApplyOffPendingUnit, 1u);
            write_guest_be16(apply_ctx_ea + kApplyOffStreamIndex, 1u);
        } else if (strstr(row.name, "rewriteLayeredPendingUnit_") != nullptr) {
            write_guest_be16(apply_ctx_ea + kApplyOffCursorCol, 0u);
            write_guest_be16(apply_ctx_ea + kApplyOffCursorRow, 0u);
            pin_bg_unit_grid_block_buffer(grid_ea, apply_ctx_ea);
            in.r[5] = in.r[5] & 0xFu;
        } else if (strstr(row.name, "precommitLayeredApply_") != nullptr) {
            write_guest_be16(apply_ctx_ea + kApplyOffCursorCol, 0x20u);
            write_guest_be16(apply_ctx_ea + kApplyOffCursorRow, 0x10u);
            write_guest_be16(apply_ctx_ea + kApplyOffWalkMode, 0u);
            write_guest_be16(apply_ctx_ea + kApplyOffStreamIndex, 0u);
            write_guest_be16(apply_ctx_ea + kApplyOffPendingUnit, 0x0Au);
        } else if (strstr(row.name, "commitApplyUnitHalfword_") != nullptr) {
            write_guest_be16(apply_ctx_ea + kApplyOffCursorCol, 0x20u);
            write_guest_be16(apply_ctx_ea + kApplyOffCursorRow, 0x10u);
            pin_bg_unit_grid_block_buffer(grid_ea, apply_ctx_ea);
            in.r[5] = 0u;
        }
    }
    if (bg_unit_grid_packed_fixture_name(row.name)) {
        pin_bg_unit_grid_packed_fixture(in);
    }
    if (bg_unit_grid_layer_slot_fixture_name(row.name)) {
        pin_bg_unit_grid_layer_slot_fixture(row, in);
    }
    if (bg_unit_grid_parse_fixture_name(row.name)) {
        pin_bg_unit_grid_parse_fixture(row, in);
    }
    Cpu left = in, right = in;
    if (strstr(row.name, "wireApplyLayerSlots_") != nullptr) {
        left.r[4] = in.r[3];
        left.r[5] = in.r[4];
    }
    g_calls.clear();
    g_candidate = 0;
    if (row.addr == 0x0269972Cu && n == 0 && g_seed == 1) {
        const uint32_t img = in.r[4];
        fprintf(stderr, "parse debug (before orig): pair1=%08X/%08X\n", vm_ld32(img + 8),
                vm_ld32(img + 12));
    }
    row.orig(&left);
    if (g_trap) {
        snprintf(why, why_n, "trap %08X", g_trap);
        return false;
    }
    if (row.addr == 0x0269972Cu && n == 0 && g_seed == 1) {
        const uint32_t self = in.r[3];
        const uint32_t img = in.r[4];
        fprintf(stderr, "parse debug (orig): blk0=%08X blk1=%08X b8_0=%08X b8_1=%08X\n",
                vm_ld32(self + 4u), vm_ld32(self + 8u), vm_ld32(self + 0xb8u),
                vm_ld32(self + 0xbcu));
    }
    const uint32_t orig_block1 =
        row.addr == 0x0269972Cu ? vm_ld32(left.r[3] + 0x8u) : 0u;
    uint8_t orig_bytes[4] = {};
    if (row.addr == 0x0269972Cu) {
        for (int b = 0; b < 4; b++)
            orig_bytes[b] = vm_ld8(left.r[3] + 0x8u + (uint32_t)b);
    }
    auto od = diff_of(false, in.r[1]);
    auto oc = g_calls;
    restore_all();
    refill_low_guest();
    if (strstr(row.name, "BgRenderer::initialize") != nullptr)
        pin_bg_renderer_initialize(right);
    g_calls.clear();
    g_trap = 0;
    g_candidate = 1;
    protect_read();
    vm_bind(&right);
    row.cand(&right);
    g_candidate = 0;
    unprotect();
    if (row.addr == 0x0269972Cu && n == 0 && g_seed == 1) {
        const uint32_t self = in.r[3];
        fprintf(stderr, "parse debug (cand): blk1=%08X b8_0=%08X b8_1=%08X\n", vm_ld32(self + 8u),
                vm_ld32(self + 0xb8u), vm_ld32(self + 0xbcu));
    }
    const uint32_t self_ea = in.r[3];
    const uint32_t cand_block1 =
        row.addr == 0x0269972Cu ? vm_ld32(self_ea + 0x8u) : 0u;
    if (verbose && row.addr == 0x0269972Cu) {
        const uint32_t ea = self_ea + 0x0Bu;
        Page* pg = materialize(ea);
        const uint32_t off = ea & 0xFFFu;
        fprintf(stderr, "  mBlock[1] @self %08X word orig %08X cand %08X byte@%08X init %02X orig %02X cand %02X\n",
                self_ea, orig_block1, cand_block1, ea, (unsigned)pg->initial[off],
                (unsigned)orig_bytes[3], (unsigned)vm_ld8(ea));
    }
    if (g_trap) {
        snprintf(why, why_n, "trap %08X", g_trap);
        return false;
    }
    auto cd = diff_of(true, in.r[1]);
    if (!same_calls(oc, g_calls)) {
        snprintf(why, why_n, "call");
        if (verbose) {
            fprintf(stderr, "  calls %zu vs %zu\n", oc.size(), g_calls.size());
            size_t ncall = oc.size() > g_calls.size() ? oc.size() : g_calls.size();
            for (size_t i = 0; i < ncall; i++) {
                fprintf(stderr, "  [%zu] orig %08X r3=%08X r4=%08X | cand %08X r3=%08X r4=%08X%s\n", i,
                        i < oc.size() ? oc[i].target : 0, i < oc.size() ? oc[i].gpr[0] : 0,
                        i < oc.size() ? oc[i].gpr[1] : 0, i < g_calls.size() ? g_calls[i].target : 0,
                        i < g_calls.size() ? g_calls[i].gpr[0] : 0, i < g_calls.size() ? g_calls[i].gpr[1] : 0,
                        (i < oc.size() && i < g_calls.size() && oc[i].target == g_calls[i].target &&
                         oc[i].gpr[0] == g_calls[i].gpr[0] && oc[i].gpr[1] == g_calls[i].gpr[1])
                            ? ""
                            : "  <--");
            }
        }
        return false;
    }
    if (!returns_match(row, left, right)) {
        snprintf(why, why_n, "return");
        if (verbose) {
            fprintf(stderr, "  r3 %08X vs %08X\n", left.r[3], right.r[3]);
        }
        return false;
    }
    if (od != cd) {
        uint32_t ea = od.empty() ? (cd.empty() ? 0 : cd[0].first) : od[0].first;
        snprintf(why, why_n, "mem %08X", ea);
        if (verbose) {
            auto find = [](const std::vector<std::pair<uint32_t, uint8_t>>& v, uint32_t ea) {
                for (const auto& p : v)
                    if (p.first == ea) return p.second;
                return (uint8_t)0xFF;
            };
            fprintf(stderr, "  mem od %zu cd %zu ea %08X byte orig %02X cand %02X\n", od.size(),
                    cd.size(), ea, find(od, ea), find(cd, ea));
            size_t i = 0;
            while (i < od.size() && i < cd.size() && od[i] == cd[i]) i++;
            if (i < od.size() || i < cd.size()) {
                uint32_t oea = i < od.size() ? od[i].first : 0;
                uint32_t cea = i < cd.size() ? cd[i].first : 0;
                fprintf(stderr, "  mem first mismatch @%zu orig %08X:%02X cand %08X:%02X\n", i, oea,
                        i < od.size() ? od[i].second : 0, cea, i < cd.size() ? cd[i].second : 0);
            }
        }
        return false;
    }
    return true;
}

int main(int argc, char** argv) {
    int n = 100;
    int seed = 1;
    int verbose = 0;
    int have_only = 0;
    uint32_t only = 0;
    const char* image = "build/verify/image.bin";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-n") && i + 1 < argc) n = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-seed") && i + 1 < argc) seed = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-only") && i + 1 < argc) {
            only = (uint32_t)strtoul(argv[++i], nullptr, 16);
            have_only = 1;
        } else if (!strcmp(argv[i], "-image") && i + 1 < argc) image = argv[++i];
        else if (!strcmp(argv[i], "-v")) verbose++;
        else {
            fprintf(stderr, "usage: verify [-n N] [-seed S] [-only ADDR] [-image FILE] [-v]\n");
            return 2;
        }
    }
    if (n < 1) n = 1;
    g_seed = (uint64_t)seed;

    struct sigaction sa{};
    sa.sa_sigaction = on_fault;
    sa.sa_flags = SA_SIGINFO;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, nullptr);
    sigaction(SIGBUS, &sa, nullptr);

    load_image(image);
    printf("addr      function                         generated   recorded coverage  first difference\n");
    int failed = 0;
    int ran = 0;
    for (int i = 0; i < g_verify_row_count; i++) {
        const VerifyRow& row = g_verify_rows[i];
        if (have_only && row.addr != only) continue;
        ran++;
        int pass = 0;
        char why[64] = "ok";
        char first[64] = "ok";
        for (int k = 0; k < n; k++) {
            if (one_input(row, (uint32_t)k, verbose, why, sizeof why)) pass++;
            else if (!strcmp(first, "ok")) snprintf(first, sizeof first, "%s", why);
        }
        char gen[32];
        snprintf(gen, sizeof gen, "%d/%d", pass, n);
        printf("%08X  %-40.40s %10s %10s %8s  %s\n", row.addr, row.name, gen, "0/0", "0/0", first);
        if (pass != n) failed = 1;
    }
    if (!ran) {
        fprintf(stderr, "verify: no function matched -only\n");
        return 2;
    }
    return failed ? 1 : 0;
}
