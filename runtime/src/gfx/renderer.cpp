
#include "app_title.h"
#include "gfx/renderer.h"
#include "gfx/screenshot.h"
#include "gfx/shader_warm.h"

#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <mutex>
#include <string>
#include <vector>
#include "core/env.h"
#include "core/runtime.h"
#include "gfx/post_color.h"
#include "core/user_error.h"
#ifdef _WIN32
#define strcasecmp _stricmp
#else
#include <strings.h>
#endif
#ifndef _WIN32
#include <unistd.h>
#endif
#ifdef __APPLE__
#include <TargetConditionals.h>
#include <mach-o/dyld.h>
#endif

#ifdef NSMBU_SDL_HOST
#include <SDL3/SDL_messagebox.h>
#ifdef __ANDROID__
#include <SDL3/SDL_timer.h>
#include "vulkan/android_driver.h"
#endif
#endif

#ifdef NSMBU_HAS_METAL

namespace gfx {
bool host_setting(const char* key, std::string& value);
void set_host_setting(const char* key, const std::string& value);
void show_startup_notice(const std::string& title, const std::string& text);
}
#endif

void select_decompiler_api(render::Api api);

namespace render {

const Backend* g_backend = nullptr;

namespace {
float env_sharpen() {
    const char* e = env::SHARPEN();
    return e ? post_color::clamp_sharpen(std::strtof(e, nullptr)) : 0.0f;
}
float env_vibrance() {
    const char* e = env::VIBRANCE();
    return e ? post_color::clamp_vibrance(std::strtof(e, nullptr)) : 1.0f;
}
std::atomic<float> g_sharpen{env_sharpen()};
std::atomic<float> g_vibrance{env_vibrance()};
}

float sharpen() { return g_sharpen.load(std::memory_order_relaxed); }
void set_sharpen(float v) {
    const float n = post_color::clamp_sharpen(v);
    if (g_sharpen.exchange(n, std::memory_order_relaxed) != n) LOG("[gfx] sharpening %.0f%%", n * 100.0f);
}
float vibrance() { return g_vibrance.load(std::memory_order_relaxed); }
void set_vibrance(float v) {
    const float n = post_color::clamp_vibrance(v);
    if (g_vibrance.exchange(n, std::memory_order_relaxed) != n) LOG("[gfx] colour %.0f%%", n * 100.0f);
}

namespace {
Api g_requested = Api::Metal;
std::string g_reason;
std::vector<std::string> g_args;
std::atomic<bool> g_shut{false};
std::atomic<bool> g_pref_changed{false};

bool parse(const char* s, Api& out) {
    if (!s) return false;
    if (!strcasecmp(s, "metal")) { out = Api::Metal; return true; }
    if (!strcasecmp(s, "vulkan") || !strcasecmp(s, "vk") || !strcasecmp(s, "moltenvk")) { out = Api::Vulkan; return true; }
    return false;
}

const Backend* backend_for(Api a) {
#ifdef NSMBU_HAS_METAL
    if (a == Api::Metal) return &metal_backend();
#endif
#ifdef NSMBU_HAS_VULKAN
    if (a == Api::Vulkan) return &vulkan_backend();
#endif
    return nullptr;
}

Api default_api() {
#ifdef NSMBU_HAS_METAL
    return Api::Metal;
#else
    return Api::Vulkan;
#endif
}
}

const char* api_name(Api a) { return a == Api::Vulkan ? "Vulkan" : "Metal"; }
const char* api_key(Api a) { return a == Api::Vulkan ? "vulkan" : "metal"; }
bool compiled(Api a) { return backend_for(a) != nullptr; }
bool can_choose() { return compiled(Api::Metal) && compiled(Api::Vulkan); }
Api active() { return g_backend ? g_backend->api : g_requested; }
Api requested() { return g_requested; }
std::string fallback_reason() { return g_reason; }
uint64_t frame_count() { return g_backend ? g_backend->frame_count() : 0; }

Api preferred() {
    Api a = default_api();
#ifdef NSMBU_HAS_METAL
    std::string v;
    if (gfx::host_setting("renderer", v)) parse(v.c_str(), a);
#endif
    return compiled(a) ? a : default_api();
}

bool restart_pending() { return g_pref_changed && preferred() != active(); }

void set_preferred(Api a) {
    g_pref_changed = true;
#ifdef NSMBU_HAS_METAL
    gfx::set_host_setting("renderer", api_key(a));
#endif
    LOG("[gfx] renderer for the next start: %s", api_name(a));
}

void choose(int argc, char** argv) {
    Api a = preferred();
    const char* why = "default";
#ifdef NSMBU_HAS_METAL
    std::string saved;
    if (gfx::host_setting("renderer", saved)) why = "saved setting";
#endif
    if (parse(env::RENDERER_RUNTIME(), a)) why = "NSMBU_RENDERER_RUNTIME";
    for (int i = 1; i < argc; i++) {
        const char* v = nullptr;
        if (!strncmp(argv[i], "--renderer=", 11)) v = argv[i] + 11;
        else if (!strcmp(argv[i], "--renderer") && i + 1 < argc) v = argv[i + 1];
        if (v) {
            if (parse(v, a)) why = "command line";
            else LOG("[gfx] unknown renderer '%s' (metal or vulkan)", v);
        }
    }
    if (!compiled(a)) {
        g_reason = std::string(api_name(a)) + " is not built into this executable";
        LOG("[gfx] %s; using %s", g_reason.c_str(), api_name(default_api()));
        a = default_api();
    }
    g_requested = a;
    LOG("[gfx] renderer: %s (%s)", api_name(a), why);
    set_restart_args(argc, argv);
}

void set_restart_args(int argc, char** argv) {
    g_args.clear();
    for (int i = 0; i < argc; i++) {
        if (i > 0 && !strncmp(argv[i], "--renderer=", 11)) continue;
        if (i > 0 && !strcmp(argv[i], "--renderer")) { i++; continue; }
        g_args.push_back(argv[i]);
    }
}

void init() {
    const Backend* b = backend_for(g_requested);
    select_decompiler_api(b->api);
    g_backend = b;
    try {
        b->init();
        LOG("[gfx] %s renderer started", api_name(b->api));
        return;
    } catch (const std::exception& e) {
        g_reason = e.what();
    } catch (...) {
        g_reason = "unknown error";
    }
    const Backend* fallback = nullptr;
#ifdef NSMBU_HAS_METAL
    if (b->api != Api::Metal) fallback = &metal_backend();
#endif
    if (!fallback) {
#ifdef NSMBU_SDL_HOST

        LOG("FATAL: %s renderer could not start: %s", api_name(b->api), g_reason.c_str());
        const std::string text = std::string("The ") + api_name(b->api) + " renderer could not start.\n\n" + g_reason;
        const char* hidden = env::HIDDEN_WINDOWS();
#ifdef __ANDROID__

        if ((!hidden || !*hidden || !strcmp(hidden, "0")) && g_reason.find("Adreno") != std::string::npos) {

            const size_t at = g_reason.rfind("\n\n", g_reason.find("Adreno"));
            const std::string gpu = g_reason.substr(at == std::string::npos ? 0 : at + 2,
                                                    g_reason.find("\n\n", g_reason.find("Adreno")) - (at == std::string::npos ? 0 : at + 2));
            const std::string offer = "The graphics driver is too old for the game's Vulkan renderer.\n\n" + gpu +
                                      "\n\nA custom driver for Adreno GPUs (a driver ZIP package, for example Mesa "
                                      "Turnip) can replace it.";
            const SDL_MessageBoxButtonData buttons[] = {
                {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Quit"},
                {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Install GPU driver..."}};
            const SDL_MessageBoxData box{SDL_MESSAGEBOX_ERROR, nullptr, "New Super Mario Bros. U", offer.c_str(), 2, buttons, nullptr};
            int choice = 0;
            if (SDL_ShowMessageBox(&box, &choice) && choice == 1) {
                gfxvk::drivers::request_install(true);
                for (;;) SDL_Delay(1000);
            }
            fflush(stderr);
            log_flush();
            _Exit(1);
        }
#endif
        if (!hidden || !*hidden || !strcmp(hidden, "0")) user_error::show_fatal(text);
        fflush(stderr);
        log_flush();
        _Exit(1);
#else
        fatal("%s renderer could not start: %s", api_name(b->api), g_reason.c_str());
#endif
    }
    LOG("[gfx] %s renderer could not start: %s -- falling back to %s", api_name(b->api), g_reason.c_str(),
        api_name(fallback->api));
    select_decompiler_api(fallback->api);
    g_backend = fallback;
    fallback->init();
    LOG("[gfx] %s renderer started (fallback)", api_name(fallback->api));
#ifdef NSMBU_HAS_METAL
    gfx::show_startup_notice(std::string(api_name(b->api)) + " could not start",
                             "The game is running with " + std::string(api_name(fallback->api)) + " instead.\n\n" + g_reason +
                                 "\n\nGraphics > Renderer selects the renderer for the next start.");
#endif
}

// Android setup reads "<stop file>.progress" while the warm activity is up.
// The line is "done total detail". total is 0 until the scene's shader count is fixed.
static void write_warm_progress(const char* spec, unsigned long long done, unsigned long long total,
                                const char* detail) {
    if (!spec || !*spec || !std::strcmp(spec, "1")) return;
    const std::string path = std::string(spec) + ".progress";
    const std::string temp = path + ".tmp";
    char line[192];
    std::snprintf(line, sizeof line, "%llu %llu %s\n", done, total, detail ? detail : "");
    if (FILE* out = std::fopen(temp.c_str(), "wb")) {
        std::fputs(line, out);
        std::fclose(out);
        std::rename(temp.c_str(), path.c_str());
    }
}

bool shader_warm_tick(uint64_t done, uint64_t seen, bool plan, bool compiling, bool* release_compiles) {
    if (release_compiles) *release_compiles = false;
    const char* spec = env::SHADER_WARM();
    if (!spec || !*spec || !std::strcmp(spec, "0")) return false;
    using clock = std::chrono::steady_clock;
    static const bool armed = (std::setvbuf(stderr, nullptr, _IONBF, 0), true);
    (void)armed;
    static auto started = clock::now();
    static auto quiet = clock::now();
    static auto logged = clock::time_point{};
    static uint64_t last = ~uint64_t{0};
    static uint64_t last_seen = ~uint64_t{0};
    static uint64_t last_done = ~uint64_t{0};
    static uint64_t logged_total = ~uint64_t{0};
    static bool count_locked = false;
    static auto seen_since = clock::now();
    static auto done_since = clock::now();
    auto now = clock::now();
    bool stop = false;
    if (std::strcmp(spec, "1") != 0) {
        static auto polled = clock::time_point{};
        if (now - polled >= std::chrono::milliseconds(200)) {
            polled = now;
            if (FILE* f = std::fopen(spec, "rb")) {
                std::fclose(f);
                stop = true;
            }
        }
    }
    auto publish = [&](unsigned long long shown, unsigned long long total, const char* detail) {
        write_warm_progress(spec, shown, total, detail);
        LOG("[warm] progress %llu %llu %s", shown, total, detail ? detail : "");
    };
    if (!plan) {
        const unsigned long long shown = seen > done ? seen : done;
        auto settled = [&]() {
            char detail[64];
            std::snprintf(detail, sizeof detail, "%llu shaders", shown);
            publish(shown, 0, detail);
            return true;
        };
        if (stop) return settled();
        if (done != last) {
            last = done;
            quiet = now;
        }
        if (logged == clock::time_point{} || now - logged >= std::chrono::milliseconds(500)) {
            logged = now;
            char detail[64];
            std::snprintf(detail, sizeof detail, "%llu shaders", shown);
            publish(shown, 0, detail);
        }
        if (now - started > std::chrono::minutes(15)) return settled();
        if (done > 0 && now - quiet > std::chrono::seconds(30)) return settled();
        if (done == 0 && now - started > std::chrono::minutes(3)) return settled();
        return false;
    }
    if (seen != last_seen) {
        last_seen = seen;
        seen_since = now;
    }
    if (done != last_done) {
        last_done = done;
        done_since = now;
    }
    auto elapsed_ms = [](clock::time_point from, clock::time_point to) {
        return std::chrono::duration_cast<std::chrono::milliseconds>(to - from).count();
    };
    if (seen > 0 && elapsed_ms(seen_since, now) >= kShaderWarmDiscoverMs) count_locked = true;
    ShaderWarmView sample;
    sample.seen = seen;
    sample.done = done;
    sample.compiling = compiling;
    sample.stop = stop;
    sample.count_locked = count_locked;
    sample.elapsed_ms = elapsed_ms(started, now);
    sample.seen_stable_ms = elapsed_ms(seen_since, now);
    sample.done_stable_ms = elapsed_ms(done_since, now);
    const ShaderWarmDecision decision = decide_shader_warm(sample);
    if (release_compiles) *release_compiles = decision.release;
    char fraction[64];
    const char* detail = decision.detail;
    if (!detail) {
        std::snprintf(fraction, sizeof fraction, "%llu of %llu shaders",
                      (unsigned long long)decision.done, (unsigned long long)decision.total);
        detail = fraction;
    }
    if (logged == clock::time_point{} || now - logged >= std::chrono::milliseconds(500) ||
        decision.finished || decision.total != logged_total) {
        logged = now;
        logged_total = decision.total;
        publish(decision.done, decision.total, detail);
    }
    return decision.finished;
}

void run_main_loop() { g_backend->run_main_loop(); }

void shutdown() {
    if (g_shut.exchange(true) || !g_backend || !g_backend->shutdown) return;
    screenshot::finish();
    g_backend->shutdown();
}

bool restart() {
#if defined(_WIN32) || TARGET_OS_IPHONE
    return false;  // iOS: an app cannot exec itself
#else
    std::string exe;
#ifdef __APPLE__
    char buf[4096];
    uint32_t size = sizeof buf;
    if (_NSGetExecutablePath(buf, &size) == 0) exe = buf;
#else
    char buf[4096];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof buf - 1);
    if (n > 0) exe.assign(buf, (size_t)n);
#endif
    if (exe.empty() || g_args.empty()) return false;
    LOG("[gfx] restarting with the %s renderer", api_name(preferred()));
    shutdown();
    std::vector<char*> av;
    for (auto& s : g_args) av.push_back(const_cast<char*>(s.c_str()));
    av.push_back(nullptr);

    env::unset(env::RENDERER_RUNTIME);
    fflush(stdout);
    fflush(stderr);
    execv(exe.c_str(), av.data());
    LOG("[gfx] restart failed: %s", strerror(errno));
    return false;
#endif
}

}
