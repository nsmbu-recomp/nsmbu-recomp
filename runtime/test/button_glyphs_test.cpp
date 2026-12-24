#include "gx2/button_glyphs.h"

#include "input/input_map.h"
#include "platform/keycodes.h"

#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

static int g_fail = 0, g_pass = 0;
#define CHECK(x)                                                                 \
    do {                                                                         \
        if (x) g_pass++;                                                         \
        else {                                                                   \
            g_fail++;                                                            \
            std::fprintf(stderr, "%s:%d: FAILED: %s\n", __FILE__, __LINE__, #x); \
        }                                                                        \
    } while (0)

int main() {
    CHECK(button_glyphs::action_for_icon("DRCAbtnIcon_00^q.bflim") == input_map::kA);
    CHECK(button_glyphs::action_for_icon("lyt_root/timg/DRCBbtnIcon_01^q.bflim") == input_map::kB);
    CHECK(button_glyphs::action_for_icon("DRCXbtnIcon_00^q.bflim") == input_map::kX);
    CHECK(button_glyphs::action_for_icon("DRCYbtnIcon_00^q.bflim") == input_map::kY);
    CHECK(button_glyphs::action_for_icon("1btnIcon_00^q.bflim") == input_map::kX);
    CHECK(button_glyphs::action_for_icon("2btnIcon_00^q.bflim") == input_map::kA);
    CHECK(button_glyphs::action_for_icon("ZRbtnIcon_00^q.bflim") == input_map::kZR);
    CHECK(button_glyphs::action_for_icon("ZLProconbtnIcon_00^q.bflim") == input_map::kZL);
    CHECK(button_glyphs::action_for_icon("RProconbtnIcon_00^q.bflim") == input_map::kR);
    CHECK(button_glyphs::action_for_icon("JujiIcon_00^q.bflim") == input_map::kDUp);
    CHECK(button_glyphs::action_for_icon("MarioIcon_48x48^q.bflim") < 0);
    CHECK(button_glyphs::action_for_font_glyph(134) == input_map::kA);
    CHECK(button_glyphs::action_for_font_glyph(133) == input_map::kX);
    CHECK(button_glyphs::action_for_font_glyph(0) < 0);

    input_map::set_current(input_map::Mapping::defaults(), false);
    input_map::set_pad_prompt(input_map::PadPrompt::kXbox);
    const input_map::Mapping defaults = input_map::Mapping::defaults();
    CHECK(button_glyphs::prompt_text(input_map::kA) == input_map::pad_short_label(defaults.pad[input_map::kA]));
    CHECK(button_glyphs::prompt_text(input_map::kB) == input_map::pad_short_label(defaults.pad[input_map::kB]));
    CHECK(button_glyphs::prompt_text(input_map::kX) == input_map::pad_short_label(defaults.pad[input_map::kX]));

    input_map::Mapping rebound = input_map::Mapping::defaults();
    rebound.pad[input_map::kA] = input_map::kPadB;
    input_map::set_current(rebound, false);
    CHECK(button_glyphs::prompt_text(input_map::kA) == "B");

    input_map::set_pad_prompt(input_map::PadPrompt::kPlayStation);
    CHECK(button_glyphs::prompt_text(input_map::kA) == "Circle");
    input_map::set_current(input_map::Mapping::defaults(), false);
    CHECK(button_glyphs::prompt_text(input_map::kA) == "Cross");
    CHECK(button_glyphs::prompt_text(input_map::kX) == input_map::pad_short_label(defaults.pad[input_map::kX]));

    input_map::set_pad_prompt(input_map::PadPrompt::kKeyboard);
    CHECK(button_glyphs::prompt_text(input_map::kA) == "K");
    CHECK(button_glyphs::prompt_text(input_map::kB) == "J");
    CHECK(button_glyphs::prompt_text(input_map::kX) == "Sh");

    std::vector<uint8_t> art;
    button_glyphs::paint_prompt(input_map::kA, button_glyphs::kGlyphSize, art);
    CHECK(art.size() == (size_t)button_glyphs::kGlyphSize * button_glyphs::kGlyphSize * 4);
    int opaque = 0;
    for (size_t i = 3; i < art.size(); i += 4)
        if (art[i] > 200) opaque++;
    CHECK(opaque > 200);

    const std::filesystem::path candidates[] = {
        std::filesystem::path("game") / "usa-1.3.0",
        std::filesystem::path("..") / ".." / "game" / "usa-1.3.0",
        std::filesystem::path("/home/econn/git/nsmbu-recomp/game/usa-1.3.0"),
    };
    bool catalog = false;
    for (const auto& game : candidates) {
        if (!std::filesystem::is_directory(game / "content" / "Common" / "layout")) continue;
        CHECK(button_glyphs::load_catalog(game.string()));
        CHECK(button_glyphs::catalog_icon_count() >= 10);
        catalog = true;
        break;
    }
    if (!catalog) std::fprintf(stderr, "button_glyphs_test: USA 1.3.0 layout folder missing, catalog skipped\n");

    input_map::set_pad_prompt(input_map::PadPrompt::kXbox);
    input_map::set_current(input_map::Mapping::defaults(), false);

    if (g_fail) {
        std::fprintf(stderr, "button_glyphs_test: %d failed, %d passed\n", g_fail, g_pass);
        return 1;
    }
    std::printf("button_glyphs_test: %d passed\n", g_pass);
    return 0;
}
