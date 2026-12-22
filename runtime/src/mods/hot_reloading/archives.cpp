#include "mods/hot_reloading/archives.h"
#include "mods/hot_reloading/pack.h"

#include "core/runtime.h"
#include "guest_addr.h"
#include "hooks/guest_view.h"
#include "hooks/interp.h"
#include "mods/guest_mem.h"
#include "mods/sdk/nsmbu.h"
#include "platform/host.h"

#include <algorithm>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace mods::hot_reloading {

struct PackArchiveSnap {
    std::string pack;
    std::map<std::string, uint64_t> hashes;
};

PackArchiveSnap g_pack_snap;
bool g_tileset_reloaded = false;

bool read_pack_archive_hashes(const std::string& pack, const std::string& path,
                               std::map<std::string, uint64_t>& hashes, std::string& err);

struct PackSnapJob {
    std::mutex mu;
    std::condition_variable cv;
    std::string pack;
    std::string path;
    uint64_t gen = 0;
    bool have_req = false;
    bool done = false;
    bool ok = false;
    std::map<std::string, uint64_t> hashes;
};

PackSnapJob g_snap_job;
std::once_flag g_snap_worker;

void snap_worker_loop() {
    for (;;) {
        std::string pack;
        std::string path;
        uint64_t gen = 0;
        {
            std::unique_lock lock(g_snap_job.mu);
            g_snap_job.cv.wait(lock, [] { return g_snap_job.have_req; });
            pack = g_snap_job.pack;
            path = g_snap_job.path;
            gen = g_snap_job.gen;
            g_snap_job.have_req = false;
        }
        std::map<std::string, uint64_t> hashes;
        std::string err;
        const bool ok = read_pack_archive_hashes(pack, path, hashes, err);
        std::lock_guard lock(g_snap_job.mu);
        if (gen != g_snap_job.gen) continue;
        g_snap_job.ok = ok;
        g_snap_job.hashes = std::move(hashes);
        g_snap_job.done = true;
        g_snap_job.cv.notify_all();
    }
}

void ensure_snap_worker() {
    std::call_once(g_snap_worker, [] {
        std::thread([] {
            host::set_thread_name("pack snapshot");
            snap_worker_loop();
        }).detach();
    });
}

void drop_pack_snapshot() {
    g_pack_snap = {};
    std::lock_guard lock(g_snap_job.mu);
    if (g_snap_job.pack.empty() && !g_snap_job.have_req && !g_snap_job.done) return;
    g_snap_job.gen++;
    g_snap_job.have_req = false;
    g_snap_job.done = false;
    g_snap_job.ok = false;
    g_snap_job.pack.clear();
    g_snap_job.path.clear();
    g_snap_job.hashes.clear();
    g_snap_job.cv.notify_all();
}

void publish_pack_snapshot() {
    std::lock_guard lock(g_snap_job.mu);
    if (!g_snap_job.done) return;
    if (g_snap_job.ok && !g_snap_job.hashes.empty()) {
        g_pack_snap.pack = g_snap_job.pack;
        g_pack_snap.hashes = g_snap_job.hashes;
    }
}

void request_pack_snapshot(const std::string& pack, const std::string& path) {
    ensure_snap_worker();
    std::lock_guard lock(g_snap_job.mu);
    if (g_snap_job.pack == pack && g_snap_job.path == path &&
        (g_snap_job.have_req || (g_snap_job.done && g_snap_job.ok)))
        return;
    g_snap_job.gen++;
    g_snap_job.pack = pack;
    g_snap_job.path = path;
    g_snap_job.have_req = true;
    g_snap_job.done = false;
    g_snap_job.ok = false;
    g_snap_job.hashes.clear();
    g_snap_job.cv.notify_all();
}

const uint32_t kResMgrInstance = GD(0x101E7D94);
const uint32_t kResMgrGetArchiveRes = GC(0x029D3CA0);
const uint32_t kSafeStringVtbl = GD(0x100B703C);
const uint32_t kModelResourceMgrInstance = GD(0x101D2D50);
const uint32_t kModelResourceMgrGetResource = GC(0x024F60EC);
const uint32_t kModelResourceMgrLoadResFile = GC(0x024F6140);
const uint32_t kModelResourceMgrRemove = GC(0x024F72D0);
const uint32_t kModelResourceDtor = GC(0x024F5684);
const uint32_t kHeapAlloc = GC(0x029F1858);

