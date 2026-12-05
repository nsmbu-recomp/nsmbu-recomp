// SPDX-License-Identifier: MPL-2.0
#include "core/env.h"
#include "gfx/vulkan/shader_disk_cache.h"
#include <algorithm>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>

static std::vector<std::string> g_logs;

void log_msg(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    g_logs.emplace_back(buf);
    std::fprintf(stderr, "%s\n", buf);
}

static void put_env(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

static void clear_env(const char* name) {
#ifdef _WIN32
    _putenv_s(name, "");
#else
    unsetenv(name);
#endif
}
using namespace gfxvk::vk;
namespace dc = gfxvk::vk::diskcache;
namespace {
std::vector<uint32_t> module(uint32_t marker) {
    // Header plus one two-word instruction carrying a marker word.
    return {0x07230203, 0x00010300, 0, 16, 0, (2u << 16) | 0u, marker};
}
dc::Entry entry(const std::string& text, bool vertex, uint32_t marker, uint32_t usage = 0) {
    dc::Entry e;
    e.source = shader_source_id(text);
    e.words = std::make_shared<const std::vector<uint32_t>>(module(marker));
    e.vertex = vertex;
    e.usage = usage;
    return e;
}
// A WWVKSC02 file as older builds wrote it: exact GLSL text per record.
std::vector<uint8_t> legacy_file(const std::vector<std::tuple<uint64_t, bool, std::string, uint32_t>>& records,
                                 uint64_t fingerprint) {
    std::vector<uint8_t> payload;
    for (const auto& [key, vertex, text, marker] : records) {
        auto words = module(marker);
        dc::put(payload, key, 8); dc::put(payload, vertex, 4);
        dc::put(payload, text.size(), 4); dc::put(payload, words.size(), 4);
        payload.insert(payload.end(), text.begin(), text.end());
        for (auto w : words) dc::put(payload, w, 4);
    }
    std::vector<uint8_t> file{'W','W','V','K','S','C','0','2'};
    dc::put(file, fingerprint, 8); dc::put(file, payload.size(), 8);
    dc::put(file, dc::checksum(payload.data(), payload.size()), 8);
    dc::put(file, records.size(), 8);
    file.insert(file.end(), payload.begin(), payload.end());
    return file;
}
}
int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());

    // Identity: equal text, equal id; any byte or length change differs.
    const std::string a(4096, 'a');
    std::string b = a; b[2048] = 'b';
    assert(shader_source_id(a) == shader_source_id(std::string(4096, 'a')));
    assert(!(shader_source_id(a) == shader_source_id(b)));
    assert(!(shader_source_id(a) == shader_source_id(a.substr(0, 4095))));
    assert(shader_source_id(std::string("abc\0xyz", 7)).length == 7);
    assert(!(shader_source_id(std::string("abc\0xyz", 7)) == shader_source_id(std::string("abc\0xyw", 7))));

    // WWVKSC03 round trip keeps identity, stage, usage and the exact words.
    const uint64_t fp = 0x1234;
    dc::Snapshot snapshot{{1, entry(a, true, 7, 3)}, {2, entry(b, false, 9)}};
    auto file = dc::encode(snapshot, fp);
    assert(!memcmp(file.data(), "WWVKSC04", 8));
    dc::Map map;
    auto decoded = dc::decode(file, fp, map);
    assert(decoded.ok && !decoded.legacy && decoded.bytes == dc::kHeaderBytes + 8 + 2 * dc::record_bytes(7) && map.size() == 2);
    assert(map.at(1).vertex && map.at(1).source == shader_source_id(a) && map.at(1).usage == 3);
    assert(!map.at(2).vertex && map.at(2).source == shader_source_id(b) && map.at(2).fromDisk);
    assert(*map.at(1).words == module(7) && *map.at(2).words == module(9));
    // The file never contains the GLSL text.
    assert(std::search(file.begin(), file.end(), a.begin(), a.begin() + 64) == file.end());

    // Rejected without touching the destination: other fingerprint, damage, truncation.
    dc::Map untouched{{5, entry("keep", true, 1)}};
    assert(!dc::decode(file, fp + 1, untouched).ok && untouched.size() == 1);
    auto damaged = file; damaged.back() ^= 1;
    assert(!dc::decode(damaged, fp, untouched).ok && untouched.size() == 1);
    auto truncated = file; truncated.resize(file.size() - 4);
    assert(!dc::decode(truncated, fp, untouched).ok && untouched.size() == 1);
    auto unknown = file; unknown[7] = '9';
    assert(!dc::decode(unknown, fp, untouched).ok && untouched.size() == 1);
    assert(!dc::decode({}, fp, untouched).ok);

    // WWVKSC02 migration: text hashed once, same keys, smaller re-encoded file.
    auto old = legacy_file({{1, true, a, 7}, {2, false, b, 9}}, fp);
    dc::Map migrated;
    auto legacy = dc::decode(old, fp, migrated);
    assert(legacy.ok && legacy.legacy && migrated.size() == 2);
    assert(migrated.at(1).source == shader_source_id(a) && migrated.at(2).source == shader_source_id(b));
    assert(*migrated.at(1).words == module(7) && migrated.at(1).usage == 0);
    dc::Snapshot again(migrated.begin(), migrated.end());
    auto rewritten = dc::encode(again, fp);
    assert(rewritten.size() < old.size());
    dc::Map reloaded;
    const auto reread = dc::decode(rewritten, fp, reloaded);
    assert(reread.ok && !reread.legacy && reloaded.size() == 2 && reread.bytes == legacy.bytes + 8 &&
           reloaded.at(1).source == migrated.at(1).source);
    auto oldDamaged = old; oldDamaged[60] ^= 1;
    assert(!dc::decode(oldDamaged, fp, reloaded).ok);

    // WWVKSC03 (words per record) still loads, records with the same words share one copy, and the rewrite stores
    // each module once.
    {
        std::vector<uint8_t> payload;
        for (uint64_t key = 1; key <= 4; ++key) {
            const auto words = module(key <= 3 ? 7 : 9);
            dc::put(payload, key, 8); dc::put(payload, key & 1, 4); dc::put(payload, 100 + key, 4);
            dc::put(payload, key, 8); dc::put(payload, key * 3, 8); dc::put(payload, 0, 4);
            dc::put(payload, words.size(), 4);
            for (auto w : words) dc::put(payload, w, 4);
        }
        std::vector<uint8_t> v3{'W','W','V','K','S','C','0','3'};
        dc::put(v3, fp, 8); dc::put(v3, payload.size(), 8);
        dc::put(v3, dc::checksum(payload.data(), payload.size()), 8); dc::put(v3, 4, 8);
        v3.insert(v3.end(), payload.begin(), payload.end());
        dc::Map shared;
        dc::WordPool pool;
        const auto loaded = dc::decode(v3, fp, shared, &pool);
        assert(loaded.ok && loaded.legacy && shared.size() == 4 && pool.size() == 2);
        assert(shared.at(1).words == shared.at(2).words && shared.at(2).words == shared.at(3).words);
        assert(shared.at(4).words != shared.at(1).words && *shared.at(4).words == module(9));
        assert(loaded.bytes == dc::kHeaderBytes + 4 * dc::kRecordBytes + 2 * module(7).size() * 4);
        dc::Snapshot all(shared.begin(), shared.end());
        auto v4 = dc::encode(all, fp);
        dc::Map back;
        const auto again4 = dc::decode(v4, fp, back);
        assert(again4.ok && back.size() == 4 && again4.bytes == loaded.bytes + 8);
        assert(back.at(1).words == back.at(3).words && *back.at(1).words == module(7) && back.at(3).source == shared.at(3).source);
        // a module index out of range or a module that does not unpack is rejected
        auto badIndex = v4; badIndex[badIndex.size() - 4] = 9;
        uint64_t sum = dc::checksum(badIndex.data() + dc::kHeaderBytes, badIndex.size() - dc::kHeaderBytes);
        for (int i = 0; i < 8; ++i) badIndex[24 + i] = uint8_t(sum >> (8 * i));
        dc::Map none;
        assert(!dc::decode(badIndex, fp, none).ok && none.empty());
        auto badModule = v4; badModule[dc::kHeaderBytes + 8 + 8 + 2] ^= 0x55;
        sum = dc::checksum(badModule.data() + dc::kHeaderBytes, badModule.size() - dc::kHeaderBytes);
        for (int i = 0; i < 8; ++i) badModule[24 + i] = uint8_t(sum >> (8 * i));
        assert(!dc::decode(badModule, fp, none).ok && none.empty());
    }

    // A record without SPIR-V is never written.
    dc::Snapshot invalid{{3, entry(a, true, 1)}};
    invalid[0].second.words.reset();
    assert(dc::encode(invalid, fp).empty());

    // Pending compilations: an older binary's publication keeps a newer lease.
    using Entry = std::pair<ShaderSourceId, std::weak_ptr<int>>;
    std::unordered_map<unsigned, Entry> pending;
    auto oldBinary = std::make_shared<int>(1), newBinary = std::make_shared<int>(2);
    pending.emplace(7, Entry{shader_source_id(a), oldBinary});
    pending[7] = Entry{shader_source_id(b), newBinary};
    release_pending_shader_source(pending, 7u, oldBinary);
    assert(pending.size() == 1 && pending.at(7).first == shader_source_id(b));
    release_pending_shader_source(pending, 7u, newBinary);
    assert(pending.empty());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    assert(dc::checksum(nullptr, 0) == dc::checksum_cxx(nullptr, 0));
    {
        const uint8_t abc[] = {'a', 'b', 'c'};
        assert(dc::checksum(abc, 3) == dc::checksum_cxx(abc, 3));
    }
    {
        const uint8_t one[] = {0xFF};
        assert(dc::checksum(one, 1) == dc::checksum_cxx(one, 1));
    }
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        const uint8_t abc[] = {'a', 'b', 'c'};
        (void)dc::checksum(abc, 3);
    }
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    {
        std::vector<uint8_t> eight;
        dc::put(eight, 0x0102030405060708ull, 8);
        assert(eight.size() == 8);
        assert(eight[0] == 0x08 && eight[1] == 0x07 && eight[2] == 0x06 && eight[3] == 0x05);
        assert(eight[4] == 0x04 && eight[5] == 0x03 && eight[6] == 0x02 && eight[7] == 0x01);
        std::vector<uint8_t> four;
        dc::put(four, 0xAABBCCDDull, 4);
        assert(four.size() == 4);
        assert(four[0] == 0xDD && four[1] == 0xCC && four[2] == 0xBB && four[3] == 0xAA);
    }
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        std::vector<uint8_t> only;
        dc::put(only, 0x0102030405060708ull, 8);
        assert(only.size() == 8);
        assert(only[0] == 0x08 && only[1] == 0x07 && only[2] == 0x06 && only[3] == 0x05);
        assert(only[4] == 0x04 && only[5] == 0x03 && only[6] == 0x02 && only[7] == 0x01);
    }
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    assert(dc::spirv_valid(module(7)));
    assert(!dc::spirv_valid(std::vector<uint32_t>{}));
    assert(!dc::spirv_valid({0, 0x00010300, 0, 16, 0}));
    assert(!dc::spirv_valid({0x07230203, 0x00010300, 0, 16, 0}));
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert(dc::spirv_valid(module(7)));
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    {
        const std::vector<uint8_t> in{0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01};
        size_t pos = 0;
        uint64_t v = 0;
        assert(dc::take(in, pos, v, 8));
        assert(v == 0x0102030405060708ull);
        assert(pos == 8);
        pos = 0;
        v = 0;
        assert(dc::take(in, pos, v, 4));
        assert(v == 0x05060708ull);
        assert(pos == 4);
        pos = 6;
        v = 0;
        assert(!dc::take(in, pos, v, 4));
        assert(pos == 6);
        pos = 8;
        v = 0;
        assert(!dc::take(in, pos, v, 1));
        assert(pos == 8);
    }
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        const std::vector<uint8_t> in{0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01};
        size_t pos = 0;
        uint64_t v = 0;
        assert(dc::take(in, pos, v, 8));
        assert(v == 0x0102030405060708ull);
    }
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    assert(dc::record_bytes(7) == 40 + 28);
    assert(dc::record_bytes(7, false) == 40);
    assert(dc::record_bytes(0) == 40);
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert(dc::record_bytes(7) == 68);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    {
        const uint64_t odin_fp = 42;
        dc::Snapshot odin_snap{{1, entry(a, true, 7, 3)}, {2, entry(b, false, 9)}};
        auto odin_file = dc::encode(odin_snap, odin_fp);
        dc::Map odin_map;
        auto odin_decoded = dc::decode(odin_file, odin_fp, odin_map);
        assert(odin_decoded.ok && !odin_decoded.legacy && odin_map.size() == 2);
        assert(*odin_map.at(1).words == module(7) && *odin_map.at(2).words == module(9));

        dc::Map fingerprint_guard{{5, entry("keep", true, 1)}};
        assert(!dc::decode(odin_file, odin_fp + 1, fingerprint_guard).ok && fingerprint_guard.size() == 1);
        assert(g_logs.empty());

        clear_env(env::ODIN.name());
        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        dc::Map only_map;
        auto only_decoded = dc::decode(odin_file, odin_fp, only_map);
        assert(only_decoded.ok && only_map.size() == 2);
        assert(*only_map.at(1).words == module(7) && *only_map.at(2).words == module(9));
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    {
        const uint64_t encode_fp = 42;
        dc::Snapshot encode_snap{{1, entry(a, true, 7, 3)}, {2, entry(b, false, 9)}};
        auto encode_file = dc::encode(encode_snap, encode_fp);
        dc::Map encode_map;
        auto encode_decoded = dc::decode(encode_file, encode_fp, encode_map);
        assert(encode_decoded.ok && encode_map.size() == 2);
        assert(*encode_map.at(1).words == module(7) && *encode_map.at(2).words == module(9));

        dc::Snapshot no_words{{1, entry(a, true, 7)}};
        no_words[0].second.words.reset();
        assert(dc::encode(no_words, encode_fp).empty());
        assert(g_logs.empty());

        dc::Snapshot only_encode_snap = encode_snap;
        clear_env(env::ODIN.name());
        put_env(env::ODIN_ONLY.name(), "1");
        env::odin_only_fallback_count() = 0;
        g_logs.clear();
        auto only_encode_file = dc::encode(only_encode_snap, encode_fp);
        assert(!only_encode_file.empty());
#if NSMBU_HAS_ODIN
        assert(!g_logs.empty());
        for (const std::string& line : g_logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(g_logs.empty());
#endif
        clear_env(env::ODIN_ONLY.name());
    }

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    assert(shader_source_id(a) == shader_source_id(std::string(4096, 'a')));
    assert(!(shader_source_id(a) == shader_source_id(b)));
    assert(!(shader_source_id(a) == shader_source_id(a.substr(0, 4095))));
    assert(shader_source_id(std::string("abc\0xyz", 7)).length == 7);
    assert(!(shader_source_id(std::string("abc\0xyz", 7)) == shader_source_id(std::string("abc\0xyw", 7))));
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert(shader_source_id(std::string("abc\0xyz", 7)).length == 7);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    std::puts("shader_disk_cache_test: ok");
}
