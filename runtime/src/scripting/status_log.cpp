#include "scripting/status_log.h"

#include <cstdio>
#include <cstring>

#include "core/env.h"
#include "core/runtime.h"
#include "hooks/map_menu_settings.h"
#include "mods/sdk/nsmbu.h"
#include "overlay/overlay.h"
#include "scripting/scripting_ctl.h"

namespace status_log {
namespace {

bool logging_enabled() {
    if (env::STATUS_LOG()) return true;
    return scripting_ctl::active();
}

struct Snap {
    char scene[32] = {};
    char pack[16] = {};
    char entering[16] = {};
    int8_t map = -1;    // -1 unknown, 0/1 known
    int8_t course = -1;
    int8_t area = -1;
    int8_t file = -1;
    int8_t map_players = -1;
    int8_t overlay = -1;
    char tab[24] = {};
    int8_t menu = -1;
    int16_t cursor = -1;
    char menu_sel[32] = {};

    bool same(const Snap& o) const {
        return std::strcmp(scene, o.scene) == 0 && std::strcmp(pack, o.pack) == 0 &&
               std::strcmp(entering, o.entering) == 0 && map == o.map && course == o.course && area == o.area &&
               file == o.file && map_players == o.map_players && overlay == o.overlay &&
               std::strcmp(tab, o.tab) == 0 && menu == o.menu && cursor == o.cursor &&
               std::strcmp(menu_sel, o.menu_sel) == 0;
    }
};

void copy_text(char* out, size_t n, const std::string& text) {
    if (n == 0) return;
    std::snprintf(out, n, "%s", text.c_str());
}

void fill_scene(Snap& s) {
    mods::scene::SceneReport scene;
    mods::scene::scene_report(scene);
    copy_text(s.scene, sizeof s.scene, scene.scene.empty() ? "-" : scene.scene);
    copy_text(s.pack, sizeof s.pack, scene.pack);
    copy_text(s.entering, sizeof s.entering, scene.entering);
    s.map = scene.map_known ? (scene.map ? 1 : 0) : -1;
    s.course = scene.course_known ? (scene.course ? 1 : 0) : -1;
    s.area = scene.area_known ? (scene.area ? 1 : 0) : -1;
    s.file = scene.file_known ? (int8_t)scene.file : -1;
    s.map_players = scene.map_players_known ? (int8_t)scene.map_players : -1;
}

void fill_ui(Snap& s) {
    s.overlay = overlay::is_open() ? 1 : 0;
    const char* tab = overlay::settings_tab();
    copy_text(s.tab, sizeof s.tab, tab && tab[0] ? tab : "-");
    map_menu::MenuProbe menu;
    map_menu::probe(menu);
    s.menu = menu.open ? 1 : 0;
    s.cursor = menu.open ? menu.cursor : -1;
    s.menu_sel[0] = 0;
    if (menu.open && menu.cursor >= 0 && menu.cursor < menu.count) {
        copy_text(s.menu_sel, sizeof s.menu_sel, menu.buttons[menu.cursor].name);
    }
}

void append_flag(char* out, size_t n, const char* key, int8_t v) {
    if (v < 0) return;
    const size_t used = std::strlen(out);
    if (used >= n - 1) return;
    std::snprintf(out + used, n - used, " %s=%d", key, (int)v);
}

void append_text(char* out, size_t n, const char* key, const char* value) {
    if (!value || !value[0] || (value[0] == '-' && !value[1])) return;
    const size_t used = std::strlen(out);
    if (used >= n - 1) return;
    std::snprintf(out + used, n - used, " %s=%s", key, value);
}

void append_int(char* out, size_t n, const char* key, int v) {
    if (v < 0) return;
    const size_t used = std::strlen(out);
    if (used >= n - 1) return;
    std::snprintf(out + used, n - used, " %s=%d", key, v);
}

void emit(const Snap& s, uint64_t step) {
    char body[384];
    std::snprintf(body, sizeof body, "step=%llu scene=%s", (unsigned long long)step, s.scene);
    append_text(body, sizeof body, "pack", s.pack);
    append_text(body, sizeof body, "entering", s.entering);
    append_flag(body, sizeof body, "map", s.map);
    append_flag(body, sizeof body, "course", s.course);
    append_flag(body, sizeof body, "area", s.area);
    append_int(body, sizeof body, "file", s.file);
    append_int(body, sizeof body, "map_players", s.map_players);
    append_flag(body, sizeof body, "overlay", s.overlay);
    if (s.overlay > 0) append_text(body, sizeof body, "tab", s.tab);
    append_flag(body, sizeof body, "menu", s.menu);
    if (s.menu > 0) {
        append_int(body, sizeof body, "cursor", s.cursor);
        append_text(body, sizeof body, "btn", s.menu_sel);
    }
    LOG("[status] %s", body);
}

} // namespace

void on_logic_step(uint64_t step) {
    if (!logging_enabled()) return;
    static uint64_t last_step = ~0ull;
    if (step == last_step) return;
    last_step = step;

    Snap now{};
    fill_scene(now);
    fill_ui(now);

    static Snap prev{};
    static bool have = false;
    if (have && now.same(prev)) return;
    prev = now;
    have = true;
    emit(now, step);
}

} // namespace status_log