constexpr uint32_t kArchiveRawDataOff = 0x14u;
constexpr uint32_t kArchiveRawSizeOff = 0x18u;
constexpr uint32_t kArchiveBufferSizeOff = 0x1Cu;
constexpr uint32_t kSharcHeaderOff = 0x28u;
constexpr uint32_t kSharcFatOff = 0x2Cu;
constexpr uint32_t kSharcFntOff = 0x30u;
constexpr uint32_t kSharcFatSizeOff = 0x34u;
constexpr uint32_t kSharcFatPtrOff = 0x38u;
constexpr uint32_t kSharcDataBlockOff = 0x3Cu;
constexpr uint32_t kResMgrCourseArchiveOff = 0x10u;

bool rebind_sarc_archive(uint32_t archive, const uint8_t* bytes, size_t len, uint32_t heap,
                          std::string& err) {
    if (archive == 0 || bytes == nullptr || len < 0x20 || std::memcmp(bytes, "SARC", 4) != 0) {
        err = "archive rebind needs a SARC";
        return false;
    }
    SarcHeader header;
    if (!sarc_header(bytes, len, header) || !header.big_endian) {
        err = "archive rebind needs a big-endian SARC";
        return false;
    }
    const uint16_t header_size = header.header_size;
    const uint32_t data_off = header.data_off;
    const uint16_t count = header.count;
    if (header_size != 0x14 || data_off < 0x20 || data_off > len) {
        err = "archive SARC header is bad";
        return false;
    }
    uint32_t raw = 0;
    uint32_t raw_size = 0;
    uint32_t buffer_size = 0;
    if (!guest::read_u32(archive + kArchiveRawDataOff, raw, err)) return false;
    if (!guest::read_u32(archive + kArchiveRawSizeOff, raw_size, err)) return false;
    if (!guest::read_u32(archive + kArchiveBufferSizeOff, buffer_size, err)) return false;
    if (raw == 0) {
        err = "archive has no data";
        return false;
    }
    uint8_t magic[4] = {};
    std::string raw_bytes;
    if (!guest::read_bytes(raw, 4, raw_bytes, err) || raw_bytes.size() != 4 ||
        std::memcmp(raw_bytes.data(), "SARC", 4) != 0) {
        err = "live archive data is not SARC";
        return false;
    }
    uint32_t dest = raw;
    if (len > buffer_size) {
        dest = guest_call(mods::scene::cpu(), kHeapAlloc, {(uint32_t)len, heap, 0x2000u});
        if (dest == 0) {
            err = "archive alloc failed";
            return false;
        }
        if (!guest::write_u32(archive + kArchiveRawDataOff, dest, err)) return false;
        if (!guest::write_u32(archive + kArchiveBufferSizeOff, (uint32_t)len, err)) return false;
    }
    for (size_t at = 0; at < len;) {
        const size_t chunk = std::min(len - at, size_t(1u << 20));
        if (!guest::write_bytes(dest + (uint32_t)at, bytes + at, chunk, err)) return false;
        at += chunk;
    }
    if (!guest::write_u32(archive + kArchiveRawSizeOff, (uint32_t)len, err)) return false;
    const uint32_t fat = dest + header_size;
    const uint32_t fat_entries = fat + 0x0Cu;
    const uint32_t fnt = fat_entries + (uint32_t)count * 16u + 8u;
    if (!guest::write_u32(archive + kSharcHeaderOff, dest, err)) return false;
    if (!guest::write_u32(archive + kSharcFatOff, fat, err)) return false;
    if (!guest::write_u32(archive + kSharcFntOff, fnt, err)) return false;
    if (!guest::write_u32(archive + kSharcFatSizeOff, count, err)) return false;
    if (!guest::write_u32(archive + kSharcFatPtrOff, fat_entries, err)) return false;
    if (!guest::write_u32(archive + kSharcDataBlockOff, dest + data_off, err)) return false;
    return true;
}

