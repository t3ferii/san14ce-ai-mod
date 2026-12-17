#include "game_addresses.h"
#include "ic_gate.h"   // 2026-11-18: 184FF9 is IC hook 36 when the integrated patch's IC is installed
#include <array>
#include <utility>
struct SortieEntry {unsigned rva,size;unsigned char bytes[16];void *replacement;void **gate;};
static const SortieEntry sortie_entries[]={
    {GA(GA_49900),6,{0x48,0x8B,0xC4,0x55,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8D,0xA8,0x58},reinterpret_cast<void *>(&sortie_plan8),reinterpret_cast<void **>(&original_sortie_planners[0])},
    {GA(GA_478A0),6,{0x48,0x8B,0xC4,0x55,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8D,0xA8,0xD8},reinterpret_cast<void *>(&sortie_plan9),reinterpret_cast<void **>(&original_sortie_planners[1])},
    {GA(GA_4C6A0),6,{0x48,0x8B,0xC4,0x55,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8D,0xA8,0xC8},reinterpret_cast<void *>(&sortie_plan10),reinterpret_cast<void **>(&original_sortie_planners[2])},
    {GA(GA_4B830),6,{0x48,0x8B,0xC4,0x55,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8D,0x68,0x88},reinterpret_cast<void *>(&sortie_plan11),reinterpret_cast<void **>(&original_sortie_planners[3])},
    {GA(GA_45790),6,{0x48,0x8B,0xC4,0x55,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8D,0xA8,0xD8},reinterpret_cast<void *>(&sortie_plan22),reinterpret_cast<void **>(&original_sortie_planners[4])},
    {GA(GA_1EDC30),6,{0x40,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8D,0x6C,0x24},reinterpret_cast<void *>(&sortie_dispatch),reinterpret_cast<void **>(&original_sortie_dispatch)},
    {GA(GA_2B2550),6,{0x40,0x57,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x81,0xEC,0xF8,0x02,0x00,0x00,0x48},reinterpret_cast<void *>(&sortie_movement),reinterpret_cast<void **>(&original_sortie_movement)},
    {GA(GA_185710),5,{0x48,0x89,0x5C,0x24,0x18,0x48,0x89,0x54,0x24,0x10,0x55,0x56,0x57,0x41,0x54,0x41},reinterpret_cast<void *>(&sortie_search),reinterpret_cast<void **>(&original_sortie_search)},
};
// User decision 2026-10-30: preserve native entries for R42d / Batteki 1.7.
static const unsigned sortie_plan_sites[]={GA(GA_30BDC),GA(GA_30BF1),GA(GA_30C06),GA(GA_30BC7),GA(GA_30C1F)};
static const unsigned sortie_search_roots[]={GA(GA_45790),GA(GA_478A0),GA(GA_49900),GA(GA_4B830),GA(GA_4C6A0),GA(GA_A3370),GA(GA_1EDC30),GA(GA_22E690),GA(GA_22F4A0),GA(GA_26E260),GA(GA_2ECEA0),GA(GA_2ECF00),GA(GA_2F05A0),GA(GA_331780)};
// Depth <=8 E8 graph; direct tail JMPs cost zero, chained .pdata spans coalesced.
static const unsigned sortie_search_sites[]={
    GA(GA_47145),GA(GA_472AB),GA(GA_491E1),GA(GA_4932B),GA(GA_4B246),GA(GA_4B3AA),GA(GA_4BFDD),GA(GA_4E076),
    GA(GA_4E1DD),GA(GA_B6E69),GA(GA_BC6E4),GA(GA_1EE096),GA(GA_275281),GA(GA_27546C),GA(GA_275E6C),GA(GA_278389),
    GA(GA_2AEF87),GA(GA_2B0DA6),GA(GA_2B3EB2),GA(GA_2B4383),GA(GA_303FC9)
};
// Every E8 -> 2B0290 in the matching unpacked .text (CRC 6C7F386E).
static const unsigned sortie_movement_sites[]={
    GA(GA_B8EF),GA(GA_B95A),GA(GA_68A74),GA(GA_712BB),GA(GA_715AC),GA(GA_715F2),GA(GA_74006),GA(GA_744B4),GA(GA_744F9),GA(GA_74D11),
    GA(GA_74D56),GA(GA_87DA0),GA(GA_982F6),GA(GA_9830F),GA(GA_9A05B),GA(GA_9B334),GA(GA_9BA2D),GA(GA_9C48C),GA(GA_9FB56),GA(GA_A0F02),
    GA(GA_A197A),GA(GA_A1F24),GA(GA_A3EC5),GA(GA_B805D),GA(GA_C0305),GA(GA_CDF5B),GA(GA_CE4DB),GA(GA_CE51C),GA(GA_CE6B4),GA(GA_CE70A),
    GA(GA_CEB24),GA(GA_CF1C3),GA(GA_CF1E4),GA(GA_CF3ED),GA(GA_D17DF),GA(GA_D1821),GA(GA_184FF9),GA(GA_185B21),GA(GA_186462),GA(GA_18793A),
    GA(GA_1CBA11),GA(GA_25537B),GA(GA_25539D),GA(GA_267EE2),GA(GA_26AB48),GA(GA_342F96),GA(GA_343099),GA(GA_9262EB),GA(GA_92630D)
};
static_assert(sizeof(sortie_movement_sites)/sizeof(unsigned)==49,"all native movement calls");
static constexpr unsigned kSortieSearchCount=sizeof(sortie_search_sites)/sizeof(unsigned);
static constexpr unsigned kSortieSearchEnd=5+kSortieSearchCount;
static constexpr unsigned kSortieCallCount=kSortieSearchEnd+sizeof(sortie_movement_sites)/sizeof(unsigned);
static_assert(4096+kSortieCallCount*16<=8192,"sortie stubs fit allocated relay");
static SortieSearch sortie_search_nexts[kSortieSearchCount];
static SortieMovement sortie_movement_nexts[49];
template<unsigned K> static int __fastcall sortie_search_site(SortieNativePath *p,Obj c,unsigned f,unsigned *t,int a,int b,int d) {
    return sortie_search_next(sortie_search_nexts[K],p,c,f,t,a,b,d);
}
// local149 tribe_terrain_path (user 2026-11-14 "이민족 사이진형이나 장사 진형같은 경우는 숲이나 저산 중산 고산으로 이동 안하면 벌점을
// 줘서 숲 이나 산으로 이동하도록 유도 ... 중계경로를 가도로 잡는 경우가 있어"): 장사 (6) and 사이 (14) get 1.5x on terrain 5, 6, 8..11
// (숲·밀림·저산·중산·고산·산길; 22F7A0 rule, San14Sim combat_formulas.h). Only at the two path-cost CALLs (184FF9 in the A* 184D60,
// 18793A in its cost scaler 187880, cost = terrain cost / this mobility) and only for a computer army with a hostile army within
// 15 hexes (with none it takes the road as before): any other land hex costs
// kTribePathFactor^-1 times as much there, so the route keeps to forest and mountains. Real daily movement, the panel and the
// player (direct or delegated) are untouched; water, castle / gate / port hexes and other formations too. Off = native value.
static constexpr float kTribePathFactor=0.3f;
static constexpr unsigned char kTribeMoraleFloor=50;   // local153: below this morale the route is the native one
static bool tribe_path_site(unsigned k) {
    const unsigned site=sortie_movement_sites[k];
    return site==GA(GA_184FF9) || site==GA(GA_18793A);
}
// local149 (user "장사나 사이진형도 가도로 이동은 해야해 그런데 적이 주변 15칸에 있으면 경로 계산할때 그렇게 적용"): only while a hostile
// army (2CC630) is within kTribeFoeReach hexes of the army; answered once per army and game day (a stale answer is harmless).
static constexpr int kTribeFoeReach=15;
static bool tribe_foe_near(Obj army) {
    static volatile LONG day_of[501];static volatile LONG answer[501];
    const unsigned id=army_id(army);if(!id || id>500)return false;
    const LONG day=game_day()+1;
    if(day_of[id]==day)return answer[id]!=0;
    const unsigned own=army_force(army),here=word(army,0x2A);bool near_foe=false;
    if(here<48400)for(unsigned i=1;i<=500 && !near_foe;++i) {
        Obj o=table(0x7E838,i,500);if(!valid(o) || o==army)continue;
        const unsigned other=army_force(o);
        if(!other || other==own || word(o,0x2A)>=48400 || distance(here,word(o,0x2A))>kTribeFoeReach)continue;
        near_foe=fn<int(__fastcall *)(unsigned,unsigned)>(GA(GA_2CC630))(own,other)!=0;
    }
    InterlockedExchange(&answer[id],near_foe?1:0);InterlockedExchange(&day_of[id],day);
    return near_foe;
}
static float tribe_path(float value,Obj army,Obj formation,Obj tile) {
    if(!mod_features.tribe_terrain_path || !(value>0) || !valid(tile) || !valid(formation) || !valid(army))return value;
    const unsigned id=fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F7A0))(formation);
    if(id!=6 && id!=14)return value;
    const unsigned terrain=tile[0x10];
    if(terrain==5 || terrain==6 || (terrain>=8 && terrain<=11))return value;                       // the 1.5x ground
    if(terrain==12 || terrain==13 || terrain==14 || terrain==24 || (terrain>=16 && terrain<=18))return value;   // water, bases
    // local153 (user 2026-11-14 "사이/장사진형 사기가 떨어지면 평지로 내려와야하는데"): forest and hills drain more morale every 5 days
    // (terrain +0x40: plain / road 1, forest 2, 고산 / 산길 3), so under kTribeMoraleFloor (army +0x1A) the army takes the native route.
    if(army[0x1A]<kTribeMoraleFloor)return value;
    return computer_side_army(army) && tribe_foe_near(army)?value*kTribePathFactor:value;
}
#ifndef NO_RUNTIME_LOG
// local265 diagnostics (user 2026-11-19, performance proposal 3.1-1): which of the 49 native 2B2550 calls run so often. Every
// 262,144 calls the ten busiest sites since the previous report are logged as sortie_movement_site (site rva, calls, rank).
static volatile LONG sortie_site_calls[49];static volatile LONG sortie_site_total;
static void sortie_site_note(unsigned k) {
    InterlockedIncrement(&sortie_site_calls[k]);
    if((static_cast<unsigned>(InterlockedIncrement(&sortie_site_total))&0x3FFFFu)!=0)return;
    unsigned count[49],groups[50],extra[50];for(unsigned i=0;i<49;++i)count[i]=static_cast<unsigned>(InterlockedExchange(&sortie_site_calls[i],0));
    for(unsigned i=0;i<50;++i) {   // local268 (see sortie_site_groups)
        groups[i]=static_cast<unsigned>(InterlockedExchange(&sortie_site_groups[i],0));extra[i]=static_cast<unsigned>(InterlockedExchange(&sortie_site_extra[i],0));
    }
    for(unsigned rank=0;rank<10;++rank) {
        unsigned best=0;for(unsigned i=1;i<49;++i)if(count[i]>count[best])best=i;
        if(!count[best])break;
        log_event("sortie_movement_site",sortie_movement_sites[best],count[best],rank);
        log_event("sortie_movement_site_group",sortie_movement_sites[best],groups[best],extra[best]);count[best]=0;
    }
    if(groups[49])log_event("sortie_movement_site_group",0,groups[49],extra[49]);   // callers outside the 49 thunks
}
#endif
// One native 2B2550 call site: native (group slowest for computer sortie groups) -> ambush half -> season -> tribe path.
template<unsigned K> static float sortie_movement_value(Obj a,Obj f,int p,int m,Obj t) {
    // local67 (user 2026-11-12 "계속 기동력 그대로 표시되는데"): every native 2B2550 call goes through these 49 call-site
    // thunks, not through sortie_movement(), so the ambush half was never applied to real movement or to the panel.
    const float value=sortie_movement_next(sortie_movement_nexts[K],a,f,p,m,t,K);
    const float v=season_mobility::apply(value>0 && ambush_hook::slow(a)?value*0.5f:value,a,t);   // local68: half only until the first ZOC day; local135 snow / ice
    return tribe_path_site(K)?tribe_path(v,a,f,t):v;
}
// Indexes into sortie_movement_sites (checked at prepare_sortie).
static constexpr unsigned kSiteBoundaryLand=0,kSiteBoundaryWater=1,kSiteUnitDisplay=40,kSiteDailyMove=44;
// 2026-12-10 hl1210-4/5 (user 「부대위에 마우스오버했을때 나오는 헥스타일을 하얗게 칠해주는 경계선은 플레이할때 매우 민감한 문제기때문에
// 우리 모드가 이를 왜곡하고 있진 않은지 조사가 필요함」, 「기동력함수랑 이동예상 표시 정확도 같이 처리해」, counter-proposal item 1
// confirmed 「역제안대로 진행해줘」): the white 1-순 boundary is B7D0 on CalculateHexMoveCostThread (started by BED0). It floods cell
// costs from the army's cell on a copy of the army: budget int(2B2550(copy, land formation, 0, 0)) x 120, water cells x
// 2B2550(land) / 2B2550(water) (call sites B8EF, B95A). The daily move 26AB00 asks 2B2550 with 1 as the third argument, which
// adds the tactic movement stage (+0x4A), policy 0x30 and the formation policies 0x3B / 0x3C; the boundary asked with 0, so with
// those bonuses (own territory) the army walked past it. [officer_ui] move_estimate: both boundary calls ask with 1, the value the
// daily move uses. The flood, the leftover move points (+0x14: the budget is truncated to whole mobility before x120, so they
// cannot be added through this call without changing the water factor; logged below) and every other input stay original.
// Off = original. These two thunks run on B7D0's thread and read only the copy and the world tables, as the native calls do.
// The calendar day read straight from the world (as game_day_read in auto_commands / ccz_sprites): no game call, -1 before a game
// exists (title screen, fixtures); used by the boundary diagnostics and the display memo below.
static int calendar_day() {
    Obj root=world();Obj context=root?pointer(root,0x871E8):nullptr;if(!context)return -1;
    Obj d=context+0x34;return (static_cast<int>(*reinterpret_cast<short *>(d))*12+static_cast<signed char>(d[2]))*30+static_cast<signed char>(d[3])-31;
}
namespace move_estimate {
#ifndef NO_RUNTIME_LOG
// Diagnostic builds, logged when the first boundary of a new game day is drawn, for the day before:
// move_estimate_boundary_day (boundaries drawn, of them whole mobility changed by the mod's season / ambush (third argument 0) |
// whole mobility raised by the third argument 1 << 16, sum of those raises) and move_estimate_boundary_acc (boundaries whose army
// carries leftover move points, the largest leftover, boundaries drawn with the switch off). Only B7D0's thread writes these.
static unsigned runs,mod_changed,raised,raise_sum,acc_runs,acc_max,off_runs;static int day=-1;
static void boundary_note(Obj a,Obj f,int m,Obj t,float used,bool on) {
    const int today=calendar_day();if(today<0)return;
    if(today!=day) {
        if(runs) {
            log_event("move_estimate_boundary_day",runs,(mod_changed&0xFFFF)|(raised&0xFFFF)<<16,raise_sum);
            log_event("move_estimate_boundary_acc",acc_runs,acc_max,off_runs);
        }
        runs=mod_changed=raised=raise_sum=acc_runs=acc_max=off_runs=0;day=today;
    }
    ++runs;if(!on)++off_runs;
    const float raw0=sortie_movement_nexts[kSiteBoundaryLand](a,f,0,m,t);
    const float mod0=sortie_movement_value<kSiteBoundaryLand>(a,f,0,m,t);
    const float mod1=on?used:sortie_movement_value<kSiteBoundaryLand>(a,f,1,m,t);
    if(static_cast<int>(mod0)!=static_cast<int>(raw0))++mod_changed;
    const int r=static_cast<int>(mod1)-static_cast<int>(mod0);
    if(r>0) {++raised;raise_sum+=static_cast<unsigned>(r);}
    const unsigned acc=word(a,0x14);
    if(acc) {++acc_runs;if(acc>acc_max)acc_max=acc;}
}
#endif
}
// 2026-12-10 hl1210-5 (「게임 렉 제거」, no key of its own): 1CBA11 in 1CB940, the per-frame update of each army on the map, asks
// 2B2550 for every visible army every frame - 80.4% of all 2B2550 calls in the 영웅난무 local506 run (32.2 of 40.1 million) - and
// uses the value only for the walk animation speed (value / constant when above 29). The answer is kept per thread for the same
// army, formation, arguments, cell and game day; a new day or cell asks again. Off = every frame asks.
namespace display_memo {
struct Slot {Obj a=nullptr,f=nullptr,t=nullptr;int p=0,m=0,day=-1;unsigned cell=0;float v=0;};
static thread_local Slot slots[64];
#ifndef NO_RUNTIME_LOG
// Diagnostic builds: sortie_display_memo_day (kept answers, native calls, 0) when a new game day is first seen here.
static volatile LONG hits,misses,day=-1;
static void note(bool hit,int today) {
    if(hit)InterlockedIncrement(&hits);else InterlockedIncrement(&misses);
    if(InterlockedExchange(&day,today)!=today) {
        const LONG h=InterlockedExchange(&hits,0),n=InterlockedExchange(&misses,0);
        if(h || n)log_event("sortie_display_memo_day",static_cast<unsigned>(h),static_cast<unsigned>(n),0);
    }
}
#endif
template<unsigned K> static float get(Obj a,Obj f,int p,int m,Obj t) {
    const int today=a?calendar_day():-1;
    if(today<0)return sortie_movement_value<K>(a,f,p,m,t);
    const unsigned cell=word(a,0x2A);
    const uintptr_t key=reinterpret_cast<uintptr_t>(a);
    Slot &s=slots[static_cast<unsigned>((key>>4)^(key>>12))&63u];
    if(s.a==a && s.f==f && s.t==t && s.p==p && s.m==m && s.day==today && s.cell==cell) {
#ifndef NO_RUNTIME_LOG
        note(true,today);
#endif
        return s.v;
    }
    const float v=sortie_movement_value<K>(a,f,p,m,t);
    s.a=a;s.f=f;s.t=t;s.p=p;s.m=m;s.day=today;s.cell=cell;s.v=v;
#ifndef NO_RUNTIME_LOG
    note(false,today);
#endif
    return v;
}
}
template<unsigned K> static float __fastcall sortie_movement_site(Obj a,Obj f,int p,int m,Obj t) {
#ifndef NO_RUNTIME_LOG
    sortie_site_note(K);
#endif
    if constexpr(K==kSiteBoundaryLand || K==kSiteBoundaryWater) {
        const bool on=mod_features.move_estimate;
        const float v=sortie_movement_value<K>(a,f,on?1:p,m,t);
#ifndef NO_RUNTIME_LOG
        if constexpr(K==kSiteBoundaryLand) {if(diagnostic_logging)move_estimate::boundary_note(a,f,m,t,v,on);}
#endif
        return v;
    } else if constexpr(K==kSiteUnitDisplay) {
        return mod_features.performance?display_memo::get<K>(a,f,p,m,t):sortie_movement_value<K>(a,f,p,m,t);
    } else {
        return sortie_movement_value<K>(a,f,p,m,t);
    }
}
// 2026-12-10 hl1209-4 (user 「출진할떄 나오는 이동 x일 소요도 zoc계산에 포함안되어 부정확한데 이것도 같이 고칠수 있나?」, counter-proposal
// item 2 confirmed 「역제안대로 진행해줘」): the sortie screen's 「이동 N일 소요」 is 267D90(army, route) = int(sum over the route of
// int(terrain cost of the cell entered / int(2B2550(copy on the previous cell, formation of the cell ENTERED, 1))) / 12): no ZOC,
// the next cell's formation, no leftover move points. The daily move (2DB9A0) earns 26AB00(army) = int(100 x 2B2550(army,
// formation of its CURRENT cell, 1) / (ZOC + 100)) points every tick (12 a day, at most 1000 kept) and enters the next cell once
// the points reach its terrain cost, keeping the rest. [officer_ui] move_estimate, the screen's call only (7C7550; the computer
// callers CF150 and 267B80 keep the original answer): the same route is walked tick by tick on a copy of the army with 26AB00
// itself (ZOC from the enemies where they stand now, the formation of the cell the army stands on, the copy's leftover points);
// the day count keeps the original's int(ticks / 12). The original still runs first: it frees the route list it was handed.
// A route it cannot walk (no cost, no points, over the tick cap) keeps the original answer. Off = not installed (original).
#include "move_days_core.inl"
namespace sortie_days {
using Days=int(__fastcall *)(Obj,Obj);
static Days gate;
static unsigned computer_return[2];   // rva after the CALLs in CF150 and 267B80
static constexpr unsigned kMaxCells=2048;
// The walk itself: move_days (move_days_core.inl, shared with the route display).
#ifndef NO_RUNTIME_LOG
static volatile LONG fail_logged,target_set;
#endif
static bool estimate(Obj army,const std::vector<unsigned> &cells,int &days,unsigned &ticks_out,std::vector<unsigned long long> *at=nullptr) {
    // 267D90 copies its army with 9580 without an alive check (the screen's army is a temporary one), so only null is refused
    if(cells.size()<2 || !army) {
#ifndef NO_RUNTIME_LOG
        if(InterlockedIncrement(&fail_logged)<=40)log_event("move_estimate_days_fail",army?5u:6u,static_cast<unsigned>(cells.size()),0);
#endif
        return false;
    }
    alignas(16) unsigned char copy[0x400];   // 9580 writes up to +0x200 (267D90 keeps 0x200 for it)
    move_days::State s;
    const bool set=move_days::begin(copy,army,cells.back(),s);
#ifndef NO_RUNTIME_LOG
    if(set)InterlockedIncrement(&target_set);
#else
    (void)set;
#endif
    move_days::Fail f;
    if(at)at->assign(cells.size(),0);
    const bool ok=move_days::walk(copy,cells.data(),cells.size(),s,at?at->data():nullptr,f);
    move_days::end(copy);
#ifndef NO_RUNTIME_LOG
    // Diagnostic builds, first 40: move_estimate_days_fail (reason 1 cell / 2 cost / 3 no points / 4 tick cap | step << 8 |
    // targets set so far << 20, cost, points; reason 5 = fewer than 2 route cells, 6 = no army, 7 = no route list: value = cells);
    // the screen then keeps the original answer.
    if(!ok && InterlockedIncrement(&fail_logged)<=40)
        log_event("move_estimate_days_fail",f.why|(f.step&0xFFF)<<8|(static_cast<unsigned>(target_set)&0xFFF)<<20,
                  static_cast<unsigned>(f.cost),static_cast<unsigned>(f.points));
#endif
    if(!ok)return false;
    ticks_out=static_cast<unsigned>(s.ticks);
    days=move_days::days_of(s.ticks);
    return true;
}
#ifndef NO_RUNTIME_LOG
static volatile LONG logged;
#endif
// 2026-12-10 hl1210-16/17: each screen count also goes to the route display's editing labels (move_days::RoutePanel,
// SAN14CombatRoutePanel below). The UI thread writes, the convenience DLL's map tick (UI thread too) copies; the lock is cheap.
// One count = the units until a commander comes again (the editor counts every frame; the screen's army is one temporary copy, so
// its pointer says nothing), on the same top state, at most 16.
static SRWLOCK panel_lock=SRWLOCK_INIT;
static move_days::RoutePanel panel;
static unsigned panel_leader[move_days::RoutePanel::kUnits];
static Obj top_state() {   // the state manager 11040: count +0x10, states +0x20 (as advisor_briefing::top_state)
    Obj m=fn<Obj(__fastcall *)()>(GA(GA_11040))();if(!m)return nullptr;
    const auto count=*reinterpret_cast<const unsigned long long *>(m+0x10);
    Obj states=pointer(m,0x20);return states && count && count<=256?pointer(states,static_cast<unsigned>((count-1)*8)):nullptr;
}
static void panel_note(Obj army,const std::vector<unsigned> &cells,const std::vector<unsigned long long> &at,int days) {
    using P=move_days::RoutePanel;
    const ULONGLONG now=GetTickCount64();
    const unsigned long long state=reinterpret_cast<unsigned long long>(top_state());
    const unsigned leader=word(army,0x12);
    const unsigned n=static_cast<unsigned>((std::min)(cells.size(),static_cast<size_t>(P::kCells)));
    AcquireSRWLockExclusive(&panel_lock);
    bool again=false;for(unsigned i=0;i<panel.units && i<P::kUnits;++i)again=again || panel_leader[i]==leader;
    if(again || panel.units>=P::kUnits || panel.state!=state || !panel.units) {   // a new count of the panel
        panel.units=0;panel.time=now;panel.state=state;panel.cells=n;
        for(unsigned i=0;i<n;++i)panel.cell[i]=cells[i];
    }
    const unsigned u=panel.units;panel_leader[u]=leader;
    bool same=cells.size()==panel.cells && at.size()==cells.size();
    for(unsigned i=0;same && i<n;++i)same=panel.cell[i]==cells[i];
    panel.days[u]=static_cast<unsigned>(days);panel.same[u]=same?1:0;
    if(same)for(unsigned i=0;i<n;++i)panel.ticks[u][i]=at[i]>0xFFFFFFFFull?0xFFFFFFFFu:static_cast<unsigned>(at[i]);
    panel.units=u+1;panel.version=P::kVersion;
    if(!++panel.seq)panel.seq=1;
    ReleaseSRWLockExclusive(&panel_lock);
}
// s53b (2026-12-15, refactor1214-11, switch independence): the hook is a backend of two switches. [officer_ui] move_estimate
// replaces the screen's days; [officer_ui] route_display only needs the walk for its editing labels (panel_note), so with
// move_estimate off the screen keeps the original days and the labels still get the count. s53e: the subscriber list is the hub's
// (native_core.inl sortie_days_wanted), so this module reads no other module's switch.
static bool wanted() {return sortie_days_wanted();}
static int __fastcall days(Obj army,Obj route) {
    const uintptr_t back=reinterpret_cast<uintptr_t>(_ReturnAddress())-reinterpret_cast<uintptr_t>(image);
    if(!wanted() || back==computer_return[0] || back==computer_return[1])return gate(army,route);
    const bool replace=mod_features.move_estimate;
    if(!route) {
#ifndef NO_RUNTIME_LOG
        if(InterlockedIncrement(&fail_logged)<=40)log_event("move_estimate_days_fail",7,0,0);
#endif
        return gate(army,route);
    }
    std::vector<unsigned> cells;
    {
        Obj handle=pointer(route,8);const unsigned id=handle?dword(handle,0):~0u;Obj pool=pointer(image,GA(GA_1B5F9F0));
        if(pool && id<dword(image,GA(GA_1B5FA20)))
            for(Obj n=pointer(pool,id*8ull);n && cells.size()<kMaxCells;n=pointer(n,8))cells.push_back(dword(n,0));
    }
    const int original=gate(army,route);   // frees the route list
    int estimate_days=0;unsigned ticks=0;std::vector<unsigned long long> at;
    if(!estimate(army,cells,estimate_days,ticks,&at))return original;
    panel_note(army,cells,at,estimate_days);
    if(!replace)return original;   // s53b: route display only, the screen keeps its own days (no move_estimate_days line)
#ifndef NO_RUNTIME_LOG
    // Diagnostic builds, first 80 screen calls: move_estimate_days (original days | new days << 16, route cells, ticks).
    if(InterlockedIncrement(&logged)<=80)
        log_event("move_estimate_days",static_cast<unsigned>(original&0xFFFF)|static_cast<unsigned>(estimate_days&0xFFFF)<<16,
                  static_cast<unsigned>(cells.size()),ticks);
#endif
    return estimate_days;
}
static bool call_ok(unsigned site,unsigned target) {
    int delta=0;if(site)memcpy(&delta,image+site+1,4);
    return site && target && image[site]==0xE8 && site+5+static_cast<unsigned>(delta)==target;
}
static bool prepare(CodeLink &link) {
    if(!wanted())return false;
    const unsigned rva=GA(GA_267D90),cf=GA(GA_CF150),rt=GA(GA_267B80);
    static const unsigned char entry[5]={0x48,0x8B,0xC4,0x55,0x56};   // MOV RAX,RSP / PUSH RBP / PUSH RSI
    const bool callers=cf && rt && call_ok(cf+0x1DA,rva) && call_ok(rt+0x1AC,rva);
    if(!rva || !callers || memcmp(image+rva,entry,sizeof(entry))!=0) {log_event("move_estimate_days_skip",rva,callers?1u:0u,0);return false;}
    Obj relay=allocate_near(image+rva);
    if(!relay) {log_event("move_estimate_days_skip",rva,2,0);return false;}
    absolute_jump(relay,reinterpret_cast<void *>(&days));
    Obj g=relay+32;memcpy(g,entry,sizeof(entry));absolute_jump(g+sizeof(entry),image+rva+sizeof(entry));
    DWORD old;
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),relay,64)) {
        VirtualFree(relay,0,MEM_RELEASE);log_event("move_estimate_days_skip",rva,3,0);return false;}
    gate=reinterpret_cast<Days>(g);
    computer_return[0]=cf+0x1DF;computer_return[1]=rt+0x1B1;
    if(!prepare_link(link,rva,0xE9,relay)) {log_event("move_estimate_days_skip",rva,4,0);return false;}
    return true;
}
}
// 2026-12-10 hl1210-16/17: the route display (convenience DLL) reads the panel's last count (move_days::RoutePanelGet).
static unsigned __cdecl SAN14CombatRoutePanel(unsigned version,unsigned known,move_days::RoutePanel *out) {
    using P=move_days::RoutePanel;
    if(version!=P::kVersion || !out)return 0;
    AcquireSRWLockShared(&sortie_days::panel_lock);
    const P &p=sortie_days::panel;const unsigned seq=p.seq;
    if(seq && seq!=known) {
        out->version=p.version;out->seq=seq;out->units=p.units;out->cells=p.cells;out->time=p.time;out->state=p.state;
        memcpy(out->cell,p.cell,sizeof(unsigned)*p.cells);
        for(unsigned u=0;u<p.units;++u) {
            out->days[u]=p.days[u];out->same[u]=p.same[u];
            if(p.same[u])memcpy(out->ticks[u],p.ticks[u],sizeof(unsigned)*p.cells);
        }
    }
    ReleaseSRWLockShared(&sortie_days::panel_lock);
    return seq;
}
template<size_t... K> static auto sortie_search_thunks(std::index_sequence<K...>) {
    return std::array<SortieSearch,sizeof...(K)>{{&sortie_search_site<K>...}};
}
template<size_t... K> static auto sortie_movement_thunks(std::index_sequence<K...>) {
    return std::array<SortieMovement,sizeof...(K)>{{&sortie_movement_site<K>...}};
}
struct SortieCode {CodeLink dispatch{};CallLink calls[kSortieCallCount]{};bool ready[kSortieCallCount]{};bool dispatch_ready=false;
    CodeLink days{};bool days_ready=false;};   // 2026-12-10 sortie_days (267D90 entry, screen caller only)
