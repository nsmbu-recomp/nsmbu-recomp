#pragma once
#include <cmath>
#include <cstdint>

namespace hud_layout {

// A colour target of this guest size is the TV picture: 16:9 at the console size.
// The GamePad 854x480 family is not it.
inline bool tv_picture(uint32_t width, uint32_t height) {
    return height >= 360 && height != 480 && std::abs((float)width * 9.0f / ((float)height * 16.0f) - 1.0f) <= 0.03f;
}

}
