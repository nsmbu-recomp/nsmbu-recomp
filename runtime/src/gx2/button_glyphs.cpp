#include "button_glyphs.h"

#include "Cafe/HW/Latte/LatteAddrLib/LatteAddrLib.h"
#include "gx2_surface_calc.h"
#include "gx2_texture_regs.h"
#include "input/input_map.h"
#include "mods/hot_reloading/pack.h"
#include "platform/keycodes.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#ifndef NSMBU_BUTTON_GLYPH_HOST
#include "core/runtime.h"
#include "gfx/renderer.h"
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
    {128, input_map::kL},
    {131, input_map::kY},
    {132, input_map::kB},
    {133, input_map::kX},
    {134, input_map::kA},
    {137, input_map::kPlus},
    {139, input_map::kB},
    {141, input_map::kPlus},
    {142, input_map::kMinus},
    {143, input_map::kL},
};

struct CatalogIcon {
    uint64_t tiled = 0;
    uint64_t decoded = 0;
    int action = -1;
};

struct LiveTex {
    int action = -1;
    bool font = false;
    uint32_t gen = 0;
    int style = -1;
    std::vector<uint8_t> original;
};

std::mutex g_mu;
std::vector<CatalogIcon> g_catalog;
std::unordered_map<uint64_t, int> g_tiled;
std::unordered_map<uint64_t, int> g_decoded;
std::string g_catalog_dir;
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

void put_px(std::vector<uint8_t>& rgba, int size, int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (x < 0 || y < 0 || x >= size || y >= size) return;
    uint8_t* p = rgba.data() + ((size_t)y * size + x) * 4;
    p[0] = r;
    p[1] = g;
    p[2] = b;
    p[3] = a;
}

void fill_circle(std::vector<uint8_t>& rgba, int size, float cx, float cy, float rad, uint8_t r, uint8_t g, uint8_t b) {
    const int x0 = std::max(0, (int)std::floor(cx - rad - 1));
    const int y0 = std::max(0, (int)std::floor(cy - rad - 1));
    const int x1 = std::min(size - 1, (int)std::ceil(cx + rad + 1));
    const int y1 = std::min(size - 1, (int)std::ceil(cy + rad + 1));
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            const float dx = (x + 0.5f) - cx;
            const float dy = (y + 0.5f) - cy;
            const float d = std::sqrt(dx * dx + dy * dy);
            if (d <= rad - 0.6f) put_px(rgba, size, x, y, r, g, b, 255);
            else if (d < rad + 0.6f) {
                const float a = std::clamp(rad + 0.6f - d, 0.f, 1.f);
                put_px(rgba, size, x, y, r, g, b, (uint8_t)(a * 255));
            }
        }
    }
}

