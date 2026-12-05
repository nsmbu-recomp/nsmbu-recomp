#include "gfx/msl_depth_output.h"

#include "core/odin_log.h"

#include <cstring>
#include <string>
#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_msl_strip_depth(const uint8_t* src, int n, bool* out_ok, uint8_t* out_buf, int out_cap,
                                    int* out_len);
extern "C" void gfx_msl_has_depth(const uint8_t* src, int n, bool* out);
#endif

namespace gfx::msl_depth {

#if NSMBU_HAS_ODIN
static void call_gfx_msl_strip_depth(const std::string& original, bool* ok, std::string* out) {
    int len = 0;
    std::vector<uint8_t> buf(original.size());
    gfx_msl_strip_depth(reinterpret_cast<const uint8_t*>(original.data()), int(original.size()), ok, buf.data(),
                        int(buf.size()), &len);
    if (ok && *ok && out)
        out->assign(reinterpret_cast<const char*>(buf.data()), len < 0 ? 0 : size_t(len));
}
#endif

bool odin_take_strip_depth(const std::string& original, std::string* out, bool* ok) {
#if NSMBU_HAS_ODIN
    if (!out || !ok)
        return false;
    odin_only_log("strip_depth_output");
    call_gfx_msl_strip_depth(original, ok, out);
    return true;
#else
    (void)original;
    (void)out;
    (void)ok;
    return false;
#endif
}

void odin_compare_strip_depth(const std::string& original, bool cxx_ok, const std::string& cxx_text) {
#if NSMBU_HAS_ODIN
    bool odin_ok = false;
    std::string odin_text;
    call_gfx_msl_strip_depth(original, &odin_ok, &odin_text);
    if (cxx_ok != odin_ok) {
        log_msg("[odin] DIFFER strip_depth_output field=ok cpp=%d odin=%d", int(cxx_ok), int(odin_ok));
        return;
    }
    if (cxx_ok && cxx_text.size() != odin_text.size()) {
        log_msg("[odin] DIFFER strip_depth_output field=text");
        return;
    }
    if (cxx_ok && !cxx_text.empty() &&
        std::memcmp(cxx_text.data(), odin_text.data(), cxx_text.size()) != 0) {
        log_msg("[odin] DIFFER strip_depth_output field=text");
        return;
    }
#else
    (void)original;
    (void)cxx_ok;
    (void)cxx_text;
#endif
}

bool odin_take_has_depth(std::string_view msl, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("has_depth_output");
    const auto* bytes = reinterpret_cast<const uint8_t*>(msl.data());
    gfx_msl_has_depth(msl.empty() ? nullptr : bytes, int(msl.size()), out);
    return true;
#else
    (void)msl;
    (void)out;
    return false;
#endif
}

void odin_compare_has_depth(std::string_view msl, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    const auto* bytes = reinterpret_cast<const uint8_t*>(msl.data());
    gfx_msl_has_depth(msl.empty() ? nullptr : bytes, int(msl.size()), &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER has_depth_output field=has cpp=%d odin=%d", int(cxx), int(odin));
#else
    (void)msl;
    (void)cxx;
#endif
}

}  // namespace gfx::msl_depth