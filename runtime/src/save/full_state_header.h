
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "core/env.h"

namespace ss {
struct FullStateHeader {
    char magic[8];
    uint32_t version;
    uint32_t header_size;
    uint64_t created;
    char area[32];
    uint8_t build[16];
    uint64_t game_id;
    uint32_t cpu_size;
    uint32_t blocks;
    uint64_t raw_size;
    uint32_t controller = 0;
    uint32_t reserved = 0;
};
constexpr size_t kLegacyHeaderSize = offsetof(FullStateHeader, controller);
static_assert(kLegacyHeaderSize == 96);
inline bool read_full_state_header(FILE* file, FullStateHeader& h, std::string& why) {
    h = {};
    if (fread(&h, kLegacyHeaderSize, 1, file) != 1 || memcmp(h.magic, "NSMBUSAV", 8)) {
        why = "not a save state"; return false;
    }
    if (h.header_size != kLegacyHeaderSize && h.header_size != sizeof h) {
        why = "saved by another version"; return false;
    }
    if (h.header_size == sizeof h &&
        fread(reinterpret_cast<uint8_t*>(&h) + kLegacyHeaderSize, sizeof h - kLegacyHeaderSize, 1, file) != 1) {
        why = "truncated save state header"; return false;
    }
    if (h.controller > 3 || h.reserved) { why = "invalid controller mode"; return false; }
    return true;
}
bool odin_take_controller_label(int mode, const char** out);
void odin_compare_controller_label(int mode, const char* cxx);

inline const char* controller_label_cxx(int mode) {
    return mode == 3 ? "Wii Remote" : mode == 2 ? "Pro Controller" : mode == 1 ? "GamePad" : "";
}

inline const char* controller_label(int mode) {
    if (env::ODIN_ONLY.enabled()) {
        const char* odin = nullptr;
        if (odin_take_controller_label(mode, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const char* cxx = controller_label_cxx(mode);
    if (env::ODIN.enabled())
        odin_compare_controller_label(mode, cxx);
    return cxx;
}

bool odin_take_restored_pro(int mode, bool current, int* out);
void odin_compare_restored_pro(int mode, bool current, int cxx);

inline bool restored_pro_controller_cxx(int mode, bool current) {
    return mode == 0 ? current : mode == 2;
}

inline bool restored_pro_controller(int mode, bool current) {
    if (env::ODIN_ONLY.enabled()) {
        int odin = 0;
        if (odin_take_restored_pro(mode, current, &odin))
            return odin != 0;
    }
    env::odin_only_note_fallback();
    const bool cxx = restored_pro_controller_cxx(mode, current);
    if (env::ODIN.enabled())
        odin_compare_restored_pro(mode, current, cxx ? 1 : 0);
    return cxx;
}
}
