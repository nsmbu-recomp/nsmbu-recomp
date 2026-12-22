#pragma once

#include <string>
#include <vector>

namespace host_graphics {

enum PresentMode { kPresentFifo, kPresentMailbox, kPresentImmediate, kPresentModes };

bool present_compiled();
int present_mode();
void set_present_mode(int mode);
bool present_mode_from_env();
bool present_mode_offered(int mode);
int present_mode_from_name(const std::string& name);

enum GpuClass {
    kGpuOther = 0,
    kGpuIntegrated = 1,
    kGpuDiscrete = 2,
    kGpuVirtual = 3,
    kGpuCpu = 4,
};

struct Gpu {
    std::string name;
    std::string identity;
    std::string unavailable;
    int kind = kGpuOther;
    bool usable() const { return unavailable.empty(); }
};

const char* gpu_kind_name(int kind);
std::vector<Gpu> gpus();
std::string gpu_setting();
void set_gpu_setting(const std::string& identity);
std::string active_gpu_name();
std::string gpu_fallback();
bool gpu_restart_pending();

enum class HdrNote { None, NoFormat, DisplayOff };

struct HdrView {
    bool feature = false;
    bool enabled = false;
    bool chosen = false;
    bool selectable = false;
    bool wayland_restart = false;
    bool fell_back = false;
    bool display_enabled = false;
    bool format_supported = false;
    bool windows_host = false;
    HdrNote note = HdrNote::None;
    int format = 0;
    bool pq_output = false;
    int sdr_curve = 0;
    float paper_white = 240;
    bool peak_auto = true;
    float peak = 1025;
    float automatic_peak = 1025;
    bool automatic_peak_valid = false;
    float exposure = 0;
    float highlights = 0;
    float menu_white = 160;
};

HdrView hdr();

struct DriverRow {
    std::string id;
    std::string name;
    std::string version;
};

std::string driver_active_name();
std::string driver_selection();
std::vector<DriverRow> drivers();
std::string driver_message();
void driver_select(const std::string& id);
void driver_remove(const std::string& id);
void driver_request_install();

}
