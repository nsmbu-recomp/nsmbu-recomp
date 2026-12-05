#include "core/odin_log.h"
#include "gfx/vulkan/shader_present_gate.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_present_period_or(int64_t period_ns, int64_t* out);
extern "C" void gfx_present_due(uint64_t frame, int64_t next_ns, uint64_t frame_now, int64_t now_ns, int64_t period_ns, uint64_t* out_frame, int64_t* out_next, bool* out_due);
extern "C" void gfx_present_presented(int64_t now_ns, int64_t period_ns, int64_t* out_next);
extern "C" void gfx_present_missed(int64_t now_ns, int64_t* out_next);
#endif

namespace gfxvk {

bool odin_take_period_or(int64_t periodNs, int64_t* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("period_or");
    gfx_present_period_or(periodNs, out);
    return true;
#else
    (void)periodNs;
    (void)out;
    return false;
#endif
}

void odin_compare_period_or(int64_t periodNs, int64_t cxx) {
#if NSMBU_HAS_ODIN
    int64_t odin = 0;
    gfx_present_period_or(periodNs, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER period_or field=period cpp=%lld odin=%lld", (long long)cxx, (long long)odin);
#else
    (void)periodNs;
    (void)cxx;
#endif
}

bool odin_take_due(uint64_t frame, int64_t nextNs, uint64_t frameNow, int64_t nowNs, int64_t periodNs, uint64_t* out_frame, int64_t* out_next, bool* out_due) {
#if NSMBU_HAS_ODIN
    if (!out_frame || !out_next || !out_due)
        return false;
    odin_only_log("due");
    gfx_present_due(frame, nextNs, frameNow, nowNs, periodNs, out_frame, out_next, out_due);
    return true;
#else
    (void)frame;
    (void)nextNs;
    (void)frameNow;
    (void)nowNs;
    (void)periodNs;
    (void)out_frame;
    (void)out_next;
    (void)out_due;
    return false;
#endif
}

void odin_compare_due(uint64_t frame, int64_t nextNs, uint64_t frameNow, int64_t nowNs, int64_t periodNs, bool cxx_due, uint64_t cxx_frame, int64_t cxx_next) {
#if NSMBU_HAS_ODIN
    bool odin_due = false;
    uint64_t odin_frame = 0;
    int64_t odin_next = 0;
    gfx_present_due(frame, nextNs, frameNow, nowNs, periodNs, &odin_frame, &odin_next, &odin_due);
    if (cxx_due != odin_due) {
        log_msg("[odin] DIFFER due field=due cpp=%llu odin=%llu", (unsigned long long)cxx_due, (unsigned long long)odin_due);
        return;
    }
    if (cxx_frame != odin_frame) {
        log_msg("[odin] DIFFER due field=frame cpp=%llu odin=%llu", (unsigned long long)cxx_frame, (unsigned long long)odin_frame);
        return;
    }
    if (cxx_next != odin_next) {
        log_msg("[odin] DIFFER due field=next cpp=%lld odin=%lld", (long long)cxx_next, (long long)odin_next);
        return;
    }
#else
    (void)frame;
    (void)nextNs;
    (void)frameNow;
    (void)nowNs;
    (void)periodNs;
    (void)cxx_due;
    (void)cxx_frame;
    (void)cxx_next;
#endif
}

bool odin_take_presented(int64_t nowNs, int64_t periodNs, int64_t* out_next) {
#if NSMBU_HAS_ODIN
    if (!out_next)
        return false;
    odin_only_log("presented");
    gfx_present_presented(nowNs, periodNs, out_next);
    return true;
#else
    (void)nowNs;
    (void)periodNs;
    (void)out_next;
    return false;
#endif
}

void odin_compare_presented(int64_t nowNs, int64_t periodNs, int64_t cxx_next) {
#if NSMBU_HAS_ODIN
    int64_t odin_next = 0;
    gfx_present_presented(nowNs, periodNs, &odin_next);
    if (cxx_next != odin_next)
        log_msg("[odin] DIFFER presented field=next cpp=%lld odin=%lld", (long long)cxx_next, (long long)odin_next);
#else
    (void)nowNs;
    (void)periodNs;
    (void)cxx_next;
#endif
}

bool odin_take_missed(int64_t nowNs, int64_t* out_next) {
#if NSMBU_HAS_ODIN
    if (!out_next)
        return false;
    odin_only_log("missed");
    gfx_present_missed(nowNs, out_next);
    return true;
#else
    (void)nowNs;
    (void)out_next;
    return false;
#endif
}

void odin_compare_missed(int64_t nowNs, int64_t cxx_next) {
#if NSMBU_HAS_ODIN
    int64_t odin_next = 0;
    gfx_present_missed(nowNs, &odin_next);
    if (cxx_next != odin_next)
        log_msg("[odin] DIFFER missed field=next cpp=%lld odin=%lld", (long long)cxx_next, (long long)odin_next);
#else
    (void)nowNs;
    (void)cxx_next;
#endif
}

}