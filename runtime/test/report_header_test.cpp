

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "core/build_info.h"
#include "core/env.h"
#include "crash/report_header.h"

using namespace reporthdr;

static std::vector<std::string> logs;
void log_msg(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    logs.push_back(buf);
    fprintf(stderr, "%s\n", buf);
}

static int failures = 0;
static void expect(const std::string& got, const std::string& want, const char* what) {
    if (got != want) {
        fprintf(stderr, "FAIL %s:\n  got  \"%s\"\n  want \"%s\"\n", what, got.c_str(), want.c_str());
        failures++;
    }
}

static uint32_t vk(uint32_t major, uint32_t minor, uint32_t patch) { return (major << 22) | (minor << 12) | patch; }

static std::map<std::string, std::string> g_env;
static const char* fake_env(const env::Var& var) {
    auto it = g_env.find((var).name());
    return it == g_env.end() ? nullptr : it->second.c_str();
}

static void default_env() {
    g_env.clear();
    for (int i = 0; i < env::vulkan_cpu_path_count; ++i) g_env[(env::vulkan_cpu_paths[i]).name()] = "1";
}
static std::string joined(const std::vector<std::string>& v) {
    std::string s;
    for (auto& x : v) s += (s.empty() ? "" : "|") + x;
    return s;
}

