#include "save/savestate.h"
#include "guest_addr.h"
#include "hooks/guest_view.h"
#include "input/input.h"

#include "core/env.h"
#include "platform/host.h"
#include "gfx/renderer.h"
#include <sys/stat.h>

#include <atomic>
#include <cstdarg>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>
#include <chrono>

#include "core/runtime.h"
#include "core/build_info.h"
#include "save/portable_state.h"
#include "mods/sdk/nsmbu.h"
#include "overlay/quit_prompt.h"
#include "input/rumble.h"

namespace interp { uint64_t logic_steps(); }
extern "C" bool nsmbu_apply_map_pose(int32_t world, int32_t section, int32_t node, int32_t course);
namespace ss {

std::atomic<uint64_t> g_last_load_frame{0}, g_last_load_step{0};
std::atomic<uint32_t> g_last_load_counter{0};

namespace {

uint64_t game_id() {
    static const uint64_t id = [] {
        uint64_t h = 0xcbf29ce484222325ull;
        FILE* f = fopen(config::rpx_path().c_str(), "rb");
        if (!f) return h;
        std::vector<uint8_t> buf(1 << 20);
        size_t n;
        while ((n = fread(buf.data(), 1, buf.size(), f)) > 0)
            for (size_t i = 0; i < n; i++) h = (h ^ buf[i]) * 0x100000001b3ull;
        fclose(f);
        return h;
    }();
    return id;
}

std::mutex g_mu;
std::string g_message;
std::chrono::steady_clock::time_point g_message_time;
int g_done_slot = 0;
std::function<void(bool, const std::string&)> g_done;

void message(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void message(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    LOG("[savestate] %s", buf);
    std::lock_guard<std::mutex> lk(g_mu);
    g_message = buf;
    g_message_time = std::chrono::steady_clock::now();
}

std::function<void(bool, const std::string&)> take_done(int slot) {
    std::lock_guard<std::mutex> lk(g_mu);
    if (g_done_slot != slot) return {};
    g_done_slot = 0;
    return std::move(g_done);
}
void report_done(int slot, bool ok, const std::string& why) {
    if (auto d = take_done(slot)) d(ok, why);
}

std::string state_dir() {
    static const std::string dir = [] {
        std::string d;
        if (const char* e = env::STATE_DIR()) d = e;
        else {
#if defined(__APPLE__) && !TARGET_OS_IPHONE
            d = std::string(getenv("HOME") ? getenv("HOME") : ".") + "/Library/Application Support/nsmbu/states";
#else
            d = host::config_dir() + "/states";
#endif
        }
        std::error_code ec;
        std::filesystem::create_directories(d, ec);
        return d;
    }();
    return dir;
}

std::string slot_path(int slot, const char* ext) {
    return state_dir() + "/slot" + std::to_string(slot) + "." + ext;
}

const uint32_t kStageName = GD(0x1046F0B0) + 0x5134;
std::string stage_name() {
    if (const char* e = env::STATE_STAGE_ADDR()) {
        uint32_t a = (uint32_t)strtoul(e, nullptr, 16);
        return std::string((const char*)mem::ptr(a), strnlen((const char*)mem::ptr(a), 8));
    }
    const char* p = (const char*)mem::ptr(kStageName);
    size_t n = strnlen(p, 8);
    for (size_t i = 0; i < n; i++)
        if (p[i] < 0x20 || p[i] > 0x7E) return "";
    return std::string(p, n);
}

const uint32_t kCourseSelect = GD(0x101CC96C);
const uint32_t kMainGame = GD(0x101E7D7C);
const uint32_t kSaveMgr = GD(0x101E7DA4);
const uint32_t kScene = GD(0x101E7B28);
const uint32_t kFaderBusy = GC(0x02983B28);
const uint32_t kCreatorTitle = GC(0x0202B51C);
const uint32_t kCreatorFileSelect = GC(0x0298AD3C);
const uint32_t kCreatorSaveSelect = GC(0x024C11F4);
const uint32_t kCreatorMenu = GC(0x0202B61C);
constexpr uint32_t kPlayerActor = guest_view::kPlayerActorBase;
constexpr uint32_t kPosX = 0x6C, kPosY = 0x70, kPosZ = 0x74;
constexpr uint32_t kSaveDataOff = 0x24;
constexpr uint32_t kSceneCreator = 0x58;
constexpr uint32_t kSceneNext = 0x5C;
constexpr uint32_t kSceneFader = 0x68;

bool in_mem2(uint32_t a) { return a >= mem::kMem2Start && a < mem::kMem2End; }

struct CallScope {
    Cpu* c;
    Cpu saved;
    explicit CallScope(Cpu* cpu) : c(cpu), saved(*cpu) {}
    ~CallScope() {
        uint32_t core = c->core;
        void* th = c->thread;
        *c = saved;
        c->core = core;
        c->thread = th;
    }
};

enum class Where { None, Course, Map };
struct Live {
    Where where = Where::None;
    uint32_t actor = 0;
    int world = 0, course = 0, section = 0, node = 0;
};

bool fader_idle(Cpu* c, std::string& why) {
    uint32_t scene = ld32(kScene);
    if (!in_mem2(scene)) { why = "the scene is not ready"; return false; }
    if (ld32(scene + kSceneNext) != 0) { why = "a scene transition is in progress"; return false; }
    uint32_t fader = ld32(scene + kSceneFader);
    if (!in_mem2(fader)) { why = "a scene transition is in progress"; return false; }
    CallScope scope(c);
    if (guest_call(c, kFaderBusy, {fader}) != 0) { why = "a scene transition is in progress"; return false; }
    return true;
}

bool describe_place(std::string& why, bool& retry, Live& live) {
    retry = false;
    live = Live{};
    uint32_t course_task = guest_view::course_task();
    uint32_t map = ld32(kCourseSelect);
    if (course_task != 0) {
        uint32_t mgr = guest_view::player_mgr();
        uint32_t actor = mgr ? ld32(mgr + kPlayerActor) : 0;
        if (!in_mem2(actor)) {
            why = "the player is not in the course";
            retry = true;
            return false;
        }
        uint32_t info = guest_view::course_info();
        if (!in_mem2(info)) {
            why = "the course is not ready";
            retry = true;
            return false;
        }
        int world = ld8(info + 0x10);
        int course = ld8(info + 0x11);
        if (world > 8 || course > 255) {
            why = "the course is not ready";
            retry = true;
            return false;
        }
        live.where = Where::Course;
        live.actor = actor;
        live.world = world;
        live.course = course;
        return true;
    }
    if (map != 0) {
        uint32_t game = ld32(kMainGame);
        if (!in_mem2(game)) {
            why = "the map place is not ready";
            retry = true;
            return false;
        }
        int world = (int32_t)ld32(game + 0x19C);
        int section = (int32_t)ld32(game + 0x1A0);
        int node = (int32_t)ld32(game + 0x1A4);
        int course = (int32_t)ld32(game + 0x1A8);
        if (world < 0 || world > 8 || section < 0 || section > 1 || node < 0 || node > 255 || course < -1 || course > 255) {
            why = "the map place is not ready";
            retry = true;
            return false;
        }
        live.where = Where::Map;
        live.world = world;
        live.course = course;
        live.section = section;
        live.node = node;
        return true;
    }
    uint32_t scene = ld32(kScene);
    uint32_t creator = in_mem2(scene) ? ld32(scene + kSceneCreator) : 0;
    if (creator == kCreatorTitle) {
        why = "the title screen is showing";
        retry = true;
        return false;
    }
    if (creator == kCreatorFileSelect || creator == kCreatorSaveSelect) {
        why = "file select is showing";
        retry = true;
        return false;
    }
    why = "no game in progress (start or continue a save file first)";
    retry = true;
    return false;
}

bool player_has_control(Cpu* c, std::string& why) {
    if (!fader_idle(c, why)) return false;
    uint32_t scene = ld32(kScene);
    if (in_mem2(scene) && ld32(scene + kSceneCreator) == kCreatorMenu) { why = "a game menu is open"; return false; }
    return true;
}

bool load_waits(const std::string& why) {
    return why.find("leaving course") != std::string::npos || why.find("busy") != std::string::npos || why == "no guest cpu" ||
           why == "the scene is not ready" || why == "a scene transition is in progress" || why == "a game menu is open" ||
           why == "the map place is not ready";
}

void ensure_cpu(Cpu* c) {
    if (mods::scene::cpu() != c) mods::scene::set_cpu(c);
}

bool copy_savedata(std::vector<uint8_t>& out, std::string& why) {
    uint32_t mgr = ld32(kSaveMgr);
    if (!in_mem2(mgr)) { why = "save data is not loaded"; return false; }
    uint32_t buf = ld32(mgr + kSaveDataOff);
    if (!in_mem2(buf) || (uint64_t)buf + pstate::kNsmbuSaveDataSize > mem::kMem2End) {
        why = "save data is not loaded";
        return false;
    }
    out.resize(pstate::kNsmbuSaveDataSize);
    memcpy(out.data(), mem::ptr(buf), out.size());
    if (out[7] > 2) { why = "save file is not selected"; return false; }
    return true;
}

bool restore_savedata(const pstate::State& s, std::string& why) {
    if (s.savedata.size() != pstate::kNsmbuSaveDataSize) { why = "save data has the wrong size"; return false; }
    if ((int)s.savedata[7] != s.file_slot) { why = "save file does not match this state"; return false; }
    uint32_t mgr = ld32(kSaveMgr);
    if (!in_mem2(mgr)) { why = "save data is not loaded"; return false; }
    uint32_t buf = ld32(mgr + kSaveDataOff);
    if (!in_mem2(buf) || (uint64_t)buf + s.savedata.size() > mem::kMem2End) {
        why = "save data is not loaded";
        return false;
    }
    memcpy(mem::ptr(buf), s.savedata.data(), s.savedata.size());
    return true;
}

std::string meta_value(const char* key) {
    static const std::string meta = [] {
        std::string s;
        if (FILE* f = fopen((config::game_dir + "/meta/meta.xml").c_str(), "rb")) {
            char buf[4096];
            size_t n;
            while ((n = fread(buf, 1, sizeof buf, f)) > 0 && s.size() < (1u << 20)) s.append(buf, n);
            fclose(f);
        }
        return s;
    }();
    std::string open = std::string("<") + key;
    size_t p = meta.find(open);
    if (p == std::string::npos) return "";
    p = meta.find('>', p);
    size_t e = meta.find('<', p);
    if (p == std::string::npos || e == std::string::npos) return "";
    return meta.substr(p + 1, e - p - 1);
}
std::string title_id() { std::string t = meta_value("title_id"); return t.empty() ? "0005000010101d00" : t; }

std::string hex64(uint64_t v) { char b[20]; snprintf(b, sizeof b, "%016llx", (unsigned long long)v); return b; }

std::string now_text() {
    time_t t = time(nullptr);
    struct tm tmv;
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[32];
    strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tmv);
    return buf;
}

struct Arrival {
    std::string place;
    float pos[3]{};
    int world = 0, course = 0, section = 0, node = 0;
    uint64_t frame = 0;
} g_arrival;

bool capture_portable(Cpu* c, pstate::State& s, std::string& why) {
    (void)c;
    bool retry = false;
    Live live;
    if (!describe_place(why, retry, live)) return false;
    (void)retry;
    if (!copy_savedata(s.savedata, why)) return false;
    s.file_slot = s.savedata[7];
    s.place = live.where == Where::Course ? "course" : "map";
    s.world = live.world;
    s.course = live.course;
    s.section = live.section;
    s.node = live.node;
    if (live.where == Where::Course) {
        s.pos[0] = (float)ldf32(live.actor + kPosX);
        s.pos[1] = (float)ldf32(live.actor + kPosY);
        s.pos[2] = (float)ldf32(live.actor + kPosZ);
    }
    char label[16];
    if (s.place == "course") snprintf(label, sizeof label, "%d-%d", s.world + 1, s.course + 1);
    else snprintf(label, sizeof label, "W%d n%d", s.world + 1, s.node);
    s.stage = label;
    s.title_id = title_id();
    s.title_version = (uint32_t)strtoul(meta_value("title_version").c_str(), nullptr, 10);
    s.game_hash = hex64(game_id());
    s.runtime = std::string(build::version()) + " (" + build::commit() + ")";
    s.created = now_text();
    s.controller = input::saved_controller_mode();
    s.player_name.clear();
    return true;
}

void arm_arrival(const pstate::State& s) {
    g_arrival = Arrival{};
    g_arrival.place = s.place;
    g_arrival.world = s.world;
    g_arrival.course = s.course;
    g_arrival.section = s.section;
    g_arrival.node = s.node;
    g_arrival.pos[0] = s.pos[0];
    g_arrival.pos[1] = s.pos[1];
    g_arrival.pos[2] = s.pos[2];
    g_arrival.frame = render::frame_count();
}

bool apply_portable(Cpu* c, const pstate::State& s, std::string& why, bool& retry) {
    retry = false;
    if (s.place != "course" && s.place != "map") { why = "this state has no course or map place"; return false; }
    if (s.place == "course" && mods::scene::story_leave_pending()) {
        if (!restore_savedata(s, why)) return false;
        ensure_cpu(c);
        std::string err;
        if (!mods::scene::load_story_course(s.world, s.course, err)) {
            why = err;
            retry = load_waits(err);
            return false;
        }
        if (s.controller) input::set_saved_controller(s.controller);
        arm_arrival(s);
        return true;
    }
    Live live;
    if (!describe_place(why, retry, live)) return false;
    if (!player_has_control(c, why)) { retry = true; return false; }
    if (!restore_savedata(s, why)) return false;
    ensure_cpu(c);
    if (s.controller) input::set_saved_controller(s.controller);
    if (s.place == "map") {
        if (!nsmbu_apply_map_pose(s.world, s.section, s.node, s.course)) {
            why = "the map place is not ready";
            retry = true;
            return false;
        }
        std::string err;
        if (!mods::scene::open_course_select(err)) {
            why = err;
            retry = load_waits(err);
            return false;
        }
    } else {
        std::string err;
        if (!mods::scene::load_story_course(s.world, s.course, err)) {
            why = err;
            retry = load_waits(err);
            return false;
        }
    }
    arm_arrival(s);
    return true;
}

std::string portable_label(int slot) { return slot > 0 ? "Slot " + std::to_string(slot) : std::string("Portable state"); }

bool read_text(const std::string& path, std::string& out, std::string& why) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) { why = "empty"; return false; }
    out.clear();
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) {
        out.append(buf, n);
        if (out.size() > pstate::kMaxFileSize) { fclose(f); why = "file is too large to be a portable state"; return false; }
    }
    fclose(f);
    return true;
}

