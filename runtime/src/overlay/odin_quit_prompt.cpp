#include "overlay/quit_prompt.h"

#include "core/odin_log.h"

#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void quit_decide(bool confirmed, bool busy, bool game_window, bool gameplay, bool suppressed,
                            bool test_answer, int* out);
extern "C" void quit_gameplay_stage(const uint8_t* text, int n, bool* out);
extern "C" void quit_test_answer(const char* text, int* out);
extern "C" void quit_suppressed(const char* hidden, const char* exit_frame, const char* no_host, const char* selftest,
                                const char* opt, bool* out);
#endif

namespace quitprompt {

bool odin_take_decide(const Request& request, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("decide");
    if (!out)
        return false;
    quit_decide(request.confirmed, request.busy, request.game_window, request.gameplay, request.suppressed,
                request.test_answer, out);
    return true;
#else
    (void)request;
    (void)out;
    return false;
#endif
}

void odin_compare_decide(const Request& request, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    quit_decide(request.confirmed, request.busy, request.game_window, request.gameplay, request.suppressed,
                request.test_answer, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER decide field=action cpp=%d odin=%d", cxx, odin);
#else
    (void)request;
    (void)cxx;
#endif
}

bool odin_take_gameplay_stage(const std::string& stage, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("gameplay_stage");
    if (!out)
        return false;
    const auto* bytes = reinterpret_cast<const uint8_t*>(stage.data());
    quit_gameplay_stage(stage.empty() ? nullptr : bytes, int(stage.size()), out);
    return true;
#else
    (void)stage;
    (void)out;
    return false;
#endif
}

void odin_compare_gameplay_stage(const std::string& stage, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    const auto* bytes = reinterpret_cast<const uint8_t*>(stage.data());
    quit_gameplay_stage(stage.empty() ? nullptr : bytes, int(stage.size()), &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER gameplay_stage field=stage cpp=%d odin=%d", int(cxx), int(odin));
#else
    (void)stage;
    (void)cxx;
#endif
}

bool odin_take_test_answer(const char* text, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("test_answer");
    if (!out)
        return false;
    quit_test_answer(text, out);
    return true;
#else
    (void)text;
    (void)out;
    return false;
#endif
}

void odin_compare_test_answer(const char* text, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    quit_test_answer(text, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER test_answer field=answer cpp=%d odin=%d", cxx, odin);
#else
    (void)text;
    (void)cxx;
#endif
}

bool odin_take_suppressed(const char* hidden, const char* exit_frame, const char* no_host, const char* selftest,
                         const char* opt, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("suppressed");
    if (!out)
        return false;
    quit_suppressed(hidden, exit_frame, no_host, selftest, opt, out);
    return true;
#else
    (void)hidden;
    (void)exit_frame;
    (void)no_host;
    (void)selftest;
    (void)opt;
    (void)out;
    return false;
#endif
}

void odin_compare_suppressed(const char* hidden, const char* exit_frame, const char* no_host, const char* selftest,
                             const char* opt, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    quit_suppressed(hidden, exit_frame, no_host, selftest, opt, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER suppressed field=suppressed cpp=%d odin=%d", int(cxx), int(odin));
#else
    (void)hidden;
    (void)exit_frame;
    (void)no_host;
    (void)selftest;
    (void)opt;
    (void)cxx;
#endif
}

}  // namespace quitprompt
