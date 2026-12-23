#include "scripting/scripting_ctl.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

#include "core/debug_dump.h"
#include "core/env.h"
#include "scripting/listener.h"

#ifndef _WIN32
#include <unistd.h>
#else
#include <windows.h>
#endif

#ifdef NSMBU_SDL_HOST
#include <SDL3/SDL.h>
#endif

#include "gfx/display.h"
#include "gfx/renderer.h"
#ifdef NSMBU_HAS_VULKAN
#include "gfx/vulkan/api.h"
#endif
#include "hooks/cheats.h"
#include "hooks/interp.h"
#include "input/input.h"
#include "hooks/map_menu_settings.h"
#include "mods/mod_json.h"
#include "mods/hot_reloading/hot_reloading.h"
#include "mods/sdk/leave_enter.h"
#include "mods/sdk/nsmbu.h"
#include "overlay/hostui.h"
#include "overlay/overlay.h"
#include "overlay/settings.h"
#include "core/runtime.h"

namespace scripting_ctl {
namespace {

std::atomic<bool> g_active{false};
std::mutex g_mu;
std::condition_variable g_cv;

struct PadOverlay {
    uint32_t buttons = 0;
    float lx = 0, ly = 0, rx = 0, ry = 0;
    bool stick = false;
    bool rstick = false;
    uint64_t until = 0;
    int samples = 0;
};
PadOverlay g_pad[input::kMaxPlayers];

struct TouchOverlay {
    bool down = false;
    float x = 0;
    float y = 0;
    uint64_t until = 0;
};
TouchOverlay g_touch;

struct ShotWait {
    int id = 0;
    std::string path;
    std::chrono::steady_clock::time_point started;
    bool requested = false;
    bool drc = false;
    bool present = false;
    int ahead = 2;
};
std::deque<ShotWait> g_shots;

struct PictureWait {
    int id = 0;
    std::vector<std::string> paths;
    std::vector<int> ahead;
    std::chrono::steady_clock::time_point started;
    bool requested = false;
};
std::deque<PictureWait> g_pictures;
std::deque<std::string> g_out_lines;
std::atomic<bool> g_quit{false};

enum class GuestOp {
    Status,
    Leave,
    Goto,
    Ui,
    Actors,
    Teleport,
    DebugDump,
    ForceDamage,
    BossDemo,
    SoftReloadInplace,
    ReloadPack,
};

struct GuestJob {
    int id = 0;
    GuestOp op = GuestOp::Status;
    std::string code;
    int limit = 16;
    float radius = 0;
    float x = 0;
    float y = 0;
    float z = 0;
    int player = 0;
    int area = 0;
    int entrance = -1;
    uint32_t profile = 0;
    int phase = -1;
    bool skip_land = false;
};
std::deque<GuestJob> g_jobs;
thread_local bool g_servicing = false;

struct ServiceGuard {
    ServiceGuard() { g_servicing = true; }
    ~ServiceGuard() { g_servicing = false; }
};

std::string session_name() {
    const char* session = env::SESSION();
    if (!session || !*session || std::strcmp(session, "default") == 0) return "default";
    return session;
}

void queue_line(const std::string& line) {
    std::lock_guard<std::mutex> lk(g_mu);
    g_out_lines.push_back(line);
    g_cv.notify_all();
}

std::string response_ok(int id) {
    mods::json::Value v;
    v.type = mods::json::Value::Object;
    v.object["id"] = id;
    v.object["ok"] = true;
    return mods::json::dump(v);
}

std::string response_err(int id, const std::string& error) {
    mods::json::Value v;
    v.type = mods::json::Value::Object;
    v.object["id"] = id;
    v.object["ok"] = false;
    v.object["error"] = error;
    return mods::json::dump(v);
}

std::string take_response(int id, int timeout_ms) {
    std::unique_lock<std::mutex> lk(g_mu);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
    for (;;) {
        for (auto it = g_out_lines.begin(); it != g_out_lines.end(); ++it) {
            try {
                const mods::json::Value v = mods::json::parse(*it);
                if (v.get("id").type == mods::json::Value::Number && int(v.get("id").number) == id) {
                    std::string line = *it;
                    g_out_lines.erase(it);
                    return line;
                }
            } catch (const std::exception&) {
            }
        }
        if (g_cv.wait_until(lk, deadline) == std::cv_status::timeout) return response_err(id, "timeout");
    }
}

int request_id(const mods::json::Value& req) {
    const auto& idv = req.get("id");
    if (idv.type != mods::json::Value::Number) return -1;
    return int(idv.number);
}

std::string setting_value_text(const mods::json::Value& v, std::string& err) {
    switch (v.type) {
    case mods::json::Value::Bool:
        return v.boolean ? "1" : "0";
    case mods::json::Value::Number:
        if (v.number == 0.0) return "0";
        if (v.number == 1.0) return "1";
        return std::to_string(v.number);
    case mods::json::Value::String:
        return v.text;
    default:
        err = "setting value must be bool, number, or string";
        return {};
    }
}

void apply_script_setting(const std::string& key, const std::string& text) {
    settings::apply(key.c_str(), text);
}

int request_frames(const mods::json::Value& req, int fallback) {
    const auto& fv = req.get("frames");
    if (fv.type == mods::json::Value::Number && fv.number > 0) return int(fv.number);
    return fallback;
}

bool request_player(const mods::json::Value& req, int fallback, int& player) {
    const auto& pv = req.get("player");
    if (pv.type != mods::json::Value::Number) {
        player = fallback;
        return true;
    }
    const int p = int(pv.number);
    if (p < 0 || p >= input::kMaxPlayers) return false;
    player = p;
    return true;
}

struct ScriptPlayerJob {
    int id = 0;
    bool connect = true;
    int player = 0;
    bool join = false;
};
std::deque<ScriptPlayerJob> g_player_jobs;

std::string players_json(int id) {
    mods::json::Value v;
    v.type = mods::json::Value::Object;
    v.object["id"] = id;
    v.object["ok"] = true;
    mods::json::Value arr;
    arr.type = mods::json::Value::Array;
    for (int i = 0; i < input::kMaxPlayers; i++) {
        mods::json::Value row;
        row.type = mods::json::Value::Object;
        row.object["player"] = i + 1;
        row.object["connected"] = input::controller_connected(i);
        row.object["scripting"] = input::scripting_owns_player(i);
        const std::string name = input::controller_name(i);
        if (!name.empty()) row.object["name"] = name;
        arr.array.push_back(std::move(row));
    }
    v.object["players"] = std::move(arr);
    return mods::json::dump(v);
}

std::string handle_status(int id) {
    mods::json::Value v;
    v.type = mods::json::Value::Object;
    v.object["id"] = id;
    v.object["ok"] = true;
    v.object["session"] = session_name();
    v.object["frame"] = double(render::frame_count());
    v.object["step"] = double(interp::logic_steps());
#ifndef _WIN32
    v.object["pid"] = double(getpid());
#else
    v.object["pid"] = double(GetCurrentProcessId());
#endif
    interp::PlayerSnapshot snap;
    if (interp::player_snapshot(snap, 0)) {
        mods::json::Value p;
        p.type = mods::json::Value::Object;
        p.object["x"] = snap.x;
        p.object["y"] = snap.y;
        p.object["z"] = snap.z;
        v.object["player"] = std::move(p);
    } else
        v.object["player"].type = mods::json::Value::Null;
    mods::scene::SceneReport scene;
    mods::scene::scene_report(scene);
    if (!scene.scene.empty()) v.object["scene"] = scene.scene;
    if (scene.map_known) v.object["map"] = scene.map;
    if (scene.course_known) v.object["course"] = scene.course;
    if (!scene.pack.empty()) v.object["pack"] = scene.pack;
    if (!scene.entering.empty()) v.object["entering"] = scene.entering;
    if (scene.file_known) v.object["file"] = scene.file;
    if (scene.cp_known) v.object["cp"] = scene.cp;
    if (scene.node_known) v.object["node"] = scene.node;
    if (scene.world_known) v.object["world"] = scene.world;
    if (scene.area_known) v.object["area"] = scene.area;
    if (!scene.node_name.empty()) v.object["node_name"] = scene.node_name;
    if (scene.node_pos_known) {
        v.object["node_x"] = (double)scene.node_x;
        v.object["node_y"] = (double)scene.node_y;
    }
    if (scene.map_player_known) {
        v.object["map_x"] = (double)scene.map_x;
        v.object["map_y"] = (double)scene.map_y;
    }
    if (scene.map_lock_known) v.object["map_lock"] = scene.map_lock;
    if (scene.map_title_known) v.object["map_title"] = scene.map_title;
    if (scene.map_players_known) v.object["map_players"] = scene.map_players;
    if (scene.banner_known) {
        char digits[32];
        std::snprintf(digits, sizeof digits, "%u %u %u", scene.banner[0], scene.banner[1], scene.banner[2]);
        v.object["banner"] = digits;
    }
    if (scene.course_file_known) v.object["course_file"] = scene.course_file;
    if (scene.entrance_known) v.object["entrance"] = scene.entrance;
    if (scene.area_no_known) v.object["area_no"] = scene.area_no;
    return mods::json::dump(v);
}

std::string handle_ui(int id) {
    mods::json::Value v;
    v.type = mods::json::Value::Object;
    v.object["id"] = id;
    v.object["ok"] = true;
    v.object["overlay"] = overlay::is_open();
    const char* tab = overlay::settings_tab();
    if (tab && tab[0]) v.object["tab"] = tab;
    map_menu::MenuProbe menu;
    map_menu::probe(menu);
    v.object["menu"] = menu.open;
    if (menu.open) v.object["cursor"] = menu.cursor;
    mods::json::Value buttons;
    buttons.type = mods::json::Value::Array;
    for (int i = 0; i < menu.count; i++) {
        const map_menu::ButtonProbe& b = menu.buttons[i];
        mods::json::Value row;
        row.type = mods::json::Value::Object;
        row.object["index"] = b.index;
        row.object["name"] = b.name;
        row.object["selected"] = b.selected;
        if (b.rect) {
            row.object["x0"] = (double)b.x0;
            row.object["y0"] = (double)b.y0;
            row.object["x1"] = (double)b.x1;
            row.object["y1"] = (double)b.y1;
        }
        buttons.array.push_back(std::move(row));
    }
    v.object["buttons"] = std::move(buttons);
    return mods::json::dump(v);
}

std::string handle_actors(int id, int limit, float radius) {
    mods::scene::ActorProbe probe;
    std::string err;
    if (!mods::scene::probe_actors(limit, radius, probe, err))
        return response_err(id, err.empty() ? "actors failed" : err);
    mods::json::Value v;
    v.type = mods::json::Value::Object;
    v.object["id"] = id;
    v.object["ok"] = true;
    if (probe.power_known) {
        v.object["power"] = probe.power;
        if (probe.power_name[0]) v.object["power_name"] = probe.power_name;
    }
    mods::json::Value rows;
    rows.type = mods::json::Value::Array;
    for (int i = 0; i < probe.count; i++) {
        const mods::scene::ActorRow& a = probe.rows[i];
        mods::json::Value row;
        row.type = mods::json::Value::Object;
        row.object["profile"] = (double)a.profile;
        row.object["x"] = (double)a.x;
        row.object["y"] = (double)a.y;
        row.object["z"] = (double)a.z;
        row.object["vx"] = (double)a.vx;
        row.object["vy"] = (double)a.vy;
        row.object["vz"] = (double)a.vz;
        rows.array.push_back(std::move(row));
    }
    v.object["actors"] = std::move(rows);
    return mods::json::dump(v);
}

std::string handle_overlay(int id) {
    const std::vector<overlay::Item> items = overlay::items();
    mods::json::Value v;
    v.type = mods::json::Value::Object;
    v.object["id"] = id;
    v.object["ok"] = true;
    v.object["overlay"] = overlay::is_open();
    v.object["tab"] = overlay::settings_tab();
    mods::json::Value rows;
    rows.type = mods::json::Value::Array;
    for (const overlay::Item& item : items) {
        mods::json::Value row;
        row.type = mods::json::Value::Object;
        row.object["name"] = item.name;
        row.object["id"] = item.id;
        row.object["tab"] = item.tab;
        row.object["x0"] = (double)item.x0;
        row.object["y0"] = (double)item.y0;
        row.object["x1"] = (double)item.x1;
        row.object["y1"] = (double)item.y1;
        if (item.checked >= 0) row.object["checked"] = item.checked;
        rows.array.push_back(std::move(row));
    }
    v.object["items"] = std::move(rows);
    return mods::json::dump(v);
}

std::string handle_log(int id, const std::string& tag) {
    std::vector<std::string> lines;
    log_ring_copy(lines);
    std::vector<std::string> tags;
    std::string cur;
    for (size_t i = 0; i <= tag.size(); i++) {
        if (i == tag.size() || tag[i] == ',') {
            if (!cur.empty()) tags.push_back("[" + cur + "]");
            cur.clear();
        } else if (tag[i] != ' ')
            cur.push_back(tag[i]);
    }
    mods::json::Value v;
    v.type = mods::json::Value::Object;
    v.object["id"] = id;
    v.object["ok"] = true;
    mods::json::Value out;
    out.type = mods::json::Value::Array;
    for (const std::string& line : lines) {
        if (!tags.empty()) {
            bool hit = false;
            for (const std::string& t : tags)
                if (line.find(t) != std::string::npos) hit = true;
            if (!hit) continue;
        }
        out.array.push_back(line);
    }
    v.object["lines"] = std::move(out);
    return mods::json::dump(v);
}

void apply_press(uint32_t bits, int frames, bool tap, int player) {
    player = std::clamp(player, 0, input::kMaxPlayers - 1);
    std::lock_guard<std::mutex> lk(g_mu);
    PadOverlay& pad = g_pad[player];
    pad.buttons = bits;
    pad.stick = false;
    pad.rstick = false;
    if (tap) {
        pad.samples = 1;
        pad.until = 0;
    } else {
        pad.samples = 0;
        pad.until = interp::logic_steps() + uint64_t(frames);
    }
}

void apply_touch(float x, float y, int frames) {
    const uint64_t until = interp::logic_steps() + uint64_t(frames);
    std::lock_guard<std::mutex> lk(g_mu);
    g_touch.down = true;
    g_touch.x = std::clamp(x, 0.0f, 1.0f);
    g_touch.y = std::clamp(y, 0.0f, 1.0f);
    g_touch.until = until;
    LOG("[display] script touch 1 x=%.3f y=%.3f frames=%d", g_touch.x, g_touch.y, frames);
}

void apply_stick(float x, float y, int frames, bool right, int player) {
    const uint64_t until = interp::logic_steps() + uint64_t(frames);
    player = std::clamp(player, 0, input::kMaxPlayers - 1);
    std::lock_guard<std::mutex> lk(g_mu);
    PadOverlay& pad = g_pad[player];
    if (right) {
        pad.rx = x;
        pad.ry = y;
        pad.rstick = true;
    } else {
        pad.lx = x;
        pad.ly = y;
        pad.stick = true;
    }
    pad.samples = 0;
    pad.until = until;
}

void handle_request(const mods::json::Value& req) {
    const int id = request_id(req);
    if (id < 0) return;
    const std::string want = req.get("session").string();
    if (!want.empty() && want != session_name()) {
        queue_line(response_err(id, "wrong session"));
        return;
    }
    const std::string cmd = req.get("cmd").string();
    if (cmd == "status") {
        std::lock_guard<std::mutex> lk(g_mu);
        g_jobs.push_back(GuestJob{id, GuestOp::Status, {}});
        return;
    }
    if (cmd == "debug_dump") {
        std::lock_guard<std::mutex> lk(g_mu);
        g_jobs.push_back(GuestJob{id, GuestOp::DebugDump, {}});
        return;
    }
    if (cmd == "leave") {
        std::lock_guard<std::mutex> lk(g_mu);
        g_jobs.push_back(GuestJob{id, GuestOp::Leave, {}});
        return;
    }
    if (cmd == "soft_reload_inplace") {
        std::lock_guard<std::mutex> lk(g_mu);
        g_jobs.push_back(GuestJob{id, GuestOp::SoftReloadInplace, {}});
        return;
    }
    if (cmd == "reload_pack") {
        GuestJob job{id, GuestOp::ReloadPack, req.get("pack").string()};
        const auto& area_v = req.get("area");
        const auto& entrance_v = req.get("entrance");
        if (area_v.type == mods::json::Value::Number) job.area = int(area_v.number);
        if (entrance_v.type == mods::json::Value::Number) job.entrance = int(entrance_v.number);
        std::lock_guard<std::mutex> lk(g_mu);
        g_jobs.push_back(std::move(job));
        return;
    }
    if (cmd == "press") {
        const auto& bv = req.get("bits");
        if (bv.type != mods::json::Value::Number) {
            queue_line(response_err(id, "missing bits"));
            return;
        }
        const auto& tapv = req.get("tap");
        const bool tap = tapv.type == mods::json::Value::Bool && tapv.boolean;
        int player = 0;
        if (!request_player(req, 0, player)) {
            queue_line(response_err(id, "player must be 0-3"));
            return;
        }
        apply_press(uint32_t(bv.number), request_frames(req, 20), tap, player);
        queue_line(response_ok(id));
        return;
    }
    if (cmd == "stick") {
        int player = 0;
        if (!request_player(req, 0, player)) {
            queue_line(response_err(id, "player must be 0-3"));
            return;
        }
        apply_stick(float(req.get("x").number), float(req.get("y").number), request_frames(req, 20), false,
                    player);
        queue_line(response_ok(id));
        return;
    }
    if (cmd == "rstick") {
        int player = 0;
        if (!request_player(req, 0, player)) {
            queue_line(response_err(id, "player must be 0-3"));
            return;
        }
        apply_stick(float(req.get("x").number), float(req.get("y").number), request_frames(req, 20), true,
                    player);
        queue_line(response_ok(id));
        return;
    }
    if (cmd == "player_connect") {
        int player = -1;
        if (!request_player(req, -1, player) || player < 1 || player >= input::kMaxPlayers) {
            queue_line(response_err(id, "player_connect needs player 2, 3, or 4"));
            return;
        }
        const auto& jv = req.get("join");
        const bool join = jv.type == mods::json::Value::Bool && jv.boolean;
        ScriptPlayerJob job;
        job.id = id;
        job.connect = true;
        job.player = player;
        job.join = join;
        std::lock_guard<std::mutex> lk(g_mu);
        g_player_jobs.push_back(job);
        return;
    }
    if (cmd == "player_disconnect") {
        int player = -1;
        if (!request_player(req, -1, player) || player < 1 || player >= input::kMaxPlayers) {
            queue_line(response_err(id, "player_disconnect needs player 2, 3, or 4"));
            return;
        }
        ScriptPlayerJob job;
        job.id = id;
        job.connect = false;
        job.player = player;
        std::lock_guard<std::mutex> lk(g_mu);
        g_player_jobs.push_back(job);
        return;
    }
    if (cmd == "players") {
        queue_line(players_json(id));
        return;
    }
    if (cmd == "touch") {
        const auto& xv = req.get("x");
        const auto& yv = req.get("y");
        if (xv.type != mods::json::Value::Number || yv.type != mods::json::Value::Number) {
            queue_line(response_err(id, "touch needs x and y"));
            return;
        }
        apply_touch(float(xv.number), float(yv.number), request_frames(req, 20));
        queue_line(response_ok(id));
        return;
    }
    if (cmd == "screenshot") {
        std::string path = req.get("path").string();
        if (path.empty()) {
            queue_line(response_err(id, "missing path"));
            return;
        }
        const bool drc = req.get("drc").type == mods::json::Value::Bool ? req.get("drc").boolean
                         : req.get("drc").type == mods::json::Value::Number && req.get("drc").number != 0;
        const bool present = req.get("present").type == mods::json::Value::Bool ? req.get("present").boolean
                             : req.get("present").type == mods::json::Value::Number && req.get("present").number != 0;
        int ahead = 2;
        if (req.get("ahead").type == mods::json::Value::Number) ahead = int(req.get("ahead").number);
        if (ahead < 0) ahead = 0;
        std::error_code ec;
        std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
        std::filesystem::remove(path, ec);
        {
            std::lock_guard<std::mutex> lk(g_mu);
            g_shots.push_back(ShotWait{id, path, std::chrono::steady_clock::now(), false, drc, present, ahead});
        }
        return;
    }
    if (cmd == "picture") {
        const auto& paths = req.get("paths");
        if (paths.type != mods::json::Value::Array || paths.array.empty() || paths.array.size() > 8) {
            queue_line(response_err(id, "missing paths"));
            return;
        }
        PictureWait wait;
        wait.id = id;
        wait.started = std::chrono::steady_clock::now();
        const auto& aheads = req.get("ahead");
        for (size_t i = 0; i < paths.array.size(); i++) {
            if (paths.array[i].type != mods::json::Value::String || paths.array[i].text.empty()) {
                queue_line(response_err(id, "missing paths"));
                return;
            }
            std::error_code ec;
            std::filesystem::create_directories(std::filesystem::path(paths.array[i].text).parent_path(), ec);
            std::filesystem::remove(paths.array[i].text, ec);
            wait.paths.push_back(paths.array[i].text);
            int ahead = 2 + int(i);
            if (aheads.type == mods::json::Value::Array && i < aheads.array.size() &&
                aheads.array[i].type == mods::json::Value::Number)
                ahead = int(aheads.array[i].number);
            if (ahead < 0) ahead = 0;
            wait.ahead.push_back(ahead);
        }
        std::lock_guard<std::mutex> lk(g_mu);
        g_pictures.push_back(std::move(wait));
        return;
    }
    if (cmd == "log") {
        queue_line(handle_log(id, req.get("tag").string()));
        return;
    }
    if (cmd == "goto") {
        const std::string place = req.get("place").string();
        if (place.empty()) {
            queue_line(response_err(id, "missing place"));
            return;
        }
        GuestJob job{id, GuestOp::Goto, place};
        const auto& area_v = req.get("area");
        const auto& entrance_v = req.get("entrance");
        if (area_v.type == mods::json::Value::Number) job.area = int(area_v.number);
        if (entrance_v.type == mods::json::Value::Number) job.entrance = int(entrance_v.number);
        std::lock_guard<std::mutex> lk(g_mu);
        g_jobs.push_back(std::move(job));
        return;
    }
    if (cmd == "ui") {
        std::lock_guard<std::mutex> lk(g_mu);
        g_jobs.push_back(GuestJob{id, GuestOp::Ui, {}});
        return;
    }
    if (cmd == "overlay") {
        queue_line(handle_overlay(id));
        return;
    }
    if (cmd == "overlay_open") {
        const std::string tab = req.get("tab").string();
        overlay::script_open(tab.empty() ? nullptr : tab.c_str());
        queue_line(response_ok(id));
        return;
    }
    if (cmd == "overlay_close") {
        overlay::script_close();
        queue_line(response_ok(id));
        return;
    }
    if (cmd == "overlay_click") {
        const std::string name = req.get("name").string();
        if (!name.empty()) {
            if (!overlay::script_click_item(name.c_str())) {
                queue_line(response_err(id, "no overlay control named " + name));
                return;
            }
            queue_line(response_ok(id));
            return;
        }
        const auto& xv = req.get("x");
        const auto& yv = req.get("y");
        if (xv.type != mods::json::Value::Number || yv.type != mods::json::Value::Number) {
            queue_line(response_err(id, "overlay_click needs name or x and y"));
            return;
        }
        if (!overlay::script_click_at(float(xv.number), float(yv.number))) {
            queue_line(response_err(id, "the settings overlay is closed"));
            return;
        }
        queue_line(response_ok(id));
        return;
    }
    if (cmd == "setting") {
        const std::string key = req.get("key").string();
        if (key.empty()) {
            queue_line(response_err(id, "missing key"));
            return;
        }
        std::string err;
        const std::string text = setting_value_text(req.get("value"), err);
        if (!err.empty()) {
            queue_line(response_err(id, err));
            return;
        }
        apply_script_setting(key, text);
        queue_line(response_ok(id));
        return;
    }
    if (cmd == "settings") {
        const auto& values = req.get("values");
        if (values.type != mods::json::Value::Object || values.object.empty()) {
            queue_line(response_err(id, "settings needs a non-empty values object"));
            return;
        }
        for (const auto& [key, raw] : values.object) {
            std::string err;
            const std::string text = setting_value_text(raw, err);
            if (!err.empty()) {
                queue_line(response_err(id, err));
                return;
            }
            apply_script_setting(key, text);
        }
        queue_line(response_ok(id));
        return;
    }
    if (cmd == "actors") {
        GuestJob job;
        job.id = id;
        job.op = GuestOp::Actors;
        if (req.get("limit").type == mods::json::Value::Number) job.limit = int(req.get("limit").number);
        if (req.get("radius").type == mods::json::Value::Number) job.radius = float(req.get("radius").number);
        std::lock_guard<std::mutex> lk(g_mu);
        g_jobs.push_back(std::move(job));
        return;
    }
    if (cmd == "teleport") {
        const auto& xv = req.get("x");
        const auto& yv = req.get("y");
        const auto& zv = req.get("z");
        if (xv.type != mods::json::Value::Number || yv.type != mods::json::Value::Number ||
            zv.type != mods::json::Value::Number) {
            queue_line(response_err(id, "missing x, y, or z"));
            return;
        }
        GuestJob job;
        job.id = id;
        job.op = GuestOp::Teleport;
        job.x = float(xv.number);
        job.y = float(yv.number);
        job.z = float(zv.number);
        if (!request_player(req, 0, job.player)) {
            queue_line(response_err(id, "player must be 0-3"));
            return;
        }
        std::lock_guard<std::mutex> lk(g_mu);
        g_jobs.push_back(std::move(job));
        return;
    }
    if (cmd == "force_damage") {
        const auto& pv = req.get("profile");
        if (pv.type != mods::json::Value::Number || pv.number <= 0) {
            queue_line(response_err(id, "force_damage needs profile"));
            return;
        }
        GuestJob job;
        job.id = id;
        job.op = GuestOp::ForceDamage;
        job.profile = (uint32_t)pv.number;
        std::lock_guard<std::mutex> lk(g_mu);
        g_jobs.push_back(std::move(job));
        return;
    }
    if (cmd == "boss_demo") {
        GuestJob job;
        job.id = id;
        job.op = GuestOp::BossDemo;
        const auto& pv = req.get("phase");
        if (pv.type == mods::json::Value::Number) job.phase = int(pv.number);
        const auto& sv = req.get("skip_land");
        if (sv.type == mods::json::Value::Bool) job.skip_land = sv.boolean;
        else if (sv.type == mods::json::Value::Number) job.skip_land = sv.number != 0;
        std::lock_guard<std::mutex> lk(g_mu);
        g_jobs.push_back(std::move(job));
        return;
    }
    if (cmd == "quit") {
        g_quit.store(true);
        queue_line(response_ok(id));
        return;
    }
    queue_line(response_err(id, "unknown cmd"));
}

void expire_pad(uint64_t frame) {
    for (PadOverlay& pad : g_pad) {
        if (pad.until && pad.until <= frame) pad = {};
    }
}

void drain_player_jobs() {
    std::deque<ScriptPlayerJob> batch;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        batch.swap(g_player_jobs);
    }
    for (const ScriptPlayerJob& job : batch) {
        bool ok = job.connect ? input::scripting_connect_player(job.player)
                              : input::scripting_disconnect_player(job.player);
        if (ok && job.connect && job.join)
            apply_press(input::kPlus, 90, false, job.player);
        if (ok) queue_line(response_ok(job.id));
        else
            queue_line(response_err(job.id, job.connect ? "player_connect failed" : "player_disconnect failed"));
    }
}

void expire_touch(uint64_t frame) {
    if (g_touch.down && g_touch.until && g_touch.until <= frame) {
        LOG("[display] script touch 0");
        g_touch = {};
    }
}

}

