#include "save/save_preview.h"

#include "core/odin_log.h"

#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void save_inspect_bytes(const uint8_t* data, size_t size, uint32_t* out);
extern "C" void save_play_time(uint32_t seconds, char* out, int out_cap, int* out_n, int* fail);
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

Info inspect_from_fields(const uint32_t* fields) {
    Info out;
    out.present = fields[0] != 0;
    out.readable = fields[1] != 0;
    out.version[0] = (uint8_t)fields[2];
    out.version[1] = (uint8_t)fields[3];
    out.version[2] = (uint8_t)fields[4];
    out.last_file = (uint8_t)fields[5];
    out.used_files = (int)fields[6];
    out.current.used = fields[7] != 0;
    out.current.from_quick = fields[8] != 0;
    out.current.lives = (uint8_t)fields[9];
    out.current.coins = (uint8_t)fields[10];
    out.current.world = (uint8_t)fields[11];
    out.current.section = (uint8_t)fields[12];
    out.current.node = (uint8_t)fields[13];
    out.current.courses = (int)fields[14];
    out.current.play_seconds = fields[15];
    return out;
}

bool same_info(const Info& a, const Info& b) {
    const FileInfo& x = a.current;
    const FileInfo& y = b.current;
    return a.present == b.present && a.readable == b.readable && a.version[0] == b.version[0] && a.version[1] == b.version[1] &&
           a.version[2] == b.version[2] && a.last_file == b.last_file && a.used_files == b.used_files && x.used == y.used &&
           x.from_quick == y.from_quick && x.lives == y.lives && x.coins == y.coins && x.world == y.world && x.section == y.section &&
           x.node == y.node && x.courses == y.courses && x.play_seconds == y.play_seconds;
}

bool odin_take_inspect_bytes(const uint8_t* data, size_t n, uint32_t* fields) {
#if NSMBU_HAS_ODIN
    odin_only_log("inspect_bytes");
    if (!fields)
        return false;
    save_inspect_bytes(data, n, fields);
    return true;
#else
    (void)data;
    (void)n;
    (void)fields;
    return false;
#endif
}

void odin_compare_inspect_bytes(const uint8_t* data, size_t n, const Info& cxx) {
#if NSMBU_HAS_ODIN
    uint32_t fields[16] = {};
    save_inspect_bytes(data, n, fields);
    const Info odin = inspect_from_fields(fields);
    if (!same_info(cxx, odin))
        log_msg("[odin] DIFFER inspect_bytes cpp_present=%d odin_present=%d cpp_files=%d odin_files=%d cpp_courses=%d odin_courses=%d",
                cxx.present ? 1 : 0, odin.present ? 1 : 0, cxx.used_files, odin.used_files, cxx.current.courses,
                odin.current.courses);
#else
    (void)data;
    (void)n;
    (void)cxx;
#endif
}

static bool play_time_decode(uint32_t seconds, std::string& out) {
#if NSMBU_HAS_ODIN
    char buf[32];
    int got = 0, fail = 0;
    save_play_time(seconds, buf, (int)sizeof buf, &got, &fail);
    if (fail || got < 0 || got >= (int)sizeof buf) return false;
    out.assign(buf, (size_t)got);
    return true;
#else
    (void)seconds;
    (void)out;
    return false;
#endif
}

bool odin_take_play_time(uint32_t seconds, std::string& out) {
#if NSMBU_HAS_ODIN
    if (!play_time_decode(seconds, out)) return false;
    odin_only_log("play_time");
    return true;
#else
    (void)seconds;
    (void)out;
    return false;
#endif
}

void odin_compare_play_time(uint32_t seconds, const char* cxx) {
#if NSMBU_HAS_ODIN
    std::string odin;
    if (!play_time_decode(seconds, odin)) return;
    if (!cxx || odin != cxx) log_msg("[odin] DIFFER play_time cpp=%s odin=%s", cxx ? cxx : "", odin.c_str());
#else
    (void)seconds;
    (void)cxx;
#endif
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
