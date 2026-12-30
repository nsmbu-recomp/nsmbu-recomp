#include "button_glyphs.h"

#include "Cafe/HW/Latte/LatteAddrLib/LatteAddrLib.h"
#include "gx2_surface_calc.h"
#include "gx2_texture_regs.h"
#include "core/env.h"
#include "input/input_map.h"
#include "mods/hot_reloading/pack.h"
#include "platform/keycodes.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "imstb_truetype.h"
#include "button_glyph_font.inc"
#include "button_glyph_art.inc"

#ifndef NSMBU_BUTTON_GLYPH_HOST
#include "core/runtime.h"
#include "core/write_watch.h"
#include "gfx/renderer.h"
#include "gx2_cmd.h"
#endif

namespace button_glyphs {
namespace {

constexpr uint32_t kBc3 = 0x33;
constexpr uint32_t kRgba8 = 0x1A;
constexpr int kFontW = 512;
constexpr int kFontH = 1024;

struct IconName {
    const char* name;
    int action;
};

const IconName kIcons[] = {
    {"DRCAbtnIcon", input_map::kA},
    {"DRCBbtnIcon", input_map::kB},
    {"DRCXbtnIcon", input_map::kX},
    {"DRCYbtnIcon", input_map::kY},
    {"1btnIcon", input_map::kX},
    {"2btnIcon", input_map::kA},
    {"ZRbtnIcon", input_map::kZR},
    {"RProconbtnIcon", input_map::kR},
    {"ZLProconbtnIcon", input_map::kZL},
    {"ZRProconbtnIcon", input_map::kZR},
    {"JujiIcon", input_map::kDUp},
};

struct FontGlyph {
    int glyph;
    int action;
};

const FontGlyph kFontGlyphs[] = {
    {117, input_map::kL},
    {118, input_map::kR},
    {129, input_map::kA},
    {130, input_map::kB},
    {131, input_map::kX},
    {132, input_map::kY},
    {133, input_map::kZL},
    {134, input_map::kZR},
    {136, input_map::kDUp},
    {137, input_map::kA},
    {138, input_map::kB},
    {139, input_map::kHome},
    {140, input_map::kPlus},
    {141, input_map::kMinus},
    {142, input_map::kX},
    {143, input_map::kA},
};

struct CatalogIcon {
    uint64_t tiled = 0;
    uint64_t decoded = 0;
    int action = -1;
};

struct LiveTex {
    uint32_t tex_addr = 0;
    int action = -1;
    bool font = false;
    uint32_t gen = 0;
    int style = -1;
    uint64_t original_hash = 0;
    uint64_t rewritten_hash = 0;
    uint64_t stamp = 0;
    std::vector<uint8_t> original;
};

std::mutex g_mu;
std::vector<CatalogIcon> g_catalog;
std::unordered_map<uint64_t, int> g_tiled;
std::unordered_map<uint64_t, int> g_decoded;
std::string g_catalog_dir;
uint64_t g_picture_tiled = 0;
uint64_t g_picture_linear = 0;
uint64_t g_number_tiled = 0;
#ifndef NSMBU_BUTTON_GLYPH_HOST
std::unordered_map<uint32_t, LiveTex> g_live;
#endif

uint16_t be16(const uint8_t* p) { return (uint16_t)((p[0] << 8) | p[1]); }
uint32_t be32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

bool starts_with(const std::string& name, const char* prefix) {
    const size_t n = std::strlen(prefix);
    return name.size() >= n && name.compare(0, n, prefix) == 0;
}

std::string base_name(const std::string& path) {
    const size_t slash = path.find_last_of("/\\");
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

void put_px(std::vector<uint8_t>& rgba, int w, int h, int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (x < 0 || y < 0 || x >= w || y >= h) return;
    uint8_t* p = rgba.data() + ((size_t)y * w + x) * 4;
    if (a >= 255 || p[3] == 0) {
        p[0] = r;
        p[1] = g;
        p[2] = b;
        p[3] = a;
        return;
    }
    const int ia = 255 - a;
    p[0] = (uint8_t)((r * a + p[0] * ia) / 255);
    p[1] = (uint8_t)((g * a + p[1] * ia) / 255);
    p[2] = (uint8_t)((b * a + p[2] * ia) / 255);
    p[3] = (uint8_t)std::min(255, (int)p[3] + a);
}

void fill_badge(std::vector<uint8_t>& rgba, int w, int h) {
    const float cx = w * 0.5f;
    const float cy = h * 0.5f;
    const float rx = std::max(2.f, w * 0.5f - 0.55f);
    const float ry = std::max(2.f, h * 0.5f - 0.55f);
    const float outline = std::max(2.2f, std::min(rx, ry) * 0.18f);
    const float outer_aa = 0.85f / std::min(rx, ry);
    for (int y = 0; y < h; y++) {
        const float shade = h <= 1 ? 0.f : (float)y / (float)(h - 1);
        const float ny_badge = ((y + 0.5f) - cy) / ry;
        const float bottom = std::clamp(ny_badge, 0.f, 1.f);
        const float local_outline = outline + bottom * 1.15f;
        const float inner_rx = std::max(1.f, rx - local_outline);
        const float inner_ry = std::max(1.f, ry - local_outline);
        const float inner_aa = 0.85f / std::min(inner_rx, inner_ry);
        const uint8_t fill = (uint8_t)std::clamp(255.f - shade * 36.f, 210.f, 255.f);
        for (int x = 0; x < w; x++) {
            const float nx = ((x + 0.5f) - cx) / rx;
            const float ny = ((y + 0.5f) - cy) / ry;
            const float d = std::sqrt(nx * nx + ny * ny);
            if (d > 1.f + outer_aa) continue;
            const float outer_a = std::clamp((1.f + outer_aa - d) / (outer_aa * 2.f), 0.f, 1.f);
            const float ix = ((x + 0.5f) - cx) / inner_rx;
            const float iy = ((y + 0.5f) - cy) / inner_ry;
            const float id = std::sqrt(ix * ix + iy * iy);
            float fill_mix = 0.f;
            if (id <= 1.f - inner_aa) fill_mix = 1.f;
            else if (id < 1.f + inner_aa) fill_mix = std::clamp((1.f + inner_aa - id) / (inner_aa * 2.f), 0.f, 1.f);
            float tone = (float)fill;
            if (fill_mix > 0.f && id > 0.78f) tone = std::min(tone, 198.f + (1.f - id) * 80.f);
            if (fill_mix > 0.f && ny < -0.28f && id < 0.92f) tone = std::min(255.f, tone + 10.f);
            const uint8_t c = (uint8_t)(tone * fill_mix);
            put_px(rgba, w, h, x, y, c, c, c, (uint8_t)(outer_a * 255.f));
        }
    }
}

const uint8_t kFont5x7[][7] = {
    {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},  // A
    {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E},  // B
    {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E},  // C
    {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E},  // D
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F},  // E
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10},  // F
    {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0E},  // G
    {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},  // H
    {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E},  // I
    {0x01, 0x01, 0x01, 0x01, 0x11, 0x11, 0x0E},  // J
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11},  // K
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F},  // L
    {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11},  // M
    {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11},  // N
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E},  // O
    {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10},  // P
    {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D},  // Q
    {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11},  // R
    {0x0E, 0x11, 0x10, 0x0E, 0x01, 0x11, 0x0E},  // S
    {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04},  // T
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E},  // U
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04},  // V
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11},  // W
    {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11},  // X
    {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04},  // Y
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F},  // Z
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E},  // 0
    {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},  // 1
    {0x0E, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1F},  // 2
    {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E},  // 3
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02},  // 4
    {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},  // 5
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E},  // 6
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},  // 7
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E},  // 8
    {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},  // 9
};

const uint8_t* glyph_bits(char ch) {
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    if (ch >= 'A' && ch <= 'Z') return kFont5x7[ch - 'A'];
    if (ch >= '0' && ch <= '9') return kFont5x7[26 + (ch - '0')];
    return nullptr;
}

const stbtt_fontinfo* glyph_font() {
    static stbtt_fontinfo info{};
    static int ready = 0;
    if (ready == 0) {
        ready = stbtt_InitFont(&info, kGlyphFont, stbtt_GetFontOffsetForIndex(kGlyphFont, 0)) ? 1 : -1;
        (void)kGlyphFontSize;
    }
    return ready > 0 ? &info : nullptr;
}

