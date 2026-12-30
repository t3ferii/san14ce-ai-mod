// The places of SAN14_CombatAI.dll that serve switches of other tabs (indep1222-3, user 2026-12-22 「각각 스위치가 독립적으로 작동하게」 「나머지
// 전체다 분리해줘」). SAN14_Convenience.dll takes them only while the combat module does not have them: 모드 전투 지휘 off, its DLL missing,
// or its hooks refused. No combat rule lives here: a computer force keeps the original AI.
//  - [officer_ui] move_estimate: the white one-turn boundary (B8EF, B95A), both calls or neither.
//  - [game_flow] ambush: condition 29 and the range test (native_ambush_combat.inl), half mobility at all 49 calls of 2B2550.
//  - 게임 렉 제거: the per-frame mobility of the armies on screen (1CBA11).
//  - [game_flow] district_policy: the entry 1EC890 (native_district_intercept_link.inl, published by native_split_install.inl).
// owner is decided once, after the combat module's publish (native_adapter.cpp install / ic_late_publish): pending until 통합패치's start
// check is over when it is installed. The thunks read their switch at every call, so a switch that goes off gives the original answer; one
// that goes on in the mod window gets its missing calls from sync().
#include "movement_sites.inl"
#include "ambush_shared.h"
#include "ic_gate.h"
#include <array>
#include <utility>
namespace combat_standin {
enum : LONG {kPending=0,kCombat=1,kOurs=2};
static volatile LONG owner;   // bridge_cell "combat.owner"
static LONG owned_by() {return InterlockedCompareExchange(&owner,0,0);}
static CallLink moves[49];
static SortieMovement nexts[49];
static bool refused[49],ambush_refused,started;
static volatile LONG border;   // both boundary calls are ours
static Obj relay;
template<unsigned K> static float value(Obj a,Obj f,int p,int m,Obj t) {
    const float v=nexts[K](a,f,p,m,t);
    return v>0 && ambush_hook::slow(a)?v*0.5f:v;
}
template<unsigned K> static float __fastcall site(Obj a,Obj f,int p,int m,Obj t) { COST_SCOPE_HOT("combat_standin:movement");
    if constexpr(K==kSiteBoundaryLand || K==kSiteBoundaryWater)return value<K>(a,f,mod_features.move_estimate && border?1:p,m,t);
    else if constexpr(K==kSiteUnitDisplay)return mod_features.performance?display_memo::get(a,f,p,m,t,&value<K>):value<K>(a,f,p,m,t);
    else return value<K>(a,f,p,m,t);
}
template<size_t... K> static std::array<SortieMovement,sizeof...(K)> thunks(std::index_sequence<K...>) {return {{&site<K>...}};}
static bool make_relay() {
    if(relay)return true;
    Obj page=allocate_near(image+sortie_movement_sites[0],0x1000);if(!page)return false;
    const auto to=thunks(std::make_index_sequence<49>{});
    for(unsigned k=0;k<49;++k)absolute_jump(page+k*16,reinterpret_cast<void *>(to[k]));
    DWORD old=0;
    if(!VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),page,4096)) {VirtualFree(page,0,MEM_RELEASE);return false;}
    relay=page;return true;
}
static bool wanted(unsigned k) {
    const auto &f=mod_features;
    return f.ambush || (f.move_estimate && (k==kSiteBoundaryLand || k==kSiteBoundaryWater)) || (f.performance && k==kSiteUnitDisplay);
}
// The CALL keeps whatever it called before as its next (the game's function or another mod's); any other bytes = refused.
static bool take(unsigned k) {   // false = left for later
    CallLink &c=moves[k];const unsigned at=sortie_movement_sites[k];
    const Obj next=at?sortie_call_target(at,GA(GA_2B2550)):nullptr;
    if(next==image+GA(GA_2B2550) && at==GA(GA_184FF9) && ic_gate::installed())return false;   // 통합패치's own place: only behind it (native_sortie_links.inl)
    bool ok=false;
    if(next && make_relay()) {
        c=CallLink{};nexts[k]=reinterpret_cast<SortieMovement>(next);
        ok=call_prepare(c,at,relay+k*16) && sortie_call_publish(c);
    }
    if(!ok) {refused[k]=true;log_event("combat_standin_skip",at,0,0);}
    return true;
}
static bool march() {return owned_by()==kOurs && ambush_hook::ready && moves[kSiteDailyMove].published;}
static void sync() { COST_SCOPE("combat_standin:sync");
    if(owned_by()!=kOurs || !started || mod_features.trace_original)return;
    bool any=false;
    for(unsigned k=0;k<49;++k)if(wanted(k) && !moves[k].published && !refused[k]) any|=take(k);
    if(!border && moves[kSiteBoundaryLand].published && moves[kSiteBoundaryWater].published)InterlockedExchange(&border,1);
    if(mod_features.ambush && !ambush_hook::ready && !ambush_refused) {
        any=true;
        if(ambush_hook::prepare() || !ambush_hook::publish()) {ambush_hook::restore();ambush_refused=true;}
    }
    if(!any)return;
    unsigned in=0;for(const CallLink &c:moves)if(c.published)++in;
    const unsigned marching=march()?1u:0u;
    log_event("combat_standin",in,border?1u:0u,marching);
    start_state::add("combat owner=%d moves=%u march=%u",static_cast<int>(kOurs),in,marching);
}
static void start() {started=true;ambush_standin::march=&march;sync();}
static void restore() {
    started=false;InterlockedExchange(&border,0);ambush_hook::restore();
    for(unsigned k=49;k>0;--k)sortie_call_restore(moves[k-1]);
}
}