void fill_round_rect(std::vector<uint8_t>& rgba, int size, int x0, int y0, int x1, int y1, int rad, uint8_t r, uint8_t g,
                     uint8_t b) {
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            int dx = 0, dy = 0;
            if (x < x0 + rad) dx = x0 + rad - x;
            else if (x > x1 - rad) dx = x - (x1 - rad);
            if (y < y0 + rad) dy = y0 + rad - y;
            else if (y > y1 - rad) dy = y - (y1 - rad);
            if (dx * dx + dy * dy <= rad * rad) put_px(rgba, size, x, y, r, g, b, 255);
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

void draw_char(std::vector<uint8_t>& rgba, int size, int x, int y, char ch, int scale, uint8_t r, uint8_t g, uint8_t b) {
    const uint8_t* bits = glyph_bits(ch);
    if (!bits) return;
    for (int row = 0; row < 7; row++) {
        for (int col = 0; col < 5; col++) {
            if (!(bits[row] & (0x10 >> col))) continue;
            for (int sy = 0; sy < scale; sy++)
                for (int sx = 0; sx < scale; sx++) put_px(rgba, size, x + col * scale + sx, y + row * scale + sy, r, g, b, 255);
        }
    }
}

void draw_text(std::vector<uint8_t>& rgba, int size, const std::string& text, uint8_t r, uint8_t g, uint8_t b) {
    if (text.empty()) return;
    int scale = text.size() <= 2 ? 3 : (text.size() <= 4 ? 2 : 1);
    const int gw = 5 * scale;
    const int gap = scale;
    const int tw = (int)text.size() * gw + ((int)text.size() - 1) * gap;
    const int th = 7 * scale;
    int x = (size - tw) / 2;
    const int y = (size - th) / 2;
    for (char ch : text) {
        if (ch == ' ') {
            x += gw + gap;
            continue;
        }
        draw_char(rgba, size, x, y, ch, scale, r, g, b);
        x += gw + gap;
    }
}

void draw_cross(std::vector<uint8_t>& rgba, int size, uint8_t r, uint8_t g, uint8_t b) {
    const int c = size / 2;
    for (int i = -8; i <= 8; i++) {
        for (int t = -2; t <= 2; t++) {
            put_px(rgba, size, c + i, c + i + t, r, g, b, 255);
            put_px(rgba, size, c + i, c - i + t, r, g, b, 255);
        }
    }
}

void draw_square(std::vector<uint8_t>& rgba, int size, uint8_t r, uint8_t g, uint8_t b) {
    const int c = size / 2;
    for (int y = c - 8; y <= c + 8; y++)
        for (int x = c - 8; x <= c + 8; x++)
            if (x == c - 8 || x == c + 8 || y == c - 8 || y == c + 8) put_px(rgba, size, x, y, r, g, b, 255);
}

void draw_triangle(std::vector<uint8_t>& rgba, int size, uint8_t r, uint8_t g, uint8_t b) {
    const int c = size / 2;
    for (int y = 0; y <= 14; y++) {
        const int half = y / 2;
        for (int x = -half; x <= half; x++) put_px(rgba, size, c + x, c - 8 + y, r, g, b, 255);
    }
}

void draw_circle_outline(std::vector<uint8_t>& rgba, int size, uint8_t r, uint8_t g, uint8_t b) {
    const float c = size / 2.f;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            const float dx = (x + 0.5f) - c;
            const float dy = (y + 0.5f) - c;
            const float d = std::sqrt(dx * dx + dy * dy);
            if (d >= 6.5f && d <= 9.5f) put_px(rgba, size, x, y, r, g, b, 255);
        }
    }
}

std::string compact_key(int code) {
    switch (code) {
    case kVK_Space: return "Spc";
    case kVK_Return: return "Ent";
    case kVK_Tab: return "Tab";
    case kVK_Escape: return "Esc";
    case kVK_Shift: return "Sh";
    case kVK_RightShift: return "Sh";
    case kVK_Control: return "Ctl";
    case kVK_RightControl: return "Ctl";
    case kVK_Option: return "Alt";
    case kVK_RightOption: return "Alt";
    case kVK_UpArrow: return "Up";
    case kVK_DownArrow: return "Dn";
    case kVK_LeftArrow: return "Lt";
    case kVK_RightArrow: return "Rt";
    default: break;
    }
    std::string label = input_map::key_id(code);
    if (label.size() == 1) return label;
    if (label.size() > 4) label.resize(4);
    return label;
}

uint32_t xbox_face_color(int pad) {
    switch (pad) {
    case input_map::kPadA: return 0x58BE36FFu;
    case input_map::kPadB: return 0xE34B49FFu;
    case input_map::kPadX: return 0x3B91E5FFu;
    case input_map::kPadY: return 0xEBC52EFFu;
    default: return 0x2A2A2AFFu;
    }
}

