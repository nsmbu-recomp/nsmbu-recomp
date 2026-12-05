#include "text/game_languages.h"

#include "core/odin_log.h"

#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void game_lang_name(int language, const char** out);
#endif

namespace game_lang {

bool odin_take_name(int language, const char** out) {
#if NSMBU_HAS_ODIN
    odin_only_log("name");
    if (!out)
        return false;
    game_lang_name(language, out);
    return *out != nullptr;
#else
    (void)language;
    (void)out;
    return false;
#endif
}

void odin_compare_name(int language, const char* cxx) {
#if NSMBU_HAS_ODIN
    const char* odin = nullptr;
    game_lang_name(language, &odin);
    if (!cxx || !odin || std::strcmp(cxx, odin) != 0)
        log_msg("[odin] DIFFER name field=text cpp=%s odin=%s", cxx ? cxx : "(null)", odin ? odin : "(null)");
#else
    (void)language;
    (void)cxx;
#endif
}

}  // namespace game_lang
