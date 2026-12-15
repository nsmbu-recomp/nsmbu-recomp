
#ifdef __APPLE__
#include <TargetConditionals.h>
#include <mach/mach.h>
#if !TARGET_OS_IPHONE
#include <mach/mach_vm.h>
#endif
#include <mach-o/ldsyms.h>
#endif
#include "platform/host.h"
#include "core/write_watch.h"
#include "core/user_error.h"
#include <zlib.h>
#ifdef __ANDROID__
#include <android/log.h>
#endif

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

#include "recomp_table.h"
#include "core/runtime.h"
#include "core/env.h"
#include "core/log_queue.h"
#if defined(NSMBU_DECOMP) && !defined(__APPLE__) && !defined(_WIN32)
#include <stdio.h>
#include <sys/syscall.h>
#include <unistd.h>
#ifndef MAP_FIXED_NOREPLACE
#define MAP_FIXED_NOREPLACE 0x100000
#endif
#endif

bool g_trace_hle = false;
namespace config {
std::string game_dir = "game";
std::string save_dir = "nsmbu/save";
}

static std::mutex g_log_mutex;  // NSMBU_LOG_SYNC=1: lines written on the calling thread, under this lock

static constexpr int kLogRing = 200, kLogLine = 240;
static char g_log_ring[kLogRing][kLogLine];
static std::atomic<uint32_t> g_log_next{0};
static void (*g_log_sink)(const char*, size_t) = nullptr;
static std::mutex& log_sink_mutex() {
    static auto* m = new std::mutex;
    return *m;
}

static void ring_put(const char* s, size_t n) {
    char* line = g_log_ring[g_log_next.load() % kLogRing];
    const size_t k = std::min(n, (size_t)kLogLine - 1);
    memcpy(line, s, k);
    line[k] = 0;
    g_log_next++;
}

static void log_write_records(const std::string& rec) {
#ifdef __ANDROID__
    std::lock_guard<std::mutex> lk(log_sink_mutex());
    logq::Queue::each(rec, [](const char* s, size_t n) {
        if (g_log_sink) g_log_sink(s, n);
        __android_log_write(ANDROID_LOG_INFO, "nsmbu", s);
    });
#else
    static thread_local std::string out;
    out.clear();
    {
        std::lock_guard<std::mutex> lk(log_sink_mutex());
        logq::Queue::each(rec, [](const char* s, size_t n) {
            if (g_log_sink) g_log_sink(s, n);
            out.append(s, n);
            out.push_back('\n');
        });
    }
    if (!out.empty()) fwrite(out.data(), 1, out.size(), stderr);
#endif
}

static bool log_sync() {
    static const bool on = env::LOG_SYNC.on();
    return on;
}

static logq::Queue& log_queue() {
    static auto* q = [] {
        auto* made = new logq::Queue(log_write_records);
        atexit([] { log_flush(); });
        return made;
    }();
    return *q;
}

void log_set_sink(void (*sink)(const char*, size_t)) {
    log_flush();
    std::lock_guard<std::mutex> lk(log_sink_mutex());
    g_log_sink = sink;
}

void log_msg(const char* fmt, ...) {
    char buf[4096];
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    const int n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    const char* full = buf;
    std::string big;
    if (n >= (int)sizeof buf) {
        big.resize((size_t)n);
        vsnprintf(big.data(), (size_t)n + 1, fmt, ap2);
        full = big.data();
    }
    va_end(ap2);
    const size_t len = n > 0 ? (size_t)n : 0;
    if (log_sync()) {
        std::lock_guard<std::mutex> lk(g_log_mutex);
        ring_put(full, len);
        std::string rec;
        logq::Queue::append(rec, full, len);
        log_write_records(rec);
        return;
    }
    log_queue().push(full, len, [&] {
        std::lock_guard<std::mutex> ring(g_log_mutex);
        ring_put(full, len);
    });
}

bool log_flush() {
    if (log_sync()) return true;
    return log_queue().flush();
}