void init() {
#ifndef NDEBUG
    g_active.store(true);
    scripting_listener::start();
#endif
}

void shutdown() {
    if (!g_active.load()) return;
    scripting_listener::stop();
    g_active.store(false);
}

void service() {
    if (!g_active.load()) return;
    drain_player_jobs();
    {
        std::lock_guard<std::mutex> lk(g_mu);
        expire_pad(interp::logic_steps());
        expire_touch(interp::logic_steps());
    }
    if (g_quit.exchange(false)) {
#ifdef NSMBU_SDL_HOST
        hostui::post([] {
            SDL_Event ev{};
            ev.type = SDL_EVENT_QUIT;
            SDL_PushEvent(&ev);
        });
#else
        log_flush();
        std::_Exit(0);
#endif
    }
    std::vector<std::tuple<int, std::string, bool, bool, int>> to_request;
    std::vector<PictureWait> pictures;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        for (auto& s : g_shots)
            if (!s.requested) {
                s.requested = true;
                to_request.emplace_back(s.id, s.path, s.drc, s.present, s.ahead);
            }
        for (auto& p : g_pictures)
            if (!p.requested) {
                p.requested = true;
                pictures.push_back(p);
            }
    }
    for (const auto& shot : to_request) {
        const std::string path = std::get<1>(shot);
        const bool drc = std::get<2>(shot);
        const bool present = std::get<3>(shot);
        const int ahead = std::get<4>(shot);
        hostui::post([path, drc, present, ahead] {
            if (present) {
                gfx::request_present_dump(path);
                return;
            }
#ifdef NSMBU_HAS_VULKAN
            if (drc) gfxvk::request_drc_dump(path, ahead);
            else
#endif
                render::request_tv_dump(path, ahead);
        });
    }
    for (const auto& picture : pictures) {
        const std::vector<std::string> paths = picture.paths;
        const std::vector<int> ahead = picture.ahead;
        hostui::post([paths, ahead] {
            for (size_t i = 0; i < paths.size() && i < ahead.size(); i++)
                render::request_tv_dump(paths[i], ahead[i]);
        });
    }
    constexpr auto kTimeout = std::chrono::seconds(30);
    {
        std::lock_guard<std::mutex> lk(g_mu);
        for (auto it = g_shots.begin(); it != g_shots.end();) {
            std::error_code ec;
            if (std::filesystem::exists(it->path, ec)) {
                mods::json::Value v;
                v.type = mods::json::Value::Object;
                v.object["id"] = it->id;
                v.object["ok"] = true;
                v.object["path"] = it->path;
                g_out_lines.push_back(mods::json::dump(v));
                it = g_shots.erase(it);
            } else if (std::chrono::steady_clock::now() - it->started > kTimeout) {
                g_out_lines.push_back(response_err(it->id, "screenshot timeout"));
                it = g_shots.erase(it);
            } else
                ++it;
        }
        for (auto it = g_pictures.begin(); it != g_pictures.end();) {
            if (!it->requested) {
                ++it;
                continue;
            }
            std::error_code ec;
            bool ready = true;
            for (const std::string& path : it->paths) {
                if (!std::filesystem::exists(path, ec)) ready = false;
            }
            if (ready) {
                mods::json::Value v;
                v.type = mods::json::Value::Object;
                v.object["id"] = it->id;
                v.object["ok"] = true;
                mods::json::Value paths;
                paths.type = mods::json::Value::Array;
                for (const std::string& path : it->paths) paths.array.push_back(path);
                v.object["paths"] = std::move(paths);
                g_out_lines.push_back(mods::json::dump(v));
                it = g_pictures.erase(it);
            } else if (std::chrono::steady_clock::now() - it->started > kTimeout) {
                g_out_lines.push_back(response_err(it->id, "picture timeout"));
                it = g_pictures.erase(it);
            } else
                ++it;
        }
    }
    g_cv.notify_all();
}

