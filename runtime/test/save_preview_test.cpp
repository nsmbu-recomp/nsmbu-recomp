#include "core/env.h"
#include "save/save_preview.h"
#include "save/portable_state.h"

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static std::vector<std::string> logs;
void log_msg(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    logs.push_back(buf);
    fprintf(stderr, "%s\n", buf);
}

static void put_be32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static std::vector<uint8_t> blank() {
    std::vector<uint8_t> image(pstate::kNsmbuSaveDataSize, 0);
    image[0] = 'R';
    image[1] = 'P';
    image[2] = 'S';
    image[3] = 'D';
    image[4] = 1;
    image[5] = 2;
    image[6] = 3;
    image[7] = 0;
    return image;
}

static uint8_t* main_rec(std::vector<uint8_t>& image, size_t file) {
    return image.data() + pstate::kNsmbuMainOff + file * pstate::kNsmbuSlotSize;
}

static uint8_t* quick_rec(std::vector<uint8_t>& image, size_t file) {
    return image.data() + pstate::kNsmbuQuickOff + file * pstate::kNsmbuSlotSize;
}

static save_preview::Info file_info(int files, uint8_t last, bool used, uint32_t seconds) {
    save_preview::Info info;
    info.present = true;
    info.readable = true;
    info.version[0] = 1;
    info.version[1] = 2;
    info.version[2] = 3;
    info.used_files = files;
    info.last_file = last;
    info.current.used = used;
    info.current.lives = 8;
    info.current.coins = 42;
    info.current.world = 2;
    info.current.courses = 2;
    info.current.play_seconds = seconds;
    return info;
}

