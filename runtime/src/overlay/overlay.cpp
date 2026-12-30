#include <mutex>

#include "app_title.h"
#include "overlay.h"
#include "perf_average.h"
#include "core/env.h"
#include "core/log_detail.h"
#include "hle/guest_pad.h"
#ifdef __ANDROID__
#include "android_telemetry.h"
#endif

#include <algorithm>
#include <initializer_list>
#include <map>
#include <cstdarg>
#include <functional>
#include <atomic>
#include <chrono>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include "imgui.h"
#include "imgui_internal.h"
#include "hostui.h"
#include "settings.h"
#include "flow_layout.h"
#include "controller_shortcuts.h"
#include "text_entry.h"
#include "gfx/aspect.h"
#include "gfx/host_graphics.h"
#include "gfx/display_modes.h"
#include "gfx/res_presets.h"
#include "text/game_languages.h"
#include "../gfx/renderer.h"
#include "../gfx/post_color.h"
#ifdef __ANDROID__
#include <SDL3/SDL_system.h>
#include <jni.h>
#include "../platform/heat_guard.h"
#include "../platform/core_choice.h"
#include "../platform/phone_rumble.h"
#include "../platform/touch_buttons.h"
#endif
#include "input/input.h"
#include "input/input_map.h"
#include "controller_shortcuts.h"
#include "quit_dialog.h"
#include "quit_prompt.h"
#include "gamepad_nav.h"
#include "mobile_ui.h"
#include "../mods/mods.h"
#include "../mods/sdk/nsmbu.h"
#include "../mods/packages.h"
#include "../input/motion/motion.h"
#include "../platform/keycodes.h"
#include "audio/audio_out.h"
#include "input/rumble.h"
#include "hooks/interp.h"
#include "hooks/interp_pacing.h"
#include "hooks/collision_wireframe.h"
#include "hooks/cheats.h"
#include "hooks/map_menu_settings.h"
#include "core/runtime.h"
#include "save/savestate.h"
#include "save/save_preview.h"
#include "save/save_editor.h"
#include "save/portable_state.h"
#include "scripting/scripting_ctl.h"
#include "gfx/screenshot.h"
#include "gfx/render_prof.h"
#include "gfx/background_shaders.h"
#include "perf_metrics.h"
#include "core/window_title.h"

namespace gx2 { uint64_t flips_presented(); bool uncapped(); void set_uncapped(bool on); }

namespace overlay {
namespace {

using clock = std::chrono::steady_clock;
double now_s() { return std::chrono::duration<double>(clock::now().time_since_epoch()).count(); }

std::atomic<bool> g_open{false};
std::atomic<bool> g_quit_dialog{false};
std::atomic<bool> g_quit_overlay_active{false};
std::atomic<bool> g_pending_chord_settings_toggle{false};
std::atomic<int> g_tab_pub{0};
std::atomic<int> g_perf_mode{(int)PerfMode::Off};
PerfAverage g_average;
std::atomic<float> g_density{1.0f};
std::atomic<bool> g_wait_release{false};
std::atomic<double> g_last_frame{0};
const bool g_no_host = env::NO_HOST_INPUT() != nullptr;

const bool g_no_host_keys = g_no_host && !env::TEST_POST_KEYS();

struct Event {
    enum Kind { Key, MousePos, MouseButton, Wheel, Text, Focus } kind;
    int code = 0;
    bool down = false;
    float x = 0, y = 0;
    int mods = 0;
    bool touch = false;
    std::string text;
};
std::mutex g_mu;
std::vector<Event> g_events;
std::atomic<int> g_capture_key{-2};
std::atomic<bool> g_capturing_keys{false};

std::atomic<bool> g_held_keys[256];

void push(const Event& e) {
    std::lock_guard<std::mutex> lk(g_mu);
    if (g_events.size() < 4096) g_events.push_back(e);
}

ImGuiKey imgui_key(int code) {
    switch (code) {
    case kVK_ANSI_A: return ImGuiKey_A; case kVK_ANSI_B: return ImGuiKey_B; case kVK_ANSI_C: return ImGuiKey_C;
    case kVK_ANSI_D: return ImGuiKey_D; case kVK_ANSI_E: return ImGuiKey_E; case kVK_ANSI_F: return ImGuiKey_F;
    case kVK_ANSI_G: return ImGuiKey_G; case kVK_ANSI_H: return ImGuiKey_H; case kVK_ANSI_I: return ImGuiKey_I;
    case kVK_ANSI_J: return ImGuiKey_J; case kVK_ANSI_K: return ImGuiKey_K; case kVK_ANSI_L: return ImGuiKey_L;
    case kVK_ANSI_M: return ImGuiKey_M; case kVK_ANSI_N: return ImGuiKey_N; case kVK_ANSI_O: return ImGuiKey_O;
    case kVK_ANSI_P: return ImGuiKey_P; case kVK_ANSI_Q: return ImGuiKey_Q; case kVK_ANSI_R: return ImGuiKey_R;
    case kVK_ANSI_S: return ImGuiKey_S; case kVK_ANSI_T: return ImGuiKey_T; case kVK_ANSI_U: return ImGuiKey_U;
    case kVK_ANSI_V: return ImGuiKey_V; case kVK_ANSI_W: return ImGuiKey_W; case kVK_ANSI_X: return ImGuiKey_X;
    case kVK_ANSI_Y: return ImGuiKey_Y; case kVK_ANSI_Z: return ImGuiKey_Z;
    case kVK_ANSI_0: return ImGuiKey_0; case kVK_ANSI_1: return ImGuiKey_1; case kVK_ANSI_2: return ImGuiKey_2;
    case kVK_ANSI_3: return ImGuiKey_3; case kVK_ANSI_4: return ImGuiKey_4; case kVK_ANSI_5: return ImGuiKey_5;
    case kVK_ANSI_6: return ImGuiKey_6; case kVK_ANSI_7: return ImGuiKey_7; case kVK_ANSI_8: return ImGuiKey_8;
    case kVK_ANSI_9: return ImGuiKey_9;
    case kVK_Return: case kVK_ANSI_KeypadEnter: return ImGuiKey_Enter;
    case kVK_Tab: return ImGuiKey_Tab;
    case kVK_Space: return ImGuiKey_Space;
    case kVK_Delete: return ImGuiKey_Backspace;
    case kVK_ForwardDelete: return ImGuiKey_Delete;
    case kVK_Escape: return ImGuiKey_Escape;
    case kVK_LeftArrow: return ImGuiKey_LeftArrow; case kVK_RightArrow: return ImGuiKey_RightArrow;
    case kVK_UpArrow: return ImGuiKey_UpArrow; case kVK_DownArrow: return ImGuiKey_DownArrow;
    case kVK_Home: return ImGuiKey_Home; case kVK_End: return ImGuiKey_End;
    case kVK_PageUp: return ImGuiKey_PageUp; case kVK_PageDown: return ImGuiKey_PageDown;
    case kVK_Shift: return ImGuiKey_LeftShift; case kVK_RightShift: return ImGuiKey_RightShift;
    case kVK_Control: return ImGuiKey_LeftCtrl; case kVK_RightControl: return ImGuiKey_RightCtrl;
    case kVK_Option: return ImGuiKey_LeftAlt; case kVK_RightOption: return ImGuiKey_RightAlt;
    case kVK_Command: return ImGuiKey_LeftSuper; case kVK_RightCommand: return ImGuiKey_RightSuper;
    default: return ImGuiKey_None;
    }
}

enum Tab { kControls, kGraphics, kDisplay, kAudio, kSaves, kMods, kCheats, kAbout, kDebug,
#ifdef __ANDROID__
           kAndroid,
#endif
           kTabs };
enum SavesPage { kSavesGame, kSavesStates, kSavesPages };
#ifdef __ANDROID__
const char* const kTabNames[kTabs] = {"Controls", "Graphics", "Display", "Audio", "Saves", "Mods", "Cheats", "Language", "Debug", "Android"};
const char* const kTabIds[kTabs] = {"controls", "graphics", "display", "audio", "saves", "mods", "cheats", "about", "debug", "android"};
#else
const char* const kTabNames[kTabs] = {"Controls", "Graphics", "Display", "Audio", "Saves", "Mods", "Cheats", "Language", "Debug"};
const char* const kTabIds[kTabs] = {"controls", "graphics", "display", "audio", "saves", "mods", "cheats", "about", "debug"};
#endif

struct Ui {
    bool init = false;
    int tab = kControls, select_tab = -1;
    int saves_page = kSavesGame, select_saves_page = -1;
    double last_time = 0;

    float values[input_map::kPadCount] = {};
    float prev[input_map::kPadCount] = {};
    float nav_values[input_map::kPadCount] = {};
    float nav_prev[input_map::kPadCount] = {};
    GamepadNavigation gamepad_navigation;
    ImVec2 mouse_position = {};
    double options_since = -1;
    bool options_latched = false;

    int cap_action = -1, cap_col = 0, cap_player = 0, cap_row = -1;
    bool cap_pad_released = false;
    bool cap_commit = false;
    double cap_started = 0;
    double cap_menu_hold = -1;
    std::string cap_note;
    bool bind_keyboard = false;
    int focus_row = -1;
    bool reset_confirm = false;
    bool exit_warn = false;
    bool allow_close = false;
    bool popup_block = false;
    double dz_hold = -1;
    double dz_step = -1;

    ss::SlotInfo slots[ss::kSlots + 1];
    save_preview::Info game_save;
    double slots_time = -1;

    FrameHistory frames;
    double last_present = 0;
    double sample_restore = 0;
    bool sample_undo = false;

    int language = -1;
    int language_at_start = -1;
    bool restart_confirm = false;
    std::string restart_why;
    bool linearized = false;
    bool just_opened = false;
    int control_player = 0;
};
Ui U;

void apply_tab_id(const std::string& id) {
    if (id == "save-states") {
        U.select_tab = kSaves;
        U.tab = kSaves;
        U.select_saves_page = kSavesStates;
        U.saves_page = kSavesStates;
        g_tab_pub.store(kSaves, std::memory_order_relaxed);
        return;
    }
    for (int i = 0; i < kTabs; i++) {
        if (id == kTabIds[i]) {
            U.select_tab = i;
            U.tab = i;
            g_tab_pub.store(i, std::memory_order_relaxed);
            return;
        }
    }
}

bool controller_down(int p) { return U.values[p] > 0.5f; }
bool controller_pressed(int p) { return U.values[p] > 0.5f && U.prev[p] <= 0.5f; }

static bool g_settings_eat_nav_step = false;
static bool g_settings_close_focused = false;
static bool g_settings_wait_down_release = false;

struct ScriptRequest {
    enum Kind { Open, Close, Click } kind;
    std::string tab;
    float x = 0, y = 0;
};

std::string g_expand_mod;
std::string g_add_level_mod;
std::string g_edit_mod;
bool g_mod_dialog = false;
char g_mod_name[129] = "Level mod";
char g_mod_author[257] = "";
char g_mod_version[65] = "1.0.0";
char g_mod_description[1025] = "";
std::string g_mod_dialog_error;
bool g_picking_level = false;
int g_level_pick = 0;
std::mutex g_script_mu;
std::vector<ScriptRequest> g_script_requests;
std::mutex g_items_mu;
std::vector<Item> g_items;
std::vector<Item> g_items_frame;

struct PendingClick { bool active = false; float x = 0, y = 0; int stage = 0; };
PendingClick g_click;

void track_item(const char* label, int checked = -1) {
    if (!label || !*label) return;
    ImGuiIO& io = ImGui::GetIO();
    if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
    if (!ImGui::IsItemVisible()) return;
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    if (b.x <= a.x || b.y <= a.y) return;
    if (g_items_frame.size() >= 512) return;
    Item item{};
    const char* sep = strstr(label, "##");
    size_t n = sep ? (size_t)(sep - label) : strlen(label);
    if (n >= sizeof item.name) n = sizeof item.name - 1;
    memcpy(item.name, label, n);
    item.name[n] = 0;
    std::snprintf(item.id, sizeof item.id, "%s", label);
    std::snprintf(item.tab, sizeof item.tab, "%s", settings_tab());
    item.x0 = a.x / io.DisplaySize.x;
    item.y0 = a.y / io.DisplaySize.y;
    item.x1 = b.x / io.DisplaySize.x;
    item.y1 = b.y / io.DisplaySize.y;
    item.checked = checked;
    g_items_frame.push_back(item);
}

bool ov_button(const char* label, const ImVec2& size = ImVec2(0, 0)) {
    const bool pressed = ImGui::Button(label, size);
    track_item(label);
    return pressed;
}

bool ov_checkbox(const char* label, bool* value) {
    const bool changed = ImGui::Checkbox(label, value);
    track_item(label, *value ? 1 : 0);
    return changed;
}

bool ov_radio(const char* label, bool active) {
    const bool clicked = ImGui::RadioButton(label, active);
    track_item(label, active ? 1 : 0);
    return clicked;
}

bool ov_selectable(const char* label, bool selected = false) {
    const bool clicked = ImGui::Selectable(label, selected);
    track_item(label, selected ? 1 : 0);
    return clicked;
}

bool ov_input(const char* label, char* buf, size_t buf_size) {
    const bool changed = ImGui::InputText(label, buf, buf_size);
    track_item(label);
    return changed;
}

bool ov_input_multiline(const char* label, char* buf, size_t buf_size) {
    const bool changed = ImGui::InputTextMultiline(label, buf, buf_size, ImVec2(360, 72));
    track_item(label);
    return changed;
}

void apply_script_requests() {
    std::vector<ScriptRequest> requests;
    {
        std::lock_guard<std::mutex> lk(g_script_mu);
        requests.swap(g_script_requests);
    }
    for (const ScriptRequest& r : requests) {
        if (r.kind == ScriptRequest::Open) {
            if (!r.tab.empty()) apply_tab_id(r.tab);
            set_open(true);
        } else if (r.kind == ScriptRequest::Close) {
            set_open(false);
        } else if (r.kind == ScriptRequest::Click && is_open()) {
            g_click = {true, r.x, r.y, 0};
        }
    }
}

void pump_script_click() {
    if (!g_click.active) return;
    Event e{};
    if (g_click.stage == 0) {
        e.kind = Event::MousePos;
        e.x = g_click.x;
        e.y = g_click.y;
        push(e);
        Event b{};
        b.kind = Event::MouseButton;
        b.code = 0;
        b.down = true;
        push(b);
        g_click.stage = 1;
    } else {
        e.kind = Event::MouseButton;
        e.code = 0;
        e.down = false;
        push(e);
        g_click.active = false;
    }
}

void publish_items() {
    std::lock_guard<std::mutex> lk(g_items_mu);
    g_items = g_items_frame;
}

void clear_items() {
    std::lock_guard<std::mutex> lk(g_items_mu);
    g_items.clear();
}

void post_changed(std::function<void()> fn) {
    hostui::post([fn] {
        fn();
        hostui::graphics_changed();
    });
}

void setup_style() {
    ImGuiStyle& s = ImGui::GetStyle();
    ImGui::StyleColorsDark(&s);
    s.WindowRounding = 10;
    s.ChildRounding = 6;
    s.FrameRounding = 5;
    s.PopupRounding = 6;
    s.GrabRounding = 5;
    s.TabRounding = 6;
    s.WindowPadding = ImVec2(16, 14);
    s.FramePadding = ImVec2(9, 5);
    s.ItemSpacing = ImVec2(10, 7);
    s.WindowBorderSize = 1;
    s.FrameBorderSize = 1;
    s.WindowTitleAlign = ImVec2(0.5f, 0.5f);
    ImVec4* c = s.Colors;

    c[ImGuiCol_WindowBg] = ImVec4(0.03f, 0.07f, 0.12f, 1.0f);
    c[ImGuiCol_ChildBg] = c[ImGuiCol_WindowBg];
    c[ImGuiCol_PopupBg] = ImVec4(0.05f, 0.11f, 0.18f, 0.98f);
    c[ImGuiCol_ModalWindowDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.50f);
    c[ImGuiCol_Border] = ImVec4(0.30f, 0.62f, 0.70f, 0.45f);
    c[ImGuiCol_TitleBg] = c[ImGuiCol_WindowBg];
    c[ImGuiCol_TitleBgActive] = c[ImGuiCol_WindowBg];
    c[ImGuiCol_TitleBgCollapsed] = c[ImGuiCol_WindowBg];
    c[ImGuiCol_FrameBg] = ImVec4(0.10f, 0.22f, 0.32f, 0.85f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.14f, 0.34f, 0.46f, 0.90f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.17f, 0.42f, 0.54f, 1.0f);
    c[ImGuiCol_Button] = ImVec4(0.12f, 0.36f, 0.48f, 0.90f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.18f, 0.50f, 0.62f, 1.0f);
    c[ImGuiCol_ButtonActive] = ImVec4(0.22f, 0.60f, 0.70f, 1.0f);
    c[ImGuiCol_Header] = ImVec4(0.12f, 0.36f, 0.48f, 0.70f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.18f, 0.50f, 0.62f, 0.85f);
    c[ImGuiCol_HeaderActive] = ImVec4(0.22f, 0.60f, 0.70f, 1.0f);
    c[ImGuiCol_Tab] = ImVec4(0.08f, 0.24f, 0.34f, 0.90f);
    c[ImGuiCol_TabHovered] = ImVec4(0.20f, 0.52f, 0.64f, 1.0f);
    c[ImGuiCol_TabSelected] = ImVec4(0.16f, 0.44f, 0.56f, 1.0f);
    c[ImGuiCol_CheckMark] = ImVec4(0.55f, 0.95f, 0.85f, 1.0f);
    c[ImGuiCol_SliderGrab] = ImVec4(0.40f, 0.80f, 0.80f, 1.0f);
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.55f, 0.95f, 0.90f, 1.0f);
    c[ImGuiCol_Separator] = ImVec4(0.30f, 0.62f, 0.70f, 0.35f);
    c[ImGuiCol_NavCursor] = ImVec4(1.0f, 0.85f, 0.35f, 1.0f);
    c[ImGuiCol_TableHeaderBg] = ImVec4(0.08f, 0.24f, 0.34f, 1.0f);
    c[ImGuiCol_TableRowBgAlt] = ImVec4(1, 1, 1, 0.03f);
}

constexpr float kSettingsFillAlpha = 0.95f;
constexpr ImGuiCol kSettingsGlassCols[] = {
    ImGuiCol_WindowBg,        ImGuiCol_ChildBg,           ImGuiCol_TitleBg,
    ImGuiCol_TitleBgActive,   ImGuiCol_TitleBgCollapsed,  ImGuiCol_FrameBg,
    ImGuiCol_FrameBgHovered,  ImGuiCol_FrameBgActive,     ImGuiCol_Button,
    ImGuiCol_ButtonHovered,   ImGuiCol_ButtonActive,      ImGuiCol_Header,
    ImGuiCol_HeaderHovered,   ImGuiCol_HeaderActive,      ImGuiCol_Tab,
    ImGuiCol_TabHovered,      ImGuiCol_TabSelected,       ImGuiCol_TabDimmed,
    ImGuiCol_TabDimmedSelected, ImGuiCol_TableHeaderBg,   ImGuiCol_ScrollbarBg,
    ImGuiCol_ScrollbarGrab,   ImGuiCol_ScrollbarGrabHovered, ImGuiCol_ScrollbarGrabActive,
};

void push_settings_glass() {
    const ImVec4* c = ImGui::GetStyle().Colors;
    for (ImGuiCol col : kSettingsGlassCols) {
        ImVec4 v = c[col];
        v.w = kSettingsFillAlpha;
        ImGui::PushStyleColor(col, v);
    }
}

void pop_settings_glass() {
    ImGui::PopStyleColor(int(sizeof(kSettingsGlassCols) / sizeof(kSettingsGlassCols[0])));
}

void setup_fonts() {
    ImGuiIO& io = ImGui::GetIO();
    static const ImWchar glyphs[] = {
        0x0020, 0x00FF,
        0x2010, 0x2027,
        0x2190, 0x2193,
        0x2212, 0x2212,
        0x2302, 0x2302,
        0x2326, 0x2326,
        0x232B, 0x232B,
        0,
    };
    static const char* const candidates[] = {
#if defined(__APPLE__)
        "/System/Library/Fonts/Supplemental/Arial Unicode.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
#elif defined(_WIN32)
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
#elif defined(__ANDROID__)
        "/system/fonts/RobotoStatic-Regular.ttf",
        "/system/fonts/Roboto-Regular.ttf",
        "/system/fonts/DroidSans.ttf",
#else
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/noto/NotoSans-Regular.ttf",
#endif
    };
    ImFont* font = nullptr;
    for (const char* path : candidates) {
        if (FILE* f = fopen(path, "rb")) {
            fclose(f);
            font = io.Fonts->AddFontFromFileTTF(path, 17.0f, nullptr, glyphs);
            if (font) {
                LOG("[overlay] font %s", path);
                break;
            }
        }
    }
#ifdef __ANDROID__
    if (font) {
        const char* symbols = "/system/fonts/NotoSansSymbols-Regular-Subsetted.ttf";
        if (FILE* f = fopen(symbols, "rb")) {
            fclose(f);
            ImFontConfig merge;
            merge.MergeMode = true;
            if (io.Fonts->AddFontFromFileTTF(symbols, 17.0f, &merge, glyphs))
                LOG("[overlay] symbol font %s", symbols);
        }
    }
#endif
    if (font) return;
    ImFontConfig cfg;
    cfg.SizePixels = 17.0f;
    io.Fonts->AddFontDefaultVector(&cfg);
}

void init_context() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
    io.BackendPlatformName = "nsmbu";
    io.ConfigNavCaptureKeyboard = true;
    setup_style();
    setup_fonts();
    ImGui::GetStyle().FontSizeBase = 17.0f;
    U.init = true;
}

struct TestSwitch {
    bool open = false, perf = false;
    int tab = -1;
    int saves_page = -1;
    uint64_t at = 1;
    bool done = false;
};
TestSwitch parse_test() {
    TestSwitch t;
    const char* e = env::TEST_OVERLAY();
    if (!e || !*e) { t.done = true; return t; }
    std::string s = e;
    if (size_t at = s.find('@'); at != std::string::npos) {
        t.at = strtoull(s.c_str() + at + 1, nullptr, 10);
        s.resize(at);
    }
    std::string what = s, tab;
    if (size_t c = s.find(':'); c != std::string::npos) { what = s.substr(0, c); tab = s.substr(c + 1); }
    t.open = what == "open";
    t.perf = what == "perf";
    if (tab == "save-states") {
        t.tab = kSaves;
        t.saves_page = kSavesStates;
    } else {
        for (int i = 0; i < kTabs; i++)
            if (tab == kTabIds[i]) t.tab = i;
    }
    return t;
}

void test_pad(float* v) {
    struct Hold { uint64_t from, to; int pad; float value; };
    static const std::vector<Hold> holds = [] {
        std::vector<Hold> out;
        const char* e = env::TEST_PAD();
        while (e && *e) {
            unsigned long long a, b;
            int n;
            if (sscanf(e, "%llu-%llu:%n", &a, &b, &n) != 2) break;
            e += n;
            for (;;) {
                size_t len = strcspn(e, "+,");
                std::string item(e, len), id = item;
                float value = 1;
                if (size_t c = item.find(':'); c != std::string::npos) { id = item.substr(0, c); value = (float)atof(item.c_str() + c + 1); }
                int p = input_map::pad_from_id(id);
                if (p > 0) out.push_back({a, b, p, value});
                else LOG("[overlay] NSMBU_TEST_PAD: unknown controller input %s", id.c_str());
                e += len;
                if (*e != '+') break;
                e++;
            }
            if (*e != ',') break;
            e++;
        }
        return out;
    }();
    const uint64_t f = render::frame_count();
    for (const Hold& h : holds)
        if (f >= h.from && f <= h.to) v[h.pad] = std::max(v[h.pad], h.value);
}

