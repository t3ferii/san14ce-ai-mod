// [officer_ui] route_display (2026-12-10 hl1210-12/13; users 「중계점 찍을때마다 저렇게 번호가 1 2 3 4 5 나오는데 그 번호 옆에 같은
// 방식으로 N일이라고 앞으로 아군부대 중계점찍을때마다 보여주면」, 「플레이어 전략턴에 … 이동명령 내린애들 명령 내리고 나서도 저렇게 헥스에
// 선이 보이면」; the agreed design: every ordered own army's hex route stays drawn, bright for the army under the mouse; that army's
// relays get 「N일」; the last cell gets the commander's name and the arrival day; while relays are placed each one gets its 「N일」).
// 2026-12-10 hl1210-16..21 (user 「원작의 화살표 그리는 함수를 찾아서 그걸로 표시해야할거같아 색을 다르게해서..」, the counter-proposal
// confirmed 「역제안대로 하는데 아군성도 둘레를 돌아가야지..」): the lines are the original's line object, the labels show only with no
// menu on top, the editing labels are the sortie panel's own numbers (a range when the units differ). Reads and original calls only;
// no game write; call-site links of its own (the original straight lines in 187E90, the route editor's leg in 7C5000, see install()); the panel's count comes from sortie_days (native_sortie_days.inl).
// UI thread (map tick, routes every 250 ms): every player-force army with somewhere to go (the post target by 2B7450, the relays
// +0x2C.., the main target by 2B7450 on a copy with no relays) gets each leg searched the way 303EA0 does (San14Library mid_r17.cpp,
// pass: only when 234DE0 is 0 and +0x56 is 0; 244D0 route object, a 9580 copy in +0, 185710 count 1, mode 2 for act 0xF else 1; slot
// 0 like the route editor 7C5000 on this thread; 223560; the hex list's 1BFFF0), kept until the army's cell, points, relays, targets
// or the day change, at most 4 ms of rebuilding a refresh (a new turn rebuilds every route). Days: the sortie panel's walk
// (move_days_core.inl) over the joined cells, a relay's label = int(ticks at that cell / 12), the last stop's at the cell before it
// (as the panel). Label positions: 189A40 with the height cache *1BB6D50 (the UI's 4A2CC0 does the same).
// Lines (San14Library rules_movement.md 「지도 경로선 그리기」): one 1944B0 object per leg, made the way 78F3E0 makes it (3F90E0 0xB0;
// [0]=900.0 [1]=10.0 [2]=1 [3]=200.0; 9A20(+0x10); +0xA0 = 0; parameters {width, width x 1200 / 100, 1, 0, .., +0x2C 1.0, +0x3C 1.0,
// +0x40 0xBD10 0xBD10 0 0}; 1944B0(object, cells, n, 0, 0, parameters)), the width 188E20(EAF0()) (rebuilt once the zoom has stood
// for 150 ms), 140C0(object+0x10, 1) = 12DB0's second material for the army under the mouse, else 0. Nothing draws them by itself:
// the original submits its objects every frame with 1969F0 (CGameState's slot 5 44D210 through 1887C0/188780; 735610). The local525
// measurement found that thread (37096, also the editor's 7CDE00) differs from the map tick's (49308), so our submit is a call-site link
// at 44D210+0x516: 1887C0 as the original, then our lines, under one lock with the tick (scene_draw). They lie in the 3D scene: menus and windows cover them. 1944B0 counts a ring at both end cells (12910 list p4, kind 0;
// see make_line; ours move to our own list, rings()) that free_line releases there. Objects are made while CUserStrategyState is on top with no modal (572480),
// and for the armies the junction boxes name while the route editor is on top (hl1210-44); another top state or a modal frees them at
// the next tick (free_line, then 3F9170 0xB0 like 7C7D20; the poll keeps ticking while the user state is anywhere in the stack). The
// rings: scene_submit draws our list (12CA0) every frame. When the user state leaves the stack (the turn's end) no tick runs: the objects stay, not
// submitted, until the next player turn rebuilds them (route_display_gap logs it).
// Editing labels: the panel's own per-unit walk (sortie_days::days): the ticks at each cell of its joined route (7C7350:
// each leg without its last cell) and its 「이동 N일 소요」. Relays = the cells where a leg the route editor searched (leg_site, inside
// 7C5000) ends and another starts, label = int(ticks there / 12); the destination (the leg leaving the last relay) gets the panel's
// days; units that differ get 「least~most일」.
// Present thread (overlay row route_display, before the army pictures): camera ViewProj as army_label, labels from one GDI-drawn
// atlas; the map labels only while a map tick in the last 250 ms found the idle map (CUserStrategyState on top, no modal), the
// editing labels only while one found the route editor on top (the top state of its last leg search or of the panel's last count)
// with no modal. Off = nothing searched, nothing drawn.
#include <d3d11.h>
#include <cmath>
#include <cwchar>
#include <algorithm>
#include <unordered_map>
#include "move_days_core.inl"
#include "route_display_rules.h"
#include "route_display_vs.h"
#include "route_display_ps.h"
#include "build_retry.h"
#include "fail_note.h"
namespace route_display {
static constexpr unsigned kArmies=500,kLegs=7,kMaxCells=4096,kMaxVerts=6000,kSubmitCells=40000;
struct Label {float pos[3];unsigned cell;unsigned char kind;wchar_t text[64];};   // kind 0 relay, 1 arrival, 2 editing, 3 arrival (bright)
struct Snapshot {std::vector<Label> labels;};
static SRWLOCK lock=SRWLOCK_INIT;   // shown, edit_labels
static Snapshot shown;               // the map labels
static std::vector<Label> edit_labels;
static volatile LONG generation,edit_generation,has_any,edit_any,broken,presents;   // presents: needs() calls (one a Present while labels exist)
// hl1210-44 (「부대선택해서 선그릴때. 경로 겹치는 부대 선도 보여줬으면」): while the route editor is on top, the armies its junction boxes name
// keep their grey lines (edit_meet, filled by edit_junctions on the UI thread); edit_mode is set by the tick, read by the scene submit
// under route_lock.
static std::vector<unsigned> edit_meet;static bool edit_mode;
static bool quiet;   // the 부대 배치 window is open (native_group_board.inl): one officer's line at a time, no line of another army
static volatile LONG64 map_seen,edit_seen;   // GetTickCount64 of the last map tick that found the idle map / the route editor on top
// ---------------------------------------------------------------- UI thread
static bool cell_world(unsigned cell,float out[3]) {
    const unsigned at=GA(GA_1BB6D50);
    Obj cache=at?pointer(image,at):nullptr;
    if(!cache || cell>=48400)return false;
    alignas(16) float p[4]={};
    fn<void(__fastcall *)(Obj,unsigned,float *)>(GA(GA_189A40))(cache,cell,p);
    if(!std::isfinite(p[0]) || !std::isfinite(p[1]) || !std::isfinite(p[2]))return false;
    out[0]=p[0];out[1]=p[1];out[2]=p[2];return true;
}
using Search=std::uint64_t(__fastcall *)(Obj,Obj,unsigned,Obj,int,unsigned,unsigned);
// One leg, the 303EA0 way. out = the cells from 'from' to 'to' (both included).
static bool leg(Obj army,unsigned from,unsigned to,std::vector<unsigned> &out) {
    out.clear();
    if(from>=48400 || to>=48400 || from==to)return false;
    alignas(16) unsigned char route[0x40]={};
    alignas(16) unsigned char copy[0x400];
    struct Path {const unsigned *cells;int count;int pad;} path={nullptr,0,0};
    unsigned goal=to;
    fn<void(__fastcall *)(Obj)>(GA(GA_244D0))(route);
    fn<Obj(__fastcall *)(Obj,Obj)>(GA(GA_9580))(copy,army);
    *reinterpret_cast<Obj *>(route)=copy;
    const unsigned mode=army[0x37]==0xF?2u:1u;
    const std::uint64_t found=fn<Search>(GA(GA_185710))(reinterpret_cast<Obj>(&path),route,from,reinterpret_cast<Obj>(&goal),1,mode,0);
    if((found&0xFFFFFFFFu) && path.cells && path.count>=2 && path.count<=static_cast<int>(kMaxCells))out.assign(path.cells,path.cells+path.count);
    fn<void(__fastcall *)(Obj)>(GA(GA_223560))(copy);
    *reinterpret_cast<Obj *>(route+0x18)=image+GA(GA_1346670);   // 303EA0's inlined destructor of the route object's hex list
    fn<void(__fastcall *)(Obj)>(GA(GA_1BFFF0))(route+0x18);
    if(!out.empty() && out.front()!=from)out.clear();
    return !out.empty();
}
// The day at stop k: entering it, except the last stop, which counts to the cell before it like the sortie panel (7C7350 joins the
// editor's legs without each leg's last cell, so 267D90 never enters the destination).
static unsigned last_index(const std::vector<unsigned> &ends,size_t k) {const unsigned e=ends[k];return k+1==ends.size() && e>0?e-1:e;}
struct Route {Obj army=nullptr;unsigned key[8]={};bool ok=false,home=false;   // home: still on its own base's cell (2CB6C0), report1222-12
              std::vector<unsigned> cells,ends;std::vector<int> days;
              std::vector<int> cell_days;   // hl1210-23: the day each cell is entered (the junction labels)
              std::vector<float> stop_pos;std::wstring name;
              std::vector<Obj> lines;std::vector<unsigned> line_cells;float line_width=0;unsigned line_mat=1,line_p4=1;   // the 1944B0 objects, one per leg
              unsigned logged=0;};   // hl1210-20: the order signature last logged
static std::vector<Route> *routes;   // index = army id
static Obj routes_root;
static ULONGLONG next_refresh;
static unsigned last_hover;
static bool dirty;
#ifndef NO_RUNTIME_LOG
static unsigned stat_routes,stat_searches,stat_fail,stat_max_us;static ULONGLONG stat_next;
static volatile LONG army_logged;
#endif
static int day_now(Obj root) {
    Obj context=pointer(root,0x871E8);if(!context)return -1;
    Obj d=context+0x34;
    return (static_cast<int>(*reinterpret_cast<short *>(d))*12+static_cast<signed char>(d[2]))*30+static_cast<signed char>(d[3])-31;
}
static void make_key(Obj a,int day,unsigned (&k)[8]) {
    k[0]=word(a,0x2A)|static_cast<unsigned>(word(a,0x14))<<16;
    k[1]=word(a,0x2C)|static_cast<unsigned>(word(a,0x2E))<<16;
    k[2]=word(a,0x30)|static_cast<unsigned>(word(a,0x32))<<16;
    k[3]=word(a,0x34)|static_cast<unsigned>(a[0x37])<<16|static_cast<unsigned>(a[0x38])<<24;
    k[4]=word(a,0x3A)|static_cast<unsigned>(a[0x3C])<<16;
    k[5]=word(a,0x3E)|static_cast<unsigned>(word(a,0x12))<<16;
    k[6]=static_cast<unsigned>(day);k[7]=0;
}
static std::wstring leader_name(Obj a) {
    const unsigned id=word(a,0x12);
    Obj p=id<6000?table(0x158,id,6000):nullptr;
    const wchar_t *n=valid(p)?fn<const wchar_t *(__fastcall *)(Obj)>(GA(GA_230950))(p):nullptr;
    return n?std::wstring(n):std::wstring();
}
// The army's stops in order: the post target (chase, provocation), the relays, the main target. post / main = the two 2B7450 answers
// (0xFFFF = none), for the diagnostic.
static unsigned stops(Obj a,unsigned (&pts)[kLegs],unsigned &post,unsigned &main) {
    unsigned n=0;post=main=0xFFFF;
    if(a[0x3C]!=0xFF) {const unsigned t=fn<unsigned(__fastcall *)(Obj)>(GA(GA_2B7450))(a);post=t&0xFFFF;if(t<48400)pts[n++]=t;}
    for(unsigned i=0;i<5 && n<kLegs;++i) {const unsigned w=word(a,0x2C+i*2);if(w>=48400)break;if(!n || pts[n-1]!=w)pts[n++]=w;}
    alignas(16) unsigned char copy[0x400];
    fn<Obj(__fastcall *)(Obj,Obj)>(GA(GA_9580))(copy,a);
    copy[0x3C]=0xFF;for(unsigned i=0;i<5;++i)*reinterpret_cast<unsigned short *>(copy+0x2C+i*2)=48400;
    const unsigned t=fn<unsigned(__fastcall *)(Obj)>(GA(GA_2B7450))(copy);
    fn<void(__fastcall *)(Obj)>(GA(GA_223560))(copy);
    main=t&0xFFFF;
    if(t<48400 && n<kLegs && (!n || pts[n-1]!=t))pts[n++]=t;
    return n;
}
#ifndef NO_RUNTIME_LOG
// 2026-12-10 hl1210-40 (「추측하지말고 … 진단코드를 넣어서 원작 함수가 호출될때 측정하던지」): measurement of the original's line objects
// and ours in one run. Sources: 1 the route editor (7C6C00 -> 1944B0, 7CDE00 -> 1969F0), 2 the idle map's selected straight lines
// (18B750 -> 1944B0, 1887C0 -> 1969F0), 3 the foothold screen (78F3E0 -> 1944B0, 735610 -> 1969F0), 4 our grey lines (step 900), 5 our
// yellow line (300), 6 the owner 441FE0's other list (188780 -> 1969F0). Every caller of 1944B0 and of 1969F0 is covered.
// route_display_probe_build (source | p4 << 4 | p5 << 8 | cells << 16, quads (+0x88) | quads whose centre is below the ground << 16,
//   lowest vertex height above the ground (int16) | lowest quad-centre height above the ground (int16) << 16): first 40 a source;
// route_display_probe_param (source | [0] spacing << 8, [3] lift | width x 100 << 16, mean vertex height above the ground): with it;
// route_display_probe_submit (source | material << 8 | thread << 16, scene layer *27D4258+0xD8 (low 32), its list +0x20 (low 32)):
//   when one of them changes for that source (first 60). Ground = BAAF50(3FF3C0(*27D4258, 14DAE0()+0x210), x, z), as 1944B0 reads it.
static float probe_ground(float x,float z) {
    Obj scene=pointer(image,GA(GA_27D4258));Obj app=fn<Obj(__fastcall *)()>(GA(GA_14DAE0))();
    if(!scene || !app)return -1.0e30f;
    Obj t=fn<Obj(__fastcall *)(Obj,Obj)>(GA(GA_3FF3C0))(scene,pointer(app,0x210));
    return t?fn<float(__fastcall *)(Obj,float,float)>(GA(GA_BAAF50))(t,x,z):-1.0e30f;
}
static volatile LONG probe_build_logged[8],probe_submit_logged[8];static unsigned probe_submit_sig[8][3];
static void probe_build_raw(unsigned src,Obj line,unsigned cells,unsigned p4,unsigned p5,float width) {
    if(!line || src>=8 || InterlockedIncrement(&probe_build_logged[src])>40)return;
    Obj seg=pointer(line,0x80);const unsigned quads=dword(line,0x88);
    int lowest=0x7FFF,lowest_centre=0x7FFF;long long sum=0;unsigned below=0,count=0;
    if(seg && quads && quads<20000)for(unsigned i=0;i<quads;++i) {
        float cx=0,cy=0,cz=0;
        for(unsigned v=0;v<4;++v) {
            const float *pt=reinterpret_cast<const float *>(seg+i*0x50+v*0x14);
            const int lift=static_cast<int>(pt[1]-probe_ground(pt[0],pt[2]));
            if(lift<lowest)lowest=lift;
            sum+=lift;++count;cx+=pt[0];cy+=pt[1];cz+=pt[2];
        }
        const int centre=static_cast<int>(cy*0.25f-probe_ground(cx*0.25f,cz*0.25f));
        if(centre<lowest_centre)lowest_centre=centre;
        if(centre<0)++below;
    }
    {   // hl1210-42: the strip 12DB0 really draws (BD3F50(list, +0x70 points, +0x78 count, material)), 0x14 a point (x, y, z, u, v)
        Obj pts=pointer(line,0x70);const unsigned n=dword(line,0x78);
        int low=0x7FFF;long long total=0;unsigned under=0;
        if(pts && n && n<20000)for(unsigned i=0;i<n;++i) {
            const float *pt=reinterpret_cast<const float *>(pts+i*0x14);
            const int lift=static_cast<int>(pt[1]-probe_ground(pt[0],pt[2]));
            if(lift<low)low=lift;
            if(lift<0)++under;
            total+=lift;
        }
        // route_display_probe_strip (source | points << 8, points below the ground, lowest point height above the ground (int16) | mean << 16)
        log_event("route_display_probe_strip",src|(n&0xFFFFFF)<<8,under,
                  (static_cast<unsigned>(low)&0xFFFF)|(static_cast<unsigned>(n?total/static_cast<long long>(n):0)&0xFFFF)<<16);
    }
    const float *obj=reinterpret_cast<const float *>(line);
    log_event("route_display_probe_build",src|(p4&0xF)<<4|(p5&0xFF)<<8|(cells<0xFFFF?cells:0xFFFF)<<16,(quads&0xFFFF)|below<<16,
              (static_cast<unsigned>(lowest)&0xFFFF)|(static_cast<unsigned>(lowest_centre)&0xFFFF)<<16);
    log_event("route_display_probe_param",src|static_cast<unsigned>(obj[0])<<8,(static_cast<unsigned>(obj[3])&0xFFFF)|static_cast<unsigned>(width*100.0f)<<16,
              count?static_cast<unsigned>(sum/static_cast<long long>(count)):0);
}
static void probe_build(unsigned src,Obj line,unsigned cells,unsigned p4,unsigned p5,float width) {
    __try {probe_build_raw(src,line,cells,p4,p5,width);}
    __except(EXCEPTION_EXECUTE_HANDLER) {log_event("route_display_probe_fault",src,1,0);}
}
static void probe_submit(unsigned src,Obj line) {
    if(!line || src>=8)return;
    Obj scene=pointer(image,GA(GA_27D4258));Obj layer=scene?pointer(scene,0xD8):nullptr;Obj list=layer?pointer(layer,0x20):nullptr;
    const unsigned sig[3]={dword(line,0x94),static_cast<unsigned>(reinterpret_cast<uintptr_t>(layer)),static_cast<unsigned>(reinterpret_cast<uintptr_t>(list))};
    if(!memcmp(sig,probe_submit_sig[src],sizeof(sig)))return;
    memcpy(probe_submit_sig[src],sig,sizeof(sig));
    if(InterlockedIncrement(&probe_submit_logged[src])<=60)
        log_event("route_display_probe_submit",src|(sig[0]&0xFF)<<8|(GetCurrentThreadId()&0xFFFF)<<16,sig[1],sig[2]);
}
#endif
// ---- the original's line object (header comment)
// hl1210-43 (「큰 동그라미를 안그려서 묻히는것처럼 보였어」, 「동그라미는 마우스 올리면 노란색으로 바뀌고 마우스내리면 회색으로」): 1944B0's p4 is both
// the line material (140C0) and the mark list of its two end rings (12910(189C30(), point, cell +0xA4/+0xA8, p4, kind)); 12CA0 draws
// list 1 (+0x18/+0x20) with 13180 style 1 (materials +0x410/+0x418, grey like line material 1 +0x408/+0x420) and list 0 with style 0
// (+0x3F0/+0x3F8, yellow like line material 0 +0x3E8/+0x400). Every army's legs are built with p4 1 (grey line, grey rings); the army
// under the mouse is rebuilt with p4 0 (yellow line, yellow rings) and back with 1 when the mouse leaves. 196AD0 releases the rings in
// list 0 only (DBC0(.., 0, kind)), so free_line releases them in the list they were made in. [0] stays 900 (hl1210-38's 300: no change on
// screen, local524).
// hl1210-46 (local527: 「마우스 내렸을때는 큰동그라미를 여전히 안그리는데?」): the original empties that ring list itself: 187E90 calls
// 14920(189C30()) every frame no unit is under the mouse (frees both lists), and the route editor 7CC260 calls CE50(189C30()) (list 1).
// So our rings live in a list of our own (the same object, 98A0 like 189C30's DAT_142144ad8): right after 1944B0 its two global rings
// go back (DBC0, the exact inverse of its 12910 calls), ours are added at the same points (12910 with 1944B0's end points, parameter
// block +0x20 and +0x30), and scene_submit draws our list with 12CA0 every frame, on the idle map and in the route editor.
static Obj ring_list;
static Obj rings() {
    static alignas(16) unsigned char mem[0x40];
    if(!ring_list)ring_list=fn<Obj(__fastcall *)(Obj)>(GA(GA_98A0))(reinterpret_cast<Obj>(mem));
    return ring_list;
}
using RingAdd=void(__fastcall *)(Obj,const void *,unsigned,int,int);
using RingRelease=void(__fastcall *)(Obj,int,int,int);
static Obj make_line(const unsigned *cells,unsigned n,float width,unsigned p4) {
    if(n<2 || !(width>0))return nullptr;
    Obj o=fn<Obj(__fastcall *)(unsigned long long)>(GA(GA_3F90E0))(0xB0);
    if(!o)return nullptr;
    memset(o,0,0xB0);
    auto u=reinterpret_cast<unsigned *>(o);
    u[0]=0x44610000u;u[1]=0x41200000u;u[2]=1;u[3]=0x43480000u;   // 900.0, 10.0, 1, 200.0 (78F3E0, 7D3BF0, 7D8690)
    fn<Obj(__fastcall *)(Obj)>(GA(GA_9A20))(o+0x10);
    u[0x28]=0;   // +0xA0
    alignas(16) unsigned char p[0x50]={};
    auto pf=reinterpret_cast<float *>(p);auto pu=reinterpret_cast<unsigned *>(p);
    pf[0]=width;pf[1]=width*1200.0f/100.0f;pu[2]=1;pf[11]=1.0f;pf[15]=1.0f;pu[16]=0xBD10;pu[17]=0xBD10;
    fn<void(__fastcall *)(Obj,const unsigned *,int,int,int,Obj)>(GA(GA_1944B0))(o,cells,static_cast<int>(n),static_cast<int>(p4),0,p);   // p4: material and ring list; kind 0
    Obj global=fn<Obj(__fastcall *)()>(GA(GA_189C30))(),own=rings();
    const unsigned a=dword(o,0xA4),b=dword(o,0xA8);
    if(global) {   // 1944B0 added both ends unconditionally (12910 x 2): give both back
        fn<RingRelease>(GA(GA_DBC0))(global,static_cast<int>(a),static_cast<int>(p4),0);
        fn<RingRelease>(GA(GA_DBC0))(global,static_cast<int>(b),static_cast<int>(p4),0);
    }
    if(own) {
        fn<RingAdd>(GA(GA_12910))(own,p+0x20,a,static_cast<int>(p4),0);
        fn<RingAdd>(GA(GA_12910))(own,p+0x30,b,static_cast<int>(p4),0);
    }
    return o;
}
static void free_line(Obj o,unsigned p4) {   // 196AD0's shape: 14AB0, then both rings back, from our list and the list p4 they were made in
    fn<void(__fastcall *)(Obj)>(GA(GA_14AB0))(o+0x10);
    if(Obj own=rings()) {
        fn<RingRelease>(GA(GA_DBC0))(own,static_cast<int>(dword(o,0xA4)),static_cast<int>(p4),0);
        fn<RingRelease>(GA(GA_DBC0))(own,static_cast<int>(dword(o,0xA8)),static_cast<int>(p4),0);
    }
    fn<void(__fastcall *)(Obj,unsigned long long)>(GA(GA_3F9170))(o,0xB0);
}
// 2026-12-10 hl1210-22: every line takes material 1, the one the route editor uses in its modes 1/3 (7E8440 -> 7CDE00 196AA0), so the
// map lines look like the editor's (material 0, the idle map's own straight lines, sank into hills: local518 pictures; local520 picture:
// material 1 stays on top of hills). hl1210-37 (「마우스오버할때 선을 그냥 회색에서 노랑으로 바꾸는건 안돼?」): the army under the mouse takes
// material 0, as the route editor turns the selected unit's own lines yellow (7E8440 modes 0/2 -> 7CDE00 -> 196AA0 = 140C0 before
// 1969F0): the same 1944B0 object and parameters (7C6C00: 900/10/1/200, width, width*12, 48400 ends), only the material differs.
static void set_material(Route &r,unsigned m) {
    for(Obj o:r.lines)fn<void(__fastcall *)(Obj,unsigned)>(GA(GA_140C0))(o+0x10,m);
    r.line_mat=m;
}
static unsigned line_count;   // live objects
static void drop_lines(Route &r) {
    for(Obj o:r.lines)if(o) {free_line(o,r.line_p4);--line_count;}
    r.lines.clear();r.line_cells.clear();r.line_width=0;
}
static void drop_all_lines() {
    if(!line_count || !routes)return;
    for(Route &r:*routes)if(!r.lines.empty())drop_lines(r);
}
static void make_lines(Route &r,float width,unsigned p4) {
    drop_lines(r);
    for(size_t k=0;k<r.ends.size();++k) {
        const unsigned from=k?r.ends[k-1]:0,to=r.ends[k];
        if(to<=from || to>=r.cells.size())continue;
        const unsigned n=to-from+1;
        Obj o=make_line(&r.cells[from],n,width,p4);
        if(!o)continue;
#ifndef NO_RUNTIME_LOG
        probe_build(p4?4u:5u,o,n,p4,0,width);
#endif
        r.lines.push_back(o);r.line_cells.push_back(n);++line_count;
    }
    r.line_width=width;r.line_p4=p4;r.line_mat=p4;
}
// 2026-12-10 hl1210-51..53 (「가장 가까운상태에서 줌아웃 5번한건데 이때부터는 안보였으면」, 「사라졌다가 줌인하면 다시 보이게」): the camera's zoom
// step EAF0 (0 nearest .. 6; 188E20's table 100 100 150 250 450 600 600) at kHideLevel or farther hides the lines, the rings and the
// labels; the line objects stay, so zooming back in shows them at once. Read by the map tick, read by the scene submit and the overlay.
static constexpr int kHideLevel=5;
static volatile LONG zoom_far;
static int zoom_level() {
    Obj cam=fn<Obj(__fastcall *)()>(GA(GA_110D0))();
    return cam?fn<int(__fastcall *)(Obj)>(GA(GA_EAF0))(cam):0;
}
static float zoom_width() {
    Obj cam=fn<Obj(__fastcall *)()>(GA(GA_110D0))();
    if(!cam)return 0;
    const int level=fn<int(__fastcall *)(Obj)>(GA(GA_EAF0))(cam);   // 78F3E0 passes the camera; EAF0 reads its own
    return fn<float(__fastcall *)(int)>(GA(GA_188E20))(level);
}
#ifndef NO_RUNTIME_LOG
static unsigned stat_ticks,stat_submits,stat_guard,stat_capped,stat_submit_max_us,stat_built,stat_build_max_us;
static ULONGLONG stat_line_next;
static unsigned native_mask=~0u;static volatile LONG native_logged,line_logged,width_logged,submit_logged,hover_logged;
// route_display_native (bits: 1 *27D4258, 2 its +0xD8 (1969F0's scene), 4 that +0x20 (12DB0's batch), 8/16 110D0()+0x3E8/+0x400
// (material 0), 32/64 +0x408/+0x420 (material 1, the army under the mouse); live objects, armies with a route): when the bits change.
// 1969F0 and 12DB0 draw nothing when one of their bits is 0.
static void native_check() {
    unsigned mask=0;
    const unsigned at=GA(GA_27D4258);Obj root=at?pointer(image,at):nullptr;Obj scene=root?pointer(root,0xD8):nullptr;
    if(root)mask|=1;if(scene)mask|=2;if(scene && pointer(scene,0x20))mask|=4;
    Obj cam=fn<Obj(__fastcall *)()>(GA(GA_110D0))();
    if(cam) {if(pointer(cam,0x3E8))mask|=8;if(pointer(cam,0x400))mask|=16;if(pointer(cam,0x408))mask|=32;if(pointer(cam,0x420))mask|=64;}
    if(mask==native_mask)return;
    native_mask=mask;
    unsigned armies=0;if(routes)for(const Route &r:*routes)if(r.ok)++armies;
    if(InterlockedIncrement(&native_logged)<=40)log_event("route_display_native",mask,line_count,armies);
}
#endif
static void build(Obj a,Route &r,unsigned id) {
    drop_lines(r);
    r.ok=false;r.home=GA(GA_2CB6C0) && fn<int(__fastcall *)(Obj)>(GA(GA_2CB6C0))(a)!=0;r.cells.clear();r.ends.clear();r.days.clear();r.stop_pos.clear();r.cell_days.clear();
    // 303EA0 searches only for an army that 234DE0 does not hold back and whose +0x56 is 0
    const unsigned held=fn<unsigned(__fastcall *)(Obj)>(GA(GA_234DE0))(a);
    unsigned pts[kLegs]={},post=0xFFFF,main=0xFFFF,n=0,searched=0;
    if(!held && a[0x56]==0) {
        n=stops(a,pts,post,main);
        unsigned from=word(a,0x2A);std::vector<unsigned> part;
        for(unsigned i=0;i<n;++i) {
            if(pts[i]==from)continue;
            if(!leg(a,from,pts[i],part)) {
#ifndef NO_RUNTIME_LOG
                ++stat_fail;
#endif
                break;
            }
#ifndef NO_RUNTIME_LOG
            ++stat_searches;
#endif
            ++searched;
            if(r.cells.empty())r.cells=part;else r.cells.insert(r.cells.end(),part.begin()+1,part.end());
            r.ends.push_back(static_cast<unsigned>(r.cells.size()-1));from=pts[i];
            if(r.cells.size()>kMaxCells)break;
        }
    }
    bool walked=false;move_days::State s;move_days::Fail f;
    if(r.cells.size()>=3) {   // standing, or next to its target: no line
        alignas(16) unsigned char copy[0x400];
        move_days::begin(copy,a,r.cells.back(),s);
        std::vector<unsigned long long> at(r.cells.size());
        walked=move_days::walk(copy,r.cells.data(),r.cells.size(),s,at.data(),f);
        move_days::end(copy);
        if(walked) {
            for(size_t k=0;k<r.ends.size();++k)r.days.push_back(move_days::days_of(at[last_index(r.ends,k)]));
            r.cell_days.resize(r.cells.size());
            for(size_t i=0;i<r.cells.size();++i)r.cell_days[i]=move_days::days_of(at[i]);
            r.stop_pos.resize(r.ends.size()*3);
            bool placed=true;
            for(size_t k=0;k<r.ends.size() && placed;++k)placed=cell_world(r.cells[r.ends[k]],&r.stop_pos[k*3]);
            if(placed) {r.name=leader_name(a);r.ok=true;}
        }
    }
#ifndef NO_RUNTIME_LOG
    // hl1210-20 (map labels 2/3/3일 after the order, the panel 10/15/15): a rebuild whose order signature (act, targets, relays, the two
    // 2B7450 answers, legs, ok, held; not the cell or the day) differs from the army's last logged one; four lines, first 400:
    // route_display_army (id | act +0x37 << 16 | main kind +0x38 << 24, cell +0x2A | main number +0x3A << 16, post kind +0x3C | post
    //   number +0x3E << 8),
    // route_display_stops (relay 1 +0x2C | relay 2 << 16, relay 3 | relay 4 << 16, relay 5 | id << 16),
    // route_display_targets (2B7450 post | 2B7450 main << 16 (0xFFFF none), stops | legs searched << 8 | legs found << 16 | ok << 24 |
    //   held (234DE0 / +0x56) << 25, cells | last day << 16),
    // route_display_walk (id | walk failure (move_days Fail.why) << 16 | walked << 24, total ticks, the last step's points | its cost
    //   << 16): with the panel's route_display_edit, the same cells and other days point at the speed, other cells at the route.
    unsigned sig=2166136261u;
    const unsigned order[]={static_cast<unsigned>(a[0x37]),static_cast<unsigned>(a[0x38]),static_cast<unsigned>(word(a,0x3A)),
                            static_cast<unsigned>(a[0x3C]),static_cast<unsigned>(word(a,0x3E)),static_cast<unsigned>(word(a,0x2C)),
                            static_cast<unsigned>(word(a,0x2E)),static_cast<unsigned>(word(a,0x30)),static_cast<unsigned>(word(a,0x32)),
                            static_cast<unsigned>(word(a,0x34)),post,main,n,searched,static_cast<unsigned>(r.ends.size()),r.ok?1u:0u,
                            held || a[0x56]?1u:0u};
    for(unsigned v:order)sig=(sig^v)*16777619u;
    if(!sig)sig=1;
    if(diagnostic_logging && sig!=r.logged && InterlockedAdd(&army_logged,4)<=400) {
        r.logged=sig;
        log_event("route_display_army",id|static_cast<unsigned>(a[0x37])<<16|static_cast<unsigned>(a[0x38])<<24,
                  word(a,0x2A)|static_cast<unsigned>(word(a,0x3A))<<16,static_cast<unsigned>(a[0x3C])|static_cast<unsigned>(word(a,0x3E))<<8);
        log_event("route_display_stops",word(a,0x2C)|static_cast<unsigned>(word(a,0x2E))<<16,word(a,0x30)|static_cast<unsigned>(word(a,0x32))<<16,
                  word(a,0x34)|id<<16);
        log_event("route_display_targets",post|main<<16,
                  (n&0xFF)|(searched&0xFF)<<8|static_cast<unsigned>(r.ends.size()&0xFF)<<16|(r.ok?1u<<24:0u)|(held || a[0x56]?1u<<25:0u),
                  static_cast<unsigned>(r.cells.size()&0xFFFF)|static_cast<unsigned>((r.days.empty()?0:r.days.back())&0xFFFF)<<16);
        log_event("route_display_walk",id|(f.why&0xFF)<<16|(walked?1u<<24:0u),static_cast<unsigned>(s.ticks>0xFFFFFFFFull?0xFFFFFFFFull:s.ticks),
                  static_cast<unsigned>(f.points&0xFFFF)|static_cast<unsigned>(f.cost&0xFFFF)<<16);
    }
#else
    (void)id;(void)searched;(void)held;(void)post;(void)main;
#endif
}
// ---- the route editor's legs and the panel's count
struct Leg {unsigned from,to;};
static std::vector<Leg> *legs;
static Obj edit_state;   // the top state when the route editor last searched a leg (7C5000)
static bool legs_changed;
static move_days::RoutePanel *panel;   // the last count copied from the combat DLL
static unsigned panel_seq;
static unsigned edit_hash;   // the published editing labels (the editor counts every frame: publish only a change)
#ifndef NO_RUNTIME_LOG
static volatile LONG edit_logged;
#endif
static Obj state_manager() {return fn<Obj(__fastcall *)()>(GA(GA_11040))();}
static Obj top_of(Obj m) {   // as advisor_briefing::top_state: count +0x10, states +0x20
    if(!m)return nullptr;
    const auto count=*reinterpret_cast<const unsigned long long *>(m+0x10);
    Obj states=pointer(m,0x20);return states && count && count<=256?pointer(states,static_cast<unsigned>((count-1)*8)):nullptr;
}
static void note_leg_raw(unsigned start,unsigned goal) {   // UI thread, inside 7C5000
    Obj top=top_of(state_manager());
    if(!legs)legs=new std::vector<Leg>;
    if(top!=edit_state || legs->size()>64) {legs->clear();edit_state=top;}
    for(size_t i=0;i<legs->size();++i)if((*legs)[i].from==start) {legs->erase(legs->begin()+static_cast<std::ptrdiff_t>(i));break;}
    legs->push_back({start,goal});legs_changed=true;
}
static void note_leg(Obj result,Obj ctx,unsigned start,Obj goals) {   // leg_site, inside 7C5000
    if(!mod_features.route_display || broken || !result || !ctx || !goals)return;
    __try {note_leg_raw(start,*reinterpret_cast<const unsigned *>(goals));}
    __except(fail_note::fault("route_display.leg",GetExceptionInformation())) {if(!InterlockedExchange(&broken,1))log_event("route_display_broken",1,0,0);}
}
static void publish_edit(std::vector<Label> &&out) {
    const bool any=!out.empty();
    AcquireSRWLockExclusive(&lock);edit_labels=std::move(out);ReleaseSRWLockExclusive(&lock);
    InterlockedIncrement(&edit_generation);InterlockedExchange(&edit_any,any?1:0);
}
static void end_edit() {
    if(legs)legs->clear();
    edit_state=nullptr;legs_changed=false;edit_hash=0;edit_meet.clear();
    if(InterlockedCompareExchange(&edit_any,0,0))publish_edit({});
}
static void edit_junctions(std::vector<Label> &out,const move_days::RoutePanel &p,unsigned dest,unsigned final_days);
static void edit_labels_from_panel() {
    using P=move_days::RoutePanel;
    std::vector<Label> out;
    const P &p=*panel;
    unsigned lo_final=~0u,hi_final=0,relays=0;
    if(p.units && p.units<=P::kUnits && p.cells>=2 && p.cells<=P::kCells) {
        auto from=[&](unsigned c) {if(legs)for(const Leg &l:*legs)if(l.from==c)return true;return false;};
        auto to=[&](unsigned c) {if(legs)for(const Leg &l:*legs)if(l.to==c)return true;return false;};
        auto text=[](wchar_t (&t)[64],unsigned lo,unsigned hi) {
            if(lo==hi)swprintf_s(t,L"%u일",lo);else swprintf_s(t,L"%u~%u일",lo,hi);
        };
        unsigned last=p.cell[0];
        for(unsigned i=1;i<p.cells;++i) {
            const unsigned c=p.cell[i];
            if(!from(c) || !to(c))continue;
            unsigned lo=~0u,hi=0;
            for(unsigned u=0;u<p.units;++u)if(p.same[u]) {
                const unsigned d=static_cast<unsigned>(move_days::days_of(p.ticks[u][i]));lo=(std::min)(lo,d);hi=(std::max)(hi,d);
            }
            if(lo==~0u)continue;
            Label L{};if(!cell_world(c,L.pos))continue;
            L.cell=c;L.kind=2;text(L.text,lo,hi);out.push_back(L);last=c;++relays;
        }
        unsigned dest=~0u;
        if(legs)for(const Leg &l:*legs)if(l.from==last)dest=l.to;
        if(dest>=48400)dest=p.cell[p.cells-1];
        for(unsigned u=0;u<p.units;++u) {lo_final=(std::min)(lo_final,p.days[u]);hi_final=(std::max)(hi_final,p.days[u]);}
        Label L{};
        if(cell_world(dest,L.pos)) {L.cell=dest;L.kind=2;text(L.text,lo_final,hi_final);out.push_back(L);}
        edit_junctions(out,p,dest,lo_final);
    }
    unsigned h=2166136261u^static_cast<unsigned>(out.size());
    for(const Label &l:out) {h=(h^l.cell)*16777619u;for(const wchar_t *t=l.text;*t;++t)h=(h^static_cast<unsigned>(*t))*16777619u;}
    if(h==edit_hash)return;
    edit_hash=h;
#ifndef NO_RUNTIME_LOG
    // route_display_edit (units | relays labelled << 8 | legs kept << 16, the panel's least days | most << 16, joined cells | units
    // that walked another route << 16): when the labels change (first 200).
    if(InterlockedIncrement(&edit_logged)<=200) {
        unsigned other=0;for(unsigned u=0;u<p.units && u<P::kUnits;++u)if(!p.same[u])++other;
        log_event("route_display_edit",(p.units&0xFF)|(relays&0xFF)<<8|static_cast<unsigned>((legs?legs->size():0)&0xFF)<<16,
                  (lo_final==~0u?0:lo_final&0xFFFF)|(hi_final&0xFFFF)<<16,(p.cells&0xFFFF)|other<<16);
    }
#endif
    publish_edit(std::move(out));
}
static bool panel_pending;static ULONGLONG panel_moved;
static void edit_tick(Obj top,Obj modal,bool user_top,ULONGLONG now) {
    if(user_top || !top) {if(edit_state || InterlockedCompareExchange(&edit_any,0,0))end_edit();return;}   // the editor closed
    if(!panel)panel=new move_days::RoutePanel();
    const unsigned seq=sortie_days::route_panel(move_days::RoutePanel::kVersion,panel_seq,panel);
    const bool fresh=seq && seq!=panel_seq;panel_seq=seq;
    // the editor counts one unit a frame (local518 log: 1, 2, 3 units in a row), so the labels wait until the count stood 40 ms
    if(fresh || legs_changed) {legs_changed=false;panel_pending=true;panel_moved=now;}
    const bool editor=top==edit_state || (seq && panel->state==reinterpret_cast<unsigned long long>(top));
    if(!editor || modal)return;   // another screen above the editor: the labels lapse after 250 ms
    if(panel_pending && now-panel_moved>=40 && seq && panel->state==reinterpret_cast<unsigned long long>(top)) {panel_pending=false;edit_labels_from_panel();}
    InterlockedExchange64(&edit_seen,static_cast<LONG64>(now));
}
// 2026-12-10 hl1210-23 (「경유점이나 경로가 겹친다면 겹치는 첫지점에 빠른순서대로 무장1 N일 무장2 M일」), hl1210-34 (「박스 보여주는건 해당부대
// 클릭했을때만」): one stack a cell. On the idle map every arrival; in the route editor of one army, the first cell its route shares with
// each other army's route, carry 「이름 N일」 entries (N = the day that army enters
// the cell; the destination keeps the panel's day), one box each, fastest at the bottom, four at most (three and 「외 N명」 past four). Two routes that leave one cell
// together meet at their first shared stop instead (the same city: local518 armies 2 and 4), or not at all when they split before one.
struct Entry {unsigned id;int day;};
static int day_at(const Route &r,size_t i) {return i+1==r.cells.size()?r.days.back():r.cell_days[i];}
static void meet(const Route &a,const Route &b,const std::unordered_map<unsigned,unsigned> &ia,size_t &i,size_t &j) {
    i=j=~size_t(0);
    size_t p=0;while(p<a.cells.size() && p<b.cells.size() && a.cells[p]==b.cells[p])++p;
    if(p) {   // left together: the first stop of either inside the shared part
        size_t best=~size_t(0);
        for(unsigned e:a.ends)if(e>0 && e<p)best=(std::min)(best,static_cast<size_t>(e));
        for(unsigned e:b.ends)if(e>0 && e<p)best=(std::min)(best,static_cast<size_t>(e));
        if(best!=~size_t(0)) {i=j=best;return;}
    }
    const size_t from=(std::max)(p,static_cast<size_t>(1));
    for(size_t k=from;k<b.cells.size();++k) {
        auto it=ia.find(b.cells[k]);
        if(it!=ia.end() && it->second>=from) {i=it->second;j=k;return;}
    }
}
static void publish(unsigned hover) {
    Snapshot s;
    if(routes) {
        std::vector<unsigned> ids;
        for(unsigned id=1;id<=kArmies;++id) {
            const Route &r=(*routes)[id];
            if(r.army && r.ok && !r.days.empty() && r.stop_pos.size()==r.ends.size()*3 && r.cell_days.size()==r.cells.size())ids.push_back(id);
        }
        std::unordered_map<unsigned,std::vector<Entry>> at;   // cell -> entries
        auto add=[&](unsigned cell,unsigned id,int day) {
            auto &v=at[cell];
            for(Entry &e:v)if(e.id==id) {if(day<e.day)e.day=day;return;}
            v.push_back({id,day});
        };
        for(unsigned id:ids)if(route_display_rules::shown(true,(*routes)[id].home,id,hover))add((*routes)[id].cells.back(),id,(*routes)[id].days.back());
        // report1222-8: only the army under the mouse; report1222-12: and those still on their own base. hl1210-34: the idle map shows its destination and relays; the meeting boxes come with the route editor of one army
        for(auto &c:at) {   // hl1210-32 「빠른부대가 아래부터 쌓여야지」: one box an army, fastest first = the lowest box (draw stacks upwards)
            std::vector<Entry> &v=c.second;
            std::sort(v.begin(),v.end(),[](const Entry &l,const Entry &r){return l.day!=r.day?l.day<r.day:l.id<r.id;});
            float pos[3];
            if(!cell_world(c.first,pos))continue;
            const size_t shown_n=v.size()>4?3:v.size();
            for(size_t k=0;k<shown_n;++k) {
                const Route &r=(*routes)[v[k].id];
                Label a{};memcpy(a.pos,pos,sizeof(pos));a.cell=c.first;a.kind=v[k].id==hover?3:1;
                _snwprintf_s(a.text,_countof(a.text),_TRUNCATE,L"%ls %d일",r.name.empty()?L"부대":r.name.c_str(),v[k].day);
                s.labels.push_back(a);
            }
            if(v.size()>shown_n) {
                Label a{};memcpy(a.pos,pos,sizeof(pos));a.cell=c.first;a.kind=1;
                for(size_t k=shown_n;k<v.size();++k)if(v[k].id==hover)a.kind=3;
                _snwprintf_s(a.text,_countof(a.text),_TRUNCATE,L"외 %u명",static_cast<unsigned>(v.size()-shown_n));
                s.labels.push_back(a);
            }
        }
        if(hover && hover<=kArmies) {   // the relays of the army under the mouse, unless its entry is already on that cell
            const Route &r=(*routes)[hover];
            if(r.army && r.ok && r.stop_pos.size()==r.ends.size()*3)for(size_t k=0;k+1<r.ends.size() && k<r.days.size();++k) {
                const unsigned cell=r.cells[r.ends[k]];
                auto it=at.find(cell);bool there=false;
                if(it!=at.end())for(const Entry &e:it->second)there=there || e.id==hover;
                if(there)continue;
                Label w{};memcpy(w.pos,&r.stop_pos[k*3],sizeof(w.pos));w.cell=cell;w.kind=0;
                swprintf_s(w.text,L"%d일",r.days[k]);s.labels.push_back(w);
            }
        }
    }
    const bool any=!s.labels.empty();
    AcquireSRWLockExclusive(&lock);shown=std::move(s);ReleaseSRWLockExclusive(&lock);
    InterlockedIncrement(&generation);InterlockedExchange(&has_any,any?1:0);
}
// the route being edited (the panel's joined cells, each cell's day = the fastest counted unit) against the stored route of every
// other player army (the army standing on the edited route's first cell is the edited one: one army a hex)
static void edit_junctions(std::vector<Label> &out,const move_days::RoutePanel &p,unsigned dest,unsigned final_days) {
    if(!routes || p.cells<2 || p.cells>move_days::RoutePanel::kCells)return;
    Route a;
    a.cells.assign(p.cell,p.cell+p.cells);
    a.cell_days.resize(p.cells,0);
    for(unsigned i=0;i<p.cells;++i) {
        int best=-1;
        for(unsigned u=0;u<p.units && u<move_days::RoutePanel::kUnits;++u)if(p.same[u]) {
            const int d=move_days::days_of(p.ticks[u][i]);if(best<0 || d<best)best=d;
        }
        a.cell_days[i]=best<0?0:best;
    }
    if(dest<48400 && dest!=a.cells.back()) {a.cells.push_back(dest);a.cell_days.push_back(static_cast<int>(final_days));}
    if(legs)for(unsigned k=1;k+1<a.cells.size();++k)for(const Leg &l:*legs)if(l.to==a.cells[k] && l.from!=a.cells[k]) {a.ends.push_back(k);break;}
    a.ends.push_back(static_cast<unsigned>(a.cells.size()-1));
    a.days.assign(1,static_cast<int>(final_days));
    std::unordered_map<unsigned,unsigned> ia;
    for(unsigned k=0;k<a.cells.size();++k)ia.emplace(a.cells[k],k);
    std::wstring self=L"이 부대";
    edit_meet.clear();
    std::unordered_map<unsigned,std::vector<Entry>> at;
    auto add=[&](unsigned cell,unsigned id,int day) {
        auto &v=at[cell];
        for(Entry &e:v)if(e.id==id) {if(day<e.day)e.day=day;return;}
        v.push_back({id,day});
    };
    if(!quiet)for(unsigned id=1;id<=kArmies;++id) {
        const Route &b=(*routes)[id];
        if(!b.army || !b.ok || b.days.empty() || b.cell_days.size()!=b.cells.size() || b.cells.empty())continue;
        if(b.cells[0]==a.cells[0]) {if(!b.name.empty())self=b.name;continue;}
        size_t i,j;meet(a,b,ia,i,j);
        if(i==~size_t(0))continue;
        add(a.cells[i],0,day_at(a,i));add(b.cells[j],id,day_at(b,j));
        edit_meet.push_back(id);
    }
    for(auto &c:at) {
        std::vector<Entry> &v=c.second;
        std::sort(v.begin(),v.end(),[](const Entry &l,const Entry &r){return l.day!=r.day?l.day<r.day:l.id<r.id;});
        float pos[3];
        if(!cell_world(c.first,pos))continue;
        const size_t shown_n=v.size()>4?3:v.size();
        for(size_t k=0;k<shown_n;++k) {
            Label L{};memcpy(L.pos,pos,sizeof(pos));L.cell=c.first;L.kind=v[k].id?1:3;
            const std::wstring &n=v[k].id?(*routes)[v[k].id].name:self;
            _snwprintf_s(L.text,_countof(L.text),_TRUNCATE,L"%ls %d일",n.empty()?L"부대":n.c_str(),v[k].day);
            out.push_back(L);
        }
        if(v.size()>shown_n) {
            Label L{};memcpy(L.pos,pos,sizeof(pos));L.cell=c.first;L.kind=1;
            _snwprintf_s(L.text,_countof(L.text),_TRUNCATE,L"외 %u명",static_cast<unsigned>(v.size()-shown_n));
            out.push_back(L);
        }
    }
}
static void reset_routes() {
    if(!routes)return;
    for(Route &r:*routes) {drop_lines(r);r=Route{};}
}
// report1222-8 (user 2026-12-22 「평소 지도는 회색경로선도 없어. 그냥 마우스 오버했을때랑 마우스로 그 부대 클릭했을때 해당 부대 이동표시」): the idle map
// draws the army under the mouse (and, report1222-12, the ordered ones still on their own base) only, so it is read every tick (a 250 ms wait would be seen); its line and labels come from the kept routes.
static void refresh_hover() {
    unsigned hover=0;
    Obj map=fn<Obj(__fastcall *)()>(GA(GA_18E70))();
    Obj h=map?pointer(map,0x110):nullptr;
    if(valid(h) && pointer(h,0)==image+GA(GA_1345458)) {
        const unsigned id=fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F4A0))(h);
        if(id && id<=kArmies && table(0x7E838,id,500)==h)hover=id;
    }
    if(hover!=last_hover) {last_hover=hover;dirty=true;}
    if(dirty && routes) {dirty=false;publish(last_hover);}
}
static void refresh(ULONGLONG now) {   // every 250 ms: the routes
    if(now<next_refresh)return;
    next_refresh=now+250;
    Obj root=world();
    if(!root)return;
    if(!routes)routes=new std::vector<Route>(kArmies+1);
    if(root!=routes_root) {reset_routes();routes_root=root;dirty=true;}
    const unsigned player=player_force();const int day=day_now(root);
    LARGE_INTEGER t0,t1,freq;QueryPerformanceCounter(&t0);QueryPerformanceFrequency(&freq);
    const LONGLONG budget=freq.QuadPart*4/1000;   // 4 ms a refresh on the UI thread (a new turn rebuilds every route)
    bool spent=false;
    for(unsigned id=1;id<=kArmies;++id) {
        Route &r=(*routes)[id];
        Obj a=table(0x7E838,id,500);
        if(!player || !valid(a) || army_force(a)!=player) {if(r.army) {drop_lines(r);r=Route{};dirty=true;}continue;}
        unsigned key[8];make_key(a,day,key);
        if(r.army==a && !memcmp(key,r.key,sizeof(key)))continue;
        if(spent)continue;   // the rest on the next refresh
        build(a,r,id);memcpy(r.key,key,sizeof(key));r.army=a;dirty=true;
        QueryPerformanceCounter(&t1);spent=t1.QuadPart-t0.QuadPart>budget;
    }
#ifndef NO_RUNTIME_LOG
    QueryPerformanceCounter(&t1);
    const unsigned us=static_cast<unsigned>((t1.QuadPart-t0.QuadPart)*1000000/freq.QuadPart);if(us>stat_max_us)stat_max_us=us;
    if(now>=stat_next) {
        stat_next=now+10000;stat_routes=0;for(const Route &r:*routes)if(r.ok)++stat_routes;
        // route_display_refresh (armies with a route, searches | failed searches << 16, the slowest refresh in us)
        if(stat_searches || stat_fail)log_event("route_display_refresh",stat_routes,(stat_searches&0xFFFF)|stat_fail<<16,stat_max_us);
        stat_searches=stat_fail=0;stat_max_us=0;
    }
#endif
    if(dirty) {dirty=false;publish(last_hover);}
}
// 2026-12-10 hl1210-22 drew the relay rings with 12CA0 (local520/521); 12CA0 draws the whole mark list, every army's start, relays and
// destination whatever the mouse is on (hl1210-33 「아무부대나 막뜨는거같아」), so the idle map has no rings (hl1210-34).
#ifndef NO_RUNTIME_LOG
// route_display_material (source 1 the route editor's first line / 2 ours | material +0x94 << 8 | kind +0xAC << 16 | +0xA0 << 24,
// segments +0x88 | the editor list's material U+0x9C << 16, first point height - start cell height (0x7FFFFFFF unknown)): when the
// first four change (first 40). hl1210-22: if our lines still sink, this says what the editor's lines differ in.
static unsigned probe_sig[3];static volatile LONG probe_logged;
static void probe(unsigned src,Obj line,unsigned listmat) {
    if(!line)return;
    const unsigned mat=dword(line,0x94),kind=dword(line,0xAC),a0=dword(line,0xA0),seg=dword(line,0x88);
    const unsigned sig=src|(mat&0xFF)<<8|(kind&0xFF)<<16|(a0&0xFF)<<24;
    if(sig==probe_sig[src])return;
    probe_sig[src]=sig;
    int lift=0x7FFFFFFF;Obj pts=pointer(line,0x80);float c[3];
    if(pts && seg && seg<100000 && cell_world(dword(line,0xA4),c))lift=static_cast<int>(reinterpret_cast<const float *>(pts)[1]-c[1]);
    if(InterlockedIncrement(&probe_logged)<=40)log_event("route_display_material",sig,(seg&0xFFFF)|(listmat&0xFFFF)<<16,static_cast<unsigned>(lift));
}
static void probe_editor(Obj top) {   // CStrategyUnitTargetState: +0x560 units (7CDEC0), unit +0x78 lines, +0x9C material (7CDE00)
    Obj b=pointer(top,0x560),e=pointer(top,0x568);
    if(!b || e<=b)return;
    Obj u=pointer(b,0);if(!u)return;
    Obj lb=pointer(u,0x78),le=pointer(u,0x80);
    if(!lb || le<=lb)return;
    probe(1,pointer(lb,0),dword(u,0x9C));
}
#endif
// 2026-12-10 hl1210-29·32: a call-site link inside the map's own line code. 187E90 draws, for every unit in its list (under the mouse /
// selected), 18B750(owner, unit, 0) at +0x450 and, for a unit with +0x37 == 0x11, 18B750(owner, 22B790(unit), unit) at +0x46C:
// two-cell straight lines (material 0, yellow) from the unit through its stops, across cities (local520 picture 1 star) and shorter
// than the route (picture 2). For an army whose route we draw these calls are skipped; enemies, armies without a route and the switch
// off keep the original. (local521/522 also linked 12DB0's three BD3F50 calls to colour the hovered line: material 1 ignores the
// colour, material +0x428 sinks into hills and the colour is ABGR, so hl1210-37 switches the material instead and that link is gone.)
static CallLink straight_link[2];
using StraightFn=void(__fastcall *)(Obj,Obj,Obj);
static bool ours(Obj army) {
    if(!army || !routes || !mod_features.route_display)return false;
    for(unsigned id=1;id<=kArmies;++id) {const Route &r=(*routes)[id];if(r.army==army)return r.ok && (!r.lines.empty() || (!edit_mode && route_display_rules::shown(true,r.home,id,last_hover) && r.line_cells.empty()));}   // under the mouse, not built yet: ours comes this tick
    return false;
}
#ifndef NO_RUNTIME_LOG
static volatile LONG straight_logged;
#endif
static void __fastcall straight(Obj owner,Obj unit,Obj from) {
    if(ours(from?from:unit)) {
#ifndef NO_RUNTIME_LOG
        if(InterlockedIncrement(&straight_logged)<=20)log_event("route_display_straight_skip",from?2u:1u,0,0);   // first 20 skips
#endif
        return;
    }
    fn<StraightFn>(GA(GA_18B750))(owner,unit,from);
}
static bool link_call(CallLink &l,unsigned site,unsigned target,void *to) {
    if(!site || !target || image[site]!=0xE8 || site+5+static_cast<unsigned>(*reinterpret_cast<int *>(image+site+1))!=target)return false;
    Obj relay=allocate_near(image+site);if(!relay)return false;
    absolute_jump(relay,to);DWORD old;
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),relay,16)) {VirtualFree(relay,0,MEM_RELEASE);return false;}
    if(!call_prepare(l,site,relay) || !call_publish(l)) {call_restore(l);return false;}
    return true;
}
// 2026-12-10 hl1210-12 (user 「중계점 찍을때마다 저렇게 번호가 1 2 3 4 5 나오는데 그 번호 옆에 같은 방식으로 N일이라고」): the route editor 7C5000
// searches each segment with one 185710 call (count 1, flags (param_3 != 0) + 1, slot 0, a stack copy of the army in ctx+0). The search is the
// usual one (path_fast's 184D60 entry answers it when that is on); the fresh segment is noted while the copy lives. Until report1222-3 this
// site was path_fast's, so without 「게임 렉 제거」 there was no leg and no 「N일」.
static CallLink edit_link;
static std::uint64_t __fastcall leg_site(Obj result,Obj ctx,unsigned start,Obj goals,int count,unsigned flags,unsigned work) {
    const std::uint64_t r=fn<Search>(GA(GA_185710))(result,ctx,start,goals,count,flags,work);
    if(count==1 && mod_features.route_display && !broken)note_leg(result,ctx,start,goals);
    return r;
}
#ifndef NO_RUNTIME_LOG
using BuildFn=void(__fastcall *)(Obj,Obj,int,int,unsigned,Obj);
template<unsigned Src> static void __fastcall probe_built(Obj line,Obj cells,int n,int p4,unsigned p5,Obj params) {
    fn<BuildFn>(GA(GA_1944B0))(line,cells,n,p4,p5,params);
    probe_build(Src,line,static_cast<unsigned>(n),static_cast<unsigned>(p4),p5,params?*reinterpret_cast<const float *>(params):0.0f);
}
template<unsigned Src> static void __fastcall probe_submitted(Obj line) {
    probe_submit(Src,line);
    fn<void(__fastcall *)(Obj)>(GA(GA_1969F0))(line);
}
static CallLink probe_link[7];
#endif
static CallLink scene_link;
static void __fastcall scene_draw(Obj owner);
static bool install() {   // convenience DLL module table; failure -> the original straight lines stay, logged
    const unsigned e=GA(GA_187E90),line=GA(GA_18B750);
    unsigned ok=0;
    if(e && line) {
        const unsigned sites[2]={e+0x450,e+0x46C};
        if(link_call(straight_link[0],sites[0],line,reinterpret_cast<void *>(&straight)))ok|=8;
        if(link_call(straight_link[1],sites[1],line,reinterpret_cast<void *>(&straight)))ok|=16;
    }
    if(GA(GA_44D210) && link_call(scene_link,GA(GA_44D210)+0x516,GA(GA_1887C0),reinterpret_cast<void *>(&scene_draw)))ok|=4096;
    const bool editor=GA(GA_7C5000) && link_call(edit_link,GA(GA_7C5000)+0x1DE,GA(GA_185710),reinterpret_cast<void *>(&leg_site));
    const bool days=sortie_days::install();
    const bool outline=move_outline::install();   // move1229-1: refused = the outline of the original with the two mobility calls
    if(editor)ok|=1;
    if(days)ok|=2;
    if(outline)ok|=8192;
    if(!editor || !days || !outline || !(ok&4096))fail_note::add("route_display.links","editor=%u days=%u map=%u outline=%u",editor?1u:0u,days?1u:0u,ok&4096?1u:0u,outline?1u:0u);
#ifndef NO_RUNTIME_LOG
    {   // hl1210-40 measurement links (diagnostic build only): 32 editor build, 64 straight build, 128 foothold build, 256 editor submit,
        // 512 straight submit, 1024 foothold submit, 2048 188780 submit
        const unsigned build=GA(GA_1944B0),submit=GA(GA_1969F0);
        const unsigned at[7]={GA(GA_7C6C00)?GA(GA_7C6C00)+0xB0:0u,GA(GA_18B750)?GA(GA_18B750)+0x61A:0u,GA(GA_78F3E0)?GA(GA_78F3E0)+0x261:0u,
                              GA(GA_7CDE00)?GA(GA_7CDE00)+0x9C:0u,GA(GA_1887C0)?GA(GA_1887C0)+0x54:0u,
                              GA(GA_735610)?GA(GA_735610)+0x53:0u,GA(GA_188780)?GA(GA_188780)+0x1A:0u};
        void *to[7]={reinterpret_cast<void *>(&probe_built<1>),reinterpret_cast<void *>(&probe_built<2>),reinterpret_cast<void *>(&probe_built<3>),
                     reinterpret_cast<void *>(&probe_submitted<1>),reinterpret_cast<void *>(&probe_submitted<2>),
                     reinterpret_cast<void *>(&probe_submitted<3>),reinterpret_cast<void *>(&probe_submitted<6>)};
        for(unsigned i=0;i<7;++i)if(link_call(probe_link[i],at[i],i<3?build:submit,to[i]))ok|=32u<<i;
    }
#endif
    // audit1226-13: without the scene submit nothing of ours is drawn, and straight() would still take the original's lines away.
    if(!(ok&4096) && mod_features.route_display) {mod_features.route_display=false;start_state::add("feature route_display refused");}
    log_event("route_display_links",ok,0,0);   // 1 the route editor's leg, 2 the sortie days, 8|16 straight-line sites, 32..2048 probes, 4096 the scene submit (no lines without it), 8192 the outline of a turn
    return (ok&4096) || days || outline;   // 이동 예상's own days count is the other half of the row
}
static float width_seen;static ULONGLONG width_changed;
static LONGLONG last_submit;
static void lines(ULONGLONG now) {   // every map tick on the idle map: build what is missing, then submit once a frame
    if(!routes || InterlockedCompareExchange(&zoom_far,0,0))return;   // zoomed out: hidden, nothing rebuilt for the far widths
    LARGE_INTEGER t0,t1,freq;QueryPerformanceCounter(&t0);QueryPerformanceFrequency(&freq);
    const float width=zoom_width();
    if(width!=width_seen) {width_seen=width;width_changed=now;}
    const bool settled=now-width_changed>=150;
    const LONGLONG budget=freq.QuadPart*2/1000;   // 2 ms of building a tick
    bool spent=false;
#ifndef NO_RUNTIME_LOG
    unsigned rebuilt=0;
#endif
    const unsigned first=!edit_mode && last_hover && last_hover<=kArmies?last_hover:0;
    for(unsigned k=first?0:1;k<=kArmies && width>0;++k) {   // the army under the mouse first, then 1..500 without it
        const unsigned id=k?k:first;
        if(k && k==first)continue;
        Route &r=(*routes)[id];
        const bool want=!edit_mode?route_display_rules::shown(r.ok,r.home,id,first):r.ok && std::find(edit_meet.begin(),edit_meet.end(),id)!=edit_meet.end();
        if(!want) {if(!r.lines.empty() || !r.line_cells.empty())drop_lines(r);continue;}
        const unsigned p4=id==first?0u:1u;
        const bool missing=r.lines.empty() && r.line_cells.empty();
        const bool stale=!r.lines.empty() && ((settled && std::fabs(r.line_width-width)>=1.1920929e-5f) || r.line_p4!=p4);
        if((missing || stale) && !spent) {
            LARGE_INTEGER b0;QueryPerformanceCounter(&b0);
            make_lines(r,width,p4);
            if(r.lines.empty())r.line_cells.push_back(0);   // nothing to make: do not retry every tick
            QueryPerformanceCounter(&t1);spent=t1.QuadPart-t0.QuadPart>budget;
#ifndef NO_RUNTIME_LOG
            ++stat_built;if(stale)++rebuilt;
            const unsigned us=static_cast<unsigned>((t1.QuadPart-b0.QuadPart)*1000000/freq.QuadPart);if(us>stat_build_max_us)stat_build_max_us=us;
            // route_display_line (army id | legs << 16, cells, us): the first 20 builds; segments = 1944B0's count (+0x10+0x78) of leg 1
            if(InterlockedIncrement(&line_logged)<=20)
                log_event("route_display_line",id|static_cast<unsigned>(r.lines.size()&0xFFFF)<<16,
                          static_cast<unsigned>(r.cells.size())|(r.lines.empty()?0u:dword(r.lines[0],0x88)&0xFFFF)<<16,us);
            // route_display_hover_line (army id | legs << 16, segments of all legs (1944B0 +0x88), us): the yellow 300-step builds (first 40)
            if(id==first && InterlockedIncrement(&hover_logged)<=40) {
                unsigned seg=0;for(Obj o:r.lines)seg+=dword(o,0x88)&0xFFFF;
                log_event("route_display_hover_line",id|static_cast<unsigned>(r.lines.size()&0xFFFF)<<16,seg,us);
            }
#endif
        }
    }
#ifndef NO_RUNTIME_LOG
    if(rebuilt && InterlockedIncrement(&width_logged)<=40)   // route_display_width (width x 1000, objects rebuilt this tick, live objects)
        log_event("route_display_width",static_cast<unsigned>(width*1000.0f),rebuilt,line_count);
    ++stat_ticks;
#endif
}
// hl1210-40 (local525 measurement): the original submits its lines (1887C0 in 44D210, the editor's 7CDE00) on the scene thread, ours went
// out from the UI states' busy poll on another thread into the same list; the submit now runs where 44D210 calls 1887C0, right after it.
static void scene_submit() {
    if(!routes || !line_count || InterlockedCompareExchange(&zoom_far,0,0))return;   // zoomed out: nothing (hl1210-51)
    LARGE_INTEGER t1,freq;QueryPerformanceCounter(&t1);QueryPerformanceFrequency(&freq);
#ifndef NO_RUNTIME_LOG
    const ULONGLONG now=GetTickCount64();
#endif
    last_submit=t1.QuadPart;
    unsigned cells=0;bool capped=false;
    auto submit=[&](Route &r,unsigned m) {
        if(r.line_mat!=m)set_material(r,m);   // material 0 (yellow) under the mouse, 1 (grey) otherwise
#ifndef NO_RUNTIME_LOG
        if(!r.lines.empty())probe_submit(m?4u:5u,r.lines[0]);
#endif
        for(size_t k=0;k<r.lines.size();++k) {
            if(cells+r.line_cells[k]>kSubmitCells) {capped=true;return;}
            fn<void(__fastcall *)(Obj)>(GA(GA_1969F0))(r.lines[k]);cells+=r.line_cells[k];
        }
    };
    const unsigned hover=edit_mode?0u:last_hover;
    if(hover && hover<=kArmies)submit((*routes)[hover],0u);   // the army under the mouse first (never capped), in yellow
    for(unsigned id=1;id<=kArmies && !capped;++id)if(id!=hover && !(*routes)[id].lines.empty())submit((*routes)[id],1u);
    if(ring_list)fn<void(__fastcall *)(Obj)>(GA(GA_12CA0))(ring_list);   // our rings (see rings()): grey list 1, yellow list 0
#ifndef NO_RUNTIME_LOG
    for(unsigned id=1;id<=kArmies;++id)if(!(*routes)[id].lines.empty()) {probe(2,(*routes)[id].lines[0],1);break;}
#endif
#ifndef NO_RUNTIME_LOG
    LARGE_INTEGER t2;QueryPerformanceCounter(&t2);
    const unsigned us=static_cast<unsigned>((t2.QuadPart-t1.QuadPart)*1000000/freq.QuadPart);
    ++stat_submits;if(capped)++stat_capped;if(us>stat_submit_max_us)stat_submit_max_us=us;
    if(now>=stat_line_next) {   // route_display_submit (ticks | submits << 16, Presents | guard skips << 16, live objects | capped submits
        stat_line_next=now+10000;   // << 12 | slowest submit in us << 16) every 10 s while lines are drawn (first 120); submits = Presents: one a frame
        const unsigned shown_presents=static_cast<unsigned>(InterlockedExchange(&presents,0));
        if(InterlockedIncrement(&submit_logged)<=120)
            log_event("route_display_submit",(stat_ticks&0xFFFF)|stat_submits<<16,(shown_presents&0xFFFF)|stat_guard<<16,
                      (line_count&0xFFF)|(stat_capped&0xF)<<12|(stat_submit_max_us&0xFFFF)<<16);
        stat_ticks=stat_submits=stat_guard=stat_capped=0;stat_submit_max_us=0;
    }
#else
    (void)capped;
#endif
}
static ULONGLONG tick_last;
#ifndef NO_RUNTIME_LOG
static volatile LONG gap_logged;
#endif
#ifndef NO_RUNTIME_LOG
static volatile LONG zoom_logged;static int zoom_seen=-1;
#endif
static void zoom_check() {
    const int level=zoom_level();
    InterlockedExchange(&zoom_far,level>=kHideLevel?1:0);
#ifndef NO_RUNTIME_LOG
    if(level!=zoom_seen) {   // route_display_zoom (step, hidden): when the step changes, first 40
        zoom_seen=level;
        if(InterlockedIncrement(&zoom_logged)<=40)log_event("route_display_zoom",static_cast<unsigned>(level),level>=kHideLevel?1u:0u,0);
    }
#endif
}
static void tick_raw(ULONGLONG now) {
#ifndef NO_RUNTIME_LOG
    // route_display_gap (ms since the last tick, live line objects, the day): the tick came back after more than 1 s with objects still
    // alive (the turn's end pops the user state: no tick frees them; first 40)
    if(tick_last && now-tick_last>1000 && line_count && InterlockedIncrement(&gap_logged)<=40) {
        Obj root=world();log_event("route_display_gap",static_cast<unsigned>((std::min)(now-tick_last,0xFFFFFFFFull)),line_count,root?static_cast<unsigned>(day_now(root)):0u);
    }
#endif
    tick_last=now;
    Obj m=state_manager(),top=top_of(m);
    Obj modal=m?fn<Obj(__fastcall *)(Obj)>(GA(GA_572480))(m):nullptr;
    const bool user_top=top && pointer(top,0)==image+GA(GA_13D9430);
#ifndef NO_RUNTIME_LOG
    if(top && pointer(top,0)==image+GA(GA_145A298))probe_editor(top);
#endif
    zoom_check();
    edit_tick(top,modal,user_top,now);
    if(!user_top || modal) {   // menus, another map state: no lines; the route editor: the lines of the armies its boxes name (hl1210-44)
        const bool editing=!user_top && !modal && top && now-static_cast<ULONGLONG>(InterlockedCompareExchange64(&edit_seen,0,0))<=250;
        if(editing) {edit_mode=true;lines(now);}
        else {edit_mode=false;drop_all_lines();}
        return;
    }
    if(edit_mode) {edit_mode=false;drop_all_lines();}   // back on the idle map: every army again, rings back from the editor's list
    InterlockedExchange64(&map_seen,static_cast<LONG64>(now));
    refresh(now);
    refresh_hover();
    lines(now);
#ifndef NO_RUNTIME_LOG
    native_check();
#endif
}
// The tick (UI thread: routes, line objects made and freed) and the scene submit (44D210's thread) share the routes and the objects:
// one lock. The scene side takes it only after 1887C0 has returned (no game lock held), the tick holds it at most a refresh + a build.
static SRWLOCK route_lock=SRWLOCK_INIT;
#ifndef NO_RUNTIME_LOG
static volatile LONG thread_logged;static DWORD tick_thread,scene_thread;
static void note_thread(DWORD &slot) {   // route_display_threads (tick thread, scene thread, which changed 1 tick 2 scene): first 20
    const DWORD t=GetCurrentThreadId();
    if(slot==t)return;
    slot=t;
    if(InterlockedIncrement(&thread_logged)<=20)log_event("route_display_threads",tick_thread,scene_thread,&slot==&tick_thread?1u:2u);
}
#endif
static void tick_locked(ULONGLONG now) {
    AcquireSRWLockExclusive(&route_lock);
    __try {tick_raw(now);}
    __finally {ReleaseSRWLockExclusive(&route_lock);}
}
static void map_tick() {
    if(!mod_features.route_display || broken)return;
#ifndef NO_RUNTIME_LOG
    note_thread(tick_thread);
#endif
    __try {tick_locked(GetTickCount64());}
    __except(fail_note::fault("route_display.editor",GetExceptionInformation())) {if(!InterlockedExchange(&broken,1))log_event("route_display_broken",2,0,0);}
}
static bool seen(volatile LONG64 &at);
static void scene_locked() {
    AcquireSRWLockExclusive(&route_lock);
    __try {scene_submit();}
    __finally {ReleaseSRWLockExclusive(&route_lock);}
}
static void __fastcall scene_draw(Obj owner) {   // 44D210 +0x516: 1887C0(441FE0()) as the original, then our lines into the same list
    fn<void(__fastcall *)(Obj)>(GA(GA_1887C0))(owner);
    if(!mod_features.route_display || broken || !(seen(map_seen) || seen(edit_seen)))return;   // a tick saw the idle map or the editor in 250 ms
#ifndef NO_RUNTIME_LOG
    note_thread(scene_thread);
#endif
    __try {scene_locked();}
    __except(fail_note::fault("route_display.map",GetExceptionInformation())) {if(!InterlockedExchange(&broken,1))log_event("route_display_broken",3,0,0);}
}
// ---------------------------------------------------------------- Present thread
static bool seen(volatile LONG64 &at) {return GetTickCount64()-static_cast<ULONGLONG>(InterlockedCompareExchange64(&at,0,0))<=250;}
static bool map_live() {return InterlockedCompareExchange(&has_any,0,0)!=0 && seen(map_seen);}
static bool edit_live() {return InterlockedCompareExchange(&edit_any,0,0)!=0 && seen(edit_seen);}
static bool gate() {
    const bool on=mod_features.route_display && !broken;
    return on && (InterlockedCompareExchange(&has_any,0,0)!=0 || InterlockedCompareExchange(&edit_any,0,0)!=0);
}
static bool needs() {
#ifndef NO_RUNTIME_LOG
    InterlockedIncrement(&presents);
#endif
    return gate() && (map_live() || edit_live());
}

