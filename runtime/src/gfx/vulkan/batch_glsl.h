// Batched vertex-shader variants (draw runs, gfx/vulkan/batch_draw.h): the interface of batch_glsl.cpp.
// Written for ZeldaWWHDRecomp (MPL-2.0). It declares what batch_glsl.cpp (based on VR-WakerHD's draw batching by
// @mkooner, contributed under MPL-2.0 in discussion #535) implements, so the names below are the ones that file uses.
//
// rewrite() turns a translated vertex shader into a variant that draws a whole same-state run (draws that differ only
// in some uniform block addresses) as one draw with one instance per piece. Only declarations change: a per-piece
// uniform block is declared as an array with one element per piece, and its old name is redefined to pick the
// element of the current instance (gl_InstanceIndex). The support block (the translator's register / remapped-entry
// block) is handled the same way when a per-piece block was remapped into it. The guest instance ID is read as 0,
// as in each piece's own one-instance draw. The shader body is left as translated.
#pragma once
#include <cstdint>
#include <string>

namespace gfxvk::vk::batch {

constexpr uint32_t kMaxPieces = 256;

struct Variant {
    uint32_t blocks = 0;
    bool support = false;
    uint32_t supportBytes = 0;
    uint32_t pieces = 0;
    uint32_t vec4s[16] = {};
};

bool rewrite(const std::string& glsl, Variant& variant, uint32_t maxRange, std::string& out, std::string* why = nullptr);

}