void read_controller() {
    std::copy(std::begin(U.values), std::end(U.values), std::begin(U.prev));
    if (g_no_host) {
        std::fill(std::begin(U.values), std::end(U.values), 0.0f);
        if (g_wait_release.load()) g_wait_release = false;
        return;
    }
    input::host_controller_values(U.values);
    input_map::deadzone_values(input_map::current(), U.values);
    {
        input::PadState script{};
        scripting_ctl::peek_pad(script, 0);
        auto hold = [&](uint32_t bit, int pad) {
            if (script.buttons & bit) U.values[pad] = 1.0f;
        };
        hold(input::kA, input_map::kPadA);
        hold(input::kB, input_map::kPadB);
        hold(input::kX, input_map::kPadX);
        hold(input::kY, input_map::kPadY);
        hold(input::kL, input_map::kPadLB);
        hold(input::kR, input_map::kPadRB);
        hold(input::kPlus, input_map::kPadMenu);
        hold(input::kMinus, input_map::kPadOptions);
        hold(input::kUp, input_map::kPadDUp);
        hold(input::kDown, input_map::kPadDDown);
        hold(input::kLeft, input_map::kPadDLeft);
        hold(input::kRight, input_map::kPadDRight);
        if (script.ly >= 0.5f) U.values[input_map::kPadLSUp] = std::max(U.values[input_map::kPadLSUp], script.ly);
        if (script.ly <= -0.5f) U.values[input_map::kPadLSDown] = std::max(U.values[input_map::kPadLSDown], -script.ly);
        if (script.lx <= -0.5f) U.values[input_map::kPadLSLeft] = std::max(U.values[input_map::kPadLSLeft], -script.lx);
        if (script.lx >= 0.5f) U.values[input_map::kPadLSRight] = std::max(U.values[input_map::kPadLSRight], script.lx);
    }
    using namespace input_map;
    const double t = now_s();

    if (U.cap_action < 0 &&
        overlay_shortcuts::settings_controller_press(controller_pressed(kPadHome), controller_pressed(kPadR3)))
        set_open(!is_open());

    bool keys[256];
    input::held_keys(keys);
    const bool kb_combo = overlay_shortcuts::keyboard_start_select(input_map::current(), keys);
    static bool prev_kb_combo = false;
    const bool kb_edge = kb_combo && !prev_kb_combo;
    prev_kb_combo = kb_combo;

    if (!g_capturing_keys.load() && kb_edge) set_open(!is_open());

    static double ignore_options_until = -1;
    constexpr double kOptionsAfterChord = 0.6;
    if (g_pending_chord_settings_toggle.exchange(false) && !g_capturing_keys.load()) {
        set_open(!is_open());
        U.options_latched = true;
        ignore_options_until = t + kOptionsAfterChord;
    }
    const input_map::Mapping map = input_map::current();
    const bool start_select = overlay_shortcuts::quit_hold_chord(map, U.values);
    if (start_select) {
        U.options_since = -1;
        U.options_latched = true;
        ignore_options_until = t + kOptionsAfterChord;
    } else if (t < ignore_options_until) {
        const bool menu = U.values[kPadMenu] > 0.3f;
        const bool options = U.values[kPadOptions] > 0.3f;
        if (!menu && !options) {
            ignore_options_until = -1;
            U.options_latched = false;
        }
    } else if (controller_down(kPadOptions) && !is_open() && !g_quit_dialog.load()) {
        if (!U.options_latched) {
            if (U.options_since < 0) U.options_since = t;
            if (t - U.options_since >= 0.5) {
                set_open(true);
                U.options_latched = true;
            }
        }
    } else {
        U.options_since = -1;
        U.options_latched = false;
    }
    if (g_wait_release.load()) {
        bool any = false;
        for (int p = 1; p < kPadCount; p++) {
            if (p >= kPadLSUp || p == kPadLT || p == kPadRT) continue;
            any |= U.values[p] > 0.3f;
        }
        if (!any) g_wait_release = false;
    }
}

void feed_gamepad(ImGuiIO& io, bool enabled, bool mouse_used) {
    std::copy(std::begin(U.prev), std::end(U.prev), std::begin(U.nav_prev));
    std::copy(std::begin(U.values), std::end(U.values), std::begin(U.nav_values));
    if (g_settings_eat_nav_step) {
        auto clear = [](int dpad, int stick) {
            U.nav_values[dpad] = U.nav_values[stick] = 0.0f;
            U.nav_prev[dpad] = U.nav_prev[stick] = 0.0f;
        };
        clear(input_map::kPadDUp, input_map::kPadLSUp);
        clear(input_map::kPadDRight, input_map::kPadLSRight);
        clear(input_map::kPadDDown, input_map::kPadLSDown);
        clear(input_map::kPadDLeft, input_map::kPadLSLeft);
        g_settings_eat_nav_step = false;
    }
    if (g_settings_wait_down_release) {
        auto clear = [](int dpad, int stick) {
            U.nav_values[dpad] = U.nav_values[stick] = 0.0f;
            U.nav_prev[dpad] = U.nav_prev[stick] = 0.0f;
        };
        clear(input_map::kPadDDown, input_map::kPadLSDown);
        if (U.values[input_map::kPadDDown] <= 0.5f && U.values[input_map::kPadLSDown] <= 0.5f)
            g_settings_wait_down_release = false;
    }
    const input_map::Mapping menu_face = input_map::Mapping::defaults();
    const input_map::Mapping cur = input_map::current();
    for (int i = 0; i < 4; i++) {
        const int action = input_map::kA + i;
        const int bound = input_map::face_input(action);
        const int physical = menu_face.pad[action];
        if (bound <= 0 || physical <= 0 || bound == physical) continue;
        bool owned = false;
        for (int j = 0; j < 4; j++)
            if (j != i && cur.pad[input_map::kA + j] == physical) owned = true;
        if (owned) continue;
        if (U.values[physical] > U.nav_values[bound]) U.nav_values[bound] = U.values[physical];
        if (U.prev[physical] > U.nav_prev[bound]) U.nav_prev[bound] = U.prev[physical];
    }
    const int face[4] = {input_map::face_input(input_map::kA), input_map::face_input(input_map::kB),
                         input_map::face_input(input_map::kX), input_map::face_input(input_map::kY)};
    U.gamepad_navigation.feed(io, U.nav_values, U.nav_prev, enabled, mouse_used, face);
}

void wrapped_tooltip(const char* text) {
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text);
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}
void help(const char* text) {
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort | ImGuiHoveredFlags_ForTooltip)) wrapped_tooltip(text);
}
void heading(const char* text) {
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.95f, 0.85f, 1.0f));
    ImGui::SeparatorText(text);
    ImGui::PopStyleColor();
}
void note(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void note(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.70f, 0.78f, 0.84f, 1.0f));
    ImGui::TextWrappedV(fmt, ap);
    ImGui::PopStyleColor();
    va_end(ap);
}
void warn(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void warn(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.80f, 0.35f, 1.0f));
    ImGui::TextWrappedV(fmt, ap);
    ImGui::PopStyleColor();
    va_end(ap);
}

bool radio(const char* label, bool active, bool enabled = true) {
    ImGui::BeginDisabled(!enabled);
    bool clicked = ov_radio(label, active) && !active;
    ImGui::EndDisabled();
    return clicked;
}
bool check(const char* label, bool value, bool* out, bool enabled = true) {
    ImGui::BeginDisabled(!enabled);
    bool v = value;
    bool changed = ov_checkbox(label, &v);
    ImGui::EndDisabled();
    *out = v;
    return changed;
}

void refresh_game_save() { U.game_save = save_preview::inspect_dir(config::save_dir); }

void refresh_slots(bool force) {
    double t = now_s();
    if (!force && U.slots_time >= 0 && t - U.slots_time < 0.5) return;
    U.slots_time = t;
    for (int i = 1; i <= ss::kSlots; i++) U.slots[i] = ss::slot_info(i);
    refresh_game_save();
}

save_editor::Document g_save_edit;
int g_save_world = 0;
char g_save_edit_note[160] = {};

static void save_edit_note(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_save_edit_note, sizeof g_save_edit_note, fmt, ap);
    va_end(ap);
}

void center_width(float width) {
    const float avail = ImGui::GetContentRegionAvail().x;
    if (width < avail) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail - width) * 0.5f);
}

void center_text_disabled(const char* text) {
    center_width(ImGui::CalcTextSize(text).x);
    ImGui::TextDisabled("%s", text);
}

bool save_tab_button(const char* label, bool on, const ImVec2& size) {
    const ImVec4 face = on ? ImVec4(0.18f, 0.52f, 0.64f, 1.0f) : ImVec4(0.08f, 0.18f, 0.26f, 0.95f);
    const ImVec4 hover = on ? ImVec4(0.22f, 0.60f, 0.72f, 1.0f) : ImVec4(0.12f, 0.30f, 0.40f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Button, face);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, face);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
    const bool pressed = ov_button(label, size);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);
    return pressed && !on;
}

float save_stepper_width() { return 28.0f + 8.0f + 36.0f + 8.0f + 28.0f; }

bool save_stepper(const char* id, int* value, int lo, int hi, bool editing) {
    bool changed = false;
    ImGui::BeginDisabled(!editing);
    char minus[32];
    char plus[32];
    snprintf(minus, sizeof minus, "-##%s", id);
    snprintf(plus, sizeof plus, "+##%s", id);
    if (ov_button(minus, ImVec2(28, 28))) {
        *value -= 1;
        changed = true;
    }
    ImGui::SameLine(0, 8);
    char shown[16];
    snprintf(shown, sizeof shown, "%d", *value);
    const float num_w = 36.0f;
    const float slot_x = ImGui::GetCursorPosX();
    const float text_w = ImGui::CalcTextSize(shown).x;
    ImGui::SetCursorPosX(slot_x + (num_w - text_w) * 0.5f);
    ImGui::AlignTextToFramePadding();
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.25f);
    ImGui::TextUnformatted(shown);
    ImGui::PopFont();
    ImGui::SameLine(0, 0);
    ImGui::SetCursorPosX(slot_x + num_w + 8.0f);
    if (ov_button(plus, ImVec2(28, 28))) {
        *value += 1;
        changed = true;
    }
    ImGui::EndDisabled();
    if (*value < lo) {
        *value = lo;
        changed = true;
    }
    if (*value > hi) {
        *value = hi;
        changed = true;
    }
    return changed && editing;
}

void save_stat_stepper(const char* label, const char* id, int* value, int lo, int hi, bool editing) {
    center_text_disabled(label);
    center_width(save_stepper_width());
    save_stepper(id, value, lo, hi, editing);
}

bool save_star_pip(const char* name, bool on, bool editing) {
    const float size = 22.0f;
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(name, ImVec2(size, size));
    track_item(name, on ? 1 : 0);
    const bool hovered = ImGui::IsItemHovered();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 c(p.x + size * 0.5f, p.y + size * 0.5f);
    const ImU32 fill = on ? IM_COL32(242, 196, 52, 255) : IM_COL32(28, 36, 46, 255);
    const ImU32 ring = on ? IM_COL32(255, 230, 120, 255) : IM_COL32(96, 112, 128, 255);
    dl->AddCircleFilled(c, 8.5f, fill, 18);
    dl->AddCircle(c, 8.5f, hovered ? IM_COL32(255, 255, 255, 200) : ring, 18, 1.6f);
    if (on) dl->AddCircleFilled(ImVec2(c.x - 2.2f, c.y - 2.4f), 2.2f, IM_COL32(255, 244, 190, 220), 10);
    return editing && ImGui::IsItemClicked();
}

void ensure_save_editor_loaded() {
    const std::string path = save_editor::rp_savedata_path(config::save_dir);
    if (path.empty()) return;
    if (g_save_edit.loaded && g_save_edit.path == path) return;
    if (g_save_edit.dirty && g_save_edit.path == path) return;
    std::string why;
    if (save_editor::load_file(g_save_edit, path, why)) {
        g_save_edit.story_file = (int)g_save_edit.last_file;
        if (g_save_edit.story_file < 0 || g_save_edit.story_file >= (int)save_editor::kStoryFiles)
            g_save_edit.story_file = 0;
        g_save_edit_note[0] = '\0';
    } else {
        g_save_edit.loaded = false;
        save_edit_note("%s", why.c_str());
    }
}

uint8_t cycle_course_flag(uint8_t flags) {
    const uint8_t high = (uint8_t)(flags & ~0x03u);
    const uint8_t low = (uint8_t)(flags & 0x03u);
    if (low == 0) return (uint8_t)(high | 0x01u);
    if (low == 1) return (uint8_t)(high | 0x03u);
    return 0;
}

