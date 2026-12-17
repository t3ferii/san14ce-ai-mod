#pragma once
// The day walk shared by the sortie panel (sortie_days, combat DLL) and the route display (route_display, convenience DLL),
// 2026-12-10 hl1210-12: one walk, so a route label's last day is the panel's number. Checked against the graded restorations
// (San14Library recon/rules, pass): 2DB9A0 (mvb.cpp unit_step_body / advance) charges BF1B0(233310(2B3830(army))) = the terrain
// cost of the cell ENTERED (+0x48), adds 26AB00 to +0x14 only while +0x14 < cost (cap 1000), then enters when cost <= +0x14 and
// spends the cost; 26AB00 (mva.cpp) = int(1A4BCA4 x 2B2550(army, 22CAD0(army), 1, 0, 0) / (2B7BC0(army, 0) + 100)), and returns 0
// when 2B7450(army) (the target cell) is past the last cell; 22CAD0 (z_09.cpp) picks the water or land formation from the
// terrain of +0x2A; 2B7BC0 with no target reads +0x2A too. 267D90 shows int(ticks / 12.0f) (DAT 1357784 = 12.0).
// s60a: the convenience module compiles this unit for the leg_sink cell only (route_display walks in SAN14F_info.dll), hence maybe_unused.
namespace move_days {
static constexpr unsigned long long kMaxTicks=1200000;
struct State {unsigned long long ticks=0;unsigned acc=0;};
struct Fail {unsigned why=0,step=0;int cost=0,points=0;};
// copy: 0x400 bytes of ours. 9580 copies the army (267D90 does so without an alive check: the screen's army is a temporary one).
// An army with no target yet would earn 0 in 26AB00, so the copy gets the route's last cell through the first relay +0x2C with
// target kind -1 (2B7450 returns +0x2C then); only 26AB00's range check reads it. Returns true when that target was set.
[[maybe_unused]] static bool begin(Obj copy,Obj army,unsigned last,State &s) {
    fn<Obj(__fastcall *)(Obj,Obj)>(GA(GA_9580))(copy,army);
    bool set=false;
    if(fn<unsigned(__fastcall *)(Obj)>(GA(GA_2B7450))(copy)>48399 && last<48400) {
        copy[0x3C]=0xFF;*reinterpret_cast<unsigned short *>(copy+0x2C)=static_cast<unsigned short>(last);set=true;
    }
    s.ticks=0;s.acc=word(copy,0x14);if(s.acc>1000)s.acc=1000;
    return set;
}
[[maybe_unused]] static void end(Obj copy) {fn<void(__fastcall *)(Obj)>(GA(GA_223560))(copy);}
// Walks cells[0] -> cells[n-1] from s; at (optional, n entries) = the ticks when each cell is entered (at[0] = s.ticks before).
// Fail: why 1 cell / 2 cost / 3 no points / 4 tick cap, step = the cell index.
[[maybe_unused]] static bool walk(Obj copy,const unsigned *cells,size_t n,State &s,unsigned long long *at,Fail &f) {
    if(at && n)at[0]=s.ticks;
    for(size_t i=1;i<n;++i) {
        const unsigned here=cells[i-1],next=cells[i];f.step=static_cast<unsigned>(i);
        if(here>=48400 || next>=48400) {f.why=1;return false;}
        *reinterpret_cast<unsigned short *>(copy+0x2A)=static_cast<unsigned short>(here);
        Obj tile=table(0xE270,next,48399);
        Obj kind=valid(tile)?fn<Obj(__fastcall *)(Obj)>(GA(GA_233310))(tile):nullptr;
        f.cost=kind?fn<int(__fastcall *)(Obj)>(GA(GA_BF1B0))(kind):0;
        f.points=fn<int(__fastcall *)(Obj)>(GA(GA_26AB00))(copy);
        if(f.cost<=0 || f.cost>1000 || f.points<=0) {f.why=f.cost<=0 || f.cost>1000?2:3;return false;}
        for(;;) {   // one tick of 2DB9A0: earn while short of the cost (cap 1000), then enter when the points reach it
            if(++s.ticks>kMaxTicks) {f.why=4;return false;}
            if(s.acc<static_cast<unsigned>(f.cost)) {s.acc+=static_cast<unsigned>(f.points);if(s.acc>1000)s.acc=1000;}
            if(static_cast<unsigned>(f.cost)<=s.acc) {s.acc-=static_cast<unsigned>(f.cost);break;}
        }
        if(at)at[i]=s.ticks;
    }
    return true;
}
[[maybe_unused]] static int days_of(unsigned long long ticks) {return static_cast<int>(static_cast<float>(ticks)/12.0f);}
// The route editor's fresh leg (path_fast's site in 7C5000 -> route_display): route_display sets this while its switch is on; null = the
// site only forwards the search. s54d: path_fast lives in SAN14F_perf.dll and reads this cell of the convenience DLL (core.runtime leg_sink).
using LegSink=void(*)(Obj result,Obj ctx,unsigned start,Obj goals);
#ifndef SPLIT_PACKAGE
inline LegSink leg_sink=nullptr;
#else
// s60a: route_display sets it from SAN14F_info.dll, so the cell stays the convenience module's (core.runtime leg_sink, package_core.h); unbound = no
// sink. A copy of this DLL's own would never be read: path_fast (SAN14F_perf.dll) reads the convenience module's.
struct LegSinkCell {
    const LegSinkCell &operator=(LegSink f) const {if(services::package_leg_sink)*services::package_leg_sink=f;return *this;}
    operator LegSink() const {return services::package_leg_sink?*services::package_leg_sink:nullptr;}
};
inline const LegSinkCell leg_sink{};
#endif
// 2026-12-10 hl1210-16/17 (user 「중계 찍을땐 중계 찍을때마다 1일 이렇게 되는게 아쉽네」, 「여러무장 진형 기동이 다를떈 어떻게 해야할까」;
// counter-proposal confirmed hl1210-21): the sortie panel's own per-unit walk (sortie_days::days, combat DLL) for the route editor's
// labels (route_display, convenience DLL), through SAN14CombatRoutePanel. One count of the panel = the units 7C7550 counts in one go
// (until a commander comes again, on the same top state; the editor counts every frame). Plain data: a static instance is zero.
struct RoutePanel {
    static constexpr unsigned kVersion=1,kUnits=16,kCells=2048;
    unsigned version,seq,units,cells;   // seq 0 = nothing counted yet
    unsigned long long time,state;      // GetTickCount64 of the count's first unit; the top state then (the route editor)
    unsigned cell[kCells];              // unit 0's joined route (7C7350: each leg without its last cell)
    unsigned days[kUnits];              // each unit's 「이동 N일 소요」 (the panel's answer)
    unsigned char same[kUnits];         // 1 = the unit walked cell[] (its ticks are filled)
    unsigned ticks[kUnits][kCells];     // the ticks when the unit enters cell[i] (move_days::walk's at)
};
// Copies the last count into out when its seq differs from known; returns the seq (0 = none, or another version).
using RoutePanelGet=unsigned(__cdecl *)(unsigned version,unsigned known,RoutePanel *out);
}   // namespace move_days
