
#pragma once
#include "core/env.h"
#include "core/odin_log.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

namespace gx2 {
namespace block_detail {
using Pred = bool (*)(uint32_t, uint32_t, uint32_t, void*);
inline thread_local Pred pred = nullptr;
inline thread_local void* user = nullptr;
}
}
extern "C" inline int gx2_block_relevant(uint32_t index, uint32_t reg, uint32_t shadow) {
    auto fn = gx2::block_detail::pred;
    return fn && fn(index, reg, shadow, gx2::block_detail::user) ? 1 : 0;
}
#if NSMBU_HAS_ODIN
extern "C" void gx2_restore(uint32_t* regs, const uint32_t* shadow, const uint32_t* blocks, int nblocks, int block_words, int total_words, int (*relevant)(uint32_t, uint32_t, uint32_t), int* changed, int* fail);
extern "C" void gx2_touch(const uint8_t* touched, int nblocks, int first, int count, int block_words, int total, uint32_t* out_ids, int* out_n, int* fail);
extern "C" void gx2_include(const uint32_t* words, int nwords, const uint8_t* touched, int nblocks, int block_words, uint32_t* out_ids, int* out_n, int* fail);
#endif
namespace gx2 {
template <size_t Words, size_t BlockWords = 256>
class RegisterBlocks {
    std::array<bool, (Words + BlockWords - 1) / BlockWords> touched{};
    std::vector<uint32_t> blocks;
public:
    [[gnu::always_inline]] void touch_cxx(size_t first, size_t count) {
        if (!count || first >= Words || count > Words - first) return;
        const size_t b0 = first / BlockWords;
        const size_t b1 = (first + count - 1) / BlockWords;
        if (b0 == b1 && touched[b0]) return;
        for (size_t b = b0; b <= b1; ++b)
            if (!touched[b]) { touched[b] = true; blocks.push_back(uint32_t(b)); }
    }
    bool touch_fit(size_t first, size_t count) const {
        return touched.size() <= 1024 && first <= 0x7fffffff && count <= 0x7fffffff && Words <= 0x7fffffff && BlockWords > 0 && BlockWords <= 0x7fffffff;
    }
    bool odin_call_touch(size_t first, size_t count, const uint8_t* flags, uint32_t* ids, int* n) const {
#if NSMBU_HAS_ODIN
        if (!flags || !ids || !n || !touch_fit(first, count)) return false;
        int fail = 0;
        gx2_touch(flags, (int)touched.size(), (int)first, (int)count, (int)BlockWords, (int)Words, ids, n, &fail);
        return !fail && *n >= 0 && *n <= (int)touched.size();
#else
        (void)first; (void)count; (void)flags; (void)ids; (void)n;
        return false;
#endif
    }
    void touch_flags(uint8_t* flags) const {
        for (size_t i = 0; i < touched.size(); ++i) flags[i] = touched[i] ? 1 : 0;
    }
    void touch(size_t first, size_t count) {
        const bool only = env::ODIN_ONLY.enabled();
        const bool watch = env::ODIN.enabled();
        const bool fit = (only || watch) && touch_fit(first, count);
        uint8_t flags[1024];
        if (fit) touch_flags(flags);
        if (only && fit) {
            uint32_t ids[1024];
            int n = 0;
            if (odin_call_touch(first, count, flags, ids, &n)) {
                odin_only_log("touch");
                for (int i = 0; i < n; ++i) {
                    const uint32_t b = ids[i];
                    if (b >= touched.size() || touched[b]) continue;
                    touched[b] = true;
                    blocks.push_back(b);
                }
                return;
            }
        }
        const size_t old = blocks.size();
        touch_cxx(first, count);
        env::odin_only_note_fallback();
        if (fit && watch) {
            uint32_t ids[1024];
            int n = 0;
            if (odin_call_touch(first, count, flags, ids, &n)) {
                const int added = (int)(blocks.size() - old);
                if (n != added) log_msg("[odin] DIFFER touch added cpp=%d odin=%d", added, n);
                else for (int i = 0; i < n; ++i)
                    if (ids[i] != blocks[old + i]) log_msg("[odin] DIFFER touch block %d", i);
            }
        }
    }
    void include_cxx(const uint32_t* regs) {
        for (size_t i = 0; i < Words; ++i) if (regs[i]) touch_cxx(i, 1);
    }
    bool include_fit() const {
        return regs_fit() && touched.size() <= 1024 && BlockWords > 0 && BlockWords <= 0x7fffffff;
    }
    bool regs_fit() const { return Words > 0 && Words <= 65536; }
    bool odin_call_include(const uint32_t* regs, const uint8_t* flags, uint32_t* ids, int* n) const {
#if NSMBU_HAS_ODIN
        if (!regs || !flags || !ids || !n || !include_fit()) return false;
        int fail = 0;
        gx2_include(regs, (int)Words, flags, (int)touched.size(), (int)BlockWords, ids, n, &fail);
        return !fail && *n >= 0 && *n <= (int)touched.size();
#else
        (void)regs; (void)flags; (void)ids; (void)n;
        return false;
#endif
    }
    void include(const uint32_t* regs) {
        const bool only = env::ODIN_ONLY.enabled();
        const bool watch = env::ODIN.enabled();
        const bool fit = regs && (only || watch) && include_fit();
        uint8_t flags[1024];
        if (fit) touch_flags(flags);
        if (only && fit) {
            uint32_t ids[1024];
            int n = 0;
            if (odin_call_include(regs, flags, ids, &n)) {
                odin_only_log("include");
                for (int i = 0; i < n; ++i) {
                    const uint32_t b = ids[i];
                    if (b >= touched.size() || touched[b]) continue;
                    touched[b] = true;
                    blocks.push_back(b);
                }
                return;
            }
        }
        const size_t old = blocks.size();
        include_cxx(regs);
        env::odin_only_note_fallback();
        if (fit && watch) {
            uint32_t ids[1024];
            int n = 0;
            if (odin_call_include(regs, flags, ids, &n)) {
                const int added = (int)(blocks.size() - old);
                if (n != added) log_msg("[odin] DIFFER include added cpp=%d odin=%d", added, n);
                else for (int i = 0; i < n; ++i)
                    if (ids[i] != blocks[old + i]) log_msg("[odin] DIFFER include block %d", i);
            }
        }
    }

