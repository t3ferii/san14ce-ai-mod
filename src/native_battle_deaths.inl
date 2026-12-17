// AI battle death cut-in and game record (docs/HISTORY.md S4, 2026-11-06). Own source re-implementation of the ModPack v1.6
// BattleDeaths blob; no blob machine code runs. Registered with the Layout manager as owner "battle_deaths": one span (295C5F, relay)
// first, then 4 CALL rows (2 x 368360 cut-in visibility, 2 x 295AA0 death record). Everything runs on the game's own UI/AI thread
// inside those hooks; activation only registers. Pure byte tables and the relay builder come from battle_deaths_profile.h (bdp, fixture-tested).
// Included by native_split_install.inl (SPLIT_MODPACK), after native_modpack.inl and before native_trait_hover.inl.
#include <string.h>
#include <stdint.h>
#include "battle_deaths_profile.h"

namespace battle_deaths {
using Visible=uint64_t(__fastcall *)(Obj request,Obj position);                                                // 368360
using Record=uint64_t(__fastcall *)(Obj,Obj,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);   // 295AA0 (9 arguments)
struct Scope {Obj person;unsigned site;};
static thread_local Scope scope;          // the death being recorded by this thread (295AA0 call in progress)
static volatile LONG active;              // set once everything is registered
static bool installed;
static void *next_visible[2],*next_record[2];

// ------------------------------------------------------------------------------------------------------------------------
// diagnostics (bounded: once per key or a small total cap)
// ------------------------------------------------------------------------------------------------------------------------
#ifndef NO_RUNTIME_LOG
static volatile LONG cutin_seen[2][3],record_seen[2],forced_seen,fault_seen[3];
static bool take(volatile LONG &counter,LONG cap) {return InterlockedIncrement(&counter)<=cap;}
#endif
[[maybe_unused]] static unsigned person_id(Obj person) {   // person+0x10 (u16), 0xFFFF when unreadable
    __try {return *reinterpret_cast<const unsigned short *>(person+0x10);}
    __except(EXCEPTION_EXECUTE_HANDLER) {return 0xFFFF;}
}
[[maybe_unused]] static int queued_of(Obj request) {       // request+0x1E0, -1 when unreadable
    __try {return request?*reinterpret_cast<const int *>(request+kBattleDeathsRequestQueuedOff):0;}
    __except(EXCEPTION_EXECUTE_HANDLER) {return -1;}
}
static void note_cutin([[maybe_unused]] unsigned site,[[maybe_unused]] unsigned result,[[maybe_unused]] Obj request) {
#ifndef NO_RUNTIME_LOG
    if(site<2 && result<3 && take(cutin_seen[site][result],16))log_event("battle_deaths_cutin",site+1,result,static_cast<unsigned>(queued_of(request)));
#endif
}
static void note_record([[maybe_unused]] unsigned site,[[maybe_unused]] Obj person,[[maybe_unused]] uint64_t result) {
#ifndef NO_RUNTIME_LOG
    if(site<2 && take(record_seen[site],16))log_event("battle_deaths_record",site+1,person_id(person),static_cast<unsigned>(result));
#endif
}
static void note_forced([[maybe_unused]] unsigned site,[[maybe_unused]] Obj person) {
#ifndef NO_RUNTIME_LOG
    if(take(forced_seen,32))log_event("battle_deaths_record_forced",site,person_id(person),0);
#endif
}
static void note_fault([[maybe_unused]] unsigned path,[[maybe_unused]] unsigned code) {
#ifndef NO_RUNTIME_LOG
    if(path<3 && take(fault_seen[path],1))log_event("battle_deaths_fault",path,code,0);
#endif
}

// ------------------------------------------------------------------------------------------------------------------------
// replacement functions
// ------------------------------------------------------------------------------------------------------------------------
// 368360 without its screen test: the original's own leading conditions (request not too busy, a camera exists), nothing about the
// position. __try only lives here (C2712).
static unsigned force_visible_seh(Obj request) {
    __try {
        if(request && *reinterpret_cast<const int *>(request+kBattleDeathsRequestQueuedOff)>=static_cast<int>(kBattleDeathsCutinMaxQueued))return 0;
        Obj app=fn<Obj(__fastcall *)()>(GA(GA_14DAE0))();
        Obj camera=app?fn<Obj(__fastcall *)(Obj)>(GA(GA_14D9D0))(app):nullptr;
        return camera!=nullptr?1u:0u;
    } __except(EXCEPTION_EXECUTE_HANDLER) {note_fault(1,GetExceptionCode());return 0;}
}
// Sites 258EE0 / 27D4B0: the original answer wins; only a "not on screen" answer is overridden.
template<unsigned I> static uint64_t __fastcall visible(Obj request,Obj position) { COST_SCOPE("battle_deaths::visible");
    const uint64_t result=next_or<Visible>(next_visible[I],GA(GA_36A850))(request,position);
    if(result!=0) {note_cutin(I,1,request);return result;}
    if(!active)return result;
    const unsigned forced=force_visible_seh(request);
    note_cutin(I,forced?2u:0u,request);
    return forced;
}
// Sites 25974B / 27DA09: remembers the dying person for the duration of the 295AA0 call (scope_match reads it from the 295C5F relay).
struct ScopeRestore {
    Scope saved;
    ScopeRestore(Obj person,unsigned site):saved(scope) {if(active)scope={person,site};}
    ~ScopeRestore() {scope=saved;}
};
template<unsigned I> static uint64_t __fastcall record(Obj person,Obj killer,uint64_t a3,uint64_t a4,uint64_t a5,uint64_t a6,uint64_t a7,uint64_t a8,uint64_t a9) { COST_SCOPE("battle_deaths::record");
    ScopeRestore guard(person,I+1);
    const uint64_t result=next_or<Record>(next_record[I],GA(GA_2979B0))(person,killer,a3,a4,a5,a6,a7,a8,a9);
    note_record(I,person,result);
    return result;
}
// Called by the 295C5F relay when the original test found ebx==0 (rcx = r13 = the person being recorded): non-zero = write the record anyway.
static int __fastcall scope_match(Obj person) { COST_SCOPE("battle_deaths::scope_match");
    if(!person || !active)return 0;
    const Scope current=scope;
    if(current.person!=person)return 0;
    note_forced(current.site,person);
    return 1;
}

// ------------------------------------------------------------------------------------------------------------------------
// guards (plan 3.5) and installation (plan 3.2)
// ------------------------------------------------------------------------------------------------------------------------
static bool guard_fail(unsigned stage,unsigned row,unsigned rva) {
    static bool logged;
    if(!logged) {logged=true;log_event("battle_deaths_guard_rejected",stage,row,rva);}
    return false;
}
// ------------------------------------------------------------------------------------------------------------------------
// compat1210h (user 2026-12-11 「전사 알림 ↔ 우리 전사 연출 이건 우리코드써」, 「턴 끝 결과 창, 전사 알림, 진행 배속 -> 선택」):
// 통합패치 25번 SAN14_Patch27.dll hooks the same five places in one all-or-nothing plan after 통합편의 has started (patch27.cpp R43):
// DeathCutin at the two 368360 CALLs, FatalBattle at the two 295AA0 CALLs, DeathBridge at the 295C5F span, each through a 14-byte
// FF 25 relay of its hook manager. Any other byte there makes that plan fail with its failure window, so while its features are on
// (Patch27Features) and ours is chosen we wait for its hooks and chain after them (Layout LAYOUT_CHAIN_RELAY): our CALLs call its
// functions as `next`, our span relay sends its "no" to its DeathBridge relay instead of the skip target (GA 298445). Its BattleDeathNotices bit off
// ([compat] battle_deaths = ours writes 0) makes its three functions the original path; with the bit on both run (either one lets the
// cut-in show / the record be written; one record, one cut-in).
// ------------------------------------------------------------------------------------------------------------------------
namespace patch27 {
static const size_t kSites=5;          // 0,1 cut-in CALLs, 2,3 record CALLs, 4 span
enum SiteState : unsigned {kOriginal=0,kTheirs=1,kOther=2};
static bool expected() {
    if(!compat_gallery::r1_module_on(L"Patch27.ini") || !compat_gallery::game_file(L"SAN14_Patch27.dll"))return false;
    // its own default 1 for a missing file or key (patch27_ui.cpp Patch27FeaturesOn)
    return compat_gallery::foreign_ini_int(L"SAN14Mods\\Patch27\\Options.ini",L"Features",L"Patch27Features",1)!=0;
}
static bool readable(const void *p,size_t n) {
    MEMORY_BASIC_INFORMATION m{};
    if(!p || !VirtualQuery(p,&m,sizeof(m)) || m.State!=MEM_COMMIT || (m.Protect&(PAGE_GUARD|PAGE_NOACCESS)))return false;
    return static_cast<const unsigned char *>(p)+n<=static_cast<const unsigned char *>(m.BaseAddress)+m.RegionSize;
}
// Where the E8/E9 at rva leads, through one FF 25 relay when it lands on one.
static const unsigned char *far_target(unsigned rva) {
    const unsigned char *to=image+rva+5+*reinterpret_cast<const int *>(image+rva+1);
    if(!readable(to,14) || to[0]!=0xFF || to[1]!=0x25)return to;
    const unsigned char *cell=to+6+*reinterpret_cast<const int *>(to+2);
    return readable(cell,8)?*reinterpret_cast<const unsigned char *const *>(cell):to;
}
static bool in_image(HMODULE module,const void *p) {   // PE SizeOfImage (no psapi in this unit)
    const unsigned char *base=reinterpret_cast<const unsigned char *>(module);
    if(!base)return false;
    const IMAGE_DOS_HEADER *dos=reinterpret_cast<const IMAGE_DOS_HEADER *>(base);
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE)return false;
    const IMAGE_NT_HEADERS *nt=reinterpret_cast<const IMAGE_NT_HEADERS *>(base+dos->e_lfanew);
    return nt->Signature==IMAGE_NT_SIGNATURE && p>=base && static_cast<const unsigned char *>(p)<base+nt->OptionalHeader.SizeOfImage;
}
static unsigned site_rva(size_t k) {return k<4?battle_deaths_sites[k].site_rva:battle_deaths_span_rva;}
// Diagnostics for one game run: the first 8 bytes where the E8/E9 at place k lands (its relay shape), as two little-endian words.
static void log_target_bytes(size_t k) {
    const unsigned rva=site_rva(k);
    if(image[rva]!=0xE8 && image[rva]!=0xE9)return;
    const unsigned char *to=image+rva+5+*reinterpret_cast<const int *>(image+rva+1);
    unsigned lo=0,hi=0;
    if(readable(to,8)) {memcpy(&lo,to,4);memcpy(&hi,to+4,4);}
    log_event("battle_deaths_patch27_bytes",static_cast<unsigned>(k),lo,hi);
}
// One site: the original bytes, 25번's hook (CALL -> the exported DeathCutin / FatalBattle, span = E9 + NOP3 into SAN14_Patch27.dll),
// or anything else.
static SiteState site_state(size_t k) {
    const unsigned rva=site_rva(k);
    if(k<4) {
        if(image[rva]!=0xE8)return kOther;
        const unsigned char *to=image+rva+5+*reinterpret_cast<const int *>(image+rva+1);
        if(to==image+battle_deaths_sites[k].original_rva)return kOriginal;
    } else {
        if(!memcmp(image+rva,layout_battle_deaths_expect,sizeof(layout_battle_deaths_expect)))return kOriginal;
        if(image[rva]!=0xE9 || image[rva+5]!=0x90 || image[rva+6]!=0x90 || image[rva+7]!=0x90)return kOther;
    }
    HMODULE module=GetModuleHandleW(L"SAN14_Patch27.dll");
    if(!module)return kOther;
    const unsigned char *far_to=far_target(rva);
    if(k<4) {
        const void *want=reinterpret_cast<const void *>(GetProcAddress(module,k<2?"DeathCutin":"FatalBattle"));
        return want && far_to==want?kTheirs:kOther;
    }
    return in_image(module,far_to)?kTheirs:kOther;
}
struct Count {unsigned original,theirs,other;};
static Count count() {
    Count c{0,0,0};
    for(size_t k=0;k<kSites;++k)switch(site_state(k)) {case kOriginal:++c.original;break;case kTheirs:++c.theirs;break;default:++c.other;break;}
    return c;
}
// FNV-1a of a guard row with the five places read as their original bytes (25번 may already sit there when our guards run).
static unsigned long long hash_unhooked(unsigned rva,unsigned size) {
    unsigned long long h=0xcbf29ce484222325ull;
    for(unsigned i=0;i<size;++i) {
        const unsigned at=rva+i;
        unsigned char c=image[at];
        for(size_t k=0;k<4;++k) {
            const unsigned site=battle_deaths_sites[k].site_rva;
            if(at<site || at>=site+5)continue;
            unsigned char call[5]={0xE8};
            const int rel=static_cast<int>(static_cast<long long>(battle_deaths_sites[k].original_rva)-static_cast<long long>(site)-5);
            memcpy(call+1,&rel,4);c=call[at-site];break;
        }
        if(at>=battle_deaths_span_rva && at<battle_deaths_span_rva+sizeof(layout_battle_deaths_expect))c=layout_battle_deaths_expect[at-battle_deaths_span_rva];
        h=(h^c)*0x100000001b3ull;
    }
    return h;
}
}   // namespace patch27
static bool guards_ok() {
    const size_t guard_count=sizeof(battle_deaths_guards)/sizeof(battle_deaths_guards[0]);
    const size_t site_count=sizeof(battle_deaths_sites)/sizeof(battle_deaths_sites[0]);
    // 4: every table id resolved in this build
    unsigned row=0;
    for(size_t i=0;i<guard_count;++i,++row)if(!battle_deaths_guards[i].rva)return guard_fail(4,row,0);
    for(size_t i=0;i<site_count;++i,++row)if(!battle_deaths_sites[i].site_rva || !battle_deaths_sites[i].original_rva)return guard_fail(4,row,battle_deaths_sites[i].site_rva);
    if(!battle_deaths_span_rva || !battle_deaths_reject_rva || !battle_deaths_app_rva || !battle_deaths_camera_rva)return guard_fail(4,row,0);
    // 1: original function hashes (observed entries tolerated like the other hash guards)
    // compat1210h: 25번 already on all five places counts as the original once those places read as the original bytes.
    const patch27::Count p27=patch27::count();
    const bool p27_on=p27.theirs==patch27::kSites;
    if(p27_on)log_event("battle_deaths_patch27_seen",p27.theirs,0,0);
    for(size_t i=0;i<guard_count;++i) {
        ga::ObserverSet used;
        if(!ga::hash_ok(image,battle_deaths_guards[i].rva,battle_deaths_guards[i].size,battle_deaths_guards[i].hash,&used) &&
           !(p27_on && patch27::hash_unhooked(battle_deaths_guards[i].rva,battle_deaths_guards[i].size)==battle_deaths_guards[i].hash))
            return guard_fail(1,static_cast<unsigned>(i),battle_deaths_guards[i].rva);
        for(unsigned k=0;k<used.count;++k)log_event("observer_hook_tolerated",57,used.rva[k]);
    }
    // 2: the four hook sites are still CALLs to the expected original function
    for(size_t i=0;i<site_count;++i) {
        const unsigned site=battle_deaths_sites[i].site_rva;
        int rel=0;memcpy(&rel,image+site+1,4);
        if((image[site]!=0xE8 || static_cast<long long>(site)+5+rel!=static_cast<long long>(battle_deaths_sites[i].original_rva)) && !p27_on)
            return guard_fail(2,static_cast<unsigned>(i),site);
    }
    // 3: the 295C5F branch (plain memcmp: ga::mcmp_at would compare with the build's original bytes and ignore the expectation) and its skip target
    const unsigned span=battle_deaths_span_rva;
    if(!p27_on) {
        if(memcmp(image+span,layout_battle_deaths_expect,sizeof(layout_battle_deaths_expect))!=0)
            return guard_fail(3,0,span);
        int rel=0;memcpy(&rel,image+span+4,4);
        if(static_cast<long long>(span)+8+rel!=static_cast<long long>(battle_deaths_reject_rva))return guard_fail(3,1,span);
    }
    // 5: 295AA0 prologue: 7 pushes, lea rbp,[rsp-100h], sub rsp,imm32 with imm % 16 == 0 (the relay relies on a 16-aligned rsp at 295C5F)
    static const unsigned char pushes[12]={0x40,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
    const unsigned entry=GA(GA_2979B0);
    int frame=0;memcpy(&frame,image+entry+0x17,4);
    if(memcmp(image+entry,pushes,sizeof(pushes))!=0 || image[entry+0x14]!=0x48 || image[entry+0x15]!=0x81 || image[entry+0x16]!=0xEC ||
       frame<=0 || (frame&15)!=0)return guard_fail(5,0,entry);
    return true;
}
// Row k of the replacement table = battle_deaths_sites[k].
static void *replacement_for(size_t site_index) {
    switch(site_index) {
    case 0:return reinterpret_cast<void *>(&visible<0>);
    case 1:return reinterpret_cast<void *>(&visible<1>);
    case 2:return reinterpret_cast<void *>(&record<0>);
    case 3:return reinterpret_cast<void *>(&record<1>);
    }
    return nullptr;
}
static void **next_for(size_t site_index) {
    switch(site_index) {
    case 0:return &next_visible[0];
    case 1:return &next_visible[1];
    case 2:return &next_record[0];
    case 3:return &next_record[1];
    }
    return nullptr;
}
static void register_rejected(unsigned row,int handle) {
    static bool logged;
    if(!logged) {logged=true;log_event("battle_deaths_register_rejected",row,handle<0?1u:0u,static_cast<unsigned>(handle<0?-handle:0));}
}
// Relay for the span, then the span, then the four CALL rows in one Transaction (all or nothing). chain (compat1210h): 25번 holds all five
// places - the span takes its exact 8 bytes (unhook writes them back), our relay's "no" goes to its DeathBridge relay, the CALL rows
// chain on its relays (next = its DeathCutin / FatalBattle).
static bool register_all(bool chain) {
    if(installed)return false;
    const unsigned span_rva=battle_deaths_span_rva;
    unsigned char expect[sizeof(layout_battle_deaths_expect)];
    memcpy(expect,chain?image+span_rva:layout_battle_deaths_expect,sizeof(expect));
    const uint64_t reject=chain?reinterpret_cast<uint64_t>(image+span_rva+5+*reinterpret_cast<const int *>(image+span_rva+1))
                               :reinterpret_cast<uint64_t>(image+battle_deaths_reject_rva);
    const uint32_t span_flags=chain?(layout_battle_deaths_span.flags&~LAYOUT_REFUSE_IF_FOREIGN)|LAYOUT_CHAIN_OK|LAYOUT_CHAIN_RELAY
                                   :layout_battle_deaths_span.flags;
    const uint32_t call_extra=chain?LAYOUT_CHAIN_RELAY:0u;
    uint8_t code[bdp::kRelayMaxLen];
    const size_t length=bdp::build_branch_relay(code,sizeof(code),reinterpret_cast<uint64_t>(&scope_match),
        reinterpret_cast<uint64_t>(image+span_rva+layout_battle_deaths_span.len),reject);
    if(!length) {register_rejected(0,0);return false;}
    Obj relay=allocate_near(image+span_rva);
    if(!relay) {register_rejected(0,0);return false;}
    memcpy(relay,code,length);
    DWORD old=0;
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),relay,length)) {
        VirtualFree(relay,0,MEM_RELEASE);register_rejected(0,0);return false;
    }
    // compat1210h: our own handles (not a Transaction mark - the worker may register while another thread does), taken back on failure.
    const size_t site_count=sizeof(battle_deaths_sites)/sizeof(battle_deaths_sites[0]);
    int handles[1+sizeof(battle_deaths_sites)/sizeof(battle_deaths_sites[0])]={};
    const San14LayoutApiV1 *api=layout_client::get();
    auto give_back=[&](size_t n) {if(api)for(size_t j=n;j>0;--j)if(handles[j-1]>0)api->unhook(handles[j-1]);};
    // Once the span is registered the relay is never released, even when a later row fails: the manager may already have published it.
    handles[0]=layout_client::span(layout_battle_deaths_span.owner,layout_battle_deaths_span.rva,expect,layout_battle_deaths_span.len,relay,span_flags);
    if(handles[0]<=0) {register_rejected(0,handles[0]);return false;}
    for(size_t i=0;i<site_count;++i) {
        void *rep=replacement_for(i);void **next=next_for(i);
        handles[i+1]=rep && next?layout_client::call(battle_deaths_sites[i].site_rva,rep,next,0,call_extra):0;
        if(handles[i+1]<=0) {register_rejected(static_cast<unsigned>(i)+1,handles[i+1]);give_back(i+1);return false;}
    }
    // Layout states of the five (span first, 4 bits each: 1 installed, 2 chained, 3 yielded, 4 refused, 0 pending until publish).
    // A late registration (the 25번 wait thread, after Layout's publish) is written at once: one that did not land - any state but
    // pending/installed/chained - takes all five back (never one half of the death path).
    unsigned states=0;bool landed=true;
    if(api)for(size_t j=0;j<=site_count;++j) {
        const int st=api->hook_state(handles[j]);
        states|=(static_cast<unsigned>(st)&15u)<<(4*j);
        if(st!=LAYOUT_STATE_PENDING && st!=LAYOUT_STATE_INSTALLED && st!=LAYOUT_STATE_CHAINED)landed=false;
    }
    if(!landed) {give_back(site_count+1);log_event("battle_deaths_installed",0,chain?2u:1u,states);return false;}
    installed=true;
    InterlockedExchange(&active,1);
    log_event("battle_deaths_installed",static_cast<unsigned>(site_count),chain?2u:1u,states);
    return true;
}
// compat1210h: worker started by install() while 25번 is expected and ours is chosen. Waits for SAN14_Patch27.dll and its five hooks
// (written after its 통합편의 wait, up to 15 s), then chains. Its DLL loaded but the places still original 60 s later (its plan failed or
// its start was cut short): the plain install. Something else on a place, or a mix that does not settle in those 60 s: refused (no write).
// No DLL 10 min after the first map frame (60 min without any map): the plain install. Event battle_deaths_patch27_chain army = 1 chained,
// 2 plain (DLL there, places original), 3 plain (no DLL), 0 refused; value = seconds waited, hex = its live Patch27Flags (bit 4 = its
// BattleDeathNotices on, then both run; FFFFFFFF = gave up, the module was rolled back or the feature switched off meanwhile).
// battle_deaths_patch27_bytes (k 0 = first cut-in CALL, 4 = span) and battle_deaths_installed hex (the five Layout states) settle a run.
static volatile LONG waiting;
static DWORD WINAPI patch27_worker(LPVOID) {
    const ULONGLONG start=GetTickCount64();
    ULONGLONG seen=0;unsigned how=0;
    patch27::Count c{};
    for(;;Sleep(1000)) {
        const ULONGLONG now=GetTickCount64();
        if(GetModuleHandleW(L"SAN14_Patch27.dll")) {
            if(!seen)seen=now;
            c=patch27::count();
            if(c.theirs==patch27::kSites) {how=1;break;}
            if(now-seen>=60000ull) {how=c.original==patch27::kSites?2u:0u;break;}
            continue;
        }
        const LONG64 map=services::first_map_ms;
        if(map?now-static_cast<ULONGLONG>(map)>=10ull*60ull*1000ull:now-start>=60ull*60ull*1000ull) {
            c=patch27::count();how=c.original==patch27::kSites?3u:0u;break;
        }
    }
    unsigned flags=0;
    if(HMODULE m=GetModuleHandleW(L"SAN14_Patch27.dll"))
        if(auto get=reinterpret_cast<unsigned(*)()>(GetProcAddress(m,"Patch27Flags")))flags=get();
    const unsigned seconds=static_cast<unsigned>((GetTickCount64()-start)/1000);
    patch27::log_target_bytes(0);patch27::log_target_bytes(4);
    // Register only once the module is active (split_activate after its publish, so no install Transaction runs beside us); it never
    // turns active within 120 s more (its install failed) or was rolled back (split_rollback clears `enabled`), or the feature is off: give up.
    for(int i=0;i<120 && !InterlockedCompareExchange(&enabled,0,0);++i)Sleep(1000);
    if(!InterlockedCompareExchange(&enabled,0,0) || !mod_features.battle_deaths) {
        log_event("battle_deaths_patch27_chain",0,seconds,0xFFFFFFFFu);InterlockedExchange(&waiting,0);return 0;
    }
    const bool ok=how && register_all(how==1);
    if(!ok)log_event("battle_deaths_patch27_refused",c.original,c.theirs,c.other);
    log_event("battle_deaths_patch27_chain",ok?how:0u,seconds,flags);
    InterlockedExchange(&waiting,0);
    return 0;
}
static bool install() {
    if(installed || waiting)return false;
    // Ours chosen (no peer yield) while 25번's hooks are coming or already there: never write before it (its plan would fail).
    const San14LayoutApiV1 *api=layout_client::get();
    const bool peer=api && api->peer_for_owner(layout_battle_deaths_span.owner);
    if(!peer && patch27::expected()) {
        const patch27::Count c=patch27::count();
        if(c.theirs==patch27::kSites) {patch27::log_target_bytes(0);patch27::log_target_bytes(4);return register_all(true);}
        if(c.other) {patch27::log_target_bytes(0);patch27::log_target_bytes(4);log_event("battle_deaths_patch27_refused",c.original,c.theirs,c.other);return false;}
        InterlockedExchange(&waiting,1);
        HANDLE t=CreateThread(nullptr,0,&patch27_worker,nullptr,0,nullptr);
        if(!t) {InterlockedExchange(&waiting,0);log_event("battle_deaths_patch27_chain",0,0,0);return false;}
        CloseHandle(t);
        log_event("battle_deaths_patch27_wait",c.original,0,0);
        return true;
    }
    return register_all(false);
}
}   // namespace battle_deaths
static bool battle_deaths_guards_ok() {return battle_deaths::guards_ok();}
static bool battle_deaths_install() {return battle_deaths::install();}
