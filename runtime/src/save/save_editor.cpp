#include "save/save_editor.h"

#include "platform/host.h"
#include "save/portable_state.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace save_editor {
namespace {

uint8_t* main_rec(std::vector<uint8_t>& image, size_t file) {
    return image.data() + pstate::kNsmbuMainOff + file * pstate::kNsmbuSlotSize;
}

const uint8_t* main_rec(const std::vector<uint8_t>& image, size_t file) {
    return image.data() + pstate::kNsmbuMainOff + file * pstate::kNsmbuSlotSize;
}

uint8_t* quick_rec(std::vector<uint8_t>& image, size_t file) {
    return image.data() + pstate::kNsmbuQuickOff + file * pstate::kNsmbuSlotSize;
}

const uint8_t* quick_rec(const std::vector<uint8_t>& image, size_t file) {
    return image.data() + pstate::kNsmbuQuickOff + file * pstate::kNsmbuSlotSize;
}

constexpr size_t kLevelFlagOff = 0x6B;
constexpr size_t kStarCoinOff = 0x124;
constexpr size_t kCompleteOff = 0x1E;
constexpr size_t kScoreOff = 0x30;

uint32_t be32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

void put_be32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

Slot read_record(const uint8_t* rec, const uint8_t* quick) {
    Slot s;
    s.used = rec[0] != 0;
    s.coins = rec[2];
    s.world = rec[4];
    s.section = rec[5];
    s.node = rec[6];
    for (int i = 0; i < 4; i++) s.lives[i] = rec[0x0C + (size_t)i];
    if (s.lives[0] == 0) s.lives[0] = 5;
    s.complete_flags = rec[kCompleteOff];
    s.score = be32(rec + kScoreOff);
    std::memcpy(s.level_flags.data(), rec + kLevelFlagOff, kLevelFlagCount);
    std::memcpy(s.star_coins.data(), rec + kStarCoinOff, kStarCoinLevels);
    if (quick && quick[0]) {
        s.quick_differs = std::memcmp(rec, quick, pstate::kNsmbuSlotSize) != 0;
    }
    return s;
}

void write_record(uint8_t* rec, const Slot& s) {
    rec[0] = s.used ? 1 : 0;
  // keep rec[1] (last player count) if slot already used; set 1 for new slots
    if (s.used && rec[1] == 0) rec[1] = 1;
    rec[2] = s.coins;
    rec[4] = s.world;
    rec[5] = s.section;
    rec[6] = s.node;
    for (int i = 0; i < 4; i++) rec[0x0C + (size_t)i] = s.lives[i];
    rec[kCompleteOff] = s.complete_flags;
    put_be32(rec + kScoreOff, s.score);
    std::memcpy(rec + kLevelFlagOff, s.level_flags.data(), kLevelFlagCount);
    std::memcpy(rec + kStarCoinOff, s.star_coins.data(), kStarCoinLevels);
}

bool valid_header(const std::vector<uint8_t>& image) {
    if (image.size() != pstate::kNsmbuSaveDataSize) return false;
    return std::memcmp(image.data(), "RPSD", 4) == 0;
}

}  // namespace

std::string rp_savedata_path(const std::string& save_dir) {
    if (save_dir.empty()) return {};
    return save_dir + "/common/rp_savedata.dat";
}

bool load_file(Document& doc, const std::string& path, std::string& why) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) {
        why = "could not open save file";
        return false;
    }
    std::vector<uint8_t> buf(pstate::kNsmbuSaveDataSize);
    size_t got = fread(buf.data(), 1, buf.size(), f);
    fclose(f);
    if (got != buf.size()) {
        why = "save file has the wrong size";
        return false;
    }
    if (!valid_header(buf)) {
        why = "not an NSMBU save (RPSD header missing)";
        return false;
    }
    doc.bytes = std::move(buf);
    doc.loaded = true;
    doc.dirty = false;
    doc.path = path;
    doc.last_file = doc.bytes[7];
    if (doc.last_file > 2) doc.last_file = 0;
    if (doc.story_file < 0 || doc.story_file >= (int)kStoryFiles) doc.story_file = (int)doc.last_file;
    return true;
}