void draw_char(std::vector<uint8_t>& rgba, int w, int h, int x, int y, char ch, int scale, uint8_t r, uint8_t g, uint8_t b) {
    const uint8_t* bits = glyph_bits(ch);
    if (!bits) return;
    for (int row = 0; row < 7; row++) {
        for (int col = 0; col < 5; col++) {
            if (!(bits[row] & (0x10 >> col))) continue;
            for (int sy = 0; sy < scale; sy++)
                for (int sx = 0; sx < scale; sx++)
                    put_px(rgba, w, h, x + col * scale + sx, y + row * scale + sy, r, g, b, 255);
        }
    }
}

void draw_bitmap_text(std::vector<uint8_t>& rgba, int w, int h, const std::string& text, uint8_t r, uint8_t g, uint8_t b) {
    if (text.empty()) return;
    const int pad = std::max(2, std::min(w, h) / 8);
    int scale = 1;
    while (scale < 4) {
        const int next = scale + 1;
        const int tw = (int)text.size() * 5 * next + ((int)text.size() - 1) * next;
        const int th = 7 * next;
        if (tw > w - pad * 2 || th > h - pad * 2) break;
        scale = next;
    }
    const int gw = 5 * scale;
    const int gap = std::max(1, scale);
    const int tw = (int)text.size() * gw + ((int)text.size() - 1) * gap;
    const int th = 7 * scale;
    int x = (w - tw) / 2;
    const int y = (h - th) / 2;
    for (char ch : text) {
        if (ch == ' ') {
            x += gw + gap;
            continue;
        }
        draw_char(rgba, w, h, x, y, ch, scale, r, g, b);
        x += gw + gap;
    }
}

float text_width(const stbtt_fontinfo* font, const std::string& text, float scale) {
    float width = 0.f;
    for (size_t i = 0; i < text.size(); i++) {
        int advance = 0, bearing = 0;
        stbtt_GetCodepointHMetrics(font, (unsigned char)text[i], &advance, &bearing);
        width += advance * scale;
        if (i + 1 < text.size())
            width += stbtt_GetCodepointKernAdvance(font, (unsigned char)text[i], (unsigned char)text[i + 1]) * scale;
    }
    return width;
}

bool draw_ttf_text(std::vector<uint8_t>& rgba, int w, int h, const std::string& text, uint8_t r, uint8_t g, uint8_t b) {
    const stbtt_fontinfo* font = glyph_font();
    if (!font || text.empty()) return false;
    const int pad = std::max(text.size() > 1 ? 4 : 3, std::min(w, h) / 8);
    const int max_w = std::max(1, w - pad * 2);
    const int max_h = std::max(1, h - pad * 2);
    float size = (float)std::min(max_h, w);
    float scale = 0.f;
    for (; size >= 8.f; size -= 0.5f) {
        scale = stbtt_ScaleForPixelHeight(font, size);
        if (text_width(font, text, scale) + 2.f <= (float)max_w) break;
    }
    if (size < 8.f) return false;
    int ascent = 0, descent = 0, line_gap = 0;
    stbtt_GetFontVMetrics(font, &ascent, &descent, &line_gap);
    const float tw = text_width(font, text, scale);
    float x = ((float)w - tw) * 0.5f;
    const float baseline = ((float)h + (ascent + descent) * scale) * 0.5f;
    for (size_t i = 0; i < text.size(); i++) {
        int advance = 0, bearing = 0;
        stbtt_GetCodepointHMetrics(font, (unsigned char)text[i], &advance, &bearing);
        int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        stbtt_GetCodepointBitmapBox(font, (unsigned char)text[i], scale, scale, &x0, &y0, &x1, &y1);
        const int gw = x1 - x0, gh = y1 - y0;
        if (gw > 0 && gh > 0) {
            std::vector<uint8_t> bits((size_t)gw * gh);
            stbtt_MakeCodepointBitmap(font, bits.data(), gw, gh, gw, scale, scale, (unsigned char)text[i]);
            std::vector<uint8_t> thick = bits;
            for (int py = 0; py < gh; py++) {
                for (int px = 0; px < gw; px++) {
                    uint8_t cover = bits[(size_t)py * gw + px];
                    if (px + 1 < gw) cover = std::max(cover, bits[(size_t)py * gw + px + 1]);
                    if (py + 1 < gh) cover = std::max(cover, bits[(size_t)(py + 1) * gw + px]);
                    thick[(size_t)py * gw + px] = cover;
                }
            }
            const int dx = (int)std::floor(x + 0.5f) + x0;
            const int dy = (int)std::floor(baseline + 0.5f) + y0;
            for (int py = 0; py < gh; py++) {
                for (int px = 0; px < gw; px++) {
                    const int dest_y = dy + py;
                    const int dest_x = dx + px;
                    put_px(rgba, w, h, dest_x, dest_y, r, g, b, thick[(size_t)py * gw + px]);
                }
            }
        }
        x += advance * scale;
        if (i + 1 < text.size())
            x += stbtt_GetCodepointKernAdvance(font, (unsigned char)text[i], (unsigned char)text[i + 1]) * scale;
    }
    return true;
}

void draw_text(std::vector<uint8_t>& rgba, int w, int h, const std::string& text, uint8_t r, uint8_t g, uint8_t b) {
    if (draw_ttf_text(rgba, w, h, text, r, g, b)) return;
    draw_bitmap_text(rgba, w, h, text, r, g, b);
}

void draw_cross(std::vector<uint8_t>& rgba, int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    const float cx = w / 2.f, cy = h / 2.f;
    const float arm = std::min(w, h) * 0.22f;
    const float thick = std::max(1.4f, std::min(w, h) * 0.07f);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const float dx = (x + 0.5f) - cx;
            const float dy = (y + 0.5f) - cy;
            const float d1 = std::fabs(dx - dy) / 1.4142f;
            const float d2 = std::fabs(dx + dy) / 1.4142f;
            const float along1 = std::fabs(dx + dy) / 1.4142f;
            const float along2 = std::fabs(dx - dy) / 1.4142f;
            float a = 0.f;
            if (along1 <= arm) a = std::max(a, std::clamp(thick + 0.6f - d1, 0.f, 1.f));
            if (along2 <= arm) a = std::max(a, std::clamp(thick + 0.6f - d2, 0.f, 1.f));
            if (a > 0.f) put_px(rgba, w, h, x, y, r, g, b, (uint8_t)(a * 255));
        }
    }
}

void draw_square(std::vector<uint8_t>& rgba, int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    const int side = std::max(6, (int)(std::min(w, h) * 0.42f));
    const int x0 = (w - side) / 2, y0 = (h - side) / 2;
    const int x1 = x0 + side - 1, y1 = y0 + side - 1;
    const int t = std::max(1, side / 7);
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            if (x < x0 + t || x > x1 - t || y < y0 + t || y > y1 - t) put_px(rgba, w, h, x, y, r, g, b, 255);
        }
    }
}

void draw_triangle(std::vector<uint8_t>& rgba, int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    const float cx = w / 2.f;
    const float top = h * 0.28f;
    const float bot = h * 0.72f;
    const float half = std::min(w, h) * 0.24f;
    for (int y = 0; y < h; y++) {
        const float fy = y + 0.5f;
        if (fy < top || fy > bot) continue;
        const float t = (fy - top) / (bot - top);
        const float span = half * t;
        for (int x = 0; x < w; x++) {
            const float dx = std::fabs((x + 0.5f) - cx);
            if (dx <= span) put_px(rgba, w, h, x, y, r, g, b, 255);
        }
    }
}

void draw_circle_outline(std::vector<uint8_t>& rgba, int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    const float cx = w / 2.f, cy = h / 2.f;
    const float rad = std::min(w, h) * 0.22f;
    const float thick = std::max(1.5f, std::min(w, h) * 0.07f);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const float dx = (x + 0.5f) - cx;
            const float dy = (y + 0.5f) - cy;
            const float d = std::fabs(std::sqrt(dx * dx + dy * dy) - rad);
            if (d < thick + 0.6f) {
                const float a = std::clamp(thick + 0.6f - d, 0.f, 1.f);
                put_px(rgba, w, h, x, y, r, g, b, (uint8_t)(a * 255));
            }
        }
    }
}

void draw_bars(std::vector<uint8_t>& rgba, int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    const int bar_w = std::max(8, (int)(w * 0.46f));
    const int bar_h = std::max(2, h / 14);
    const int gap = std::max(2, h / 10);
    const int total = bar_h * 3 + gap * 2;
    int y = (h - total) / 2;
    const int x0 = (w - bar_w) / 2;
    for (int i = 0; i < 3; i++) {
        for (int py = 0; py < bar_h; py++)
            for (int px = 0; px < bar_w; px++) put_px(rgba, w, h, x0 + px, y + py, r, g, b, 255);
        y += bar_h + gap;
    }
}

