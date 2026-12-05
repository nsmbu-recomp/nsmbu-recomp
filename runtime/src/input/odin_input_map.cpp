#include "core/odin_log.h"
#include "input/input_map.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" uint32_t input_map_action_bit(int a);
extern "C" int input_map_action_from_id(const char* id);
extern "C" const char* input_map_action_id(int a);
extern "C" const char* input_map_action_label(int a);
extern "C" const char* input_map_pad_id(int p);
extern "C" const char* input_map_pad_label(int p);
extern "C" const char* input_map_pad_short_label(int p);
extern "C" int input_map_pad_from_id(const char* id);
extern "C" void input_map_key_id(int code, char* out, int cap);
extern "C" void input_map_key_label(int code, char* out, int cap);
extern "C" void input_map_key_short_label(int code, char* out, int cap);
extern "C" int input_map_key_from_id(const char* id);
extern "C" const char* input_map_reserved_key(int code);
extern "C" const char* input_map_face_layout_label(int layout);
extern "C" int input_map_face_layout(int a, int b, int x, int y);
extern "C" void input_map_apply_face_layout(int layout, int a, int b, int x, int y, int* out_a, int* out_b,
                                            int* out_x, int* out_y);
extern "C" int input_map_position_pad(int action);
extern "C" int input_map_key_users(const int* keys, int code, int except, int* out, int cap);
extern "C" int input_map_pad_users(const int* pads, int pad, int except, int* out, int cap);
extern "C" int input_map_has_conflict(const int* keys, const int* pads, int action);
extern "C" int input_map_conflict_count(const int* keys, const int* pads);
extern "C" void input_map_keyboard_state(const int* binds, int invert, const uint8_t* down, uint32_t* buttons,
                                         float* lx, float* ly, float* rx, float* ry);
extern "C" void input_map_controller_state(const int* pads, float deadzone, int invert, int menu, const float* values,
                                           uint32_t* buttons, float* lx, float* ly, float* rx, float* ry);
extern "C" int input_map_to_json(const int* binds, const int* pads, float deadzone, int invert, char* out, int cap);
extern "C" int input_map_from_json(const char* text, int* keys, int* pads, float* deadzone, int* invert, char* error,
                                   int error_cap);
extern "C" int input_map_config_to_json(const int* keys, const int* pads, const float* deadzones, const int* inverts,
                                        int sync, char* out, int cap);
extern "C" int input_map_config_from_json(const char* text, int* keys, int* pads, float* deadzones, int* inverts,
                                          int* sync, char* error, int error_cap);
#endif

static bool keyboard_state_float_match(float cxx, float odin) { return std::fabs(cxx - odin) <= 1e-5f; }

void input_map::odin_compare_action_bit(int a, uint32_t cxx) {
#if NSMBU_HAS_ODIN
    const uint32_t odin = input_map_action_bit(a);
    if (cxx != odin)
        log_msg("[odin] DIFFER action_bit a=%d cpp=%08X odin=%08X", a, cxx, odin);
#else
    (void)a;
    (void)cxx;
#endif
}

void input_map::odin_compare_action_from_id(const char* id, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = input_map_action_from_id(id);
    if (cxx != odin)
        log_msg("[odin] DIFFER action_from_id id=%s cpp=%d odin=%d", id ? id : "(null)", cxx, odin);
#else
    (void)id;
    (void)cxx;
#endif
}

void input_map::odin_compare_action_id(int a, const char* cxx) {
#if NSMBU_HAS_ODIN
    const char* odin = input_map_action_id(a);
    const bool differ = odin == nullptr || std::strcmp(cxx ? cxx : "", odin) != 0;
    if (differ)
        log_msg("[odin] DIFFER action_id a=%d cpp=%s odin=%s", a, cxx ? cxx : "(null)", odin ? odin : "(null)");
#else
    (void)a;
    (void)cxx;
#endif
}

void input_map::odin_compare_action_label(int a, const char* cxx) {
#if NSMBU_HAS_ODIN
    const char* odin = input_map_action_label(a);
    const bool differ = odin == nullptr || std::strcmp(cxx ? cxx : "", odin) != 0;
    if (differ)
        log_msg("[odin] DIFFER action_label a=%d cpp=%s odin=%s", a, cxx ? cxx : "(null)", odin ? odin : "(null)");
#else
    (void)a;
    (void)cxx;
#endif
}

