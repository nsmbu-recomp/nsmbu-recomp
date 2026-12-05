

#include "overlay/quit_prompt.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

static int g_failed = 0;
#define CHECK(cond)                                                                       \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            g_failed++;                                                                   \
        }                                                                                 \
    } while (0)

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

static std::map<std::string, std::string> g_env;
static const char* fake_env(const env::Var& var) {
    auto it = g_env.find((var).name());
    return it == g_env.end() ? nullptr : it->second.c_str();
}

int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());
    using namespace quitprompt;

    CHECK(!gameplay_stage(""));
    CHECK(gameplay_stage("1-1"));

    g_env.clear();
    CHECK(!suppressed(fake_env));
    for (env::Var v : {env::HIDDEN_WINDOWS, env::EXIT_AT_FRAME}) {
        g_env = {{(v).name(), "1"}};
        CHECK(suppressed(fake_env));
        g_env = {{(v).name(), "0"}};
        CHECK(!suppressed(fake_env));
    }
    g_env = {{env::EXIT_AT_FRAME.name(), "4000"}};
    CHECK(suppressed(fake_env));
    g_env = {{env::NO_HOST_INPUT.name(), "1"}};
    CHECK(suppressed(fake_env));
    g_env = {{env::CONTROLS_SELFTEST.name(), "1"}};
    CHECK(suppressed(fake_env));
    g_env = {{env::QUIT_PROMPT.name(), "0"}};
    CHECK(suppressed(fake_env));
    g_env = {{env::QUIT_PROMPT.name(), "1"}};
    CHECK(!suppressed(fake_env));

    g_env.clear();
    CHECK(test_answer(fake_env) == Answer::None);
    g_env = {{env::TEST_QUIT_ANSWER.name(), "quit"}};
    CHECK(test_answer(fake_env) == Answer::Quit);
    g_env = {{env::TEST_QUIT_ANSWER.name(), "cancel"}};
    CHECK(test_answer(fake_env) == Answer::Cancel);
    g_env = {{env::TEST_QUIT_ANSWER.name(), "save"}};
    CHECK(test_answer(fake_env) == Answer::SaveAndQuit);
    g_env = {{env::TEST_QUIT_ANSWER.name(), "maybe"}};
    CHECK(test_answer(fake_env) == Answer::None);

    Request playing;
    playing.game_window = true;
    playing.gameplay = true;
    CHECK(decide(playing) == Action::Ask);

    Request r = playing;
    r.gameplay = false;
    CHECK(decide(r) == Action::Quit);
    r = playing;
    r.game_window = false;
    CHECK(decide(r) == Action::Quit);
    r = playing;
    r.suppressed = true;
    CHECK(decide(r) == Action::Quit);
    r.test_answer = true;
    CHECK(decide(r) == Action::Ask);
    r = playing;
    r.busy = true;
    CHECK(decide(r) == Action::Ignore);
    r.confirmed = true;
    CHECK(decide(r) == Action::Quit);
    r = playing;
    r.confirmed = true;
    CHECK(decide(r) == Action::Quit);

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    CHECK(decide(playing) == Action::Ask);
    Request shadow = playing;
    shadow.gameplay = false;
    CHECK(decide(shadow) == Action::Quit);
    shadow = playing;
    shadow.busy = true;
    CHECK(decide(shadow) == Action::Ignore);
    shadow.confirmed = true;
    CHECK(decide(shadow) == Action::Quit);
    shadow = playing;
    shadow.suppressed = true;
    CHECK(decide(shadow) == Action::Quit);
    shadow.test_answer = true;
    CHECK(decide(shadow) == Action::Ask);
    CHECK(!gameplay_stage(""));
    CHECK(gameplay_stage("1-1"));
    g_env.clear();
    CHECK(test_answer(fake_env) == Answer::None);
    g_env = {{env::TEST_QUIT_ANSWER.name(), "quit"}};
    CHECK(test_answer(fake_env) == Answer::Quit);
    g_env = {{env::TEST_QUIT_ANSWER.name(), "cancel"}};
    CHECK(test_answer(fake_env) == Answer::Cancel);
    g_env = {{env::TEST_QUIT_ANSWER.name(), "save"}};
    CHECK(test_answer(fake_env) == Answer::SaveAndQuit);
    g_env = {{env::TEST_QUIT_ANSWER.name(), "maybe"}};
    CHECK(test_answer(fake_env) == Answer::None);
    g_env.clear();
    CHECK(!suppressed(fake_env));
    g_env = {{env::HIDDEN_WINDOWS.name(), "1"}};
    CHECK(suppressed(fake_env));
    g_env = {{env::HIDDEN_WINDOWS.name(), "0"}};
    CHECK(!suppressed(fake_env));
    g_env = {{env::EXIT_AT_FRAME.name(), "4000"}};
    CHECK(suppressed(fake_env));
    g_env = {{env::NO_HOST_INPUT.name(), "1"}};
    CHECK(suppressed(fake_env));
    g_env = {{env::QUIT_PROMPT.name(), "0"}};
    CHECK(suppressed(fake_env));
    g_env = {{env::QUIT_PROMPT.name(), "1"}};
    CHECK(!suppressed(fake_env));
    CHECK(g_logs.empty());
    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    CHECK(decide(playing) == Action::Ask);
#if NSMBU_HAS_ODIN
    CHECK(!g_logs.empty());
    for (const std::string& line : g_logs)
        CHECK(line.compare(0, 12, "[odin] ONLY ") == 0);
    CHECK(env::odin_only_fallback_count() == 0);
#else
    CHECK(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    CHECK(gameplay_stage("1-1"));
#if NSMBU_HAS_ODIN
    CHECK(!g_logs.empty());
    for (const std::string& line : g_logs)
        CHECK(line.compare(0, 12, "[odin] ONLY ") == 0);
    CHECK(env::odin_only_fallback_count() == 0);
#else
    CHECK(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    g_env = {{env::TEST_QUIT_ANSWER.name(), "quit"}};
    CHECK(test_answer(fake_env) == Answer::Quit);
#if NSMBU_HAS_ODIN
    CHECK(!g_logs.empty());
    for (const std::string& line : g_logs)
        CHECK(line.compare(0, 12, "[odin] ONLY ") == 0);
    CHECK(env::odin_only_fallback_count() == 0);
#else
    CHECK(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    g_env = {{env::HIDDEN_WINDOWS.name(), "1"}};
    CHECK(suppressed(fake_env));
#if NSMBU_HAS_ODIN
    CHECK(!g_logs.empty());
    for (const std::string& line : g_logs)
        CHECK(line.compare(0, 12, "[odin] ONLY ") == 0);
    CHECK(env::odin_only_fallback_count() == 0);
#else
    CHECK(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    if (g_failed) {
        std::fprintf(stderr, "quit_prompt_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("quit_prompt_test: all checks passed\n");
    return 0;
}