void draw_rect_outline(std::vector<uint8_t>& rgba, int w, int h, int x0, int y0, int x1, int y1, int thick,
                       uint8_t r, uint8_t g, uint8_t b) {
    if (x1 < x0 || y1 < y0) return;
    thick = std::max(1, thick);
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            if (x < x0 + thick || x > x1 - thick || y < y0 + thick || y > y1 - thick)
                put_px(rgba, w, h, x, y, r, g, b, 255);
        }
    }
}

void draw_view(std::vector<uint8_t>& rgba, int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    const int side = std::max(8, (int)(std::min(w, h) * 0.34f));
    const int thick = std::max(1, side / 7);
    const int shift = std::max(2, side / 3);
    const int cx = w / 2, cy = h / 2;
    const int back_x0 = cx - side / 2 - shift / 2;
    const int back_y0 = cy - side / 2 - shift / 2;
    const int front_x0 = back_x0 + shift;
    const int front_y0 = back_y0 + shift;
    draw_rect_outline(rgba, w, h, back_x0, back_y0, back_x0 + side - 1, back_y0 + side - 1, thick, r, g, b);
    for (int y = front_y0 + thick; y <= front_y0 + side - 1 - thick; y++) {
        for (int x = front_x0 + thick; x <= front_x0 + side - 1 - thick; x++)
            put_px(rgba, w, h, x, y, 255, 255, 255, 255);
    }
    draw_rect_outline(rgba, w, h, front_x0, front_y0, front_x0 + side - 1, front_y0 + side - 1, thick, r, g, b);
}

void draw_share(std::vector<uint8_t>& rgba, int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    const int side = std::max(8, (int)(std::min(w, h) * 0.34f));
    const int thick = std::max(1, side / 7);
    const int x0 = w / 2 - side / 2 - side / 8;
    const int y0 = h / 2 - side / 2 + side / 8;
    const int x1 = x0 + side - 1;
    const int y1 = y0 + side - 1;
    draw_rect_outline(rgba, w, h, x0, y0, x1, y1, thick, r, g, b);
    const int gap = std::max(2, side / 3);
    for (int y = y0; y <= y0 + gap; y++)
        for (int x = x1 - gap; x <= x1; x++) put_px(rgba, w, h, x, y, 255, 255, 255, 255);
    const int ax0 = w / 2 - side / 8;
    const int ay0 = h / 2 + side / 8;
    const int ax1 = w / 2 + side / 2;
    const int ay1 = h / 2 - side / 2;
    const int steps = std::max(std::abs(ax1 - ax0), std::abs(ay1 - ay0));
    for (int i = 0; i <= steps; i++) {
        const int x = ax0 + (ax1 - ax0) * i / std::max(1, steps);
        const int y = ay0 + (ay1 - ay0) * i / std::max(1, steps);
        for (int oy = -thick / 2; oy <= thick / 2; oy++)
            for (int ox = -thick / 2; ox <= thick / 2; ox++) put_px(rgba, w, h, x + ox, y + oy, r, g, b, 255);
    }
    for (int i = 0; i <= gap; i++) {
        for (int t = 0; t < thick; t++) {
            put_px(rgba, w, h, ax1 - i, ay1 + t, r, g, b, 255);
            put_px(rgba, w, h, ax1 - t, ay1 + i, r, g, b, 255);
        }
    }
}

std::string compact_key(int code) {
    switch (code) {
    case kVK_Space: return "Space";
    case kVK_Return:
    case kVK_ANSI_KeypadEnter: return "Enter";
    case kVK_Tab: return "Tab";
    case kVK_Escape: return "Esc";
    case kVK_Shift:
    case kVK_RightShift: return "Shift";
    case kVK_Control:
    case kVK_RightControl: return "Ctrl";
    case kVK_Option:
    case kVK_RightOption: return "Alt";
    case kVK_Command:
    case kVK_RightCommand: return "Cmd";
    case kVK_Function: return "Fn";
    case kVK_UpArrow: return "Up";
    case kVK_DownArrow: return "Down";
    case kVK_LeftArrow: return "Left";
    case kVK_RightArrow: return "Right";
    case kVK_Delete: return "Back";
    case kVK_ForwardDelete: return "Dele";
    case kVK_CapsLock: return "Caps";
    case kVK_Home: return "Home";
    case kVK_End: return "End";
    case kVK_PageUp: return "PgUp";
    case kVK_PageDown: return "PgDn";
    case kVK_ANSI_Minus:
    case kVK_ANSI_KeypadMinus: return "Minus";
    case kVK_ANSI_Equal:
    case kVK_ANSI_KeypadEquals: return "Equal";
    case kVK_ANSI_Slash:
    case kVK_ANSI_KeypadDivide: return "Slash";
    case kVK_ANSI_Semicolon: return "Semi";
    case kVK_ANSI_Quote: return "Quote";
    case kVK_ANSI_Comma: return "Comma";
    case kVK_ANSI_Period:
    case kVK_ANSI_KeypadDecimal: return "Period";
    case kVK_ANSI_Grave: return "Grave";
    case kVK_ANSI_LeftBracket: return "LBrack";
    case kVK_ANSI_RightBracket: return "RBrack";
    case kVK_ANSI_Backslash: return "Bslash";
    case kVK_ISO_Section: return "Section";
    case kVK_ANSI_KeypadMultiply: return "Star";
    case kVK_ANSI_KeypadPlus: return "Plus";
    case kVK_ANSI_KeypadClear: return "Clear";
    case kVK_ANSI_Keypad0: return "0";
    case kVK_ANSI_Keypad1: return "1";
    case kVK_ANSI_Keypad2: return "2";
    case kVK_ANSI_Keypad3: return "3";
    case kVK_ANSI_Keypad4: return "4";
    case kVK_ANSI_Keypad5: return "5";
    case kVK_ANSI_Keypad6: return "6";
    case kVK_ANSI_Keypad7: return "7";
    case kVK_ANSI_Keypad8: return "8";
    case kVK_ANSI_Keypad9: return "9";
    default: break;
    }
    std::string label = input_map::key_id(code);
    if (label.size() == 1) return label;
    if (label.size() >= 2 && label[0] == 'F') return label;
    return label;
}


uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

void rgb_from_565(uint16_t c, int& r, int& g, int& b) {
    r = ((c >> 11) & 31) * 255 / 31;
    g = ((c >> 5) & 63) * 255 / 63;
    b = (c & 31) * 255 / 31;
}

void decode_bc3_block(const uint8_t* src, uint8_t* dst, int stride) {
    const uint8_t a0 = src[0], a1 = src[1];
    uint8_t alpha[8] = {a0, a1};
    if (a0 > a1) {
        for (int i = 1; i <= 6; i++) alpha[i + 1] = (uint8_t)(((7 - i) * a0 + i * a1) / 7);
    } else {
        for (int i = 1; i <= 4; i++) alpha[i + 1] = (uint8_t)(((5 - i) * a0 + i * a1) / 5);
        alpha[6] = 0;
        alpha[7] = 255;
    }
    uint64_t abits = 0;
    for (int i = 0; i < 6; i++) abits |= (uint64_t)src[2 + i] << (8 * i);
    const uint16_t c0 = (uint16_t)(src[8] | (src[9] << 8));
    const uint16_t c1 = (uint16_t)(src[10] | (src[11] << 8));
    int r[4], g[4], b[4];
    rgb_from_565(c0, r[0], g[0], b[0]);
    rgb_from_565(c1, r[1], g[1], b[1]);
    r[2] = (2 * r[0] + r[1]) / 3;
    g[2] = (2 * g[0] + g[1]) / 3;
    b[2] = (2 * b[0] + b[1]) / 3;
    r[3] = (r[0] + 2 * r[1]) / 3;
    g[3] = (g[0] + 2 * g[1]) / 3;
    b[3] = (b[0] + 2 * b[1]) / 3;
    const uint32_t cbits = (uint32_t)src[12] | ((uint32_t)src[13] << 8) | ((uint32_t)src[14] << 16) | ((uint32_t)src[15] << 24);
    for (int i = 0; i < 16; i++) {
        const int ci = (cbits >> (2 * i)) & 3;
        const int ai = (int)((abits >> (3 * i)) & 7);
        uint8_t* p = dst + (i / 4) * stride + (i % 4) * 4;
        p[0] = (uint8_t)r[ci];
        p[1] = (uint8_t)g[ci];
        p[2] = (uint8_t)b[ci];
        p[3] = alpha[ai];
    }
}

