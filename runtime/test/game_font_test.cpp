

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "core/env.h"
#include "overlay/game_font.h"
namespace config { std::string game_dir = "/nonexistent-nsmbu-game", save_dir; }
static std::vector<std::string> logs;
void log_msg(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    logs.push_back(buf);
    fprintf(stderr, "%s\n", buf);
}
static void be16(std::vector<uint8_t>& v, size_t at, uint16_t x) { v[at] = x >> 8; v[at + 1] = x & 255; }
static void be32(std::vector<uint8_t>& v, size_t at, uint32_t x) { be16(v, at, x >> 16); be16(v, at + 2, x & 0xFFFF); }
int main() {
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());

    std::vector<uint8_t> f(0x200, 0);
    memcpy(&f[0], "FFNT", 4); f[4] = 0xFE; f[5] = 0xFF; be16(f, 6, 0x14);
    memcpy(&f[0x14], "FINF", 4);
    const size_t c1 = 0x40, c2 = 0x80, c3 = 0xC0;
    be32(f, 0x14 + 0x1C, c1 + 8);
    auto cmap = [&](size_t at, uint16_t first, uint16_t last, uint16_t method, size_t next) {
        memcpy(&f[at], "CMAP", 4); be16(f, at + 8, first); be16(f, at + 10, last); be16(f, at + 12, method);
        be32(f, at + 16, next ? next + 8 : 0);
    };
    cmap(c1, 'A', 'C', 0, c2);
    cmap(c2, 'a', 'c', 1, c3);
    be16(f, c2 + 20, 0); be16(f, c2 + 22, 0xFFFF); be16(f, c2 + 24, 1);
    cmap(c3, 0, 0xFFFF, 2, 0);
    be16(f, c3 + 20, 2); be16(f, c3 + 22, 0x3042); be16(f, c3 + 24, 5); be16(f, c3 + 26, 0x4E2D); be16(f, c3 + 28, 6);
    game_font::Glyphs g;
    assert(game_font::parse_bffnt(f.data(), f.size(), g));
    assert(g.size() == 7 && g.count('A') && g.count('C') && g.count('a') && !g.count('b') && g.count('c') && g.count(0x3042) && g.count(0x4E2D));
    const std::vector<uint8_t> good = f;
    f[0] = 'X';
    game_font::Glyphs none;
    assert(!game_font::parse_bffnt(f.data(), f.size(), none));
    auto same = [](const game_font::Glyphs& set) {
        return set.size() == 7 && set.count('A') && set.count('C') && set.count('a') && !set.count('b') && set.count('c') &&
               set.count(0x3042) && set.count(0x4E2D);
    };
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    game_font::Glyphs shadow;
    assert(game_font::parse_bffnt(good.data(), good.size(), shadow) && same(shadow));
    game_font::Glyphs bad;
    assert(!game_font::parse_bffnt(f.data(), f.size(), bad) && bad.empty());
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    game_font::Glyphs only;
    assert(game_font::parse_bffnt(good.data(), good.size(), only) && same(only));
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    puts("game_font_test: CMAP direct / table / scan, bad data passed");
}
