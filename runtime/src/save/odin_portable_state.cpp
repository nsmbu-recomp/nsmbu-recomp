#include "core/odin_log.h"
#include "save/portable_state.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" uint32_t pstate_crc32(const uint8_t* data, size_t n, uint32_t crc);
extern "C" void pstate_seal_savedata(uint8_t* block, size_t n);
extern "C" void pstate_seal_nsmbu_savedata(uint8_t* block, size_t n);
extern "C" bool pstate_nsmbu_savedata_ok(const uint8_t* data, size_t n);
extern "C" bool pstate_blob_check(const char* text, char* why, size_t why_cap);
extern "C" void pstate_savedata_ok(const uint8_t* block, size_t n, int* out);
extern "C" void pstate_lines(const char* text, int n, int* body_n, char* why, int why_cap, char* ck, int ck_cap, int* pair_n, uint8_t* blob, int blob_cap, int* ok, int* fail);
extern "C" void pstate_unhex(const char* text, int n, uint8_t* out, int out_cap, int* out_n, int* mode, int* fail);
extern "C" void pstate_parse_floats(const char* text, int n, int count, float* out, int* ok, int* fail);
extern "C" void pstate_parse_int(const char* text, int n, long long* out, int* ok, int* fail);
extern "C" void pstate_hex(const uint8_t* data, int n, uint8_t* out, int out_cap, int* out_n, int* fail);
extern "C" void pstate_clean(const char* text, int n, char* out, int out_cap, int* out_n, int* fail);
extern "C" void pstate_fnum(float value, char* out, int out_cap, int* out_n, int* fail);
extern "C" void pstate_read(const char* text, int n, uint8_t* out, int out_cap, int* out_n, int* ok, int* fail);
extern "C" void pstate_write(
    int format, uint32_t title_version, const char* title_id, int title_id_n, const char* game_hash, int game_hash_n,
    const char* runtime_text, int runtime_n, const char* created, int created_n, const char* player_name, int player_name_n,
    const char* place, int place_n, const char* stage, int stage_n, int controller, int file_slot, int world, int course,
    int section, int node, int start_point, int start_room, int layer, int room, int angle_y, int player_proc, int on_ship,
    int has_ship, int ship_angle_y, int date, float pos0, float pos1, float pos2, float ship0, float ship1, float ship2,
    float time_of_day, const uint8_t* savedata, int savedata_n, const uint8_t* hd_player, int hd_player_n,
    const uint8_t* hd_status, int hd_status_n, const uint8_t* hd_event, int hd_event_n, const uint8_t* hd_map, int hd_map_n,
    char* out, int out_cap, char* why, int why_cap, int* out_n, int* ok, int* fail);
#endif