void tab_save_editor() {
    const std::string path = save_editor::rp_savedata_path(config::save_dir);
    if (path.empty()) {
        note("Save editor needs a save folder.");
        return;
    }
    ensure_save_editor_loaded();

    if (g_save_edit.dirty) {
        ImGui::SameLine();
        ImGui::TextDisabled("Unsaved changes");
    }
    if (g_save_edit_note[0]) note("%s", g_save_edit_note);

    if (!g_save_edit.loaded) {
        note("Could not read rp_savedata.dat.");
        return;
    }

    const bool editing = cheats::enabled();
    save_editor::Slot slot = save_editor::read_slot(g_save_edit, (size_t)g_save_edit.story_file);
    bool slot_changed = false;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.05f, 0.11f, 0.17f, 1.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 10.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 8));
    ImGui::BeginChild("save-file", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY);
    {
        char file_title[24];
        snprintf(file_title, sizeof file_title, "File %d", g_save_edit.story_file + 1);
        ImGui::TextUnformatted(file_title);
        ImGui::SameLine();
        ImGui::TextDisabled("%s", slot.used ? "In use" : "Empty");
        if (g_save_edit.last_file == (uint8_t)g_save_edit.story_file) {
            ImGui::SameLine();
            ImGui::TextDisabled("Last opened");
        }
        ImGui::SameLine();
        bool used = slot.used;
        if (check("Slot in use", used, &used, editing)) {
            slot.used = used;
            slot_changed = true;
        }
        if (g_save_edit.last_file != (uint8_t)g_save_edit.story_file) {
            ImGui::SameLine();
            ImGui::BeginDisabled(!editing);
            if (ov_button("Make last opened")) {
                save_editor::set_last_file(g_save_edit, (uint8_t)g_save_edit.story_file);
                save_edit_note("File %d is now the last opened file", g_save_edit.story_file + 1);
            }
            ImGui::EndDisabled();
        }
        if (slot.quick_differs)
            warn("Quick-save copy for this file differs from the main record. Clear it if the map shows stale progress.");

        int lives = slot.lives[0];
        int coins = slot.coins;
        int score = (int)slot.score;
        int world = (int)slot.world + 1;
        int section = (int)slot.section;
        int node = (int)slot.node;
        const float stats_avail = ImGui::GetContentRegionAvail().x;
        const int stat_cols = stats_avail >= 780.0f ? 6 : 3;
        if (ImGui::BeginTable("save-stats", stat_cols, ImGuiTableFlags_SizingStretchSame)) {
            ImGui::TableNextColumn();
            save_stat_stepper("Lives", "lives", &lives, 0, 99, editing);
            ImGui::TableNextColumn();
            save_stat_stepper("Coins", "coins", &coins, 0, 99, editing);
            ImGui::TableNextColumn();
            center_text_disabled("Score");
            const float score_w = stat_cols == 6 ? 108.0f : 128.0f;
            center_width(score_w);
            ImGui::BeginDisabled(!editing);
            ImGui::SetNextItemWidth(score_w);
            if (ImGui::InputInt("##score", &score, 0, 0)) {
                if (score < 0) score = 0;
                slot.score = (uint32_t)score;
                slot_changed = true;
            }
            ImGui::EndDisabled();
            track_item("Score");
            if (stat_cols == 3) ImGui::TableNextRow();
            ImGui::TableNextColumn();
            save_stat_stepper("World", "map-world", &world, 1, 9, editing);
            ImGui::TableNextColumn();
            save_stat_stepper("Section", "section", &section, 0, 255, editing);
            ImGui::TableNextColumn();
            save_stat_stepper("Node", "node", &node, 0, 255, editing);
            ImGui::EndTable();
        }
        if (editing && lives != slot.lives[0]) {
            slot.lives[0] = (uint8_t)lives;
            slot_changed = true;
        }
        if (editing && coins != slot.coins) {
            slot.coins = (uint8_t)coins;
            slot_changed = true;
        }
        if (editing && world != (int)slot.world + 1) {
            slot.world = (uint8_t)(world - 1);
            slot_changed = true;
        }
        if (editing && section != (int)slot.section) {
            slot.section = (uint8_t)section;
            slot_changed = true;
        }
        if (editing && node != (int)slot.node) {
            slot.node = (uint8_t)node;
            slot_changed = true;
        }

        bool beat = (slot.complete_flags & 0x02) != 0;
        bool stars = (slot.complete_flags & 0x08) != 0;
        bool exits = (slot.complete_flags & 0x10) != 0;
        if (ImGui::BeginTable("save-complete", 3, ImGuiTableFlags_SizingStretchSame)) {
            ImGui::TableNextColumn();
            if (check("All levels beaten", beat, &beat, editing)) {
                slot.complete_flags = (uint8_t)((slot.complete_flags & ~0x02u) | (beat ? 0x02u : 0));
                slot_changed = true;
            }
            ImGui::TableNextColumn();
            if (check("All star coins collected", stars, &stars, editing)) {
                slot.complete_flags = (uint8_t)((slot.complete_flags & ~0x08u) | (stars ? 0x08u : 0));
                slot_changed = true;
            }
            ImGui::TableNextColumn();
            if (check("All exits reached", exits, &exits, editing)) {
                slot.complete_flags = (uint8_t)((slot.complete_flags & ~0x10u) | (exits ? 0x10u : 0));
                slot_changed = true;
            }
            ImGui::EndTable();
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();

    ImGui::Dummy(ImVec2(0, 2));
    const float world_w = 40.0f;
    const float world_gap = 6.0f;
    center_width(world_w * 9.0f + world_gap * 8.0f);
    for (int w = 0; w < save_editor::kWorldCount; w++) {
        if (w) ImGui::SameLine(0, world_gap);
        char label[8];
        snprintf(label, sizeof label, "%d", w + 1);
        if (save_tab_button(label, g_save_world == w, ImVec2(world_w, 30))) g_save_world = w;
        help(save_editor::world_name(w));
    }
    heading(save_editor::world_name(g_save_world));

    save_editor::Course courses[save_editor::kMaxWorldCourses];
    const int course_n = save_editor::world_courses(g_save_world, courses, save_editor::kMaxWorldCourses);
    const float grid_avail = ImGui::GetContentRegionAvail().x;
    int cols = 3;
    if (grid_avail < 720.0f) cols = 2;
    if (grid_avail < 420.0f) cols = 1;
    const float card_h = 94.0f;
    if (ImGui::BeginTable("save-courses", cols, ImGuiTableFlags_SizingStretchSame)) {
        for (int i = 0; i < course_n; i++) {
            const save_editor::Course& course = courses[i];
            ImGui::TableNextColumn();
            ImGui::PushID(i);
            const uint8_t flags = course.flag >= 0 ? save_editor::level_flag(slot, course.flag) : 0;
            ImVec4 fill(0.09f, 0.12f, 0.16f, 1.0f);
            ImVec4 border(0.28f, 0.34f, 0.40f, 0.70f);
            if (flags & 0x02) {
                fill = ImVec4(0.10f, 0.32f, 0.22f, 1.0f);
                border = ImVec4(0.34f, 0.72f, 0.48f, 0.70f);
            } else if (flags & 0x01) {
                fill = ImVec4(0.10f, 0.26f, 0.40f, 1.0f);
                border = ImVec4(0.32f, 0.58f, 0.78f, 0.70f);
            }
            ImGui::PushStyleColor(ImGuiCol_ChildBg, fill);
            ImGui::PushStyleColor(ImGuiCol_Border, border);
            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
            ImGui::BeginChild("course", ImVec2(0, card_h), ImGuiChildFlags_Borders,
                              ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
            char pack[16];
            snprintf(pack, sizeof pack, "%d-%d", course.world + 1, course.course + 1);
            track_item(pack, (flags & 0x02) ? 1 : 0);
            ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.08f);
            ImGui::TextUnformatted(pack);
            ImGui::PopFont();
            ImGui::SameLine();
            const char* state = (flags & 0x02) ? "Cleared" : (flags & 0x01) ? "Open" : "Locked";
            const ImVec4 state_col = (flags & 0x02)   ? ImVec4(0.62f, 0.92f, 0.70f, 1.0f)
                                     : (flags & 0x01) ? ImVec4(0.62f, 0.82f, 0.96f, 1.0f)
                                                      : ImVec4(0.62f, 0.66f, 0.70f, 1.0f);
            ImGui::PushStyleColor(ImGuiCol_Text, state_col);
            ImGui::TextUnformatted(state);
            ImGui::PopStyleColor();
            if (flags & 0x80) {
                ImGui::SameLine();
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.96f, 0.82f, 0.38f, 1.0f));
                ImGui::TextUnformatted("Secret");
                ImGui::PopStyleColor();
            }
            if (course.name) ImGui::TextWrapped("%s", course.name);
            else ImGui::TextDisabled("Course");
            if (course.star >= 0) {
                const float star_y = card_h - 30.0f;
                if (ImGui::GetCursorPosY() < star_y) ImGui::SetCursorPosY(star_y);
                const int got = save_editor::star_coins_collected(slot, course.star);
                for (int s = 0; s < 3; s++) {
                    if (s) ImGui::SameLine(0, 6);
                    char star_name[32];
                    snprintf(star_name, sizeof star_name, "%s star %d", pack, s + 1);
                    const bool on = s < got;
                    if (save_star_pip(star_name, on, editing)) {
                        save_editor::set_star_coins_collected(slot, course.star, on && s + 1 == got ? s : s + 1);
                        slot_changed = true;
                    }
                }
            }
            if (editing && course.flag >= 0 && ImGui::IsWindowHovered() &&
                ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsAnyItemHovered()) {
                save_editor::set_level_flag(slot, course.flag, cycle_course_flag(flags));
                slot_changed = true;
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::PopStyleColor(2);
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    if (!editing) note("Enable cheats in Settings → Cheats to change this file.");

    ImGui::Dummy(ImVec2(0, 4));
    ImGui::BeginDisabled(!editing);
    if (ov_button("Unlock all courses")) {
        save_editor::unlock_all_courses(slot);
        slot_changed = true;
    }
    ImGui::SameLine();
    if (ov_button("Max star coins")) {
        save_editor::max_star_coins(slot);
        slot_changed = true;
    }
    ImGui::SameLine();
    if (ov_button("Clear quick-save")) {
        if (slot_changed) save_editor::write_slot(g_save_edit, (size_t)g_save_edit.story_file, slot);
        save_editor::clear_quick_slot(g_save_edit, (size_t)g_save_edit.story_file);
        slot = save_editor::read_slot(g_save_edit, (size_t)g_save_edit.story_file);
        slot_changed = false;
        save_edit_note("Quick-save cleared for file %d", g_save_edit.story_file + 1);
    }
    if (slot_changed) save_editor::write_slot(g_save_edit, (size_t)g_save_edit.story_file, slot);

    if (ov_button("Reload from disk")) {
        std::string why;
        if (save_editor::load_file(g_save_edit, path, why)) {
            save_edit_note("Reloaded from disk");
            U.game_save = save_preview::inspect_dir(config::save_dir);
        } else {
            save_edit_note("%s", why.c_str());
        }
    }
    ImGui::SameLine();
    if (ov_button("Save to disk")) {
        std::string why;
        if (save_editor::save_file(g_save_edit, why)) {
            save_edit_note("Saved to disk");
            U.game_save = save_preview::inspect_dir(config::save_dir);
        } else {
            save_edit_note("%s", why.c_str());
        }
    }
    ImGui::SameLine();
    if (ov_button("Read from game")) {
        std::string why;
        std::vector<uint8_t> live;
        if (ss::read_live_savedata(live, why)) {
            g_save_edit.bytes = std::move(live);
            g_save_edit.loaded = true;
            g_save_edit.dirty = true;
            g_save_edit.path = path;
            g_save_edit.last_file = g_save_edit.bytes[7];
            save_edit_note("Copied from running game");
        } else {
            save_edit_note("%s", why.c_str());
        }
    }
    ImGui::SameLine();
    if (ov_button("Apply to game")) {
        std::string why;
        if (g_save_edit.dirty) pstate::seal_nsmbu_savedata(g_save_edit.bytes);
        if (ss::write_live_savedata(g_save_edit.bytes, why)) {
            g_save_edit.dirty = false;
            save_edit_note("Applied to running game");
        } else {
            save_edit_note("%s", why.c_str());
        }
    }
    ImGui::EndDisabled();
}

void tab_screenshots() {
    heading("Screenshots");
    {
        const input_map::Mapping m = input_map::current();
        std::string keys;
        for (int k : m.keys[input_map::kScreenshot])
            if (k != input_map::kNoKey) keys += (keys.empty() ? "" : " or ") + input_map::key_label(k);
        if (m.pad[input_map::kScreenshot] != input_map::kPadNone)
            keys += (keys.empty() ? "controller " : " or controller ") + std::string(input_map::pad_short_label(m.pad[input_map::kScreenshot]));
        if (keys.empty()) note("Screenshot is not bound: set a key in the Controls tab (Screenshot).");
        else note("%s in game saves the TV picture as a PNG at the internal resolution, without this menu (change the key in Controls).", keys.c_str());
    }
    bool gp;
    if (check("Also save the GamePad screen (while it is shown)", screenshot::gamepad_too(), &gp))
        hostui::post([gp] { screenshot::set_gamepad_too(gp); });
    help("A second file, ..._GamePad.png, while the GamePad picture is on screen (its window or the overlay in the TV picture).");
    if (hostui::can_open_folder()) {
        if (ov_button("Open screenshots folder")) {
            std::string d = screenshot::dir();
            hostui::post([d] { hostui::open_folder(d); });
        }
        ImGui::SameLine();
    }
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", screenshot::dir().c_str());
}

void tab_save_states();

void tab_saves_picker_row() {
    const float file_w = 132.0f;
    const float file_gap = 8.0f;
    const ImGuiStyle& st = ImGui::GetStyle();
    const float states_w =
        std::max(file_w, ImGui::CalcTextSize("Save States").x + st.FramePadding.x * 2.0f + 12.0f);
    const float total = file_w * 3.0f + states_w + file_gap * 3.0f;
    center_width(total);

    for (int f = 0; f < (int)save_editor::kStoryFiles; f++) {
        if (f) ImGui::SameLine(0, file_gap);
        char label[16];
        snprintf(label, sizeof label, "File %d", f + 1);
        const bool on = U.saves_page == kSavesGame && g_save_edit.story_file == f;
        if (save_tab_button(label, on, ImVec2(file_w, 36))) {
            U.saves_page = kSavesGame;
            g_save_edit.story_file = f;
        }
    }
    ImGui::SameLine(0, file_gap);
    if (save_tab_button("Save States", U.saves_page == kSavesStates, ImVec2(states_w, 36))) U.saves_page = kSavesStates;
}

void tab_saves_game() {
    tab_save_editor();
    if (hostui::can_open_folder() && !config::save_dir.empty()) {
        if (ov_button("Open saves folder")) {
            std::string d = config::save_dir;
            hostui::post([d] { hostui::open_folder(d); });
        }
        help("Your game save files (rp_personal_savedata.dat and rp_savedata.dat).");
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", config::save_dir.c_str());
    } else if (!config::save_dir.empty()) {
        note("Saves folder: %s", config::save_dir.c_str());
    }
}

void tab_saves_header() {
    if (U.select_saves_page >= 0 && U.select_saves_page < kSavesPages) U.saves_page = U.select_saves_page;
    U.select_saves_page = -1;
    tab_saves_picker_row();
    ImGui::Dummy(ImVec2(0, 4));
}

void tab_saves_page() {
    if (U.saves_page == kSavesStates) {
        tab_save_states();
        return;
    }
    U.saves_page = kSavesGame;
    tab_saves_game();
}

void tab_save_states() {
    refresh_slots(false);
    std::string msg = ss::last_message();
    if (!msg.empty()) note("%s", msg.c_str());
    heading("Portable save states");
    note("A save state keeps your progress and where the player stands (a few KB, no game data). Loading enters that place "
         "with that progress; enemies and cutscenes start fresh. Shift+F1..F5 save in game, F1..F5 load (` or F12 opens this menu).");
    if (ImGui::BeginTable("slots", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("Slot", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn("Saved");
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
        for (int i = 1; i <= ss::kSlots; i++) {
            const ss::SlotInfo& s = U.slots[i];
            ImGui::PushID(i);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::Text("Slot %d", i);
            ImGui::TableNextColumn();
            if (!s.used) ImGui::TextDisabled("empty");
            else {
                std::string d = s.when + (s.area.empty() ? "" : "  -  " + s.area);
                if (!s.controller.empty()) d += "  -  " + s.controller;
                if (!s.compatible) d += "  (incompatible)";
                ImGui::TextUnformatted(d.c_str());
                if (s.legacy_full_state) {
                    ImGui::TextDisabled("legacy full state on disk (slot%d.bin, %.0f MB) — safe to delete", i,
                                          s.legacy_full_state_bytes / 1048576.0);
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort | ImGuiHoveredFlags_ForTooltip))
                        wrapped_tooltip("Older full-memory snapshots are no longer loaded. Delete slot#.bin in the states folder "
                                        "if you do not need it.");
                }
            }
            ImGui::TableNextColumn();
            if (ov_button("Save")) {
                ss::request_save(i);
                U.slots_time = -1;
            }
            ImGui::SameLine();
            ImGui::BeginDisabled(!s.used || !s.compatible);
            if (ov_button("Load")) {
                ss::request_load(i);
                set_open(false);
            }
            ImGui::EndDisabled();
            ImGui::PopID();
        }
        ImGui::EndTable();
    }

    static double copiedAt = -10;
    if (ov_button("Copy save for bug report")) {
        std::string text = ss::bug_report_text();
        hostui::post([text] { hostui::set_clipboard(text); });
        copiedAt = ImGui::GetTime();
    }
    if (ImGui::GetTime() - copiedAt < 2.0) {
        ImGui::SameLine();
        ImGui::TextDisabled("Copied");
    }
    help("Copies the paths of your newest save state and of your save files (rp_personal_savedata.dat and rp_savedata.dat): "
         "attach them to the bug report. Save a state at the place of the problem first.");
    note("States folder: %s", ss::states_dir().c_str());
}

void tab_graphics() {
#ifdef __ANDROID__
    heading("GPU driver (Snapdragon / Adreno)");
    note("Active: %s", host_graphics::driver_active_name().c_str());
    auto driver_action = [](auto fn) { hostui::post([fn] { try { fn(); } catch (const std::exception& e) { LOG("[vulkan driver] %s", e.what()); } }); };
    if (ov_button("Install driver ZIP...")) driver_action([] { host_graphics::driver_request_install(); });
    auto selected = host_graphics::driver_selection();
    if (radio("System driver", selected.empty())) driver_action([] { host_graphics::driver_select(""); });
    for (const auto& driver : host_graphics::drivers()) {
        ImGui::PushID(driver.id.c_str());
        auto id = driver.id;
        if (radio((driver.name + " " + driver.version).c_str(), selected == id))
            driver_action([id] { host_graphics::driver_select(id); });
        ImGui::SameLine();
        if (ov_button("Remove")) driver_action([id] { host_graphics::driver_remove(id); });
        ImGui::PopID();
    }
    note("%s", host_graphics::driver_message().c_str());
    help("Driver changes take effect on restart. An unfinished first 120-frame probe selects the system driver on the next start.");
#endif
    if (render::can_choose()) {
        heading("Renderer (takes effect after a restart)");
        for (render::Api a : {render::Api::Metal, render::Api::Vulkan}) {
            std::string label = a == render::Api::Vulkan ? "Vulkan (MoltenVK)" : "Metal";
            if (a == render::active()) label += "  - in use";
            if (radio(label.c_str(), render::preferred() == a, render::compiled(a)))
                post_changed([a] { render::set_preferred(a); });
            ImGui::SameLine();
        }
        ImGui::NewLine();
        if (!render::fallback_reason().empty()) note("This start: %s", render::fallback_reason().c_str());
        if (render::restart_pending()) {
            note("The game uses %s after a restart. This relaunches the app. Progress since your last save is lost.",
                 render::api_name(render::preferred()));
            if (ov_button("Restart now")) hostui::post([] { render::restart(); });
        }
    }
    heading("Frame rate");
    int m = interp::mode(), f = interp::fps();
    const bool ff = gx2::uncapped();
    const bool match = interp::match_display_on() && !ff;
    const bool custom = interp::custom_on() && !ff;
    const bool true_fps = interp::true_fps_on() && !ff;
    static int custom_value = -1;
    static char custom_buf[8] = "";
    static bool was_custom = false;
    if (custom_value < 0) custom_value = interp::custom_fps();
    if (custom && !was_custom) custom_value = interp::custom_fps();
    was_custom = custom;
    int n_rates = 0;
    const int* rates = interp::pacing::fps_ladder(n_rates);
    ImGui::BeginDisabled(ff);
    for (int i = 0; i < n_rates; i++) {
        const int r = rates[i];
        if (i) ImGui::SameLine();
        char label[16];
        snprintf(label, sizeof label, "%d fps", r);
        const bool on = !custom && !match && !true_fps && (r == 60 ? m != 1 : m == 1 && f == r);
        if (radio(label, on)) post_changed([r] {
            interp::set_unlocked(false);
            interp::set_fast_forward(false);
            interp::set_true_fps(false);
            interp::set_match_display(false);
            if (r == 60) { interp::set_fps(60); interp::set_mode(0); }
            else { interp::set_fps(r); interp::set_mode(1); }
        });
    }
    {
        char match_label[40];
        const int dhz = interp::display_hz();
        if (dhz > 0) snprintf(match_label, sizeof match_label, "Match display (%d)", dhz);
        else snprintf(match_label, sizeof match_label, "Match display");
        if (radio(match_label, match)) post_changed([] {
            interp::set_unlocked(false);
            interp::set_fast_forward(false);
            interp::set_true_fps(false);
            interp::set_match_display(true);
        });
    }
    {
        char true_label[48];
        const int dhz = interp::display_hz();
        if (dhz > 0) snprintf(true_label, sizeof true_label, "Frame rate delta time (%d)", dhz);
        else snprintf(true_label, sizeof true_label, "Frame rate delta time");
        if (radio(true_label, true_fps)) post_changed([] {
            interp::set_unlocked(false);
            interp::set_fast_forward(false);
            interp::set_match_display(false);
            interp::set_true_fps(true);
        });
    }
    ImGui::EndDisabled();
    ImGui::BeginDisabled(ff);
    if (radio("Custom", custom)) {
        interp::set_unlocked(false);
        interp::set_fast_forward(false);
        interp::set_true_fps(false);
        interp::set_match_display(false);
        interp::set_custom_fps(custom_value);
        post_changed([] {});
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::CalcTextSize("9999").x + ImGui::GetStyle().FramePadding.x * 2.0f + 10.0f);
    ImGui::InputText("##fps-custom", custom_buf, sizeof custom_buf, ImGuiInputTextFlags_CharsDecimal);
    if (ImGui::IsItemActivated()) {
        interp::set_unlocked(false);
        interp::set_fast_forward(false);
        interp::set_true_fps(false);
        interp::set_match_display(false);
        interp::set_custom_fps(custom_value);
    }
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        int v = atoi(custom_buf);
        v = interp::pacing::clamp_custom_fps(v);
        custom_value = v;
        snprintf(custom_buf, sizeof custom_buf, "%d", v);
        interp::set_unlocked(false);
        interp::set_fast_forward(false);
        interp::set_true_fps(false);
        interp::set_match_display(false);
        interp::set_custom_fps(v);
        post_changed([] {});
    }
    if (!ImGui::IsItemActive()) {
        if (custom) custom_value = interp::custom_fps();
        snprintf(custom_buf, sizeof custom_buf, "%d", custom_value);
    }
    ImGui::EndDisabled();
    bool ff_ui = ff;
    if (check("Fast forward (debug)", ff_ui, &ff_ui)) {
        if (ff_ui) post_changed([] { interp::set_fast_forward(true); });
        else post_changed([] { interp::set_fast_forward(false); });
    }
    help("30 fps draws half as often: two logic steps per picture, so the game keeps its speed.\n"
         "60 fps is the game rate. 120, 144, 165 and 240 are present caps: more draws between\n"
         "fixed 60 Hz logic steps, blended from wall-clock time left in the open step.\n"
         "Match display uses the refresh rate this window is on (shown in parentheses when known).\n"
         "Frame rate delta time runs one game step per picture at that same refresh rate.\n"
         "Custom is any rate from 60 to 1000.\n"
         "The fps number is that render rate, even when the display cannot show every picture. 30 fps is only the preset. Fast forward (debug) runs the game as fast as this\n"
         "computer can: each picture is one game step, with no frame limit. Hotkeys: 6 = 60 fps,\n"
         "7 = cycle caps, 9 = toggle 60 fps and the last non-60 cap.");

    if (!ff && !true_fps && !interp::blend_enabled() && interp::fps() > 60)
        note("NSMBU_INTERP=0 is set, so pictures stay at 60 fps.");
    else if (ff)
        note("Fast forward runs the game as fast as this computer can.");
    else if (const int hz = interp::display_hz(); hz > 0) {
        const int out = interp::output_fps();
        if (m == 1 && out < f)
            note("Your display: %d Hz. %d fps needs a %d Hz display; %d fps are drawn (the display cannot show more).", hz, f, f, out);
        else if (m == 1 && f > hz + 2)
            note("Your display: %d Hz. Frames beyond %d a second are drawn but not shown (presentation without vsync).", hz, hz);
        else
            note("Your display: %d Hz", hz);
    } else if (m == 1 && f > 60) {
        note("Display refresh rate unknown: %d fps are drawn; frames beyond the display's rate are not shown.", f);
    }
#ifdef __ANDROID__
    {
        const int hg = heat_guard::choice.load();
        const bool editable = !heat_guard::env_override();
        ImGui::TextUnformatted("Heat guard");
        static const char* const hgNames[] = {"Normal", "Relaxed", "Off"};
        for (int i = heat_guard::kNormal; i <= heat_guard::kOff; i++) {
            ImGui::SameLine();
            char label[24];
            snprintf(label, sizeof label, "%s##heatguard", hgNames[i]);
            if (radio(label, hg == i, editable)) post_changed([i] { heat_guard::choice = i; });
        }
        help(editable ? "When the device gets hot, the in-between frames pause and the game keeps 60 fps until it\n"
                        "cools down. Relaxed and Off keep the higher rate longer, but the device may slow down or get\n"
                        "warm. Off never pauses the in-between frames for heat."
                      : "Set by NSMBU_HEAT_GUARD for this start.");
    }
    {
        bool available = false, on = false;
        const std::string state = core_choice::device_status(available);
        if (check("Keep off the fastest cores", core_choice::chosen(), &on,
                  (available || core_choice::chosen()) && !core_choice::env_override()))
            post_changed([on] { core_choice::choose(on); });
        help(core_choice::env_override()
                 ? "Set by NSMBU_AVOID_FASTEST_CORES for this start."
                 : "Off by default. The game runs on the fastest cores.\n"
                   "On: it runs on the next cores and leaves the fastest ones free. That can use less power.\n"
                   "On a device where those cores are too slow, you see fewer frames.");
        note("%s", state.c_str());
    }
#endif
    heading("Internal resolution");
    float cur = hostui::res_scale();
    for (size_t i = 0; i < gfx::res_preset_count(); i++) {
        if (i) ImGui::SameLine();
        const float s = gfx::kResPresets[i].scale;
        if (radio(gfx::kResPresets[i].label, std::fabs(cur - s) < 0.01f))
            post_changed([s] { settings::apply("resScale", std::to_string(s)); });
    }
    note("720p is the Wii U picture. Lower options draw fewer pixels and are scaled up to the window.");

    heading("Effects");
    bool v;
    if (check("16x anisotropic filtering", render::aniso(), &v, render::feature_available(render::kFeatureAniso)))
        post_changed([v] { settings::apply("aniso", v ? "1" : "0"); });
    ImGui::SameLine(0, 30);
    if (check("Edge smoothing (FXAA)", render::fxaa(), &v, render::feature_available(render::kFeatureFXAA)))
        post_changed([v] { settings::apply("fxaa", v ? "1" : "0"); });
    {
        float sharp = render::sharpen() * 100.0f;
        ImGui::SetNextItemWidth(260);
        if (ImGui::SliderFloat("Sharpening", &sharp, 0.0f, 100.0f, "%.0f%%", ImGuiSliderFlags_AlwaysClamp))
            post_changed([sharp] { settings::apply("sharpen", std::to_string(sharp / 100.0f)); });
        help("Sharpens the 3D picture before the HUD. 0% leaves that picture as it is.");
        float colour = render::vibrance() * 100.0f;
        ImGui::SetNextItemWidth(260);
        if (ImGui::SliderFloat("Colour", &colour, 0.0f, 200.0f, "%.0f%%", ImGuiSliderFlags_AlwaysClamp))
            post_changed([colour] { settings::apply("vibrance", std::to_string(colour / 100.0f)); });
        ImGui::SameLine();
        if (ImGui::Button("Vivid")) post_changed([] { settings::apply("vibrance", std::to_string(post_color::kVivid)); });
        help("100% is the original colour. Vivid is 130%. 0% is grey. The HUD stays as drawn.");
    }
    {
        const bool env = bgshaders::env_override() != nullptr;
        bool fast = env ? bgshaders::enabled() : bgshaders::requested() == bgshaders::kLevelFast;
        if (check("Fast shader compile", fast, &fast, !env)) {
            const auto level = fast ? bgshaders::kLevelFast : bgshaders::kLevelOff;
            bgshaders::set_level(level);
            hostui::post([level] { hostui::set(bgshaders::kSettingKey, bgshaders::level_value(level)); });
        }
        if (env) note("NSMBU_BG_SHADERS=%s is set for this start and takes precedence.", bgshaders::env_override());
        help("Off waits for each shader, so the picture is complete; a new place can hitch.\n"
             "Fast caps how long a frame waits, then skips that draw until the compile finishes; "
             "something can be missing for a moment. Readbacks and one-off targets still wait.");
    }
    {
        const host_graphics::HdrView hdr = host_graphics::hdr();
        if (hdr.feature && render::vulkan()) {
            heading("HDR output");
            note("HDR expands the game's SDR picture; it cannot recover clipped lighting. Highlight expansion controls the HDR effect. For an SDR comparison, use Gamma 2.2, exposure 0 and highlight expansion 0. SDR screenshots remain SDR.");
            if (radio("SDR", !hdr.chosen))
                post_changed([] { settings::apply("hdrEnabled", "0"); });
            ImGui::SameLine();
            if (radio("HDR", hdr.chosen, hdr.selectable))
                post_changed([] { settings::apply("hdrEnabled", "1"); });
            if (hdr.wayland_restart)
                note("The game is running through XWayland, which has no HDR. Choose HDR and restart the game to use Wayland.");
            else {
                if (hdr.fell_back) note("HDR is unavailable on this display. Using SDR output.");
#ifdef _WIN32
                switch (hdr.note) {
                case host_graphics::HdrNote::NoFormat:
                    note("Your GPU driver offers neither scRGB nor HDR10 output for this window, so HDR can't be chosen.");
                    break;
                case host_graphics::HdrNote::DisplayOff:
                    warn("Windows reports HDR off for the display this window is on. You can still choose HDR, but it "
                         "will look like SDR until \"Use HDR\" is turned on for this display in Settings > System > Display.");
                    break;
                case host_graphics::HdrNote::None: break;
                }
#else
                if (!hdr.display_enabled) note("Enable HDR in your compositor for the display containing this window.");
                else if (!hdr.format_supported) note("This Vulkan surface supports neither scRGB nor HDR10 PQ output.");
#endif
            }
            if (hdr.enabled && hdr.format != 0 &&
                ((hdr.format == 1 && hdr.pq_output) || (hdr.format == 2 && !hdr.pq_output)))
                note(hdr.pq_output ? "scRGB is unavailable on this surface. Using HDR10 (PQ)."
                                   : "HDR10 (PQ) is unavailable on this surface. Using scRGB.");
            ImGui::BeginDisabled(!hdr.enabled);
            ImGui::TextUnformatted("SDR curve");
            static const char* const curves[] = {"Gamma 2.2", "Gamma 2.4", "sRGB"};
            for (int i = 0; i < 3; i++) {
                if (i) ImGui::SameLine();
                if (radio(curves[i], hdr.sdr_curve == i))
                    post_changed([i] { settings::apply("hdrSdrCurve", std::to_string(i)); });
            }
            help("How the game's picture is turned into HDR. Gamma 2.2 matches most monitors in SDR; try 2.4 for a darker, TV-like look; sRGB is the old setting.");
            ImGui::TextUnformatted("HDR format");
            static const char* const formats[] = {"Auto", "scRGB", "HDR10"};
            for (int i = 0; i < 3; i++) {
                if (i) ImGui::SameLine();
                if (radio(formats[i], hdr.format == i))
                    post_changed([i] { settings::apply("hdrFormat", std::to_string(i)); });
            }
            help("Which HDR signal is sent to the display. Auto uses scRGB when the surface offers it, and HDR10 otherwise.");
            auto slider = [](const char* label, const char* key, float value, float lo, float hi, const char* fmt) {
                ImGui::SetNextItemWidth(260);
                if (ImGui::SliderFloat(label, &value, lo, hi, fmt, ImGuiSliderFlags_AlwaysClamp)) {
                    post_changed([value, key] { settings::apply(key, std::to_string(value)); });
                }
            };
            slider("Paper white", "hdrPaperWhite", hdr.paper_white, 80, 500, "%.0f nits");
            help("Brightness of normal whites, including the HUD. 80 nits is the scRGB reference white. See docs/features/hdr.md.");
            if (check("Automatic peak brightness", hdr.peak_auto, &v))
                post_changed([v] { settings::apply("hdrPeakAuto", v ? "1" : "0"); });
            help("Uses the peak reported by your display. Turn it off to set Peak brightness yourself. Your manual value is kept.");
            if (hdr.peak_auto) {
                ImGui::Text("Peak brightness: %.0f nits", hdr.automatic_peak);
                if (!hdr.automatic_peak_valid)
#ifdef _WIN32
                    note("The display reports no peak brightness above the Windows SDR content brightness. Auto uses "
                         "1025 nits; disable Auto to set Peak manually.");
#else
                    note("HDR headroom is unavailable. Auto uses 1025 nits; disable Auto to set Peak manually.");
#endif
            } else {
                slider("Peak brightness", "hdrPeak", hdr.peak, 200, 4000, "%.0f nits");
                help("The brightest the game can go. Only used with Automatic peak brightness off.");
            }
            slider("Exposure", "hdrExposure", hdr.exposure, -3, 3, "%+.2f EV");
            help("Makes the whole picture brighter or darker. Keep it at 0 to match SDR.");
            slider("Highlight expansion", "hdrHighlights", hdr.highlights, 0, 1, "%.2f");
            help("This controls the HDR effect. At 0, HDR aims to match SDR. Higher values brighten highlights beyond normal white.");
            slider("Settings menu brightness", "hdrMenuWhite", hdr.menu_white, 80, 500, "%.0f nits");
            help("Brightness of this settings menu only. It does not change the game's picture.");
            ImGui::EndDisabled();
        }
    }
    heading("Presentation (Vulkan)");
    if (host_graphics::present_compiled()) {
        const bool vk = render::vulkan(), env = host_graphics::present_mode_from_env();
        static const char* const names[] = {"Vsync (smooth)", "Low latency", "Off (may tear)"};
        static const char* const tips[] = {"FIFO: every frame waits for the display's refresh; no tearing",
                                           "MAILBOX: the newest finished frame is shown at the next refresh; no tearing, less delay",
                                           "IMMEDIATE: frames are shown at once; lowest delay, may tear"};

        const int in_use = host_graphics::present_mode_offered(host_graphics::present_mode()) ? host_graphics::present_mode()
                                                                                             : host_graphics::kPresentFifo;
        for (int i = 0; i < host_graphics::kPresentModes; i++) {
            if (i) ImGui::SameLine();
            const bool offered = host_graphics::present_mode_offered(i);
            if (radio(names[i], in_use == i, vk && !env && offered))
                post_changed([i] { host_graphics::set_present_mode(i); });
            if (vk && !offered) help("not offered by this driver");
            else help(tips[i]);
        }
        if (!vk) note("Used by the Vulkan renderer only (Metal always presents with vsync).");
        else if (env) note("NSMBU_VK_PRESENT_MODE=%s is set for this start and takes precedence.", env::VK_PRESENT_MODE());
        else {
            std::string missing;
            for (int i = 1; i < host_graphics::kPresentModes; i++)
                if (!host_graphics::present_mode_offered(i)) missing += std::string(missing.empty() ? "" : ", ") + names[i];
            if (!missing.empty()) note("Not offered by this driver: %s.", missing.c_str());
        }
    } else {
        ImGui::BeginDisabled();
        radio("Vsync (smooth)", true);
        ImGui::EndDisabled();
        note("This build has no Vulkan renderer.");
    }
    {
        const auto inventory = host_graphics::gpus();
        if (render::vulkan() && !inventory.empty()) {
            heading("Graphics card (next start)");
            const bool env = env::VK_GPU() != nullptr;
            const std::string saved = host_graphics::gpu_setting();
            const bool dedicated = saved.empty() || saved == "dedicated" || saved == "discrete";
            auto choose = [](const std::string& value) {
                host_graphics::set_gpu_setting(value);
                hostui::set("gpu", value.empty() ? "dedicated" : value);
            };
            if (radio("Prefer dedicated", dedicated, !env)) post_changed([choose] { choose(""); });
            ImGui::SameLine();
            if (radio("Prefer integrated", saved == "integrated", !env)) post_changed([choose] { choose("integrated"); });
            for (size_t i = 0; i < inventory.size(); i++) {
                const auto& gpu = inventory[i];
                ImGui::PushID(int(i));
                const std::string label = gpu.name + " (" + host_graphics::gpu_kind_name(gpu.kind) + ")";
                if (radio(label.c_str(), saved == gpu.identity, !env && gpu.usable())) {
                    const std::string identity = gpu.identity;
                    post_changed([choose, identity] { choose(identity); });
                }
                if (!gpu.usable()) note("%s", gpu.unavailable.c_str());
                ImGui::PopID();
            }
            note("This start uses %s. A different choice applies the next time the game starts.",
                 host_graphics::active_gpu_name().c_str());
            if (env) note("NSMBU_VK_GPU=%s is set for this start and takes precedence.", env::VK_GPU());
#ifndef _WIN32
            else if (host_graphics::gpu_restart_pending()) {
                note("Progress since your last save is lost if you restart now.");
                if (ov_button("Restart now##gpu")) hostui::post([] { render::restart(); });
            }
#endif
            const std::string fallback = host_graphics::gpu_fallback();
            if (!fallback.empty()) note("%s", fallback.c_str());
            help("Prefer dedicated uses a separate graphics card when one can draw the game windows.\n"
                 "Prefer integrated keeps the GPU built into the processor.\n"
                 "A listed card is used on the next start when it is still available.");
        }
    }
}

void tab_audio() {
    heading("Sound");
    bool v;
    const bool mute_locked = audio::mute_env_override();
    if (check("Mute", audio::muted(), &v, !mute_locked)) {
        audio::set_muted(v);
        hostui::post([v] { hostui::set("audioMute", v ? "1" : "0"); });
    }
    if (mute_locked) note("NSMBU_NO_AUDIO is set for this start and takes precedence.");
    help("Off plays the game through the host speakers. On keeps the mix running with no sound.");

    const bool vol_locked = audio::volume_env_override();
    float vol = audio::volume() * 100.0f;
    ImGui::BeginDisabled(vol_locked);
    ImGui::SetNextItemWidth(260);
    if (ImGui::SliderFloat("Volume", &vol, 0.0f, 100.0f, "%.0f%%", ImGuiSliderFlags_AlwaysClamp)) {
        const float n = vol / 100.0f;
        audio::set_volume(n);
        hostui::post([n] {
            char buf[32];
            snprintf(buf, sizeof buf, "%g", n);
            hostui::set("audioVolume", buf);
        });
    }
    track_item("Volume");
    ImGui::SameLine();
    if (ov_button("100%##volume")) {
        audio::set_volume(1.0f);
        hostui::post([] { hostui::set("audioVolume", "1"); });
    }
    ImGui::EndDisabled();
    if (vol_locked) note("NSMBU_AUDIO_VOLUME=%s is set for this start and takes precedence.", env::AUDIO_VOLUME());
    help("Host output gain. 100% is full level. Applies at once.");

    heading("Output");
    const bool out_locked = audio::output_env_override();
    const audio::OutputSelect::Source cur = audio::output_source();
    static const audio::OutputSelect::Source sources[] = {
        audio::OutputSelect::kAuto, audio::OutputSelect::kTv, audio::OutputSelect::kGamePad};
    for (int i = 0; i < 3; i++) {
        if (i) ImGui::SameLine();
        const auto s = sources[i];
        if (radio(audio::output_source_label(s), cur == s, !out_locked)) {
            audio::set_output_source(s);
            hostui::post([s] { hostui::set("audioOutput", audio::output_source_id(s)); });
        }
    }
    if (out_locked) note("NSMBU_AUDIO_OUTPUT=%s is set for this start and takes precedence.", env::AUDIO_OUTPUT());
    help("Auto follows the game's Off-TV Play faders (TV, then TV + GamePad when the GamePad is audible).\n"
         "TV and GamePad force one mix to the host speakers.");
}

void tab_display() {
    bool v;
    heading("Window");
    if (check("Full screen", hostui::fullscreen(), &v)) hostui::post([v] { hostui::set_fullscreen(v); });
#ifndef __ANDROID__
    help(!strcmp(hostui::name(), "AppKit") ? "The TV window (Cmd+F); remembered for the next start"
                                           : "The TV window (F11 or Alt+Enter); remembered for the next start");
#endif
    if (check("Run in background", hostui::run_in_background(), &v))
        hostui::post([v] { hostui::set_run_in_background(v); });
    help("Keeps the game at full speed when another window is in front.\n"
         "Turn this off to pause the game when the window loses focus.");
    heading("Aspect ratio (experimental)");
    int am = aspect::mode();
    for (int i = aspect::kOriginal; i <= aspect::k32x9; i++) {
        if (i) ImGui::SameLine();
        if (radio(aspect::mode_name(i), am == i)) post_changed([i] { aspect::set_mode(i); });
    }
    bool stretch = aspect::stretch_image();
    if (check("Stretch picture instead of widening the view", stretch, &stretch))
        post_changed([stretch] { aspect::set_stretch_image(stretch); });
    help("When this is on, the 16:9 TV picture stretches to fill the chosen shape.\n"
         "The GamePad picture keeps its own shape.\n"
         "When it is off, a wider or taller shape shows more of the level.");
    heading("Picture scaling");
    static const char* const f[] = {"Smooth", "Sharp", "Integer scale (pixel exact)"};
    const bool fok = hostui::scale_filter_available();
    for (int i = 0; i < 3; i++) {
        if (i) ImGui::SameLine();
        if (radio(f[i], hostui::scale_filter() == i, fok)) hostui::post([i] { hostui::set_scale_filter(i); });
    }
    heading("GamePad screen");

    const int mode = hostui::drc_mode();
    if (hostui::drc_modes() >= 4) {
        static const char* const modes[] = {"Separate window", "Picture-in-picture", "Automatic picture-in-picture", "Off",
                                            "GamePad only"};
        bool first = true;
        for (int i : gfx::kDrcUiOrder) {
            if (i >= hostui::drc_modes()) continue;
            if (!hostui::drc_mode_offered(i)) continue;
            if (!first) ImGui::SameLine();
            first = false;
            if (radio(modes[i], mode == i)) hostui::post([i] { hostui::set_drc_mode(i); });
        }
        if (mode == 2) note("The overlay appears for a few seconds when the GamePad picture changes a lot (a menu opens).");
        if (mode == 4) note("Only the GamePad picture. In the game, Minus switches to Off-TV Play (the game on the GamePad).");
    }
    if (check("Show GamePad screen", hostui::drc_shown(), &v,
              hostui::drc_available() && !(hostui::drc_modes() >= 4 && (mode == 3 || mode == 4))))
        hostui::post([v] { hostui::show_drc(v); });
    if (hostui::drc_modes() >= 4 && (mode == 1 || mode == 2)) {

        static const char* const corners[] = {"Top left", "Top right", "Bottom left", "Bottom right"};
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Picture-in-picture corner:");
        for (int i = 0; i < 4; i++) {
            ImGui::SameLine();
            if (radio(corners[i], hostui::pip_corner() == i)) hostui::post([i] { hostui::set_pip_corner(i); });
        }
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Size (of the TV picture's width):");
        for (int s : {20, 25, 33, 40}) {
            ImGui::SameLine();
            char l[16];
            snprintf(l, sizeof l, "%d%%##size", s);
            if (radio(l, std::fabs(hostui::pip_size() * 100 - s) < 0.5f)) hostui::post([s] { hostui::set_pip_size(s / 100.0f); });
        }
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Opacity:");
        for (int o : {100, 85, 70, 50}) {
            ImGui::SameLine();
            char l[16];
            snprintf(l, sizeof l, "%d%%##opacity", o);
            if (radio(l, std::fabs(hostui::pip_opacity() * 100 - o) < 0.5f)) hostui::post([o] { hostui::set_pip_opacity(o / 100.0f); });
        }
        note("A click (or touch) on the GamePad picture touches the GamePad screen.");
    }

    tab_screenshots();

    heading("Performance overlay");
    const int perf = (int)perf_mode();
    if (radio("Off##perf", perf == (int)PerfMode::Off)) set_perf_mode(PerfMode::Off);
    ImGui::SameLine();
    if (radio("FPS##perf", perf == (int)PerfMode::Fps)) set_perf_mode(PerfMode::Fps);
    ImGui::SameLine();
    if (radio("Full##perf", perf == (int)PerfMode::Full)) set_perf_mode(PerfMode::Full);
}

void ask_restart(const char* why);
void restart_button(const char* why);
void restart_confirm();

void package_controls() {
    using namespace mods::packages;
    static std::string error;
    static std::string copied_path;

    static const char* test_enable = g_no_host ? env::TEST_MOD_ENABLE() : nullptr;
    {
        static double last_scan = -1;
        double now = ImGui::GetTime();
        if (last_scan < 0 || now - last_scan >= 1.0) {
            last_scan = now;
            std::string ignore;
            refresh(ignore);
        }
    }
    if (!error.empty()) ImGui::TextWrapped("%s", error.c_str());
    if (!copied_path.empty()) note("Copied level: %s", copied_path.c_str());
    auto installed = list();
    if (installed.empty()) note("No mods in the mods folder.");
    for (const auto& mod : installed) {
        ImGui::PushID(mod.id.c_str());
        bool on = mod.enabled;
        bool toggled = ov_checkbox("##package_enabled", &on);
        if (test_enable && mod.id == test_enable) { toggled = on = true; test_enable = nullptr; }
        if (toggled) enable(mod.id, on, error);
        ImGui::SameLine();
        if (installed.size() == 1 || g_expand_mod == mod.id) ImGui::SetNextItemOpen(true, ImGuiCond_Once);
        bool expanded = ImGui::TreeNode("details", "%s", mod.name.c_str());
        if (expanded) {
            auto levels = level_files(mod);
            bool level_mod = !levels.empty() || (mod.kind == "content" && mod.files.empty());
            const char* kind = mod.kind == "cemu" ? "Graphics pack" : level_mod ? "Level files" : "Game files";
            const char* state = mod.pending_restart ? "Restart" : mod.enabled ? "On" : "Off";
            note("%s · %s", kind, state);
            if (!mod.author.empty()) note("By %s", mod.author.c_str());
            if (!mod.description.empty()) ImGui::TextWrapped("%s", mod.description.c_str());
            if (!mod.reason.empty()) ImGui::TextWrapped("%s", mod.reason.c_str());
            if (mod.kind == "content" && hostui::can_launch_editor()) {
                std::string edit_details = "Edit Mod Metadata##details-" + mod.id;
                if (ov_button(edit_details.c_str())) {
                    g_picking_level = false;
                    g_add_level_mod.clear();
                    std::snprintf(g_mod_name, sizeof g_mod_name, "%s", mod.name.c_str());
                    std::snprintf(g_mod_author, sizeof g_mod_author, "%s", mod.author.c_str());
                    std::snprintf(g_mod_version, sizeof g_mod_version, "%s",
                                  mod.version.empty() ? "1.0.0" : mod.version.c_str());
                    std::snprintf(g_mod_description, sizeof g_mod_description, "%s", mod.description.c_str());
                    g_mod_dialog_error.clear();
                    g_edit_mod = mod.id;
                    g_mod_dialog = true;
                }
            }
            bool editing = false;
            if (level_mod) {
                static std::map<std::string, bool> edit_mod;
                editing = edit_mod[mod.id];
                if (ov_checkbox("Edit mod", &editing)) edit_mod[mod.id] = editing;
                if (editing) {
                    bool watch = mod.watch_levels;
                    if (ov_checkbox("Hot reload level on change", &watch)) set_level_watch(mod.id, watch, error);
                }
            }
            for (const auto& level : levels) {
                ImGui::PushID(level.token.c_str());
                ImGui::TextUnformatted(level.label.c_str());
                track_item(level.label.c_str());
                if (editing) {
                    if (hostui::can_launch_editor()) {
                        ImGui::SameLine();
                        std::string edit_label = "Edit##" + level.token;
                        if (ov_button(edit_label.c_str())) {
                            std::fprintf(stderr, "[overlay] Edit pressed %s\n", level.token.c_str());
                            std::string launch_error;
                            if (!hostui::launch_editor(level.host, launch_error)) {
                                error = launch_error;
                                copied_path = level.host;
                            } else {
                                error.clear();
                            }
                        }
                    }
                    ImGui::SameLine();
                    std::string open_label = "Open##" + level.token;
                    if (ov_button(open_label.c_str())) {
                        request_level_open(level.token);
                        set_open(false);
                    }
                    ImGui::SameLine();
                    std::string reload_label = "Reload##" + level.token;
                    if (ov_button(reload_label.c_str())) {
                        request_level_hard_reload(level.token);
                        set_open(false);
                    }
                }
                ImGui::PopID();
            }
            if (mod.kind == "content" && hostui::can_launch_editor()) {
                static std::string add_error;
                if (ov_button("Add level")) {
                    g_add_level_mod = mod.id;
                    g_picking_level = true;
                    g_level_pick = 0;
                    add_error.clear();
                }
                if (g_picking_level && g_add_level_mod == mod.id) {
                    auto stock = list_course_packs();
                    std::vector<CoursePack> packs;
                    for (const auto& pack : stock) {
                        bool owned = false;
                        for (const auto& level : levels) {
                            if (level.token == pack.token) owned = true;
                        }
                        if (!owned) packs.push_back(pack);
                    }
                    if (packs.empty()) {
                        note(stock.empty() ? "No level packs in this game folder."
                                           : "Every level pack is already in this mod.");
                        if (ov_button("Cancel")) {
                            g_picking_level = false;
                            g_add_level_mod.clear();
                        }
                    } else {
                        if (g_level_pick < 0 || g_level_pick >= (int)packs.size()) g_level_pick = 0;
                        ImGui::BeginChild("level-picks", ImVec2(0, 180), ImGuiChildFlags_Borders);
                        for (int i = 0; i < (int)packs.size(); ++i) {
                            if (ov_selectable(packs[i].name.c_str(), g_level_pick == i)) g_level_pick = i;
                        }
                        ImGui::EndChild();
                        if (ov_button("Add")) {
                            std::string host;
                            if (add_level_mod(mod.id, packs[g_level_pick].token, add_error)) {
                                g_picking_level = false;
                                g_expand_mod = mod.id;
                                auto created = list();
                                for (const auto& created_mod : created) {
                                    if (created_mod.id != mod.id) continue;
                                    for (const auto& level : level_files(created_mod)) {
                                        if (level.token == packs[g_level_pick].token) host = level.host;
                                    }
                                }
                                g_add_level_mod.clear();
                                if (!host.empty()) {
                                    std::string launch_error;
                                    if (!hostui::launch_editor(host, launch_error)) {
                                        error = launch_error;
                                        copied_path = host;
                                    }
                                }
                            }
                        }
                        ImGui::SameLine();
                        if (ov_button("Cancel")) {
                            g_picking_level = false;
                            g_add_level_mod.clear();
                        }
                    }
                    if (!add_error.empty()) ImGui::TextWrapped("%s", add_error.c_str());
                }
            }
            for (const auto& file : mod.files) {
                std::string pack;
                if (level_guest_token(file.guest, pack)) continue;
                note("%s", file.guest.c_str());
            }
            for (const auto& dependency : mod.dependencies) note("Requires %s", dependency.c_str());
            for (const auto& conflict : mod.conflicts) note("Conflicts with %s", conflict.c_str());
            for (const auto& option : mod.options) {
                ImGui::PushID(option.id.c_str());
                if (option.type == "bool") {
                    bool value = option.value.boolean;
                    if (ov_checkbox(option.name.c_str(), &value)) configure(mod.id, option.id, value, error);
                } else if (option.type == "number") {
                    double step = option.step > 0 ? option.step : 1;
                    double span = (option.maximum - option.minimum) / step;
                    if (std::isfinite(span) && span >= 0 && span <= 100000) {
                        int count = (int)std::floor(span + 1e-8);
                        int index = (int)std::lround((option.value.number - option.minimum) / step);
                        if (index < 0) index = 0;
                        if (index > count) index = count;
                        char preview[64];
                        snprintf(preview, sizeof preview, "%g", option.minimum + (double)index * step);
                        if (ImGui::SliderInt(option.name.c_str(), &index, 0, count, preview, ImGuiSliderFlags_NoInput)) {
                            double snapped = option.minimum + (double)index * step;
                            if (snapped > option.maximum) snapped = option.maximum;
                            configure(mod.id, option.id, snapped, error);
                        }
                        track_item(option.name.c_str());
                    } else {
                        double value = option.value.number;
                        if (ImGui::SliderScalar(option.name.c_str(), ImGuiDataType_Double, &value,
                                                &option.minimum, &option.maximum, "%g")) {
                            double snapped = option.minimum + std::round((value - option.minimum) / step) * step;
                            if (snapped < option.minimum) snapped = option.minimum;
                            if (snapped > option.maximum) snapped = option.maximum;
                            configure(mod.id, option.id, snapped, error);
                        }
                    }
                } else if (option.type == "radio") {
                    ImGui::TextUnformatted(option.name.c_str());
                    for (size_t i = 0; i < option.choices.size(); ++i) {
                        ImGui::PushID(option.choices[i].c_str());
                        const char* label = i < option.labels.size() ? option.labels[i].c_str() : option.choices[i].c_str();
                        if (radio(label, option.choices[i] == option.value.text))
                            configure(mod.id, option.id, option.choices[i], error);
                        ImGui::PopID();
                        if (i + 1 < option.choices.size()) ImGui::SameLine();
                    }
                } else if (option.type == "enum") {
                    if (ImGui::BeginCombo(option.name.c_str(), option.value.text.c_str())) {
                        for (const auto& choice : option.choices)
                            if (ov_selectable(choice.c_str(), choice == option.value.text))
                                configure(mod.id, option.id, choice, error);
                        ImGui::EndCombo();
                    }
                } else {
                    char value[1025]; snprintf(value, sizeof value, "%s", option.value.text.c_str());
                    if (ImGui::InputText(option.name.c_str(), value, sizeof value, ImGuiInputTextFlags_EnterReturnsTrue))
                        configure(mod.id, option.id, std::string(value), error);
                }
                if (!option.description.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort | ImGuiHoveredFlags_ForTooltip))
                    wrapped_tooltip(option.description.c_str());
                ImGui::PopID();
            }
            ImGui::TreePop();
        }
        ImGui::PopID();
    }
    if (!g_expand_mod.empty()) {
        for (const auto& mod : installed)
            if (mod.id == g_expand_mod) g_expand_mod.clear();
    }
    bool any_restart = false;
    for (const auto& mod : installed)
        if (mod.pending_restart) any_restart = true;
    if (any_restart) {
        warn("Restart to apply.");
        if (ov_button("Restart")) ask_restart("mods");
    }
}

void power_button(const char* label, int mode, int current, bool enabled) {
    const bool on = current == mode;
    if (on) {
        const ImVec4 face = ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
        ImGui::PushStyleColor(ImGuiCol_Button, face);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, face);
    }
    ImGui::BeginDisabled(!enabled);
    if (ov_button(label)) cheats::request_power(mode);
    ImGui::EndDisabled();
    if (on) ImGui::PopStyleColor(2);
}

