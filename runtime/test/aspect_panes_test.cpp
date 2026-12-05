#include "gfx/aspect.h"
#include "gfx/aspect_panes.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
using namespace aspect::panes;
static std::vector<std::string> g_logs;
void log_msg(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    g_logs.emplace_back(buf);
    std::fprintf(stderr, "%s\n", buf);
}
static void put_env(const char* name, const char* value) { setenv(name, value, 1); }
static void clear_env(const char* name) { unsetenv(name); }
static void check(bool ok) { if (!ok) { std::fprintf(stderr,"pane policy check failed\n"); std::exit(1); } }
struct Pane { const char* name; float x,y,w,h; std::vector<Pane> children; };
static Transform apply(const Pane& p, float kx, float ky) {
    Role role=fill(p.name,p.children.empty(),p.x,p.y,p.w,p.h)?Role::Fill:Role::Content;
    return transform(role,p.x,p.y,1,1,kx,ky);
}
int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());
    Pane tree{"RootPane",0,0,1280,720,{
        {"P_BG_00",0,0,1280,720,{}},
        {"PF_PauseTV_00",0,0,1280,720,{}},
        {"W_Base_00",640,0,2480,700,{{"W_ItemBase_00",347,-92,478,414,{}}}},
        {"P_ItemMask_00",0,0,1290,730,{}},
        {"B_Slide_00",0,0,1280,720,{}}
    }};
    for(float a : {16.f/9,64.f/27,32.f/9,16.f/10,4.f/3}) {
        float kx=std::max(1.f,a/(16.f/9)),ky=std::max(1.f,(16.f/9)/a);
        check(apply(tree,kx,ky).sx==1);
        for(int i=0;i<2;i++) {auto t=apply(tree.children[i],kx,ky);check(t.sx==kx && t.sy==ky);}
        for(int i=2;i<5;i++) {auto t=apply(tree.children[i],kx,ky);check(t.sx==1 && t.sy==1 && t.x==tree.children[i].x);}
        auto map=transform(Role::Content,224,-26,1,1,kx,ky);check(map.x==224 && map.y==-26);
        auto box=apply(tree.children[2].children[0],kx,ky);check(box.x==347 && box.y==-92);
        auto cursor=transform(Role::Content,347,-92,1,1,kx,ky);check(cursor.x==box.x && cursor.y==box.y);
        auto hud=transform(Role::Hud,-601,338,1,1,kx,ky);check(hud.x==-601-640*(kx-1) && hud.y==338+360*(ky-1));
        auto world=transform(Role::Projected,200,100,1,1,kx,ky);check(world.x==200*kx && world.y==100*ky);

        for (uint32_t scale : {1u,2u,3u}) {
            uint32_t w=uint32_t(std::lround(1280*scale*kx)),h=uint32_t(std::lround(720*scale*ky));
            uint32_t x=0,y=0,ex=w,ey=h;clip(w,h,kx,ky,x,y,ex,ey);
            check(ex-x<=1280*scale && ey-y<=720*scale && ex-x>=1280*scale-1 && ey-y>=720*scale-1);
            if (a != 64.f/27) check(ex-x==1280*scale && ey-y==720*scale);
            uint32_t ox=x,oy=y;clip(w,h,kx,ky,x,y,ex,ey);check(x==ox&&y==oy);
        }
    }
    check(parked_hud(700,0) && parked_hud(0,400) && !parked_hud(640,360));
    check(!projected_root_name("W_Cursor_00") && !projected_root_name("N_FloorCenter_00") && projected_root_name("N_EnemyHP_00"));
    check(edge_anchor("N_L_00") && edge_anchor("N_R_00") && edge_anchor("P_ArrowL_00") && edge_anchor("N_Coin_00"));
    check(!edge_anchor("N_Arrow_00") && !edge_anchor("W_Frame_00") && !edge_anchor("T_100_00") && !edge_anchor("N_Btn_00"));
    float custom = 0;
    check(aspect::mode_from_text("21:9", custom) == aspect::k21x9);
    check(aspect::mode_from_text("window", custom) == aspect::kWindow);
    check(aspect::mode_from_text("2.5", custom) == aspect::kCustom && std::fabs(custom - 2.5f) < 1e-4f);
    char token[32];
    aspect::text_from_mode(aspect::k21x9, 0, token, sizeof token);
    check(!strcmp(token, "21:9"));
    aspect::text_from_mode(aspect::kCustom, custom, token, sizeof token);
    float again = 0;
    check(aspect::mode_from_text(token, again) == aspect::kCustom && std::fabs(again - custom) < 1e-4f);
    float wide = (64.f / 27.f) / (16.f / 9.f);
    auto left = transform(Role::Hud, -600, 0, 1, 1, wide, 1);
    check(left.x == -600 - 640 * (wide - 1) && left.y == 0);
    auto stay = transform(Role::Content, -600, 0, 1, 1, wide, 1);
    check(stay.x == -600 && stay.y == 0);
    auto arrow = transform(Role::Hud, -550, 0, 1, 1, wide, 1);
    check(arrow.x == -550 - 640 * (wide - 1));
    auto child = transform(Role::Content, 0, 299, 1, 1, wide, 1);
    check(child.x == 0 && child.y == 299);
    check(!fill("P_BG_00",false,0,0,1280,720));
    check(!fill("P_BG_00",true,1280,0,1280,720));
    check(!fill("P_BG_00",true,0,0,300,200));
    uint32_t x=0,y=0,ex=1280,ey=720;clip(1280,720,1,1,x,y,ex,ey);check(x==0&&y==0&&ex==1280&&ey==720);

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    check(fill("P_BG_00", true, 0, 0, 1280, 720));
    check(!fill("P_BG_00", false, 0, 0, 1280, 720));
    check(!fill("P_BG_00", true, 1280, 0, 1280, 720));
    check(!fill("P_BG_00", true, 0, 0, 300, 200));
    check(fill("PF_PauseTV_00", true, 0, 0, 1280, 720));
    check(!fill("N_Arrow_00", true, 0, 0, 1280, 720));
    const float shadow_wide = (64.f / 27.f) / (16.f / 9.f);
    auto shadow_hud = transform(Role::Hud, -601, 338, 1, 1, shadow_wide, 1);
    check(shadow_hud.x == -601 - 640 * (shadow_wide - 1) && shadow_hud.y == 338);
    auto shadow_world = transform(Role::Projected, 200, 100, 1, 1, shadow_wide, 1);
    check(shadow_world.x == 200 * shadow_wide && shadow_world.y == 100);
    auto fill_role = transform(Role::Fill, 0, 0, 1, 1, shadow_wide, 2);
    check(fill_role.sx == shadow_wide && fill_role.sy == 2);
    auto shadow_stay = transform(Role::Content, -600, 0, 1, 1, shadow_wide, 1);
    check(shadow_stay.x == -600 && shadow_stay.y == 0);
    {
        uint32_t cx = 0, cy = 0, cex = 1280, cey = 720;
        clip(1280, 720, 1, 1, cx, cy, cex, cey);
        check(cx == 0 && cy == 0 && cex == 1280 && cey == 720);
        uint32_t cw = uint32_t(std::lround(1280 * shadow_wide));
        uint32_t ch = 720;
        cx = 0;
        cy = 0;
        cex = cw;
        cey = ch;
        clip(cw, ch, shadow_wide, 1, cx, cy, cex, cey);
        check(cex - cx <= 1280 && cey - cy <= 720 && cex - cx >= 1279 && cey - cy == 720);
    }
    check(parked_hud(700, 0) && parked_hud(0, 400) && !parked_hud(640, 360));
    check(parked_hud(-700, 0) && !parked_hud(672, 392));
    check(!projected_root_name("W_Cursor_00") && !projected_root_name("N_FloorCenter_00"));
    check(projected_root_name("N_EnemyHP_00") && projected_root_name("T_CommandA_00") &&
          projected_root_name("P_SetSeatASpecial_00"));
    check(edge_anchor("N_L_00") && edge_anchor("N_R_00") && edge_anchor("P_ArrowL_00") && edge_anchor("N_Coin_00"));
    check(!edge_anchor("N_Arrow_00") && !edge_anchor("W_Frame_00") && !edge_anchor("T_100_00") && !edge_anchor("N_Btn_00"));
    float mode_custom = 0;
    check(aspect::mode_from_text("21:9", mode_custom) == aspect::k21x9);
    check(aspect::mode_from_text("window", mode_custom) == aspect::kWindow);
    check(aspect::mode_from_text("match", mode_custom) == aspect::kWindow);
    check(aspect::mode_from_text("16:10", mode_custom) == aspect::k16x10);
    check(aspect::mode_from_text("2.5", mode_custom) == aspect::kCustom && std::fabs(mode_custom - 2.5f) < 1e-4f);
    check(aspect::mode_from_text("4:3", mode_custom) == aspect::kCustom && std::fabs(mode_custom - 4.f / 3.f) < 1e-4f);
    check(aspect::mode_from_text("", mode_custom) == aspect::kOriginal);
    check(aspect::mode_from_text(nullptr, mode_custom) == aspect::kOriginal);
    char mode_token[32];
    aspect::text_from_mode(aspect::k21x9, 0, mode_token, sizeof mode_token);
    check(!std::strcmp(mode_token, "21:9"));
    aspect::text_from_mode(aspect::kWindow, 0, mode_token, sizeof mode_token);
    check(!std::strcmp(mode_token, "window"));
    aspect::text_from_mode(aspect::kCustom, 2.5f, mode_token, sizeof mode_token);
    float mode_again = 0;
    check(aspect::mode_from_text(mode_token, mode_again) == aspect::kCustom && std::fabs(mode_again - 2.5f) < 1e-4f);
    aspect::text_from_mode(-1, 0, mode_token, sizeof mode_token);
    check(!std::strcmp(mode_token, "16:9"));
    check(g_logs.empty());
    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    check(fill("P_BG_00", true, 0, 0, 1280, 720));
