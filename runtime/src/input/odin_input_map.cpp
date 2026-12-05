#include "input/input_map.h"

#include <cstdint>
#include <cstring>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" uint32_t input_map_action_bit(int a);
extern "C" int input_map_action_from_id(const char* id);
extern "C" const char* input_map_action_id(int a);
extern "C" const char* input_map_action_label(int a);
extern "C" const char* input_map_pad_id(int p);
extern "C" const char* input_map_pad_label(int p);
extern "C" int input_map_pad_from_id(const char* id);
extern "C" void input_map_key_id(int code, char* out, int cap);
extern "C" void input_map_key_label(int code, char* out, int cap);
extern "C" int input_map_key_from_id(const char* id);
extern "C" const char* input_map_reserved_key(int code);
extern "C" const char* input_map_face_layout_label(int layout);
extern "C" int input_map_face_layout(int a, int b, int x, int y);
extern "C" int input_map_position_pad(int action);
#endif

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