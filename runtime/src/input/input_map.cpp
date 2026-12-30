
#include "input/input_map.h"

#include "platform/keycodes.h"
#include "platform/host.h"
#include <sys/stat.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>

#include "core/env.h"
namespace input_map {

namespace {
struct ActionInfo { const char* id; const char* label; uint32_t bit; };
const ActionInfo kActions[kActionCount] = {
    {"A", "Jump", input::kA}, {"B", "Back", input::kB},
    {"X", "Run", input::kX}, {"Y", "Second run", input::kY},
    {"L", "Spin (L)", input::kL}, {"R", "Spin (R)", input::kR},
    {"ZL", "Spin (ZL)", input::kZL}, {"ZR", "Spin (ZR)", input::kZR},
    {"Plus", "Pause", input::kPlus}, {"Minus", "Bubble, zoom out", input::kMinus},
    {"Home", "Settings", input::kHome},
    {"DpadUp", "Climb (D-pad)", input::kUp}, {"DpadDown", "Crouch (D-pad)", input::kDown},
    {"DpadLeft", "Walk left (D-pad)", input::kLeft}, {"DpadRight", "Walk right (D-pad)", input::kRight},
    {"LeftStickClick", "Click left stick", input::kStickL}, {"RightStickClick", "Settings (right stick)", input::kStickR},
    {"LeftStickUp", "Climb", 0}, {"LeftStickDown", "Crouch", 0},
    {"LeftStickLeft", "Walk left", 0}, {"LeftStickRight", "Walk right", 0},
    {"RightStickUp", "Right stick up", 0}, {"RightStickDown", "Right stick down", 0},
    {"RightStickLeft", "Right stick left", 0}, {"RightStickRight", "Right stick right", 0},
    {"Screenshot", "Screenshot", 0},
};

struct PadInfo { const char* id; };
const PadInfo kPads[kPadCount] = {
    {""},
    {"A"}, {"B"}, {"X"}, {"Y"},
    {"LeftShoulder"}, {"RightShoulder"}, {"LeftTrigger"}, {"RightTrigger"},
    {"Menu"}, {"Options"}, {"Home"},
    {"LeftStickButton"}, {"RightStickButton"},
    {"DpadUp"}, {"DpadDown"}, {"DpadLeft"}, {"DpadRight"},
    {"LeftStickUp"}, {"LeftStickDown"},
    {"LeftStickLeft"}, {"LeftStickRight"},
    {"RightStickUp"}, {"RightStickDown"},
    {"RightStickLeft"}, {"RightStickRight"},
};

const char* const kPadLabelNintendo[kPadCount] = {
    "",
    "B", "A", "Y", "X",
    "L", "R", "ZL", "ZR",
    "+", "-", "Home",
    "Left stick click", "Right stick click",
    "D-pad ↑", "D-pad ↓", "D-pad ←", "D-pad →",
    "Left stick ↑", "Left stick ↓",
    "Left stick ←", "Left stick →",
    "Right stick ↑", "Right stick ↓",
    "Right stick ←", "Right stick →",
};

const char* const kPadLabelXbox[kPadCount] = {
    "",
    "A", "B", "X", "Y",
    "LB", "RB", "LT", "RT",
    "Start", "Back", "Guide",
    "Left stick click", "Right stick click",
    "D-pad ↑", "D-pad ↓", "D-pad ←", "D-pad →",
    "Left stick ↑", "Left stick ↓",
    "Left stick ←", "Left stick →",
    "Right stick ↑", "Right stick ↓",
    "Right stick ←", "Right stick →",
};

const char* const kPadLabelPlayStation[kPadCount] = {
    "",
    "Cross", "Circle", "Square", "Triangle",
    "L1", "R1", "L2", "R2",
    "Options", "Share", "PS",
    "L3", "R3",
    "D-pad ↑", "D-pad ↓", "D-pad ←", "D-pad →",
    "Left stick ↑", "Left stick ↓",
    "Left stick ←", "Left stick →",
    "Right stick ↑", "Right stick ↓",
    "Right stick ←", "Right stick →",
};

const char* const kPadShortNintendo[kPadCount] = {
    "", "B", "A", "Y", "X", "L", "R", "ZL", "ZR", "+", "-", "Home", "LS", "RS",
    "D-pad ↑", "D-pad ↓", "D-pad ←", "D-pad →", "LS ↑", "LS ↓", "LS ←", "LS →", "RS ↑", "RS ↓", "RS ←", "RS →",
};

const char* const kPadShortXbox[kPadCount] = {
    "", "A", "B", "X", "Y", "LB", "RB", "LT", "RT", "Start", "Back", "Guide", "LS", "RS",
    "D-pad ↑", "D-pad ↓", "D-pad ←", "D-pad →", "LS ↑", "LS ↓", "LS ←", "LS →", "RS ↑", "RS ↓", "RS ←", "RS →",
};

const char* const kPadShortPlayStation[kPadCount] = {
    "", "Cross", "Circle", "Square", "Triangle", "L1", "R1", "L2", "R2", "Options", "Share", "PS", "L3", "R3",
    "D-pad ↑", "D-pad ↓", "D-pad ←", "D-pad →", "LS ↑", "LS ↓", "LS ←", "LS →", "RS ↑", "RS ↓", "RS ←", "RS →",
};

std::atomic<int> g_pad_prompt{static_cast<int>(PadPrompt::kAuto)};
std::atomic<int> g_pad_glyph{static_cast<int>(PadPrompt::kNintendo)};
std::atomic<int> g_detected_prompt{static_cast<int>(PadPrompt::kKeyboard)};
std::atomic<uint32_t> g_gen{1};

bool resolved_prompt(PadPrompt p) {
    return p == PadPrompt::kNintendo || p == PadPrompt::kXbox || p == PadPrompt::kPlayStation ||
           p == PadPrompt::kKeyboard;
}

const char* const* labels_for(PadPrompt prompt) {
    if (prompt == PadPrompt::kPlayStation) return kPadLabelPlayStation;
    if (prompt == PadPrompt::kXbox) return kPadLabelXbox;
    return kPadLabelNintendo;
}

const char* const* shorts_for(PadPrompt prompt) {
    if (prompt == PadPrompt::kPlayStation) return kPadShortPlayStation;
    if (prompt == PadPrompt::kXbox) return kPadShortXbox;
    return kPadShortNintendo;
}

const char* const* pad_labels() { return labels_for(pad_prompt()); }

const char* const* pad_shorts() { return shorts_for(pad_prompt()); }

struct KeyInfo { int code; const char* id; const char* label; };
const KeyInfo kKeys[] = {
    {kVK_ANSI_A, "A", "A"}, {kVK_ANSI_B, "B", "B"}, {kVK_ANSI_C, "C", "C"}, {kVK_ANSI_D, "D", "D"},
    {kVK_ANSI_E, "E", "E"}, {kVK_ANSI_F, "F", "F"}, {kVK_ANSI_G, "G", "G"}, {kVK_ANSI_H, "H", "H"},
    {kVK_ANSI_I, "I", "I"}, {kVK_ANSI_J, "J", "J"}, {kVK_ANSI_K, "K", "K"}, {kVK_ANSI_L, "L", "L"},
    {kVK_ANSI_M, "M", "M"}, {kVK_ANSI_N, "N", "N"}, {kVK_ANSI_O, "O", "O"}, {kVK_ANSI_P, "P", "P"},
    {kVK_ANSI_Q, "Q", "Q"}, {kVK_ANSI_R, "R", "R"}, {kVK_ANSI_S, "S", "S"}, {kVK_ANSI_T, "T", "T"},
    {kVK_ANSI_U, "U", "U"}, {kVK_ANSI_V, "V", "V"}, {kVK_ANSI_W, "W", "W"}, {kVK_ANSI_X, "X", "X"},
    {kVK_ANSI_Y, "Y", "Y"}, {kVK_ANSI_Z, "Z", "Z"},
    {kVK_ANSI_0, "0", "0"}, {kVK_ANSI_1, "1", "1"}, {kVK_ANSI_2, "2", "2"}, {kVK_ANSI_3, "3", "3"},
    {kVK_ANSI_4, "4", "4"}, {kVK_ANSI_5, "5", "5"}, {kVK_ANSI_6, "6", "6"}, {kVK_ANSI_7, "7", "7"},
    {kVK_ANSI_8, "8", "8"}, {kVK_ANSI_9, "9", "9"},
    {kVK_ANSI_Minus, "Minus", "-"}, {kVK_ANSI_Equal, "Equal", "="}, {kVK_ANSI_LeftBracket, "LeftBracket", "["},
    {kVK_ANSI_RightBracket, "RightBracket", "]"}, {kVK_ANSI_Backslash, "Backslash", "\\"},
    {kVK_ANSI_Semicolon, "Semicolon", ";"}, {kVK_ANSI_Quote, "Quote", "'"}, {kVK_ANSI_Comma, "Comma", ","},
    {kVK_ANSI_Period, "Period", "."}, {kVK_ANSI_Slash, "Slash", "/"}, {kVK_ANSI_Grave, "Grave", "`"},
    {kVK_ISO_Section, "Section", "§"},
    {kVK_Space, "Space", "Space"}, {kVK_Return, "Return", "Return"}, {kVK_Tab, "Tab", "Tab"},
    {kVK_Delete, "Backspace", "Delete ⌫"}, {kVK_ForwardDelete, "ForwardDelete", "Forward Delete ⌦"},
    {kVK_Escape, "Escape", "Esc"},
    {kVK_Shift, "LeftShift", "Left Shift"}, {kVK_RightShift, "RightShift", "Right Shift"},
    {kVK_Control, "LeftControl", "Left Control"}, {kVK_RightControl, "RightControl", "Right Control"},
    {kVK_Option, "LeftOption", "Left Option"}, {kVK_RightOption, "RightOption", "Right Option"},
    {kVK_CapsLock, "CapsLock", "Caps Lock"},
    {kVK_UpArrow, "Up", "↑"}, {kVK_DownArrow, "Down", "↓"},
    {kVK_LeftArrow, "Left", "←"}, {kVK_RightArrow, "Right", "→"},
    {kVK_Home, "HomeKey", "Home"}, {kVK_End, "End", "End"}, {kVK_PageUp, "PageUp", "Page Up"},
    {kVK_PageDown, "PageDown", "Page Down"},
    {kVK_F1, "F1", "F1"}, {kVK_F2, "F2", "F2"}, {kVK_F3, "F3", "F3"}, {kVK_F4, "F4", "F4"},
    {kVK_F5, "F5", "F5"}, {kVK_F6, "F6", "F6"}, {kVK_F7, "F7", "F7"}, {kVK_F8, "F8", "F8"},
    {kVK_F9, "F9", "F9"}, {kVK_F10, "F10", "F10"}, {kVK_F11, "F11", "F11"}, {kVK_F12, "F12", "F12"},
    {kVK_F13, "F13", "F13"}, {kVK_F14, "F14", "F14"}, {kVK_F15, "F15", "F15"}, {kVK_F16, "F16", "F16"},
    {kVK_ANSI_Keypad0, "Keypad0", "Keypad 0"}, {kVK_ANSI_Keypad1, "Keypad1", "Keypad 1"},
    {kVK_ANSI_Keypad2, "Keypad2", "Keypad 2"}, {kVK_ANSI_Keypad3, "Keypad3", "Keypad 3"},
    {kVK_ANSI_Keypad4, "Keypad4", "Keypad 4"}, {kVK_ANSI_Keypad5, "Keypad5", "Keypad 5"},
    {kVK_ANSI_Keypad6, "Keypad6", "Keypad 6"}, {kVK_ANSI_Keypad7, "Keypad7", "Keypad 7"},
    {kVK_ANSI_Keypad8, "Keypad8", "Keypad 8"}, {kVK_ANSI_Keypad9, "Keypad9", "Keypad 9"},
    {kVK_ANSI_KeypadDecimal, "KeypadDecimal", "Keypad ."}, {kVK_ANSI_KeypadMultiply, "KeypadMultiply", "Keypad *"},
    {kVK_ANSI_KeypadPlus, "KeypadPlus", "Keypad +"}, {kVK_ANSI_KeypadMinus, "KeypadMinus", "Keypad -"},
    {kVK_ANSI_KeypadDivide, "KeypadDivide", "Keypad /"}, {kVK_ANSI_KeypadEnter, "KeypadEnter", "Keypad Enter"},
    {kVK_ANSI_KeypadEquals, "KeypadEquals", "Keypad ="}, {kVK_ANSI_KeypadClear, "KeypadClear", "Keypad Clear"},
};
const KeyInfo* find_key(int code) {
    for (auto& k : kKeys)
        if (k.code == code) return &k;
    return nullptr;
}
}

const char* action_id(int a) { return a >= 0 && a < kActionCount ? kActions[a].id : ""; }
const char* action_label(int a) { return a >= 0 && a < kActionCount ? kActions[a].label : ""; }
uint32_t action_bit(int a) { return a >= 0 && a < kActionCount ? kActions[a].bit : 0; }
int action_from_id(const std::string& id) {
    for (int a = 0; a < kActionCount; a++)
        if (id == kActions[a].id) return a;
    return -1;
}

const char* pad_id(int p) { return p >= 0 && p < kPadCount ? kPads[p].id : ""; }
const char* pad_label(int p) { return p > 0 && p < kPadCount ? pad_labels()[p] : ""; }
int pad_from_id(const std::string& id) {
    if (id.empty()) return kPadNone;
    for (int p = 1; p < kPadCount; p++)
        if (id == kPads[p].id) return p;
    return -1;
}

PadPrompt pad_prompt_choice() {
    return static_cast<PadPrompt>(g_pad_prompt.load(std::memory_order_relaxed));
}

PadPrompt pad_prompt() {
    const PadPrompt choice = pad_prompt_choice();
    if (choice == PadPrompt::kAuto) return static_cast<PadPrompt>(g_detected_prompt.load(std::memory_order_relaxed));
    return choice;
}

void set_pad_prompt(PadPrompt p) {
    if (p != PadPrompt::kAuto && !resolved_prompt(p)) p = PadPrompt::kAuto;
    const int next = static_cast<int>(p);
    if (g_pad_prompt.exchange(next, std::memory_order_relaxed) != next) g_gen++;
}

PadPrompt pad_glyph_choice() {
    return static_cast<PadPrompt>(g_pad_glyph.load(std::memory_order_relaxed));
}

PadPrompt pad_glyph() {
    const PadPrompt choice = pad_glyph_choice();
    if (choice == PadPrompt::kAuto) return static_cast<PadPrompt>(g_detected_prompt.load(std::memory_order_relaxed));
    return choice;
}

void set_pad_glyph(PadPrompt p) {
    if (p != PadPrompt::kAuto && !resolved_prompt(p)) p = PadPrompt::kNintendo;
    const int next = static_cast<int>(p);
    if (g_pad_glyph.exchange(next, std::memory_order_relaxed) != next) g_gen++;
}

void note_prompt_source(PadPrompt p) {
    if (!resolved_prompt(p)) return;
    const int next = static_cast<int>(p);
    if (g_detected_prompt.exchange(next, std::memory_order_relaxed) != next &&
        (pad_prompt_choice() == PadPrompt::kAuto || pad_glyph_choice() == PadPrompt::kAuto))
        g_gen++;
}

PadPrompt prompt_from_pad(int type, unsigned vendor) {
    switch (type) {
    case 2:
    case 3:
        return PadPrompt::kXbox;
    case 4:
    case 5:
    case 6:
        return PadPrompt::kPlayStation;
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
        return PadPrompt::kNintendo;
    default:
        break;
    }
    if (vendor == 0x045e) return PadPrompt::kXbox;
    if (vendor == 0x054c) return PadPrompt::kPlayStation;
    if (vendor == 0x057e) return PadPrompt::kNintendo;
    return PadPrompt::kXbox;
}

const char* pad_prompt_id(PadPrompt p) {
    if (p == PadPrompt::kAuto) return "auto";
    if (p == PadPrompt::kNintendo) return "nintendo";
    if (p == PadPrompt::kPlayStation) return "playstation";
    if (p == PadPrompt::kKeyboard) return "keyboard";
    return "xbox";
}

const char* pad_prompt_label(PadPrompt p) {
    if (p == PadPrompt::kAuto) return "Auto";
    if (p == PadPrompt::kNintendo) return "Nintendo";
    if (p == PadPrompt::kPlayStation) return "PlayStation";
    if (p == PadPrompt::kKeyboard) return "Keyboard";
    return "Xbox";
}

PadPrompt pad_prompt_from_id(const char* id) {
    if (id && std::strcmp(id, "nintendo") == 0) return PadPrompt::kNintendo;
    if (id && std::strcmp(id, "xbox") == 0) return PadPrompt::kXbox;
    if (id && std::strcmp(id, "playstation") == 0) return PadPrompt::kPlayStation;
    if (id && std::strcmp(id, "keyboard") == 0) return PadPrompt::kAuto;
    return PadPrompt::kAuto;
}

PadPrompt pad_glyph_from_id(const char* id) {
    if (id && std::strcmp(id, "auto") == 0) return PadPrompt::kAuto;
    if (id && std::strcmp(id, "nintendo") == 0) return PadPrompt::kNintendo;
    if (id && std::strcmp(id, "xbox") == 0) return PadPrompt::kXbox;
    if (id && std::strcmp(id, "playstation") == 0) return PadPrompt::kPlayStation;
    if (id && std::strcmp(id, "keyboard") == 0) return PadPrompt::kKeyboard;
    return PadPrompt::kNintendo;
}

std::string key_id(int code) {
    if (code < 0 || code > 255) return "";
    if (auto* k = find_key(code)) return k->id;
    return "Key" + std::to_string(code);
}
std::string key_label(int code) {
    if (code < 0 || code > 255) return "";
    if (auto* k = find_key(code)) return k->label;
    return "Key " + std::to_string(code);
}
int key_from_id(const std::string& id) {
    for (auto& k : kKeys)
        if (id == k.id) return k.code;
    if (id.size() > 3 && id.compare(0, 3, "Key") == 0) {
        char* end;
        long v = strtol(id.c_str() + 3, &end, 10);
        if (!*end && v >= 0 && v <= 255) return (int)v;
    }
    return kNoKey;
}

const char* reserved_key(int code) {

    switch (code) {
    case kVK_ANSI_L: return "Debug › Dump status to logs/debug.txt";
    case kVK_ANSI_M: return "Audio › Mute";
    case kVK_ANSI_N: return "Graphics › Anisotropic filtering";
    case kVK_ANSI_6: return "Graphics › 60 fps: frame interpolation";
    case kVK_ANSI_8: return "Graphics › FXAA";
    case kVK_ANSI_9: return "Graphics › Record sound activity";
    case kVK_ANSI_P: return "Graphics › Capture frame";
    case kVK_ANSI_Grave: case kVK_F12: return "the settings overlay (` or F12)";
    case kVK_F1: case kVK_F2: case kVK_F3: case kVK_F4: case kVK_F5:
        return "Save States (F1-F5 load, Shift+F1-F5 save)";
    case kVK_Escape: return "cancelling a key assignment";
    case kVK_Command: case kVK_RightCommand: return "menu shortcuts (⌘)";
    default: return nullptr;
    }
}

Config Config::defaults() {
    Config c;
    for (auto& m : c.players) m = Mapping::defaults();
    return c;
}

Mapping Mapping::defaults() {
    Mapping m;
    for (auto& k : m.keys) k.fill(kNoKey);
    m.pad.fill(kPadNone);
    auto key = [&](int a, int k0, int k1 = kNoKey) { m.keys[a] = {k0, k1}; };
    key(kA, kVK_Space, kVK_ANSI_K); key(kB, kVK_ANSI_J, kVK_Escape); key(kX, kVK_Shift);
    key(kL, kVK_ANSI_Q); key(kR, kVK_ANSI_E); key(kZR, kVK_Control);
    key(kPlus, kVK_Return); key(kMinus, kVK_Tab); key(kHome, kVK_ANSI_H);
    key(kDUp, kVK_ANSI_1); key(kDDown, kVK_ANSI_2); key(kDLeft, kVK_ANSI_3); key(kDRight, kVK_ANSI_4);
    key(kStickLClick, kVK_ANSI_X); key(kStickRClick, kVK_ANSI_V);
    key(kLUp, kVK_ANSI_W); key(kLDown, kVK_ANSI_S); key(kLLeft, kVK_ANSI_A); key(kLRight, kVK_ANSI_D);
    key(kRUp, kVK_UpArrow); key(kRDown, kVK_DownArrow); key(kRLeft, kVK_LeftArrow); key(kRRight, kVK_RightArrow);
    key(kScreenshot, kVK_F10);

    const int pads[kActionCount] = {
        kPadNone, kPadNone, kPadNone, kPadNone,
        kPadLB, kPadRB, kPadLT, kPadRT, kPadMenu, kPadOptions, kPadHome,
        kPadDUp, kPadDDown, kPadDLeft, kPadDRight, kPadL3, kPadR3,
        kPadLSUp, kPadLSDown, kPadLSLeft, kPadLSRight, kPadRSUp, kPadRSDown, kPadRSLeft, kPadRSRight,
        kPadNone,
    };
    for (int a = 0; a < kActionCount; a++) m.pad[a] = pads[a];
    apply_face_layout(m, FaceLayout::kPosition);
    m.pad[kA] = kPadA;
    m.pad[kB] = kPadB;
    return m;
}

namespace {
const int kFaceByPosition[4] = {kPadB, kPadA, kPadY, kPadX};
const int kFaceByLabel[4] = {kPadA, kPadB, kPadX, kPadY};
}

FaceLayout face_layout(const Mapping& m) {
    bool pos = true, lab = true;
    for (int i = 0; i < 4; i++) {
        pos &= m.pad[kA + i] == kFaceByPosition[i];
        lab &= m.pad[kA + i] == kFaceByLabel[i];
    }
    return pos ? FaceLayout::kPosition : lab ? FaceLayout::kLabels : FaceLayout::kCustom;
}

void apply_face_layout(Mapping& m, FaceLayout layout) {
    if (layout == FaceLayout::kCustom) return;
    const int* src = layout == FaceLayout::kLabels ? kFaceByLabel : kFaceByPosition;
    for (int i = 0; i < 4; i++) m.pad[kA + i] = src[i];
}

const char* face_layout_label(FaceLayout l) {
    switch (l) {
    case FaceLayout::kPosition: return "by position (Nintendo)";
    case FaceLayout::kLabels: return "by label (Xbox)";
    default: return "custom";
    }
}

int face_input(int action) {
    if (action < kA || action > kY) return kPadNone;
    const int p = current().pad[action];
    if (p != kPadNone) return p;
    return Mapping::defaults().pad[action];
}

int position_pad(int action) {
    if (action < kA || action >= kActionCount) return kPadNone;
    if (action <= kY) return kFaceByPosition[action - kA];
    return Mapping::defaults().pad[action];
}

namespace {
std::atomic<bool> g_menu_navigation{false};
}
void set_menu_navigation(bool on) { g_menu_navigation.store(on); }
bool menu_navigation() { return g_menu_navigation.load(); }

std::vector<int> key_users(const Mapping& m, int code, int except) {
    std::vector<int> v;
    if (code == kNoKey) return v;
    for (int a = 0; a < kActionCount; a++)
        if (a != except)
            for (int k : m.keys[a])
                if (k == code) { v.push_back(a); break; }
    return v;
}
std::vector<int> pad_users(const Mapping& m, int pad, int except) {
    std::vector<int> v;
    if (pad == kPadNone) return v;
    for (int a = 0; a < kActionCount; a++)
        if (a != except && m.pad[a] == pad) v.push_back(a);
    return v;
}

namespace {
bool control_listed(int a) {
    return a >= 0 && a < kActionCount;
}

bool users_clash(const std::vector<int>& users) {
    for (size_t i = 0; i < users.size(); i++)
        for (size_t j = i + 1; j < users.size(); j++)
            if (actions_clash(users[i], users[j])) return true;
    return false;
}
}

bool actions_clash(int a, int b) {
    if (a < 0 || b < 0 || a >= kActionCount || b >= kActionCount || a == b) return false;
    if (std::strcmp(action_label(a), action_label(b)) != 0) return true;
    return control_listed(a) && control_listed(b);
}

bool has_conflict(const Mapping& m, int a) {
    if (a < 0 || a >= kActionCount) return false;
    for (int k : m.keys[a])
        if (k != kNoKey)
            for (int b : key_users(m, k, a))
                if (actions_clash(a, b)) return true;
    if (m.pad[a] == kPadNone) return false;
    for (int b : pad_users(m, m.pad[a], a))
        if (actions_clash(a, b)) return true;
    return false;
}

int conflict_count(const Mapping& m) {
    int n = 0;
    for (int code = 0; code < 256; code++)
        if (users_clash(key_users(m, code))) n++;
    for (int p = 1; p < kPadCount; p++)
        if (users_clash(pad_users(m, p))) n++;
    return n;
}

std::string key_short_label(int code) {
    switch (code) {
    case kVK_Shift: return "L ⇧";
    case kVK_RightShift: return "R ⇧";
    case kVK_Control: return "L ⌃";
    case kVK_RightControl: return "R ⌃";
    case kVK_Option: return "L ⌥";
    case kVK_RightOption: return "R ⌥";
    case kVK_CapsLock: return "⇪";
    case kVK_Delete: return "⌫";
    case kVK_ForwardDelete: return "⌦";
    case kVK_PageUp: return "PgUp";
    case kVK_PageDown: return "PgDn";
    case kVK_ANSI_KeypadEnter: return "Num ⏎";
    default: break;
    }
    std::string l = key_label(code);
    if (l.compare(0, 7, "Keypad ") == 0) return "Num " + l.substr(7);
    return l;
}

const char* pad_short_label(int p) {
    return p > 0 && p < kPadCount ? pad_shorts()[p] : "";
}

const char* pad_glyph_short_label(int p) {
    return p > 0 && p < kPadCount ? shorts_for(pad_glyph())[p] : "";
}

input::PadState keyboard_state(const Mapping& m, const bool keys[256]) {
    float v[kActionCount];
    for (int a = 0; a < kActionCount; a++) {
        v[a] = 0;
        for (int k : m.keys[a])
            if (k >= 0 && k < 256 && keys[k]) v[a] = 1;
    }
    input::PadState s;
    for (int a = 0; a < kActionCount; a++)
        if (v[a] && action_bit(a)) s.buttons |= action_bit(a);
    s.lx = v[kLRight] - v[kLLeft];
    s.ly = v[kLUp] - v[kLDown];
    s.rx = v[kRRight] - v[kRLeft];
    s.ry = v[kRUp] - v[kRDown];
    if (s.lx && s.ly) { s.lx *= 0.7071f; s.ly *= 0.7071f; }
    if (m.invert_camera_y) s.ry = -s.ry;
    return s;
}

static void apply_deadzone(float& x, float& y, float dz) {
    float len = std::sqrt(x * x + y * y);
    if (dz <= 0) return;
    if (len <= dz) { x = y = 0; return; }
    float scale = std::min(1.0f, (len - dz) / (1.0f - dz)) / len;
    x *= scale;
    y *= scale;
}

input::PadState controller_state(const Mapping& m, const float values[kPadCount]) {
    float v[kActionCount];
    for (int a = 0; a < kActionCount; a++) {
        int p = m.pad[a];
        v[a] = p > kPadNone && p < kPadCount ? values[p] : 0;
    }
    input::PadState s;
    for (int a = 0; a < kActionCount; a++)
        if (action_bit(a) && v[a] > 0.5f) s.buttons |= action_bit(a);
    s.lx = v[kLRight] - v[kLLeft];
    s.ly = v[kLUp] - v[kLDown];
    s.rx = v[kRRight] - v[kRLeft];
    s.ry = v[kRUp] - v[kRDown];
    float dz = std::clamp(m.deadzone, 0.0f, 0.9f);
    apply_deadzone(s.lx, s.ly, dz);
    apply_deadzone(s.rx, s.ry, dz);
    if (m.invert_camera_y) s.ry = -s.ry;
    const bool menu = menu_navigation();
    auto fallback = [&](int action, int physical) {
        if (!menu) return;
        if (physical <= kPadNone || physical >= kPadCount) return;
        if (values[physical] > 0.5f && action_bit(action)) s.buttons |= action_bit(action);
    };
    const Mapping menu_face = Mapping::defaults();
    auto face_owner = [&](int physical) {
        for (int a = kA; a <= kY; a++)
            if (m.pad[a] == physical) return a;
        return -1;
    };
    for (int a = kA; a <= kY; a++) {
        const int physical = menu_face.pad[a];
        const int owner = face_owner(physical);
        if (owner >= 0 && owner != a) continue;
        fallback(a, physical);
    }
    fallback(kPlus, kPadMenu);
    fallback(kDUp, kPadDUp);
    fallback(kDDown, kPadDDown);
    fallback(kDLeft, kPadDLeft);
    fallback(kDRight, kPadDRight);
    const bool stick_unbound = m.pad[kLUp] == kPadNone && m.pad[kLDown] == kPadNone && m.pad[kLLeft] == kPadNone &&
                               m.pad[kLRight] == kPadNone;
    if (menu || stick_unbound) {
        float lx = values[kPadLSRight] - values[kPadLSLeft];
        float ly = values[kPadLSUp] - values[kPadLSDown];
        apply_deadzone(lx, ly, dz);
        if (stick_unbound || std::fabs(lx) > std::fabs(s.lx)) s.lx = lx;
        if (stick_unbound || std::fabs(ly) > std::fabs(s.ly)) s.ly = ly;
    }
    if (s.lx <= -0.5f) s.buttons &= ~input::kLeft;
    if (s.lx >= 0.5f) s.buttons &= ~input::kRight;
    if (s.ly >= 0.5f) s.buttons &= ~input::kUp;
    if (s.ly <= -0.5f) s.buttons &= ~input::kDown;
    return s;
}

void deadzone_values(const Mapping& m, float values[kPadCount]) {
    const float dz = std::clamp(m.deadzone, 0.0f, 0.9f);
    if (dz <= 0) return;
    auto pair = [&](float x, float y, int up, int down, int left, int right) {
        apply_deadzone(x, y, dz);
        values[right] = std::max(x, 0.0f);
        values[left] = std::max(-x, 0.0f);
        values[down] = std::max(y, 0.0f);
        values[up] = std::max(-y, 0.0f);
    };
    pair(values[kPadLSRight] - values[kPadLSLeft], values[kPadLSDown] - values[kPadLSUp], kPadLSUp, kPadLSDown, kPadLSLeft, kPadLSRight);
    pair(values[kPadRSRight] - values[kPadRSLeft], values[kPadRSDown] - values[kPadRSUp], kPadRSUp, kPadRSDown, kPadRSLeft, kPadRSRight);
}

namespace {
struct JsonMember;
struct Json {
    enum Type { Null, Bool, Num, Str, Arr, Obj } type = Null;
    bool b = false;
    double n = 0;
    std::string s;
    std::vector<Json> arr;

