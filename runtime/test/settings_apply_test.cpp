#include "overlay/settings.h"

#include "gfx/hdr.h"
#include "gfx/renderer.h"
#include "hooks/cheats.h"
#include "overlay/hostui.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <string>

namespace {

int g_failed = 0;

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            g_failed++;                                                                  \
        }                                                                                \
    } while (0)

std::map<std::string, std::string> g_saved;
float g_scale = 1.f;
bool g_aniso = false;
bool g_fxaa = false;
float g_sharpen = 0.f;
float g_vibrance = 1.f;
bool g_cheats = false;
bool g_lives = false;
bool g_time = false;
bool g_rapid = false;
bool g_star = false;
bool g_invincible = false;
bool g_noclip = false;

}

namespace hostui {

bool get(const char* key, std::string& value) {
    auto it = g_saved.find(key);
    if (it == g_saved.end()) return false;
    value = it->second;
    return true;
}

void set(const char* key, const std::string& value) { g_saved[key] = value; }

float res_scale() { return g_scale; }
void set_res_scale(float s) { g_scale = s; }

}

namespace cheats {

bool enabled() { return g_cheats; }
void set_enabled(bool on) { g_cheats = on; }
bool infinite_lives() { return g_lives; }
void set_infinite_lives(bool on) { g_lives = on; }
bool infinite_time() { return g_time; }
void set_infinite_time(bool on) { g_time = on; }
bool rapid_fire() { return g_rapid; }
void set_rapid_fire(bool on) { g_rapid = on; }
bool super_star() { return g_star; }
void set_super_star(bool on) { g_star = on; }
bool invincibility() { return g_invincible; }
void set_invincibility(bool on) { g_invincible = on; }
bool noclip() { return g_noclip; }
void set_noclip(bool on) { g_noclip = on; }

}

namespace render {

const Backend* g_backend = nullptr;

float sharpen() { return g_sharpen; }
void set_sharpen(float v) { g_sharpen = v; }
float vibrance() { return g_vibrance; }
void set_vibrance(float v) { g_vibrance = v; }

}

int main() {
    render::Backend fake{};
    fake.res_scale = [] { return g_scale; };
    fake.set_res_scale = [](float s) { g_scale = s; };
    fake.aniso = [] { return g_aniso; };
    fake.set_aniso = [](bool v) { g_aniso = v; };
    fake.fxaa = [] { return g_fxaa; };
    fake.set_fxaa = [](bool v) { g_fxaa = v; };
    render::g_backend = &fake;

    CHECK(settings::apply("resScale", "2"));
    CHECK(std::fabs(g_scale - 2.f) < 0.001f);
    CHECK(g_saved["resScale"] == "2");

    CHECK(settings::apply("fxaa", "1"));
    CHECK(g_fxaa);
    CHECK(g_saved["fxaa"] == "1");

    CHECK(settings::apply("aniso", "1"));
    CHECK(g_aniso);

    CHECK(settings::apply("sharpen", "0.4"));
    CHECK(std::fabs(g_sharpen - 0.4f) < 0.001f);

    CHECK(settings::apply("vibrance", "1.3"));
    CHECK(std::fabs(g_vibrance - 1.3f) < 0.001f);

    CHECK(settings::apply("cheatsEnabled", "1"));
    CHECK(g_cheats);
    CHECK(settings::apply("noclip", "1"));
    CHECK(g_noclip);
    CHECK(settings::apply("invincible", "1"));
    CHECK(g_star);
    CHECK(g_saved["superStar"] == "1");

    CHECK(settings::apply("audioMute", "1"));
    CHECK(g_saved["audioMute"] == "1");

#ifdef NSMBU_HDR_OUTPUT
    CHECK(settings::apply("hdrEnabled", "1"));
    CHECK(hdr::enabled.load());
    CHECK(settings::apply("hdrPaperWhite", "200"));
    CHECK(std::fabs(hdr::paperWhite.load() - 200.f) < 0.001f);
#endif

    g_scale = 1.f;
    g_saved["resScale"] = "3";
    CHECK(settings::apply_saved("resScale"));
    CHECK(std::fabs(g_scale - 3.f) < 0.001f);

    if (g_failed) {
        std::fprintf(stderr, "settings_apply_test: %d checks failed\n", g_failed);
        return 1;
    }
    std::printf("settings_apply_test: all checks passed\n");
    return 0;
}
