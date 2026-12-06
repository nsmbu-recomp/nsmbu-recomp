
#include "save/portable_state.h"

#include "core/odin_log.h"
#include <cstdio>
#include <cstring>
#include <locale>
#include <map>
#include <sstream>

namespace pstate {
namespace {

struct Blob { const char* key; size_t size; std::vector<uint8_t> State::*field; };
const Blob kBlobs[] = {
    {"savedata", kSaveDataSize, &State::savedata},
    {"hd_player", kHdPlayerSize, &State::hd_player},
    {"hd_status", kHdStatusSize, &State::hd_status},
    {"hd_event", kHdEventSize, &State::hd_event},
    {"hd_map", kHdMapSize, &State::hd_map},
};
const char* const kTextKeys[] = {
    "format", "title_id", "title_version", "game_hash", "runtime", "created", "file_slot", "player_name",
    "place", "world", "course", "section", "node",
    "stage", "start_point", "start_room", "layer", "room", "player_pos", "player_angle_y", "player_proc", "on_ship",
    "has_ship", "ship_pos", "ship_angle_y",
    "time_of_day", "date", "controller",
};
constexpr size_t kMaxText = 128;

const Blob* find_blob(const std::string& k) {
    for (auto& b : kBlobs)
        if (k == b.key) return &b;
    return nullptr;
}
bool is_text_key(const std::string& k) {
    for (auto* t : kTextKeys)
        if (k == t) return true;
    return false;
}

std::string hex_cxx(const std::vector<uint8_t>& v) {
    static const char* d = "0123456789abcdef";
    std::string s;
    s.reserve(v.size() * 2);
    for (uint8_t b : v) {
        s += d[b >> 4];
        s += d[b & 15];
    }
    return s;
}
std::string hex(const std::vector<uint8_t>& v) {
    NSMBU_IF_ODIN(env::odin_bodies_on() && v.size() <= 131072) {
        std::string out;
        if (odin_take_hex(v.empty() ? nullptr : v.data(), v.size(), out)) return out;
    }
    const std::string cxx = hex_cxx(v);
    env::odin_only_note_fallback();
    NSMBU_IF_ODIN(v.size() <= 131072 && env::odin_compare_on())
        odin_compare_hex(v.empty() ? nullptr : v.data(), v.size(), cxx);
    return cxx;
}
int nib(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
bool unhex_cxx(const std::string& s, std::vector<uint8_t>& out) {
    if (s.size() % 2) return false;
    out.resize(s.size() / 2);
    for (size_t i = 0; i < out.size(); i++) {
        int a = nib(s[2 * i]), b = nib(s[2 * i + 1]);
        if (a < 0 || b < 0) return false;
        out[i] = (uint8_t)(a << 4 | b);
    }
    return true;
}
bool unhex(const std::string& s, std::vector<uint8_t>& out) {
    NSMBU_IF_ODIN(env::odin_bodies_on() && s.size() <= 262144) {
        std::vector<uint8_t> bytes;
        int mode = 1;
        if (odin_take_unhex(s.data(), s.size(), bytes, &mode)) {
            if (mode == 0) {
                out.swap(bytes);
                return true;
            }
            if (mode == 2) out.swap(bytes);
            return false;
        }
    }
    const std::vector<uint8_t> before = out;
    const bool cxx = unhex_cxx(s, out);
    env::odin_only_note_fallback();
    NSMBU_IF_ODIN(s.size() <= 262144 && env::odin_compare_on())
        odin_compare_unhex(s.data(), s.size(), before, cxx, out);
    return cxx;
}

std::string clean_cxx(const std::string& v) {
    std::string s;
    for (unsigned char c : v)
        if (c >= 0x20 && c != 0x7F) s += (char)c;
    if (s.size() > kMaxText) s.resize(kMaxText);
    return s;
}
std::string clean(const std::string& v) {
    NSMBU_IF_ODIN(env::odin_bodies_on() && v.size() <= 4096) {
        std::string out;
        if (odin_take_clean(v.data(), v.size(), out)) return out;
    }
    const std::string cxx = clean_cxx(v);
    env::odin_only_note_fallback();
    NSMBU_IF_ODIN(v.size() <= 4096 && env::odin_compare_on())
        odin_compare_clean(v.data(), v.size(), cxx);
    return cxx;
}
std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

std::string fnum_cxx(float v) {
    std::ostringstream o;
    o.imbue(std::locale::classic());
    o.precision(9);
    o << v;
    return o.str();
}
std::string fnum(float v) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        std::string out;
        if (odin_take_fnum(v, out)) return out;
    }
    const std::string cxx = fnum_cxx(v);
    env::odin_only_note_fallback();
    NSMBU_IF_ODIN(env::odin_compare_on()) odin_compare_fnum(v, cxx);
    return cxx;
}
bool parse_floats_cxx(const std::string& s, float* out, int n) {
    std::istringstream i(s);
    i.imbue(std::locale::classic());
    for (int k = 0; k < n; k++)
        if (!(i >> out[k])) return false;
    i >> std::ws;
    return i.eof();
}
bool parse_floats(const std::string& s, float* out, int n) {
    NSMBU_IF_ODIN(env::odin_bodies_on() && s.size() <= 4096 && n >= 0 && n <= 8) {
        float tmp[8];
        bool ok = false;
        if (odin_take_parse_floats(s.data(), s.size(), tmp, n, &ok)) {
            if (ok && n > 0) std::memcpy(out, tmp, (size_t)n * sizeof(float));
            return ok;
        }
    }
    const bool cxx = parse_floats_cxx(s, out, n);
    env::odin_only_note_fallback();
    NSMBU_IF_ODIN(s.size() <= 4096 && n >= 0 && n <= 8 && env::odin_compare_on())
        odin_compare_parse_floats(s.data(), s.size(), out, n, cxx);
    return cxx;
}
bool parse_int_cxx(const std::string& s, long long& out) {
    std::istringstream i(s);
    i.imbue(std::locale::classic());
    if (!(i >> out)) return false;
    i >> std::ws;
    return i.eof();
}
bool parse_int(const std::string& s, long long& out) {
    NSMBU_IF_ODIN(env::odin_bodies_on() && s.size() <= 4096) {
        long long value = 0;
        bool ok = false;
        if (odin_take_parse_int(s.data(), s.size(), &value, &ok)) {
            if (ok) out = value;
            return ok;
        }
    }
    const bool cxx = parse_int_cxx(s, out);
    env::odin_only_note_fallback();
    NSMBU_IF_ODIN(s.size() <= 4096 && env::odin_compare_on())
        odin_compare_parse_int(s.data(), s.size(), out, cxx);
    return cxx;
}

void be32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}
uint32_t rd32(const uint8_t* p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

bool lines_of_cxx(const std::string& text, std::vector<std::pair<std::string, std::string>>& kv, std::string& body,
                  std::string& checksum, std::string& why) {
    if (text.size() > kMaxFileSize) {
        why = "file is larger than " + std::to_string(kMaxFileSize / 1024) + " KB";
        return false;
    }
    size_t at = 0;
    while (at < text.size()) {
        size_t e = text.find('\n', at);
        if (e == std::string::npos) e = text.size();
        std::string line = text.substr(at, e - at);
        size_t start = at;
        at = e + 1;
        if (line.size() > kMaxLine) {
            why = "line too long";
            return false;
        }
        std::string t = trim(line);
        if (t.empty() || t[0] == '#') continue;
        size_t eq = t.find('=');
        if (eq == std::string::npos) {
            why = "not a portable save state (line without '=')";
            return false;
        }
        std::string k = trim(t.substr(0, eq)), v = trim(t.substr(eq + 1));
        if (k == "checksum") {
            body = text.substr(0, start);
            checksum = v;
            if (!trim(text.substr(std::min(at, text.size()))).empty()) {
                why = "data after the checksum";
                return false;
            }
            return true;
        }
        kv.push_back({k, v});
    }
    why = "no checksum (file is truncated?)";
    return false;
}
bool lines_of(const std::string& text, std::vector<std::pair<std::string, std::string>>& kv, std::string& body,
              std::string& checksum, std::string& why) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool ok = false;
        if (odin_take_lines(text.data(), text.size(), why, body, checksum, kv, &ok)) return ok;
    }
    const bool cxx = lines_of_cxx(text, kv, body, checksum, why);
    env::odin_only_note_fallback();
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_lines(text.data(), text.size(), cxx, why, body, checksum, kv);
    return cxx;
}

}

