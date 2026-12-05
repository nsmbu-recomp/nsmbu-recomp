

#include "audio/audio_output_mode.h"

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using audio::Fader;
using audio::OutputSelect;

static int g_failed = 0;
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

#define CHECK(cond)                                                                                        \
    do {                                                                                                   \
        if (!(cond)) {                                                                                     \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);                  \
            g_failed++;                                                                                    \
        }                                                                                                  \
    } while (0)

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

struct GameFader {
    Fader f;
    float step = 0;
    void set(uint32_t frames, float v) {
        if (f.value == v) { f.frames = 0; return; }
        f.target = v;
        f.frames = frames;
        if (frames == 0) { f.value = v; step = 0; }
        else step = (f.value - v) / (float)frames;
    }
    void update() {
        if (!f.frames) return;
        if (--f.frames) f.value -= step;
        else { f.value = f.target; step = 0; }
    }
};

struct Game {
    GameFader tv, drc;
    float tv_gain = 1, drc_gain = 0;
    Game() { tv.f.value = tv.f.target = 1; }
    void output_mode(int mode, uint32_t frames) {
        float t = mode == 1 ? 0.f : 1.f, d = mode == 0 ? 0.f : 1.f;
        tv.set(frames, t);
        drc.set(frames, d);
    }
    void frame() {
        tv.update();
        drc.update();
        tv_gain = tv.f.value * tv.f.value;
        drc_gain = drc.f.value * drc.f.value;
    }
};

struct Levels { double lo = 1e9, hi = 0; bool drc_end = false; };
static Levels run(Game& g, OutputSelect& o, int ms) {
    Levels L;
    double next_game = 0;
    for (int t = 0; t < ms; t += 3) {
        while (next_game <= t) { g.frame(); next_game += 1000.0 / 60; }
        o.update(true, g.tv.f, g.drc.f);
        double level = (o.play_tv ? g.tv_gain : 0) + (o.play_drc ? g.drc_gain : 0);

        double carried = g.tv_gain + g.drc_gain;
        bool tv_full = g.tv_gain >= 1;
        assert(level >= (tv_full ? 1.0 : carried) - 1e-6);
        if (level < L.lo) L.lo = level;
        if (level > L.hi) L.hi = level;
        L.drc_end = o.play_drc;
    }
    return L;
}

static void check_odin_parity() {
    (void)OutputSelect::parse(nullptr);
    (void)OutputSelect::parse("tv");
    (void)OutputSelect::parse("gamepad");
    (void)OutputSelect::parse("nope");

    Fader tv_full;
    tv_full.value = 1;
    Fader drc_silent;
    drc_silent.value = 0;
    CHECK(!audio::gamepad_audible(tv_full, drc_silent));

    Fader tv_low;
    tv_low.value = 0.5f;
    Fader drc_on;
    drc_on.value = 1;
    CHECK(audio::gamepad_audible(tv_low, drc_on));

    Fader tv_on;
    tv_on.value = 1;
    Fader drc_active;
    drc_active.value = 1;

    OutputSelect auto_sel;
    auto_sel.source = OutputSelect::kAuto;
    auto_sel.update(true, tv_low, drc_active);
    CHECK(auto_sel.play_tv && auto_sel.play_drc);

    OutputSelect tv_sel;
    tv_sel.source = OutputSelect::kTv;
    tv_sel.update(true, tv_on, drc_active);
    CHECK(tv_sel.play_tv && !tv_sel.play_drc);

    OutputSelect pad_sel;
    pad_sel.source = OutputSelect::kGamePad;
    pad_sel.update(false, Fader{}, Fader{});
    CHECK(!pad_sel.play_tv && pad_sel.play_drc);
}

