#pragma once
#include "core/env.h"
#include <cstdint>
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

struct RegisterClasses {
    bool shaderIrrelevant[kNumRegs];
    bool profFast[kNumRegs];
    std::vector<uint32_t> bits;
    template <class ProfFast>
    void build(bool addressMemo, ProfFast fastReg, ShaderKeyMaskFn keyMask) {
        for (uint32_t r = 0; r < kNumRegs; ++r) {
            shaderIrrelevant[r] = shader_irrelevant_reg(r, addressMemo);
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