void tab_cheats() {
    bool v = false;
    heading("Cheats");
    if (check("Enable cheats", cheats::enabled(), &v)) {
        settings::apply("cheatsEnabled", v ? "1" : "0");
    }
    help("Turn off to stop every cheat and gray out the controls below.");
    const bool on = cheats::enabled();
    if (check("Infinite lives", cheats::infinite_lives(), &v, on)) {
        settings::apply("infiniteLives", v ? "1" : "0");
    }
    help("Keeps Mario at 99 lives.");
    ImGui::SameLine();
    ImGui::BeginDisabled(!on);
    if (ov_button("+1")) cheats::add_lives(1);
    ImGui::SameLine();
    if (ov_button("+5")) cheats::add_lives(5);
    ImGui::SameLine();
    if (ov_button("+10")) cheats::add_lives(10);
    ImGui::SameLine();
    if (ov_button("-1")) cheats::add_lives(-1);
    ImGui::SameLine();
    if (ov_button("-5")) cheats::add_lives(-5);
    ImGui::SameLine();
    if (ov_button("-10")) cheats::add_lives(-10);
    ImGui::EndDisabled();
    if (check("Infinite time", cheats::infinite_time(), &v, on)) {
        settings::apply("infiniteTime", v ? "1" : "0");
    }
    help("Stops the course timer at the current value.");
    ImGui::SameLine();
    ImGui::BeginDisabled(!on);
    if (ov_button("999")) cheats::set_time_seconds(999);
    ImGui::SameLine();
    if (ov_button("+100")) cheats::add_time_seconds(100);
    ImGui::SameLine();
    if (ov_button("-100")) cheats::add_time_seconds(-100);
    ImGui::EndDisabled();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Coins");
    ImGui::SameLine();
    ImGui::BeginDisabled(!on);
    if (ov_button("+1##coins")) cheats::add_coins(1);
    ImGui::SameLine();
    if (ov_button("+5##coins")) cheats::add_coins(5);
    ImGui::SameLine();
    if (ov_button("+10##coins")) cheats::add_coins(10);
    ImGui::SameLine();
    if (ov_button("-1##coins")) cheats::add_coins(-1);
    ImGui::SameLine();
    if (ov_button("-5##coins")) cheats::add_coins(-5);
    ImGui::SameLine();
    if (ov_button("-10##coins")) cheats::add_coins(-10);
    ImGui::EndDisabled();
    if (check("Rapid fireballs", cheats::rapid_fire(), &v, on)) {
        settings::apply("rapidFire", v ? "1" : "0");
    }
    help("Removes the cooldown and on-screen fireball cap.");
    if (check("Super Star", cheats::super_star(), &v, on)) {
        settings::apply("superStar", v ? "1" : "0");
    }
    help("Gives Mario invincibility, star music, and the rainbow effect. Turn off to end it.");
    if (check("Invincible", cheats::invincibility(), &v, on)) {
        settings::apply("invincibility", v ? "1" : "0");
    }
    help("No damage and pits do not kill. Normal movement and collision. No star music and no rainbow.");
    if (check("Noclip", cheats::noclip(), &v, on)) {
        settings::apply("noclip", v ? "1" : "0");
    }
    help("Turns off gravity and collision. Hits and pits do not kill. Up and down float. Left and right move.");

    heading("Spawn");
    ImGui::BeginDisabled(!on);
    if (ov_button("Yoshi by player 1")) cheats::spawn_yoshi();
    ImGui::EndDisabled();
    help("Spawns a rideable Yoshi next to player 1 in a course.");

    heading("Power-up");
    note("Click a power-up to give it to Mario in a course.");
    static const char* labels[] = {
        "Small", "Super", "Fire", "Mini", "Propeller", "Penguin", "Ice", "Squirrel", "P-Acorn",
    };
    const int pending = cheats::pending_power();
    const int current = pending >= 0 ? pending : cheats::power();
    for (int i = 0; i < 9; i++) {
        if (i) flow::next(flow::button(labels[i]));
        power_button(labels[i], i, current, on);
    }
}

