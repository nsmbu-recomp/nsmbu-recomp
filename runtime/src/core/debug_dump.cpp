#include "core/debug_dump.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "core/build_info.h"
#include "core/runtime.h"
#include "crash/report_header.h"
#include "gfx/renderer.h"
#include "gfx/screenshot.h"
#include "hooks/cheats.h"
#include "hooks/interp.h"
#include "hooks/map_menu_settings.h"
#include "mods/sdk/nsmbu.h"
#include "overlay/overlay.h"
#include "platform/host.h"

#include <guest_addr.h>

#ifndef _WIN32
#include <unistd.h>
#else
#include <windows.h>
#endif

namespace debug_dump {
namespace {

std::atomic<bool> g_pending{false};

void line(std::ostringstream& out, const char* key, const std::string& value) {
    out << key << ": " << value << '\n';
}

void line(std::ostringstream& out, const char* key, bool known, bool value) {
    if (!known) return;
    out << key << ": " << (value ? "true" : "false") << '\n';
}

void line(std::ostringstream& out, const char* key, bool known, int value) {
    if (!known) return;
    out << key << ": " << value << '\n';
}

void line(std::ostringstream& out, const char* key, bool known, float value) {
    if (!known) return;
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.3f", value);
    out << key << ": " << buf << '\n';
}

std::string utc_now() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[64];
    std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}

std::string abs_cwd_file(const char* name) {
    std::error_code ec;
    const auto path = std::filesystem::absolute(name, ec);
    if (ec) return name;
    return path.string();
}

const char* power_name(int mode) {
    switch (mode) {
    case 0: return "small";
    case 1: return "normal";
    case 2: return "fire";
    case 3: return "mini";
    case 4: return "propeller";
    case 5: return "penguin";
    case 6: return "ice";
    case 7: return "squirrel";
    case 8: return "p-squirrel";
    default: return "";
    }
}

std::string build_text() {
    std::ostringstream out;
    out << "# NSMBU debug dump\n";
    out << "# Hand this file to an agent with a short note about what went wrong.\n";
    out << "# Press L in a game window to refresh it.\n\n";

    line(out, "time_utc", utc_now());
    line(out, "host_version", build::version());
    line(out, "host_commit", build::commit());
    line(out, "os", reporthdr::os_description());
    line(out, "game_label", g_guest_build_label);
    line(out, "game_name", g_guest_build_name);
    line(out, "title_id", g_guest_build_title_id);
    line(out, "title_version", true, g_guest_build_title_version);
    out << "frame: " << render::frame_count() << '\n';
    out << "step: " << interp::logic_steps() << '\n';
#ifndef _WIN32
    out << "pid: " << getpid() << '\n';
#else
    out << "pid: " << GetCurrentProcessId() << '\n';
#endif
    out << "interp_mode: " << (interp::mode_name() ? interp::mode_name() : "") << '\n';
    out << "interp_fps: " << interp::fps() << '\n';
    out << "output_fps: " << interp::output_fps() << '\n';
    out << '\n';

    out << "## Scene\n";
    mods::scene::SceneReport scene;
    mods::scene::scene_report(scene);
    if (!scene.scene.empty()) line(out, "scene", scene.scene);
    if (!scene.pack.empty()) line(out, "pack", scene.pack);
    if (!scene.entering.empty()) line(out, "entering", scene.entering);
    line(out, "map", scene.map_known, scene.map);
    line(out, "course", scene.course_known, scene.course);
    line(out, "area_task", scene.area_known, scene.area);
    if (scene.course_file_known) {
        char file[32];
        std::snprintf(file, sizeof file, "%d (course%d.bin)", scene.course_file, scene.course_file);
        line(out, "course_file", file);
    }
    line(out, "entrance", scene.entrance_known, scene.entrance);
    line(out, "area_no", scene.area_no_known, scene.area_no);
    line(out, "file_slot", scene.file_known, scene.file);
    line(out, "checkpoint", scene.cp_known, scene.cp);
    line(out, "world", scene.world_known, scene.world);
    line(out, "node", scene.node_known, scene.node);
    if (!scene.node_name.empty()) line(out, "node_name", scene.node_name);
    line(out, "node_x", scene.node_pos_known, scene.node_x);
    line(out, "node_y", scene.node_pos_known, scene.node_y);
    line(out, "map_x", scene.map_player_known, scene.map_x);
    line(out, "map_y", scene.map_player_known, scene.map_y);
    line(out, "map_lock", scene.map_lock_known, scene.map_lock);
    line(out, "map_title", scene.map_title_known, scene.map_title);
    line(out, "map_players", scene.map_players_known, scene.map_players);
    if (scene.banner_known) {
        char digits[32];
        std::snprintf(digits, sizeof digits, "%u %u %u", scene.banner[0], scene.banner[1], scene.banner[2]);
        line(out, "banner", digits);
    }
    out << '\n';

    out << "## Player\n";
    interp::PlayerSnapshot snap;
    if (interp::player_snapshot(snap, 0)) {
        line(out, "x", true, snap.x);
        line(out, "y", true, snap.y);
        line(out, "z", true, snap.z);
        line(out, "lives", true, snap.lives);
        line(out, "coins", true, snap.coins);
        line(out, "course_coins", true, snap.course_coins);
        line(out, "power", true, snap.mode);
        const char* name = power_name(snap.mode);
        if (name[0]) line(out, "power_name", name);
    } else {
        out << "player: none\n";
    }
    out << '\n';

    out << "## Cheats\n";
    line(out, "cheats_enabled", true, cheats::enabled());
    line(out, "noclip", true, cheats::noclip());
    line(out, "super_star", true, cheats::super_star());
    line(out, "infinite_lives", true, cheats::infinite_lives());
    line(out, "infinite_time", true, cheats::infinite_time());
    line(out, "rapid_fire", true, cheats::rapid_fire());
    out << '\n';

    out << "## UI\n";
    line(out, "settings_overlay", true, overlay::is_open());
    if (const char* tab = overlay::settings_tab(); tab && tab[0]) line(out, "settings_tab", tab);
    map_menu::MenuProbe menu;
    map_menu::probe(menu);
    line(out, "menu_open", true, menu.open);
    if (menu.open) line(out, "menu_cursor", true, menu.cursor);
    for (int i = 0; i < menu.count; i++) {
        const map_menu::ButtonProbe& b = menu.buttons[i];
        out << "button[" << b.index << "]: name=" << b.name << " selected=" << (b.selected ? "true" : "false");
        if (b.rect)
            out << " rect=(" << b.x0 << "," << b.y0 << ")-(" << b.x1 << "," << b.y1 << ")";
        out << '\n';
    }
    out << '\n';

    out << "## Actors (nearest 32)\n";
    mods::scene::ActorProbe probe;
    std::string err;
    if (mods::scene::probe_actors(32, 0.f, probe, err)) {
        if (probe.power_known) {
            line(out, "power", true, probe.power);
            if (probe.power_name[0]) line(out, "power_name", probe.power_name);
        }
        for (int i = 0; i < probe.count; i++) {
            const mods::scene::ActorRow& a = probe.rows[i];
            char buf[192];
            std::snprintf(buf, sizeof buf,
                          "actor[%d]: profile=%u pos=(%.1f,%.1f,%.1f) vel=(%.1f,%.1f,%.1f)", i, a.profile, a.x, a.y,
                          a.z, a.vx, a.vy, a.vz);
            out << buf << '\n';
        }
        if (probe.count == 0) out << "actors: none\n";
    } else {
        out << "actors: " << (err.empty() ? "unavailable" : err) << '\n';
    }
    out << '\n';

    out << "## Recent log\n";
    std::vector<std::string> lines;
    log_ring_copy(lines);
    const size_t start = lines.size() > 80 ? lines.size() - 80 : 0;
    for (size_t i = start; i < lines.size(); i++) out << lines[i] << '\n';
    if (lines.empty()) out << "(empty)\n";

    return out.str();
}

bool write_file(const std::string& path, const std::string& text) {
    std::error_code ec;
    const auto parent = std::filesystem::path(path).parent_path();
    if (!parent.empty()) std::filesystem::create_directories(parent, ec);
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(text.data(), static_cast<std::streamsize>(text.size()));
    return bool(f);
}

}  // namespace

std::string write_now() {
    const std::string text = build_text();
    const std::string cwd_path = abs_cwd_file("debug.txt");
    host::ensure_log_dir();
    const std::string log_path = host::log_dir() + "/debug.txt";

    const bool cwd_ok = write_file(cwd_path, text);
    const bool log_ok = write_file(log_path, text);
    screenshot::request();

    if (cwd_ok || log_ok) {
        LOG("[debug] wrote %s%s%s (screenshot requested)", cwd_ok ? cwd_path.c_str() : "",
            cwd_ok && log_ok ? " and " : "", log_ok ? log_path.c_str() : "");
        return cwd_ok ? cwd_path : log_path;
    }
    LOG("[debug] could not write debug.txt");
    return {};
}

void request() {
    g_pending.store(true, std::memory_order_release);
    LOG("[debug] L pressed: dumping status to debug.txt on the next game tick");
}

void service() {
    if (!g_pending.exchange(false, std::memory_order_acq_rel)) return;
    write_now();
}

}
