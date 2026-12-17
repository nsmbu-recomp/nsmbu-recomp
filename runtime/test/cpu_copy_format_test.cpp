#include "formats.h"
#include "gfx/tv_color_depth.h"

#include <cassert>
#include <cstdint>
#include <vector>

int main() {
    using namespace gfxvk;
    auto f823 = cpu_copy_format(0x823);
    assert(f823.pixel == VK_FORMAT_R32G32B32A32_SFLOAT);
    assert(f823.bytesPerBlock == 16);
    assert(f823.compressed == false);
    auto f806 = cpu_copy_format(0x806);
    assert(f806.pixel == VK_FORMAT_R16_SFLOAT);
    assert(f806.bytesPerBlock == 2);
    auto f810 = cpu_copy_format(0x810);
    assert(f810.pixel == VK_FORMAT_R16G16_SFLOAT);
    assert(f810.bytesPerBlock == 4);
    auto f81E = cpu_copy_format(0x81E);
    assert(f81E.pixel == VK_FORMAT_R32G32_SFLOAT);
    assert(f81E.bytesPerBlock == 8);
    auto f820 = cpu_copy_format(0x820);
    assert(f820.pixel == VK_FORMAT_R16G16B16A16_SFLOAT);
    assert(f820.bytesPerBlock == 8);
    auto f1A = cpu_copy_format(0x1A);
    assert(f1A.pixel == VK_FORMAT_R8G8B8A8_UNORM);
    assert(f1A.bytesPerBlock == 4);
    assert(format_info(0x823, true).pixel == VK_FORMAT_UNDEFINED);

    using gfx::TvColorDepth;
    assert(gfx::tv_color_depth(0x001, 1280, 720, 4, 2.f) == TvColorDepth::R8ToR16);
    assert(gfx::tv_color_depth(0x001, 1280, 720, 1, 2.f) == TvColorDepth::Native);
    assert(gfx::tv_color_depth(0x01a, 1280, 720, 1, 3.f) == TvColorDepth::RGBA8ToRGBA16);
    assert(gfx::tv_color_depth(0x01a, 1280, 720, 4, 1.f) == TvColorDepth::Native);
    assert(gfx::tv_color_depth(0x41a, 1280, 720, 4, 2.f) == TvColorDepth::RGBA8ToRGBA16);
    assert(gfx::tv_color_depth(0x01a, 854, 480, 4, 2.f) == TvColorDepth::RGBA8ToRGBA16);
    std::vector<uint8_t> src(4), mid(8), back(4);
    src[0] = 0;
    src[1] = 1;
    src[2] = 128;
    src[3] = 255;
    gfx::expand_unorm8(src.data(), mid.data(), 4);
    gfx::quantize_unorm16(mid.data(), back.data(), 4);
    assert(back == src);
    uint8_t rgba[4] = {0, 16, 200, 255};
    uint8_t host[8], guest[4];
    gfxvk::convert_row(gfxvk::Convert::RGBA8_RGBA16, rgba, host, 1);
    gfx::quantize_unorm16(host, guest, 4);
    assert(guest[0] == 0 && guest[1] == 16 && guest[2] == 200 && guest[3] == 255);
    return 0;
}
