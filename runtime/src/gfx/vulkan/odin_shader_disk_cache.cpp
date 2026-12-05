#include "core/odin_log.h"
#include "gfx/vulkan/shader_disk_cache.h"

#include <climits>
#include <cstdint>
#include <cstring>
#include <vector>
#include <zlib.h>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

extern "C" void gfx_shader_xxh3_128(const void* data, size_t len, uint64_t* low, uint64_t* high) {
    if (!low || !high)
        return;
    const XXH128_hash_t hash = XXH3_128bits(data, len);
    *low = hash.low64;
    *high = hash.high64;
}

#if NSMBU_HAS_ODIN
extern "C" void gfx_shader_source_id(const void* data, size_t len, uint64_t* low, uint64_t* high, uint32_t* length);
extern "C" void gfx_disk_checksum(const uint8_t* p, int n, uint64_t* out);
extern "C" void gfx_disk_put(uint64_t value, int bytes, uint8_t* dst, int dst_cap, int* n);
extern "C" void gfx_disk_spirv_valid(const uint32_t* words, int count, bool* out);
extern "C" void gfx_disk_take(const uint8_t* data, int data_len, int offset, int bytes, bool* ok, uint64_t* value, int* new_offset);
extern "C" void gfx_disk_record_bytes(uint64_t word_count, bool new_words, uint64_t* out);
extern "C" void gfx_disk_decode(
    const uint8_t* file, int file_len, uint64_t fingerprint, bool* ok, bool* legacy, uint64_t* bytes_out, int* rec_count,
    int rec_cap, uint64_t* rec_keys, bool* rec_vertex, uint32_t* rec_usage, uint64_t* rec_src_low, uint64_t* rec_src_high,
    uint32_t* rec_src_len, int* rec_mod_idx, int* rec_legacy_src_off, int* mod_count, int mod_cap, int* mod_word_off,
    int* mod_word_len, uint32_t* mod_words, int mod_words_cap, int* mod_words_total, uint8_t* legacy_src, int legacy_src_cap,
    int* legacy_src_len);
extern "C" void gfx_disk_encode(uint64_t fingerprint, int rec_count, const uint64_t* rec_keys, const bool* rec_vertex,
                                const uint32_t* rec_usage, const uint64_t* rec_src_low, const uint64_t* rec_src_high,
                                const uint32_t* rec_src_len, const uint32_t* const* rec_words, const int* rec_word_count,
                                uint8_t* dst, int dst_cap, int* out_len, bool* ok);
#endif

extern "C" int gfx_disk_zlib_unpack(const uint8_t* packed, int packed_len, uint32_t* words, int word_count) {
    if (!packed || !words || packed_len < 0 || word_count < 0)
        return 0;
    uLongf length = uLongf(word_count) * 4;
    return uncompress(reinterpret_cast<Bytef*>(words), &length, packed, uLong(packed_len)) == Z_OK &&
                   length == uLongf(word_count) * 4
               ? 1
               : 0;
}

extern "C" int gfx_disk_zlib_bound(int word_count) {
    if (word_count < 0)
        return 0;
    return static_cast<int>(compressBound(uLong(word_count) * 4));
}

extern "C" int gfx_disk_zlib_compress(const uint32_t* words, int word_count, uint8_t* dst, int dst_cap,
                                      int* packed_len) {
    if (!words || !dst || !packed_len || word_count < 0 || dst_cap < 0)
        return 0;
    uLongf size = uLongf(dst_cap);
    if (compress2(dst, &size, reinterpret_cast<const Bytef*>(words), uLong(word_count) * 4, 1) != Z_OK)
        return 0;
    *packed_len = static_cast<int>(size);
    return 1;
}

