#include "core/odin_log.h"
#include "gfx/vulkan/buffer_cache_core.h"

#include <algorithm>
#include <cstdint>
#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_range_allocate(
    int count,
    const uint64_t* off,
    const uint64_t* len,
    const uint64_t* seq,
    uint64_t size,
    uint64_t used,
    uint64_t* out_offset,
    uint64_t* out_used,
    uint64_t* new_off,
    uint64_t* new_len,
    uint64_t* new_seq,
    int new_cap,
    int* new_count);
extern "C" void gfx_range_release(
    int count,
    const uint64_t* off,
    const uint64_t* len,
    const uint64_t* seq,
    uint64_t rel_off,
    uint64_t rel_size,
    uint64_t used,
    uint64_t* out_used,
    uint64_t* new_off,
    uint64_t* new_len,
    uint64_t* new_seq,
    int new_cap,
    int* new_count);
extern "C" void gfx_range_reset(
    uint64_t capacity,
    uint64_t* out_used,
    uint64_t* out_capacity,
    uint64_t* new_off,
    uint64_t* new_len,
    uint64_t* new_seq,
    int new_cap,
    int* new_count);
extern "C" void gfx_buf_key_hash(uint32_t addr, uint32_t kind, uint64_t params, uint32_t extra, uint64_t* out);
extern "C" void gfx_buf_key_eq(
    uint32_t addr,
    uint32_t kind,
    uint64_t params,
    uint32_t extra,
    uint32_t other_addr,
    uint32_t other_kind,
    uint64_t other_params,
    uint32_t other_extra,
    bool* out);
extern "C" void gfx_buf_round(uint64_t n, uint64_t* out);
extern "C" void gfx_buf_verify(
    const uint8_t* expected,
    const uint8_t* have,
    uint32_t n,
    bool raced,
    bool* out_ok,
    uint32_t* out_diff);
extern "C" void gfx_buf_note_write(
    uint64_t frame,
    uint64_t upload_frame,
    uint32_t churn,
    uint32_t backoffs,
    uint64_t until,
    uint32_t* out_churn,
    uint32_t* out_backoffs,
    uint64_t* out_until,
    bool* out_dynamic);
extern "C" void gfx_buf_current(
    uint64_t seq,
    uint64_t checked,
    bool changed,
    bool* out_ok,
    uint64_t* out_checked);
extern "C" void gfx_buf_idle(uint64_t last_use, uint64_t frame, uint64_t until, bool* out);
extern "C" void gfx_buf_resident_target(uint64_t budget, uint64_t* out);
extern "C" void gfx_buf_sweep(bool over, uint64_t frame, uint64_t last_sweep, bool* out);
extern "C" void gfx_buf_classify(bool inserted, bool valid, bool epoch_ok, bool fits, bool current_ok, int* out);
extern "C" void gfx_buf_bypass_or_miss(uint64_t frame, uint64_t until, int* out);
extern "C" void gfx_buf_memo_slot(uint32_t addr, uint32_t* out);
extern "C" void gfx_buf_over_budget(uint64_t resident, uint64_t budget, bool pressure, bool* out);
extern "C" void gfx_buf_lru_candidate(bool valid, uint64_t last_use, uint64_t frame, bool* out);
extern "C" void gfx_buf_under_target(uint64_t resident, uint64_t target, bool* out);
extern "C" void gfx_buf_lru_order(int count, const uint64_t* last_use, int* order);
#endif

