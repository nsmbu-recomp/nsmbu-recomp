#include "core/write_watch.h"

#include <cstdio>

// Issue #133: the Morton cannon close-up reads guest address 0x11E.
// Write tracking stays off, so a real guest address remains readable.

static int g_failed = 0;
#define CHECK(cond)                                                                \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            g_failed++;                                                            \
        }                                                                          \
    } while (0)

int main() {
    CHECK(!wwatch::active());
    CHECK(!wwatch::readable(0x11E, 4));
    CHECK(!wwatch::readable(0x11D, 1));
    CHECK(!wwatch::readable(0xFFFFFFF0u, 0x20));
    CHECK(wwatch::readable(0x1022C1B8, 4));
    CHECK(wwatch::readable(0x10000, 4));
    if (g_failed) {
        std::fprintf(stderr, "readable_null_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("readable_null_test: all checks passed\n");
    return 0;
}