namespace gfxvk::vk::diskcache {

bool odin_take_shader_source_id(const void* data, size_t len, uint64_t* low, uint64_t* high, uint32_t* length) {
#if NSMBU_HAS_ODIN
    if (!low || !high || !length)
        return false;
    odin_only_log("shader_source_id");
    gfx_shader_source_id(data, len, low, high, length);
    return true;
#else
    (void)data;
    (void)len;
    (void)low;
    (void)high;
    (void)length;
    return false;
#endif
}

void odin_compare_shader_source_id(const void* data, size_t len, uint64_t cxx_low, uint64_t cxx_high,
                                   uint32_t cxx_length) {
#if NSMBU_HAS_ODIN
    uint64_t odin_low = 0;
    uint64_t odin_high = 0;
    uint32_t odin_length = 0;
    gfx_shader_source_id(data, len, &odin_low, &odin_high, &odin_length);
    if (cxx_low != odin_low) {
        log_msg("[odin] DIFFER shader_source_id field=low cpp=%llu odin=%llu", (unsigned long long)cxx_low,
                (unsigned long long)odin_low);
        return;
    }
    if (cxx_high != odin_high) {
        log_msg("[odin] DIFFER shader_source_id field=high cpp=%llu odin=%llu", (unsigned long long)cxx_high,
                (unsigned long long)odin_high);
        return;
    }
    if (cxx_length != odin_length)
        log_msg("[odin] DIFFER shader_source_id field=length cpp=%llu odin=%llu", (unsigned long long)cxx_length,
                (unsigned long long)odin_length);
#else
    (void)data;
    (void)len;
    (void)cxx_low;
    (void)cxx_high;
    (void)cxx_length;
#endif
}

bool odin_take_checksum(const uint8_t* p, size_t n, uint64_t* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    if (!p && n > 0)
        return false;
    if (n > static_cast<size_t>(INT_MAX))
        return false;
    odin_only_log("checksum");
    gfx_disk_checksum(p, static_cast<int>(n), out);
    return true;
#else
    (void)p;
    (void)n;
    (void)out;
    return false;
#endif
}

bool odin_take_put(uint64_t value, size_t bytes, uint8_t* dst, size_t dst_cap, size_t* n) {
#if NSMBU_HAS_ODIN
    if (!n)
        return false;
    if (bytes > 8)
        return false;
    odin_only_log("put");
    int count = 0;
    gfx_disk_put(value, static_cast<int>(bytes), dst, static_cast<int>(dst_cap), &count);
    *n = static_cast<size_t>(count);
    return true;
#else
    (void)value;
    (void)bytes;
    (void)dst;
    (void)dst_cap;
    (void)n;
    return false;
#endif
}

void odin_compare_put(uint64_t value, size_t bytes, const uint8_t* cxx, size_t n) {
#if NSMBU_HAS_ODIN
    int odin_count = 0;
    uint8_t odin_buf[8];
    gfx_disk_put(value, static_cast<int>(bytes), odin_buf, 8, &odin_count);
    if (static_cast<size_t>(odin_count) != n) {
        log_msg("[odin] DIFFER put field=len cpp=%u odin=%u", unsigned(n), unsigned(odin_count));
        return;
    }
    for (size_t i = 0; i < n; ++i) {
        if (cxx[i] != odin_buf[i]) {
            log_msg("[odin] DIFFER put field=byte cpp=%u odin=%u", unsigned(cxx[i]), unsigned(odin_buf[i]));
            return;
        }
    }
#else
    (void)value;
    (void)bytes;
    (void)cxx;
    (void)n;
#endif
}

void odin_compare_checksum(const uint8_t* p, size_t n, uint64_t cxx) {
#if NSMBU_HAS_ODIN
    if (!p && n > 0)
        return;
    if (n > static_cast<size_t>(INT_MAX))
        return;
    uint64_t odin = 0;
    gfx_disk_checksum(p, static_cast<int>(n), &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER checksum cpp=%llu odin=%llu", (unsigned long long)cxx, (unsigned long long)odin);
#else
    (void)p;
    (void)n;
    (void)cxx;
#endif
}

bool odin_take_spirv_valid(const std::vector<uint32_t>& words, bool* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    if (words.size() > static_cast<size_t>(INT_MAX))
        return false;
    odin_only_log("spirv_valid");
    bool result = false;
    const uint32_t* p = words.empty() ? nullptr : words.data();
    gfx_disk_spirv_valid(p, static_cast<int>(words.size()), &result);
    *out = result;
    return true;
#else
    (void)words;
    (void)out;
    return false;
#endif
}

bool odin_take_take(const std::vector<uint8_t>& in, size_t offset, size_t bytes, bool* ok, uint64_t* value, size_t* new_offset) {
#if NSMBU_HAS_ODIN
    if (!ok || !value || !new_offset)
        return false;
    if (bytes > 8)
        return false;
    if (in.size() > static_cast<size_t>(INT_MAX) || offset > static_cast<size_t>(INT_MAX) ||
        bytes > static_cast<size_t>(INT_MAX))
        return false;
    odin_only_log("take");
    int out_offset = 0;
    const uint8_t* p = in.empty() ? nullptr : in.data();
    gfx_disk_take(p, static_cast<int>(in.size()), static_cast<int>(offset), static_cast<int>(bytes), ok, value, &out_offset);
    *new_offset = static_cast<size_t>(out_offset);
    return true;
#else
    (void)in;
    (void)offset;
    (void)bytes;
    (void)ok;
    (void)value;
    (void)new_offset;
    return false;
#endif
}

void odin_compare_take(const std::vector<uint8_t>& in, size_t offset, size_t bytes, bool cxx_ok, uint64_t cxx_value,
                       size_t cxx_offset) {
#if NSMBU_HAS_ODIN
    if (in.size() > static_cast<size_t>(INT_MAX) || offset > static_cast<size_t>(INT_MAX) ||
        bytes > static_cast<size_t>(INT_MAX))
        return;
    bool ok = false;
    uint64_t odin_value = 0;
    int odin_offset = 0;
    const uint8_t* p = in.empty() ? nullptr : in.data();
    gfx_disk_take(p, static_cast<int>(in.size()), static_cast<int>(offset), static_cast<int>(bytes), &ok, &odin_value,
                  &odin_offset);
    if (cxx_ok != ok) {
        log_msg("[odin] DIFFER take field=ok cpp=%llu odin=%llu", (unsigned long long)(cxx_ok ? 1 : 0),
                (unsigned long long)(ok ? 1 : 0));
        return;
    }
    if (!ok)
        return;
    if (cxx_offset != static_cast<size_t>(odin_offset)) {
        log_msg("[odin] DIFFER take field=offset cpp=%llu odin=%llu", (unsigned long long)cxx_offset,
                (unsigned long long)static_cast<size_t>(odin_offset));
        return;
    }
    if (cxx_value != odin_value) {
        log_msg("[odin] DIFFER take field=value cpp=%llu odin=%llu", (unsigned long long)cxx_value,
                (unsigned long long)odin_value);
    }
#else
    (void)in;
    (void)offset;
    (void)bytes;
    (void)cxx_ok;
    (void)cxx_value;
    (void)cxx_offset;
#endif
}

void odin_compare_spirv_valid(const std::vector<uint32_t>& words, bool cxx) {
#if NSMBU_HAS_ODIN
    if (words.size() > static_cast<size_t>(INT_MAX))
        return;
    bool odin = false;
    const uint32_t* p = words.empty() ? nullptr : words.data();
    gfx_disk_spirv_valid(p, static_cast<int>(words.size()), &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER spirv_valid cpp=%d odin=%d", cxx ? 1 : 0, odin ? 1 : 0);
#else
    (void)words;
    (void)cxx;
#endif
}

bool odin_take_record_bytes(size_t wordCount, bool newWords, size_t* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("record_bytes");
    uint64_t result = 0;
    gfx_disk_record_bytes(static_cast<uint64_t>(wordCount), newWords, &result);
    *out = static_cast<size_t>(result);
    return true;
#else
    (void)wordCount;
    (void)newWords;
    (void)out;
    return false;
#endif
}

void odin_compare_record_bytes(size_t wordCount, bool newWords, size_t cxx) {
#if NSMBU_HAS_ODIN
    uint64_t odin = 0;
    gfx_disk_record_bytes(static_cast<uint64_t>(wordCount), newWords, &odin);
    if (cxx != static_cast<size_t>(odin))
        log_msg("[odin] DIFFER record_bytes cpp=%zu odin=%zu", cxx, static_cast<size_t>(odin));
#else
    (void)wordCount;
    (void)newWords;
    (void)cxx;
#endif
}

#if NSMBU_HAS_ODIN
namespace {

struct OdinDecodeScratch {
    bool ok = false;
    bool legacy = false;
    size_t bytes = 0;
    int rec_count = 0;
    int mod_count = 0;
    int mod_words_total = 0;
    int legacy_src_len = 0;
};

bool odin_probe_decode(const std::vector<uint8_t>& file, uint64_t fingerprint, OdinDecodeScratch& scratch) {
    if (file.size() > static_cast<size_t>(INT_MAX))
        return false;
    const uint8_t* data = file.empty() ? nullptr : file.data();
    const int len = static_cast<int>(file.size());
    bool ok = false;
    bool legacy = false;
    uint64_t bytes = 0;
    int mod_words_total = 0;
    int legacy_src_len = 0;
    gfx_disk_decode(data, len, fingerprint, &ok, &legacy, &bytes, &scratch.rec_count, 0, nullptr, nullptr, nullptr,
                    nullptr, nullptr, nullptr, nullptr, nullptr, &scratch.mod_count, 0, nullptr, nullptr, nullptr, 0,
                    &mod_words_total, nullptr, 0, &legacy_src_len);
    if (!ok)
        return true;
    scratch.ok = true;
    scratch.legacy = legacy;
    scratch.bytes = static_cast<size_t>(bytes);
    scratch.mod_words_total = mod_words_total;
    scratch.legacy_src_len = legacy_src_len;
    return true;
}

bool odin_fill_decode(const std::vector<uint8_t>& file, uint64_t fingerprint, const OdinDecodeScratch& need,
                      std::vector<uint64_t>& rec_keys, std::vector<uint8_t>& rec_vertex, std::vector<uint32_t>& rec_usage,
                      std::vector<uint64_t>& rec_src_low, std::vector<uint64_t>& rec_src_high,
                      std::vector<uint32_t>& rec_src_len, std::vector<int>& rec_mod_idx,
                      std::vector<int>& rec_legacy_src_off, std::vector<int>& mod_word_off, std::vector<int>& mod_word_len,
                      std::vector<uint32_t>& mod_words, std::vector<uint8_t>& legacy_src, OdinDecodeScratch& out) {
    if (file.size() > static_cast<size_t>(INT_MAX))
        return false;
    rec_keys.resize(static_cast<size_t>(need.rec_count));
    rec_vertex.resize(static_cast<size_t>(need.rec_count));
    rec_usage.resize(static_cast<size_t>(need.rec_count));
    rec_src_low.resize(static_cast<size_t>(need.rec_count));
    rec_src_high.resize(static_cast<size_t>(need.rec_count));
    rec_src_len.resize(static_cast<size_t>(need.rec_count));
    rec_mod_idx.resize(static_cast<size_t>(need.rec_count));
    rec_legacy_src_off.resize(static_cast<size_t>(need.rec_count));
    mod_word_off.resize(static_cast<size_t>(need.mod_count));
    mod_word_len.resize(static_cast<size_t>(need.mod_count));
    mod_words.resize(static_cast<size_t>(need.mod_words_total));
    legacy_src.resize(static_cast<size_t>(need.legacy_src_len));

    const uint8_t* data = file.empty() ? nullptr : file.data();
    const int len = static_cast<int>(file.size());
    bool ok = false;
    bool legacy = false;
    uint64_t bytes = 0;
    int rec_count = need.rec_count;
    int mod_count = need.mod_count;
    int mod_words_total = need.mod_words_total;
    int legacy_src_len = need.legacy_src_len;
    gfx_disk_decode(
        data, len, fingerprint, &ok, &legacy, &bytes, &rec_count, need.rec_count,
        rec_keys.empty() ? nullptr : rec_keys.data(),
        rec_vertex.empty() ? nullptr : reinterpret_cast<bool*>(rec_vertex.data()),
        rec_usage.empty() ? nullptr : rec_usage.data(), rec_src_low.empty() ? nullptr : rec_src_low.data(),
        rec_src_high.empty() ? nullptr : rec_src_high.data(), rec_src_len.empty() ? nullptr : rec_src_len.data(),
        rec_mod_idx.empty() ? nullptr : rec_mod_idx.data(),
        rec_legacy_src_off.empty() ? nullptr : rec_legacy_src_off.data(), &mod_count, need.mod_count,
        mod_word_off.empty() ? nullptr : mod_word_off.data(), mod_word_len.empty() ? nullptr : mod_word_len.data(),
        mod_words.empty() ? nullptr : mod_words.data(), need.mod_words_total, &mod_words_total, legacy_src.empty() ? nullptr : legacy_src.data(),
        need.legacy_src_len, &legacy_src_len);
    if (!ok)
        return false;
    out.ok = true;
    out.legacy = legacy;
    out.bytes = static_cast<size_t>(bytes);
    out.rec_count = rec_count;
    out.mod_count = mod_count;
    out.mod_words_total = mod_words_total;
    out.legacy_src_len = legacy_src_len;
    return true;
}

Map map_from_odin(const OdinDecodeScratch& meta, const std::vector<uint64_t>& rec_keys, const std::vector<uint8_t>& rec_vertex,
                  const std::vector<uint32_t>& rec_usage, const std::vector<uint64_t>& rec_src_low,
                  const std::vector<uint64_t>& rec_src_high, const std::vector<uint32_t>& rec_src_len,
                  const std::vector<int>& rec_mod_idx, const std::vector<int>& rec_legacy_src_off,
                  const std::vector<int>& mod_word_off, const std::vector<int>& mod_word_len,
                  const std::vector<uint32_t>& mod_words, const std::vector<uint8_t>& legacy_src, WordPool* pool) {
    std::vector<SpirvWords> modules(static_cast<size_t>(meta.mod_count));
    for (int i = 0; i < meta.mod_count; ++i) {
        const int off = mod_word_off[static_cast<size_t>(i)];
        const int n = mod_word_len[static_cast<size_t>(i)];
        auto words =
            std::make_shared<const std::vector<uint32_t>>(mod_words.begin() + off, mod_words.begin() + off + n);
        if (pool) {
            bool fresh = false;
            modules[static_cast<size_t>(i)] = pool->intern(words, fresh);
        } else {
            modules[static_cast<size_t>(i)] = words;
        }
    }
    Map decoded;
    for (int i = 0; i < meta.rec_count; ++i) {
        Entry entry;
        entry.vertex = rec_vertex[static_cast<size_t>(i)];
        entry.fromDisk = true;
        entry.usage = rec_usage[static_cast<size_t>(i)];
        const int legacy_off = rec_legacy_src_off[static_cast<size_t>(i)];
        if (legacy_off >= 0) {
            entry.source = shader_source_id(std::string_view(
                reinterpret_cast<const char*>(legacy_src.data() + static_cast<size_t>(legacy_off)),
                rec_src_len[static_cast<size_t>(i)]));
        } else {
            entry.source = {rec_src_low[static_cast<size_t>(i)], rec_src_high[static_cast<size_t>(i)],
                            rec_src_len[static_cast<size_t>(i)]};
        }
        entry.words = modules[static_cast<size_t>(rec_mod_idx[static_cast<size_t>(i)])];
        decoded.emplace(rec_keys[static_cast<size_t>(i)], std::move(entry));
    }
    return decoded;
}

bool odin_fill_encode(const Snapshot& snapshot, uint64_t fingerprint, std::vector<uint8_t>& out) {
    const int rec_count = static_cast<int>(snapshot.size());
    if (rec_count > static_cast<int>(INT_MAX))
        return false;
    std::vector<uint64_t> rec_keys(static_cast<size_t>(rec_count));
    std::vector<uint8_t> rec_vertex(static_cast<size_t>(rec_count));
    std::vector<uint32_t> rec_usage(static_cast<size_t>(rec_count));
    std::vector<uint64_t> rec_src_low(static_cast<size_t>(rec_count));
    std::vector<uint64_t> rec_src_high(static_cast<size_t>(rec_count));
    std::vector<uint32_t> rec_src_len(static_cast<size_t>(rec_count));
    std::vector<const uint32_t*> rec_words(static_cast<size_t>(rec_count));
    std::vector<int> rec_word_count(static_cast<size_t>(rec_count));
    for (int i = 0; i < rec_count; ++i) {
        const auto& [key, entry] = snapshot[static_cast<size_t>(i)];
        rec_keys[static_cast<size_t>(i)] = key;
        rec_vertex[static_cast<size_t>(i)] = entry.vertex ? 1 : 0;
        rec_usage[static_cast<size_t>(i)] = entry.usage;
        rec_src_low[static_cast<size_t>(i)] = entry.source.low;
        rec_src_high[static_cast<size_t>(i)] = entry.source.high;
        rec_src_len[static_cast<size_t>(i)] = entry.source.length;
        if (!entry.words) {
            rec_words[static_cast<size_t>(i)] = nullptr;
            rec_word_count[static_cast<size_t>(i)] = 0;
        } else {
            if (entry.words->size() > static_cast<size_t>(INT_MAX))
                return false;
            rec_words[static_cast<size_t>(i)] = entry.words->empty() ? nullptr : entry.words->data();
            rec_word_count[static_cast<size_t>(i)] = static_cast<int>(entry.words->size());
        }
    }
    bool ok = false;
    int out_len = 0;
    gfx_disk_encode(fingerprint, rec_count, rec_keys.empty() ? nullptr : rec_keys.data(),
                    rec_vertex.empty() ? nullptr : reinterpret_cast<const bool*>(rec_vertex.data()),
                    rec_usage.empty() ? nullptr : rec_usage.data(), rec_src_low.empty() ? nullptr : rec_src_low.data(),
                    rec_src_high.empty() ? nullptr : rec_src_high.data(), rec_src_len.empty() ? nullptr : rec_src_len.data(),
                    rec_words.empty() ? nullptr : rec_words.data(),
                    rec_word_count.empty() ? nullptr : rec_word_count.data(), nullptr, 0, &out_len, &ok);
    if (!ok) {
        out.clear();
        return true;
    }
    if (out_len <= 0) {
        out.clear();
        return true;
    }
    out.resize(static_cast<size_t>(out_len));
    gfx_disk_encode(fingerprint, rec_count, rec_keys.empty() ? nullptr : rec_keys.data(),
                    rec_vertex.empty() ? nullptr : reinterpret_cast<const bool*>(rec_vertex.data()),
                    rec_usage.empty() ? nullptr : rec_usage.data(), rec_src_low.empty() ? nullptr : rec_src_low.data(),
                    rec_src_high.empty() ? nullptr : rec_src_high.data(), rec_src_len.empty() ? nullptr : rec_src_len.data(),
                    rec_words.empty() ? nullptr : rec_words.data(),
                    rec_word_count.empty() ? nullptr : rec_word_count.data(), out.data(), out_len, &out_len, &ok);
    if (!ok)
        out.clear();
    return true;
}

} // namespace
#endif

bool odin_take_encode(const Snapshot& snapshot, uint64_t fingerprint, std::vector<uint8_t>* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("encode");
    return odin_fill_encode(snapshot, fingerprint, *out);
#else
    (void)snapshot;
    (void)fingerprint;
    (void)out;
    return false;
#endif
}

void odin_compare_encode(const Snapshot& snapshot, uint64_t fingerprint, const std::vector<uint8_t>& cxx) {
#if NSMBU_HAS_ODIN
    std::vector<uint8_t> odin;
    if (!odin_fill_encode(snapshot, fingerprint, odin))
        return;
    if (cxx.empty() && odin.empty())
        return;
    if (cxx.size() != odin.size()) {
        log_msg("[odin] DIFFER encode field=len cpp=%llu odin=%llu", (unsigned long long)cxx.size(),
                (unsigned long long)odin.size());
        return;
    }
    for (size_t i = 0; i < cxx.size(); ++i) {
        if (cxx[i] != odin[i]) {
            log_msg("[odin] DIFFER encode field=byte cpp=%llu odin=%llu", (unsigned long long)i, (unsigned long long)i);
            return;
        }
    }
#else
    (void)snapshot;
    (void)fingerprint;
    (void)cxx;
#endif
}

bool odin_take_decode(const std::vector<uint8_t>& file, uint64_t fingerprint, Map& result, WordPool* pool,
                      DecodeResult* out) {
#if NSMBU_HAS_ODIN
    if (!out)
        return false;
    odin_only_log("decode");
    OdinDecodeScratch probe;
    if (!odin_probe_decode(file, fingerprint, probe))
        return false;
    if (!probe.ok) {
        *out = {};
        return true;
    }
    std::vector<uint64_t> rec_keys;
    std::vector<uint8_t> rec_vertex;
    std::vector<uint32_t> rec_usage;
    std::vector<uint64_t> rec_src_low;
    std::vector<uint64_t> rec_src_high;
    std::vector<uint32_t> rec_src_len;
    std::vector<int> rec_mod_idx;
    std::vector<int> rec_legacy_src_off;
    std::vector<int> mod_word_off;
    std::vector<int> mod_word_len;
    std::vector<uint32_t> mod_words;
    std::vector<uint8_t> legacy_src;
    OdinDecodeScratch filled;
    if (!odin_fill_decode(file, fingerprint, probe, rec_keys, rec_vertex, rec_usage, rec_src_low, rec_src_high,
                          rec_src_len, rec_mod_idx, rec_legacy_src_off, mod_word_off, mod_word_len, mod_words, legacy_src,
                          filled)) {
        *out = {};
        return true;
    }
    result = map_from_odin(filled, rec_keys, rec_vertex, rec_usage, rec_src_low, rec_src_high, rec_src_len, rec_mod_idx,
                           rec_legacy_src_off, mod_word_off, mod_word_len, mod_words, legacy_src, pool);
    out->ok = true;
    out->legacy = filled.legacy;
    out->bytes = filled.bytes;
    return true;
#else
    (void)file;
    (void)fingerprint;
    (void)result;
    (void)pool;
    (void)out;
    return false;
#endif
}

void odin_compare_decode(const std::vector<uint8_t>& file, uint64_t fingerprint, const DecodeResult& cxx,
                         const Map& cxx_map) {
#if NSMBU_HAS_ODIN
    OdinDecodeScratch probe;
    if (!odin_probe_decode(file, fingerprint, probe))
        return;
    if (!cxx.ok) {
        if (probe.ok)
            log_msg("[odin] DIFFER decode field=ok cpp=%llu odin=%llu", 0ULL, 1ULL);
        return;
    }
    if (!probe.ok) {
        log_msg("[odin] DIFFER decode field=ok cpp=%llu odin=%llu", 1ULL, 0ULL);
        return;
    }
    if (cxx.legacy != probe.legacy) {
        log_msg("[odin] DIFFER decode field=legacy cpp=%llu odin=%llu", (unsigned long long)(cxx.legacy ? 1 : 0),
                (unsigned long long)(probe.legacy ? 1 : 0));
        return;
    }
    if (cxx.bytes != probe.bytes) {
        log_msg("[odin] DIFFER decode field=bytes cpp=%llu odin=%llu", (unsigned long long)cxx.bytes,
                (unsigned long long)probe.bytes);
        return;
    }
    if (static_cast<int>(cxx_map.size()) != probe.rec_count) {
        log_msg("[odin] DIFFER decode field=map_size cpp=%llu odin=%llu", (unsigned long long)cxx_map.size(),
                (unsigned long long)probe.rec_count);
        return;
    }

    std::vector<uint64_t> rec_keys;
    std::vector<uint8_t> rec_vertex;
    std::vector<uint32_t> rec_usage;
    std::vector<uint64_t> rec_src_low;
    std::vector<uint64_t> rec_src_high;
    std::vector<uint32_t> rec_src_len;
    std::vector<int> rec_mod_idx;
    std::vector<int> rec_legacy_src_off;
    std::vector<int> mod_word_off;
    std::vector<int> mod_word_len;
    std::vector<uint32_t> mod_words;
    std::vector<uint8_t> legacy_src;
    OdinDecodeScratch filled;
    if (!odin_fill_decode(file, fingerprint, probe, rec_keys, rec_vertex, rec_usage, rec_src_low, rec_src_high,
                          rec_src_len, rec_mod_idx, rec_legacy_src_off, mod_word_off, mod_word_len, mod_words, legacy_src,
                          filled))
        return;

    for (const auto& [key, entry] : cxx_map) {
        int idx = -1;
        for (int i = 0; i < probe.rec_count; ++i) {
            if (rec_keys[static_cast<size_t>(i)] == key) {
                idx = i;
                break;
            }
        }
        if (idx < 0) {
            log_msg("[odin] DIFFER decode field=key cpp=%llu odin=%llu", (unsigned long long)key, 0ULL);
            return;
        }
        const size_t u = static_cast<size_t>(idx);
        if (entry.vertex != rec_vertex[u]) {
            log_msg("[odin] DIFFER decode field=vertex cpp=%llu odin=%llu", (unsigned long long)(entry.vertex ? 1 : 0),
                    (unsigned long long)(rec_vertex[u] ? 1 : 0));
            return;
        }
        if (entry.fromDisk != true) {
            log_msg("[odin] DIFFER decode field=fromDisk cpp=%llu odin=%llu", 1ULL, (unsigned long long)(entry.fromDisk ? 1 : 0));
            return;
        }
        if (entry.usage != rec_usage[u]) {
            log_msg("[odin] DIFFER decode field=usage cpp=%llu odin=%llu", (unsigned long long)entry.usage,
                    (unsigned long long)rec_usage[u]);
            return;
        }
        if (rec_legacy_src_off[u] >= 0) {
            const ShaderSourceId id = shader_source_id(std::string_view(
                reinterpret_cast<const char*>(legacy_src.data() + static_cast<size_t>(rec_legacy_src_off[u])),
                rec_src_len[u]));
            if (entry.source != id) {
                log_msg("[odin] DIFFER decode field=src_low cpp=%llu odin=%llu", (unsigned long long)entry.source.low,
                        (unsigned long long)id.low);
                return;
            }
        } else {
            if (entry.source.low != rec_src_low[u]) {
                log_msg("[odin] DIFFER decode field=src_low cpp=%llu odin=%llu", (unsigned long long)entry.source.low,
                        (unsigned long long)rec_src_low[u]);
                return;
            }
            if (entry.source.high != rec_src_high[u]) {
                log_msg("[odin] DIFFER decode field=src_high cpp=%llu odin=%llu", (unsigned long long)entry.source.high,
                        (unsigned long long)rec_src_high[u]);
                return;
            }
            if (entry.source.length != rec_src_len[u]) {
                log_msg("[odin] DIFFER decode field=src_len cpp=%llu odin=%llu", (unsigned long long)entry.source.length,
                        (unsigned long long)rec_src_len[u]);
                return;
            }
        }
        if (!entry.words) {
            log_msg("[odin] DIFFER decode field=words cpp=%llu odin=%llu", 0ULL, 1ULL);
            return;
        }
        const int off = mod_word_off[static_cast<size_t>(rec_mod_idx[u])];
        const int n = mod_word_len[static_cast<size_t>(rec_mod_idx[u])];
        if (static_cast<int>(entry.words->size()) != n) {
            log_msg("[odin] DIFFER decode field=words cpp=%llu odin=%llu", (unsigned long long)entry.words->size(),
                    (unsigned long long)n);
            return;
        }
        for (int w = 0; w < n; ++w) {
            if ((*entry.words)[static_cast<size_t>(w)] != mod_words[static_cast<size_t>(off + w)]) {
                log_msg("[odin] DIFFER decode field=words cpp=%llu odin=%llu", (unsigned long long)w,
                        (unsigned long long)w);
                return;
            }
        }
    }
#else
    (void)file;
    (void)fingerprint;
    (void)cxx;
    (void)cxx_map;
#endif
}

} // namespace gfxvk::vk::diskcache