#include "hooks/layout_guard.h"

#include <cstdio>

// Issue #101: file select reads guest address 0xAC from a null parts layout.

static int g_failed = 0;
#define CHECK(cond)                                                                \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            g_failed++;                                                            \
        }                                                                          \
    } while (0)

int main() {
    constexpr uint32_t kZeroCount = 0x6FFFF300u;
    constexpr uint32_t kCount = 0x10228ED4u;
    CHECK(guest_low_page_unmapped(0));
    CHECK(guest_low_page_unmapped(0xAC));
    CHECK(guest_low_page_unmapped(0xFFFF));
    CHECK(!guest_low_page_unmapped(0x10000));
    CHECK(!guest_low_page_unmapped(kCount));
    CHECK(layout_count_ptr(0, kCount, kZeroCount) == kZeroCount);
    CHECK(layout_count_ptr(0x10228E2C, kCount, kZeroCount) == kCount);
    constexpr uint32_t kStandIn = 0x6FFFF400u;
    CHECK(layout_flag_base(0, kStandIn) == kStandIn);
    CHECK(layout_flag_base(0x44, kStandIn) == kStandIn);
    CHECK(layout_flag_base(0xFFFF, kStandIn) == kStandIn);
    CHECK(layout_flag_base(0x10228E2C, kStandIn) == 0x10228E2Cu);
    if (g_failed) {
        std::fprintf(stderr, "layout_guard_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("layout_guard_test: all checks passed\n");
    return 0;
}