bool bind_sarc_view(uint32_t archive, uint32_t dest, const uint8_t* bytes, size_t len, std::string& err) {
    if (archive == 0 || dest == 0 || bytes == nullptr || len < 0x20 || std::memcmp(bytes, "SARC", 4) != 0) {
        err = "archive view needs a SARC";
        return false;
    }
    SarcHeader header;
    if (!sarc_header(bytes, len, header) || !header.big_endian) {
        err = "archive view needs a big-endian SARC";
        return false;
    }
    const uint16_t header_size = header.header_size;
    const uint32_t data_off = header.data_off;
    const uint16_t count = header.count;
    if (header_size != 0x14 || data_off < 0x20 || data_off > len) {
        err = "archive SARC header is bad";
        return false;
    }
    if (!guest::write_u32(archive + kArchiveRawDataOff, dest, err)) return false;
    if (!guest::write_u32(archive + kArchiveRawSizeOff, (uint32_t)len, err)) return false;
    if (!guest::write_u32(archive + kArchiveBufferSizeOff, (uint32_t)len, err)) return false;
    const uint32_t fat = dest + header_size;
    const uint32_t fat_entries = fat + 0x0Cu;
    const uint32_t fnt = fat_entries + (uint32_t)count * 16u + 8u;
    if (!guest::write_u32(archive + kSharcHeaderOff, dest, err)) return false;
    if (!guest::write_u32(archive + kSharcFatOff, fat, err)) return false;
    if (!guest::write_u32(archive + kSharcFntOff, fnt, err)) return false;
    if (!guest::write_u32(archive + kSharcFatSizeOff, count, err)) return false;
    if (!guest::write_u32(archive + kSharcFatPtrOff, fat_entries, err)) return false;
    if (!guest::write_u32(archive + kSharcDataBlockOff, dest + data_off, err)) return false;
    return true;
}

bool guest_safe_string(uint32_t heap, const std::string& text, uint32_t& out, std::string& err) {
    const uint32_t cstr = guest_call(mods::scene::cpu(), kHeapAlloc, {(uint32_t)text.size() + 1u, heap, 4u});
    const uint32_t obj = guest_call(mods::scene::cpu(), kHeapAlloc, {8u, heap, 4u});
    if (cstr == 0 || obj == 0) {
        err = "safe string alloc failed";
        return false;
    }
    if (!guest::write_bytes(cstr, text.c_str(), text.size() + 1u, err)) return false;
    if (!guest::write_u32(obj, cstr, err)) return false;
    if (!guest::write_u32(obj + 4u, kSafeStringVtbl, err)) return false;
    out = obj;
    return true;
}

uint64_t hash_bytes(const uint8_t* bytes, size_t len) {
    uint64_t hash = 1469598103934665603ull;
    for (size_t i = 0; i < len; ++i) {
        hash ^= bytes[i];
        hash *= 1099511628211ull;
    }
    return hash;
}

bool read_pack_archive_hashes(const std::string& pack, const std::string& path,
                               std::map<std::string, uint64_t>& hashes, std::string& err) {
    std::vector<uint8_t> raw;
    if (!read_file_bytes(path, raw, err)) return false;
    std::vector<uint8_t> outer;
    if (!decode_pack(raw, outer, err)) return false;
    std::vector<SarcEntry> entries;
    if (!sarc_entries(outer.data(), outer.size(), entries, err)) return false;
    hashes.clear();
    for (const SarcEntry& entry : entries) {
        std::vector<uint8_t> payload(outer.begin() + (std::ptrdiff_t)entry.off,
                                     outer.begin() + (std::ptrdiff_t)(entry.off + entry.len));
        payload = yaz0_decode(payload);
        hashes[entry.name] = hash_bytes(payload.data(), payload.size());
    }
    (void)pack;
    return true;
}

void snapshot_live_pack_archives() {
    std::string err;
    uint32_t course_info = 0;
    if (!guest::read_u32(guest_view::course_info_slot(), course_info, err) || course_info == 0) {
        drop_pack_snapshot();
        return;
    }
    uint32_t area = 0;
    if (!guest::read_u32(guest_view::area_task_slot(), area, err) || area == 0) {
        drop_pack_snapshot();
        return;
    }
    std::string pack;
    std::string path;
    if (!live_pack_path(course_info, pack, path, err)) return;
    publish_pack_snapshot();
    if (g_pack_snap.pack == pack && !g_pack_snap.hashes.empty()) return;
    if (interp::course_setup_active()) return;
    request_pack_snapshot(pack, path);
}

