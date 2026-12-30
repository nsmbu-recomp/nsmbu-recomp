#include "gx2/button_glyphs.h"

#include "input/input_map.h"
#include "platform/keycodes.h"

#include <algorithm>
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
    CHECK(button_glyphs::action_for_font_glyph(117) == input_map::kL);
    CHECK(button_glyphs::action_for_font_glyph(118) == input_map::kR);
    CHECK(button_glyphs::action_for_font_glyph(126) < 0);
    CHECK(button_glyphs::action_for_font_glyph(128) < 0);
    CHECK(button_glyphs::action_for_font_glyph(129) == input_map::kA);
    CHECK(button_glyphs::action_for_font_glyph(130) == input_map::kB);
    CHECK(button_glyphs::action_for_font_glyph(131) == input_map::kX);
    CHECK(button_glyphs::action_for_font_glyph(132) == input_map::kY);
    CHECK(button_glyphs::action_for_font_glyph(133) == input_map::kZL);
    CHECK(button_glyphs::action_for_font_glyph(134) == input_map::kZR);
    CHECK(button_glyphs::action_for_font_glyph(135) < 0);
    CHECK(button_glyphs::action_for_font_glyph(136) == input_map::kDUp);
    CHECK(button_glyphs::action_for_font_glyph(137) == input_map::kA);
    CHECK(button_glyphs::action_for_font_glyph(138) == input_map::kB);
    CHECK(button_glyphs::action_for_font_glyph(139) == input_map::kHome);
    CHECK(button_glyphs::action_for_font_glyph(140) == input_map::kPlus);
    CHECK(button_glyphs::action_for_font_glyph(141) == input_map::kMinus);
    CHECK(button_glyphs::action_for_font_glyph(142) == input_map::kX);
    CHECK(button_glyphs::action_for_font_glyph(143) == input_map::kA);
    CHECK(button_glyphs::action_for_font_glyph(0) < 0);

    input_map::set_current(input_map::Mapping::defaults(), false);
    CHECK(input_map::pad_glyph_choice() == input_map::PadPrompt::kNintendo);
    CHECK(button_glyphs::prompt_text(input_map::kA) == "B");
    input_map::set_pad_prompt(input_map::PadPrompt::kXbox);
    CHECK(button_glyphs::prompt_text(input_map::kA) == "B");
    input_map::set_pad_glyph(input_map::PadPrompt::kXbox);
    const input_map::Mapping defaults = input_map::Mapping::defaults();
    CHECK(button_glyphs::prompt_text(input_map::kA) == input_map::pad_glyph_short_label(defaults.pad[input_map::kA]));
    CHECK(button_glyphs::prompt_text(input_map::kB) == input_map::pad_glyph_short_label(defaults.pad[input_map::kB]));
    CHECK(button_glyphs::prompt_text(input_map::kX) == input_map::pad_glyph_short_label(defaults.pad[input_map::kX]));

    input_map::Mapping rebound = input_map::Mapping::defaults();
    rebound.pad[input_map::kA] = input_map::kPadB;
    input_map::set_current(rebound, false);
    CHECK(button_glyphs::prompt_text(input_map::kA) == "B");

    input_map::set_pad_glyph(input_map::PadPrompt::kPlayStation);
    CHECK(button_glyphs::prompt_text(input_map::kA) == "Circle");
    input_map::set_current(input_map::Mapping::defaults(), false);
    CHECK(button_glyphs::prompt_text(input_map::kA) == "Cross");
    CHECK(button_glyphs::prompt_text(input_map::kX) == input_map::pad_glyph_short_label(defaults.pad[input_map::kX]));

    input_map::set_pad_glyph(input_map::PadPrompt::kKeyboard);
    CHECK(button_glyphs::prompt_text(input_map::kA) == "Space");
    CHECK(button_glyphs::prompt_text(button_glyphs::action_for_font_glyph(143)) == "Space");
    CHECK(button_glyphs::prompt_text(input_map::kB) == "J");
    CHECK(button_glyphs::prompt_text(input_map::kX) == "Shift");
    CHECK(button_glyphs::prompt_text(input_map::kPlus) == "Enter");
    CHECK(button_glyphs::prompt_text(input_map::kMinus) == "Tab");
    CHECK(button_glyphs::prompt_text(input_map::kRLeft) == "Left");
    CHECK(button_glyphs::prompt_text(input_map::kRRight) == "Right");
    CHECK(button_glyphs::prompt_text(input_map::kStickRClick) == "V");
    input_map::Mapping keys = input_map::Mapping::defaults();
    keys.keys[input_map::kA][0] = kVK_ANSI_Slash;
    keys.keys[input_map::kA][1] = input_map::kNoKey;
    input_map::set_current(keys, false);
    CHECK(button_glyphs::prompt_text(input_map::kA) == "Slash");
    keys.keys[input_map::kA][0] = kVK_Space;
    keys.keys[input_map::kA][1] = input_map::kNoKey;
    input_map::set_current(keys, false);
    CHECK(button_glyphs::prompt_text(input_map::kA) == "Space");
    CHECK(button_glyphs::action_for_font_glyph(143) == input_map::kA);
    CHECK(button_glyphs::prompt_text(button_glyphs::action_for_font_glyph(143)) == "Space");
    CHECK(button_glyphs::prompt_text(input_map::kY).empty());
    const char* key_ids[] = {
        "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M",
        "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z",
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
        "Minus", "Equal", "LeftBracket", "RightBracket", "Backslash",
        "Semicolon", "Quote", "Comma", "Period", "Slash", "Grave", "Section",
        "Space", "Return", "Tab", "Backspace", "ForwardDelete", "Escape",
        "LeftShift", "RightShift", "LeftControl", "RightControl", "LeftOption", "RightOption",
        "CapsLock", "Up", "Down", "Left", "Right", "HomeKey", "End", "PageUp", "PageDown",
        "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12",
        "F13", "F14", "F15", "F16",
        "Keypad0", "Keypad1", "Keypad2", "Keypad3", "Keypad4",
        "Keypad5", "Keypad6", "Keypad7", "Keypad8", "Keypad9",
        "KeypadDecimal", "KeypadMultiply", "KeypadPlus", "KeypadMinus",
        "KeypadDivide", "KeypadEnter", "KeypadEquals", "KeypadClear",
    };
    const char* key_glyphs[] = {
        "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M",
        "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z",
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
        "Minus", "Equal", "LBrack", "RBrack", "Bslash",
        "Semi", "Quote", "Comma", "Period", "Slash", "Grave", "Section",
        "Space", "Enter", "Tab", "Back", "Dele", "Esc",
        "Shift", "Shift", "Ctrl", "Ctrl", "Alt", "Alt",
        "Caps", "Up", "Down", "Left", "Right", "Home", "End", "PgUp", "PgDn",
        "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12",
        "F13", "F14", "F15", "F16",
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
        "Period", "Star", "Plus", "Minus", "Slash", "Enter", "Equal", "Clear",
    };
    CHECK(sizeof(key_ids) / sizeof(key_ids[0]) == sizeof(key_glyphs) / sizeof(key_glyphs[0]));
    for (size_t i = 0; i < sizeof(key_ids) / sizeof(key_ids[0]); i++) {
        const int code = input_map::key_from_id(key_ids[i]);
        CHECK(code >= 0);
        keys.keys[input_map::kA][0] = code;
        keys.keys[input_map::kA][1] = input_map::kNoKey;
        input_map::set_current(keys, false);
        CHECK(button_glyphs::prompt_text(input_map::kA) == key_glyphs[i]);
        std::vector<uint8_t> painted;
        button_glyphs::paint_prompt(input_map::kA, button_glyphs::kGlyphSize, painted);
        CHECK(painted.size() == (size_t)button_glyphs::kGlyphSize * button_glyphs::kGlyphSize * 4);
        int painted_ink = 0;
        for (size_t p = 0; p < painted.size(); p += 4)
            if (painted[p + 3] > 200 && painted[p] < 40 && painted[p + 1] < 40 && painted[p + 2] < 40) painted_ink++;
        CHECK(painted_ink > 8);
    }
    input_map::set_current(input_map::Mapping::defaults(), false);

    input_map::set_pad_glyph(input_map::PadPrompt::kNintendo);
    CHECK(button_glyphs::prompt_text(input_map::kA) == "B");
    CHECK(button_glyphs::prompt_text(input_map::kB) == "A");
    CHECK(button_glyphs::prompt_text(input_map::kL) == "L");
    CHECK(button_glyphs::prompt_text(input_map::kPlus) == "+");
    input_map::set_pad_glyph(input_map::PadPrompt::kAuto);
    input_map::note_prompt_source(input_map::PadPrompt::kPlayStation);
    CHECK(button_glyphs::prompt_text(input_map::kA) == "Cross");
    input_map::set_pad_glyph(input_map::PadPrompt::kXbox);
    input_map::note_prompt_source(input_map::PadPrompt::kKeyboard);
    CHECK(button_glyphs::prompt_text(input_map::kA) == "A");

    input_map::set_pad_glyph(input_map::PadPrompt::kXbox);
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
    input_map::set_pad_glyph(input_map::PadPrompt::kPlayStation);
    std::vector<uint8_t> play_a;
    button_glyphs::paint_prompt(input_map::kA, button_glyphs::kGlyphSize, play_a);
    CHECK(play_a.size() == xbox_a.size());
    CHECK(play_a != xbox_a);
    input_map::set_pad_glyph(input_map::PadPrompt::kKeyboard);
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
    input_map::set_pad_glyph(input_map::PadPrompt::kXbox);
    button_glyphs::overlay_prompt(input_map::kA, size, size, kept);
    CHECK(kept == badge);
    input_map::set_pad_glyph(input_map::PadPrompt::kNintendo);
    std::vector<uint8_t> nintendo_jump = badge;
    button_glyphs::overlay_prompt(input_map::kA, size, size, nintendo_jump);
    CHECK(nintendo_jump == badge);
    input_map::set_pad_glyph(input_map::PadPrompt::kAuto);
    input_map::note_prompt_source(input_map::PadPrompt::kNintendo);
    std::vector<uint8_t> auto_nintendo = badge;
    button_glyphs::overlay_prompt(input_map::kA, size, size, auto_nintendo);
    CHECK(auto_nintendo == badge);
    input_map::set_pad_glyph(input_map::PadPrompt::kXbox);
    input_map::set_pad_glyph(input_map::PadPrompt::kKeyboard);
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

    const int ow = 46, oh = 32;
    std::vector<uint8_t> oval((size_t)ow * oh * 4, 0);
    const int ocx = ow / 2, ocy = oh / 2;
    for (int y = 0; y < oh; y++) {
        for (int x = 0; x < ow; x++) {
            const float nx = (float)(x - ocx) / 20.f;
            const float ny = (float)(y - ocy) / 13.f;
            const float d = nx * nx + ny * ny;
            uint8_t* p = oval.data() + ((size_t)y * ow + x) * 4;
            if (d > 1.15f) continue;
            if (d > 0.92f) {
                p[0] = p[1] = p[2] = 40;
                p[3] = 90;
                continue;
            }
            if (d > 0.72f) {
                p[0] = p[1] = p[2] = 0;
                p[3] = 255;
                continue;
            }
            p[0] = p[1] = p[2] = 240;
            p[3] = 255;
        }
    }
    int letter_y0 = oh, letter_y1 = -1;
    for (int y = ocy - 7; y <= ocy + 7; y++) {
        uint8_t* p = oval.data() + ((size_t)y * ow + ocx) * 4;
        p[0] = p[1] = p[2] = 0;
        letter_y0 = std::min(letter_y0, y);
        letter_y1 = std::max(letter_y1, y);
    }
    const int stock_h = letter_y1 - letter_y0 + 1;
    input_map::set_pad_glyph(input_map::PadPrompt::kXbox);
    std::vector<uint8_t> lb = oval;
    button_glyphs::overlay_prompt(input_map::kL, ow, oh, lb);
    CHECK(lb != oval);
    int lb_y0 = oh, lb_y1 = -1, lb_ink = 0;
    for (int y = 0; y < oh; y++) {
        for (int x = 0; x < ow; x++) {
            const uint8_t* p = lb.data() + ((size_t)y * ow + x) * 4;
            if (p[3] > 200 && p[0] < 40 && p[1] < 40 && p[2] < 40 && x > 6 && x < ow - 7 && y > 4 && y < oh - 5) {
                lb_ink++;
                lb_y0 = std::min(lb_y0, y);
                lb_y1 = std::max(lb_y1, y);
            }
        }
    }
    CHECK(lb_ink > 20);
    CHECK(lb_y1 >= lb_y0);
    CHECK(lb_y1 - lb_y0 + 1 >= stock_h - 2);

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

    auto ink_span = [](const std::vector<uint8_t>& rgba, int w, int h, int& iw, int& ih) {
        int x0 = w, y0 = h, x1 = -1, y1 = -1;
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                const uint8_t* p = rgba.data() + ((size_t)y * w + x) * 4;
                if (p[3] < 200 || p[0] >= 40 || p[1] >= 40 || p[2] >= 40) continue;
                x0 = std::min(x0, x);
                y0 = std::min(y0, y);
                x1 = std::max(x1, x);
                y1 = std::max(y1, y);
            }
        }
        iw = x1 >= x0 ? x1 - x0 + 1 : 0;
        ih = y1 >= y0 ? y1 - y0 + 1 : 0;
    };

    input_map::set_pad_glyph(input_map::PadPrompt::kXbox);
    input_map::set_current(input_map::Mapping::defaults(), false);
    CHECK(button_glyphs::prompt_text(input_map::kMinus) == "Back");
    std::vector<uint8_t> xbox_select, xbox_start;
    button_glyphs::paint_prompt(input_map::kMinus, button_glyphs::kGlyphSize, xbox_select);
    button_glyphs::paint_prompt(input_map::kPlus, button_glyphs::kGlyphSize, xbox_start);
    CHECK(xbox_select != xbox_start);
    int select_w = 0, select_h = 0;
    ink_span(xbox_select, button_glyphs::kGlyphSize, button_glyphs::kGlyphSize, select_w, select_h);
    CHECK(select_w >= 12);
    CHECK(select_h >= 12);
    CHECK(select_h * 5 >= select_w * 3);

    input_map::set_pad_glyph(input_map::PadPrompt::kPlayStation);
    CHECK(button_glyphs::prompt_text(input_map::kMinus) == "Share");
    std::vector<uint8_t> play_select, play_start;
    button_glyphs::paint_prompt(input_map::kMinus, button_glyphs::kGlyphSize, play_select);
    button_glyphs::paint_prompt(input_map::kPlus, button_glyphs::kGlyphSize, play_start);
    CHECK(play_select != play_start);
    CHECK(play_select != xbox_select);

    input_map::set_pad_glyph(input_map::PadPrompt::kXbox);
    input_map::set_current(input_map::Mapping::defaults(), false);

    if (g_fail) {
        std::fprintf(stderr, "button_glyphs_test: %d failed, %d passed\n", g_fail, g_pass);
        return 1;
    }
    std::printf("button_glyphs_test: %d passed\n", g_pass);
    return 0;
}