namespace {

bool observable(GuestOp op) {
    return op == GuestOp::Status || op == GuestOp::Ui || op == GuestOp::Actors ||
           op == GuestOp::DebugDump;
}

bool take_job(GuestJob& job, bool observe_only) {
    std::lock_guard<std::mutex> lk(g_mu);
    for (auto it = g_jobs.begin(); it != g_jobs.end(); ++it) {
        if (!observable(it->op)) continue;
        job = std::move(*it);
        g_jobs.erase(it);
        return true;
    }
    if (observe_only || g_jobs.empty()) return false;
    job = std::move(g_jobs.front());
    g_jobs.pop_front();
    return true;
}

void run_leave(const GuestJob& job) {
    std::string err;
    if (!mods::scene::leave_course(err)) {
        queue_line(response_err(job.id, err.empty() ? "leave failed" : err));
        return;
    }
    queue_line(response_ok(job.id));
}

void run_soft_reload_inplace(const GuestJob& job) {
    std::string err;
    if (!mods::hot_reloading::soft_reload_inplace(err)) {
        queue_line(response_err(job.id, err.empty() ? "soft_reload_inplace failed" : err));
        return;
    }
    queue_line(response_ok(job.id));
}

void run_goto(const GuestJob& job) {
    std::string err;
    if (!mods::scene::open_place_at(job.code, job.area, job.entrance, err)) {
        queue_line(response_err(job.id, err.empty() ? "goto failed" : err));
        return;
    }
    queue_line(response_ok(job.id));
}

void run_reload_pack(const GuestJob& job) {
    mods::scene::SceneReport scene;
    mods::scene::scene_report(scene);
    if (!scene.course) {
        queue_line(response_err(job.id, "no course"));
        return;
    }
    if (mods::scene::leave_enter_busy()) {
        queue_line(response_err(job.id, "scene busy"));
        return;
    }
    mods::scene::LeaveEnterRequest req;
    req.pack = job.code.empty() ? scene.pack : job.code;
    if (req.pack.empty()) {
        queue_line(response_err(job.id, "no pack to reload"));
        return;
    }
    req.area = job.area > 0 ? job.area
                            : (scene.course_file_known && scene.course_file >= 1 && scene.course_file <= 4
                                   ? scene.course_file
                                   : 1);
    req.entrance = job.entrance >= 0 ? job.entrance : (scene.entrance_known ? scene.entrance : -1);
    req.done = "reloaded pack";
    req.timeout = "pack reload timed out";
    req.leave_fail = "pack reload leave failed";
    req.enter_fail = "pack reload enter failed";
    mods::hot_reloading::cancel();
    if (!mods::scene::request_leave_enter(req)) {
        queue_line(response_err(job.id, "scene busy"));
        return;
    }
    queue_line(response_ok(job.id));
}

void run_teleport(const GuestJob& job) {
    if (!cheats::teleport(job.x, job.y, job.z, job.player)) {
        queue_line(response_err(job.id, "no player"));
        return;
    }
    queue_line(response_ok(job.id));
}

void run_force_damage(const GuestJob& job) {
    std::string err;
    if (!mods::scene::force_boss_end(job.profile, err)) {
        queue_line(response_err(job.id, err.empty() ? "force_damage failed" : err));
        return;
    }
    queue_line(response_ok(job.id));
}

void run_boss_demo(const GuestJob& job) {
    std::string err;
    if (job.skip_land) {
        if (!mods::scene::skip_boss_demo_land(err)) {
            queue_line(response_err(job.id, err.empty() ? "boss_demo skip_land failed" : err));
            return;
        }
    } else if (job.phase >= 0) {
        if (!mods::scene::set_boss_demo_phase((uint32_t)job.phase, err)) {
            queue_line(response_err(job.id, err.empty() ? "boss_demo set failed" : err));
            return;
        }
    }
    mods::scene::BossDemoSnap snap;
    if (!mods::scene::read_boss_demo(snap, err)) {
        queue_line(response_err(job.id, err.empty() ? "boss_demo read failed" : err));
        return;
    }
    mods::json::Value v;
    v.type = mods::json::Value::Object;
    v.object["id"] = job.id;
    v.object["ok"] = true;
    v.object["demo"] = double(snap.demo);
    v.object["state"] = double(snap.state_id);
    v.object["phase"] = double(snap.phase);
    v.object["ed_state"] = double(snap.ed_state);
    v.object["flag"] = double(snap.flag);
    queue_line(mods::json::dump(v));
}

}