    std::vector<JsonMember> obj;
    const Json* get(const char* k) const;
};
struct JsonMember {
    std::string key;
    Json value;
};
const Json* Json::get(const char* k) const {
    for (auto& [key, v] : obj)
        if (key == k) return &v;
    return nullptr;
}

struct Parser {
    const char* p;
    const char* end;
    std::string err;
    void ws() { while (p < end && isspace((unsigned char)*p)) p++; }
    bool fail(const char* what) {
        if (err.empty()) err = what;
        return false;
    }
    bool lit(const char* w) {
        size_t n = strlen(w);
        if ((size_t)(end - p) < n || memcmp(p, w, n)) return false;
        p += n;
        return true;
    }
    static void utf8(std::string& o, uint32_t c) {
        if (c < 0x80) o += (char)c;
        else if (c < 0x800) { o += (char)(0xC0 | c >> 6); o += (char)(0x80 | (c & 0x3F)); }
        else { o += (char)(0xE0 | c >> 12); o += (char)(0x80 | ((c >> 6) & 0x3F)); o += (char)(0x80 | (c & 0x3F)); }
    }
    bool str(std::string& o) {
        if (p >= end || *p != '"') return fail("expected string");
        p++;
        while (p < end && *p != '"') {
            if (*p == '\\') {
                if (++p >= end) break;
                char c = *p++;
                switch (c) {
                case 'n': o += '\n'; break;
                case 't': o += '\t'; break;
                case 'r': o += '\r'; break;
                case 'b': o += '\b'; break;
                case 'f': o += '\f'; break;
                case 'u': {
                    if (end - p < 4) return fail("bad \\u escape");
                    utf8(o, (uint32_t)strtoul(std::string(p, 4).c_str(), nullptr, 16));
                    p += 4;
                    break;
                }
                default: o += c;
                }
            } else o += *p++;
        }
        if (p >= end) return fail("unterminated string");
        p++;
        return true;
    }
    bool value(Json& v, int depth = 0) {
        if (depth > 32) return fail("nested too deep");
        ws();
        if (p >= end) return fail("unexpected end");
        if (*p == '{') {
            v.type = Json::Obj;
            p++;
            ws();
            if (p < end && *p == '}') { p++; return true; }
            for (;;) {
                ws();
                std::string k;
                if (!str(k)) return false;
                ws();
                if (p >= end || *p++ != ':') return fail("expected ':'");
                Json c;
                if (!value(c, depth + 1)) return false;
                v.obj.push_back({std::move(k), std::move(c)});
                ws();
                if (p < end && *p == ',') { p++; continue; }
                if (p < end && *p == '}') { p++; return true; }
                return fail("expected ',' or '}'");
            }
        }
        if (*p == '[') {
            v.type = Json::Arr;
            p++;
            ws();
            if (p < end && *p == ']') { p++; return true; }
            for (;;) {
                Json c;
                if (!value(c, depth + 1)) return false;
                v.arr.push_back(std::move(c));
                ws();
                if (p < end && *p == ',') { p++; continue; }
                if (p < end && *p == ']') { p++; return true; }
                return fail("expected ',' or ']'");
            }
        }
        if (*p == '"') { v.type = Json::Str; return str(v.s); }
        if (lit("true")) { v.type = Json::Bool; v.b = true; return true; }
        if (lit("false")) { v.type = Json::Bool; return true; }
        if (lit("null")) return true;
        char* e;
        v.n = strtod(p, &e);
        if (e == p) return fail("unexpected character");
        v.type = Json::Num;
        p = e;
        return true;
    }
};

std::string quote(const std::string& s) {
    std::string o = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') o += '\\';
        o += c;
    }
    return o + "\"";
}
}