bool save_file(Document& doc, std::string& why) {
    if (!doc.loaded || doc.path.empty()) {
        why = "nothing to save";
        return false;
    }
    if (!valid_header(doc.bytes)) {
        why = "save data is invalid";
        return false;
    }
    pstate::seal_nsmbu_savedata(doc.bytes);
    std::string tmp = doc.path + ".tmp";
    FILE* f = fopen(tmp.c_str(), "wb");
    if (!f) {
        why = "could not write save file";
        return false;
    }
    bool ok = fwrite(doc.bytes.data(), 1, doc.bytes.size(), f) == doc.bytes.size();
    ok = fclose(f) == 0 && ok;
    if (ok) ok = host::replace_file(tmp, doc.path);
    else remove(tmp.c_str());
    if (!ok) {
        why = "could not replace save file";
        return false;
    }
    doc.dirty = false;
    return true;
}

Slot read_slot(const Document& doc, size_t file) {
    if (!doc.loaded || file >= kStoryFiles) return {};
    return read_record(main_rec(doc.bytes, file), quick_rec(doc.bytes, file));
}

void write_slot(Document& doc, size_t file, const Slot& slot) {
    if (!doc.loaded || file >= kStoryFiles) return;
    write_record(main_rec(doc.bytes, file), slot);
    doc.dirty = true;
}

void unlock_all_courses(Slot& slot) {
    for (size_t i = 0; i < kLevelFlagCount; i++) slot.level_flags[i] = 3;
}

void max_star_coins(Slot& slot) {
    for (size_t i = 0; i < kStarCoinLevels; i++) slot.star_coins[i] = 0x77;
}

void clear_quick_slot(Document& doc, size_t file) {
    if (!doc.loaded || file >= kStoryFiles) return;
    std::memset(quick_rec(doc.bytes, file), 0, pstate::kNsmbuSlotSize);
    doc.dirty = true;
}

void set_last_file(Document& doc, uint8_t file) {
    if (!doc.loaded || file >= kStoryFiles) return;
    doc.bytes[7] = file;
    doc.last_file = file;
    doc.dirty = true;
}

