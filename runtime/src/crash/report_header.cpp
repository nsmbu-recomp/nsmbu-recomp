
#include "app_title.h"
#include "core/env.h"
#include "crash/report_header.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <sys/sysctl.h>
#elif defined(__ANDROID__)
#include <sys/system_properties.h>
#else
#include <sys/utsname.h>
#endif

namespace reporthdr {

bool odin_take_vk_version(uint32_t v, char* out, size_t cap);
void odin_compare_vk_version(uint32_t v, const char* cxx);

std::string vk_version_cxx(uint32_t v) {
    return std::to_string((v >> 22) & 0x7f) + "." + std::to_string((v >> 12) & 0x3ff) + "." + std::to_string(v & 0xfff);
}

std::string vk_version(uint32_t v) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        char buf[32];
        if (odin_take_vk_version(v, buf, sizeof buf))
            return buf;
    }
    env::odin_only_note_fallback();
    const std::string cxx = vk_version_cxx(v);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_vk_version(v, cxx.c_str());
    return cxx;
}

bool odin_take_driver_version(uint32_t vendor, uint32_t v, bool windows, char* out, size_t cap);
void odin_compare_driver_version(uint32_t vendor, uint32_t v, bool windows, const char* cxx);

std::string driver_version_cxx(uint32_t vendorID, uint32_t v, bool windows) {
    if (vendorID == 0x10DE)
        return std::to_string(v >> 22) + "." + std::to_string((v >> 14) & 0xff) + "." +
               std::to_string((v >> 6) & 0xff) + "." + std::to_string(v & 0x3f);
    if (vendorID == 0x8086 && windows)
        return std::to_string(v >> 14) + "." + std::to_string(v & 0x3fff);

    return std::to_string(v >> 22) + "." + std::to_string((v >> 12) & 0x3ff) + "." + std::to_string(v & 0xfff);
}

std::string driver_version(uint32_t vendorID, uint32_t v, bool windows) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        char buf[64];
        if (odin_take_driver_version(vendorID, v, windows, buf, sizeof buf))
            return buf;
    }
    env::odin_only_note_fallback();
    const std::string cxx = driver_version_cxx(vendorID, v, windows);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_driver_version(vendorID, v, windows, cxx.c_str());
    return cxx;
}

bool odin_take_vulkan_gpu(const char* device, uint32_t vendor, uint32_t driver, uint32_t api, bool windows, char* out,
                          size_t cap);
void odin_compare_vulkan_gpu(const char* device, uint32_t vendor, uint32_t driver, uint32_t api, bool windows,
                             const char* cxx);

std::string vulkan_gpu_cxx(const char* deviceName, uint32_t vendorID, uint32_t driverVersion, uint32_t apiVersion,
                           bool windows) {
    return std::string(deviceName && *deviceName ? deviceName : "unknown GPU") + ", driver " +
           driver_version_cxx(vendorID, driverVersion, windows) + ", Vulkan " + vk_version_cxx(apiVersion);
}

std::string vulkan_gpu(const char* deviceName, uint32_t vendorID, uint32_t driverVersion, uint32_t apiVersion,
                       bool windows) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        char buf[512];
        if (odin_take_vulkan_gpu(deviceName, vendorID, driverVersion, apiVersion, windows, buf, sizeof buf))
            return buf;
    }
    env::odin_only_note_fallback();
    const std::string cxx = vulkan_gpu_cxx(deviceName, vendorID, driverVersion, apiVersion, windows);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_vulkan_gpu(deviceName, vendorID, driverVersion, apiVersion, windows, cxx.c_str());
    return cxx;
}

bool odin_take_windows_name(uint32_t major, uint32_t minor, uint32_t build, const char* display, uint32_t ubr, char* out,
                            size_t cap);
void odin_compare_windows_name(uint32_t major, uint32_t minor, uint32_t build, const char* display, uint32_t ubr,
                               const char* cxx);

