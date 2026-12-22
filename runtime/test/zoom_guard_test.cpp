#include "hooks/zoom_guard.h"

#include <cstdio>

// Issue #102: course select reads guest address 0x11E from a null-page pointer.

static int g_failed = 0;
#define CHECK(cond)                                                                \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            g_failed++;                                                            \
        }                                                                          \
    } while (0)

int main() {
    constexpr uint32_t kZero = 0x6FFFF000u;
    CHECK(guest_low_page_unmapped(0));
    CHECK(guest_low_page_unmapped(0x11D));
    CHECK(guest_low_page_unmapped(0x11E));
    CHECK(guest_low_page_unmapped(0xFFFF));
    CHECK(!guest_low_page_unmapped(0x10000));
    CHECK(!guest_low_page_unmapped(0x1022C1B8));
    CHECK(zoom_flag_ptr(0x11D, kZero) == kZero);
    CHECK(zoom_flag_ptr(0, kZero) == kZero);
    CHECK(zoom_flag_ptr(0x1022C1B8, kZero) == 0x1022C1B8u);
    if (g_failed) {
        std::fprintf(stderr, "zoom_guard_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("zoom_guard_test: all checks passed\n");
    return 0;
}
