#include "mods/hot_reloading/pack.h"

#include <cstdio>
#include <cstring>
#include <utility>

namespace mods::hot_reloading {
namespace {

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

}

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

bool decode_pack(const std::vector<uint8_t>& raw, std::vector<uint8_t>& outer, std::string& err) {
    outer = yaz0_decode(raw);
    if (outer.size() < 0x20 || std::memcmp(outer.data(), "SARC", 4) != 0) {
        err = "pack is not SARC";
        return false;
    }
    return true;
}

bool sarc_header(const uint8_t* h, size_t n, SarcHeader& out) {
    if (n < 0x20 || std::memcmp(h, "SARC", 4) != 0) return false;
    out.big_endian = sarc_read_be(h, n);
    out.header_size = sarc_u16(h, n, 4, out.big_endian);
    out.data_off = sarc_u32(h, n, 0x0C, out.big_endian);
    out.count = sarc_u16(h, n, 0x1A, out.big_endian);
    return true;
}

bool sarc_entries(const uint8_t* h, size_t n, std::vector<SarcEntry>& out, std::string& err) {
    SarcHeader header;
    if (!sarc_header(h, n, header)) {
        err = "pack is not SARC";
        return false;
    }
    const size_t names = 0x20 + (size_t)header.count * 16 + 8;
    out.clear();
    out.reserve(header.count);
    for (uint16_t k = 0; k < header.count; ++k) {
        const size_t e = 0x20 + (size_t)k * 16;
        const uint32_t attr = sarc_u32(h, n, e + 4, header.big_endian);
        const uint32_t begin = sarc_u32(h, n, e + 8, header.big_endian);
        const uint32_t end = sarc_u32(h, n, e + 12, header.big_endian);
        const size_t at = names + (attr & 0xFFFFu) * 4;
        if (at >= n) {
            err = "pack name bounds";
            return false;
        }
        size_t nend = at;
        while (nend < n && h[nend] != 0) ++nend;
        if (nend >= n || end < begin || (size_t)header.data_off + end > n) {
            err = "pack entry bounds";
            return false;
        }
        SarcEntry entry;
        entry.name.assign(reinterpret_cast<const char*>(h + at), nend - at);
        entry.off = (size_t)header.data_off + begin;
        entry.len = end - begin;
        out.push_back(std::move(entry));
    }
    return true;
}

bool sarc_find(const uint8_t* h, size_t n, const char* name, size_t* off, size_t* len) {
    std::vector<SarcEntry> entries;
    std::string err;
    if (!sarc_entries(h, n, entries, err)) return false;
    for (const SarcEntry& entry : entries) {
        if (entry.name != name) continue;
        *off = entry.off;
        *len = entry.len;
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

}