template<class T> static void drop(T *&p) {if(p) {p->Release();p=nullptr;}}
// The camera (as army_label / duel_multi read_cam_raw): ViewProj at +0x1340 + 60 floats of the scene camera.
static bool read_camera(float c[80]) {
    if(!GA(GA_27D4258) || !GA(GA_16B62E0))return false;
    Obj root=pointer(image,GA(GA_27D4258)),p=root?pointer(root,0x78):nullptr,cam=p?pointer(p,0x20):nullptr;
    if(!cam || static_cast<unsigned>(pointer(cam,0)-image)!=GA(GA_16B62E0))return false;
    memcpy(c,cam+0x1340,sizeof(float)*80);
    return c[44]>0 && c[49]>0 && std::fabs(std::fabs(c[55])-1)<1e-3f && c[59]==0;
}
static ID3D11Device *device;
static ID3D11VertexShader *vs;static ID3D11PixelShader *ps;static ID3D11InputLayout *layout;static ID3D11Buffer *vb;
static ID3D11SamplerState *sampler;static ID3D11BlendState *blend;static ID3D11RasterizerState *raster;static ID3D11DepthStencilState *depth;
static ID3D11Texture2D *atlas_tex;static ID3D11ShaderResourceView *atlas;
static unsigned atlas_w,atlas_h,drawn_generation=~0u,drawn_edit=~0u,atlas_generation=~0u,atlas_screen_h;static bool atlas_srgb;
struct Box {unsigned x,y,w,h;};
static std::vector<Box> boxes;
static Snapshot drawn;
static bool drawn_live,drawn_edit_live;
struct V {float x,y,z,w,r,g,b,a,u,v;};
static std::vector<V> verts;
static void atlas_reset();
static void release_all() {
    atlas_reset();drop(vb);drop(layout);drop(vs);drop(ps);drop(sampler);drop(blend);drop(raster);drop(depth);
    device=nullptr;atlas_generation=~0u;
}
static BuildRetry retry{"route_display.device"};   // report1220-11: one failure is not the end of the run
static bool build_device(ID3D11Device *d) {
    retry.begin();
    if(FAILED(retry.keep(d->CreateVertexShader(route_display_vs,sizeof(route_display_vs),nullptr,&vs))) ||
       FAILED(retry.keep(d->CreatePixelShader(route_display_ps,sizeof(route_display_ps),nullptr,&ps))))return false;
    const D3D11_INPUT_ELEMENT_DESC el[3]={{"POSITION",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
                                          {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,16,D3D11_INPUT_PER_VERTEX_DATA,0},
                                          {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,32,D3D11_INPUT_PER_VERTEX_DATA,0}};
    if(FAILED(retry.keep(d->CreateInputLayout(el,3,route_display_vs,sizeof(route_display_vs),&layout))))return false;
    D3D11_BUFFER_DESC bd{};bd.ByteWidth=kMaxVerts*sizeof(V);bd.Usage=D3D11_USAGE_DYNAMIC;bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    if(FAILED(retry.keep(d->CreateBuffer(&bd,nullptr,&vb))))return false;
    D3D11_SAMPLER_DESC sd{};
    sd.Filter=D3D11_FILTER_MIN_MAG_MIP_POINT;sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sd.MaxLOD=D3D11_FLOAT32_MAX;
    D3D11_BLEND_DESC bl{};D3D11_RENDER_TARGET_BLEND_DESC &rt=bl.RenderTarget[0];
    rt.BlendEnable=TRUE;rt.SrcBlend=D3D11_BLEND_ONE;rt.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;rt.BlendOp=D3D11_BLEND_OP_ADD;
    rt.SrcBlendAlpha=D3D11_BLEND_ONE;rt.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;rt.BlendOpAlpha=D3D11_BLEND_OP_ADD;
    rt.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
    D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
    D3D11_DEPTH_STENCIL_DESC dd{};dd.DepthEnable=FALSE;dd.StencilEnable=FALSE;
    if(FAILED(retry.keep(d->CreateSamplerState(&sd,&sampler))) || FAILED(retry.keep(d->CreateBlendState(&bl,&blend))) || FAILED(retry.keep(d->CreateRasterizerState(&rd,&raster))) ||
       FAILED(retry.keep(d->CreateDepthStencilState(&dd,&depth))))return false;
    device=d;return true;
}
// Every label of the drawn snapshot into one atlas: the military report colours (먹갈색 box, gold border); relay days in gold,
// arrivals in light text, the bright army's arrival with a brighter border.
// 2026-12-10 hl1210-48/50 (「화면 막 흔드니까 좀 버버벅?거리는 렉」; local528 log: every change of the army under the mouse rebuilt the
// whole atlas with GDI on the Present thread, 2.8..3.5 ms+ a time, frames of 17 and 21 ms): one 1024 x 1024 atlas that keeps every box
// it has drawn (key = look + text); a new snapshot only looks its labels up, and only a text never drawn is drawn (GDI, one box) and
// copied in (UpdateSubresource). The atlas starts over only when it is full or the font size / colour format changes.
static constexpr unsigned kAtlas=1024;
static std::unordered_map<std::wstring,Box> atlas_cache;
static unsigned pack_x,pack_y,pack_row;static int cache_font_px;
#ifndef NO_RUNTIME_LOG
static volatile LONG atlas_logged;static unsigned atlas_resets;
#endif
static void atlas_reset() {drop(atlas);drop(atlas_tex);atlas_cache.clear();pack_x=pack_y=pack_row=0;}
static bool atlas_make(ID3D11Device *d) {
    if(atlas)return true;
    std::vector<unsigned> zero(static_cast<size_t>(kAtlas)*kAtlas,0u);
    D3D11_TEXTURE2D_DESC td{};td.Width=kAtlas;td.Height=kAtlas;td.MipLevels=1;td.ArraySize=1;
    td.Format=atlas_srgb?DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:DXGI_FORMAT_B8G8R8A8_UNORM;   // sRGB target: sampled linear, written back sRGB
    td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA init{zero.data(),kAtlas*4,0};
    if(FAILED(d->CreateTexture2D(&td,&init,&atlas_tex)) || FAILED(d->CreateShaderResourceView(atlas_tex,nullptr,&atlas))) {drop(atlas);drop(atlas_tex);return false;}
    atlas_w=atlas_h=kAtlas;return true;
}
// Draws one label into a box of the atlas; false = no room (or GDI failed).
static bool atlas_add(ID3D11DeviceContext *c,HDC dc,int font_px,const Label &l,Box &out) {
    const int pad=font_px/3+3;
    RECT m={0,0,1000,0};DrawTextW(dc,l.text,-1,&m,DT_CALCRECT|DT_SINGLELINE|DT_NOPREFIX);
    const unsigned w=static_cast<unsigned>((std::min)(1000L,m.right+pad*2)),h=static_cast<unsigned>(m.bottom+pad);
    if(!w || !h)return false;
    if(pack_x+w>kAtlas) {pack_x=0;pack_y+=pack_row+1;pack_row=0;}
    if(pack_y+h>kAtlas)return false;
    BITMAPINFO info={};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=static_cast<LONG>(w);
    info.bmiHeader.biHeight=-static_cast<LONG>(h);info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
    void *bits=nullptr;HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!bitmap || !bits) {if(bitmap)DeleteObject(bitmap);return false;}
    HGDIOBJ old_bitmap=SelectObject(dc,bitmap);
    auto data=static_cast<unsigned *>(bits);
    for(unsigned i=0;i<w*h;++i)data[i]=0;
    HBRUSH fill=CreateSolidBrush(RGB(34,27,21));
    HPEN pen=l.kind==3?CreatePen(PS_SOLID,2,RGB(255,222,120)):CreatePen(PS_SOLID,1,RGB(196,160,84));
    SetBkMode(dc,TRANSPARENT);
    HGDIOBJ op=SelectObject(dc,pen),ob=SelectObject(dc,fill);
    Rectangle(dc,0,0,static_cast<int>(w),static_cast<int>(h));
    SelectObject(dc,ob);SelectObject(dc,op);
    SetTextColor(dc,l.kind==0 || l.kind==2?RGB(255,226,122):RGB(236,226,204));
    RECT area={0,0,static_cast<LONG>(w),static_cast<LONG>(h)};
    DrawTextW(dc,l.text,-1,&area,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
    GdiFlush();
    for(unsigned i=0;i<w*h;++i)data[i]|=0xff000000u;   // inside a box: opaque (GDI leaves alpha 0)
    const D3D11_BOX dst{pack_x,pack_y,0,pack_x+w,pack_y+h,1};
    c->UpdateSubresource(atlas_tex,0,&dst,data,w*4,0);
    SelectObject(dc,old_bitmap);DeleteObject(bitmap);DeleteObject(fill);DeleteObject(pen);
    out={pack_x,pack_y,w,h};pack_x+=w+1;pack_row=(std::max)(pack_row,h);
    return true;
}
static bool build_atlas(ID3D11Device *d,ID3D11DeviceContext *c,unsigned screen_h) {
    boxes.assign(drawn.labels.size(),Box{});
    if(drawn.labels.empty())return true;
#ifndef NO_RUNTIME_LOG
    LARGE_INTEGER t0,t1,freq;QueryPerformanceCounter(&t0);QueryPerformanceFrequency(&freq);
    unsigned added=0;
#endif
    const int font_px=(std::max)(13,static_cast<int>(screen_h/72));
    if(font_px!=cache_font_px) {atlas_reset();cache_font_px=font_px;}
    HDC dc=nullptr;HFONT font=nullptr;HGDIOBJ old_font=nullptr;
    for(int pass=0;pass<2;++pass) {
        if(!atlas_make(d))break;
        bool full=false;
        for(size_t i=0;i<drawn.labels.size() && !full;++i) {
            const Label &l=drawn.labels[i];
            std::wstring key(1,static_cast<wchar_t>(L'0'+(l.kind==3?1:0)+(l.kind==0 || l.kind==2?2:0)));key+=l.text;
            auto it=atlas_cache.find(key);
            if(it!=atlas_cache.end()) {boxes[i]=it->second;continue;}
            if(!dc) {
                dc=CreateCompatibleDC(nullptr);if(!dc)break;
                font=CreateFontW(-font_px,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,HANGUL_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
                                 ANTIALIASED_QUALITY,DEFAULT_PITCH,L"맑은 고딕");
                old_font=SelectObject(dc,font);
            }
            Box b{};
            if(!atlas_add(c,dc,font_px,l,b)) {full=true;break;}
            atlas_cache.emplace(std::move(key),b);boxes[i]=b;
#ifndef NO_RUNTIME_LOG
            ++added;
#endif
        }
        if(!full)break;
        atlas_reset();   // full: start over once with only this snapshot's labels
#ifndef NO_RUNTIME_LOG
        ++atlas_resets;
#endif
    }
    if(dc) {SelectObject(dc,old_font);DeleteObject(font);DeleteDC(dc);}
#ifndef NO_RUNTIME_LOG
    QueryPerformanceCounter(&t1);
    // route_display_atlas (labels drawn new | labels in the snapshot << 16, us, boxes kept | resets << 16): first 60
    if(added && InterlockedIncrement(&atlas_logged)<=60)
        log_event("route_display_atlas",added|static_cast<unsigned>(drawn.labels.size()&0xFFFF)<<16,
                  static_cast<unsigned>((t1.QuadPart-t0.QuadPart)*1000000/freq.QuadPart),
                  static_cast<unsigned>(atlas_cache.size()&0xFFFF)|(atlas_resets&0xFFFF)<<16);
#endif
    return atlas!=nullptr;
}
static void quad(float W,float H,float x0,float y0,float x1,float y1,float x2,float y2,float x3,float y3,const float c[4],
                 float u0=-1,float v0=0,float u1=-1,float v1=0) {
    if(verts.size()+6>kMaxVerts)return;
    auto at=[&](float x,float y,float u,float v) {verts.push_back({x/W*2.0f-1.0f,1.0f-y/H*2.0f,0.0f,1.0f,c[0],c[1],c[2],c[3],u,v});};
    at(x0,y0,u0,v0);at(x1,y1,u1,v0);at(x2,y2,u1,v1);at(x0,y0,u0,v0);at(x2,y2,u1,v1);at(x3,y3,u0,v1);
}
struct Saved {
    ID3D11RenderTargetView *rt[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]={};ID3D11DepthStencilView *dsv=nullptr;
    ID3D11BlendState *bs=nullptr;FLOAT factor[4]={};UINT mask=0;ID3D11DepthStencilState *ds=nullptr;UINT ref=0;ID3D11RasterizerState *rs=nullptr;
    D3D11_VIEWPORT vp[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE]={};UINT vps=D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    D3D11_PRIMITIVE_TOPOLOGY topology=D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;ID3D11InputLayout *layout=nullptr;
    ID3D11Buffer *buffer=nullptr;UINT stride=0,offset=0;
    ID3D11VertexShader *v=nullptr;ID3D11PixelShader *p=nullptr;ID3D11GeometryShader *g=nullptr;ID3D11HullShader *h=nullptr;ID3D11DomainShader *dm=nullptr;
    ID3D11ShaderResourceView *srv=nullptr;ID3D11SamplerState *smp=nullptr;
    explicit Saved(ID3D11DeviceContext *c) {
        c->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT,rt,&dsv);c->OMGetBlendState(&bs,factor,&mask);c->OMGetDepthStencilState(&ds,&ref);
        c->RSGetState(&rs);c->RSGetViewports(&vps,vp);c->IAGetPrimitiveTopology(&topology);c->IAGetInputLayout(&layout);
        c->IAGetVertexBuffers(0,1,&buffer,&stride,&offset);
        c->VSGetShader(&v,nullptr,nullptr);c->PSGetShader(&p,nullptr,nullptr);c->GSGetShader(&g,nullptr,nullptr);
        c->HSGetShader(&h,nullptr,nullptr);c->DSGetShader(&dm,nullptr,nullptr);c->PSGetShaderResources(0,1,&srv);c->PSGetSamplers(0,1,&smp);
    }
    void put(ID3D11DeviceContext *c) {
        c->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT,rt,dsv);c->OMSetBlendState(bs,factor,mask);c->OMSetDepthStencilState(ds,ref);
        c->RSSetState(rs);c->RSSetViewports(vps,vp);c->IASetPrimitiveTopology(topology);c->IASetInputLayout(layout);
        c->IASetVertexBuffers(0,1,&buffer,&stride,&offset);
        c->VSSetShader(v,nullptr,0);c->PSSetShader(p,nullptr,0);c->GSSetShader(g,nullptr,0);c->HSSetShader(h,nullptr,0);c->DSSetShader(dm,nullptr,0);
        c->PSSetShaderResources(0,1,&srv);c->PSSetSamplers(0,1,&smp);
        for(ID3D11RenderTargetView *&x:rt)drop(x);
        drop(dsv);drop(bs);drop(ds);drop(rs);drop(layout);drop(buffer);drop(v);drop(p);drop(g);drop(h);drop(dm);drop(srv);drop(smp);
    }
};
#ifndef NO_RUNTIME_LOG
static unsigned long long draw_us_sum,draw_frames;static unsigned draw_us_max;static ULONGLONG draw_next;
#endif
static void draw_raw(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC &desc) {
#ifndef NO_RUNTIME_LOG
    LARGE_INTEGER t0,t1,freq;QueryPerformanceCounter(&t0);
#endif
    if(device!=d) {
        if(retry.waiting())return;
        release_all();
        if(!build_device(d)) {release_all();const unsigned n=retry.failed_on(d);log_event("route_display_retry",n,0,0);(void)n;return;}
        retry.made();
    }
    const unsigned g=static_cast<unsigned>(InterlockedCompareExchange(&generation,0,0)),eg=static_cast<unsigned>(InterlockedCompareExchange(&edit_generation,0,0));
    const bool zoomed_out=InterlockedCompareExchange(&zoom_far,0,0)!=0;   // zoomed out: no labels (hl1210-51)
    const bool live=map_live() && !zoomed_out,edit=edit_live() && !zoomed_out;
    if(g!=drawn_generation || eg!=drawn_edit || live!=drawn_live || edit!=drawn_edit_live) {   // the map labels on the idle map, the editing labels on the editor
        drawn=Snapshot{};
        AcquireSRWLockShared(&lock);
        if(live)drawn=shown;
        if(edit)drawn.labels.insert(drawn.labels.end(),edit_labels.begin(),edit_labels.end());
        ReleaseSRWLockShared(&lock);
        drawn_generation=g;drawn_edit=eg;drawn_live=live;drawn_edit_live=edit;atlas_generation=~0u;
    }
    if(drawn.labels.empty())return;
    const bool srgb=desc.Format==DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || desc.Format==DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    if(atlas_generation==~0u || atlas_screen_h!=desc.Height || atlas_srgb!=srgb) {
        if(atlas_srgb!=srgb)atlas_reset();
        atlas_srgb=srgb;
        if(!build_atlas(d,c,desc.Height))drawn.labels.clear();
        atlas_generation=0;atlas_screen_h=desc.Height;
#ifndef NO_RUNTIME_LOG
        static volatile LONG format_logged;
        if(!InterlockedExchange(&format_logged,1))log_event("route_display_format",static_cast<unsigned>(desc.Format),desc.Width,desc.Height);
#endif
    }
    float cam[80];
    if(!read_camera(cam))return;
    const float *m=cam+60,W=static_cast<float>(desc.Width),H=static_cast<float>(desc.Height);
    auto project=[&](const float *p,float &sx,float &sy) {
        const float x=p[0],y=p[1],z=p[2];
        const float cx=x*m[0]+y*m[4]+z*m[8]+m[12],cy=x*m[1]+y*m[5]+z*m[9]+m[13],cw=x*m[3]+y*m[7]+z*m[11]+m[15];
        if(cw<=1e-3f)return false;
        const float nx=cx/cw,ny=cy/cw;
        sx=(nx*0.5f+0.5f)*W;sy=(0.5f-ny*0.5f)*H;
        return nx>-3.0f && nx<3.0f && ny>-3.0f && ny<3.0f;
    };
    verts.clear();
    const float k=H/1080.0f;
    if(atlas && boxes.size()==drawn.labels.size()) {
        static const float white[4]={1,1,1,0.94f};
        std::vector<std::pair<unsigned,float>> stack;   // arrival cell -> height used so far
        for(size_t i=0;i<drawn.labels.size();++i) {
            const Label &l=drawn.labels[i];const Box &b=boxes[i];
            float sx,sy;
            if(!project(l.pos,sx,sy))continue;
            const float w=static_cast<float>(b.w),h=static_cast<float>(b.h);
            float x,y;
            if(l.kind==1 || l.kind==3) {   // above the last cell, centred; more armies there stack upwards
                float used=0;bool found=false;
                for(auto &s:stack)if(s.first==l.cell) {used=s.second;s.second+=h+2;found=true;break;}
                if(!found)stack.push_back({l.cell,h+2});
                x=sx-w*0.5f;y=sy-h-30.0f*k-used;
            } else {x=sx+14.0f*k;y=sy-h-8.0f*k;}   // right of the relay number
            x=std::floor(x+0.5f);y=std::floor(y+0.5f);
            if(x>W || y>H || x+w<0 || y+h<0)continue;
            const float u0=static_cast<float>(b.x)/atlas_w,v0=static_cast<float>(b.y)/atlas_h,u1=static_cast<float>(b.x+b.w)/atlas_w,v1=static_cast<float>(b.y+b.h)/atlas_h;
            quad(W,H,x,y,x+w,y,x+w,y+h,x,y+h,white,u0,v0,u1,v1);
        }
    }
    if(verts.empty())return;
    D3D11_MAPPED_SUBRESOURCE map{};
    if(FAILED(c->Map(vb,0,D3D11_MAP_WRITE_DISCARD,0,&map)))return;
    memcpy(map.pData,verts.data(),verts.size()*sizeof(V));c->Unmap(vb,0);
    ID3D11RenderTargetView *target=nullptr;
    if(FAILED(d->CreateRenderTargetView(back,nullptr,&target)))return;
    Saved saved(c);
    const D3D11_VIEWPORT vp{0,0,W,H,0.0f,1.0f};const UINT stride=sizeof(V),offset=0;
    c->OMSetRenderTargets(1,&target,nullptr);c->OMSetBlendState(blend,nullptr,~0u);c->OMSetDepthStencilState(depth,0);
    c->RSSetState(raster);c->RSSetViewports(1,&vp);c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);c->IASetInputLayout(layout);
    c->IASetVertexBuffers(0,1,&vb,&stride,&offset);
    c->GSSetShader(nullptr,nullptr,0);c->HSSetShader(nullptr,nullptr,0);c->DSSetShader(nullptr,nullptr,0);
    c->VSSetShader(vs,nullptr,0);c->PSSetShader(ps,nullptr,0);c->PSSetSamplers(0,1,&sampler);c->PSSetShaderResources(0,1,&atlas);
    c->Draw(static_cast<UINT>(verts.size()),0);
    saved.put(c);target->Release();