void tab_mods() {
    using namespace mods::packages;
    auto path = directory();
    if (hostui::can_open_folder() && !path.empty()) {
        if (ov_button("Open mods folder")) {
            hostui::post([path] { hostui::open_folder(path); });
        }
    } else if (!path.empty()) {
        note("Mods folder: %s", path.c_str());
    }
    if (hostui::can_launch_editor()) {
        if (hostui::can_open_folder()) ImGui::SameLine();
        if (ov_button("New mod")) {
            g_picking_level = false;
            g_add_level_mod.clear();
            g_edit_mod.clear();
            std::snprintf(g_mod_name, sizeof g_mod_name, "Level mod");
            g_mod_author[0] = 0;
            std::snprintf(g_mod_version, sizeof g_mod_version, "1.0.0");
            g_mod_description[0] = 0;
            g_mod_dialog_error.clear();
            g_mod_dialog = true;
            ImGui::OpenPopup("New mod##new-mod-dialog");
        }
    }
    package_controls();
    if (hostui::can_launch_editor()) {
        const bool editing = !g_edit_mod.empty();
        const char* popup = editing ? "Edit mod##edit-mod-dialog" : "New mod##new-mod-dialog";
        if (g_mod_dialog) ImGui::OpenPopup(popup);
        if (ImGui::BeginPopupModal(popup, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            g_mod_dialog = true;
            ov_input("Name", g_mod_name, sizeof g_mod_name);
            ov_input("Author", g_mod_author, sizeof g_mod_author);
            ov_input("Version", g_mod_version, sizeof g_mod_version);
            ov_input_multiline("Description", g_mod_description, sizeof g_mod_description);
            if (!g_mod_dialog_error.empty()) ImGui::TextWrapped("%s", g_mod_dialog_error.c_str());
            if (ov_button(editing ? "Save" : "Create")) {
                bool ok = false;
                if (editing) {
                    ok = update_level_mod(g_edit_mod, g_mod_name, g_mod_author, g_mod_version,
                                          g_mod_description, g_mod_dialog_error);
                    if (ok) g_expand_mod = g_edit_mod;
                } else {
                    std::string installed;
                    ok = create_level_mod(g_mod_name, g_mod_author, g_mod_version, g_mod_description,
                                          g_mod_dialog_error, &installed);
                    if (ok) g_expand_mod = installed;
                }
                if (ok) {
                    g_mod_dialog_error.clear();
                    g_mod_dialog = false;
                    g_edit_mod.clear();
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
            if (ov_button("Cancel")) {
                g_mod_dialog_error.clear();
                g_mod_dialog = false;
                g_edit_mod.clear();
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        } else if (g_mod_dialog) {
            ImGui::OpenPopup(popup);
        }
    }
    if (!g_mod_dialog_error.empty() && !g_mod_dialog) ImGui::TextWrapped("%s", g_mod_dialog_error.c_str());
}

enum { kColKey0, kColKey1, kColPad, kColAny };
constexpr int kRecalAction = 1000;

void save_gyro(motion::Settings s);

void start_capture(int a, int col, int row) {
    if (U.control_player > 0 && col != kColPad) col = kColPad;
    U.cap_action = a;
    U.cap_col = col;
    U.cap_player = U.control_player;
    U.cap_row = row;
    U.cap_pad_released = false;
    U.cap_commit = false;
    U.cap_started = now_s();
    U.cap_menu_hold = -1;
    U.cap_note.clear();
    g_capture_key = -2;
    g_capturing_keys = col != kColPad;
}

void finish_capture(bool commit) {
    U.cap_commit = commit;
    U.cap_action = -1;
    U.cap_menu_hold = -1;
    g_capturing_keys = false;
    g_wait_release = true;
}

bool stick_pad(int p) { return p >= input_map::kPadLSUp && p <= input_map::kPadRSRight; }

void apply_capture() {
    if (U.cap_action < 0) return;
    using namespace input_map;
    input_map::Mapping m = input_map::player(U.cap_player);
    const int a = U.cap_action, colm = U.cap_col;
    int code = g_capture_key.exchange(-2);
    bool done = false;
    bool commit = false;
    auto store_pad = [&](int p) {
        if (colm != kColPad && colm != kColAny) return;
        if (a == kRecalAction) {
            motion::Settings s = motion::settings();
            s.recenter_pad = p;
            save_gyro(s);
        } else {
            m.pad[a] = p;
            input_map::set_player(U.cap_player, m);
        }
        commit = true;
        done = true;
    };
    if (code == -1) done = true;
    else if (code == -3) {
        if (a == kRecalAction) {
            motion::Settings s = motion::settings();
            if (colm == kColPad) s.recenter_pad = 0;
            else if (colm == kColKey1) s.recenter_key2 = -1;
            else s.recenter_key = -1;
            save_gyro(s);
        } else {
            if (colm == kColPad) {
                m.pad[a] = kPadNone;
            } else {
                const int slot = colm == kColAny ? 0 : colm;
                m.keys[a][slot] = kNoKey;
            }
            input_map::set_player(U.cap_player, m);
        }
        done = true;
    } else if (code >= 0 && colm != kColPad) {
        if (const char* r = input_map::reserved_key(code)) U.cap_note = std::string("That key is used for ") + r;
        else if (a == kRecalAction) {
            motion::Settings s = motion::settings();
            if (colm == kColKey1) s.recenter_key2 = code;
            else s.recenter_key = code;
            save_gyro(s);
            done = true;
            commit = true;
        } else {
            const int slot = colm == kColAny ? 0 : colm;
            m.keys[a][slot] = code;
            input_map::set_player(U.cap_player, m);
            done = true;
            commit = true;
        }
    }
    if (!done) {
        float values[kPadCount] = {};
        input::controller_values(U.cap_player, values);
        int pressed = -1;
        bool any = false;
        for (int p = 1; p < kPadCount; p++) {
            const float release = stick_pad(p) ? 0.50f : 0.30f;
            any |= values[p] > release;
            const float need = stick_pad(p) ? 0.65f : 0.60f;
            if (p == kPadMenu) continue;
            if (values[p] > need && pressed < 0) pressed = p;
        }
        if (pressed >= kPadDUp && pressed <= kPadDRight) {
            const int stick = kPadLSUp + (pressed - kPadDUp);
            if (values[stick] > 0.65f) pressed = stick;
        }
        if (!U.cap_pad_released) U.cap_pad_released = !any;
        else if (values[kPadMenu] > 0.5f) {
            if (U.cap_menu_hold < 0) U.cap_menu_hold = now_s();
            else if (now_s() - U.cap_menu_hold >= 1.5) done = true;
        } else {
            if (U.cap_menu_hold >= 0) {
                const bool tap = now_s() - U.cap_menu_hold < 1.5;
                U.cap_menu_hold = -1;
                if (tap) store_pad(kPadMenu);
            } else if (pressed > 0) store_pad(pressed);
        }
    }
    if (!done && now_s() - U.cap_started > 8) done = true;
    if (done) finish_capture(commit);
}

struct ControlRow {
    const char* label;
    int actions[4];
    int count;
    const char* tip = nullptr;
};
struct ControlGroup {
    const char* title;
    ControlRow rows[12];
    int count;
};

bool pad_row_conflict(const input_map::Mapping& m, int a) {
    if (m.pad[a] == input_map::kPadNone) return false;
    for (int b : input_map::pad_users(m, m.pad[a], a))
        if (input_map::actions_clash(a, b)) return true;
    return false;
}

int pad_conflict_count(const input_map::Mapping& m) {
    int n = 0;
    for (int q = 1; q < input_map::kPadCount; q++) {
        const std::vector<int> users = input_map::pad_users(m, q);
        bool clash = false;
        for (size_t i = 0; i < users.size() && !clash; i++)
            for (size_t j = i + 1; j < users.size(); j++)
                if (input_map::actions_clash(users[i], users[j])) clash = true;
        if (clash) n++;
    }
    return n;
}

bool row_conflict(const input_map::Mapping& m, const ControlRow& row, bool keys) {
    for (int i = 0; i < row.count; i++) {
        const int a = row.actions[i];
        if (a < 0 || a >= input_map::kActionCount) continue;
        if (keys ? input_map::has_conflict(m, a) : pad_row_conflict(m, a)) return true;
    }
    return false;
}

void clear_slot(int action, int col) {
    if (action == kRecalAction) {
        motion::Settings s = motion::settings();
        if (col == kColPad) s.recenter_pad = 0;
        else if (col == kColKey1) s.recenter_key2 = -1;
        else s.recenter_key = -1;
        save_gyro(s);
        return;
    }
    input_map::Mapping m = input_map::player(U.control_player);
    if (col == kColPad) {
        m.pad[action] = input_map::kPadNone;
    } else {
        m.keys[action][col] = input_map::kNoKey;
    }
    input_map::set_player(U.control_player, m);
}

std::string slot_caption(const input_map::Mapping& m, int action, int col) {
    if (U.cap_action == action && U.cap_col == col) return "...";
    if (action == kRecalAction) {
        const motion::Settings s = motion::settings();
        if (col == kColKey0) return s.recenter_key < 0 ? "-" : input_map::key_label(s.recenter_key);
        if (col == kColKey1) return s.recenter_key2 < 0 ? "-" : input_map::key_label(s.recenter_key2);
        return s.recenter_pad > 0 ? input_map::pad_label(s.recenter_pad) : "-";
    }
    if (col < 2) {
        const int key = m.keys[action][col];
        return key == input_map::kNoKey ? "-" : input_map::key_label(key);
    }
    return m.pad[action] == input_map::kPadNone ? "-" : input_map::pad_label(m.pad[action]);
}

void bind_slot(const input_map::Mapping& m, int action, int col, int index, int want_focus) {
    ImGui::TableNextColumn();
    ImGui::PushID(col);
    if (want_focus == index && U.cap_col == col) ImGui::SetKeyboardFocusHere();
    const std::string caption = slot_caption(m, action, col);
    if (ov_button(caption.c_str(), ImVec2(-1.0f, 0.0f)) && U.cap_action < 0) start_capture(action, col, index);
    const bool clear = U.cap_action < 0 && (ImGui::IsItemClicked(ImGuiMouseButton_Right) ||
                                            (ImGui::IsItemFocused() && (ImGui::IsKeyPressed(ImGuiKey_Delete, false) ||
                                                                        ImGui::IsKeyPressed(ImGuiKey_GamepadFaceLeft, false))));
    ImGui::PopID();
    if (clear) clear_slot(action, col);
}

void control_row(const input_map::Mapping& m, const ControlRow& row, bool keys, int index, int want_focus) {
    const int action = row.actions[0];
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::AlignTextToFramePadding();
    ImGui::PushID(action);
    if (row_conflict(m, row, keys)) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.62f, 0.20f, 1.0f));
    ImGui::TextUnformatted(row.label);
    if (row_conflict(m, row, keys)) ImGui::PopStyleColor();
    if (row.tip) help(row.tip);
    if (keys) {
        bind_slot(m, action, kColKey0, index, want_focus);
        bind_slot(m, action, kColKey1, index, want_focus);
    }
    bind_slot(m, action, kColPad, index, want_focus);
    ImGui::PopID();
}

void save_gyro(motion::Settings s) {
    motion::set_settings(s);
    hostui::post([s] {
        for (const char* k : motion::kKeys) hostui::set(k, motion::value_of(s, k));
    });
}

float field_label_width(std::initializer_list<const char*> labels) {
    float width = 0.0f;
    for (const char* label : labels) width = std::max(width, ImGui::CalcTextSize(label).x);
    return width + ImGui::GetStyle().ItemSpacing.x * 2.0f;
}

void field_label(const char* label, float col) {
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::SameLine(col);
}

void gyro_section() {
    motion::Settings g = motion::settings();
    const bool locked = motion::env_override();
    heading("Gyro");
    note("Motion turns a virtual GamePad for tilt platforms and the in-game gyro camera. "
         "The game's own gyro switch still decides whether it uses that motion, and it ignores motion while the right stick is held.");
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Source");
    help("Off leaves the GamePad still. Controller gyro reads a pad SDL can see. Cemuhook reads a DSU server. Mouse is for Steam Input gyro-to-mouse.");
    for (int i = 0; i < motion::kSourceCount; i++) {
        flow::next(flow::check(motion::source_label(i)));
        if (radio(motion::source_label(i), g.source == i, !locked)) {
            g.source = i;
            save_gyro(g);
        }
    }
    if (locked && env::GYRO()) note("NSMBU_GYRO=%s overrides the saved source for this start.", env::GYRO());
    if (g.source == motion::kOff && motion::gyro_controllers() > 0)
        note("A controller with a gyro is connected. Choose Controller gyro to use it.");
    note("%s", motion::status().c_str());
    if (ov_button("Recalibrate now")) motion::recalibrate();
    help("If the view drifts while the controller rests, recalibrate and set it down for a second.");
    if (g.source == motion::kController || g.source == motion::kCemuhook) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Turn left/right by");
        for (int a = 0; a < motion::kAxisModeCount; a++) {
            flow::next(flow::check(motion::axis_label(a)));
            if (radio(motion::axis_label(a), g.tuning.axis == a)) {
                g.tuning.axis = a;
                save_gyro(g);
            }
        }
        help("Player space turns about the real vertical, however you hold the controller. "
             "Yaw turns about the controller's own vertical. Roll tilts it like a steering wheel. "
             "Tilting the top up or down always looks up or down.");
    }
    const float lo = motion::Tuning::kMinSensitivity, hi = motion::Tuning::kMaxSensitivity;
    float label_w = field_label_width({"Sensitivity left/right", "Sensitivity up/down"});
    if (g.source == motion::kMouse)
        label_w = std::max(label_w, field_label_width({"Mouse degrees per point"}));
    if (g.source == motion::kCemuhook)
        label_w = std::max(label_w, field_label_width({"Server", "Port", "Controller slot"}));
    const float col = ImGui::GetCursorPosX() + label_w;
    const float slider_w = 220.0f;
    field_label("Sensitivity left/right", col);
    ImGui::SetNextItemWidth(slider_w);
    if (ImGui::SliderFloat("##gyro-sens-x", &g.tuning.sensitivity_x, lo, hi, "%.2fx", ImGuiSliderFlags_Logarithmic))
        save_gyro(g);
    track_item("Sensitivity left/right");
    bool inv = g.tuning.invert_x;
#ifdef __ANDROID__
    flow::next(flow::check("Invert left/right"));
#else
    ImGui::SameLine(0, 16);
#endif
    if (check("Invert left/right", inv, &inv)) {
        g.tuning.invert_x = inv;
        save_gyro(g);
    }
    field_label("Sensitivity up/down", col);
    ImGui::SetNextItemWidth(slider_w);
    if (ImGui::SliderFloat("##gyro-sens-y", &g.tuning.sensitivity_y, lo, hi, "%.2fx", ImGuiSliderFlags_Logarithmic))
        save_gyro(g);
    track_item("Sensitivity up/down");
    inv = g.tuning.invert_y;
#ifdef __ANDROID__
    flow::next(flow::check("Invert up/down"));
#else
    ImGui::SameLine(0, 16);
#endif
    if (check("Invert up/down", inv, &inv)) {
        g.tuning.invert_y = inv;
        save_gyro(g);
    }
    help("1.0 turns as far as a real GamePad turned by the same angle. 0.5 lets the view follow the controller about one to one.");
    if (g.source == motion::kMouse) {
        field_label("Mouse degrees per point", col);
        ImGui::SetNextItemWidth(slider_w);
        if (ImGui::SliderFloat("##gyro-mouse", &g.mouse_degrees, 0.01f, 1.0f, "%.3f", ImGuiSliderFlags_Logarithmic))
            save_gyro(g);
        track_item("Mouse degrees per point");
        help("How far one point of mouse movement turns the GamePad, before the sensitivity above. "
             "The pointer is captured while the game aims.");
    }
    if (g.source == motion::kCemuhook) {
        static char host[256] = "127.0.0.1";
        static int port = 26760;
        static bool ready = false;
        if (!ready) {
            snprintf(host, sizeof host, "%s", g.dsu_host.c_str());
            port = g.dsu_port;
            ready = true;
        }
        field_label("Server", col);
        ImGui::SetNextItemWidth(slider_w);
        if (ImGui::InputText("##gyro-dsu-host", host, sizeof host, ImGuiInputTextFlags_EnterReturnsTrue) ||
            ImGui::IsItemDeactivatedAfterEdit()) {
            g.dsu_host = host[0] ? host : "127.0.0.1";
            save_gyro(g);
        }
        track_item("Server");
        field_label("Port", col);
        ImGui::SetNextItemWidth(120);
        const bool port_enter = ImGui::InputInt("##gyro-dsu-port", &port, 0, 0, ImGuiInputTextFlags_EnterReturnsTrue);
        if ((port_enter || ImGui::IsItemDeactivatedAfterEdit()) && port >= 1 && port <= 65535) {
            g.dsu_port = port;
            save_gyro(g);
        }
        track_item("Port");
        int slot = g.dsu_slot + 1;
        field_label("Controller slot", col);
        ImGui::SetNextItemWidth(160);
        if (ImGui::SliderInt("##gyro-dsu-slot", &slot, 1, 4)) {
            g.dsu_slot = slot - 1;
            save_gyro(g);
        }
        track_item("Controller slot");
        help("A Cemuhook server such as DS4Windows, BetterJoy, or a phone app. The usual address is 127.0.0.1 port 26760.");
    }
}

void controls_list(input_map::Mapping& m, bool keys) {
    using input_map::kA;
    using input_map::kB;
    using input_map::kX;
    using input_map::kY;
    using input_map::kL;
    using input_map::kR;
    using input_map::kZL;
    using input_map::kZR;
    using input_map::kPlus;
    using input_map::kMinus;
    using input_map::kHome;
    using input_map::kDUp;
    using input_map::kDDown;
    using input_map::kDLeft;
    using input_map::kDRight;
    using input_map::kStickLClick;
    using input_map::kStickRClick;
    using input_map::kLUp;
    using input_map::kLDown;
    using input_map::kLLeft;
    using input_map::kLRight;
    using input_map::kRUp;
    using input_map::kRDown;
    using input_map::kRLeft;
    using input_map::kRRight;
    using input_map::kScreenshot;
    const char* spin_tip =
        "Spin jump. On a Wii Remote, a shoulder button shakes the remote to spin.";
    const ControlGroup groups[] = {
        {"Movement",
         {{"Climb", {kLUp}, 1},
          {"Walk left", {kLLeft}, 1},
          {"Walk right", {kLRight}, 1},
          {"Crouch", {kLDown}, 1}},
         4},
        {"D-pad",
         {{"Climb (D-pad)", {kDUp}, 1, "The D-pad also moves the highlight in menus."},
          {"Walk left (D-pad)", {kDLeft}, 1, "The D-pad also moves the highlight in menus."},
          {"Walk right (D-pad)", {kDRight}, 1, "The D-pad also moves the highlight in menus."},
          {"Crouch (D-pad)", {kDDown}, 1, "The D-pad also moves the highlight in menus."}},
         4},
        {"Actions",
         {{"Jump", {kA}, 1, "In a menu, this button accepts. On a Wii Remote, this is button 2."},
          {"Back", {kB}, 1, "In a menu, this button goes back. In a level, it still jumps. On a Wii Remote, menu Back is button 1."},
          {"Run", {kX}, 1, "Dash. On a Wii Remote, this is button 1."},
          {"Second run", {kY}, 1, "The second dash button. On a Wii Remote, this is button 1."},
          {"Spin (L)", {kL}, 1, "Spin jump. On the world map, L also opens Map View. On a Wii Remote, a shoulder button shakes the remote to spin."},
          {"Spin (R)", {kR}, 1, spin_tip},
          {"Spin (ZL)", {kZL}, 1, spin_tip},
          {"Spin (ZR)", {kZR}, 1, spin_tip}},
         8},
        {"Items and pause",
         {{"Bubble, zoom out", {kMinus}, 1, "Uses the stored item. On the world map, zooms out. On the GamePad, also switches Off-TV Play."},
          {"Pause", {kPlus}, 1}},
         2},
        {"App",
         {{"Settings", {kHome}, 1},
          {"Settings (right stick)", {kStickRClick}, 1},
          {"Click left stick", {kStickLClick}, 1, "Sent to the game as the left stick click."},
          {"Screenshot", {kScreenshot}, 1}},
         4},
        {"Gyro Emulation",
         {{"Tilt up", {kRUp}, 1},
          {"Tilt down", {kRDown}, 1},
          {"Tilt left", {kRLeft}, 1},
          {"Tilt right", {kRRight}, 1},
          {"Recalibrate", {kRecalAction}, 1}},
         5},
    };
    if (U.cap_commit) {
        U.focus_row = U.cap_row + 1;
        U.cap_commit = false;
    }
    const int want_focus = U.focus_row;
    U.focus_row = -1;
    int index = 0;
    for (const ControlGroup& group : groups) {
        heading(group.title);
        const int columns = keys ? 4 : 2;
        if (!ImGui::BeginTable(group.title, columns, ImGuiTableFlags_SizingStretchSame)) continue;
        ImGui::TableSetupColumn("action", ImGuiTableColumnFlags_WidthFixed, 200.0f);
        if (keys) {
            ImGui::TableSetupColumn("key", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("key2", ImGuiTableColumnFlags_WidthStretch);
        }
        ImGui::TableSetupColumn("pad", ImGuiTableColumnFlags_WidthStretch);
        for (int i = 0; i < group.count; i++) control_row(m, group.rows[i], keys, index++, want_focus);
        ImGui::EndTable();
    }
}

void load_gyro() {
    motion::Settings g;
    std::string v;
    bool saved = false, axis = false;
    for (const char* k : motion::kKeys)
        if (hostui::get(k, v)) {
            motion::from_kv(g, k, v);
            saved = true;
            axis |= !strcmp(k, "gyro.axis");
        }
    if (saved && !axis) motion::upgrade_from_first_release(g);
    motion::set_settings(g);
}

void stick_view(const char* name, float x, float y, float deadzone, float size) {
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(size, size + ImGui::GetTextLineHeight()));
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 center(origin.x + size * 0.5f, origin.y + size * 0.5f);
    const float radius = size * 0.5f - 3.0f;
    const ImU32 fill = ImGui::GetColorU32(ImGuiCol_FrameBg);
    const ImU32 edge = ImGui::GetColorU32(ImGuiCol_Border);
    const ImU32 quiet = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const ImU32 live = ImGui::GetColorU32(ImGuiCol_SliderGrab);
    draw->AddCircleFilled(center, radius, fill, 32);
    draw->AddCircle(center, radius, edge, 32, 1.5f);
    if (deadzone > 0.01f) draw->AddCircle(center, radius * deadzone, quiet, 32, 1.0f);
    draw->AddLine(ImVec2(center.x - 5.0f, center.y), ImVec2(center.x + 5.0f, center.y), quiet);
    draw->AddLine(ImVec2(center.x, center.y - 5.0f), ImVec2(center.x, center.y + 5.0f), quiet);
    const float mag = std::sqrt(x * x + y * y);
    float dx = x, dy = y;
    if (mag > 1.0f) {
        dx /= mag;
        dy /= mag;
    }
    const ImVec2 dot(center.x + dx * radius, center.y + dy * radius);
    draw->AddCircleFilled(dot, 4.0f, mag > deadzone ? live : quiet, 12);
    const ImVec2 label = ImGui::CalcTextSize(name);
    draw->AddText(ImVec2(center.x - label.x * 0.5f, origin.y + size), ImGui::GetColorU32(ImGuiCol_Text), name);
}

void trigger_view(const char* name, float value, float height) {
    const float width = ImGui::GetFrameHeight();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(width, height));
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const float bar = height - ImGui::GetTextLineHeight();
    const ImU32 fill = ImGui::GetColorU32(ImGuiCol_FrameBg);
    const ImU32 live = ImGui::GetColorU32(ImGuiCol_SliderGrab);
    draw->AddRectFilled(origin, ImVec2(origin.x + width, origin.y + bar), fill, 4.0f);
    const float amount = std::clamp(value, 0.0f, 1.0f) * bar;
    if (amount > 0.5f)
        draw->AddRectFilled(ImVec2(origin.x, origin.y + bar - amount), ImVec2(origin.x + width, origin.y + bar), live, 4.0f);
    const ImVec2 label = ImGui::CalcTextSize(name);
    draw->AddText(ImVec2(origin.x + (width - label.x) * 0.5f, origin.y + bar), ImGui::GetColorU32(ImGuiCol_Text), name);
}

