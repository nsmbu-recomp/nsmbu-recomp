

#pragma once
#include <cstdint>
#include <vector>

struct ImDrawData;

namespace overlay {

bool is_open();
const char* settings_tab();
bool wants_text_input();
void set_open(bool open);

// Start+Select hold timing (quit after kQuitHoldSeconds while held; short tap toggles Settings on release).
void tick_start_select_chord(const float* pad_values);
// True while the quit modal is up or Start+Select is held toward quit (including release grace).
bool quit_overlay_active();

// A clickable control in the settings overlay from the last drawn frame.
// The rect is normalized to the TV window, so a script can click it without
// knowing the window size or where the overlay sits on screen.
struct Item
{
    char name[64];  // visible label, without the "##id" suffix
    char id[96];    // full ImGui label, including any "##id" suffix
    char tab[16];   // settings tab id, for example "cheats"
    float x0, y0, x1, y1;
    int checked;    // -1 when not a toggle, else 0 or 1
};

// Settings overlay control for scripts. Requested changes apply on the next
// rendered frame, so a script opens a tab, waits a frame, then clicks.
std::vector<Item> items();
void script_open(const char* tab);  // null or "" keeps the current tab
void script_close();
bool script_click_item(const char* name);  // true when the control exists
bool script_click_at(float nx, float ny);

bool blocks_input();

bool captures();

bool alive();
// Corner readout. Saved as perfOverlay: off, fps, or full.
// An older on/off set of sections loads as full.
enum class PerfMode : int { Off = 0, Fps = 1, Full = 2 };
PerfMode perf_mode();
void set_perf_mode(PerfMode mode);
bool perf_overlay_active();

enum Mods : int { kShift = 1, kCtrl = 2, kAlt = 4, kSuper = 8 };

bool key(int code, bool down, bool repeat, int mods);

bool mouse_move(float nx, float ny, bool touch = false);
bool mouse_button(int button, bool down, bool touch = false);
bool mouse_wheel(float dx, float dy);
void set_density(float pixels_per_point);
bool text(const char* utf8);

ImDrawData* frame(float pw, float ph, void (*renderer_init)());
void undo_frame_sample();

void linearize_colors(ImDrawData* d);

}
