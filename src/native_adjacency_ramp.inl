// [battle_rules] adjacency_ramp (user 2026-12-26 「지금 수치를 max로 두면서도 지역인접선이 부대에게 주는 버프를 천천히 차오르게 하는거지 빠지는건
// 지금처럼 바로 빠지되」 -> 「그럼 병렬로하고 30일로 바꾸자」): an army's regional bonus fills region by region instead of standing from the first day.
// Original 2B2A90(tile, force, &score): score = sum of the occupation percent (area +0x68 / +0x76) of the tile's area and its up to eight
// neighbours (+0x56, mask +0x66) that the force holds (+0x78) (or a friend does, with doctrine 0x27); answer = 1 + score*rate/10000.
// It has two callers, and both know the army: the battle power 2AAF30 (CALL 2AB31D, army in rsi, tile = army +0x152, written at the start of a
// 순 by 430670) and the tactic chance 16C830 (CALL 16CBD7, rsi = the context, army at +0x98, tile = where it stands). Both CALLs pass rsi as a
// fourth argument here. Castles and gates come without an army and keep the original answer.
// The charges of every army move together at the first question of a game day (the days since the last one count) and at the start of every 순,
// right after the original has renewed the areas' counts and the armies' tiles (430670: CALL 2EE5B0). Armies leave their city only on the first day
// of a 순 (1,599 sorties in three recordings), so one that turns up later in a 순 has been out since that day. Nothing is written to the game.
#include "game_addresses.h"
#include "adjacency_ramp.h"
#include "sidecar_cache.h"
#include "save_host.h"
#include <memory>
namespace adjacency_ramp {
static const unsigned kPowerCall=GA(GA_2AB31D),kChanceCall=GA(GA_16CBD7),kNative=GA(GA_2B2A90),kTurnCall=GA(GA_430670)+9,kTurnNative=GA(GA_2EE5B0);
using Native=float(__fastcall *)(Obj,int,int *);
static SRWLOCK lock=SRWLOCK_INIT;
static Table live,saved;
static Obj live_world;
static int last_day,saved_day;
static unsigned last_turn;            // 순 since the start of the game (G+0x454) at the last step
static volatile LONG day_done=-1;     // game day of the last step: the quick test in front of the lock
static SidecarCache cache;
struct Asked {Obj army,tile;int force;bool used;};
static __declspec(thread) Asked asked;
static bool guards_match() {
    static const unsigned char power[]={0x41,0x8B,0xD6,0x49,0x8B,0xCC},chance[]={0x49,0x8B,0xCF,0x8B,0xD0};   // mov edx,r14d; mov rcx,r12 | mov rcx,r15; mov edx,eax
    static const unsigned char army[]={0x48,0x8B,0xDA,0x48,0x8B,0xF1},after[]={0x48,0x8B,0xCE},context[]={0x48,0x8B,0xF1,0x48,0x8B,0xDA};
    const auto calls=[](unsigned site) {return image[site]==0xE8 && site+5+*reinterpret_cast<int *>(image+site+1)==kNative;};
    return image[kTurnCall]==0xE8 && kTurnCall+5+*reinterpret_cast<int *>(image+kTurnCall+1)==kTurnNative && calls(kPowerCall) && calls(kChanceCall) && !ga::mcmp_at(image,kPowerCall-6,power,sizeof power) && !ga::mcmp_at(image,kChanceCall-5,chance,sizeof chance) &&
        !ga::mcmp_at(image,GA(GA_2AAF30)+0x56,army,sizeof army) && !ga::mcmp_at(image,kPowerCall+0x14,after,sizeof after) &&
        !ga::mcmp_at(image,GA(GA_16C830)+0xE,context,sizeof context);   // rsi = army there, the context here
}
// The original's list for one tile and force: the same areas and the same percent, one by one.
static List regions(Obj tile,int force) {
    List out;
    if(!valid(tile) || force<1 || force>45)return out;
    Obj owner=table(0xDF30,static_cast<unsigned>(force),51);
    if(!valid(owner))return out;
    int friends=-1;
    const auto add=[&](unsigned id) {
        Obj area=id && id<=MaxRegionId?table(0x6CAF0,id,500):nullptr;
        if(!valid(area))return;
        const unsigned holder=area[0x78];
        if(static_cast<int>(holder)!=force) {
            if(friends<0)friends=fn<int(__fastcall *)(Obj,unsigned)>(GA(GA_22DB30))(owner,0x27)>0?1:0;
            if(!friends || !(owner[0xEA+holder]&0x7F))return;
        }
        const unsigned total=word(area,0x76);if(!total || out.count>=MaxRegions)return;
        const unsigned percent=static_cast<unsigned>(static_cast<float>(word(area,0x68))/static_cast<float>(total)*100.0f);
        if(!percent)return;
        out.region[out.count]=static_cast<uint16_t>(id);out.percent[out.count]=static_cast<uint16_t>(percent>100?100:percent);++out.count;
    };
    const unsigned here=word(tile,0x12);
    Obj area=here && here<=MaxRegionId?table(0x6CAF0,here,500):nullptr;
    if(!valid(area))return out;
    add(here);
    for(unsigned i=0;i<8;++i)if(area[0x66]>>i&1)add(word(area,0x56+i*2));
    return out;
}
static unsigned turns() {Obj g=world()?pointer(world(),0x871E8):nullptr;return g?dword(g,0x454):0u;}
static Obj tile_at(unsigned hex) {return table(0xE270,hex>48399?0:hex,48399);}
// Caller holds the lock for writing.
static void step_all(int day,bool fill_all=false) {   // fill_all: a save without our file, the armies in the field start full
    Obj now=world();
    // No charges of this game: another game (a loaded one was settled in restore), or this one after a time with the switch off (with it on, every
    // 순 starts with a step). In the first 순 of a game the armies have just left their cities: 0. Later nobody counted how long they have been
    // out: full, as in a save without our file (audit1226-3; they all fell to 0 until then).
    const unsigned turn=turns();
    const bool other=now!=live_world || day<last_day || day-last_day>10 || turn<last_turn;
    if(other && turn>1)fill_all=true;
    if(other || fill_all) {for(Record &r:live)r=Record();last_day=day-day%10;}
    const unsigned rate=per_day(mod_features.adjacency_ramp_choice);
    const auto grown=[&](int days) {return static_cast<unsigned>(days<0?0:days>40?40:days)*rate;};
    const unsigned days=static_cast<unsigned>(day-last_day),gained=grown(static_cast<int>(days)),born=grown(day-turn_start(day,last_day));
    static bool seen[MaxPeople+1];memset(seen,0,sizeof seen);
    unsigned armies=0,fresh=0;
#ifndef NO_RUNTIME_LOG
    unsigned shown=0;const unsigned me=player_force();LARGE_INTEGER t0,t1,tf;QueryPerformanceCounter(&t0);
#endif
    for(unsigned i=1;i<=500;++i) {
        Obj army=table(0x7E838,i,500);
        if(!valid(army) || !word(army,0x16))continue;   // +0x16 troops: a beaten army stays in its slot for a while
        const unsigned person=word(army,0x12),force=army_force(army);
        if(!person || person>MaxPeople || !force || force>45 || seen[person])continue;
        seen[person]=true;++armies;if(!live[person].present)++fresh;
        const List list=regions(tile_at(word(army,0x152)),static_cast<int>(force));
        step(live[person],list,live[person].present?gained:born,fill_all);
#ifndef NO_RUNTIME_LOG
        if(force==me && shown<8) {   // the player's first armies: officer, score of the original, score with the charge
            ++shown;int limit=0;for(unsigned k=0;k<list.count;++k)limit+=list.percent[k];
            const unsigned charged=static_cast<unsigned>(score(&live[person],list,limit));
            log_event("adjacency_ramp_army",person,static_cast<unsigned>(limit),charged);
        }
#endif
    }
    for(unsigned p=0;p<=MaxPeople;++p)if(!seen[p] && live[p].present)live[p]=Record();
#ifndef NO_RUNTIME_LOG
    QueryPerformanceCounter(&t1);QueryPerformanceFrequency(&tf);
    log_event(fill_all?"adjacency_ramp_filled":"adjacency_ramp_day",armies,fresh|(days<<16),static_cast<unsigned>((t1.QuadPart-t0.QuadPart)*1000000/tf.QuadPart));   // hex = microseconds
#else
    (void)armies;(void)fresh;
#endif
    live_world=now;last_day=day;last_turn=turn;
}
static void daily(bool again=false) {   // again: the lists changed on a day that was stepped already
    if(!world())return;
    const int day=game_day();
    if(day<0 || (!again && day_done==day && live_world==world()))return;
    AcquireSRWLockExclusive(&lock);
    if(again || last_day!=day || live_world!=world())step_all(day);
    InterlockedExchange(&day_done,day);
    ReleaseSRWLockExclusive(&lock);
}
static int lowered(Obj army,Obj tile,int force,int native) {
    if(native<=0)return native;
    const unsigned person=word(army,0x12);
    const List list=regions(tile,force);
    AcquireSRWLockShared(&lock);
    const int value=score(person && person<=MaxPeople?&live[person]:nullptr,list,native);
    ReleaseSRWLockShared(&lock);
    return value;
}
// Cell adjacency_ramp.score: the 숙련 설정 hook inside 2B2A90 asks for the charged score before it applies its own rates (they hold a part
// that has nothing to do with regions). Without that hook the answer of 2B2A90 is lowered below. No army asked = the score as it is.
static int __cdecl score_cell(int native) {
    if(!asked.army)return native;
    asked.used=true;
    return lowered(asked.army,asked.tile,asked.force,native);
}
static float ask(Obj tile,int force,int *native,Obj army) {
    const auto original=fn<Native>(kNative);
    if(!mod_features.adjacency_ramp || !valid(army) || force<1 || force>45 || !native)return original(tile,force,native);
    daily();
    const Asked before=asked;asked={army,tile,force,false};
    float value=original(tile,force,native);
    const bool used=asked.used;asked=before;
    if(!used && *native>0) {
        const int now=lowered(army,tile,force,*native);
        value=1.0f+(value-1.0f)*static_cast<float>(now)/static_cast<float>(*native);
    }
    return value;
}
static float __fastcall power(Obj tile,int force,int *native,Obj army) { COST_SCOPE("adjacency_ramp:power");return ask(tile,force,native,army);}
static float __fastcall chance(Obj tile,int force,int *native,Obj context) { COST_SCOPE("adjacency_ramp:chance");
    return ask(tile,force,native,context?pointer(context,0x98):nullptr);
}
static void __fastcall turn(Obj a,Obj b,Obj c,Obj d) { COST_SCOPE("adjacency_ramp:turn");
    fn<void(__fastcall *)(Obj,Obj,Obj,Obj)>(kTurnNative)(a,b,c,d);
    if(mod_features.adjacency_ramp)daily(true);
}
static CallLink links[3];
static void stub(Obj at,void *target) {   // mov r9,rsi; then the jump
    at[0]=0x4C;at[1]=0x8B;at[2]=0xCE;absolute_jump(at+3,target);
}
bool install() {
    if(!guards_match()) {log_event("adjacency_ramp_guard_rejected");return false;}
    Obj relay=allocate_near(image+kPowerCall);if(!relay)return false;
    stub(relay,reinterpret_cast<void *>(&power));stub(relay+32,reinterpret_cast<void *>(&chance));absolute_jump(relay+64,reinterpret_cast<void *>(&turn));
    DWORD old;
    if(!call_prepare(links[0],kPowerCall,relay) || !call_prepare(links[1],kChanceCall,relay+32) || !call_prepare(links[2],kTurnCall,relay+64) || !VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) ||
       !FlushInstructionCache(GetCurrentProcess(),relay,96)) {VirtualFree(relay,0,MEM_RELEASE);log_event("adjacency_ramp_prepare_rejected");return false;}
    for(unsigned i=0;i<3;++i)if(!call_publish(links[i])) {log_event("adjacency_ramp_publish_rejected",i);while(i)call_restore(links[--i]);return false;}
    log_event("adjacency_ramp_installed",mod_features.adjacency_ramp_choice);return true;
}
static void snapshot() {   // game thread; the day's step first, so that the file always is of this game and this day
    if(mod_features.adjacency_ramp)daily();
    AcquireSRWLockShared(&lock);
    saved=live;saved_day=last_day;
    ReleaseSRWLockShared(&lock);
}
static bool write(const save_host::Job &job,save_host::Written &out) {
    return save_host::store(self_module,job,L"adjramp",encode(saved,saved_day,job.binding),cache,out);
}
// Right after every native load (native_save_host.inl), before any order can be given. No file (an older save, or one written with the switch
// off) = the armies in the field are full at once; the ones that leave later start at 0.
static bool restore(const save_host::Job *job) {
    auto table_read=std::make_unique<Table>();int day=0;bool ok=false;unsigned bytes=0;
    wchar_t path[MAX_PATH];
    if(job && save_host::path(self_module,*job,L"adjramp",path,MAX_PATH,false)) {
        HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file!=INVALID_HANDLE_VALUE) {
            LARGE_INTEGER size={};DWORD got=0;
            if(GetFileSizeEx(file,&size) && size.QuadPart>=Head && size.QuadPart<=Head+static_cast<LONGLONG>(MaxPeople)*Row) {
                std::vector<uint8_t> data(static_cast<size_t>(size.QuadPart));bytes=static_cast<unsigned>(data.size());
                ok=ReadFile(file,data.data(),bytes,&got,nullptr) && got==bytes && decode(data.data(),data.size(),job->binding,*table_read,day);
            }
            CloseHandle(file);
        }
    }
    AcquireSRWLockExclusive(&lock);
    if(ok) {live=*table_read;last_day=day;live_world=world();last_turn=turns();}
    else if(world())step_all(game_day(),true);
    else live_world=nullptr;
    InterlockedExchange(&day_done,-1);
    ReleaseSRWLockExclusive(&lock);
    log_event("adjacency_ramp_load",ok?1u:0u,bytes);
    return ok;
}
static const save_host::SidecarPlugin sidecar_plugin={"adjacency_ramp",L"adjramp",1,"adjacency_ramp_save_written","adjacency_ramp_save_write_failed",
    []() {return mod_features.adjacency_ramp;},&snapshot,&write,[]() {cache.clear();},&restore};   // no keep: an old charge would be wrong; no file = full at once
}