void analog_view(int player, float deadzone) {
    float raw[input_map::kPadCount] = {};
    input::controller_values(player, raw);
    const float size = ImGui::GetFrameHeight() * 2.4f;
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    using input_map::kPadLSRight;
    using input_map::kPadLSLeft;
    using input_map::kPadLSDown;
    using input_map::kPadLSUp;
    using input_map::kPadRSRight;
    using input_map::kPadRSLeft;
    using input_map::kPadRSDown;
    using input_map::kPadRSUp;
    using input_map::kPadLT;
    using input_map::kPadRT;
    stick_view("Left", raw[kPadLSRight] - raw[kPadLSLeft], raw[kPadLSDown] - raw[kPadLSUp], deadzone, size);
    ImGui::SameLine(0.0f, gap);
    stick_view("Right", raw[kPadRSRight] - raw[kPadRSLeft], raw[kPadRSDown] - raw[kPadRSUp], deadzone, size);
    ImGui::SameLine(0.0f, gap * 2.0f);
    trigger_view(input_map::pad_short_label(kPadLT), raw[kPadLT], size + ImGui::GetTextLineHeight());
    ImGui::SameLine(0.0f, gap);
    trigger_view(input_map::pad_short_label(kPadRT), raw[kPadRT], size + ImGui::GetTextLineHeight());
    help("The ring on each stick is the dead zone. The dot lights up once the stick moves past it. "
         "The bars are the triggers.");
}

void tab_controls() {
    bool v;
    const bool has_pro = guest_has_pro_controller();
    if (input_map::sync_players()) input_map::set_sync_players(false);
    const int p = std::clamp(U.control_player, 0, input_map::kPlayers - 1);
    input_map::Mapping m = input_map::player(p);

    const float space = ImGui::GetStyle().ItemSpacing.x;
    const float stick = ImGui::GetFrameHeight() * 2.4f;
    const float preview_w = stick * 2.0f + ImGui::GetFrameHeight() * 2.0f + space * 4.0f;
    const float content_w = ImGui::GetContentRegionAvail().x;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::SetCursorScreenPos(ImVec2(origin.x + content_w - preview_w, origin.y));
    ImGui::BeginGroup();
    analog_view(p, m.deadzone);
    ImGui::EndGroup();
    const float preview_bottom = ImGui::GetItemRectMax().y;
    ImGui::SetCursorScreenPos(origin);
    ImGui::BeginChild("controls-header", ImVec2(std::max(220.0f, content_w - preview_w - space), 0.0f),
                      ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_NavFlattened,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBackground);

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Player");
    for (int i = 0; i < input_map::kPlayers; i++) {
#ifdef __ANDROID__
        flow::next(flow::check(std::to_string(i + 1).c_str()));
#else
        ImGui::SameLine();
#endif
        if (radio(std::to_string(i + 1).c_str(), p == i)) U.control_player = i;
        if (i == 0) help("The keyboard plays as Player 1. Each row is a key, a second key, and a controller button. A dash is an empty slot.");
    }
    {
        const auto devices = input::controllers();
        std::string current = "None";
        uint32_t current_id = 0;
        for (const auto& d : devices)
            if (d.player == p) {
                current = d.name;
                current_id = d.id;
            }
        std::map<std::string, int> names;
        for (const auto& d : devices) names[d.name]++;
        std::map<std::string, int> seen;
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Controller");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(360);
        if (ImGui::BeginCombo("##player-controller", current.c_str())) {
            if (ov_selectable("None", current_id == 0)) input::assign_controller(p, 0);
            for (const auto& d : devices) {
                std::string label = d.name;
                if (names[d.name] > 1) label += " " + std::to_string(++seen[d.name]);
                if (d.player >= 0 && d.player != p) label += " (Player " + std::to_string(d.player + 1) + ")";
                label += "##" + std::to_string(d.id);
                if (ov_selectable(label.c_str(), d.id == current_id)) input::assign_controller(p, d.id);
            }
            ImGui::EndCombo();
        }
        help("The controller for this player. Choosing one that another player has swaps them.");
    }

    ImGui::EndChild();
    ImGui::SetCursorScreenPos(ImVec2(origin.x, std::max(ImGui::GetItemRectMax().y, preview_bottom) + space));

    const bool keys = p == 0;

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Button names");
    const input_map::PadPrompt prompt = input_map::pad_prompt_choice();
    for (const input_map::PadPrompt choice :
         {input_map::PadPrompt::kAuto, input_map::PadPrompt::kNintendo, input_map::PadPrompt::kXbox,
          input_map::PadPrompt::kPlayStation}) {
#ifdef __ANDROID__
        flow::next(flow::check(input_map::pad_prompt_label(choice)));
#else
        ImGui::SameLine();
#endif
        if (radio(input_map::pad_prompt_label(choice), prompt == choice)) {
            input_map::set_pad_prompt(choice);
            hostui::post([choice] { hostui::set("padPrompt", input_map::pad_prompt_id(choice)); });
        }
    }
    help("Auto follows Player 1. Keyboard shows the bound key. Nintendo shows B, L, and +. Xbox shows LB and Start. PlayStation shows L1 and Options.");

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Glyphs");
    const input_map::PadPrompt glyph = input_map::pad_glyph_choice();
    for (const input_map::PadPrompt choice :
         {input_map::PadPrompt::kNintendo, input_map::PadPrompt::kXbox, input_map::PadPrompt::kPlayStation,
          input_map::PadPrompt::kKeyboard, input_map::PadPrompt::kAuto}) {
        char label[32];
        std::snprintf(label, sizeof label, "%s##glyph", input_map::pad_prompt_label(choice));
#ifdef __ANDROID__
        flow::next(flow::check(label));
#else
        ImGui::SameLine();
#endif
        if (radio(label, glyph == choice)) {
            input_map::set_pad_glyph(choice);
            hostui::post([choice] { hostui::set("padGlyph", input_map::pad_prompt_id(choice)); });
        }
    }
    help("Nintendo is the default and keeps the original pictures. Keyboard shows the bound key. Auto follows Player 1. Xbox shows LB and Start. PlayStation shows L1 and Options. Xbox, PlayStation, and Keyboard pictures keep the original badge and change the label.");

    std::string status;
    ImVec4 sc(0.70f, 0.78f, 0.84f, 1.0f);
    if (!U.cap_note.empty() && U.cap_action < 0) {
        status = U.cap_note;
    } else {
        int conflicts = 0;
        if (p == 0) {
            conflicts = input_map::conflict_count(m);
        } else {
            conflicts = pad_conflict_count(m);
        }
        if (conflicts) {
            sc = ImVec4(1.0f, 0.62f, 0.20f, 1.0f);
            status = std::to_string(conflicts) + " input(s) are bound to more than one action (orange).";
        }
    }
    note("These rows drive the GamePad, the Wii U Pro Controller, and the Wii Remote. "
         "On a Wii Remote, Jump is button 2, Run and menu Back are button 1, and Spin shakes the remote.");
    controls_list(m, keys);
    if (!status.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, sc);
        ImGui::TextUnformatted(status.c_str());
        ImGui::PopStyleColor();
    }
    if (U.gamepad_navigation.controller_active()) {
        char nav[128];
        std::snprintf(nav, sizeof nav, "%s rebind    %s clear    %s reset    %s closes an open list",
                      input_map::pad_short_label(input_map::kPadA), input_map::pad_short_label(input_map::kPadX),
                      input_map::pad_short_label(input_map::kPadY), input_map::pad_short_label(input_map::kPadB));
        ImGui::TextUnformatted(nav);
    } else {
        ImGui::TextUnformatted("Enter or click rebinds. Delete or right-click clears. Esc closes an open list.");
    }
    gyro_section();
    heading("Sticks");
    float dz = m.deadzone * 100.0f;
    const float stick_col = ImGui::GetCursorPosX() + field_label_width({"Stick dead zone"});
    field_label("Stick dead zone", stick_col);
#ifdef __ANDROID__
    const float gap = 24.0f;
    const float slider_least = ImGui::GetFontSize() * 6.0f;
    ImGui::SetNextItemWidth(flow::item_width(220.0f, "", slider_least));
#else
    ImGui::SetNextItemWidth(220);
#endif
    if (ImGui::SliderFloat("##stick-deadzone", &dz, 0.0f, 90.0f, "%.0f%%")) {
        m.deadzone = std::clamp(dz / 100.0f, 0.0f, 0.9f);
        input_map::set_player(p, m);
    }
    track_item("Stick dead zone");
    if (ImGui::IsItemFocused() && U.gamepad_navigation.controller_active() && U.cap_action < 0) {
        int dir = 0;
        if (U.values[input_map::kPadDLeft] > 0.5f || U.values[input_map::kPadLSLeft] > 0.5f) dir = -1;
        if (U.values[input_map::kPadDRight] > 0.5f || U.values[input_map::kPadLSRight] > 0.5f) dir = 1;
        if (dir == 0) {
            U.dz_hold = U.dz_step = -1;
        } else {
            const double now = now_s();
            if (U.dz_hold < 0) U.dz_hold = now;
            const double held = now - U.dz_hold;
            const double interval = held > 0.30 ? 0.08 : 10.0;
            if (U.dz_step < 0 || (held > 0.30 && now - U.dz_step >= interval)) {
                const float step = held > 0.45 ? 5.0f : 1.0f;
                dz = std::clamp(dz + dir * step, 0.0f, 90.0f);
                m.deadzone = dz / 100.0f;
                input_map::set_player(p, m);
                U.dz_step = now;
            }
        }
    }
    if (check("Invert right stick up/down", m.invert_camera_y, &v)) {
        m.invert_camera_y = v;
        input_map::set_player(p, m);
    }
#ifdef __ANDROID__
    flow::next(flow::check("Rumble"), gap);
#else
    ImGui::SameLine(0, 24);
#endif

    if (check("Rumble", rumble::enabled(), &v, input::has_rumble())) {
        rumble::set_enabled(v);
        hostui::post([v] { hostui::set("rumble", v ? "1" : "0"); });
    }
    help(input::has_rumble() ? "Controller vibration when the game asks for it. Off keeps the motors still."
                             : "Controller vibration: this host does not drive controller motors yet.");
#ifdef __ANDROID__
    flow::next(flow::button("Copy to other players"), gap);
#endif
    if (ov_button("Copy to other players")) input_map::copy_controller(p);
    help("Copies this player's controller buttons, stick dead zone, and up/down invert to the other players once. "
         "The keyboard stays with Player 1. Pick another player to change that controller.");
#ifdef __ANDROID__
    flow::next(flow::button("Reset to defaults"), gap);
#else
    ImGui::SameLine(0, 24);
#endif
    if (ov_button("Reset to defaults")) U.reset_confirm = true;
    if (U.cap_action < 0 && !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId) &&
        ImGui::IsKeyPressed(ImGuiKey_GamepadFaceUp, false))
        U.reset_confirm = true;

    heading("Controller type");
    note("%s", has_pro ? "The game asks which controller to use. 1 Player uses the Wii U GamePad. "
                         "1-5 Players uses a Wii U Pro Controller. In multiplayer the GamePad is Boost Mode."
                       : "The game asks which controller to use. 1 Player uses the Wii U GamePad. "
                         "1-5 Players uses a Wii Remote. This disc has no Pro Controller. "
                         "In multiplayer the GamePad is Boost Mode.");
#ifdef __ANDROID__
    heading("Touch controls");
    if (check("On-screen controls", touch_buttons::controls.load(), &v))
        hostui::post([v] {
            touch_buttons::controls = v;
            hostui::set("touchControls", v ? "1" : "0");
        });
    help("The buttons and sticks drawn over the game. The small button under the view button also shows or\n"
         "hides them; hold it to move and resize them.");
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Touch buttons");
    static const char* const touchNames[] = {"Automatic", "Always show", "Hide"};
    for (int i = touch_buttons::Automatic; i <= touch_buttons::Hide; i++) {
        if (i > touch_buttons::Automatic) flow::next(flow::check(touchNames[i]));
        char label[32];
        snprintf(label, sizeof label, "%s##touchbuttons", touchNames[i]);
        if (radio(label, touch_buttons::mode.load() == i))
            hostui::post([i] {
                touch_buttons::mode = i;
                hostui::set("touchButtons", std::to_string(i));
            });
    }
    help("Automatic hides the touch buttons while a controller is connected; a touch in the top left\n"
         "corner brings them back for a few seconds.");
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Phone vibration");
    static const char* const phoneNames[] = {"Off", "Touch controls", "No controller motor"};
    const bool phoneEditable = !phone_rumble::env_override();
    for (int i = phone_rumble::kOff; i <= phone_rumble::kFallback; i++) {
        if (i > phone_rumble::kOff) flow::next(flow::check(phoneNames[i]));
        char label[40];
        snprintf(label, sizeof label, "%s##phonerumble", phoneNames[i]);
        if (radio(label, phone_rumble::choice.load() == i, phoneEditable))
            hostui::post([i] {
                phone_rumble::choice = static_cast<phone_rumble::Mode>(i);
                hostui::set("phoneRumble", std::to_string(i));
            });
    }
    help(phoneEditable ? "Touch controls: the phone vibrates while you play with the on-screen controls.\n"
                         "No controller motor: also while the connected controller has no motor."
                       : "Set by NSMBU_PHONE_RUMBLE for this start.");
#endif
}

int saved_language() {
    std::string v;
    if (hostui::get("language", v) && !v.empty()) {
        int l = atoi(v.c_str());
        if (l >= 0 && l < game_lang::kLanguages) return l;
    }
    return 1;
}

void choose_language(int language) {
    U.language = language;
    hostui::post([language] { hostui::set("language", std::to_string(language)); });
}

void ask_restart(const char* why) {
    U.restart_why = why && *why ? why : "settings";
    U.restart_confirm = true;
}

void rebind_popup() {
    if (U.cap_action >= 0) ImGui::OpenPopup("##rebind");
    const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (!ImGui::BeginPopupModal("##rebind", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings)) return;
    if (U.cap_action < 0) {
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        return;
    }
    ImGui::Text("Rebinding: %s", input_map::action_label(U.cap_action));
    ImGui::TextUnformatted(U.cap_col == kColPad ? "Press a controller button, or move a stick most of the way."
                                               : "Press a key.");
    {
        char cancel[96];
        std::snprintf(cancel, sizeof cancel, "Hold %s for 1.5 seconds to cancel, or press Esc.",
                      input_map::pad_short_label(input_map::kPadMenu));
        ImGui::TextUnformatted(cancel);
    }
    if (U.cap_menu_hold >= 0) {
        char holding[48];
        std::snprintf(holding, sizeof holding, "Holding %s...", input_map::pad_short_label(input_map::kPadMenu));
        ImGui::TextUnformatted(holding);
    }
    if (!U.cap_note.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.62f, 0.20f, 1.0f));
        ImGui::TextUnformatted(U.cap_note.c_str());
        ImGui::PopStyleColor();
    }
    ImGui::EndPopup();
}

void reset_popup() {
    if (!U.reset_confirm) return;
    ImGui::OpenPopup("Reset controls?###reset-controls");
    const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    if (!ImGui::BeginPopupModal("Reset controls?###reset-controls", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
    ImGui::TextUnformatted("Reset this player's controls to the defaults?");
    if (ov_button("Keep", ImVec2(140, 0)) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false) ||
        ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        U.reset_confirm = false;
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ov_button("Reset", ImVec2(140, 0))) {
        input_map::set_player(U.control_player, input_map::Mapping::defaults());
        U.reset_confirm = false;
        ImGui::CloseCurrentPopup();
    }
    ImGui::SetItemDefaultFocus();
    ImGui::EndPopup();
}

bool missing_menu_buttons() {
    for (int i = 0; i < input_map::kPlayers; i++) {
        const input_map::Mapping m = input_map::player(i);
        const bool keys = i == 0;
        auto bound = [&](int a) {
            if (m.pad[a] != input_map::kPadNone) return true;
            return keys && (m.keys[a][0] != input_map::kNoKey || m.keys[a][1] != input_map::kNoKey);
        };
        if (!bound(input_map::kA) || !bound(input_map::kB)) return true;
    }
    return false;
}

void exit_popup() {
    if (!U.exit_warn) return;
    ImGui::OpenPopup("Leave controls?###leave-controls");
    const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    if (!ImGui::BeginPopupModal("Leave controls?###leave-controls", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
    ImGui::TextUnformatted("Jump or Back has nothing set. Leave anyway?");
    const bool armed = !U.popup_block;
    U.popup_block = false;
    ImGui::SetKeyboardFocusHere();
    const bool stay = ov_button("Stay", ImVec2(140, 0));
    if (armed && (stay || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false) ||
                  ImGui::IsKeyPressed(ImGuiKey_Escape, false))) {
        U.exit_warn = false;
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ov_button("Leave", ImVec2(140, 0))) {
        U.exit_warn = false;
        U.allow_close = true;
        ImGui::CloseCurrentPopup();
        set_open(false);
    }
    ImGui::EndPopup();
}

void restart_confirm() {
    if (!U.restart_confirm) return;
    ImGui::OpenPopup("Restart the game?###restart");
    const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    if (!ImGui::BeginPopupModal("Restart the game?###restart", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28.0f);
    ImGui::TextWrapped("%s This relaunches the app. Progress since your last save is lost.", U.restart_why.c_str());
    ImGui::PopTextWrapPos();
    if (ov_button("Restart now", ImVec2(140, 0))) {
        U.restart_confirm = false;
        ImGui::CloseCurrentPopup();
        hostui::post([] { render::restart(); });
    }
    ImGui::SameLine();
    if (ov_button("Cancel", ImVec2(140, 0))) {
        U.restart_confirm = false;
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

void restart_button(const char* why) {
    if (ov_button("Restart now")) ask_restart(why);
}

void tab_debug() {
    bool v;
    heading("Logs");
    note("For a bug report. Each box adds many lines to nsmbu.log, and the game runs slower. Turn the box off after you save the log.");
    static const char* const tips[] = {
        "Frame pace, interpolation, slow frames, and renderer stats. This slows the game the most, and the log grows the fastest.",
        "Texture updates and surface invalidation.",
        "Controller buttons, gyro, and rumble.",
        "Voice starts and how many voices play.",
        "Long thread waits and vsync.",
    };
    ImGui::PushID("logs");
    for (int i = 0; i < log_detail::kCount; i++) {
        const auto c = (log_detail::Category)i;
        const bool locked = log_detail::env_forced(c);
        ImGui::PushID(log_detail::setting_key(c));
        if (check(log_detail::label(c), log_detail::on(c), &v, !locked)) {
            log_detail::set_chosen(c, v);
            const char* key = log_detail::setting_key(c);
            hostui::post([key, v] { hostui::set(key, v ? "1" : "0"); });
            LOG("[log] %s %s", log_detail::label(c), v ? "on" : "off");
        }
        if (locked) help("An environment variable is set for this start and takes precedence.");
        else help(tips[i]);
        ImGui::PopID();
    }
    ImGui::PopID();

    heading("World map");
    if (check("Settings button on the start menu", map_menu::enabled(), &v)) {
        map_menu::set_enabled(v);
        hostui::post([v] { hostui::set("mapMenuSettings", v ? "1" : "0"); });
    }
    help("Off until you turn it on. Open the world-map start menu again after a change. A or Enter on Settings opens this overlay. A restart restores the original menu.");

    heading("Course debug");
    const bool env_locked = env::COLLISION_VIEWER.present();
    if (check("Collision Viewer", collision_wireframe::enabled(), &v, !env_locked)) {
        collision_wireframe::set_enabled(v);
        hostui::post([v] { hostui::set("collisionViewer", v ? "1" : "0"); });
    }
    if (env_locked) help("NSMBU_COLLISION_VIEWER is set for this start and takes precedence.");
    else help("Draw solid tiles in blue and actor hitboxes in red over the course.");
}

#ifdef __ANDROID__
static void open_installer() {
    auto* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    if (!env) return;
    jobject activity = static_cast<jobject>(SDL_GetAndroidActivity());
    if (!activity) return;
    if (jclass cls = env->GetObjectClass(activity)) {
        if (jmethodID method = env->GetStaticMethodID(cls, "openInstaller", "()V"))
            env->CallStaticVoidMethod(cls, method);
        env->DeleteLocalRef(cls);
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(activity);
}

void tab_android() {
    heading("Installer");
    if (ov_button("Quit to the installer")) open_installer();
    help("Leaves the game and opens the installer.");
    note("The app icon skips the installer once a game is ready.");
    note("A new version of the app opens the installer. The next open of that version starts the game.");
    help("Rebuild the game there runs setup again. Long-press the app icon and choose Game setup to open it yourself.");
}
#endif

void tab_about() {
    const char* env = env::LANGUAGE();
    const bool env_set = env && *env;
    char* end = nullptr;
    const long env_value = env_set ? strtol(env, &end, 10) : 1;
    const int env_language = env_set && !*end && env_value >= 0 && env_value < game_lang::kLanguages ? (int)env_value : 1;
    if (U.language < 0) {
        U.language = game_lang::usable(saved_language());
        const game_lang::Start now = game_lang::current();
        U.language_at_start = now.language;
        if (U.language_at_start < 0) {
            const game_lang::Start s = game_lang::choose(env_set ? env_language : U.language);
            U.language_at_start = s.language;
        }
    }
    heading("Console language (applies after a restart)");
    note("The game picks its text language from the console language. Only languages on this disc are listed.");
    ImGui::BeginDisabled(env_set);
    int col = 0;
    for (int i : {1, 2, 5, 3, 4, 8, 9, 10, 7, 0, 6, 11}) {
        if (!game_lang::carried(i)) continue;
        if (col % 3 != 0) ImGui::SameLine();
        if (radio(game_lang::name(i), U.language == i)) choose_language(i);
        col++;
    }
    ImGui::EndDisabled();
    if (env_set) {
        note("NSMBU_LANGUAGE=%s is set for this start and takes precedence.", env);
    } else if (U.language != U.language_at_start) {
        warn("%s is saved. Restart to apply it: the game reads the console language only when it starts.",
             game_lang::name(U.language));
        restart_button("Apply the console language.");
    }
}

static const ImVec4 kPerfOutLabel(1.0f, 1.0f, 1.0f, 1.0f);
static const ImVec4 kPerfGameCpuLabel(0.45f, 0.65f, 1.0f, 1.0f);
static const ImVec4 kPerfRenderCpuLabel(0.55f, 0.75f, 1.0f, 1.0f);
static const ImVec4 kPerfGpuLabel(0.45f, 0.95f, 0.55f, 1.0f);
static const ImVec4 kPerfWaitLabel(0.95f, 0.85f, 0.35f, 1.0f);
static const ImVec4 kPerfValue(1.0f, 1.0f, 1.0f, 1.0f);

static constexpr float kPerfLabelW = 122.0f;
static constexpr float kPerfValueW = 188.0f;
static constexpr ImGuiTableFlags kPerfTableFlags =
    ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoBordersInBody | ImGuiTableFlags_NoPadOuterX;

static void perf_label_value(const char* label, const ImVec4& labelColor, const char* value,
                             const ImVec4& valueColor = kPerfValue) {
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 1.0f));
    ImGui::PushID(label);
    if (ImGui::BeginTable("pv", 2, kPerfTableFlags, ImVec2(0, 0))) {
        ImGui::TableSetupColumn("l", ImGuiTableColumnFlags_WidthFixed, kPerfLabelW);
        ImGui::TableSetupColumn("v", ImGuiTableColumnFlags_WidthFixed, kPerfValueW);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextColored(labelColor, "%s", label);
        ImGui::TableSetColumnIndex(1);
        ImGui::TextColored(valueColor, "%s", value);
        ImGui::EndTable();
    }
    ImGui::PopID();
    ImGui::PopStyleVar();
}

static void perf_output_row(double fps, float frameMs, float worstMs, double avgFps, float low1Fps, bool showAvg) {
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 1.0f));
    if (ImGui::BeginTable("##perf_out", 4, kPerfTableFlags)) {
        ImGui::TableSetupColumn("l", ImGuiTableColumnFlags_WidthFixed, kPerfLabelW);
        ImGui::TableSetupColumn("a", ImGuiTableColumnFlags_WidthFixed, 56.0f);
        ImGui::TableSetupColumn("b", ImGuiTableColumnFlags_WidthFixed, 56.0f);
        ImGui::TableSetupColumn("c", ImGuiTableColumnFlags_WidthFixed, 56.0f);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextColored(kPerfOutLabel, "FPS / AVG / 1%%");
        ImGui::TableSetColumnIndex(1);
        ImGui::TextColored(kPerfValue, "%.1f", fps);
        ImGui::TableSetColumnIndex(2);
        if (showAvg) ImGui::TextColored(kPerfValue, "%.1f", avgFps);
        ImGui::TableSetColumnIndex(3);
        if (low1Fps > 0) ImGui::TextColored(kPerfValue, "%.1f", low1Fps);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextColored(kPerfOutLabel, "ms / max");
        ImGui::TableSetColumnIndex(1);
        ImGui::TextColored(kPerfValue, "%.1f", frameMs);
        ImGui::TableSetColumnIndex(2);
        ImGui::TextColored(kPerfValue, "%.1f", worstMs);
        ImGui::EndTable();
    }
    ImGui::PopStyleVar();
}

static void perf_logic_row(double rate) {
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 1.0f));
    if (ImGui::BeginTable("##perf_logic", 3, kPerfTableFlags)) {
        ImGui::TableSetupColumn("l", ImGuiTableColumnFlags_WidthFixed, kPerfLabelW);
        ImGui::TableSetupColumn("rate", ImGuiTableColumnFlags_WidthFixed, 62.0f);
        ImGui::TableSetupColumn("unit", ImGuiTableColumnFlags_WidthFixed, 56.0f);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextColored(kPerfOutLabel, "Logic");
        ImGui::TableSetColumnIndex(1);
        ImGui::TextColored(kPerfValue, "%.1f/60", rate);
        ImGui::TableSetColumnIndex(2);
        ImGui::TextColored(kPerfValue, "steps/s");
        ImGui::EndTable();
    }
    ImGui::PopStyleVar();
}