std::string to_json(const Mapping& m) {
    std::string o = "{\n  \"version\": 1,\n  \"keyboard\": {\n";
    for (int a = 0; a < kActionCount; a++) {
        o += "    " + quote(action_id(a)) + ": [";
        bool first = true;
        for (int k : m.keys[a]) {
            if (k == kNoKey) continue;
            o += (first ? "" : ", ") + quote(key_id(k));
            first = false;
        }
        o += a + 1 < kActionCount ? "],\n" : "]\n";
    }
    o += "  },\n  \"controller\": {\n";
    for (int a = 0; a < kActionCount; a++) {
        o += "    " + quote(action_id(a)) + ": " + (m.pad[a] == kPadNone ? std::string("null") : quote(pad_id(m.pad[a])));
        o += a + 1 < kActionCount ? ",\n" : "\n";
    }
    char opt[160];
    snprintf(opt, sizeof opt, "  },\n  \"options\": {\n    \"stick_deadzone\": %.3g,\n    \"invert_camera_y\": %s\n  }\n}\n",
             m.deadzone, m.invert_camera_y ? "true" : "false");
    return o + opt;
}

namespace {
bool parse_json(const std::string& text, Json& root, std::string* error) {
    auto bad = [&](const std::string& e) { if (error) *error = e; return false; };
    Parser ps{text.data(), text.data() + text.size(), {}};
    if (!ps.value(root)) return bad("JSON: " + ps.err);
    ps.ws();
    if (ps.p != ps.end) return bad("JSON: trailing characters");
    if (root.type != Json::Obj) return bad("JSON: expected an object");
    return true;
}

void mapping_from_json(const Json& root, Mapping& out, std::string& warn) {
    Mapping m = Mapping::defaults();
    if (const Json* kb = root.get("keyboard"); kb && kb->type == Json::Obj) {
        for (auto& [id, v] : kb->obj) {
            int a = action_from_id(id);
            if (a < 0) { warn += "unknown input \"" + id + "\"; "; continue; }
            m.keys[a].fill(kNoKey);
            std::vector<const Json*> list;
            if (v.type == Json::Arr) for (auto& e : v.arr) list.push_back(&e);
            else if (v.type == Json::Str) list.push_back(&v);
            int slot = 0;
            for (const Json* e : list) {
                if (e->type != Json::Str) continue;
                int k = key_from_id(e->s);
                if (k == kNoKey) { warn += "unknown key \"" + e->s + "\"; "; continue; }
                if (reserved_key(k) && k != kVK_Escape) { warn += "key \"" + e->s + "\" is an app shortcut; "; continue; }
                if (slot < kKeysPerAction) m.keys[a][slot++] = k;
            }
        }
    }
    if (const Json* pc = root.get("controller"); pc && pc->type == Json::Obj) {
        for (auto& [id, v] : pc->obj) {
            int a = action_from_id(id);
            if (a < 0) { warn += "unknown input \"" + id + "\"; "; continue; }
            if (v.type == Json::Null) { m.pad[a] = kPadNone; continue; }
            if (v.type != Json::Str) continue;
            int p = pad_from_id(v.s);
            if (p < 0) { warn += "unknown controller input \"" + v.s + "\"; "; continue; }
            m.pad[a] = p;
        }
    }
    if (const Json* op = root.get("options"); op && op->type == Json::Obj) {
        if (const Json* d = op->get("stick_deadzone"); d && d->type == Json::Num)
            m.deadzone = std::clamp((float)d->n, 0.0f, 0.9f);
        if (const Json* i = op->get("invert_camera_y"); i && i->type == Json::Bool) m.invert_camera_y = i->b;
    }
    if (m.keys[kMinus][0] == kNoKey && m.keys[kMinus][1] == kNoKey)
        m.keys[kMinus][0] = kVK_Tab;
    if (m.keys[kB][0] == kNoKey && m.keys[kB][1] == kNoKey)
        m.keys[kB][0] = kVK_ANSI_J;
    if (m.keys[kB][1] == kNoKey && m.keys[kB][0] != kVK_Escape)
        m.keys[kB][1] = kVK_Escape;
    out = m;
}

void migrate_old_jump(Mapping& m) {
    if (m.keys[kA][0] == kVK_ANSI_K && m.keys[kA][1] == kVK_Space) {
        m.keys[kA][0] = kVK_Space;
        m.keys[kA][1] = kVK_ANSI_K;
    }
}

std::string read_text(const std::string& path, bool& ok, int& error) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) { ok = false; error = errno; return {}; }
    ok = true;
    std::string text;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, n);
    fclose(f);
    return text;
}

