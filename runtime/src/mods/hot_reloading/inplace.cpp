#include "mods/hot_reloading/archives.h"
#include "mods/hot_reloading/hot_reloading.h"

#include "core/runtime.h"
#include "guest_addr.h"
#include "mods/guest_mem.h"
#include "mods/sdk/nsmbu.h"

#include <cstdio>
#include <string>

namespace mods::hot_reloading {

const uint32_t kAreaTaskInstance = GD(0x101D1598);
const uint32_t kCourseTaskInstance = GD(0x101D15F0);
const uint32_t kCourseInfo = GD(0x101D18EC);
const uint32_t kCourseDataInstance = GD(0x101DB048);
const uint32_t kBgUnitTableMgrInstance = GD(0x101DAFC0);
const uint32_t kCourseDataLoadRecordCourseFiles = GC(0x0269A244);
const uint32_t kBgTexMgrInstance = GD(0x101DB014);
const uint32_t kBgTexMgrInitialize = GC(0x02693A24);
const uint32_t kAreaTaskSetLoopType = GC(0x024B5B20);
const uint32_t kBgUnitTableMgrInitialize = GC(0x0268E888);
const uint32_t kHeapFree = GC(0x029F1748);
const uint32_t kHeapFindContain = GC(0x02A0D45C);
const uint32_t kHeapMgrInstance = GD(0x101E8040);
const uint32_t kActorMgrSingleton = GD(0x101C30C8);
const uint32_t kActorCreateMgrSingleton = GD(0x101C30C0);
const uint32_t kActorMgrDestroy = GC(0x020098A8);
const uint32_t kActorCreateForAreaEnter = GC(0x0200684C);
const uint32_t kActorCreateForAreaEnterB = GC(0x02006F18);
constexpr uint32_t kCourseInfoEnterPathOff = 0x18u;
constexpr uint32_t kBgUnitTableMgrFlatOff = 0x3B0u;
constexpr uint32_t kBgUnitTableMgrGridOff = 0x40u;
constexpr uint32_t kBgUnitTableMgrFileStride = 0xCu;
constexpr uint32_t kBgUnitTableMgrLayerStride = 0x4u;

// clearTables_ / buildLayerGrids_ overwrite slot pointers without freeing.
bool free_bg_unit_table_mgr_slots(uint32_t mgr, uint32_t table_off, std::string& err) {
    for (uint32_t layer = 0; layer < 3u; ++layer) {
        for (uint32_t file = 0; file < 4u; ++file) {
            const uint32_t slot =
                mgr + table_off + file * kBgUnitTableMgrFileStride + layer * kBgUnitTableMgrLayerStride;
            uint32_t ptr = 0;
            if (!guest::read_u32(slot, ptr, err)) return false;
            if (ptr == 0) continue;
            guest_call(mods::scene::cpu(), kHeapFree, {ptr});
            if (!guest::write_u32(slot, 0, err)) return false;
        }
    }
    return true;
}

// clearTables_ with param==0 uses HeapMgr current-heap (0x02A0D554). That is
// often null on the scripting guest_call thread, so alloc returns 0 and the
// zero-loop stores to EA 0. Pass the heap that owns a live flat mirror instead.
bool bg_unit_table_mgr_heap(uint32_t mgr, uint32_t& heap, std::string& err) {
    heap = 0;
    uint32_t heap_mgr = 0;
    if (!guest::read_u32(kHeapMgrInstance, heap_mgr, err) || heap_mgr == 0) {
        err = "no heap mgr";
        return false;
    }
    for (uint32_t layer = 0; layer < 3u; ++layer) {
        for (uint32_t file = 0; file < 4u; ++file) {
            const uint32_t slot =
                mgr + kBgUnitTableMgrFlatOff + file * kBgUnitTableMgrFileStride +
                layer * kBgUnitTableMgrLayerStride;
            uint32_t ptr = 0;
            if (!guest::read_u32(slot, ptr, err)) return false;
            if (ptr == 0) continue;
            const uint32_t found = guest_call(mods::scene::cpu(), kHeapFindContain, {heap_mgr, ptr});
            if (found == 0) continue;
            heap = found;
            return true;
        }
    }
    err = "no bg flat heap";
    return false;
}

bool soft_reload_inplace(std::string& err) {
    if (!mods::scene::cpu()) {
        err = "no guest cpu";
        return false;
    }
    uint32_t area = 0;
    if (!guest::read_u32(kAreaTaskInstance, area, err)) return false;
    if (area == 0) {
        err = "no course";
        return false;
    }
    uint32_t course = 0;
    if (!guest::read_u32(kCourseTaskInstance, course, err)) return false;
    if (course == 0) {
        err = "no course task";
        return false;
    }
    uint32_t course_data = 0;
    if (!guest::read_u32(kCourseDataInstance, course_data, err)) return false;
    if (course_data == 0) {
        err = "no course data";
        return false;
    }
    uint32_t bg_mgr = 0;
    if (!guest::read_u32(kBgUnitTableMgrInstance, bg_mgr, err)) return false;
    if (bg_mgr == 0) {
        err = "no bg unit table mgr";
        return false;
    }
    uint32_t bg_heap = 0;
    if (!bg_unit_table_mgr_heap(bg_mgr, bg_heap, err)) return false;
    uint32_t actor_mgr = 0;
    if (!guest::read_u32(kActorMgrSingleton, actor_mgr, err) || actor_mgr == 0) {
        err = "no actor mgr";
        return false;
    }
    uint32_t actor_create = 0;
    if (!guest::read_u32(kActorCreateMgrSingleton, actor_create, err) || actor_create == 0) {
        err = "no actor create mgr";
        return false;
    }
    uint32_t course_info = 0;
    if (!guest::read_u32(kCourseInfo, course_info, err) || course_info == 0) {
        err = "no course info";
        return false;
    }
    uint32_t enter_path = 0;
    if (!guest::read_u32(course_info + kCourseInfoEnterPathOff, enter_path, err)) return false;

    // Drop live actors and Bg first. Those objects still point into the course,
    // tileset, and actor archives, so the archive bytes cannot change under them.
    guest_call(mods::scene::cpu(), kActorMgrDestroy, {actor_mgr});
    guest_call(mods::scene::cpu(), kAreaTaskSetLoopType, {area});
    // Free live flats (+0x3B0) and grid roots (+0x40), then initialize with the
    // owning heap so clearTables_ does not take the null current-heap path.
    // Nested grid block buffers still leak until a proper grid dtor exists.
    if (!free_bg_unit_table_mgr_slots(bg_mgr, kBgUnitTableMgrFlatOff, err)) return false;
    if (!free_bg_unit_table_mgr_slots(bg_mgr, kBgUnitTableMgrGridOff, err)) return false;
    // Host-read disk .szs and rebind the live archives. Mid-session
    // loadCourseResPack needs the outer SZS resident and OOMs on the live
    // course heap. Then reparse course bins, rebuild Bg from the new bgdat
    // layers, and respawn MapActors.
    if (!refresh_course_pack_archives(bg_heap, course_info, err)) return false;
    guest_call(mods::scene::cpu(), kCourseDataLoadRecordCourseFiles, {course_data});
    std::fprintf(stderr, "[soft_reload] reparsed course files\n");
    guest_call(mods::scene::cpu(), kBgUnitTableMgrInitialize, {bg_mgr, bg_heap});
    if (tileset_reloaded()) {
        uint8_t file_no = 0;
        if (!guest::read_u8(course_info + 0x12u, file_no, err)) return false;
        uint32_t bg_tex = 0;
        if (!guest::read_u32(kBgTexMgrInstance, bg_tex, err) || bg_tex == 0) {
            err = "no bg tex mgr";
            return false;
        }
        guest_call(mods::scene::cpu(), kBgTexMgrInitialize, {bg_tex, file_no, bg_heap});
        std::fprintf(stderr, "[soft_reload] reloaded tileset textures file=%u\n", file_no);
    }
    // Retail AreaTask prepare picks B when CourseInfo+0x18 == 3, else A.
    if (enter_path == 3u)
        guest_call(mods::scene::cpu(), kActorCreateForAreaEnterB, {actor_create});
    else
        guest_call(mods::scene::cpu(), kActorCreateForAreaEnter, {actor_create});
    return true;
}

}
