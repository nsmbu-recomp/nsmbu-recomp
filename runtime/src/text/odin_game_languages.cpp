#include "text/game_languages.h"

#include "core/odin_log.h"

#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void game_lang_name(int language, const char** out);
extern "C" void game_lang_usable(int language, bool carried, int* out);
extern "C" void game_lang_choose(int language, bool carried, int* out);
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

bool odin_take_usable(int language, bool carried_flag, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("usable");
    if (!out)
        return false;
    game_lang_usable(language, carried_flag, out);
    return true;
#else
    (void)language;
    (void)carried_flag;
    (void)out;
    return false;
#endif
}

void odin_compare_usable(int language, bool carried_flag, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    game_lang_usable(language, carried_flag, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER usable field=language cpp=%d odin=%d", cxx, odin);
#else
    (void)language;
    (void)carried_flag;
    (void)cxx;
#endif
}

bool odin_take_choose(int language, bool carried_flag, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("choose");
    if (!out)
        return false;
    game_lang_choose(language, carried_flag, out);
    return true;
#else
    (void)language;
    (void)carried_flag;
    (void)out;
    return false;
#endif
}

void odin_compare_choose(int language, bool carried_flag, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    game_lang_choose(language, carried_flag, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER choose field=language cpp=%d odin=%d", cxx, odin);
#else
    (void)language;
    (void)carried_flag;
    (void)cxx;
#endif
}

}  // namespace game_lang
