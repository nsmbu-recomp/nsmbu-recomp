

#include "core/env.h"
#include "gfx/vulkan/buffer_cache_core.h"

#include <atomic>
#include <chrono>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <thread>
#include <vector>

static std::vector<std::string> g_logs;

void log_msg(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    g_logs.emplace_back(buf);
    std::fprintf(stderr, "%s\n", buf);
}

static void put_env(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

static void clear_env(const char* name) {
#ifdef _WIN32
    _putenv_s(name, "");
#else
    unsetenv(name);
#endif
}

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#include <unistd.h>
#endif

using namespace gfxvk::bufcache;

static uint8_t* g_mem;
constexpr uint64_t kSize = 64ull << 20;
static uint32_t g_page;

static uint32_t host_page() {
#ifdef _WIN32
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return si.dwPageSize;
#else
    return (uint32_t)sysconf(_SC_PAGESIZE);
#endif
}

struct TestBacking : Backing {
    static constexpr uint64_t kBlock = 1 << 20;
    std::vector<std::vector<uint8_t>> blocks;
    std::vector<RangeAllocator> allocators;
    std::vector<Region> pending;
    uint64_t budget = 8 << 20, allocations = 0;
    bool allocate(uint64_t size, Region& out) override {
        for (uint32_t i = 0; i < blocks.size(); i++) {
            uint64_t o = allocators[i].allocate(size);
            if (o == RangeAllocator::kFail) continue;
            out = {i, o, size, blocks[i].data() + o};
            allocations++;
            return true;
        }
        if ((blocks.size() + 1) * kBlock > budget || size > kBlock) return false;
        blocks.emplace_back(kBlock);
        allocators.emplace_back(kBlock);
        return allocate(size, out);
    }
    void retire(const Region& r) override { pending.push_back(r); }
    void complete() {
        for (auto& r : pending) allocators[r.block].release(r.offset, r.size);
        pending.clear();
    }
    bool pending_has(const Region& r) const {
        for (auto& p : pending)
            if (p.block == r.block && p.offset == r.offset) return true;
        return false;
    }
};

static Status use(Cache& c, uint32_t addr, uint32_t size, Entry** out = nullptr) {
    Entry* e;
    Status s = c.lookup({addr, kRaw, 0}, size, e);
    if (s == kMiss) assert(c.upload(*e, g_mem + addr, size));
    if (s != kBypass) assert(!memcmp(e->region.mapped, g_mem + addr, size));
    if (out) *out = e;
    return s;
}

static void run_allocator_checks();

static void allocator_tests() {
    run_allocator_checks();
    printf("allocator: ok\n");
}

static void run_allocator_checks() {
    RangeAllocator a(1024);
    uint64_t x = a.allocate(256), y = a.allocate(256), z = a.allocate(512);
    assert(x == 0 && y == 256 && z == 512 && a.used() == 1024);
    assert(a.allocate(1) == RangeAllocator::kFail);
    a.release(y, 256);
    assert(a.allocate(512) == RangeAllocator::kFail);
    a.release(x, 256);
    assert(a.free_ranges() == 1 && a.allocate(512) == 0);
    a.release(0, 512);
    a.release(z, 512);
    assert(a.free_ranges() == 1 && a.used() == 0 && a.allocate(1024) == 0);

    RangeAllocator b(4096);
    uint64_t p0 = b.allocate(1024), p1 = b.allocate(256), p2 = b.allocate(512), p3 = b.allocate(256);
    (void)p3;
    b.release(p0, 1024);
    b.release(p2, 512);
    assert(b.allocate(512) == p2);
    (void)p1;
}

int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());
#ifdef _WIN32
    g_mem = (uint8_t*)VirtualAlloc(nullptr, kSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
#else
    g_mem = (uint8_t*)mmap(nullptr, kSize, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (g_mem == (uint8_t*)MAP_FAILED) g_mem = nullptr;
#endif
    assert(g_mem);
    assert(wwatch::init(g_mem, kSize) && wwatch::active());
    wwatch::enable_hints();
    g_page = host_page();
    for (uint64_t i = 0; i < kSize; i++) g_mem[i] = (uint8_t)(i * 13 + 5);
    allocator_tests();

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    run_allocator_checks();
    assert(g_logs.empty());

    {
        RangeAllocator r(100);
        assert(r.capacity() == 100 && r.used() == 0 && r.free_ranges() == 1);
        r.reset(0);
        assert(r.capacity() == 0 && r.used() == 0 && r.free_ranges() == 0);
        r.reset(50);
        assert(r.capacity() == 50 && r.used() == 0 && r.free_ranges() == 1);
    }
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        RangeAllocator only(1024);
        assert(only.used() == 0 && only.free_ranges() == 1 && only.capacity() == 1024);
        only.reset(0);
        assert(only.used() == 0 && only.free_ranges() == 0 && only.capacity() == 0);
    }
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        RangeAllocator only(1024);
        assert(only.allocate(256) == 0);
        assert(only.allocate(256) == 256);
        assert(only.used() == 512);
    }
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        RangeAllocator only(1024);
        assert(only.allocate(256) == 0);
        assert(only.allocate(256) == 256);
        only.release(0, 256);
        assert(only.used() == 256 && only.free_ranges() == 2);
    }
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    {
        KeyHash hasher;
        Key raw{0x100000, kRaw, 0, 0};
        Key conv{0x100000, kIndexConverted, 4, 0};
        Key extra{0x100000, kIndexConverted, 4, 0xFFFF};
        assert(hasher(raw) == key_hash_cxx(raw));
        assert(hasher(raw) != hasher(conv));
        assert(hasher(conv) != hasher(extra));
    }
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        KeyHash hasher;
        Key raw{0x100000, kRaw, 0, 0};
        (void)hasher(raw);
    }
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    {
        Key raw{0x100000, kRaw, 0, 0};
        Key conv{0x100000, kIndexConverted, 4, 0};
        Key extra{0x100000, kIndexConverted, 4, 0xFFFF};
        assert(raw == raw);
        assert(!(raw == conv));
        assert(!(conv == extra));
    }
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        Key raw{0x100000, kRaw, 0, 0};
        assert(raw == raw);
    }
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    assert(Cache::round(0) == 256);
    assert(Cache::round(16) == 256);
    assert(Cache::round(17) == 256);
    assert(Cache::round(256) == 256);
    assert(Cache::round(257) == 512);
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert(Cache::round(0) == 256);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    TestBacking backing;
    Cache cache(backing);
    uint64_t frame = 1;
    cache.set_frame(frame);
    const uint32_t P = g_page;

    const uint32_t a = 0x100000;
    Entry* e;
    assert(use(cache, a, 3 * P, &e) == kMiss);
    Region first = e->region;
    assert(use(cache, a, 3 * P) == kHit && use(cache, a, 100) == kHit);
    assert(cache.stats.uploads == 1);
    printf("hit and sub-range: ok\n");

    g_mem[a + P + 7] ^= 0x5A;
    assert(use(cache, a, 3 * P, &e) == kMiss);
    assert(e->region.offset != first.offset && backing.pending_has(first));
    assert(cache.stats.staleWrites == 1);
    backing.complete();
    assert(use(cache, a, 3 * P) == kHit);

    g_mem[a + 5 * P] ^= 1;
    assert(use(cache, a, 3 * P) == kHit);
    printf("invalidation by write fault: ok\n");

    assert(use(cache, a, 4 * P) == kMiss && cache.stats.grows == 1);
    assert(use(cache, a, 4 * P) == kHit && use(cache, a, 3 * P) == kHit);
    printf("grow: ok\n");

    const uint32_t h = 0x200000;
    assert(use(cache, h, 2 * P) == kMiss);
    wwatch::hint(h + 2 * P + 16, 32);
    assert(use(cache, h, 2 * P) == kHit);
    wwatch::hint(h + P + 16, 4);
    assert(use(cache, h, 2 * P) == kMiss);
    wwatch::hint(0, 0x10000000);
    assert(use(cache, h, 2 * P) == kHit);

    uint64_t st = wwatch::arm(h, P);
    wwatch::hint(h, P);
    assert(!wwatch::written_since(h, P, st) && wwatch::changed_since(h, P, st));
    assert(use(cache, h, 2 * P) == kMiss);
    printf("invalidation by hint: ok\n");

    assert(use(cache, a, 4 * P) == kHit && use(cache, h, 2 * P) == kHit);
    std::thread([&] { cache.invalidate_all(); }).join();
    assert(use(cache, a, 4 * P) == kMiss && use(cache, h, 2 * P) == kMiss);
    assert(use(cache, a, 4 * P) == kHit && use(cache, h, 2 * P) == kHit);
    printf("invalidate all: ok\n");

    const uint32_t k = 0x300000;
    assert(use(cache, k, 2 * P) == kMiss);
    {
        wwatch::HostWrite w(k + 100, 64);
        memset(g_mem + k + 100, 0xEE, 64);
    }
    assert(use(cache, k, 2 * P) == kMiss);
    assert(use(cache, k, 2 * P) == kHit);
    printf("host write: ok\n");

    const uint32_t o = 0x400000;
    assert(use(cache, o, 2 * P) == kMiss);
    assert(use(cache, o + P + 64, 2 * P) == kMiss);
    g_mem[o + P + 200] ^= 3;
    assert(use(cache, o, 2 * P) == kMiss && use(cache, o + P + 64, 2 * P) == kMiss);
    g_mem[o + 10] ^= 3;
    assert(use(cache, o + P + 64, 2 * P) == kHit && use(cache, o, 2 * P) == kMiss);
    g_mem[o + 3 * P + 1] ^= 3;
    assert(use(cache, o, 2 * P) == kHit && use(cache, o + P + 64, 2 * P) == kMiss);

    assert(use(cache, o + 32, 64) == kMiss && use(cache, o + 32, 64) == kHit);
    printf("partial overlaps and sub-ranges: ok\n");

    const uint32_t ix = 0x500000;
    uint32_t conv1[4] = {1, 2, 3, 4}, conv2[6] = {1, 2, 3, 1, 3, 4};
    Entry *c1, *c2;
    assert(cache.lookup({ix, kIndexConverted, 4, 0}, 16, c1) == kMiss && cache.upload(*c1, conv1, 16));
    assert(cache.lookup({ix, kIndexConverted, 6, 0}, 16, c2) == kMiss && cache.upload(*c2, conv2, 24));
    assert(c1 != c2);
    assert(cache.lookup({ix, kIndexConverted, 4, 0}, 16, c1) == kHit && !memcmp(c1->region.mapped, conv1, 16));
    assert(cache.lookup({ix, kIndexConverted, 4, 0xFFFF}, 16, c1) == kMiss);
    assert(cache.lookup({ix, kRaw, 0}, 16, c1) == kMiss);
    g_mem[ix + 3] ^= 1;
    assert(cache.lookup({ix, kIndexConverted, 6, 0}, 16, c2) == kMiss);
    printf("derived data keys: ok\n");

    const uint32_t d = 0x600000;
    int bypassed = 0, misses = 0;
    for (int f = 0; f < 200; f++) {
        cache.set_frame(++frame);
        g_mem[d + 40] = (uint8_t)f;
        Status s = use(cache, d, 512);
        bypassed += s == kBypass;
        misses += s == kMiss;
        cache.end_frame(backing.budget);
        backing.complete();
    }
    assert(cache.stats.becameDynamic >= 1 && bypassed > 150 && misses < 20);
    printf("dynamic ranges: ok (%d bypassed, %d uploads in 200 frames)\n", bypassed, misses);

    size_t before = cache.entries();
    cache.set_frame(frame += Cache::kIdleFrames + 100);
    assert(use(cache, a, 4 * P) == kHit);
    cache.end_frame(backing.budget);
    assert(cache.entries() < before && cache.entries() >= 1);
    assert(use(cache, a, 4 * P) == kHit);
    backing.complete();

    for (uint32_t i = 0; i < 30; i++) {
        cache.set_frame(++frame);
        use(cache, 0x800000 + i * 0x40000, 0x30000);
    }
    cache.set_frame(++frame);
    cache.end_frame(1 << 20);
    assert(cache.resident_bytes() <= (1 << 20) / 4 * 3);
    assert(use(cache, 0x800000 + 29 * 0x40000, 0x30000) == kHit);
    backing.complete();
    printf("eviction: ok\n");

    {
        TestBacking tiny;
        tiny.budget = 0;
        Cache small(tiny);
        Entry* t;
        assert(small.lookup({a, kRaw, 0}, 64, t) == kMiss && !small.upload(*t, g_mem + a, 64));
        assert(small.stats.bypassNoMemory == 1);
    }
    printf("no memory: ok\n");

    const uint32_t v = 0xA00000;
    use(cache, v, P, &e);
    assert(use(cache, v, P, &e) == kHit);
    e->region.mapped[5] ^= 0xFF;
    uint32_t diff = 0;
    assert(!cache.verify(*e, g_mem + v, P, &diff) && diff == 5 && cache.stats.verifyMismatches == 1);
    e->region.mapped[5] ^= 0xFF;
    g_mem[v + 9] ^= 0xFF;
    assert(cache.verify(*e, g_mem + v, P) && cache.stats.verifyRaced == 1 && cache.stats.verifyMismatches == 1);

    {
        TestBacking sb;
        Cache shadowed(sb);
        shadowed.keepShadow = true;
        shadowed.set_frame(frame);
        const uint32_t w = 0xA40000;
        Entry* s;
        use(shadowed, w, P, &s);
        assert(s->shadow.size() == P && !memcmp(s->shadow.data(), g_mem + w, P));
        s->region.mapped[3] ^= 0xFF;
        assert(shadowed.verify(*s, g_mem + w, P) && shadowed.stats.verifyMismatches == 0);
        s->region.mapped[3] ^= 0xFF;
        s->shadow[7] ^= 0xFF;
        uint32_t d = 0;
        assert(!shadowed.verify(*s, g_mem + w, P, &d) && d == 7 && shadowed.stats.verifyMismatches == 1);
    }
    printf("verify: ok\n");

    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        TestBacking odin_backing;
        Cache odin_cache(odin_backing);
        odin_cache.set_frame(1);
        const uint32_t odin_addr = 0xB00000;
        Entry* odin_e;
        use(odin_cache, odin_addr, P, &odin_e);
        odin_e->region.mapped[5] ^= 0xFF;
        uint32_t odin_diff = 0;
        assert(!odin_cache.verify(*odin_e, g_mem + odin_addr, P, &odin_diff) && odin_diff == 5);
        odin_e->region.mapped[5] ^= 0xFF;
        g_mem[odin_addr + 9] ^= 0xFF;
        assert(odin_cache.verify(*odin_e, g_mem + odin_addr, P));
        g_mem[odin_addr + 9] ^= 0xFF;
        assert(g_logs.empty());

        clear_env(env::ODIN.name());
        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        TestBacking only_backing;
        Cache only_cache(only_backing);
        only_cache.set_frame(1);
        const uint32_t only_addr = 0xB80000;
        Entry* only_e;
        use(only_cache, only_addr, P, &only_e);
        only_e->region.mapped[5] ^= 0xFF;
        odin_diff = 0;
        assert(!only_cache.verify(*only_e, g_mem + only_addr, P, &odin_diff) && odin_diff == 5);
        only_e->region.mapped[5] ^= 0xFF;
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }

    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        TestBacking cur_backing;
        Cache cur_cache(cur_backing);
        cur_cache.set_frame(1);
        const uint32_t cur_addr = 0xD00000;
        constexpr uint32_t cur_len = 256;
        assert(use(cur_cache, cur_addr, cur_len) == kMiss);
        assert(use(cur_cache, cur_addr, cur_len) == kHit);
        g_mem[cur_addr] ^= 0xFF;
        assert(use(cur_cache, cur_addr, cur_len) == kMiss);
        g_mem[cur_addr] ^= 0xFF;
        assert(g_logs.empty());
        clear_env(env::ODIN.name());

        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        TestBacking only_cur_backing;
        Cache only_cur_cache(only_cur_backing);
        only_cur_cache.set_frame(1);
        const uint32_t only_cur_addr = 0xD80000;
        assert(use(only_cur_cache, only_cur_addr, cur_len) == kMiss);
        assert(use(only_cur_cache, only_cur_addr, cur_len) == kHit);
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }

    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        TestBacking nw_backing;
        Cache nw_cache(nw_backing);
        nw_cache.set_frame(1);
        const uint32_t nw_addr = 0xC00000;
        constexpr uint32_t nw_len = 512;
        assert(use(nw_cache, nw_addr, nw_len) == kMiss);
        for (int f = 2; f <= 4; f++) {
            g_mem[nw_addr] ^= 0xFF;
            nw_cache.set_frame((uint64_t)f);
            Status nw_s = use(nw_cache, nw_addr, nw_len);
            if (f < 4)
                assert(nw_s == kMiss);
            else
                assert(nw_s == kBypass);
        }
        assert(nw_cache.stats.becameDynamic == 1);
        g_mem[nw_addr] ^= 0xFF;
        g_mem[nw_addr] ^= 0xFF;
        g_mem[nw_addr] ^= 0xFF;
        assert(g_logs.empty());
        clear_env(env::ODIN.name());

        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        TestBacking only_nw_backing;
        Cache only_nw_cache(only_nw_backing);
        only_nw_cache.set_frame(1);
        const uint32_t only_nw_addr = 0xC80000;
        assert(use(only_nw_cache, only_nw_addr, nw_len) == kMiss);
        for (int f = 2; f <= 4; f++) {
            g_mem[only_nw_addr] ^= 0xFF;
            only_nw_cache.set_frame((uint64_t)f);
            Status only_nw_s = use(only_nw_cache, only_nw_addr, nw_len);
            if (f < 4)
                assert(only_nw_s == kMiss);
            else
                assert(only_nw_s == kBypass);
        }
        assert(only_nw_cache.stats.becameDynamic == 1);
        g_mem[only_nw_addr] ^= 0xFF;
        g_mem[only_nw_addr] ^= 0xFF;
        g_mem[only_nw_addr] ^= 0xFF;
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }

    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        assert(!Cache::idle(0, 1800, 0));
        assert(Cache::idle(0, 1801, 0));
        assert(!Cache::idle(0, 1801, 2000));
        assert(Cache::idle(100, 1901, 0));
        assert(g_logs.empty());
        clear_env(env::ODIN.name());

        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        assert(Cache::idle(0, 1801, 0));
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }

    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        assert(Cache::resident_target(0) == 0);
        assert(Cache::resident_target(3) == 0);
        assert(Cache::resident_target(4) == 3);
        assert(Cache::resident_target(uint64_t(1) << 20) == (uint64_t(1) << 20) / 4 * 3);
        assert(g_logs.empty());
        clear_env(env::ODIN.name());

        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        assert(Cache::resident_target(uint64_t(1) << 20) == (uint64_t(1) << 20) / 4 * 3);
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }

    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        assert(Cache::sweep(true, 0, 0));
        assert(!Cache::sweep(false, 0, 0));
        assert(!Cache::sweep(false, 63, 0));
        assert(Cache::sweep(false, 64, 0));
        assert(!Cache::sweep(false, 100, 50));
        assert(Cache::sweep(false, 100, 36));
        assert(g_logs.empty());
        clear_env(env::ODIN.name());

        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        assert(Cache::sweep(false, 64, 0));
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }

    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        assert(Cache::classify(true, true, true, true, true) == 1);
        assert(Cache::classify(false, false, true, true, true) == 1);
        assert(Cache::classify(false, true, false, true, true) == 2);
        assert(Cache::classify(false, true, true, true, true) == 0);
        assert(Cache::classify(false, true, true, true, false) == 3);
        assert(Cache::classify(false, true, true, false, true) == 4);
        assert(g_logs.empty());
        clear_env(env::ODIN.name());

        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        assert(Cache::classify(false, true, true, true, true) == 0);
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }

    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        assert(Cache::bypass_or_miss(0, 0) == 1);
        assert(Cache::bypass_or_miss(5, 6) == 2);
        assert(Cache::bypass_or_miss(6, 6) == 1);
        assert(Cache::bypass_or_miss(0, ~uint64_t{0}) == 2);
        assert(g_logs.empty());
        clear_env(env::ODIN.name());

        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        assert(Cache::bypass_or_miss(5, 6) == 2);
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }

    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        assert(Cache::memo_slot(0) == 0);
        assert(Cache::memo_slot(15) == 0);
        assert(Cache::memo_slot(16) == 1);
        assert(Cache::memo_slot(0x1F0) == 31);
        assert(Cache::memo_slot(0x200) == 0);
        assert(Cache::memo_slot(0xFFFFFFFFu) == 31);
        assert(g_logs.empty());
        clear_env(env::ODIN.name());

        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        assert(Cache::memo_slot(16) == 1);
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }

    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        assert(!Cache::over_budget(0, 0, false));
        assert(Cache::over_budget(1, 0, false));
        assert(!Cache::over_budget(5, 5, false));
        assert(Cache::over_budget(5, 5, true));
        assert(!Cache::over_budget(4, 5, false));
        assert(Cache::over_budget(0, 100, true));
        assert(g_logs.empty());
        clear_env(env::ODIN.name());

        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        assert(Cache::over_budget(1, 0, false));
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }

    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        assert(!Cache::lru_candidate(false, 0, 1));
        assert(Cache::lru_candidate(true, 0, 1));
        assert(!Cache::lru_candidate(true, 1, 1));
        assert(!Cache::lru_candidate(true, 2, 1));
        assert(!Cache::lru_candidate(false, 0, 0));
        assert(!Cache::lru_candidate(true, ~uint64_t{0}, 0));
        assert(g_logs.empty());
        clear_env(env::ODIN.name());

        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        assert(Cache::lru_candidate(true, 0, 1));
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }

    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        assert(Cache::under_target(0, 0));
        assert(Cache::under_target(3, 4));
        assert(Cache::under_target(4, 4));
        assert(!Cache::under_target(5, 4));
        assert(Cache::under_target(~uint64_t{0}, ~uint64_t{0}));
        assert(Cache::under_target(0, ~uint64_t{0}));
        assert(g_logs.empty());
        clear_env(env::ODIN.name());

        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        assert(Cache::under_target(4, 4));
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }

    {
        put_env(env::ODIN.name(), "1");
        g_logs.clear();
        Cache::lru_order(nullptr, 0, nullptr);
        {
            uint64_t lastUse[] = {5};
            int order[1] = {-1};
            Cache::lru_order(lastUse, 1, order);
            assert(order[0] == 0);
        }
        {
            uint64_t lastUse[] = {3, 1, 2};
            int order[3] = {-1, -1, -1};
            Cache::lru_order(lastUse, 3, order);
            assert(order[0] == 1 && order[1] == 2 && order[2] == 0);
        }
        {
            uint64_t lastUse[] = {4, 4, 1};
            int order[3] = {-1, -1, -1};
            Cache::lru_order(lastUse, 3, order);
            assert(order[0] == 2 && order[1] == 0 && order[2] == 1);
        }
        assert(g_logs.empty());
        clear_env(env::ODIN.name());

        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        {
            uint64_t lastUse[] = {3, 1, 2};
            int order[3] = {-1, -1, -1};
            Cache::lru_order(lastUse, 3, order);
            assert(order[0] == 1 && order[1] == 2 && order[2] == 0);
        }
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }

    {
        const uint32_t base = 0x1000000, ranges = 64, len = 3000;
        std::atomic<bool> stop{false};
        std::thread writer([&] {
            std::mt19937 rng(7);
            while (!stop.load(std::memory_order_relaxed)) {

                uint32_t r = (rng() % (ranges / 2)) * 2, off = rng() % len;
                g_mem[base + r * 0x2000 + off] = (uint8_t)rng();
                std::this_thread::sleep_for(std::chrono::microseconds(20));
            }
        });
        std::mt19937 rng(11);
        Stats s0 = cache.stats;
        for (int i = 0; i < 200000; i++) {
            if (i % 1000 == 0) {
                cache.set_frame(++frame);
                cache.end_frame(backing.budget);
                backing.complete();
            }
            uint32_t addr = base + (rng() % ranges) * 0x2000;
            Entry* x;
            Status s = cache.lookup({addr, kRaw, 0}, len, x);
            if (s == kMiss) {
                std::vector<uint8_t> copy(g_mem + addr, g_mem + addr + len);
                cache.upload(*x, copy.data(), len);
            } else if (s == kHit) {
                cache.verify(*x, g_mem + addr, len);
            }
        }
        stop = true;
        writer.join();
        printf("concurrent writer: %llu hits verified, %llu raced, %llu uploads, %llu mismatches\n",
               (unsigned long long)(cache.stats.verifyChecks - s0.verifyChecks),
               (unsigned long long)(cache.stats.verifyRaced - s0.verifyRaced),
               (unsigned long long)(cache.stats.uploads - s0.uploads),
               (unsigned long long)(cache.stats.verifyMismatches - s0.verifyMismatches));
        assert(cache.stats.verifyMismatches == s0.verifyMismatches);
    }

    cache.clear();
    backing.complete();
    for (auto& al : backing.allocators) assert(al.used() == 0);
    printf("all regions freed: ok\nbuffer cache test passed\n");
    return 0;
}
