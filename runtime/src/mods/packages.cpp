#include "packages.h"
#include "mod_archive.h"
#include "content.h"
#include "cemu_pack.h"
#include "course_names.h"
#include "../platform/host.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>

#include "core/env.h"
namespace mods::packages {
namespace {
namespace fs=std::filesystem;
using json::Value;
struct Requirement {std::string id,version;};
struct Manifest {
    std::string id,name,version,author,description,kind,problem;
    std::vector<Requirement> dependencies;
    std::vector<std::string> conflicts;
    std::vector<Option> options;
    std::shared_ptr<cemu::Pack> graphics;
    content::Files files;
    std::string content_dir;
};
struct Record {Manifest manifest;fs::path path;bool active=false,loading=false;std::string status,error;Value startup_config;};
std::mutex mutex;
std::map<std::string,Record> records;
Value database;
std::string open_pack;
uint32_t open_file=0;
fs::path root;
bool ready=false;
std::string last_problem;
std::atomic<bool> dirty{false};
struct WatchMark {fs::file_time_type stamp{}; uintmax_t size=0;};
struct WatchSettle {std::string pack; WatchMark mark; std::chrono::steady_clock::time_point changed{};};
std::map<std::string,WatchMark> watched_levels;
std::map<std::string,WatchSettle> settling_levels;
constexpr auto kLevelWatchSettle=std::chrono::milliseconds(300);
std::string pending_level_reload;
std::string pending_level_hard_reload;
std::string pending_level_open;
void require(bool ok,const std::string& message){if(!ok)throw std::runtime_error(message);}
bool id_ok(const std::string& s){return !s.empty()&&s.size()<=64&&s[0]!='.'&&std::all_of(s.begin(),s.end(),[](unsigned char c){return (c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.';});}
std::array<unsigned,3> version(const std::string& s) {
    std::array<unsigned,3> result{};size_t p=0;
    for(int i=0;i<3;i++){size_t end=i==2?s.size():s.find('.',p);require(end!=std::string::npos&&end>p,"Version must be major.minor.patch");auto parse=std::from_chars(s.data()+p,s.data()+end,result[i]);require(parse.ec==std::errc()&&parse.ptr==s.data()+end,"Invalid version");p=end+1;}
    return result;
}
std::string string_field(const Value& v,const char* key,bool optional=false,size_t limit=8192){const auto& f=v.get(key);if(optional&&f.type==Value::Null)return {};require(f.type==Value::String&&f.text.size()<=limit&&f.text.find('\0')==std::string::npos,"Invalid field: "+std::string(key));return f.text;}

std::string read_text(const fs::path& p){require(fs::is_regular_file(p)&&!fs::is_symlink(p)&&fs::file_size(p)<=1024*1024,"Missing or oversized JSON file: "+p.filename().string());std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
double snap_number(const Option& o,double value){
    if(!(o.step>0)||!std::isfinite(o.step)||!std::isfinite(value))return value;
    value=o.minimum+std::round((value-o.minimum)/o.step)*o.step;
    if(value<o.minimum)value=o.minimum;
    if(value>o.maximum)value=o.maximum;
    return value;
}
bool valid_option(const Option& o,const Value& v){
    if(o.type=="bool")return v.type==Value::Bool;
    if(o.type=="number")return v.type==Value::Number&&std::isfinite(v.number)&&v.number>=o.minimum&&v.number<=o.maximum;
    if(o.type=="string")return v.type==Value::String&&v.text.size()<=1024&&v.text.find('\0')==std::string::npos;
    if(o.type=="enum"||o.type=="radio")return v.type==Value::String&&std::find(o.choices.begin(),o.choices.end(),v.text)!=o.choices.end();
    return false;
}
bool wanted(const std::string& id);
std::vector<std::string> order(const std::set<std::string>& enabled);
bool content_lifecycle(const Manifest& m){return m.kind=="cemu";}
bool pack_token_ok(const std::string& pack){
    auto dash=pack.find('-');
    if(dash==std::string::npos||dash==0||dash+1>=pack.size()||pack.size()>16)return false;
    for(size_t i=0;i<pack.size();i++){
        if(i==dash)continue;
        if(pack[i]<'0'||pack[i]>'9')return false;
    }
    return pack.find('-',dash+1)==std::string::npos;
}
std::string course_guest_path(const std::string& pack){return "common/course_res_pack/"+pack+".szs";}
std::string course_label(const std::string& pack){
    auto english=course_english_name(pack);
    if(english.empty())return pack;
    return pack+" "+std::string(english);
}
std::string slug_id(std::string name){
    for(char& c:name)if(c>='A'&&c<='Z')c+='a'-'A';
    for(char& c:name)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='_'))c='-';
    while(!name.empty()&&name.front()=='-')name.erase(name.begin());
    while(!name.empty()&&name.back()=='-')name.pop_back();
    if(name.size()>55)name.resize(55);
    while(!name.empty()&&name.back()=='-')name.pop_back();
    return name;
}
fs::path stock_course_pack(const std::string& pack){
    require(pack_token_ok(pack),"Pick a level pack");
    auto game=content::game_root();
    require(!game.empty(),"Game folder is not set");
    auto source=game/"content"/"Common"/"course_res_pack"/(pack+".szs");
    require(fs::is_regular_file(source)&&!fs::is_symlink(source),"Stock level pack is missing");
    require(fs::file_size(source)<=archive::kFileLimit,"Stock level pack is oversized");
    std::ifstream input(source,std::ios::binary);char magic[4]{};input.read(magic,4);
    require(std::string(magic,4)=="SARC"||std::string(magic,4)=="Yaz0","Stock level pack is not a SARC/Yaz0 archive");
    return source;
}
void refuse_owned_pack(const std::string& pack,const std::string& skip_id){
    auto guest=course_guest_path(pack);
    for(const auto& [id,record]:records){
        if(id==skip_id||!wanted(id)||record.manifest.kind!="content")continue;
        if(record.manifest.files.contains(guest))
            throw std::runtime_error(record.manifest.name+" already replaces "+pack);
    }
}
void copy_pack_into(const fs::path& folder,const std::string& content_dir,const std::string& pack){
    require(!content_dir.empty()&&archive::relative_path(content_dir),"Invalid content directory");
    auto dest_dir=folder/content_dir/"Common"/"course_res_pack";
    fs::create_directories(dest_dir);
    fs::copy_file(stock_course_pack(pack),dest_dir/(pack+".szs"));
}
content::Files enabled_content_files(const std::set<std::string>& enabled){
    content::Files files;
    auto sequence=order(enabled);
    for(const auto& id:sequence){
        auto& record=records.at(id);
        if(record.manifest.kind!="content")continue;
        files.insert(record.manifest.files.begin(),record.manifest.files.end());
    }
    return files;
}
void remount_content(const std::set<std::string>& enabled){
    auto files=enabled_content_files(enabled);
    for(auto& [id,record]:records){
        if(record.manifest.kind!="content")continue;
        if(enabled.contains(id)){
            record.active=true;
            record.status=std::to_string(record.manifest.files.size())+" replacement files";
            record.error.clear();
        }else{
            record.active=false;
            record.status.clear();
        }
    }
    content::deactivate();
    content::activate(std::move(files));
}
bool graphics_busy(){
    for(const auto& [id,r]:records){
        (void)id;
        if(r.manifest.kind=="cemu"&&(r.active||r.loading||wanted(r.manifest.id)))return true;
    }
    return false;
}
void index_content_dir(Manifest& m,const fs::path& path,const std::string& folder){
    require(archive::relative_path(folder),"Invalid content directory");
    auto checked=path;for(const auto& part:fs::path(folder)){checked/=part;require(!fs::is_symlink(checked),"Content paths may not use symlinks");}
    m.files=content::index(path/folder);
}
Manifest manifest(const fs::path& path,Value v){
    require(v.type==Value::Object,"Manifest must be an object");
    Manifest m;m.id=string_field(v,"id",false,64);require(id_ok(m.id),"Invalid mod ID");
    m.name=string_field(v,"name",false,128);require(!m.name.empty(),"Mod name is empty");
    m.version=string_field(v,"version",false,64);version(m.version);
    m.author=string_field(v,"author",true,256);m.description=string_field(v,"description",true);
    m.kind=string_field(v,"kind",false,32);
    require(m.kind!="guest","Guest mods are not supported");
    require(m.kind!="native","Native mods are not supported");
    require(m.kind!="settings","Settings mods are not supported");
    require(m.kind=="content"||m.kind=="cemu","Unsupported mod kind");
    const auto& fv=v.get("format_version");
    require(fv.type==Value::Number&&((m.kind=="content"&&(fv.number==1||fv.number==2))||(m.kind=="cemu"&&fv.number==1)),"Unsupported manifest format");
    if(string_field(v,"game_id",false,64)!=kGameId)m.problem="This package targets another game";
    auto minimum=string_field(v,"minimum_manager_version",true,64);
    if(!minimum.empty()&&version(minimum)>version(kManagerVersion))m.problem="Requires mod manager "+minimum;
    if(m.kind=="cemu") {
        auto folder=string_field(v,"cemu_dir",false,512);
        require(folder.empty()||archive::relative_path(folder),"Invalid Cemu directory");
        auto checked=path;for(const auto& part:fs::path(folder)){checked/=part;require(!fs::is_symlink(checked),"Cemu paths may not use symlinks");}
        m.graphics=std::make_shared<cemu::Pack>(cemu::parse(path/folder));
        auto schema=cemu::options(*m.graphics);if(v.get("options").type==Value::Null)v["options"]=schema;else require(v.get("options")==schema,"Cemu preset options do not match rules.txt");
    } else {
        auto folder=string_field(v,"content_dir",true,512);
        m.content_dir=folder;
        require(!folder.empty(),"Content package requires a content_dir");
        index_content_dir(m,path,folder);
    }
    const auto& deps=v.get("dependencies");require(deps.type==Value::Null||deps.type==Value::Array,"Dependencies must be an array");
    for(const auto& dep:deps.array){Requirement r;r.id=string_field(dep,"id",false,80);r.version=string_field(dep,"minimum_version",true,64);if(r.version.empty())r.version="0.0.0";version(r.version);require(!r.id.starts_with("builtin:"),"Unknown built-in mod: "+r.id);require(id_ok(r.id),"Invalid dependency ID");m.dependencies.push_back(r);}
    const auto& conflicts=v.get("conflicts");require(conflicts.type==Value::Null||conflicts.type==Value::Array,"Conflicts must be an array");
    for(const auto& c:conflicts.array){require(c.type==Value::String,"Invalid conflict ID");require(!c.text.starts_with("builtin:"),"Unknown built-in mod: "+c.text);require(id_ok(c.text),"Invalid conflict ID");m.conflicts.push_back(c.text);}
    const auto& options=v.get("options");require(options.type==Value::Null||(options.type==Value::Array&&options.array.size()<=32),"Invalid options");std::set<std::string> option_ids;
    for(const auto& option:options.array){
        Option o;o.id=string_field(option,"id",false,64);require(id_ok(o.id)&&option_ids.insert(o.id).second,"Invalid or duplicate option ID");o.name=string_field(option,"name",false,128);o.description=string_field(option,"description",true);o.type=string_field(option,"type",false,32);o.default_value=option.get("default");
        if(o.type=="number"){const auto& lo=option.get("min");const auto& hi=option.get("max");const auto& step=option.get("step");require(lo.type==Value::Number&&hi.type==Value::Number&&lo.number<=hi.number,"Invalid numeric bounds");o.minimum=lo.number;o.maximum=hi.number;o.step=step.type==Value::Number?step.number:1;require(o.step>0&&std::isfinite(o.step),"Invalid numeric step");}
        if(o.type=="enum"||o.type=="radio"){const auto& choices=option.get("choices");require(choices.type==Value::Array&&!choices.array.empty()&&choices.array.size()<=64,"Invalid enum choices");for(const auto& c:choices.array){require(c.type==Value::String&&c.text.size()<=128,"Invalid enum value");o.choices.push_back(c.text);}}
        if(o.type=="radio"){const auto& labels=option.get("labels");require(labels.type==Value::Array&&labels.array.size()==o.choices.size(),"Invalid radio labels");for(const auto& label:labels.array){require(label.type==Value::String&&!label.text.empty()&&label.text.size()<=128,"Invalid radio label");o.labels.push_back(label.text);}}
        require(valid_option(o,o.default_value),"Invalid default for "+o.id);
        if(o.type=="number")o.default_value.number=snap_number(o,o.default_value.number);
        o.value=o.default_value;m.options.push_back(o);
    }
    if(m.kind=="content")require(m.dependencies.empty()&&m.options.empty(),"Content packages do not support dependencies or runtime options yet");
    return m;
}
Manifest manifest(const fs::path& path){return manifest(path,json::parse(read_text(path/"manifest.json")));}
bool wanted(const std::string& id){const auto& v=database.get("enabled").get(id);return v.type==Value::Bool&&v.boolean;}

Value config(const Manifest& m){Value out;out.type=Value::Object;for(const auto& o:m.options){const auto& saved=database.get("config").get(m.id).get(o.id);Value v=valid_option(o,saved)?saved:o.default_value;if(o.type=="number"&&v.type==Value::Number)v.number=snap_number(o,v.number);out[o.id]=v;}return out;}
void strip_legacy(){database.object.erase("active");database.object.erase("profiles");database.object.erase("builtins");database.object.erase("builtin_options");}
void save(){if(!ready)return;strip_legacy();fs::create_directories(root);auto tmp=root/"mods.json.tmp";std::ofstream f(tmp,std::ios::binary|std::ios::trunc);f<<json::dump(database,2)<<'\n';f.close();require(bool(f)&&host::replace_file(tmp.string(),(root/"mods.json").string()),"Cannot save mods.json");std::error_code ec;fs::remove(root/"profiles.json",ec);}
void defaults(){database=Value{};database["format_version"]=1;database["hot_reload"]=false;database["enabled"].type=Value::Object;database["watch_levels"].type=Value::Object;}
void normalize_database(){
    require(database.get("format_version").type==Value::Number&&database.get("format_version").number==1,"Unsupported mods.json format");
    if(database.get("profiles").type==Value::Object&&!database.get("profiles").object.empty()){
        auto active=database.get("active").string("Default");
        if(!database.get("profiles").object.contains(active))active=database.get("profiles").object.begin()->first;
        const auto& src=database.get("profiles").get(active);
        if(database.get("enabled").type!=Value::Object){
            database["enabled"]=src.get("enabled");
            if(database.get("enabled").type!=Value::Object)database["enabled"].type=Value::Object;
        }
        if(database.get("config").type!=Value::Object){
            database["config"]=src.get("config");
            if(database.get("config").type!=Value::Object)database["config"].type=Value::Object;
        }
    }
    if(database.get("enabled").type!=Value::Object)database["enabled"].type=Value::Object;
    if(database.get("config").type!=Value::Object)database["config"].type=Value::Object;
    if(database.get("watch_levels").type!=Value::Object)database["watch_levels"].type=Value::Object;
    if(database.get("hot_reload").type!=Value::Bool)database["hot_reload"]=false;
    strip_legacy();
}
bool looks_like_graphics_rules(const std::string& text){
    auto rules=text;for(char& c:rules)if(c>='A'&&c<='Z')c+='a'-'A';
    return rules.find("[preset]")!=std::string::npos||rules.find("[textureredefine]")!=std::string::npos||rules.find("[control]")!=std::string::npos||rules.find("[default]")!=std::string::npos;
}
bool graphics_tree(const fs::path& path){
    std::error_code ec;
    for(const auto& file:fs::recursive_directory_iterator(path,ec)){
        if(ec||!file.is_regular_file())continue;
        auto name=file.path().filename().string();
        if(name.ends_with("_vs.txt")||name.ends_with("_ps.txt"))return true;
        if(name=="rules.txt"&&looks_like_graphics_rules(read_text(file.path())))return true;
    }
    return false;
}
Manifest load_manifest(const fs::path& path,const std::string& folder){
    if(fs::exists(path/"manifest.json"))return manifest(path);
    if(graphics_tree(path))return manifest(path,cemu::synthesize_legacy_manifest(path,folder));
    if(fs::exists(path/"rules.txt"))return manifest(path,content::synthesize_cemu_content(path,folder));
    return manifest(path);
}
std::string trim_copy(std::string s){
    while(!s.empty()&&(s.back()=='\r'||s.back()==' '||s.back()=='\t'))s.pop_back();
    size_t i=0;while(i<s.size()&&(s[i]==' '||s[i]=='\t'))++i;
    return s.substr(i);
}
std::string unquote(std::string s){
    s=trim_copy(std::move(s));
    if(s.size()>=2&&s.front()=='"'&&s.back()=='"')s=s.substr(1,s.size()-2);
    return s;
}
void add_scanned(const fs::directory_entry& e){
    std::error_code ec;auto folder=e.path().filename().string();
    if(!e.is_directory(ec)||ec||folder.empty()||folder[0]=='.')return;
    Record r;r.path=fs::weakly_canonical(e.path(),ec);if(ec||r.path.empty())r.path=e.path();
    try{r.manifest=load_manifest(r.path,folder);}catch(const std::exception& ex){r.manifest.id=folder;r.manifest.name=folder;r.manifest.problem=ex.what();}
    if(records.contains(r.manifest.id)){if(r.manifest.problem.empty())r.manifest.problem="Duplicate package ID";if(r.manifest.id==folder)return;r.manifest.id=folder;}
    records.emplace(r.manifest.id,std::move(r));
}
void scan_tree(const fs::path& dir){
    std::error_code ec;
    if(!fs::is_directory(dir,ec)||ec)return;
    for(const auto& e:fs::directory_iterator(dir,ec)){if(ec)break;add_scanned(e);}
}
fs::path launcher_mods_dir(bool& same_as_game){
    same_as_game=false;
    fs::path mods;
    if(const char* over=env::LAUNCHER_MODS()){if(*over)mods=fs::path(over);}
    if(mods.empty()){
        auto bin=fs::path(host::exe_dir());
        if(bin.empty())return {};
        auto release=bin.parent_path().parent_path();
        std::error_code ec;
        if(!fs::is_regular_file(release/"portable.txt",ec))return {};
        mods=release/"mods";
    }
    std::error_code ec;
    auto here=fs::weakly_canonical(root/"mods",ec);
    auto there=fs::weakly_canonical(mods,ec);
    if(!here.empty()&&here==there)same_as_game=true;
    return mods;
}
fs::path modsdb_path(const fs::path& mods){
    auto read_named=[&](const fs::path& ini)->fs::path{
        std::ifstream in(ini);if(!in)return {};
        std::string line,section;
        while(std::getline(in,line)){
            line=trim_copy(line);
            if(line.empty()||line[0]==';'||line[0]=='#')continue;
            if(line.front()=='['&&line.back()==']'){section=line.substr(1,line.size()-2);continue;}
            if(section!="CPKREDIR")continue;
            auto eq=line.find('=');if(eq==std::string::npos)continue;
            if(trim_copy(line.substr(0,eq))!="ModsDbIni")continue;
            auto named=unquote(line.substr(eq+1));
            if(!named.empty())return fs::path(named);
        }
        return {};
    };
    std::error_code ec;
    auto cpk=mods.parent_path()/"cpkredir.ini";
    if(fs::is_regular_file(cpk,ec)){auto named=read_named(cpk);if(!named.empty()&&fs::is_regular_file(named,ec))return named;}
    auto fallback=mods/"ModsDB.ini";
    if(fs::is_regular_file(fallback,ec))return fallback;
    return {};
}
void apply_launcher_mods(const fs::path& mods){
    auto db=modsdb_path(mods);if(db.empty())return;
    std::ifstream in(db);if(!in)return;
    std::string line,section;int count=-1;std::map<std::string,std::string> paths;std::map<int,std::string> active;
    while(std::getline(in,line)){
        line=trim_copy(line);
        if(line.empty()||line[0]==';'||line[0]=='#')continue;
        if(line.front()=='['&&line.back()==']'){section=line.substr(1,line.size()-2);continue;}
        auto eq=line.find('=');if(eq==std::string::npos)continue;
        auto key=trim_copy(line.substr(0,eq));auto val=unquote(line.substr(eq+1));
        if(section=="Main"&&key=="ActiveModCount"){try{count=std::stoi(val);}catch(...){count=0;}}
        else if(section=="Main"&&key.rfind("ActiveMod",0)==0&&key.size()>9){
            try{active[std::stoi(key.substr(9))]=val;}catch(...){}
        }
        else if(section=="Mods")paths[key]=val;
    }
    if(count<0)return;
    std::vector<std::string> order_keys;
    for(int i=0;i<count;++i){auto it=active.find(i);if(it!=active.end())order_keys.push_back(it->second);}
    bool changed=false;
    for(const auto& id:order_keys){
        auto it=paths.find(id);if(it==paths.end()||it->second.empty())continue;
        std::error_code ec;auto folder=fs::weakly_canonical(fs::path(it->second).parent_path(),ec);
        if(ec||folder.empty())folder=fs::path(it->second).parent_path().lexically_normal();
        for(auto& [pid,rec]:records){
            if(rec.manifest.problem.size())continue;
            auto rec_path=rec.path.lexically_normal();
            if(rec_path!=folder&&rec.path!=folder)continue;
            if(wanted(pid))continue;
            database["enabled"][pid]=true;changed=true;
        }
    }
    if(changed)save();
}
void scan(){
    records.clear();if(!ready)return;fs::create_directories(root/"mods");scan_tree(root/"mods");
    bool same=false;auto extra=launcher_mods_dir(same);
    if(!extra.empty()&&!same)scan_tree(extra);
    if(!extra.empty())apply_launcher_mods(extra);
}
void collect_scan_ids(const fs::path& dir,std::set<std::string>& seen){
    std::error_code ec;
    if(!fs::is_directory(dir,ec)||ec)return;
    for(const auto& e:fs::directory_iterator(dir,ec)){
        if(ec)break;
        auto folder=e.path().filename().string();
        if(!e.is_directory(ec)||ec||folder.empty()||folder[0]=='.')continue;
        Record r;r.path=fs::weakly_canonical(e.path(),ec);if(ec||r.path.empty())r.path=e.path();
        try{r.manifest=load_manifest(r.path,folder);}catch(const std::exception& ex){r.manifest.id=folder;r.manifest.name=folder;r.manifest.problem=ex.what();}
        if(records.contains(r.manifest.id)){
            auto& existing=records.at(r.manifest.id);
            if(existing.path==r.path&&existing.manifest.kind=="content"&&r.manifest.problem.empty()){
                existing.manifest=std::move(r.manifest);
            }
            seen.insert(existing.manifest.id);
            continue;
        }
        seen.insert(r.manifest.id);
        records.emplace(r.manifest.id,std::move(r));
    }
}
void scan_merge(){
    if(!ready)return;
    fs::create_directories(root/"mods");
    std::set<std::string> seen;
    collect_scan_ids(root/"mods",seen);
    bool same=false;auto extra=launcher_mods_dir(same);
    if(!extra.empty()&&!same)collect_scan_ids(extra,seen);
    if(!extra.empty())apply_launcher_mods(extra);
    for(auto it=records.begin();it!=records.end();){
        if(seen.contains(it->first)){++it;continue;}
        if(it->second.manifest.kind=="cemu"&&(it->second.active||it->second.loading||wanted(it->first))){++it;continue;}
        it=records.erase(it);
    }
}
void watch_level_files(){
    std::map<std::string,WatchMark> next;
    std::set<std::string> watching_hosts;
    auto now=std::chrono::steady_clock::now();
    for(const auto& [id,record]:records){
        if(!record.active||record.manifest.kind!="content")continue;
        const auto& watch=database.get("watch_levels").get(id);
        bool watching=watch.type==Value::Bool&&watch.boolean;
        for(const auto& [guest,host]:record.manifest.files){
            std::string pack;
            if(!level_guest_token(guest,pack))continue;
            std::error_code ec;
            auto stamp=fs::last_write_time(host,ec);
            if(ec)continue;
            auto size=fs::file_size(host,ec);
            if(ec)continue;
            WatchMark mark{stamp,size};
            next[host]=mark;
            if(watching)watching_hosts.insert(host);
            auto prev=watched_levels.find(host);
            if(watching&&prev!=watched_levels.end()&&(prev->second.stamp!=mark.stamp||prev->second.size!=mark.size)){
                if(pack_token_ok(pack))settling_levels[host]={pack,mark,now};
            }
        }
    }
    watched_levels=std::move(next);
    for(auto it=settling_levels.begin();it!=settling_levels.end();){
        if(!watching_hosts.contains(it->first)){it=settling_levels.erase(it);continue;}
        auto cur=watched_levels.find(it->first);
        if(cur==watched_levels.end()){it=settling_levels.erase(it);continue;}
        if(cur->second.stamp!=it->second.mark.stamp||cur->second.size!=it->second.mark.size){
            it->second.mark=cur->second;
            it->second.changed=now;
            ++it;
            continue;
        }
        if(now-it->second.changed>=kLevelWatchSettle){
            pending_level_reload=it->second.pack;
            it=settling_levels.erase(it);
        }else ++it;
    }
}
std::vector<std::string> order(const std::set<std::string>& enabled){
    std::map<std::string,int> mark;std::vector<std::string> result;
    std::function<void(const std::string&)> visit=[&](const std::string& id){require(mark[id]!=1,"Dependency cycle at "+id);if(mark[id]==2)return;mark[id]=1;auto it=records.find(id);require(it!=records.end(),"Missing dependency: "+id);const auto& m=it->second.manifest;require(m.problem.empty(),m.name+": "+m.problem);for(const auto& dep:m.dependencies){auto d=records.find(dep.id);require(d!=records.end(),"Missing dependency: "+dep.id);require(version(d->second.manifest.version)>=version(dep.version),"Dependency "+dep.id+" needs version "+dep.version);require(enabled.contains(dep.id),"Dependency is disabled: "+dep.id);visit(dep.id);}mark[id]=2;result.push_back(id);};
    for(const auto& id:enabled)visit(id);return result;
}
std::set<std::string> enabled_set(){std::set<std::string> result;for(const auto& [id,r]:records)if(wanted(id))result.insert(id);return result;}
void validate_conflicts(const std::set<std::string>& enabled){
    std::map<std::string,std::string> file_owners;
    std::vector<cemu::Selection> graphics;
    for(const auto& id:enabled){const auto& m=records.at(id).manifest;if(m.graphics)graphics.push_back({id,*m.graphics,config(m)});}
    cemu::validate(graphics);
    for(const auto& id:enabled){const auto& m=records.at(id).manifest;for(const auto& [file,path]:m.files){auto [it,inserted]=file_owners.emplace(file,id);require(inserted,"Content file conflict: "+file+" between "+id+" and "+it->second);}for(const auto& conflict:m.conflicts){require(!enabled.contains(conflict),m.name+" conflicts with "+conflict);}}
}
template<class Fn> bool operation(std::string& error,Fn fn){try{std::lock_guard guard(mutex);require(ready,"Mod manager storage is unavailable");fn();error.clear();return true;}catch(const std::exception& e){error=e.what();return false;}}
}

void set_open_pack(std::string pack){std::lock_guard guard(mutex);open_pack=std::move(pack);}
void set_open_file(uint32_t file){std::lock_guard guard(mutex);open_file=file;}
std::string open_pack_value(){std::lock_guard guard(mutex);return open_pack;}
uint32_t open_file_value(){std::lock_guard guard(mutex);return open_file;}
void reinitialize(){
    {
        std::lock_guard guard(mutex);
        for(auto& [id,r]:records){
            (void)id;
            r.active=false;
            r.loading=false;
            r.status.clear();
            r.error.clear();
        }
        content::deactivate();
        cemu::deactivate();
        ready=false;
        last_problem.clear();
        dirty=true;
    }
    initialize();
}
void initialize(){
    std::lock_guard guard(mutex);if(ready)return;const char* override=env::MOD_MANAGER_DIR();if(env::NO_HOST_INPUT()&&!override)return;
    root=override?fs::path(override):fs::path(host::config_dir());
    ready=true;defaults();
    try{fs::create_directories(root);auto path=root/"mods.json";if(!fs::exists(path)&&fs::exists(root/"profiles.json"))path=root/"profiles.json";if(fs::exists(path)){database=json::parse(read_text(path));normalize_database();}
        scan();
        try { auto enabled=enabled_set();auto sequence=order(enabled);validate_conflicts(enabled);
            remount_content(enabled);
            std::vector<cemu::Selection> graphics;
            for(const auto& id:sequence){auto& record=records.at(id);if(record.manifest.graphics&&(record.manifest.graphics->shaders.empty()||cemu::vulkan())){
                record.startup_config=config(record.manifest);graphics.push_back({id,*record.manifest.graphics,record.startup_config});
                record.active=true;record.status=std::to_string(record.manifest.graphics->textures.size())+" texture rules, "+std::to_string(record.manifest.graphics->shaders.size())+" shader candidates";
            }}
            cemu::activate(graphics);
        } catch(const std::exception& e) {last_problem=e.what();}
        dirty=true;
    }catch(const std::exception& e){last_problem=e.what();ready=false;records.clear();fprintf(stderr,"[mod-manager] %s\n",e.what());}
}
std::string directory(){std::lock_guard guard(mutex);return ready?(root/"mods").string():"";}
std::vector<View> list(){std::lock_guard guard(mutex);std::vector<View> out;for(const auto& [id,r]:records){const auto& m=r.manifest;View v;v.id=id;v.name=m.name;v.version=m.version;v.author=m.author;v.description=m.description;v.kind=m.kind;v.folder=r.path.string();v.restart_required=content_lifecycle(m);v.enabled=wanted(id);v.active=r.active;v.compatible=m.problem.empty();v.reason=m.problem.empty()?r.error:m.problem;v.status=r.status;if(m.graphics){auto diagnostics=cemu::runtime_status(id);if(!diagnostics.empty())v.status+=". "+diagnostics;}v.options=m.options;auto cfg=config(m);v.pending_restart=v.restart_required&&(v.enabled!=v.active||(m.graphics&&v.active&&!(r.startup_config==cfg)));if(m.graphics&&!m.graphics->shaders.empty()&&!cemu::vulkan()){v.active=false;v.compatible=false;v.reason="GLSL shader packs require Vulkan; choose it in Graphics and restart";}for(auto& o:v.options)o.value=cfg.get(o.id);for(const auto& dep:m.dependencies)v.dependencies.push_back(dep.id+">="+dep.version);v.conflicts=m.conflicts;for(const auto& [guest,host]:m.files)v.files.push_back({guest,host});const auto& watch=database.get("watch_levels").get(id);v.watch_levels=watch.type==Value::Bool&&watch.boolean;out.push_back(std::move(v));}return out;}
bool install(const std::string& source,std::string& error,std::string* installed_id_out){return operation(error,[&]{
    auto nonce=std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());auto stage=root/(".stage-"+nonce),backup=root/(".backup-"+nonce);fs::path target;bool backed=false,moved=false;
    try{auto named=fs::path(source).lexically_normal();if(named.filename().empty())named=named.parent_path();
        if(fs::is_regular_file(source)&&content::known_pack(fs::path(source).filename().string())){
            require(!fs::is_symlink(source)&&fs::file_size(source)<=archive::kFileLimit,"Invalid or oversized replacement pack");
            std::ifstream input(source,std::ios::binary);char magic[4]{};input.read(magic,4);require(std::string(magic,4)=="SARC"||std::string(magic,4)=="Yaz0","Replacement pack is not a SARC/Yaz0 archive");
            fs::create_directories(stage);fs::copy_file(source,stage/fs::path(source).filename());
        }else archive::stage(fs::path(source),stage);
        if(!fs::exists(stage/"manifest.json")){
            if(graphics_tree(stage))cemu::import_legacy(stage,named.filename().string());
            else content::import_legacy(stage,named.filename().string());
        }auto m=manifest(stage);require(m.problem.empty()||m.problem.starts_with("GLSL shader packs require Vulkan"),m.problem);target=root/"mods"/m.id;auto it=records.find(m.id);require(it==records.end()||(!wanted(m.id)&&!it->second.active&&!it->second.loading),it!=records.end()&&content_lifecycle(it->second.manifest)?"Disable this graphics pack and restart before updating":"Disable this mod and wait for it to unload before updating");fs::create_directories(target.parent_path());if(fs::exists(target)){fs::rename(target,backup);backed=true;}fs::rename(stage,target);moved=true;m=manifest(target);Record r;r.path=target;r.manifest=std::move(m);auto installed_id=r.manifest.id;records[installed_id]=std::move(r);if(installed_id_out)*installed_id_out=installed_id;if(backed){std::error_code cleanup;fs::remove_all(backup,cleanup);}dirty=true;
    }catch(...){if(moved)fs::remove_all(target);if(backed)fs::rename(backup,target);if(fs::exists(stage))fs::remove_all(stage);throw;}
});}
bool remove(const std::string& id,std::string& error){return operation(error,[&]{auto it=records.find(id);require(it!=records.end(),"Mod not found");require(!wanted(id)&&!it->second.active&&!it->second.loading,content_lifecycle(it->second.manifest)?"Disable this graphics pack and restart before removing":"Disable this mod and wait for it to unload before removing");for(const auto& [other,r]:records)if(wanted(other))for(const auto& d:r.manifest.dependencies)require(d.id!=id,r.manifest.name+" depends on this mod");auto previous=database;database["enabled"].object.erase(id);database["config"].object.erase(id);database["watch_levels"].object.erase(id);try{save();}catch(...){database=previous;throw;}fs::remove_all(it->second.path);records.erase(it);dirty=true;});}
bool enable(const std::string& id,bool on,std::string& error){return operation(error,[&]{require(records.contains(id),"Mod not found");auto enabled=enabled_set();if(on){
    std::set<std::string> visiting;
    std::function<void(const std::string&)> add=[&](const std::string& current){require(!visiting.contains(current),"Dependency cycle at "+current);require(records.contains(current),"Missing dependency: "+current);const auto& graphics=records.at(current).manifest.graphics;if(graphics&&!graphics->shaders.empty())require(cemu::vulkan(),"GLSL shader packs require Vulkan; choose it in Graphics and restart");if(enabled.contains(current))return;visiting.insert(current);for(const auto& d:records.at(current).manifest.dependencies)add(d.id);visiting.erase(current);enabled.insert(current);};add(id);
    }else enabled.erase(id);order(enabled);validate_conflicts(enabled);auto previous=database;for(const auto& [key,r]:records)database["enabled"][key]=enabled.contains(key);try{save();}catch(...){database=previous;throw;}for(const auto& key:enabled)records.at(key).error.clear();remount_content(enabled);dirty=true;});}
bool configure(const std::string& id,const std::string& option_id,const Value& value,std::string& error){return operation(error,[&]{require(records.contains(id),"Mod not found");auto& opts=records.at(id).manifest.options;auto it=std::find_if(opts.begin(),opts.end(),[&](const Option& o){return o.id==option_id;});require(it!=opts.end()&&valid_option(*it,value),"Invalid configuration value");Value stored=value;if(it->type=="number"&&stored.type==Value::Number)stored.number=snap_number(*it,stored.number);auto previous=database;database["config"][id][option_id]=stored;try{if(records.at(id).manifest.graphics)cemu::validate({{id,*records.at(id).manifest.graphics,config(records.at(id).manifest)}});if(wanted(id))validate_conflicts(enabled_set());save();}catch(...){database=previous;throw;}dirty=true;});}
void disable_all(){std::string ignored;operation(ignored,[&]{auto previous=database;for(const auto& [id,r]:records)database["enabled"][id]=false;try{save();}catch(...){database=previous;throw;}remount_content({});dirty=true;});}
std::vector<CoursePack> list_course_packs(){
    std::vector<CoursePack> out;
    auto root_game=content::game_root();
    if(root_game.empty())return out;
    std::error_code ec;
    auto dir=root_game/"content"/"Common"/"course_res_pack";
    if(!fs::is_directory(dir,ec)||ec)return out;
    for(const auto& e:fs::directory_iterator(dir,ec)){
        if(ec||!e.is_regular_file())continue;
        auto name=e.path().filename().string();
        if(!name.ends_with(".szs")&&!name.ends_with(".SZS"))continue;
        auto token=e.path().stem().string();
        if(!pack_token_ok(token))continue;
        out.push_back({token,course_label(token)});
    }
    std::sort(out.begin(),out.end(),[](const CoursePack& a,const CoursePack& b){
        auto split=[](const std::string& token){
            auto dash=token.find('-');
            int world=0,course=0;
            std::from_chars(token.data(),token.data()+dash,world);
            std::from_chars(token.data()+dash+1,token.data()+token.size(),course);
            return std::pair<int,int>{world,course};
        };
        return split(a.token)<split(b.token);
    });
    return out;
}
bool create_level_mod(const std::string& name,const std::string& author,const std::string& version_text,const std::string& description,std::string& error,std::string* installed_id){return operation(error,[&]{
    std::string display=name;
    require(!display.empty(),"Mod name is empty");
    if(display.size()>128)display.resize(128);
    require(author.size()<=256,"Author is too long");
    require(description.size()<=8192,"Description is too long");
    std::string pack_version=version_text.empty()?"1.0.0":version_text;
    version(pack_version);
    std::string base=slug_id(display);
    if(base.empty())base="level-mod";
    std::string id=base;
    for(int n=2;records.contains(id)||fs::exists(root/"mods"/id);++n)id=base+"-"+std::to_string(n);
    require(id_ok(id),"Invalid mod ID");
    auto folder=root/"mods"/id;
    fs::create_directories(folder/"content"/"Common"/"course_res_pack");
    try{
        Value meta;meta["format_version"]=2;meta["id"]=id;meta["name"]=display;meta["version"]=pack_version;
        meta["game_id"]=kGameId;meta["kind"]="content";meta["content_dir"]="content";
        meta["minimum_manager_version"]=kManagerVersion;
        if(!author.empty())meta["author"]=author;
        if(!description.empty())meta["description"]=description;
        std::ofstream out(folder/"manifest.json");out<<json::dump(meta,2)<<'\n';out.close();
        require(bool(out),"Cannot write manifest");
        Record record;record.path=folder;record.manifest=manifest(folder);
        records[id]=std::move(record);
        auto enabled=enabled_set();enabled.insert(id);order(enabled);validate_conflicts(enabled);
        auto previous=database;database["enabled"][id]=true;
        try{save();}catch(...){database=previous;throw;}
        remount_content(enabled);
        if(installed_id)*installed_id=id;
        dirty=true;
    }catch(...){
        records.erase(id);
        std::error_code cleanup;fs::remove_all(folder,cleanup);
        throw;
    }
});}
bool create_level_mod(const std::string& name,std::string& error,std::string* installed_id){return create_level_mod(name,"","1.0.0","",error,installed_id);}
bool update_level_mod(const std::string& id,const std::string& name,const std::string& author,const std::string& version_text,const std::string& description,std::string& error){return operation(error,[&]{
    require(records.contains(id),"Mod not found");
    auto& record=records.at(id);
    require(record.manifest.kind=="content","This mod cannot be edited");
    std::string display=name;
    require(!display.empty(),"Mod name is empty");
    if(display.size()>128)display.resize(128);
    require(author.size()<=256,"Author is too long");
    require(description.size()<=8192,"Description is too long");
    std::string pack_version=version_text.empty()?"1.0.0":version_text;
    version(pack_version);
    auto path=record.path/"manifest.json";
    require(fs::is_regular_file(path)&&!fs::is_symlink(path),"Missing manifest");
    Value meta=json::parse(read_text(path));
    require(meta.type==Value::Object,"Manifest must be an object");
    require(string_field(meta,"id")==id,"Mod ID changed");
    meta["name"]=display;
    meta["version"]=pack_version;
    if(author.empty())meta.object.erase("author");else meta["author"]=author;
    if(description.empty())meta.object.erase("description");else meta["description"]=description;
    auto tmp=record.path/"manifest.json.tmp";
    {std::ofstream out(tmp);out<<json::dump(meta,2)<<'\n';out.close();require(bool(out),"Cannot write manifest");}
    require(host::replace_file(tmp.string(),path.string()),"Cannot write manifest");
    record.manifest=manifest(record.path);
    dirty=true;
});}
bool add_level_mod(const std::string& id,const std::string& pack,std::string& error){return operation(error,[&]{
    require(records.contains(id),"Mod not found");
    auto& record=records.at(id);
    require(record.manifest.kind=="content","This mod cannot take a level pack");
    require(!record.manifest.content_dir.empty(),"This mod has no content folder");
    stock_course_pack(pack);
    auto guest=course_guest_path(pack);
    require(!record.manifest.files.contains(guest),record.manifest.name+" already has "+pack);
    refuse_owned_pack(pack,id);
    auto dest=record.path/record.manifest.content_dir/"Common"/"course_res_pack"/(pack+".szs");
    try{
        copy_pack_into(record.path,record.manifest.content_dir,pack);
        record.manifest=manifest(record.path);
        if(wanted(id)){
            auto enabled=enabled_set();
            order(enabled);
            validate_conflicts(enabled);
            remount_content(enabled);
        }
        dirty=true;
    }catch(...){
        std::error_code cleanup;fs::remove(dest,cleanup);
        try{record.manifest=manifest(record.path);}catch(...){}
        throw;
    }
});}
bool set_level_watch(const std::string& id,bool on,std::string& error){return operation(error,[&]{require(records.contains(id),"Mod not found");require(records.at(id).manifest.kind=="content","This mod cannot watch level files");auto previous=database;database["watch_levels"][id]=on;try{save();}catch(...){database=previous;throw;}dirty=true;});}
bool any_level_watch(){std::lock_guard guard(mutex);for(const auto& [id,record]:records){if(!record.active||record.manifest.kind!="content")continue;const auto& watch=database.get("watch_levels").get(id);if(watch.type==Value::Bool&&watch.boolean)return true;}return false;}
void request_level_reload(const std::string& pack){std::lock_guard guard(mutex);if(pack_token_ok(pack))pending_level_reload=pack;}
bool take_level_reload(std::string& pack){std::lock_guard guard(mutex);if(pending_level_reload.empty())return false;pack=pending_level_reload;pending_level_reload.clear();return true;}
void request_level_hard_reload(const std::string& pack){std::lock_guard guard(mutex);if(pack_token_ok(pack)){pending_level_hard_reload=pack;pending_level_reload.clear();}}
bool take_level_hard_reload(std::string& pack){std::lock_guard guard(mutex);if(pending_level_hard_reload.empty())return false;pack=pending_level_hard_reload;pending_level_hard_reload.clear();return true;}
void request_level_open(const std::string& pack){std::lock_guard guard(mutex);if(pack_token_ok(pack)){pending_level_open=pack;pending_level_reload.clear();pending_level_hard_reload.clear();}}
bool take_level_open(std::string& pack){std::lock_guard guard(mutex);if(pending_level_open.empty())return false;pack=pending_level_open;pending_level_open.clear();return true;}
bool refresh(std::string& error){return operation(error,[&]{
    if(graphics_busy())scan_merge();
    else scan();
    remount_content(enabled_set());
    dirty=true;
});}
void frame(uint64_t){std::lock_guard guard(mutex);if(!ready)return;watch_level_files();}
void scene_change(uint32_t){}
bool level_guest_token(const std::string& guest,std::string& pack){
    const char* prefix="common/course_res_pack/";
    if(guest.rfind(prefix,0)!=0||guest.size()<5||guest.substr(guest.size()-4)!=".szs")return false;
    pack=guest.substr(std::char_traits<char>::length(prefix),guest.size()-std::char_traits<char>::length(prefix)-4);
    return !pack.empty();
}
std::vector<LevelFile> level_files(const View& mod){
    std::vector<LevelFile> out;
    for(const auto& file:mod.files){
        std::string pack;
        if(!level_guest_token(file.guest,pack))continue;
        LevelFile row;
        row.token=pack;
        auto english=course_english_name(pack);
        row.label=english.empty()?pack:pack+"  "+std::string(english);
        row.host=file.host;
        row.watch=mod.watch_levels;
        out.push_back(std::move(row));
    }
    return out;
}
}