uint32_t crc32_cxx(const void* data, size_t n, uint32_t crc) {
    static uint32_t table[256];
    static bool init = [] {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
        return true;
    }();
    (void)init;
    const uint8_t* p = (const uint8_t*)data;
    crc = ~crc;
    for (size_t i = 0; i < n; i++) crc = table[(crc ^ p[i]) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

void save_checksum(const uint8_t* block, uint32_t& sum, uint32_t& complement) {
    sum = complement = 0;
    for (size_t i = 0; i < kSaveChecksumAt; i++) {
        sum += block[i];
        complement += (uint32_t)~(uint32_t)block[i];
    }
}

void seal_savedata_cxx(std::vector<uint8_t>& block) {
    if (block.size() != kSaveDataSize) return;
    uint32_t s, c;
    save_checksum(block.data(), s, c);
    be32(&block[kSaveChecksumAt], s);
    be32(&block[kSaveChecksumAt + 4], c);
}

void seal_savedata(std::vector<uint8_t>& block) {
    NSMBU_IF_ODIN(env::odin_bodies_on() && odin_take_seal_savedata(block))
        return;
    env::odin_only_note_fallback();
    if (!env::odin_compare_on()) {
        seal_savedata_cxx(block);
        return;
    }
    const std::vector<uint8_t> before = block;
    seal_savedata_cxx(block);
    odin_compare_seal_savedata(before.empty() ? nullptr : before.data(), before.size(),
                              block.empty() ? nullptr : block.data(), block.size());
}

bool savedata_checksum_ok_cxx(const std::vector<uint8_t>& block) {
    if (block.size() != kSaveDataSize) return false;
    uint32_t s, c;
    save_checksum(block.data(), s, c);
    return rd32(&block[kSaveChecksumAt]) == s && rd32(&block[kSaveChecksumAt + 4]) == c;
}
bool savedata_checksum_ok(const std::vector<uint8_t>& block) {
    const uint8_t* data = block.empty() ? nullptr : block.data();
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        int odin = 0;
        if (odin_take_savedata_ok(data, block.size(), &odin)) return odin != 0;
    }
    const bool cxx = savedata_checksum_ok_cxx(block);
    env::odin_only_note_fallback();
    NSMBU_IF_ODIN(env::odin_compare_on()) odin_compare_savedata_ok(data, block.size(), cxx ? 1 : 0);
    return cxx;
}

bool block_crc_ok(const uint8_t* block, size_t payload) {
    return rd32(block + payload) == crc32(block, payload);
}

void seal_block(uint8_t* block, size_t payload) { be32(block + payload, crc32(block, payload)); }

void seal_nsmbu_savedata_cxx(std::vector<uint8_t>& block) {
    if (block.size() != kNsmbuSaveDataSize) return;
    uint8_t* p = block.data();
    seal_block(p, kNsmbuHeaderCrcAt);
    for (size_t i = 0; i < kNsmbuSlotCount; i++) {
        seal_block(p + kNsmbuMainOff + i * kNsmbuSlotSize, kNsmbuSlotDataSize);
        seal_block(p + kNsmbuQuickOff + i * kNsmbuSlotSize, kNsmbuSlotDataSize);
    }
    seal_block(p + kNsmbuChallengeOff, kNsmbuChallengeCrcAt);
    seal_block(p + kNsmbuBoostOff, kNsmbuBoostCrcAt);
    seal_block(p + kNsmbuCoinOff, kNsmbuCoinCrcAt);
    seal_block(p + kNsmbuTelemetryOff, kNsmbuTelemetryCrcAt);
    seal_block(p + kNsmbuMiiOff, kNsmbuMiiCrcAt);
}

void seal_nsmbu_savedata(std::vector<uint8_t>& block) {
    NSMBU_IF_ODIN(env::odin_bodies_on() && odin_take_seal_nsmbu_savedata(block))
        return;
    env::odin_only_note_fallback();
    if (!env::odin_compare_on()) {
        seal_nsmbu_savedata_cxx(block);
        return;
    }
    const std::vector<uint8_t> before = block;
    seal_nsmbu_savedata_cxx(block);
    odin_compare_seal_nsmbu_savedata(before.empty() ? nullptr : before.data(), before.size(),
                                    block.empty() ? nullptr : block.data(), block.size());
}

bool nsmbu_savedata_ok_cxx(const std::vector<uint8_t>& block) {
    if (block.size() != kNsmbuSaveDataSize) return false;
    const uint8_t* p = block.data();
    if (std::memcmp(p, "RPSD", 4) != 0) return false;
    if (p[4] != 1 || p[5] != 0) return false;
    if (!block_crc_ok(p, kNsmbuHeaderCrcAt)) return false;
    for (size_t i = 0; i < kNsmbuSlotCount; i++) {
        if (!block_crc_ok(p + kNsmbuMainOff + i * kNsmbuSlotSize, kNsmbuSlotDataSize)) return false;
        if (!block_crc_ok(p + kNsmbuQuickOff + i * kNsmbuSlotSize, kNsmbuSlotDataSize)) return false;
    }
    return block_crc_ok(p + kNsmbuChallengeOff, kNsmbuChallengeCrcAt) &&
           block_crc_ok(p + kNsmbuBoostOff, kNsmbuBoostCrcAt) &&
           block_crc_ok(p + kNsmbuCoinOff, kNsmbuCoinCrcAt) &&
           block_crc_ok(p + kNsmbuTelemetryOff, kNsmbuTelemetryCrcAt) &&
           block_crc_ok(p + kNsmbuMiiOff, kNsmbuMiiCrcAt);
}

bool nsmbu_savedata_ok(const std::vector<uint8_t>& block) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_nsmbu_savedata_ok(block.empty() ? nullptr : block.data(), block.size(), &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = nsmbu_savedata_ok_cxx(block);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_nsmbu_savedata_ok(block.empty() ? nullptr : block.data(), block.size(), cxx);
    return cxx;
}

std::string write_cxx(const State& s, std::string& why) {
    const bool nsmbu = s.place == "course" || s.place == "map";
    if (!nsmbu && !s.place.empty()) { why = "invalid place"; return ""; }
    if (s.controller < 0 || s.controller > 3) { why = "invalid controller"; return ""; }
    if (nsmbu) {
        if (s.savedata.size() != kNsmbuSaveDataSize) {
            why = "field savedata has " + std::to_string(s.savedata.size()) + " bytes, expected " +
                  std::to_string(kNsmbuSaveDataSize);
            return "";
        }
        if (s.world < 0 || s.world > 8 || s.course < -1 || s.course > 255) { why = "invalid course"; return ""; }
        if (s.place == "map" && (s.section < 0 || s.section > 1 || s.node < 0 || s.node > 255)) {
            why = "invalid map";
            return "";
        }
        if (s.file_slot < 0 || s.file_slot > 2) { why = "invalid file_slot"; return ""; }
    } else {
        for (auto& b : kBlobs)
            if ((s.*b.field).size() != b.size) {
                why = std::string("field ") + b.key + " has " + std::to_string((s.*b.field).size()) + " bytes, expected " +
                      std::to_string(b.size);
                return "";
            }
    }
    std::string o;
    auto kv = [&](const char* k, const std::string& v) { o += std::string(k) + " = " + v + "\n"; };
    o += "# NSMBU portable save state: the save file and the place (no game code).\n";
    o += "# Attach it to a bug report together with your save file (rp_personal_savedata.dat). Load: copy it\n";
    o += "# into the states folder as slotN.nsstate and load slot N, or start with NSMBU_PORTABLE_LOAD=<this file>.\n";
    kv("format", std::to_string(s.format));
    kv("title_id", clean(s.title_id));
    kv("title_version", std::to_string(s.title_version));
    kv("game_hash", clean(s.game_hash));
    kv("runtime", clean(s.runtime));
    kv("created", clean(s.created));
    if (s.controller) kv("controller", std::to_string(s.controller));
    kv("file_slot", std::to_string(s.file_slot));
    kv("player_name", clean(s.player_name));
    if (nsmbu) {
        kv("place", s.place);
        kv("stage", clean(s.stage));
        kv("world", std::to_string(s.world));
        kv("course", std::to_string(s.course));
        if (s.place == "course") kv("player_pos", fnum(s.pos[0]) + " " + fnum(s.pos[1]) + " " + fnum(s.pos[2]));
        if (s.place == "map") {
            kv("section", std::to_string(s.section));
            kv("node", std::to_string(s.node));
        }
        kv("savedata", hex(s.savedata));
    } else {
        kv("stage", clean(s.stage));
        kv("start_point", std::to_string(s.start_point));
        kv("start_room", std::to_string(s.start_room));
        kv("layer", std::to_string(s.layer));
        kv("room", std::to_string(s.room));
        kv("player_pos", fnum(s.pos[0]) + " " + fnum(s.pos[1]) + " " + fnum(s.pos[2]));
        kv("player_angle_y", std::to_string(s.angle_y));
        kv("player_proc", std::to_string(s.player_proc));
        kv("on_ship", s.on_ship ? "1" : "0");
        kv("has_ship", s.has_ship ? "1" : "0");
        kv("ship_pos", fnum(s.ship_pos[0]) + " " + fnum(s.ship_pos[1]) + " " + fnum(s.ship_pos[2]));
        kv("ship_angle_y", std::to_string(s.ship_angle_y));
        kv("time_of_day", fnum(s.time_of_day));
        kv("date", std::to_string(s.date));
        for (auto& b : kBlobs) kv(b.key, hex(s.*b.field));
    }
    char ck[32];
    snprintf(ck, sizeof ck, "crc32:%08X", crc32(o.data(), o.size()));
    kv("checksum", ck);
    std::string w;
    if (!blob_check(o, w)) {
        why = "refused to write: " + w;
        return "";
    }
    return o;
}

std::string write(const State& s, std::string& why) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        std::string file, detail;
        bool ok = false;
        if (odin_take_write(s, file, detail, &ok)) {
            if (!ok) why = detail;
            return file;
        }
    }
    const std::string cxx = write_cxx(s, why);
    env::odin_only_note_fallback();
    NSMBU_IF_ODIN(env::odin_compare_on()) odin_compare_write(s, cxx, why);
    return cxx;
}