namespace {

constexpr uint8_t kNumbered[kWorldCount] = {5, 6, 5, 5, 7, 7, 6, 4, 9};
constexpr uint8_t kToad[kWorldCount] = {3, 3, 3, 3, 3, 3, 3, 0, 4};
constexpr uint8_t kAmbush[kWorldCount] = {2, 2, 2, 4, 3, 0, 2, 0, 0};
constexpr uint8_t kCompleteBase[kWorldCount] = {0, 14, 28, 42, 58, 76, 89, 104, 110};
constexpr uint8_t kStarBase[kWorldCount] = {0, 8, 17, 26, 35, 47, 57, 67, 73};
constexpr uint8_t kWorldFlags[kWorldCount] = {0x15, 0x15, 0x17, 0x17, 0x57, 0x1c, 0x56, 0x30, 0x00};

constexpr const char* kWorldNames[kWorldCount] = {
    "Acorn Plains",
    "Layer-Cake Desert",
    "Sparkling Waters",
    "Frosted Glacier",
    "Soda Jungle",
    "Rock-Candy Mines",
    "Meringue Clouds",
    "Peach's Castle",
    "Superstar Road",
};

struct Title {
    uint8_t world;
    uint8_t course;
    const char* name;
};

constexpr Title kTitles[] = {
    {0, 0, "Acorn Plains Way"},
    {0, 1, "Tilted Tunnel"},
    {0, 2, "Yoshi Hill"},
    {0, 3, "Mushroom Heights"},
    {0, 4, "Rise of the Piranha Plants"},
    {0, 12, "Blooper's Secret Lair"},
    {0, 20, "Crushing-Cogs Tower"},
    {0, 22, "Lemmy's Swingback Castle"},
    {0, 24, "Acorn Plains Toad House"},
    {0, 57, "Secret Island Toad House"},
    {1, 0, "Stone-Eye Zone"},
    {1, 1, "Perilous Pokey Cave"},
    {1, 2, "Fire Snake Cavern"},
    {1, 3, "Spike's Spouting Sands"},
    {1, 4, "Dry Desert Mushrooms"},
    {1, 5, "Blooming Lakitus"},
    {1, 13, "Piranha Plants on Ice"},
    {1, 20, "Stoneslide Tower"},
    {1, 22, "Morton's Compactor Castle"},
    {2, 0, "Waterspout Beach"},
    {2, 1, "Tropical Refresher"},
    {2, 2, "Above the Cheep Cheep Seas"},
    {2, 3, "Urchin Shoals"},
    {2, 4, "Dragoneel's Undersea Grotto"},
    {2, 14, "Skyward Stalk"},
    {2, 19, "Haunted Shipwreck"},
    {2, 20, "Giant Skewer Tower"},
    {2, 22, "Larry's Torpedo Castle"},
    {3, 0, "Spinning-Star Sky"},
    {3, 1, "Cooligan Fields"},
    {3, 2, "Prickly Goombas!"},
    {3, 3, "Scaling the Mountainside"},
    {3, 4, "Icicle Caverns"},
    {3, 15, "Fliprus Lake"},
    {3, 19, "Swaying Ghost House"},
    {3, 20, "Freezing-Rain Tower"},
    {3, 22, "Wendy's Shifting Castle"},
    {4, 0, "Jungle of the Giants"},
    {4, 1, "Bridge over Poisoned Waters"},
    {4, 2, "Bramball Woods"},
    {4, 3, "Painted Swampland"},
    {4, 4, "Deepsea Ruins"},
    {4, 5, "Seesaw Bridge"},
    {4, 6, "Wiggler Stampede"},
    {4, 16, "Flight of the Para-Beetles"},
    {4, 19, "Which-Way Labyrinth"},
    {4, 20, "Snake Block Tower"},
    {4, 22, "Iggy's Volcanic Castle"},
    {4, 36, "The Mighty Cannonship"},
    {5, 0, "Fuzzy Clifftop"},
    {5, 1, "Porcupuffer Falls"},
    {5, 2, "Waddlewing's Nest"},
    {5, 3, "Light Blocks, Dark Tower"},
    {5, 4, "Walking Piranha Plants!"},
    {5, 5, "Thrilling Spine Coaster"},
    {5, 6, "Shifting-Floor Cave"},
    {5, 20, "Grinding-Stone Tower"},
    {5, 21, "Screwtop Tower"},
    {5, 22, "Roy's Conveyor Castle"},
    {6, 0, "Land of Flying Blocks"},
    {6, 1, "Seesaw Shrooms"},
    {6, 2, "Switchback Hill"},
    {6, 3, "Bouncy Cloud Boomerangs"},
    {6, 4, "A Quick Dip in the Sky"},
    {6, 5, "Snaking above Mist Valley"},
    {6, 19, "Spinning Spirit House"},
    {6, 20, "Slide Lift Tower"},
    {6, 22, "Ludwig's Clockwork Castle"},
    {6, 36, "Boarding the Airship"},
    {7, 0, "Meteor Moat"},
    {7, 1, "Magma-River Cruise"},
    {7, 2, "Rising Tides of Lava"},
    {7, 3, "Firefall Cliffs"},
    {7, 41, "Red-Hot Elevator Ride"},
    {7, 42, "The Final Battle"},
    {8, 0, "Spine-Tingling Spine Coaster"},
    {8, 1, "Run for It"},
    {8, 2, "Swim for Your Life!"},
    {8, 3, "Hammerswing Caverns"},
    {8, 4, "Spinning Platforms of Doom"},
    {8, 5, "Fire Bar Cliffs"},
    {8, 6, "Lakitu! Lakitu! Lakitu!"},
    {8, 7, "Pendulum Castle"},
    {8, 8, "Follow That Shell!"},
};

int pop_upto(uint8_t flags, int bit) {
    const uint32_t mask = (1u << bit) | ((1u << bit) - 1u);
    return __builtin_popcount(flags & mask);
}

int map_course(int world, int course, bool stars) {
    if (world < 0 || world >= kWorldCount || course < 0) return -1;
    const int numbered = kNumbered[world];
    const int base = stars ? kStarBase[world] : kCompleteBase[world];
    if (course < numbered) return base + course;
    int index = base + numbered;
    if (!stars) {
        int toad_i = -1;
        if (course >= 0x2E && course < 0x2E + 8) toad_i = course - 0x27;
        else if (course >= 0x18 && course < 0x18 + 7) toad_i = course - 0x18;
        if (toad_i >= 0 && toad_i < kToad[world]) return index + toad_i;
        index += kToad[world];
        if (world == 0 && course == 0x39) return index;
        if (world == 0) index += 1;
        int ambush_i = -1;
        if (course >= 0x36 && course < 0x36 + 3) ambush_i = course - 0x33;
        else if (course >= 0x1F && course < 0x1F + 3) ambush_i = course - 0x1F;
        if (ambush_i >= 0 && ambush_i < kAmbush[world]) return index + ambush_i;
        index += kAmbush[world];
    }
    const uint8_t flags = kWorldFlags[world];
    auto special = [&](int bit) -> int {
        if ((flags & (1u << bit)) == 0) return -1;
        return index + pop_upto(flags, bit) - 1;
    };
    if (course == world + 12) return special(0);
    if (course == 0x13) return special(1);
    if (course == 0x14) return special(2);
    if (course == 0x15) return special(3);
    if (course == 0x16 && world != 7) return special(4);
    if (course == 0x24) return special(6);
    if (course == 0x29 && world == 7) return special(4);
    if (course == 0x2A) return special(5);
    return -1;
}

const char* title_for(int world, int course) {
    for (const Title& title : kTitles) {
        if (title.world == world && title.course == course) return title.name;
    }
    if (course == 0x39) return "Secret Island Toad House";
    if ((course >= 0x18 && course < 0x18 + 7) || (course >= 0x2E && course < 0x2E + 8)) return "Toad House";
    if ((course >= 0x1F && course < 0x1F + 3) || (course >= 0x36 && course < 0x36 + 3)) return "Ambush";
    return nullptr;
}

}  // namespace