bool read_portable(const std::string& path, pstate::State& s, std::string& why) {
    std::string text;
    if (!read_text(path, text, why)) return false;
    if (!pstate::read(text, s, why)) return false;
    if (s.title_id != title_id()) { why = "made with another game (title " + s.title_id + ")"; return false; }
    return true;
}

bool write_portable(const std::string& path, const pstate::State& s, std::string& why) {
    std::string text = pstate::write(s, why);
    if (text.empty()) return false;
    std::string tmp = path + ".tmp";
    FILE* f = fopen(tmp.c_str(), "wb");
    if (!f) { why = "cannot write " + tmp; return false; }
    bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
    ok = fclose(f) == 0 && ok;
    if (ok) ok = host::replace_file(tmp, path);
    else remove(tmp.c_str());
    if (!ok) why = "write failed";
    return ok;
}

struct PendingPortable { std::shared_ptr<pstate::State> s; int slot = 0; std::string path; };
std::atomic<int> g_psave_req{0};
PendingPortable g_pload;
bool g_pload_waiting = false;
std::string g_last_portable;

void do_portable_save(Cpu* c, int slot) {
    pstate::State s;
    std::string why;
    bool retry = false;
    Live live;
    bool ready = describe_place(why, retry, live) && player_has_control(c, why) && capture_portable(c, s, why);
    (void)retry;
    if (!ready) {
        message("Slot %d: not saved (%s)", slot, why.c_str());
        report_done(slot, false, why);
        return;
    }
    std::string path = slot_path(slot, pstate::kExtension);
    if (!write_portable(path, s, why)) {
        message("Slot %d: not saved (%s)", slot, why.c_str());
        report_done(slot, false, why);
        return;
    }
    struct stat st{};
    stat(path.c_str(), &st);
    if (s.place == "course")
        LOG("[savestate] slot %d: portable state written (%lld bytes; %s at %.1f %.1f %.1f, save file %d)", slot, (long long)st.st_size,
            s.stage.c_str(), s.pos[0], s.pos[1], s.pos[2], s.file_slot + 1);
    else
        LOG("[savestate] slot %d: portable state written (%lld bytes; map world %d section %d node %d, save file %d)", slot,
            (long long)st.st_size, s.world + 1, s.section, s.node, s.file_slot + 1);
    render::request_tv_dump(slot_path(slot, "png"), 0);
    {
        std::lock_guard<std::mutex> lk(g_mu);
        g_last_portable = path;
    }
    message("Saved to slot %d (%s)", slot, s.stage.c_str());
    report_done(slot, true, "");
}