bool blob_check_cxx(const std::string& text, std::string& why) {
    std::vector<std::pair<std::string, std::string>> kv;
    std::string body, ck;
    if (!lines_of(text, kv, body, ck, why)) return false;
    size_t binary = 0;
    for (auto& [k, v] : kv) {
        if (k == "savedata") {
            if (v.size() != 2 * kSaveDataSize && v.size() != 2 * kNsmbuSaveDataSize) {
                why = "field savedata has the wrong size";
                return false;
            }
            binary += v.size() / 2;
        } else if (const Blob* b = find_blob(k)) {
            if (v.size() != 2 * b->size) {
                why = "field " + k + " has the wrong size";
                return false;
            }
            binary += b->size;
        } else if (is_text_key(k)) {
            if (v.size() > kMaxText) {
                why = "field " + k + " is too long";
                return false;
            }
        } else {
            why = "unknown field " + k;
            return false;
        }
    }
    size_t expect = kNsmbuSaveDataSize;
    for (auto& b : kBlobs)
        if (std::string(b.key) != "savedata") expect += b.size;
    if (binary > expect) {
        why = "too much binary data";
        return false;
    }
    return true;
}

bool blob_check(const std::string& text, std::string& why) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_blob_check(text.c_str(), &odin, why))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = blob_check_cxx(text, why);
    NSMBU_IF_ODIN(env::odin_compare_on()) odin_compare_blob_check(text.c_str(), cxx, cxx ? "" : why.c_str());
    return cxx;
}