static Obj sortie_call_target(unsigned site,unsigned native) { COST_SCOPE("sortie_links:sortie_call_target");
    if(image[site]!=0xE8)return nullptr;
    int delta;memcpy(&delta,image+site+1,4);
    uintptr_t target=reinterpret_cast<uintptr_t>(image+site+5)+delta;
    auto pe=reinterpret_cast<IMAGE_NT_HEADERS64 *>(image+reinterpret_cast<IMAGE_DOS_HEADER *>(image)->e_lfanew);
    uintptr_t begin=reinterpret_cast<uintptr_t>(image),end=begin+pe->OptionalHeader.SizeOfImage;
    return target==begin+native || target<begin || target>=end?reinterpret_cast<Obj>(target):nullptr;
}
// Validate exactly this CALL, including raw calls crossing a 16-byte block.
static bool sortie_call_publish(CallLink &c) { COST_SCOPE("sortie_links:sortie_call_publish");
    int delta;memcpy(&delta,image+c.site+1,4);
    return image[c.site]==0xE8 && delta==c.original && call_publish(c);
}
static void sortie_call_restore(CallLink &c) { COST_SCOPE("sortie_links:sortie_call_restore");
    if(!c.published || image[c.site]!=0xE8)return;
    int delta;memcpy(&delta,image+c.site+1,4);if(delta!=c.redirected)return;
    if(c.raw)call_write(c.site,c.redirected,c.original);
    else {
        // Restore only our five bytes; preserve later edits to neighbouring calls.
        CodeLink undo{};undo.block=c.site&~15u;
        memcpy(undo.original,image+undo.block,16);memcpy(undo.modified,undo.original,16);
        memcpy(undo.modified+(c.site-undo.block)+1,&c.original,4);
        replace_code16(undo.block,undo.original,undo.modified);
    }
    c.published=false;
}
// Set false by combat_address_gates (game_addresses_gates.inl): an id the sortie family needs is unresolved in this build.
static bool sortie_addr_ok=true;
static bool sortie_guards_match() { COST_SCOPE("sortie_links:sortie_guards_match");
    if(!sortie_addr_ok)return true;   // family switched off: nothing of it is prepared or published
    // A changed search/movement/dispatch site never disables the other calls.
    for(unsigned i=0;i<5;++i)if(sortie_call_target(sortie_plan_sites[i],sortie_entries[i].rva))return true;
    return false;
}
static unsigned sortie_native(unsigned k) {return k<5?sortie_entries[k].rva:k<kSortieSearchEnd?GA(GA_185710):GA(GA_2B2550);}
// One CALL of the family: its current target becomes next, the CALL is prepared to point at stub (which holds the tail jump).
// Shared by prepare_sortie and the late rebind, so the family keeps one call_prepare. 0 = ready, 1 = no usable target, 2 = not preparable.
static unsigned sortie_call_bind(CallLink &c,unsigned k,Obj stub) { COST_SCOPE("sortie_links:sortie_call_bind");
    unsigned site=k<5?sortie_plan_sites[k]:k<kSortieSearchEnd?sortie_search_sites[k-5]:sortie_movement_sites[k-kSortieSearchEnd];
    Obj next=sortie_call_target(site,sortie_native(k));
    if(!next || next==stub)return 1;
    if(!call_prepare(c,site,stub))return 2;
    if(k<5)original_sortie_planners[k]=reinterpret_cast<SortiePlanner>(next);
    else if(k<kSortieSearchEnd)sortie_search_nexts[k-5]=reinterpret_cast<SortieSearch>(next);
    else sortie_movement_nexts[k-kSortieSearchEnd]=reinterpret_cast<SortieMovement>(next);
    return 0;
}
static bool prepare_sortie(SortieCode &code,Obj relay) { COST_SCOPE("sortie_links:prepare_sortie");
    code={};
    if(!sortie_addr_ok)return true;
    original_sortie_dispatch=reinterpret_cast<SortieDispatch>(image+GA(GA_1EDC30));
    original_sortie_movement=reinterpret_cast<SortieMovement>(image+GA(GA_2B2550));
    original_sortie_search=reinterpret_cast<SortieSearch>(image+GA(GA_185710));
    const auto searches=sortie_search_thunks(std::make_index_sequence<kSortieSearchCount>{});
    const auto movements=sortie_movement_thunks(std::make_index_sequence<49>{});
    unsigned planners=0;
    // [4096,4096+kSortieCallCount*16): 16-byte tail jumps; native entries intact.
    for(unsigned k=0;k<kSortieCallCount;++k) {
        Obj stub=relay+4096+k*16;
        void *replacement=k<5?sortie_entries[k].replacement:k<kSortieSearchEnd?reinterpret_cast<void *>(searches[k-5]):reinterpret_cast<void *>(movements[k-kSortieSearchEnd]);
        absolute_jump(stub,replacement);
        if(const unsigned rc=sortie_call_bind(code.calls[k],k,stub)) {
            const unsigned site=k<5?sortie_plan_sites[k]:k<kSortieSearchEnd?sortie_search_sites[k-5]:sortie_movement_sites[k-kSortieSearchEnd];
            log_event("sortie_call_skip",site,sortie_native(k),rc-1);continue;}
        if(k<5)++planners;
        code.ready[k]=true;
    }
    // 1EC890 retains its original six-byte entry gate at [2432,2496).
    const auto &e=sortie_entries[5];Obj stub=relay+2432,gate=stub+32;
    if(!ga::mcmp_at(image,e.rva,e.bytes,16)) {
        absolute_jump(stub,e.replacement);memcpy(gate,e.bytes,e.size);
        absolute_jump(gate+e.size,image+e.rva+e.size);*e.gate=gate;
        code.dispatch_ready=prepare_link(code.dispatch,e.rva,0xE9,stub);
        if(code.dispatch_ready)code.dispatch.modified[e.rva-code.dispatch.block+5]=0x90;
    }
    if(!code.dispatch_ready)log_event("sortie_call_skip",e.rva,e.rva,2);
    if(sortie_movement_sites[kSiteBoundaryLand]==GA(GA_B8EF) && sortie_movement_sites[kSiteBoundaryWater]==GA(GA_B95A) &&
       sortie_movement_sites[kSiteUnitDisplay]==GA(GA_1CBA11) && sortie_movement_sites[kSiteDailyMove]==GA(GA_26AB48))
        code.days_ready=sortie_days::prepare(code.days);
    else log_event("move_estimate_days_skip",0,5,0);
    return planners!=0;
}
// The CALL changed between prepare and publish (with the IC gate the combat publish runs after IC's start-up check, minutes
// later): take its new target as next and point at the same stub. False = not an E8 any more, or no usable target.
static bool sortie_call_rebind(unsigned k,CallLink &c) { COST_SCOPE("sortie_links:sortie_call_rebind");
    return sortie_call_bind(c,k,image+c.site+5+c.redirected)==0;
}
static bool publish_sortie(SortieCode &code) { COST_SCOPE("sortie_links:publish_sortie");
    if(!sortie_addr_ok)return true;
    unsigned planners=0;
    const bool ic=ic_gate::installed();
    for(unsigned k=0;k<kSortieCallCount;++k)if(code.ready[k]) {
        CallLink &c=code.calls[k];
        // 2026-11-18: IC hook 36 replaces the 184FF9 movement CALL when its feature is on. Chain behind it; never take the
        // site first (IC would then refuse its own hook). Still original after IC's check = IC left it alone: skip this one site.
        if(ic && c.site==GA(GA_184FF9) && sortie_call_target(c.site,sortie_native(k))==image+sortie_native(k)) {
            log_event("sortie_call_skip",c.site,0,4);continue;}
        if(sortie_call_publish(c)) {if(k<5)++planners;continue;}
        if(sortie_call_rebind(k,c) && sortie_call_publish(c)) {if(k<5)++planners;log_event("sortie_call_chained_late",c.site,0,0);continue;}
        log_event("sortie_call_skip",c.site,0,3);
    }
    if(code.dispatch_ready && !publish_link(code.dispatch))log_event("sortie_call_skip",GA(GA_1EDC30),0,3);
    if(code.days_ready) {
        const bool days_in=publish_link(code.days);   // outside log_event: release builds drop its arguments (hire1217-26)
        log_event(days_in?"move_estimate_days_installed":"move_estimate_days_skip",GA(GA_267D90),6,0);
    }
    return planners!=0;
}
static void restore_sortie(SortieCode &code) { COST_SCOPE("sortie_links:restore_sortie");
    restore_link(code.dispatch);
    restore_link(code.days);
    for(unsigned k=kSortieCallCount;k>0;--k)sortie_call_restore(code.calls[k-1]);
}
