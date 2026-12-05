#include "save/save_preview.h"

#include "core/odin_log.h"

#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void save_summary(int present, int readable, uint8_t v0, uint8_t v1, uint8_t v2, uint8_t last_file,
                             int used_files, int used, uint8_t lives, uint8_t coins, uint8_t world, int courses,
                             uint32_t play_seconds, char* out, size_t cap, int* mode);
#endif

namespace save_preview {
namespace {

void call_summary(const Info& info, char* out, size_t cap, int* mode) {
#if NSMBU_HAS_ODIN
    const FileInfo& f = info.current;
    save_summary(info.present ? 1 : 0, info.readable ? 1 : 0, info.version[0], info.version[1], info.version[2],
                 info.last_file, info.used_files, f.used ? 1 : 0, f.lives, f.coins, f.world, f.courses, f.play_seconds,
                 out, cap, mode);
#else
    (void)info;
    (void)out;
    (void)cap;
    if (mode)
        *mode = 2;
#endif
}

}

bool odin_take_summary(const Info& info, char* out, size_t cap) {
#if NSMBU_HAS_ODIN
    odin_only_log("summary");
    int mode = 2;
    call_summary(info, out, cap, &mode);
    return mode == 1;
#else
    (void)info;
    (void)out;
    (void)cap;
    return false;
#endif
}

void odin_compare_summary(const Info& info, const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[512];
    int mode = 2;
    call_summary(info, buf, sizeof buf, &mode);
    if (mode != 1)
        return;
    if (!cxx || std::strcmp(cxx, buf) != 0)
        log_msg("[odin] DIFFER summary cpp=%s odin=%s", cxx ? cxx : "", buf);
#else
    (void)info;
    (void)cxx;
#endif
}

}  // namespace save_preview