bool read_cxx(const std::string& text, State& out, std::string& why) {
    std::vector<std::pair<std::string, std::string>> kv;
    std::string body, ck;
    if (!lines_of(text, kv, body, ck, why)) return false;
    char want[32];
    snprintf(want, sizeof want, "crc32:%08X", crc32(body.data(), body.size()));
    if (ck != want) {
        why = "checksum mismatch (file was changed or damaged)";
        return false;
    }
    if (!blob_check(text, why)) return false;
    std::map<std::string, std::string> m;
    for (auto& [k, v] : kv) {
        if (m.count(k)) {
            why = "field " + k + " appears twice";
            return false;
        }
        m[k] = v;
    }
    State s;
    long long n;
    if (!m.count("format") || !parse_int(m["format"], n)) {
        why = "not a portable save state";
        return false;
    }
    if (n != kFormatVersion) {
        why = "format version " + std::to_string(n) + " (this build reads version " + std::to_string(kFormatVersion) + ")";
        return false;
    }
    s.format = (int)n;
    auto get_int = [&](const char* k, long long lo, long long hi, int& dst) {
        if (!m.count(k) || !parse_int(m[k], n) || n < lo || n > hi) {
            why = std::string("missing or invalid ") + k;
            return false;
        }
        dst = (int)n;
        return true;
    };
    if (m.count("controller") && !get_int("controller", 0, 3, s.controller)) return false;
    if (m.count("place")) {
        s.place = m["place"];
        if (s.place != "course" && s.place != "map") { why = "invalid place"; return false; }
        int tv = 0;
        if (!get_int("title_version", 0, 0xFFFF, tv) || !get_int("file_slot", 0, 2, s.file_slot) ||
            !get_int("world", 0, 8, s.world) || !get_int("course", -1, 255, s.course))
            return false;
        s.title_version = (uint32_t)tv;
        if (s.place == "course") {
            if (!m.count("player_pos") || !parse_floats(m["player_pos"], s.pos, 3)) {
                why = "missing or invalid player_pos";
                return false;
            }
        } else if (!get_int("section", 0, 1, s.section) || !get_int("node", 0, 255, s.node)) {
            return false;
        }
        s.title_id = m["title_id"];
        s.game_hash = m["game_hash"];
        s.runtime = m["runtime"];
        s.created = m["created"];
        s.player_name = m.count("player_name") ? m["player_name"] : "";
        s.stage = m["stage"];
        if (s.stage.empty() || s.stage.size() > kMaxText) {
            why = "missing or invalid stage";
            return false;
        }
        if (!m.count("savedata") || !unhex(m["savedata"], s.savedata) || s.savedata.size() != kNsmbuSaveDataSize) {
            why = "missing or invalid savedata";
            return false;
        }
        if ((int)s.savedata[7] != s.file_slot) {
            why = "save file does not match this state";
            return false;
        }
        if (!nsmbu_savedata_ok(s.savedata)) {
            why = "save data checksum mismatch";
            return false;
        }
        out = std::move(s);
        return true;
    }
    int tv = 0, ship = 0, has_ship = 0;
    if (!get_int("title_version", 0, 0xFFFF, tv) || !get_int("file_slot", 0, 2, s.file_slot) ||
        !get_int("start_point", -32768, 32767, s.start_point) || !get_int("start_room", -128, 127, s.start_room) ||
        !get_int("layer", -128, 127, s.layer) || !get_int("room", -128, 127, s.room) ||
        !get_int("player_angle_y", -32768, 65535, s.angle_y) || !get_int("player_proc", -1, 0xFFFF, s.player_proc) ||
        !get_int("on_ship", 0, 1, ship) || !get_int("date", 0, 0xFFFF, s.date) || !get_int("has_ship", 0, 1, has_ship) ||
        !get_int("ship_angle_y", -32768, 65535, s.ship_angle_y))
        return false;
    s.title_version = (uint32_t)tv;
    s.on_ship = ship != 0;
    s.has_ship = has_ship != 0;
    if (!m.count("ship_pos") || !parse_floats(m["ship_pos"], s.ship_pos, 3)) {
        why = "missing or invalid ship_pos";
        return false;
    }
    if (s.on_ship && !s.has_ship) {
        why = "on_ship without has_ship";
        return false;
    }
    if (!m.count("player_pos") || !parse_floats(m["player_pos"], s.pos, 3)) {
        why = "missing or invalid player_pos";
        return false;
    }
    if (!m.count("time_of_day") || !parse_floats(m["time_of_day"], &s.time_of_day, 1)) {
        why = "missing or invalid time_of_day";
        return false;
    }
    s.title_id = m["title_id"];
    s.game_hash = m["game_hash"];
    s.runtime = m["runtime"];
    s.created = m["created"];
    s.player_name = m["player_name"];
    s.stage = m["stage"];
    if (s.stage.empty() || s.stage.size() > 7) {
        why = "missing or invalid stage";
        return false;
    }
    for (auto& b : kBlobs) {
        if (!m.count(b.key) || !unhex(m[b.key], s.*b.field) || (s.*b.field).size() != b.size) {
            why = std::string("missing or invalid ") + b.key;
            return false;
        }
    }
    if (!savedata_checksum_ok(s.savedata)) {
        why = "save data checksum mismatch";
        return false;
    }
    out = std::move(s);
    return true;
}

bool read(const std::string& text, State& out, std::string& why) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        State loaded;
        std::string detail;
        bool ok = false;
        if (odin_take_read(text.data(), text.size(), loaded, detail, &ok)) {
            if (ok) out = std::move(loaded);
            else why = detail;
            return ok;
        }
    }
    const bool cxx = read_cxx(text, out, why);
    env::odin_only_note_fallback();
    NSMBU_IF_ODIN(env::odin_compare_on()) odin_compare_read(text.data(), text.size(), cxx, out, why);
    return cxx;
}

}