void mkdirs(const std::string& dir) {
    std::error_code ec; std::filesystem::create_directories(dir,ec);
}

bool write_text(const std::string& path, const std::string& text) {
    size_t slash = path.rfind('/');
    if (slash != std::string::npos) mkdirs(path.substr(0, slash));
    std::string tmp = path + ".tmp";
    FILE* f = fopen(tmp.c_str(), "wb");
    if (!f) return false;
    bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
    ok = fclose(f) == 0 && ok;
    if (ok) ok = host::replace_file(tmp,path);
    if (!ok) remove(tmp.c_str());
    return ok;
}
}

bool from_json(const std::string& text, Mapping& out, std::string* error) {
    Json root;
    if (!parse_json(text, root, error)) return false;
    Mapping m;
    std::string warn;
    mapping_from_json(root, m, warn);
    out = m;
    if (error) *error = warn;
    return true;
}

std::string config_to_json(const Config& c) {
    std::string o = "{\n  \"version\": 3,\n  \"sync\": ";
    o += c.sync ? "true" : "false";
    o += ",\n  \"players\": [\n";
    for (int i = 0; i < kPlayers; i++) {
        o += to_json(c.players[i]);
        if (i + 1 < kPlayers) o += ",";
        o += "\n";
    }
    return o + "  ]\n}\n";
}