void wait_pack_snapshot() {
    snapshot_live_pack_archives();
    std::unique_lock lock(g_snap_job.mu);
    if (g_snap_job.pack.empty()) return;
    g_snap_job.cv.wait(lock, [] { return g_snap_job.done || g_snap_job.pack.empty(); });
    lock.unlock();
    publish_pack_snapshot();
}

bool archive_has_model(const std::vector<uint8_t>& payload, const std::string& name) {
    if (payload.size() < 0x20 || std::memcmp(payload.data(), "SARC", 4) != 0) return false;
    const std::string file = name + ".bfres";
    size_t off = 0, len = 0;
    return sarc_find(payload.data(), payload.size(), file.c_str(), &off, &len);
}

bool reload_pack_archive(uint32_t heap, uint32_t res_mgr, const std::string& name,
                          const std::vector<uint8_t>& payload, std::string& err) {
    uint32_t key = 0;
    if (!guest_safe_string(heap, name, key, err)) return false;
    const uint32_t archive = guest_call(mods::scene::cpu(), kResMgrGetArchiveRes, {res_mgr, key});
    if (archive == 0) {
        err = "no live archive " + name;
        return false;
    }
    uint32_t model_mgr = 0;
    if (!guest::read_u32(kModelResourceMgrInstance, model_mgr, err)) return false;
    uint32_t model = 0;
    if (model_mgr != 0) model = guest_call(mods::scene::cpu(), kModelResourceMgrGetResource, {model_mgr, key});
    if (model != 0) {
        guest_call(mods::scene::cpu(), kModelResourceDtor, {model, 1u});
        guest_call(mods::scene::cpu(), kModelResourceMgrRemove, {model_mgr, key});
    }
    if (!rebind_sarc_archive(archive, payload.data(), payload.size(), heap, err)) {
        err = name + ": " + err;
        return false;
    }
    if (model_mgr != 0 && archive_has_model(payload, name)) {
        if (guest_call(mods::scene::cpu(), kModelResourceMgrLoadResFile, {model_mgr, key, key, heap}) == 0 &&
            guest_call(mods::scene::cpu(), kModelResourceMgrGetResource, {model_mgr, key}) == 0) {
            err = "load model failed " + name;
            return false;
        }
    }
    std::fprintf(stderr, "[soft_reload] reload archive %s ea=%08x len=%zu model=%d\n", name.c_str(),
                 archive, payload.size(), model != 0 ? 1 : 0);
    return true;
}

bool reload_outer_pack_archive(uint32_t heap, uint32_t res_mgr, uint32_t course_raw,
                               const std::vector<uint8_t>& outer, const std::string& name,
                               const std::vector<uint8_t>& payload, std::string& err) {
    size_t off = 0, len = 0;
    if (!sarc_find(outer.data(), outer.size(), name.c_str(), &off, &len) ||
        off > outer.size() || len > outer.size() - off) {
        err = "no outer file " + name;
        return false;
    }
    if (payload.size() != len) {
        err = name + ": outer archive view needs uncompressed bytes";
        return false;
    }
    uint32_t key = 0;
    if (!guest_safe_string(heap, name, key, err)) return false;
    const uint32_t archive = guest_call(mods::scene::cpu(), kResMgrGetArchiveRes, {res_mgr, key});
    if (archive == 0) return true;
    if (name.rfind("Pa", 0) == 0) g_tileset_reloaded = true;
    uint32_t model_mgr = 0;
    if (!guest::read_u32(kModelResourceMgrInstance, model_mgr, err)) return false;
    uint32_t model = 0;
    if (model_mgr != 0) model = guest_call(mods::scene::cpu(), kModelResourceMgrGetResource, {model_mgr, key});
    if (model != 0) {
        guest_call(mods::scene::cpu(), kModelResourceDtor, {model, 1u});
        guest_call(mods::scene::cpu(), kModelResourceMgrRemove, {model_mgr, key});
    }
    if (!bind_sarc_view(archive, course_raw + (uint32_t)off, payload.data(), payload.size(), err)) {
        err = name + ": " + err;
        return false;
    }
    if (model_mgr != 0 && archive_has_model(payload, name)) {
        if (guest_call(mods::scene::cpu(), kModelResourceMgrLoadResFile, {model_mgr, key, key, heap}) == 0 &&
            guest_call(mods::scene::cpu(), kModelResourceMgrGetResource, {model_mgr, key}) == 0) {
            err = "load model failed " + name;
            return false;
        }
    }
    std::fprintf(stderr, "[soft_reload] retarget archive %s ea=%08x len=%zu model=%d\n", name.c_str(),
                 archive, payload.size(), model != 0 ? 1 : 0);
    return true;
}