int main() {
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());

    expect(vk_version(vk(1, 3, 287)), "1.3.287", "apiVersion 1.3.287");
    expect(vk_version(vk(1, 2, 0)), "1.2.0", "apiVersion 1.2.0");

    expect(driver_version(0x10DE, (560u << 22) | (94u << 14), true), "560.94.0.0", "NVIDIA Windows");
    expect(driver_version(0x10DE, (550u << 22) | (120u << 14), false), "550.120.0.0", "NVIDIA Linux");
    expect(driver_version(0x10DE, (535u << 22) | (183u << 14) | (1u << 6) | 2u, false), "535.183.1.2", "NVIDIA all fields");

    expect(driver_version(0x1002, vk(2, 0, 302), true), "2.0.302", "AMD Windows");
    expect(driver_version(0x1002, vk(24, 0, 5), false), "24.0.5", "AMD RADV (Mesa 24.0.5)");

    expect(driver_version(0x8086, (101u << 14) | 5762u, true), "101.5762", "Intel Windows");
    expect(driver_version(0x8086, vk(24, 2, 8), false), "24.2.8", "Intel Linux (Mesa)");

    expect(driver_version(0x5143, vk(512, 762, 12), false), "512.762.12", "Qualcomm");
    expect(driver_version(0x106B, vk(0, 2, 2019), false), "0.2.2019", "Apple (MoltenVK)");
    expect(vulkan_gpu("AMD Radeon RX 6700 XT", 0x1002, vk(2, 0, 302), vk(1, 3, 287), true),
           "AMD Radeon RX 6700 XT, driver 2.0.302, Vulkan 1.3.287", "Vulkan GPU line");
    expect(vulkan_gpu("", 0x10DE, (560u << 22) | (94u << 14), vk(1, 3, 280), true),
           "unknown GPU, driver 560.94.0.0, Vulkan 1.3.280", "Vulkan GPU without a name");

    expect(windows_name(10, 0, 22631, "23H2", 4317), "Windows 11 23H2 (build 22631.4317)", "Windows 11");
    expect(windows_name(10, 0, 19045, "22H2", 0), "Windows 10 22H2 (build 19045)", "Windows 10");
    expect(windows_name(10, 0, 18363, "1909", 1), "Windows 10 1909 (build 18363.1)", "Windows 10 (ReleaseId)");
    expect(windows_name(6, 1, 7601, "", 0), "Windows 6.1 (build 7601)", "Windows 7");
    expect(os_release_pretty_name("NAME=\"Ubuntu\"\nPRETTY_NAME=\"Ubuntu 24.04.1 LTS\"\nID=ubuntu\n"), "Ubuntu 24.04.1 LTS",
           "os-release, double quotes");
    expect(os_release_pretty_name("ID=arch\nPRETTY_NAME='Arch Linux'\n"), "Arch Linux", "os-release, single quotes");
    expect(os_release_pretty_name("PRETTY_NAME=Gentoo\r\n"), "Gentoo", "os-release, unquoted, CRLF");
    expect(os_release_pretty_name("PRETTY_NAME=\"say \\\"hi\\\"\"\n"), "say \"hi\"", "os-release, escapes");
    expect(os_release_pretty_name("NAME=Foo\n"), "", "os-release without PRETTY_NAME");

    default_env();
    expect(joined(vulkan_overrides(fake_env)), "", "defaults: no overrides");
    g_env[env::VK_LAZY_DRAW_DONE.name()] = "1";
    g_env[env::VK_ASYNC_PRESENT.name()] = "2";
    expect(joined(vulkan_overrides(fake_env)), "", "explicit defaults: no overrides");
    g_env[env::VK_REUSE_VERTEX_SNAPSHOTS.name()] = "0";
    g_env[env::VK_SAMPLER_MEMO.name()] = "yes";
    g_env.erase(env::VK_FETCH_MEMO.name());
    g_env[env::VK_LAZY_DRAW_DONE.name()] = "0";
    g_env[env::VK_ASYNC_PRESENT.name()] = "off";
    expect(joined(vulkan_overrides(fake_env)),
           "NSMBU_VK_FETCH_MEMO unset|NSMBU_VK_SAMPLER_MEMO=yes|NSMBU_VK_REUSE_VERTEX_SNAPSHOTS=0|"
           "NSMBU_VK_LAZY_DRAW_DONE=0|NSMBU_VK_ASYNC_PRESENT=off",
           "overrides in list order");

    default_env();
    for (int i = 0; i < env::vulkan_cpu_path_count; ++i) g_env[(env::vulkan_cpu_paths[i]).name()] = "0";
    expect(std::to_string(vulkan_overrides(fake_env).size()), "15", "all 15 CPU paths off");

    Info in;
    in.version = "v0.2.5";
    in.commit = "2ff030c";
    in.os = "Windows 11 23H2 (build 22631.4317)";
    in.gpu = "AMD Radeon RX 6700 XT, driver 2.0.302, Vulkan 1.3.287";
    in.renderer = "Vulkan";
    in.host = "SDL";
    in.fps = "60 fps interpolation";
    in.scale = 2.0f;
    in.bufferCache = 0;
    in.overrides = {"NSMBU_VK_REUSE_VERTEX_SNAPSHOTS=0"};
    expect(format(in),
           "New Super Mario Bros. U v0.2.5 (2ff030c), Windows 11 23H2 (build 22631.4317), AMD Radeon RX 6700 XT, driver 2.0.302, "
           "Vulkan 1.3.287\n"
           "performance report: renderer Vulkan, host SDL, 60 fps interpolation, internal scale 2.0x, buffer cache off; "
           "overrides: NSMBU_VK_REUSE_VERTEX_SNAPSHOTS=0\n",
           "Vulkan header");
    in.overrides.push_back("NSMBU_VK_ASYNC_PRESENT=0");
    in.gyro = "controller";
    in.bufferCache = 1;
    expect(format(in).substr(format(in).find('\n') + 1),
           "performance report: renderer Vulkan, host SDL, 60 fps interpolation, internal scale 2.0x, buffer cache on, "
           "gyro controller; overrides: NSMBU_VK_REUSE_VERTEX_SNAPSHOTS=0, NSMBU_VK_ASYNC_PRESENT=0\n",
           "Vulkan header with gyro and two overrides");
    Info m;
    m.version = "v0.2.5+3";
    m.commit = "abcdef0-dirty";
    m.os = "macOS 15.6.1 (24G90)";
    m.gpu = "Apple M3 Max";
    m.renderer = "Metal";
    m.host = "AppKit";
    m.fps = "30 fps";
    m.scale = 1.5f;
    expect(format(m),
           "New Super Mario Bros. U v0.2.5+3 (abcdef0-dirty), macOS 15.6.1 (24G90), Apple M3 Max\n"
           "performance report: renderer Metal, host AppKit, 30 fps, internal scale 1.5x\n",
           "Metal header");
    m.gpu.clear();
    expect(format(m).substr(0, format(m).find('\n')), "New Super Mario Bros. U v0.2.5+3 (abcdef0-dirty), macOS 15.6.1 (24G90)",
           "header before the renderer started");

    expect(std::to_string(build::version()[0] != 0 && build::commit()[0] != 0), "1", "build info present");
    const std::string os = os_description();
    expect(std::to_string(!os.empty()), "1", "OS description present");
    Info here = in;
    here.version = build::version();
    here.commit = build::commit();
    here.os = os;
    printf("%s", format(here).c_str());

    const uint32_t samples[][3] = {
        {0x10DE, (560u << 22) | (94u << 14), 1},
        {0x10DE, (550u << 22) | (120u << 14), 0},
        {0x10DE, (535u << 22) | (183u << 14) | (1u << 6) | 2u, 0},
        {0x1002, vk(2, 0, 302), 1},
        {0x1002, vk(24, 0, 5), 0},
        {0x8086, (101u << 14) | 5762u, 1},
        {0x8086, vk(24, 2, 8), 0},
        {0x5143, vk(512, 762, 12), 0},
        {0x106B, vk(0, 2, 2019), 0},
    };
    std::string saved[9];
    for (int i = 0; i < 9; i++)
        saved[i] = driver_version(samples[i][0], samples[i][1], samples[i][2] != 0);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int i = 0; i < 9; i++)
        expect(driver_version(samples[i][0], samples[i][1], samples[i][2] != 0), saved[i], "odin driver_version");
    if (!logs.empty())
        failures++;
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    expect(driver_version(0x10DE, (560u << 22) | (94u << 14), true), "560.94.0.0", "odin only driver_version");
#if NSMBU_HAS_ODIN
    if (logs.empty() || env::odin_only_fallback_count() != 0)
        failures++;
    for (const std::string& line : logs)
        if (line.compare(0, 12, "[odin] ONLY ") != 0)
            failures++;
