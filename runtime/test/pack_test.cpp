#include "mods/hot_reloading/pack.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

int g_failed = 0;

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            g_failed++;                                                                  \
        }                                                                                \
    } while (0)

void be16(std::vector<uint8_t>& v, size_t at, uint16_t x) {
    v[at] = (uint8_t)(x >> 8);
    v[at + 1] = (uint8_t)(x & 255);
}

void be32(std::vector<uint8_t>& v, size_t at, uint32_t x) {
    be16(v, at, (uint16_t)(x >> 16));
    be16(v, at + 2, (uint16_t)(x & 0xFFFF));
}

size_t align4(size_t n) { return (n + 3u) & ~size_t(3); }

std::vector<uint8_t> yaz0_literals(const std::vector<uint8_t>& plain) {
    std::vector<uint8_t> out(16, 0);
    std::memcpy(out.data(), "Yaz0", 4);
    be32(out, 4, (uint32_t)plain.size());
    size_t i = 0;
    while (i < plain.size()) {
        const size_t n = plain.size() - i > 8 ? 8 : plain.size() - i;
        uint8_t code = 0;
        for (size_t b = 0; b < n; ++b) code |= (uint8_t)(0x80 >> b);
        out.push_back(code);
        out.insert(out.end(), plain.begin() + (std::ptrdiff_t)i, plain.begin() + (std::ptrdiff_t)(i + n));
        i += n;
    }
    return out;
}

std::vector<uint8_t> make_sarc(const std::vector<std::pair<std::string, std::vector<uint8_t>>>& files) {
    const size_t count = files.size();
    const size_t names_at = 0x20 + count * 16 + 8;
    size_t names_len = 0;
    for (const auto& file : files) names_len += align4(file.first.size() + 1);
    const size_t data_off = align4(names_at + names_len);
    size_t data_len = 0;
    for (const auto& file : files) data_len += file.second.size();
    std::vector<uint8_t> out(data_off + data_len, 0);
    std::memcpy(out.data(), "SARC", 4);
    be16(out, 4, 0x14);
    out[6] = 0xFE;
    out[7] = 0xFF;
    be32(out, 8, (uint32_t)out.size());
    be32(out, 0x0C, (uint32_t)data_off);
    be16(out, 0x10, 0x0100);
    std::memcpy(out.data() + 0x14, "SFAT", 4);
    be16(out, 0x18, 0x000C);
    be16(out, 0x1A, (uint16_t)count);
    be32(out, 0x1C, 0x65);
    std::memcpy(out.data() + 0x20 + count * 16, "SFNT", 4);
    be16(out, 0x20 + count * 16 + 4, 0x0008);
    size_t name_off = 0;
    size_t data_at = 0;
    for (size_t k = 0; k < count; ++k) {
        const size_t e = 0x20 + k * 16;
        be32(out, e + 4, (uint32_t)(name_off / 4));
        be32(out, e + 8, (uint32_t)data_at);
        be32(out, e + 12, (uint32_t)(data_at + files[k].second.size()));
        std::memcpy(out.data() + names_at + name_off, files[k].first.c_str(), files[k].first.size() + 1);
        if (!files[k].second.empty())
            std::memcpy(out.data() + data_off + data_at, files[k].second.data(), files[k].second.size());
        name_off += align4(files[k].first.size() + 1);
        data_at += files[k].second.size();
    }
    return out;
}

std::string temp_path() {
#ifdef _WIN32
    char dir[MAX_PATH];
    GetTempPathA(MAX_PATH, dir);
    char path[MAX_PATH];
    GetTempFileNameA(dir, "pck", 0, path);
    return path;
#else
    char path[] = "/tmp/nsmbu-pack-XXXXXX";
    const int fd = mkstemp(path);
    if (fd >= 0) close(fd);
    return path;
#endif
}

}

int main() {
    const std::vector<uint8_t> hello{'h', 'e', 'l', 'l', 'o'};
    CHECK(mods::hot_reloading::yaz0_decode(hello) == hello);
    const std::vector<uint8_t> packed = yaz0_literals(hello);
    CHECK(mods::hot_reloading::yaz0_decode(packed) == hello);

    const std::vector<uint8_t> course{'C', 'O', 'U', 'R', 'S', 'E'};
    const std::vector<uint8_t> tiles{'P', 'A'};
    const std::vector<uint8_t> sarc = make_sarc({
        {"course/course1.bin", course},
        {"Pa0_M", tiles},
    });
    mods::hot_reloading::SarcHeader header;
    CHECK(mods::hot_reloading::sarc_header(sarc.data(), sarc.size(), header));
    CHECK(header.big_endian);
    CHECK(header.header_size == 0x14);
    CHECK(header.count == 2);

    size_t off = 0, len = 0;
    CHECK(mods::hot_reloading::sarc_find(sarc.data(), sarc.size(), "Pa0_M", &off, &len));
    CHECK(len == tiles.size());
    CHECK(std::memcmp(sarc.data() + off, tiles.data(), tiles.size()) == 0);
    CHECK(!mods::hot_reloading::sarc_find(sarc.data(), sarc.size(), "missing", &off, &len));

    std::vector<mods::hot_reloading::SarcEntry> entries;
    std::string err;
    CHECK(mods::hot_reloading::sarc_entries(sarc.data(), sarc.size(), entries, err));
    CHECK(entries.size() == 2);
    CHECK(entries[0].name == "course/course1.bin");
    CHECK(entries[1].name == "Pa0_M");
    CHECK(entries[1].len == tiles.size());

    std::vector<uint8_t> outer;
    CHECK(mods::hot_reloading::decode_pack(yaz0_literals(sarc), outer, err));
    CHECK(outer == sarc);

    std::vector<uint8_t> course_sarc;
    CHECK(mods::hot_reloading::course_sarc_bytes(sarc, "1-1", course_sarc, err));
    CHECK(course_sarc == sarc);

    const std::vector<uint8_t> nested = make_sarc({{"course/course1.bin", course}});
    const std::vector<uint8_t> wrapped = make_sarc({{"1-1", yaz0_literals(nested)}});
    CHECK(mods::hot_reloading::course_sarc_bytes(wrapped, "1-1", course_sarc, err));
    CHECK(course_sarc == nested);

    std::string pack;
    mods::hot_reloading::format_pack(0, 0, pack);
    CHECK(pack == "1-1");
    CHECK(mods::hot_reloading::pack_bytes(0, 0));
    CHECK(!mods::hot_reloading::pack_bytes(9, 0));

    const std::string path = temp_path();
    FILE* f = std::fopen(path.c_str(), "wb");
    CHECK(f != nullptr);
    if (f) {
        CHECK(std::fwrite(packed.data(), 1, packed.size(), f) == packed.size());
        std::fclose(f);
    }
    std::vector<uint8_t> read;
    CHECK(mods::hot_reloading::read_file_bytes(path, read, err));
    CHECK(read == packed);
    std::remove(path.c_str());

    if (g_failed) {
        std::fprintf(stderr, "pack_test: %d checks failed\n", g_failed);
        return 1;
    }
    std::puts("pack_test: all checks passed");
    return 0;
}
