#pragma once
#include "mod_json.h"
#include <filesystem>
#include <map>
#include <string>
namespace mods::content {
using Files=std::map<std::string,std::string>;

bool known_pack(const std::string& filename);

std::string slug(std::string name);

bool is_semver(const std::string& text);

bool id_ok(const std::string& text);

struct Definition {
    std::string name, description, version, titleids;
};

Definition parse_definition(const std::string& text);

std::string pack_language(const std::string& filename);

void set_game_root(const std::filesystem::path& game);
void import_legacy(const std::filesystem::path& stage,const std::string& source_name);
json::Value synthesize_cemu_content(const std::filesystem::path& pack,const std::string& folder_name);
Files index(const std::filesystem::path& directory);

void activate(Files files);
void deactivate();
std::string replacement(const std::string& guest, const std::string& mode="rb");
}