void input_map::odin_compare_pad_id(int p, const char* cxx) {
#if NSMBU_HAS_ODIN
    const char* odin = input_map_pad_id(p);
    const bool differ = odin == nullptr || std::strcmp(cxx ? cxx : "", odin) != 0;
    if (differ)
        log_msg("[odin] DIFFER pad_id p=%d cpp=%s odin=%s", p, cxx ? cxx : "(null)", odin ? odin : "(null)");
#else
    (void)p;
    (void)cxx;
#endif
}

void input_map::odin_compare_pad_label(int p, const char* cxx) {
#if NSMBU_HAS_ODIN
    const char* odin = input_map_pad_label(p);
    const bool differ = odin == nullptr || std::strcmp(cxx ? cxx : "", odin) != 0;
    if (differ)
        log_msg("[odin] DIFFER pad_label p=%d cpp=%s odin=%s", p, cxx ? cxx : "(null)", odin ? odin : "(null)");
#else
    (void)p;
    (void)cxx;
#endif
}

void input_map::odin_compare_pad_short_label(int p, const char* cxx) {
#if NSMBU_HAS_ODIN
    const char* odin = input_map_pad_short_label(p);
    const bool differ = odin == nullptr || std::strcmp(cxx ? cxx : "", odin) != 0;
    if (differ)
        log_msg("[odin] DIFFER pad_short_label p=%d cpp=%s odin=%s", p, cxx ? cxx : "(null)",
                 odin ? odin : "(null)");
#else
    (void)p;
    (void)cxx;
#endif
}

void input_map::odin_compare_pad_from_id(const char* id, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = input_map_pad_from_id(id);
    if (cxx != odin)
        log_msg("[odin] DIFFER pad_from_id id=%s cpp=%d odin=%d", id ? id : "(null)", cxx, odin);
#else
    (void)id;
    (void)cxx;
#endif
}

void input_map::odin_compare_key_id(int code, const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[32];
    input_map_key_id(code, buf, (int)sizeof buf);
    const char* cxx_str = cxx ? cxx : "";
    if (std::strcmp(buf, cxx_str) != 0)
        log_msg("[odin] DIFFER key_id code=%d cpp=%s odin=%s", code, cxx_str, buf);
#else
    (void)code;
    (void)cxx;
#endif
}

void input_map::odin_compare_key_from_id(const char* id, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = input_map_key_from_id(id);
    if (cxx != odin)
        log_msg("[odin] DIFFER key_from_id id=%s cpp=%d odin=%d", id ? id : "(null)", cxx, odin);
#else
    (void)id;
    (void)cxx;
#endif
}

void input_map::odin_compare_key_label(int code, const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[64];
    input_map_key_label(code, buf, (int)sizeof buf);
    const char* cxx_str = cxx ? cxx : "";
    if (std::strcmp(buf, cxx_str) != 0)
        log_msg("[odin] DIFFER key_label code=%d cpp=%s odin=%s", code, cxx_str, buf);
#else
    (void)code;
    (void)cxx;
#endif
}

void input_map::odin_compare_key_short_label(int code, const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[64];
    input_map_key_short_label(code, buf, (int)sizeof buf);
    const char* cxx_str = cxx ? cxx : "";
    if (std::strcmp(buf, cxx_str) != 0)
        log_msg("[odin] DIFFER key_short_label code=%d cpp=%s odin=%s", code, cxx_str, buf);
#else
    (void)code;
    (void)cxx;
#endif
}

void input_map::odin_compare_reserved_key(int code, const char* cxx) {
#if NSMBU_HAS_ODIN
    const char* odin = input_map_reserved_key(code);
    if (cxx == nullptr && odin == nullptr)
        return;
    if (cxx == nullptr || odin == nullptr) {
        log_msg("[odin] DIFFER reserved_key code=%d cpp=%s odin=%s", code, cxx ? cxx : "(null)",
                 odin ? odin : "(null)");
        return;
    }
    if (std::strcmp(cxx, odin) != 0)
        log_msg("[odin] DIFFER reserved_key code=%d cpp=%s odin=%s", code, cxx, odin);
#else
    (void)code;
    (void)cxx;
#endif
}

