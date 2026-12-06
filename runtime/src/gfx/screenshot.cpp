
#include "gfx/screenshot.h"

#include <zlib.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <filesystem>
#include <mutex>
#include <set>
#include <thread>
#include <vector>

#include "input/input_map.h"
#include "overlay/hostui.h"
#include "platform/host.h"
#include "core/runtime.h"
#include "save/savestate.h"

#include "core/env.h"
#include "core/odin_log.h"
namespace screenshot {
namespace {

std::atomic<int> g_requests{0};

std::mutex& g_mu = *new std::mutex;
int g_gamepad = -1;
std::string& g_last_file = *new std::string;
std::set<std::string>& g_reserved = *new std::set<std::string>;

struct Job {
    std::string path;
    uint32_t w = 0, h = 0;
    size_t stride = 0;
    const uint8_t* pixels = nullptr;
    std::shared_ptr<const void> owner;
    uint64_t frame = 0;
    bool tv = false;
    bool bgra = false;
    std::chrono::steady_clock::time_point queued;
};
std::deque<Job>& g_jobs = *new std::deque<Job>;
std::condition_variable& g_cv = *new std::condition_variable;
std::condition_variable& g_cv_done = *new std::condition_variable;
bool g_worker = false;
constexpr size_t kMaxQueued = 6;

std::vector<uint64_t> scripted_frames_cxx() {
    std::vector<uint64_t> v;
    if (const char* e = env::TEST_SCREENSHOT())
        for (const char* p = e; *p;) {
            char* end;
            uint64_t f = strtoull(p, &end, 10);
            if (end == p) break;
            v.push_back(f);
            p = end;
            while (*p == ',') p++;
        }
    return v;
}

void put_be32(std::vector<uint8_t>& o, uint32_t v) {
    for (int s = 24; s >= 0; s -= 8) o.push_back(uint8_t(v >> s));
}
void chunk(FILE* f, const char* type, const uint8_t* data, size_t n, bool& ok) {
    std::vector<uint8_t> head;
    put_be32(head, uint32_t(n));
    head.insert(head.end(), type, type + 4);
    uLong crc = crc32(0, Z_NULL, 0);
    crc = crc32(crc, (const Bytef*)type, 4);
    if (n) crc = crc32(crc, data, uInt(n));
    std::vector<uint8_t> tail;
    put_be32(tail, uint32_t(crc));
    ok = ok && fwrite(head.data(), 1, head.size(), f) == head.size() && (!n || fwrite(data, 1, n, f) == n) &&
         fwrite(tail.data(), 1, tail.size(), f) == tail.size();
}

void worker() {
    host::set_thread_name("screenshot");
#ifdef __APPLE__
    pthread_set_qos_class_self_np(QOS_CLASS_UTILITY, 0);
#endif
    for (;;) {
        Job j;
        {
            std::unique_lock<std::mutex> lk(g_mu);
            g_cv.wait(lk, [] { return !g_jobs.empty(); });
            j = std::move(g_jobs.front());
            g_jobs.pop_front();
        }
        auto t0 = std::chrono::steady_clock::now();
        std::string tmp = j.path + ".part";
        bool ok = write_png(tmp, j.w, j.h, j.stride, j.pixels, j.bgra);
        j.owner.reset();
        std::error_code ec;
        if (ok) std::filesystem::rename(tmp, j.path, ec);
        if (!ok || ec) std::filesystem::remove(tmp, ec);
        auto ms = [](auto a, auto b) { return std::chrono::duration<double, std::milli>(b - a).count(); };
        std::string name = std::filesystem::path(j.path).filename().string();
        {
            std::lock_guard<std::mutex> lk(g_mu);
            g_reserved.erase(j.path);
            if (ok && j.tv) g_last_file = j.path;
        }
        g_cv_done.notify_all();
        if (ok) {
            LOG("[screenshot] wrote %s (%ux%u, frame %llu; %.0f ms after the frame, encoding %.0f ms)", j.path.c_str(), j.w, j.h,
                (unsigned long long)j.frame, ms(j.queued, std::chrono::steady_clock::now()), ms(t0, std::chrono::steady_clock::now()));
            if (j.tv) ss::notice("Screenshot saved: " + name);
        } else {
            LOG("[screenshot] could not write %s", j.path.c_str());
            if (j.tv) ss::notice("Screenshot could not be saved (" + dir() + ")");
        }
    }
}

std::string reserve_base() {
    char stamp[64];
    time_t t = time(nullptr);
    strftime(stamp, sizeof stamp, "NSMBU_%Y-%m-%d_%H-%M-%S", localtime(&t));
    const std::string d = dir() + "/";
    std::error_code ec;
    std::filesystem::create_directories(d, ec);
    std::lock_guard<std::mutex> lk(g_mu);
    for (int n = 1;; n++) {
        std::string base = d + stamp + (n > 1 ? "_" + std::to_string(n) : std::string());
        if (g_reserved.count(base + ".png") || std::filesystem::exists(base + ".png", ec) ||
            std::filesystem::exists(base + "_GamePad.png", ec))
            continue;
        g_reserved.insert(base + ".png");
        return base;
    }
}

int bound_pad() {
    return input_map::current().pad[input_map::kScreenshot];
}

}

std::string dir() {
    static const std::string d = [] {
        std::string p;
        if (const char* e = env::SCREENSHOT_DIR(); e && *e) p = e;
        else if (host::portable()) p = host::portable_user_dir() + "/screenshots";
        else {
#if defined(__APPLE__) && !TARGET_OS_IPHONE

            p = std::string(getenv("HOME") ? getenv("HOME") : ".") + "/Library/Application Support/nsmbu/screenshots";
#else
            p = host::config_dir() + "/screenshots";
#endif
        }
        return p;
    }();
    return d;
}

void finish() {
    std::unique_lock<std::mutex> lk(g_mu);
    if (g_reserved.empty()) return;
    LOG("[screenshot] waiting for %zu screenshot(s) to be written", g_reserved.size());
    if (!g_cv_done.wait_for(lk, std::chrono::seconds(10), [] { return g_reserved.empty(); }))
        LOG("[screenshot] gave up waiting: %zu not written", g_reserved.size());
}

std::string last_file() {
    std::lock_guard<std::mutex> lk(g_mu);
    return g_last_file;
}

void request() {
    g_requests.fetch_add(1);
}

bool key_down_cxx(int code) {
    if (code < 0 || code > 255) return false;
    for (int k : input_map::current().keys[input_map::kScreenshot])
        if (k == code) {
            request();
            return true;
        }
    return false;
}

#if NSMBU_HAS_ODIN
extern "C" void screenshot_key_down(int code, int first, int second, int* out);
#endif

bool odin_take_key_down(int code, int first, int second, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("key_down");
    if (!out)
        return false;
    screenshot_key_down(code, first, second, out);
    return true;
#else
    (void)code;
    (void)first;
    (void)second;
    (void)out;
    return false;
#endif
}

void odin_compare_key_down(int code, int first, int second, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    screenshot_key_down(code, first, second, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER key_down code=%d first=%d second=%d cpp=%d odin=%d", code, first, second, cxx, odin);
#else
    (void)code;
    (void)first;
    (void)second;
    (void)cxx;
#endif
}

bool key_down(int code) {
    const auto& keys = input_map::current().keys[input_map::kScreenshot];
    if (env::ODIN_ONLY.enabled()) {
        int odin = 0;
        if (odin_take_key_down(code, keys[0], keys[1], &odin)) {
            if (odin)
                request();
            return odin != 0;
        }
    }
    const bool cxx = key_down_cxx(code);
    env::odin_only_note_fallback();
    if (env::ODIN.enabled())
        odin_compare_key_down(code, keys[0], keys[1], cxx ? 1 : 0);
    return cxx;
}

#if NSMBU_HAS_ODIN
extern "C" void screenshot_poll(int have, float sample, int* now);
#endif

bool odin_take_poll(int have, float sample, int* now) {
#if NSMBU_HAS_ODIN
    odin_only_log("poll_controller");
    if (!now)
        return false;
    screenshot_poll(have, sample, now);
    return true;
#else
    (void)have;
    (void)sample;
    (void)now;
    return false;
#endif
}

void odin_compare_poll(int have, float sample, int cxx) {
#if NSMBU_HAS_ODIN
    int odin = 0;
    screenshot_poll(have, sample, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER poll_controller have=%d sample=%.3f cpp=%d odin=%d", have, sample, cxx, odin);
#else
    (void)have;
    (void)sample;
    (void)cxx;
#endif
}

void poll_controller(const float* values) {
    static bool prev = false;
    const int p = bound_pad();
    const bool have = p > input_map::kPadNone && p < input_map::kPadCount && values != nullptr;
    const float sample = have ? values[p] : 0;
    if (env::ODIN_ONLY.enabled()) {
        int now = 0;
        if (odin_take_poll(have ? 1 : 0, sample, &now)) {
            if (now && !prev)
                request();
            prev = now != 0;
            return;
        }
    }
    const bool now = have && sample > 0.5f;
    if (now && !prev)
        request();
    prev = now;
    env::odin_only_note_fallback();
    if (env::ODIN.enabled())
        odin_compare_poll(have ? 1 : 0, sample, now ? 1 : 0);
}

bool gamepad_too() {
    std::lock_guard<std::mutex> lk(g_mu);
    if (g_gamepad < 0) {
        if (const char* e = env::SCREENSHOT_GAMEPAD(); e && *e) g_gamepad = atoi(e) != 0;
        else {
            std::string v;
            g_gamepad = hostui::get("screenshotGamePad", v) && v == "1";
        }
    }
    return g_gamepad == 1;
}

void set_gamepad_too(bool on) {
    {
        std::lock_guard<std::mutex> lk(g_mu);
        g_gamepad = on;
    }
    hostui::set("screenshotGamePad", on ? "1" : "0");
}

namespace {
double g_intervals[6];
int g_interval_n = 0, g_after = -1;
uint64_t g_shot_frame = 0;
std::string g_interval_log;
void note_swap(uint64_t frame) {
    static auto last = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    double ms = std::chrono::duration<double, std::milli>(now - last).count();
    last = now;
    if (g_after >= 0) {
        char b[32];
        snprintf(b, sizeof b, " %.1f", ms);
        g_interval_log += b;
        if (++g_after == 6) {
            LOG("[screenshot] frame %llu: swap intervals (ms) before%s | after%s", (unsigned long long)g_shot_frame,
                [] {
                    std::string s;
                    for (int i = 0; i < 6; i++) {
                        char b[32];
                        snprintf(b, sizeof b, " %.1f", g_intervals[(g_interval_n + i) % 6]);
                        s += b;
                    }
                    return s;
                }().c_str(),
                g_interval_log.c_str());
            g_after = -1;
        }
        return;
    }
    g_intervals[g_interval_n] = ms;
    g_interval_n = (g_interval_n + 1) % 6;
    (void)frame;
}
}

#if NSMBU_HAS_ODIN
extern "C" void screenshot_scripted(const char* text, uint64_t* out, int* count, int* overflow);
#endif

bool odin_take_scripted(const char* text, uint64_t* out, int* count) {
#if NSMBU_HAS_ODIN
    odin_only_log("scripted_frames");
    if (!count)
        return false;
    int overflow = 0;
    screenshot_scripted(text, out, count, &overflow);
    return overflow == 0 && *count >= 0 && *count <= 64;
#else
    (void)text;
    (void)out;
    (void)count;
    return false;
#endif
}

void odin_compare_scripted(const char* text, const std::vector<uint64_t>& cxx) {
#if NSMBU_HAS_ODIN
    if (cxx.size() > 64)
        return;
    uint64_t out[64] = {};
    int count = 0;
    int overflow = 0;
    screenshot_scripted(text, out, &count, &overflow);
    if (overflow || count < 0 || count > 64)
        return;
    bool same = count == (int)cxx.size();
    for (int i = 0; same && i < count; ++i)
        same = out[i] == cxx[i];
    if (!same)
        log_msg("[odin] DIFFER scripted_frames count=%d odin=%d", (int)cxx.size(), count);
#else
    (void)text;
    (void)cxx;
#endif
}

std::vector<uint64_t> scripted_frames() {
    const char* text = env::TEST_SCREENSHOT();
    const bool fits = text == nullptr || std::strlen(text) <= 4096;
    if (env::ODIN_ONLY.enabled() && fits) {
        uint64_t out[64] = {};
        int count = 0;
        if (odin_take_scripted(text, out, &count))
            return {out, out + count};
    }
    const std::vector<uint64_t> cxx = scripted_frames_cxx();
    env::odin_only_note_fallback();
    if (fits && env::ODIN.enabled())
        odin_compare_scripted(text, cxx);
    return cxx;
}

bool take(uint64_t frame, std::string& tv, std::string& gamepad) {
    static const std::vector<uint64_t> scripted = scripted_frames();
    note_swap(frame);
    bool want = g_requests.exchange(0) > 0;
    if (!scripted.empty() && std::find(scripted.begin(), scripted.end(), frame) != scripted.end()) want = true;
    if (!want) return false;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        if (g_jobs.size() >= kMaxQueued) {
            LOG("[screenshot] frame %llu: skipped, %zu pictures are still being saved", (unsigned long long)frame, g_jobs.size());
            ss::notice("Screenshot skipped: still saving the previous ones");
            return false;
        }
    }
    std::string base = reserve_base();
    tv = base + ".png";
    gamepad = gamepad_too() ? base + "_GamePad.png" : std::string();
    if (!gamepad.empty()) {
        std::lock_guard<std::mutex> lk(g_mu);
        g_reserved.insert(gamepad);
    }
    LOG("[screenshot] frame %llu: taking %s%s", (unsigned long long)frame, tv.c_str(), gamepad.empty() ? "" : " (+ GamePad)");
    if (g_after < 0) {
        g_after = 0;
        g_shot_frame = frame;
        g_interval_log.clear();
    }
    return true;
}

void write_async(const std::string& path, uint32_t width, uint32_t height, size_t stride, const uint8_t* pixels,
                 std::shared_ptr<const void> owner, uint64_t frame, bool tv, bool bgra) {
    std::lock_guard<std::mutex> lk(g_mu);
    if (!g_worker) {
        std::thread(worker).detach();
        g_worker = true;
    }
    if (!pixels || !width || !height) {
        g_reserved.erase(path);
        g_cv_done.notify_all();
        return;
    }
    g_jobs.push_back({path, width, height, stride, pixels, std::move(owner), frame, tv, bgra, std::chrono::steady_clock::now()});
    g_cv.notify_one();
}

bool write_png_cxx(const std::string& path, uint32_t width, uint32_t height, size_t stride, const uint8_t* rgba, bool bgra) {
    if (!width || !height || !rgba) return false;

    const size_t rowBytes = size_t(width) * 3;
    std::vector<uint8_t> raw(rowBytes * 2), filtered((rowBytes + 1) * height);
    uint8_t* prev = raw.data();
    uint8_t* cur = raw.data() + rowBytes;
    memset(prev, 0, rowBytes);
    std::vector<uint8_t> cand[5];
    for (auto& c : cand) c.resize(rowBytes);
    for (uint32_t y = 0; y < height; y++) {
        const uint8_t* src = rgba + size_t(y) * stride;
        if (bgra)
            for (uint32_t x = 0; x < width; x++) {
                cur[x * 3] = src[x * 4 + 2];
                cur[x * 3 + 1] = src[x * 4 + 1];
                cur[x * 3 + 2] = src[x * 4];
            }
        else
            for (uint32_t x = 0; x < width; x++) memcpy(cur + x * 3, src + x * 4, 3);
        uint64_t best = ~0ull;
        int bestF = 0;
        for (int f = 0; f < 5; f++) {
            uint8_t* o = cand[f].data();
            uint64_t sum = 0;
            for (size_t i = 0; i < rowBytes; i++) {
                int a = i >= 3 ? cur[i - 3] : 0, b = prev[i], c = i >= 3 ? prev[i - 3] : 0, v = cur[i], pr;
                switch (f) {
                case 0: pr = 0; break;
                case 1: pr = a; break;
                case 2: pr = b; break;
                case 3: pr = (a + b) / 2; break;
                default: {
                    int p = a + b - c, pa = abs(p - a), pb = abs(p - b), pc = abs(p - c);
                    pr = pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
                }
                }
                uint8_t r = uint8_t(v - pr);
                o[i] = r;
                sum += r < 128 ? r : 256 - r;
            }
            if (sum < best) { best = sum; bestF = f; }
        }
        uint8_t* out = filtered.data() + size_t(y) * (rowBytes + 1);
        out[0] = uint8_t(bestF);
        memcpy(out + 1, cand[bestF].data(), rowBytes);
        std::swap(prev, cur);
    }
    uLongf zn = compressBound(uLong(filtered.size()));
    std::vector<uint8_t> z(zn);

    if (compress2(z.data(), &zn, filtered.data(), uLong(filtered.size()), 4) != Z_OK) return false;
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    static const uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    bool ok = fwrite(sig, 1, 8, f) == 8;
    std::vector<uint8_t> ihdr;
    put_be32(ihdr, width);
    put_be32(ihdr, height);
    ihdr.insert(ihdr.end(), {8, 2, 0, 0, 0});
    chunk(f, "IHDR", ihdr.data(), ihdr.size(), ok);
    const uint8_t srgb = 0;
    chunk(f, "sRGB", &srgb, 1, ok);
    chunk(f, "IDAT", z.data(), zn, ok);
    chunk(f, "IEND", nullptr, 0, ok);
    ok = fclose(f) == 0 && ok;
    return ok;
}

#if NSMBU_HAS_ODIN
extern "C" void screenshot_png_bytes(int width, int height, int stride, const uint8_t* rgba, int bgra, void** out_ptr, int* out_n, int* overflow);
#endif

bool png_bytes_fit(uint32_t width, uint32_t height, size_t stride, const uint8_t* rgba) {
    if (!width || !height || !rgba || width > 4096 || height > 4096 || stride > (1u << 20) || stride < size_t(width) * 4)
        return false;
    const uint64_t row = uint64_t(width) * 3;
    if (row + 1 > 262144 || (row + 1) * height > 262144)
        return false;
    return true;
}

bool odin_take_png(uint32_t width, uint32_t height, size_t stride, const uint8_t* rgba, bool bgra, void** out_ptr, int* out_n) {
#if NSMBU_HAS_ODIN
    odin_only_log("write_png");
    if (!out_ptr || !out_n)
        return false;
    int overflow = 0;
    screenshot_png_bytes((int)width, (int)height, (int)stride, rgba, bgra ? 1 : 0, out_ptr, out_n, &overflow);
    return overflow == 0;
#else
    (void)width;
    (void)height;
    (void)stride;
    (void)rgba;
    (void)bgra;
    (void)out_ptr;
    (void)out_n;
    return false;
#endif
}

bool write_odin_png(const std::string& path, void* bytes, int n) {
    if (!bytes || n <= 0)
        return false;
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) {
        free(bytes);
        return false;
    }
    const bool wrote = fwrite(bytes, 1, (size_t)n, f) == (size_t)n;
    const bool closed = fclose(f) == 0;
    free(bytes);
    return wrote && closed;
}

void odin_compare_png(const std::string& path, uint32_t width, uint32_t height, size_t stride, const uint8_t* rgba, bool bgra, bool cxx) {
#if NSMBU_HAS_ODIN
    void* bytes = nullptr;
    int n = 0;
    int overflow = 0;
    screenshot_png_bytes((int)width, (int)height, (int)stride, rgba, bgra ? 1 : 0, &bytes, &n, &overflow);
    if (overflow)
        return;
    if (!cxx) {
        if (bytes)
            log_msg("[odin] DIFFER write_png cpp=0 odin_bytes=%d", n);
        free(bytes);
        return;
    }
    FILE* f = fopen(path.c_str(), "rb");
    if (!f || n <= 0 || !bytes) {
        if (f)
            fclose(f);
        free(bytes);
        log_msg("[odin] DIFFER write_png missing file odin_bytes=%d", n);
        return;
    }
    std::vector<uint8_t> got((size_t)n + 1);
    const size_t read = fread(got.data(), 1, got.size(), f);
    fclose(f);
    if (read != (size_t)n || memcmp(got.data(), bytes, (size_t)n) != 0)
        log_msg("[odin] DIFFER write_png cpp_file=%zu odin_bytes=%d", read, n);
    free(bytes);
#else
    (void)path;
    (void)width;
    (void)height;
    (void)stride;
    (void)rgba;
    (void)bgra;
    (void)cxx;
#endif
}

bool write_png(const std::string& path, uint32_t width, uint32_t height, size_t stride, const uint8_t* rgba, bool bgra) {
    const bool fits = png_bytes_fit(width, height, stride, rgba) && path.size() <= 4096;
    if (env::ODIN_ONLY.enabled() && fits) {
        void* bytes = nullptr;
        int n = 0;
        if (odin_take_png(width, height, stride, rgba, bgra, &bytes, &n))
            return write_odin_png(path, bytes, n);
    }
    const bool cxx = write_png_cxx(path, width, height, stride, rgba, bgra);
    env::odin_only_note_fallback();
    if (fits && env::ODIN.enabled())
        odin_compare_png(path, width, height, stride, rgba, bgra, cxx);
    return cxx;
}

}
