#include "test/script_frame.h"

#include "core/odin_log.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void script_rebase(uint64_t tv, int64_t align_tv, uint64_t* out);
extern "C" void script_enabled_value(const char* text, int* out);
#endif

namespace script_frame {

bool odin_take_rebase(uint64_t tv, int64_t align_tv, uint64_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("rebase");
    if (!out)
        return false;
    script_rebase(tv, align_tv, out);
    return true;
#else
    (void)tv;
    (void)align_tv;
    (void)out;
    return false;
#endif
}

void odin_compare_rebase(uint64_t tv, int64_t align_tv, uint64_t cxx) {
#if NSMBU_HAS_ODIN
    uint64_t odin = 0;
    script_rebase(tv, align_tv, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER rebase tv=%llu align=%lld cpp=%llu odin=%llu", (unsigned long long)tv,
                (long long)align_tv, (unsigned long long)cxx, (unsigned long long)odin);
#else
    (void)tv;
    (void)align_tv;
    (void)cxx;
#endif
}

bool odin_take_enabled_value(const char* v, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("enabled_value");
    if (!out)
        return false;
    script_enabled_value(v, out);
    return true;
#else
    (void)v;
    (void)out;
    return false;
#endif
}

void odin_compare_enabled_value(const char* v, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    script_enabled_value(v, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER enabled_value text=%s cpp=%d odin=%d", v ? v : "(nil)", cxx, odin);
#else
    (void)v;
    (void)cxx;
#endif
}

}  // namespace script_frame