void input_map::odin_compare_apply_face_layout(int layout, int before_a, int before_b, int before_x, int before_y,
                                               int after_a, int after_b, int after_x, int after_y) {
#if NSMBU_HAS_ODIN
    int odin_a = 0;
    int odin_b = 0;
    int odin_x = 0;
    int odin_y = 0;
    input_map_apply_face_layout(layout, before_a, before_b, before_x, before_y, &odin_a, &odin_b, &odin_x, &odin_y);
    const bool differ = after_a != odin_a || after_b != odin_b || after_x != odin_x || after_y != odin_y;
    if (differ)
        log_msg("[odin] DIFFER apply_face_layout layout=%d cpp=%d %d %d %d odin=%d %d %d %d", layout, after_a, after_b,
                after_x, after_y, odin_a, odin_b, odin_x, odin_y);
#else
    (void)layout;
    (void)before_a;
    (void)before_b;
    (void)before_x;
    (void)before_y;
    (void)after_a;
    (void)after_b;
    (void)after_x;
    (void)after_y;
#endif
}

void input_map::odin_compare_face_layout(int a, int b, int x, int y, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = input_map_face_layout(a, b, x, y);
    if (cxx != odin)
        log_msg("[odin] DIFFER face_layout a=%d b=%d x=%d y=%d cpp=%d odin=%d", a, b, x, y, cxx, odin);
#else
    (void)a;
    (void)b;
    (void)x;
    (void)y;
    (void)cxx;
#endif
}

void input_map::odin_compare_face_layout_label(int layout, const char* cxx) {
#if NSMBU_HAS_ODIN
    const char* odin = input_map_face_layout_label(layout);
    const bool differ = odin == nullptr || std::strcmp(cxx ? cxx : "", odin) != 0;
    if (differ)
        log_msg("[odin] DIFFER face_layout_label layout=%d cpp=%s odin=%s", layout, cxx ? cxx : "(null)",
                 odin ? odin : "(null)");
#else
    (void)layout;
    (void)cxx;
#endif
}

void input_map::odin_compare_position_pad(int action, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = input_map_position_pad(action);
    if (cxx != odin)
        log_msg("[odin] DIFFER position_pad action=%d cpp=%d odin=%d", action, cxx, odin);
#else
    (void)action;
    (void)cxx;
#endif
}

void input_map::odin_compare_key_users(const int* keys, int code, int except, const int* cxx, int n) {
#if NSMBU_HAS_ODIN
    int odin_buf[26];
    const int odin_n = input_map_key_users(keys, code, except, odin_buf, 26);
    bool differ = n != odin_n;
    if (!differ)
        for (int i = 0; i < n; i++)
            if (cxx[i] != odin_buf[i]) {
                differ = true;
                break;
            }
    if (differ)
        log_msg("[odin] DIFFER key_users code=%d except=%d cpp_n=%d odin_n=%d", code, except, n, odin_n);
#else
    (void)keys;
    (void)code;
    (void)except;
    (void)cxx;
    (void)n;
#endif
}

void input_map::odin_compare_pad_users(const int* pads, int pad, int except, const int* cxx, int n) {
#if NSMBU_HAS_ODIN
    int odin_buf[26];
    const int odin_n = input_map_pad_users(pads, pad, except, odin_buf, 26);
    bool differ = n != odin_n;
    if (!differ)
        for (int i = 0; i < n; i++)
            if (cxx[i] != odin_buf[i]) {
                differ = true;
                break;
            }
    if (differ)
        log_msg("[odin] DIFFER pad_users pad=%d except=%d cpp_n=%d odin_n=%d", pad, except, n, odin_n);
#else
    (void)pads;
    (void)pad;
    (void)except;
    (void)cxx;
    (void)n;
#endif
}

void input_map::odin_compare_has_conflict(const int* keys, const int* pads, int action, bool cxx) {
#if NSMBU_HAS_ODIN
    const int odin = input_map_has_conflict(keys, pads, action);
    const int cpp = cxx ? 1 : 0;
    if (cpp != odin)
        log_msg("[odin] DIFFER has_conflict action=%d cpp=%d odin=%d", action, cpp, odin);
#else
    (void)keys;
    (void)pads;
    (void)action;
    (void)cxx;
#endif
}

void input_map::odin_compare_conflict_count(const int* keys, const int* pads, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = input_map_conflict_count(keys, pads);
    if (cxx != odin)
        log_msg("[odin] DIFFER conflict_count cpp=%d odin=%d", cxx, odin);
#else
    (void)keys;
    (void)pads;
    (void)cxx;
#endif
}