void service_portable_load(Cpu* c) {
    PendingPortable p;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        p = g_pload;
    }
    if (!p.s) return;
    std::string why;
    bool retry = false;
    if (!apply_portable(c, *p.s, why, retry)) {
        if (retry) {
            if (!g_pload_waiting) message("%s: waiting to load (%s)", portable_label(p.slot).c_str(), why.c_str());
            g_pload_waiting = true;
            return;
        }
        message("%s: cannot load (%s)", portable_label(p.slot).c_str(), why.c_str());
    } else {
        const char* where = p.s->place == "map" ? "map" : "course";
        LOG("[savestate] %s: portable state applied (%s %s, save file %d)", portable_label(p.slot).c_str(), where, p.s->stage.c_str(),
            p.s->file_slot + 1);
        message("Loaded %s (%s)", p.slot ? ("slot " + std::to_string(p.slot)).c_str() : "portable state", p.s->stage.c_str());
        std::lock_guard<std::mutex> lk(g_mu);
        g_last_portable = p.path;
        g_last_load_frame = render::frame_count();
        g_last_load_step = interp::logic_steps();
        g_last_load_counter = ld32(GD(0x101FF560));
    }
    g_pload_waiting = false;
    std::lock_guard<std::mutex> lk(g_mu);
    g_pload = PendingPortable{};
}