void log_crash_flush() {
    if (log_sync()) return;
    std::string rec;
    if (!log_queue().try_take(rec) || rec.empty()) return;
    std::unique_lock<std::mutex> lk(log_sink_mutex(), std::try_to_lock);
    logq::Queue::each(rec, [&](const char* s, size_t n) {
        if (lk.owns_lock() && g_log_sink) g_log_sink(s, n);
#ifdef __ANDROID__
        __android_log_write(ANDROID_LOG_INFO, "nsmbu", s);
#elif defined(_WIN32)
        _write(2, s, (unsigned)n);
        _write(2, "\n", 1);
#else
        if (write(2, s, n) < 0 || write(2, "\n", 1) < 0) {}
#endif
    });
}

void log_ring_write(int fd, void (*out)(int, const char*, size_t)) {
    uint32_t n = g_log_next.load();
    uint32_t first = n > (uint32_t)kLogRing ? n - kLogRing : 0;
    for (uint32_t i = first; i < n; i++) {
        const char* l = g_log_ring[i % kLogRing];
        out(fd, l, strnlen(l, kLogLine));
        out(fd, "\n", 1);
    }
}

void log_ring_copy(std::vector<std::string>& out) {
    std::lock_guard<std::mutex> lk(g_log_mutex);
    uint32_t n = g_log_next.load();
    uint32_t first = n > (uint32_t)kLogRing ? n - kLogRing : 0;
    out.clear();
    out.reserve(n - first);
    for (uint32_t i = first; i < n; i++) {
        const char* l = g_log_ring[i % kLogRing];
        out.emplace_back(l, strnlen(l, kLogLine));
    }
}

void fatal(const char* fmt, ...) {
    char message[4096];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(message, sizeof message, fmt, ap);
    va_end(ap);
    LOG("FATAL: %s", message);
    log_flush();
    abort();
}

#ifdef PPC_MEM_BASE_DYNAMIC
extern "C" uint8_t* g_ppc_mem_base = nullptr;
#endif