bool refresh_course_pack_archives(uint32_t heap, uint32_t course_info, std::string& err) {
    g_tileset_reloaded = false;
    if (heap == 0) {
        err = "course pack refresh needs heap";
        return false;
    }
    std::string pack;
    std::string path;
    if (!live_pack_path(course_info, pack, path, err)) return false;

    std::vector<uint8_t> raw;
    if (!read_file_bytes(path, raw, err)) return false;
    std::vector<uint8_t> outer;
    if (!decode_pack(raw, outer, err)) return false;

    uint32_t res_mgr = 0;
    if (!guest::read_u32(kResMgrInstance, res_mgr, err) || res_mgr == 0) {
        err = "no res mgr";
        return false;
    }
    uint32_t course_archive = 0;
    if (!guest::read_u32(res_mgr + kResMgrCourseArchiveOff, course_archive, err) ||
        course_archive == 0) {
        err = "no course archive";
        return false;
    }

    std::vector<uint8_t> course_sarc;
    if (!course_sarc_bytes(outer, pack, course_sarc, err)) return false;
    const bool course_is_outer = course_sarc.size() == outer.size();
    if (!rebind_sarc_archive(course_archive, course_sarc.data(), course_sarc.size(), heap, err)) {
        err = pack + ": " + err;
        return false;
    }
    std::fprintf(stderr, "[soft_reload] refresh course archive %s ea=%08x len=%zu\n", pack.c_str(),
                 course_archive, course_sarc.size());
    uint32_t course_raw = 0;
    if (course_is_outer &&
        (!guest::read_u32(course_archive + kArchiveRawDataOff, course_raw, err) || course_raw == 0)) {
        err = "course archive has no data";
        return false;
    }

    const bool have_snap = g_pack_snap.pack == pack && !g_pack_snap.hashes.empty();
    std::vector<SarcEntry> entries;
    if (!sarc_entries(outer.data(), outer.size(), entries, err)) return false;
    std::map<std::string, uint64_t> hashes;
    for (const SarcEntry& entry : entries) {
        std::vector<uint8_t> payload(outer.begin() + (std::ptrdiff_t)entry.off,
                                     outer.begin() + (std::ptrdiff_t)(entry.off + entry.len));
        payload = yaz0_decode(payload);
        const uint64_t hash = hash_bytes(payload.data(), payload.size());
        hashes[entry.name] = hash;
        if (entry.name == pack) continue;
        if (payload.size() < 0x20 || std::memcmp(payload.data(), "SARC", 4) != 0) continue;
        if (course_is_outer) {
            if (!reload_outer_pack_archive(heap, res_mgr, course_raw, outer, entry.name, payload, err))
                return false;
            continue;
        }
        const auto old = g_pack_snap.hashes.find(entry.name);
        const bool changed = !have_snap || old == g_pack_snap.hashes.end() || old->second != hash;
        if (!changed) continue;
        uint32_t key = 0;
        if (!guest_safe_string(heap, entry.name, key, err)) return false;
        if (guest_call(mods::scene::cpu(), kResMgrGetArchiveRes, {res_mgr, key}) == 0) continue;
        if (!reload_pack_archive(heap, res_mgr, entry.name, payload, err)) return false;
        if (entry.name.rfind("Pa", 0) == 0) g_tileset_reloaded = true;
    }
    g_pack_snap.pack = pack;
    g_pack_snap.hashes = std::move(hashes);
    return true;
}

bool tileset_reloaded() {
    return g_tileset_reloaded;
}

}