void encode_bc3_block(const uint8_t* src, int stride, uint8_t* dst) {
    uint8_t amin = 255, amax = 0;
    int min_l = 1 << 30, max_l = -1;
    uint8_t min_c[3] = {}, max_c[3] = {};
    for (int i = 0; i < 16; i++) {
        const uint8_t* p = src + (i / 4) * stride + (i % 4) * 4;
        amin = std::min(amin, p[3]);
        amax = std::max(amax, p[3]);
        const int lum = p[0] * 2 + p[1] * 3 + p[2];
        if (lum < min_l) {
            min_l = lum;
            min_c[0] = p[0];
            min_c[1] = p[1];
            min_c[2] = p[2];
        }
        if (lum > max_l) {
            max_l = lum;
            max_c[0] = p[0];
            max_c[1] = p[1];
            max_c[2] = p[2];
        }
    }
    dst[0] = amax;
    dst[1] = amin;
    uint64_t abits = 0;
    for (int i = 0; i < 16; i++) {
        const uint8_t a = src[(i / 4) * stride + (i % 4) * 4 + 3];
        int best = 0, best_d = 1 << 30;
        uint8_t alpha[8] = {amax, amin};
        if (amax > amin) {
            for (int k = 1; k <= 6; k++) alpha[k + 1] = (uint8_t)(((7 - k) * amax + k * amin) / 7);
        } else {
            for (int k = 1; k <= 4; k++) alpha[k + 1] = (uint8_t)(((5 - k) * amax + k * amin) / 5);
            alpha[6] = 0;
            alpha[7] = 255;
        }
        for (int k = 0; k < 8; k++) {
            const int d = std::abs((int)a - (int)alpha[k]);
            if (d < best_d) {
                best_d = d;
                best = k;
            }
        }
        abits |= (uint64_t)best << (3 * i);
    }
    for (int i = 0; i < 6; i++) dst[2 + i] = (uint8_t)(abits >> (8 * i));
    const uint16_t c0 = rgb565(max_c[0], max_c[1], max_c[2]);
    const uint16_t c1 = rgb565(min_c[0], min_c[1], min_c[2]);
    dst[8] = (uint8_t)c0;
    dst[9] = (uint8_t)(c0 >> 8);
    dst[10] = (uint8_t)c1;
    dst[11] = (uint8_t)(c1 >> 8);
    int r[4], g[4], b[4];
    rgb_from_565(c0, r[0], g[0], b[0]);
    rgb_from_565(c1, r[1], g[1], b[1]);
    r[2] = (2 * r[0] + r[1]) / 3;
    g[2] = (2 * g[0] + g[1]) / 3;
    b[2] = (2 * b[0] + b[1]) / 3;
    r[3] = (r[0] + 2 * r[1]) / 3;
    g[3] = (g[0] + 2 * g[1]) / 3;
    b[3] = (b[0] + 2 * b[1]) / 3;
    uint32_t cbits = 0;
    for (int i = 0; i < 16; i++) {
        const uint8_t* p = src + (i / 4) * stride + (i % 4) * 4;
        int best = 0, best_d = 1 << 30;
        for (int k = 0; k < 4; k++) {
            const int d = (p[0] - r[k]) * (p[0] - r[k]) + (p[1] - g[k]) * (p[1] - g[k]) + (p[2] - b[k]) * (p[2] - b[k]);
            if (d < best_d) {
                best_d = d;
                best = k;
            }
        }
        cbits |= (uint32_t)best << (2 * i);
    }
    dst[12] = (uint8_t)cbits;
    dst[13] = (uint8_t)(cbits >> 8);
    dst[14] = (uint8_t)(cbits >> 16);
    dst[15] = (uint8_t)(cbits >> 24);
}

void decode_bc3(const uint8_t* blocks, int w, int h, std::vector<uint8_t>& rgba) {
    rgba.assign((size_t)w * h * 4, 0);
    const int bw = (w + 3) / 4, bh = (h + 3) / 4;
    for (int by = 0; by < bh; by++) {
        for (int bx = 0; bx < bw; bx++) {
            uint8_t tile[16 * 4];
            decode_bc3_block(blocks + ((size_t)by * bw + bx) * 16, tile, 16);
            for (int y = 0; y < 4; y++) {
                const int py = by * 4 + y;
                if (py >= h) continue;
                for (int x = 0; x < 4; x++) {
                    const int px = bx * 4 + x;
                    if (px >= w) continue;
                    std::memcpy(rgba.data() + ((size_t)py * w + px) * 4, tile + (y * 4 + x) * 4, 4);
                }
            }
        }
    }
}

void encode_bc3(const std::vector<uint8_t>& rgba, int w, int h, std::vector<uint8_t>& blocks) {
    const int bw = (w + 3) / 4, bh = (h + 3) / 4;
    blocks.assign((size_t)bw * bh * 16, 0);
    for (int by = 0; by < bh; by++) {
        for (int bx = 0; bx < bw; bx++) {
            uint8_t tile[16 * 4] = {};
            for (int y = 0; y < 4; y++) {
                for (int x = 0; x < 4; x++) {
                    const int px = std::min(bx * 4 + x, w - 1);
                    const int py = std::min(by * 4 + y, h - 1);
                    std::memcpy(tile + (y * 4 + x) * 4, rgba.data() + ((size_t)py * w + px) * 4, 4);
                }
            }
            encode_bc3_block(tile, 16, blocks.data() + ((size_t)by * bw + bx) * 16);
        }
    }
}

uint32_t surface_addr(uint32_t x, uint32_t y, uint32_t bpp, uint32_t pitch, uint32_t height, Latte::E_HWTILEMODE tm,
                      uint32_t swizzle, LatteAddrLib::CachedSurfaceAddrInfo& ci, bool macro) {
    if (tm == Latte::E_HWTILEMODE::TM_LINEAR_GENERAL || tm == Latte::E_HWTILEMODE::TM_LINEAR_ALIGNED)
        return LatteAddrLib::ComputeSurfaceAddrFromCoordLinear(x, y, 0, 0, bpp, pitch, height, 1);
    if (!macro) return LatteAddrLib::ComputeSurfaceAddrFromCoordMicroTiled(x, y, 0, bpp, pitch, height, tm, false);
    (void)swizzle;
    return LatteAddrLib::ComputeSurfaceAddrFromCoordMacroTiledCached(x, y, &ci);
}

bool copy_tiled(const uint8_t* src, size_t src_n, uint8_t* dst, size_t dst_n, uint32_t w, uint32_t h, uint32_t bpp,
                uint32_t bytes_per_block, uint32_t pitch, uint32_t height, Latte::E_HWTILEMODE tm, uint32_t swizzle,
                bool to_linear) {
    const bool compressed = bpp >= 64 && bytes_per_block > 4;
    const uint32_t bw = compressed ? (w + 3) / 4 : w;
    const uint32_t bh = compressed ? (h + 3) / 4 : h;
    const bool macro = Latte::TM_IsMacroTiled(tm);
    const uint32_t pipe = (swizzle >> 8) & 1, bank = (swizzle >> 9) & 3;
    LatteAddrLib::CachedSurfaceAddrInfo ci;
    if (macro) LatteAddrLib::SetupCachedSurfaceAddrInfo(&ci, 0, 0, bpp, pitch, height, 1, 1, tm, false, pipe, bank);
    const size_t need = (size_t)bw * bh * bytes_per_block;
    if (dst_n < need) return false;
    for (uint32_t y = 0; y < bh; y++) {
        for (uint32_t x = 0; x < bw; x++) {
            const uint32_t off = surface_addr(x, y, bpp, pitch, height, tm, swizzle, ci, macro);
            if (off + bytes_per_block > src_n) return false;
            uint8_t* linear = dst + ((size_t)y * bw + x) * bytes_per_block;
            if (to_linear) std::memcpy(linear, src + off, bytes_per_block);
            else std::memcpy(const_cast<uint8_t*>(src) + off, linear, bytes_per_block);
        }
    }
    return true;
}

bool detile_blocks(const uint8_t* tiled, size_t tiled_n, std::vector<uint8_t>& linear, uint32_t w, uint32_t h, uint32_t bpp,
                   uint32_t bytes_per_block, uint32_t pitch, uint32_t height, Latte::E_HWTILEMODE tm, uint32_t swizzle) {
    const bool compressed = bytes_per_block > 4;
    const uint32_t bw = compressed ? (w + 3) / 4 : w;
    const uint32_t bh = compressed ? (h + 3) / 4 : h;
    linear.assign((size_t)bw * bh * bytes_per_block, 0);
    return copy_tiled(tiled, tiled_n, linear.data(), linear.size(), w, h, bpp, bytes_per_block, pitch, height, tm, swizzle,
                      true);
}