void guest_service() {
    if (!g_active.load() || g_servicing) return;
    ServiceGuard guard;
    for (;;) {
        GuestJob job;
        if (!take_job(job, false)) return;
        if (job.op == GuestOp::Status)
            queue_line(handle_status(job.id));
        else if (job.op == GuestOp::Ui)
            queue_line(handle_ui(job.id));
        else if (job.op == GuestOp::Actors)
            queue_line(handle_actors(job.id, job.limit, job.radius));
        else if (job.op == GuestOp::DebugDump) {
            const std::string path = debug_dump::write_snapshot_on_game_thread();
            if (path.empty())
                queue_line(response_err(job.id, "debug dump failed"));
            else {
                mods::json::Value v;
                v.type = mods::json::Value::Object;
                v.object["id"] = job.id;
                v.object["ok"] = true;
                v.object["path"] = path;
                queue_line(mods::json::dump(v));
            }
        } else if (job.op == GuestOp::Leave)
            run_leave(job);
        else if (job.op == GuestOp::SoftReloadInplace)
            run_soft_reload_inplace(job);
        else if (job.op == GuestOp::Goto)
            run_goto(job);
        else if (job.op == GuestOp::ReloadPack)
            run_reload_pack(job);
        else if (job.op == GuestOp::Teleport)
            run_teleport(job);
        else if (job.op == GuestOp::ForceDamage)
            run_force_damage(job);
        else if (job.op == GuestOp::BossDemo)
            run_boss_demo(job);
    }
}

