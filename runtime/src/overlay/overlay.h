

#pragma once
#include <cstdint>

struct ImDrawData;

namespace overlay {

bool is_open();
const char* settings_tab();
bool wants_text_input();
void set_open(bool open);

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
