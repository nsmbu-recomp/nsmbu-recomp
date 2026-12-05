

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "core/env.h"
#include "text/rtl_text.h"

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

using rtl::Form;

namespace {

bool full_font(uint32_t cp) { return cp != 0x064E; }

bool small_font(uint32_t cp) {
    if (cp >= 0xFEF5 && cp <= 0xFEFC) return false;
    if (cp >= 0x064B && cp <= 0x0652) return false;
    return true;
}

std::vector<uint32_t> V(std::initializer_list<uint32_t> l) { return l; }

std::u16string visual(const std::u16string& s, const rtl::HasGlyph& has = full_font) {
    const rtl::Plan p = rtl::plan((const uint16_t*)s.data(), s.size(), has);
    std::u16string out;
    std::vector<size_t> line;
    auto flush = [&] {
        std::vector<uint8_t> lv;
        std::vector<bool> ws;
        for (size_t i : line) {
            lv.push_back(p.level[i]);
            ws.push_back(p.ws[i]);
        }
        for (size_t k : rtl::visual_order(lv, ws, p.rtl ? 1 : 0)) {
            const size_t i = line[k];
            if (s[i] == 0x0E) out += u"[" + std::u16string(1, (char16_t)('0' + s[i + 2])) + u"]";
            else out += (char16_t)p.code[i];
        }
        line.clear();
    };
    for (size_t i = 0; i < s.size();) {
        if (s[i] == 0x0E) {
            if (s[i + 1] == 3) line.push_back(i);
            i += 4 + s[i + 3] / 2;
            continue;
        }
        if (s[i] == 0x0F) {
            i += 3;
            continue;
        }
        if (s[i] == u'\n') {
            flush();
            out += u'\n';
        } else if (!p.skip[i]) {
            line.push_back(i);
        }
        i++;
    }
    flush();
    return out;
}

void forms() {
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());
    assert(rtl::joining_type(0x0628) == rtl::Joining::Dual);
    assert(rtl::joining_type(0x0627) == rtl::Joining::Right);
    assert(rtl::joining_type(0x0621) == rtl::Joining::None);
    assert(rtl::joining_type(0x064E) == rtl::Joining::Transparent);
    assert(rtl::joining_type(0x0640) == rtl::Joining::Causing);
    setenv(env::ODIN.name(), "1", 1);
    g_logs.clear();
    assert(rtl::joining_type(0x0628) == rtl::Joining::Dual);
    assert(rtl::joining_type(0x0627) == rtl::Joining::Right);
    assert(rtl::joining_type(0x0621) == rtl::Joining::None);
    assert(rtl::joining_type(0x064E) == rtl::Joining::Transparent);
    assert(rtl::joining_type(0x0640) == rtl::Joining::Causing);
    assert(rtl::joining_type(0x06CC) == rtl::Joining::Dual);
    assert(rtl::joining_type(0x0041) == rtl::Joining::None);
    assert(g_logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert(rtl::joining_type(0x0628) == rtl::Joining::Dual);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    assert(rtl::presentation_form(0x0628, Form::Isolated) == 0xFE8F);
    assert(rtl::presentation_form(0x0628, Form::Medial) == 0xFE92);
    assert(rtl::presentation_form(0x0627, Form::Final) == 0xFE8E);
    assert(rtl::presentation_form(0x0627, Form::Initial) == 0);
    assert(rtl::presentation_form(0x064A, Form::Medial) == 0xFEF4);
    assert(rtl::presentation_form(0x0649, Form::Medial) == 0xFBE9);
    assert(rtl::presentation_form(0x0671, Form::Final) == 0xFB51);
    assert(rtl::presentation_form(0x06CC, Form::Initial) == 0xFBFE);
    setenv(env::ODIN.name(), "1", 1);
    g_logs.clear();
    assert(rtl::presentation_form(0x0628, Form::Isolated) == 0xFE8F);
    assert(rtl::presentation_form(0x0628, Form::Medial) == 0xFE92);
    assert(rtl::presentation_form(0x0627, Form::Final) == 0xFE8E);
    assert(rtl::presentation_form(0x0627, Form::Initial) == 0);
    assert(rtl::presentation_form(0x064A, Form::Medial) == 0xFEF4);
    assert(rtl::presentation_form(0x0649, Form::Medial) == 0xFBE9);
    assert(rtl::presentation_form(0x0671, Form::Final) == 0xFB51);
    assert(rtl::presentation_form(0x06CC, Form::Initial) == 0xFBFE);
    assert(g_logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert(rtl::presentation_form(0x0628, Form::Isolated) == 0xFE8F);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    assert(rtl::lam_alef(0x0627, true) == 0xFEFC && rtl::lam_alef(0x0622, false) == 0xFEF5 && !rtl::lam_alef(0x0628, false));
    setenv(env::ODIN.name(), "1", 1);
    g_logs.clear();
    assert(rtl::lam_alef(0x0627, true) == 0xFEFC);
    assert(rtl::lam_alef(0x0622, false) == 0xFEF5);
    assert(rtl::lam_alef(0x0623, true) == 0xFEF8);
    assert(rtl::lam_alef(0x0625, false) == 0xFEF9);
    assert(rtl::lam_alef(0x0628, false) == 0);
    assert(g_logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert(rtl::lam_alef(0x0627, true) == 0xFEFC);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
}

void shaping() {

    assert(rtl::shape(u"بيت", full_font) == V({0xFE91, 0xFEF4, 0xFE96}));

    assert(rtl::shape(u"دب", full_font) == V({0xFEA9, 0xFE8F}));

    assert(rtl::shape(u"سلام", full_font) == V({0xFEB3, 0xFEFC, 0xFEE1}));

    assert(rtl::shape(u"سلام", small_font) == V({0xFEB3, 0xFEE0, 0xFE8E, 0xFEE1}));

    assert(rtl::shape(u"لا", full_font) == V({0xFEFB}));

    assert(rtl::shape(u"بَت", small_font) == V({0xFE91, 0xFE96}));
    assert(rtl::shape(u"بِت", full_font) == V({0xFE91, 0x0650, 0xFE96}));

    assert(rtl::shape(u"ب ب", full_font) == V({0xFE8F, ' ', 0xFE8F}));
    assert(rtl::shape(u"ب1ب", full_font) == V({0xFE8F, '1', 0xFE8F}));

    assert(rtl::shape(u"بـب", full_font) == V({0xFE91, 0x0640, 0xFE90}));

    auto no_medial = [](uint32_t cp) { return cp != 0xFE92; };
    assert(rtl::shape(u"ببب", no_medial) == V({0xFE91, 0xFE90, 0xFE90}));
    auto none = [](uint32_t cp) { return cp < 0xFB00; };
    assert(rtl::shape(u"بب", none) == V({0x0628, 0x0628}));

    assert(rtl::shape(u"שלום", full_font) == V({0x05E9, 0x05DC, 0x05D5, 0x05DD}));

    setenv(env::ODIN.name(), "1", 1);
    g_logs.clear();
    assert(rtl::shape(u"بيت", full_font) == V({0xFE91, 0xFEF4, 0xFE96}));
    assert(rtl::shape(u"سلام", small_font) == V({0xFEB3, 0xFEE0, 0xFE8E, 0xFEE1}));
    assert(rtl::shape(u"لا", full_font) == V({0xFEFB}));
    assert(rtl::shape(u"بب", none) == V({0x0628, 0x0628}));
    assert(g_logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert(rtl::shape(u"بيت", full_font) == V({0xFE91, 0xFEF4, 0xFE96}));
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
}

void bidi() {

    const std::u16string A = u"א", B = u"ב", G = u"ג", D = u"ד", H = u"ה";

    assert(visual(A + B + u" " + G + D) == D + G + u" " + B + A);

    assert(visual(A + B + u" 123 " + G + D) == D + G + u" 123 " + B + A);
    assert(visual(A + u" 1,234.5 " + B) == B + u" 1,234.5 " + A);
    assert(visual(A + u" 50% " + B) == B + u" 50% " + A);

    assert(visual(A + B + u" Mario " + G) == G + u" Mario " + B + A);
    assert(visual(A + u" Mario Hero " + B) == B + u" Mario Hero " + A);

    assert(visual(u"Mario " + A + B) == B + A + u" Mario");

    assert(visual(A + u"(" + B + u")") == u"(" + B + u")" + A);

    assert(visual(u"\uE0A0 " + A + B + u" \uE0A1") == u"\uE0A0 " + B + A + u" \uE0A1");

    assert(visual(A + B + u"!") == u"!" + B + A);

    assert(visual(A + B + u"\n" + G + D) == B + A + u"\n" + D + G);

    std::u16string icon = u"\x0E\x03\x05";
    icon += (char16_t)2;
    icon += u"\x01";
    assert(visual(A + B + u" " + icon + u" " + G) == G + u" [5] " + B + A);

    std::u16string colour = u"\x0E";
    colour += u'\0';
    colour += u"\x03";
    colour += (char16_t)4;
    colour += u"\xFFFF\xFFFF";
    std::u16string end_tag = u"\x0F";
    end_tag += u'\0';
    end_tag += u"\x03";
    assert(visual(A + colour + B + end_tag + u" " + G) == G + u" " + B + A);

    assert(visual(u"بت 12", small_font) == u"12 ﺖﺑ");

    {
        std::vector<uint8_t> lv = {1, 1, 1};
        assert((rtl::visual_order(lv, {false, false, true}, 1) == std::vector<size_t>{2, 1, 0}));
        lv = {2, 2, 1};
        assert((rtl::visual_order(lv, {false, false, true}, 1) == std::vector<size_t>{2, 0, 1}));
        setenv(env::ODIN.name(), "1", 1);
        g_logs.clear();
        lv = {1, 1, 1};
        assert((rtl::visual_order(lv, {false, false, true}, 1) == std::vector<size_t>{2, 1, 0}));
        lv = {2, 2, 1};
        assert((rtl::visual_order(lv, {false, false, true}, 1) == std::vector<size_t>{2, 0, 1}));
        assert(g_logs.empty());
        unsetenv(env::ODIN.name());
        setenv(env::ODIN_ONLY.name(), "1", 1);
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        lv = {1, 1, 1};
        assert((rtl::visual_order(lv, {false, false, true}, 1) == std::vector<size_t>{2, 1, 0}));
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        unsetenv(env::ODIN_ONLY.name());
    }

    setenv(env::ODIN.name(), "1", 1);
    g_logs.clear();
    assert(visual(A + B + u" " + G + D) == D + G + u" " + B + A);
    assert(visual(u"بت 12", small_font) == u"12 ﺖﺑ");
    assert(g_logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert(visual(A + B + u" " + G + D) == D + G + u" " + B + A);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());

    assert(rtl::mirror('(') == ')' && rtl::mirror(')') == '(' && rtl::mirror('<') == '>' && rtl::mirror('A') == 'A');
    assert(rtl::mirror(0xAB) == 0xBB && rtl::mirror(0xE0A0) == 0xE0A1 && rtl::mirror(0xFF08) == 0xFF09);
    setenv(env::ODIN.name(), "1", 1);
    g_logs.clear();
    assert(rtl::mirror('(') == ')' && rtl::mirror('[') == ']' && rtl::mirror(0x3008) == 0x3009 && rtl::mirror('A') == 'A');
    assert(g_logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert(rtl::mirror('(') == ')');
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());

    {
        const std::u16string s = u"Hello (world) 12";
        const rtl::Plan p = rtl::plan((const uint16_t*)s.data(), s.size(), full_font);
        assert(!p.rtl);
        for (size_t i = 0; i < s.size(); i++) assert(p.code[i] == s[i] && !p.skip[i]);
    }

    {
        using rtl::Bidi;
        assert((rtl::resolve_levels({Bidi::R, Bidi::WS, Bidi::L, Bidi::WS, Bidi::R}, 1) ==
                std::vector<uint8_t>{1, 1, 2, 1, 1}));
        assert((rtl::resolve_levels({Bidi::AL, Bidi::EN, Bidi::CS, Bidi::EN}, 1) == std::vector<uint8_t>{1, 2, 2, 2}));
        assert((rtl::resolve_levels({Bidi::L, Bidi::WS, Bidi::R}, 0) == std::vector<uint8_t>{0, 0, 1}));
        setenv(env::ODIN.name(), "1", 1);
        g_logs.clear();
        assert((rtl::resolve_levels({Bidi::R, Bidi::WS, Bidi::L, Bidi::WS, Bidi::R}, 1) ==
                std::vector<uint8_t>{1, 1, 2, 1, 1}));
        assert((rtl::resolve_levels({Bidi::AL, Bidi::EN, Bidi::CS, Bidi::EN}, 1) == std::vector<uint8_t>{1, 2, 2, 2}));
        assert((rtl::resolve_levels({Bidi::L, Bidi::WS, Bidi::R}, 0) == std::vector<uint8_t>{0, 0, 1}));
        assert(g_logs.empty());
        unsetenv(env::ODIN.name());
        setenv(env::ODIN_ONLY.name(), "1", 1);
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        assert((rtl::resolve_levels({Bidi::R, Bidi::WS, Bidi::L, Bidi::WS, Bidi::R}, 1) ==
                std::vector<uint8_t>{1, 1, 2, 1, 1}));
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        unsetenv(env::ODIN_ONLY.name());
        assert(rtl::bidi_class(0xE081) == Bidi::ON && rtl::bidi_class(0x0627) == Bidi::AL && rtl::bidi_class(0x05D0) == Bidi::R);
        setenv(env::ODIN.name(), "1", 1);
        g_logs.clear();
        assert(rtl::bidi_class(0xE081) == Bidi::ON);
        assert(rtl::bidi_class(0x0627) == Bidi::AL);
        assert(rtl::bidi_class(0x05D0) == Bidi::R);
        assert(rtl::bidi_class('A') == Bidi::L);
        assert(rtl::bidi_class('5') == Bidi::EN);
        assert(rtl::bidi_class('\n') == Bidi::B);
        assert(rtl::bidi_class(' ') == Bidi::WS);
        assert(rtl::bidi_class('+') == Bidi::ES);
        assert(rtl::bidi_class(0x064E) == Bidi::NSM);
        assert(g_logs.empty());
        unsetenv(env::ODIN.name());
        setenv(env::ODIN_ONLY.name(), "1", 1);
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        assert(rtl::bidi_class(0x0627) == Bidi::AL);
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        unsetenv(env::ODIN_ONLY.name());
    }
}

void positions() {

    std::vector<rtl::Glyph> g = {{0, 10, 1, false}, {11, 20, 1, false}, {32, 30, 1, false}};
    std::vector<float> x = rtl::reorder_line(g, 1);
    assert(x[2] == 0 && x[1] == 31 && x[0] == 52);

    g = {{0, 10, 1, false}, {10, 5, 2, false}, {15, 5, 2, false}, {20, 10, 1, false}};
    x = rtl::reorder_line(g, 1);
    assert(x[3] == 0 && x[1] == 10 && x[2] == 15 && x[0] == 20);

    g = {{100, 10, 1, false}, {110, 10, 1, false}};
    x = rtl::reorder_line(g, 1);
    assert(x[1] == 100 && x[0] == 110);

    setenv(env::ODIN.name(), "1", 1);
    g_logs.clear();
    g = {{0, 10, 1, false}, {11, 20, 1, false}, {32, 30, 1, false}};
    x = rtl::reorder_line(g, 1);
    assert(x[2] == 0 && x[1] == 31 && x[0] == 52);
    g = {{0, 10, 1, false}, {10, 5, 2, false}, {15, 5, 2, false}, {20, 10, 1, false}};
    x = rtl::reorder_line(g, 1);
    assert(x[3] == 0 && x[1] == 10 && x[2] == 15 && x[0] == 20);
    g = {{100, 10, 1, false}, {110, 10, 1, false}};
    x = rtl::reorder_line(g, 1);
    assert(x[1] == 100 && x[0] == 110);
    assert(g_logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    g = {{0, 10, 1, false}, {11, 20, 1, false}, {32, 30, 1, false}};
    x = rtl::reorder_line(g, 1);
    assert(x[2] == 0 && x[1] == 31 && x[0] == 52);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
}

}

int main() {
    forms();
    shaping();
    bidi();
    positions();
    puts("rtl_text_test: Arabic forms, shaping with full and partial fonts, bidi order, line positions passed");
}
