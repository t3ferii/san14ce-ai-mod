#pragma once
// The 49 native calls of the mobility getter 2B2550 and what both of their possible owners do with them (indep1222-3, 2026-12-22; cut out of
// native_sortie_links.inl unchanged). One owner at a time: SAN14_CombatAI.dll while it is in, else SAN14_Convenience.dll
// (native_combat_standin.inl). A variable here exists once per DLL; only the owner's is used.
#include "game_addresses.h"
using SortieMovement=float(__fastcall *)(Obj,Obj,int,int,Obj);
// Every E8 -> 2B0290 in the matching unpacked .text (CRC 6C7F386E).
static const unsigned sortie_movement_sites[]={
    GA(GA_B8EF),GA(GA_B95A),GA(GA_68A74),GA(GA_712BB),GA(GA_715AC),GA(GA_715F2),GA(GA_74006),GA(GA_744B4),GA(GA_744F9),GA(GA_74D11),
    GA(GA_74D56),GA(GA_87DA0),GA(GA_982F6),GA(GA_9830F),GA(GA_9A05B),GA(GA_9B334),GA(GA_9BA2D),GA(GA_9C48C),GA(GA_9FB56),GA(GA_A0F02),
    GA(GA_A197A),GA(GA_A1F24),GA(GA_A3EC5),GA(GA_B805D),GA(GA_C0305),GA(GA_CDF5B),GA(GA_CE4DB),GA(GA_CE51C),GA(GA_CE6B4),GA(GA_CE70A),
    GA(GA_CEB24),GA(GA_CF1C3),GA(GA_CF1E4),GA(GA_CF3ED),GA(GA_D17DF),GA(GA_D1821),GA(GA_184FF9),GA(GA_185B21),GA(GA_186462),GA(GA_18793A),
    GA(GA_1CBA11),GA(GA_25537B),GA(GA_25539D),GA(GA_267EE2),GA(GA_26AB48),GA(GA_342F96),GA(GA_343099),GA(GA_9262EB),GA(GA_92630D)
};
static_assert(sizeof(sortie_movement_sites)/sizeof(unsigned)==49,"all native movement calls");
// Indexes into sortie_movement_sites (checked at prepare_sortie).
static constexpr unsigned kSiteBoundaryLand=0,kSiteBoundaryWater=1,kSiteUnitDisplay=40,kSiteDailyMove=44;
// The calendar day read straight from the world (as game_day_read in auto_commands / ccz_sprites): no game call, -1 before a game
// exists (title screen, fixtures); used by the boundary diagnostics and the display memo below.
static int calendar_day() {
    Obj root=world();Obj context=root?pointer(root,0x871E8):nullptr;if(!context)return -1;
    Obj d=context+0x34;return (static_cast<int>(*reinterpret_cast<short *>(d))*12+static_cast<signed char>(d[2]))*30+static_cast<signed char>(d[3])-31;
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
template<class Ask> static float get(Obj a,Obj f,int p,int m,Obj t,Ask ask) {   // ask: the thunk's own value
    const int today=a?calendar_day():-1;
    if(today<0)return ask(a,f,p,m,t);
    const unsigned cell=word(a,0x2A);
    const uintptr_t key=reinterpret_cast<uintptr_t>(a);
    Slot &s=slots[static_cast<unsigned>((key>>4)^(key>>12))&63u];
    if(s.a==a && s.f==f && s.t==t && s.p==p && s.m==m && s.day==today && s.cell==cell) {
#ifndef NO_RUNTIME_LOG
        note(true,today);
#endif
        return s.v;
    }
    const float v=ask(a,f,p,m,t);
    s.a=a;s.f=f;s.t=t;s.p=p;s.m=m;s.day=today;s.cell=cell;s.v=v;
#ifndef NO_RUNTIME_LOG
    note(false,today);
#endif
    return v;
}
}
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
