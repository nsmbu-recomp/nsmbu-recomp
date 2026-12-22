#include "gfx/surface_policy.h"

#include <cassert>
#include <cstdio>

namespace {

int g_failed = 0;

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            g_failed++;                                                                  \
        }                                                                                \
    } while (0)

void test_guest_color8_masks_format() {
    CHECK(gfx::surface_policy::guest_color8(0x001, true, true, false, false));
    CHECK(gfx::surface_policy::guest_color8(0x01a, true, true, false, false));
    CHECK(gfx::surface_policy::guest_color8(0x41a, true, true, false, false));
    CHECK(gfx::surface_policy::guest_color8(0x401, true, true, false, false));
    CHECK(!gfx::surface_policy::guest_color8(0x001, false, true, false, false));
    CHECK(!gfx::surface_policy::guest_color8(0x001, true, false, false, false));
    CHECK(!gfx::surface_policy::guest_color8(0x001, true, true, true, false));
    CHECK(!gfx::surface_policy::guest_color8(0x001, true, true, false, true));
    CHECK(!gfx::surface_policy::guest_color8(0x002, true, true, false, false));
}

void test_promote_matches_tv_color_depth() {
    CHECK(gfx::surface_policy::promote(0x01a, 1280, 720, 4, 1.f) == gfx::TvColorDepth::Native);
    CHECK(gfx::surface_policy::promote(0x01a, 1280, 720, 4, 2.f) == gfx::TvColorDepth::RGBA8ToRGBA16);
    CHECK(gfx::surface_policy::promote(0x001, 1280, 720, 4, 2.f) == gfx::TvColorDepth::R8ToR16);
    CHECK(gfx::surface_policy::promote(0x001, 1280, 720, 1, 2.f) == gfx::TvColorDepth::Native);
    CHECK(gfx::surface_policy::promote(0x41a, 1280, 720, 4, 2.f) == gfx::TvColorDepth::RGBA8ToRGBA16);
}

void test_rt_mips_off() {
    CHECK(!gfx::surface_policy::rt_mips_off(nullptr, 0, false));
    CHECK(gfx::surface_policy::rt_mips_off(nullptr, gfx::surface_policy::kMaliVendor, true));
    CHECK(!gfx::surface_policy::rt_mips_off(nullptr, gfx::surface_policy::kMaliVendor, false));
    CHECK(!gfx::surface_policy::rt_mips_off("0", gfx::surface_policy::kMaliVendor, true));
    CHECK(gfx::surface_policy::rt_mips_off("1", 0, false));
    CHECK(gfx::surface_policy::rt_mips_off("", 0, false));
}

void test_cloud_light_map_stays_guest_scale() {
    CHECK(gfx::surface_policy::cloud_light_map(0x816, 48, 48, 1, false, false));
    CHECK(gfx::surface_policy::cloud_light_map(0x815, 48, 48, 1, false, false));
    CHECK(gfx::surface_policy::cloud_light_map(0x16, 48, 48, 1, false, false));
    CHECK(!gfx::surface_policy::cloud_light_map(0x816, 48, 48, 1, false, true));
    CHECK(!gfx::surface_policy::cloud_light_map(0x816, 48, 48, 2, false, false));
    CHECK(!gfx::surface_policy::cloud_light_map(0x816, 48, 48, 1, true, false));
    CHECK(!gfx::surface_policy::cloud_light_map(0x81a, 48, 48, 1, false, false));
    CHECK(!gfx::surface_policy::cloud_light_map(0x816, 64, 64, 1, false, false));
    CHECK(!gfx::surface_policy::cloud_light_map(0x816, 1280, 720, 1, false, false));
}

void test_mip_chain_shape() {
    CHECK(gfx::surface_policy::mip_chain_shape(false, 4, false, false, true, true, 1, 1));
    CHECK(!gfx::surface_policy::mip_chain_shape(true, 4, false, false, true, true, 1, 1));
    CHECK(!gfx::surface_policy::mip_chain_shape(false, 1, false, false, true, true, 1, 1));
    CHECK(!gfx::surface_policy::mip_chain_shape(false, 4, true, false, true, true, 1, 1));
    CHECK(!gfx::surface_policy::mip_chain_shape(false, 4, false, true, true, true, 1, 1));
    CHECK(!gfx::surface_policy::mip_chain_shape(false, 4, false, false, false, true, 1, 1));
    CHECK(!gfx::surface_policy::mip_chain_shape(false, 4, false, false, true, false, 1, 1));
    CHECK(!gfx::surface_policy::mip_chain_shape(false, 4, false, false, true, true, 2, 1));
    CHECK(!gfx::surface_policy::mip_chain_shape(false, 4, false, false, true, true, 1, 2));
}

}

int main() {
    test_guest_color8_masks_format();
    test_promote_matches_tv_color_depth();
    test_rt_mips_off();
    test_cloud_light_map_stays_guest_scale();
    test_mip_chain_shape();
    if (g_failed) {
        std::fprintf(stderr, "surface_policy_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("surface_policy_test: all checks passed\n");
    return 0;
}