namespace gfxvk::bufcache {

bool odin_take_range_allocate(
    int count,
    const uint64_t* off,
    const uint64_t* len,
    const uint64_t* seq,
    uint64_t size,
    uint64_t used,
    uint64_t* out_offset,
    uint64_t* out_used,
    uint64_t* new_off,
    uint64_t* new_len,
    uint64_t* new_seq,
    int new_cap,
    int* new_count) {
#if NSMBU_HAS_ODIN
    if (!out_offset || !out_used || !new_count)
        return false;
    odin_only_log("allocate");
    gfx_range_allocate(count, off, len, seq, size, used, out_offset, out_used, new_off, new_len, new_seq, new_cap, new_count);
    return true;
#else
    (void)count;
    (void)off;
    (void)len;
    (void)seq;
    (void)size;
    (void)used;
    (void)out_offset;
    (void)out_used;
    (void)new_off;
    (void)new_len;
    (void)new_seq;
    (void)new_cap;
    (void)new_count;
    return false;
#endif
}

void odin_compare_range_allocate(
    const uint64_t* off,
    const uint64_t* len,
    const uint64_t* seq,
    int count,
    uint64_t size,
    uint64_t used,
    uint64_t cxx_offset,
    uint64_t cxx_used,
    const uint64_t* cxx_off,
    const uint64_t* cxx_len,
    int cxx_count) {
#if NSMBU_HAS_ODIN
    uint64_t odin_offset = 0;
    uint64_t odin_used = 0;
    std::vector<uint64_t> odin_off(count), odin_len(count), odin_seq(count);
    int odin_count = 0;
    gfx_range_allocate(
        count,
        off,
        len,
        seq,
        size,
        used,
        &odin_offset,
        &odin_used,
        odin_off.data(),
        odin_len.data(),
        odin_seq.data(),
        count,
        &odin_count);
    if (cxx_offset != odin_offset) {
        log_msg(
            "[odin] DIFFER allocate field=offset cpp=%llu odin=%llu",
            (unsigned long long)cxx_offset,
            (unsigned long long)odin_offset);
        return;
    }
    if (cxx_used != odin_used) {
        log_msg(
            "[odin] DIFFER allocate field=used cpp=%llu odin=%llu",
            (unsigned long long)cxx_used,
            (unsigned long long)odin_used);
        return;
    }
    if (cxx_count != odin_count) {
        log_msg(
            "[odin] DIFFER allocate field=count cpp=%llu odin=%llu",
            (unsigned long long)cxx_count,
            (unsigned long long)odin_count);
        return;
    }
    struct Pair {
        uint64_t offset;
        uint64_t length;
    };
    std::vector<Pair> cxx_pairs(cxx_count), odin_pairs(odin_count);
    for (int i = 0; i < cxx_count; ++i) {
        cxx_pairs[i] = {cxx_off[i], cxx_len[i]};
        odin_pairs[i] = {odin_off[i], odin_len[i]};
    }
    auto by_offset = [](const Pair& a, const Pair& b) { return a.offset < b.offset; };
    std::sort(cxx_pairs.begin(), cxx_pairs.end(), by_offset);
    std::sort(odin_pairs.begin(), odin_pairs.end(), by_offset);
    for (int i = 0; i < cxx_count; ++i) {
        if (cxx_pairs[i].offset != odin_pairs[i].offset || cxx_pairs[i].length != odin_pairs[i].length) {
            log_msg(
                "[odin] DIFFER allocate field=range cpp=%llu odin=%llu",
                (unsigned long long)i,
                (unsigned long long)i);
            return;
        }
    }
#else
    (void)off;
    (void)len;
    (void)seq;
    (void)count;
    (void)size;
    (void)used;
    (void)cxx_offset;
    (void)cxx_used;
    (void)cxx_off;
    (void)cxx_len;
    (void)cxx_count;
#endif
}

bool odin_take_range_release(
    int count,
    const uint64_t* off,
    const uint64_t* len,
    const uint64_t* seq,
    uint64_t rel_off,
    uint64_t rel_size,
    uint64_t used,
    uint64_t* out_used,
    uint64_t* new_off,
    uint64_t* new_len,
    uint64_t* new_seq,
    int new_cap,
    int* new_count) {
#if NSMBU_HAS_ODIN
    if (!out_used || !new_count)
        return false;
    odin_only_log("release");
    gfx_range_release(
        count,
        off,
        len,
        seq,
        rel_off,
        rel_size,
        used,
        out_used,
        new_off,
        new_len,
        new_seq,
        new_cap,
        new_count);
    return true;
#else
    (void)count;
    (void)off;
    (void)len;
    (void)seq;
    (void)rel_off;
    (void)rel_size;
    (void)used;
    (void)out_used;
    (void)new_off;
    (void)new_len;
    (void)new_seq;
    (void)new_cap;
    (void)new_count;
    return false;
#endif
}

void odin_compare_range_release(
    const uint64_t* off,
    const uint64_t* len,
    const uint64_t* seq,
    int count,
    uint64_t rel_off,
    uint64_t rel_size,
    uint64_t used,
    uint64_t cxx_used,
    const uint64_t* cxx_off,
    const uint64_t* cxx_len,
    int cxx_count) {
#if NSMBU_HAS_ODIN
    const int cap = count + 1;
    uint64_t odin_used = 0;
    std::vector<uint64_t> odin_off(cap), odin_len(cap), odin_seq(cap);
    int odin_count = 0;
    gfx_range_release(
        count,
        off,
        len,
        seq,
        rel_off,
        rel_size,
        used,
        &odin_used,
        odin_off.data(),
        odin_len.data(),
        odin_seq.data(),
        cap,
        &odin_count);
    if (cxx_used != odin_used) {
        log_msg(
            "[odin] DIFFER release field=used cpp=%llu odin=%llu",
            (unsigned long long)cxx_used,
            (unsigned long long)odin_used);
        return;
    }
    if (cxx_count != odin_count) {
        log_msg(
            "[odin] DIFFER release field=count cpp=%llu odin=%llu",
            (unsigned long long)cxx_count,
            (unsigned long long)odin_count);
        return;
    }
    struct Pair {
        uint64_t offset;
        uint64_t length;
    };
    std::vector<Pair> cxx_pairs(cxx_count), odin_pairs(odin_count);
    for (int i = 0; i < cxx_count; ++i) {
        cxx_pairs[i] = {cxx_off[i], cxx_len[i]};
        odin_pairs[i] = {odin_off[i], odin_len[i]};
    }
    auto by_offset = [](const Pair& a, const Pair& b) { return a.offset < b.offset; };
    std::sort(cxx_pairs.begin(), cxx_pairs.end(), by_offset);
    std::sort(odin_pairs.begin(), odin_pairs.end(), by_offset);
    for (int i = 0; i < cxx_count; ++i) {
        if (cxx_pairs[i].offset != odin_pairs[i].offset || cxx_pairs[i].length != odin_pairs[i].length) {
            log_msg(
                "[odin] DIFFER release field=range cpp=%llu odin=%llu",
                (unsigned long long)i,
                (unsigned long long)i);
            return;
        }
    }
#else
    (void)off;
    (void)len;
    (void)seq;
    (void)count;
    (void)rel_off;
    (void)rel_size;
    (void)used;
    (void)cxx_used;
    (void)cxx_off;
    (void)cxx_len;
    (void)cxx_count;
#endif
}

bool odin_take_range_reset(
    uint64_t capacity,
    uint64_t* out_used,
    uint64_t* out_capacity,
    uint64_t* new_off,
    uint64_t* new_len,
    uint64_t* new_seq,
    int new_cap,
    int* new_count) {
#if NSMBU_HAS_ODIN
    if (!out_used || !out_capacity || !new_count)
        return false;
    odin_only_log("reset");
    gfx_range_reset(capacity, out_used, out_capacity, new_off, new_len, new_seq, new_cap, new_count);
    return true;
#else
    (void)capacity;
    (void)out_used;
    (void)out_capacity;
    (void)new_off;
    (void)new_len;
    (void)new_seq;
    (void)new_cap;
    (void)new_count;
    return false;
#endif
}

void odin_compare_range_reset(
    uint64_t capacity,
    uint64_t cxx_used,
    uint64_t cxx_capacity,
    const uint64_t* cxx_off,
    const uint64_t* cxx_len,
    int cxx_count) {
#if NSMBU_HAS_ODIN
    uint64_t odin_used = 0;
    uint64_t odin_capacity = 0;
    uint64_t odin_off = 0;
    uint64_t odin_len = 0;
    uint64_t odin_seq = 0;
    int odin_count = 0;
    gfx_range_reset(
        capacity,
        &odin_used,
        &odin_capacity,
        &odin_off,
        &odin_len,
        &odin_seq,
        1,
        &odin_count);
    if (cxx_used != odin_used) {
        log_msg(
            "[odin] DIFFER reset field=used cpp=%llu odin=%llu",
            (unsigned long long)cxx_used,
            (unsigned long long)odin_used);
        return;
    }
    if (cxx_capacity != odin_capacity) {
        log_msg(
            "[odin] DIFFER reset field=capacity cpp=%llu odin=%llu",
            (unsigned long long)cxx_capacity,
            (unsigned long long)odin_capacity);
        return;
    }
    if (cxx_count != odin_count) {
        log_msg(
            "[odin] DIFFER reset field=count cpp=%llu odin=%llu",
            (unsigned long long)cxx_count,
            (unsigned long long)odin_count);
        return;
    }
    if (cxx_count == 1 && (cxx_off[0] != odin_off || cxx_len[0] != odin_len)) {
        log_msg("[odin] DIFFER reset field=range cpp=%llu odin=%llu", 0ull, 0ull);
        return;
    }
#else
    (void)capacity;
    (void)cxx_used;
    (void)cxx_capacity;
    (void)cxx_off;
    (void)cxx_len;
    (void)cxx_count;
#endif
}

bool odin_take_key_hash(uint32_t addr, uint32_t kind, uint64_t params, uint32_t extra, uint64_t* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("key_hash");
    gfx_buf_key_hash(addr, kind, params, extra, out);
    return true;
#else
    (void)addr;
    (void)kind;
    (void)params;
    (void)extra;
    (void)out;
    return false;
#endif
}

void odin_compare_key_hash(uint32_t addr, uint32_t kind, uint64_t params, uint32_t extra, uint64_t cxx) {
#if NSMBU_HAS_ODIN
    uint64_t odin = 0;
    gfx_buf_key_hash(addr, kind, params, extra, &odin);
    if (cxx != odin) {
        log_msg(
            "[odin] DIFFER key_hash field=hash cpp=%llu odin=%llu",
            (unsigned long long)cxx,
            (unsigned long long)odin);
    }
#else
    (void)addr;
    (void)kind;
    (void)params;
    (void)extra;
    (void)cxx;
#endif
}

bool odin_take_key_eq(
    uint32_t addr,
    uint32_t kind,
    uint64_t params,
    uint32_t extra,
    uint32_t other_addr,
    uint32_t other_kind,
    uint64_t other_params,
    uint32_t other_extra,
    bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("key_eq");
    gfx_buf_key_eq(
        addr,
        kind,
        params,
        extra,
        other_addr,
        other_kind,
        other_params,
        other_extra,
        out);
    return true;
#else
    (void)addr;
    (void)kind;
    (void)params;
    (void)extra;
    (void)other_addr;
    (void)other_kind;
    (void)other_params;
    (void)other_extra;
    (void)out;
    return false;
#endif
}

void odin_compare_key_eq(
    uint32_t addr,
    uint32_t kind,
    uint64_t params,
    uint32_t extra,
    uint32_t other_addr,
    uint32_t other_kind,
    uint64_t other_params,
    uint32_t other_extra,
    bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    gfx_buf_key_eq(
        addr,
        kind,
        params,
        extra,
        other_addr,
        other_kind,
        other_params,
        other_extra,
        &odin);
    if (cxx != odin) {
        log_msg(
            "[odin] DIFFER key_eq field=eq cpp=%llu odin=%llu",
            (unsigned long long)(cxx ? 1u : 0u),
            (unsigned long long)(odin ? 1u : 0u));
    }
#else
    (void)addr;
    (void)kind;
    (void)params;
    (void)extra;
    (void)other_addr;
    (void)other_kind;
    (void)other_params;
    (void)other_extra;
    (void)cxx;
#endif
}

bool odin_take_idle(uint64_t lastUse, uint64_t frame, uint64_t until, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("idle");
    gfx_buf_idle(lastUse, frame, until, out);
    return true;
#else
    (void)lastUse;
    (void)frame;
    (void)until;
    (void)out;
    return false;
#endif
}

void odin_compare_idle(uint64_t lastUse, uint64_t frame, uint64_t until, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    gfx_buf_idle(lastUse, frame, until, &odin);
    if (cxx != odin) {
        log_msg(
            "[odin] DIFFER idle field=idle cpp=%llu odin=%llu",
            (unsigned long long)(cxx ? 1u : 0u),
            (unsigned long long)(odin ? 1u : 0u));
    }
#else
    (void)lastUse;
    (void)frame;
    (void)until;
    (void)cxx;
#endif
}

bool odin_take_resident_target(uint64_t budget, uint64_t* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("resident_target");
    gfx_buf_resident_target(budget, out);
    return true;
#else
    (void)budget;
    (void)out;
    return false;
#endif
}

void odin_compare_resident_target(uint64_t budget, uint64_t cxx) {
#if NSMBU_HAS_ODIN
    uint64_t odin = 0;
    gfx_buf_resident_target(budget, &odin);
    if (cxx != odin) {
        log_msg(
            "[odin] DIFFER resident_target field=bytes cpp=%llu odin=%llu",
            (unsigned long long)cxx,
            (unsigned long long)odin);
    }
#else
    (void)budget;
    (void)cxx;
#endif
}

bool odin_take_sweep(bool over, uint64_t frame, uint64_t lastSweep, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("sweep");
    gfx_buf_sweep(over, frame, lastSweep, out);
    return true;
#else
    (void)over;
    (void)frame;
    (void)lastSweep;
    (void)out;
    return false;
#endif
}

void odin_compare_sweep(bool over, uint64_t frame, uint64_t lastSweep, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    gfx_buf_sweep(over, frame, lastSweep, &odin);
    if (cxx != odin) {
        log_msg(
            "[odin] DIFFER sweep field=sweep cpp=%llu odin=%llu",
            (unsigned long long)(cxx ? 1u : 0u),
            (unsigned long long)(odin ? 1u : 0u));
    }
#else
    (void)over;
    (void)frame;
    (void)lastSweep;
    (void)cxx;
#endif
}

bool odin_take_classify(bool inserted, bool valid, bool epoch_ok, bool fits, bool current_ok, int* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("classify");
    gfx_buf_classify(inserted, valid, epoch_ok, fits, current_ok, out);
    return true;
#else
    (void)inserted;
    (void)valid;
    (void)epoch_ok;
    (void)fits;
    (void)current_ok;
    (void)out;
    return false;
#endif
}

void odin_compare_classify(bool inserted, bool valid, bool epoch_ok, bool fits, bool current_ok, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    gfx_buf_classify(inserted, valid, epoch_ok, fits, current_ok, &odin);
    if (cxx != odin) {
        log_msg("[odin] DIFFER classify field=code cpp=%d odin=%d", cxx, odin);
    }
#else
    (void)inserted;
    (void)valid;
    (void)epoch_ok;
    (void)fits;
    (void)current_ok;
    (void)cxx;
#endif
}

bool odin_take_bypass_or_miss(uint64_t frame, uint64_t until, int* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("bypass_or_miss");
    gfx_buf_bypass_or_miss(frame, until, out);
    return true;
#else
    (void)frame;
    (void)until;
    (void)out;
    return false;
#endif
}

void odin_compare_bypass_or_miss(uint64_t frame, uint64_t until, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    gfx_buf_bypass_or_miss(frame, until, &odin);
    if (cxx != odin) {
        log_msg("[odin] DIFFER bypass_or_miss field=status cpp=%d odin=%d", cxx, odin);
    }
#else
    (void)frame;
    (void)until;
    (void)cxx;
#endif
}

bool odin_take_memo_slot(uint32_t addr, uint32_t* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("memo_slot");
    gfx_buf_memo_slot(addr, out);
    return true;
#else
    (void)addr;
    (void)out;
    return false;
#endif
}

void odin_compare_memo_slot(uint32_t addr, uint32_t cxx) {
#if NSMBU_HAS_ODIN
    uint32_t odin = 0;
    gfx_buf_memo_slot(addr, &odin);
    if (cxx != odin) {
        log_msg("[odin] DIFFER memo_slot field=slot cpp=%u odin=%u", cxx, odin);
    }
#else
    (void)addr;
    (void)cxx;
#endif
}

bool odin_take_over_budget(uint64_t resident, uint64_t budget, bool pressure, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("over_budget");
    gfx_buf_over_budget(resident, budget, pressure, out);
    return true;
#else
    (void)resident;
    (void)budget;
    (void)pressure;
    (void)out;
    return false;
#endif
}

void odin_compare_over_budget(uint64_t resident, uint64_t budget, bool pressure, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    gfx_buf_over_budget(resident, budget, pressure, &odin);
    if (cxx != odin) {
        log_msg(
            "[odin] DIFFER over_budget field=over cpp=%llu odin=%llu",
            (unsigned long long)(cxx ? 1u : 0u),
            (unsigned long long)(odin ? 1u : 0u));
    }
#else
    (void)resident;
    (void)budget;
    (void)pressure;
    (void)cxx;
#endif
}

bool odin_take_lru_candidate(bool valid, uint64_t lastUse, uint64_t frame, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("lru_candidate");
    gfx_buf_lru_candidate(valid, lastUse, frame, out);
    return true;
#else
    (void)valid;
    (void)lastUse;
    (void)frame;
    (void)out;
    return false;
#endif
}

void odin_compare_lru_candidate(bool valid, uint64_t lastUse, uint64_t frame, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    gfx_buf_lru_candidate(valid, lastUse, frame, &odin);
    if (cxx != odin) {
        log_msg(
            "[odin] DIFFER lru_candidate field=candidate cpp=%llu odin=%llu",
            (unsigned long long)(cxx ? 1u : 0u),
            (unsigned long long)(odin ? 1u : 0u));
    }
#else
    (void)valid;
    (void)lastUse;
    (void)frame;
    (void)cxx;
#endif
}

bool odin_take_under_target(uint64_t resident, uint64_t target, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("under_target");
    gfx_buf_under_target(resident, target, out);
    return true;
#else
    (void)resident;
    (void)target;
    (void)out;
    return false;
#endif
}

void odin_compare_under_target(uint64_t resident, uint64_t target, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    gfx_buf_under_target(resident, target, &odin);
    if (cxx != odin) {
        log_msg(
            "[odin] DIFFER under_target field=under cpp=%llu odin=%llu",
            (unsigned long long)(cxx ? 1u : 0u),
            (unsigned long long)(odin ? 1u : 0u));
    }
#else
    (void)resident;
    (void)target;
    (void)cxx;
#endif
}

bool odin_take_lru_order(const uint64_t* lastUse, int count, int* order) {
#if NSMBU_HAS_ODIN
    if (!order)
        return false;
    if (count < 0)
        return false;
    if (count > 0 && !lastUse)
        return false;
    odin_only_log("lru_order");
    gfx_buf_lru_order(count, lastUse, order);
    return true;
#else
    (void)lastUse;
    (void)count;
    (void)order;
    return false;
#endif
}

void odin_compare_lru_order(const uint64_t* lastUse, int count, const int* cxx) {
#if NSMBU_HAS_ODIN
    std::vector<int> odin(count);
    gfx_buf_lru_order(count, lastUse, odin.data());
    for (int i = 0; i < count; ++i) {
        if (cxx[i] != odin[i]) {
            log_msg("[odin] DIFFER lru_order field=index cpp=%d odin=%d", cxx[i], odin[i]);
            return;
        }
    }
#else
    (void)lastUse;
    (void)count;
    (void)cxx;
#endif
}

bool odin_take_round(uint64_t n, uint64_t* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("round");
    gfx_buf_round(n, out);
    return true;
#else
    (void)n;
    (void)out;
    return false;
#endif
}

void odin_compare_round(uint64_t n, uint64_t cxx) {
#if NSMBU_HAS_ODIN
    uint64_t odin = 0;
    gfx_buf_round(n, &odin);
    if (cxx != odin) {
        log_msg(
            "[odin] DIFFER round field=bytes cpp=%llu odin=%llu",
            (unsigned long long)cxx,
            (unsigned long long)odin);
    }
#else
    (void)n;
    (void)cxx;
#endif
}

bool odin_take_verify(
    const uint8_t* expected,
    const uint8_t* have,
    uint32_t n,
    bool raced,
    bool* out_ok,
    uint32_t* out_diff) {
#if NSMBU_HAS_ODIN
    if (!out_ok || !out_diff)
        return false;
    odin_only_log("verify");
    gfx_buf_verify(expected, have, n, raced, out_ok, out_diff);
    return true;
#else
    (void)expected;
    (void)have;
    (void)n;
    (void)raced;
    (void)out_ok;
    (void)out_diff;
    return false;
#endif
}

void odin_compare_verify(
    const uint8_t* expected,
    const uint8_t* have,
    uint32_t n,
    bool raced,
    bool cxx_ok,
    uint32_t cxx_diff) {
#if NSMBU_HAS_ODIN
    bool odin_ok = false;
    uint32_t odin_diff = 0;
    gfx_buf_verify(expected, have, n, raced, &odin_ok, &odin_diff);
    if (cxx_ok != odin_ok) {
        log_msg(
            "[odin] DIFFER verify field=ok cpp=%llu odin=%llu",
            (unsigned long long)(cxx_ok ? 1 : 0),
            (unsigned long long)(odin_ok ? 1 : 0));
        return;
    }
    if (!cxx_ok && cxx_diff != odin_diff) {
        log_msg(
            "[odin] DIFFER verify field=diff cpp=%llu odin=%llu",
            (unsigned long long)cxx_diff,
            (unsigned long long)odin_diff);
    }
#else
    (void)expected;
    (void)have;
    (void)n;
    (void)raced;
    (void)cxx_ok;
    (void)cxx_diff;
#endif
}

bool odin_take_note_write(
    uint64_t frame,
    uint64_t uploadFrame,
    uint32_t churn,
    uint32_t backoffs,
    uint64_t until,
    uint32_t* out_churn,
    uint32_t* out_backoffs,
    uint64_t* out_until,
    bool* out_dynamic) {
#if NSMBU_HAS_ODIN
    if (!out_churn || !out_backoffs || !out_until || !out_dynamic)
        return false;
    odin_only_log("note_write");
    gfx_buf_note_write(
        frame, uploadFrame, churn, backoffs, until, out_churn, out_backoffs, out_until, out_dynamic);
    return true;
#else
    (void)frame;
    (void)uploadFrame;
    (void)churn;
    (void)backoffs;
    (void)until;
    (void)out_churn;
    (void)out_backoffs;
    (void)out_until;
    (void)out_dynamic;
    return false;
#endif
}

void odin_compare_note_write(
    uint64_t frame,
    uint64_t uploadFrame,
    uint32_t churn,
    uint32_t backoffs,
    uint64_t until,
    bool cxx_dynamic,
    uint32_t cxx_churn,
    uint32_t cxx_backoffs,
    uint64_t cxx_until) {
#if NSMBU_HAS_ODIN
    uint32_t odin_churn = 0, odin_backoffs = 0;
    uint64_t odin_until = 0;
    bool odin_dynamic = false;
    gfx_buf_note_write(
        frame, uploadFrame, churn, backoffs, until, &odin_churn, &odin_backoffs, &odin_until, &odin_dynamic);
    if ((cxx_dynamic ? 1u : 0u) != (odin_dynamic ? 1u : 0u)) {
        log_msg(
            "[odin] DIFFER note_write field=dynamic cpp=%llu odin=%llu",
            (unsigned long long)(cxx_dynamic ? 1 : 0),
            (unsigned long long)(odin_dynamic ? 1 : 0));
        return;
    }
    if (cxx_churn != odin_churn) {
        log_msg(
            "[odin] DIFFER note_write field=churn cpp=%llu odin=%llu",
            (unsigned long long)cxx_churn,
            (unsigned long long)odin_churn);
        return;
    }
    if (cxx_backoffs != odin_backoffs) {
        log_msg(
            "[odin] DIFFER note_write field=backoffs cpp=%llu odin=%llu",
            (unsigned long long)cxx_backoffs,
            (unsigned long long)odin_backoffs);
        return;
    }
    if (cxx_until != odin_until) {
        log_msg(
            "[odin] DIFFER note_write field=until cpp=%llu odin=%llu",
            (unsigned long long)cxx_until,
            (unsigned long long)odin_until);
    }
#else
    (void)frame;
    (void)uploadFrame;
    (void)churn;
    (void)backoffs;
    (void)until;
    (void)cxx_dynamic;
    (void)cxx_churn;
    (void)cxx_backoffs;
    (void)cxx_until;
#endif
}

bool odin_take_current(
    uint64_t seq,
    uint64_t checked,
    bool changed,
    bool* out_ok,
    uint64_t* out_checked) {
#if NSMBU_HAS_ODIN
    if (!out_ok || !out_checked)
        return false;
    odin_only_log("current");
    gfx_buf_current(seq, checked, changed, out_ok, out_checked);
    return true;
#else
    (void)seq;
    (void)checked;
    (void)changed;
    (void)out_ok;
    (void)out_checked;
    return false;
#endif
}

void odin_compare_current(uint64_t seq, uint64_t checked, bool changed, bool cxx_ok, uint64_t cxx_checked) {
#if NSMBU_HAS_ODIN
    bool odin_ok = false;
    uint64_t odin_checked = 0;
    gfx_buf_current(seq, checked, changed, &odin_ok, &odin_checked);
    if ((cxx_ok ? 1u : 0u) != (odin_ok ? 1u : 0u)) {
        log_msg(
            "[odin] DIFFER current field=ok cpp=%llu odin=%llu",
            (unsigned long long)(cxx_ok ? 1 : 0),
            (unsigned long long)(odin_ok ? 1 : 0));
        return;
    }
    if (cxx_checked != odin_checked) {
        log_msg(
            "[odin] DIFFER current field=checked cpp=%llu odin=%llu",
            (unsigned long long)cxx_checked,
            (unsigned long long)odin_checked);
    }
#else
    (void)seq;
    (void)checked;
    (void)changed;
    (void)cxx_ok;
    (void)cxx_checked;
#endif
}

} // namespace gfxvk::bufcache