namespace mem {
static std::atomic<uint32_t> g_runtime_top{kRuntimeStart};

void init() {
#ifdef __APPLE__
#if TARGET_OS_IPHONE
#ifdef PPC_MEM_BASE_DYNAMIC
    vm_address_t addr = 0;
    kern_return_t kr = vm_allocate(mach_task_self(), &addr, 0x100000000ull, VM_FLAGS_ANYWHERE);
    if (kr == KERN_SUCCESS) g_ppc_mem_base = (uint8_t*)addr;
#else
    vm_address_t addr = (vm_address_t)PPC_MEM_BASE;
    kern_return_t kr = vm_allocate(mach_task_self(), &addr, 0x100000000ull, VM_FLAGS_FIXED);
#endif
    if (kr != KERN_SUCCESS) {
        // shown on screen (fatal() only logs): the likely cause is the signing, which the player can fix
        char why[256];
        snprintf(why, sizeof why, "Cannot reserve the game's 4 GiB of memory (kr=%d).\n\nThe app needs the extended virtual "
                 "addressing entitlement. Sign it with a profile that grants it.", kr);
        user_error::fail(why);
    }
    LOG("[mem] guest memory at %p", (void*)addr);
#else
    mach_vm_address_t addr = (mach_vm_address_t)PPC_MEM_BASE;
    kern_return_t kr = mach_vm_allocate(mach_task_self(), &addr, 0x100000000ull, VM_FLAGS_FIXED);
    if (kr != KERN_SUCCESS) fatal("cannot reserve guest address space at %p (kr=%d)", PPC_MEM_BASE, kr);
#endif

    mprotect(PPC_MEM_BASE, 0x10000, PROT_NONE);
#elif defined(_WIN32)
    void* p = VirtualAlloc(PPC_MEM_BASE, 0x100000000ull, MEM_RESERVE | MEM_COMMIT | MEM_WRITE_WATCH, PAGE_READWRITE);
    if(p != PPC_MEM_BASE) fatal("cannot reserve guest address space (error=%lu)",GetLastError());
    DWORD old; if(!VirtualProtect(PPC_MEM_BASE,0x10000,PAGE_NOACCESS,&old)) fatal("cannot protect guest null page");
#else

#ifdef __ANDROID__

    void* p = mmap(PPC_MEM_BASE,0x100000000ull,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE,-1,0);
#elif defined(NSMBU_DECOMP)
    // Decompiled bodies use guest addresses as host pointers. Map the same pages at those addresses.
    int fd = (int)syscall(SYS_memfd_create, "nsmbu-guest", 1);
    if (fd < 0 || ftruncate(fd, (off_t)0x100000000ull) != 0)
        fatal("decomp build: cannot create the guest memory file");
    void* p = mmap(PPC_MEM_BASE, 0x100000000ull, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED | MAP_NORESERVE, fd, 0);
    if (p != PPC_MEM_BASE) {
        if (p != MAP_FAILED) munmap(p, 0x100000000ull);
        fatal("cannot reserve guest address space at %p", PPC_MEM_BASE);
    }
    std::vector<std::pair<uint64_t, uint64_t>> used;
    if (FILE* maps = fopen("/proc/self/maps", "r")) {
        char line[512];
        while (fgets(line, sizeof line, maps)) {
            unsigned long a = 0, b = 0;
            if (sscanf(line, "%lx-%lx", &a, &b) != 2) continue;
            if (b <= 0x10000ul || a >= 0x100000000ull) continue;
            if (a < 0x10000ul) a = 0x10000ul;
            if (b > 0x100000000ull) b = 0x100000000ull;
            used.push_back({a, b});
        }
        fclose(maps);
    }
    std::sort(used.begin(), used.end());
    uint64_t cursor = 0x10000;
    for (auto [lo, hi] : used) {
        if (lo > cursor) {
            void* q = mmap((void*)cursor, lo - cursor, PROT_READ | PROT_WRITE,
                           MAP_SHARED | MAP_FIXED_NOREPLACE | MAP_NORESERVE, fd, (off_t)cursor);
            if (q == MAP_FAILED) fatal("decomp build: cannot mirror guest memory at %p", (void*)cursor);
        }
        if (hi > cursor) cursor = hi;
    }
    if (cursor < 0x100000000ull) {
        void* q = mmap((void*)cursor, 0x100000000ull - cursor, PROT_READ | PROT_WRITE,
                       MAP_SHARED | MAP_FIXED_NOREPLACE | MAP_NORESERVE, fd, (off_t)cursor);
        if (q == MAP_FAILED) fatal("decomp build: cannot mirror guest memory at %p", (void*)cursor);
    }
    close(fd);
    LOG("[mem] decomp guest mirror uses the guest addresses");
#else
    void* p = mmap(PPC_MEM_BASE,0x100000000ull,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
#endif
    if(p != PPC_MEM_BASE) { if(p!=MAP_FAILED)munmap(p,0x100000000ull); fatal("cannot reserve guest address space at %p",PPC_MEM_BASE); }
    if(mprotect(PPC_MEM_BASE,0x10000,PROT_NONE))fatal("cannot protect guest null page");
#endif

    if (!wwatch::init(PPC_MEM_BASE, 0x100000000ull)) LOG("[mem] write tracking unavailable: textures use sampled change checks");
}

static std::mutex g_alloc_log_m;
static std::vector<AllocRec> g_alloc_log;

static uint32_t bump(std::atomic<uint32_t>& top, uint32_t size, uint32_t align, uint32_t end) {
    uint32_t cur = top.load();
    uint32_t start;
    do {
        start = (cur + align - 1) & ~(align - 1);
        if (start + size > end) fatal("runtime guest region exhausted");
    } while (!top.compare_exchange_weak(cur, start + size));
    memset(ptr(start), 0, size);
    return start;
}

__attribute__((noinline)) uint32_t runtime_alloc(uint32_t size, uint32_t align) {
    uint32_t a = bump(g_runtime_top, size, align, kHostStart);

    uint64_t tag = (uint64_t)((uintptr_t)__builtin_return_address(0) - host::executable_base());
    std::lock_guard<std::mutex> lk(g_alloc_log_m);
    g_alloc_log.push_back({a, size, tag});
    return a;
}

static std::atomic<uint32_t> g_host_top{kHostStart};
uint32_t host_alloc(uint32_t size, uint32_t align) { return bump(g_host_top, size, align, kFixedStart); }

void reset_allocators() {
    g_runtime_top.store(kRuntimeStart);
    g_host_top.store(kHostStart);
    std::lock_guard<std::mutex> lk(g_alloc_log_m);
    g_alloc_log.clear();
}

uint32_t runtime_top() { return g_runtime_top.load(); }
void raise_runtime_top(uint32_t top) {
    uint32_t cur = g_runtime_top.load();
    while (cur < top && !g_runtime_top.compare_exchange_weak(cur, top)) {}
}
std::vector<AllocRec> runtime_alloc_log() {
    std::vector<AllocRec> v;
    {
        std::lock_guard<std::mutex> lk(g_alloc_log_m);
        v = g_alloc_log;
    }
    std::sort(v.begin(), v.end(), [](const AllocRec& a, const AllocRec& b) { return a.addr < b.addr; });
    return v;
}

std::string read_cstr(uint32_t ea) {
    if (!ea) return {};
    return std::string((const char*)ptr(ea));
}

void write_cstr(uint32_t ea, const std::string& s, uint32_t max) {
    uint32_t n = (uint32_t)std::min<size_t>(s.size(), max - 1);
    memcpy(ptr(ea), s.data(), n);
    ptr(ea)[n] = 0;
}
}

static uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static uint16_t be16(const uint8_t* p) { return (uint16_t)(p[0] << 8 | p[1]); }

bool load_rpx(const std::string& path, LoadedModule& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), {});
    uint32_t shoff = be32(&d[0x20]);
    uint16_t shentsize = be16(&d[0x2E]), shnum = be16(&d[0x30]);
    out.entry = be32(&d[0x18]);
    out.data_end = 0;

    struct Sec {
        uint32_t type = 0, flags = 0, addr = 0, size = 0;
        std::vector<uint8_t> data;
    };
    std::vector<Sec> secs;
    secs.reserve(shnum);
    uint32_t mem2_lo = ~0u, mem2_hi = 0;
    for (int i = 0; i < shnum; i++) {
        const uint8_t* sh = &d[shoff + i * shentsize];
        Sec sec;
        sec.type = be32(sh + 4);
        sec.flags = be32(sh + 8);
        sec.addr = be32(sh + 12);
        uint32_t off = be32(sh + 16);
        sec.size = be32(sh + 20);
        if (sec.type != 8 && sec.size) {
            if (sec.flags & 0x08000000) {
                uLongf dlen = be32(&d[off]);
                sec.data.resize(dlen);
                if (uncompress(sec.data.data(), &dlen, &d[off + 4], sec.size - 4) != Z_OK) fatal("zlib error in section %d", i);
            } else {
                sec.data.assign(d.begin() + off, d.begin() + off + sec.size);
            }
        }
        if (sec.type == 0x80000004 && sec.data.size() >= 0x30) {
            out.sda_base = be32(&sec.data[0x24]);
            out.sda2_base = be32(&sec.data[0x28]);
            out.stack_size = be32(&sec.data[0x2C]);
        }
        if ((sec.flags & 2) && sec.addr >= 0x02000000 && sec.addr < 0xC0000000) {
            uint32_t end = sec.addr + (sec.type == 8 ? sec.size : (uint32_t)sec.data.size());
            if (sec.addr >= mem::kMem2Start && sec.addr < mem::kMem2End) {
                mem2_lo = std::min(mem2_lo, sec.addr);
                mem2_hi = std::max(mem2_hi, end);
            }
            secs.push_back(std::move(sec));
        }
    }

    if (mem2_lo < mem2_hi) memset(mem::ptr(mem2_lo), 0, mem2_hi - mem2_lo);

    for (Sec& sec : secs) {
        if (sec.type == 8) {
            memset(mem::ptr(sec.addr), 0, sec.size);
            out.data_end = std::max(out.data_end, sec.addr + sec.size);
        } else {
            memcpy(mem::ptr(sec.addr), sec.data.data(), sec.data.size());
            if (sec.addr >= mem::kMem2Start) out.data_end = std::max(out.data_end, sec.addr + (uint32_t)sec.data.size());
        }
    }
    return true;
}