void watch_arrival(Cpu* c) {
    if (g_arrival.place.empty()) return;
    uint64_t now = render::frame_count();
    if (now <= g_arrival.frame) return;
    if (now - g_arrival.frame > 30 * 60) {
        LOG("[savestate] portable load: did not arrive (%s)", g_arrival.place.c_str());
        g_arrival = Arrival{};
        return;
    }
    if (g_arrival.place == "course") {
        uint32_t task = guest_view::course_task();
        uint32_t mgr = guest_view::player_mgr();
        uint32_t actor = mgr ? ld32(mgr + kPlayerActor) : 0;
        if (task == 0 || !in_mem2(actor)) return;
        stf32(actor + kPosX, g_arrival.pos[0]);
        stf32(actor + kPosY, g_arrival.pos[1]);
        stf32(actor + kPosZ, g_arrival.pos[2]);
        LOG("[savestate] portable load: course %d-%d at %.1f %.1f %.1f", g_arrival.world + 1, g_arrival.course + 1, g_arrival.pos[0],
            g_arrival.pos[1], g_arrival.pos[2]);
        g_arrival = Arrival{};
        return;
    }
    std::string why;
    if (!fader_idle(c, why) || ld32(kCourseSelect) == 0) return;
    if (!nsmbu_apply_map_pose(g_arrival.world, g_arrival.section, g_arrival.node, g_arrival.course)) return;
    LOG("[savestate] portable load: map world %d section %d node %d", g_arrival.world + 1, g_arrival.section, g_arrival.node);
    g_arrival = Arrival{};
}

