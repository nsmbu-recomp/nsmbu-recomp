#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace save_editor {

constexpr size_t kStoryFiles = 3;
constexpr size_t kLevelFlagCount = 123;
constexpr size_t kStarCoinLevels = 41;
constexpr int kWorldCount = 9;
constexpr int kMaxWorldCourses = 24;

struct Slot {
    bool used = false;
    uint8_t lives[4] = {5, 0, 0, 0};
    uint8_t coins = 0;
    uint8_t world = 0;
    uint8_t section = 0;
    uint8_t node = 0;
    uint8_t complete_flags = 0;
    uint32_t score = 0;
    std::array<uint8_t, kLevelFlagCount> level_flags{};
    std::array<uint8_t, kStarCoinLevels> star_coins{};
    bool quick_differs = false;
};

struct Document {
    std::vector<uint8_t> bytes;
    bool loaded = false;
    bool dirty = false;
    int story_file = 0;
    uint8_t last_file = 0;
    std::string path;
};

struct Course {
    uint8_t world = 0;
    uint8_t course = 0;
    int flag = -1;
    int star = -1;
    const char* name = nullptr;
};

std::string rp_savedata_path(const std::string& save_dir);

bool load_file(Document& doc, const std::string& path, std::string& why);
bool save_file(Document& doc, std::string& why);

Slot read_slot(const Document& doc, size_t file);
void write_slot(Document& doc, size_t file, const Slot& slot);

void unlock_all_courses(Slot& slot);
void max_star_coins(Slot& slot);
void clear_quick_slot(Document& doc, size_t file);

void set_last_file(Document& doc, uint8_t file);

const char* world_name(int world);
int course_flag_index(int world, int course);
int course_star_index(int world, int course);
int world_courses(int world, Course* out, int cap);

int star_coins_collected(const Slot& slot, int star_index);
void set_star_coins_collected(Slot& slot, int star_index, int count);

uint8_t level_flag(const Slot& slot, int flag_index);
void set_level_flag(Slot& slot, int flag_index, uint8_t flags);

}  // namespace save_editor