bool config_from_json(const std::string& text, Config& out, std::string* error) {
    Json root;
    if (!parse_json(text, root, error)) return false;
    Config c = Config::defaults();
    std::string warn;
    int version = 0;
    if (const Json* v = root.get("version"); v && v->type == Json::Num) version = (int)v->n;
    const Json* players = root.get("players");
    if (players && players->type == Json::Arr) {
        for (int i = 0; i < kPlayers && i < (int)players->arr.size(); i++)
            mapping_from_json(players->arr[i], c.players[i], warn);
    } else {
        Mapping m;
        mapping_from_json(root, m, warn);
        for (auto& p : c.players) p = m;
    }
    if (version < 3)
        for (auto& p : c.players) migrate_old_jump(p);
    if (const Json* s = root.get("sync"); s && s->type == Json::Bool) c.sync = s->b;
    if (c.sync)
        for (int i = 1; i < kPlayers; i++) c.players[i] = c.players[0];
    out = c;
    if (error) *error = warn;
    return true;
}

bool load_file(const std::string& path, Mapping& out, std::string* error) {
    Config c;
    if (!load_config_file(path, c, error)) return false;
    out = c.players[0];
    return true;
}

bool save_file(const std::string& path, const Mapping& m) {
    Config c = Config::defaults();
    for (auto& p : c.players) p = m;
    return save_config_file(path, c);
}