int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());
    {

        OutputSelect o;
        Game g;
        o.update(true, g.tv.f, g.drc.f);
        assert(o.play_tv && !o.play_drc);
        int32_t tl[144], tr[144], dl[144], dr[144], ol[144], orr[144];
        srand(5);
        for (int i = 0; i < 144; i++) {
            tl[i] = rand() % 80000 - 40000; tr[i] = rand() % 80000 - 40000;
            dl[i] = rand() % 80000 - 40000; dr[i] = rand() % 80000 - 40000;
        }
        o.mix(tl, tr, dl, dr, 144, ol, orr);
        for (int i = 0; i < 144; i++) assert(ol[i] == tl[i] && orr[i] == tr[i]);

        o.update(false, Fader{}, Fader{});
        assert(o.play_tv && !o.play_drc);
        printf("TV play: TV mix bit-exact\n");
    }
    {

        OutputSelect o;
        Game g;
        run(g, o, 200);
        g.output_mode(1, 5);
        o.update(true, g.tv.f, g.drc.f);
        assert(o.play_drc);
        Levels L = run(g, o, 300);
        printf("into Off-TV Play: host level %.3f .. %.3f (the game's crossfade t^2 + d^2)\n", L.lo, L.hi);
        assert(L.lo > 0.5 && L.hi <= 1.0 + 1e-6 && L.drc_end);
        assert(g.tv_gain == 0 && g.drc_gain == 1);
        int32_t tl[4] = {0, 0, 0, 0}, dl[4] = {100, -200, 300, -400}, ol[4], orr[4];
        o.mix(tl, tl, dl, dl, 4, ol, orr);
        for (int i = 0; i < 4; i++) assert(ol[i] == dl[i] && orr[i] == dl[i]);
        printf("Off-TV Play: host = TV + GamePad (= the GamePad mix)\n");

        OutputSelect fresh;
        fresh.update(true, g.tv.f, g.drc.f);
        assert(fresh.play_drc);
        printf("save state in Off-TV Play: loads as Off-TV Play\n");

        g.output_mode(0, 5);
        Levels B = run(g, o, 60);
        printf("back to TV play: host level %.3f .. %.3f\n", B.lo, B.hi);
        assert(B.lo > 0.5 && B.hi <= 1.0 + 1e-6);
        Levels C = run(g, o, 200);
        assert(!C.drc_end && C.lo == 1 && C.hi == 1);
        assert(g.drc.f.value == 0 && g.tv.f.value == 1);
        printf("TV play again: TV only\n");
    }
    {

        OutputSelect o;
        Game g;
        g.output_mode(1, 0);
        Levels L = run(g, o, 100);
        assert(L.lo >= 1 - 1e-6 && L.hi <= 1 + 1e-6 && L.drc_end);
        g.output_mode(0, 0);
        L = run(g, o, 100);
        assert(L.lo >= 1 - 1e-6 && L.hi <= 1 + 1e-6 && !L.drc_end);
        printf("instant switches: level 1 throughout\n");
    }
    {

        OutputSelect o;
        Game g;
        g.output_mode(2, 5);
        Levels L = run(g, o, 200);
        assert(!L.drc_end && L.hi <= 1 + 1e-6);
        printf("both mode: TV only, level %.3f\n", L.hi);
    }
    {

        GameFader f;
        f.f.value = 1;
        f.set(5, 0);
        f.update();
        f.update();
        f.set(5, f.f.value);
        assert(f.f.frames == 0 && f.f.goal() == f.f.value);
        Fader tv;
        tv.value = 1;
        assert(!audio::gamepad_audible(tv, Fader{}));
        printf("stale fader target: handled\n");
    }
    {

        OutputSelect o;
        assert(OutputSelect::parse(nullptr) == OutputSelect::kAuto && OutputSelect::parse("auto") == OutputSelect::kAuto);
        o.source = OutputSelect::parse("tv");
        Game g;
        g.output_mode(1, 0);
        g.frame();
        o.update(true, g.tv.f, g.drc.f);
        assert(o.play_tv && !o.play_drc);
        o.source = OutputSelect::parse("gamepad");
        o.update(false, Fader{}, Fader{});
        assert(!o.play_tv && o.play_drc);
        printf("overrides: tv / gamepad\n");
    }

    CHECK(g_logs.empty());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    check_odin_parity();
    CHECK(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    check_odin_parity();
#if NSMBU_HAS_ODIN
    CHECK(!g_logs.empty());
    for (const std::string& line : g_logs)
        CHECK(line.compare(0, 12, "[odin] ONLY ") == 0);
    CHECK(env::odin_only_fallback_count() == 0);
#else
    CHECK(g_logs.empty());
#endif

    if (g_failed) {
        std::fprintf(stderr, "audio_output_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    printf("audio output: all passed\n");
    return 0;
}