#if NSMBU_HAS_ODIN
    check(!g_logs.empty());
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0);
    check(env::odin_only_fallback_count() == 0);
#else
    check(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        const float wide = (64.f / 27.f) / (16.f / 9.f);
        auto hud = transform(Role::Hud, -601, 338, 1, 1, wide, 1);
        check(hud.x == -601 - 640 * (wide - 1) && hud.y == 338);
    }
#if NSMBU_HAS_ODIN
    check(!g_logs.empty());
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0);
    check(env::odin_only_fallback_count() == 0);
#else
    check(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        const float wide = (64.f / 27.f) / (16.f / 9.f);
        uint32_t cw = uint32_t(std::lround(1280 * wide));
        uint32_t cx = 0, cy = 0, cex = cw, cey = 720;
        clip(cw, 720, wide, 1, cx, cy, cex, cey);
        check(cex - cx <= 1280 && cex - cx >= 1279);
    }
#if NSMBU_HAS_ODIN
    check(!g_logs.empty());
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0);
    check(env::odin_only_fallback_count() == 0);
#else
    check(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    check(parked_hud(700, 0));
#if NSMBU_HAS_ODIN
    check(!g_logs.empty());
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0);
    check(env::odin_only_fallback_count() == 0);
#else
    check(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    check(projected_root_name("N_EnemyHP_00"));
#if NSMBU_HAS_ODIN
    check(!g_logs.empty());
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0);
    check(env::odin_only_fallback_count() == 0);
#else
    check(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    check(edge_anchor("N_L_00"));
#if NSMBU_HAS_ODIN
    check(!g_logs.empty());
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0);
    check(env::odin_only_fallback_count() == 0);
#else
    check(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        float custom = 0;
        check(aspect::mode_from_text("21:9", custom) == aspect::k21x9);
    }
#if NSMBU_HAS_ODIN
    check(!g_logs.empty());
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0);
    check(env::odin_only_fallback_count() == 0);
#else
    check(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        char token[32];
        aspect::text_from_mode(aspect::k21x9, 0, token, sizeof token);
        check(!std::strcmp(token, "21:9"));
    }
#if NSMBU_HAS_ODIN
    check(!g_logs.empty());
    for (const std::string& line : g_logs)
        check(line.compare(0, 12, "[odin] ONLY ") == 0);
    check(env::odin_only_fallback_count() == 0);
#else
    check(g_logs.empty());
#endif
    clear_env(env::ODIN_ONLY.name());

    std::puts("pane rules: five aspects, filters, frame trees, cursor alignment, HUD and clipping passed");
}