static void perf_metric_row(const char* label, const ImVec4& labelColor, const perf::Metric& m) {
    char buf[64];
    if (!m.count) snprintf(buf, sizeof buf, "n/a");
    else snprintf(buf, sizeof buf, "%.2f ms  avg %.2f", m.current, m.average());
    perf_label_value(label, labelColor, buf);
}

static float perf_graph_target_ms() {
    const int out = interp::mode() ? std::max(30, interp::output_fps()) : 60;
    return 1000.0f / (float)out;
}

static ImU32 perf_graph_color(float ms) {
    const float target = perf_graph_target_ms();
    if (ms <= target * 1.08f) return IM_COL32(90, 230, 140, 255);
    if (ms <= target * 1.5f) return IM_COL32(255, 225, 90, 255);
    return IM_COL32(255, 110, 95, 255);
}

static void perf_frame_graph() {
    const float w = ImGui::GetContentRegionAvail().x;
    const float h = 22.0f;
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, h));

    constexpr int kCount = FrameHistory::kGraphPoints;
    constexpr float kMin = 0.0f;
    constexpr float kMax = 50.0f;
    const float invScale = 1.0f / (kMax - kMin);

    auto sample = [&](int idx) -> float { return U.frames.line_ms(idx); };
    auto yAt = [&](float v) { return p0.y + h * (1.0f - std::clamp((v - kMin) * invScale, 0.0f, 1.0f)); };

    ImVec2 pts[kCount];
    ImU32 segCol[kCount];
    for (int i = 0; i < kCount; i++) {
        const float t = (float)i / (float)(kCount - 1);
        const float ms = sample(i);
        pts[i] = ImVec2(p0.x + t * w, yAt(ms));
        if (i == 0) continue;
        segCol[i - 1] = perf_graph_color(0.5f * (sample(i - 1) + ms));
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->PushClipRect(p0, ImVec2(p0.x + w, p0.y + h), true);
    constexpr float kTh = 1.5f;
    int run = 0;
    ImU32 col = segCol[0];
    for (int s = 1; s < kCount - 1; s++) {
        if (segCol[s] == col) continue;
        dl->AddPolyline(pts + run, s - run + 1, col, kTh);
        run = s;
        col = segCol[s];
    }
    dl->AddPolyline(pts + run, kCount - run, col, kTh);
    dl->PopClipRect();
}

void perf_window(bool menu_open) {
    const double t = now_s();
    static struct {
        perf::Snapshot snap;
        double fps = 0, logic = 0, logic_rate = 60;
        float avg_ms = 0, worst = 0, low1 = 0, fps_f = 0;
        double refresh_t0 = 0;
        int slow_windows = 0;
        bool slow = false;
    } shown;
    if (shown.refresh_t0 == 0 || t - shown.refresh_t0 >= 0.5) {
        U.frames.compute(t, shown.avg_ms, shown.worst, shown.fps_f, shown.logic, shown.low1);
        shown.fps = shown.fps_f;
        shown.snap = perf::snapshot();
        static double logic_t0 = 0;
        static uint64_t logic_s0 = 0;
        if (logic_t0 == 0 || t - logic_t0 < 0) {
            logic_t0 = t;
            logic_s0 = interp::logic_steps();
        } else {
            shown.logic_rate = (double)(interp::logic_steps() - logic_s0) / (t - logic_t0);
            logic_t0 = t;
            logic_s0 = interp::logic_steps();
            shown.slow_windows =
                shown.logic_rate > 1 && shown.logic_rate < 58.0 ? shown.slow_windows + 1 : 0;
            shown.slow = shown.slow ? shown.logic_rate > 1 && shown.logic_rate < 59.0 : shown.slow_windows >= 2;
        }
        shown.refresh_t0 = t;
    }

    const bool fps_only = perf_mode() == PerfMode::Fps;
    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.80f);
    if (!fps_only) ImGui::SetNextWindowSizeConstraints(ImVec2(330, 0), ImVec2(520, 10000));
    ImGuiWindowFlags fl = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                          ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoInputs;
    if (ImGui::Begin("##perf", nullptr, fl)) {
        if (fps_only) {
            ImGui::TextColored(kPerfValue, "%.1f FPS", shown.fps);
        } else {
            const double avg_fps = shown.avg_ms > 0 ? 1000.0 / shown.avg_ms : 0;
            perf_output_row(shown.fps, shown.avg_ms, shown.worst, avg_fps, shown.low1, avg_fps > 0);
            ImGui::Spacing();
            if (shown.slow && interp::mode() == 1 && !interp::paced_interpolation())
                ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "Slow motion: %.1f of 60 logic steps/s. Turn on Keep game speed",
                                    shown.logic_rate);
            perf_logic_row(shown.logic);
            perf_frame_graph();
            perf_metric_row("Game CPU", kPerfGameCpuLabel, shown.snap.game);
            perf_metric_row("Render CPU", kPerfRenderCpuLabel, shown.snap.render);
            perf_metric_row("GPU interval", kPerfGpuLabel, shown.snap.gpu);
#ifdef __ANDROID__
            static AndroidTelemetry telemetry;
            static double next_read = 0;
            if (t >= next_read) {
                telemetry.read();
                next_read = t + 0.5;
            }
            if (telemetry.busy >= 0) {
                char load[32];
                snprintf(load, sizeof load, "%.0f%%", telemetry.busy);
                perf_label_value("GPU load", kPerfGpuLabel, load);
            }
            for (const auto& [name, value] : telemetry.temperatures) {
                char line[64];
                snprintf(line, sizeof line, "%.1f C", value);
                perf_label_value(name.c_str(), kPerfGpuLabel, line);
            }
#endif
        }

        rprof::Breakdown b;
        if (!fps_only && rprof::latest_breakdown(b)) {
            ImGui::Spacing();
            ImGui::SeparatorText("Per-frame waits");
            struct Row {
                const char* name;
                double ms;
            };
            Row rows[] = {
                {"GPU queue wait", b.gpuWaitMs},
                {"Renderer CPU", b.renderCpuMs},
                {"Present wait", b.acquireMs + b.presentMs},
                {"Game sync", b.gameSyncMs},
                {"Write-back read", b.wbReadMs},
                {"Renderer idle", b.renderIdleMs},
            };
            std::sort(std::begin(rows), std::end(rows), [](const Row& a, const Row& r) { return a.ms > r.ms; });
            int shown = 0;
            for (const Row& r : rows) {
                if (r.ms < 0.1 || shown >= 5) continue;
                char val[32];
                snprintf(val, sizeof val, "%.2f ms", r.ms);
                perf_label_value(r.name, kPerfWaitLabel, val);
                ++shown;
            }
            char up[48];
            snprintf(up, sizeof up, "%.1f MiB/frame", b.uploadMiB);
            perf_label_value("Texture uploads", kPerfWaitLabel, up);
        }
    }
    ImGui::End();
    (void)menu_open;
}

static ImGuiID g_settings_close_id = 0;
static ImGuiID g_settings_tab_ids[kTabs] = {};
static bool g_settings_focus_tab = false;

static bool settings_nav_on_tab(ImGuiID id) {
    if (!id) return false;
    for (int i = 0; i < kTabs; i++)
        if (g_settings_tab_ids[i] == id) return true;
    return false;
}

static bool settings_nav_up() {
    return controller_pressed(input_map::kPadDUp) || controller_pressed(input_map::kPadLSUp) ||
           ImGui::IsKeyPressed(ImGuiKey_UpArrow, false);
}
static bool settings_nav_down() {
    return controller_pressed(input_map::kPadDDown) || controller_pressed(input_map::kPadLSDown) ||
           ImGui::IsKeyPressed(ImGuiKey_DownArrow, false);
}
static bool settings_nav_right() {
    return controller_pressed(input_map::kPadDRight) || controller_pressed(input_map::kPadLSRight) ||
           ImGui::IsKeyPressed(ImGuiKey_RightArrow, false);
}
static bool settings_nav_left() {
    return controller_pressed(input_map::kPadDLeft) || controller_pressed(input_map::kPadLSLeft) ||
           ImGui::IsKeyPressed(ImGuiKey_LeftArrow, false);
}

static void settings_nav_focus(ImGuiID id, ImGuiWindow* window) {
    if (!id || !window) return;
    ImGui::SetFocusID(id, window);
    ImGui::SetNavCursorVisibleAfterMove();
}

static ImGuiWindow* settings_nav_window() {
    ImGuiContext* ctx = ImGui::GetCurrentContext();
    return ctx ? ImGui::FindWindowByName(app_title::kSettings) : nullptr;
}

// Run before ImGui::NewFrame so D-pad Up does not drop into the page child first.
static ImGuiWindowFlags settings_page_flags() {
    ImGuiWindowFlags fl = ImGuiWindowFlags_NoBackground;
    const ImGuiID nav = ImGui::GetFocusID();
    if (g_settings_close_focused || (g_settings_close_id && nav == g_settings_close_id))
        fl |= ImGuiWindowFlags_NoNavInputs;
    return fl;
}

static void settings_nav_cancel_move() {
    ImGuiContext& g = *GImGui;
    g.NavMoveDir = ImGuiDir_None;
    g.NavMoveScoringItems = 0;
    g.NavMoveSubmitted = false;
    g.NavMoveResultLocal.ID = 0;
    g.NavMoveResultOther.ID = 0;
}

static void settings_nav_leave_close(ImGuiTabBar* tab_bar) {
    if (!tab_bar || !g_settings_tab_ids[U.tab]) return;
    const ImGuiID nav = ImGui::GetFocusID();
    if (!(g_settings_close_focused || (g_settings_close_id && nav == g_settings_close_id))) return;
    if (!settings_nav_down() && !settings_nav_left()) return;
    ImGui::TabBarQueueFocus(tab_bar, kTabNames[U.tab]);
    settings_nav_focus(g_settings_tab_ids[U.tab], ImGui::GetCurrentWindow());
    settings_nav_cancel_move();
    g_settings_close_focused = false;
    g_settings_eat_nav_step = true;
    if (controller_down(input_map::kPadDDown) || controller_down(input_map::kPadLSDown)) g_settings_wait_down_release = true;
}

static void settings_nav_leave_close_pills() {
    if (!g_settings_tab_ids[U.tab]) return;
    const ImGuiID nav = ImGui::GetFocusID();
    if (!(g_settings_close_focused || (g_settings_close_id && nav == g_settings_close_id))) return;
    if (!settings_nav_down() && !settings_nav_left()) return;
    settings_nav_focus(g_settings_tab_ids[U.tab], ImGui::GetCurrentWindow());
    settings_nav_cancel_move();
    g_settings_close_focused = false;
    g_settings_eat_nav_step = true;
    if (controller_down(input_map::kPadDDown) || controller_down(input_map::kPadLSDown)) g_settings_wait_down_release = true;
}

static bool settings_popup_open() {
    return ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
}

static void settings_nav_preact() {
    ImGuiContext* ctx = ImGui::GetCurrentContext();
    ImGuiWindow* win = settings_nav_window();
    if (!ctx || !win) return;
    if (settings_popup_open()) return;
    const ImGuiID nav = ctx->NavId;
    const bool on_tab = settings_nav_on_tab(nav) || !ctx->NavIdIsAlive || g_settings_focus_tab;
    if (g_settings_close_id && on_tab &&
        (settings_nav_up() || (settings_nav_right() && nav == g_settings_tab_ids[kTabs - 1]))) {
        settings_nav_focus(g_settings_close_id, win);
        g_settings_close_focused = true;
        g_settings_eat_nav_step = true;
    }
    else if ((nav == g_settings_close_id || g_settings_close_focused) &&
             (settings_nav_down() || settings_nav_left()) && g_settings_tab_ids[U.tab]) {
        settings_nav_focus(g_settings_tab_ids[U.tab], win);
        g_settings_close_focused = false;
        g_settings_eat_nav_step = true;
        if (settings_nav_down()) g_settings_wait_down_release = true;
    }
}

static void settings_nav_revive_tab() {
    if (settings_popup_open()) return;
    if (!g_settings_tab_ids[U.tab]) return;
    if (!g_settings_focus_tab && ImGui::GetCurrentContext()->NavIdIsAlive) return;
    if (settings_nav_on_tab(ImGui::GetFocusID()) || ImGui::GetFocusID() == g_settings_close_id) {
        g_settings_focus_tab = false;
        return;
    }
    settings_nav_focus(g_settings_tab_ids[U.tab], ImGui::GetCurrentWindow());
    g_settings_focus_tab = false;
}

static bool settings_close_button_at(bool& open, float size, ImVec2 at) {
    const ImVec2 cursor = ImGui::GetCursorScreenPos();
    const ImVec2 win = ImGui::GetWindowPos();
    ImGui::PushClipRect(win, ImVec2(win.x + ImGui::GetWindowWidth(), win.y + ImGui::GetWindowHeight()), false);
    ImGui::SetCursorScreenPos(at);
    const bool pressed = ImGui::InvisibleButton("##settings-close", ImVec2(size, size));
    g_settings_close_id = ImGui::GetItemID();
    track_item("Close##settings-close");
    const bool hot = ImGui::IsItemHovered() || ImGui::IsItemActive() || ImGui::GetFocusID() == g_settings_close_id;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (hot)
        dl->AddRectFilled(at, ImVec2(at.x + size, at.y + size),
                          ImGui::GetColorU32(ImGui::IsItemActive() ? ImGuiCol_ButtonActive : ImGuiCol_ButtonHovered));
    if (ImGui::GetFocusID() == g_settings_close_id)
        dl->AddRect(at, ImVec2(at.x + size, at.y + size), ImGui::GetColorU32(ImGuiCol_NavCursor), 0.0f, 2.0f);
    const ImVec2 c(at.x + size * 0.5f, at.y + size * 0.5f);
    const float e = size * 0.22f;
    const float th = std::max(2.0f, size * 0.08f);
    const ImU32 col = ImGui::GetColorU32(ImGuiCol_Text);
    dl->AddLine(ImVec2(c.x - e, c.y - e), ImVec2(c.x + e, c.y + e), col, th);
    dl->AddLine(ImVec2(c.x + e, c.y - e), ImVec2(c.x - e, c.y + e), col, th);
    ImGui::PopClipRect();
    ImGui::SetCursorScreenPos(cursor);
    if (pressed) open = false;
    return pressed;
}

static void settings_header_row(bool& open, float top_y, float close_sz) {
    const float pad = ImGui::GetStyle().WindowPadding.x;
    const float width = ImGui::GetWindowWidth() - pad * 2.0f;
    ImGui::SetCursorPos(ImVec2(pad, top_y));
    ImGui::Dummy(ImVec2(width, close_sz));
    const ImVec2 row_min = ImGui::GetItemRectMin();
    const ImVec2 row_max = ImGui::GetItemRectMax();

    char banner[96];
    window_title::format_settings_banner(banner, sizeof banner);
    if (banner[0]) {
        const ImVec2 text = ImGui::CalcTextSize(banner);
        const float gap = pad * 0.5f;
        const float close_left = row_max.x - close_sz;
        const float text_x = std::max(row_min.x, close_left - gap - text.x);
        const float text_y = row_min.y + (close_sz - text.y) * 0.5f;
        const ImU32 col = ImGui::GetColorU32(ImGuiCol_TextDisabled);
        ImGui::GetWindowDrawList()->AddText(ImVec2(text_x, text_y), col, banner);
    }

    settings_close_button_at(open, close_sz, ImVec2(row_max.x - close_sz, row_min.y));
    ImGui::SetCursorPos(ImVec2(pad, top_y + close_sz));
}

#ifdef __ANDROID__
void touch_drag_scroll() {
    ImGuiIO& io = ImGui::GetIO();
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) return;
    if (window->ScrollMax.y <= 0.0f) return;
    if (!window->InnerRect.Contains(io.MousePos)) return;
    if (window->ScrollbarY && io.MousePos.x >= window->InnerRect.Max.x - window->ScrollbarSizes.x) return;
    if (!ImGui::IsMouseDragging(ImGuiMouseButton_Left, 6.0f)) return;
    ImGui::ClearActiveID();
    const float y = std::clamp(window->Scroll.y - io.MouseDelta.y, 0.0f, window->ScrollMax.y);
    window->Scroll.y = y;
    window->ScrollTarget.y = y;
    window->ScrollTargetCenterRatio.y = 0.0f;
    window->ScrollTargetEdgeSnapDist.y = 0.0f;
}

void settings_tab_button(int i) {
    if (i) flow::next(flow::button(kTabNames[i]));
    const bool on = U.tab == i;
    const ImVec4 face = ImGui::GetStyleColorVec4(on ? ImGuiCol_TabSelected : ImGuiCol_Button);
    ImGui::PushStyleColor(ImGuiCol_Button, face);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, face);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, face);
    const bool pressed = ov_button(kTabNames[i]);
    g_settings_tab_ids[i] = ImGui::GetItemID();
    const bool tapped = ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    ImGui::PopStyleColor(3);
    if ((pressed || tapped) && U.tab != i) {
        U.cap_action = -1;
        g_capturing_keys = false;
        U.cap_note.clear();
        U.tab = i;
        g_tab_pub.store(i, std::memory_order_relaxed);
    }
}
#endif

void quit_dialog_frame() {
    static double asked = -1;
    static const quitprompt::Answer test =
        quitprompt::test_answer([](const env::Var& v) { return v(); });
    if (!g_quit_dialog.load()) {
        asked = -1;
        return;
    }
    if (asked < 0) asked = ImGui::GetTime();
    quit::Answer forced = quit::Answer::None;
    if (ImGui::GetTime() - asked >= 1.5) {
        if (test == quitprompt::Answer::Quit) forced = quit::Answer::Quit;
        if (test == quitprompt::Answer::Cancel) forced = quit::Answer::Cancel;
    }
    const bool chord = overlay_shortcuts::quit_hold_chord(input_map::current(), U.values);
    const bool back = !chord && controller_pressed(input_map::kPadB);
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->Pos);
    ImGui::SetNextWindowSize(vp->Size);
    ImGui::Begin("##quit_dialog_host", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoInputs);
    const auto answer = quit::dialog(true, ss::in_gameplay(), back, forced, !chord);
    ImGui::End();
    if (answer == quit::Answer::None) return;
    asked = -1;
    g_quit_dialog.store(false);
    if (answer == quit::Answer::Cancel) {
        LOG("[quit] answer: Cancel; the game keeps running");
        return;
    }
    LOG("[quit] answer: Quit");
    hostui::post([] { hostui::quit(); });
}