namespace dispatch {
static constexpr uint32_t kTextBase = 0x02000000;
static constexpr uint32_t kTextSize = 0x01000000;
static PpcFunc* g_text_table;

static constexpr uint32_t kSlotBase = 0xC0000000, kSlotSize = 0x40000;
static constexpr uint32_t kHostSize = 0x80000;
static std::atomic<PpcFunc> g_slot_table[kSlotSize / 4];
static std::atomic<PpcFunc> g_host_table[kHostSize / 8];
static std::unordered_map<uint32_t, PpcFunc> g_other;
static std::shared_mutex g_other_mutex;
static std::atomic<uint32_t> g_next_host{mem::kHleFuncBase};
static std::unordered_map<uint32_t, std::string> g_host_names;

void init() {
    g_text_table = (PpcFunc*)calloc(kTextSize / 4, sizeof(PpcFunc));
    for (unsigned i = 0; i < g_recomp_func_count; i++) set(g_recomp_funcs[i].addr, g_recomp_funcs[i].fn);

    for (unsigned i = 0; i < g_recomp_import_count; i++)
        if (g_recomp_imports[i].is_func) set(g_recomp_imports[i].slot, g_recomp_imports[i].fn);
}

void set(uint32_t addr, PpcFunc fn) {
    if (addr - kTextBase < kTextSize) {
        g_text_table[(addr - kTextBase) >> 2] = fn;
        return;
    }
    if (addr - kSlotBase < kSlotSize && !(addr & 3)) { g_slot_table[(addr - kSlotBase) >> 2] = fn; return; }
    if (addr - mem::kHleFuncBase < kHostSize && !(addr & 7)) { g_host_table[(addr - mem::kHleFuncBase) >> 3] = fn; return; }
    std::unique_lock lk(g_other_mutex);
    g_other[addr] = fn;
}

PpcFunc lookup(uint32_t addr) {
    if (addr - kTextBase < kTextSize) return g_text_table[(addr - kTextBase) >> 2];
    if (addr - kSlotBase < kSlotSize && !(addr & 3)) return g_slot_table[(addr - kSlotBase) >> 2].load(std::memory_order_relaxed);
    if (addr - mem::kHleFuncBase < kHostSize && !(addr & 7))
        return g_host_table[(addr - mem::kHleFuncBase) >> 3].load(std::memory_order_relaxed);
    std::shared_lock lk(g_other_mutex);
    auto it = g_other.find(addr);
    return it == g_other.end() ? nullptr : it->second;
}

std::vector<std::pair<uint32_t, std::string>> host_functions() {
    std::shared_lock lk(g_other_mutex);
    std::vector<std::pair<uint32_t, std::string>> v(g_host_names.begin(), g_host_names.end());
    std::sort(v.begin(), v.end());
    return v;
}

uint32_t register_host(PpcFunc fn, const char* name) {
    uint32_t a = g_next_host.fetch_add(8);
    set(a, fn);
    std::unique_lock lk(g_other_mutex);
    g_host_names[a] = name;
    return a;
}
}