int main() {
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());
    {
        auto info = save_preview::inspect_bytes(nullptr, 0);
        assert(!info.present && !info.readable);
        assert(save_preview::summary(info) == "No game save yet.");
    }
    {
        std::vector<uint8_t> short_buf(16, 0);
        auto info = save_preview::inspect_bytes(short_buf.data(), short_buf.size());
        assert(!info.present);
    }
    {
        auto image = blank();
        image[0] = 'X';
        auto info = save_preview::inspect_bytes(image.data(), image.size());
        assert(info.present && !info.readable);
        assert(save_preview::summary(info) == "Game save could not be read.");
    }
    {
        auto image = blank();
        auto info = save_preview::inspect_bytes(image.data(), image.size());
        assert(info.readable && info.used_files == 0 && info.last_file == 0 && !info.current.used);
        assert(info.version[0] == 1 && info.version[1] == 2 && info.version[2] == 3);
        assert(save_preview::summary(info).find("empty") != std::string::npos);
    }
    {
        auto image = blank();
        image[7] = 1;
        uint8_t* rec = main_rec(image, 1);
        rec[0] = 1;
        rec[2] = 42;
        rec[4] = 2;
        rec[5] = 1;
        rec[6] = 7;
        rec[0x0C] = 8;
        put_be32(rec + 0x30, 3661);
        rec[0x6B] = 1;
        rec[0x6B + 1] = 2;
        rec[0x6B + 2] = 0;
        auto info = save_preview::inspect_bytes(image.data(), image.size());
        assert(info.readable && info.used_files == 1 && info.last_file == 1);
        assert(info.current.used && !info.current.from_quick);
        assert(info.current.lives == 8 && info.current.coins == 42);
        assert(info.current.world == 2 && info.current.section == 1 && info.current.node == 7);
        assert(info.current.courses == 2 && info.current.play_seconds == 3661);
        std::string line = save_preview::summary(info);
        assert(line.find("last file 2") != std::string::npos);
        assert(line.find("World 3") != std::string::npos);
        assert(line.find("8 lives") != std::string::npos);
        assert(line.find("42 coins") != std::string::npos);
        assert(line.find("2 courses") != std::string::npos);
        assert(line.find("1h 1m") != std::string::npos);
    }
    {
        auto image = blank();
        uint8_t* main = main_rec(image, 0);
        main[0] = 1;
        main[0x0C] = 3;
        uint8_t* quick = quick_rec(image, 0);
        quick[0] = 1;
        quick[0x0C] = 0;
        quick[4] = 4;
        auto info = save_preview::inspect_bytes(image.data(), image.size());
        assert(info.current.from_quick && info.current.lives == 5 && info.current.world == 4);
    }
    {
        auto image = blank();
        main_rec(image, 0)[0] = 1;
        main_rec(image, 2)[0] = 1;
        image[7] = 2;
        auto info = save_preview::inspect_bytes(image.data(), image.size());
        assert(info.used_files == 2 && info.last_file == 2 && info.current.used);
    }
    assert(save_preview::inspect_dir("").present == false);
    assert(save_preview::inspect_file("/no/such/rp_savedata.dat").present == false);
    save_preview::Info none;
    save_preview::Info unread;
    unread.present = true;
    const save_preview::Info cases[] = {none, unread, file_info(0, 0, false, 0), file_info(1, 1, true, 3661),
                                        file_info(2, 0, true, 90), file_info(3, 0, true, 15)};
    std::string saved[6];
    for (int i = 0; i < 6; i++)
        saved[i] = save_preview::summary(cases[i]);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int i = 0; i < 6; i++)
        assert(save_preview::summary(cases[i]) == saved[i]);
    assert(save_preview::play_time(3661) == "1h 1m");
    assert(save_preview::play_time(3600) == "1h 0m");
    assert(save_preview::play_time(90) == "1m 30s");
    assert(save_preview::play_time(60) == "1m 0s");
    assert(save_preview::play_time(15) == "15s");
    assert(save_preview::play_time(0) == "0s");
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(save_preview::summary(cases[3]) == saved[3]);
    assert(save_preview::play_time(3661) == "1h 1m");
    assert(save_preview::play_time(0) == "0s");
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    auto rich = blank();
    rich[7] = 1;
    uint8_t* rec = main_rec(rich, 1);
    rec[0] = 1;
    rec[2] = 42;
    rec[4] = 2;
    rec[5] = 1;
    rec[6] = 7;
    rec[0x0C] = 8;
    put_be32(rec + 0x30, 3661);
    rec[0x6B] = 1;
    rec[0x6B + 1] = 2;
    auto quick = blank();
    main_rec(quick, 0)[0] = 1;
    main_rec(quick, 0)[0x0C] = 3;
    quick_rec(quick, 0)[0] = 1;
    quick_rec(quick, 0)[4] = 4;
    auto two = blank();
    main_rec(two, 0)[0] = 1;
    main_rec(two, 2)[0] = 1;
    two[7] = 2;
    auto high = blank();
    high[7] = 9;
    auto bad = blank();
    bad[0] = 'X';
    std::vector<uint8_t> short_buf(16, 0);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    auto miss = save_preview::inspect_bytes(nullptr, 0);
    auto tiny = save_preview::inspect_bytes(short_buf.data(), short_buf.size());
    auto broke = save_preview::inspect_bytes(bad.data(), bad.size());
    auto empty = save_preview::inspect_bytes(blank().data(), blank().size());
    auto full = save_preview::inspect_bytes(rich.data(), rich.size());
    auto fast = save_preview::inspect_bytes(quick.data(), quick.size());
    auto pair = save_preview::inspect_bytes(two.data(), two.size());
    auto clamped = save_preview::inspect_bytes(high.data(), high.size());
    assert(!miss.present && !tiny.present);
    assert(broke.present && !broke.readable);
    assert(empty.readable && empty.used_files == 0 && !empty.current.used && empty.version[0] == 1);
    assert(full.used_files == 1 && full.last_file == 1 && full.current.coins == 42 && full.current.world == 2);
    assert(full.current.section == 1 && full.current.node == 7 && full.current.lives == 8);
    assert(full.current.courses == 2 && full.current.play_seconds == 3661 && !full.current.from_quick);
    assert(fast.current.from_quick && fast.current.lives == 5 && fast.current.world == 4);
    assert(pair.used_files == 2 && pair.last_file == 2 && pair.current.used);
    assert(clamped.readable && clamped.last_file == 5 && !clamped.current.used);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    auto only = save_preview::inspect_bytes(rich.data(), rich.size());
    assert(only.current.courses == 2 && only.current.play_seconds == 3661 && only.last_file == 1);
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    puts("save_preview_test: summary and inspect_bytes passed");
    return 0;
}
