#include "overlay/quit_prompt.h"

#include "core/odin_log.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void quit_decide(bool confirmed, bool busy, bool game_window, bool gameplay, bool suppressed,
                            bool test_answer, int* out);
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

}  // namespace quitprompt