struct Timed { uint64_t frame; int slot; };
std::vector<Timed> parse_timed(env::Var var) {
    std::vector<Timed> v;
    const char* e = (var)();
    unsigned long long f;
    int s, n;
    while (e && sscanf(e, "%llu:%d%n", &f, &s, &n) == 2) {
        v.push_back({f, s});
        e += n;
        if (*e != ',') break;
        e++;
    }
    return v;
}

SlotInfo portable_slot_info(int slot) {
    SlotInfo info;
    info.path = slot_path(slot, pstate::kExtension);
    std::string text, why;
    if (!read_text(info.path, text, why)) {
        info.used = why != "empty";
        info.compatible = false;
        return info;
    }
    info.used = true;
    pstate::State s;
    info.compatible = pstate::read(text, s, why) && s.title_id == title_id();
    if (info.compatible) {
        static const char* mon[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
        int y, mo, d;
        char rest[16];
        if (sscanf(s.created.c_str(), "%d-%d-%d %15s", &y, &mo, &d, rest) == 4 && mo >= 1 && mo <= 12) {
            char buf[48];
            snprintf(buf, sizeof buf, "%s %02d %s", mon[mo - 1], d, rest);
            info.when = buf;
        } else
            info.when = s.created;
        info.area = s.stage;
        info.controller = pstate::controller_label(s.controller);
    }
    return info;
}

}