void input_map::odin_compare_keyboard_state(const int* binds, int invert, const uint8_t* down, uint32_t buttons,
                                            float lx, float ly, float rx, float ry) {
#if NSMBU_HAS_ODIN
    uint32_t odin_b = 0;
    float odin_lx = 0;
    float odin_ly = 0;
    float odin_rx = 0;
    float odin_ry = 0;
    input_map_keyboard_state(binds, invert, down, &odin_b, &odin_lx, &odin_ly, &odin_rx, &odin_ry);
    bool differ = buttons != odin_b || !keyboard_state_float_match(lx, odin_lx) ||
                  !keyboard_state_float_match(ly, odin_ly) || !keyboard_state_float_match(rx, odin_rx) ||
                  !keyboard_state_float_match(ry, odin_ry);
    if (differ)
        log_msg("[odin] DIFFER keyboard_state cpp_b=%08X odin_b=%08X cpp_s=%g %g %g %g odin_s=%g %g %g %g", buttons,
                odin_b, lx, ly, rx, ry, odin_lx, odin_ly, odin_rx, odin_ry);
#else
    (void)binds;
    (void)invert;
    (void)down;
    (void)buttons;
    (void)lx;
    (void)ly;
    (void)rx;
    (void)ry;
#endif
}

void input_map::odin_compare_controller_state(const int* pads, float deadzone, int invert, int menu,
                                              const float* values, uint32_t buttons, float lx, float ly, float rx,
                                              float ry) {
#if NSMBU_HAS_ODIN
    uint32_t odin_b = 0;
    float odin_lx = 0;
    float odin_ly = 0;
    float odin_rx = 0;
    float odin_ry = 0;
    input_map_controller_state(pads, deadzone, invert, menu, values, &odin_b, &odin_lx, &odin_ly, &odin_rx, &odin_ry);
    bool differ = buttons != odin_b || !keyboard_state_float_match(lx, odin_lx) ||
                  !keyboard_state_float_match(ly, odin_ly) || !keyboard_state_float_match(rx, odin_rx) ||
                  !keyboard_state_float_match(ry, odin_ry);
    if (differ)
        log_msg("[odin] DIFFER controller_state cpp_b=%08X odin_b=%08X cpp_s=%g %g %g %g odin_s=%g %g %g %g", buttons,
                odin_b, lx, ly, rx, ry, odin_lx, odin_ly, odin_rx, odin_ry);
#else
    (void)pads;
    (void)deadzone;
    (void)invert;
    (void)menu;
    (void)values;
    (void)buttons;
    (void)lx;
    (void)ly;
    (void)rx;
    (void)ry;
#endif
}

void input_map::odin_compare_to_json(const int* binds, const int* pads, float deadzone, int invert, const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[8192];
    input_map_to_json(binds, pads, deadzone, invert, buf, (int)sizeof buf);
    const char* cxx_str = cxx ? cxx : "";
    if (std::strcmp(cxx_str, buf) != 0)
        log_msg("[odin] DIFFER to_json cpp=%s odin=%s", cxx_str, buf);
#else
    (void)binds;
    (void)pads;
    (void)deadzone;
    (void)invert;
    (void)cxx;
#endif
}

void input_map::odin_compare_config_to_json(const int* keys, const int* pads, const float* deadzones,
                                            const int* inverts, int sync, const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[32768];
    input_map_config_to_json(keys, pads, deadzones, inverts, sync, buf, (int)sizeof buf);
    const char* cxx_str = cxx ? cxx : "";
    if (std::strcmp(cxx_str, buf) != 0)
        log_msg("[odin] DIFFER config_to_json cpp=%s odin=%s", cxx_str, buf);
#else
    (void)keys;
    (void)pads;
    (void)deadzones;
    (void)inverts;
    (void)sync;
    (void)cxx;
#endif
}