    template <class Relevant>
    bool restore_cxx(uint32_t* regs, const uint32_t* shadow, Relevant relevant) const {
        bool shader = false;
        for (size_t b : blocks) {
            size_t first = b * BlockWords, n = std::min(BlockWords, Words - first);
            if (!memcmp(regs + first, shadow + first, n * sizeof(uint32_t))) continue;
            if (!shader)
                for (size_t i = first; i < first + n; ++i)
                    if (regs[i] != shadow[i] && relevant(uint32_t(i), regs[i], shadow[i])) { shader = true; break; }
            memcpy(regs + first, shadow + first, n * sizeof(uint32_t));
        }
        return shader;
    }
    template <class Relevant>
    bool odin_call_restore(uint32_t* regs, const uint32_t* shadow, Relevant* relevant, int* changed) const {
#if NSMBU_HAS_ODIN
        if (!regs || !shadow || !changed || blocks.size() > 1024 || Words > 0x7fffffff || BlockWords > 0x7fffffff) return false;
        auto thunk = [](uint32_t index, uint32_t old, uint32_t value, void* user) {
            return (*static_cast<Relevant*>(user))(index, old, value);
        };
        block_detail::pred = thunk;
        block_detail::user = relevant;
        int fail = 0;
        gx2_restore(regs, shadow, blocks.empty() ? nullptr : blocks.data(), (int)blocks.size(), (int)BlockWords, (int)Words, gx2_block_relevant, changed, &fail);
        block_detail::pred = nullptr;
        block_detail::user = nullptr;
        (void)gx2_block_relevant;
        return !fail;
#else
        (void)regs; (void)shadow; (void)relevant; (void)changed;
        return false;
#endif
    }
    template <class Relevant>
    bool restore(uint32_t* regs, const uint32_t* shadow, Relevant relevant) const {
        if (env::ODIN_ONLY.enabled() && regs && shadow && blocks.size() <= 1024) {
            int changed = 0;
            if (odin_call_restore(regs, shadow, &relevant, &changed)) {
                odin_only_log("restore");
                return changed != 0;
            }
        }
        const bool watch = regs && shadow && blocks.size() <= 1024 && env::ODIN.enabled();
        std::vector<uint32_t> copy;
        if (watch) copy.assign(regs, regs + Words);
        const bool cxx = restore_cxx(regs, shadow, relevant);
        env::odin_only_note_fallback();
        if (watch) {
            int changed = 0;
            if (odin_call_restore(copy.data(), shadow, &relevant, &changed) &&
                (changed != (cxx ? 1 : 0) || memcmp(copy.data(), regs, Words * sizeof(uint32_t)) != 0))
                log_msg("[odin] DIFFER restore cpp=%d odin=%d", cxx ? 1 : 0, changed);
        }
        return cxx;
    }
};
}
