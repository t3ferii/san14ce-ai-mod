// [performance] face_keep (2026-10-25, user request): army flag commander faces stay loaded.
// Evidence (REA carriers REA_Analysis/facepipe_20261025 + facekeep_20261025, (근거: 1a4a447d 이전 기록, docs/HISTORY.md),
// measurements in data/diagnostics/turn_start_wait_20261025.md): the army flag panel (1B3450) sets the
// commander face at CALL 1B91E0(face node, person) 1B3523. 1B91E0 reads person+A6 (face) and sets five
// nodes through 9307B0 -> 930840, which takes resource id 8A83A0(manager 27D4390, kind 10, face) and
// adds a reference with 8A6DE0 (count 0 -> synchronous load 8AAD70: B393B0 job + while(!14D90)Sleep(0)).
// Releasing (8A7EA0) unloads at count 0 (8ACB40). After the 100 ms appear_batch this load was about half
// of the UI thread's CPU in the 0-day wait (ETL 457831bd).
// Mod: after the original 1B91E0, a face whose image is loaded (count > 0) gets one more reference via
// 8A6DE0, once per id, at most face_keep_core::kMax (256). User decision 2026-10-25 after another PC's
// ~10-turn crash report (cause unknown): retain 256, replace LRU pins and trim under RAM pressure.
// Frequently used commanders keep the no-reload benefit. A new manager/count array starts over.
// Original UI callers only. Owns CALL 1B3523 (face_timing skips that site when on).
// U35 local29: selection/strategy kind-10 portraits use 85AE70, not 1BA4E0. Four
// CALL sites are owned by Layout's face_keep_portrait; after next returns they
// reuse the SAME Pins/Memory/Pending policy (no new pool or larger memory cap).
// [performance] face_prefetch (2026-10-25, user request; REA carrier REA_Analysis/faceasync_20261025):
// a new face costs one frame (face_set: 16.7 ms median) because 8AAD70 waits for its job at CALL 14D90
// 8AB11B (+ Sleep(0)/14D90 loop to 8AB13D). At the start of each frame of CAppearArmyState (appear_batch)
// the remaining list (+478: node{army,next}) is walked: army+12 = commander (person table 277DF18+158),
// face as above; a face not loaded (count 0) is requested through 8A6DE0 with that one wait answered
// "done" (job created, entry +178[id] = {.., +8 job, +10 texture}, count 1 = the pin) so many jobs run
// together. 8A8B80 only binds an image whose job result (+20) exists, so before 1B91E0 sets a requested
// face the skipped original wait `while(!14D90(job,0,*manager)) Sleep(0)` runs once (usually done).
#include "game_addresses.h"
#include "face_keep.h"
#ifndef NO_RUNTIME_LOG
#include <psapi.h>
#endif
namespace face_keep {
static const unsigned kSite=GA(GA_1B4823),kFace=GA(GA_1BA4E0),kAdd=GA(GA_8A8FA0),kId=GA(GA_8AA550),kRelease=GA(GA_8AA060),kManager=GA(GA_27D73E0);
static const unsigned long long kFaceHash=GH(0x6b1db9c92b0cdc98ull),kAddHash=GH(0x8426e179f2662066ull),
    kIdHash=GH(0x0449197367e41a32ull),kReleaseHash=GH(0xe7c500e45bae6e66ull);
static const int kFaceKind=10;
static const unsigned kPortrait=GA(GA_85AE70);
static const unsigned long long kPortraitHash=GH(0xacca596ac9555f86ull);
using Face=void(__fastcall *)(Obj,Obj);
static face_keep_core::Pins pins;   // UI thread only
static const unsigned kPumpSite=GA(GA_8AD2CB),kPump=GA(GA_14CF0),kLoad=GA(GA_8ACF20),kPersons=GA(GA_2780F60);
static const unsigned long long kLoadHash=GH(0x796391e81f9b4925ull);   // 8AAD70..8AB216 with its chunks
static constexpr long long kPrefetchUs=6000;   // request time per frame (part of the appear budget)
using Pump=unsigned long long(__fastcall *)(Obj,unsigned long long,Obj);
static face_keep_core::Pending pending;      // UI thread only
static face_keep_core::Memory memory;
static face_keep_core::Temps temps;          // local336: UI thread only (face_keep.h Temps)
static Obj pin_manager;
static bool prefetching,pump_installed;
static Obj requested;
static LONGLONG prefetch_hz;
static unsigned long long __fastcall pump(Obj job,unsigned long long b,Obj system) { COST_SCOPE("face_keep::pump");
    if(prefetching) {requested=job;return 1;}   // this load's wait is run later by set_face
    return fn<Pump>(kPump)(job,b,system);
}
static Obj entry_of(Obj manager,int id) {Obj t=pointer(manager,0x178);return t?pointer(t,static_cast<unsigned>(id)*8u):nullptr;}
static unsigned long long fingerprint(unsigned rva,unsigned size) {
    unsigned long long h=0xcbf29ce484222325ull;
    for(unsigned i=0;i<size;++i)h=(h^image[rva+i])*0x100000001b3ull;
    return h;
}
// 8A6DE0/8A7EA0: counts at manager+180 -> {+8 first id, +C id count, +10 int array}.
static const int *count_of(Obj manager,int id,const void **table) {
    *table=nullptr;if(!manager)return nullptr;
    Obj t=pointer(manager,0x180);if(!t)return nullptr;
    const int first=static_cast<int>(dword(t,8)),n=static_cast<int>(dword(t,0xC));
    int *counts=reinterpret_cast<int *>(pointer(t,0x10));*table=counts;
    if(!counts || id<first || id>=first+n)return nullptr;
    return counts+(id-first);
}
static void sync_table(Obj manager,const void *table) {
    if(manager!=pin_manager) {
        pin_manager=manager;pins.table=nullptr;pins.count=0;pins.sequence=0;
        pending.table=nullptr;pending.count=0;temps.table=nullptr;temps.count=0;
    }
    // Old resources belong to the old table: drop bookkeeping only, never call its release.
    pins.reset(table);pending.reset(table);temps.reset(table);
}
static bool read_memory(unsigned &load,unsigned long long &available) {
    MEMORYSTATUSEX m{};m.dwLength=sizeof(m);
    if(!GlobalMemoryStatusEx(&m))return false;
    load=m.dwMemoryLoad;available=m.ullAvailPhys;return true;
}
// local336: one line per memory state change (and the first sample): face_keep_memory (low, load %, available MB).
static void note_memory() {
    if(!memory.changed)return;
    memory.changed=false;
#ifndef NO_RUNTIME_LOG
    log_event("face_keep_memory",memory.low?1u:0u,memory.last_load,static_cast<unsigned>(memory.last_available>>20));
#endif
}
static void release_ref(Obj manager,int id) {
    // 930840 -> 872110 -> 872120 CALL 8721A2 confirms RCX=manager, EDX=id,
    // void return, same ABI as 8A6DE0. kReleaseHash guards the full function.
    fn<void(__fastcall *)(Obj,int)>(kRelease)(manager,id);
}
static bool prepare_pin(Obj manager,const void *table,int id,int refs,bool prefetch) {
    sync_table(manager,table);
    const bool r=face_keep_core::prepare_pin(pins,table,id,refs,prefetch,memory,GetTickCount64(),
        [](unsigned &load,unsigned long long &available) {return read_memory(load,available);},
        [manager](int candidate) {
            Obj e=entry_of(manager,candidate);Obj job=e?pointer(e,8):nullptr;
            return pending.waiting(candidate,job)>=0;
        },
        [manager,table](int candidate) {
            const void *current=nullptr;const int *n=count_of(manager,candidate,&current);
            return current==table && n?*n:0;
        },
        [manager](int candidate) {release_ref(manager,candidate);},
        [](int candidate,unsigned reason,size_t count) {
            pending.forget(candidate);
#ifndef NO_RUNTIME_LOG
            log_event("face_keep_release",static_cast<unsigned>(candidate),reason,static_cast<unsigned>(count));
#else
            (void)reason;(void)count;
#endif
        });
    note_memory();return r;
}
// local336: the same decision for a prefetch candidate, which may also come back as a temporary request (face_keep.h).
static face_keep_core::Ask prepare_prefetch(Obj manager,const void *table,int id,int refs) {
    if(prepare_pin(manager,table,id,refs,true))return face_keep_core::Ask::Pin;
    if(!table || id<=0 || refs!=0 || pins.has(id) || temps.find(id)>=0 || temps.count==face_keep_core::kTemps)
        return face_keep_core::Ask::Skip;
    return face_keep_core::Ask::Temp;
}
static void log_temp(int id,unsigned reason) {
#ifndef NO_RUNTIME_LOG
    log_event("face_keep_temp_release",static_cast<unsigned>(id),reason,static_cast<unsigned>(temps.count));
#else
    (void)id;(void)reason;
#endif
}
// Unconsumed temporaries whose job finished and that are older than kTempAgeMs (armies that left the appear list).
static void expire_temps(Obj manager) {
    if(!temps.count || !manager)return;
    face_keep_core::expire_temps(temps,GetTickCount64(),
        [manager](int id,const void *job) {
            Obj e=entry_of(manager,id);Obj current=e?pointer(e,8):nullptr;
            return job && current==job && pending.waiting(id,current)>=0;   // still loading: never released
        },
        [manager](int id) {const void *t=nullptr;const int *n=count_of(manager,id,&t);return t==temps.table && n?*n:0;},
        [manager](int id) {release_ref(manager,id);},
        [](int id) {log_temp(id,2);});
}
#ifndef NO_RUNTIME_LOG
static void log_memory() {
    PROCESS_MEMORY_COUNTERS_EX m{};m.cb=sizeof(m);
    if(K32GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&m),sizeof(m)))
        log_event("face_keep_pins",static_cast<unsigned>(pins.count),static_cast<unsigned>(m.PrivateUsage>>20),
                  static_cast<unsigned>(m.WorkingSetSize>>20));
}
#endif
#ifndef NO_RUNTIME_LOG
// Diagnostics (2026-10-25, user: check the "one frame round trip" hypothesis): every call of the army
// flag face setter: face_set army=1 if the image was not loaded before (a load ran) value=microseconds
// hex=GetTickCount64 low 32 bits. Compare value with the 16.7 ms frame period.
static LONGLONG clock_hz;
#endif
static int face_id(Obj manager,Obj person) {
    if(!manager || !person || !fn<int(__fastcall *)(Obj)>(GA(GA_331780))(person))return 0;   // as 1B91E0
    const int face=static_cast<int>(*reinterpret_cast<unsigned short *>(person+0xA6));
    return fn<int(__fastcall *)(Obj,int,int)>(kId)(manager,kFaceKind,face);   // table lookup only
}
// local254 (user 2026-11-19: some 출진부대설정 portraits blank, fine in v16.3.1 and on a later run). A prefetched request is waited on
// only when the army flag of that face is set (finish_request). An army that left the appear list or the screen before its flag kept
// its request unwaited: the job was never pumped, so the image never arrived, and the prefetch pin kept the count above 0, so no later
// screen (sortie rows 80CD40/80D440 -> 85AE70, not hooked) reloaded it. Log evidence: run 15:02 had 38 requests and 31 waits (blank
// portraits), run 15:36 17 and 17 (all shown); the morning runs 57/49 and 58/51. Every face path we own (army flag, the selection
// portraits, the next appear frame) now runs the original wait first for each request older than kDrainMs.
// local261 (user 2026-11-19 "렉걸리는거 확인해봐. 조금 버벅거리는거 같기도하고"): the blocking drain on every army flag cost each
// flag ~10-12 ms (function_cost face_1B91E0_1B3523: avg 0.9 ms on 11-16, 9.0 / 10.4 / 11.9 ms on the three local256+ runs), as each
// flag waited out every other army's prefetched load. Now only the selection portraits (a screen that binds the face now) wait
// (wait=true); the flag setter and the appear frame poll each due job once (one pump call, done or not) and go on, so the
// orphaned requests still finish within a few frames without holding the frame.
static constexpr unsigned long long kDrainMs=100;
static void drain_pending(Obj manager,bool wait) {
    if(!pending.count || !manager)return;
    const void *table=nullptr;count_of(manager,0,&table);sync_table(manager,table);   // count_of fills the table before its range check
    const unsigned long long now=GetTickCount64();
    Obj system=pointer(manager,0);
    unsigned ran=0,stale=0;
    for(size_t i=0;i<pending.count;++i) {
        if(!pending.due(i,now,kDrainMs))continue;
        Obj e=entry_of(manager,pending.ids[i]);Obj job=e?pointer(e,8):nullptr;
        if(!job || static_cast<const void *>(job)!=pending.jobs[i]){pending.done[i]=true;++stale;continue;}   // reloaded or released: not ours
        if(wait)while(!static_cast<unsigned char>(fn<Pump>(kPump)(job,0,system)))Sleep(0);   // the skipped original wait, as finish_request
        else if(!static_cast<unsigned char>(fn<Pump>(kPump)(job,0,system)))continue;   // still loading: polled again next time
        pending.done[i]=true;++ran;
    }
#ifndef NO_RUNTIME_LOG
    if(ran || stale)log_event("face_prefetch_drain",ran,stale,static_cast<unsigned>(pending.count));
#else
    (void)stale;
#endif
}
// Called by appear_batch at the start of each frame of CAppearArmyState, before its armies.
void prefetch(Obj state) { COST_SCOPE("face_prefetch");
    if(!mod_features.face_prefetch || !pump_installed || !state)return;
    Obj manager=pointer(image,kManager),persons=pointer(image,kPersons);
    if(!manager || !persons)return;
    drain_pending(manager,false);
    expire_temps(manager);
    if(!prefetch_hz) {LARGE_INTEGER hz;QueryPerformanceFrequency(&hz);prefetch_hz=hz.QuadPart;}
    LARGE_INTEGER a,b;QueryPerformanceCounter(&a);unsigned n=0,temporary=0;
    for(Obj node=pointer(state,0x478);node;node=pointer(node,8)) {
        QueryPerformanceCounter(&b);if((b.QuadPart-a.QuadPart)*1000000/prefetch_hz>=kPrefetchUs)break;
        Obj army=pointer(node,0);if(!army)continue;
        const unsigned who=*reinterpret_cast<unsigned short *>(army+0x12);
        Obj person=who<0x1771?pointer(persons,0x158+who*8):pointer(persons,0x73A50);   // as 25C070
        const int id=face_id(manager,person);
        const void *table=nullptr;const int *refs=count_of(manager,id,&table);
        const face_keep_core::Ask ask=prepare_prefetch(manager,table,id,refs?*refs:-1);
        if(ask==face_keep_core::Ask::Skip)continue;
        prefetching=true;requested=nullptr;
        fn<void(__fastcall *)(Obj,int)>(kAdd)(manager,id);   // 8AAD70 without its wait; count 0 -> 1
        prefetching=false;
        const unsigned long long now=GetTickCount64();
        Obj e=entry_of(manager,id);
        const bool tracked=requested && e && pointer(e,8)==requested;
        if(tracked)pending.add(id,requested,now);
        if(ask==face_keep_core::Ask::Pin)face_keep_core::add_pin(pins,id);
        else {temps.add(id,tracked?requested:nullptr,now);++temporary;}
        ++n;
    }
    if(n) {QueryPerformanceCounter(&b);log_event("face_prefetch",n,static_cast<unsigned>((b.QuadPart-a.QuadPart)*1000000/prefetch_hz),temporary);}
}
// The original wait of a requested face, run once before the face is set (no empty image).
static void finish_request(Obj manager,int id) {
    const void *table=nullptr;count_of(manager,id,&table);sync_table(manager,table);
    if(!pending.count)return;
    Obj e=entry_of(manager,id);Obj job=e?pointer(e,8):nullptr;
    const long i=job?pending.waiting(id,job):-1;
    if(i<0)return;
    LARGE_INTEGER a,b;QueryPerformanceCounter(&a);
    Obj system=pointer(manager,0);
    while(!static_cast<unsigned char>(fn<Pump>(kPump)(job,0,system)))Sleep(0);
    pending.done[i]=true;
    QueryPerformanceCounter(&b);
    log_event("face_prefetch_wait",static_cast<unsigned>(id),static_cast<unsigned>((b.QuadPart-a.QuadPart)*1000000/(prefetch_hz?prefetch_hz:1)));
}
static void retain_loaded(Obj manager,int id) {
    if(!mod_features.face_keep || !id)return;
    const void *table=nullptr;const int *refs=count_of(manager,id,&table);
    if(!prepare_pin(manager,table,id,refs?*refs:0,false))return;
    fn<void(__fastcall *)(Obj,int)>(kAdd)(manager,id);   // count > 0: reference only, no load
    face_keep_core::add_pin(pins,id);
#ifndef NO_RUNTIME_LOG
    if(pins.count%32==1)log_memory();
#endif
}
static Face next_portrait[4];
template<unsigned I> static void __fastcall portrait(Obj node,Obj person) { COST_SCOPE("face_keep::portrait");
    if(pump_installed)drain_pending(pointer(image,kManager),true);   // local254: an unwaited prefetch would bind an empty image here
    face_keep_core::set_then_retain(next_pick(next_portrait[I],kPortrait),[](Obj who) {
        if(!mod_features.face_keep)return;
        Obj manager=pointer(image,kManager);
        retain_loaded(manager,face_id(manager,who));
    },node,person);
}
static bool portrait_guards_match() {return fingerprint(kPortrait,0x74)==kPortraitHash;}
static bool install_portraits() {
    if(!portrait_guards_match()){log_event("face_keep_portrait_guard_rejected");return false;}
    layout_client::Transaction tx;
    if(!layout_client::call(GA(GA_892234),reinterpret_cast<void *>(&portrait<0>),reinterpret_cast<void **>(&next_portrait[0])) ||
       !layout_client::call(GA(GA_670AF1),reinterpret_cast<void *>(&portrait<1>),reinterpret_cast<void **>(&next_portrait[1])) ||
       !layout_client::call(GA(GA_670B53),reinterpret_cast<void *>(&portrait<2>),reinterpret_cast<void **>(&next_portrait[2])) ||
       !layout_client::call(GA(GA_670BA2),reinterpret_cast<void *>(&portrait<3>),reinterpret_cast<void **>(&next_portrait[3]))) {
        log_event("face_keep_portrait_register_rejected");return false;
    }
    tx.done=true;log_event("face_keep_portrait_registered",4,0,0);return true;
}
static void __fastcall set_face(Obj node,Obj person) { COST_SCOPE("face_1B91E0_1B3523");
    Obj manager=pointer(image,kManager);
    const int id=face_id(manager,person);
    const bool valid=id!=0;
    if(pump_installed)drain_pending(manager,false);   // local254: older requests other armies left behind (local261: poll only)
    if(valid && mod_features.face_prefetch)finish_request(manager,id);
#ifndef NO_RUNTIME_LOG
    const void *seen=nullptr;const int *before=valid && diagnostic_logging?count_of(manager,id,&seen):nullptr;
    const bool loads=before && *before==0;
    LARGE_INTEGER a{},b{};if(diagnostic_logging)QueryPerformanceCounter(&a);
#endif
    fn<Face>(kFace)(node,person);
    if(valid && temps.count) {   // local336: the flag holds its own reference now; drop our temporary one
        const void *t=nullptr;const int *refs=count_of(manager,id,&t);
        if(t==temps.table) {
            const unsigned how=face_keep_core::consume_temp(temps,id,refs?*refs:0,[manager](int which) {release_ref(manager,which);});
            if(how)log_temp(id,how);
        }
    }
#ifndef NO_RUNTIME_LOG
    if(diagnostic_logging && valid) {
        QueryPerformanceCounter(&b);
        if(!clock_hz) {LARGE_INTEGER hz;QueryPerformanceFrequency(&hz);clock_hz=hz.QuadPart;}
        log_event("face_set",loads?1u:0u,static_cast<unsigned>((b.QuadPart-a.QuadPart)*1000000/clock_hz),
                  static_cast<unsigned>(GetTickCount64()));
    }
#endif
    retain_loaded(manager,id);
}
static CallLink link,pump_link;
static bool installed;
bool install() {
    if(image[kSite]!=0xE8 || kSite+5+*reinterpret_cast<int *>(image+kSite+1)!=kFace || fingerprint(kFace,0x58)!=kFaceHash ||
       fingerprint(kAdd,0x5A)!=kAddHash || fingerprint(kId,0xE0)!=kIdHash || fingerprint(kRelease,0x4A)!=kReleaseHash) {
        log_event("face_keep_guard_rejected");return false;
    }
    Obj relay=allocate_near(image+kSite);if(!relay)return false;
    absolute_jump(relay,reinterpret_cast<void *>(&set_face));
    DWORD old;
    if(!call_prepare(link,kSite,relay) || !VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) ||
       !FlushInstructionCache(GetCurrentProcess(),relay,16)) {VirtualFree(relay,0,MEM_RELEASE);log_event("face_keep_prepare_rejected");return false;}
    if(!call_publish(link)) {log_event("face_keep_publish_rejected");return false;}
    installed=true;log_event("face_keep_installed");
    install_portraits();   // refusal/yield leaves original portrait calls and the army-flag path intact
    if(mod_features.face_prefetch) {
        // 8AB11B: CALL 14D90; TEST AL,AL; JNE 8AB13D (skip the Sleep(0)/14D90 loop at 8AB124..8AB13B).
        static const unsigned char kWait[]={0x84,0xC0,0x75,0x19,0x33,0xC9,0xFF,0x15};
        if(image[kPumpSite]!=0xE8 || kPumpSite+5+*reinterpret_cast<int *>(image+kPumpSite+1)!=kPump ||
           ga::mcmp_at(image,kPumpSite+5,kWait,sizeof(kWait)) || fingerprint(kLoad,GA(GA_8AD3C6)-GA(GA_8ACF20))!=kLoadHash) {
            log_event("face_prefetch_guard_rejected");return true;
        }
        Obj stub=allocate_near(image+kPumpSite);if(!stub)return true;
        absolute_jump(stub,reinterpret_cast<void *>(&pump));
        if(!call_prepare(pump_link,kPumpSite,stub) || !VirtualProtect(stub,4096,PAGE_EXECUTE_READ,&old) ||
           !FlushInstructionCache(GetCurrentProcess(),stub,16)) {VirtualFree(stub,0,MEM_RELEASE);log_event("face_prefetch_prepare_rejected");return true;}
        if(!call_publish(pump_link)) {log_event("face_prefetch_publish_rejected");return true;}
        pump_installed=true;log_event("face_prefetch_installed");
    }
    return true;
}
}
