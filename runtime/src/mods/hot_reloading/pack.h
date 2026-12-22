#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace mods::hot_reloading {

struct SarcHeader {
    bool big_endian = false;
    uint16_t header_size = 0;
    uint32_t data_off = 0;
    uint16_t count = 0;
};

struct SarcEntry {
    std::string name;
    size_t off = 0;
    size_t len = 0;
};

std::vector<uint8_t> yaz0_decode(const std::vector<uint8_t>& in);
bool decode_pack(const std::vector<uint8_t>& raw, std::vector<uint8_t>& outer, std::string& err);
bool sarc_header(const uint8_t* h, size_t n, SarcHeader& out);
bool sarc_find(const uint8_t* h, size_t n, const char* name, size_t* off, size_t* len);
bool sarc_entries(const uint8_t* h, size_t n, std::vector<SarcEntry>& out, std::string& err);
bool read_file_bytes(const std::string& path, std::vector<uint8_t>& out, std::string& err);
bool course_sarc_bytes(const std::vector<uint8_t>& outer, const std::string& pack,
                       std::vector<uint8_t>& course_sarc, std::string& err);
bool pack_bytes(uint8_t world, uint8_t course);
void format_pack(uint8_t world, uint8_t course, std::string& out);
bool live_pack_path(uint32_t course_info, std::string& pack, std::string& path, std::string& err);

}
