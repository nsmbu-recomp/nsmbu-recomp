#include "app_title.h"
#include "crash/report_header.h"

#include "core/odin_log.h"

#include <cstring>
#include <string>
#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void report_vk_version(uint32_t v, char* out, size_t cap, int* mode);
extern "C" void report_driver_version(uint32_t vendor, uint32_t v, int windows, char* out, size_t cap, int* mode);
extern "C" void report_pretty_name(const uint8_t* text, size_t n, char* out, size_t cap, int* mode);
extern "C" void report_windows_name(uint32_t major, uint32_t minor, uint32_t build, const char* display, uint32_t ubr,
                                   char* out, size_t cap, int* mode);
extern "C" void report_vulkan_gpu(const char* device, uint32_t vendor, uint32_t driver, uint32_t api, int windows,
                                  char* out, size_t cap, int* mode);
extern "C" void report_vulkan_overrides(const char** names, const char** values, int cpu_count, int total, char* out,
                                        size_t cap, int* mode);
extern "C" void report_format(const char* title, const char* version, const char* commit, const char* os_name,
                              const char* gpu, const char* renderer, const char* host_name, const char* fps,
                              const char* gyro, double scale, int buffer_cache, const char** overrides,
                              int override_count, char* out, size_t cap, int* mode);
#endif