void input_map::odin_compare_config_from_json(const char* text, bool cxx_ok, const int* keys, const int* pads,
                                              const float* deadzones, const int* inverts, int sync,
                                              const char* cxx_error) {
#if NSMBU_HAS_ODIN
    int odin_keys[kPlayers * kActionCount * kKeysPerAction];
    int odin_pads[kPlayers * kActionCount];
    float odin_dz[kPlayers];
    int odin_inv[kPlayers];
    int odin_sync = 0;
    char odin_err[4096];
    odin_err[0] = '\0';
    const int odin_ok =
        input_map_config_from_json(text, odin_keys, odin_pads, odin_dz, odin_inv, &odin_sync, odin_err, (int)sizeof odin_err);
    const int cpp_ok = cxx_ok ? 1 : 0;
    bool keys_differ = false;
    bool pads_differ = false;
    bool differ = cpp_ok != odin_ok;
    if (!differ && cxx_ok) {
        if (sync != odin_sync)
            differ = true;
        for (int i = 0; i < kPlayers; i++) {
            if (!keyboard_state_float_match(deadzones[i], odin_dz[i]))
                differ = true;
            if (inverts[i] != odin_inv[i])
                differ = true;
        }
        constexpr int nkeys = kPlayers * kActionCount * kKeysPerAction;
        for (int i = 0; i < nkeys; i++)
            if (keys[i] != odin_keys[i]) {
                keys_differ = true;
                differ = true;
            }
        constexpr int npads = kPlayers * kActionCount;
        for (int i = 0; i < npads; i++)
            if (pads[i] != odin_pads[i]) {
                pads_differ = true;
                differ = true;
            }
    }
    if (cxx_error != nullptr) {
        const char* cxx_err = cxx_error ? cxx_error : "";
        if (cxx_ok || cxx_err[0] != '\0') {
            if (std::strcmp(cxx_err, odin_err) != 0)
                differ = true;
        }
    }
    if (differ) {
        char suffix[16] = "";
        char* sp = suffix;
        if (keys_differ) {
            std::memcpy(sp, " keys", 6);
            sp += 5;
        }
        if (pads_differ) {
            std::memcpy(sp, " pads", 6);
            sp += 5;
        }
        const char* cxx_err = cxx_error ? cxx_error : "";
        log_msg("[odin] DIFFER config_from_json ok=%d/%d sync=%d/%d error=%s/%s%s", cpp_ok, odin_ok, sync, odin_sync,
                cxx_err, odin_err, suffix);
    }
#else
    (void)text;
    (void)cxx_ok;
    (void)keys;
    (void)pads;
    (void)deadzones;
    (void)inverts;
    (void)sync;
    (void)cxx_error;
#endif
}

void input_map::odin_compare_from_json(const char* text, bool cxx_ok, const int* keys, const int* pads, float deadzone,
                                       int invert, const char* cxx_error) {
#if NSMBU_HAS_ODIN
    int odin_keys[52];
    int odin_pads[26];
    float odin_dz = 0;
    int odin_inv = 0;
    char odin_err[4096];
    odin_err[0] = '\0';
    const int odin_ok = input_map_from_json(text, odin_keys, odin_pads, &odin_dz, &odin_inv, odin_err, (int)sizeof odin_err);
    const int cpp_ok = cxx_ok ? 1 : 0;
    bool keys_differ = false;
    bool pads_differ = false;
    bool differ = cpp_ok != odin_ok;
    if (!differ && cxx_ok) {
        for (int i = 0; i < 52; i++)
            if (keys[i] != odin_keys[i]) {
                keys_differ = true;
                differ = true;
            }
        for (int i = 0; i < 26; i++)
            if (pads[i] != odin_pads[i]) {
                pads_differ = true;
                differ = true;
            }
        if (!keyboard_state_float_match(deadzone, odin_dz))
            differ = true;
        if ((invert ? 1 : 0) != odin_inv)
            differ = true;
    }
    const char* cxx_err = cxx_error ? cxx_error : "";
    if (cxx_ok || cxx_err[0] != '\0') {
        if (std::strcmp(cxx_err, odin_err) != 0)
            differ = true;
    }
    if (differ) {
        char suffix[16] = "";
        char* sp = suffix;
        if (keys_differ) {
            std::memcpy(sp, " keys", 6);
            sp += 5;
        }
        if (pads_differ) {
            std::memcpy(sp, " pads", 6);
            sp += 5;
        }
        log_msg("[odin] DIFFER from_json ok=%d/%d deadzone=%g/%g invert=%d/%d error=%s/%s%s", cpp_ok, odin_ok,
                (double)deadzone, (double)odin_dz, invert ? 1 : 0, odin_inv, cxx_err, odin_err, suffix);
    }
#else
    (void)text;
    (void)cxx_ok;
    (void)keys;
    (void)pads;
    (void)deadzone;
    (void)invert;
    (void)cxx_error;
#endif
}