#else
    if (!logs.empty())
        failures++;
#endif
    unsetenv(env::ODIN_ONLY.name());

    const char* pretty[] = {
        "NAME=\"Ubuntu\"\nPRETTY_NAME=\"Ubuntu 24.04.1 LTS\"\nID=ubuntu\n",
        "ID=arch\nPRETTY_NAME='Arch Linux'\n",
        "PRETTY_NAME=Gentoo\r\n",
        "PRETTY_NAME=\"say \\\"hi\\\"\"\n",
        "NAME=Foo\n",
    };
    std::string pretty_saved[5];
    for (int i = 0; i < 5; i++)
        pretty_saved[i] = os_release_pretty_name(pretty[i]);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int i = 0; i < 5; i++)
        expect(os_release_pretty_name(pretty[i]), pretty_saved[i], "odin pretty name");
    if (!logs.empty())
        failures++;
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    expect(os_release_pretty_name(pretty[0]), "Ubuntu 24.04.1 LTS", "odin only pretty name");
#if NSMBU_HAS_ODIN
    if (logs.empty() || env::odin_only_fallback_count() != 0)
        failures++;
    for (const std::string& line : logs)
        if (line.compare(0, 12, "[odin] ONLY ") != 0)
            failures++;
#else
    if (!logs.empty())
        failures++;
