#pragma once
#include "mod_json.h"
#include <cstdint>
#include <string>
#include <vector>
namespace mods::packages {
inline constexpr const char* kGameId="nsmbu-usa";
inline constexpr const char* kManagerVersion="1.0.0";
struct Option {
    std::string id,name,description,type;
    json::Value value,default_value;
    double minimum=0,maximum=1,step=1;
    std::vector<std::string> choices, labels;
};
struct ViewFile {
    std::string guest,host;
};
struct CoursePack {
    std::string token,name;
};
struct LevelFile {
    std::string token,label,host;
    bool watch=false;
};
struct View {
    std::string id,name,version,author,description,kind,reason,status,folder;
    bool enabled=false,active=false,compatible=false,restart_required=false,pending_restart=false,watch_levels=false;
    std::vector<Option> options;
    std::vector<std::string> dependencies,conflicts;
    std::vector<ViewFile> files;
};

void initialize();
void reinitialize();
void set_open_pack(std::string pack);
void set_open_file(uint32_t file);
std::string open_pack_value();
uint32_t open_file_value();
std::string directory();
std::vector<View> list();
bool install(const std::string& source,std::string& error,std::string* installed_id=nullptr);
bool remove(const std::string& id,std::string& error);
bool enable(const std::string& id,bool on,std::string& error);

bool configure(const std::string& id,const std::string& option,const json::Value& value,std::string& error);
void disable_all();

std::vector<CoursePack> list_course_packs();
bool level_guest_token(const std::string& guest,std::string& pack);
std::vector<LevelFile> level_files(const View& mod);
bool create_level_mod(const std::string& name,std::string& error,std::string* installed_id=nullptr);
bool create_level_mod(const std::string& name,const std::string& author,const std::string& version,const std::string& description,std::string& error,std::string* installed_id=nullptr);
bool update_level_mod(const std::string& id,const std::string& name,const std::string& author,const std::string& version,const std::string& description,std::string& error);
bool add_level_mod(const std::string& id,const std::string& pack,std::string& error);
bool set_level_watch(const std::string& id,bool on,std::string& error);
bool any_level_watch();
void request_level_reload(const std::string& pack);
bool take_level_reload(std::string& pack);
void request_level_hard_reload(const std::string& pack);
bool take_level_hard_reload(std::string& pack);
void request_level_open(const std::string& pack);
bool take_level_open(std::string& pack);

void frame(uint64_t step);
void scene_change(uint32_t factory);
bool refresh(std::string& error);
}
