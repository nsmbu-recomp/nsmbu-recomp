

#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "input/input.h"

namespace input_map {

enum Action : int {
    kA, kB, kX, kY, kL, kR, kZL, kZR, kPlus, kMinus, kHome,
    kDUp, kDDown, kDLeft, kDRight, kStickLClick, kStickRClick,
    kLUp, kLDown, kLLeft, kLRight,
    kRUp, kRDown, kRLeft, kRRight,
    kScreenshot,
    kActionCount
};
const char* action_id(int a);
const char* action_label(int a);
uint32_t action_bit(int a);
void odin_compare_action_bit(int a, uint32_t cxx);
void odin_compare_action_from_id(const char* id, int cxx);
void odin_compare_action_id(int a, const char* cxx);
void odin_compare_action_label(int a, const char* cxx);
int action_from_id(const std::string& id);

enum Pad : int {
    kPadNone,
    kPadA, kPadB, kPadX, kPadY, kPadLB, kPadRB, kPadLT, kPadRT,
    kPadMenu, kPadOptions, kPadHome, kPadL3, kPadR3,
    kPadDUp, kPadDDown, kPadDLeft, kPadDRight,
    kPadLSUp, kPadLSDown, kPadLSLeft, kPadLSRight,
    kPadRSUp, kPadRSDown, kPadRSLeft, kPadRSRight,
    kPadCount
};
const char* pad_id(int p);
void odin_compare_pad_id(int p, const char* cxx);
void odin_compare_pad_from_id(const char* id, int cxx);
void odin_compare_pad_label(int p, const char* cxx);
void odin_compare_pad_short_label(int p, const char* cxx);
const char* pad_label(int p);
int pad_from_id(const std::string& id);

constexpr int kNoKey = -1;
constexpr int kKeysPerAction = 2;
constexpr int kPlayers = input::kMaxPlayers;
void odin_compare_key_id(int code, const char* cxx);
void odin_compare_key_from_id(const char* id, int cxx);
void odin_compare_key_label(int code, const char* cxx);
void odin_compare_key_short_label(int code, const char* cxx);
std::string key_id(int code);
std::string key_label(int code);
int key_from_id(const std::string& id);

void odin_compare_reserved_key(int code, const char* cxx);
const char* reserved_key(int code);

struct Mapping {
    std::array<std::array<int, kKeysPerAction>, kActionCount> keys;
    std::array<int, kActionCount> pad;
    float deadzone = 0.0f;
    bool invert_camera_y = false;
    static Mapping defaults();
    bool operator==(const Mapping&) const = default;
};

struct Config {
    std::array<Mapping, kPlayers> players;
    bool sync = true;
    static Config defaults();
    bool operator==(const Config&) const = default;
};

enum class FaceLayout { kPosition, kLabels, kCustom };
FaceLayout face_layout(const Mapping& m);
void apply_face_layout(Mapping& m, FaceLayout layout);
void odin_compare_apply_face_layout(int layout, int before_a, int before_b, int before_x, int before_y, int after_a,
                                    int after_b, int after_x, int after_y);
void odin_compare_face_layout(int a, int b, int x, int y, int cxx);
void odin_compare_face_layout_label(int layout, const char* cxx);
const char* face_layout_label(FaceLayout l);
int face_input(int action);
// The physical button for this action in the position layout, ignoring the player's binding.
int position_pad(int action);
void odin_compare_position_pad(int action, int cxx);
// Outside a course, the usual face buttons, D-pad, left stick, and Start also drive the menu actions.
void set_menu_navigation(bool on);
bool menu_navigation();

void odin_compare_key_users(const int* keys, int code, int except, const int* cxx, int n);
std::vector<int> key_users(const Mapping& m, int code, int except = -1);
void odin_compare_pad_users(const int* pads, int pad, int except, const int* cxx, int n);
std::vector<int> pad_users(const Mapping& m, int pad, int except = -1);

void odin_compare_has_conflict(const int* keys, const int* pads, int action, bool cxx);
bool has_conflict(const Mapping& m, int a);
// Two actions clash when one input would do two different things.
// The other button for the same action (the second Run, Jump, or Spin button, or the D-pad
// direction matching a stick) is not a clash. Two rows the controls list shows still clash.
bool actions_clash(int a, int b);

void odin_compare_conflict_count(const int* keys, const int* pads, int cxx);
int conflict_count(const Mapping& m);
void odin_compare_keyboard_state(const int* binds, int invert, const uint8_t* down, uint32_t buttons, float lx,
                                 float ly, float rx, float ry);
void odin_compare_controller_state(const int* pads, float deadzone, int invert, int menu, const float* values,
                                   uint32_t buttons, float lx, float ly, float rx, float ry);
void odin_compare_to_json(const int* binds, const int* pads, float deadzone, int invert, const char* cxx);
void odin_compare_from_json(const char* text, bool cxx_ok, const int* keys, const int* pads, float deadzone,
                            int invert, const char* cxx_error);
void odin_compare_config_to_json(const int* keys, const int* pads, const float* deadzones, const int* inverts, int sync,
                                 const char* cxx);
void odin_compare_config_from_json(const char* text, bool cxx_ok, const int* keys, const int* pads, const float* deadzones,
                                   const int* inverts, int sync, const char* cxx_error);

bool odin_take_action_bit(int a, uint32_t* out);
bool odin_take_action_from_id(const char* id, int* out);
bool odin_take_action_id(int a, const char** out);
bool odin_take_action_label(int a, const char** out);
bool odin_take_pad_id(int p, const char** out);
bool odin_take_pad_from_id(const char* id, int* out);
bool odin_take_pad_label(int p, const char** out);
bool odin_take_pad_short_label(int p, const char** out);
bool odin_take_key_id(int code, std::string* out);
bool odin_take_key_from_id(const char* id, int* out);
bool odin_take_key_label(int code, std::string* out);
bool odin_take_key_short_label(int code, std::string* out);
bool odin_take_reserved_key(int code, const char** out);
bool odin_take_apply_face_layout(int layout, int before_a, int before_b, int before_x, int before_y, int* after_a,
                                 int* after_b, int* after_x, int* after_y);
bool odin_take_face_layout(int a, int b, int x, int y, int* out);
bool odin_take_face_layout_label(int layout, const char** out);
bool odin_take_position_pad(int action, int* out);
bool odin_take_key_users(const int* keys, int code, int except, int* out, int cap, int* n);
bool odin_take_pad_users(const int* pads, int pad, int except, int* out, int cap, int* n);
bool odin_take_has_conflict(const int* keys, const int* pads, int action, bool* out);
bool odin_take_conflict_count(const int* keys, const int* pads, int* out);
bool odin_take_keyboard_state(const int* binds, int invert, const uint8_t* down, uint32_t* buttons, float* lx,
                              float* ly, float* rx, float* ry);
bool odin_take_controller_state(const int* pads, float deadzone, int invert, int menu, const float* values,
                                uint32_t* buttons, float* lx, float* ly, float* rx, float* ry);
bool odin_take_to_json(const int* binds, const int* pads, float deadzone, int invert, std::string* out);
bool odin_take_from_json(const char* text, Mapping& out, std::string* error, bool* ok);
bool odin_take_config_to_json(const int* keys, const int* pads, const float* deadzones, const int* inverts, int sync,
                              std::string* out);
bool odin_take_config_from_json(const char* text, Config& out, std::string* error, bool* ok);

std::string key_short_label(int code);
const char* pad_short_label(int p);

input::PadState keyboard_state(const Mapping& m, const bool keys[256]);
input::PadState controller_state(const Mapping& m, const float values[kPadCount]);
void deadzone_values(const Mapping& m, float values[kPadCount]);

std::string to_json(const Mapping& m);
bool from_json(const std::string& text, Mapping& out, std::string* error = nullptr);
std::string config_to_json(const Config& c);
bool config_from_json(const std::string& text, Config& out, std::string* error = nullptr);
bool load_file(const std::string& path, Mapping& out, std::string* error = nullptr);
bool save_file(const std::string& path, const Mapping& m);
bool load_config_file(const std::string& path, Config& out, std::string* error = nullptr);
bool save_config_file(const std::string& path, const Config& c);
std::string default_path();

void load_startup();
Mapping current();
void set_current(const Mapping& m, bool save = true);
Mapping player(int index);
void set_player(int index, const Mapping& m, bool save = true);
bool sync_players();
void set_sync_players(bool on, int source = 0, bool save = true);
void copy_controller(int source, bool save = true);
Config config();
void set_config(const Config& c, bool save = true);
uint32_t generation();

}