void guest_observe() {
    if (!g_active.load() || g_servicing) return;
    ServiceGuard guard;
    for (;;) {
        GuestJob job;
        if (!take_job(job, true)) return;
        if (job.op == GuestOp::Ui)
            queue_line(handle_ui(job.id));
        else if (job.op == GuestOp::Actors)
            queue_line(handle_actors(job.id, job.limit, job.radius));
        else if (job.op == GuestOp::DebugDump) {
            const std::string path = debug_dump::write_snapshot_on_game_thread();
            if (path.empty())
                queue_line(response_err(job.id, "debug dump failed"));
            else {
                mods::json::Value v;
                v.type = mods::json::Value::Object;
                v.object["id"] = job.id;
                v.object["ok"] = true;
                v.object["path"] = path;
                queue_line(mods::json::dump(v));
            }
        } else
            queue_line(handle_status(job.id));
    }
}

void apply_pad(input::PadState& pad, int player) {
    if (!g_active.load()) return;
    player = std::clamp(player, 0, input::kMaxPlayers - 1);
    const uint64_t step = interp::logic_steps();
    std::lock_guard<std::mutex> lk(g_mu);
    PadOverlay& overlay = g_pad[player];
    if (overlay.samples > 0) {
        if (interp::hold_pass()) return;
        pad.buttons |= overlay.buttons;
        if (overlay.stick) {
            pad.lx = overlay.lx;
            pad.ly = overlay.ly;
        }
        if (overlay.rstick) {
            pad.rx = overlay.rx;
            pad.ry = overlay.ry;
        }
        overlay.samples--;
        if (overlay.samples <= 0) overlay = {};
        return;
    }
    expire_pad(step);
    if (!overlay.until || overlay.until <= step) return;
    pad.buttons |= overlay.buttons;
    if (overlay.stick) {
        pad.lx = overlay.lx;
        pad.ly = overlay.ly;
    }
    if (overlay.rstick) {
        pad.rx = overlay.rx;
        pad.ry = overlay.ry;
    }
}

