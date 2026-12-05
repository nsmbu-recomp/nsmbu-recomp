#include "gfx/aspect_ui.h"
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
static void put_env(const char* name, const char* value) { setenv(name, value, 1); }
static void clear_env(const char* name) { unsetenv(name); }

static void check(bool ok) {
    if (!ok) {
        std::fprintf(stderr, "aspect ui check failed\n");
        std::exit(1);
    }
}

int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());
    using namespace aspect::ui;
    const float w = 1280.0f, h = 720.0f;
    float diagonal[8] = {2.0f / w, 0, 0, 0, 0, 2.0f / h, 0, 0};
    check(screen_matrix(diagonal, 8, w, h));

    float packed[8] = {2.0f / w, -1.0f, 0, 0, 0, 2.0f / h, -1.0f, 0};
    check(screen_matrix(packed, 8, w, h));

    float vec2[2] = {2.0f / w, 2.0f / h};
    check(screen_matrix(vec2, 2, w, h));

    float persp[8] = {1.2f, 0.3f, 0.1f, 0, 0.2f, 0.9f, 0.4f, 1.0f};
    check(!screen_matrix(persp, 8, w, h));

    float noise[8] = {0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f};
    check(!screen_matrix(noise, 8, w, h));

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    check(screen_matrix(diagonal, 8, w, h));
    check(screen_matrix(packed, 8, w, h));
    check(screen_matrix(vec2, 2, w, h));
    check(!screen_matrix(persp, 8, w, h));
    check(!screen_matrix(noise, 8, w, h));
    check(g_logs.empty());
    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    check(screen_matrix(diagonal, 8, w, h));
#if NSMBU_HAS_ODIN
    check(!g_logs.empty());
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0);
    check(env::odin_only_fallback_count() == 0);
#else
    check(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    return 0;
}