extern "C" void ppc_dispatch(Cpu* c) {
    PpcFunc f = dispatch::lookup(c->pc);
    if (!f) {
        auto word = [](uint32_t a) { return a >= 0x10000u ? ld32(a) : 0; };
        log_msg("[dispatch] pc=%08X lr=%08X ctr=%08X r3=%08X r4=%08X r11=%08X r12=%08X r29=%08X r30=%08X",
                c->pc, c->lr, c->ctr, c->r[3], c->r[4], c->r[11], c->r[12], c->r[29], c->r[30]);
        log_msg("[dispatch] r30 words %08X %08X %08X %08X  r12 words %08X %08X %08X %08X",
                word(c->r[30]), word(c->r[30] + 4), word(c->r[30] + 8), word(c->r[30] + 12),
                word(c->r[12]), word(c->r[12] + 4), word(c->r[12] + 8), word(c->r[12] + 12));
        fatal("indirect branch to unknown address %08X (lr=%08X ctr=%08X)", c->pc, c->lr, c->ctr);
    }
    MUSTTAIL return f(c);
}

extern "C" void ppc_cr_poisoned(Cpu* c, int bit, uint32_t addr) {
    fatal("CR liveness: bit %d read at %08X without a live store (lr=%08X)", bit, addr, c->lr);
}