void peek_pad(input::PadState& pad, int player) {
    if (!g_active.load()) return;
    player = std::clamp(player, 0, input::kMaxPlayers - 1);
    const uint64_t step = interp::logic_steps();
    std::lock_guard<std::mutex> lk(g_mu);
    const PadOverlay& overlay = g_pad[player];
    if (overlay.samples > 0) {
        pad.buttons |= overlay.buttons;
        if (overlay.stick) {
            pad.lx = overlay.lx;
            pad.ly = overlay.ly;
        }
        if (overlay.rstick) {
            pad.rx = overlay.rx;
            pad.ry = overlay.ry;
        }
        return;
    }
    if (!overlay.until || overlay.until <= step) return;
    pad.buttons |= overlay.buttons;
    if (overlay.stick) {
        pad.lx = overlay.lx;
        pad.ly = overlay.ly;
    }
    if (overlay.rstick) {
        pad.rx = overlay.rx;
        pad.ry = overlay.ry;
    }
}

void apply_touch(input::PadState& pad) {
    if (!g_active.load()) return;
    const uint64_t step = interp::logic_steps();
    std::lock_guard<std::mutex> lk(g_mu);
    expire_touch(step);
    if (!g_touch.down) return;
    pad.touch = true;
    pad.tx = g_touch.x;
    pad.ty = g_touch.y;
}

bool active() { return g_active.load(); }

std::string exchange(const std::string& request_json, int timeout_ms) {
    try {
        const mods::json::Value req = mods::json::parse(request_json);
        const int id = request_id(req);
        if (id < 0) return response_err(0, "missing id");
        handle_request(req);
        return take_response(id, timeout_ms);
    } catch (const std::exception& e) {
        return response_err(0, e.what());
    }
}

}
