#include "gfx/renderer.h"
#include "gfx/res_presets.h"
#include "gfx/vulkan/settings.h"

static_assert(static_cast<int>(render::kFeatureAniso) == static_cast<int>(gfxvk::GraphicsFeature::Anisotropy));
static_assert(static_cast<int>(render::kFeatureFXAA) == static_cast<int>(gfxvk::GraphicsFeature::FXAA));
static_assert(static_cast<int>(render::kFeatureScaleFilter) == static_cast<int>(gfxvk::GraphicsFeature::ScaleFilter));

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
static std::vector<std::string> g_logs;

void log_msg(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    g_logs.emplace_back(buf);
    std::fprintf(stderr, "%s\n", buf);
}

static void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

#define CHECK(cond)                                                                                        \
    do {                                                                                                   \
        if (!(cond)) {                                                                                     \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);                  \
            failures++;                                                                                    \
        }                                                                                                  \
    } while (0)

static void put_env(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

static void clear_env(const char* name) {
#ifdef _WIN32
    _putenv_s(name, "");
#else
    unsetenv(name);
#endif
}

static void check_presets() {
    check(gfx::res_preset_count() == 6, "six presets");
    check(std::strcmp(gfx::kResPresets[0].label, "360p") == 0, "360p label");
    check(std::strcmp(gfx::kResPresets[3].label, "1080p") == 0, "1080p label");
    check(std::strcmp(gfx::kResPresets[5].label, "2160p/4K") == 0, "4K label");
    for (const gfx::ResPreset& p : gfx::kResPresets) {
        const int labeled = std::atoi(p.label);
        const int height = (int)std::lround(720.0 * p.scale);
        const int width = (int)std::lround(1280.0 * p.scale);
        check(labeled == height, p.label);
        check(width * 9 == height * 16, "16:9");
    }
    check(std::fabs(gfx::clamp_res_scale(0.25f) - 0.5f) < 1e-6f, "floor");
    check(std::fabs(gfx::clamp_res_scale(0.75f) - 0.75f) < 1e-6f, "540p scale");
    check(std::fabs(gfx::clamp_res_scale(1.5f) - 1.5f) < 1e-6f, "1080p scale");
    check(std::fabs(gfx::clamp_res_scale(8.0f) - 4.0f) < 1e-6f, "ceiling");
    check(std::fabs(gfx::clamp_res_scale(NAN) - 1.0f) < 1e-6f, "nan");
    check(std::fabs(gfx::next_res_preset(0.5f) - 0.75f) < 1e-6f, "next after 360p");
    check(std::fabs(gfx::next_res_preset(3.0f) - 0.5f) < 1e-6f, "wrap after 4K");
    check(std::fabs(gfx::next_res_preset(4.0f) - 0.5f) < 1e-6f, "wrap above the list");
}

static void check_odin_compare() {
    (void)gfx::clamp_res_scale(0.25f);
    (void)gfx::clamp_res_scale(0.75f);
    (void)gfx::clamp_res_scale(1.5f);
    (void)gfx::clamp_res_scale(8.0f);
    (void)gfx::clamp_res_scale(NAN);
    (void)gfx::next_res_preset(0.5f);
    (void)gfx::next_res_preset(3.0f);
    (void)gfx::next_res_preset(4.0f);

    CHECK(g_logs.empty());
}

int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());
    check_presets();
    CHECK(g_logs.empty());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    check_odin_compare();

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    check_presets();
#if NSMBU_HAS_ODIN
    CHECK(!g_logs.empty());
    for (const std::string& line : g_logs)
        CHECK(line.compare(0, 12, "[odin] ONLY ") == 0);
    CHECK(env::odin_only_fallback_count() == 0);
#else
    CHECK(g_logs.empty());
#endif

    if (failures) {
        std::fprintf(stderr, "res_presets_test: %d check(s) failed\n", failures);
        return 1;
    }
    std::printf("res_presets_test: all checks passed\n");
    return 0;
}