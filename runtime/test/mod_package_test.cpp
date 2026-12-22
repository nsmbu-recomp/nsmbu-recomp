#include "mods/packages.h"
#include "mods/content.h"
#include "mods/course_names.h"
#include <cassert>
#include <cstdlib>
#include <string>

namespace {
void env(const char* key, const char* value) {
#ifdef _WIN32
    _putenv_s(key, value ? value : "");
#else
    if (value) setenv(key,value,1); else unsetenv(key);
#endif
}
}
#include "mods/cemu_pack.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <chrono>
#include <thread>
namespace {
mods::packages::View view(const std::string& id) {for(auto v:mods::packages::list())if(v.id==id)return v;return {};}
}
int main(int argc, char** argv) {
    namespace fs=std::filesystem;
    using namespace mods::packages;
    if(argc==2&&std::string(argv[1])=="--launcher-mods"){
        auto root=fs::temp_directory_path()/("nsmbu-launcher-mods-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        auto storage=root/"storage";
        auto mods=root/"release"/"mods";
        auto write_pack=[&](const fs::path& pack, const char* id){
            fs::create_directories(pack);
            std::ofstream(pack/"rules.txt")<<"[Definition]\nname="+std::string(id)+"\ntitleIds=0005000010101d00\nversion=4\n[Preset]\nname=Normal\n$scale=1\n[TextureRedefine]\nwidth=1280\nheight=720\noverwriteWidth=1280\n";
            std::ofstream(pack/"manifest.json")<<"{\"format_version\":1,\"id\":\""<<id<<"\",\"name\":\""<<id<<"\",\"version\":\"1.0.0\",\"game_id\":\"nsmbu-usa\",\"kind\":\"cemu\",\"cemu_dir\":\"\"}";
            std::ofstream(pack/"mod.ini")<<"[Desc]\nTitle="<<id<<"\n";
        };
        write_pack(mods/"fan.pack","fan.pack");
        write_pack(mods/"quiet.pack","quiet.pack");
        write_pack(storage/"mods"/"hand.pack","hand.pack");
        write_pack(storage/"mods"/"off.pack","off.pack");
        std::ofstream(storage/"mods.json")<<R"({"format_version":1,"enabled":{"fan.pack":false,"off.pack":false}})";
        auto ini_path=(mods/"fan.pack"/"mod.ini").string();
        for(char& c:ini_path)if(c=='\\')c='/';
        std::ofstream(mods/"ModsDB.ini")<<"[Main]\nActiveModCount=\"1\"\nActiveMod0=\"rl_gb_1_0\"\n\n[Mods]\nrl_gb_1_0=\""<<ini_path<<"\"\n";
        env("NSMBU_NO_HOST_INPUT","1");
        env("NSMBU_MOD_MANAGER_DIR",storage.string().c_str());
        env("NSMBU_LAUNCHER_MODS",mods.string().c_str());
        initialize();
        assert(view("fan.pack").enabled);
        assert(!view("quiet.pack").enabled);
        assert(!view("hand.pack").enabled);
        assert(!view("off.pack").enabled);
        fs::remove_all(root);
        std::cout<<"Launcher mods folder and ModsDB.ini enable list passed\n";
        return 0;
    }
    if(argc==2&&(std::string(argv[1])=="--cemu-startup"||std::string(argv[1])=="--cemu-backend")){
        bool backend=std::string(argv[1])=="--cemu-backend";
        auto root=fs::temp_directory_path()/("nsmbu-cemu-startup-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        auto storage=root/"storage",pack=storage/"mods"/"cemu.test";fs::create_directories(pack);
        std::ofstream(pack/"manifest.json")<<R"({"format_version":1,"id":"cemu.test","name":"Test","version":"1.0.0","game_id":"nsmbu-usa","kind":"cemu","cemu_dir":""})";
        std::ofstream(pack/"rules.txt")<<"[Definition]\nname=Test\ntitleIds=0005000010101d00\nversion=4\n[Preset]\nname=Normal\n$scale=1\n[Preset]\nname=Double\n$scale=2\n[TextureRedefine]\nwidth=1280\nheight=720\noverwriteWidth=1280*$scale\n";
        std::ofstream(storage/"mods.json")<<R"({"format_version":1,"enabled":{"cemu.test":true},"config":{"cemu.test":{"preset-0":"Double"}}})";
        if(backend)std::ofstream(pack/"0000000000000001_0000000000000002_ps.txt")<<"#version 420\nvoid main(){}\n";
        env("NSMBU_NO_HOST_INPUT","1");env("NSMBU_MOD_MANAGER_DIR",storage.string().c_str());initialize();
        if(backend){
            for(const auto& view:list())if(view.id=="cemu.test")assert(!view.active&&!view.compatible&&view.enabled);
            std::string error;assert(enable("cemu.test",false,error));assert(remove("cemu.test",error));
            fs::remove_all(root);
            std::cout<<"Unavailable shader backend permits disabling shader packs\n";return 0;
        }
        uint32_t width=0,height=0;assert(mods::cemu::texture_extent(1280,720,0x80e,1,4,width,height)&&width==2560&&height==720);
        std::string error;assert(list().at(0).active&&!list().at(0).pending_restart);
        assert(configure("cemu.test","preset-0","Normal",error));assert(list().at(0).pending_restart);
        assert(mods::cemu::texture_extent(1280,720,0x80e,1,4,width,height)&&width==2560);
        assert(enable("cemu.test",false,error));frame(100);assert(list().at(0).active&&list().at(0).pending_restart);
        assert(!remove("cemu.test",error));assert(!install(pack.string(),error));fs::remove_all(root);
        std::cout<<"Cemu startup presets and restart-only immutable lifecycle passed\n";return 0;
    }
    assert(argc == 2);
    auto root=fs::path(argv[1])/std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    assert(!fs::exists(root));
    fs::create_directories(root);
    env("NSMBU_NO_HOST_INPUT","1");
    env("NSMBU_MOD_MANAGER_DIR",(root/"storage").string().c_str());
    fs::create_directories(root/"storage");
    std::ofstream(root/"storage"/"profiles.json")<<R"({"format_version":1,"active":"Default","profiles":{"Default":{"enabled":{},"config":{},"builtins":{"direct-camera":true},"builtin_options":{"direct-camera.speed":1.5}}}})";
    auto migrate=root/"storage"/"mods"/"content.migrate";fs::create_directories(migrate/"content"/"Common");
    std::ofstream(migrate/"content"/"Common"/"m.bin")<<"m";
    std::ofstream(migrate/"manifest.json")<<R"({"format_version":1,"id":"content.migrate","name":"Migrate","version":"1.0.0","game_id":"nsmbu-usa","kind":"content","content_dir":"content"})";
    initialize();
    std::string error;
    {auto v=view("content.migrate");assert(v.compatible&&v.kind=="content"&&!v.restart_required);
        std::ifstream mf(migrate/"manifest.json");std::string text{std::istreambuf_iterator<char>(mf),{}};
        assert(text.find("\"kind\":\"content\"")!=std::string::npos);}
    assert(enable("content.migrate",true,error));assert(view("content.migrate").active&&!view("content.migrate").pending_restart);
    assert(!mods::content::replacement("Common/m.bin").empty());
    assert(enable("content.migrate",false,error));assert(mods::content::replacement("Common/m.bin").empty());
    assert(remove("content.migrate",error));
    auto cemu_package=[&](const char* id, const char* extra) {
        auto path=root/id;fs::create_directories(path);
        std::ofstream(path/"rules.txt")<<("[Definition]\nname="+std::string(id)+"\ntitleIds=0005000010101d00\nversion=4\n[Preset]\nname=Normal\n$scale=1\n[Preset]\nname=Double\n$scale=2\n[TextureRedefine]\nwidth=1280\nheight=720\noverwriteWidth=1280*$scale\n");
        std::ofstream(path/"manifest.json") << "{\"format_version\":1,\"id\":\"" << id
          << "\",\"name\":\"" << id << "\",\"version\":\"1.0.0\",\"game_id\":\"nsmbu-usa\","
          << "\"kind\":\"cemu\",\"cemu_dir\":\"\"" << extra << "}";
        return path.string();
    };
    auto rejected=root/"rejected";fs::create_directories(rejected);
    std::ofstream(rejected/"rules.txt")<<"[Definition]\nname=Rejected\ntitleIds=0005000010101d00\nversion=4\n[TextureRedefine]\nwidth=1280\nheight=720\noverwriteWidth=1280\n";
    std::ofstream(rejected/"manifest.json")<<R"({"format_version":1,"id":"rejected","name":"Rejected","version":"1.0.0","game_id":"nsmbu-usa","kind":"cemu","cemu_dir":"","dependencies":[{"id":"builtin:direct-camera"}]})";
    assert(!install(rejected.string(),error));
    assert(error.find("Unknown built-in mod: builtin:direct-camera")!=std::string::npos);
    for(const auto& [kind,message]:std::initializer_list<std::pair<const char*,const char*>>{
            {"native","Native mods are not supported"},
            {"guest","Guest mods are not supported"},
            {"settings","Settings mods are not supported"},
            {"lua","Unsupported mod kind"}}){
        auto rejected_kind=root/(std::string("rejected-")+kind);fs::create_directories(rejected_kind);
        std::ofstream(rejected_kind/"manifest.json")<<"{\"format_version\":1,\"id\":\"rejected-"<<kind<<"\",\"name\":\"Rejected\",\"version\":\"1.0.0\",\"game_id\":\"nsmbu-usa\",\"kind\":\""<<kind<<"\"}";
        assert(!install(rejected_kind.string(),error));
        assert(error.find(message)!=std::string::npos);
    }
    assert(install(cemu_package("climb-preset",""),error));
    assert(list().size()==1 && list()[0].id=="climb-preset");
    assert(list()[0].kind=="cemu" && list()[0].restart_required);
    assert(enable("climb-preset",true,error));frame(1);
    assert(view("climb-preset").enabled && !view("climb-preset").active && view("climb-preset").pending_restart);
    {
        assert(fs::exists(root/"storage"/"mods.json"));
        assert(!fs::exists(root/"storage"/"profiles.json"));
        std::ifstream saved(root/"storage"/"mods.json");
        std::string text{std::istreambuf_iterator<char>(saved),{}};
        assert(text.find("builtins")==std::string::npos);
        assert(text.find("builtin_options")==std::string::npos);
        assert(text.find("\"profiles\"")==std::string::npos);
        assert(text.find("\"active\"")==std::string::npos);
        assert(text.find("\n  \"enabled\"")!=std::string::npos);
    }
    assert(!remove("climb-preset",error));
    assert(enable("climb-preset",false,error));frame(2);assert(!view("climb-preset").enabled);
    assert(enable("climb-preset",true,error));frame(20);assert(view("climb-preset").enabled);
    assert(install(cemu_package("missing-dep",",\"dependencies\":[{\"id\":\"absent\"}]"),error));
    assert(!enable("missing-dep",true,error));
    assert(remove("missing-dep",error));
    assert(install(cemu_package("cycle-a",",\"dependencies\":[{\"id\":\"cycle-b\"}]"),error));
    assert(install(cemu_package("cycle-b",",\"dependencies\":[{\"id\":\"cycle-a\"}]"),error));
    assert(!enable("cycle-a",true,error));assert(error.find("cycle")!=std::string::npos);
    assert(remove("cycle-a",error));assert(remove("cycle-b",error));
    assert(install(cemu_package("conflicting",",\"conflicts\":[\"climb-preset\"]"),error));
    assert(!enable("conflicting",true,error));assert(remove("conflicting",error));
    assert(install(cemu_package("typed",""),error));
    assert(configure("typed","preset-0","Double",error));assert(!configure("typed","preset-0","Unknown",error));
    assert(install((root/"typed").string(),error));assert(remove("typed",error));
    auto bad=root/"bad.nsmbumod";std::ofstream(bad)<<"not a package";assert(!install(bad.string(),error));
    assert(enable("climb-preset",false,error));frame(30);assert(remove("climb-preset",error));
    auto plain=root/"plain";fs::create_directories(plain/"content"/"Common");
    std::ofstream(plain/"content"/"Common"/"a.bin")<<"x";
    std::ofstream(plain/"manifest.json")<<R"({"format_version":2,"id":"plain","name":"Plain","version":"1.0.0","game_id":"nsmbu-usa","kind":"lua","content_dir":"content"})";
    assert(!install(plain.string(),error));
    assert(error.find("Unsupported mod kind")!=std::string::npos);
    assert(list().empty());
    auto graphics=root/"CemuResolution";fs::create_directories(graphics);
    std::ofstream(graphics/"rules.txt")<<"[Definition]\nname=Resolution\ntitleIds=0005000010101d00\nversion=4\n[Preset]\nname=Normal\n$scale=1\n[Preset]\nname=Double\n$scale=2\n[TextureRedefine]\nwidth=1280\nheight=720\noverwriteWidth=1280*$scale\noverwriteHeight=720*$scale\n";
    assert(install(graphics.string(),error));auto graphicsView=list().at(0);
    assert(graphicsView.kind=="cemu"&&graphicsView.restart_required&&graphicsView.options.size()==1);
    assert(configure(graphicsView.id,"preset-0","Double",error));
    assert(!configure(graphicsView.id,"preset-0","Unknown",error));
    assert(enable(graphicsView.id,true,error));frame(45);
    assert(!list().at(0).active&&list().at(0).pending_restart);
    assert(enable(graphicsView.id,false,error));assert(remove(graphicsView.id,error));
    std::ofstream(graphics/"0000000000000001_0000000000000002_ps.txt")<<"#version 420\nvoid main(){}\n";
    assert(install(graphics.string(),error));assert(!list().at(0).compatible);
    assert(!enable(list().at(0).id,true,error));assert(remove(list().at(0).id,error));
    auto legacy=root/"LegacyModel";fs::create_directories(legacy/"content"/"Object");
    std::ofstream(legacy/"content"/"Object"/"test.arc")<<"synthetic model archive";
    assert(install(legacy.string(),error));
    assert(list().back().kind=="content"&&!list().back().restart_required);
    assert(enable(list().back().id,false,error));assert(remove(list().back().id,error));
    auto loose=root/"permanent_3d.pack";std::ofstream(loose)<<"SARCsynthetic-fixture";
    assert(install(loose.string(),error));
    assert(list().back().kind=="content");
    assert(enable(list().back().id,false,error));assert(remove(list().back().id,error));
    auto game=root/"game";fs::create_directories(game/"content"/"Common"/"Layout");
    std::ofstream(game/"content"/"Common"/"Layout"/"Title_00.szs")<<"original";
    mods::content::set_game_root(game);
    auto translation=root/"FanTranslation";fs::create_directories(translation);
    std::ofstream(translation/"permanent_2d_EuEnglish.pack")<<"SARCsynthetic translation";
    assert(install(translation.string(),error));
    assert(list().back().kind=="content");
    assert(enable(list().back().id,false,error));assert(remove(list().back().id,error));
    mods::content::set_game_root({});
    auto invalid=root/"CodeMod";fs::create_directories(invalid/"content");std::ofstream(invalid/"content"/"dummy")<<"fixture";std::ofstream(invalid/"patches.txt")<<"code";
    assert(!install(invalid.string(),error));
    assert(error.find("unsupported code patches or shaders")!=std::string::npos);

    auto cloudy=root/"storage"/"mods"/"Cloudy Level Pack";
    fs::create_directories(cloudy/"content"/"Common"/"Course");
    std::ofstream(cloudy/"content"/"Common"/"Course"/"1-1.szs")<<"level";
    std::ofstream(cloudy/"rules.txt")<<"[Definition]\nname = Cloudy Level Pack\ntitleIds = 0005000010101C00,0005000010101D00\ndescription = Test level pack\nversion = 6\n";
    assert(refresh(error));
    {auto v=view("content.cloudy-level-pack");assert(v.compatible&&v.kind=="content"&&v.name=="Cloudy Level Pack");
        assert(!v.files.empty());}
    assert(enable("content.cloudy-level-pack",true,error));
    assert(refresh(error));
    {auto v=view("content.cloudy-level-pack");assert(v.enabled&&v.active);}
    assert(enable("content.cloudy-level-pack",false,error));
    fs::remove_all(cloudy);
    assert(refresh(error));

    auto game_packs=root/"game-packs";
    fs::create_directories(game_packs/"content"/"Common"/"course_res_pack");
    std::ofstream(game_packs/"content"/"Common"/"course_res_pack"/"1-1.szs")<<"Yaz0stock-1-1";
    std::ofstream(game_packs/"content"/"Common"/"course_res_pack"/"1-2.szs")<<"Yaz0stock-1-2";
    mods::content::set_game_root(game_packs);
    std::ofstream(game_packs/"content"/"Common"/"course_res_pack"/"1-25.szs")<<"Yaz0stock-1-25";
    std::ofstream(game_packs/"content"/"Common"/"course_res_pack"/"1-39.szs")<<"Yaz0stock-1-39";
    std::ofstream(game_packs/"content"/"Common"/"course_res_pack"/"11-1.szs")<<"Yaz0stock-11-1";
    std::ofstream(game_packs/"content"/"Common"/"course_res_pack"/"12-1.szs")<<"Yaz0stock-12-1";
    auto packs=list_course_packs();
    assert(packs.size()==6&&packs[0].token=="1-1"&&packs[0].name.find("Acorn Plains Way")!=std::string::npos);
    assert(course_english_name("2-3")=="Fire Snake Cavern");
    assert(course_english_name("1-25")=="Acorn Plains Toad House");
    assert(course_english_name("1-39")=="Title Screen");
    assert(course_english_name("11-1")=="Coin Courses-1");
    assert(course_english_name("12-1")=="The Boo Ballet");
    assert(course_english_name("18-8")=="Piranha Plant Hideaway");
    bool named_house=false,named_title=false,named_coin=false,named_challenge=false;
    for(const auto& pack:packs){
        if(pack.token=="1-25"&&pack.name.find("Acorn Plains Toad House")!=std::string::npos)named_house=true;
        if(pack.token=="1-39"&&pack.name.find("Title Screen")!=std::string::npos)named_title=true;
        if(pack.token=="11-1"&&pack.name.find("Coin Courses-1")!=std::string::npos)named_coin=true;
        if(pack.token=="12-1"&&pack.name.find("The Boo Ballet")!=std::string::npos)named_challenge=true;
    }
    assert(named_house&&named_title&&named_coin&&named_challenge);
    std::string created;
    assert(!create_level_mod("",error,&created));
    assert(!create_level_mod("Bad","","1.2","",error,&created));
    assert(create_level_mod("World 1","Ann","1.2.3","A world pack",error,&created));
    assert(created=="world-1");
    assert(fs::is_directory(root/"storage"/"mods"/"world-1"/"content"/"Common"/"course_res_pack"));
    {auto v=view("world-1");assert(v.kind=="content"&&v.enabled&&v.active&&!v.restart_required);
        assert(v.files.empty());assert(!v.watch_levels);
        assert(v.name=="World 1"&&v.author=="Ann"&&v.version=="1.2.3"&&v.description=="A world pack");}
    {
        std::ifstream in(root/"storage"/"mods"/"world-1"/"manifest.json");
        std::string text((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        assert(text.find("\"author\": \"Ann\"")!=std::string::npos);
        assert(text.find("\"description\": \"A world pack\"")!=std::string::npos);
        assert(text.find("\"version\": \"1.2.3\"")!=std::string::npos);
    }
    assert(!update_level_mod("world-1","","Ann","1.2.3","A world pack",error));
    assert(!update_level_mod("world-1","World 1","Ann","1.2","A world pack",error));
    assert(!update_level_mod("missing","World 1","Ann","1.2.3","A world pack",error));
    assert(update_level_mod("world-1","World One","Bea","2.0.0","Updated pack",error));
    {auto v=view("world-1");
        assert(v.id=="world-1"&&v.name=="World One"&&v.author=="Bea"&&v.version=="2.0.0"&&v.description=="Updated pack");}
    {
        std::ifstream in(root/"storage"/"mods"/"world-1"/"manifest.json");
        std::string text((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        assert(text.find("\"id\": \"world-1\"")!=std::string::npos);
        assert(text.find("\"name\": \"World One\"")!=std::string::npos);
        assert(text.find("\"author\": \"Bea\"")!=std::string::npos);
        assert(text.find("\"description\": \"Updated pack\"")!=std::string::npos);
        assert(text.find("\"version\": \"2.0.0\"")!=std::string::npos);
        assert(fs::is_directory(root/"storage"/"mods"/"world-1"));
        assert(!fs::exists(root/"storage"/"mods"/"world-one"));
    }
    assert(update_level_mod("world-1","World One","","2.0.0","",error));
    {auto v=view("world-1");assert(v.author.empty()&&v.description.empty()&&v.id=="world-1");}
    {
        std::ifstream in(root/"storage"/"mods"/"world-1"/"manifest.json");
        std::string text((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        assert(text.find("\"author\"")==std::string::npos);
        assert(text.find("\"description\"")==std::string::npos);
    }
    assert(add_level_mod("world-1","1-1",error));
    assert(fs::is_regular_file(root/"storage"/"mods"/"world-1"/"content"/"Common"/"course_res_pack"/"1-1.szs"));
    {auto v=view("world-1");
        bool listed=false;for(const auto& file:v.files)if(file.guest=="common/course_res_pack/1-1.szs")listed=true;
        assert(listed);assert(!v.watch_levels);
        auto levels=level_files(v);
        assert(levels.size()==1);
        assert(levels[0].token=="1-1");
        assert(levels[0].label.find("1-1")==0);
        assert(levels[0].host.find("1-1.szs")!=std::string::npos);
        assert(!levels[0].watch);}
    auto mapped=mods::content::replacement("/vol/content/Common/course_res_pack/1-1.szs");
    assert(mapped.find("world-1")!=std::string::npos);
    {
        auto pack_path=root/"storage"/"mods"/"world-1"/"content"/"Common"/"course_res_pack"/"1-1.szs";
        std::string pending;
        frame(0);
        std::ofstream(pack_path,std::ios::app)<<"x";
        fs::last_write_time(pack_path,fs::last_write_time(pack_path)+std::chrono::seconds(1));
        frame(0);
        assert(!take_level_reload(pending));
        assert(set_level_watch("world-1",true,error));
        assert(view("world-1").watch_levels);
        assert(level_files(view("world-1"))[0].watch);
        std::ofstream(pack_path,std::ios::app)<<"y";
        fs::last_write_time(pack_path,fs::last_write_time(pack_path)+std::chrono::seconds(1));
        frame(0);
        assert(!take_level_reload(pending));
        std::this_thread::sleep_for(std::chrono::milliseconds(350));
        frame(0);
        assert(take_level_reload(pending)&&pending=="1-1");
        request_level_open("1-2");
        assert(take_level_open(pending)&&pending=="1-2");
        assert(!take_level_open(pending));
        request_level_reload("1-1");
        request_level_open("1-2");
        assert(!take_level_reload(pending));
        assert(take_level_open(pending)&&pending=="1-2");
        request_level_reload("1-1");
        request_level_hard_reload("1-1");
        assert(!take_level_reload(pending));
        assert(take_level_hard_reload(pending)&&pending=="1-1");
        request_level_hard_reload("1-1");
        request_level_open("1-2");
        assert(!take_level_hard_reload(pending));
        assert(take_level_open(pending)&&pending=="1-2");
        assert(set_level_watch("world-1",false,error));
        assert(!view("world-1").watch_levels);
    }
    assert(add_level_mod("world-1","1-2",error));
    assert(fs::is_regular_file(root/"storage"/"mods"/"world-1"/"content"/"Common"/"course_res_pack"/"1-1.szs"));
    assert(fs::is_regular_file(root/"storage"/"mods"/"world-1"/"content"/"Common"/"course_res_pack"/"1-2.szs"));
    assert(update_level_mod("world-1","World Pack","Cara","2.1.0","Kept levels",error));
    assert(view("world-1").id=="world-1"&&view("world-1").name=="World Pack");
    assert(fs::is_regular_file(root/"storage"/"mods"/"world-1"/"content"/"Common"/"course_res_pack"/"1-1.szs"));
    assert(fs::is_regular_file(root/"storage"/"mods"/"world-1"/"content"/"Common"/"course_res_pack"/"1-2.szs"));
    {auto v=view("world-1");
        bool one=false,two=false;
        for(const auto& file:v.files){
            if(file.guest=="common/course_res_pack/1-1.szs")one=true;
            if(file.guest=="common/course_res_pack/1-2.szs")two=true;
        }
        assert(one&&two);}
    mapped=mods::content::replacement("/vol/content/Common/course_res_pack/1-2.szs");
    assert(mapped.find("world-1")!=std::string::npos);
    assert(!add_level_mod("world-1","1-2",error));
    assert(error.find("already has")!=std::string::npos);
    assert(create_level_mod("Again",error,&created));
    assert(created=="again");
    assert(!add_level_mod("again","1-1",error));
    assert(error.find("World Pack")!=std::string::npos||error.find("already replaces")!=std::string::npos);
    assert(enable("world-1",false,error));
    assert(add_level_mod("again","1-1",error));
    assert(create_level_mod("Second",error,&created));
    assert(created=="second");
    mods::content::set_game_root({});

    auto large_dir=root/"LargeFile";fs::create_directories(large_dir/"content");
    auto large=large_dir/"content"/"big.bin";
    {std::ofstream(large)<<"x";}
    fs::resize_file(large,129ull*1024*1024);
    auto indexed=mods::content::index(large_dir/"content");
    assert(indexed.size()==1);
    fs::remove_all(large_dir);

    std::cout << "Package install, dependencies, and cemu lifecycle passed\n";
}
