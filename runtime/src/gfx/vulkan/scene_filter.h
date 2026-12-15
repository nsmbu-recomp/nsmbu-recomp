#pragma once
#include <cstdint>

namespace gfxvk {
// The first layout root of the frame. When FXAA is on, the TV scene is smoothed here,
// before the HUD draws. NSMBU_FXAA_HUD=1 does not mark the frame.
void on_layout_root(const uint32_t* regs, uint32_t pane);
// True when this frame's TV scene was already smoothed, so the window composite must not smooth it again.
bool tv_scene_smoothed();
}
