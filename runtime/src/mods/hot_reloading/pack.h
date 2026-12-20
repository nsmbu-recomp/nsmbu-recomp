#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace mods::hot_reloading {

std::vector<uint8_t> yaz0_decode(const std::vector<uint8_t>& in);
bool sarc_read_be(const uint8_t* h, size_t n);
uint16_t sarc_u16(const uint8_t* h, size_t n, size_t at, bool be);
uint32_t sarc_u32(const uint8_t* h, size_t n, size_t at, bool be);
bool sarc_find(const uint8_t* h, size_t n, const char* name, size_t* off, size_t* len);
bool read_file_bytes(const std::string& path, std::vector<uint8_t>& out, std::string& err);
bool course_sarc_bytes(const std::vector<uint8_t>& outer, const std::string& pack,
                       std::vector<uint8_t>& course_sarc, std::string& err);
bool pack_bytes(uint8_t world, uint8_t course);
void format_pack(uint8_t world, uint8_t course, std::string& out);
bool live_pack_path(uint32_t course_info, std::string& pack, std::string& path, std::string& err);

}
