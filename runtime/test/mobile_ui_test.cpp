#include "core/env.h"
#include "overlay/mobile_ui.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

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

static int g_pass = 0, g_fail = 0;

static void check(bool ok, const char* msg) {
    if (ok) ++g_pass;
    else {
        ++g_fail;
        std::printf("FAIL: %s\n", msg);
    }
}

int main() {
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());
    const mobile_ui::Layout phone = mobile_ui::layout(450, 450 / 160.0f, mobile_ui::kAutomatic, 1080, 2400);
    check(phone.phone, "tall phone");
    check(phone.scale >= 1.0f, "phone scale");
    check(phone.control_mm(450) >= 7.0f, "phone control height");
    const mobile_ui::Layout tablet = mobile_ui::layout(320, 2.0f, mobile_ui::kAutomatic, 1920, 1200);
    check(!tablet.phone, "tablet");
    setenv(env::ODIN.name(), "1", 1);
    g_logs.clear();
    const mobile_ui::Layout phone_shadow = mobile_ui::layout(450, 450 / 160.0f, mobile_ui::kAutomatic, 1080, 2400);
    const mobile_ui::Layout tablet_shadow = mobile_ui::layout(320, 2.0f, mobile_ui::kAutomatic, 1920, 1200);
    check(phone_shadow.phone == phone.phone && std::fabs(phone_shadow.scale - phone.scale) < 1e-5f &&
              std::fabs(phone_shadow.pad_y - phone.pad_y) < 1e-5f,
          "odin shadow phone");
    check(!tablet_shadow.phone && std::fabs(tablet_shadow.scale - tablet.scale) < 1e-5f, "odin shadow tablet");
    check(g_logs.empty(), "odin shadow layout logs");
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    const mobile_ui::Layout phone_only = mobile_ui::layout(450, 450 / 160.0f, mobile_ui::kAutomatic, 1080, 2400);
    check(phone_only.phone && std::fabs(phone_only.scale - phone.scale) < 1e-5f, "odin only layout");
#if NSMBU_HAS_ODIN
    check(!g_logs.empty(), "odin only layout log");
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0, "odin only layout prefix");
    check(env::odin_only_fallback_count() == 0, "odin only layout no fallback");
#else
    check(g_logs.empty(), "odin layout absent");
#endif
    unsetenv(env::ODIN_ONLY.name());
    const mobile_ui::Layout handheld = mobile_ui::android_settings(440, 2.75f, 1920, 1080);
    check(handheld.pad_y == mobile_ui::kPhonePad, "android settings padding");
    check(handheld.control_mm(440) >= 10.0f, "android settings control height");
    check(handheld.scale > tablet.scale, "android settings larger than tablet automatic");
    setenv(env::ODIN.name(), "1", 1);
    g_logs.clear();
    const mobile_ui::Layout handheld_shadow = mobile_ui::android_settings(440, 2.75f, 1920, 1080);
    check(handheld_shadow.pad_y == handheld.pad_y && std::fabs(handheld_shadow.scale - handheld.scale) < 1e-5f &&
              handheld_shadow.phone == handheld.phone,
          "odin shadow android settings");
    check(g_logs.empty(), "odin shadow android logs");
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    const mobile_ui::Layout handheld_only = mobile_ui::android_settings(440, 2.75f, 1920, 1080);
    check(std::fabs(handheld_only.scale - handheld.scale) < 1e-5f && handheld_only.pad_y == mobile_ui::kPhonePad,
          "odin only android settings");
#if NSMBU_HAS_ODIN
    check(!g_logs.empty(), "odin only android log");
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0, "odin only android prefix");
    check(env::odin_only_fallback_count() == 0, "odin only android no fallback");
#else
    check(g_logs.empty(), "odin android absent");
#endif
    unsetenv(env::ODIN_ONLY.name());
    check(std::fabs(mobile_ui::desktop_scale(2.0f, 1504) - 2.0f) < 1e-5f, "desktop hidpi");
    setenv(env::ODIN.name(), "1", 1);
    g_logs.clear();
    check(std::fabs(mobile_ui::desktop_scale(2.0f, 1504) - 2.0f) < 1e-5f, "odin shadow desktop");
    check(std::fabs(mobile_ui::desktop_scale(1.0f, 400) - 1.0f) < 1e-5f, "odin shadow floor");
    check(std::fabs(mobile_ui::desktop_scale(1.0f, 1640) - 2.0f) < 1e-5f, "odin shadow tall");
    check(g_logs.empty(), "odin shadow logs");
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    check(std::fabs(mobile_ui::desktop_scale(2.0f, 1504) - 2.0f) < 1e-5f, "odin only desktop");
#if NSMBU_HAS_ODIN
    check(!g_logs.empty(), "odin only log");
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0, "odin only prefix");
    check(env::odin_only_fallback_count() == 0, "odin only no fallback");
#else
    check(g_logs.empty(), "odin absent");
#endif
    unsetenv(env::ODIN_ONLY.name());
    std::printf("mobile_ui_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
