#include "gx2/register_blocks.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

static std::vector<std::string> logs;
void log_msg(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    logs.emplace_back(buf);
    std::fprintf(stderr, "%s\n", buf);
}

int main() {
    constexpr size_t words = 65536, primitive = 0x2256;
    gx2::RegisterBlocks<words> blocks;
    std::vector<uint32_t> regs(words), baseline(words);
    std::array<std::vector<uint32_t>, 5> contexts, full;
    for (auto& c : contexts) c.resize(words);
    full = contexts;
    int active = -1;
    std::mt19937 rng(0x81ca);
    auto relevant = [](uint32_t r, uint32_t, uint32_t) { return r % 4 == 0; };
    for (int step = 0; step < 20000; ++step) {
        unsigned op = rng() % 8, slot = rng() % contexts.size();
        if (op <= 2) {

            size_t first = rng() % words, n = std::min<size_t>(1 + rng() % 600, words - first);
            blocks.touch(first, n);
            for (size_t i = first; i < first + n; ++i) {
                uint32_t v = op == 0 ? 0 : op == 1 ? regs[i] : rng();
                regs[i] = baseline[i] = v;
                if (active >= 0) contexts[active][i] = full[active][i] = v;
            }
        } else if (op == 3) {
            contexts[slot].assign(words, 0); full[slot].assign(words, 0);
            active = slot;
        } else if (op == 4) active = -1;
        else if (op == 5) {
            regs[primitive] = baseline[primitive] = rng();
        } else if (op == 6) {

            blocks = {};
            blocks.include(regs.data());
            for (const auto& c : contexts) blocks.include(c.data());
        } else {
            blocks.touch(primitive, 1);
            bool expected = false;
            for (size_t i = 0; i < words; ++i)
                expected |= baseline[i] != full[slot][i] && relevant(i, baseline[i], full[slot][i]);
            bool changed = blocks.restore(regs.data(), contexts[slot].data(), relevant);
            baseline = full[slot];
            assert(changed == expected);
            assert(regs == baseline);
            assert(!blocks.restore(regs.data(), contexts[slot].data(), relevant));
            active = slot;
        }
        assert(regs == baseline);
        assert(contexts == full);
    }
    {
        gx2::RegisterBlocks<words> one;
        std::vector<uint32_t> live(words), saved(words);
        auto relevant = [](uint32_t r, uint32_t, uint32_t) { return r % 4 == 0; };
        setenv(env::ODIN.name(), "1", 1);
        logs.clear();
        {
            gx2::RegisterBlocks<words> span;
            span.touch(250, 20);
            span.touch(250, 20);
            span.touch(0, 0);
            span.touch(words, 1);
        }
        assert(logs.empty());
        one.touch(0, 10);
        live[0] = 1;
        saved[0] = 2;
        live[1] = 5;
        saved[1] = 9;
        live[1000] = 7;
        saved[1000] = 8;
        assert(logs.empty());
        assert(one.restore(live.data(), saved.data(), relevant));
        assert(live[0] == 2 && live[1] == 9 && live[1000] == 7);
        assert(!one.restore(live.data(), saved.data(), relevant));
        one.touch(256, 1);
        live[257] = 3;
        saved[257] = 4;
        assert(!one.restore(live.data(), saved.data(), relevant));
        assert(live[257] == 4 && live[1000] == 7);
        {
            gx2::RegisterBlocks<words> inc;
            std::vector<uint32_t> file(words), cur(words), prev(words);
            file[1] = 1;
            file[1000] = 9;
            inc.include(file.data());
            inc.include(file.data());
            cur[1] = 3;
            prev[1] = 6;
            cur[1000] = 4;
            prev[1000] = 8;
            cur[2000] = 1;
            prev[2000] = 2;
            assert(inc.restore(cur.data(), prev.data(), relevant));
            assert(cur[1] == 6 && cur[1000] == 8 && cur[2000] == 1);
        }
        assert(logs.empty());
        unsetenv(env::ODIN.name());
        setenv(env::ODIN_ONLY.name(), "1", 1);
        env::odin_only_fallback_count() = 0;
        logs.clear();
        live[0] = 1;
        saved[0] = 2;
        one.touch(0, 1);
        assert(one.restore(live.data(), saved.data(), relevant));
        assert(live[0] == 2);
        {
            gx2::RegisterBlocks<words> inc;
            std::vector<uint32_t> file(words), cur(words), prev(words);
            file[1000] = 1;
            inc.include(file.data());
            cur[1000] = 4;
            prev[1000] = 8;
            cur[4] = 1;
            prev[4] = 2;
            assert(inc.restore(cur.data(), prev.data(), relevant));
            assert(cur[1000] == 8 && cur[4] == 1);
        }
#if NSMBU_HAS_ODIN
        assert(!logs.empty());
        for (const std::string& line : logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(logs.empty());
#endif
        unsetenv(env::ODIN_ONLY.name());
    }
    puts("20000 random register write/setup/switch/load sequences match full-copy reference");
}
