#include "mods/hot_reloading/pack.h"

#include "core/runtime.h"
#include "mods/content.h"
#include "mods/guest_mem.h"

#include <cstdio>
#include <cstring>
#include <utility>

namespace mods::hot_reloading {

std::vector<uint8_t> yaz0_decode(const std::vector<uint8_t>& in) {
    if (in.size() < 16 || std::memcmp(in.data(), "Yaz0", 4) != 0) return in;
    const size_t size =
        (size_t)in[4] << 24 | (size_t)in[5] << 16 | (size_t)in[6] << 8 | (size_t)in[7];
    std::vector<uint8_t> out;
    out.reserve(size);
    size_t i = 16;
    while (out.size() < size && i < in.size()) {
        const uint8_t code = in[i++];
        for (int b = 0; b < 8 && out.size() < size; ++b) {
            if (code & (0x80 >> b)) {
                if (i >= in.size()) return {};
                out.push_back(in[i++]);
                continue;
            }
            if (i + 1 >= in.size()) return {};
            const size_t dist = ((in[i] & 15) << 8 | in[i + 1]) + 1;
            size_t len = in[i] >> 4;
            i += 2;
            if (!len) {
                if (i >= in.size()) return {};
                len = in[i++] + 0x12;
            } else {
                len += 2;
            }
            if (dist > out.size()) return {};
            for (size_t k = 0; k < len && out.size() < size; ++k)
                out.push_back(out[out.size() - dist]);
        }
    }
    return out;
}

bool sarc_read_be(const uint8_t* h, size_t n) {
    return n >= 8 && h[6] == 0xFE;
}

uint16_t sarc_u16(const uint8_t* h, size_t n, size_t at, bool be) {
    if (at + 2 > n) return 0;
    return be ? (uint16_t)(h[at] << 8 | h[at + 1]) : (uint16_t)(h[at + 1] << 8 | h[at]);
}

uint32_t sarc_u32(const uint8_t* h, size_t n, size_t at, bool be) {
    if (at + 4 > n) return 0;
    return be ? (uint32_t)h[at] << 24 | (uint32_t)h[at + 1] << 16 | (uint32_t)h[at + 2] << 8 |
                    (uint32_t)h[at + 3]
              : (uint32_t)h[at + 3] << 24 | (uint32_t)h[at + 2] << 16 | (uint32_t)h[at + 1] << 8 |
                    (uint32_t)h[at];
}

bool sarc_find(const uint8_t* h, size_t n, const char* name, size_t* off, size_t* len) {
    if (n < 0x20 || std::memcmp(h, "SARC", 4) != 0) return false;
    const bool be = sarc_read_be(h, n);
    const uint32_t data = sarc_u32(h, n, 0x0C, be);
    const uint16_t count = sarc_u16(h, n, 0x1A, be);
    const size_t names = 0x20 + (size_t)count * 16 + 8;
    const size_t name_len = std::strlen(name);
    for (uint16_t k = 0; k < count; ++k) {
        const size_t e = 0x20 + (size_t)k * 16;
        const uint32_t attr = sarc_u32(h, n, e + 4, be);
        const uint32_t begin = sarc_u32(h, n, e + 8, be);
        const uint32_t end = sarc_u32(h, n, e + 12, be);
        const size_t at = names + (attr & 0xFFFFu) * 4;
        if (at + name_len + 1 > n || std::memcmp(h + at, name, name_len + 1) != 0) continue;
        if (end < begin) return false;
        *off = (size_t)data + begin;
        *len = end - begin;
        return true;
    }
    return false;
}

bool read_file_bytes(const std::string& path, std::vector<uint8_t>& out, std::string& err) {
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) {
        err = "can't open " + path;
        return false;
    }
    if (std::fseek(f, 0, SEEK_END) != 0) {
        std::fclose(f);
        err = "seek failed " + path;
        return false;
    }
    const long sz = std::ftell(f);
    if (sz < 0 || sz > (64L << 20)) {
        std::fclose(f);
        err = "bad size " + path;
        return false;
    }
    if (std::fseek(f, 0, SEEK_SET) != 0) {
        std::fclose(f);
        err = "rewind failed " + path;
        return false;
    }
    out.resize((size_t)sz);
    if (sz > 0 && std::fread(out.data(), 1, (size_t)sz, f) != (size_t)sz) {
        std::fclose(f);
        err = "read failed " + path;
        return false;
    }
    std::fclose(f);
    return true;
}

// Retail packs nest courseN.bin under a pack-named inner SARC; some edited
// packs put course/courseN.bin at the outer SARC root.
bool course_sarc_bytes(const std::vector<uint8_t>& outer, const std::string& pack,
                       std::vector<uint8_t>& course_sarc, std::string& err) {
    if (outer.size() < 0x20 || std::memcmp(outer.data(), "SARC", 4) != 0) {
        err = "pack is not SARC";
        return false;
    }
    size_t off = 0, len = 0;
    if (sarc_find(outer.data(), outer.size(), "course/course1.bin", &off, &len)) {
        course_sarc = outer;
        return true;
    }
    if (!sarc_find(outer.data(), outer.size(), pack.c_str(), &off, &len) ||
        off > outer.size() || len > outer.size() - off) {
        err = "no course archive in pack";
        return false;
    }
    std::vector<uint8_t> nested(outer.begin() + (std::ptrdiff_t)off,
                                outer.begin() + (std::ptrdiff_t)(off + len));
    nested = yaz0_decode(nested);
    if (nested.size() < 0x20 || std::memcmp(nested.data(), "SARC", 4) != 0) {
        err = "nested course archive is not SARC";
        return false;
    }
    course_sarc = std::move(nested);
    return true;
}

bool pack_bytes(uint8_t world, uint8_t course) {
    return world <= 8 && course <= 255;
}

void format_pack(uint8_t world, uint8_t course, std::string& out) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%u-%u", unsigned(world) + 1u, unsigned(course) + 1u);
    out = buf;
}

bool live_pack_path(uint32_t course_info, std::string& pack, std::string& path, std::string& err) {
    uint8_t world = 0;
    uint8_t course = 0;
    if (!guest::read_u8(course_info + 0x10u, world, err)) return false;
    if (!guest::read_u8(course_info + 0x11u, course, err)) return false;
    if (!pack_bytes(world, course)) {
        err = "bad pack";
        return false;
    }
    format_pack(world, course, pack);
    const std::string guest = "Common/course_res_pack/" + pack + ".szs";
    path = mods::content::replacement(guest);
    if (path.empty()) path = config::game_dir + "/content/" + guest;
    return true;
}

}
