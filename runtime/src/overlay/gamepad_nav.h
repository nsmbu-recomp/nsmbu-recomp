#pragma once
#include "core/env.h"
#include "input/input_map.h"

struct ImGuiIO;

namespace overlay {

class GamepadNavigation {
    bool mouse_owned_ = false;

public:
    void reset() { mouse_owned_ = false; }
    bool controller_active() const { return !mouse_owned_; }
    bool odin_take_pressed(bool active, float value, float previous, int* out) const;
    void odin_compare_pressed(bool active, float value, float previous, int cxx) const;
    bool pressed(const float* values, const float* previous, int input) const {
        const bool active = controller_active();
        const float value = values[input];
        const float prior = previous[input];
        NSMBU_IF_ODIN(env::odin_bodies_on()) {
            int odin = 0;
            if (odin_take_pressed(active, value, prior, &odin))
                return odin != 0;
        }
        env::odin_only_note_fallback();
        const bool cxx = active && value > 0.5f && prior <= 0.5f;
        NSMBU_IF_ODIN(env::odin_compare_on())
            odin_compare_pressed(active, value, prior, cxx ? 1 : 0);
        return cxx;
    }
    void feed(ImGuiIO& io, const float* values, const float* previous, bool enabled, bool mouse_used,
              const int* face = nullptr);
};

}
