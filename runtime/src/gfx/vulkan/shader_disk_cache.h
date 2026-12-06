// SPDX-License-Identifier: MPL-2.0
#pragma once
// SPIR-V disk cache file format (vulkan-shaders/spirv.bin). No Vulkan, guest
// memory or renderer state: the decoder/encoder run on immutable data only.
#include "core/env.h"
#include "shader_source.h"
#include <bit>
#include <cstring>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <zlib.h>
#ifndef XXH_INLINE_ALL
#define XXH_INLINE_ALL
#endif
#include "xxhash.h"
namespace gfxvk::vk {
namespace diskcache {
bool odin_take_shader_source_id(const void* data, size_t len, uint64_t* low, uint64_t* high, uint32_t* length);
void odin_compare_shader_source_id(const void* data, size_t len, uint64_t cxx_low, uint64_t cxx_high, uint32_t cxx_length);
}
inline ShaderSourceId shader_source_id_cxx(std::string_view text) {
    const XXH128_hash_t hash = XXH3_128bits(text.data(), text.size());
    return {hash.low64, hash.high64, uint32_t(text.size())};
}
inline ShaderSourceId shader_source_id(std::string_view text) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint64_t low = 0, high = 0;
        uint32_t length = 0;
        if (diskcache::odin_take_shader_source_id(text.data(), text.size(), &low, &high, &length))
            return {low, high, length};
    }
    env::odin_only_note_fallback();
    const ShaderSourceId cxx = shader_source_id_cxx(text);
    NSMBU_IF_ODIN(env::odin_compare_on())
        diskcache::odin_compare_shader_source_id(text.data(), text.size(), cxx.low, cxx.high, cxx.length);
    return cxx;
}
namespace diskcache {
// WWVKSC04 stores each distinct SPIR-V module once (zlib) and names it by index from every record: translator
// variants share words, so a whole-game cache (the setup's model sweep: ~7,900 records, ~1,400 distinct modules)
// is ~11 MB instead of ~134 MB, and decoded records share one copy in memory.
// WWVKSC03 (words per record) and WWVKSC02 (exact GLSL per record) files still load and are rewritten as
// WWVKSC04 at the next save. All share the same 40-byte header: 8-byte schema, fingerprint, payload length,
// checksum, record count.
constexpr char kMagic[] = "WWVKSC04", kRecordsMagic[] = "WWVKSC03", kLegacyMagic[] = "WWVKSC02";
// Limits count distinct words (the memory the cache holds), not the packed file.
constexpr size_t kMaxBytes = 128u * 1024u * 1024u;
constexpr size_t kMaxSourceBytes = 4u * 1024u * 1024u;
constexpr size_t kMaxSpirvWords = 1024u * 1024u;
constexpr size_t kMaxEntries = 65536;
constexpr size_t kHeaderBytes = 40;
// key 8, stage 4, source length 4, source hash 16, usage 4, word count (WWVKSC03) or module index 4
constexpr size_t kRecordBytes = 40;
struct Entry {
    ShaderSourceId source;
    SpirvWords words;
    bool vertex = false;
    bool fromDisk = false;
    uint32_t usage = 0; // reserved for per-entry session bookkeeping
};
using Map = std::unordered_map<uint64_t, Entry>;
using Snapshot = std::vector<std::pair<uint64_t, Entry>>;
inline uint64_t checksum_cxx(const uint8_t* p, size_t n) {
    uint64_t h = 14695981039346656037ull;
    for (size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 1099511628211ull;
    return h;
}
bool odin_take_checksum(const uint8_t* p, size_t n, uint64_t* out);
void odin_compare_checksum(const uint8_t* p, size_t n, uint64_t cxx);
inline uint64_t checksum(const uint8_t* p, size_t n) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint64_t odin = 0;
        if (odin_take_checksum(p, n, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const uint64_t cxx = checksum_cxx(p, n);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_checksum(p, n, cxx);
    return cxx;
}
inline void put_cxx(std::vector<uint8_t>& out, uint64_t value, size_t bytes) {
    for (size_t i = 0; i < bytes; ++i) out.push_back(uint8_t(value >> (i * 8)));
}
bool odin_take_put(uint64_t value, size_t bytes, uint8_t* dst, size_t dst_cap, size_t* n);
void odin_compare_put(uint64_t value, size_t bytes, const uint8_t* cxx, size_t n);
inline void put(std::vector<uint8_t>& out, uint64_t value, size_t bytes) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        uint8_t buf[8];
        size_t n = 0;
        if (odin_take_put(value, bytes, buf, sizeof buf, &n)) {
            out.insert(out.end(), buf, buf + n);
            return;
        }
    }
    env::odin_only_note_fallback();
    const size_t before = out.size();
    put_cxx(out, value, bytes);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_put(value, bytes, out.data() + before, out.size() - before);
}
inline bool take_cxx(const std::vector<uint8_t>& in, size_t& offset, uint64_t& value, size_t bytes) {
    if (offset > in.size() || bytes > in.size() - offset) return false;
    value = 0;
    for (size_t i = 0; i < bytes; ++i) value |= uint64_t(in[offset++]) << (i * 8);
    return true;
}
bool odin_take_take(const std::vector<uint8_t>& in, size_t offset, size_t bytes, bool* ok, uint64_t* value, size_t* new_offset);
void odin_compare_take(const std::vector<uint8_t>& in, size_t offset, size_t bytes, bool cxx_ok, uint64_t cxx_value, size_t cxx_offset);
inline bool take(const std::vector<uint8_t>& in, size_t& offset, uint64_t& value, size_t bytes) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool ok = false;
        uint64_t odin_value = 0;
        size_t new_offset = offset;
        if (odin_take_take(in, offset, bytes, &ok, &odin_value, &new_offset)) {
            if (ok) {
                value = odin_value;
                offset = new_offset;
            }
            return ok;
        }
    }
    env::odin_only_note_fallback();
    const size_t saved_offset = offset;
    const bool cxx_ok = take_cxx(in, offset, value, bytes);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_take(in, saved_offset, bytes, cxx_ok, value, offset);
    return cxx_ok;
}
inline bool spirv_valid_cxx(const std::vector<uint32_t>& words) {
    if (words.size() < 5 || words.size() > kMaxSpirvWords || words[0] != 0x07230203 ||
        words[1] != 0x00010300 || !words[3] || words[3] > 0x400000 || words[4] != 0) return false;
    for (size_t i = 5; i < words.size();) {
        size_t length = words[i] >> 16;
        if (!length || length > words.size() - i) return false;
        i += length;
    }
    return words.size() > 5;
}
bool odin_take_spirv_valid(const std::vector<uint32_t>& words, bool* out);
void odin_compare_spirv_valid(const std::vector<uint32_t>& words, bool cxx);
inline bool spirv_valid(const std::vector<uint32_t>& words) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_spirv_valid(words, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = spirv_valid_cxx(words);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_spirv_valid(words, cxx);
    return cxx;
}
// Bytes a record adds: its fields, plus its words when no other record holds the same module.
inline size_t record_bytes_cxx(size_t wordCount, bool newWords = true) {
    return kRecordBytes + (newWords ? wordCount * 4 : 0);
}
bool odin_take_record_bytes(size_t wordCount, bool newWords, size_t* out);
void odin_compare_record_bytes(size_t wordCount, bool newWords, size_t cxx);
inline size_t record_bytes(size_t wordCount, bool newWords = true) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        size_t odin = 0;
        if (odin_take_record_bytes(wordCount, newWords, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const size_t cxx = record_bytes_cxx(wordCount, newWords);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_record_bytes(wordCount, newWords, cxx);
    return cxx;
}
// One shared copy per distinct module (full word comparison; the digest only finds candidates).
class WordPool {
    std::unordered_multimap<uint64_t, SpirvWords> entries;
public:
    static uint64_t digest(const std::vector<uint32_t>& words) {
        return checksum(reinterpret_cast<const uint8_t*>(words.data()), words.size() * 4);
    }
    // the pooled copy of these words; fresh: they were not pooled before (now they are)
    SpirvWords intern(const SpirvWords& words, bool& fresh) {
        fresh = false;
        if (!words) return words;
        const uint64_t h = digest(*words);
        auto [first, last] = entries.equal_range(h);
        for (auto it = first; it != last; ++it)
            if (it->second == words || *it->second == *words) return it->second;
        entries.emplace(h, words);
        fresh = true;
        return words;
    }
    size_t size() const { return entries.size(); }
};
struct DecodeResult {
    bool ok = false;
    bool legacy = false; // loaded from WWVKSC02/03; rewrite to shrink the file
    size_t bytes = 0;    // accounted size of the decoded records: header, records, distinct words
};
bool odin_take_decode(const std::vector<uint8_t>& file, uint64_t fingerprint, Map& result, WordPool* pool, DecodeResult* out);
void odin_compare_decode(const std::vector<uint8_t>& file, uint64_t fingerprint, const DecodeResult& cxx, const Map& cxx_map);
bool odin_take_encode(const Snapshot& snapshot, uint64_t fingerprint, std::vector<uint8_t>* out);
void odin_compare_encode(const Snapshot& snapshot, uint64_t fingerprint, const std::vector<uint8_t>& cxx);
inline bool unpack(const uint8_t* packed, size_t size, std::vector<uint32_t>& words) {
    uLongf length = uLongf(words.size()) * 4;
    return uncompress(reinterpret_cast<Bytef*>(words.data()), &length, packed, uLong(size)) == Z_OK &&
           length == uLongf(words.size()) * 4;
}
// Words in the result are shared between records with the same module (and with pool, when given).
inline DecodeResult decode_cxx(const std::vector<uint8_t>& file, uint64_t fingerprint, Map& result, WordPool* pool = nullptr) {
    DecodeResult out;
    if (file.size() < kHeaderBytes || file.size() > kMaxBytes) return out;
    const bool legacy = !memcmp(file.data(), kLegacyMagic, 8), records = !memcmp(file.data(), kRecordsMagic, 8);
    const bool indexed = !memcmp(file.data(), kMagic, 8);
    if (!legacy && !records && !indexed) return out;
    // Little-endian on disk; every supported host is little-endian too.
    static_assert(std::endian::native == std::endian::little);
    size_t pos = 8; uint64_t stored, length, sum, count;
    if (!take_cxx(file, pos, stored, 8) || stored != fingerprint ||
        !take_cxx(file, pos, length, 8) || length != file.size() - kHeaderBytes ||
        !take_cxx(file, pos, sum, 8) || sum != checksum_cxx(file.data() + kHeaderBytes, file.size() - kHeaderBytes) ||
        !take_cxx(file, pos, count, 8) || count > kMaxEntries) return out;
    WordPool local;
    WordPool& words = pool ? *pool : local;
    std::vector<SpirvWords> modules;
    size_t bytes = kHeaderBytes;
    if (indexed) {
        uint64_t moduleCount;
        if (!take_cxx(file, pos, moduleCount, 8) || moduleCount > kMaxEntries) return out;
        bytes += 8;
        modules.reserve(size_t(moduleCount));
        for (uint64_t i = 0; i < moduleCount; ++i) {
            uint64_t wordCount, packed;
            if (!take_cxx(file, pos, wordCount, 4) || wordCount < 5 || wordCount > kMaxSpirvWords ||
                !take_cxx(file, pos, packed, 4) || !packed || packed > file.size() - pos) return out;
            const size_t padded = (size_t(packed) + 3) & ~size_t(3);
            if (padded > file.size() - pos) return out;
            std::vector<uint32_t> code(static_cast<size_t>(wordCount));
            if (!unpack(file.data() + pos, size_t(packed), code) || !spirv_valid_cxx(code)) return out;
            pos += padded;
            bool fresh;
            modules.push_back(words.intern(std::make_shared<const std::vector<uint32_t>>(std::move(code)), fresh));
            bytes += size_t(wordCount) * 4;
            if (bytes > kMaxBytes) return out;
        }
    }
    Map decoded;
    for (uint64_t i = 0; i < count; ++i) {
        uint64_t key, stage, sourceLength, wordCount, low = 0, high = 0, usage = 0;
        if (!take_cxx(file, pos, key, 8) || !take_cxx(file, pos, stage, 4) || stage > 1 ||
            !take_cxx(file, pos, sourceLength, 4) || !sourceLength || sourceLength > kMaxSourceBytes) return out;
        if (!legacy && (!take_cxx(file, pos, low, 8) || !take_cxx(file, pos, high, 8) || !take_cxx(file, pos, usage, 4)))
            return out;
        Entry entry;
        entry.vertex = stage != 0;
        entry.fromDisk = true;
        entry.usage = uint32_t(usage);
        if (indexed) {
            uint64_t index;
            if (!take_cxx(file, pos, index, 4) || index >= modules.size()) return out;
            entry.source = {low, high, uint32_t(sourceLength)};
            entry.words = modules[size_t(index)];
            bytes += kRecordBytes;
        } else {
            if (!take_cxx(file, pos, wordCount, 4) || wordCount < 5 || wordCount > kMaxSpirvWords) return out;
            if (legacy) {
                if (sourceLength > file.size() - pos) return out;
                entry.source = shader_source_id_cxx(std::string_view(
                    reinterpret_cast<const char*>(file.data() + pos), size_t(sourceLength)));
                pos += sourceLength;
            } else entry.source = {low, high, uint32_t(sourceLength)};
            if (wordCount > (file.size() - pos) / 4) return out;
            std::vector<uint32_t> code(static_cast<size_t>(wordCount));
            memcpy(code.data(), file.data() + pos, size_t(wordCount) * 4);
            pos += size_t(wordCount) * 4;
            if (!spirv_valid_cxx(code)) return out;
            bool fresh;
            entry.words = words.intern(std::make_shared<const std::vector<uint32_t>>(std::move(code)), fresh);
            bytes += record_bytes_cxx(size_t(wordCount), fresh);
        }
        if (!decoded.emplace(key, std::move(entry)).second) return out;
    }
    if (pos != file.size()) return out;
    result = std::move(decoded);
    out.ok = true; out.legacy = legacy || records; out.bytes = bytes;
    return out;
}
inline DecodeResult decode(const std::vector<uint8_t>& file, uint64_t fingerprint, Map& result, WordPool* pool = nullptr) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        DecodeResult odin_out;
        if (odin_take_decode(file, fingerprint, result, pool, &odin_out)) {
            if (!odin_out.ok)
                return DecodeResult{};
            return odin_out;
        }
    }
    env::odin_only_note_fallback();
    const DecodeResult cxx_out = decode_cxx(file, fingerprint, result, pool);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_decode(file, fingerprint, cxx_out, result);
    return cxx_out;
}
// Empty result: the snapshot does not fit the limit (distinct words, kMaxBytes).
inline std::vector<uint8_t> encode_cxx(const Snapshot& snapshot, uint64_t fingerprint) {
    WordPool pool;
    std::vector<SpirvWords> modules;
    std::unordered_map<const std::vector<uint32_t>*, uint32_t> index;
    std::vector<uint32_t> recordModule;
    recordModule.reserve(snapshot.size());
    size_t accounted = kHeaderBytes + 8;
    for (const auto& [key, entry] : snapshot) {
        (void)key;
        if (!entry.words || entry.words->size() < 5 || entry.words->size() > kMaxSpirvWords) return {};
        bool fresh;
        const SpirvWords shared = pool.intern(entry.words, fresh);
        auto [it, added] = index.emplace(shared.get(), uint32_t(modules.size()));
        if (added) modules.push_back(shared);
        recordModule.push_back(it->second);
        const size_t bytes = record_bytes_cxx(entry.words->size(), added);
        if (bytes > kMaxBytes - accounted) return {};
        accounted += bytes;
    }
    std::vector<uint8_t> file;
    file.resize(kHeaderBytes);
    put_cxx(file, modules.size(), 8);
    for (const auto& words : modules) {
        uLongf size = compressBound(uLong(words->size() * 4));
        std::vector<uint8_t> packed(size);
        // Level 1: ~0.2 ms per module on the saving thread, ~3x smaller than the words.
        if (compress2(packed.data(), &size, reinterpret_cast<const Bytef*>(words->data()), uLong(words->size() * 4), 1) != Z_OK)
            return {};
        put_cxx(file, words->size(), 4);
        put_cxx(file, size, 4);
        file.insert(file.end(), packed.begin(), packed.begin() + size);
        while (file.size() % 4) file.push_back(0);
    }
    size_t at = 0;
    for (const auto& [key, entry] : snapshot) {
        put_cxx(file, key, 8);
        put_cxx(file, entry.vertex, 4);
        put_cxx(file, entry.source.length, 4);
        put_cxx(file, entry.source.low, 8);
        put_cxx(file, entry.source.high, 8);
        put_cxx(file, entry.usage, 4);
        put_cxx(file, recordModule[at++], 4);
    }
    if (file.size() > kMaxBytes) return {};
    std::vector<uint8_t> header;
    header.insert(header.end(), kMagic, kMagic + 8);
    put_cxx(header, fingerprint, 8);
    put_cxx(header, file.size() - kHeaderBytes, 8);
    put_cxx(header, checksum_cxx(file.data() + kHeaderBytes, file.size() - kHeaderBytes), 8);
    put_cxx(header, snapshot.size(), 8);
    memcpy(file.data(), header.data(), kHeaderBytes);
    return file;
}
inline std::vector<uint8_t> encode(const Snapshot& snapshot, uint64_t fingerprint) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        std::vector<uint8_t> odin_out;
        if (odin_take_encode(snapshot, fingerprint, &odin_out))
            return odin_out;
    }
    env::odin_only_note_fallback();
    const std::vector<uint8_t> cxx_out = encode_cxx(snapshot, fingerprint);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_encode(snapshot, fingerprint, cxx_out);
    return cxx_out;
}
}
}
