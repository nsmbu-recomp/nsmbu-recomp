#include "core/env.h"

#include "core/odin_log.h"

#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void env_expand_path(const char* path, const char* home, char* out, size_t cap, int* mode);
#endif

namespace env {

bool odin_take_expand_path(const char* path, const char* home, char* out, size_t cap, int* mode) {
#if NSMBU_HAS_ODIN
    odin_only_log("expand_path");
    if (!mode)
        return false;
    env_expand_path(path, home, out, cap, mode);
    return *mode != 2;
#else
    (void)path;
    (void)home;
    (void)out;
    (void)cap;
    (void)mode;
    return false;
#endif
}

void odin_compare_expand_path(const char* path, const char* home, const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[4096];
    int mode = 0;
    env_expand_path(path, home, buf, sizeof buf, &mode);
    if (mode == 2)
        return;
    const char* odin = mode == 0 ? path : buf;
    if ((cxx == nullptr) != (odin == nullptr) || (cxx && odin && std::strcmp(cxx, odin) != 0))
        log_msg("[odin] DIFFER expand_path field=path cpp=%s odin=%s", cxx ? cxx : "(nil)", odin ? odin : "(nil)");
#else
    (void)path;
    (void)home;
    (void)cxx;
#endif
}

}  // namespace env
