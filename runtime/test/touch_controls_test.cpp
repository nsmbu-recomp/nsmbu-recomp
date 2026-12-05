#include "platform/phone_rumble.h"
#include "platform/touch_buttons.h"

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

static std::vector<std::string> logs;
void log_msg(const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    logs.push_back(buf);
    fprintf(stderr, "%s\n", buf);
}

int main() {
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());
    using namespace touch_buttons;
    assert(visible(Automatic, false, false));
    assert(!visible(Automatic, true, false));
    assert(visible(Automatic, true, true));
    assert(visible(AlwaysShow, true, false));
    assert(!visible(Hide, false, false));
    assert(visible(Hide, true, true));
    controller = true;
    reveal_until = 0;
    assert(!visible_now());
    reveal();
    assert(visible_now());
    controller = false;
    reveal_until = 0;
    assert(visible_now());

    using namespace phone_rumble;
    assert(parse(nullptr) == kTouch && parse("1") == kTouch && parse("touch") == kTouch);
    assert(parse("0") == kOff && parse("garbage") == kOff);
    assert(parse("2") == kFallback && parse("fallback") == kFallback);
    for (bool touch : {false, true})
        for (bool motor : {false, true}) {
            assert(!allowed(kOff, touch, motor));
            assert(allowed(kTouch, touch, motor) == touch);
            assert(allowed(kFallback, touch, motor) == (touch || !motor));
        }
    assert(!touch_selected(true, false));
    assert(touch_selected(true, true));
    assert(!touch_selected(false, true));
    Refresh lease;
    assert(!lease.send(0, 0));
    assert(lease.send(65535, 1));
    assert(!lease.send(65535, 100));
    assert(lease.send(65535, 101));
    assert(lease.send(0, 102));
    assert(!lease.send(0, 1000));
    assert(lease.send(32768, 1001));
    assert(lease.send(10000, 1002));
    const char* texts[] = {nullptr, "1", "touch", "0", "garbage", "2", "fallback"};
    phone_rumble::Mode saved[7];
    for (int i = 0; i < 7; i++)
        saved[i] = phone_rumble::parse(texts[i]);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int i = 0; i < 7; i++)
        assert(phone_rumble::parse(texts[i]) == saved[i]);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(phone_rumble::parse("fallback") == phone_rumble::kFallback);
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    bool saved_allowed[12];
    int n = 0;
    for (phone_rumble::Mode mode : {phone_rumble::kOff, phone_rumble::kTouch, phone_rumble::kFallback})
        for (int touch = 0; touch < 2; touch++)
            for (int motor = 0; motor < 2; motor++)
                saved_allowed[n++] = phone_rumble::allowed(mode, touch, motor);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    n = 0;
    for (phone_rumble::Mode mode : {phone_rumble::kOff, phone_rumble::kTouch, phone_rumble::kFallback})
        for (int touch = 0; touch < 2; touch++)
            for (int motor = 0; motor < 2; motor++)
                assert(phone_rumble::allowed(mode, touch, motor) == saved_allowed[n++]);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(phone_rumble::allowed(phone_rumble::kFallback, false, false));
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    bool saved_touch[4];
    int t = 0;
    for (int controls = 0; controls < 2; controls++)
        for (int last = 0; last < 2; last++)
            saved_touch[t++] = phone_rumble::touch_selected(controls, last);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    t = 0;
    for (int controls = 0; controls < 2; controls++)
        for (int last = 0; last < 2; last++)
            assert(phone_rumble::touch_selected(controls, last) == saved_touch[t++]);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(phone_rumble::touch_selected(true, true));
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    bool saved_visible[12];
    int v = 0;
    for (int mode = touch_buttons::Automatic; mode <= touch_buttons::Hide; mode++)
        for (int controller = 0; controller < 2; controller++)
            for (int revealed = 0; revealed < 2; revealed++)
                saved_visible[v++] = touch_buttons::visible(mode, controller, revealed);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    v = 0;
    for (int mode = touch_buttons::Automatic; mode <= touch_buttons::Hide; mode++)
        for (int controller = 0; controller < 2; controller++)
            for (int revealed = 0; revealed < 2; revealed++)
                assert(touch_buttons::visible(mode, controller, revealed) == saved_visible[v++]);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(touch_buttons::visible(touch_buttons::AlwaysShow, true, false));
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    assert(!std::strcmp(env::PHONE_RUMBLE.name(), "NSMBU_PHONE_RUMBLE"));
    std::puts("touch controls policy: ok");
    return 0;
}
