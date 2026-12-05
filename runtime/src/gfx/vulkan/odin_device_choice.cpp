#include "core/odin_log.h"
#include "gfx/vulkan/device_choice.h"

#include <cstdint>
#include <cstring>
#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_choose_gpu(const char** names, const char** identities, const char** unavailable, const int* kinds,
                               const int* ranks, int count, const char* saved, const char* env, int* index_out,
                               int* reason_out, uint8_t* fallback, int fallback_cap, int* fallback_len);
extern "C" void gfx_gpu_restart_pending(const char* saved, const char* active_identity, int active_kind,
                                        bool have_discrete, bool have_integrated, bool* out);
#endif

namespace {

const char* choose_gpu_reason(int code) {
    switch (code) {
    case -1: {
        static const char kEmpty[] = "";
        return kEmpty;
    }
    case 0: return "dedicated";
    case 1: return "integrated";
    case 2: return "setting";
    case 3: return "env";
    case 4: return "dedicated unavailable";
    case 5: return "integrated unavailable";
    default: return nullptr;
    }
}

} // namespace

namespace gfxvk {

bool odin_take_choose_gpu(const std::vector<GpuCandidate>& devices, const std::string& saved, const std::string& env,
                        GpuChoice* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("choose_gpu");
    std::vector<const char*> names;
    std::vector<const char*> identities;
    std::vector<const char*> unavailable;
    std::vector<int> kinds;
    std::vector<int> ranks;
    names.reserve(devices.size());
    identities.reserve(devices.size());
    unavailable.reserve(devices.size());
    kinds.reserve(devices.size());
    ranks.reserve(devices.size());
    for (const GpuCandidate& d : devices) {
        names.push_back(d.name.c_str());
        identities.push_back(d.identity.c_str());
        unavailable.push_back(d.unavailable.c_str());
        kinds.push_back(d.kind);
        ranks.push_back(d.rank);
    }
    int index = -1;
    int reason = -1;
    uint8_t fallback_buf[1024];
    int fallback_len = 0;
    gfx_choose_gpu(names.empty() ? nullptr : names.data(), identities.empty() ? nullptr : identities.data(),
                   unavailable.empty() ? nullptr : unavailable.data(), kinds.empty() ? nullptr : kinds.data(),
                   ranks.empty() ? nullptr : ranks.data(), static_cast<int>(devices.size()), saved.c_str(),
                   env.c_str(), &index, &reason, fallback_buf, static_cast<int>(sizeof fallback_buf), &fallback_len);
    if (fallback_len < 0)
        return false;
    const char* reason_str = choose_gpu_reason(reason);
    if (!reason_str)
        return false;
    out->index = index;
    out->reason = reason_str;
    if (fallback_len > 0)
        out->fallback.assign(reinterpret_cast<const char*>(fallback_buf),
                             reinterpret_cast<const char*>(fallback_buf) + fallback_len);
    else
        out->fallback.clear();
    return true;
#else
    (void)devices;
    (void)saved;
    (void)env;
    (void)out;
    return false;
#endif
}

void odin_compare_choose_gpu(const std::vector<GpuCandidate>& devices, const std::string& saved, const std::string& env,
                             const GpuChoice& cxx) {
#if NSMBU_HAS_ODIN
    std::vector<const char*> names;
    std::vector<const char*> identities;
    std::vector<const char*> unavailable;
    std::vector<int> kinds;
    std::vector<int> ranks;
    names.reserve(devices.size());
    identities.reserve(devices.size());
    unavailable.reserve(devices.size());
    kinds.reserve(devices.size());
    ranks.reserve(devices.size());
    for (const GpuCandidate& d : devices) {
        names.push_back(d.name.c_str());
        identities.push_back(d.identity.c_str());
        unavailable.push_back(d.unavailable.c_str());
        kinds.push_back(d.kind);
        ranks.push_back(d.rank);
    }
    int index = -1;
    int reason = -1;
    uint8_t fallback_buf[1024];
    int fallback_len = 0;
    gfx_choose_gpu(names.empty() ? nullptr : names.data(), identities.empty() ? nullptr : identities.data(),
                   unavailable.empty() ? nullptr : unavailable.data(), kinds.empty() ? nullptr : kinds.data(),
                   ranks.empty() ? nullptr : ranks.data(), static_cast<int>(devices.size()), saved.c_str(),
                   env.c_str(), &index, &reason, fallback_buf, static_cast<int>(sizeof fallback_buf), &fallback_len);
    if (cxx.index != index) {
        log_msg("[odin] DIFFER choose_gpu field=%s cpp=%d odin=%d", "index", cxx.index, index);
        return;
    }
    const char* odin_reason = choose_gpu_reason(reason);
    const char* cxx_reason = cxx.reason.c_str();
    if (!odin_reason)
        odin_reason = "";
    if (std::strcmp(cxx_reason, odin_reason) != 0) {
        log_msg("[odin] DIFFER choose_gpu field=%s cpp=%s odin=%s", "reason", cxx_reason, odin_reason);
        return;
    }
    std::string odin_fallback;
    if (fallback_len > 0)
        odin_fallback.assign(reinterpret_cast<const char*>(fallback_buf),
                             reinterpret_cast<const char*>(fallback_buf) + fallback_len);
    if (cxx.fallback != odin_fallback) {
        log_msg("[odin] DIFFER choose_gpu field=%s cpp=%s odin=%s", "fallback", cxx.fallback.c_str(),
                odin_fallback.c_str());
    }
#else
    (void)devices;
    (void)saved;
    (void)env;
    (void)cxx;
#endif
}

bool odin_take_gpu_restart_pending(const std::string& saved, const std::string& active_identity, int active_kind,
                                   bool have_discrete, bool have_integrated, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("gpu_restart_pending");
    gfx_gpu_restart_pending(saved.c_str(), active_identity.c_str(), active_kind, have_discrete, have_integrated, out);
    return true;
#else
    (void)saved;
    (void)active_identity;
    (void)active_kind;
    (void)have_discrete;
    (void)have_integrated;
    (void)out;
    return false;
#endif
}

void odin_compare_gpu_restart_pending(const std::string& saved, const std::string& active_identity, int active_kind,
                                      bool have_discrete, bool have_integrated, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    gfx_gpu_restart_pending(saved.c_str(), active_identity.c_str(), active_kind, have_discrete, have_integrated,
                            &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER gpu_restart_pending cpp=%d odin=%d", int(cxx), int(odin));
#else
    (void)saved;
    (void)active_identity;
    (void)active_kind;
    (void)have_discrete;
    (void)have_integrated;
    (void)cxx;
#endif
}

} // namespace gfxvk