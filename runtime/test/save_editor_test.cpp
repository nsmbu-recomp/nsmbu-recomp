#include "save/save_editor.h"
#include "save/portable_state.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

static std::vector<uint8_t> blank_image() {
    std::vector<uint8_t> image(pstate::kNsmbuSaveDataSize, 0);
    image[0] = 'R';
    image[1] = 'P';
    image[2] = 'S';
    image[3] = 'D';
    image[4] = 1;
    image[7] = 0;
    return image;
}

int main() {
    const auto dir = std::filesystem::temp_directory_path() / "nsmbu_save_editor_test";
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    std::filesystem::create_directories(dir / "common", ec);
    const std::string path = (dir / "common" / "rp_savedata.dat").string();

    {
        auto image = blank_image();
        FILE* f = fopen(path.c_str(), "wb");
        assert(f);
        assert(fwrite(image.data(), 1, image.size(), f) == image.size());
        fclose(f);
    }

    save_editor::Document doc;
    std::string why;
    assert(save_editor::load_file(doc, path, why));
    save_editor::Slot slot = save_editor::read_slot(doc, 0);
    assert(!slot.used);
    slot.used = true;
    slot.lives[0] = 12;
    slot.coins = 7;
    slot.world = 1;
    slot.section = 2;
    slot.node = 3;
    slot.score = 123456;
    save_editor::unlock_all_courses(slot);
    save_editor::write_slot(doc, 0, slot);
    assert(doc.dirty);
    assert(save_editor::save_file(doc, why));
    assert(!doc.dirty);
    assert(pstate::nsmbu_savedata_ok(doc.bytes));

    save_editor::Document round;
    assert(save_editor::load_file(round, path, why));
    save_editor::Slot back = save_editor::read_slot(round, 0);
    assert(back.used && back.lives[0] == 12 && back.coins == 7);
    assert(back.world == 1 && back.section == 2 && back.node == 3);
    assert(back.score == 123456);
    assert(back.level_flags[0] == 3 && back.level_flags[122] == 3);

    save_editor::max_star_coins(slot);
    save_editor::write_slot(doc, 0, slot);
    assert(slot.star_coins[0] == 0x77);
    assert(save_editor::star_coins_collected(slot, 0) == 3);
    assert(save_editor::star_coins_collected(slot, 1) == 3);
    save_editor::set_star_coins_collected(slot, 1, 1);
    assert(save_editor::star_coins_collected(slot, 0) == 3);
    assert(save_editor::star_coins_collected(slot, 1) == 1);
    save_editor::clear_quick_slot(doc, 0);
    assert(doc.dirty);

    assert(save_editor::course_flag_index(0, 0) == 0);
    assert(save_editor::course_star_index(0, 0) == 0);
    assert(save_editor::course_flag_index(0, 12) == 11);
    assert(save_editor::course_star_index(0, 12) == 5);
    assert(save_editor::course_flag_index(0, 22) == 13);
    assert(save_editor::course_star_index(0, 22) == 7);
    assert(save_editor::course_flag_index(7, 41) == 108);
    assert(save_editor::course_star_index(7, 42) == 72);
    assert(save_editor::course_flag_index(8, 8) == 118);
    assert(save_editor::course_star_index(8, 8) == 81);
    assert(save_editor::course_star_index(0, 24) == -1);

    std::set<int> flags;
    std::set<int> stars;
    for (int world = 0; world < save_editor::kWorldCount; world++) {
        save_editor::Course courses[save_editor::kMaxWorldCourses];
        const int n = save_editor::world_courses(world, courses, save_editor::kMaxWorldCourses);
        assert(n > 0);
        for (int i = 0; i < n; i++) {
            if (courses[i].flag >= 0) flags.insert(courses[i].flag);
            if (courses[i].star >= 0) stars.insert(courses[i].star);
        }
    }
    assert(flags.size() == save_editor::kLevelFlagCount);
    assert(stars.size() == 82);
    assert(std::strcmp(save_editor::world_name(0), "Acorn Plains") == 0);

    std::filesystem::remove_all(dir, ec);
    return 0;
}
