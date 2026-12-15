#include "perf_hint.h"

#include "core/env.h"
#ifdef __ANDROID__
#include <android/performance_hint.h>
#include <android/thermal.h>
#include <jni.h>
#include <sched.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <vector>

#include "core/runtime.h"

#include "hooks/interp.h"
#include "heat_guard.h"
#include "core_choice.h"

namespace perf_hint {
namespace {
std::mutex g_mu;
std::vector<int32_t> g_tids;
bool g_changed = false;
APerformanceHintSession* g_session = nullptr;
int64_t g_target = 0;

std::atomic<bool> g_chosen{true};
std::atomic<int> g_set{-1};
void sync_choice() {
    const int mode = interp::mode();
    if (mode != 2 && mode != g_set.load()) {
        g_chosen = mode == 1;
        g_set = mode;
    }
}

void set_mode_auto(int mode) {
    g_set = mode;
    interp::set_mode(mode);
}

bool enabled() {
    static const bool on = [] { const char* e = env::PERF_HINT(); return !e || atoi(e) != 0; }();
    return on;
}

heat_guard::Limits heat_guard_limits() {
    const auto device = heat_guard::to_device(heat_guard::device.load());
    const auto setting = heat_guard::to_setting(heat_guard::choice.load());
    const heat_guard::Limits limits = heat_guard::limits(device, setting);
    static int logged = -1;
    if (logged != int(device) * 3 + int(setting)) {
        logged = int(device) * 3 + int(setting);
        if (limits.active)
            LOG("[perf] heat guard: %s%s %.2f/%.2f", heat_guard::device_name(device),
                setting == heat_guard::kRelaxed ? ", relaxed" : "", limits.pause, limits.resume);
        else
            LOG("[perf] heat guard: off (%s)", heat_guard::device_name(device));
    }
    return limits;
}

int64_t thread_cpu_ns() {
    timespec t{};
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return int64_t(t.tv_sec) * 1'000'000'000 + t.tv_nsec;
}

// Automatic 60 fps. Frame interpolation runs the game logic on every other pass, so where the phone
// draws fewer than 60 frames a second the whole game slows down (measured: 13.6 logic steps per
// second at 2,100 draws a frame). With 60 fps chosen (long press on the view button), interpolation
// is switched off while fewer than 50 frames a second are drawn, and back on once a 30 fps frame
// costs the render thread less than 14 ms (room for two). A switch back that fails again soon
// doubles the wait before the next try (5 s up to 2 min).
void adapt_60(int64_t now) {
    static int64_t windowStart = 0, windowCpu = 0, lastSwitch = 0, cooldown = 5'000'000'000;
    static int frames = 0, slow = 0, roomy = 0;
    if (!windowStart) { windowStart = now; windowCpu = thread_cpu_ns(); return; }
    ++frames;
    if (now - windowStart < 1'000'000'000) return;
    const double seconds = (now - windowStart) / 1e9, rate = frames / seconds;
    const int64_t cpu = thread_cpu_ns();
    const double msPerFrame = (cpu - windowCpu) / 1e6 / frames;
    windowStart = now; windowCpu = cpu; frames = 0;
    const int mode = interp::mode();
    sync_choice();
    heat_guard_limits();
    if (mode == 2) return;
    if (!g_chosen) {  // 60 fps not chosen
        slow = roomy = 0;
        return;
    }
    static bool hot = false;
    {
        const heat_guard::Limits limits = heat_guard_limits();
        static AThermalManager* thermal = AThermal_acquireManager();
        const float headroom = thermal ? AThermal_getThermalHeadroom(thermal, 10) : NAN;
        static int tick = 0;
        if (++tick % 15 == 0) LOG("[perf] thermal headroom %.2f%s", headroom, hot ? " (60 fps paused)" : "");
        const bool next = heat_guard::next_paused(hot, headroom, limits);
        if (next && !hot) LOG("[perf] 60 fps paused: thermal headroom %.2f", headroom);
        else if (!next && hot) {
            if (limits.active) LOG("[perf] 60 fps resumed: thermal headroom %.2f", headroom);
            else LOG("[perf] 60 fps resumed: heat guard off (thermal headroom %.2f)", headroom);
        }
        hot = next;
    }
    if (hot) {
        if (mode == 1) set_mode_auto(0);
        slow = roomy = 0;
        return;
    }
    if (interp::unlocked()) return;
    if (interp::paced_interpolation()) {
        if (mode == 0) { set_mode_auto(1); LOG("[perf] 60 fps on (paced)"); }
        return;
    }
    if (mode == 1) {
        slow = rate < 50 ? slow + 1 : 0;
        if (slow >= 2) {

            cooldown = now - lastSwitch < 30'000'000'000 ? std::min<int64_t>(cooldown * 2, 120'000'000'000)
                                                       : 5'000'000'000;
            set_mode_auto(0);
            lastSwitch = now; slow = roomy = 0;
            LOG("[perf] 60 fps paused: %.1f frames/s would slow the game down (retry in %.0f s)", rate, cooldown / 1e9);
        }
    } else if (mode == 0) {
        roomy = rate >= 28 && msPerFrame < 14.0 && now - lastSwitch >= cooldown ? roomy + 1 : 0;
        if (roomy >= 2) {
            set_mode_auto(1);
            lastSwitch = now; slow = roomy = 0;
            LOG("[perf] 60 fps resumed (render thread %.1f ms per frame)", msPerFrame);
        }
    }
}
}  // namespace

bool fps60_chosen() {
    sync_choice();  // a mode the settings overlay just set is the new choice
    return g_chosen;
}
void set_fps60_chosen(bool on) {
    g_chosen = on;
    set_mode_auto(on ? 1 : 0);
    LOG("[perf] 60 fps %s", on ? "chosen" : "off");
}

// The cores with the highest maximum clock (a Snapdragon 8 Elite has two at 4.47 GHz next to six at
// 3.53 GHz). The scheduler kept the render thread and the game thread on the slower cores while the
// fast ones idled at 1 GHz; the render thread's CPU time limits the frame rate in the open world.

static cpu_set_t fastest_cores(int& count) {
    cpu_set_t set;
    CPU_ZERO(&set);
    count = 0;
    long best = 0;
    std::vector<long> freq;
    for (int cpu = 0; cpu < CPU_SETSIZE && cpu < 64; cpu++) {
        char path[96];
        snprintf(path, sizeof path, "/sys/devices/system/cpu/cpu%d/cpufreq/cpuinfo_max_freq", cpu);
        FILE* f = fopen(path, "r");
        if (!f) break;
        long v = 0;
        if (fscanf(f, "%ld", &v) != 1) v = 0;
        fclose(f);
        freq.push_back(v);
        best = std::max(best, v);
    }
    long floor = best;
    for (;;) {
        int n = 0;
        long next = 0;
        for (long v : freq) {
            if (v >= floor) n++;
            else next = std::max(next, v);
        }
        if (n >= 2 || next <= 0) break;
        floor = next;
    }
    for (size_t cpu = 0; cpu < freq.size(); cpu++)
        if (best > 0 && freq[cpu] >= floor) { CPU_SET(cpu, &set); count++; }
    return set;
}

void add_current_thread() {
    static const bool pin = [] { const char* e = env::FAST_CORES(); return !e || atoi(e) != 0; }();
    if (pin) {
        int n = 0;
        cpu_set_t set = fastest_cores(n);

        if (n > 0 && n < (int)sysconf(_SC_NPROCESSORS_CONF)) {
            const bool ok = sched_setaffinity(0, sizeof set, &set) == 0;
            LOG("[perf] thread %d on the %d fastest cores: %s", gettid(), n, ok ? "yes" : "refused");
        }
    }
    core_choice::frame_thread(true);
    if (!enabled()) return;
    std::lock_guard<std::mutex> lk(g_mu);
    g_tids.push_back((int32_t)gettid());
    g_changed = true;
}

void frame_done() {
    using clock = std::chrono::steady_clock;
    static clock::time_point last{};
    const auto now = clock::now();
    const int64_t interval = last == clock::time_point{} ? 0 : (now - last).count();
    last = now;
    adapt_60(now.time_since_epoch().count());
    if (!enabled()) return;
    std::lock_guard<std::mutex> lk(g_mu);

    const int out = interp::mode() ? std::max(30, interp::output_fps()) : 60;
    const int64_t target = 1'000'000'000LL / out;
    if (g_changed) {

        g_changed = false;
        if (g_session) APerformanceHint_closeSession(g_session);
        g_session = nullptr;
        if (APerformanceHintManager* m = APerformanceHint_getManager())
            g_session = APerformanceHint_createSession(m, g_tids.data(), g_tids.size(), target);
        g_target = target;
        LOG("[perf] performance hint session for %zu threads: %s", g_tids.size(), g_session ? "on" : "unavailable");
    }
    if (g_session && target != g_target) {
        APerformanceHint_updateTargetWorkDuration(g_session, target);
        g_target = target;
    }

    if (g_session && interval > 0 && interval < 1'000'000'000)
        APerformanceHint_reportActualWorkDuration(g_session, interval);
}
}  // namespace perf_hint

extern "C" JNIEXPORT void JNICALL Java_org_nsmbrecomp_nsmbu_HeatGuardDevice_nativeSetDeviceClass(JNIEnv*, jclass, jint device) {
    heat_guard::device = heat_guard::to_device(device);
}

#else
namespace perf_hint {
void add_current_thread() {}
void frame_done() {}
bool fps60_chosen() { return false; }
void set_fps60_chosen(bool) {}
}  // namespace perf_hint
#endif
