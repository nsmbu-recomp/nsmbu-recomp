#include "gx2/gx2_fence.h"

#include <cstdio>

static int g_failed = 0;
#define CHECK(cond)                                                                \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            g_failed++;                                                            \
        }                                                                          \
    } while (0)

int main() {
    using gx2::OP_DRAW;
    using gx2::OP_FENCE;
    using gx2::OP_NOP;

    CHECK(gx2::max_fence_payload(nullptr, 0) == 0);

    const uint32_t empty[] = {OP_NOP};
    CHECK(gx2::max_fence_payload(empty, 1) == 0);

    const uint32_t one_fence[] = {OP_FENCE | (1u << 8), 12u};
    CHECK(gx2::max_fence_payload(one_fence, 2) == 12u);

    const uint32_t batch[] = {
        OP_NOP,
        OP_DRAW | (2u << 8), 1u, 2u,
        OP_FENCE | (1u << 8), 5u,
        OP_FENCE | (1u << 8), 9u,
    };
    CHECK(gx2::max_fence_payload(batch, 8) == 9u);

    if (g_failed) {
        std::fprintf(stderr, "gx2_fence_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("gx2_fence_test: all checks passed\n");
    return 0;
}