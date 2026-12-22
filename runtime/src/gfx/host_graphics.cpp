#include "gfx/host_graphics.h"

#include "gfx/hdr.h"
#ifdef NSMBU_HAS_VULKAN
#include "gfx/vulkan/device_choice.h"
#include "gfx/vulkan/settings.h"
#endif
#ifdef __ANDROID__
#include "gfx/vulkan/android_driver.h"
#endif

namespace host_graphics {
namespace {

#ifndef NSMBU_HAS_VULKAN
int g_present = kPresentFifo;
#endif

}

bool present_compiled() {
#ifdef NSMBU_HAS_VULKAN
    return true;
#else
    return false;
#endif
}

int present_mode() {
#ifdef NSMBU_HAS_VULKAN
    return gfxvk::present_mode();
#else
    return g_present;
#endif
}

void set_present_mode(int mode) {
#ifdef NSMBU_HAS_VULKAN
    gfxvk::set_present_mode(mode);
#else
    g_present = mode >= 0 && mode < kPresentModes ? mode : kPresentFifo;
#endif
}

bool present_mode_from_env() {
#ifdef NSMBU_HAS_VULKAN
    return gfxvk::present_mode_from_env();
#else
    return false;
#endif
}

bool present_mode_offered(int mode) {
#ifdef NSMBU_HAS_VULKAN
    return gfxvk::present_mode_offered(mode);
#else
    return mode == kPresentFifo;
#endif
}

int present_mode_from_name(const std::string& name) {
    if (name == "mailbox") return kPresentMailbox;
    if (name == "immediate") return kPresentImmediate;
    return kPresentFifo;
}

const char* gpu_kind_name(int kind) {
    switch (kind) {
    case kGpuIntegrated: return "integrated";
    case kGpuDiscrete: return "dedicated";
    case kGpuVirtual: return "virtual";
    case kGpuCpu: return "CPU";
    default: return "other";
    }
}

std::vector<Gpu> gpus() {
    std::vector<Gpu> out;
#ifdef NSMBU_HAS_VULKAN
    for (const auto& gpu : gfxvk::device_inventory) {
        Gpu row;
        row.name = gpu.name;
        row.identity = gpu.identity;
        row.unavailable = gpu.unavailable;
        row.kind = gpu.kind;
        out.push_back(std::move(row));
    }
#endif
    return out;
}

std::string gpu_setting() {
#ifdef NSMBU_HAS_VULKAN
    return gfxvk::device_setting();
#else
    return {};
#endif
}

void set_gpu_setting(const std::string& identity) {
#ifdef NSMBU_HAS_VULKAN
    gfxvk::set_device_setting(identity);
#else
    (void)identity;
#endif
}

std::string active_gpu_name() {
#ifdef NSMBU_HAS_VULKAN
    return gfxvk::active_gpu_name;
#else
    return {};
#endif
}

std::string gpu_fallback() {
#ifdef NSMBU_HAS_VULKAN
    return gfxvk::gpu_fallback;
#else
    return {};
#endif
}

bool gpu_restart_pending() {
#ifdef NSMBU_HAS_VULKAN
    bool have_discrete = false, have_integrated = false;
    for (const auto& gpu : gfxvk::device_inventory) {
        if (!gpu.usable()) continue;
        if (gpu.kind == gfxvk::kGpuDiscrete) have_discrete = true;
        if (gpu.kind == gfxvk::kGpuIntegrated) have_integrated = true;
    }
    return gfxvk::gpu_restart_pending(gfxvk::device_setting(), gfxvk::active_gpu_identity, gfxvk::active_gpu_kind,
                                      have_discrete, have_integrated);
#else
    return false;
#endif
}

HdrView hdr() {
    HdrView view;
#ifdef NSMBU_HDR_OUTPUT
    view.feature = true;
    view.enabled = ::hdr::enabled.load();
    view.wayland_restart = ::hdr::waylandAfterRestart.load();
    view.fell_back = ::hdr::fellBackToSdr.load();
    view.chosen = view.enabled || (view.wayland_restart && view.fell_back);
    view.display_enabled = ::hdr::displayEnabled.load();
    view.format_supported = ::hdr::formatSupported.load();
    view.windows_host = ::hdr::kWindowsHost;
    view.selectable = view.wayland_restart || ::hdr::selectable(view.windows_host, view.display_enabled, view.format_supported);
    switch (::hdr::availability_note(view.display_enabled, view.format_supported)) {
    case ::hdr::Note::NoFormat: view.note = HdrNote::NoFormat; break;
    case ::hdr::Note::DisplayOff: view.note = HdrNote::DisplayOff; break;
    case ::hdr::Note::None: view.note = HdrNote::None; break;
    }
    view.format = ::hdr::format.load();
    view.pq_output = ::hdr::pqOutput.load();
    view.sdr_curve = ::hdr::sdrCurve.load();
    view.paper_white = ::hdr::paperWhite.load();
    view.peak_auto = ::hdr::peakAuto.load();
    view.peak = ::hdr::peak.load();
    view.automatic_peak = ::hdr::parameters().peak;
    view.automatic_peak_valid = ::hdr::valid_automatic_peak(view.paper_white, ::hdr::headroom.load());
    view.exposure = ::hdr::exposure.load();
    view.highlights = ::hdr::highlights.load();
    view.menu_white = ::hdr::menuWhite.load();
#endif
    return view;
}

std::string driver_active_name() {
#ifdef __ANDROID__
    return gfxvk::drivers::active_name();
#else
    return {};
#endif
}

std::string driver_selection() {
#ifdef __ANDROID__
    return gfxvk::drivers::selection();
#else
    return {};
#endif
}

std::vector<DriverRow> drivers() {
    std::vector<DriverRow> out;
#ifdef __ANDROID__
    for (const auto& driver : gfxvk::drivers::installed()) {
        DriverRow row;
        row.id = driver.id;
        row.name = driver.name;
        row.version = driver.version;
        out.push_back(std::move(row));
    }
#endif
    return out;
}

std::string driver_message() {
#ifdef __ANDROID__
    return gfxvk::drivers::message();
#else
    return {};
#endif
}

void driver_select(const std::string& id) {
#ifdef __ANDROID__
    gfxvk::drivers::select(id);
#else
    (void)id;
#endif
}

void driver_remove(const std::string& id) {
#ifdef __ANDROID__
    gfxvk::drivers::remove(id);
#else
    (void)id;
#endif
}

void driver_request_install() {
#ifdef __ANDROID__
    gfxvk::drivers::request_install();
#endif
}

}