bool load_config_file(const std::string& path, Config& out, std::string* error) {
    bool ok = false;
    int err = 0;
    std::string text = read_text(path, ok, err);
    if (!ok) {
        if (error) *error = strerror(err);
        return false;
    }
    return config_from_json(text, out, error);
}

bool save_config_file(const std::string& path, const Config& c) {
    return write_text(path, config_to_json(c));
}

std::string default_path() {
    return host::config_dir() + "/controls.json";
}

static std::mutex g_mu;
static Config g_config = Config::defaults();

void load_startup() {
    std::string path = default_path(), err;
    Config c;
    struct stat st;
    if (stat(path.c_str(), &st) != 0) {
        if (!save_config_file(path, Config::defaults()))
            fprintf(stderr, "[input] could not save default controls to %s\n", path.c_str());
        return;
    }
    if (load_config_file(path, c, &err)) {
        set_config(c, false);
        bool ok = false;
        int read_err = 0;
        const std::string text = read_text(path, ok, read_err);
        if (ok && text.find("\"version\": 3") == std::string::npos && !save_config_file(path, c))
            fprintf(stderr, "[input] could not save controls to %s\n", path.c_str());
        fprintf(stderr, "[input] controls loaded from %s%s%s\n", path.c_str(), err.empty() ? "" : ": ", err.c_str());
    } else {
        fprintf(stderr, "[input] %s: %s; using default controls\n", path.c_str(), err.c_str());
    }
}

