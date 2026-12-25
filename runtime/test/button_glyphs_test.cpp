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
    CHECK(button_glyphs::action_for_font_glyph(118) == input_map::kB);
    CHECK(button_glyphs::action_for_font_glyph(130) == input_map::kB);
    CHECK(button_glyphs::action_for_font_glyph(131) == input_map::kX);
    CHECK(button_glyphs::action_for_font_glyph(132) == input_map::kA);
    CHECK(button_glyphs::action_for_font_glyph(133) == input_map::kPlus);
    CHECK(button_glyphs::action_for_font_glyph(134) == input_map::kMinus);
    CHECK(button_glyphs::action_for_font_glyph(135) < 0);
    CHECK(button_glyphs::action_for_font_glyph(136) == input_map::kPlus);
    CHECK(button_glyphs::action_for_font_glyph(138) == input_map::kB);
    CHECK(button_glyphs::action_for_font_glyph(141) == input_map::kMinus);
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

    input_map::set_pad_prompt(input_map::PadPrompt::kXbox);
    std::vector<uint8_t> art;
    button_glyphs::paint_prompt(input_map::kA, button_glyphs::kGlyphSize, art);
    CHECK(art.size() == (size_t)button_glyphs::kGlyphSize * button_glyphs::kGlyphSize * 4);
    int opaque = 0;
    for (size_t i = 3; i < art.size(); i += 4)
        if (art[i] > 200) opaque++;
    CHECK(opaque > 200);
    const int mid = button_glyphs::kGlyphSize / 2;
    int white = 0, ink = 0, rim = 0;
    for (int y = 0; y < button_glyphs::kGlyphSize; y++) {
        for (int x = 0; x < button_glyphs::kGlyphSize; x++) {
            const uint8_t* p = art.data() + ((size_t)y * button_glyphs::kGlyphSize + x) * 4;
            if (p[3] < 200) continue;
            if (p[0] > 190 && p[1] > 190 && p[2] > 190) white++;
            if (p[0] < 40 && p[1] < 40 && p[2] < 40) ink++;
            if ((x < 8 || x >= button_glyphs::kGlyphSize - 8) && y >= mid - 2 && y <= mid + 2 && p[0] < 40)
                rim++;
        }
    }
    CHECK(white > 20);
    CHECK(ink > 8);
    CHECK(rim > 0);

    std::vector<uint8_t> xbox_a = art;
    input_map::set_pad_prompt(input_map::PadPrompt::kPlayStation);
    std::vector<uint8_t> play_a;
    button_glyphs::paint_prompt(input_map::kA, button_glyphs::kGlyphSize, play_a);
    CHECK(play_a.size() == xbox_a.size());
    CHECK(play_a != xbox_a);
    input_map::set_pad_prompt(input_map::PadPrompt::kKeyboard);
    std::vector<uint8_t> key_a;
    button_glyphs::paint_prompt(input_map::kA, button_glyphs::kGlyphSize, key_a);
    CHECK(key_a.size() == xbox_a.size());
    CHECK(key_a != xbox_a);
    int key_ink = 0;
    for (size_t i = 0; i < key_a.size(); i += 4)
        if (key_a[i + 3] > 200 && key_a[i] < 40 && key_a[i + 1] < 40 && key_a[i + 2] < 40) key_ink++;
    CHECK(key_ink > 20);

    const int size = button_glyphs::kGlyphSize;
    std::vector<uint8_t> badge((size_t)size * size * 4, 0);
    const int cx = size / 2, cy = size / 2;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            const int dx = x - cx, dy = y - cy;
            const int d2 = dx * dx + dy * dy;
            uint8_t* p = badge.data() + ((size_t)y * size + x) * 4;
            if (d2 > 22 * 22) continue;
            if (d2 > 18 * 18) {
                p[0] = p[1] = p[2] = 40;
                p[3] = 90;
                continue;
            }
            if (d2 > 15 * 15) {
                p[0] = p[1] = p[2] = 0;
                p[3] = 255;
                continue;
            }
            p[0] = p[1] = p[2] = 240;
            p[3] = 255;
        }
    }
    for (int y = cy - 6; y <= cy + 6; y++) {
        uint8_t* p = badge.data() + ((size_t)y * size + cx) * 4;
        p[0] = p[1] = p[2] = 0;
    }
    std::vector<uint8_t> kept = badge;
    input_map::set_pad_prompt(input_map::PadPrompt::kXbox);
    button_glyphs::overlay_prompt(input_map::kA, size, size, kept);
    CHECK(kept == badge);
    input_map::set_pad_prompt(input_map::PadPrompt::kKeyboard);
    std::vector<uint8_t> over = badge;
    button_glyphs::overlay_prompt(input_map::kA, size, size, over);
    CHECK(over != badge);
    int same_rim = 0, rim_n = 0;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            const uint8_t* a = badge.data() + ((size_t)y * size + x) * 4;
            const uint8_t* b = over.data() + ((size_t)y * size + x) * 4;
            const int dx = x - cx, dy = y - cy;
            const int d2 = dx * dx + dy * dy;
            if (d2 > 15 * 15) {
                rim_n++;
                if (a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3]) same_rim++;
            }
        }
    }
    CHECK(rim_n > 20);
    CHECK(same_rim == rim_n);
    int over_ink = 0;
    for (size_t i = 0; i < over.size(); i += 4)
        if (over[i + 3] > 200 && over[i] < 40 && over[i + 1] < 40 && over[i + 2] < 40) over_ink++;
    CHECK(over_ink > 8);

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