#ifndef NO_RUNTIME_LOG
    QueryPerformanceCounter(&t1);QueryPerformanceFrequency(&freq);
    const unsigned us=static_cast<unsigned>((t1.QuadPart-t0.QuadPart)*1000000/freq.QuadPart);
    draw_us_sum+=us;++draw_frames;if(us>draw_us_max)draw_us_max=us;
    const ULONGLONG now=GetTickCount64();
    if(now>=draw_next) {   // route_display_draw (frames | vertices << 20, mean us, max us) every 30 s (hl1210-50: max no longer cut at 4095)
        draw_next=now+30000;
        log_event("route_display_draw",static_cast<unsigned>(draw_frames&0xFFFFF)|static_cast<unsigned>(verts.size()&0xFFF)<<20,
                  static_cast<unsigned>(draw_us_sum/draw_frames),static_cast<unsigned>(draw_us_max));
        draw_us_sum=draw_frames=0;draw_us_max=0;
    }
#endif
}
static void draw(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC &desc,bool) {
    if(broken || !needs())return;
    __try {draw_raw(d,c,back,desc);}
    __except(fail_note::fault("route_display.draw",GetExceptionInformation())) {InterlockedExchange(&broken,1);log_event("route_display_broken",4,0,0);}
}
}   // namespace route_display