#endif
    unsetenv(env::ODIN_ONLY.name());
    struct Win {
        uint32_t major, minor, build, ubr;
        const char* display;
        const char* want;
    };
    const Win wins[] = {
        {10, 0, 22631, 4317, "23H2", "Windows 11 23H2 (build 22631.4317)"},
        {10, 0, 19045, 0, "22H2", "Windows 10 22H2 (build 19045)"},
        {10, 0, 18363, 1, "1909", "Windows 10 1909 (build 18363.1)"},
        {6, 1, 7601, 0, "", "Windows 6.1 (build 7601)"},
    };
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (const Win& w : wins)
        expect(windows_name(w.major, w.minor, w.build, w.display, w.ubr), w.want, "odin windows_name");
    if (!logs.empty())
        failures++;
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    expect(windows_name(10, 0, 22631, "23H2", 4317), "Windows 11 23H2 (build 22631.4317)", "odin only windows_name");
#if NSMBU_HAS_ODIN
    if (logs.empty() || env::odin_only_fallback_count() != 0)
        failures++;
    for (const std::string& line : logs)
        if (line.compare(0, 12, "[odin] ONLY ") != 0)
            failures++;
#else
    if (!logs.empty())
        failures++;
#endif
    unsetenv(env::ODIN_ONLY.name());

    const char* amd = "AMD Radeon RX 6700 XT";
    const uint32_t amd_driver = vk(2, 0, 302);
    const uint32_t amd_api = vk(1, 3, 287);
    const uint32_t nv_driver = (560u << 22) | (94u << 14);
    const uint32_t nv_api = vk(1, 3, 280);
    const std::string amd_line = vulkan_gpu(amd, 0x1002, amd_driver, amd_api, true);
    const std::string nv_line = vulkan_gpu("", 0x10DE, nv_driver, nv_api, true);
    const std::string nil_line = vulkan_gpu(nullptr, 0x10DE, nv_driver, nv_api, true);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    expect(vulkan_gpu(amd, 0x1002, amd_driver, amd_api, true), amd_line, "odin vulkan_gpu");
    expect(vulkan_gpu("", 0x10DE, nv_driver, nv_api, true), nv_line, "odin vulkan_gpu empty");
    expect(vulkan_gpu(nullptr, 0x10DE, nv_driver, nv_api, true), nil_line, "odin vulkan_gpu nil");
    if (!logs.empty())
        failures++;
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    expect(vulkan_gpu(amd, 0x1002, amd_driver, amd_api, true),
           "AMD Radeon RX 6700 XT, driver 2.0.302, Vulkan 1.3.287", "odin only vulkan_gpu");
#if NSMBU_HAS_ODIN
    if (logs.empty() || env::odin_only_fallback_count() != 0)
        failures++;
    for (const std::string& line : logs)
        if (line.compare(0, 12, "[odin] ONLY ") != 0)
            failures++;
#else
    if (!logs.empty())
        failures++;
#endif
    unsetenv(env::ODIN_ONLY.name());

    default_env();
    const std::string none = joined(vulkan_overrides(fake_env));
    g_env[env::VK_REUSE_VERTEX_SNAPSHOTS.name()] = "0";
    g_env[env::VK_SAMPLER_MEMO.name()] = "yes";
    g_env.erase(env::VK_FETCH_MEMO.name());
    g_env[env::VK_LAZY_DRAW_DONE.name()] = "0";
    g_env[env::VK_ASYNC_PRESENT.name()] = "off";
    const std::string mixed = joined(vulkan_overrides(fake_env));
    default_env();
    for (int i = 0; i < env::vulkan_cpu_path_count; ++i)
        g_env[(env::vulkan_cpu_paths[i]).name()] = "0";
    const std::string all_off = joined(vulkan_overrides(fake_env));
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    default_env();
    expect(joined(vulkan_overrides(fake_env)), none, "odin overrides none");
    g_env[env::VK_REUSE_VERTEX_SNAPSHOTS.name()] = "0";
    g_env[env::VK_SAMPLER_MEMO.name()] = "yes";
    g_env.erase(env::VK_FETCH_MEMO.name());
    g_env[env::VK_LAZY_DRAW_DONE.name()] = "0";
    g_env[env::VK_ASYNC_PRESENT.name()] = "off";
    expect(joined(vulkan_overrides(fake_env)), mixed, "odin overrides mixed");
    default_env();
    for (int i = 0; i < env::vulkan_cpu_path_count; ++i)
        g_env[(env::vulkan_cpu_paths[i]).name()] = "0";
    expect(joined(vulkan_overrides(fake_env)), all_off, "odin overrides all off");
    if (!logs.empty())
        failures++;
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    expect(joined(vulkan_overrides(fake_env)), all_off, "odin only overrides");
#if NSMBU_HAS_ODIN
    if (logs.empty() || env::odin_only_fallback_count() != 0)
        failures++;
    for (const std::string& line : logs)
        if (line.compare(0, 12, "[odin] ONLY ") != 0)
            failures++;