void settings_window() {
    ImGuiIO& io = ImGui::GetIO();
    const ImVec2 ds = io.DisplaySize;
#ifdef __ANDROID__
    const ImVec2 size(ds.x * 0.98f, ds.y * 0.97f);
#else
    const ImVec2 size(std::min(1040.0f, ds.x * 0.96f), std::min(620.0f, ds.y * 0.92f));
#endif
    ImGui::SetNextWindowPos(ImVec2(ds.x * 0.5f, ds.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    ImGuiWindowFlags fl = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                          ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoTitleBar;
    bool open = true;
    if (U.just_opened) {
        ImGui::SetNextWindowFocus();
        U.just_opened = false;
    }
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
#ifdef __ANDROID__
    const ImGuiStyle& style = ImGui::GetStyle();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(style.WindowPadding.x, 5.0f));
#endif
    push_settings_glass();
    const bool begun = ImGui::Begin(app_title::kSettings, &open, fl);
#ifdef __ANDROID__
    ImGui::PopStyleVar();
#endif
    ImGui::PopStyleVar();
    if (begun) {
        const float pad = ImGui::GetStyle().WindowPadding.x;
        const float close_sz = ImGui::GetFrameHeight();
        const float top = ImGui::GetCursorPosY();
        settings_header_row(open, top, close_sz);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + ImGui::GetStyle().ItemInnerSpacing.y);
        ImGui::PushItemWidth(ImGui::GetWindowWidth() - pad * 2.0f);
        if (U.cap_action < 0 && !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId)) {
            if (controller_pressed(input_map::kPadLB)) U.select_tab = (U.tab + kTabs - 1) % kTabs;
            if (controller_pressed(input_map::kPadRB)) U.select_tab = (U.tab + 1) % kTabs;
        }
#ifdef __ANDROID__
        if (U.select_tab >= 0 && U.select_tab < kTabs && U.select_tab != U.tab) {
            U.cap_action = -1;
            g_capturing_keys = false;
            U.cap_note.clear();
            U.tab = U.select_tab;
            g_tab_pub.store(U.tab, std::memory_order_relaxed);
        }
        U.select_tab = -1;
        for (int i = 0; i < kTabs; i++) settings_tab_button(i);
        settings_nav_leave_close_pills();
        if (U.tab == kSaves) tab_saves_header();
        ImGui::BeginChild("page", ImVec2(0, 0), ImGuiChildFlags_NavFlattened, settings_page_flags());
        switch (U.tab) {
        case kControls: tab_controls(); break;
        case kGraphics: tab_graphics(); break;
        case kDisplay: tab_display(); break;
        case kAudio: tab_audio(); break;
        case kSaves: tab_saves_page(); break;
        case kMods: tab_mods(); break;
        case kCheats: tab_cheats(); break;
        case kAbout: tab_about(); break;
        case kDebug: tab_debug(); break;
        case kAndroid: tab_android(); break;
        }
        touch_drag_scroll();
        ImGui::EndChild();
#else
        if (ImGui::BeginTabBar("tabs", ImGuiTabBarFlags_FittingPolicyShrink)) {
            for (int i = 0; i < kTabs; i++) {
                ImGuiTabItemFlags f = U.select_tab == i ? ImGuiTabItemFlags_SetSelected : 0;
                g_settings_tab_ids[i] = ImGui::GetCurrentWindow()->GetID(kTabNames[i]);
                const bool tab_open = ImGui::BeginTabItem(kTabNames[i], nullptr, f);
                if (tab_open) {
                    if (U.tab != i) U.cap_action = -1, g_capturing_keys = false, U.cap_note.clear();
                    U.tab = i;
                    g_tab_pub.store(i, std::memory_order_relaxed);
                    if (i == kSaves) tab_saves_header();
                    ImGui::BeginChild("page", ImVec2(0, 0), ImGuiChildFlags_NavFlattened, settings_page_flags());
                    switch (i) {
                    case kControls: tab_controls(); break;
                    case kGraphics: tab_graphics(); break;
                    case kDisplay: tab_display(); break;
                    case kAudio: tab_audio(); break;
                    case kSaves: tab_saves_page(); break;
                    case kMods: tab_mods(); break;
                    case kCheats: tab_cheats(); break;
                    case kAbout: tab_about(); break;
                    case kDebug: tab_debug(); break;
                    }
                    ImGui::EndChild();
                    ImGui::EndTabItem();
                }
            }
            U.select_tab = -1;
            settings_nav_leave_close(ImGui::GetCurrentTabBar());
            ImGui::EndTabBar();
        }
#endif
        settings_nav_revive_tab();
        g_settings_close_focused = g_settings_close_id && ImGui::GetFocusID() == g_settings_close_id;
        ImGui::PopItemWidth();
        restart_confirm();
        rebind_popup();
        reset_popup();
        exit_popup();
    }
    ImGui::End();
    pop_settings_glass();

    if (!open) set_open(false);
}

}

void tick_start_select_chord(const float* pad_values) {
    if (g_no_host || !pad_values) return;
    using namespace overlay_shortcuts;
    const input_map::Mapping m = input_map::current();
    const bool chord = quit_hold_chord(m, pad_values);
    const double now = now_s();
    static double since = -1;
    static double release_at = -1;
    static bool quit_fired = false;
    static bool prev_chord = false;
    if (chord) {
        release_at = -1;
        if (since < 0) since = now;
        if (!quit_fired && !g_capturing_keys.load() && now - since >= kQuitHoldSeconds) {
            quit_fired = true;
            g_quit_dialog.store(true, std::memory_order_release);
            LOG("[quit] controller: Start and Select held");
        }
    } else {
        if (prev_chord && since >= 0 && !quit_fired) release_at = now;
        const bool in_grace = release_at >= 0 && now - release_at < kChordReleaseGraceSeconds;
        if (!in_grace) {
            if (since >= 0 && !quit_fired && !g_capturing_keys.load()) {
                const double held = now - since;
                if (held >= 0.05 && held < kQuitHoldSeconds)
                    g_pending_chord_settings_toggle.store(true, std::memory_order_release);
            }
            since = -1;
            quit_fired = false;
            release_at = -1;
        }
    }
    prev_chord = chord;

    const bool in_grace = release_at >= 0 && now - release_at < kChordReleaseGraceSeconds;
    const bool accumulating = since >= 0 && !quit_fired && (chord || in_grace);
    g_quit_overlay_active.store(g_quit_dialog.load(std::memory_order_relaxed) || accumulating,
                                std::memory_order_release);
}

bool quit_overlay_active() { return g_quit_overlay_active.load(std::memory_order_relaxed); }

bool is_open() { return g_open.load(std::memory_order_relaxed); }
const char* settings_tab() {
    const int tab = g_tab_pub.load(std::memory_order_relaxed);
    if (tab < 0 || tab >= kTabs) return "";
    if (tab == kSaves && U.saves_page == kSavesStates) return "save-states";
    return kTabIds[tab];
}
std::vector<Item> items() {
    std::lock_guard<std::mutex> lk(g_items_mu);
    return g_items;
}
void script_open(const char* tab) {
    ScriptRequest r{};
    r.kind = ScriptRequest::Open;
    if (tab) r.tab = tab;
    std::lock_guard<std::mutex> lk(g_script_mu);
    g_script_requests.push_back(std::move(r));
}
void script_close() {
    ScriptRequest r{};
    r.kind = ScriptRequest::Close;
    std::lock_guard<std::mutex> lk(g_script_mu);
    g_script_requests.push_back(std::move(r));
}
bool script_click_item(const char* name) {
    if (!name || !*name) return false;
    float x = 0, y = 0;
    bool found = false;
    {
        std::lock_guard<std::mutex> lk(g_items_mu);
        for (const Item& item : g_items) {
            if (strcmp(item.id, name) != 0 && strcmp(item.name, name) != 0) continue;
            x = (item.x0 + item.x1) * 0.5f;
            y = (item.y0 + item.y1) * 0.5f;
            found = true;
            break;
        }
    }
    if (!found) return false;
    ScriptRequest r{};
    r.kind = ScriptRequest::Click;
    r.x = x;
    r.y = y;
    std::lock_guard<std::mutex> lk(g_script_mu);
    g_script_requests.push_back(std::move(r));
    return true;
}
bool script_click_at(float nx, float ny) {
    if (!is_open()) return false;
    ScriptRequest r{};
    r.kind = ScriptRequest::Click;
    r.x = std::clamp(nx, 0.0f, 1.0f);
    r.y = std::clamp(ny, 0.0f, 1.0f);
    std::lock_guard<std::mutex> lk(g_script_mu);
    g_script_requests.push_back(std::move(r));
    return true;
}
bool wants_text_input() {
    if (!is_open() || !ImGui::GetCurrentContext()) return false;
    return ImGui::GetIO().WantTextInput;
}
void set_open(bool open) {
    if (!open && g_open.load(std::memory_order_relaxed) && !U.allow_close && missing_menu_buttons()) {
        U.exit_warn = true;
        U.popup_block = true;
        return;
    }
    U.allow_close = false;
    if (g_open.exchange(open) == open) return;
    for (auto& k : g_held_keys) k = false;
    input::release_keys();
    if (!open) {
        g_wait_release = true;
        g_settings_close_focused = false;
        g_settings_eat_nav_step = false;
        g_settings_wait_down_release = false;
    }
    if (open) {
        mods::mouse_release();
        U.just_opened = true;
        U.slots_time = -1;
        U.gamepad_navigation.reset();
        g_settings_focus_tab = true;
    }
    LOG("[overlay] %s", open ? "opened" : "closed");
}
bool blocks_input() { return captures() || g_wait_release.load(std::memory_order_relaxed); }
bool captures() { return is_open() || text_entry::active() || g_quit_dialog.load(); }
bool alive() { return now_s() - g_last_frame.load(std::memory_order_relaxed) < 1.0; }
PerfMode perf_mode() { return (PerfMode)g_perf_mode.load(std::memory_order_relaxed); }
void set_perf_mode(PerfMode mode) {
    g_perf_mode.store((int)mode, std::memory_order_relaxed);
    const char* saved = mode == PerfMode::Fps ? "fps" : mode == PerfMode::Full ? "full" : "off";
    hostui::post([saved] { hostui::set("perfOverlay", saved); });
}
bool perf_overlay_active() { return perf_mode() != PerfMode::Off; }

bool key(int code, bool down, bool repeat, int mods) {
    if (g_no_host_keys) return false;
#ifdef __APPLE__

    if (code == kVK_ANSI_Comma && (mods & kSuper) && !g_capturing_keys.load()) {
        if (down && !repeat) set_open(!is_open());
        return true;
    }
#endif

    if ((code == kVK_ANSI_Grave || code == kVK_F12) && !(mods & (kShift | kCtrl | kAlt | kSuper))) {
        if (down && !repeat && !g_capturing_keys.load()) set_open(!is_open());
        if (!g_capturing_keys.load()) return true;
    }
    if (!is_open()) {

        if (!text_entry::active()) return false;
        text_entry::key(code, down, repeat);
        return true;
    }
    if (code >= 0 && code < 256 && !repeat) g_held_keys[code] = down;
    if (g_capturing_keys.load()) {
        if (down && !repeat) {
            if (code == kVK_Escape) g_capture_key = -1;
            else if (code == kVK_Delete || code == kVK_ForwardDelete) g_capture_key = -3;
            else g_capture_key = code;
        }
        return true;
    }
    push({Event::Key, code, down, 0, 0, mods});
    return true;
}
bool mouse_move(float nx, float ny, bool touch) {
    const bool tile = map_menu::pointer(nx, ny);
    if (!captures() || g_no_host) return tile;
    push({Event::MousePos, 0, false, nx, ny, 0, touch});
    return true;
}
bool mouse_button(int button, bool down, bool touch) {
    if (button == 0 && down && map_menu::click()) return true;
    if (!captures() || g_no_host) return false;
    push({Event::MouseButton, button, down, 0, 0, 0, touch});
    return true;
}
bool mouse_wheel(float dx, float dy) {
    if (!captures() || g_no_host) return false;
    push({Event::Wheel, 0, false, dx, dy, 0});
    return true;
}
bool text(const char* utf8) {
    if (!utf8 || !*utf8 || !is_open() || g_no_host) return false;
    Event e;
    e.kind = Event::Text;
    e.text = utf8;
    push(e);
    return true;
}
void set_density(float d) { g_density = d > 0.5f ? d : 1.0f; }

void undo_frame_sample() {
    if (U.sample_undo) U.frames.undo_push();
    U.last_present = U.sample_restore;
    U.sample_undo = false;
}

ImDrawData* frame(float pw, float ph, void (*renderer_init)()) {
    static TestSwitch test = parse_test();
    static bool prefs_read = false;
    if (!prefs_read) {
        prefs_read = true;
        std::string v;
        auto legacy_sections = [] {
            std::string section;
            if (hostui::get("perfTiming", section) && section == "1") return true;
            if (hostui::get("perfExtended", section) && section == "1") return true;
            if (hostui::get("perfPresentation", section) && section == "1") return true;
            if (hostui::get("perfDetail", section) && section == "1") return true;
            return false;
        };
        hostui::get("perfOverlay", v);
        if (v == "fps") g_perf_mode = (int)PerfMode::Fps;
        else if (v == "full") g_perf_mode = (int)PerfMode::Full;
        else if (v == "off") g_perf_mode = (int)PerfMode::Off;
        else if (v == "1" || legacy_sections()) g_perf_mode = (int)PerfMode::Full;
        for (int i = 0; i < log_detail::kCount; i++) {
            const auto c = (log_detail::Category)i;
            if (log_detail::env_forced(c)) continue;
            if (hostui::get(log_detail::setting_key(c), v)) log_detail::set_chosen(c, v == "1");
        }
        if (!env::COLLISION_VIEWER.present() && hostui::get("collisionViewer", v))
            collision_wireframe::set_enabled(v == "1");
        if (hostui::get("mapMenuSettings", v)) map_menu::set_enabled(v == "1");
        settings::apply_saved("cheatsEnabled");
        settings::apply_saved("infiniteLives");
        settings::apply_saved("infiniteTime");
        settings::apply_saved("rapidFire");
        if (!hostui::get("superStar", v) && hostui::get("invincible", v)) hostui::set("superStar", v);
        settings::apply_saved("superStar");
        settings::apply_saved("invincibility");
        settings::apply_saved("noclip");

        if (!rumble::env_override() && hostui::get("rumble", v)) rumble::set_enabled(v != "0");
        if (hostui::get("padPrompt", v)) input_map::set_pad_prompt(input_map::pad_prompt_from_id(v.c_str()));
        if (hostui::get("padGlyph", v)) input_map::set_pad_glyph(input_map::pad_glyph_from_id(v.c_str()));
#ifdef __ANDROID__
        if (hostui::get("touchButtons", v) && !v.empty()) touch_buttons::mode = std::clamp(atoi(v.c_str()), 0, 2);
        if (hostui::get("touchControls", v)) touch_buttons::controls = v != "0";
        if (!phone_rumble::env_override() && hostui::get("phoneRumble", v)) phone_rumble::choice = phone_rumble::parse(v.c_str());
#endif

        if (!audio::mute_env_override() && hostui::get("audioMute", v)) audio::set_muted(v == "1");
        if (!audio::volume_env_override() && hostui::get("audioVolume", v) && !v.empty())
            audio::set_volume((float)atof(v.c_str()));
        if (!audio::output_env_override() && hostui::get("audioOutput", v) && !v.empty())
            audio::set_output_source(audio::OutputSelect::parse(v.c_str()));

        hostui::post([] { load_gyro(); });
    }
    if (!test.done && render::frame_count() + 1 >= test.at) {
        test.done = true;
        if (test.tab >= 0) {
            U.select_tab = test.tab;
            U.tab = test.tab;
            g_tab_pub.store(test.tab, std::memory_order_relaxed);
            if (test.saves_page >= 0) {
                U.select_saves_page = test.saves_page;
                U.saves_page = test.saves_page;
            }
        }
        if (test.open) set_open(true);
        if (test.perf) g_perf_mode = (int)PerfMode::Full;
        LOG("[overlay] test switch: %s", env::TEST_OVERLAY());
    }
    {
        static bool test_load_done = false;
        const char* ls = env::TEST_LOAD_STORY();
        if (!test_load_done && ls && *ls) {
            int w = 0;
            int c = 0;
            uint64_t at = 1;
            std::string spec = ls;
            if (size_t atp = spec.find('@'); atp != std::string::npos) {
                at = strtoull(spec.c_str() + atp + 1, nullptr, 10);
                spec.resize(atp);
            }
            if (sscanf(spec.c_str(), "%d,%d", &w, &c) == 2 && render::frame_count() + 1 >= at) {
                test_load_done = true;
                mods::scene::request_load_story(w, c);
                LOG("[overlay] test load story %d-%d", w + 1, c + 1);
            }
        }
    }
    if (host_graphics::present_compiled()) {
        static const char* tpm = env::TEST_PRESENT_MODE();
        if (tpm) {
            const char* at = strchr(tpm, '@');
            if (render::frame_count() + 1 >= (at ? strtoull(at + 1, nullptr, 10) : 1)) {
                std::string m(tpm, at ? at - tpm : strlen(tpm));
                int mode = host_graphics::present_mode_from_name(m);
                LOG("[overlay] test: presentation %s", m.c_str());
                post_changed([mode] { host_graphics::set_present_mode(mode); });
                tpm = nullptr;
            }
        }
    }
    const double t = now_s();
    static uint64_t prev_logic_steps = 0;
    const uint64_t logic_steps = interp::logic_steps();
    if (U.last_present > 0) {
        const uint64_t prev = prev_logic_steps;
        const uint32_t logic = prev ? (uint32_t)(logic_steps - prev) : 0;
        U.frames.push(t, (float)((t - U.last_present) * 1000.0), logic);
        U.sample_undo = true;
    } else {
        U.sample_undo = false;
    }
    U.sample_restore = U.last_present;
    U.last_present = t;
    prev_logic_steps = logic_steps;
    g_last_frame = t;
    g_average.sample(t, gx2::flips_presented(), logic_steps, int(render::active()),
                     interp::mode(), interp::fps(), hostui::res_scale());
    read_controller();
    apply_script_requests();
    pump_script_click();
    g_items_frame.clear();
    if (map_menu::take_open()) set_open(true);

    const bool open = is_open(), perf = perf_overlay_active(), text = !open && text_entry::active();
    const bool coll = collision_wireframe::enabled();
    map_menu::prepare(pw, ph, open);
    const bool menu_tile = map_menu::visible();
    perf::set_demand(perf_mode() == PerfMode::Full, open && U.tab == kDisplay);

    const std::string toast = open ? std::string() : ss::last_message();
    U.linearized = false;
    const bool quit = g_quit_dialog.load();
    const bool quit_ui = quit || quit_overlay_active();
    if (!open && !quit_ui && !perf && !text && toast.empty() && !coll && !menu_tile) {
        clear_items();
        if (U.init) {
            std::lock_guard<std::mutex> lk(g_mu);
            g_events.clear();
        }
        return nullptr;
    }
    if (pw < 16 || ph < 16) return nullptr;
    if (!U.init) {
        init_context();
        if (renderer_init) renderer_init();
    }
    ImGuiIO& io = ImGui::GetIO();

#ifdef __ANDROID__
    const mobile_ui::Layout touch_ui =
        mobile_ui::android_settings(g_density.load() * 160.0f, g_density.load(), float(pw), float(ph));
    mobile_ui::apply_touch_style(ImGui::GetStyle(), touch_ui);
    const float scale = touch_ui.scale;
#else
    const float scale = mobile_ui::desktop_scale(g_density.load(), float(ph));
#endif
    io.DisplaySize = ImVec2(pw / scale, ph / scale);
    io.DisplayFramebufferScale = ImVec2(scale, scale);
    io.DeltaTime = U.last_time > 0 ? (float)std::clamp(t - U.last_time, 1e-4, 0.25) : 1.0f / 60.0f;
    U.last_time = t;
    std::vector<Event> events;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        events.swap(g_events);
    }
    bool mouse_used = false;
    for (const Event& e : events) {
        switch (e.kind) {
        case Event::Key:
            io.AddKeyEvent(ImGuiMod_Shift, e.mods & kShift);
            io.AddKeyEvent(ImGuiMod_Ctrl, e.mods & kCtrl);
            io.AddKeyEvent(ImGuiMod_Alt, e.mods & kAlt);
            io.AddKeyEvent(ImGuiMod_Super, e.mods & kSuper);
            if (ImGuiKey k = imgui_key(e.code); k != ImGuiKey_None) io.AddKeyEvent(k, e.down);
            break;
        case Event::MousePos:
            io.AddMouseSourceEvent(e.touch ? ImGuiMouseSource_TouchScreen : ImGuiMouseSource_Mouse);
            mouse_used |= e.x != U.mouse_position.x || e.y != U.mouse_position.y;
            U.mouse_position = ImVec2(e.x, e.y);
            io.AddMousePosEvent(e.x * io.DisplaySize.x, e.y * io.DisplaySize.y);
            break;
        case Event::MouseButton:
            io.AddMouseSourceEvent(e.touch ? ImGuiMouseSource_TouchScreen : ImGuiMouseSource_Mouse);
            mouse_used = true;
            io.AddMouseButtonEvent(e.code, e.down);
            break;
        case Event::Wheel:
            mouse_used |= e.x != 0 || e.y != 0;
            io.AddMouseWheelEvent(e.x, e.y);
            break;
        case Event::Text: io.AddInputCharactersUTF8(e.text.c_str()); break;
        default: break;
        }
    }
    apply_capture();
    const bool chord_held = overlay_shortcuts::quit_hold_chord(input_map::current(), U.values);
    const bool nav_on = ((open && U.cap_action < 0) || quit) && !chord_held;
    if (open && U.cap_action < 0) settings_nav_preact();
    feed_gamepad(io, nav_on, mouse_used);
    ImGui::NewFrame();
    if (open) settings_window();
    if (quit) quit_dialog_frame();
    if (text) {
        float pad[input_map::kPadCount];
        std::copy(std::begin(U.values), std::end(U.values), pad);
        if (g_no_host) test_pad(pad);
        if (text_entry::draw(pad)) {

            for (auto& k : g_held_keys) k = false;
            g_wait_release = true;
        }
    }
    if (perf) perf_window(open);
    if (menu_tile) map_menu::draw();
    if (coll) {
        ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), ImVec2(1, 1), IM_COL32(0, 0, 0, 1));
        collision_wireframe::draw(ImGui::GetForegroundDrawList(), io.DisplaySize.x, io.DisplaySize.y);
    }
    if (!toast.empty()) {
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y - 24), ImGuiCond_Always, ImVec2(0.5f, 1.0f));
        ImGui::SetNextWindowBgAlpha(0.7f);
        ImGui::SetNextWindowSizeConstraints(ImVec2(0, 0), ImVec2(io.DisplaySize.x * 0.8f, FLT_MAX));
        const ImGuiWindowFlags fl = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                                    ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoInputs;
        if (ImGui::Begin("##savestate_notice", nullptr, fl)) {
            ImGui::PushTextWrapPos(io.DisplaySize.x * 0.75f);
            ImGui::TextUnformatted(toast.c_str());
            ImGui::PopTextWrapPos();
        }
        ImGui::End();
    }
    publish_items();
    ImGui::Render();
    return ImGui::GetDrawData();
}

void linearize_colors(ImDrawData* d) {
    if (!d || U.linearized) return;
    U.linearized = true;
    static uint8_t table[256];
    static bool made = false;
    if (!made) {
        for (int i = 0; i < 256; i++) {
            float c = i / 255.0f;
            c = c <= 0.04045f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
            table[i] = (uint8_t)std::lround(c * 255.0f);
        }
        made = true;
    }
    for (ImDrawList* l : d->CmdLists)
        for (ImDrawVert& v : l->VtxBuffer) {
            uint32_t c = v.col;
            v.col = (c & 0xFF000000u) | (uint32_t)table[(c >> 16) & 0xFF] << 16 | (uint32_t)table[(c >> 8) & 0xFF] << 8 |
                    table[c & 0xFF];
        }
}

}
