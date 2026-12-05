#include "core/env.h"
#include "hooks/interp_joints.h"

#include <cassert>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace interp::joints;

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

namespace {
std::vector<uint32_t> at(float x, float y, float z) {
    const float m[12] = {1, 0, 0, x, 0, 1, 0, y, 0, 0, 1, z};
    std::vector<uint32_t> w(12);
    for (int k = 0; k < 12; k++) w[k] = f_word(m[k]);
    return w;
}
std::vector<uint32_t> cat(std::initializer_list<std::vector<uint32_t>> ms) {
    std::vector<uint32_t> w;
    for (const auto& m : ms) w.insert(w.end(), m.begin(), m.end());
    return w;
}
void lerp(const float* a, const float* b, float* o, float t) {
    for (int k = 0; k < 12; k++) o[k] = a[k] + (b[k] - a[k]) * t;
}
float tx(const std::vector<uint32_t>& w, int joint) { return word_f(w[12 * joint + 3]); }
bool near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
std::vector<uint32_t> words_of(const float* m, int n) {
    std::vector<uint32_t> w(n);
    for (int k = 0; k < n; k++) w[k] = f_word(m[k]);
    return w;
}
}

int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());

    {
        auto a = at(1, 2, 3), b = at(1, 2, 3.5f);
        assert(stale(true, a.data(), a.data()));
        assert(stale(true, a.data(), nullptr));
        assert(!stale(true, b.data(), a.data()));
        assert(!stale(false, a.data(), a.data()));
        assert(!stale(false, a.data(), nullptr));
    }

    {
        auto prev = cat({at(0, 0, 0), at(0, 0, 0), at(100, 0, 0)});
        auto cur = cat({at(10, 0, 0), at(110, 0, 0), at(110, 0, 0)});
        const uint8_t flags[3] = {0, 1, 0};
        for (float t : {0.25f, 0.5f, 0.75f}) {
            std::vector<uint32_t> out(cur.size());
            Result r = blend(prev.data(), cur.data(), flags, 3, kCutDist, t, out.data(), lerp);
            assert(!r.cut && r.shown == 1);
            assert(near(tx(out, 0), 10 * t));
            assert(near(tx(out, 1), 110));
            assert(near(tx(out, 2), 100 + 10 * t));
        }
        std::vector<uint32_t> out(cur.size());
        Result r = blend(prev.data(), cur.data(), nullptr, 3, kCutDist, 0.25f, out.data(), lerp);
        assert(!r.cut && r.shown == 0 && near(tx(out, 1), 27.5f));
    }

    {
        auto prev = cat({at(5000, 0, 0), at(0, 0, 0)});
        auto cur = cat({at(5010, 0, 0), at(5010, 0, 0)});
        const uint8_t flags[2] = {0, 1};
        std::vector<uint32_t> out(cur.size());
        Result r = blend(prev.data(), cur.data(), flags, 2, kCutDist, 0.5f, out.data(), lerp);
        assert(!r.cut && r.shown == 1 && near(tx(out, 0), 5005) && near(tx(out, 1), 5010));
        const uint8_t none[2] = {0, 0};
        r = blend(prev.data(), cur.data(), none, 2, kCutDist, 0.5f, out.data(), lerp);
        assert(r.cut);
    }

    {
        auto prev = cat({at(0, 0, 0), at(1, 1, 1), at(7, 7, 7)});
        auto cur = cat({at(4, 0, 0), at(1, 1, 5), at(7, 7, 7)});
        const uint8_t flags[3] = {0, 0, 1};
        std::vector<uint32_t> out(cur.size()), ref(cur.size());
        Result r = blend(prev.data(), cur.data(), flags, 3, kCutDist, 0.5f, out.data(), lerp);
        Result r0 = blend(prev.data(), cur.data(), nullptr, 3, kCutDist, 0.5f, ref.data(), lerp);
        assert(!r.cut && r.shown == 0 && !r0.cut && out == ref);
        assert(near(tx(out, 0), 2) && near(word_f(out[12 + 11]), 3));
    }

    {
        const std::vector<uint32_t> garbage = {0xFFFFFFFFu, 0, 0xFFFFFFFFu, 0xFFFFFFFFu, 0x345CDD47u, 0x04000000u, 0, 0,
                                               0xFFFFFFFFu, 0xFFFFFFFFu, 0, 0xFFFFFFFFu};
        auto prev = cat({garbage, at(0, 0, 0), at(-20.6f, -2057.3f, 3651.1f), at(23.9f, -2058.3f, 3674.9f)});
        auto cur = cat({garbage, at(0, 0, 0), at(-10.5f, -2043.2f, 3617.3f), at(21.3f, -2052.8f, 3662.0f)});
        assert(std::isnan(word_f(garbage[3])));
        const uint8_t flags[4] = {0, 1, 0, 0};
        for (float t : {0.25f, 0.5f, 0.75f}) {
            std::vector<uint32_t> out(cur.size());
            Result r = blend(prev.data(), cur.data(), flags, 4, kCutDist, t, out.data(), lerp);
            assert(!r.cut && r.shown == 0);
            assert(std::equal(out.begin(), out.begin() + 12, garbage.begin()));
            assert(std::fabs(tx(out, 2) - (-20.6f + 10.1f * t)) < 0.01f);
            assert(std::fabs(word_f(out[12 * 3 + 11]) - (3674.9f - 12.9f * t)) < 0.01f);
        }
        std::vector<uint32_t> out(cur.size());
        auto moved = cur;
        moved[3] = f_word(5);
        Result r = blend(prev.data(), moved.data(), flags, 4, kCutDist, 0.5f, out.data(), lerp);
        assert(r.cut && r.cut_joint == 0);
        auto jump = cur;
        jump[12 * 2 + 3] = f_word(5000);
        r = blend(prev.data(), jump.data(), flags, 4, kCutDist, 0.5f, out.data(), lerp);
        assert(r.cut && r.cut_joint == 2);
    }

    {
        auto prev = cat({at(1.5f, 2, 3), at(0, 0, 0)});
        auto cur = cat({at(1.5f, 2, 3), at(8, 0, 0)});
        std::vector<uint32_t> out(cur.size());
        int calls = 0;
        auto counting = [&](const float* a, const float* b, float* o, float t) {
            calls++;
            lerp(a, b, o, t);
        };
        Result r = blend(prev.data(), cur.data(), nullptr, 2, kCutDist, 0.5f, out.data(), counting);
        assert(!r.cut && r.shown == 0 && calls == 1);
        assert(std::equal(out.begin(), out.begin() + 12, cur.begin()) && near(tx(out, 1), 4));
    }

    {
        const float ident[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        const float turn[12] = {0, -1, 0, 10, 1, 0, 0, 0, 0, 0, 1, 0};
        auto prev = words_of(ident, 12);
        auto cur = words_of(turn, 12);
        std::vector<uint32_t> out(12);
        Result r = blend(prev.data(), cur.data(), nullptr, 1, kCutDist, 0.25f, out.data(), blend_mtx);
        assert(!r.cut);
        assert(near(word_f(out[0]), 0.75f));
        assert(near(word_f(out[1]), -0.25f));
        assert(near(word_f(out[4]), 0.25f));
        assert(near(word_f(out[5]), 0.75f));
        assert(near(word_f(out[3]), 2.5f));
    }

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    (void)word_f(0);
    (void)word_f(0x0000803fu);
    (void)word_f(0xffffffffu);
    assert(g_logs.empty());

    g_logs.clear();
    (void)f_word(0.f);
    (void)f_word(1.f);
    (void)f_word(-1.f);
    (void)f_word(2.5f);
    assert(g_logs.empty());

    g_logs.clear();
    uint32_t same[12] = {};
    uint32_t other[12] = {};
    other[0] = 1;
    (void)stale(true, same, same);
    (void)stale(true, same, nullptr);
    (void)stale(true, other, same);
    (void)stale(false, same, same);
    (void)stale(false, same, nullptr);
    assert(g_logs.empty());

    g_logs.clear();
    {
        const float ident[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        const float turn[12] = {0, -1, 0, 10, 1, 0, 0, 0, 0, 0, 1, 0};
        float out[12];
        for (float t : {0.f, 0.25f, 0.5f})
            blend_mtx(ident, turn, out, t);
    }
    assert(g_logs.empty());

    g_logs.clear();
    {
        auto prev_odin = cat({at(0, 0, 0), at(10, 0, 0)});
        auto cur_odin = cat({at(10, 0, 0), at(20, 0, 0)});
        const uint8_t flags_odin[2] = {0, 1};
        std::vector<uint32_t> out_odin(24);
        (void)blend(prev_odin.data(), cur_odin.data(), flags_odin, 2, kCutDist, 0.5f, out_odin.data(), lerp);
    }
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    (void)word_f(0);
    (void)f_word(1.f);
    (void)stale(true, nullptr, nullptr);
    {
        const float ident[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        const float turn[12] = {0, -1, 0, 10, 1, 0, 0, 0, 0, 0, 1, 0};
        float out[12];
        blend_mtx(ident, turn, out, 0.25f);
    }
    {
        auto prev_only = cat({at(0, 0, 0), at(10, 0, 0)});
        auto cur_only = cat({at(10, 0, 0), at(20, 0, 0)});
        const uint8_t flags_only[2] = {0, 1};
        std::vector<uint32_t> out_only(24);
        (void)blend(prev_only.data(), cur_only.data(), flags_only, 2, kCutDist, 0.5f, out_only.data(), lerp);
    }
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    puts("interp_joints_test: ok");
    return 0;
}
