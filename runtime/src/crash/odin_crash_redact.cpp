#include "crash/crash_redact.h"

#include "core/odin_log.h"

#include <cstring>
#include <string>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void crash_redact(const uint8_t* home, const uint8_t* user, const uint8_t* text, int home_n, int user_n,
                             int text_n, char* out, int cap, int* out_n);
#endif

namespace crash_context {
namespace {
std::string g_capture;

void capture(int, const char* p, size_t n) { g_capture.append(p, n); }

int c_len(const char* text, int max) {
    int n = 0;
    if (!text)
        return 0;
    while (n < max && text[n])
        n++;
    return n;
}
}

bool odin_take_redact(const char* home, const char* user, const char* text, int text_n, char* out, int cap, int* out_n) {
#if NSMBU_HAS_ODIN
    odin_only_log("write");
    if (!out || !out_n || cap < 1 || text_n < 0)
        return false;
    const int home_n = c_len(home, 1024);
    const int user_n = c_len(user, 256);
    crash_redact(reinterpret_cast<const uint8_t*>(home), reinterpret_cast<const uint8_t*>(user),
                 reinterpret_cast<const uint8_t*>(text), home_n, user_n, text_n, out, cap, out_n);
    return *out_n >= 0 && *out_n <= cap;
#else
    (void)home;
    (void)user;
    (void)text;
    (void)text_n;
    (void)out;
    (void)cap;
    (void)out_n;
    return false;
#endif
}

void odin_compare_redact(const Redactor& redactor, std::string_view text) {
#if NSMBU_HAS_ODIN
    g_capture.clear();
    redactor.write_cxx(0, text, capture);
    char buf[16384];
    int n = -1;
    const int home_n = c_len(redactor.home, 1024);
    const int user_n = c_len(redactor.user, 256);
    const int text_n = text.size() > 16384 ? -1 : (int)text.size();
    if (text_n >= 0)
        crash_redact(reinterpret_cast<const uint8_t*>(redactor.home), reinterpret_cast<const uint8_t*>(redactor.user),
                     reinterpret_cast<const uint8_t*>(text.data()), home_n, user_n, text_n, buf, (int)sizeof buf, &n);
    const bool same = n >= 0 && (size_t)n == g_capture.size() && std::memcmp(buf, g_capture.data(), g_capture.size()) == 0;
    if (!same)
        log_msg("[odin] DIFFER write cpp=%zu odin=%d", g_capture.size(), n);
#else
    (void)redactor;
    (void)text;
#endif
}

}