std::string windows_name_cxx(uint32_t major, uint32_t minor, uint32_t build, const std::string& displayVersion,
                             uint32_t ubr) {
    std::string s;
    if (major == 10 && minor == 0)
        s = build >= 22000 ? "Windows 11" : "Windows 10";
    else
        s = "Windows " + std::to_string(major) + "." + std::to_string(minor);
    if (!displayVersion.empty()) s += " " + displayVersion;
    s += " (build " + std::to_string(build);
    if (ubr) s += "." + std::to_string(ubr);
    return s + ")";
}

std::string windows_name(uint32_t major, uint32_t minor, uint32_t build, const std::string& displayVersion,
                         uint32_t ubr) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        char buf[512];
        if (odin_take_windows_name(major, minor, build, displayVersion.c_str(), ubr, buf, sizeof buf))
            return buf;
    }
    env::odin_only_note_fallback();
    const std::string cxx = windows_name_cxx(major, minor, build, displayVersion, ubr);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_windows_name(major, minor, build, displayVersion.c_str(), ubr, cxx.c_str());
    return cxx;
}

bool odin_take_pretty_name(const char* text, size_t n, char* out, size_t cap);
void odin_compare_pretty_name(const char* text, size_t n, const char* cxx);

std::string os_release_pretty_name_cxx(const std::string& text) {
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(pos, end - pos);
        pos = end + 1;
        if (line.compare(0, 12, "PRETTY_NAME=") != 0) continue;
        std::string v = line.substr(12);
        while (!v.empty() && (v.back() == '\r' || v.back() == ' ')) v.pop_back();

        if (v.size() >= 2 && (v[0] == '"' || v[0] == '\'') && v.back() == v[0]) {
            const char q = v[0];
            std::string out;
            for (size_t i = 1; i + 1 < v.size(); i++) {
                if (q == '"' && v[i] == '\\' && i + 2 < v.size()) i++;
                out += v[i];
            }
            v = out;
        }
        return v;
    }
    return "";
}

std::string os_release_pretty_name(const std::string& text) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        char buf[4096];
        if (odin_take_pretty_name(text.data(), text.size(), buf, sizeof buf))
            return buf;
    }
    env::odin_only_note_fallback();
    const std::string cxx = os_release_pretty_name_cxx(text);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_pretty_name(text.data(), text.size(), cxx.c_str());
    return cxx;
}

#if defined(_WIN32)
static std::string reg_string(const wchar_t* name) {
    wchar_t buf[128];
    DWORD size = sizeof buf;
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", name, RRF_RT_REG_SZ,
                     nullptr, buf, &size) != ERROR_SUCCESS)
        return "";
    char out[128];
    const int n = WideCharToMultiByte(CP_UTF8, 0, buf, -1, out, sizeof out, nullptr, nullptr);
    return n > 0 ? std::string(out) : std::string();
}
static uint32_t reg_dword(const wchar_t* name) {
    DWORD v = 0, size = sizeof v;
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", name, RRF_RT_REG_DWORD,
                     nullptr, &v, &size) != ERROR_SUCCESS)
        return 0;
    return v;
}
#endif