bool retile_blocks(uint8_t* tiled, size_t tiled_n, const std::vector<uint8_t>& linear, uint32_t w, uint32_t h, uint32_t bpp,
                   uint32_t bytes_per_block, uint32_t pitch, uint32_t height, Latte::E_HWTILEMODE tm, uint32_t swizzle) {
    return copy_tiled(tiled, tiled_n, const_cast<uint8_t*>(linear.data()), linear.size(), w, h, bpp, bytes_per_block, pitch,
                      height, tm, swizzle, false);
}

bool parse_bflim(const uint8_t* blob, size_t n, uint32_t& w, uint32_t& h, uint32_t& tile, uint32_t& swizzle, uint32_t& img,
                 const uint8_t*& pixels) {
    if (n < 0x28) return false;
    img = be32(blob + n - 4);
    if (img + 0x28 > n) return false;
    const uint8_t* footer = blob + img;
    if (std::memcmp(footer, "FLIM", 4) != 0) return false;
    const uint8_t* imag = nullptr;
    for (size_t i = 0; i + 4 <= n - img; i++) {
        if (std::memcmp(footer + i, "imag", 4) == 0) {
            imag = footer + i;
            break;
        }
    }
    if (!imag || imag + 16 > blob + n) return false;
    w = be16(imag + 8);
    h = be16(imag + 10);
    tile = imag[0x0F] & 31;
    swizzle = imag[0x0F] >> 5;
    pixels = blob;
    return w && h;
}

bool bflim_rgba(const uint8_t* blob, size_t n, std::vector<uint8_t>& rgba, uint32_t& w, uint32_t& h) {
    uint32_t tile = 0, swizzle = 0, img = 0;
    const uint8_t* pixels = nullptr;
    if (!parse_bflim(blob, n, w, h, tile, swizzle, img, pixels)) return false;
    LatteAddrLib::AddrSurfaceInfo_OUT info{};
    LatteAddrLib::GX2CalculateSurfaceInfo(Latte::E_GX2SURFFMT::HWFMT_BC3, w, h, 1, Latte::E_DIM::DIM_2D,
                                          (Latte::E_GX2TILEMODE)tile, 0, 0, &info);
    std::vector<uint8_t> linear;
    if (!detile_blocks(pixels, img, linear, w, h, 128, 16, info.pitch, info.height, info.hwTileMode, swizzle << 8))
        return false;
    decode_bc3(linear.data(), (int)w, (int)h, rgba);
    return true;
}

void add_catalog_icon(const uint8_t* blob, size_t n, int action) {
    uint32_t w = 0, h = 0, tile = 0, swizzle = 0, img = 0;
    const uint8_t* pixels = nullptr;
    if (!parse_bflim(blob, n, w, h, tile, swizzle, img, pixels)) return;
    if (w != 50 || h != 50) return;
    CatalogIcon icon;
    icon.tiled = hash_bytes(pixels, img);
    icon.action = action;
    std::vector<uint8_t> rgba;
    if (bflim_rgba(blob, n, rgba, w, h)) icon.decoded = hash_bytes(rgba.data(), rgba.size());
    g_catalog.push_back(icon);
    g_tiled[icon.tiled] = action;
    if (icon.decoded) g_decoded[icon.decoded] = action;
}

bool load_font_sheet(const std::filesystem::path& path, uint64_t& tiled, uint64_t& linear) {
    std::vector<uint8_t> raw;
    std::string err;
    if (!mods::hot_reloading::read_file_bytes(path.string(), raw, err)) return false;
    const std::vector<uint8_t> data = mods::hot_reloading::yaz0_decode(raw);
    if (data.size() < 0x2000 + 0x200000 || std::memcmp(data.data(), "FFNT", 4) != 0) return false;
    tiled = hash_bytes(data.data() + 0x2000, 0x200000);
    linear = tiled;
    return tiled != 0;
}

void load_font_hashes(const std::string& game_dir) {
    g_picture_tiled = g_picture_linear = g_number_tiled = 0;
    const std::filesystem::path content = std::filesystem::path(game_dir) / "content";
    std::error_code ec;
    if (!std::filesystem::is_directory(content, ec)) return;
    for (const auto& region : std::filesystem::directory_iterator(content, ec)) {
        const std::filesystem::path fonts = region.path() / "font";
        if (!std::filesystem::is_directory(fonts, ec)) continue;
        for (const auto& entry : std::filesystem::directory_iterator(fonts, ec)) {
            if (!entry.is_regular_file()) continue;
            const std::string name = entry.path().filename().string();
            uint64_t tiled = 0, linear = 0;
            if (name.find("PictureFont") != std::string::npos && load_font_sheet(entry.path(), tiled, linear)) {
                g_picture_tiled = tiled;
                g_picture_linear = linear;
            } else if (name.find("MarioNumberFont") != std::string::npos && load_font_sheet(entry.path(), tiled, linear)) {
                g_number_tiled = tiled;
            }
        }
    }
}

}  // namespace

uint64_t hash_bytes(const uint8_t* data, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; i++) {
        h ^= data[i];
        h *= 1099511628211ull;
    }
    return h;
}

int action_for_icon(const char* name) {
    if (!name) return -1;
    const std::string base = base_name(name);
    for (const IconName& icon : kIcons)
        if (starts_with(base, icon.name)) return icon.action;
    return -1;
}

int action_for_font_glyph(int glyph) {
    for (const FontGlyph& g : kFontGlyphs)
        if (g.glyph == glyph) return g.action;
    return -1;
}

std::string prompt_text(int action) {
    const input_map::Mapping m = input_map::current();
    if (action < 0 || action >= input_map::kActionCount) return "";
    if (input_map::pad_glyph() == input_map::PadPrompt::kKeyboard) {
        int key = m.keys[action][0];
        if (key == input_map::kNoKey) key = m.keys[action][1];
        if (key == input_map::kNoKey) return "";
        return compact_key(key);
    }
    const int pad = m.pad[action];
    if (pad <= 0) return "";
    return input_map::pad_glyph_short_label(pad);
}

std::string picture_label(int action) {
    return prompt_text(action);
}

std::string stored_glyph_name(const std::string& label) {
    if (label == "D-pad ↑") return "DUp";
    if (label == "D-pad ↓") return "DDown";
    if (label == "D-pad ←") return "DLeft";
    if (label == "D-pad →") return "DRight";
    if (label == "+") return "Plus";
    if (label == "-") return "Minus";
    return label;
}

const char* stock_label(int action) {
    switch (action) {
    case input_map::kA: return "A";
    case input_map::kB: return "B";
    case input_map::kX: return "X";
    case input_map::kY: return "Y";
    case input_map::kL: return "L";
    case input_map::kR: return "R";
    case input_map::kZL: return "ZL";
    case input_map::kZR: return "ZR";
    case input_map::kPlus: return "+";
    case input_map::kMinus: return "-";
    case input_map::kHome: return "Home";
    case input_map::kStickLClick: return "J";
    case input_map::kStickRClick: return "S";
    default: return "";
    }
}

bool dpad_action(int action) {
    return action == input_map::kDUp || action == input_map::kDDown || action == input_map::kDLeft ||
           action == input_map::kDRight;
}

bool needs_overlay(int action) {
    if (input_map::pad_glyph() == input_map::PadPrompt::kNintendo) return false;
    if (action < 0 || dpad_action(action)) return false;
    const std::string label = picture_label(action);
    if (label.empty()) return false;
    return label != stock_label(action);
}

const StoredGlyphArt* find_stored_glyph(const char* style, const std::string& name) {
    for (int i = 0; i < kStoredGlyphCount; i++) {
        if (std::strcmp(kStoredGlyphs[i].style, style) == 0 && name == kStoredGlyphs[i].name) return &kStoredGlyphs[i];
    }
    return nullptr;
}

int pixel_lum(const uint8_t* p) { return ((int)p[0] + (int)p[1] + (int)p[2]) / 3; }

bool near_outside(const std::vector<uint8_t>& rgba, int w, int h, int x, int y, int rad) {
    for (int dy = -rad; dy <= rad; dy++) {
        for (int dx = -rad; dx <= rad; dx++) {
            const int nx = x + dx, ny = y + dy;
            if (nx < 0 || ny < 0 || nx >= w || ny >= h) return true;
            if (rgba[((size_t)ny * w + nx) * 4 + 3] < 200) return true;
        }
    }
    return false;
}