namespace reporthdr {

bool odin_take_vk_version(uint32_t v, char* out, size_t cap) {
#if NSMBU_HAS_ODIN
    odin_only_log("vk_version");
    int mode = 2;
    report_vk_version(v, out, cap, &mode);
    return mode == 1;
#else
    (void)v;
    (void)out;
    (void)cap;
    return false;
#endif
}

void odin_compare_vk_version(uint32_t v, const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[32];
    int mode = 2;
    report_vk_version(v, buf, sizeof buf, &mode);
    if (mode != 1)
        return;
    if (!cxx || std::strcmp(cxx, buf) != 0)
        log_msg("[odin] DIFFER vk_version v=%08x cpp=%s odin=%s", v, cxx ? cxx : "", buf);
#else
    (void)v;
    (void)cxx;
#endif
}

bool odin_take_driver_version(uint32_t vendor, uint32_t v, bool windows, char* out, size_t cap) {
#if NSMBU_HAS_ODIN
    odin_only_log("driver_version");
    int mode = 2;
    report_driver_version(vendor, v, windows ? 1 : 0, out, cap, &mode);
    return mode == 1;
#else
    (void)vendor;
    (void)v;
    (void)windows;
    (void)out;
    (void)cap;
    return false;
#endif
}

void odin_compare_driver_version(uint32_t vendor, uint32_t v, bool windows, const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[64];
    int mode = 2;
    report_driver_version(vendor, v, windows ? 1 : 0, buf, sizeof buf, &mode);
    if (mode != 1)
        return;
    if (!cxx || std::strcmp(cxx, buf) != 0)
        log_msg("[odin] DIFFER driver_version vendor=%08x v=%08x windows=%d cpp=%s odin=%s", vendor, v, windows ? 1 : 0,
                cxx ? cxx : "", buf);
#else
    (void)vendor;
    (void)v;
    (void)windows;
    (void)cxx;
#endif
}

bool odin_take_pretty_name(const char* text, size_t n, char* out, size_t cap) {
#if NSMBU_HAS_ODIN
    odin_only_log("os_release_pretty_name");
    int mode = 2;
    report_pretty_name(reinterpret_cast<const uint8_t*>(text), n, out, cap, &mode);
    return mode == 1;
#else
    (void)text;
    (void)n;
    (void)out;
    (void)cap;
    return false;
#endif
}

void odin_compare_pretty_name(const char* text, size_t n, const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[4096];
    int mode = 2;
    report_pretty_name(reinterpret_cast<const uint8_t*>(text), n, buf, sizeof buf, &mode);
    if (mode != 1)
        return;
    if (!cxx || std::strcmp(cxx, buf) != 0)
        log_msg("[odin] DIFFER os_release_pretty_name cpp=%s odin=%s", cxx ? cxx : "", buf);
#else
    (void)text;
    (void)n;
    (void)cxx;
#endif
}

bool odin_take_windows_name(uint32_t major, uint32_t minor, uint32_t build, const char* display, uint32_t ubr, char* out,
                            size_t cap) {
#if NSMBU_HAS_ODIN
    odin_only_log("windows_name");
    int mode = 2;
    report_windows_name(major, minor, build, display, ubr, out, cap, &mode);
    return mode == 1;
#else
    (void)major;
    (void)minor;
    (void)build;
    (void)display;
    (void)ubr;
    (void)out;
    (void)cap;
    return false;
#endif
}

void odin_compare_windows_name(uint32_t major, uint32_t minor, uint32_t build, const char* display, uint32_t ubr,
                               const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[512];
    int mode = 2;
    report_windows_name(major, minor, build, display, ubr, buf, sizeof buf, &mode);
    if (mode != 1)
        return;
    if (!cxx || std::strcmp(cxx, buf) != 0)
        log_msg("[odin] DIFFER windows_name cpp=%s odin=%s", cxx ? cxx : "", buf);
#else
    (void)major;
    (void)minor;
    (void)build;
    (void)display;
    (void)ubr;
    (void)cxx;
#endif
}

bool odin_take_vulkan_gpu(const char* device, uint32_t vendor, uint32_t driver, uint32_t api, bool windows, char* out,
                          size_t cap) {
#if NSMBU_HAS_ODIN
    odin_only_log("vulkan_gpu");
    int mode = 2;
    report_vulkan_gpu(device, vendor, driver, api, windows ? 1 : 0, out, cap, &mode);
    return mode == 1;
#else
    (void)device;
    (void)vendor;
    (void)driver;
    (void)api;
    (void)windows;
    (void)out;
    (void)cap;
    return false;
#endif
}

void odin_compare_vulkan_gpu(const char* device, uint32_t vendor, uint32_t driver, uint32_t api, bool windows,
                             const char* cxx) {
#if NSMBU_HAS_ODIN
    char buf[512];
    int mode = 2;
    report_vulkan_gpu(device, vendor, driver, api, windows ? 1 : 0, buf, sizeof buf, &mode);
    if (mode != 1)
        return;
    if (!cxx || std::strcmp(cxx, buf) != 0)
        log_msg("[odin] DIFFER vulkan_gpu cpp=%s odin=%s", cxx ? cxx : "", buf);
#else
    (void)device;
    (void)vendor;
    (void)driver;
    (void)api;
    (void)windows;
    (void)cxx;
#endif
}

bool fill_override_slots(GetEnv env, const char** names, const char** values, int* cpu_count, int* total) {
    if (!env || env::vulkan_cpu_path_count + 2 > 32)
        return false;
    int n = 0;
    for (int i = 0; i < env::vulkan_cpu_path_count; ++i) {
        env::Var var = env::vulkan_cpu_paths[i];
        names[n] = var.name();
        values[n] = env(var);
        n++;
    }
    *cpu_count = n;
    for (env::Var var : {env::VK_LAZY_DRAW_DONE, env::VK_ASYNC_PRESENT}) {
        names[n] = var.name();
        values[n] = env(var);
        n++;
    }
    *total = n;
    return true;
}

std::vector<std::string> override_lines(const char* text) {
    std::vector<std::string> lines;
    if (!text || !text[0])
        return lines;
    const std::string s = text;
    size_t pos = 0;
    while (pos < s.size()) {
        size_t end = s.find('\n', pos);
        if (end == std::string::npos)
            end = s.size();
        lines.push_back(s.substr(pos, end - pos));
        if (end == s.size())
            break;
        pos = end + 1;
    }
    return lines;
}

bool odin_take_vulkan_overrides(GetEnv env, char* out, size_t cap) {
#if NSMBU_HAS_ODIN
    odin_only_log("vulkan_overrides");
    const char* names[32];
    const char* values[32];
    int cpu_count = 0, total = 0;
    if (!out || !fill_override_slots(env, names, values, &cpu_count, &total))
        return false;
    int mode = 2;
    report_vulkan_overrides(names, values, cpu_count, total, out, cap, &mode);
    return mode == 1;
#else
    (void)env;
    (void)out;
    (void)cap;
    return false;
#endif
}

void odin_compare_vulkan_overrides(GetEnv env, const std::vector<std::string>& cxx) {
#if NSMBU_HAS_ODIN
    const char* names[32];
    const char* values[32];
    int cpu_count = 0, total = 0;
    char buf[4096];
    int mode = 2;
    if (!fill_override_slots(env, names, values, &cpu_count, &total))
        return;
    report_vulkan_overrides(names, values, cpu_count, total, buf, sizeof buf, &mode);
    if (mode != 1)
        return;
    const std::vector<std::string> odin = override_lines(buf);
    if (odin != cxx) {
        std::string left, right;
        for (const std::string& s : cxx)
            left += (left.empty() ? "" : "|") + s;
        for (const std::string& s : odin)
            right += (right.empty() ? "" : "|") + s;
        log_msg("[odin] DIFFER vulkan_overrides cpp=%s odin=%s", left.c_str(), right.c_str());
    }
#else
    (void)env;
    (void)cxx;
#endif
}

bool odin_take_format(const Info& in, char* out, size_t cap) {
#if NSMBU_HAS_ODIN
    odin_only_log("format");
    std::vector<const char*> overs;
    overs.reserve(in.overrides.size());
    for (const std::string& line : in.overrides)
        overs.push_back(line.c_str());
    int mode = 2;
    report_format(app_title::kName, in.version.c_str(), in.commit.c_str(), in.os.c_str(), in.gpu.c_str(),
                  in.renderer.c_str(), in.host.c_str(), in.fps.c_str(), in.gyro.c_str(), in.scale, in.bufferCache,
                  overs.empty() ? nullptr : overs.data(), (int)overs.size(), out, cap, &mode);
    return mode == 1;
#else
    (void)in;
    (void)out;
    (void)cap;
    return false;
#endif
}

void odin_compare_format(const Info& in, const char* cxx) {
#if NSMBU_HAS_ODIN
    std::vector<const char*> overs;
    overs.reserve(in.overrides.size());
    for (const std::string& line : in.overrides)
        overs.push_back(line.c_str());
    char buf[4096];
    int mode = 2;
    report_format(app_title::kName, in.version.c_str(), in.commit.c_str(), in.os.c_str(), in.gpu.c_str(),
                  in.renderer.c_str(), in.host.c_str(), in.fps.c_str(), in.gyro.c_str(), in.scale, in.bufferCache,
                  overs.empty() ? nullptr : overs.data(), (int)overs.size(), buf, sizeof buf, &mode);
    if (mode != 1)
        return;
    if (!cxx || std::strcmp(cxx, buf) != 0)
        log_msg("[odin] DIFFER format cpp=%s odin=%s", cxx ? cxx : "", buf);
#else
    (void)in;
    (void)cxx;
#endif
}

}  // namespace reporthdr
