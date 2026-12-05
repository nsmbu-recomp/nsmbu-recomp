#include "core/window_title.h"

#include "core/odin_log.h"

#include <cstring>
#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void window_game_label(const char* name, int version, char* out, size_t cap);
extern "C" void window_format_base(const char* version, const char* app, const char* game_name, int game_version,
                                   char* out, size_t cap);
#endif

namespace window_title {

bool odin_take_game_label(const char* name, int version, char* out, size_t cap) {
#if NSMBU_HAS_ODIN
    odin_only_log("format_game_label");
    window_game_label(name, version, out, cap);
    return true;
#else
    (void)name;
    (void)version;
    (void)out;
    (void)cap;
    return false;
#endif
}

void odin_compare_game_label(const char* name, int version, const char* cxx, size_t cap) {
#if NSMBU_HAS_ODIN
    if (!cxx || cap == 0)
        return;
    std::vector<char> odin(cap);
    window_game_label(name, version, odin.data(), cap);
    if (std::strcmp(cxx, odin.data()) != 0)
        log_msg("[odin] DIFFER format_game_label field=text cpp=%s odin=%s", cxx, odin.data());
#else
    (void)name;
    (void)version;
    (void)cxx;
    (void)cap;
#endif
}

bool odin_take_base(const char* version, const char* app, const char* game_name, int game_version, char* out,
                    size_t cap) {
#if NSMBU_HAS_ODIN
    odin_only_log("format_base");
    window_format_base(version, app, game_name, game_version, out, cap);
    return true;
#else
    (void)version;
    (void)app;
    (void)game_name;
    (void)game_version;
    (void)out;
    (void)cap;
    return false;
#endif
}

void odin_compare_base(const char* version, const char* app, const char* game_name, int game_version, const char* cxx,
                       size_t cap) {
#if NSMBU_HAS_ODIN
    if (!cxx || cap == 0)
        return;
    std::vector<char> odin(cap);
    window_format_base(version, app, game_name, game_version, odin.data(), cap);
    if (std::strcmp(cxx, odin.data()) != 0)
        log_msg("[odin] DIFFER format_base field=text cpp=%s odin=%s", cxx, odin.data());
#else
    (void)version;
    (void)app;
    (void)game_name;
    (void)game_version;
    (void)cxx;
    (void)cap;
#endif
}

}  // namespace window_title