static bool lines_span(const uint8_t*& p, const uint8_t* end, std::string& out) {
    if (end - p < 4) return false;
    const uint32_t n = (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
    p += 4;
    if (n > (uint32_t)(end - p)) return false;
    out.assign(reinterpret_cast<const char*>(p), n);
    p += n;
    return true;
}

static bool lines_decode(const char* text, size_t n, std::string& why, std::string& body, std::string& checksum,
                         std::vector<std::pair<std::string, std::string>>& kv, bool* ok) {
#if NSMBU_HAS_ODIN
    if (!ok) return false;
    char why_buf[256] = {}, ck_buf[256] = {};
    int body_n = 0, pair_n = 0, good = 0, fail = 0;
    std::vector<uint8_t> blob(128 * 1024);
    pstate_lines(n ? text : "", (int)n, &body_n, why_buf, (int)sizeof why_buf, ck_buf, (int)sizeof ck_buf, &pair_n, blob.data(), (int)blob.size(), &good, &fail);
    if (fail || body_n < 0 || body_n > (int)n || pair_n < 0 || pair_n > 256) return false;
    why = why_buf;
    checksum = ck_buf;
    body.assign(n ? text : "", (size_t)body_n);
    kv.clear();
    const uint8_t* p = blob.data();
    const uint8_t* end = p + blob.size();
    for (int i = 0; i < pair_n; ++i) {
        std::string key, value;
        if (!lines_span(p, end, key) || !lines_span(p, end, value)) return false;
        kv.push_back({key, value});
    }
    *ok = good != 0;
    return true;
#else
    (void)text; (void)n; (void)why; (void)body; (void)checksum; (void)kv; (void)ok;
    return false;
#endif
}

bool pstate::odin_take_crc32(const void* data, size_t n, uint32_t crc, uint32_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("crc32");
    const uint8_t* bytes = n != 0 ? static_cast<const uint8_t*>(data) : nullptr;
    *out = pstate_crc32(bytes, n, crc);
    return true;
#else
    (void)data;
    (void)n;
    (void)crc;
    (void)out;
    return false;
#endif
}

bool pstate::odin_take_seal_savedata(std::vector<uint8_t>& block) {
#if NSMBU_HAS_ODIN
    odin_only_log("seal_savedata");
    pstate_seal_savedata(block.empty() ? nullptr : block.data(), block.size());
    return true;
#else
    (void)block;
    return false;
#endif
}

bool pstate::odin_take_savedata_ok(const uint8_t* data, size_t n, int* out) {
#if NSMBU_HAS_ODIN
    if (!out) return false;
    odin_only_log("savedata_checksum_ok");
    pstate_savedata_ok(data, n, out);
    return true;
#else
    (void)data;
    (void)n;
    (void)out;
    return false;
#endif
}

static bool unhex_decode(const char* text, size_t n, std::vector<uint8_t>& bytes, int* mode) {
#if NSMBU_HAS_ODIN
    if (!mode || n > 262144) return false;
    std::vector<uint8_t> out(n / 2 + 1);
    int got = 0, fail = 0;
    pstate_unhex(n ? text : "", (int)n, out.data(), (int)out.size(), &got, mode, &fail);
    if (fail || got < 0 || got > (int)out.size()) return false;
    bytes.assign(out.begin(), out.begin() + got);
    return true;
#else
    (void)text; (void)n; (void)bytes; (void)mode;
    return false;
#endif
}

static bool parse_floats_decode(const char* text, size_t n, float* out, int count, bool* ok) {
#if NSMBU_HAS_ODIN
    if (!ok || n > 4096 || count < 0 || count > 8) return false;
    int got = 0, fail = 0;
    float tmp[8] = {};
    pstate_parse_floats(n ? text : "", (int)n, count, tmp, &got, &fail);
    if (fail) return false;
    if (got && count > 0 && out) std::memcpy(out, tmp, (size_t)count * sizeof(float));
    *ok = got != 0;
    return true;
#else
    (void)text; (void)n; (void)out; (void)count; (void)ok;
    return false;
#endif
}

static const char* bytes_of(const std::string& v) { return v.empty() ? "" : v.data(); }
static const uint8_t* blob_of(const std::vector<uint8_t>& v) { return v.empty() ? nullptr : v.data(); }

static bool write_decode(const pstate::State& s, std::string& file, std::string& why, bool* ok) {
#if NSMBU_HAS_ODIN
    if (!ok) return false;
    std::vector<char> out(256 * 1024);
    std::vector<char> detail(512);
    detail[0] = 0;
    int got_n = 0, got = 0, fail = 0;
    pstate_write(
        s.format, s.title_version, bytes_of(s.title_id), (int)s.title_id.size(), bytes_of(s.game_hash), (int)s.game_hash.size(),
        bytes_of(s.runtime), (int)s.runtime.size(), bytes_of(s.created), (int)s.created.size(), bytes_of(s.player_name),
        (int)s.player_name.size(), bytes_of(s.place), (int)s.place.size(), bytes_of(s.stage), (int)s.stage.size(), s.controller,
        s.file_slot, s.world, s.course, s.section, s.node, s.start_point, s.start_room, s.layer, s.room, s.angle_y, s.player_proc,
        s.on_ship ? 1 : 0, s.has_ship ? 1 : 0, s.ship_angle_y, s.date, s.pos[0], s.pos[1], s.pos[2], s.ship_pos[0], s.ship_pos[1],
        s.ship_pos[2], s.time_of_day, blob_of(s.savedata), (int)s.savedata.size(), blob_of(s.hd_player), (int)s.hd_player.size(),
        blob_of(s.hd_status), (int)s.hd_status.size(), blob_of(s.hd_event), (int)s.hd_event.size(), blob_of(s.hd_map),
        (int)s.hd_map.size(), out.data(), (int)out.size(), detail.data(), (int)detail.size(), &got_n, &got, &fail);
    if (fail || got_n < 0 || got_n >= (int)out.size()) return false;
    if (got) file.assign(out.data(), (size_t)got_n);
    else file.clear();
    why.assign(detail.data());
    *ok = got != 0;
    return true;
#else
    (void)s; (void)file; (void)why; (void)ok;
    return false;
#endif
}

bool pstate::odin_take_write(const State& s, std::string& file, std::string& why, bool* ok) {
#if NSMBU_HAS_ODIN
    if (!write_decode(s, file, why, ok)) return false;
    odin_only_log("write");
    return true;
#else
    (void)s; (void)file; (void)why; (void)ok;
    return false;
#endif
}

void pstate::odin_compare_write(const State& s, const std::string& cxx_file, const std::string& cxx_why) {
#if NSMBU_HAS_ODIN
    std::string file, why;
    bool ok = false;
    if (!write_decode(s, file, why, &ok)) return;
    const bool cxx_ok = !cxx_file.empty();
    if (ok != cxx_ok || file != cxx_file || (!cxx_ok && why != cxx_why))
        log_msg("[odin] DIFFER write cpp=%d odin=%d", cxx_ok ? 1 : 0, ok ? 1 : 0);
#else
    (void)s; (void)cxx_file; (void)cxx_why;
#endif
}

static bool take_u32(const uint8_t*& p, const uint8_t* end, uint32_t& v) {
    if (p + 4 > end) return false;
    v = (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
    p += 4;
    return true;
}
static bool take_i32(const uint8_t*& p, const uint8_t* end, int& v) {
    uint32_t u = 0;
    if (!take_u32(p, end, u)) return false;
    v = (int)(int32_t)u;
    return true;
}
static bool take_f32(const uint8_t*& p, const uint8_t* end, float& v) {
    uint32_t u = 0;
    if (!take_u32(p, end, u)) return false;
    std::memcpy(&v, &u, sizeof v);
    return true;
}
static bool take_text(const uint8_t*& p, const uint8_t* end, std::string& s) {
    uint32_t n = 0;
    if (!take_u32(p, end, n) || p + n > end) return false;
    s.assign(reinterpret_cast<const char*>(p), n);
    p += n;
    return true;
}
static bool take_blob(const uint8_t*& p, const uint8_t* end, std::vector<uint8_t>& s) {
    uint32_t n = 0;
    if (!take_u32(p, end, n) || p + n > end) return false;
    s.assign(p, p + n);
    p += n;
    return true;
}

static bool read_decode(const char* text, size_t n, pstate::State& out, std::string& why, bool* ok) {
#if NSMBU_HAS_ODIN
    if (!ok || n > 1024 * 1024) return false;
    std::vector<uint8_t> pack(128 * 1024);
    int got_n = 0, got = 0, fail = 0;
    pstate_read(n ? text : "", (int)n, pack.data(), (int)pack.size(), &got_n, &got, &fail);
    if (fail || got_n < 0 || got_n > (int)pack.size()) return false;
    const uint8_t* p = pack.data();
    const uint8_t* end = p + got_n;
    if (!got) {
        uint32_t len = 0;
        if (!take_u32(p, end, len) || p + len > end) return false;
        why.assign(reinterpret_cast<const char*>(p), len);
        out = pstate::State{};
        *ok = false;
        return true;
    }
    pstate::State s;
    if (!take_i32(p, end, s.format) || !take_u32(p, end, s.title_version)) return false;
    if (!take_i32(p, end, s.controller) || !take_i32(p, end, s.file_slot) || !take_i32(p, end, s.world) || !take_i32(p, end, s.course))
        return false;
    if (!take_i32(p, end, s.section) || !take_i32(p, end, s.node)) return false;
    if (!take_i32(p, end, s.start_point) || !take_i32(p, end, s.start_room) || !take_i32(p, end, s.layer) || !take_i32(p, end, s.room))
        return false;
    if (!take_i32(p, end, s.angle_y) || !take_i32(p, end, s.player_proc) || !take_i32(p, end, s.ship_angle_y) || !take_i32(p, end, s.date))
        return false;
    int ship = 0, has = 0;
    if (!take_i32(p, end, ship) || !take_i32(p, end, has)) return false;
    s.on_ship = ship != 0;
    s.has_ship = has != 0;
    if (!take_f32(p, end, s.pos[0]) || !take_f32(p, end, s.pos[1]) || !take_f32(p, end, s.pos[2])) return false;
    if (!take_f32(p, end, s.ship_pos[0]) || !take_f32(p, end, s.ship_pos[1]) || !take_f32(p, end, s.ship_pos[2]) || !take_f32(p, end, s.time_of_day))
        return false;
    if (!take_text(p, end, s.title_id) || !take_text(p, end, s.game_hash) || !take_text(p, end, s.runtime) || !take_text(p, end, s.created))
        return false;
    if (!take_text(p, end, s.player_name) || !take_text(p, end, s.place) || !take_text(p, end, s.stage)) return false;
    if (!take_blob(p, end, s.savedata) || !take_blob(p, end, s.hd_player) || !take_blob(p, end, s.hd_status) || !take_blob(p, end, s.hd_event) ||
        !take_blob(p, end, s.hd_map))
        return false;
    if (p != end) return false;
    out = std::move(s);
    why.clear();
    *ok = true;
    return true;
#else
    (void)text; (void)n; (void)out; (void)why; (void)ok;
    return false;
#endif
}

static bool same_state(const pstate::State& a, const pstate::State& b) {
    return a.format == b.format && a.title_version == b.title_version && a.title_id == b.title_id && a.game_hash == b.game_hash &&
           a.runtime == b.runtime && a.created == b.created && a.controller == b.controller && a.file_slot == b.file_slot &&
           a.player_name == b.player_name && a.place == b.place && a.world == b.world && a.course == b.course && a.section == b.section &&
           a.node == b.node && a.stage == b.stage && a.start_point == b.start_point && a.start_room == b.start_room && a.layer == b.layer &&
           a.room == b.room && a.pos[0] == b.pos[0] && a.pos[1] == b.pos[1] && a.pos[2] == b.pos[2] && a.angle_y == b.angle_y &&
           a.player_proc == b.player_proc && a.on_ship == b.on_ship && a.has_ship == b.has_ship && a.ship_pos[0] == b.ship_pos[0] &&
           a.ship_pos[1] == b.ship_pos[1] && a.ship_pos[2] == b.ship_pos[2] && a.ship_angle_y == b.ship_angle_y && a.time_of_day == b.time_of_day &&
           a.date == b.date && a.savedata == b.savedata && a.hd_player == b.hd_player && a.hd_status == b.hd_status && a.hd_event == b.hd_event &&
           a.hd_map == b.hd_map;
}

bool pstate::odin_take_read(const char* text, size_t n, State& out, std::string& why, bool* ok) {
#if NSMBU_HAS_ODIN
    if (!read_decode(text, n, out, why, ok)) return false;
    odin_only_log("read");
    return true;
#else
    (void)text; (void)n; (void)out; (void)why; (void)ok;
    return false;
#endif
}

void pstate::odin_compare_read(const char* text, size_t n, bool cxx, const State& cxx_state, const std::string& cxx_why) {
#if NSMBU_HAS_ODIN
    State loaded;
    std::string why;
    bool ok = false;
    if (!read_decode(text, n, loaded, why, &ok)) return;
    if (ok != cxx || (ok && !same_state(loaded, cxx_state)) || (!ok && why != cxx_why))
        log_msg("[odin] DIFFER read cpp=%d odin=%d", cxx ? 1 : 0, ok ? 1 : 0);
#else
    (void)text; (void)n; (void)cxx; (void)cxx_state; (void)cxx_why;
#endif
}

static bool fnum_decode(float value, std::string& out) {
#if NSMBU_HAS_ODIN
    char buf[64];
    int got = 0, fail = 0;
    pstate_fnum(value, buf, (int)sizeof buf, &got, &fail);
    if (fail || got < 0 || got >= (int)sizeof buf) return false;
    out.assign(buf, (size_t)got);
    return true;
#else
    (void)value; (void)out;
    return false;
#endif
}

bool pstate::odin_take_fnum(float value, std::string& out) {
#if NSMBU_HAS_ODIN
    if (!fnum_decode(value, out)) return false;
    odin_only_log("fnum");
    return true;
#else
    (void)value; (void)out;
    return false;
#endif
}

void pstate::odin_compare_fnum(float value, const std::string& cxx) {
#if NSMBU_HAS_ODIN
    std::string odin;
    if (!fnum_decode(value, odin)) return;
    if (odin != cxx) log_msg("[odin] DIFFER fnum cpp=%s odin=%s", cxx.c_str(), odin.c_str());
#else
    (void)value; (void)cxx;
#endif
}

static bool clean_decode(const char* text, size_t n, std::string& out) {
#if NSMBU_HAS_ODIN
    if (n > 4096) return false;
    char buf[128];
    int got = 0, fail = 0;
    pstate_clean(n ? text : "", (int)n, buf, (int)sizeof buf, &got, &fail);
    if (fail || got < 0 || got > (int)sizeof buf) return false;
    out.assign(buf, (size_t)got);
    return true;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

bool pstate::odin_take_clean(const char* text, size_t n, std::string& out) {
#if NSMBU_HAS_ODIN
    if (!clean_decode(text, n, out)) return false;
    odin_only_log("clean");
    return true;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

void pstate::odin_compare_clean(const char* text, size_t n, const std::string& cxx) {
#if NSMBU_HAS_ODIN
    std::string odin;
    if (!clean_decode(text, n, odin)) return;
    if (odin != cxx) log_msg("[odin] DIFFER clean cpp=%zu odin=%zu", cxx.size(), odin.size());
#else
    (void)text; (void)n; (void)cxx;
#endif
}

static bool hex_decode(const uint8_t* data, size_t n, std::string& out) {
#if NSMBU_HAS_ODIN
    if (n > 131072) return false;
    std::vector<uint8_t> buf(n * 2 + 1);
    int got = 0, fail = 0;
    pstate_hex(n ? data : nullptr, (int)n, buf.data(), (int)buf.size(), &got, &fail);
    if (fail || got < 0 || got > (int)n * 2) return false;
    out.assign(reinterpret_cast<const char*>(buf.data()), (size_t)got);
    return true;
#else
    (void)data; (void)n; (void)out;
    return false;
#endif
}

bool pstate::odin_take_hex(const uint8_t* data, size_t n, std::string& out) {
#if NSMBU_HAS_ODIN
    if (!hex_decode(data, n, out)) return false;
    odin_only_log("hex");
    return true;
#else
    (void)data; (void)n; (void)out;
    return false;
#endif
}

void pstate::odin_compare_hex(const uint8_t* data, size_t n, const std::string& cxx) {
#if NSMBU_HAS_ODIN
    std::string odin;
    if (!hex_decode(data, n, odin)) return;
    if (odin != cxx) log_msg("[odin] DIFFER hex cpp=%zu odin=%zu", cxx.size(), odin.size());
#else
    (void)data; (void)n; (void)cxx;
#endif
}

static bool parse_int_decode(const char* text, size_t n, long long* out, bool* ok) {
#if NSMBU_HAS_ODIN
    if (!ok || !out || n > 4096) return false;
    int got = 0, fail = 0;
    long long value = 0;
    pstate_parse_int(n ? text : "", (int)n, &value, &got, &fail);
    if (fail) return false;
    if (got) *out = value;
    *ok = got != 0;
    return true;
#else
    (void)text; (void)n; (void)out; (void)ok;
    return false;
#endif
}

bool pstate::odin_take_parse_int(const char* text, size_t n, long long* out, bool* ok) {
#if NSMBU_HAS_ODIN
    if (!parse_int_decode(text, n, out, ok)) return false;
    odin_only_log("parse_int");
    return true;
#else
    (void)text; (void)n; (void)out; (void)ok;
    return false;
#endif
}

void pstate::odin_compare_parse_int(const char* text, size_t n, long long cxx_value, bool cxx) {
#if NSMBU_HAS_ODIN
    long long value = 0;
    bool ok = false;
    if (!parse_int_decode(text, n, &value, &ok)) return;
    if (ok != cxx || (ok && value != cxx_value))
        log_msg("[odin] DIFFER parse_int cpp=%d odin=%d", cxx ? 1 : 0, ok ? 1 : 0);
#else
    (void)text; (void)n; (void)cxx_value; (void)cxx;
#endif
}

bool pstate::odin_take_parse_floats(const char* text, size_t n, float* out, int count, bool* ok) {
#if NSMBU_HAS_ODIN
    if (!parse_floats_decode(text, n, out, count, ok)) return false;
    odin_only_log("parse_floats");
    return true;
#else
    (void)text; (void)n; (void)out; (void)count; (void)ok;
    return false;
#endif
}

void pstate::odin_compare_parse_floats(const char* text, size_t n, const float* cxx_out, int count, bool cxx) {
#if NSMBU_HAS_ODIN
    float odin[8] = {};
    bool ok = false;
    if (!parse_floats_decode(text, n, odin, count, &ok)) return;
    const bool same = ok == cxx && (!ok || count <= 0 || std::memcmp(odin, cxx_out, (size_t)count * sizeof(float)) == 0);
    if (!same) log_msg("[odin] DIFFER parse_floats cpp=%d odin=%d", cxx ? 1 : 0, ok ? 1 : 0);
#else
    (void)text; (void)n; (void)cxx_out; (void)count; (void)cxx;
#endif
}

bool pstate::odin_take_unhex(const char* text, size_t n, std::vector<uint8_t>& bytes, int* mode) {
#if NSMBU_HAS_ODIN
    if (!unhex_decode(text, n, bytes, mode)) return false;
    odin_only_log("unhex");
    return true;
#else
    (void)text; (void)n; (void)bytes; (void)mode;
    return false;
#endif
}

void pstate::odin_compare_unhex(const char* text, size_t n, const std::vector<uint8_t>& before, bool cxx, const std::vector<uint8_t>& after) {
#if NSMBU_HAS_ODIN
    std::vector<uint8_t> bytes;
    int mode = 1;
    if (!unhex_decode(text, n, bytes, &mode)) return;
    std::vector<uint8_t> odin = before;
    const bool ok = mode == 0;
    if (mode == 0 || mode == 2) odin.swap(bytes);
    if (ok != cxx || odin != after)
        log_msg("[odin] DIFFER unhex cpp=%d odin=%d", cxx ? 1 : 0, ok ? 1 : 0);
#else
    (void)text; (void)n; (void)before; (void)cxx; (void)after;
#endif
}

bool pstate::odin_take_lines(const char* text, size_t n, std::string& why, std::string& body, std::string& checksum,
                             std::vector<std::pair<std::string, std::string>>& kv, bool* ok) {
#if NSMBU_HAS_ODIN
    if (!lines_decode(text, n, why, body, checksum, kv, ok)) return false;
    odin_only_log("lines_of");
    return true;
#else
    (void)text; (void)n; (void)why; (void)body; (void)checksum; (void)kv; (void)ok;
    return false;
#endif
}

void pstate::odin_compare_lines(const char* text, size_t n, bool cxx, const std::string& why, const std::string& body,
                                const std::string& checksum, const std::vector<std::pair<std::string, std::string>>& kv) {
#if NSMBU_HAS_ODIN
    std::string odin_why, odin_body, odin_ck;
    std::vector<std::pair<std::string, std::string>> odin_kv;
    bool ok = false;
    if (!lines_decode(text, n, odin_why, odin_body, odin_ck, odin_kv, &ok)) return;
    if (ok != cxx || odin_why != why || odin_body != body || odin_ck != checksum || odin_kv != kv)
        log_msg("[odin] DIFFER lines_of cpp=%d odin=%d", cxx ? 1 : 0, ok ? 1 : 0);
#else
    (void)text; (void)n; (void)cxx; (void)why; (void)body; (void)checksum; (void)kv;
#endif
}

void pstate::odin_compare_savedata_ok(const uint8_t* data, size_t n, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    pstate_savedata_ok(data, n, &odin);
    if (odin != cxx) log_msg("[odin] DIFFER savedata_checksum_ok cpp=%d odin=%d", cxx, odin);
#else
    (void)data;
    (void)n;
    (void)cxx;
#endif
}

bool pstate::odin_take_seal_nsmbu_savedata(std::vector<uint8_t>& block) {
#if NSMBU_HAS_ODIN
    odin_only_log("seal_nsmbu_savedata");
    pstate_seal_nsmbu_savedata(block.empty() ? nullptr : block.data(), block.size());
    return true;
#else
    (void)block;
    return false;
#endif
}

bool pstate::odin_take_nsmbu_savedata_ok(const uint8_t* data, size_t n, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("nsmbu_savedata_ok");
    *out = pstate_nsmbu_savedata_ok(data, n);
    return true;
#else
    (void)data;
    (void)n;
    (void)out;
    return false;
#endif
}

bool pstate::odin_take_blob_check(const char* text, bool* ok, std::string& why) {
#if NSMBU_HAS_ODIN
    odin_only_log("blob_check");
    char why_buf[256] = {};
    *ok = pstate_blob_check(text != nullptr ? text : "", why_buf, sizeof why_buf);
    if (!*ok)
        why = why_buf;
    return true;
#else
    (void)text;
    (void)ok;
    (void)why;
    return false;
#endif
}

void pstate::odin_compare_crc32(const void* data, size_t n, uint32_t crc, uint32_t cxx) {
#if NSMBU_HAS_ODIN
    const uint8_t* bytes = nullptr;
    if (n != 0)
        bytes = static_cast<const uint8_t*>(data);
    const uint32_t odin = pstate_crc32(bytes, n, crc);
    if (cxx != odin) {
        log_msg("[odin] DIFFER crc32 n=%zu crc=%08X cpp=%08X odin=%08X", n, crc, cxx, odin);
    }
#else
    (void)data;
    (void)n;
    (void)crc;
    (void)cxx;
#endif
}

void pstate::odin_compare_seal_savedata(const uint8_t* before, size_t before_n, const uint8_t* after,
                                        size_t after_n) {
#if NSMBU_HAS_ODIN
    std::vector<uint8_t> odin;
    if (before == nullptr || before_n == 0) {
        pstate_seal_savedata(nullptr, 0);
    } else {
        odin.assign(before, before + before_n);
        pstate_seal_savedata(odin.data(), odin.size());
    }

    if (after_n != 0 && after == nullptr) {
        log_msg("[odin] DIFFER seal_savedata n=%zu cpp0=00 odin0=00", before_n);
        return;
    }

    const size_t odin_n = odin.size();
    const size_t max_n = std::max(after_n, odin_n);
    uint8_t cpp0 = 0;
    uint8_t odin0 = 0;
    bool differ = before_n != after_n;

    for (size_t i = 0; i < max_n; i++) {
        const uint8_t c = i < after_n ? after[i] : 0;
        const uint8_t o = i < odin_n ? odin[i] : 0;
        if (c != o) {
            differ = true;
            cpp0 = i < after_n ? after[i] : 0;
            odin0 = i < odin_n ? odin[i] : 0;
            break;
        }
    }

    if (differ && cpp0 == 0 && odin0 == 0 && before_n != after_n) {
        const size_t i = std::min(after_n, odin_n);
        if (after_n > odin_n)
            cpp0 = after[i];
        else if (odin_n > after_n)
            odin0 = odin[i];
    }

    if (differ) {
        log_msg("[odin] DIFFER seal_savedata n=%zu cpp0=%02X odin0=%02X", before_n, cpp0, odin0);
    }
#else
    (void)before;
    (void)before_n;
    (void)after;
    (void)after_n;
#endif
}

void pstate::odin_compare_seal_nsmbu_savedata(const uint8_t* before, size_t before_n, const uint8_t* after,
                                                size_t after_n) {
#if NSMBU_HAS_ODIN
    std::vector<uint8_t> odin;
    if (before == nullptr || before_n == 0) {
        pstate_seal_nsmbu_savedata(nullptr, 0);
    } else {
        odin.assign(before, before + before_n);
        pstate_seal_nsmbu_savedata(odin.data(), odin.size());
    }

    if (after_n != 0 && after == nullptr) {
        log_msg("[odin] DIFFER seal_nsmbu_savedata n=%zu cpp0=00 odin0=00", before_n);
        return;
    }

    const size_t odin_n = odin.size();
    const size_t max_n = std::max(after_n, odin_n);
    uint8_t cpp0 = 0;
    uint8_t odin0 = 0;
    bool differ = before_n != after_n;

    for (size_t i = 0; i < max_n; i++) {
        const uint8_t c = i < after_n ? after[i] : 0;
        const uint8_t o = i < odin_n ? odin[i] : 0;
        if (c != o) {
            differ = true;
            cpp0 = i < after_n ? after[i] : 0;
            odin0 = i < odin_n ? odin[i] : 0;
            break;
        }
    }

    if (differ && cpp0 == 0 && odin0 == 0 && before_n != after_n) {
        const size_t i = std::min(after_n, odin_n);
        if (after_n > odin_n)
            cpp0 = after[i];
        else if (odin_n > after_n)
            odin0 = odin[i];
    }

    if (differ) {
        log_msg("[odin] DIFFER seal_nsmbu_savedata n=%zu cpp0=%02X odin0=%02X", before_n, cpp0, odin0);
    }
#else
    (void)before;
    (void)before_n;
    (void)after;
    (void)after_n;
#endif
}

void pstate::odin_compare_nsmbu_savedata_ok(const uint8_t* data, size_t n, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = pstate_nsmbu_savedata_ok(data, n);
    if (cxx != odin) {
        log_msg("[odin] DIFFER nsmbu_savedata_ok n=%zu cpp=%d odin=%d", n, cxx ? 1 : 0, odin ? 1 : 0);
    }
#else
    (void)data;
    (void)n;
    (void)cxx;
#endif
}

void pstate::odin_compare_blob_check(const char* text, bool cxx, const char* cxx_why) {
#if NSMBU_HAS_ODIN
    char why_buf[256] = {};
    const bool odin = pstate_blob_check(text != nullptr ? text : "", why_buf, sizeof why_buf);
    const char* why = cxx_why != nullptr ? cxx_why : "";
    bool differ = cxx != odin;
    if (!differ && !cxx && std::strcmp(why, why_buf) != 0) differ = true;
    if (differ) {
        log_msg("[odin] DIFFER blob_check cpp=%d odin=%d why=%s odin_why=%s", cxx ? 1 : 0, odin ? 1 : 0, why,
                why_buf);
    }
#else
    (void)text;
    (void)cxx;
    (void)cxx_why;
#endif
}
