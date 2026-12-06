
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "core/env.h"
#include "core/odin_log.h"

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
static_assert(sizeof(FullStateHeader) == 104);
static_assert(offsetof(FullStateHeader, controller) == 96);
static_assert(offsetof(FullStateHeader, reserved) == 100);
inline const char* header_why(int code) {
    if (code == 1) return "not a save state";
    if (code == 2) return "saved by another version";
    if (code == 3) return "truncated save state header";
    if (code == 4) return "invalid controller mode";
    return "";
}
inline bool parse_full_state_header(const uint8_t* legacy, bool have_tail, const uint8_t* tail, FullStateHeader& h, std::string& why) {
    h = {};
    if (!legacy) { why = header_why(1); return false; }
    memcpy(&h, legacy, kLegacyHeaderSize);
    if (memcmp(h.magic, "NSMBUSAV", 8)) { why = header_why(1); return false; }
    if (h.header_size != kLegacyHeaderSize && h.header_size != sizeof h) { why = header_why(2); return false; }
    if (h.header_size == sizeof h) {
        if (!have_tail || !tail) { why = header_why(3); return false; }
        memcpy(reinterpret_cast<uint8_t*>(&h) + kLegacyHeaderSize, tail, sizeof h - kLegacyHeaderSize);
    }
    if (h.controller > 3 || h.reserved) { why = header_why(4); return false; }
    why.clear();
    return true;
}
#if NSMBU_HAS_ODIN
extern "C" void save_read_header(const uint8_t* legacy, int have_tail, const uint8_t* tail, uint8_t* out, int out_n, int* why, int* ok);
#endif
inline bool odin_call_header(const uint8_t* legacy, bool have_tail, const uint8_t* tail, FullStateHeader* h, int* why) {
#if NSMBU_HAS_ODIN
    if (!legacy || !h || !why) return false;
    uint8_t out[sizeof(FullStateHeader)];
    int ok = 0;
    save_read_header(legacy, have_tail ? 1 : 0, tail, out, (int)sizeof out, why, &ok);
    memcpy(h, out, sizeof out);
    return true;
#else
    (void)legacy; (void)have_tail; (void)tail; (void)h; (void)why;
    return false;
#endif
}
inline bool read_full_state_header(FILE* file, FullStateHeader& h, std::string& why) {
    uint8_t legacy[kLegacyHeaderSize], tail[sizeof(FullStateHeader) - kLegacyHeaderSize];
    memset(legacy, 0, sizeof legacy);
    memset(tail, 0, sizeof tail);
    if (!file || fread(legacy, kLegacyHeaderSize, 1, file) != 1) {
        h = {};
        why = header_why(1);
        env::odin_only_note_fallback();
        return false;
    }
    uint32_t header_size = 0;
    memcpy(&header_size, legacy + 12, sizeof header_size);
    const bool magic = memcmp(legacy, "NSMBUSAV", 8) == 0;
    const bool want_tail = magic && header_size == sizeof(FullStateHeader);
    const bool have_tail = want_tail && fread(tail, sizeof tail, 1, file) == 1;
    if (env::ODIN_ONLY.enabled()) {
        int code = 1;
        FullStateHeader odin{};
        if (odin_call_header(legacy, have_tail, tail, &odin, &code)) {
            odin_only_log("read_full_state_header");
            h = odin;
            why = header_why(code);
            return code == 0;
        }
    }
    const bool cxx = parse_full_state_header(legacy, have_tail, tail, h, why);
    env::odin_only_note_fallback();
    if (env::ODIN.enabled()) {
        int code = 1;
        FullStateHeader odin{};
        if (odin_call_header(legacy, have_tail, tail, &odin, &code)) {
            const char* odin_why = header_why(code);
            if ((code == 0) != cxx || why != odin_why || memcmp(&h, &odin, sizeof h) != 0)
                log_msg("[odin] DIFFER read_full_state_header cpp=%d odin=%d", cxx ? 1 : 0, code == 0 ? 1 : 0);
        }
    }
    return cxx;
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