const char* world_name(int world) {
    if (world < 0 || world >= kWorldCount) return "";
    return kWorldNames[world];
}

int course_flag_index(int world, int course) { return map_course(world, course, false); }

int course_star_index(int world, int course) { return map_course(world, course, true); }

int world_courses(int world, Course* out, int cap) {
    if (!out || cap <= 0 || world < 0 || world >= kWorldCount) return 0;
    int n = 0;
    for (int course = 0; course < 0x40 && n < cap; course++) {
        const int flag = course_flag_index(world, course);
        const int star = course_star_index(world, course);
        if (flag < 0 && star < 0) continue;
        out[n].world = (uint8_t)world;
        out[n].course = (uint8_t)course;
        out[n].flag = flag;
        out[n].star = star;
        out[n].name = title_for(world, course);
        n++;
    }
    std::sort(out, out + n, [](const Course& a, const Course& b) {
        const int ia = a.flag >= 0 ? a.flag : a.star;
        const int ib = b.flag >= 0 ? b.flag : b.star;
        return ia < ib;
    });
    return n;
}

int star_coins_collected(const Slot& slot, int star_index) {
    if (star_index < 0 || star_index >= 82) return 0;
    const uint8_t byte = slot.star_coins[(size_t)star_index / 2];
    const uint8_t nibble = (star_index & 1) ? (uint8_t)(byte >> 4) : (uint8_t)(byte & 0x0F);
    int n = 0;
    if (nibble & 1) n++;
    if (nibble & 2) n++;
    if (nibble & 4) n++;
    return n;
}

void set_star_coins_collected(Slot& slot, int star_index, int count) {
    if (star_index < 0 || star_index >= 82) return;
    if (count < 0) count = 0;
    if (count > 3) count = 3;
    const uint8_t mask = count == 0 ? 0 : (uint8_t)((1u << count) - 1u);
    uint8_t& byte = slot.star_coins[(size_t)star_index / 2];
    if (star_index & 1) byte = (uint8_t)((byte & 0x0F) | (mask << 4));
    else byte = (uint8_t)((byte & 0xF0) | mask);
}

uint8_t level_flag(const Slot& slot, int flag_index) {
    if (flag_index < 0 || flag_index >= (int)kLevelFlagCount) return 0;
    return slot.level_flags[(size_t)flag_index];
}

void set_level_flag(Slot& slot, int flag_index, uint8_t flags) {
    if (flag_index < 0 || flag_index >= (int)kLevelFlagCount) return;
    slot.level_flags[(size_t)flag_index] = flags;
}

}  // namespace save_editor