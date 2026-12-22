

#include "game_font.h"

#include "mods/hot_reloading/pack.h"

#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

#include "core/runtime.h"

namespace game_font {
namespace {

namespace fs = std::filesystem;

struct Reader {
    const uint8_t* d;
    size_t n;
    bool big = true;
    bool ok(size_t at, size_t len) const { return at <= n && len <= n - at; }
    uint16_t u16(size_t at) const { return !ok(at, 2) ? 0 : big ? d[at] << 8 | d[at + 1] : d[at + 1] << 8 | d[at]; }
    uint32_t u32(size_t at) const {
        if (!ok(at, 4)) return 0;
        return big ? (uint32_t)d[at] << 24 | d[at + 1] << 16 | d[at + 2] << 8 | d[at + 3]
                   : (uint32_t)d[at + 3] << 24 | d[at + 2] << 16 | d[at + 1] << 8 | d[at];
    }
};

}

bool parse_bffnt(const uint8_t* d, size_t n, Glyphs& out) {
    if (n < 0x14 || (memcmp(d, "FFNT", 4) && memcmp(d, "CFNT", 4))) return false;
    Reader r{d, n, d[4] == 0xFE};
    const size_t finf = r.u16(6);
    if (!r.ok(finf, 32) || memcmp(d + finf, "FINF", 4)) return false;

    size_t cmap = r.u32(finf + 0x1C);
    for (int guard = 0; cmap >= 8 && guard < 4096; guard++) {
        const size_t b = cmap - 8;
        if (!r.ok(b, 20) || memcmp(d + b, "CMAP", 4)) return false;
        const uint16_t first = r.u16(b + 8), last = r.u16(b + 10), method = r.u16(b + 12);
        const size_t p = b + 20;
        if (method == 0) {
            for (uint32_t c = first; c <= last; c++) out.insert(c);
        } else if (method == 1) {
            for (uint32_t c = first; c <= last; c++)
                if (r.ok(p + (c - first) * 2, 2) && r.u16(p + (c - first) * 2) != 0xFFFF) out.insert(c);
        } else if (method == 2) {
            const uint16_t count = r.u16(p);
            for (uint16_t k = 0; k < count && r.ok(p + 2 + k * 4, 4); k++) out.insert(r.u16(p + 2 + k * 4));
        }
        cmap = r.u32(b + 16);
    }
    return true;
}

std::shared_ptr<const Glyphs> pack_font(const std::string& pack_path, std::string* why) {
    const fs::path pack(pack_path);
    std::vector<uint8_t> raw;
    std::string err;
    if (!mods::hot_reloading::read_file_bytes(pack.string(), raw, err)) {
        *why = err;
        return nullptr;
    }
    std::vector<uint8_t> outer;
    if (!mods::hot_reloading::decode_pack(raw, outer, err)) {
        *why = "no CKingMsg_bffnt.szs in " + pack.string();
        return nullptr;
    }
    size_t off = 0, len = 0;
    if (!mods::hot_reloading::sarc_find(outer.data(), outer.size(), "CKingMsg_bffnt.szs", &off, &len) ||
        off > outer.size() || len > outer.size() - off || len >= (64u << 20)) {
        *why = "no CKingMsg_bffnt.szs in " + pack.string();
        return nullptr;
    }
    std::vector<uint8_t> inner(outer.begin() + (std::ptrdiff_t)off,
                               outer.begin() + (std::ptrdiff_t)(off + len));
    inner = mods::hot_reloading::yaz0_decode(inner);
    size_t foff = 0, flen = 0;
    if (!mods::hot_reloading::sarc_find(inner.data(), inner.size(), "CKingMsg.bffnt", &foff, &flen) ||
        foff > inner.size() || flen > inner.size() - foff) {
        *why = "no CKingMsg.bffnt in " + pack.filename().string();
        return nullptr;
    }
    auto glyphs = std::make_shared<Glyphs>();
    if (!parse_bffnt(inner.data() + foff, flen, *glyphs) || glyphs->empty()) {
        *why = "CKingMsg.bffnt in " + pack.filename().string() + " is no font";
        return nullptr;
    }
    return glyphs;
}

}
