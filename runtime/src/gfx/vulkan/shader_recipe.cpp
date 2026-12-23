#include "shader_recipe.h"

#include <cstring>
#include <zlib.h>

namespace gfxvk::recipe {
namespace {
void put_u32(std::vector<uint8_t>& out, uint32_t value) {
    uint8_t bytes[4] = {uint8_t(value), uint8_t(value >> 8), uint8_t(value >> 16), uint8_t(value >> 24)};
    out.insert(out.end(), bytes, bytes + 4);
}
struct Cursor {
    const uint8_t* p;
    size_t n;
    bool ok = true;
    uint32_t u32() {
        if (n < 4) { ok = false; return 0; }
        uint32_t value = uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
        p += 4;
        n -= 4;
        return value;
    }
    int32_t i32() { return int32_t(u32()); }
    void bytes(uint8_t* dst, size_t count) {
        if (n < count) { ok = false; return; }
        if (count) std::memcpy(dst, p, count);
        p += count;
        n -= count;
    }
};
bool regs_ok(uint32_t count) { return count <= uint32_t(kMaxRegs); }
}

uint64_t prog_hash(const uint8_t* data, size_t size) {
    uint64_t hash = 0xCBF29CE484222325ull;
    size_t at = 0;
    for (; at + 8 <= size; at += 8) {
        uint64_t word;
        std::memcpy(&word, data + at, 8);
        hash = (hash ^ word) * 0x100000001B3ull;
    }
    if (at < size) {
        uint64_t word = 0;
        std::memcpy(&word, data + at, size - at);
        hash = (hash ^ word) * 0x100000001B3ull;
    }
    return hash ^ uint64_t(size);
}

bool encode_shader(const Shader& in, std::vector<uint8_t>& raw) {
    if (in.code.size() > kMaxCode || in.attrs.size() > size_t(kMaxAttrs) || in.regs.size() > size_t(kMaxRegs))
        return false;
    raw.clear();
    raw.reserve(20 + in.code.size() + in.attrs.size() * kAttrN * 4 + in.regs.size() * 8);
    put_u32(raw, in.vertex ? 1u : 0u);
    put_u32(raw, in.linked);
    put_u32(raw, uint32_t(in.code.size()));
    put_u32(raw, uint32_t(in.attrs.size()));
    put_u32(raw, uint32_t(in.regs.size()));
    raw.insert(raw.end(), in.code.begin(), in.code.end());
    for (const Attr& attr : in.attrs)
        for (int i = 0; i < kAttrN; ++i) put_u32(raw, uint32_t(attr.v[i]));
    for (auto [reg, value] : in.regs) {
        put_u32(raw, reg);
        put_u32(raw, value);
    }
    return true;
}

bool decode_shader(const uint8_t* raw, size_t size, Shader& out) {
    Cursor c{raw, size};
    out = {};
    out.vertex = c.u32();
    out.linked = c.u32();
    uint32_t code = c.u32(), attrs = c.u32(), regs = c.u32();
    if (!c.ok || out.vertex > 1 || code > kMaxCode || attrs > uint32_t(kMaxAttrs) || !regs_ok(regs)) return false;
    out.code.resize(code);
    c.bytes(out.code.data(), code);
    out.attrs.resize(attrs);
    for (uint32_t i = 0; i < attrs; ++i)
        for (int f = 0; f < kAttrN; ++f) out.attrs[i].v[f] = c.i32();
    out.regs.reserve(regs);
    for (uint32_t i = 0; i < regs; ++i) {
        uint32_t reg = c.u32(), value = c.u32();
        out.regs.emplace_back(reg, value);
    }
    return c.ok && c.n == 0;
}

bool encode_pipe(const Pipe& in, std::vector<uint8_t>& raw) {
    if (in.regs.size() > size_t(kMaxRegs)) return false;
    raw.clear();
    put_u32(raw, in.vs);
    put_u32(raw, in.ps);
    put_u32(raw, in.topology);
    for (uint32_t value : in.color_fmt) put_u32(raw, value);
    for (uint32_t value : in.color_kind) put_u32(raw, value);
    put_u32(raw, in.depth_fmt);
    put_u32(raw, in.depth_flags);
    put_u32(raw, uint32_t(in.regs.size()));
    for (auto [reg, value] : in.regs) {
        put_u32(raw, reg);
        put_u32(raw, value);
    }
    return true;
}

bool decode_pipe(const uint8_t* raw, size_t size, Pipe& out) {
    Cursor c{raw, size};
    out = {};
    out.vs = c.u32();
    out.ps = c.u32();
    out.topology = c.u32();
    for (uint32_t& value : out.color_fmt) value = c.u32();
    for (uint32_t& value : out.color_kind) value = c.u32();
    out.depth_fmt = c.u32();
    out.depth_flags = c.u32();
    uint32_t regs = c.u32();
    if (!c.ok || !regs_ok(regs)) return false;
    out.regs.reserve(regs);
    for (uint32_t i = 0; i < regs; ++i) {
        uint32_t reg = c.u32(), value = c.u32();
        out.regs.emplace_back(reg, value);
    }
    return c.ok && c.n == 0;
}

bool append_record(std::vector<uint8_t>& file, uint32_t type, const std::vector<uint8_t>& raw) {
    if (raw.empty() || raw.size() > 8u * 1024u * 1024u) return false;
    uLongf bound = compressBound(uLong(raw.size()));
    std::vector<uint8_t> compressed(bound);
    if (compress2(compressed.data(), &bound, raw.data(), uLong(raw.size()), 6) != Z_OK) return false;
    size_t before = file.size();
    put_u32(file, type);
    put_u32(file, uint32_t(raw.size()));
    put_u32(file, uint32_t(bound));
    file.insert(file.end(), compressed.begin(), compressed.begin() + bound);
    if (file.size() > 128u * 1024u * 1024u) {
        file.resize(before);
        return false;
    }
    return true;
}

bool read_records(const uint8_t* data, size_t size, std::vector<Stored>& out) {
    out.clear();
    size_t at = 0;
    while (at + 12 <= size) {
        Cursor c{data + at, 12};
        uint32_t type = c.u32(), rawSize = c.u32(), compSize = c.u32();
        if (!c.ok || !compSize || compSize > 8u * 1024u * 1024u || rawSize > 8u * 1024u * 1024u) return false;
        if (at + 12 + compSize > size) break;
        std::vector<uint8_t> raw(rawSize);
        uLongf got = rawSize;
        if (uncompress(raw.data(), &got, data + at + 12, compSize) != Z_OK || got != rawSize) return false;
        out.push_back({type, std::move(raw)});
        at += 12 + compSize;
    }
    return true;
}

bool count_records(const uint8_t* data, size_t size, size_t* shaders, size_t* pipelines) {
    if (!shaders || !pipelines) return false;
    *shaders = 0;
    *pipelines = 0;
    size_t at = 0;
    while (at + 12 <= size) {
        Cursor c{data + at, 12};
        const uint32_t type = c.u32();
        const uint32_t rawSize = c.u32();
        const uint32_t compSize = c.u32();
        if (!c.ok || !compSize || compSize > 8u * 1024u * 1024u || rawSize > 8u * 1024u * 1024u) return false;
        if (at + 12 + compSize > size) return at + 12 <= size;
        if (type == kShader) (*shaders)++;
        else if (type == kPipe) (*pipelines)++;
        at += 12 + compSize;
    }
    return true;
}

}
