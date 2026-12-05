#include "core/odin_log.h"
#include "gfx/vulkan/batch_glsl.h"

#include <cstring>
#include <string>
#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_batch_rewrite(const char* glsl, int glsl_len, uint32_t blocks, bool support, uint32_t support_bytes,
                                  uint32_t max_range, char* out_buf, int out_cap, int* out_len, char* why_buf,
                                  int why_cap, int* why_len, bool* ok, uint32_t* pieces, uint32_t* vec4s);
#endif

namespace gfxvk::vk::batch {

#if NSMBU_HAS_ODIN
static void call_gfx_batch_rewrite(const std::string& glsl, const Variant& in, uint32_t maxRange, Variant* variant,
                                   std::string* out, std::string* why, bool* ok) {
    std::vector<char> out_buf(glsl.size() * 4 + 65536);
    char why_buf[512];
    int out_len = 0;
    int why_len = 0;
    uint32_t pieces = 0;
    uint32_t vec4s[16] = {};
    gfx_batch_rewrite(glsl.data(), int(glsl.size()), in.blocks, in.support, in.supportBytes, maxRange, out_buf.data(),
                      int(out_buf.size()), &out_len, why_buf, int(sizeof why_buf), why ? &why_len : nullptr, ok,
                      &pieces, vec4s);
    if (out)
        out->assign(out_buf.data(), out_len < 0 ? 0 : size_t(out_len));
    if (variant) {
        variant->pieces = pieces;
        std::memcpy(variant->vec4s, vec4s, sizeof vec4s);
    }
    if (why && why_len > 0)
        why->assign(why_buf, size_t(why_len));
    else if (why)
        why->clear();
}
#endif

bool odin_take_rewrite(const std::string& glsl, const Variant& in, uint32_t maxRange, Variant* variant,
                       std::string* out, std::string* why, bool* ok) {
#if NSMBU_HAS_ODIN
    if (!variant || !out || !ok)
        return false;
    odin_only_log("rewrite");
    call_gfx_batch_rewrite(glsl, in, maxRange, variant, out, why, ok);
    return true;
#else
    (void)glsl;
    (void)in;
    (void)maxRange;
    (void)variant;
    (void)out;
    (void)why;
    (void)ok;
    return false;
#endif
}

static int compare_why(const std::string& cxx_why, const char* odin_buf, int odin_len) {
    if (odin_len < 0)
        odin_len = 0;
    if (cxx_why.size() != size_t(odin_len))
        return -1;
    if (odin_len == 0)
        return 0;
    return std::memcmp(cxx_why.data(), odin_buf, size_t(odin_len));
}

void odin_compare_rewrite(const std::string& glsl, const Variant& in, uint32_t maxRange, bool cxx_ok,
                          const std::string& cxx_out, const std::string& cxx_why, const Variant& cxx_variant) {
#if NSMBU_HAS_ODIN
    bool odin_ok = false;
    std::string odin_out;
    std::string odin_why;
    Variant odin_variant{};
    char why_buf[512];
    int why_len = 0;
    std::vector<char> out_buf(glsl.size() * 4 + 65536);
    int out_len = 0;
    uint32_t pieces = 0;
    uint32_t vec4s[16] = {};
    gfx_batch_rewrite(glsl.data(), int(glsl.size()), in.blocks, in.support, in.supportBytes, maxRange, out_buf.data(),
                      int(out_buf.size()), &out_len, why_buf, int(sizeof why_buf), &why_len, &odin_ok, &pieces,
                      vec4s);
    odin_out.assign(out_buf.data(), out_len < 0 ? 0 : size_t(out_len));
    if (why_len > 0)
        odin_why.assign(why_buf, size_t(why_len));
    odin_variant.pieces = pieces;
    std::memcpy(odin_variant.vec4s, vec4s, sizeof vec4s);

    if (cxx_ok != odin_ok) {
        log_msg("[odin] DIFFER rewrite field=ok cpp=%u odin=%u", unsigned(cxx_ok), unsigned(odin_ok));
        return;
    }
    if (cxx_variant.pieces != odin_variant.pieces) {
        log_msg("[odin] DIFFER rewrite field=pieces cpp=%u odin=%u", cxx_variant.pieces, odin_variant.pieces);
        return;
    }
    for (int i = 0; i < 16; ++i) {
        if (cxx_variant.vec4s[i] != odin_variant.vec4s[i]) {
            log_msg("[odin] DIFFER rewrite field=vec4s_%d cpp=%u odin=%u", i, cxx_variant.vec4s[i],
                    odin_variant.vec4s[i]);
            return;
        }
    }
    if (cxx_out.size() != odin_out.size()) {
        log_msg("[odin] DIFFER rewrite field=out");
        return;
    }
    if (!cxx_out.empty() && std::memcmp(cxx_out.data(), odin_out.data(), cxx_out.size()) != 0) {
        log_msg("[odin] DIFFER rewrite field=out");
        return;
    }
    if (compare_why(cxx_why, why_buf, why_len) != 0)
        log_msg("[odin] DIFFER rewrite field=why");
#else
    (void)glsl;
    (void)in;
    (void)maxRange;
    (void)cxx_ok;
    (void)cxx_out;
    (void)cxx_why;
    (void)cxx_variant;
#endif
}

}  // namespace gfxvk::vk::batch