void erase_letter(std::vector<uint8_t>& rgba, int w, int h) {
    if (w <= 0 || h <= 0 || rgba.size() < (size_t)w * h * 4) return;
    std::vector<uint8_t> core((size_t)w * h, 0), mask((size_t)w * h, 0);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const uint8_t* p = rgba.data() + ((size_t)y * w + x) * 4;
            if (p[3] > 70 && pixel_lum(p) < 100 && !near_outside(rgba, w, h, x, y, 3)) core[(size_t)y * w + x] = 1;
        }
    }
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (!core[(size_t)y * w + x]) continue;
            for (int dy = -2; dy <= 2; dy++) {
                for (int dx = -2; dx <= 2; dx++) {
                    const int nx = x + dx, ny = y + dy;
                    if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
                    if (rgba[((size_t)ny * w + nx) * 4 + 3] > 60 && !near_outside(rgba, w, h, nx, ny, 2))
                        mask[(size_t)ny * w + nx] = 1;
                }
            }
        }
    }
    std::vector<int> fills;
    fills.reserve((size_t)w * h);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const uint8_t* p = rgba.data() + ((size_t)y * w + x) * 4;
            if (p[3] > 180 && pixel_lum(p) > 175 && !mask[(size_t)y * w + x]) fills.push_back(y * w + x);
        }
    }
    if (fills.empty()) return;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (!mask[(size_t)y * w + x]) continue;
            int best = fills[0], best_d = 1 << 30;
            for (int idx : fills) {
                const int fx = idx % w, fy = idx / w;
                const int d = (fx - x) * (fx - x) + (fy - y) * (fy - y);
                if (d < best_d) {
                    best_d = d;
                    best = idx;
                    if (d <= 1) break;
                }
            }
            uint8_t* dst = rgba.data() + ((size_t)y * w + x) * 4;
            const uint8_t* src = rgba.data() + (size_t)best * 4;
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
        }
    }
}

bool ink_box(const StoredGlyphArt& glyph, int& x0, int& y0, int& x1, int& y1) {
    x0 = glyph.width;
    y0 = glyph.height;
    x1 = -1;
    y1 = -1;
    for (int y = 0; y < glyph.height; y++) {
        for (int x = 0; x < glyph.width; x++) {
            if (glyph.rgba[((size_t)y * glyph.width + x) * 4 + 3] < 8) continue;
            x0 = std::min(x0, x);
            y0 = std::min(y0, y);
            x1 = std::max(x1, x);
            y1 = std::max(y1, y);
        }
    }
    return x1 >= x0 && y1 >= y0;
}

bool fill_box(const std::vector<uint8_t>& rgba, int w, int h, int& x0, int& y0, int& x1, int& y1) {
    x0 = w;
    y0 = h;
    x1 = -1;
    y1 = -1;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const uint8_t* p = rgba.data() + ((size_t)y * w + x) * 4;
            if (p[3] <= 180 || pixel_lum(p) <= 175) continue;
            x0 = std::min(x0, x);
            y0 = std::min(y0, y);
            x1 = std::max(x1, x);
            y1 = std::max(y1, y);
        }
    }
    return x1 >= x0 && y1 >= y0;
}

bool letter_box(const std::vector<uint8_t>& rgba, int w, int h, int& x0, int& y0, int& x1, int& y1) {
    x0 = w;
    y0 = h;
    x1 = -1;
    y1 = -1;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const uint8_t* p = rgba.data() + ((size_t)y * w + x) * 4;
            if (p[3] <= 70 || pixel_lum(p) >= 100 || near_outside(rgba, w, h, x, y, 3)) continue;
            x0 = std::min(x0, x);
            y0 = std::min(y0, y);
            x1 = std::max(x1, x);
            y1 = std::max(y1, y);
        }
    }
    return x1 >= x0 && y1 >= y0;
}

void blit_overlay(const StoredGlyphArt& glyph, int w, int h, std::vector<uint8_t>& rgba, int letter_h) {
    if (w <= 0 || h <= 0 || glyph.width <= 0 || glyph.height <= 0) return;
    int sx0 = 0, sy0 = 0, sx1 = glyph.width - 1, sy1 = glyph.height - 1;
    int dw = 0, dh = 0, ox = 0, oy = 0;
    int ix0 = 0, iy0 = 0, ix1 = 0, iy1 = 0;
    const bool have_ink = ink_box(glyph, ix0, iy0, ix1, iy1);
    const int ink_w = have_ink ? ix1 - ix0 + 1 : 0;
    const int ink_h = have_ink ? iy1 - iy0 + 1 : 0;
    int fx0 = 0, fy0 = 0, fx1 = 0, fy1 = 0;
    const bool have_fill = fill_box(rgba, w, h, fx0, fy0, fx1, fy1);
    const bool wide_dest = w >= h + 4;
    const bool wide_ink = have_ink && ink_w * 5 > ink_h * 6;
    if (wide_dest && wide_ink && letter_h > 0 && have_fill) {
        sx0 = ix0;
        sy0 = iy0;
        sx1 = ix1;
        sy1 = iy1;
        const int fill_w = fx1 - fx0 + 1;
        const int max_w = std::max(1, fill_w - 4);
        float scale = (float)letter_h / (float)ink_h;
        if ((float)ink_w * scale > (float)max_w) scale = (float)max_w / (float)ink_w;
        dw = std::max(1, (int)std::lround((float)ink_w * scale));
        dh = std::max(1, (int)std::lround((float)ink_h * scale));
        ox = fx0 + (fill_w - dw) / 2;
        oy = fy0 + ((fy1 - fy0 + 1) - dh) / 2;
    } else {
        const float scale = std::min((float)w / (float)glyph.width, (float)h / (float)glyph.height);
        dw = std::max(1, (int)std::lround(glyph.width * scale));
        dh = std::max(1, (int)std::lround(glyph.height * scale));
        ox = (w - dw) / 2;
        oy = (h - dh) / 2;
    }
    const int sw = sx1 - sx0 + 1;
    const int sh = sy1 - sy0 + 1;
    for (int y = 0; y < dh; y++) {
        const float sy = (float)sy0 + ((float)y + 0.5f) * (float)sh / (float)dh - 0.5f;
        const int y0 = std::clamp((int)std::floor(sy), 0, glyph.height - 1);
        const int y1 = std::min(glyph.height - 1, y0 + 1);
        const float fy = std::clamp(sy - (float)y0, 0.f, 1.f);
        for (int x = 0; x < dw; x++) {
            const float sx = (float)sx0 + ((float)x + 0.5f) * (float)sw / (float)dw - 0.5f;
            const int x0 = std::clamp((int)std::floor(sx), 0, glyph.width - 1);
            const int x1 = std::min(glyph.width - 1, x0 + 1);
            const float fx = std::clamp(sx - (float)x0, 0.f, 1.f);
            uint8_t sample[4];
            for (int c = 0; c < 4; c++) {
                const float p00 = glyph.rgba[((size_t)y0 * glyph.width + x0) * 4 + c];
                const float p10 = glyph.rgba[((size_t)y0 * glyph.width + x1) * 4 + c];
                const float p01 = glyph.rgba[((size_t)y1 * glyph.width + x0) * 4 + c];
                const float p11 = glyph.rgba[((size_t)y1 * glyph.width + x1) * 4 + c];
                const float top = p00 + (p10 - p00) * fx;
                const float bot = p01 + (p11 - p01) * fx;
                sample[c] = (uint8_t)std::lround(top + (bot - top) * fy);
            }
            if (sample[3] < 8) continue;
            put_px(rgba, w, h, ox + x, oy + y, sample[0], sample[1], sample[2], sample[3]);
        }
    }
}

bool paint_stored_overlay(int action, int w, int h, std::vector<uint8_t>& rgba, int letter_h) {
    const char* style = input_map::pad_prompt_id(input_map::pad_glyph());
    const std::string name = stored_glyph_name(picture_label(action));
    if (name.empty()) return false;
    const StoredGlyphArt* glyph = find_stored_glyph(style, name);
    if (!glyph) return false;
    blit_overlay(*glyph, w, h, rgba, letter_h);
    return true;
}

void draw_prompt_mark(int action, int w, int h, std::vector<uint8_t>& rgba) {
    const input_map::PadPrompt style = input_map::pad_glyph();
    const input_map::Mapping m = input_map::current();
    const int pad = (action >= 0 && action < input_map::kActionCount) ? m.pad[action] : input_map::kPadNone;
    if (style == input_map::PadPrompt::kPlayStation && pad >= input_map::kPadA && pad <= input_map::kPadY) {
        if (pad == input_map::kPadA) draw_cross(rgba, w, h, 0, 0, 0);
        else if (pad == input_map::kPadB) draw_circle_outline(rgba, w, h, 0, 0, 0);
        else if (pad == input_map::kPadX) draw_square(rgba, w, h, 0, 0, 0);
        else draw_triangle(rgba, w, h, 0, 0, 0);
        return;
    }
    const std::string text = picture_label(action);
    if (style == input_map::PadPrompt::kXbox && text == "Back") {
        draw_view(rgba, w, h, 0, 0, 0);
        return;
    }
    if (style == input_map::PadPrompt::kPlayStation && text == "Share") {
        draw_share(rgba, w, h, 0, 0, 0);
        return;
    }
    const bool compact_menu = text == "Start" || text == "Options" || text == "Guide";
    if (compact_menu) draw_bars(rgba, w, h, 0, 0, 0);
    else draw_text(rgba, w, h, text.empty() ? "?" : text, 0, 0, 0);
}

