#pragma once
#include "core/env.h"
#include "core/odin_log.h"
#include <cstdint>
#include <cstring>
#include <vector>

namespace gx2 {

#ifndef GX2_KNUMREGS_READY
constexpr uint32_t kNumRegs = 0x10000;
#endif

bool odin_take_shader_irrelevant(uint32_t reg, int memo, int* out);
void odin_compare_shader_irrelevant(uint32_t reg, int memo, int cxx);
bool odin_take_reg_changed(int empty, uint32_t mask, uint32_t old, uint32_t value, int* out);
void odin_compare_reg_changed(int empty, uint32_t mask, uint32_t old, uint32_t value, int cxx);

inline bool shader_irrelevant_reg_cxx(uint32_t reg, bool addressMemo) {
    if (addressMemo)
        for (uint32_t base : {uint32_t(0xE000), uint32_t(0xE460), uint32_t(0xE930)})
            if (reg >= base && reg < base + 7 * 18) {
                uint32_t word = (reg - base) % 7;
                if (word == 2 || word == 3) return true;
            }
    if (reg >= 0xC000 && reg < 0xC000 + 0x1000) return true;
    for (uint32_t base : {uint32_t(0xE7E0), uint32_t(0xE250), uint32_t(0xECB0)})
        if (reg >= base && reg < base + 7 * 16) return true;
    if (reg >= 0xE8C0 && reg < 0xE8C0 + 7 * 16) {
        uint32_t w = (reg - 0xE8C0) % 7;
        return w != 2;
    }
    return false;
}

inline bool shader_irrelevant_reg(uint32_t reg, bool addressMemo) {
    if (env::ODIN_ONLY.enabled()) {
        int odin = 0;
        if (odin_take_shader_irrelevant(reg, addressMemo ? 1 : 0, &odin))
            return odin != 0;
    }
    env::odin_only_note_fallback();
    const bool cxx = shader_irrelevant_reg_cxx(reg, addressMemo);
    if (env::ODIN.enabled())
        odin_compare_shader_irrelevant(reg, addressMemo ? 1 : 0, cxx ? 1 : 0);
    return cxx;
}

using ShaderKeyMaskFn = bool (*)(uint32_t reg, uint32_t& mask);

namespace class_detail {
using FastFn = int (*)(uint32_t reg, void* user);
inline thread_local FastFn fast_fn = nullptr;
inline thread_local void* fast_user = nullptr;
inline thread_local ShaderKeyMaskFn mask_fn = nullptr;
}
}
extern "C" inline int gx2_prof_fast(uint32_t reg) {
    auto fn = gx2::class_detail::fast_fn;
    return fn ? fn(reg, gx2::class_detail::fast_user) : 0;
}
extern "C" inline int gx2_key_mask(uint32_t reg, uint32_t* mask) {
    if (!gx2::class_detail::mask_fn || !mask) return 0;
    uint32_t value = 0;
    if (!gx2::class_detail::mask_fn(reg, value)) return 0;
    *mask = value;
    return 1;
}
#if NSMBU_HAS_ODIN
extern "C" void gx2_reg_build(int memo, int has_mask, uint8_t* irr, uint8_t* fast, uint32_t* bits, int* bits_n, int* fail, int (*prof_fast)(uint32_t), int (*key_mask)(uint32_t, uint32_t*));
#endif
namespace gx2 {
struct RegisterClasses {
    bool shaderIrrelevant[kNumRegs];
    bool profFast[kNumRegs];
    std::vector<uint32_t> bits;
    template <class ProfFast>
    void build_cxx(bool addressMemo, ProfFast fastReg, ShaderKeyMaskFn keyMask) {
        for (uint32_t r = 0; r < kNumRegs; ++r) {
            shaderIrrelevant[r] = shader_irrelevant_reg_cxx(r, addressMemo);
            profFast[r] = fastReg(r) ? true : false;
        }
        bits.clear();
        if (!keyMask) return;
        bits.assign(kNumRegs, ~0u);
        for (uint32_t r = 0; r < kNumRegs; ++r) {
            uint32_t m;
            if (keyMask(r, m)) bits[r] = m;
        }
    }
    template <class ProfFast>
    bool odin_call_build(bool addressMemo, ProfFast* fastReg, ShaderKeyMaskFn keyMask, uint8_t* irr, uint8_t* fast, std::vector<uint32_t>* masks) {
#if NSMBU_HAS_ODIN
        if (!fastReg || !irr || !fast || !masks) return false;
        auto thunk = [](uint32_t reg, void* user) {
            return (*static_cast<ProfFast*>(user))(reg) ? 1 : 0;
        };
        class_detail::fast_fn = thunk;
        class_detail::fast_user = fastReg;
        class_detail::mask_fn = keyMask;
        uint32_t raw[kNumRegs];
        int n = 0, fail = 0;
        gx2_reg_build(addressMemo ? 1 : 0, keyMask ? 1 : 0, irr, fast, keyMask ? raw : nullptr, &n, &fail, gx2_prof_fast, keyMask ? gx2_key_mask : nullptr);
        class_detail::fast_fn = nullptr;
        class_detail::fast_user = nullptr;
        class_detail::mask_fn = nullptr;
        (void)gx2_prof_fast;
        (void)gx2_key_mask;
        if (fail || n < 0 || (keyMask && n != (int)kNumRegs) || (!keyMask && n != 0)) return false;
        masks->assign(raw, raw + n);
        return true;
#else
        (void)addressMemo; (void)fastReg; (void)keyMask; (void)irr; (void)fast; (void)masks;
        return false;
#endif
    }
    template <class ProfFast>
    void build(bool addressMemo, ProfFast fastReg, ShaderKeyMaskFn keyMask) {
        if (env::ODIN_ONLY.enabled()) {
            std::vector<uint8_t> irr(kNumRegs), fast(kNumRegs);
            std::vector<uint32_t> masks;
            if (odin_call_build(addressMemo, &fastReg, keyMask, irr.data(), fast.data(), &masks)) {
                odin_only_log("build");
                for (uint32_t r = 0; r < kNumRegs; ++r) {
                    shaderIrrelevant[r] = irr[r] != 0;
                    profFast[r] = fast[r] != 0;
                }
                bits.swap(masks);
                return;
            }
        }
        build_cxx(addressMemo, fastReg, keyMask);
        env::odin_only_note_fallback();
        if (env::ODIN.enabled()) {
            std::vector<uint8_t> irr(kNumRegs), fast(kNumRegs);
            std::vector<uint32_t> masks;
            if (odin_call_build(addressMemo, &fastReg, keyMask, irr.data(), fast.data(), &masks)) {
                const bool mask_differs = masks.size() != bits.size() ||
                    (masks.size() && memcmp(masks.data(), bits.data(), masks.size() * sizeof(uint32_t)) != 0);
                if (mask_differs) log_msg("[odin] DIFFER build masks");
                else for (uint32_t r = 0; r < kNumRegs; ++r) {
                    if ((irr[r] != 0) != shaderIrrelevant[r] || (fast[r] != 0) != profFast[r]) {
                        log_msg("[odin] DIFFER build reg %u", r);
                        break;
                    }
                }
            }
        }
    }
    bool changed_cxx(uint32_t reg, uint32_t old, uint32_t value) const {
        return bits.empty() || ((old ^ value) & bits[reg]) != 0;
    }
    bool changed(uint32_t reg, uint32_t old, uint32_t value) const {
        const bool empty = bits.empty();
        const uint32_t mask = empty || reg >= bits.size() ? 0 : bits[reg];
        if (env::ODIN_ONLY.enabled()) {
            int odin = 0;
            if (odin_take_reg_changed(empty ? 1 : 0, mask, old, value, &odin))
                return odin != 0;
        }
        env::odin_only_note_fallback();
        const bool cxx = changed_cxx(reg, old, value);
        if (env::ODIN.enabled())
            odin_compare_reg_changed(empty ? 1 : 0, mask, old, value, cxx ? 1 : 0);
        return cxx;
    }
};

}
