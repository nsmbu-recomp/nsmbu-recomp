#include "content.h"
#include "cemu_pack.h"
#include "core/env.h"
#include "core/odin_log.h"
#include "guest_addr.h"
#include "mod_archive.h"
#include "mod_json.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <vector>
#if NSMBU_HAS_ODIN
extern "C" void content_json_parse(const char* text, int n, char* out, int out_cap, int* out_n, char* err, int err_cap, int* err_n, int* fail);
#endif
namespace mods::json {
static bool json_parse_decode(const char* text, size_t n, std::string& dumped, std::string& err) {
#if NSMBU_HAS_ODIN
    if (n > 65536) return false;
    char out[65536], why[160];
    int out_n = 0, why_n = 0, fail = 0;
    content_json_parse(n ? text : "", (int)n, out, (int)sizeof out, &out_n, why, (int)sizeof why, &why_n, &fail);
    if (fail || out_n < 0 || why_n < 0 || out_n >= (int)sizeof out || why_n >= (int)sizeof why) return false;
    dumped.assign(out, (size_t)out_n);
    err.assign(why, (size_t)why_n);
    return true;
#else
    (void)text; (void)n; (void)dumped; (void)err;
    return false;
#endif
}
bool odin_take_json_parse(const char* text, size_t n, std::string& dumped, std::string& err) {
#if NSMBU_HAS_ODIN
    if (!json_parse_decode(text, n, dumped, err)) return false;
    odin_only_log("json_parse");
    return true;
#else
    (void)text; (void)n; (void)dumped; (void)err;
    return false;
#endif
}
void odin_compare_json_parse(const char* text, size_t n, const std::string& cxx_text, bool threw) {
#if NSMBU_HAS_ODIN
    std::string dumped, err;
    if (!json_parse_decode(text, n, dumped, err)) return;
    const bool odin_threw = !err.empty();
    const std::string& odin_text = odin_threw ? err : dumped;
    if (odin_threw != threw || odin_text != cxx_text) log_msg("[odin] DIFFER json_parse");
#else
    (void)text; (void)n; (void)cxx_text; (void)threw;
#endif
}
}
namespace mods::content {
namespace fs=std::filesystem;
namespace {
Files active;
std::atomic<bool> present{false};
std::string lower_cxx(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c+= 'a'-'A';return s;}
void require(bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);}
void require(bool ok,const std::string& reason){if(!ok)throw std::runtime_error(reason);}
std::string trim_cxx(std::string s){auto a=s.find_first_not_of(" \t\r\n");if(a==std::string::npos)return {};return s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);}
std::string unquote_cxx(std::string s){s=trim_cxx(std::move(s));if(s.size()>=2&&s.front()=='"'&&s.back()=='"')s=s.substr(1,s.size()-2);return s;}
bool id_ok_cxx(const std::string& s){return !s.empty()&&s.size()<=64&&s[0]!='.'&&std::all_of(s.begin(),s.end(),[](unsigned char c){return (c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.';});}
std::string slug_cxx(std::string name){
    name=lower(name);for(char& c:name)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='_'))c='-';
    while(!name.empty()&&name.front()=='-')name.erase(name.begin());
    while(!name.empty()&&name.back()=='-')name.pop_back();
    if(name.size()>55)name.resize(55);
    return name;
}
bool is_semver_cxx(const std::string& s){
    size_t p=0;
    for(int part=0;part<3;part++){
        size_t end=part==2?s.size():s.find('.',p);
        if(end==std::string::npos||end<=p)return false;
        for(size_t j=p;j<end;j++)if(s[j]<'0'||s[j]>'9')return false;
        if(part<2)p=end+1;
        else return end==s.size();
    }
    return false;
}
Definition parse_definition_cxx(const std::string& text){
    Definition out;std::istringstream lines(text);std::string line;bool in_definition=false;bool saw_section=false;
    while(std::getline(lines,line)){
        auto start=line.find_first_not_of(" \t\r");
        if(start==std::string::npos)continue;
        if(line[start]=='#')continue;
        if(line[start]=='['){
            auto end=line.find(']',start);require(end!=std::string::npos,"Malformed Cemu section");
            auto section=lower(trim(line.substr(start+1,end-start-1)));
            require(section=="definition","Only Definition metadata is supported in file-only Cemu packs");
            require(!saw_section,"Multiple Cemu definitions");
            saw_section=true;in_definition=true;continue;
        }
        require(in_definition,"Only Definition metadata is supported in file-only Cemu packs");
        auto eq=line.find('=');require(eq!=std::string::npos,"Malformed Cemu rules assignment");
        auto key=lower(trim(line.substr(0,eq)));auto value=unquote(trim(line.substr(eq+1)));
        if(key=="name")out.name=value;
        else if(key=="description")out.description=value;
        else if(key=="version")out.version=value;
        else if(key=="titleids")out.titleids=value;
    }
    require(saw_section,"Only Definition metadata is supported in file-only Cemu packs");
    if(!out.titleids.empty())require(cemu::targets_title(out.titleids,g_guest_build_title_id),std::string("Cemu pack does not target this version of the game (")+g_guest_build_name+", title "+g_guest_build_title_id+")");
    return out;
}
void validate_rules_file(const fs::path& path){
    require(path.filename().string().size()&&fs::file_size(path)<=1024*1024,"Oversized Cemu rules file");
    std::ifstream f(path);std::string text{std::istreambuf_iterator<char>(f),{}};
    auto rules=lower(text);
    require(rules.find("[texture")==std::string::npos&&rules.find("[control")==std::string::npos&&rules.find("[preset")==std::string::npos,"Cemu texture/control/preset rules require an adapter; this import supports file-only packs");
    parse_definition(text);
}
bool under_ignored_cxx(const fs::path& root,const fs::path& path){
    auto rel=path.lexically_relative(root);
    for(const auto& part:rel){auto name=lower(part.string());if(name=="meta")return true;}
    return false;
}
json::Value content_manifest_value_cxx(const fs::path& stage,const std::string& folder_name,const fs::path& content_dir,const Definition& def,const std::string& mapped,const std::string& ignored){
    auto name=def.name.empty()?fs::path(folder_name).stem().string():def.name;
    require(!name.empty(),"Missing mod name");if(name.size()>128)name.resize(128);
    std::string id=folder_name;
    if(fs::path(folder_name).stem().string()!=folder_name||!id_ok(id)){
        auto base=slug(name);require(!base.empty(),"Missing mod name");
        id="content."+base;
    }
    std::string version="1.0.0";
    std::string description=def.description;
    if(!def.version.empty()&&is_semver(def.version))version=def.version;
    else if(!def.version.empty()){
        if(!description.empty())description+=" ";
        description+="Cemu pack version "+def.version+".";
    }
    if(description.empty())description="Imported local content replacement. Requires restart. Model and archive compatibility must be checked in game.";
    if(!mapped.empty())description+=" Loose files placed at: "+mapped+".";
    if(!ignored.empty())description+=" Not used: "+ignored+".";
    json::Value m;m["format_version"]=2;m["id"]=id;m["name"]=name;m["version"]=version;m["game_id"]="nsmbu-usa";m["kind"]="content";m["minimum_manager_version"]="1.0.0";
    m["content_dir"]=content_dir.lexically_relative(stage).generic_string();
    m["description"]=description;
    return m;
}
void write_content_manifest(const fs::path& stage,const std::string& folder_name,const fs::path& content_dir,const Definition& def,const std::string& mapped,const std::string& ignored){
    auto m=content_manifest_value(stage,folder_name,content_dir,def,mapped,ignored);
    std::ofstream out(stage/"manifest.json");out<<json::dump(m)<<'\n';out.close();require(bool(out),"Cannot write imported manifest");
}
}

const char* const kLanguagePacks[]={"permanent_2d_usenglish.pack","permanent_2d_usfrench.pack","permanent_2d_usspanish.pack",
    "permanent_2d_euenglish.pack","permanent_2d_eufrench.pack","permanent_2d_eugerman.pack","permanent_2d_euitalian.pack",
    "permanent_2d_euspanish.pack","permanent_2d_jpjapanese.pack"};
bool known_pack_cxx(const std::string& filename){
    auto name=lower(filename);
    for(auto allowed:{"permanent_3d.pack","first_szs_permanent.pack","szs_permanent0.pack","szs_permanent1.pack","szs_permanent2.pack"})if(name==allowed)return true;
    for(auto allowed:kLanguagePacks)if(name==allowed)return true;
    return false;
}
bool odin_take_known_pack(const char* text, size_t n, int* out);
void odin_compare_known_pack(const char* text, size_t n, bool cxx);
bool known_pack(const std::string& filename){
    if(env::ODIN_ONLY.enabled()&&filename.size()<=4096){
        int out=0;
        if(odin_take_known_pack(filename.data(),filename.size(),&out))return out!=0;
    }
    const bool cxx=known_pack_cxx(filename);
    env::odin_only_note_fallback();
    if(filename.size()<=4096&&env::ODIN.enabled())odin_compare_known_pack(filename.data(),filename.size(),cxx);
    return cxx;
}
#if NSMBU_HAS_ODIN
extern "C" void content_known_pack(const char* text, int n, int* out, int* fail);
extern "C" void content_pack_language(const char* text, int n, char* out, int out_cap, int* out_n, int* fail);
extern "C" void content_slug(const char* text, int n, char* out, int out_cap, int* out_n, int* fail);
extern "C" void content_is_semver(const char* text, int n, int* out, int* fail);
extern "C" void content_id_ok(const char* text, int n, int* out, int* fail);
extern "C" void content_manifest(const char* stage, int stage_n, const char* folder, int folder_n, const char* dir, int dir_n, const char* def_name, int def_name_n, const char* def_desc, int def_desc_n, const char* def_ver, int def_ver_n, const char* mapped, int mapped_n, const char* ignored, int ignored_n, char* name, int name_cap, int* name_n, char* id, int id_cap, int* id_n, char* ver, int ver_cap, int* ver_n, char* desc, int desc_cap, int* desc_n, char* rel, int rel_cap, int* rel_n, char* err, int err_cap, int* err_n, int* fail);
extern "C" void content_under_ignored(const char* root, int root_n, const char* path, int path_n, int* out, int* fail);
extern "C" void content_trim(const char* text, int n, char* out, int out_cap, int* out_n, int* fail);
extern "C" void content_unquote(const char* text, int n, char* out, int out_cap, int* out_n, int* fail);
extern "C" void content_lower(const char* text, int n, char* out, int out_cap, int* out_n, int* fail);
extern "C" void content_parse_definition(const char* text, int n, const char* title_id, int title_n, const char* title_name, int name_n, char* name, int name_cap, int* name_out, char* desc, int desc_cap, int* desc_out, char* ver, int ver_cap, int* ver_out, char* ids, int ids_cap, int* ids_out, char* err, int err_cap, int* err_out, int* fail);
#endif

bool odin_take_known_pack(const char* text, size_t n, int* out) {
#if NSMBU_HAS_ODIN
    if (!out || n > 4096) return false;
    int fail = 0;
    content_known_pack(n ? text : "", (int)n, out, &fail);
    if (fail) return false;
    odin_only_log("known_pack");
    return true;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

void odin_compare_known_pack(const char* text, size_t n, bool cxx) {
#if NSMBU_HAS_ODIN
    int out = 0, fail = 0;
    content_known_pack(n ? text : "", (int)n, &out, &fail);
    if (fail) return;
    if ((out != 0) != cxx) log_msg("[odin] DIFFER known_pack cpp=%d odin=%d", cxx ? 1 : 0, out);
#else
    (void)text; (void)n; (void)cxx;
#endif
}

bool odin_take_slug(const char* text, size_t n, std::string& out);
void odin_compare_slug(const char* text, size_t n, const std::string& cxx);

bool odin_take_id_ok(const char* text, size_t n, int* out);
void odin_compare_id_ok(const char* text, size_t n, bool cxx);

static bool id_ok_decode(const char* text, size_t n, int* out) {
#if NSMBU_HAS_ODIN
    if (!out || n > 4096) return false;
    int fail = 0;
    content_id_ok(n ? text : "", (int)n, out, &fail);
    return !fail;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

bool odin_take_id_ok(const char* text, size_t n, int* out) {
#if NSMBU_HAS_ODIN
    if (!id_ok_decode(text, n, out)) return false;
    odin_only_log("id_ok");
    return true;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

void odin_compare_id_ok(const char* text, size_t n, bool cxx) {
#if NSMBU_HAS_ODIN
    int out = 0;
    if (!id_ok_decode(text, n, &out)) return;
    if ((out != 0) != cxx) log_msg("[odin] DIFFER id_ok cpp=%d odin=%d", cxx ? 1 : 0, out);
#else
    (void)text; (void)n; (void)cxx;
#endif
}

bool odin_take_is_semver(const char* text, size_t n, int* out);
void odin_compare_is_semver(const char* text, size_t n, bool cxx);

static bool is_semver_decode(const char* text, size_t n, int* out) {
#if NSMBU_HAS_ODIN
    if (!out || n > 4096) return false;
    int fail = 0;
    content_is_semver(n ? text : "", (int)n, out, &fail);
    return !fail;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

bool odin_take_is_semver(const char* text, size_t n, int* out) {
#if NSMBU_HAS_ODIN
    if (!is_semver_decode(text, n, out)) return false;
    odin_only_log("is_semver");
    return true;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

void odin_compare_is_semver(const char* text, size_t n, bool cxx) {
#if NSMBU_HAS_ODIN
    int out = 0;
    if (!is_semver_decode(text, n, &out)) return;
    if ((out != 0) != cxx) log_msg("[odin] DIFFER is_semver cpp=%d odin=%d", cxx ? 1 : 0, out);
#else
    (void)text; (void)n; (void)cxx;
#endif
}

static bool slug_decode(const char* text, size_t n, std::string& out) {
#if NSMBU_HAS_ODIN
    if (n > 4096) return false;
    char buf[56];
    int got = 0, fail = 0;
    content_slug(n ? text : "", (int)n, buf, (int)sizeof buf, &got, &fail);
    if (fail || got < 0 || got > 55) return false;
    out.assign(buf, (size_t)got);
    return true;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

bool odin_take_slug(const char* text, size_t n, std::string& out) {
#if NSMBU_HAS_ODIN
    if (!slug_decode(text, n, out)) return false;
    odin_only_log("slug");
    return true;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

void odin_compare_slug(const char* text, size_t n, const std::string& cxx) {
#if NSMBU_HAS_ODIN
    std::string odin;
    if (!slug_decode(text, n, odin)) return;
    if (odin != cxx) log_msg("[odin] DIFFER slug cpp=%s odin=%s", cxx.c_str(), odin.c_str());
#else
    (void)text; (void)n; (void)cxx;
#endif
}

static bool pack_language_decode(const char* text, size_t n, std::string& out) {
#if NSMBU_HAS_ODIN
    if (n > 4096) return false;
    char buf[32];
    int got = 0, fail = 0;
    content_pack_language(n ? text : "", (int)n, buf, (int)sizeof buf, &got, &fail);
    if (fail || got < 0 || got >= (int)sizeof buf) return false;
    out.assign(buf, (size_t)got);
    return true;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

bool odin_take_pack_language(const char* text, size_t n, std::string& out) {
#if NSMBU_HAS_ODIN
    if (!pack_language_decode(text, n, out)) return false;
    odin_only_log("pack_language");
    return true;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

void odin_compare_pack_language(const char* text, size_t n, const std::string& cxx) {
#if NSMBU_HAS_ODIN
    std::string odin;
    if (!pack_language_decode(text, n, odin)) return;
    if (odin != cxx) log_msg("[odin] DIFFER pack_language cpp=%s odin=%s", cxx.c_str(), odin.c_str());
#else
    (void)text; (void)n; (void)cxx;
#endif
}

std::string pack_language_cxx(const std::string& filename){
    auto name=lower(filename);
    for(auto known:kLanguagePacks)if(name==known)return name.substr(15,name.size()-15-5);
    return {};
}
bool odin_take_pack_language(const char* text, size_t n, std::string& out);
void odin_compare_pack_language(const char* text, size_t n, const std::string& cxx);
static bool parse_definition_decode(const std::string& text, Definition& out, std::string& err) {
#if NSMBU_HAS_ODIN
    if (text.size() > 16384) return false;
    char name[1024], desc[1024], ver[1024], ids[1024], why[512];
    int name_n = 0, desc_n = 0, ver_n = 0, ids_n = 0, why_n = 0, fail = 0;
    const std::string title = g_guest_build_title_id;
    const std::string game = g_guest_build_name;
    content_parse_definition(text.empty() ? "" : text.data(), (int)text.size(), title.data(), (int)title.size(), game.data(), (int)game.size(), name, (int)sizeof name, &name_n, desc, (int)sizeof desc, &desc_n, ver, (int)sizeof ver, &ver_n, ids, (int)sizeof ids, &ids_n, why, (int)sizeof why, &why_n, &fail);
    if (fail || name_n < 0 || desc_n < 0 || ver_n < 0 || ids_n < 0 || why_n < 0) return false;
    if (name_n >= (int)sizeof name || desc_n >= (int)sizeof desc || ver_n >= (int)sizeof ver || ids_n >= (int)sizeof ids || why_n >= (int)sizeof why) return false;
    err.assign(why, (size_t)why_n);
    out.name.assign(name, (size_t)name_n);
    out.description.assign(desc, (size_t)desc_n);
    out.version.assign(ver, (size_t)ver_n);
    out.titleids.assign(ids, (size_t)ids_n);
    return true;
#else
    (void)text; (void)out; (void)err;
    return false;
#endif
}

bool odin_take_parse_definition(const std::string& text, Definition& out, std::string& err) {
#if NSMBU_HAS_ODIN
    if (!parse_definition_decode(text, out, err)) return false;
    odin_only_log("parse_definition");
    return true;
#else
    (void)text; (void)out; (void)err;
    return false;
#endif
}

void odin_compare_parse_definition(const std::string& text, const Definition& cxx, const std::string& cxx_err, bool threw) {
#if NSMBU_HAS_ODIN
    Definition odin;
    std::string err;
    if (!parse_definition_decode(text, odin, err)) return;
    const bool odin_threw = !err.empty();
    if (odin_threw != threw || (threw && err != cxx_err) || (!threw && (odin.name != cxx.name || odin.description != cxx.description || odin.version != cxx.version || odin.titleids != cxx.titleids)))
        log_msg("[odin] DIFFER parse_definition");
#else
    (void)text; (void)cxx; (void)cxx_err; (void)threw;
#endif
}

Definition parse_definition(const std::string& text) {
    if (env::ODIN_ONLY.enabled() && text.size() <= 16384) {
        Definition out;
        std::string err;
        if (odin_take_parse_definition(text, out, err)) {
            if (!err.empty()) throw std::runtime_error(err);
            return out;
        }
    }
    bool threw = false;
    std::string cxx_err;
    Definition cxx;
    try {
        cxx = parse_definition_cxx(text);
    } catch (const std::runtime_error& e) {
        threw = true;
        cxx_err = e.what();
    }
    env::odin_only_note_fallback();
    if (text.size() <= 16384 && env::ODIN.enabled()) odin_compare_parse_definition(text, cxx, cxx_err, threw);
    if (threw) throw std::runtime_error(cxx_err);
    return cxx;
}

struct ManifestFields { std::string name, id, version, description, content_dir; };

static bool manifest_in_range(const fs::path& stage, const std::string& folder, const fs::path& dir, const Definition& def, const std::string& mapped, const std::string& ignored) {
    return stage.string().size() <= 4096 && folder.size() <= 4096 && dir.string().size() <= 4096 && def.name.size() <= 4096 && def.description.size() <= 4096 && def.version.size() <= 4096 && mapped.size() <= 4096 && ignored.size() <= 4096;
}

static json::Value manifest_object(const ManifestFields& f) {
    json::Value m;
    m["format_version"] = 2;
    m["id"] = f.id;
    m["name"] = f.name;
    m["version"] = f.version;
    m["game_id"] = "nsmbu-usa";
    m["kind"] = "content";
    m["minimum_manager_version"] = "1.0.0";
    m["content_dir"] = f.content_dir;
    m["description"] = f.description;
    return m;
}

static bool manifest_decode(const fs::path& stage, const std::string& folder, const fs::path& dir, const Definition& def, const std::string& mapped, const std::string& ignored, ManifestFields& out, std::string& err) {
#if NSMBU_HAS_ODIN
    if (!manifest_in_range(stage, folder, dir, def, mapped, ignored)) return false;
    char name[129], id[128], ver[4096], desc[16384], rel[4096], why[64];
    int name_n = 0, id_n = 0, ver_n = 0, desc_n = 0, rel_n = 0, why_n = 0, fail = 0;
    const std::string stage_s = stage.string(), dir_s = dir.string();
    content_manifest(stage_s.data(), (int)stage_s.size(), folder.data(), (int)folder.size(), dir_s.data(), (int)dir_s.size(), def.name.data(), (int)def.name.size(), def.description.data(), (int)def.description.size(), def.version.data(), (int)def.version.size(), mapped.data(), (int)mapped.size(), ignored.data(), (int)ignored.size(), name, (int)sizeof name, &name_n, id, (int)sizeof id, &id_n, ver, (int)sizeof ver, &ver_n, desc, (int)sizeof desc, &desc_n, rel, (int)sizeof rel, &rel_n, why, (int)sizeof why, &why_n, &fail);
    if (fail || name_n < 0 || id_n < 0 || ver_n < 0 || desc_n < 0 || rel_n < 0 || why_n < 0) return false;
    if (name_n >= (int)sizeof name || id_n >= (int)sizeof id || ver_n >= (int)sizeof ver || desc_n >= (int)sizeof desc || rel_n >= (int)sizeof rel || why_n >= (int)sizeof why) return false;
    err.assign(why, (size_t)why_n);
    out.name.assign(name, (size_t)name_n);
    out.id.assign(id, (size_t)id_n);
    out.version.assign(ver, (size_t)ver_n);
    out.description.assign(desc, (size_t)desc_n);
    out.content_dir.assign(rel, (size_t)rel_n);
    return true;
#else
    (void)stage; (void)folder; (void)dir; (void)def; (void)mapped; (void)ignored; (void)out; (void)err;
    return false;
#endif
}

bool odin_take_content_manifest_value(const fs::path& stage, const std::string& folder, const fs::path& dir, const Definition& def, const std::string& mapped, const std::string& ignored, json::Value& out, std::string& err) {
#if NSMBU_HAS_ODIN
    ManifestFields fields;
    if (!manifest_decode(stage, folder, dir, def, mapped, ignored, fields, err)) return false;
    if (err.empty()) out = manifest_object(fields);
    odin_only_log("content_manifest_value");
    return true;
#else
    (void)stage; (void)folder; (void)dir; (void)def; (void)mapped; (void)ignored; (void)out; (void)err;
    return false;
#endif
}

void odin_compare_content_manifest_value(const fs::path& stage, const std::string& folder, const fs::path& dir, const Definition& def, const std::string& mapped, const std::string& ignored, const json::Value& cxx, const std::string& cxx_err, bool threw) {
#if NSMBU_HAS_ODIN
    ManifestFields fields;
    std::string err;
    if (!manifest_decode(stage, folder, dir, def, mapped, ignored, fields, err)) return;
    const bool odin_threw = !err.empty();
    if (odin_threw != threw || (threw && err != cxx_err) || (!threw && json::dump(manifest_object(fields)) != json::dump(cxx))) log_msg("[odin] DIFFER content_manifest_value");
#else
    (void)stage; (void)folder; (void)dir; (void)def; (void)mapped; (void)ignored; (void)cxx; (void)cxx_err; (void)threw;
#endif
}

static bool under_ignored_decode(const fs::path& root, const fs::path& path, int* out) {
#if NSMBU_HAS_ODIN
    if (!out || root.string().size() > 4096 || path.string().size() > 4096) return false;
    int fail = 0;
    const std::string root_s = root.string(), path_s = path.string();
    content_under_ignored(root_s.data(), (int)root_s.size(), path_s.data(), (int)path_s.size(), out, &fail);
    return !fail;
#else
    (void)root; (void)path; (void)out;
    return false;
#endif
}

bool odin_take_under_ignored(const fs::path& root, const fs::path& path, int* out) {
#if NSMBU_HAS_ODIN
    if (!under_ignored_decode(root, path, out)) return false;
    odin_only_log("under_ignored");
    return true;
#else
    (void)root; (void)path; (void)out;
    return false;
#endif
}

void odin_compare_under_ignored(const fs::path& root, const fs::path& path, bool cxx) {
#if NSMBU_HAS_ODIN
    int out = 0;
    if (!under_ignored_decode(root, path, &out)) return;
    if ((out != 0) != cxx) log_msg("[odin] DIFFER under_ignored cpp=%d odin=%d", cxx ? 1 : 0, out);
#else
    (void)root; (void)path; (void)cxx;
#endif
}

static bool trim_decode(const char* text, size_t n, std::string& out) {
#if NSMBU_HAS_ODIN
    if (n > 4096) return false;
    char buf[4096];
    int got = 0, fail = 0;
    content_trim(n ? text : "", (int)n, buf, (int)sizeof buf, &got, &fail);
    if (fail || got < 0 || got >= (int)sizeof buf) return false;
    out.assign(buf, (size_t)got);
    return true;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

bool odin_take_trim(const char* text, size_t n, std::string& out) {
#if NSMBU_HAS_ODIN
    if (!trim_decode(text, n, out)) return false;
    odin_only_log("trim");
    return true;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

void odin_compare_trim(const char* text, size_t n, const std::string& cxx) {
#if NSMBU_HAS_ODIN
    std::string odin;
    if (!trim_decode(text, n, odin)) return;
    if (odin != cxx) log_msg("[odin] DIFFER trim");
#else
    (void)text; (void)n; (void)cxx;
#endif
}

static bool unquote_decode(const char* text, size_t n, std::string& out) {
#if NSMBU_HAS_ODIN
    if (n > 4096) return false;
    char buf[4096];
    int got = 0, fail = 0;
    content_unquote(n ? text : "", (int)n, buf, (int)sizeof buf, &got, &fail);
    if (fail || got < 0 || got >= (int)sizeof buf) return false;
    out.assign(buf, (size_t)got);
    return true;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

bool odin_take_unquote(const char* text, size_t n, std::string& out) {
#if NSMBU_HAS_ODIN
    if (!unquote_decode(text, n, out)) return false;
    odin_only_log("unquote");
    return true;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

void odin_compare_unquote(const char* text, size_t n, const std::string& cxx) {
#if NSMBU_HAS_ODIN
    std::string odin;
    if (!unquote_decode(text, n, odin)) return;
    if (odin != cxx) log_msg("[odin] DIFFER unquote");
#else
    (void)text; (void)n; (void)cxx;
#endif
}

static bool lower_decode(const char* text, size_t n, std::string& out) {
#if NSMBU_HAS_ODIN
    if (n > 4096) return false;
    char buf[4096];
    int got = 0, fail = 0;
    content_lower(n ? text : "", (int)n, buf, (int)sizeof buf, &got, &fail);
    if (fail || got < 0 || got > (int)n || got >= (int)sizeof buf) return false;
    out.assign(buf, (size_t)got);
    return true;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

bool odin_take_lower(const char* text, size_t n, std::string& out) {
#if NSMBU_HAS_ODIN
    if (!lower_decode(text, n, out)) return false;
    odin_only_log("lower");
    return true;
#else
    (void)text; (void)n; (void)out;
    return false;
#endif
}

void odin_compare_lower(const char* text, size_t n, const std::string& cxx) {
#if NSMBU_HAS_ODIN
    std::string odin;
    if (!lower_decode(text, n, odin)) return;
    if (odin != cxx) log_msg("[odin] DIFFER lower");
#else
    (void)text; (void)n; (void)cxx;
#endif
}

std::string lower(std::string text) {
    if (env::ODIN_ONLY.enabled() && text.size() <= 4096) {
        std::string out;
        if (odin_take_lower(text.data(), text.size(), out)) return out;
    }
    const std::string cxx = lower_cxx(text);
    env::odin_only_note_fallback();
    if (text.size() <= 4096 && env::ODIN.enabled()) odin_compare_lower(text.data(), text.size(), cxx);
    return cxx;
}

std::string unquote(std::string text) {
    if (env::ODIN_ONLY.enabled() && text.size() <= 4096) {
        std::string out;
        if (odin_take_unquote(text.data(), text.size(), out)) return out;
    }
    const std::string cxx = unquote_cxx(text);
    env::odin_only_note_fallback();
    if (text.size() <= 4096 && env::ODIN.enabled()) odin_compare_unquote(text.data(), text.size(), cxx);
    return cxx;
}

std::string trim(std::string text) {
    if (env::ODIN_ONLY.enabled() && text.size() <= 4096) {
        std::string out;
        if (odin_take_trim(text.data(), text.size(), out)) return out;
    }
    const std::string cxx = trim_cxx(text);
    env::odin_only_note_fallback();
    if (text.size() <= 4096 && env::ODIN.enabled()) odin_compare_trim(text.data(), text.size(), cxx);
    return cxx;
}

bool under_ignored(const fs::path& root, const fs::path& path) {
    if (env::ODIN_ONLY.enabled() && root.string().size() <= 4096 && path.string().size() <= 4096) {
        int out = 0;
        if (odin_take_under_ignored(root, path, &out)) return out != 0;
    }
    const bool cxx = under_ignored_cxx(root, path);
    env::odin_only_note_fallback();
    if (root.string().size() <= 4096 && path.string().size() <= 4096 && env::ODIN.enabled()) odin_compare_under_ignored(root, path, cxx);
    return cxx;
}

json::Value content_manifest_value(const fs::path& stage, const std::string& folder_name, const fs::path& content_dir, const Definition& def, const std::string& mapped, const std::string& ignored) {
    if (env::ODIN_ONLY.enabled() && manifest_in_range(stage, folder_name, content_dir, def, mapped, ignored)) {
        json::Value out;
        std::string err;
        if (odin_take_content_manifest_value(stage, folder_name, content_dir, def, mapped, ignored, out, err)) {
            if (!err.empty()) throw std::runtime_error(err);
            return out;
        }
    }
    bool threw = false;
    std::string cxx_err;
    json::Value cxx;
    try {
        cxx = content_manifest_value_cxx(stage, folder_name, content_dir, def, mapped, ignored);
    } catch (const std::runtime_error& e) {
        threw = true;
        cxx_err = e.what();
    }
    env::odin_only_note_fallback();
    if (manifest_in_range(stage, folder_name, content_dir, def, mapped, ignored) && env::ODIN.enabled()) odin_compare_content_manifest_value(stage, folder_name, content_dir, def, mapped, ignored, cxx, cxx_err, threw);
    if (threw) throw std::runtime_error(cxx_err);
    return cxx;
}

bool id_ok(const std::string& text){
    if(env::ODIN_ONLY.enabled()&&text.size()<=4096){
        int out=0;
        if(odin_take_id_ok(text.data(),text.size(),&out))return out!=0;
    }
    const bool cxx=id_ok_cxx(text);
    env::odin_only_note_fallback();
    if(text.size()<=4096&&env::ODIN.enabled())odin_compare_id_ok(text.data(),text.size(),cxx);
    return cxx;
}
bool is_semver(const std::string& text){
    if(env::ODIN_ONLY.enabled()&&text.size()<=4096){
        int out=0;
        if(odin_take_is_semver(text.data(),text.size(),&out))return out!=0;
    }
    const bool cxx=is_semver_cxx(text);
    env::odin_only_note_fallback();
    if(text.size()<=4096&&env::ODIN.enabled())odin_compare_is_semver(text.data(),text.size(),cxx);
    return cxx;
}
std::string slug(std::string name){
    if(env::ODIN_ONLY.enabled()&&name.size()<=4096){
        std::string out;
        if(odin_take_slug(name.data(),name.size(),out))return out;
    }
    const std::string cxx=slug_cxx(name);
    env::odin_only_note_fallback();
    if(name.size()<=4096&&env::ODIN.enabled())odin_compare_slug(name.data(),name.size(),cxx);
    return cxx;
}
std::string pack_language(const std::string& filename){
    if(env::ODIN_ONLY.enabled()&&filename.size()<=4096){
        std::string out;
        if(odin_take_pack_language(filename.data(),filename.size(),out))return out;
    }
    const std::string cxx=pack_language_cxx(filename);
    env::odin_only_note_fallback();
    if(filename.size()<=4096&&env::ODIN.enabled())odin_compare_pack_language(filename.data(),filename.size(),cxx);
    return cxx;
}
namespace {
fs::path game_root;

std::multimap<std::string,std::string> game_names(){
    std::multimap<std::string,std::string> out;std::error_code ec;
    if(game_root.empty())return out;
    auto content=game_root/"content";if(!fs::is_directory(content,ec))return out;
    for(fs::recursive_directory_iterator it(content,ec),end;!ec&&it!=end;it.increment(ec))
        if(it->is_regular_file(ec))out.emplace(lower(it->path().filename().string()),it->path().lexically_relative(content).generic_string());
    return out;
}
}
void set_game_root(const fs::path& game){game_root=game;}
json::Value synthesize_cemu_content(const fs::path& pack,const std::string& folder_name){
    std::vector<fs::path> candidates;
    std::error_code ec;
    for(fs::recursive_directory_iterator it(pack,ec),end;!ec&&it!=end;it.increment(ec)){
        const auto& e=*it;
        auto name=lower(e.path().filename().string());
        if(e.is_directory()){
            if(name=="meta"){it.disable_recursion_pending();continue;}
            if(name=="content")candidates.push_back(e.path());
            require(name!="code"&&name!="aoc","Only content replacements are supported; code and DLC folders cannot be imported");
            if(name.size()==16&&name.starts_with("00050000"))require(name==lower(g_guest_build_title_id),(std::string("This SDCafiine pack targets another game or region (requires title ")+g_guest_build_title_id+", "+g_guest_build_name+")").c_str());
            continue;
        }
        if(under_ignored(pack,e.path()))continue;
        auto ext=lower(e.path().extension().string());
        require(ext!=".asm","This mod includes a Cemu code patch (.asm), which this port cannot apply. To use only its content files, select its content folder instead");
        require(name!="patches.txt"&&!name.ends_with("_vs.txt")&&!name.ends_with("_ps.txt")&&ext!=".glsl"&&ext!=".rpx"&&ext!=".rpl","This mod includes unsupported code patches or shaders; import the complete mod through a future adapter");
        if(name=="rules.txt")validate_rules_file(e.path());
    }
    require(candidates.size()==1,"Select a single mod pack folder containing exactly one content/ directory");
    Definition def;
    auto rules=pack/"rules.txt";
    if(fs::is_regular_file(rules)){
        std::ifstream f(rules);std::string text{std::istreambuf_iterator<char>(f),{}};
        def=parse_definition(text);
    }
    return content_manifest_value(pack,folder_name,candidates.front(),def,{},{});
}
void import_legacy(const fs::path& stage,const std::string& source_name){
    std::vector<fs::path> candidates,loose_packs;
    Definition def;
    std::error_code ec;
    for(fs::recursive_directory_iterator it(stage,ec),end;!ec&&it!=end;it.increment(ec)){
        const auto& e=*it;
        auto name=lower(e.path().filename().string());
        if(e.is_directory()){
            if(name=="meta"){it.disable_recursion_pending();continue;}
            if(name=="content")candidates.push_back(e.path());
            require(name!="code"&&name!="aoc","Only content replacements are supported; code and DLC folders cannot be imported");
            if(name.size()==16&&name.starts_with("00050000"))require(name==lower(g_guest_build_title_id),(std::string("This SDCafiine pack targets another game or region (requires title ")+g_guest_build_title_id+", "+g_guest_build_name+")").c_str());
            continue;
        }
        if(under_ignored(stage,e.path()))continue;
        auto ext=lower(e.path().extension().string());
        if(ext==".pack")loose_packs.push_back(e.path());
        require(ext!=".asm","This mod includes a Cemu code patch (.asm), which this port cannot apply. To use only its content files, select its content folder instead");
        require(name!="patches.txt"&&!name.ends_with("_vs.txt")&&!name.ends_with("_ps.txt")&&ext!=".glsl"&&ext!=".rpx"&&ext!=".rpl","This mod includes unsupported code patches or shaders; import the complete mod through a future adapter");
        if(name=="rules.txt"){
            validate_rules_file(e.path());
            std::ifstream f(e.path());std::string text{std::istreambuf_iterator<char>(f),{}};
            def=parse_definition(text);
        }
    }

    std::string mapped,ignored;
    if(candidates.empty()){
        for(const auto& file:loose_packs)require(known_pack(file.filename().string()),"Unknown loose pack filename; use a content/ tree with its game-relative path");
        auto names=game_names();std::vector<std::pair<fs::path,std::string>> moves;
        for(const auto& e:fs::recursive_directory_iterator(stage)){
            if(under_ignored(stage,e.path()))continue;
            if(!e.is_regular_file())continue;auto name=lower(e.path().filename().string());
            if(name=="rules.txt"||name=="manifest.json")continue;
            if(lower(e.path().extension().string())==".pack"){moves.emplace_back(e.path(),"Common/Pack/"+e.path().filename().string());continue;}
            auto hits=names.equal_range(name);auto n=std::distance(hits.first,hits.second);
            require(n<=1,"A loose file matches several game files; use a content/ tree with its game-relative path");
            if(n==1)moves.emplace_back(e.path(),hits.first->second);else ignored+=(ignored.empty()?"":", ")+e.path().filename().string();
        }
        require(!moves.empty(),"Select a single mod pack folder containing exactly one content/ directory");
        for(const auto& [from,to]:moves){
            auto dest=stage/"content"/fs::path(to);require(!fs::exists(dest),"Duplicate loose file name");
            fs::create_directories(dest.parent_path());fs::rename(from,dest);mapped+=(mapped.empty()?"":", ")+to;
        }
        candidates.push_back(stage/"content");
    }
    require(candidates.size()==1,"Select a single mod pack folder containing exactly one content/ directory");
    write_content_manifest(stage,source_name,candidates.front(),def,mapped,ignored);
}
Files index(const fs::path& directory){
    require(fs::is_directory(directory),"Content folder is missing");
    require(!fs::is_symlink(directory),"Content paths may not use symlinks");
    Files out;uint64_t total=0;size_t count=0;
    for(const auto& e:fs::recursive_directory_iterator(directory)){
        require(++count<=4096,"Too many content entries");require(!e.is_symlink(),"Content files may not use symlinks");
        if(e.is_directory())continue;
        require(e.is_regular_file(),"Unsupported content file type");require(!lower(e.path().filename().string()).starts_with(".deleted_"),"SDCafiine file hiding is not supported yet");auto n=e.file_size();total+=n;
        require(n<=archive::kFileLimit&&total<=archive::kTotalLimit,"Content size limit exceeded");
        auto relative=e.path().lexically_relative(directory).generic_string();
        require(archive::relative_path(relative),"Invalid content path");
        require(out.emplace(lower(relative),e.path().string()).second,"Duplicate content path (case insensitive)");
    }
    require(!out.empty(),"Content mod contains no files");return out;
}
void activate(Files files){require(!present.load(),"Content overrides already activated");active=std::move(files);present.store(!active.empty(),std::memory_order_release);}
void deactivate(){active.clear();present.store(false,std::memory_order_release);}
std::string replacement(const std::string& guest,const std::string& mode){
    if(!present.load(std::memory_order_acquire))return {};
    if(mode!="r"&&mode!="rb")return {};
    auto relative=guest;
    if(relative.starts_with("/vol/content/"))relative.erase(0,13);
    else if(relative.empty()||relative.front()=='/')return {};
    if(!archive::relative_path(relative))return {};
    auto key=lower(relative);auto it=active.find(key);if(it!=active.end())return it->second;

    auto slash=key.rfind('/');auto file=slash==std::string::npos?key:key.substr(slash+1);
    auto language=pack_language(file);
    if(!language.empty()&&(key=="pack/"+file||key.ends_with("/pack/"+file))){
        std::vector<std::string> names{file};
        for(auto region:{"us","eu","jp"}){auto alt=std::string("permanent_2d_")+region+language+".pack";if(alt!=file)names.push_back(alt);}
        for(const auto& name:names){
            if(auto j=active.find("common/pack/"+name);j!=active.end()&&("common/pack/"+name)!=key){
                static std::atomic<bool> logged{false};
                if(!logged.exchange(true))fprintf(stderr,"[mod-manager] %s is read from the content mod's %s\n",relative.c_str(),j->first.c_str());
                return j->second;
            }
        }
    }
    return {};
}
}