SlotInfo slot_info(int slot) {
    SlotInfo info = portable_slot_info(slot);
    struct stat st{};
    if (stat(slot_path(slot, "bin").c_str(), &st) == 0) {
        info.legacy_full_state = true;
        info.legacy_full_state_bytes = (uint64_t)st.st_size;
    }
    return info;
}

void request_save_portable(int slot) {
    if (slot < 1 || slot > kSlots) return;
    g_psave_req = slot;
}

void request_save(int slot, std::function<void(bool ok, const std::string& why)> done) {
    if (slot < 1 || slot > kSlots) {
        if (done) done(false, "no such slot");
        return;
    }
    {
        std::lock_guard<std::mutex> lk(g_mu);
        g_done_slot = slot;
        g_done = std::move(done);
    }
    g_psave_req = slot;
}

void request_save(int slot) { request_save(slot, nullptr); }

bool in_gameplay() { return quitprompt::gameplay_stage(stage_name()); }

void request_load_portable_file(const std::string& path) {
    auto s = std::make_shared<pstate::State>();
    std::string why;
    if (!read_portable(path, *s, why)) {
        message("Portable state: %s", why.c_str());
        return;
    }
    if (s->runtime != std::string(build::version()) + " (" + build::commit() + ")")
        LOG("[savestate] portable state from %s (this build: %s %s)", s->runtime.c_str(), build::version(), build::commit());
    int slot = 0;
    for (int i = 1; i <= kSlots; i++)
        if (path == slot_path(i, pstate::kExtension)) slot = i;
    std::lock_guard<std::mutex> lk(g_mu);
    g_pload = PendingPortable{s, slot, path};
}