extern "C" void ppc_single_failed(uint32_t at, double v) {
    static std::mutex m;
    static std::unordered_map<uint32_t, uint64_t> seen;
    std::lock_guard<std::mutex> lk(m);
    if (seen[at]++ == 0 && seen.size() <= 100)
        LOG("[single check] %08X: multiplier %.17g (%016llX) is not single precision", at, v,
            (unsigned long long)f64_as_u64(v));
}


uint32_t guest_call(Cpu* c, uint32_t fn, std::initializer_list<uint32_t> args) {
    uint32_t save_lr = c->lr, save_ctr = c->ctr, save_sp = c->r[1];

    c->r[1] -= 0x40;
    st32(c->r[1], save_sp);
    int i = 3;
    for (uint32_t a : args) c->r[i++] = a;
    c->lr = 0;
    c->pc = fn;
    ppc_dispatch(c);
    c->r[1] = save_sp;
    c->lr = save_lr;
    c->ctr = save_ctr;
    return c->r[3];
}

extern "C" void ppc_unimplemented(Cpu* c, uint32_t addr, uint32_t insn) {
    fatal("unimplemented instruction %08X at %08X (lr=%08X)", insn, addr, c->lr);
}

extern "C" void ppc_trap(Cpu* c, uint32_t addr) {
    fatal("guest trap at %08X (lr=%08X r3=%08X)", addr, c->lr, c->r[3]);
}

static std::vector<HleReg*>& hle_registry() {
    static std::vector<HleReg*> r;
    return r;
}
HleReg::HleReg(const char* l, const char* n, PpcFunc f) : lib(l), name(n), fn(f) { hle_registry().push_back(this); }

PpcFunc hle_find(const char* lib, const char* name) {
    std::string l = lib;
    if (l.size() > 4 && l.substr(l.size() - 4) == ".rpl") l.resize(l.size() - 4);
    for (HleReg* r : hle_registry())
        if (l == r->lib && strcmp(name, r->name) == 0) return r->fn;
    return nullptr;
}

PpcFunc hle_find_any(const char* name) {
    for (HleReg* r : hle_registry())
        if (strcmp(name, r->name) == 0) return r->fn;
    return nullptr;
}

extern "C" void hle_unimplemented(Cpu* c, const char* lib, const char* name) {
    static std::mutex m;
    static std::unordered_map<std::string, int> seen;
    {
        std::lock_guard<std::mutex> lk(m);
        int& n = seen[std::string(lib) + "." + name];
        if (n++ < 3)
            log_msg("[hle] unimplemented %s.%s(%08X, %08X, %08X, %08X) lr=%08X", lib, name, c->r[3], c->r[4], c->r[5],
                    c->r[6], c->lr);
    }
    c->r[3] = 0;
}