std::string os_description() {
#if defined(_WIN32)

    OSVERSIONINFOW vi{};
    vi.dwOSVersionInfoSize = sizeof vi;
    using RtlGetVersionFn = LONG(WINAPI*)(OSVERSIONINFOW*);
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    auto rtl = ntdll ? reinterpret_cast<RtlGetVersionFn>(reinterpret_cast<void*>(GetProcAddress(ntdll, "RtlGetVersion")))
                     : nullptr;
    if (!rtl || rtl(&vi) != 0) return "Windows";
    std::string display = reg_string(L"DisplayVersion");
    if (display.empty()) display = reg_string(L"ReleaseId");
    return windows_name(vi.dwMajorVersion, vi.dwMinorVersion, vi.dwBuildNumber, display, reg_dword(L"UBR"));
#elif defined(__APPLE__)
    char ver[64] = "", build[64] = "";
    size_t n = sizeof ver;
    if (sysctlbyname("kern.osproductversion", ver, &n, nullptr, 0) != 0) ver[0] = 0;
    n = sizeof build;
    if (sysctlbyname("kern.osversion", build, &n, nullptr, 0) != 0) build[0] = 0;
    std::string s = std::string("macOS ") + (ver[0] ? ver : "(unknown version)");
    if (build[0]) s += std::string(" (") + build + ")";
    return s;
#elif defined(__ANDROID__)
    char release[PROP_VALUE_MAX] = "", sdk[PROP_VALUE_MAX] = "", maker[PROP_VALUE_MAX] = "", model[PROP_VALUE_MAX] = "";
    __system_property_get("ro.build.version.release", release);
    __system_property_get("ro.build.version.sdk", sdk);
    __system_property_get("ro.product.manufacturer", maker);
    __system_property_get("ro.product.model", model);
    std::string s = std::string("Android ") + (release[0] ? release : "(unknown version)");
    if (sdk[0]) s += std::string(" (API ") + sdk + ")";
    if (model[0]) s += std::string(", ") + (maker[0] ? std::string(maker) + " " : std::string()) + model;
    return s;
#else
    std::string name;
    for (const char* path : {"/etc/os-release", "/usr/lib/os-release"}) {
        if (FILE* f = fopen(path, "r")) {
            std::string text;
            char buf[4096];
            size_t n;
            while ((n = fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, n);
            fclose(f);
            name = os_release_pretty_name(text);
            if (!name.empty()) break;
        }
    }
    struct utsname u;
    const bool haveUname = uname(&u) == 0;
    if (name.empty()) name = haveUname ? u.sysname : "Linux";
    if (haveUname) name += std::string(", kernel ") + u.release;
    return name;
#endif
}

bool odin_take_vulkan_overrides(GetEnv env, char* out, size_t cap);
void odin_compare_vulkan_overrides(GetEnv env, const std::vector<std::string>& cxx);

std::vector<std::string> vulkan_overrides_cxx(GetEnv env) {
    std::vector<std::string> out;
    for (int i = 0; i < env::vulkan_cpu_path_count; ++i) {
        env::Var var = env::vulkan_cpu_paths[i];
        const char* name = var.name();
        const char* v = env(var);
        if (!v) out.push_back(std::string(name) + " unset");
        else if (strcmp(v, "1") != 0) out.push_back(std::string(name) + "=" + v);
    }

    for (env::Var var : {env::VK_LAZY_DRAW_DONE, env::VK_ASYNC_PRESENT}) {
        const char* name = var.name();
        const char* v = env(var);
        if (v && atoi(v) == 0) out.push_back(std::string(name) + "=" + v);
    }
    return out;
}

std::vector<std::string> split_override_lines(const char* text) {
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

std::vector<std::string> vulkan_overrides(GetEnv env) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        char buf[4096];
        if (odin_take_vulkan_overrides(env, buf, sizeof buf))
            return split_override_lines(buf);
    }
    env::odin_only_note_fallback();
    const std::vector<std::string> cxx = vulkan_overrides_cxx(env);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_vulkan_overrides(env, cxx);
    return cxx;
}

bool odin_take_format(const Info& in, char* out, size_t cap);
void odin_compare_format(const Info& in, const char* cxx);

std::string format_cxx(const Info& in) {
    std::string s = std::string(app_title::kName) + " " + in.version + " (" + in.commit + "), " + in.os;
    if (!in.gpu.empty()) s += ", " + in.gpu;
    char scale[32];
    snprintf(scale, sizeof scale, "%.1fx", in.scale);
    s += "\nperformance report: renderer " + in.renderer + ", host " + in.host + ", " + in.fps + ", internal scale " +
         scale;
    if (in.bufferCache >= 0) s += in.bufferCache ? ", buffer cache on" : ", buffer cache off";
    if (!in.gyro.empty()) s += ", gyro " + in.gyro;
    for (size_t i = 0; i < in.overrides.size(); i++) s += (i ? ", " : "; overrides: ") + in.overrides[i];
    return s + "\n";
}

std::string format(const Info& in) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        char buf[4096];
        if (odin_take_format(in, buf, sizeof buf))
            return buf;
    }
    env::odin_only_note_fallback();
    const std::string cxx = format_cxx(in);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_format(in, cxx.c_str());
    return cxx;
}

}