void request_load(int slot) {
    if (slot < 1 || slot > kSlots) return;
    request_load_portable_file(slot_path(slot, pstate::kExtension));
}

std::string bug_report_text() {
    std::string pstate_path;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        pstate_path = g_last_portable;
    }
    if (pstate_path.empty()) {
        std::filesystem::file_time_type best{};
        for (int i = 1; i <= kSlots; i++) {
            std::error_code ec;
            std::string p = slot_path(i, pstate::kExtension);
            auto t = std::filesystem::last_write_time(p, ec);
            if (!ec && (pstate_path.empty() || t > best)) {
                best = t;
                pstate_path = p;
            }
        }
    }
    std::string save = config::save_dir + "/user/rp_personal_savedata.dat";
    std::string common = config::save_dir + "/common/rp_savedata.dat";
    auto absolute = [](const std::string& p) {
        std::error_code ec;
        auto a = std::filesystem::absolute(p, ec);
        return ec ? p : a.lexically_normal().string();
    };
    if (!pstate_path.empty()) pstate_path = absolute(pstate_path);
    save = absolute(save);
    common = absolute(common);
    std::string out;
    if (!pstate_path.empty()) out += "Portable save state (attach): " + pstate_path + "\n";
    else out += "Portable save state: none yet (Save a state first: it is small and contains no game data)\n";
    out += "Save files (attach): " + save + " and " + common + "\n";
    return out;
}

bool read_live_savedata(std::vector<uint8_t>& out, std::string& why) { return copy_savedata(out, why); }

bool write_live_savedata(const std::vector<uint8_t>& data, std::string& why) {
    if (data.size() != pstate::kNsmbuSaveDataSize) {
        why = "save data has the wrong size";
        return false;
    }
    pstate::State s;
    s.savedata = data;
    s.file_slot = data[7];
    return restore_savedata(s, why);
}

void notice(const std::string& text) { message("%s", text.c_str()); }

std::string last_message() {
    std::lock_guard<std::mutex> lk(g_mu);
    if (g_message.empty() || std::chrono::steady_clock::now() - g_message_time > std::chrono::seconds(g_message.size() > 60 ? 7 : 4))
        return "";
    return g_message;
}

uint32_t last_load_counter() { return g_last_load_counter.load(); }
uint64_t last_load_frame() { return g_last_load_frame.load(); }
uint64_t last_load_step() { return g_last_load_step.load(); }

std::string states_dir() { return state_dir(); }

void service(Cpu* c) {
    static const std::vector<Timed> load_at = parse_timed(env::STATE_LOAD_AT), psave_at = parse_timed(env::PORTABLE_SAVE_AT),
                                    pload_at = parse_timed(env::PORTABLE_LOAD_AT);
    if (!load_at.empty() || !psave_at.empty() || !pload_at.empty()) {
        static uint64_t last = 0;
        uint64_t f = render::frame_count();
        for (auto& t : load_at)
            if (t.frame > last && t.frame <= f) request_load(t.slot);
        for (auto& t : psave_at)
            if (t.frame > last && t.frame <= f) request_save_portable(t.slot);
        for (auto& t : pload_at)
            if (t.frame > last && t.frame <= f) request_load_portable_file(slot_path(t.slot, pstate::kExtension));
        last = f;
    }
    static bool env_load = [] {
        if (const char* e = env::PORTABLE_LOAD()) request_load_portable_file(e);
        return true;
    }();
    (void)env_load;
    if (int slot = g_psave_req.exchange(0)) do_portable_save(c, slot);
    service_portable_load(c);
    watch_arrival(c);
}

}
