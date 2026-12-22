#include "gfx/renderer.h"

#include <cstdint>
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

uint32_t g_pane = 0;
const uint32_t* g_regs = nullptr;
bool g_filtered = false;

void fake_layout(const uint32_t* regs, uint32_t pane) {
    g_regs = regs;
    g_pane = pane;
}

bool fake_filtered() { return g_filtered; }

}

namespace render {
const Backend* g_backend = nullptr;
}

int main() {
    uint32_t regs[4] = {1, 2, 3, 4};
    render::on_layout_root(regs, 9);
    CHECK(g_pane == 0);
    CHECK(!render::scene_already_filtered());

    render::Backend fake{};
    fake.on_layout_root = fake_layout;
    fake.scene_already_filtered = fake_filtered;
    render::g_backend = &fake;

    render::on_layout_root(regs, 0x1234);
    CHECK(g_regs == regs);
    CHECK(g_pane == 0x1234);
    CHECK(!render::scene_already_filtered());
    g_filtered = true;
    CHECK(render::scene_already_filtered());

    fake.on_layout_root = nullptr;
    fake.scene_already_filtered = nullptr;
    g_pane = 0;
    render::on_layout_root(regs, 7);
    CHECK(g_pane == 0);
    CHECK(!render::scene_already_filtered());

    if (g_failed) {
        std::fprintf(stderr, "backend_picture_test: %d checks failed\n", g_failed);
        return 1;
    }
    std::puts("backend_picture_test: all checks passed");
    return 0;
}
