#include "hooks/guest_view.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#elif defined(__APPLE__)
#include <mach/mach.h>
#include <mach/mach_vm.h>
#else
#include <sys/mman.h>
#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS MAP_ANON
#endif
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

constexpr uint32_t kField = 0x11000000u;
constexpr uint32_t kMgr = 0x11001000u;
constexpr uint32_t kActor = 0x11002000u;

bool reserve_guest_arena() {
#ifdef _WIN32
    void* arena = VirtualAlloc(PPC_MEM_BASE, 0x100000000ull, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    return arena == PPC_MEM_BASE;
#elif defined(__APPLE__)
    mach_vm_address_t addr = (mach_vm_address_t)PPC_MEM_BASE;
    return mach_vm_allocate(mach_task_self(), &addr, 0x100000000ull, VM_FLAGS_FIXED) == KERN_SUCCESS;
#else
    return true;
#endif
}

bool map_guest(uint32_t ea, uint32_t size) {
    const uint32_t page = ea & ~0xfffu;
    const uint32_t end = (ea + size + 0xfffu) & ~0xfffu;
    void* want = PPC_MEM_BASE + page;
#ifdef _WIN32
    if (VirtualAlloc(want, end - page, MEM_COMMIT, PAGE_READWRITE) == want) return true;
    return VirtualAlloc(want, end - page, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE) == want;
#elif defined(__APPLE__)
    (void)want;
    (void)end;
    (void)page;
    return true;
#else
    return mmap(want, end - page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == want;
#endif
}

void test_slot_math() {
    CHECK(guest_view::field_game_slot() == 0x101D1604u);
    CHECK(guest_view::player_mgr_slot() == 0x101E6994u);
    CHECK(guest_view::area_task_slot() == 0x101D1598u);
    CHECK(guest_view::course_info_slot() == 0x101D18ECu);
    CHECK(guest_view::course_task_slot() == 0x101D15F0u);
    CHECK(guest_view::timer_slot() == 0x101D15F4u);
    CHECK(guest_view::field_player_slot(kField, 0) == kField + 0x24u);
    CHECK(guest_view::field_player_slot(kField, 1) == kField + 0x24u + 0x48u);
    CHECK(guest_view::field_player_slot(kField, 3) == kField + 0x24u + 3u * 0x48u);
}

void seed_player() {
    st32(guest_view::field_game_slot(), kField);
    st32(guest_view::player_mgr_slot(), kMgr);
    st32(kMgr + guest_view::kPlayerActorBase, kActor);
    const uint32_t slot = guest_view::field_player_slot(kField, 0);
    st32(slot + guest_view::kLives, 5);
    st32(slot + guest_view::kCoins, 12);
    st32(slot + guest_view::kMode, 1);
    st32(kField + guest_view::kCourseCoins, 3);
    st32(kActor + guest_view::kActorMode, 2);
    stf32(kActor + guest_view::kPosX, 100.5);
    stf32(kActor + guest_view::kPosY, -20.25);
    stf32(kActor + guest_view::kPosZ, 3000.0);
}

void test_course_slots() {
    st32(guest_view::area_task_slot(), 0x11003000u);
    st32(guest_view::course_info_slot(), 0x11004000u);
    st32(guest_view::course_task_slot(), 0x11005000u);
    st32(guest_view::timer_slot(), 0x11006000u);
    CHECK(guest_view::area_task() == 0x11003000u);
    CHECK(guest_view::course_info() == 0x11004000u);
    CHECK(guest_view::course_task() == 0x11005000u);
    CHECK(guest_view::timer() == 0x11006000u);
    CHECK(guest_view::course_play_active());
    st32(guest_view::area_task_slot(), 0);
    CHECK(!guest_view::course_play_active());
}

void test_snapshot_and_mode() {
    guest_view::PlayerSnapshot snap;
    CHECK(guest_view::player_snapshot(snap, 0));
    CHECK(snap.player == 0);
    CHECK(snap.lives == 5);
    CHECK(snap.coins == 12);
    CHECK(snap.course_coins == 3);
    CHECK(snap.mode == 2);
    CHECK(snap.x == 100.5f);
    CHECK(snap.y == -20.25f);
    CHECK(snap.z == 3000.0f);
    CHECK(guest_view::player_actor(0) == kActor);
    CHECK(!guest_view::player_snapshot(snap, 4));
    CHECK(guest_view::set_player_mode(0, 4));
    CHECK(ld32(guest_view::field_player_slot(kField, 0) + guest_view::kMode) == 4);
    CHECK(ld32(kActor + guest_view::kActorMode) == 4);
    CHECK(!guest_view::set_player_mode(0, 9));
}

}

int main() {
    if (!reserve_guest_arena()) {
        std::fprintf(stderr, "guest_view_test: reserve guest arena failed\n");
        return 1;
    }
    if (!map_guest(guest_view::field_game_slot(), 4) || !map_guest(guest_view::player_mgr_slot(), 4) ||
        !map_guest(guest_view::area_task_slot(), 4) || !map_guest(guest_view::course_info_slot(), 4) ||
        !map_guest(guest_view::course_task_slot(), 4) || !map_guest(guest_view::timer_slot(), 4) ||
        !map_guest(kField, 0x200) || !map_guest(kMgr, 0x40) || !map_guest(kActor, 0x510)) {
        std::fprintf(stderr, "guest_view_test: mmap guest pages failed\n");
        return 1;
    }
    test_slot_math();
    seed_player();
    test_course_slots();
    test_snapshot_and_mode();
    if (g_failed) {
        std::fprintf(stderr, "guest_view_test: %d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("guest_view_test: all checks passed\n");
    return 0;
}