void unpack_rgba(uint32_t c, uint8_t& r, uint8_t& g, uint8_t& b) {
    r = (uint8_t)(c >> 24);
    g = (uint8_t)(c >> 16);
    b = (uint8_t)(c >> 8);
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
    if (input_map::pad_prompt() == input_map::PadPrompt::kKeyboard) {
        int key = m.keys[action][0];
        if (key == input_map::kNoKey) key = m.keys[action][1];
        if (key == input_map::kNoKey) return "";
        return compact_key(key);
    }
    const int pad = m.pad[action];
    if (pad <= 0) return "";
    return input_map::pad_short_label(pad);
}

void paint_prompt(int action, int size, std::vector<uint8_t>& rgba) {
    rgba.assign((size_t)size * size * 4, 0);
    const std::string text = prompt_text(action);
    const input_map::PadPrompt style = input_map::pad_prompt();
    const input_map::Mapping m = input_map::current();
    const int pad = (action >= 0 && action < input_map::kActionCount) ? m.pad[action] : input_map::kPadNone;
    uint8_t r = 40, g = 40, b = 40;
    if (style == input_map::PadPrompt::kXbox && pad >= input_map::kPadA && pad <= input_map::kPadY)
        unpack_rgba(xbox_face_color(pad), r, g, b);
    else if (style == input_map::PadPrompt::kPlayStation)
        unpack_rgba(0x2C2C34FFu, r, g, b);
    else if (style == input_map::PadPrompt::kKeyboard)
        unpack_rgba(0x3A3A3AFFu, r, g, b);
    if (style == input_map::PadPrompt::kKeyboard || (pad < input_map::kPadA || pad > input_map::kPadY)) {
        fill_round_rect(rgba, size, 3, 8, size - 4, size - 9, 6, r, g, b);
        draw_text(rgba, size, text.empty() ? "?" : text, 255, 255, 255);
        return;
    }
    fill_circle(rgba, size, size / 2.f, size / 2.f, size / 2.f - 2.f, r, g, b);
    if (style == input_map::PadPrompt::kPlayStation) {
        if (pad == input_map::kPadA) draw_cross(rgba, size, 120, 180, 255);
        else if (pad == input_map::kPadB) draw_circle_outline(rgba, size, 240, 90, 90);
        else if (pad == input_map::kPadX) draw_square(rgba, size, 230, 120, 200);
        else if (pad == input_map::kPadY) draw_triangle(rgba, size, 80, 200, 140);
        else draw_text(rgba, size, text, 255, 255, 255);
        return;
    }
    draw_text(rgba, size, text, 255, 255, 255);
}