void overlay_prompt_wh(int action, int w, int h, std::vector<uint8_t>& rgba) {
    if (!needs_overlay(action)) return;
    if (rgba.size() < (size_t)w * h * 4) return;
    int lx0 = 0, ly0 = 0, lx1 = 0, ly1 = 0;
    const int letter_h = letter_box(rgba, w, h, lx0, ly0, lx1, ly1) ? ly1 - ly0 + 1 : 0;
    erase_letter(rgba, w, h);
    if (paint_stored_overlay(action, w, h, rgba, letter_h)) return;
    draw_prompt_mark(action, w, h, rgba);
}

void paint_prompt_wh(int action, int w, int h, std::vector<uint8_t>& rgba) {
    rgba.assign((size_t)w * h * 4, 0);
    fill_badge(rgba, w, h);
    if (paint_stored_overlay(action, w, h, rgba, 0)) return;
    draw_prompt_mark(action, w, h, rgba);
}

void paint_prompt(int action, int size, std::vector<uint8_t>& rgba) {
    paint_prompt_wh(action, size, size, rgba);
}

void overlay_prompt(int action, int w, int h, std::vector<uint8_t>& rgba) {
    overlay_prompt_wh(action, w, h, rgba);
}

bool load_catalog(const std::string& game_dir) {
    std::lock_guard<std::mutex> lk(g_mu);
    if (game_dir.empty()) return false;
    if (g_catalog_dir == game_dir && !g_catalog.empty()) return true;
    g_catalog.clear();
    g_tiled.clear();
    g_decoded.clear();
    g_catalog_dir = game_dir;
    load_font_hashes(game_dir);
    const std::filesystem::path layout = std::filesystem::path(game_dir) / "content" / "Common" / "layout";
    std::error_code ec;
    if (!std::filesystem::is_directory(layout, ec)) return false;
    for (const auto& entry : std::filesystem::directory_iterator(layout, ec)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().extension() != ".szs") continue;
        std::vector<uint8_t> raw, outer;
        std::string err;
        if (!mods::hot_reloading::read_file_bytes(entry.path().string(), raw, err)) continue;
        if (!mods::hot_reloading::decode_pack(raw, outer, err)) continue;
        std::vector<mods::hot_reloading::SarcEntry> files;
        if (!mods::hot_reloading::sarc_entries(outer.data(), outer.size(), files, err)) continue;
        for (const auto& file : files) {
            const int action = action_for_icon(file.name.c_str());
            if (action < 0) continue;
            if (file.off + file.len > outer.size()) continue;
            add_catalog_icon(outer.data() + file.off, file.len, action);
        }
    }
    return !g_catalog.empty();
}

int catalog_icon_count() {
    std::lock_guard<std::mutex> lk(g_mu);
    return (int)g_catalog.size();
}

int catalog_action_for_hash(uint64_t tiled_hash) {
    std::lock_guard<std::mutex> lk(g_mu);
    auto it = g_tiled.find(tiled_hash);
    return it == g_tiled.end() ? -1 : it->second;
}

#ifndef NSMBU_BUTTON_GLYPH_HOST
namespace {

bool guest_surface(GX2::GX2Texture* tex, LatteAddrLib::AddrSurfaceInfo_OUT& info, uint32_t& bpp, uint32_t& block) {
    if (!tex || !tex->surface.imagePtr || !tex->surface.imageSize) return false;
    gx2calc::CalculateSurfaceInfo(&tex->surface, 0, &info);
    const uint32_t fmt = (uint32_t)tex->surface.format.value() & 0x3F;
    if (fmt == kBc3) {
        bpp = 128;
        block = 16;
        return true;
    }
    if (fmt == kRgba8) {
        bpp = 32;
        block = 4;
        return true;
    }
    return false;
}

int identify_icon(GX2::GX2Texture* tex, const uint8_t* image) {
    const uint64_t tiled = hash_bytes(image, tex->surface.imageSize);
    {
        std::lock_guard<std::mutex> lk(g_mu);
        auto it = g_tiled.find(tiled);
        if (it != g_tiled.end()) return it->second;
    }
    LatteAddrLib::AddrSurfaceInfo_OUT info{};
    uint32_t bpp = 0, block = 0;
    if (!guest_surface(tex, info, bpp, block) || block != 16) return -1;
    std::vector<uint8_t> linear, rgba;
    if (!detile_blocks(image, tex->surface.imageSize, linear, tex->surface.width, tex->surface.height, bpp, block, info.pitch,
                       info.height, info.hwTileMode, tex->surface.swizzle))
        return -1;
    decode_bc3(linear.data(), (int)tex->surface.width, (int)tex->surface.height, rgba);
    const uint64_t decoded = hash_bytes(rgba.data(), rgba.size());
    std::lock_guard<std::mutex> lk(g_mu);
    auto it = g_decoded.find(decoded);
    return it == g_decoded.end() ? -1 : it->second;
}

bool font_art_box(const std::vector<uint8_t>& linear, int width, int height, int glyph, int& x0, int& y0, int& x1,
                  int& y1) {
    const int col = glyph % 9;
    const int row = glyph / 9;
    const int cx = 1 + col * 52;
    const int cy = row * 62;
    x0 = width;
    y0 = height;
    x1 = -1;
    y1 = -1;
    const int y_start = std::max(0, cy + 24);
    const int y_end = std::min(height, cy + 90);
    const int x_end = std::min(width, cx + 51);
    for (int y = y_start; y < y_end; y++) {
        for (int x = std::max(0, cx); x < x_end; x++) {
            const uint8_t* p = linear.data() + ((size_t)y * width + x) * 4;
            if (p[3] < 8 || p[0] + p[1] + p[2] <= 12) continue;
            x0 = std::min(x0, x);
            y0 = std::min(y0, y);
            x1 = std::max(x1, x);
            y1 = std::max(y1, y);
        }
    }
    if (x1 < x0 || y1 < y0) return false;
    x0 = std::max(0, x0 - 1);
    y0 = std::max(0, y0 - 1);
    x1 = std::min(width - 1, x1 + 1);
    y1 = std::min(height - 1, y1 + 1);
    return true;
}

void clear_box(std::vector<uint8_t>& linear, int width, int height, int x0, int y0, int x1, int y1) {
    for (int y = y0; y <= y1; y++) {
        if (y < 0 || y >= height) continue;
        for (int x = x0; x <= x1; x++) {
            if (x < 0 || x >= width) continue;
            uint8_t* p = linear.data() + ((size_t)y * width + x) * 4;
            p[0] = p[1] = p[2] = p[3] = 0;
        }
    }
}

void blit_rgba(std::vector<uint8_t>& dst, int dw, int dh, int x0, int y0, const std::vector<uint8_t>& src, int sw, int sh) {
    for (int y = 0; y < sh; y++) {
        const int py = y0 + y;
        if (py < 0 || py >= dh) continue;
        for (int x = 0; x < sw; x++) {
            const int px = x0 + x;
            if (px < 0 || px >= dw) continue;
            std::memcpy(dst.data() + ((size_t)py * dw + px) * 4, src.data() + ((size_t)y * sw + x) * 4, 4);
        }
    }
}

void flip_y(std::vector<uint8_t>& rgba, int w, int h) {
    for (int y = 0; y < h / 2; y++) {
        for (int x = 0; x < w; x++) {
            uint8_t* a = rgba.data() + ((size_t)y * w + x) * 4;
            uint8_t* b = rgba.data() + ((size_t)(h - 1 - y) * w + x) * 4;
            for (int i = 0; i < 4; i++) std::swap(a[i], b[i]);
        }
    }
}

bool glyphs_enabled() {
    const char* skip = env::BUTTON_GLYPHS();
    return !(skip && skip[0] == '0' && skip[1] == '\0');
}

bool rewrite_icon(GX2::GX2Texture* tex, uint8_t* image, int action) {
    LatteAddrLib::AddrSurfaceInfo_OUT info{};
    uint32_t bpp = 0, block = 0;
    if (!guest_surface(tex, info, bpp, block) || block != 16) return false;
    if (!needs_overlay(action)) return true;
    std::vector<uint8_t> linear, rgba, blocks;
    if (!detile_blocks(image, tex->surface.imageSize, linear, tex->surface.width, tex->surface.height, bpp, block, info.pitch,
                       info.height, info.hwTileMode, tex->surface.swizzle))
        return false;
    decode_bc3(linear.data(), (int)tex->surface.width, (int)tex->surface.height, rgba);
    overlay_prompt_wh(action, (int)tex->surface.width, (int)tex->surface.height, rgba);
    encode_bc3(rgba, (int)tex->surface.width, (int)tex->surface.height, blocks);
    return retile_blocks(image, tex->surface.imageSize, blocks, tex->surface.width, tex->surface.height, bpp, block, info.pitch,
                         info.height, info.hwTileMode, tex->surface.swizzle);
}

bool rewrite_font(GX2::GX2Texture* tex, uint8_t* image) {
    LatteAddrLib::AddrSurfaceInfo_OUT info{};
    uint32_t bpp = 0, block = 0;
    if (!guest_surface(tex, info, bpp, block) || block != 4) return false;
    std::vector<uint8_t> linear;
    if (!detile_blocks(image, tex->surface.imageSize, linear, tex->surface.width, tex->surface.height, bpp, block, info.pitch,
                       info.height, info.hwTileMode, tex->surface.swizzle))
        return false;
    struct ArtBox {
        int action = -1;
        int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    };
    std::vector<ArtBox> boxes;
    boxes.reserve(sizeof(kFontGlyphs) / sizeof(kFontGlyphs[0]));
    for (const FontGlyph& g : kFontGlyphs) {
        ArtBox box;
        box.action = g.action;
        if (!font_art_box(linear, (int)tex->surface.width, (int)tex->surface.height, g.glyph, box.x0, box.y0, box.x1,
                          box.y1))
            continue;
        boxes.push_back(box);
    }
    const int sheet_w = (int)tex->surface.width;
    const int sheet_h = (int)tex->surface.height;
    for (const ArtBox& box : boxes) {
        if (!needs_overlay(box.action)) continue;
        const int bw = box.x1 - box.x0 + 1;
        const int bh = box.y1 - box.y0 + 1;
        std::vector<uint8_t> art((size_t)bw * bh * 4);
        for (int y = 0; y < bh; y++) {
            const int py = box.y0 + y;
            if (py < 0 || py >= sheet_h) continue;
            for (int x = 0; x < bw; x++) {
                const int px = box.x0 + x;
                if (px < 0 || px >= sheet_w) continue;
                std::memcpy(art.data() + ((size_t)y * bw + x) * 4, linear.data() + ((size_t)py * sheet_w + px) * 4, 4);
            }
        }
        flip_y(art, bw, bh);
        overlay_prompt_wh(box.action, bw, bh, art);
        flip_y(art, bw, bh);
        blit_rgba(linear, sheet_w, sheet_h, box.x0, box.y0, art, bw, bh);
    }
    return retile_blocks(image, tex->surface.imageSize, linear, tex->surface.width, tex->surface.height, bpp, block, info.pitch,
                         info.height, info.hwTileMode, tex->surface.swizzle);
}

void invalidate_image(uint32_t addr, uint32_t size) {
    gx2::emit(gx2::OP_INVALIDATE, {2, addr, size});
}

bool picture_font_texture(GX2::GX2Texture* tex, const uint8_t* image) {
    const uint64_t tiled = hash_bytes(image, tex->surface.imageSize);
    if (g_number_tiled && tiled == g_number_tiled) return false;
    if (g_picture_tiled && tiled == g_picture_tiled) return true;
    LatteAddrLib::AddrSurfaceInfo_OUT info{};
    uint32_t bpp = 0, block = 0;
    if (!guest_surface(tex, info, bpp, block) || block != 4) return false;
    std::vector<uint8_t> linear;
    if (!detile_blocks(image, tex->surface.imageSize, linear, tex->surface.width, tex->surface.height, bpp, block, info.pitch,
                       info.height, info.hwTileMode, tex->surface.swizzle))
        return false;
    const uint64_t decoded = hash_bytes(linear.data(), linear.size());
    if (g_picture_linear && decoded == g_picture_linear) return true;
    const int x = 1 + (134 % 9) * 52, y = (134 / 9) * 62;
    int opaque = 0;
    for (int py = 8; py < 42; py++) {
        for (int px = 8; px < 42; px++) {
            const uint8_t* p = linear.data() + ((size_t)(y + py) * tex->surface.width + (x + px)) * 4;
            if (p[3] > 32) opaque++;
        }
    }
    return opaque > 200;
}

}  // namespace