#else
    if (!logs.empty())
        failures++;
#endif
    unsetenv(env::ODIN_ONLY.name());

    Info vulkan;
    vulkan.version = "v0.2.5";
    vulkan.commit = "2ff030c";
    vulkan.os = "Windows 11 23H2 (build 22631.4317)";
    vulkan.gpu = "AMD Radeon RX 6700 XT, driver 2.0.302, Vulkan 1.3.287";
    vulkan.renderer = "Vulkan";
    vulkan.host = "SDL";
    vulkan.fps = "60 fps interpolation";
    vulkan.scale = 2.0f;
    vulkan.bufferCache = 0;
    vulkan.overrides = {"NSMBU_VK_REUSE_VERTEX_SNAPSHOTS=0"};
    const std::string one = format(vulkan);
    vulkan.overrides.push_back("NSMBU_VK_ASYNC_PRESENT=0");
    vulkan.gyro = "controller";
    vulkan.bufferCache = 1;
    const std::string two = format(vulkan);
    Info metal;
    metal.version = "v0.2.5+3";
    metal.commit = "abcdef0-dirty";
    metal.os = "macOS 15.6.1 (24G90)";
    metal.gpu = "Apple M3 Max";
    metal.renderer = "Metal";
    metal.host = "AppKit";
    metal.fps = "30 fps";
    metal.scale = 1.5f;
    const std::string metal_line = format(metal);
    metal.gpu.clear();
    const std::string bare = format(metal);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    vulkan.overrides = {"NSMBU_VK_REUSE_VERTEX_SNAPSHOTS=0"};
    vulkan.gyro.clear();
    vulkan.bufferCache = 0;
    expect(format(vulkan), one, "odin format one");
    vulkan.overrides.push_back("NSMBU_VK_ASYNC_PRESENT=0");
    vulkan.gyro = "controller";
    vulkan.bufferCache = 1;
    expect(format(vulkan), two, "odin format two");
    metal.gpu = "Apple M3 Max";
    expect(format(metal), metal_line, "odin format metal");
    metal.gpu.clear();
    expect(format(metal), bare, "odin format bare");
    if (!logs.empty())
        failures++;
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    expect(format(metal), bare, "odin only format");
#if NSMBU_HAS_ODIN
    if (logs.empty() || env::odin_only_fallback_count() != 0)
        failures++;
    for (const std::string& line : logs)
        if (line.compare(0, 12, "[odin] ONLY ") != 0)
            failures++;
#else
    if (!logs.empty())
        failures++;
#endif
    unsetenv(env::ODIN_ONLY.name());

    const uint32_t apis[] = {vk(1, 3, 287), vk(1, 2, 0), 0xFFFFFFFFu};
    std::string api_saved[3];
    for (int i = 0; i < 3; i++)
        api_saved[i] = vk_version(apis[i]);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int i = 0; i < 3; i++)
        expect(vk_version(apis[i]), api_saved[i], "odin vk_version");
    if (!logs.empty())
        failures++;
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    expect(vk_version(vk(1, 3, 287)), "1.3.287", "odin only vk_version");
#if NSMBU_HAS_ODIN
    if (logs.empty() || env::odin_only_fallback_count() != 0)
        failures++;
    for (const std::string& line : logs)
        if (line.compare(0, 12, "[odin] ONLY ") != 0)
            failures++;
#else
    if (!logs.empty())
        failures++;
#endif
    unsetenv(env::ODIN_ONLY.name());

    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("report_header: all checks passed\n");
    return 0;
}
