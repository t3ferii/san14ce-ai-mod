// [performance] rank_fast (2026-12-03, user 「160만번 부르는 이유가 뭐야? 그거좀 해결해줘 말이 안되잖아 160만번은」).
// 세력단위무장이동 (CForceCommandMoveNode 55310) sorts officers with the bucket insertion sort 50570, whose comparator 97700 computes
// the relation grade of both officers with every officer of two bases per comparison and then adds the same value to both keys
// (asm 2026-12-03, src/rank_fast.h, San14Library rules_people.md). local381: 1.62M friend-list calls and 3.5 s in one 조조 turn.
// Mod: the two CALL 97700 sites in 50570 (505D2, 50629) go to a comparator with the same answer that skips the relation blocks:
// keys 232C00 / 1000, on a tie 231770 무력 + 통솔, same direction rule, same call order otherwise. Install only when the whole 97700
// body matches the analysed bytes, both sites call 97700 and the pow base at 141357770 passes rank_fast_core::constant_ok.
// The skipped relation reads have no state effect (no 3FDFF0/3FDC10 below them; the 16 indirect calls in 2A8D50 are the list pool
// critical section); they also no longer reach the merit friend-list hook, whose lazy prune runs on that person's next list read.
// Sole owner SAN14_Convenience.dll; runs on the original AI worker threads (the comparator's own callers). Off = original 97700.
#include "game_addresses.h"
#include "rank_fast.h"
namespace rank_fast {
static const unsigned kCompare=GA(GA_97700),kSiteA=GA(GA_505D2),kSiteB=GA(GA_50629),kKey=GA(GA_232C00),kAbility=GA(GA_231770);
static const unsigned kCompareSize=0x424,kPowLoad=0xC4;   // MOVSD XMM7,[rip+disp] = F2 0F 10 3D disp32 at 97700+0xC4
static const unsigned long long kCompareHash=GH(0xf4957c8a9cc65fefull);
using Compare=unsigned(__fastcall *)(Obj,Obj,Obj);
using Key=int(__fastcall *)(Obj);
using Ability=int(__fastcall *)(Obj,unsigned,unsigned);
static unsigned long long fingerprint(unsigned rva,unsigned size) {
    unsigned long long h=0xcbf29ce484222325ull;
    for(unsigned i=0;i<size;++i)h=(h^image[rva+i])*0x100000001b3ull;
    return h;
}
static bool calls_compare(unsigned site) {
    return image[site]==0xE8 && static_cast<long long>(site)+5+*reinterpret_cast<int *>(image+site+1)==static_cast<long long>(kCompare);
}
static double pow_base() {
    const Obj at=image+kCompare+kPowLoad;
    if(at[0]!=0xF2 || at[1]!=0x0F || at[2]!=0x10 || at[3]!=0x3D)return std::nan("");
    double c;memcpy(&c,at+8+*reinterpret_cast<int *>(at+4),sizeof(c));return c;
}
#ifndef NO_RUNTIME_LOG
// One line per game day: comparisons, shadow samples against the original 97700, mismatches (expected 0).
static volatile LONG day=-1,calls,samples,mismatches,shown;
static void count(Obj context,Obj a,Obj b,unsigned fast) {
    const LONG today=log_day;
    if(today!=day) {
        const LONG previous=InterlockedExchange(&day,today);
        if(previous!=today && previous>=0)
            log_event("rank_fast_day",static_cast<unsigned>(InterlockedExchange(&calls,0)),static_cast<unsigned>(InterlockedExchange(&samples,0)),
                      static_cast<unsigned>(InterlockedExchange(&mismatches,0)));
    }
    if((InterlockedIncrement(&calls)&63)!=1)return;
    InterlockedIncrement(&samples);
    const unsigned original=fn<Compare>(kCompare)(context,a,b)?1u:0u;
    if(original==fast)return;
    InterlockedIncrement(&mismatches);
    if(InterlockedIncrement(&shown)<=8)
        log_event("rank_fast_mismatch",dword(context,8)|(dword(context,0xC)<<8)|(fast<<16)|(original<<17),word(a,0x10),word(b,0x10));
}
#endif
static unsigned __fastcall compare(Obj context,Obj a,Obj b) {
    const unsigned fast=rank_fast_core::compare(static_cast<int>(dword(context,8)),static_cast<int>(dword(context,0xC)),a,b,
        [](Obj x) {return fn<Key>(kKey)(x);},[](Obj x,unsigned i) {return fn<Ability>(kAbility)(x,i,0xFFF);});
#ifndef NO_RUNTIME_LOG
    count(context,a,b,fast);
#endif
    return fast;
}
static CallLink links[2];
static bool install() {
    const double c=pow_base();
    if(fingerprint(kCompare,kCompareSize)!=kCompareHash || !calls_compare(kSiteA) || !calls_compare(kSiteB) ||
       !rank_fast_core::constant_ok(c)) {
        log_event("rank_fast_guard_rejected",(calls_compare(kSiteA)?1u:0u)|(calls_compare(kSiteB)?2u:0u),rank_fast_core::constant_ok(c)?1u:0u);
        return false;
    }
    Obj relay=allocate_near(image+kSiteA);if(!relay)return false;
    absolute_jump(relay,reinterpret_cast<void *>(&compare));
    DWORD old;
    if(!call_prepare(links[0],kSiteA,relay) || !call_prepare(links[1],kSiteB,relay) || !VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) ||
       !FlushInstructionCache(GetCurrentProcess(),relay,16)) {VirtualFree(relay,0,MEM_RELEASE);return false;}
    if(!call_publish(links[0]))return false;
    if(!call_publish(links[1])) {call_restore(links[0]);return false;}
    log_event("rank_fast_installed",static_cast<unsigned>(c*1000.0));
    return true;
}
}