void on_texture(uint32_t tex_addr) {
    if (!glyphs_enabled()) return;
    if (!tex_addr) return;
    auto* tex = (GX2::GX2Texture*)mem::ptr(tex_addr);
    if (!tex || !tex->surface.imagePtr || tex->surface.imageSize < 64 || tex->surface.imageSize >= 0x10000000) return;
    if (config::game_dir.empty()) return;
    load_catalog(config::game_dir);

    const uint32_t w = tex->surface.width, h = tex->surface.height;
    const uint32_t fmt = (uint32_t)tex->surface.format.value() & 0x3F;
    const bool icon = w == 50 && h == 50 && fmt == kBc3;
    const bool font_size = w == kFontW && h == kFontH && fmt == kRgba8;
    LiveTex* live = nullptr;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        auto it = g_live.find(tex->surface.imagePtr);
        if (it != g_live.end()) live = &it->second;
    }
    std::unique_ptr<wwatch::HostWrite> unlock;
    if (!wwatch::readable(tex->surface.imagePtr, tex->surface.imageSize)) {
        if (!live) return;
        unlock = std::make_unique<wwatch::HostWrite>(tex->surface.imagePtr, tex->surface.imageSize);
    }
    uint8_t* image = mem::ptr(tex->surface.imagePtr);
    const bool font = live ? live->font : (font_size && picture_font_texture(tex, image));
    if (!icon && !font) return;

    const uint32_t gen = input_map::generation();
    const int style = (int)input_map::pad_glyph();
    if (!live) {
        LiveTex created;
        created.tex_addr = tex_addr;
        created.font = font;
        if (icon) {
            created.action = identify_icon(tex, image);
            if (created.action < 0) return;
        }
        created.original.assign(image, image + tex->surface.imageSize);
        created.original_hash = hash_bytes(created.original.data(), created.original.size());
        std::lock_guard<std::mutex> lk(g_mu);
        live = &g_live[tex->surface.imagePtr];
        *live = std::move(created);
    }
    if (live->gen == gen && live->style == style && live->rewritten_hash && wwatch::active() &&
        !wwatch::written_since(tex->surface.imagePtr, tex->surface.imageSize, live->stamp))
        return;
    const uint64_t now = hash_bytes(image, tex->surface.imageSize);
    if (live->gen == gen && live->style == style && live->rewritten_hash && now == live->rewritten_hash) {
        live->stamp = wwatch::arm(tex->surface.imagePtr, tex->surface.imageSize);
        return;
    }
    if (live->gen == gen && live->style == style && now != live->original_hash && now != live->rewritten_hash) {
        live->original.assign(image, image + tex->surface.imageSize);
        live->original_hash = now;
    }
    {
        wwatch::HostWrite hw(tex->surface.imagePtr, tex->surface.imageSize);
        if (now != live->original_hash && !live->original.empty() && live->original.size() == tex->surface.imageSize)
            std::memcpy(image, live->original.data(), live->original.size());
        const bool ok = live->font ? rewrite_font(tex, image) : rewrite_icon(tex, image, live->action);
        if (!ok) return;
        live->rewritten_hash = hash_bytes(image, tex->surface.imageSize);
    }
    live->gen = gen;
    live->style = style;
    live->stamp = wwatch::arm(tex->surface.imagePtr, tex->surface.imageSize);
    invalidate_image(tex->surface.imagePtr, tex->surface.imageSize);
}

void refresh() {
    if (!glyphs_enabled()) return;
    const uint32_t gen = input_map::generation();
    const int style = (int)input_map::pad_glyph();
    std::vector<uint32_t> addrs;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        for (const auto& item : g_live) {
            if (item.second.gen != gen || item.second.style != style) addrs.push_back(item.second.tex_addr);
        }
    }
    for (uint32_t addr : addrs) on_texture(addr);
}

#else
void on_texture(uint32_t) {}
void refresh() {}
#endif

}
