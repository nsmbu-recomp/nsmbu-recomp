

#pragma once
#include "core/env.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace pstate {

constexpr int kFormatVersion = 1;
constexpr size_t kMaxFileSize = 128 * 1024;
constexpr size_t kMaxLine = 128 * 1024;
constexpr const char* kExtension = "nsstate";

constexpr size_t kSaveDataSize = 0xA94;
constexpr size_t kNsmbuSaveDataSize = 0xB134;
constexpr size_t kSaveDataUsed = 0x768;
constexpr size_t kSaveChecksumAt = 0xA8C;
constexpr size_t kHdPlayerSize = 16, kHdStatusSize = 4, kHdEventSize = 20, kHdMapSize = 220;
constexpr size_t kNsmbuHeaderCrcAt = 0xC;
constexpr size_t kNsmbuSlotSize = 0x204;
constexpr size_t kNsmbuSlotDataSize = 0x200;
constexpr size_t kNsmbuSlotCount = 6;
constexpr size_t kNsmbuMainOff = 0x10;
constexpr size_t kNsmbuQuickOff = 0xC28;
constexpr size_t kNsmbuChallengeOff = 0x1840;
constexpr size_t kNsmbuChallengeCrcAt = 0x3608;
constexpr size_t kNsmbuBoostOff = 0x4E4C;
constexpr size_t kNsmbuBoostCrcAt = 0xA4;
constexpr size_t kNsmbuCoinOff = 0x4EF4;
constexpr size_t kNsmbuCoinCrcAt = 0x5F34;
constexpr size_t kNsmbuTelemetryOff = 0xAE2C;
constexpr size_t kNsmbuTelemetryCrcAt = 0x90;
constexpr size_t kNsmbuMiiOff = 0xAEC0;
constexpr size_t kNsmbuMiiCrcAt = 0x270;

struct State {

    int format = kFormatVersion;
    std::string title_id;
    uint32_t title_version = 0;
    std::string game_hash;
    std::string runtime;
    std::string created;
    int controller = 0;
    int file_slot = 0;
    std::string player_name;
    std::string place;
    int world = 0;
    int course = 0;
    int section = 0;
    int node = -1;

    std::string stage;
    int start_point = 0, start_room = 0, layer = -1;
    int room = 0;
    float pos[3] = {0, 0, 0};
    int angle_y = 0;
    int player_proc = -1;
    bool on_ship = false;
    bool has_ship = false;
    float ship_pos[3] = {0, 0, 0};
    int ship_angle_y = 0;
    float time_of_day = 0;
    int date = 0;

    std::vector<uint8_t> savedata, hd_player, hd_status, hd_event, hd_map;
};

uint32_t crc32_cxx(const void* data, size_t n, uint32_t crc);
bool odin_take_crc32(const void* data, size_t n, uint32_t crc, uint32_t* out);
void odin_compare_crc32(const void* data, size_t n, uint32_t crc, uint32_t cxx);
inline uint32_t crc32(const void* data, size_t n, uint32_t crc = 0) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint32_t odin = 0;
        if (odin_take_crc32(data, n, crc, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const uint32_t result = crc32_cxx(data, n, crc);
    NSMBU_IF_ODIN(env::odin_compare_on()) odin_compare_crc32(data, n, crc, result);
    return result;
}

void save_checksum(const uint8_t* block, uint32_t& sum, uint32_t& complement);

bool odin_take_seal_savedata(std::vector<uint8_t>& block);
void odin_compare_seal_savedata(const uint8_t* before, size_t before_n, const uint8_t* after, size_t after_n);
void seal_savedata(std::vector<uint8_t>& block);
bool odin_take_savedata_ok(const uint8_t* data, size_t n, int* out);
void odin_compare_savedata_ok(const uint8_t* data, size_t n, int cxx);
bool odin_take_fnum(float value, std::string& out);
void odin_compare_fnum(float value, const std::string& cxx);
bool odin_take_clean(const char* text, size_t n, std::string& out);
void odin_compare_clean(const char* text, size_t n, const std::string& cxx);
bool odin_take_hex(const uint8_t* data, size_t n, std::string& out);
void odin_compare_hex(const uint8_t* data, size_t n, const std::string& cxx);
bool odin_take_parse_int(const char* text, size_t n, long long* out, bool* ok);
void odin_compare_parse_int(const char* text, size_t n, long long cxx_value, bool cxx);
bool odin_take_parse_floats(const char* text, size_t n, float* out, int count, bool* ok);
void odin_compare_parse_floats(const char* text, size_t n, const float* cxx_out, int count, bool cxx);
bool odin_take_unhex(const char* text, size_t n, std::vector<uint8_t>& bytes, int* mode);
void odin_compare_unhex(const char* text, size_t n, const std::vector<uint8_t>& before, bool cxx, const std::vector<uint8_t>& after);
bool odin_take_lines(const char* text, size_t n, std::string& why, std::string& body, std::string& checksum,
                     std::vector<std::pair<std::string, std::string>>& kv, bool* ok);
void odin_compare_lines(const char* text, size_t n, bool cxx, const std::string& why, const std::string& body,
                        const std::string& checksum, const std::vector<std::pair<std::string, std::string>>& kv);
bool savedata_checksum_ok(const std::vector<uint8_t>& block);

bool odin_take_seal_nsmbu_savedata(std::vector<uint8_t>& block);
void odin_compare_seal_nsmbu_savedata(const uint8_t* before, size_t before_n, const uint8_t* after, size_t after_n);
void seal_nsmbu_savedata(std::vector<uint8_t>& block);
bool odin_take_nsmbu_savedata_ok(const uint8_t* data, size_t n, bool* out);
void odin_compare_nsmbu_savedata_ok(const uint8_t* data, size_t n, bool cxx);
bool nsmbu_savedata_ok(const std::vector<uint8_t>& block);

bool odin_take_write(const State& s, std::string& file, std::string& why, bool* ok);
void odin_compare_write(const State& s, const std::string& cxx_file, const std::string& cxx_why);
std::string write(const State& s, std::string& why);

bool odin_take_read(const char* text, size_t n, State& out, std::string& why, bool* ok);
void odin_compare_read(const char* text, size_t n, bool cxx, const State& cxx_state, const std::string& cxx_why);
bool read(const std::string& text, State& out, std::string& why);

bool odin_take_blob_check(const char* text, bool* ok, std::string& why);
void odin_compare_blob_check(const char* text, bool cxx, const char* cxx_why);
bool blob_check(const std::string& text, std::string& why);

}
