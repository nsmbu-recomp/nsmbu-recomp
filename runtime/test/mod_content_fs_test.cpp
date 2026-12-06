
#include "core/env.h"
#include "core/runtime.h"
#include "save/savestate.h"
#include "mods/content.h"
#include "guest_addr.h"
#include <cassert>
#include <stdexcept>
#include <cstdarg>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#endif

namespace rtl_text { void language_pack_opened(const std::string&) {} }
namespace fs=std::filesystem;
namespace {std::map<std::string,PpcFunc>& functions(){static std::map<std::string,PpcFunc> f;return f;}constexpr uint32_t base=0x10000000;}
HleReg::HleReg(const char* lib,const char* name,PpcFunc fn){functions()[std::string(lib)+":"+name]=fn;}
bool g_trace_hle=false;
static std::vector<std::string> g_logs;
void log_msg(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    g_logs.emplace_back(buf);
}
namespace config {std::string game_dir,save_dir;}
namespace mem {
std::string read_cstr(uint32_t ea){return reinterpret_cast<const char*>(ptr(ea));}
void write_cstr(uint32_t ea,const std::string& s,uint32_t max){if(max){auto n=std::min<size_t>(max-1,s.size());memcpy(ptr(ea),s.data(),n);ptr(ea)[n]=0;}}
}
namespace threads {void block_begin(){}void block_end(){}}
namespace wwatch {void host_write_begin(uint32_t,uint32_t){}void host_write_end(uint32_t,uint32_t){}}
void fs_ss_save(ss::Writer&);void fs_ss_load(ss::Reader&);
int32_t call(const char* name,std::initializer_list<uint32_t> args){Cpu c{};size_t i=3;for(auto a:args)c.r[i++]=a;functions().at(name)(&c);return int32_t(c.r[3]);}
uint32_t open(const std::string& path,const std::string& mode="rb"){
 mem::write_cstr(base,path,1024);mem::write_cstr(base+1024,mode,32);
 assert(call("coreinit:FSOpenFile",{0,0,base,base+1024,base+1100,0})==0);return ld32(base+1100);
}
std::string read(uint32_t handle,uint32_t count){auto n=call("coreinit:FSReadFile",{0,0,base+8192,1,count,handle,0});assert(n>=0);return {reinterpret_cast<char*>(mem::ptr(base+8192)),size_t(n)};}
void close(uint32_t handle){assert(call("coreinit:FSCloseFile",{0,0,handle})==0);}
std::string text(const fs::path& p){std::ifstream in(p);return {std::istreambuf_iterator<char>(in),{}};}
std::string rules_error(const char* text){try{mods::content::parse_definition(text);}catch(const std::runtime_error& e){return e.what();}return {};}
std::string rules_error_manifest(const mods::content::Definition& def){try{mods::content::content_manifest_value("/mods/stage","!!","/mods/stage/x",def,"","");}catch(const std::runtime_error& e){return e.what();}return {};}
std::string rules_error_json(const char* text){try{mods::json::parse(text);}catch(const std::runtime_error& e){return e.what();}return {};}
int main(int argc,char** argv){
 assert(argc==2);bool on=std::string(argv[1])=="on";assert(on||std::string(argv[1])=="off");
 setenv(env::ODIN.name(),"1",1);unsetenv(env::ODIN_ONLY.name());g_logs.clear();
 assert(mods::content::known_pack("Permanent_3D.pack"));
 assert(mods::content::known_pack("permanent_2d_USEnglish.pack"));
 assert(mods::content::known_pack("SZS_Permanent0.pack"));
 assert(!mods::content::known_pack("other.pack"));
 assert(!mods::content::known_pack(""));
 assert(mods::content::pack_language("permanent_2d_USEnglish.pack")=="english");
 assert(mods::content::pack_language("permanent_2d_JPJapanese.pack")=="japanese");
 assert(mods::content::pack_language("permanent_2d_EUGerman.pack")=="german");
 assert(mods::content::pack_language("Permanent_3D.pack").empty());
 assert(mods::content::pack_language("").empty());
 assert(mods::content::slug("Hello World!")=="hello-world");
 assert(mods::content::slug("---A---")=="a");
 assert(mods::content::slug(std::string(60,'B'))==std::string(55,'b'));
 assert(mods::content::slug("").empty());
 assert(mods::content::is_semver("1.0.0"));
 assert(mods::content::is_semver("01.2.3"));
 assert(!mods::content::is_semver("1.0"));
 assert(!mods::content::is_semver("1.2.3.4"));
 assert(!mods::content::is_semver(""));
 assert(mods::content::id_ok("a_b-c.1"));
 assert(!mods::content::id_ok(".hidden"));
 assert(!mods::content::id_ok("Hello"));
 assert(!mods::content::id_ok(""));
 assert(mods::content::id_ok(std::string(64,'a')));
 assert(!mods::content::id_ok(std::string(65,'a')));
 assert(mods::content::under_ignored("/pack","/pack/meta/file"));
 assert(mods::content::under_ignored("/pack","/pack/META/a"));
 assert(!mods::content::under_ignored("/pack","/pack/content/file"));
 assert(!mods::content::under_ignored("/pack/meta","/pack/meta"));
 assert(mods::content::trim("  hello \t")=="hello");
 assert(mods::content::trim("\r\n").empty());
 assert(mods::content::trim("  a\nb  ")=="a\nb");
 assert(mods::content::unquote("  \"Hello\"  ")=="Hello");
 assert(mods::content::unquote("\" Hello \"")==" Hello ");
 assert(mods::content::unquote("Hello")=="Hello");
 assert(mods::content::unquote("\"")=="\"");
 assert(mods::content::lower("Hello")=="hello");
 assert(mods::content::lower("A_Z")=="a_z");
 assert(mods::content::lower("").empty());
 assert(mods::json::dump(mods::json::parse("{\"b\":1,\"a\":true}"))=="{\"a\":true,\"b\":1}");
 assert(mods::json::dump(mods::json::parse("[1,\"x\",null]"))=="[1,\"x\",null]");
 assert(mods::json::parse("\"\\n\"").string()=="\n");
 assert(rules_error_json("{\"a\":1,\"a\":2}")=="Duplicate key at byte 11");
 assert(mods::content::lower("already")=="already");
 assert(mods::content::under_ignored("/pack","/other/meta"));
 {
  mods::content::Definition def;
  def.version="2.0.1";
  auto manifest=mods::content::content_manifest_value("/mods/stage","good_id","/mods/stage/content/pack",def,"content/a","");
  assert(manifest["id"].string()=="good_id");
  assert(manifest["name"].string()=="good_id");
  assert(manifest["version"].string()=="2.0.1");
  assert(manifest["content_dir"].string()=="content/pack");
  assert(manifest["description"].string()=="Imported local content replacement. Requires restart. Model and archive compatibility must be checked in game. Loose files placed at: content/a.");
  def.name="Hello World";def.description="Note";def.version="beta";
  manifest=mods::content::content_manifest_value("/mods/stage","Hello World","/mods/other",def,"","meta");
  assert(manifest["id"].string()=="content.hello-world");
  assert(manifest["name"].string()=="Hello World");
  assert(manifest["version"].string()=="1.0.0");
  assert(manifest["content_dir"].string()=="../other");
  assert(manifest["description"].string()=="Note Cemu pack version beta. Not used: meta.");
  def={};def.name="!!";
  assert(rules_error_manifest(def)=="Missing mod name");
 }
 {
  auto rules=mods::content::parse_definition(std::string("# comment\n\n[Definition]\nname = \"Hello\"\ndescription = World\nversion = 1.2.3\ntitleids = ")+g_guest_build_title_id+"\n");
  assert(rules.name=="Hello");
  assert(rules.description=="World");
  assert(rules.version=="1.2.3");
  assert(rules.titleids==g_guest_build_title_id);
  assert(rules_error("")=="Only Definition metadata is supported in file-only Cemu packs");
  assert(rules_error("[Definition]\nname=A\n[Definition]\n")=="Multiple Cemu definitions");
  assert(rules_error("[Definition\nname=A\n")=="Malformed Cemu section");
  assert(rules_error("[Definition]\nname\n")=="Malformed Cemu rules assignment");
  assert(rules_error("[Definition]\ntitleids=0005000099999999\n")==std::string("Cemu pack does not target this version of the game (")+g_guest_build_name+", title "+g_guest_build_title_id+")");
 }
 if(!g_logs.empty())for(const auto& line:g_logs)std::fprintf(stderr,"%s\n",line.c_str());
 assert(g_logs.empty());
 unsetenv(env::ODIN.name());setenv(env::ODIN_ONLY.name(),"1",1);env::odin_only_fallback_count()=0;g_logs.clear();
 assert(mods::content::known_pack("First_SZS_Permanent.pack"));
 assert(!mods::content::known_pack("nope.pack"));
 assert(mods::content::pack_language("permanent_2d_EUItalian.pack")=="italian");
 assert(mods::content::pack_language("other.pack").empty());
 assert(mods::content::slug("Foo.Bar")=="foo-bar");
 assert(mods::content::slug("---")=="");
 assert(mods::content::is_semver("10.20.30"));
 assert(!mods::content::is_semver("1.2."));
 assert(mods::content::id_ok("content.hello"));
 assert(!mods::content::id_ok("a b"));
 assert(mods::content::under_ignored("/pack/content","/pack/content/Meta/x"));
 assert(!mods::content::under_ignored("/pack","/pack/metadata"));
 assert(mods::content::trim(" \tName\r")=="Name");
 assert(mods::content::unquote("\"ab\"")=="ab");
 assert(mods::content::unquote("\"Hello")=="\"Hello");
 assert(mods::content::lower("META")=="meta");
 assert(mods::json::parse("{\"z\":1}").get("z").number==1);
 assert(rules_error_json("")=="Unexpected end at byte 0");
 {
  mods::content::Definition def;def.name="Dir Name";
  auto manifest=mods::content::content_manifest_value("/mods/stage","dir/file.txt","/mods/stage",def,"","");
  assert(manifest["name"].string()=="Dir Name");
  assert(manifest["id"].string()=="content.dir-name");
  assert(manifest["content_dir"].string()==".");
 }
 {
  auto rules=mods::content::parse_definition("[Definition]\nname=\" Hello \"\n");
  assert(rules.name==" Hello ");
  assert(rules_error("name=A\n[Definition]\n")=="Only Definition metadata is supported in file-only Cemu packs");
 }
#if NSMBU_HAS_ODIN
 assert(!g_logs.empty());
 for(const auto& line:g_logs)assert(line.compare(0,12,"[odin] ONLY ")==0);
 assert(env::odin_only_fallback_count()==0);
#else
 assert(g_logs.empty());
#endif
 unsetenv(env::ODIN_ONLY.name());
 auto address=mem::ptr(base);constexpr size_t memory_size=65536;
#ifdef _WIN32
 auto memory=VirtualAlloc(address,memory_size,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
#else
 auto memory=mmap(address,memory_size,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
#endif
 assert(memory==address);
 auto root=fs::temp_directory_path()/("nsmbu-fs-content-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 config::game_dir=(root/"game").string();config::save_dir=(root/"save").string();
 auto original=root/"game"/"content"/"Common"/"model.bin",replacement=root/"mod"/"Common"/"model.bin";
 fs::create_directories(original.parent_path());fs::create_directories(replacement.parent_path());fs::create_directories(root/"game"/"code");fs::create_directories(root/"game"/"meta");fs::create_directories(root/"save"/"user");
 std::ofstream(original)<<"original";std::ofstream(replacement)<<"replacement bytes";
 std::ofstream(original.parent_path()/"other.bin")<<"fallback";std::ofstream(root/"game"/"code"/"model.bin")<<"code";std::ofstream(root/"game"/"meta"/"model.bin")<<"meta";std::ofstream(root/"save"/"user"/"model.bin")<<"save";
 if(on)mods::content::activate(mods::content::index(root/"mod"));
 auto expected=on?"replacement bytes":"original";
 auto h=open("/vol/content/common/MODEL.bin");assert(read(h,64)==expected);close(h);
 h=open("Common/model.bin");assert(read(h,64)==expected);close(h);
 h=open("/vol/content/Common/other.bin");assert(read(h,64)=="fallback");close(h);
 for(auto volume:{"code","meta"}){h=open(std::string("/vol/")+volume+"/model.bin");assert(read(h,64)==volume);close(h);}
 h=open("/vol/save/user/model.bin");assert(read(h,64)=="save");close(h);

 mem::write_cstr(base,"/vol/content/Common/model.bin",1024);assert(call("coreinit:FSGetStat",{0,0,base,base+2048,0})==0);assert(ld32(base+2048+0x10)==strlen(expected));
 h=open("/vol/content/Common/model.bin");assert(call("coreinit:FSGetStatFile",{0,0,h,base+2048,0})==0);assert(ld32(base+2048+0x10)==strlen(expected));
 assert(read(h,3)==std::string(expected).substr(0,3));ss::Writer snapshot;fs_ss_save(snapshot);
 assert(read(h,64)==std::string(expected).substr(3));ss::Reader reader(snapshot.b.data(),snapshot.b.size());fs_ss_load(reader);assert(reader.ok&&reader.at_end());assert(read(h,64)==std::string(expected).substr(3));close(h);

 h=open("/vol/content/Common/model.bin","r+b");assert(read(h,3)=="ori");ss::Writer update;fs_ss_save(update);ss::Reader resume(update.b.data(),update.b.size());fs_ss_load(resume);assert(read(h,64)=="ginal");close(h);
 h=open("/vol/save/user/model.bin","wb");memcpy(mem::ptr(base+8192),"safe",4);assert(call("coreinit:FSWriteFile",{0,0,base+8192,1,4,h,0})==4);close(h);assert(text(root/"save"/"user"/"model.bin")=="safe");

 mem::write_cstr(base,"/vol/content/Common",1024);assert(call("coreinit:FSOpenDir",{0,0,base,base+1100,0})==0);auto dir=ld32(base+1100);bool found=false;
 while(call("coreinit:FSReadDir",{0,0,dir,base+2048,0})==0){if(mem::read_cstr(base+2048+0x64)=="model.bin"){found=true;assert(ld32(base+2048+0x10)==strlen(expected));}}
 assert(found);assert(call("coreinit:FSCloseDir",{0,0,dir})==0);
 assert(text(original)=="original"&&text(replacement)=="replacement bytes");fs::remove_all(root);
#ifdef _WIN32
 VirtualFree(memory,0,MEM_RELEASE);
#else
 munmap(memory,memory_size);
#endif
 std::cout<<"Guest FS "<<(on?"enabled":"disabled")<<": open/read/stat/enumerate/write/savestate passed\n";
}