bool load_catalog(const std::string& game_dir) {
    std::lock_guard<std::mutex> lk(g_mu);
    if (game_dir.empty()) return false;
    if (g_catalog_dir == game_dir && !g_catalog.empty()) return true;
    g_catalog.clear();
    g_tiled.clear();
    g_decoded.clear();
    g_catalog_dir = game_dir;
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

void blit_rgba(std::vector<uint8_t>& dst, int dw, int dh, int dx, int dy, const std::vector<uint8_t>& src, int sw, int sh) {
    for (int y = 0; y < sh; y++) {
        const int py = dy + y;
        if (py < 0 || py >= dh) continue;
        for (int x = 0; x < sw; x++) {
            const int px = dx + x;
            if (px < 0 || px >= dw) continue;
            const uint8_t* s = src.data() + ((size_t)y * sw + x) * 4;
            if (s[3] < 16) continue;
            std::memcpy(dst.data() + ((size_t)py * dw + px) * 4, s, 4);
        }
    }
}

bool rewrite_icon(GX2::GX2Texture* tex, uint8_t* image, int action) {
    LatteAddrLib::AddrSurfaceInfo_OUT info{};
    uint32_t bpp = 0, block = 0;
    if (!guest_surface(tex, info, bpp, block) || block != 16) return false;
    std::vector<uint8_t> art, blocks, linear;
    paint_prompt(action, kGlyphSize, art);
    encode_bc3(art, kGlyphSize, kGlyphSize, blocks);
    const uint32_t bw = (tex->surface.width + 3) / 4, bh = (tex->surface.height + 3) / 4;
    linear.assign((size_t)bw * bh * 16, 0);
    const uint32_t src_bw = (kGlyphSize + 3) / 4;
    for (uint32_t y = 0; y < bh && y < (kGlyphSize + 3) / 4; y++)
        std::memcpy(linear.data() + (size_t)y * bw * 16, blocks.data() + (size_t)y * src_bw * 16,
                    std::min(bw, src_bw) * 16);
    return retile_blocks(image, tex->surface.imageSize, linear, tex->surface.width, tex->surface.height, bpp, block, info.pitch,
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
    for (const FontGlyph& g : kFontGlyphs) {
        std::vector<uint8_t> art;
        paint_prompt(g.action, kGlyphSize, art);
        const int col = g.glyph % 9;
        const int row = g.glyph / 9;
        const int x = 1 + col * 52;
        const int y = row * 62;
        for (int py = 0; py < 61; py++) {
            for (int px = 0; px < 51; px++) {
                const int dx = x + px, dy = y + py;
                if (dx < 0 || dy < 0 || dx >= (int)tex->surface.width || dy >= (int)tex->surface.height) continue;
                uint8_t* p = linear.data() + ((size_t)dy * tex->surface.width + dx) * 4;
                p[0] = p[1] = p[2] = p[3] = 0;
            }
        }
        blit_rgba(linear, (int)tex->surface.width, (int)tex->surface.height, x, y, art, kGlyphSize, kGlyphSize);
    }
    return retile_blocks(image, tex->surface.imageSize, linear, tex->surface.width, tex->surface.height, bpp, block, info.pitch,
                         info.height, info.hwTileMode, tex->surface.swizzle);
}

void invalidate_image(uint32_t addr, uint32_t size) {
    if (render::g_backend) render::invalidate(2, addr, size);
}

}  // namespace

void on_texture(uint32_t tex_addr) {
    if (!tex_addr) return;
    auto* tex = (GX2::GX2Texture*)mem::ptr(tex_addr);
    if (!tex || !tex->surface.imagePtr || tex->surface.imageSize < 64 || tex->surface.imageSize >= 0x10000000) return;
    if (config::game_dir.empty()) return;
    load_catalog(config::game_dir);

    const uint32_t w = tex->surface.width, h = tex->surface.height;
    const uint32_t fmt = (uint32_t)tex->surface.format.value() & 0x3F;
    const bool icon = w == 50 && h == 50 && fmt == kBc3;
    const bool font = w == kFontW && h == kFontH && fmt == kRgba8;
    if (!icon && !font) return;

    uint8_t* image = mem::ptr(tex->surface.imagePtr);
    const uint32_t gen = input_map::generation();
    const int style = (int)input_map::pad_prompt();
    LiveTex* live = nullptr;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        auto it = g_live.find(tex->surface.imagePtr);
        if (it != g_live.end()) live = &it->second;
    }
    if (!live) {
        LiveTex created;
        created.font = font;
        if (icon) {
            created.action = identify_icon(tex, image);
            if (created.action < 0) return;
        }
        created.original.assign(image, image + tex->surface.imageSize);
        std::lock_guard<std::mutex> lk(g_mu);
        live = &g_live[tex->surface.imagePtr];
        *live = std::move(created);
    }
    if (live->gen == gen && live->style == style) return;
    if (!live->original.empty() && live->original.size() == tex->surface.imageSize)
        std::memcpy(image, live->original.data(), live->original.size());
    const bool ok = live->font ? rewrite_font(tex, image) : rewrite_icon(tex, image, live->action);
    if (!ok) return;
    live->gen = gen;
    live->style = style;
    invalidate_image(tex->surface.imagePtr, tex->surface.imageSize);
}

#else
void on_texture(uint32_t) {}
#endif

}