Mapping current() {
    std::lock_guard<std::mutex> lk(g_mu);
    return g_config.players[0];
}

void set_current(const Mapping& m, bool save) {
    set_player(0, m, save);
}

Mapping player(int index) {
    std::lock_guard<std::mutex> lk(g_mu);
    return g_config.players[std::clamp(index, 0, kPlayers - 1)];
}

void set_player(int index, const Mapping& m, bool save) {
    index = std::clamp(index, 0, kPlayers - 1);
    {
        std::lock_guard<std::mutex> lk(g_mu);
        g_config.players[index] = m;
        if (g_config.sync)
            for (auto& p : g_config.players) p = m;
    }
    g_gen++;
    if (save && !save_config_file(default_path(), config()))
        fprintf(stderr, "[input] could not save controls to %s\n", default_path().c_str());
}

bool sync_players() {
    std::lock_guard<std::mutex> lk(g_mu);
    return g_config.sync;
}

void set_sync_players(bool on, int source, bool save) {
    {
        std::lock_guard<std::mutex> lk(g_mu);
        if (on) {
            const Mapping& m = g_config.players[std::clamp(source, 0, kPlayers - 1)];
            for (auto& p : g_config.players) p = m;
        }
        g_config.sync = on;
    }
    g_gen++;
    if (save && !save_config_file(default_path(), config()))
        fprintf(stderr, "[input] could not save controls to %s\n", default_path().c_str());
}

void copy_controller(int source, bool save) {
    source = std::clamp(source, 0, kPlayers - 1);
    {
        std::lock_guard<std::mutex> lk(g_mu);
        const Mapping from = g_config.players[source];
        for (int i = 0; i < kPlayers; i++) {
            if (i == source) continue;
            g_config.players[i].pad = from.pad;
            g_config.players[i].deadzone = from.deadzone;
            g_config.players[i].invert_camera_y = from.invert_camera_y;
        }
        g_config.sync = false;
    }
    g_gen++;
    if (save && !save_config_file(default_path(), config()))
        fprintf(stderr, "[input] could not save controls to %s\n", default_path().c_str());
}

Config config() {
    std::lock_guard<std::mutex> lk(g_mu);
    return g_config;
}

void set_config(const Config& c, bool save) {
    {
        std::lock_guard<std::mutex> lk(g_mu);
        g_config = c;
        if (g_config.sync)
            for (int i = 1; i < kPlayers; i++) g_config.players[i] = g_config.players[0];
    }
    g_gen++;
    if (save && !save_config_file(default_path(), config()))
        fprintf(stderr, "[input] could not save controls to %s\n", default_path().c_str());
}

uint32_t generation() { return g_gen.load(); }

}
