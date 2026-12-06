
#pragma once
#include "core/env.h"
#include <cstring>
#include <string>

namespace quitprompt {

constexpr int kSaveSlot = 1;

bool odin_take_gameplay_stage(const std::string& stage, bool* out);
void odin_compare_gameplay_stage(const std::string& stage, bool cxx);

inline bool gameplay_stage_cxx(const std::string& stage) { return !stage.empty(); }

inline bool gameplay_stage(const std::string& stage) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_gameplay_stage(stage, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = gameplay_stage_cxx(stage);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_gameplay_stage(stage, cxx);
    return cxx;
}

using Env = const char* (*)(const env::Var&);
inline bool env_on(const char* v) { return v && *v && strcmp(v, "0") != 0; }

bool odin_take_suppressed(const char* hidden, const char* exit_frame, const char* no_host, const char* selftest,
                         const char* opt, bool* out);
void odin_compare_suppressed(const char* hidden, const char* exit_frame, const char* no_host, const char* selftest,
                             const char* opt, bool cxx);

inline bool suppressed_cxx(const char* hidden, const char* exit_frame, const char* no_host, const char* selftest,
                           const char* opt) {
    return env_on(hidden) || env_on(exit_frame) || no_host || selftest || (opt && !env_on(opt));
}

inline bool suppressed(Env env) {
    const char* hidden = env(env::HIDDEN_WINDOWS);
    const char* exit_frame = env(env::EXIT_AT_FRAME);
    const char* no_host = env(env::NO_HOST_INPUT);
    const char* selftest = env(env::CONTROLS_SELFTEST);
    const char* opt = env(env::QUIT_PROMPT);
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_suppressed(hidden, exit_frame, no_host, selftest, opt, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = suppressed_cxx(hidden, exit_frame, no_host, selftest, opt);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_suppressed(hidden, exit_frame, no_host, selftest, opt, cxx);
    return cxx;
}

enum class Answer { None, Quit, Cancel, SaveAndQuit };
bool odin_take_test_answer(const char* text, int* out);
void odin_compare_test_answer(const char* text, int cxx);

inline Answer test_answer_cxx(const char* v) {
    if (!v) return Answer::None;
    if (!strcmp(v, "quit")) return Answer::Quit;
    if (!strcmp(v, "cancel")) return Answer::Cancel;
    if (!strcmp(v, "save")) return Answer::SaveAndQuit;
    return Answer::None;
}

inline Answer test_answer(Env env) {
    const char* text = env(env::TEST_QUIT_ANSWER);
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = int(Answer::None);
        if (odin_take_test_answer(text, &odin))
            return Answer(odin);
    }
    env::odin_only_note_fallback();
    const Answer cxx = test_answer_cxx(text);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_test_answer(text, int(cxx));
    return cxx;
}

enum class Action { Quit, Ask, Ignore };
struct Request {
    bool confirmed = false;
    bool busy = false;
    bool game_window = false;
    bool gameplay = false;
    bool suppressed = false;
    bool test_answer = false;
};
bool odin_take_decide(const Request& request, int* out);
void odin_compare_decide(const Request& request, int cxx);

inline Action decide_cxx(const Request& r) {
    if (r.confirmed) return Action::Quit;
    if (r.busy) return Action::Ignore;
    if (!r.game_window || !r.gameplay) return Action::Quit;
    if (r.suppressed && !r.test_answer) return Action::Quit;
    return Action::Ask;
}

inline Action decide(const Request& r) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = int(Action::Quit);
        if (odin_take_decide(r, &odin))
            return Action(odin);
    }
    env::odin_only_note_fallback();
    const Action cxx = decide_cxx(r);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_decide(r, int(cxx));
    return cxx;
}

}
