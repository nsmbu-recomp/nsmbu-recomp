#include "overlay/game_font.h"

#include "core/odin_log.h"

#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void game_font_parse_bffnt(const uint8_t* data, size_t size, uint32_t* cps, int cap, int* out_n, int* out_ok);
#endif

namespace game_font {

bool odin_take_parse_bffnt(const uint8_t* d, size_t n, uint32_t* cps, int cap, int* out_n, int* out_ok) {
#if NSMBU_HAS_ODIN
    odin_only_log("parse_bffnt");
    if (!out_n || !out_ok)
        return false;
    game_font_parse_bffnt(d, n, cps, cap, out_n, out_ok);
    return *out_n >= 0;
#else
    (void)d;
    (void)n;
    (void)cps;
    (void)cap;
    (void)out_n;
    (void)out_ok;
    return false;
#endif
}

void odin_compare_parse_bffnt(const uint8_t* d, size_t n, const Glyphs& before, const Glyphs& after, bool cxx_ok) {
#if NSMBU_HAS_ODIN
    std::vector<uint32_t> cps(16384);
    int count = 0, ok = 0;
    game_font_parse_bffnt(d, n, cps.data(), (int)cps.size(), &count, &ok);
    if (count < 0) {
        log_msg("[odin] DIFFER parse_bffnt field=overflow cpp_ok=%d cpp_n=%zu", cxx_ok ? 1 : 0, after.size());
        return;
    }
    Glyphs expect = before;
    for (int i = 0; i < count; i++)
        expect.insert(cps[i]);
    if ((cxx_ok ? 1 : 0) != ok || expect != after)
        log_msg("[odin] DIFFER parse_bffnt cpp_ok=%d odin_ok=%d cpp_n=%zu odin_n=%zu", cxx_ok ? 1 : 0, ok, after.size(),
                expect.size());
#else
    (void)d;
    (void)n;
    (void)before;
    (void)after;
    (void)cxx_ok;
#endif
}

}  // namespace game_font