bool input_map::odin_take_action_bit(int a, uint32_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("action_bit");
    *out = input_map_action_bit(a);
    return true;
#else
    (void)a;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_action_from_id(const char* id, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("action_from_id");
    *out = input_map_action_from_id(id);
    return true;
#else
    (void)id;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_action_id(int a, const char** out) {
#if NSMBU_HAS_ODIN
    odin_only_log("action_id");
    *out = input_map_action_id(a);
    return true;
#else
    (void)a;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_action_label(int a, const char** out) {
#if NSMBU_HAS_ODIN
    odin_only_log("action_label");
    *out = input_map_action_label(a);
    return true;
#else
    (void)a;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_pad_id(int p, const char** out) {
#if NSMBU_HAS_ODIN
    odin_only_log("pad_id");
    *out = input_map_pad_id(p);
    return true;
#else
    (void)p;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_pad_label(int p, const char** out) {
#if NSMBU_HAS_ODIN
    odin_only_log("pad_label");
    *out = input_map_pad_label(p);
    return true;
#else
    (void)p;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_pad_short_label(int p, const char** out) {
#if NSMBU_HAS_ODIN
    odin_only_log("pad_short_label");
    *out = input_map_pad_short_label(p);
    return true;
#else
    (void)p;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_pad_from_id(const char* id, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("pad_from_id");
    *out = input_map_pad_from_id(id);
    return true;
#else
    (void)id;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_key_id(int code, std::string* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("key_id");
    char buf[32];
    input_map_key_id(code, buf, (int)sizeof buf);
    *out = buf;
    return true;
#else
    (void)code;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_key_from_id(const char* id, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("key_from_id");
    *out = input_map_key_from_id(id);
    return true;
#else
    (void)id;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_key_label(int code, std::string* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("key_label");
    char buf[64];
    input_map_key_label(code, buf, (int)sizeof buf);
    *out = buf;
    return true;
#else
    (void)code;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_key_short_label(int code, std::string* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("key_short_label");
    char buf[64];
    input_map_key_short_label(code, buf, (int)sizeof buf);
    *out = buf;
    return true;
#else
    (void)code;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_reserved_key(int code, const char** out) {
#if NSMBU_HAS_ODIN
    odin_only_log("reserved_key");
    *out = input_map_reserved_key(code);
    return true;
#else
    (void)code;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_apply_face_layout(int layout, int before_a, int before_b, int before_x, int before_y,
                                            int* after_a, int* after_b, int* after_x, int* after_y) {
#if NSMBU_HAS_ODIN
    odin_only_log("apply_face_layout");
    input_map_apply_face_layout(layout, before_a, before_b, before_x, before_y, after_a, after_b, after_x, after_y);
    return true;
#else
    (void)layout;
    (void)before_a;
    (void)before_b;
    (void)before_x;
    (void)before_y;
    (void)after_a;
    (void)after_b;
    (void)after_x;
    (void)after_y;
    return false;
#endif
}

bool input_map::odin_take_face_layout(int a, int b, int x, int y, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("face_layout");
    *out = input_map_face_layout(a, b, x, y);
    return true;
#else
    (void)a;
    (void)b;
    (void)x;
    (void)y;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_face_layout_label(int layout, const char** out) {
#if NSMBU_HAS_ODIN
    odin_only_log("face_layout_label");
    *out = input_map_face_layout_label(layout);
    return true;
#else
    (void)layout;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_position_pad(int action, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("position_pad");
    *out = input_map_position_pad(action);
    return true;
#else
    (void)action;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_key_users(const int* keys, int code, int except, int* out, int cap, int* n) {
#if NSMBU_HAS_ODIN
    odin_only_log("key_users");
    const int count = input_map_key_users(keys, code, except, out, cap);
    *n = std::clamp(count, 0, cap);
    return true;
#else
    (void)keys;
    (void)code;
    (void)except;
    (void)out;
    (void)cap;
    (void)n;
    return false;
#endif
}

bool input_map::odin_take_pad_users(const int* pads, int pad, int except, int* out, int cap, int* n) {
#if NSMBU_HAS_ODIN
    odin_only_log("pad_users");
    const int count = input_map_pad_users(pads, pad, except, out, cap);
    *n = std::clamp(count, 0, cap);
    return true;
#else
    (void)pads;
    (void)pad;
    (void)except;
    (void)out;
    (void)cap;
    (void)n;
    return false;
#endif
}

bool input_map::odin_take_has_conflict(const int* keys, const int* pads, int action, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("has_conflict");
    *out = input_map_has_conflict(keys, pads, action) != 0;
    return true;
#else
    (void)keys;
    (void)pads;
    (void)action;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_conflict_count(const int* keys, const int* pads, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("conflict_count");
    *out = input_map_conflict_count(keys, pads);
    return true;
#else
    (void)keys;
    (void)pads;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_keyboard_state(const int* binds, int invert, const uint8_t* down, uint32_t* buttons, float* lx,
                                         float* ly, float* rx, float* ry) {
#if NSMBU_HAS_ODIN
    odin_only_log("keyboard_state");
    input_map_keyboard_state(binds, invert, down, buttons, lx, ly, rx, ry);
    return true;
#else
    (void)binds;
    (void)invert;
    (void)down;
    (void)buttons;
    (void)lx;
    (void)ly;
    (void)rx;
    (void)ry;
    return false;
#endif
}

bool input_map::odin_take_controller_state(const int* pads, float deadzone, int invert, int menu, const float* values,
                                           uint32_t* buttons, float* lx, float* ly, float* rx, float* ry) {
#if NSMBU_HAS_ODIN
    odin_only_log("controller_state");
    input_map_controller_state(pads, deadzone, invert, menu, values, buttons, lx, ly, rx, ry);
    return true;
#else
    (void)pads;
    (void)deadzone;
    (void)invert;
    (void)menu;
    (void)values;
    (void)buttons;
    (void)lx;
    (void)ly;
    (void)rx;
    (void)ry;
    return false;
#endif
}

bool input_map::odin_take_to_json(const int* binds, const int* pads, float deadzone, int invert, std::string* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("to_json");
    char buf[8192];
    input_map_to_json(binds, pads, deadzone, invert, buf, (int)sizeof buf);
    *out = buf;
    return true;
#else
    (void)binds;
    (void)pads;
    (void)deadzone;
    (void)invert;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_config_to_json(const int* keys, const int* pads, const float* deadzones, const int* inverts,
                                         int sync, std::string* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("config_to_json");
    char buf[32768];
    input_map_config_to_json(keys, pads, deadzones, inverts, sync, buf, (int)sizeof buf);
    *out = buf;
    return true;
#else
    (void)keys;
    (void)pads;
    (void)deadzones;
    (void)inverts;
    (void)sync;
    (void)out;
    return false;
#endif
}

bool input_map::odin_take_config_from_json(const char* text, Config& out, std::string* error, bool* ok) {
#if NSMBU_HAS_ODIN
    odin_only_log("config_from_json");
    int keys[kPlayers * kActionCount * kKeysPerAction];
    int pads[kPlayers * kActionCount];
    float deadzones[kPlayers];
    int inverts[kPlayers];
    int sync = 0;
    char err[4096];
    err[0] = '\0';
    const int parsed = input_map_config_from_json(text, keys, pads, deadzones, inverts, &sync, err, (int)sizeof err);
    *ok = parsed != 0;
    if (*ok) {
        out = Config::defaults();
        out.sync = sync != 0;
        for (int i = 0; i < kPlayers; i++) {
            std::memcpy(&out.players[i].keys[0][0], &keys[i * kActionCount * kKeysPerAction],
                        kActionCount * kKeysPerAction * sizeof(int));
            std::memcpy(out.players[i].pad.data(), &pads[i * kActionCount], kActionCount * sizeof(int));
            out.players[i].deadzone = deadzones[i];
            out.players[i].invert_camera_y = inverts[i] != 0;
        }
    }
    if (error)
        *error = err;
    return true;
#else
    (void)text;
    (void)out;
    (void)error;
    (void)ok;
    return false;
#endif
}

bool input_map::odin_take_from_json(const char* text, Mapping& out, std::string* error, bool* ok) {
#if NSMBU_HAS_ODIN
    odin_only_log("from_json");
    int keys[kActionCount * kKeysPerAction];
    int pads[kActionCount];
    float deadzone = 0;
    int invert = 0;
    char err[4096];
    err[0] = '\0';
    const int parsed = input_map_from_json(text, keys, pads, &deadzone, &invert, err, (int)sizeof err);
    *ok = parsed != 0;
    if (*ok) {
        std::memcpy(&out.keys[0][0], keys, sizeof keys);
        std::memcpy(out.pad.data(), pads, sizeof pads);
        out.deadzone = deadzone;
        out.invert_camera_y = invert != 0;
    }
    if (error)
        *error = err;
    return true;
#else
    (void)text;
    (void)out;
    (void)error;
    (void)ok;
    return false;
#endif
}
