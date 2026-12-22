#include "gfx/host_graphics.h"

#include <cstdio>
#include <string>

namespace {

int g_failed = 0;

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            g_failed++;                                                                  \
        }                                                                                \
    } while (0)

}

int main() {
    CHECK(!host_graphics::present_compiled());
    CHECK(host_graphics::present_mode() == host_graphics::kPresentFifo);
    CHECK(host_graphics::present_mode_offered(host_graphics::kPresentFifo));
    CHECK(!host_graphics::present_mode_offered(host_graphics::kPresentMailbox));
    CHECK(!host_graphics::present_mode_from_env());
    host_graphics::set_present_mode(host_graphics::kPresentMailbox);
    CHECK(host_graphics::present_mode() == host_graphics::kPresentMailbox);
    host_graphics::set_present_mode(99);
    CHECK(host_graphics::present_mode() == host_graphics::kPresentFifo);
    CHECK(host_graphics::present_mode_from_name("mailbox") == host_graphics::kPresentMailbox);
    CHECK(host_graphics::present_mode_from_name("immediate") == host_graphics::kPresentImmediate);
    CHECK(host_graphics::present_mode_from_name("fifo") == host_graphics::kPresentFifo);

    CHECK(host_graphics::gpus().empty());
    CHECK(host_graphics::gpu_setting().empty());
    CHECK(!host_graphics::gpu_restart_pending());
    CHECK(std::string(host_graphics::gpu_kind_name(host_graphics::kGpuDiscrete)) == "dedicated");

    const host_graphics::HdrView hdr = host_graphics::hdr();
#if defined(_WIN32) || (defined(__linux__) && !defined(__ANDROID__))
    CHECK(hdr.feature);
#else
    CHECK(!hdr.feature);
#endif
    CHECK(!hdr.enabled);
    CHECK(host_graphics::drivers().empty());
    CHECK(host_graphics::driver_selection().empty());

    if (g_failed) {
        std::fprintf(stderr, "host_graphics_test: %d checks failed\n", g_failed);
        return 1;
    }
    std::puts("host_graphics_test: all checks passed");
    return 0;
}
