// [officer_ui] encircle_helper: the 포위점령 helper (encircle1218, user 2026-12-18; the agreed proposal is in USER_REQUESTS encircle1218-01~13).
// On the player's idle strategy map, when the player's ruler is 중랑장 or higher: a round button waits as a crescent behind the 패도 / 왕도
// circle, slides out under the mouse and opens the window (a click keeps it open; from zoom step kZoomFrom outward it opens by itself).
// The window lists the regions whose taking (one, or two together) encircles something (공격), the same seen from each hostile force of
// that rank against the player (위험), and the fewest regions to take for regions picked on the map (직접 찍기); the chosen line's areas get
// borders (the land orange, the regions to take in the colour of the force that takes them), and a click on a line moves the camera there (453570, as the game's log lines).
// The rules are encircle_core.h (shared, pure: a later computer defence includes it too). Reads and original read-only calls only, no
// game write, no hook.
// Threads: the map tick (UI) reads the game, turns a pick into a region, builds rows and borders; pool threads run the search on a copy
// and paint the window (6 ms a picture); the window procedure changes the window's state; the Present thread uploads and draws.
// state_lock guards what they share and is never held around a game call, the search or the painting.
// Region: table 6CAF0 (name +0x10, base cell +0x3A, neighbours +0x56 x 8 with use bits +0x66, edge +0x38 bit 0x40); cell: table E270
// (region +0x12, holder +0x14); rank: force +0x47 -> table 78490 +0xB2 bit 0; setting 3EC4A0(3EC1A0()) == 0 = 포위점령 on.
#include "base_roster.h"
#include <d3d11.h>
#include <cmath>
#include <cwchar>
#include <memory>
#include <unordered_map>
#include "encircle_core.h"
#include "build_retry.h"
#include "encircle_outline.h"
#include "scenario_editor_link.h"
#include "encircle_panel.h"
#include "route_display_vs.h"
#include "encircle_ps.h"
namespace encircle {
using encircle_core::Set;using encircle_core::Find;using encircle_core::Plan;using encircle_panel::Tone;
static constexpr int kZoomFrom=3,kCells=48400;   // zoom step 0 nearest .. 6; one step nearer than where the garrison numbers go (user 2026-12-18)
static constexpr unsigned kMaxVerts=300000;
static constexpr int kWholeMap=6;                 // the farthest zoom step (0..6): the game takes its panel of the lord away there
struct World {   // one reading of the game
    encircle_core::Map map;encircle_core::Hostile hostile;bool ranked[encircle_core::kForces]={};int player=0;
    std::wstring name[encircle_core::kRegions],force[encircle_core::kForces];uint16_t base[encircle_core::kRegions]={};
    unsigned char kind[encircle_core::kRegions]={},home[encircle_core::kRegions]={};   // terrain of the base cell: 15 거점, 16 성, 17 관문, 18 항구; home castle +0x35
    COLORREF tint[encircle_core::kForces]={};         // the force's own colour (+0x49 of the map table 1A29690), made bright enough
    std::wstring castle[base_roster::kSlots];         // name of castle by base number
    std::vector<uint16_t> region;   // of every cell
    std::vector<Find> find[2][2];   // [Attack, Danger][one region, two regions], filled by the pool thread
};
struct Line {Tone tone;std::vector<float> xyz;};
struct Mark {float pos[3];std::wstring text;int number;};
static SRWLOCK state_lock=SRWLOCK_INIT;
// ---- under state_lock
static encircle_panel::Model model;
static int chosen[2][2];
static std::vector<int> picks;
static std::vector<Line> lines;static std::vector<Mark> marks;
static std::shared_ptr<World> ready_world;        // from the pool thread, not yet taken by the tick
static COLORREF tint=RGB(200,200,200);            // the force that takes the regions: their borders and labels
static float at_x=380,at_y=142;                   // the window's corner in 1080-line units: under the round button, left of the middle where the camera goes
static encircle_panel::Toggle toggle;static bool &opened=toggle.open;
static bool panel_pic_ready;                      // the window's picture is on the card: it may appear
static bool badge_hot;                            // the mouse is on the button
static bool whole_map;                            // the farthest zoom: no button, an open window stays
static float dock=1;static double dock_at;        // 0..1: how much of the game's lord panel (패도) shows now; the round button fades with it
static float slide,glow,fade;static double slide_at;   // 0..1: the round button hidden .. out, lit, the window appearing; moved by the real time of a frame
static bool go_wanted;static int go_row;
static int screen_w,screen_h;static HWND window;
static int held,press_x,press_y;static float grab_x,grab_y;static bool moved;   // held: the Hit the button went down on, 0 none
static bool map_press,map_drag;                   // a press on the map while picking; it became a drag: the game gets it
static bool pick_wanted;static float pick_x,pick_y;
static std::wstring pick_note;
static unsigned epoch=1,built,paint_version=1,shape_version=1;
static int hold_mode;                             // what this module asked for last
struct Picture {std::vector<unsigned> pixels;encircle_panel::Size size={0,0};unsigned version=0;int screen=0;};
struct Label {std::vector<unsigned> pixels;encircle_panel::Size size={0,0};};
static std::shared_ptr<Picture> ready_picture,ready_badge;   // painted, not yet uploaded
static std::vector<std::pair<std::wstring,Label>> ready_labels;
// ----
static std::shared_ptr<World> world_now;static std::vector<int> row_region;   // map tick only; the region of a row of 직접 찍기
static volatile LONG busy,painting,broken,usable;static volatile LONG64 map_seen;
static bool seen() {return GetTickCount64()-static_cast<ULONGLONG>(InterlockedCompareExchange64(&map_seen,0,0))<=250;}
static BuildRetry draw_retry{"encircle.device"};   // report1220-11: while the drawing waits for its next try nothing is shown, so no click may land on it either
static bool showing() {   // not while the scenario editor edits the map (user 2026-12-18)
    return mod_features.encircle_helper && !scenario_editor_link::active() && !InterlockedCompareExchange(&broken,0,0) && InterlockedCompareExchange(&usable,0,0) && !draw_retry.waiting() && seen();
}
static void fail(unsigned where) {if(!InterlockedExchange(&broken,1)) {fail_note::add("encircle.off","where=%u",where);log_event("encircle_broken",where,0,0);}}
struct Guard {Guard() {AcquireSRWLockExclusive(&state_lock);}~Guard() {ReleaseSRWLockExclusive(&state_lock);}
              Guard(const Guard &)=delete;Guard &operator=(const Guard &)=delete;};
static void touch() {++epoch;++paint_version;}    // the rows and borders have to be made again (state_lock)
// ---------------------------------------------------------------- map tick
static bool cell_world(int cell,float out[3]) {
    Obj cache=pointer(image,GA(GA_1BB6D50));
    if(!cache || cell<0 || cell>=kCells)return false;
    alignas(16) float p[4]={};
    fn<void(__fastcall *)(Obj,unsigned,float *)>(GA(GA_189A40))(cache,static_cast<unsigned>(cell),p);
    if(!std::isfinite(p[0]) || !std::isfinite(p[1]) || !std::isfinite(p[2]))return false;
    out[0]=p[0];out[1]=p[1];out[2]=p[2];return true;
}
struct Grid {float x0=0,dx=0,z0=0,dz=0;bool even_down=true,ok=false;};   // centre: x0 + col * dx, z0 + (2 row + shift) * dz / 2
static const Grid &grid() {
    static Grid g;
    if(g.ok)return g;
    float a[3],b[3],c[3],d[3];
    if(!cell_world(0,a) || !cell_world(1,b) || !cell_world(2,c) || !cell_world(encircle_outline::kSide,d))return g;
    g.x0=a[0];g.dx=b[0]-a[0];g.dz=d[2]-a[2];
    const float half=g.dz!=0?(a[2]-b[2])/g.dz:0;
    g.even_down=half>0;g.z0=g.even_down?b[2]:a[2];
    g.ok=g.dx!=0 && std::fabs(c[0]-a[0]-2*g.dx)<std::fabs(g.dx)*0.01f && std::fabs(std::fabs(half)-0.5f)<0.01f;
    static bool once;if(!g.ok && !once) {once=true;log_event("encircle_grid_rejected",static_cast<unsigned>(static_cast<int>(half*1000)),0,0);}
    return g;
}
static bool ranked(int f) {
    Obj force=table(0xDF30,static_cast<unsigned>(f),51);if(!force)return false;
    Obj rank=table(0x78490,force[0x47],12);return rank && (rank[0xB2]&1);
}
static bool setting_on() {return fn<int(__fastcall *)(Obj)>(GA(GA_3EC4A0))(fn<Obj(__fastcall *)()>(GA(GA_3EC1A0))())==0;}
// Map, holders and hostility; the hash says whether anything the search reads has changed.
static uint64_t read_map(World &w) {
    uint64_t h=1469598103934665603ull;const auto mix=[&](uint64_t v) {h=(h^v)*1099511628211ull;};
    bool present[encircle_core::kForces]={};
    mix(static_cast<uint64_t>(w.player));
    for(int r=1;r<encircle_core::kRegions;++r) {
        Obj a=table(0x6CAF0,static_cast<unsigned>(r),500);if(!a)continue;
        const unsigned base=word(a,0x3A);Obj cell=base<static_cast<unsigned>(kCells)?table(0xE270,base,48399):nullptr;
        if(!cell)continue;
        const unsigned bits=a[0x66];int n=0;
        for(unsigned k=0;k<8;++k) {const unsigned q=word(a,0x56+k*2);if((bits>>k&1) && q && q<static_cast<unsigned>(encircle_core::kRegions))w.map.adj[r][n++]=static_cast<uint16_t>(q);}
        w.map.n[r]=static_cast<uint8_t>(n);w.map.edge[r]=(a[0x38]&0x40)!=0;w.base[r]=static_cast<uint16_t>(base);w.kind[r]=cell[0x10];w.home[r]=a[0x35];w.map.hard[r]=w.kind[r]==16 || w.kind[r]==17;
        const unsigned o=cell[0x14];w.map.owner[r]=static_cast<uint8_t>(o<static_cast<unsigned>(encircle_core::kForces)?o:0);present[w.map.owner[r]]=true;
        mix(static_cast<uint64_t>(w.home[r])<<52|static_cast<uint64_t>(r)<<40|static_cast<uint64_t>(base)<<16|static_cast<unsigned>(w.map.owner[r])<<4|(w.map.edge[r]?1u:0u));
        for(int k=0;k<n;++k)mix(w.map.adj[r][k]);
    }
    for(int f=1;f<46;++f) {   // 1..45; the tribes 46..50 and the bandits 51 only hold regions here
        if(!present[f] && f!=w.player)continue;
        w.ranked[f]=ranked(f);mix(w.ranked[f]?3:2);
        for(int o=0;o<encircle_core::kForces;++o)if(present[o]) {
            w.hostile.h[f][o]=fn<bool(__fastcall *)(int,int)>(GA(GA_2CC630))(f,o);mix(static_cast<uint64_t>(f)<<16|static_cast<unsigned>(o)<<1|(w.hostile.h[f][o]?1u:0u));
        }
    }
    return h;
}
static std::wstring copy_text(const wchar_t *s,size_t most) {
    std::wstring t;if(s)for(size_t i=0;i<most && s[i];++i)t+=s[i];
    return t;
}
static void read_names(World &w) {
    for(int r=1;r<encircle_core::kRegions;++r)if(w.map.live(r))w.name[r]=copy_text(reinterpret_cast<const wchar_t *>(table(0x6CAF0,static_cast<unsigned>(r),500)+0x10),12);
    for(int r=1;r<encircle_core::kRegions;++r)if(w.map.live(r) && w.kind[r]==16) {
        const unsigned c=table(0x6CAF0,static_cast<unsigned>(r),500)[0x34];if(base_roster::city(c))w.castle[c]=w.name[r];   // its own castle (+0x34, fixed)
    }
    unsigned land[62],window_[62];memcpy(land,image+GA(GA_1A29690),sizeof(land));memcpy(window_,image+GA(GA_1A29590),sizeof(window_));
    for(int f=0;f<encircle_core::kForces;++f) {
        Obj o=table(0xDF30,static_cast<unsigned>(f),51);COLORREF c=RGB(205,205,210);
        const bool known=o && (encircle_panel::force_rgb(land,o[0x49],c) || encircle_panel::force_rgb(window_,o[0x49],c));
        if(f==w.player)log_event("encircle_colour",known?1u:0u,o?o[0x49]:255u,c);
        w.tint[f]=encircle_panel::vivid(c);
    }
    for(int f=1;f<encircle_core::kForces;++f)if(w.ranked[f])if(Obj o=table(0xDF30,static_cast<unsigned>(f),51))
        w.force[f]=copy_text(fn<const wchar_t *(__fastcall *)(Obj)>(GA(GA_230750))(o),12);
    w.region.assign(static_cast<size_t>(kCells),0);
    for(int c=0;c<kCells;++c)if(Obj o=table(0xE270,static_cast<unsigned>(c),48399)) {
        const unsigned r=word(o,0x12);if(r<static_cast<unsigned>(encircle_core::kRegions))w.region[static_cast<size_t>(c)]=static_cast<uint16_t>(r);
    }
}
static DWORD WINAPI search(void *p) {   // pool thread: pure calculation on the copy
    const std::unique_ptr<std::shared_ptr<World>> hand(static_cast<std::shared_ptr<World> *>(p));
    const std::shared_ptr<World> w=*hand;
#ifndef NO_RUNTIME_LOG
    const ULONGLONG t0=GetTickCount64();
#endif
    try {
        bool from[encircle_core::kForces];for(bool &b:from)b=true;
        std::vector<Find> all[2];
        encircle_core::solve(w->map,w->hostile,w->player,from,0,true,all[0]);
        for(bool &b:from)b=false;
        from[w->player]=true;
        for(int f=1;f<46;++f)if(f!=w->player && w->ranked[f] && w->hostile.h[f][w->player])encircle_core::solve(w->map,w->hostile,f,from,w->player,true,all[1]);
        for(int t=0;t<2;++t) {encircle_core::order(all[t]);for(Find &f:all[t])w->find[t][f.b?1:0].push_back(f);}
#ifndef NO_RUNTIME_LOG
        // encircle_search (attack one | two << 16, danger one | two << 16, ms)
        log_event("encircle_search",static_cast<unsigned>(w->find[0][0].size()|w->find[0][1].size()<<16),
                  static_cast<unsigned>(w->find[1][0].size()|w->find[1][1].size()<<16),static_cast<unsigned>(GetTickCount64()-t0));
#endif
        const Guard g;ready_world=w;
    } catch(...) {fail(1);}
    InterlockedExchange(&busy,0);return 0;
}
static uint64_t asked_hash;
static void check_world() {
    const unsigned p=player_force();
    if(!p || p>=46 || !ranked(static_cast<int>(p)) || !grid().ok) {InterlockedExchange(&usable,0);return;}
    if(InterlockedCompareExchange(&busy,0,0))return;
    const auto w=std::make_shared<World>();w->player=static_cast<int>(p);
    const uint64_t hash=read_map(*w);
    if(hash==asked_hash)return;
    read_names(*w);asked_hash=hash;
    auto *hand=new std::shared_ptr<World>(w);
    InterlockedExchange(&busy,1);
    if(!QueueUserWorkItem(&search,hand,WT_EXECUTEDEFAULT)) {delete hand;asked_hash=0;InterlockedExchange(&busy,0);}
}
static void take_world() {
    const unsigned p=player_force();
    const Guard g;
    if(ready_world) {
        if(world_now && world_now->player!=ready_world->player) {picks.clear();for(auto &c:chosen)c[0]=c[1]=0;}
        else if(world_now)for(int t=0;t<2;++t)for(int n=0;n<2;++n) {   // the same line stays chosen
            int &c=chosen[t][n];const auto &was=world_now->find[t][n];const auto &is=ready_world->find[t][n];int to=0;
            if(c>=0 && c<static_cast<int>(was.size())) {
                const Find &o=was[static_cast<size_t>(c)];
                for(size_t i=0;i<is.size();++i)if(is[i].force==o.force && is[i].a==o.a && is[i].b==o.b) {to=static_cast<int>(i);break;}
            }
            c=to;
        }
        world_now=std::move(ready_world);ready_world.reset();touch();
    }
    InterlockedExchange(&usable,world_now && world_now->player==static_cast<int>(p) && ranked(static_cast<int>(p))?1:0);
}
static std::wstring with(const std::wstring &s,const wchar_t *closed,const wchar_t *open) {   // the particle after a final consonant / a vowel
    const wchar_t c=s.empty()?L'\0':s.back();
    return s+(c>=0xAC00 && c<=0xD7A3 && (c-0xAC00)%28==0?open:closed);
}
static std::wstring number(size_t n) {return std::to_wstring(n);}
static void area(const World &w,const Set &s,Tone tone,std::vector<Line> &out) {
    if(s.none())return;
    const Grid &g=grid();
    const auto in=[&](int c) {const unsigned r=w.region[static_cast<size_t>(c)];return r && s[r];};
    const auto drop=[&](int c) {return w.region[static_cast<size_t>(c)]==0;};
    std::vector<int> cells;for(int c=0;c<kCells;++c)if(in(c))cells.push_back(c);
    std::unordered_map<int,float> height;
    const auto tall=[&](int c) {
        auto it=height.find(c);if(it==height.end()) {float v[3]={};cell_world(c,v);it=height.emplace(c,v[1]).first;}
        return it->second;
    };
    for(const auto &l:encircle_outline::loops(cells,g.even_down,in,drop)) {   // the corners of the hexes, as the game's own borders (user 2026-12-18)
        Line o{tone,{}};
        for(const auto &p:l) {
            float h=0;int n=0;for(const int c:p.cell)if(c>=0) {h+=tall(c);++n;}
            o.xyz.push_back(g.x0+p.x/3.0f*g.dx);o.xyz.push_back(n?h/n:0);o.xyz.push_back(g.z0+p.z*0.5f*g.dz);
        }
        out.push_back(std::move(o));
    }
}
static void mark(const World &w,int r,const std::wstring &text,int number,std::vector<Mark> &out) {
    Mark m{{},text,number};if(cell_world(w.base[r],m.pos))out.push_back(std::move(m));
}
// 「소패(성)」 for a castle, 「노(소패)」 for an outpost, port or gate with the castle it belongs to (user 2026-12-18): names repeat (익양).
static std::wstring label(const World &w,int r) {
    if(w.kind[r]==16)return w.name[r]+L"(성)";
    const std::wstring &c=w.castle[w.home[r]<base_roster::kSlots?w.home[r]:0];return c.empty()?w.name[r]:w.name[r]+L"("+c+L")";
}
static Set one(int r) {Set s;s.set(static_cast<size_t>(r));return s;}
// Rows, the note and the borders of what the window shows now.
static void rebuild() {
    unsigned at=0;int tab=0,count=0,sel=0;std::vector<int> pk;std::wstring refused;
    {const Guard g;at=epoch;tab=model.tab;count=model.count;pk=picks;refused=pick_note;if(tab<2)sel=chosen[tab][count];}
    const World &w=*world_now;std::vector<encircle_panel::Row> rows;std::wstring note;std::vector<Line> l;std::vector<Mark> m;std::vector<int> regions;COLORREF colour=w.tint[w.player];
    const bool on=setting_on();
    if(!on)note=L"이 게임은 포위점령 설정이 꺼져 있어서 포위점령이 일어나지 않습니다.";
    else if(tab<2) {
        const auto &v=w.find[tab][count];
        for(const Find &f:v) {
            std::wstring t=label(w,f.a);if(f.b)t+=L" + "+label(w,f.b);
            if(tab)t=w.force[f.force]+L": "+t;
            rows.push_back({t,tab?number(f.lost)+L"곳 잃음":L"포위 "+number(f.size)+L"곳",Tone::Plain});
        }
        const std::wstring how=number(static_cast<size_t>(count)+1);
        if(v.empty())note=tab?L"지금은 적이 우리 지역 "+how+L"곳을 점령해도 포위점령을 당하지 않습니다.":
                              L"지금은 "+how+L"곳을 점령해서 일어나는 포위점령이 없습니다.";
        else {
            sel=(std::max)(0,(std::min)(sel,static_cast<int>(v.size())-1));const Find &f=v[static_cast<size_t>(sel)];
            const std::wstring what=f.b?w.name[f.a]+L", "+with(w.name[f.b],L"을",L"를")+L" 모두":with(w.name[f.a],L"을",L"를");
            area(w,f.gain,Tone::Target,l);
            area(w,one(f.a),Tone::Take,l);mark(w,f.a,label(w,f.a),1,m);
            if(f.b) {area(w,one(f.b),Tone::Take,l);mark(w,f.b,label(w,f.b),2,m);}
            if(tab)colour=w.tint[f.force];
            note=tab?with(w.force[f.force],L"이",L"가")+L" "+what+L" 점령하면 우리 지역 "+number(f.lost)+L"곳을 포위점령으로 더 잃습니다. 번호가 붙은 곳을 지키세요.":
                     what+L" 점령하면 테두리 안 "+number(f.size)+L"곳을 포위점령합니다. 거점만 점령하면 되고 점령률은 상관없습니다.";
        }
    } else {
        Set want;for(int r:pk) {want.set(static_cast<size_t>(r));rows.push_back({label(w,r),L"찍은 곳",Tone::Target});regions.push_back(r);}
        if(pk.empty())note=L"포위점령하고 싶은 지역을 지도에서 누르세요. 여러 곳을 누를 수 있습니다.";
        else {
            const encircle_core::Answer a=encircle_core::plan(w.map,w.hostile,w.player,pk);
            area(w,want,Tone::Target,l);   // the picked regions only (user 2026-12-18)
            if(a.plan==Plan::Ok) {
                for(size_t i=0;i<a.take.size();++i) {
                    const int r=a.take[i];
                    rows.push_back({number(i+1)+L" "+label(w,r),L"점령",Tone::Take});regions.push_back(r);area(w,one(r),Tone::Take,l);mark(w,r,label(w,r),static_cast<int>(i)+1,m);
                }
                note=L"번호가 붙은 "+number(a.take.size())+L"곳을 모두 점령하면 찍은 "+number(a.gain.count())+L"곳을 포위점령합니다.";
            } else if(a.plan==Plan::Closed)note=L"이미 둘러싸여 있습니다. 맞닿은 거점을 하나 새로 점령하면 포위점령이 일어납니다.";
            else if(a.plan==Plan::Edge)note=L"지도 테두리 지역이 들어 있어 포위점령할 수 없습니다.";
            else if(a.plan==Plan::Ally)note=L"공격할 수 없는 세력의 지역이 끼어 있어 지금은 포위점령할 수 없습니다.";
            else note=L"찍은 곳이 모두 우리 지역이 되었습니다.";
        }
        if(!refused.empty())note=refused+L"\n"+note;
    }
    const Guard g;
    if(at!=epoch)return;   // changed meanwhile: the next tick makes it again
    built=at;model.rows=std::move(rows);model.note=std::move(note);
    for(int t=0;t<2;++t)for(int n=0;n<2;++n)model.have[t][n]=on?static_cast<int>(w.find[t][n].size()):0;
    model.selected=tab<2 && !model.rows.empty()?sel:-1;
    model.scroll=(std::max)(0,(std::min)(model.scroll,encircle_panel::max_scroll(model)));
    lines=std::move(l);marks=std::move(m);tint=model.tint=colour;row_region=std::move(regions);++paint_version;++shape_version;
}
static bool read_camera(float c[80]) {   // as route_display: the scene camera's ViewProj at +0x1340 + 60 floats
    Obj root=pointer(image,GA(GA_27D4258)),p=root?pointer(root,0x78):nullptr,cam=p?pointer(p,0x20):nullptr;
    if(!cam || static_cast<unsigned>(pointer(cam,0)-image)!=GA(GA_16B62E0))return false;
    memcpy(c,cam+0x1340,sizeof(float)*80);
    return c[44]>0 && c[49]>0 && std::fabs(std::fabs(c[55])-1)<1e-3f && c[59]==0;
}
// The cell under a point of the screen (-1..1 both ways): the view line against the ground, repeated with the height of the cell found.
static int cell_at(float nx,float ny) {
    float cam[80];const Grid &g=grid();
    if(!read_camera(cam))return -1;
    const float *m=cam+60;float y=0;int cell=-1;
    for(int pass=0;pass<6;++pass) {
        const float a=m[0]-nx*m[3],b=m[8]-nx*m[11],e=-(m[12]-nx*m[15]+y*(m[4]-nx*m[7]));
        const float c=m[1]-ny*m[3],d=m[9]-ny*m[11],f=-(m[13]-ny*m[15]+y*(m[5]-ny*m[7])),det=a*d-b*c;
        if(std::fabs(det)<1e-12f)return -1;
        const float x=(e*d-b*f)/det,z=(a*f-e*c)/det;
        if(!std::isfinite(x) || !std::isfinite(z) || std::fabs((x-g.x0)/g.dx)>400 || std::fabs((z-g.z0)/g.dz)>400)return -1;
        const int col=static_cast<int>(std::floor((x-g.x0)/g.dx+0.5f));
        float best=1e30f;int now=-1;
        for(int q=col-1;q<=col+1;++q) {
            if(q<0 || q>=encircle_outline::kSide)continue;
            const int s=encircle_outline::shift(q,g.even_down),r=static_cast<int>(std::floor((z-g.z0)/g.dz-s*0.5f+0.5f));
            if(r<0 || r>=encircle_outline::kSide)continue;
            const float ox=g.x0+q*g.dx-x,oz=g.z0+(r+s*0.5f)*g.dz-z,off=ox*ox+oz*oz;
            if(off<best) {best=off;now=r*encircle_outline::kSide+q;}
        }
        float v[3];if(now<0 || !cell_world(now,v))return -1;
        const bool same=now==cell;cell=now;y=v[1];
        if(same)break;
    }
    return cell;
}
static void do_pick() {
    float x=0,y=0;
    {const Guard g;if(!pick_wanted)return;pick_wanted=false;x=pick_x;y=pick_y;}
    const World &w=*world_now;
    const int cell=cell_at(x,y);int r=cell>=0?w.region[static_cast<size_t>(cell)]:0;
    std::vector<int> ring(1,cell);
    for(int step=0;step<3 && cell>=0 && !r;++step) {   // a mountain or river cell: the nearest region up to three cells away
        std::vector<int> next;
        for(int c:ring)for(int k=0;k<6 && !r;++k) {const int q=encircle_outline::across(c,k,grid().even_down);if(q>=0) {r=w.region[static_cast<size_t>(q)];next.push_back(q);}}
        ring.swap(next);
    }
    const Guard g;
    pick_note.clear();
    const auto it=std::find(picks.begin(),picks.end(),r);
    if(!r || !w.map.live(r))pick_note=L"지역이 아닌 곳입니다.";
    else if(it!=picks.end())picks.erase(it);
    else if(w.map.owner[r]==w.player)pick_note=with(w.name[r],L"은",L"는")+L" 우리 지역입니다.";
    else if(w.map.edge[r])pick_note=with(w.name[r],L"은",L"는")+L" 지도 테두리 지역이라 포위점령할 수 없습니다.";
    else picks.push_back(r);
    touch();
#ifndef NO_RUNTIME_LOG
    static unsigned logged;if(++logged<=60)log_event("encircle_pick",static_cast<unsigned>(cell),static_cast<unsigned>(r),static_cast<unsigned>(picks.size()));
#endif
}
// A click on a line: the camera goes to the middle of the land it would encircle (453570 with the arguments of the game's own log lines, 671260).
static void do_go() {
    int tab=0,count=0,row=0;{const Guard g;if(!go_wanted)return;go_wanted=false;tab=model.tab;count=model.count;row=go_row;}
    const World &w=*world_now;int to=0;
    if(row<0)return;
    if(tab<2) {
        const auto &v=w.find[tab][count];if(row>=static_cast<int>(v.size()))return;
        const Set &s=v[static_cast<size_t>(row)].gain;long long x=0,y=0,n=0,best=-1;
        for(int r=1;r<encircle_core::kRegions;++r)if(s[static_cast<size_t>(r)]) {x+=w.base[r]%encircle_outline::kSide;y+=w.base[r]/encircle_outline::kSide;++n;}
        for(int r=1;r<encircle_core::kRegions;++r)if(s[static_cast<size_t>(r)]) {
            const long long dx=w.base[r]%encircle_outline::kSide*n-x,dy=w.base[r]/encircle_outline::kSide*n-y,off=dx*dx+dy*dy;
            if(best<0 || off<best) {best=off;to=r;}
        }
        if(!to)to=v[static_cast<size_t>(row)].a;
    } else if(row<static_cast<int>(row_region.size()))to=row_region[static_cast<size_t>(row)];
    if(!to || !w.base[to])return;
    fn<unsigned long long(__fastcall *)(unsigned,int,int,double,double,int)>(GA(GA_453570))(w.base[to],1,500,-1.0,-1.0,1);
#ifndef NO_RUNTIME_LOG
    static unsigned logged;if(++logged<=60)log_event("encircle_go",static_cast<unsigned>(to),w.base[to],static_cast<unsigned>(tab));
#endif
}
static double seconds() {   // GetTickCount64 moves in steps of 16 ms, which shows in a motion of 0.2 s
    static LARGE_INTEGER f;LARGE_INTEGER n;if(!f.QuadPart)QueryPerformanceFrequency(&f);QueryPerformanceCounter(&n);return static_cast<double>(n.QuadPart)/static_cast<double>(f.QuadPart);
}
// How much the game shows of its lord panel now. CGameLayout (CGameState +0x480) plays log_fade_out / log_fade_in when the farthest zoom takes
// the panel away and gives it back; the panel hangs on its node 0x4D, whose +0x113 is the opacity with the parents' in it (ACC880).
// Negative: not found, the caller goes by the zoom step.
static float lord_panel(Obj m) {
    Obj game=fn<Obj(__fastcall *)(Obj,const char *)>(GA(GA_572490))(m,"CGameState"),root=game?pointer(game,0x480):nullptr;
    if(!root || pointer(root,0)!=image+GA(GA_13D90E0))return -1;
    if(!fn<unsigned(__fastcall *)(Obj)>(GA(GA_871600))(root))return 0;
    const auto playing=[&](const char *name) {return fn<int(__fastcall *)(Obj,const char *)>(GA(GA_871190))(root,name)!=0;};
    const bool out=playing("log_fade_out");
    if(out || playing("log_fade_in")) {
        Obj resource=pointer(root,0x98),layout_=resource?pointer(resource,0x10):nullptr;
        Obj node=layout_?fn<Obj(__fastcall *)(Obj,int)>(GA(GA_AD44E0))(layout_,0x4D):nullptr;
        return node?node[0x113]/255.0f:-1;
    }
    if(root[0x1C8]==1 || playing("log_slide_in") || playing("log_slide_out"))return 0;   // faded out, hidden next frame; or still sliding in from the side
    return 1;
}
static void tick_raw() {
    if(scenario_editor_link::active())return;
    Obj m=fn<Obj(__fastcall *)()>(GA(GA_11040))();if(!m)return;
    const auto count=*reinterpret_cast<const unsigned long long *>(m+0x10);Obj states=pointer(m,0x20);
    Obj top=states && count && count<=256?pointer(states,static_cast<unsigned>((count-1)*8)):nullptr;
    if(!top || pointer(top,0)!=image+GA(GA_13D9430) || fn<Obj(__fastcall *)(Obj)>(GA(GA_572480))(m))return;   // a menu, a window, another map state
    Obj cam=fn<Obj(__fastcall *)()>(GA(GA_110D0))();
    if(!cam)return;
    const int step=fn<int(__fastcall *)(Obj)>(GA(GA_EAF0))(cam);const bool out=step>=kZoomFrom;
    const ULONGLONG now=GetTickCount64();static ULONGLONG next;
    bool shown=false;{const Guard g;shown=opened;}
    if(now>=next) {next=now+(shown?250:700);check_world();take_world();}
    if(!world_now || !InterlockedCompareExchange(&usable,0,0))return;
    const bool back=now-static_cast<ULONGLONG>(InterlockedCompareExchange64(&map_seen,0,0))>250;   // the map was not up: start from nothing
    const float seen_now=lord_panel(m);
    {
        const Guard g;
        toggle.zoom(out);whole_map=step>=kWholeMap;
        const double at=seconds();dock=encircle_panel::dock_step(back?0.0f:dock,seen_now<0?(whole_map?0.0f:1.0f):seen_now,static_cast<float>(at-dock_at));dock_at=at;
#ifndef NO_RUNTIME_LOG
        static int said=-1;static unsigned lines_;const int level=static_cast<int>(dock*8);   // encircle_dock (dock %, read % or 999, zoom step)
        if(level!=said && lines_<400) {said=level;++lines_;log_event("encircle_dock",static_cast<unsigned>(dock*100),seen_now<0?999u:static_cast<unsigned>(seen_now*100),static_cast<unsigned>(step));}
#endif
        shown=opened;
    }
    InterlockedExchange64(&map_seen,static_cast<LONG64>(now));
    if(!shown)return;   // nothing to show: the rows and borders wait
    do_pick();do_go();
    bool need=false;{const Guard g;need=built!=epoch;}
    if(need)rebuild();
}
static void tick_cpp() { COST_SCOPE("encircle::map_tick");try {tick_raw();} catch(...) {fail(2);}}
static void map_tick() {
    if(!mod_features.encircle_helper || InterlockedCompareExchange(&broken,0,0))return;
    __try {tick_cpp();} __except(fail_note::fault("encircle.map",GetExceptionInformation())) {fail(3);}
}
// ---------------------------------------------------------------- window procedure and the input hold
// Places of the original's own buttons (1080-line units; user's picture 1): a click there stays the game's while picking.
static bool original_place(float x,float y,float w) {return (x<240 && y<320) || (x<620 && y<145) || (x>w-340 && y<560) || y>985;}
static int panel_hit(int x,int y) {
    const float k=encircle_panel::scale(screen_h);const int badge=!whole_map && dock>=0.5f && encircle_panel::on_badge(x/k,y/k,slide)?encircle_panel::Badge:0;
    if(!opened)return badge;
    const int h=encircle_panel::hit(model,k,x-static_cast<int>(at_x*k+0.5f),y-static_cast<int>(at_y*k+0.5f));return h?h:badge;
}
static bool picking_at(int x,int y) {
    const float k=encircle_panel::scale(screen_h);
    return opened && model.tab==encircle_panel::Pick && model.picking && x>=0 && y>=0 && x<screen_w && y<screen_h &&
           !original_place(x/k,y/k,screen_w/k);
}
static bool to_screen(HWND w,POINT p,int &x,int &y) {
    RECT r={};if(!screen_w || !screen_h || !GetClientRect(w,&r) || r.right<=0 || r.bottom<=0)return false;
    x=MulDiv(p.x,screen_w,r.right);y=MulDiv(p.y,screen_h,r.bottom);return true;
}
// DirectInput side of the same click: 1 over the window (wheel and left button), 3 while picking on the map (left button only).
static void settle() {
    int want=0;bool change=false;const bool live=showing();
    {
        const Guard g;const ULONGLONG now=GetTickCount64();bool near_=false;badge_hot=false;POINT p;int x=0,y=0;
        if(live && window && GetForegroundWindow()==window && GetCursorPos(&p) && ScreenToClient(window,&p) && to_screen(window,p,x,y)) {
            const int h=panel_hit(x,y);
            want=held || h?1:map_press || (!map_drag && picking_at(x,y))?3:0;
            if(h!=model.hover && !held) {model.hover=h;if(opened)++paint_version;}
            badge_hot=h==encircle_panel::Badge;
            near_=badge_hot || (!h && !whole_map && dock>=0.5f && encircle_panel::on_cap(x/encircle_panel::scale(screen_h),y/encircle_panel::scale(screen_h)));
            toggle.mouse(near_,slide>=1,now);
        } else if(!live) {held=0;map_press=map_drag=false;}
        const double at=seconds();const float gone=static_cast<float>((std::min)(0.05,at-slide_at));slide_at=at;
        const auto go=[&](float &v,bool up,float time) {v=(std::max)(0.0f,(std::min)(1.0f,v+(up?gone:-gone)/time));};
        go(slide,near_ || opened,0.24f);go(glow,badge_hot,0.12f);
        if(opened && panel_pic_ready)go(fade,true,0.14f);else if(!opened)fade=0;
        change=want!=hold_mode;hold_mode=want;
    }
    if(change)briefing_overlay::hold_input_mode(want);
}
static void press(int hit) {   // state_lock held; the button came up on the place it went down on
    using namespace encircle_panel;
    const auto fresh=[] {model.rows.clear();model.scroll=0;model.selected=-1;pick_note.clear();touch();};
    if(hit==Close) {toggle.close();return;}
    if(hit==Badge) {toggle.click(GetTickCount64());return;}
    if(hit>=TabAt && hit<TabAt+kTabs) {model.tab=hit-TabAt;fresh();}
    else if(hit==CountAt || hit==CountAt+1) {model.count=hit-CountAt;fresh();}
    else if(hit==PickMode)model.picking=!model.picking;
    else if(hit==PickClear) {picks.clear();fresh();}
    else if(hit>=RowAt) {
        const int i=hit-RowAt;
        if(model.tab<2){chosen[model.tab][model.count]=i;go_wanted=true;go_row=i;}
        else if(i<static_cast<int>(picks.size())) {picks.erase(picks.begin()+i);pick_note.clear();}   // a picked region: out again
        else {go_wanted=true;go_row=i;}
        touch();
    }
    ++paint_version;
}
static bool input_raw(HWND w,UINT message,WPARAM wparam,LPARAM lparam) {
    const Guard g;
    window=w;
    if(message==WM_KILLFOCUS) {held=0;map_press=map_drag=false;return false;}
    POINT p={static_cast<short>(LOWORD(lparam)),static_cast<short>(HIWORD(lparam))};
    if(message==WM_MOUSEWHEEL)ScreenToClient(w,&p);
    int x=0,y=0;if(!to_screen(w,p,x,y))return false;
    const float k=encircle_panel::scale(screen_h);const int h=panel_hit(x,y);
    if(message==WM_MOUSEMOVE) {
        if(held) {
            if(std::abs(x-press_x)+std::abs(y-press_y)>static_cast<int>(6*k))moved=true;
            if(held==encircle_panel::Bar) {
                const int to=encircle_panel::scroll_at(model,y/k-at_y-encircle_panel::kListY-grab_y);
                if(to!=model.scroll) {model.scroll=to;++paint_version;}
            } else if(moved && held==encircle_panel::Title) {
                const encircle_panel::Size s=encircle_panel::size(k);
                at_x=(std::max)(0.0f,(std::min)(x/k-grab_x,(screen_w-s.w)/k));at_y=(std::max)(0.0f,(std::min)(y/k-grab_y,(screen_h-s.h)/k));
            }
            return true;
        }
        if(map_press && std::abs(x-press_x)+std::abs(y-press_y)>static_cast<int>(8*k)) {map_press=false;map_drag=true;}   // a map drag: the game's
        return false;
    }
    if(message==WM_MOUSEWHEEL) {
        if(!h)return false;
        const int to=(std::max)(0,(std::min)(encircle_panel::max_scroll(model),model.scroll+(GET_WHEEL_DELTA_WPARAM(wparam)>0?-3:3)));
        if(to!=model.scroll) {model.scroll=to;++paint_version;}
        return true;
    }
    if(message==WM_RBUTTONDOWN || message==WM_RBUTTONUP)return h!=0;
    if(message==WM_LBUTTONUP) {
        map_drag=false;
        if(held) {
            const int was=held;held=0;
            if(was==h && was!=encircle_panel::Bar) {
                press(was);
                const encircle_panel::Size s=encircle_panel::size(k);   // opened near an edge: whole on the screen
                at_x=(std::max)(0.0f,(std::min)(at_x,(screen_w-s.w)/k));at_y=(std::max)(0.0f,(std::min)(at_y,(screen_h-s.h)/k));
            }
            return true;
        }
        if(map_press) {map_press=false;pick_wanted=true;pick_x=x*2.0f/screen_w-1;pick_y=1-y*2.0f/screen_h;return true;}
        return false;
    }
    press_x=x;press_y=y;moved=false;   // button down, double click
    if(h) {
        held=h;grab_x=x/k-at_x;grab_y=y/k-at_y;
        if(h==encircle_panel::Bar) {
            int top=0,size=0;encircle_panel::grip(model,top,size);const float in=grab_y-encircle_panel::kListY;
            grab_y=in>=top && in<top+size?in-top:size*0.5f;   // on the groove: the grip comes to the mouse
            model.scroll=encircle_panel::scroll_at(model,in-grab_y);++paint_version;
        }
        return true;
    }
    if(picking_at(x,y)) {map_press=true;return true;}
    return false;
}
static bool input(HWND w,UINT message,WPARAM wparam,LPARAM lparam) {
    if(message!=WM_MOUSEMOVE && message!=WM_LBUTTONDOWN && message!=WM_LBUTTONUP && message!=WM_LBUTTONDBLCLK && message!=WM_RBUTTONDOWN &&
       message!=WM_RBUTTONUP && message!=WM_MOUSEWHEEL && message!=WM_KILLFOCUS)return false;
    if(!showing())return false;
    bool used=false;
    try {used=input_raw(w,message,wparam,lparam);settle();} catch(...) {fail(4);}
    return used;
}
// ---------------------------------------------------------------- Present thread
static bool gate() {settle();return showing();}
template<class T> static void drop(T *&p) {if(p) {p->Release();p=nullptr;}}
struct V {float x,y,z,w,r,g,b,a,u,v;};
struct Pic {ID3D11ShaderResourceView *srv=nullptr;int w=0,h=0;};
static ID3D11Device *device;
static ID3D11VertexShader *vs;static ID3D11PixelShader *ps;static ID3D11InputLayout *layout;static ID3D11Buffer *vb;
static ID3D11SamplerState *sampler,*linear;static ID3D11BlendState *blend,*widest,*nothing;static ID3D11RasterizerState *raster;
enum Stencil {Free,FlipGain,FlipTake,Hud,Within,OnTake,Outside,OffHud,kStencils};
static ID3D11DepthStencilState *depth[kStencils];
static ID3D11Texture2D *soft_tex,*area_tex;static ID3D11RenderTargetView *soft_rt;static ID3D11ShaderResourceView *soft_srv;static ID3D11DepthStencilView *area_ds;
static D3D11_TEXTURE2D_DESC sized;                // the back buffer the two above were made for
static Pic badge_pic;static int badge_screen;
static std::vector<float> made_for;               // what the vertices on the card were made from
static Pic panel_pic;static COLORREF draw_tint;static std::shared_ptr<Picture> panel_now;static unsigned shape_drawn;static bool pic_srgb;static int label_h;
static std::unordered_map<std::wstring,Pic> label_pics;
static std::vector<Line> draw_lines;static std::vector<Mark> draw_marks;static std::vector<V> verts;
static void drop_labels() {for(auto &l:label_pics)drop(l.second.srv);label_pics.clear();}
static void drop_targets() {drop(soft_srv);drop(soft_rt);drop(soft_tex);drop(area_ds);drop(area_tex);sized={};made_for.clear();}
static void release_all() {
    drop(panel_pic.srv);drop(badge_pic.srv);badge_screen=0;drop_labels();drop(vb);drop(layout);drop(vs);drop(ps);drop(sampler);drop(linear);
    drop(blend);drop(widest);drop(nothing);drop(raster);for(auto &x:depth)drop(x);
    drop_targets();made_for.clear();device=nullptr;
}
static bool build_device(ID3D11Device *d) {
    draw_retry.begin();
    if(FAILED(draw_retry.keep(d->CreateVertexShader(route_display_vs,sizeof(route_display_vs),nullptr,&vs))) ||
       FAILED(draw_retry.keep(d->CreatePixelShader(encircle_ps,sizeof(encircle_ps),nullptr,&ps))))return false;
    const D3D11_INPUT_ELEMENT_DESC el[3]={{"POSITION",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
                                          {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,16,D3D11_INPUT_PER_VERTEX_DATA,0},
                                          {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,32,D3D11_INPUT_PER_VERTEX_DATA,0}};
    if(FAILED(draw_retry.keep(d->CreateInputLayout(el,3,route_display_vs,sizeof(route_display_vs),&layout))))return false;
    D3D11_BUFFER_DESC bd{};bd.ByteWidth=kMaxVerts*sizeof(V);bd.Usage=D3D11_USAGE_DYNAMIC;bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;bd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    if(FAILED(draw_retry.keep(d->CreateBuffer(&bd,nullptr,&vb))))return false;
    D3D11_SAMPLER_DESC sd{};sd.Filter=D3D11_FILTER_MIN_MAG_MIP_POINT;sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sd.MaxLOD=D3D11_FLOAT32_MAX;
    D3D11_BLEND_DESC bl{};D3D11_RENDER_TARGET_BLEND_DESC &rt=bl.RenderTarget[0];
    rt.BlendEnable=TRUE;rt.SrcBlend=rt.SrcBlendAlpha=D3D11_BLEND_ONE;rt.DestBlend=rt.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;
    rt.BlendOp=rt.BlendOpAlpha=D3D11_BLEND_OP_ADD;rt.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
    D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
    D3D11_BLEND_DESC most=bl;most.RenderTarget[0].DestBlend=most.RenderTarget[0].DestBlendAlpha=D3D11_BLEND_ONE;   // the strongest of what covers a pixel
    most.RenderTarget[0].BlendOp=most.RenderTarget[0].BlendOpAlpha=D3D11_BLEND_OP_MAX;
    D3D11_BLEND_DESC none{};   // writes no colour
    if(FAILED(draw_retry.keep(d->CreateSamplerState(&sd,&sampler))) || FAILED(draw_retry.keep(d->CreateBlendState(&bl,&blend))) || FAILED(draw_retry.keep(d->CreateBlendState(&most,&widest))) ||
       FAILED(draw_retry.keep(d->CreateBlendState(&none,&nothing))) || FAILED(draw_retry.keep(d->CreateRasterizerState(&rd,&raster))))return false;
    sd.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;if(FAILED(draw_retry.keep(d->CreateSamplerState(&sd,&linear))))return false;
    for(int i=0;i<kStencils;++i) {   // bit 0: inside the land gained, bit 1: inside a region to take; 4 alone: the lord's panel of the game
        D3D11_DEPTH_STENCIL_DESC dd{};dd.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;dd.DepthFunc=D3D11_COMPARISON_ALWAYS;dd.StencilEnable=i!=Free;
        dd.StencilReadMask=i==Within?1:i==OnTake?2:i==OffHud?4:7;dd.StencilWriteMask=i==FlipGain?1:i==FlipTake?2:i==Hud?7:0;
        dd.FrontFace.StencilFailOp=dd.FrontFace.StencilDepthFailOp=D3D11_STENCIL_OP_KEEP;
        dd.FrontFace.StencilPassOp=i==FlipGain || i==FlipTake?D3D11_STENCIL_OP_INVERT:i==Hud?D3D11_STENCIL_OP_REPLACE:D3D11_STENCIL_OP_KEEP;
        dd.FrontFace.StencilFunc=i==Within || i==OnTake?D3D11_COMPARISON_NOT_EQUAL:i==Outside || i==OffHud?D3D11_COMPARISON_EQUAL:D3D11_COMPARISON_ALWAYS;dd.BackFace=dd.FrontFace;
        if(FAILED(draw_retry.keep(d->CreateDepthStencilState(&dd,&depth[i]))))return false;
    }
    device=d;return true;
}
static bool build_targets(ID3D11Device *d,const D3D11_TEXTURE2D_DESC &b) {   // the area stencil of the screen's size and a half-size picture for the soft parts
    if(area_ds && soft_srv && sized.Width==b.Width && sized.Height==b.Height && sized.SampleDesc.Count==b.SampleDesc.Count && sized.SampleDesc.Quality==b.SampleDesc.Quality)return true;
    drop_targets();
    D3D11_TEXTURE2D_DESC t{};t.Width=b.Width;t.Height=b.Height;t.MipLevels=t.ArraySize=1;t.SampleDesc=b.SampleDesc;t.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;t.BindFlags=D3D11_BIND_DEPTH_STENCIL;
    if(FAILED(d->CreateTexture2D(&t,nullptr,&area_tex)) || FAILED(d->CreateDepthStencilView(area_tex,nullptr,&area_ds))) {drop_targets();return false;}
    t.Width=(b.Width+1)/2;t.Height=(b.Height+1)/2;t.SampleDesc={1,0};t.Format=DXGI_FORMAT_R8G8B8A8_UNORM;t.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
    if(FAILED(d->CreateTexture2D(&t,nullptr,&soft_tex)) || FAILED(d->CreateRenderTargetView(soft_tex,nullptr,&soft_rt)) ||
       FAILED(d->CreateShaderResourceView(soft_tex,nullptr,&soft_srv))) {drop_targets();return false;}
    sized=b;return true;
}
static bool upload(ID3D11Device *d,const std::vector<unsigned> &px,encircle_panel::Size s,Pic &out) {
    drop(out.srv);
    D3D11_TEXTURE2D_DESC td{};td.Width=static_cast<UINT>(s.w);td.Height=static_cast<UINT>(s.h);td.MipLevels=td.ArraySize=1;td.SampleDesc.Count=1;
    td.Format=pic_srgb?DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:DXGI_FORMAT_B8G8R8A8_UNORM;td.Usage=D3D11_USAGE_IMMUTABLE;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    const D3D11_SUBRESOURCE_DATA init{px.data(),td.Width*4,0};ID3D11Texture2D *t=nullptr;
    if(FAILED(d->CreateTexture2D(&td,&init,&t)))return false;
    const bool ok=SUCCEEDED(d->CreateShaderResourceView(t,nullptr,&out.srv));t->Release();out.w=s.w;out.h=s.h;return ok;
}
struct PaintJob {encircle_panel::Model model;unsigned version;int screen;bool panel,badge;std::vector<std::pair<std::wstring,Mark>> labels;COLORREF tint;};
static void fonts_once() {
    static bool done;if(done)return;done=true;
    std::vector<std::wstring> dirs;   // release package, local install (as drawn_field.h)
    for(const wchar_t *f:{L"fonts\\",L"distribution\\fonts\\"}) {wchar_t path[MAX_PATH];if(mod_ini_path(path,f))dirs.push_back(path);}
    const bool noto=encircle_panel::load_fonts(dirs);
    log_event("encircle_font",noto?1u:0u,0,0);
}
static DWORD WINAPI paint_window(void *p) {   // pool thread, one at a time (painting)
    const std::unique_ptr<PaintJob> j(static_cast<PaintJob *>(p));
    try {
        fonts_once();
        const float k=encircle_panel::scale(j->screen);
        if(j->badge) {   // the round button, plain and lit under each other, one texture
            const auto out=std::make_shared<Picture>();out->screen=j->screen;std::vector<unsigned> one_;encircle_panel::Size s={0,0};
            for(const bool lit:{false,true}) {encircle_panel::paint_badge(lit,k,one_,s);out->pixels.insert(out->pixels.end(),one_.begin(),one_.end());}
            out->size={s.w,s.h*2};const Guard g;ready_badge=out;
        }
        for(const auto &q:j->labels) {
            Label l;if(!encircle_panel::paint_label(q.second.text,q.second.number,j->tint,k,l.pixels,l.size))continue;
            const Guard g;ready_labels.emplace_back(q.first,std::move(l));
        }
        if(j->panel) {
            const auto out=std::make_shared<Picture>();out->version=j->version;out->screen=j->screen;
            if(encircle_panel::paint(j->model,k,out->pixels,out->size)) {const Guard g;ready_picture=out;}
        }
    } catch(...) {fail(8);}
    InterlockedExchange(&painting,0);return 0;
}
struct Saved {   // the pipeline state the draw changes, put back after it (as route_display)
    ID3D11RenderTargetView *rt[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]={};ID3D11DepthStencilView *dsv=nullptr;
    ID3D11BlendState *bs=nullptr;FLOAT factor[4]={};UINT mask=0;ID3D11DepthStencilState *ds=nullptr;UINT ref=0;ID3D11RasterizerState *rs=nullptr;
    D3D11_VIEWPORT vp[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE]={};UINT vps=D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    D3D11_PRIMITIVE_TOPOLOGY topology=D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;ID3D11InputLayout *il=nullptr;ID3D11Buffer *buffer=nullptr;UINT stride=0,offset=0;
    ID3D11VertexShader *v=nullptr;ID3D11PixelShader *p=nullptr;ID3D11GeometryShader *g=nullptr;ID3D11HullShader *h=nullptr;ID3D11DomainShader *dm=nullptr;
    ID3D11ShaderResourceView *srv=nullptr;ID3D11SamplerState *smp=nullptr;
    explicit Saved(ID3D11DeviceContext *c) {
        c->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT,rt,&dsv);c->OMGetBlendState(&bs,factor,&mask);c->OMGetDepthStencilState(&ds,&ref);
        c->RSGetState(&rs);c->RSGetViewports(&vps,vp);c->IAGetPrimitiveTopology(&topology);c->IAGetInputLayout(&il);c->IAGetVertexBuffers(0,1,&buffer,&stride,&offset);
        c->VSGetShader(&v,nullptr,nullptr);c->PSGetShader(&p,nullptr,nullptr);c->GSGetShader(&g,nullptr,nullptr);
        c->HSGetShader(&h,nullptr,nullptr);c->DSGetShader(&dm,nullptr,nullptr);c->PSGetShaderResources(0,1,&srv);c->PSGetSamplers(0,1,&smp);
    }
    void put(ID3D11DeviceContext *c) {
        c->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT,rt,dsv);c->OMSetBlendState(bs,factor,mask);c->OMSetDepthStencilState(ds,ref);
        c->RSSetState(rs);c->RSSetViewports(vps,vp);c->IASetPrimitiveTopology(topology);c->IASetInputLayout(il);c->IASetVertexBuffers(0,1,&buffer,&stride,&offset);
        c->VSSetShader(v,nullptr,0);c->PSSetShader(p,nullptr,0);c->GSSetShader(g,nullptr,0);c->HSSetShader(h,nullptr,0);c->DSSetShader(dm,nullptr,0);
        c->PSSetShaderResources(0,1,&srv);c->PSSetSamplers(0,1,&smp);
        for(ID3D11RenderTargetView *&x:rt)drop(x);
        drop(dsv);drop(bs);drop(ds);drop(rs);drop(il);drop(buffer);drop(v);drop(p);drop(g);drop(h);drop(dm);drop(srv);drop(smp);
    }
};
struct P2 {float x,y;bool ok;};
static float lin(int v) {const float f=v/255.0f;return pic_srgb?std::pow(f,2.2f):f;}
static bool off_screen(const P2 &a,const P2 &e,float m,float W,float H) {
    return !a.ok || !e.ok || (a.x<-m && e.x<-m) || (a.y<-m && e.y<-m) || (a.x>W+m && e.x>W+m) || (a.y>H+m && e.y>H+m);
}
static void corner(float x,float y,float r,float g,float b,float a,float W,float H) {
    if(verts.size()<kMaxVerts)verts.push_back({x/W*2-1,1-y/H*2,0,1,r,g,b,a,-1,0});
}
// The inside of a closed line as a fan; the stencil flips once per triangle, so what is left over is the inside.
static void fill(const std::vector<P2> &p,float W,float H) {
    for(size_t i=1;i+1<p.size() && verts.size()+3<=kMaxVerts;++i)if(p[0].ok && p[i].ok && p[i+1].ok) {
        corner(p[0].x,p[0].y,0,0,0,0,W,H);corner(p[i].x,p[i].y,0,0,0,0,W,H);corner(p[i+1].x,p[i+1].y,0,0,0,0,W,H);
    }
}
// Full strength on the line, nothing at the distance wide: strips on both sides and a cone on every point, drawn with the strongest kept.
static void halo(const std::vector<P2> &p,float wide,float W,float H) {
    const float r=1,g=1,b=1,alpha=1;const size_t n=p.size();
    for(size_t i=0;i<n && verts.size()+36<=kMaxVerts;++i) {
        const P2 &a=p[i],&e=p[(i+1)%n];if(off_screen(a,e,wide+8,W,H))continue;
        const float dx=e.x-a.x,dy=e.y-a.y,l=std::hypot(dx,dy)+1e-6f,nx=-dy/l*wide,ny=dx/l*wide;
        for(int s=-1;s<=1;s+=2) {
            corner(a.x,a.y,r,g,b,alpha,W,H);corner(e.x,e.y,r,g,b,alpha,W,H);corner(e.x+nx*s,e.y+ny*s,r,g,b,0,W,H);
            corner(a.x,a.y,r,g,b,alpha,W,H);corner(e.x+nx*s,e.y+ny*s,r,g,b,0,W,H);corner(a.x+nx*s,a.y+ny*s,r,g,b,0,W,H);
        }
        for(int k=0;k<8;++k) {
            static const float cs[9]={1,0.7071f,0,-0.7071f,-1,-0.7071f,0,0.7071f,1},sn[9]={0,0.7071f,1,0.7071f,0,-0.7071f,-1,-0.7071f,0};
            corner(a.x,a.y,r,g,b,alpha,W,H);corner(a.x+cs[k]*wide,a.y+sn[k]*wide,r,g,b,0,W,H);corner(a.x+cs[k+1]*wide,a.y+sn[k+1]*wide,r,g,b,0,W,H);
        }
    }
}
// A line with soft rims (about one pixel), so it does not look like steps.
static void ribbon(const std::vector<P2> &p,float half,COLORREF c,float alpha,float W,float H) {
    const size_t n=p.size();if(n<3)return;
    const float r=lin(GetRValue(c)),g=lin(GetGValue(c)),b=lin(GetBValue(c));
    std::vector<P2> side(n);   // the offset of one rim at every point (mitred)
    for(size_t i=0;i<n;++i) {
        const P2 &a=p[(i+n-1)%n],&q=p[i],&e=p[(i+1)%n];
        float ax=q.x-a.x,ay=q.y-a.y,bx=e.x-q.x,by=e.y-q.y;const float la=std::hypot(ax,ay)+1e-6f,lb=std::hypot(bx,by)+1e-6f;
        ax/=la;ay/=la;bx/=lb;by/=lb;
        float mx=-(ay+by),my=ax+bx;const float lm=std::hypot(mx,my);
        if(lm<1e-3f) {mx=-ay;my=ax;} else {mx/=lm;my/=lm;}
        const float s=1/(std::max)(0.6f,my*ax-mx*ay);side[i]={mx*s,my*s,true};
    }
    const float rail[4]={-half-0.6f,-(std::max)(0.0f,half-0.6f),(std::max)(0.0f,half-0.6f),half+0.6f},shade[4]={0,alpha,alpha,0};
    for(size_t i=0;i<n && verts.size()+18<=kMaxVerts;++i) {
        const size_t j=(i+1)%n;const P2 &a=p[i],&e=p[j];if(off_screen(a,e,50,W,H))continue;
        const auto at=[&](const P2 &o,const P2 &s,int t) {corner(o.x+s.x*rail[t],o.y+s.y*rail[t],r,g,b,shade[t],W,H);};
        for(int q=0;q<3;++q) {at(a,side[i],q);at(e,side[j],q);at(e,side[j],q+1);at(a,side[i],q);at(e,side[j],q+1);at(a,side[i],q+1);}
    }
}
static void draw_raw(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC &desc) {
    if(device!=d) {
        release_all();
        if(!build_device(d)) {release_all();const unsigned n=draw_retry.failed_on(d);log_event("encircle_retry",n,0,0);(void)n;return;}
        draw_retry.made();
    }
    const bool srgb=desc.Format==DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || desc.Format==DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    if(srgb!=pic_srgb) {drop(panel_pic.srv);drop(badge_pic.srv);badge_screen=0;drop_labels();pic_srgb=srgb;}
    const float W=static_cast<float>(desc.Width),H=static_cast<float>(desc.Height),k=H/1080.0f;
    const int tall=static_cast<int>(desc.Height);
    float px=0,py=0;bool shown=false,button=false;float out=0,lit=0,seen_=0,docked=0;std::unique_ptr<PaintJob> job;std::shared_ptr<Picture> fresh,badge;std::vector<std::pair<std::wstring,Label>> written;
    const auto key=[&](const Mark &q) {return std::to_wstring(q.number)+L"/"+std::to_wstring(draw_tint)+L"/"+q.text;};
    if(label_h!=tall) {drop_labels();label_h=tall;}
    if(label_pics.size()>128)drop_labels();
    {
        const Guard g;
        screen_w=static_cast<int>(desc.Width);screen_h=tall;
        px=std::floor(at_x*k+0.5f);py=std::floor(at_y*k+0.5f);shown=opened && built!=0;
        docked=dock;button=docked>0;out=slide;lit=glow;seen_=fade;panel_pic_ready=shown && panel_pic.srv;
        fresh=std::move(ready_picture);ready_picture.reset();badge=std::move(ready_badge);ready_badge.reset();written.swap(ready_labels);
        if(shape_drawn!=shape_version) {draw_lines=lines;draw_marks=marks;draw_tint=tint;shape_drawn=shape_version;}
        const Picture *have=fresh?fresh.get():panel_now.get();
        const bool panel=shown && (!have || have->version!=paint_version || have->screen!=tall),ball=badge_screen!=tall && !badge;
        std::vector<std::pair<std::wstring,Mark>> need;
        if(shown)for(const Mark &q:draw_marks) {
            const std::wstring id=key(q);bool got=label_pics.count(id)!=0;for(const auto &x:written)got|=x.first==id;
            if(!got)need.emplace_back(id,q);
        }
        if((panel || ball || !need.empty()) && !InterlockedCompareExchange(&painting,1,0))   // the Present thread paints nothing itself
            job=std::make_unique<PaintJob>(PaintJob{model,paint_version,tall,panel,ball,std::move(need),draw_tint});
    }
    if(job) {
        PaintJob *raw=job.release();
        if(!QueueUserWorkItem(&paint_window,raw,WT_EXECUTEDEFAULT)) {delete raw;InterlockedExchange(&painting,0);}
    }
    const bool fresh_panel=fresh!=nullptr;if(fresh) {panel_now=std::move(fresh);drop(panel_pic.srv);}
    if(shown && panel_now && !panel_pic.srv && !upload(d,panel_now->pixels,panel_now->size,panel_pic))return;
    if(badge && badge->screen==tall && upload(d,badge->pixels,badge->size,badge_pic))badge_screen=tall;
    for(const auto &q:written)upload(d,q.second.pixels,q.second.size,label_pics[q.first]);
    struct Part {ID3D11ShaderResourceView *srv;UINT from,count;ID3D11DepthStencilState *ds;ID3D11BlendState *bs;ID3D11SamplerState *smp;};
    static std::vector<Part> soft,parts;   // soft: into the half-size picture, parts: onto the screen
    float cam[80];const bool map_on=shown && !draw_lines.empty() && read_camera(cam) && build_targets(d,desc);
    std::vector<float> of={W,H,px,py,button?out:-1,lit,seen_,docked,static_cast<float>(shape_drawn),static_cast<float>(label_pics.size()),map_on?1.0f:0.0f,shown?1.0f:0.0f,
                           panel_pic.srv?1.0f:0.0f,fresh_panel?1.0f:0.0f,badge_pic.srv?1.0f:0.0f};
    if(map_on)of.insert(of.end(),cam+60,cam+76);
    const bool same=of==made_for && !fresh_panel && written.empty() && !badge;
    if(!same) {
    made_for=of;soft.clear();parts.clear();verts.clear();
    const auto from=[&] {return static_cast<UINT>(verts.size());};
    const auto add=[&](UINT at,ID3D11ShaderResourceView *srv,Stencil s,ID3D11BlendState *bs,ID3D11SamplerState *smp) {
        if(verts.size()>at)parts.push_back({srv,at,from()-at,depth[s],bs,smp});
    };
    const auto quad=[&](float x,float y,float w,float h,float v0,float v1,float alpha,COLORREF c=RGB(255,255,255)) {
        if(verts.size()+6>kMaxVerts)return;
        const float r=lin(GetRValue(c)),g=lin(GetGValue(c)),b=lin(GetBValue(c));
        const auto at=[&](float u,float v) {verts.push_back({(x+u*w)/W*2-1,1-(y+v*h)/H*2,0,1,r,g,b,alpha,u,v0+(v1-v0)*v});};
        at(0,0);at(1,0);at(1,1);at(0,0);at(1,1);at(0,1);
    };
    const auto picture=[&](const Pic &p,float x,float y,float alpha,Stencil s) {const UINT at=from();quad(x,y,static_cast<float>(p.w),static_cast<float>(p.h),0,1,alpha);add(at,p.srv,s,blend,sampler);};
    if(map_on) {
        const float *v=cam+60;
        const auto project=[&](const float *p) {
            const float cx=p[0]*v[0]+p[1]*v[4]+p[2]*v[8]+v[12],cy=p[0]*v[1]+p[1]*v[5]+p[2]*v[9]+v[13],cw=p[0]*v[3]+p[1]*v[7]+p[2]*v[11]+v[15];
            if(cw<=1e-3f)return P2{0,0,false};
            return P2{(cx/cw*0.5f+0.5f)*W,(0.5f-cy/cw*0.5f)*H,true};
        };
        std::vector<std::vector<P2>> all(draw_lines.size());
        for(size_t n=0;n<all.size();++n) {
            std::vector<P2> &p=all[n];const Line &l=draw_lines[n];
            for(size_t i=0;i+2<l.xyz.size();i+=3) {
                const P2 q=project(&l.xyz[i]);
                if(!p.empty() && p.back().ok && q.ok && std::hypot(q.x-p.back().x,q.y-p.back().y)<1.5f*k)continue;   // denser than the screen needs
                p.push_back(q);
            }
        }
        const COLORREF colour[2]={encircle_panel::land_colour(draw_tint),draw_tint};   // the land gained, the regions to take
        const auto each=[&](bool take,auto use) {for(size_t n=0;n<all.size();++n)if((draw_lines[n].tone==Tone::Take)==take)use(all[n]);};
        std::vector<P2> thin;const UINT halos=from();   // fewer points for the soft part
        for(const auto &p:all) {
            thin.clear();for(const P2 &q:p)if(thin.empty() || !thin.back().ok || !q.ok || std::hypot(q.x-thin.back().x,q.y-thin.back().y)>=7*k)thin.push_back(q);
            halo(thin,22*k,W,H);
        }
        soft.push_back({nullptr,halos,from()-halos,depth[Free],widest,sampler});
        UINT at=0;
        for(const bool take:{false,true}) {
            at=from();each(take,[&](const std::vector<P2> &p) {fill(p,W,H);});
            add(at,nullptr,take?FlipTake:FlipGain,nothing,sampler);
        }
        at=from();   // the game's own panel of the lord (1080-line units, measured on the user's screenshots): no border runs over it
        const auto round=[&](float x,float y,float q) {std::vector<P2> o;for(int i=0;i<32;++i)o.push_back({(x+q*std::cos(i*0.19635f))*k,(y+q*std::sin(i*0.19635f))*k,true});fill(o,W,H);};
        round(120,108,108);round(126,213,79);round(encircle_panel::kCapX,encircle_panel::kCapY,encircle_panel::kCapR);
        fill({{120*k,19.5f*k,true},{encircle_panel::kCapX*k,19.5f*k,true},{encircle_panel::kCapX*k,134.5f*k,true},{120*k,134.5f*k,true}},W,H);
        add(at,nullptr,Hud,nothing,sampler);
        at=from();quad(0,0,W,H,0,1,0.55f,RGB(0,0,0));add(at,soft_srv,Outside,blend,linear);
        at=from();quad(0,0,W,H,0,1,0.78f,colour[0]);add(at,soft_srv,Within,blend,linear);
        at=from();quad(0,0,W,H,0,1,0.78f,colour[1]);add(at,soft_srv,OnTake,blend,linear);
        at=from();
        const float r=lin(GetRValue(colour[1])),g=lin(GetGValue(colour[1])),b=lin(GetBValue(colour[1]));
        for(const P2 &q:{P2{0,0,true},P2{W,0,true},P2{W,H,true},P2{0,0,true},P2{W,H,true},P2{0,H,true}})corner(q.x,q.y,r,g,b,0.24f,W,H);
        add(at,nullptr,OnTake,blend,sampler);
        at=from();
        for(const bool take:{false,true}) {   // the regions to take on top where the two meet
            const COLORREF own=colour[take],light=RGB((GetRValue(own)+255*3)/4,(GetGValue(own)+255*3)/4,(GetBValue(own)+255*3)/4);
            each(take,[&](const std::vector<P2> &p) {ribbon(p,3.0f*k,own,1.0f,W,H);});each(take,[&](const std::vector<P2> &p) {ribbon(p,0.9f*k,light,1.0f,W,H);});
        }
        add(at,nullptr,OffHud,blend,sampler);
        for(const Mark &q:draw_marks) {
            const P2 o=project(q.pos);if(!o.ok)continue;
            const auto l=label_pics.find(key(q));if(l==label_pics.end() || !l->second.srv)continue;
            picture(l->second,std::floor(o.x-l->second.w*0.5f),std::floor(o.y-l->second.h-14*k),1,OffHud);
        }
    }
    if(button && badge_pic.srv && badge_screen==tall) {   // row by row, cut along the game's half circle: it moves by fractions of a pixel
        using namespace encircle_panel;
        const float w=static_cast<float>(badge_pic.w),h=badge_pic.h*0.5f,x0=ball_x(out)*k-w*0.5f,y0=std::floor(kCapY*k-h*0.5f+0.5f);
        const auto rows=[&](float half,float alpha) {
            const UINT at=from();
            const auto strip=[&](float y,float a,float b,float fa,float fb) {
                if(b<=a || verts.size()+6>kMaxVerts)return;
                const auto p=[&](float x,float yy,float al) {verts.push_back({x/W*2-1,1-(y0+yy)/H*2,0,1,1,1,1,al*alpha,(x-x0)/w,(half+yy/h)*0.5f});};
                p(a,y,fa);p(b,y,fb);p(b,y+1,fb);p(a,y,fa);p(b,y+1,fb);p(a,y+1,fa);
            };
            for(float y=0;y<h;++y) {
                const float edge=cap_edge((y0+y+0.5f)/k)*k,a=(std::max)(x0,edge-0.5f),full=(std::max)(x0,edge+0.5f);
                if(a<edge+0.5f)strip(y,a,(std::min)(edge+0.5f,x0+w),a-edge+0.5f,1);
                strip(y,full,x0+w,1,1);
            }
            add(at,badge_pic.srv,Free,blend,linear);
        };
        rows(0,docked);if(lit>0)rows(1,lit*docked);
    }
    if(shown && panel_pic.srv && panel_now->screen==tall)picture(panel_pic,px,py,0.97f*seen_,Free);
    if(verts.empty() || parts.empty()) {made_for.clear();return;}
    D3D11_MAPPED_SUBRESOURCE map{};
    if(FAILED(c->Map(vb,0,D3D11_MAP_WRITE_DISCARD,0,&map))) {made_for.clear();return;}
    memcpy(map.pData,verts.data(),verts.size()*sizeof(V));c->Unmap(vb,0);
    }
    ID3D11RenderTargetView *target=nullptr;if(FAILED(d->CreateRenderTargetView(back,nullptr,&target)))return;
    Saved saved(c);
    const D3D11_VIEWPORT vp{0,0,W,H,0,1},half{0,0,std::floor((W+1)/2),std::floor((H+1)/2),0,1};const UINT stride=sizeof(V),offset=0;
    c->RSSetState(raster);c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);c->IASetInputLayout(layout);
    c->IASetVertexBuffers(0,1,&vb,&stride,&offset);c->GSSetShader(nullptr,nullptr,0);c->HSSetShader(nullptr,nullptr,0);c->DSSetShader(nullptr,nullptr,0);
    c->VSSetShader(vs,nullptr,0);c->PSSetShader(ps,nullptr,0);
    const auto show=[&](const Part &p) {
        c->OMSetBlendState(p.bs,nullptr,~0u);c->OMSetDepthStencilState(p.ds,p.ds==depth[Hud]?4:0);c->PSSetShaderResources(0,1,&p.srv);c->PSSetSamplers(0,1,&p.smp);c->Draw(p.count,p.from);
    };
    if(!soft.empty())c->ClearDepthStencilView(area_ds,D3D11_CLEAR_STENCIL,1,0);
    if(!soft.empty() && !same) {
        const FLOAT clear[4]={};c->OMSetRenderTargets(1,&soft_rt,nullptr);c->RSSetViewports(1,&half);c->ClearRenderTargetView(soft_rt,clear);show(soft[0]);
    }
    c->OMSetRenderTargets(1,&target,soft.empty()?nullptr:area_ds);c->RSSetViewports(1,&vp);
    for(const Part &p:parts)show(p);
    ID3D11ShaderResourceView *none=nullptr;c->PSSetShaderResources(0,1,&none);
    saved.put(c);target->Release();
}
static void draw_cpp(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC &desc) {
 COST_SCOPE("encircle::draw");
    try {draw_raw(d,c,back,desc);} catch(...) {fail(6);}
}
static void draw(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC &desc) {
    if(!showing())return;
#ifndef NO_RUNTIME_LOG
    LARGE_INTEGER t0,t1,freq;QueryPerformanceCounter(&t0);
#endif
    __try {draw_cpp(d,c,back,desc);} __except(fail_note::fault("encircle.draw",GetExceptionInformation())) {fail(7);}
#ifndef NO_RUNTIME_LOG
    static unsigned frames,longest;static unsigned long long sum;static ULONGLONG next;
    QueryPerformanceCounter(&t1);QueryPerformanceFrequency(&freq);
    const unsigned us=static_cast<unsigned>((t1.QuadPart-t0.QuadPart)*1000000/freq.QuadPart);
    ++frames;sum+=us;longest=(std::max)(longest,us);
    if(GetTickCount64()>=next) {   // encircle_draw (frames | vertices << 16, mean us, longest us) every 30 s
        next=GetTickCount64()+30000;log_event("encircle_draw",(frames&0xFFFF)|static_cast<unsigned>(verts.size()&0xFFFF)<<16,static_cast<unsigned>(sum/frames),longest);
        frames=longest=0;sum=0;
    }
#endif
}
bool install() {log_event("encircle_installed",static_cast<unsigned>(kZoomFrom),0,0);return true;}
}   // namespace encircle
