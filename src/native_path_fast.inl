// Sole owner SAN14F_perf.dll (refactor s54d, docs/PACKAGE_RULES.md 1.7), original UI/AI caller threads only. SAN14_Convenience.dll still
// compiles this file without the body (as the fixtures do): its prepare and the mod window's live row check path_fast_guards_match().
// Evidence/alias closure: tests/verify_path_fast.py; NATIVE_FUNCTIONS path_fast.
#include "game_addresses.h"
#include "path_fast.h"
#include "path_core.h"   // 2026-12-08 path_alt: landmark lower bounds shared with San14Headless
#include "base_ext_site.h"   // the scenario editor's entry patch on 233FF0 / 234570 (base number extension)
#include "compat_gallery.h"   // compat1210: 계절 맵 detection and its route cost counter
#include "compat_report.h"
#include "package_names.h"   // 리팩토링 1.5단계: feature package DLLs in the caller ranges
#include <tlhelp32.h>
#include <unordered_map>
namespace path_fast {
static const unsigned entry=GA(GA_184D60),debug_rva=GA(GA_2144AD4);
struct Guard {unsigned rva,size;unsigned long long hash;};
static const Guard guards[]={
    {GA(GA_185720),0x18D,GH(0x5d024e1b2e4243f2ull)},
    {GA(GA_184D60),0x9A2,GH(0x88d3021063886adbull)},
    {GA(GA_18C1F0),0x132,GH(0x73037cef8a22e554ull)},
    {GA(GA_18C330),0x206,GH(0x6e1089a529c4039dull)},
    {GA(GA_18F0D0),0x52,GH(0x909bf8195fc49b3eull)},
    {GA(GA_2A9910),0x148,GH(0x067b596681cb609cull)},
    {GA(GA_2B0A20),0x8B,GH(0x9318de018e96c9ffull)},
    {GA(GA_187880),0x1FB,GH(0x32136e69b532a049ull)},
    {GA(GA_18B410),0x33E,GH(0x50ce7d777678aae0ull)},
    {GA(GA_2CC630),0x155,GH(0xba1eb2f0312805a3ull)},
    {GA(GA_2315A0),0x2C,GH(0x810a4ad693aee636ull)},
    {GA(GA_331780),0x24,GH(0xb302042a0360860cull)},
    {GA(GA_233FF0),0x27,GH(0x301c3f1a6a4e81b6ull)},
    {GA(GA_234570),0x1E,GH(0x1650bb4029e0387full)},
    {GA(GA_EDF0),0x2A,GH(0x7c8aced62620390aull)},   // 2026-11-05 local3: was the raw RVA 0xEE90
    {GA(GA_2C8D00),0x57,GH(0xba7fb119e102708cull)},
    {GA(GA_2C8C00),0xBB,GH(0xdf37fdfec013e0ccull)},
    {GA(GA_188D50),0xC1,GH(0x1a2e52d4933a2507ull)},
    {GA(GA_2ACB90),0x9E,GH(0x293ef7107333cbbdull)},
    {GA(GA_2B11B0),0x23,GH(0x0bbc93973ca1bab9ull)},
    {GA(GA_22E690),0x8B,GH(0x80c21153000a3f45ull)},
    {GA(GA_2340D0),0x80,GH(0x795950c2811f0cceull)},
    {GA(GA_32E3B0),0xCD,GH(0x57f2276ebfa149f1ull)},
    {GA(GA_22F190),0x4D,GH(0x23b7579e3ac79a5eull)},
    {GA(GA_2C5B00),0x6F,GH(0x08842eb4300a6d18ull)},
    {GA(GA_BF1B0),0x8A,GH(0x305daa1a8c4a5bcbull)},
    {GA(GA_222C60),0x35,GH(0x86ce517d9fa2f392ull)},
    {GA(GA_2F1930),0x4C,GH(0x0f293337a8c9f51full)},
    {GA(GA_2B255F),0x52E,GH(0x45b58c4305966c9dull)},
    {GA(GA_2239F0),0xF,GH(0x0d09aea93a8c38e1ull)},
    {GA(GA_33FA10),0x50,GH(0xf8ac6bb7ff1510cfull)},
    {GA(GA_3F9170),0x58,GH(0x07413233f378ff9aull)},
    {GA(GA_4EA20),0x68,GH(0x74c1d9567f125ce9ull)},
    {GA(GA_186020),0x1B5,GH(0xc2f0ea357a64e83eull)},
    {GA(GA_186950),0x1B5,GH(0x2aace30a7ccdcef6ull)},
    {GA(GA_1544B0),0x43,GH(0xc354942479ccec97ull)},
    {GA(GA_14AFC0),0x9B,GH(0x81a4bed8aa7f09daull)}
};
// AI-CONTRACT [hook boundary]: 183A30/184485 belong to convenience; 1843E0 entry belongs to combat. Preserve mutual exclusion with path_count and native-search reentrancy guards; delegation must restore native node state.
static const unsigned clear_site=GA(GA_1857B5);
static constexpr unsigned char clear_bytes_expected[]={0xF3,0xAA};
// 사용자 결정 2026-10-30: 통합패치·발탁장수 공존을 위해 첫머리 훅을 호출 자리로 이동
// Combat now owns these two CALLs inside fingerprinted path helpers.
static const unsigned movement_calls[]={GA(GA_184FF9),GA(GA_18793A)};
static bool movement_call_match(unsigned site) {
    if(image[site]!=0xE8)return false;
    int delta;memcpy(&delta,image+site+1,4);
    uintptr_t target=reinterpret_cast<uintptr_t>(image+site+5)+delta;
    auto pe=reinterpret_cast<IMAGE_NT_HEADERS64 *>(image+reinterpret_cast<IMAGE_DOS_HEADER *>(image)->e_lfanew);
    uintptr_t begin=reinterpret_cast<uintptr_t>(image),end=begin+pe->OptionalHeader.SizeOfImage;
    return target==begin+GA(GA_2B2550) || target<begin || target>=end;
}
// local10 G2 3.1: the node buffer slots (slot_of) are image+GA_1BBAB50. The id is a data address, so its value is confirmed here by the
// LEA r8,[rax+disp32] 0x17 bytes before the REP STOSB that clear_site NOPs (same instruction stream in both builds; the 1843F0 guard pins the range).
static bool node_base_ok() {
    const unsigned cs=GA(GA_1857B5);static const unsigned char lea[]={0x4C,0x8D,0x80};
    return cs && !memcmp(image+cs-0x17,lea,3) && static_cast<unsigned>(*reinterpret_cast<const int *>(image+cs-0x14))==GA(GA_1BBAB50);
}
static bool guards_match() {
    for(unsigned site:movement_calls)if(!movement_call_match(site))return false;
    for(const auto &g:guards) {
        // Our own base number extension sits on two of these entries and runs the original instruction in its relay: read it back.
        const bool number_hook=(g.rva==GA(GA_233FF0) || g.rva==GA(GA_234570)) && base_ext_site::ours(image,g.rva);
        const bool base_hook=g.rva==GA(GA_32E3B0) && base_ext_site::ours(image,g.rva,base_ext_site::kBaseHead);
        unsigned long long h=0xcbf29ce484222325ull;
        for(unsigned i=0;i<g.size;++i) {
            unsigned at=g.rva+i;unsigned char value=image[at];
            if(number_hook && i<base_ext_site::kHead)value=base_ext_site::original_byte(g.rva,GA(GA_2780F60),i);
            if(base_hook && i<base_ext_site::kBaseHead)value=base_ext_site::kBaseBytes[i];
            for(unsigned site:movement_calls)if(at>site && at<site+5) {
                int native=static_cast<int>(GA(GA_2B2550)-site-5);
                value=reinterpret_cast<unsigned char *>(&native)[at-site-1];
            }
            h=(h^value)*0x100000001b3ull;
        }
        if(h!=g.hash)return false;
    }
    if(!node_base_ok())return false;
    // Independent confirmation of the debug-global RIP displacement, not its value.
    return !ga::mcmp_at(image,clear_site,clear_bytes_expected,sizeof(clear_bytes_expected)) && image[GA(GA_185098)]==0x83 && GA(GA_18509F)+*reinterpret_cast<int *>(image+GA(GA_18509A))==debug_rva;
}
#ifndef SPLIT_BASE   // s54d: the package body below calls it and callsite_compat_fixture.inl checks it; unused in the convenience module (C4505)
static float movement(Obj army,Obj formation,int preview,int modifier,Obj tile) {
    // The native search used this CALL. Follow its combat-owned thunk so the
    // convenience DLL reads the combat DLL's cohort state, including its next.
    if(movement_call_match(GA(GA_184FF9))) {
        int delta;memcpy(&delta,image+GA(GA_184FFA),4);
        auto next=reinterpret_cast<float(__fastcall *)(Obj,Obj,int,int,Obj)>(image+GA(GA_184FFE)+delta);
        return next(army,formation,preview,modifier,tile);
    }
    // The sortie cohort state lives in the combat DLL (reached above through its thunk); otherwise the native function (W5-2, D2).
    return fn<float(__fastcall *)(Obj,Obj,int,int,Obj)>(GA(GA_2B2550))(army,formation,preview,modifier,tile);
}
#endif
#if defined(SPLIT_PACKAGE) && !defined(SPLIT_MODULE_FIXTURE)   // s54d: was SPLIT_BASE (the convenience module); the body lives only in SAN14F_perf
using path_fast_core::Node;
using Path=Node *(__fastcall *)(Obj,unsigned,const int *,int,Node *,int,unsigned);
using Unary=int(__fastcall *)(Obj);

static Path original;
static CodeLink link,clear_link;
static bool active;
static volatile LONG skip_clear;
static thread_local bool busy;
// local71: true while the current search was asked by 9DA10 (its CALL 185710 returns to 9DAD7), which reads the cost only.
static bool focus_enabled;
static thread_local bool focus_now;
__declspec(noinline) static bool focus_caller() {
    void *frames[2]={};   // skip this function and path(): [0] returns into 185710, [1] into the caller of 185710
    return RtlCaptureStackBackTrace(2,2,frames,nullptr)==2 && frames[1]==image+GA(GA_9DAD7);
}
// 2026-10-26 memory leak fix (user report: commit grew ~2.4GiB per 2 min at x8, 65.9GB crash).
// The original runs each force AI on a NEW thread, so a per-thread `new` (2.9MB) was never freed.
// One storage per native node-buffer slot instead: 1843E0 holds that slot's critical section
// (141BB3D08[slot]+10, slot<3) around its 183A30 calls, so a slot is never shared concurrently.
// At most three are ever allocated and they live for the process.
// AI-CONTRACT [lifetime]: Storage ownership is per native buffer slot, not per thread. Native force-AI threads are short-lived; thread_local heap ownership caused the v13.1/v13.2 leak. Preserve slot critical-section evidence before changing reuse.
static path_fast_core::Storage *volatile slot_storage[3];
static thread_local path_fast_core::Storage *storage;   // current call's slot storage (no ownership)
// local72 per-search cell memo (user 2026-11-12): a search evaluates a cell once per neighbour it is reached from (up to six
// times) with the same answer. The first answer (blocked, or the adjusted cost) is kept until that search ends; nothing
// outlives the search. One table per native slot, under the same slot lock as the storage.
// local265 (user 2026-11-19, performance proposal 4.4-1): searches with a unit too. Decompiled (ghidra_full, current EXE):
// 18B410 with its unit branch (2C89F0, 2C7420 ring into its own stack buffer), 2B0A20, 2C8C00, 2C8D00 and 188D50 only read
// the cell, the unit / force tables and their arguments (cell and constants of the search) and write nothing; 187880 divides
// by a mobility (2B2550) it keeps per terrain-type key (233310) in the search's aux tree, set on the first cell of that type
// and never changed afterwards. Between allowed() and adjust() the search does not use the cost (path_fast.h search), so a
// kept adjusted value is the answer a second evaluation would give. [diagnostics] path_fast_verify compares with the original.
// local267 (user 2026-11-19, local266 verify run): withdrawn. 11 of 21,897 compared searches differed, all with a unit (flags 1,
// force 6, each on its own AI thread); e.g. one cell cost 12 in the original and 7 from the memo (one evaluation earlier in the
// same search). Whether a later evaluation reads state another thread changed meanwhile or something above is wrong is not
// settled; the memo again serves searches without a unit only (no mismatch among those in the same run).
// local268 (user 2026-11-19 "페이블 조언 다해봐", Fable advice 4): the memo also serves unit searches whose per-cell answers
// have no flag-1 terms: flags & 0xC without 0x11 (2C8C00 decides, 187880 returns the cost unchanged, no 188D50 term).
// Only while trial_enabled (below), so the next verify run judges it before it is kept.
struct Memo {unsigned generation=0;unsigned stamp[path_fast_core::cells]={};std::int32_t value[path_fast_core::cells];};
static constexpr std::int32_t memo_blocked=(std::numeric_limits<std::int32_t>::min)();
static Memo *volatile slot_memo[3];
static thread_local Memo *memo;
static bool memo_enabled,bounded_enabled;
// local268 trial (user 2026-11-19 "페이블 조언 다해봐 그리고 또 재보자"): the new equal-answer speed-ups (flag-8 FIFO search,
// start-region probe, unit memo above) run only in diagnostic builds with [diagnostics] path_fast_verify != 0, so every run
// that uses them also compares samples with the original (MOD_DEV_LESSONS I). A build without diagnostics never uses them.
static bool trial_enabled;
#ifndef NO_RUNTIME_LOG
// local268 shadow (Fable advice on the local266 mismatches): does a cell's answer change within one unit flag-1 search? On a
// sample of those searches (memo off for them) every re-evaluation of a cell is compared with its first one: 1 allowed
// changed, 2 cost after the allowed rules changed, 4 the 187880 output changed. Nothing is reused; the search is unchanged.
struct Shadow {unsigned generation=0;unsigned stamp[path_fast_core::cells]={};unsigned char state[path_fast_core::cells];
               std::int32_t cost[path_fast_core::cells],out[path_fast_core::cells];};
static Shadow *volatile slot_shadow[3];
static thread_local Shadow *shadow_slot;
#endif
struct Native;
struct SearchCells {
    unsigned visits=0,hits=0,region=0;LONGLONG region_ticks=0;
    unsigned probes=0;bool probe_closed=false,began=false,broken=false;LONGLONG setup_ticks=0;   // local268
    unsigned drift_cells=0,drift_bits=0,drift_cell=0;std::int32_t drift_old=0,drift_new=0;bool shadowed=false;
    void add(const Native &n);
};
#ifndef NO_RUNTIME_LOG
static unsigned verify;
static LONGLONG frequency;
// local346 one-run cost measurement (U51, user 2026-11-30 "a/b측정은 내가 제일 싫어하는거야"): with [progress_native]
// profile=1 (dev group, diagnostic builds) 1 in 64 fast searches also run the original on the same input and both times are
// logged per day (path_fast_shadow_*, see record). The sampled search always returns the mod's answer
// (s66, refactor1214-40: until s65 the original's answer went back when the original ran last, and it crosses castles).
static bool shadow_on;
struct Diagnostic {
    unsigned start=0,goal=0,flags=0,ctx10=0,ctx28=0,ctx2c=0;
    unsigned key=0,trial=0;   // local268: ctx+0x20 key id; trial bits 1 uniform, 2 probed, 4 probe closed, 8 unit memo, 16 rerun
    int valid=0,force=0;
    Node *original=nullptr,*actual=nullptr;
    path_fast_core::Comparison difference;
};
struct Totals {
    int day=-1;
    unsigned fast=0,delegated=0,compared=0,mismatches=0,multi=0,lines=0,details=0,only_fast=0,all_compared=0,slow_lines=0;
    LONGLONG only_ticks=0;
    unsigned trial_compared=0,trial_mismatch=0,trial_uniform=0,trial_memo=0;   // local268
    unsigned drift_sampled=0,drift_searches=0,drift_cells=0,drift_lines=0;
    unsigned shadow_samples=0,shadow_reused=0,shadow_first=0,shadow_diff=0,shadow_failed=0;   // local346
    LONGLONG shadow_clear=0,shadow_original=0,shadow_fast=0,shadow_first_original=0,shadow_first_fast=0,
             shadow_failed_original=0,shadow_failed_fast=0;
};
// local346: one sampled search. clear = the 1857B5 node clear the mod skips (once per 185710 call in the original, here
// before every sampled segment, so it is logged apart), original = 184D60 alone, fast = the mod's search incl. turn reuse.
struct ShadowSample {LONGLONG clear=0,original=0,fast=0;Node *output=nullptr;DWORD error=0;int g=0;
                     bool found=false,reused=false,first=false,diff=false;};
static volatile LONG64 book_capture,book_record;   // local268 bookkeeping ticks (path_fast_book_day)
static SRWLOCK day_lock=SRWLOCK_INIT;
static Totals totals;
// local265 diagnostics (user 2026-11-19, performance proposal 4.4-2): fast searches by kind = flags & 0xFF | 0x100 with a unit
// (ctx+0). Kinds add up over days and are logged when 1000 searches have gathered, one pair per kind:
// path_fast_kind (kind | searches over 5 ms << 16, searches, us) and path_fast_kind_cells (kind, neighbour cells in thousands,
// memo answers per mille). A search of 5 ms or more logs path_fast_slow (start | goal << 16, us, kind | 0x200 found |
// 0x400 cost-only heuristic) and path_fast_slow2 (cells | memo per mille << 22, caller frames 1 and 2 as in path_caller_stack),
// at most 16 a day. Diagnostic builds only; nothing here changes a search.
// local266: path_fast_kind_fail (kind, failed | start region closed within 2048 cells << 16, us of the failed ones); the slow
// line's third field adds 0x800 when the start region was closed and the region size << 12 (see start_region).
// local268: path_fast_kind_split (kind | searches the setup helper rejected << 16, probes | probe "no route" exits << 16, us
// in prepare + begin); path_fast_drift_day / path_fast_drift / path_fast_drift2 (see Shadow); path_fast_book_day (us in
// caller_capture, us in record + dup_note, searches); path_fast_verify_trial (compared searches that used a trial speed-up,
// mismatches among them, of those compared: uniform | unit memo << 16).
struct SearchInfo {unsigned start,goal,flags;bool unit,found,focus;unsigned visits,hits,region;const SearchCells *cells;};
struct KindTotal {unsigned key,calls,slow,failed,closed,rejected,probes,probe_closed;unsigned long long visits,hits;LONGLONG ticks,failed_ticks,setup_ticks;};
static constexpr unsigned kStartRegionCap=2048;   // local266, see start_region
static constexpr unsigned kKinds=16,kKindFlush=1000,kKindRest=(1u<<16)-1,kCellsField=(1u<<22)-1;   // rest key / 16-bit cap, 22-bit cells
static KindTotal kinds[kKinds];static unsigned kind_used,kind_calls;   // under day_lock
// local22 diagnostics (U33, user 2026-11-10 "? ?? ??? ?? ???"): who asks for the paths. Each call keeps six frames
// above 184D60 (EXE rva; a SAN14 DLL frame is 0x80000000|dll<<24|offset: 1 combat, 2 convenience, 3 layout, 4 ccz).
// Days with more than 300 calls log their ten costliest stacks: path_caller_day (calls, us, frame0) and
// path_caller_stack (frame1..3), path_caller_stack2 (frame4, frame5, rank). Diagnostic builds only.
static unsigned microseconds(LONGLONG elapsed);
static constexpr unsigned kCallerFrames=6,kCallerSlots=96;
struct CallerStack {unsigned frame[kCallerFrames];unsigned calls;LONGLONG ticks;};
static CallerStack caller_stacks[kCallerSlots];
static unsigned caller_used;
static thread_local unsigned caller_now[kCallerFrames];
struct DllRange {uintptr_t begin=0,end=0;};
// 1..4 the fixed DLLs; 5..15 feature packages SAN14F_*.dll beside this DLL (리팩토링 1.5단계), in load list order, each named once in
// the log as path_caller_dll(index, FNV of the lower-case file name) so a caller code 0x8?xxxxxx can be read back.
static constexpr unsigned kDllRanges=16;
static DllRange dll_ranges[kDllRanges];
static void caller_ranges() {
    const wchar_t *names[5]={nullptr,L"SAN14_CombatAI.dll",L"SAN14_Convenience.dll",L"SAN14_Layout.dll",L"SAN14_CCZ.dll"};
    auto range=[](HMODULE m,DllRange &r) {
        auto dos=reinterpret_cast<IMAGE_DOS_HEADER *>(m);auto pe=reinterpret_cast<IMAGE_NT_HEADERS64 *>(reinterpret_cast<unsigned char *>(m)+dos->e_lfanew);
        r.begin=reinterpret_cast<uintptr_t>(m);r.end=r.begin+pe->OptionalHeader.SizeOfImage;
    };
    for(unsigned i=1;i<5;++i) {
        HMODULE m=GetModuleHandleW(names[i]);if(!m)continue;
        range(m,dll_ranges[i]);
    }
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,0);
    if(snap==INVALID_HANDLE_VALUE)return;
    MODULEENTRY32W e;e.dwSize=sizeof(e);
    unsigned next=5;
    for(BOOL more=Module32FirstW(snap,&e);more && next<kDllRanges;more=Module32NextW(snap,&e)) {
        if(!package_names::is_package(e.szModule) || !package_names::beside(e.szExePath,self_module))continue;
        range(e.hModule,dll_ranges[next]);
        unsigned h=2166136261u;for(const wchar_t *c=e.szModule;*c;++c)h=(h^static_cast<unsigned>(towlower(*c)))*16777619u;
        log_event("path_caller_dll",next,h,0);
        ++next;
    }
    CloseHandle(snap);
}
static unsigned caller_code(void *address) {
    const uintptr_t a=reinterpret_cast<uintptr_t>(address),base=reinterpret_cast<uintptr_t>(image);
    auto pe=reinterpret_cast<IMAGE_NT_HEADERS64 *>(image+reinterpret_cast<IMAGE_DOS_HEADER *>(image)->e_lfanew);
    if(a>=base && a<base+pe->OptionalHeader.SizeOfImage)return static_cast<unsigned>(a-base);
    for(unsigned i=1;i<kDllRanges;++i)if(dll_ranges[i].begin && a>=dll_ranges[i].begin && a<dll_ranges[i].end)
        return 0x80000000u|(i<<24)|static_cast<unsigned>((a-dll_ranges[i].begin)&0xFFFFFF);
    return 0xFFFFFFFFu;
}
__declspec(noinline) static void caller_capture() {
    if(!diagnostic_logging){caller_now[0]=0;return;}
    void *frames[kCallerFrames+2]={};
    const USHORT got=RtlCaptureStackBackTrace(2,kCallerFrames,frames,nullptr);   // skip path() and its COST_SCOPE caller frame
    for(unsigned i=0;i<kCallerFrames;++i)caller_now[i]=i<got?caller_code(frames[i]):0;
}
static void caller_add(LONGLONG elapsed) {   // under day_lock
    if(!caller_now[0])return;
    for(unsigned i=0;i<caller_used;++i)if(!memcmp(caller_stacks[i].frame,caller_now,sizeof caller_now)) {
        ++caller_stacks[i].calls;caller_stacks[i].ticks+=elapsed;return;
    }
    if(caller_used<kCallerSlots) {
        auto &c=caller_stacks[caller_used++];memcpy(c.frame,caller_now,sizeof caller_now);c.calls=1;c.ticks=elapsed;
    }
}
static void caller_flush(unsigned day_calls) {   // under day_lock, at the day boundary
    if(day_calls>300 && caller_used) {
        for(unsigned rank=0;rank<10 && rank<caller_used;++rank) {
            unsigned best=rank;
            for(unsigned i=rank+1;i<caller_used;++i)if(caller_stacks[i].ticks>caller_stacks[best].ticks)best=i;
            std::swap(caller_stacks[rank],caller_stacks[best]);
            const auto &c=caller_stacks[rank];
            log_event("path_caller_day",c.calls,microseconds(c.ticks),c.frame[0]);
            log_event("path_caller_stack",c.frame[1],c.frame[2],c.frame[3]);
            log_event("path_caller_stack2",c.frame[4],c.frame[5],rank);
        }
    }
    caller_used=0;
}
static volatile LONG64 calls;
static LONGLONG ticks() {LARGE_INTEGER q;QueryPerformanceCounter(&q);return q.QuadPart;}
static unsigned microseconds(LONGLONG elapsed) {
    const double us=frequency>0?static_cast<double>(elapsed)*1000000.0/static_cast<double>(frequency):0;
    return us>=UINT32_MAX?UINT32_MAX:static_cast<unsigned>(us);
}
// local25b diagnostic (user 2026-11-10 "진행~전략턴 전부 고쳐"): would a same-day result cache be exact? Per game day each
// fast search is keyed by its inputs (start, goal, flags, the context fields the search reads) and its result chain is
// hashed. same = an earlier search of that day had the same key and the same result, diff = same key, other result.
// The top callers of "same" searches are logged with the frame of caller_now[1].
// local265 (performance proposal 4.4-6): only with [diagnostics] path_count != 0; its hashing sat inside the measured scope.
static bool dup_enabled;
struct DupCaller {unsigned frame,same,diff;};
static std::unordered_map<std::uint64_t,std::uint64_t> dup_seen;   // under day_lock
static DupCaller dup_callers[16];static unsigned dup_used,dup_calls,dup_same,dup_diff,dup2_same,dup2_diff;
// Second key without the unit/person pointers (ctx+0, ctx+8): could a table keyed by places and conditions only be exact?
static std::unordered_map<std::uint64_t,std::uint64_t> dup2_seen;
// local268 (Fable advice 6): per kind, and a third key = the second plus a hash of the 27D4140 keyed cell list the search
// reads (ctx+0x20 id): path_dup_kind (kind, same, diff) with the full key, path_dup_kind_list (kind, same, diff) with the
// place + list key, for kinds with at least 100 searches that day.
static std::unordered_map<std::uint64_t,std::uint64_t> dup3_seen;
struct DupKind {unsigned key,calls,same,diff,list_same,list_diff;};
static DupKind dup_kinds[16];static unsigned dup_kind_used;
static std::uint64_t dup_mix(std::uint64_t h,std::uint64_t v) {return (h^v)*0x100000001b3ull;}
static void dup_flush() {   // under day_lock
    if(dup_calls) {
        log_event("path_dup_day",dup_calls,dup_same,dup_diff);
        log_event("path_dup_place_day",static_cast<unsigned>(dup2_seen.size()),dup2_same,dup2_diff);
        for(unsigned i=0;i<dup_used;++i)if(dup_callers[i].same+dup_callers[i].diff>20)
            log_event("path_dup_caller",dup_callers[i].frame,dup_callers[i].same,dup_callers[i].diff);
        for(unsigned i=0;i<dup_kind_used;++i)if(dup_kinds[i].calls>=100) {
            log_event("path_dup_kind",dup_kinds[i].key,dup_kinds[i].same,dup_kinds[i].diff);
            log_event("path_dup_kind_list",dup_kinds[i].key,dup_kinds[i].list_same,dup_kinds[i].list_diff);
        }
    }
    dup_seen.clear();dup2_seen.clear();dup3_seen.clear();dup_used=dup_calls=dup_same=dup_diff=dup2_same=dup2_diff=0;dup_kind_used=0;
}
static void dup_note(Obj ctx,unsigned start,unsigned goal,unsigned flags,const Node *output) {   // under day_lock
    std::uint64_t key=0xcbf29ce484222325ull;
    for(std::uint64_t v:{static_cast<std::uint64_t>(start),static_cast<std::uint64_t>(goal),static_cast<std::uint64_t>(flags),
            reinterpret_cast<std::uint64_t>(pointer(ctx,0)),reinterpret_cast<std::uint64_t>(pointer(ctx,8)),
            static_cast<std::uint64_t>(dword(ctx,0x10)),reinterpret_cast<std::uint64_t>(pointer(ctx,0x20)),
            static_cast<std::uint64_t>(dword(ctx,0x28)),static_cast<std::uint64_t>(dword(ctx,0x2C))})key=dup_mix(key,v);
    std::uint64_t result=0x84222325ull;unsigned guard=0;
    for(const Node *n=output;n && guard<path_fast_core::cells;n=n->parent,++guard)
        result=dup_mix(dup_mix(result,n->cell),static_cast<std::uint32_t>(n->g));
    ++dup_calls;
    int kind=0;
    {std::uint64_t k2=0xcbf29ce484222325ull;
        for(std::uint64_t v:{static_cast<std::uint64_t>(start),static_cast<std::uint64_t>(goal),static_cast<std::uint64_t>(flags),
                static_cast<std::uint64_t>(dword(ctx,0x10)),reinterpret_cast<std::uint64_t>(pointer(ctx,0x20)),
                static_cast<std::uint64_t>(dword(ctx,0x28)),static_cast<std::uint64_t>(dword(ctx,0x2C))})k2=dup_mix(k2,v);
        auto j=dup2_seen.find(k2);
        if(j==dup2_seen.end()) {if(dup2_seen.size()<200000)dup2_seen.emplace(k2,result);}
        else if(j->second==result)++dup2_same;else {++dup2_diff;j->second=result;}
        // local268: place key + the keyed cell list (unlocked read, as 18C080 / 18C540 read it)
        const unsigned kind_key=(flags&0xFF)|(pointer(ctx,0)?0x100u:0u);
        unsigned slot=0;while(slot<dup_kind_used && dup_kinds[slot].key!=kind_key)++slot;
        if(slot==dup_kind_used && dup_kind_used<16)dup_kinds[dup_kind_used++]=DupKind{kind_key,0,0,0,0,0};
        DupKind *dk=slot<dup_kind_used?&dup_kinds[slot]:nullptr;
        if(dk)++dk->calls;
        std::uint64_t k3=k2;
        if(!(flags&0xC)) {
            Obj list_key=pointer(ctx,0x20);
            const unsigned id_key=list_key?dword(list_key,0):0x14000;
            Obj lists=pointer(image,GA(GA_27D4140));
            unsigned n=0;
            if(lists && id_key<dword(image,GA(GA_27D4170)))
                for(Obj item=pointer(lists,id_key*8);item && n<4096;item=pointer(item,8),++n)
                    k3=dup_mix(k3,reinterpret_cast<std::uint64_t>(pointer(item,0)));
            k3=dup_mix(k3,n);
        }
        auto j3=dup3_seen.find(k3);
        if(j3==dup3_seen.end()) {if(dup3_seen.size()<200000)dup3_seen.emplace(k3,result);}
        else if(j3->second==result) {if(dk)++dk->list_same;}
        else {if(dk)++dk->list_diff;j3->second=result;}
        auto it=dup_seen.find(key);
        if(it==dup_seen.end()) {if(dup_seen.size()<200000)dup_seen.emplace(key,result);}
        else if(it->second==result) {++dup_same;kind=1;}
        else {++dup_diff;kind=2;it->second=result;}
        if(dk && kind==1)++dk->same;
        if(dk && kind==2)++dk->diff;
        if(!kind)return;}
    const unsigned frame=caller_now[kCallerFrames-1];   // deepest captured frame: tells search/recruit (1F7AF0) from supply etc.
    for(unsigned i=0;i<dup_used;++i)if(dup_callers[i].frame==frame) {(kind==1?dup_callers[i].same:dup_callers[i].diff)++;return;}
    if(dup_used<16)dup_callers[dup_used++]=DupCaller{frame,kind==1?1u:0u,kind==2?1u:0u};
}
// local71 cost-only searches (user 2026-11-12): 9DA10 (CVariableGetMoveCostNode) keeps only the total cost of its search
// and has no unit, so no goal-specific rule applies. For that caller the heuristic is hex distance x the cheapest positive
// terrain cost instead of hex distance x 1: still a lower bound, so the minimum cost is the same while far fewer cells are
// expanded. A cell cheaper than that bound repeats the search with the original heuristic.
// [diagnostics] path_count=2 runs both searches, returns the original-heuristic one and logs path_focus_* per day.
static unsigned focus_check,focus_calls,focus_mismatch,focus_bad;static LONGLONG focus_ticks,focus_plain_ticks;
static unsigned bound_calls,bound_mismatch;static LONGLONG bound_ticks,bound_plain_ticks;
static volatile LONG bound_total;   // local346: fast cost-limit queries of the day (counted only with shadow_on)
static thread_local unsigned bound_seq;
// 2026-12-08 path_alt check (diagnostic builds): 1 in 64 searches also run without the landmark bound first, and the found
// costs (start node g) are compared: worse = the landmark search returned a dearer route (its bound overshot somewhere),
// excess = the largest overshoot in per mille. Times and expanded cells of both are summed per day.
static volatile LONG alt_sample;
static unsigned alt_samples,alt_worse,alt_better,alt_found_diff,alt_excess;
static LONGLONG alt_plain_total,alt_fast_total;static unsigned long long alt_plain_cells,alt_fast_cells;
static void alt_flush() {   // under day_lock
    if(alt_samples) {
        log_event("path_alt_day",alt_samples,alt_worse|(alt_better<<16),alt_excess|(alt_found_diff<<16));
        log_event("path_alt_time_day",microseconds(alt_plain_total),microseconds(alt_fast_total),0);
        log_event("path_alt_cells_day",static_cast<unsigned>(alt_plain_cells/1000),static_cast<unsigned>(alt_fast_cells/1000),0);
    }
    alt_samples=alt_worse=alt_better=alt_found_diff=alt_excess=0;alt_plain_total=alt_fast_total=0;alt_plain_cells=alt_fast_cells=0;
}
namespace sort_cache {static void flush();}
namespace zoc_fast {static void flush();}
// 2026-12-09 hl1209-3 movement-cost diagnostic (user 「진단판 먼저 만들어봐」): 1 in 16 searches time each per-cell callback with the
// cycle counter (allowed = 18B410 and the other refusals, of it 18B410 alone; terrain = 2B0A20; extra = 2C8D00 + 188D50 unit-cell
// cost; adjust = 187880 mobility scaling; heuristic). Kinds: [0] searches with a unit, [1] without. Logged per day as
// path_term_<kind>_day: (searches, neighbour cells, kcycles all callbacks), path_term_<kind>_split: (allowed, 18B410, terrain)
// kcycles, path_term_<kind>_split2: (extra, adjust, heuristic) kcycles. Diagnostic builds only; answers are not changed.
// Units: local501 logged Mcycles, truncated per day (small terms read as 0); kcycles since local502.
static volatile LONG term_sample;
struct TermSum {unsigned searches=0;unsigned long long cells=0,allow=0,b410=0,terrain=0,extra=0,adjust=0,heur=0;};
static TermSum term_sums[2];
static unsigned mcycles(unsigned long long c) {const unsigned long long m=c/1000ull;return m>0xFFFFFFFFull?0xFFFFFFFFu:static_cast<unsigned>(m);}
static void term_flush() {   // under day_lock
    static const char *const names[2][3]={{"path_term_unit_day","path_term_unit_split","path_term_unit_split2"},
                                          {"path_term_cell_day","path_term_cell_split","path_term_cell_split2"}};
    for(unsigned k=0;k<2;++k) {
        TermSum &t=term_sums[k];if(!t.searches)continue;
        log_event(names[k][0],t.searches,static_cast<unsigned>(t.cells>0xFFFFFFFFull?0xFFFFFFFFull:t.cells),
                  mcycles(t.allow+t.terrain+t.adjust+t.heur));   // 18B410 and extra are parts of allowed
        log_event(names[k][1],mcycles(t.allow),mcycles(t.b410),mcycles(t.terrain));
        log_event(names[k][2],mcycles(t.extra),mcycles(t.adjust),mcycles(t.heur));
        t=TermSum{};
    }
}
static void focus_flush() {   // under day_lock
    alt_flush();term_flush();sort_cache::flush();zoc_fast::flush();
    if(focus_calls) {
        log_event("path_focus_day",focus_calls,focus_mismatch,focus_bad);
        log_event("path_focus_time_day",microseconds(focus_ticks),microseconds(focus_plain_ticks),0);
    }
    focus_calls=focus_mismatch=focus_bad=0;focus_ticks=focus_plain_ticks=0;
    const unsigned total=static_cast<unsigned>(InterlockedExchange(&bound_total,0));
    if(bound_calls || total) {
        log_event("path_bound_day",bound_calls,bound_mismatch,total);
        log_event("path_bound_time_day",microseconds(bound_ticks),microseconds(bound_plain_ticks),0);
    }
    bound_calls=bound_mismatch=0;bound_ticks=bound_plain_ticks=0;
}
static unsigned permille(unsigned long long part,unsigned long long whole) {return whole?static_cast<unsigned>(part*1000/whole):0;}
static void kind_flush() {   // under day_lock, at a day boundary
    if(kind_calls<kKindFlush)return;
    for(unsigned i=0;i<kind_used;++i) {
        const KindTotal &k=kinds[i];
        log_event("path_fast_kind",k.key|(k.slow<kKindRest?k.slow:kKindRest)<<16,k.calls,microseconds(k.ticks));
        log_event("path_fast_kind_cells",k.key,static_cast<unsigned>(k.visits/1000),permille(k.hits,k.visits));
        if(k.failed)log_event("path_fast_kind_fail",k.key,(k.failed<kKindRest?k.failed:kKindRest)|(k.closed<kKindRest?k.closed:kKindRest)<<16,
                              microseconds(k.failed_ticks));
        log_event("path_fast_kind_split",k.key|(k.rejected<kKindRest?k.rejected:kKindRest)<<16,
                  (k.probes<kKindRest?k.probes:kKindRest)|(k.probe_closed<kKindRest?k.probe_closed:kKindRest)<<16,microseconds(k.setup_ticks));
    }
    kind_used=kind_calls=0;
}
static void kind_add(const SearchInfo &info,LONGLONG elapsed) {   // under day_lock
    const unsigned key=(info.flags&0xFF)|(info.unit?0x100u:0u);
    unsigned k=0;while(k<kind_used && kinds[k].key!=key)++k;
    if(k==kind_used) {
        if(k<kKinds) {kinds[k]=KindTotal{};kinds[k].key=key;++kind_used;}
        else {k=kKinds-1;kinds[k].key=kKindRest;}   // more kinds than slots: the last slot gathers the rest
    }
    KindTotal &t=kinds[k];++t.calls;++kind_calls;t.ticks+=elapsed;t.visits+=info.visits;t.hits+=info.hits;
    const bool closed=info.region && info.region<=kStartRegionCap;
    if(!info.found) {++t.failed;t.failed_ticks+=elapsed;if(closed)++t.closed;}
    if(info.cells) {
        t.probes+=info.cells->probes;t.setup_ticks+=info.cells->setup_ticks;
        if(!info.found && !info.cells->began)++t.rejected;
        if(info.cells->probe_closed)++t.probe_closed;
    }
    const unsigned us=microseconds(elapsed);
    if(us<5000)return;
    ++t.slow;
    if(totals.slow_lines>=16)return;
    ++totals.slow_lines;
    log_event("path_fast_slow",info.start|info.goal<<16,us,key|(info.found?0x200u:0u)|(info.focus?0x400u:0u)|(closed?0x800u:0u)|
              (info.region<kKindRest>>4?info.region:kKindRest>>4)<<12);
    log_event("path_fast_slow2",(info.visits<kCellsField?info.visits:kCellsField)|permille(info.hits,info.visits)<<22,caller_now[1],caller_now[2]);
}
static void record(bool fast,bool compared,bool mismatch,bool dirty,std::uint64_t call,
                   LONGLONG elapsed=0,const Diagnostic *detail=nullptr,Node *buffer=nullptr,const SearchInfo *info=nullptr,
                   const ShadowSample *shadow=nullptr) {
    AcquireSRWLockExclusive(&day_lock);
    const int today=game_day();
    if(today!=totals.day) {
        if(totals.day!=-1) {
            // Logger day= is the boundary day; counters belong to the preceding observed day.
            log_event("path_fast_day",totals.fast,totals.delegated,0);
            // local346 shadow sums (us): _day (samples, original 184D60 alone, fast), _clear (skipped 1857B5 clears, turn-reuse
            // replays | original-first samples << 16, found/cost disagreements), _fail (samples without a route, their original,
            // their fast), _order (original-first samples: original, fast). Mod cost = path_fast_time_day; the original's
            // estimate = only_ticks x original/fast over the run (heavy tail: no per-day ratio).
            if(totals.shadow_samples) {
                log_event("path_fast_shadow_day",totals.shadow_samples,microseconds(totals.shadow_original),microseconds(totals.shadow_fast));
                log_event("path_fast_shadow_clear",microseconds(totals.shadow_clear),
                          (totals.shadow_reused<kKindRest?totals.shadow_reused:kKindRest)|(totals.shadow_first<kKindRest?totals.shadow_first:kKindRest)<<16,
                          totals.shadow_diff);
                log_event("path_fast_shadow_fail",totals.shadow_failed,microseconds(totals.shadow_failed_original),microseconds(totals.shadow_failed_fast));
                log_event("path_fast_shadow_order",microseconds(totals.shadow_first_original),microseconds(totals.shadow_first_fast),0);
            }
            if(verify)log_event("path_fast_verify_day",totals.compared,totals.mismatches,totals.multi);
            log_event("path_fast_time_day",totals.only_fast,microseconds(totals.only_ticks),totals.all_compared);
            if(verify && totals.trial_compared)
                log_event("path_fast_verify_trial",totals.trial_compared,totals.trial_mismatch,
                          (totals.trial_uniform<kKindRest?totals.trial_uniform:kKindRest)|(totals.trial_memo<kKindRest?totals.trial_memo:kKindRest)<<16);
            if(totals.drift_sampled)log_event("path_fast_drift_day",totals.drift_sampled,totals.drift_searches,totals.drift_cells);
            log_event("path_fast_book_day",microseconds(InterlockedExchange64(&book_capture,0)),microseconds(InterlockedExchange64(&book_record,0)),
                      totals.fast+totals.delegated);
            caller_flush(totals.fast+totals.delegated);
            dup_flush();focus_flush();kind_flush();
        }
        else {caller_used=0;dup_flush();focus_flush();}
        totals={};totals.day=today;
    }
    if(fast)++totals.fast;else ++totals.delegated;
    if(fast && !compared) {++totals.only_fast;totals.only_ticks+=elapsed;if(info)kind_add(*info,elapsed);}
    if(shadow) {
        ++totals.shadow_samples;totals.shadow_clear+=shadow->clear;totals.shadow_original+=shadow->original;totals.shadow_fast+=shadow->fast;
        if(shadow->reused)++totals.shadow_reused;
        if(shadow->diff)++totals.shadow_diff;
        if(shadow->first) {++totals.shadow_first;totals.shadow_first_original+=shadow->original;totals.shadow_first_fast+=shadow->fast;}
        if(!shadow->found) {++totals.shadow_failed;totals.shadow_failed_original+=shadow->original;totals.shadow_failed_fast+=shadow->fast;}
    }
    caller_add(elapsed);
    if(compared)++totals.all_compared;
    if(compared && !dirty)++totals.compared;
    if(compared && detail && detail->trial) {
        ++totals.trial_compared;if(mismatch)++totals.trial_mismatch;
        if(detail->trial&1)++totals.trial_uniform;
        if(detail->trial&8)++totals.trial_memo;
    }
    if(info && info->cells && info->cells->shadowed) {
        const SearchCells &c=*info->cells;
        ++totals.drift_sampled;
        if(c.drift_cells) {
            ++totals.drift_searches;totals.drift_cells+=c.drift_cells;
            if(totals.drift_lines<16) {
                ++totals.drift_lines;
                log_event("path_fast_drift",info->start|info->goal<<16,c.drift_cell|c.drift_bits<<16,static_cast<unsigned>(c.drift_old));
                log_event("path_fast_drift2",static_cast<unsigned>(c.drift_new),(info->flags&0xFF)|(info->unit?0x100u:0u),c.drift_cells);
            }
        }
    }
    if(mismatch && dirty)++totals.multi;
    if(mismatch && !dirty) {
        ++totals.mismatches;
        if(totals.lines<64 && detail) {
            ++totals.lines;log_event("path_fast_mismatch",static_cast<unsigned>(call),detail->difference.original_length,detail->difference.new_length);
        }
    }
    if(mismatch && detail && totals.details<16) {
        ++totals.details;
        log_event("path_fast_mm_key",detail->key,detail->trial,static_cast<unsigned>(call));
        path_fast_core::mismatch_detail(call,detail->start,detail->goal,detail->flags,detail->ctx10,detail->ctx28,detail->ctx2c,
            detail->valid,detail->force,detail->original,detail->actual,buffer,*storage,detail->difference,
            [](const char *name,auto a,auto b,auto c) {
                log_event(name,static_cast<unsigned>(a),static_cast<unsigned>(b),static_cast<unsigned>(c));
            },[](unsigned id,unsigned direction) {
                // Guarded 2A7720 is pure integer geometry; no terrain/aux callbacks for diagnostics.
                return fn<unsigned(__fastcall *)(unsigned,unsigned)>(GA(GA_2A9910))(id,direction);
            });
    }
    ReleaseSRWLockExclusive(&day_lock);
}
#endif
// local25 neighbour table (see Native::neighbour). Filled once on the first search by the original 2A9910; searches on
// other threads keep calling the original until the fill is complete and published.
static unsigned neighbour_table[path_fast_core::cells*6];
static volatile LONG neighbour_ready=0,neighbour_filling=0;
static void neighbour_fill() {
    if(neighbour_ready || InterlockedCompareExchange(&neighbour_filling,1,0)!=0)return;
    auto next=fn<unsigned(__fastcall *)(unsigned,unsigned)>(GA(GA_2A9910));
    for(unsigned id=0;id<path_fast_core::cells;++id)
        for(unsigned d=1;d<=6;++d)neighbour_table[id*6+d-1]=next(id,d);
    InterlockedExchange(&neighbour_ready,1);
}

// 2026-12-08 path_alt (user: "우리 이동비용 길찾기 게임렉제거 모드에 통합되는거지? 그걸로 실게임 해본다음에 엔진도 같은 바탕에서",
// coordinator relay: computer forces only, switch code default off / installer on). [performance] path_alt, child of path_fast.
// Computer-force searches with terrain costs (flags & 5) take h = max(original, factor x landmark bound of d(v->start)), the
// bound from path_core.h on per-cell costs R = BF1B0 of the cell's terrain kind (2B0A20's base term; 0 = never entered:
// 험산·절벽·급류·불가). The true step is >= R: 2B0A20 adds the fire term, allowed() adds poison/danger, refusals only lengthen.
// 187880 divides the step by the unit's mobility for the terrain kind when flags & 1 and a unit is set, so there the factor is
// min over kinds of trunc(R/m)/R (m from 2B2550 through movement(), as the heuristic's own CALL); otherwise the factor is 1.
// Routes may differ from the original (accepted by the user). The player force and its delegated corps keep the original.
// Tables: two slots, rebuilt when the cost hash changes (checked on a new game day and every 512th eligible search, so a
// loaded save on the same day is noticed too); a slot is rebuilt only while no search holds it (readers).
struct AltSlot {path_core::Landmarks lm;std::vector<std::uint32_t> cost;std::uint32_t kinds=0,kind_cost[0x1F]={};volatile LONG readers=0;};
static AltSlot alt_slots[2];
static bool alt_enabled,city_ring_enabled;
static volatile LONG alt_active=-1,alt_building=0,alt_day=-1,alt_tick=0;
static void alt_costs(std::vector<std::uint32_t> &cost,std::uint32_t *kind_cost,std::uint32_t &kind_mask) {
    Obj root=world();
    const auto bf=fn<int(__fastcall *)(Obj)>(GA(GA_BF1B0));
    for(unsigned k=0;k<0x1F;++k) {Obj type=root?pointer(root,0x73860+k*8):nullptr;const int c=type?bf(type):0;kind_cost[k]=c>0?static_cast<std::uint32_t>(c):0;}
    cost.assign(path_fast_core::cells,0);kind_mask=0;
    if(!root)return;
    for(unsigned id=0;id<path_fast_core::cells;++id) {
        Obj cell=pointer(root,0xE270+id*8);if(!cell)continue;
        const unsigned k=cell[0x10]<0x1F?cell[0x10]:0;
        cost[id]=kind_cost[k];if(cost[id])kind_mask|=1u<<k;
    }
}
static void alt_refresh() {
    if(!neighbour_ready)return;
    const LONG day=game_day();
    const LONG tick=InterlockedIncrement(&alt_tick);
    if(alt_active>=0 && day==alt_day && (tick&511))return;
    if(InterlockedCompareExchange(&alt_building,1,0)!=0)return;
    InterlockedExchange(&alt_day,day);
    try {
        std::vector<std::uint32_t> cost;std::uint32_t kind_cost[0x1F];std::uint32_t kind_mask=0;
        alt_costs(cost,kind_cost,kind_mask);
        const std::uint64_t hash=path_core::hash_costs(cost.data(),path_fast_core::cells);
        const LONG a=alt_active;
        if(a<0 || alt_slots[a].lm.hash!=hash) {
            const LONG b=a<0?0:1-a;
            AltSlot &slot=alt_slots[b];
            if(!slot.readers) {
#ifndef NO_RUNTIME_LOG
                const LONGLONG t0=ticks();
#endif
                slot.cost.swap(cost);slot.kinds=kind_mask;memcpy(slot.kind_cost,kind_cost,sizeof(kind_cost));
                if(slot.lm.build(slot.cost.data(),neighbour_table,path_fast_core::cells,8)) {
                    InterlockedExchange(&alt_active,b);
#ifndef NO_RUNTIME_LOG
                    log_event("path_alt_built",static_cast<unsigned>(b)|(slot.lm.count<<8),microseconds(ticks()-t0),static_cast<unsigned>(hash));
#endif
                }
            }
        }
    } catch(...) {}
    InterlockedExchange(&alt_building,0);
}
static LONG alt_acquire() {
    for(;;) {
        const LONG a=alt_active;if(a<0)return -1;
        InterlockedIncrement(&alt_slots[a].readers);
        if(alt_active==a)return a;
        InterlockedDecrement(&alt_slots[a].readers);
    }
}
static void alt_release(LONG slot) {if(slot>=0)InterlockedDecrement(&alt_slots[slot].readers);}
struct AltFactor {Obj army=nullptr,a0=nullptr,a8=nullptr;int day=-1;LONG slot=-1;double k=0;};
static thread_local AltFactor alt_factors[4];
static thread_local unsigned alt_factor_next;
struct Native {
    Obj ctx,army=nullptr,a0=nullptr,a8=nullptr;
    unsigned start=0,goal=0,flags=0,local_b0=0,c4=0,c8=1;
    int force=0,valid=0;
    float scale=1.0f;
    bool focus=false,bad=false;int boost=0;   // local71 cost-only heuristic (see focus_caller)
    Memo *seen=nullptr;unsigned seen_generation=0,last_id=0;bool hit=false;   // local72 per-search cell memo
    bool terms=false;unsigned long long c_allow=0,c_b410=0,c_terrain=0,c_extra=0,c_adjust=0,c_heur=0;   // hl1209-3 term_flush
    unsigned visits=0,hits=0;   // local265 diagnostics: neighbour cells reached / answered from the memo
    bool began=false;           // local266 diagnostics: prepare() accepted the search and begin() ran
    bool bounded=false;int limit=0;   // local72: 1861E0 rules (no key list / +0x28 / +0x2C checks) and its cost limit
    // 2026-12-08 (local435 run: 원작 C7E50 searches with 996 blocked cells visited 204,710 cells, 683 ms both in the mod and in the
    // original 184D60, because every cell scanned the whole blocked list): the key list is read once per search into a sorted
    // copy; a cell is then refused by binary search. Same answer (the same cells refused), the list is not changed during a search.
    // the sorted copy of one blocked list lives in a thread_local vector (blocked_store), not here: path_body builds Native
    // inside __try, which allows no object with a destructor (C2712). blocked_key starts unset in every Native, so each
    // search reads the lists again.
    unsigned blocked_key=~0u;
    // path_alt (see AltSlot): the slot this search holds (released in cleanup) and its factor; raw members only (__try).
    bool alt_allowed=alt_enabled;
    bool ring=false;   // path_city_ring (see path_core::city_ring_refused): fixed per search in prepare()
    const AltSlot *alt=nullptr;LONG alt_slot=-1;double alt_k=0;
    static std::vector<Obj> &blocked_store() {static thread_local std::vector<Obj> cells;return cells;}
    bool over(std::int32_t g) const {return bounded && g>limit;}
    // local268 trial (see trial_enabled; path_fast.h uniform / probe_after)
    bool trial=trial_enabled,no_uniform=false,broken=false;
    unsigned probe_count=0,probe_region=0;
    long long setup_ticks=0;   // diagnostics: prepare() + begin()
    bool uniform() const {return trial && !no_uniform && (flags&0xC) && !(flags&5);}
    void uniform_failed() {broken=true;}
    unsigned probe_after() const {
        const bool unit=pointer(ctx,0)!=nullptr;
        if(unit && !uniform())return 1u;   // local332/333: shut-in start probe, always on (see probe_cap)
        if(!trial)return 0;
        return uniform() && unit?1024u:4096u;   // local266: 0x0108 failures were all shut in (461/461)
    }
    // local332 (user 2026-11-24 "전략중이 좀 느린데" -> proposal -> "진행해"): local328 run, kind 0x101 (unit, flags 1): 291 of
    // 4,981 failures took almost all of the 10.1 s spent on failures (~35 ms each), and every one of them had a start region
    // of 1 cell (all six neighbours refused). The search grows from the goal, so it scanned the whole reachable map first.
    // Unit searches other than the uniform ones now probe at the first pop with cap 2: a shut-in start (region 1 or 2) ends
    // as "no route" at once, any other start stops the probe after its first allowed neighbours. Same allowed() answers as
    // the search (closed_region), so the answer is equal by construction. local332 was a trial (path_fast_verify=2 run:
    // 37 shut-in starts ended at once, failed-search time ~1/4; 2 mismatches in 9,707 compared, both with the start open,
    // same length, the known unit-search race pattern of MOD_DEV_LESSONS I). local333 (user 2026-11-25 "상시 적용해"):
    // always on, also without path_fast_verify.
    unsigned probe_cap() const {return pointer(ctx,0)!=nullptr && !uniform()?2u:path_fast_core::probe_cap;}
    void probed(unsigned region) {++probe_count;if(region)probe_region=region;}
#ifndef NO_RUNTIME_LOG
    Shadow *shadow=nullptr;unsigned shadow_generation=0;bool shadow_store=false,shadow_compare=false;
    unsigned drift_cells=0,drift_bits=0,drift_cell=0;std::int32_t drift_old=0,drift_new=0;
    void drift(unsigned id,unsigned bits,std::int32_t before,std::int32_t now) {
        if(!drift_cells++) {drift_cell=id;drift_old=before;drift_new=now;}
        drift_bits|=bits;
    }
    void shadow_allowed(unsigned id,bool ok,std::int32_t cost) {
        if(shadow->stamp[id]!=shadow_generation) {
            shadow->stamp[id]=shadow_generation;shadow->state[id]=ok?1:0;shadow->cost[id]=cost;shadow_store=ok;return;
        }
        if(((shadow->state[id]&1)!=0)!=ok)drift(id,1,shadow->state[id]&1,ok?1:0);
        else if(ok && shadow->cost[id]!=cost)drift(id,2,shadow->cost[id],cost);
        shadow_compare=ok && (shadow->state[id]&2);
    }
    void shadow_adjust(unsigned id,std::int32_t out) {
        if(shadow_store) {shadow->out[id]=out;shadow->state[id]|=2;}
        else if(shadow_compare && shadow->out[id]!=out)drift(id,4,shadow->out[id],out);
        shadow_store=shadow_compare=false;
    }
#endif
    Obj aux[2]={};
    // local25b: the native callbacks of the per-cell loop, resolved once per search instead of per call (same targets).
    Obj world_root=nullptr;
    int (__fastcall *f_18B410)(Obj,Obj,int,unsigned,unsigned,const unsigned *,int)=nullptr;
    int (__fastcall *f_2CC630)(int,unsigned)=nullptr;
    Obj (__fastcall *f_2315A0)(Obj)=nullptr;
    Unary f_331780=nullptr,f_233FF0=nullptr,f_234570=nullptr;
    Obj (__fastcall *f_EDF0)(Obj)=nullptr;
    int (__fastcall *f_2C8C00)(unsigned,int)=nullptr;
    int (__fastcall *f_2C8D00)(unsigned)=nullptr;
    int (__fastcall *f_188D50)(Obj,Obj)=nullptr;
    int (__fastcall *f_187880)(int,unsigned,Obj,Obj,Obj,Obj,Obj *)=nullptr;
    int (__fastcall *f_2ACB80)(unsigned,unsigned)=nullptr;
    int (__fastcall *f_2B0A20)(Obj,int,unsigned)=nullptr;
    explicit Native(Obj context):ctx(context) {
        world_root=world();
        f_18B410=fn<decltype(f_18B410)>(GA(GA_18B410));f_2CC630=fn<decltype(f_2CC630)>(GA(GA_2CC630));
        f_2315A0=fn<decltype(f_2315A0)>(GA(GA_2315A0));f_331780=fn<Unary>(GA(GA_331780));
        f_233FF0=fn<Unary>(GA(GA_233FF0));f_234570=fn<Unary>(GA(GA_234570));f_EDF0=fn<decltype(f_EDF0)>(GA(GA_EDF0));
        f_2C8C00=fn<decltype(f_2C8C00)>(GA(GA_2C8C00));f_2C8D00=fn<decltype(f_2C8D00)>(GA(GA_2C8D00));
        f_188D50=fn<decltype(f_188D50)>(GA(GA_188D50));f_187880=fn<decltype(f_187880)>(GA(GA_187880));
        f_2ACB80=fn<decltype(f_2ACB80)>(GA(GA_2ACB80));f_2B0A20=fn<decltype(f_2B0A20)>(GA(GA_2B0A20));
    }
    bool prepare(Node *nodes,unsigned from,unsigned to,unsigned bits) {
#ifndef NO_RUNTIME_LOG
        const LONGLONG t0=diagnostic_logging?ticks():0;
        struct Setup {Native &n;LONGLONG t0;~Setup() {if(t0)n.setup_ticks+=ticks()-t0;}} setup{*this,t0};
#endif
        start=from;goal=to;flags=bits;
        // local267: searches without a unit; local268 trial: also unit searches without flag-1 terms (see the Memo comment)
        if(memo && (!pointer(ctx,0) || (trial && (flags&0xC) && !(flags&0x11)))) {
            seen=memo;
            if(!++seen->generation) {memset(seen->stamp,0,sizeof(seen->stamp));seen->generation=1;}
            seen_generation=seen->generation;
#ifndef NO_RUNTIME_LOG
            shadow=nullptr;
#endif
        }
#ifndef NO_RUNTIME_LOG
        else if(shadow) {
            if(!++shadow->generation) {memset(shadow->stamp,0,sizeof(shadow->stamp));shadow->generation=1;}
            shadow_generation=shadow->generation;
        }
#endif
        int x,y;
        fn<void(__fastcall *)(unsigned,int *,int *)>(GA(GA_2B11B0))(start,&x,&y);
        army=pointer(ctx,0);
        valid=fn<Unary>(GA(GA_331780))(army);
        if(!valid) {
            Obj other=pointer(ctx,8);
            if(fn<Unary>(GA(GA_331780))(other)) {
                other=pointer(ctx,8); // 183BB7 reload after the validity callback
                force=(*reinterpret_cast<int(__fastcall **)(Obj)>(*reinterpret_cast<Obj *>(other)+0x60))(other);
            }
        } else {
            force=fn<Unary>(GA(GA_22E690))(pointer(ctx,0));
            army=pointer(ctx,0); // 183ACC reload, preserving callback side effects
            local_b0=army[0x10]==2;
            const unsigned first=army[0x1B],second=army[0x1C];
            a0=pointer(world(),0x77428+(first<0x15?first:0)*8);
            a8=pointer(world(),0x77428+(second<0x15?second:0)*8);
            if((force!=0x33 && static_cast<unsigned>(force)-0x2E>4) || fn<Unary>(GA(GA_2340D0))(army)) {
                army=pointer(ctx,0); // 183B42
                const unsigned officer=word(army,0x12);
                Obj person=pointer(world(),officer<0x1771?0x158+officer*8:0x73A50);
                const unsigned county=word(army,0x2A);
                Obj region=fn<Obj(__fastcall *)(Obj,unsigned)>(GA(GA_32E3B0))(world(),word(person,0xE2));
                c4=county==static_cast<unsigned>(fn<Unary>(GA(GA_22F190))(region));
            }
            if(fn<int(__fastcall *)(Obj,int)>(GA(GA_2C5B00))(pointer(ctx,0),0x66))c8=0;
        }
        if(dword(ctx,0x10))local_b0=1;
        ring=city_ring_enabled && valid && pointer(ctx,0) && !(flags&0xC);
        Node *root=nullptr;
        return fn<int(__fastcall *)(unsigned,int,unsigned,unsigned,const unsigned *,int,Node *,Node **)>(GA(GA_18C330))
            (flags,force,local_b0,start,&goal,1,nodes,&root)!=0;
    }
    void begin() {
#ifndef NO_RUNTIME_LOG
        const LONGLONG t0=diagnostic_logging?ticks():0;
        struct Setup {Native &n;LONGLONG t0;~Setup() {if(t0)n.setup_ticks+=ticks()-t0;}} setup{*this,t0};
#endif
        began=true;
        aux[0]=fn<Obj(__fastcall *)(Obj *)>(GA(GA_18F0D0))(aux);
        if(alt_allowed && (flags&5))alt_begin();
        const int base=fn<Unary>(GA(GA_BF1B0))(pointer(world(),0x73870));
        const __m128 numerator=_mm_cvtepi32_ps(_mm_cvtsi32_si128(base));
        __m128 denominator=numerator;
        if((flags&5) && pointer(ctx,0)) {
            alignas(16) unsigned char object[32];
            fn<Obj(__fastcall *)(Obj)>(GA(GA_222C60))(object);
            fn<void(__fastcall *)(Obj,int)>(GA(GA_2F1930))(object,2);
            army=pointer(ctx,0); // 183C8A reload after constructor/setter callbacks
            const unsigned id=army[0x1B];
            Obj terrain_type=pointer(world(),0x77428+(id<0x15?id:0)*8);
            const float speed=movement(army,terrain_type,0,0,object);
            // COMISS numerator,speed; CMOVBE selects numerator (including NaN).
            if(!_mm_comile_ss(numerator,_mm_set_ss(speed)))denominator=_mm_set_ss(speed);
            fn<void(__fastcall *)(Obj)>(GA(GA_2239F0))(object);
        }
        scale=_mm_cvtss_f32(_mm_div_ss(numerator,denominator));
        if(focus && flags==1 && !pointer(ctx,0) && !dword(ctx,0x10) && !dword(ctx,0x28) && !dword(ctx,0x2C)) {
            // Cheapest positive cost 2B0A20 can return (its marker term only adds): BF1B0 over the terrain-kind table.
            for(unsigned kind=0;kind<0x1F;++kind) {
                Obj type=pointer(world(),0x73860+kind*8);if(!type)continue;
                const int low=fn<Unary>(GA(GA_BF1B0))(type);
                if(low>0 && (!boost || low<boost))boost=low;
            }
        }
    }
    // local25: 2A9910 is pure integer geometry (cell, direction -> cell or BD10). Its answers for every cell and the six
    // directions are read once from the original function itself and then served from this table (same values).
    unsigned neighbour(unsigned id,unsigned direction) {
        if(id<path_fast_core::cells && direction>=1 && direction<=6 && neighbour_ready)return neighbour_table[id*6+direction-1];
        return fn<unsigned(__fastcall *)(unsigned,unsigned)>(GA(GA_2A9910))(id,direction);
    }
    Obj tile(unsigned id) {
        last_id=id;hit=seen && id<path_fast_core::cells && id!=start && seen->stamp[id]==seen_generation;
#ifndef NO_RUNTIME_LOG
        ++visits;hits+=hit?1u:0u;
        shadow_store=shadow_compare=false;
#endif
        return pointer(world_root,0xE270+(id<path_fast_core::cells?id:0)*8);
    }
    int terrain(Obj cell) {
        if(hit)return 0;
#ifndef NO_RUNTIME_LOG
        if(terms) {const unsigned long long t0=__rdtsc();const int out=f_2B0A20(cell,force,c8);c_terrain+=__rdtsc()-t0;return out;}
#endif
        return f_2B0A20(cell,force,c8);
    }
    bool allowed(unsigned id,Obj cell,std::int32_t &cost) {
        if(hit) {
            if(seen->value[id]==memo_blocked)return false;
            cost=seen->value[id];return true;
        }
#ifndef NO_RUNTIME_LOG
        const unsigned long long allow_t0=terms?__rdtsc():0;
        const bool ok=allowed_raw(id,cell,cost);
        if(terms)c_allow+=__rdtsc()-allow_t0;
#else
        const bool ok=allowed_raw(id,cell,cost);
#endif
        if(!ok && seen && id<path_fast_core::cells) {seen->stamp[id]=seen_generation;seen->value[id]=memo_blocked;}
#ifndef NO_RUNTIME_LOG
        if(shadow && id<path_fast_core::cells)shadow_allowed(id,ok,cost);
#endif
        return ok;
    }
    bool allowed_raw(unsigned id,Obj cell,std::int32_t &cost) {
        if(!(flags&0xC)) {
#ifndef NO_RUNTIME_LOG
            const unsigned long long b410_t0=terms?__rdtsc():0;
            const bool pass=f_18B410(pointer(ctx,0),cell,force,flags&0x40,c4,&goal,1)!=0;
            if(terms)c_b410+=__rdtsc()-b410_t0;
            if(!pass)return false;
#else
            if(!f_18B410(pointer(ctx,0),cell,force,flags&0x40,c4,&goal,1))return false;
#endif
            if(ring && cell[0x10]==0x10 && city_ring(id,cell))return false;
            if(bounded) {
                // 1861E0: no key list, +0x28 or +0x2C checks; its local_b0 rule is never reached (bounded_cost requires 0).
            } else {
            if(local_b0 && f_2CC630(force,cell[0x14]))return false;
            Obj key=pointer(ctx,0x20);
            const unsigned id_key=key?dword(key,0):0x14000;
            Obj lists=pointer(image,GA(GA_27D4140));
            if(lists && id_key<dword(image,GA(GA_27D4170))) {
                std::vector<Obj> &blocked_cells=blocked_store();
                if(blocked_key!=id_key) {
                    blocked_key=id_key;blocked_cells.clear();
                    for(Obj item=pointer(lists,id_key*8);item;item=pointer(item,8))blocked_cells.push_back(pointer(item,0));
                    std::sort(blocked_cells.begin(),blocked_cells.end(),std::less<Obj>());
                }
                if(!blocked_cells.empty() && std::binary_search(blocked_cells.begin(),blocked_cells.end(),cell,std::less<Obj>()))return false;
            }
            if(dword(ctx,0x28) && word(cell,0x16))return false;
            if(dword(ctx,0x2C) && cell[0x10]==7)cost=path_fast_core::add(cost,10000);
            }
            if(!(flags&0x40)) {
                Obj building=f_2315A0(cell);
                if(f_331780(building) && !f_233FF0(building) && !f_234570(building)) {
                    Obj type=f_EDF0(building);
                    if(type[0x2C]==2 || type[0x2C]==3)return false;
                }
            }
        } else if(!f_2C8C00(id,force))return false;
        if((flags&0x10) && id!=goal && f_2C8D00(id))return false;
#ifndef NO_RUNTIME_LOG
        const unsigned long long extra_t0=terms?__rdtsc():0;
#endif
        if((flags&0x21)==1 && valid && f_2C8D00(id))
            cost=path_fast_core::add(cost,f_188D50(cell,pointer(ctx,0)));
#ifndef NO_RUNTIME_LOG
        if(terms)c_extra+=__rdtsc()-extra_t0;   // also inside c_allow (allowed times all of allowed_raw)
#endif
        return true;
    }
    // path_city_ring: the city of the cell (22C290) and its centre (22F190), then the shared rule (the search start, not the
    // unit's cell, opens a castle: 2026-12-10 hl1210-21).
    bool city_ring(unsigned id,Obj cell) {
        Obj city=fn<Obj(__fastcall *)(Obj)>(GA(GA_22C290))(cell);
        if(!f_331780(city))return false;
        const unsigned centre=static_cast<unsigned>(fn<Unary>(GA(GA_22F190))(city));
        return path_core::city_ring_refused(id,centre,goal,start);
    }
    int adjust(int cost,Obj cell) {
        if(hit)return cost;   // the kept value is already adjusted
        if(boost && cost<boost)bad=true;   // the bound would not hold: the caller repeats without it
#ifndef NO_RUNTIME_LOG
        const unsigned long long adjust_t0=terms?__rdtsc():0;
        const int out=f_187880(cost,flags,cell,pointer(ctx,0),a0,a8,aux);
        if(terms)c_adjust+=__rdtsc()-adjust_t0;
#else
        const int out=f_187880(cost,flags,cell,pointer(ctx,0),a0,a8,aux);
#endif
        if(seen && last_id<path_fast_core::cells && last_id!=start) {seen->stamp[last_id]=seen_generation;seen->value[last_id]=out;}
#ifndef NO_RUNTIME_LOG
        if(shadow && last_id<path_fast_core::cells && last_id!=start)shadow_adjust(last_id,out);
#endif
        return out;
    }
    void coordinate(unsigned) {}   // local25: 2B11B0 only writes id%220 / id/220 to its two outputs, which were unused
    // path_alt: computer forces only (computer_army in the combat unity is not in this DLL: the same tests on the force
    // prepare() resolved). The player's direct armies and delegated corps carry the player's force id.
    bool alt_computer() const {
        if(force<=0 || force>=52 || tribe_force_id(static_cast<unsigned>(force)))return false;
        const unsigned player=player_force();
        if(static_cast<unsigned>(force)==player || (player==0 && !observer_mode()))return false;
        Obj unit=pointer(ctx,0);
        if(unit) {
            if(unit[0x140])return false;
            const unsigned commander=word(unit,0x12);
            if(commander>=4033 && commander<=4100 && force<=45)return false;   // 종군 중립군 band, as computer_army
        }
        return true;
    }
    double alt_unit_factor(const AltSlot &slot,LONG index) {
        Obj unit=pointer(ctx,0);
        const int day=game_day();
        for(const AltFactor &c:alt_factors)if(c.army==unit && c.a0==a0 && c.a8==a8 && c.day==day && c.slot==index)return c.k;
        double k=1e30;
        alignas(16) unsigned char object[32];
        fn<Obj(__fastcall *)(Obj)>(GA(GA_222C60))(object);
        for(unsigned kind=1;kind<0x1F;++kind) {
            if(!(slot.kinds>>kind&1u) || !slot.kind_cost[kind])continue;
            Obj type=pointer(world_root,0x73860+kind*8);if(!type)continue;
            fn<void(__fastcall *)(Obj,int)>(GA(GA_2F1930))(object,static_cast<int>(kind));
            const float m=movement(unit,(type[0x2C]&2)?a8:a0,0,0,object);   // 187880's CALL 18793A reaches the same combat thunk
            if(!(m>0.0f)) {k=0;break;}
            const float r=static_cast<float>(slot.kind_cost[kind]);
            const int c=static_cast<int>(r/m);   // 187880: (int)((float)cost / mobility)
            const double ratio=static_cast<double>(c)/slot.kind_cost[kind];
            if(ratio<k)k=ratio;
        }
        fn<void(__fastcall *)(Obj)>(GA(GA_2239F0))(object);
        if(k>1e29)k=0;
        AltFactor &c=alt_factors[alt_factor_next++&3];
        c.army=unit;c.a0=a0;c.a8=a8;c.day=day;c.slot=index;c.k=k;
        return k;
    }
    void alt_begin() {
        Obj unit=pointer(ctx,0);
        if((unit && !valid) || !alt_computer())return;
        alt_refresh();
        const LONG index=alt_acquire();if(index<0)return;
        const AltSlot &slot=alt_slots[index];
        double k=1.0;
        if(start<path_fast_core::cells && slot.cost[start] && unit && (flags&1))k=alt_unit_factor(slot,index);
        if(start>=path_fast_core::cells || !slot.cost[start] || !(k>0.0)) {alt_release(index);return;}
        alt=&slot;alt_slot=index;alt_k=k;
    }
    int heuristic(unsigned id) {
#ifndef NO_RUNTIME_LOG
        if(terms) {const unsigned long long t0=__rdtsc();const int h=heuristic_raw(id);c_heur+=__rdtsc()-t0;return h;}
#endif
        return heuristic_raw(id);
    }
    int heuristic_raw(unsigned id) {
        const int distance=f_2ACB80(id,start);
        int h=boost?distance*boost:_mm_cvttss_si32(_mm_mul_ss(_mm_cvtepi32_ps(_mm_cvtsi32_si128(distance)),_mm_set_ss(scale)));
        if(alt) {
            const std::uint32_t lower=alt->lm.bound(id,start);
            if(lower) {
                const double a=lower*alt_k;
                if(a>h && a<2.0e9)h=static_cast<int>(a);
            }
        }
        return h;
    }
    void success() {*reinterpret_cast<unsigned *>(image+debug_rva)=0;}
    void cleanup() {
        Obj root=aux[0],item=pointer(root,8);
        while(!item[0x19]) {
            fn<void(__fastcall *)(Obj *,Obj)>(GA(GA_33FA10))(aux,pointer(item,0x10));
            Obj next=pointer(item,0);
            fn<void(__fastcall *)(Obj)>(GA(GA_3F9170))(item);item=next;
        }
        root=aux[0];*reinterpret_cast<Obj *>(root+8)=root;
        *reinterpret_cast<Obj *>(root)=root;*reinterpret_cast<Obj *>(root+0x10)=root;aux[1]=nullptr;
        fn<void(__fastcall *)(Obj,int,unsigned)>(GA(GA_4EA20))(root,1,0x30);
        if(alt_slot>=0) {alt_release(alt_slot);alt_slot=-1;alt=nullptr;}
    }
};
static int slot_of(const Node *buffer) {
    for(unsigned slot=0;slot<3;++slot)
        if(reinterpret_cast<const unsigned char *>(buffer)==image+GA(GA_1BBAB50)+slot*path_fast_core::node_bytes)return static_cast<int>(slot);
    return -1;
}
static bool known_slot(const Node *buffer) {return slot_of(buffer)>=0;}
static bool acquire_storage(const Node *buffer) {
    const int slot=slot_of(buffer);
    if(slot<0) {storage=nullptr;return false;}   // unknown buffer: no lock guarantee, use the original
    path_fast_core::Storage *s=slot_storage[slot];
    if(!s) {
        try {s=new path_fast_core::Storage;}catch(...) {storage=nullptr;return false;}
        auto *previous=static_cast<path_fast_core::Storage *>(InterlockedCompareExchangePointer(
            reinterpret_cast<PVOID volatile *>(&slot_storage[slot]),s,nullptr));
        if(previous) {delete s;s=previous;}
    }
    storage=s;
    Memo *m=slot_memo[slot];
    if(!m && memo_enabled) {
        try {m=new Memo;}catch(...) {m=nullptr;}
        if(m) {
            auto *previous=static_cast<Memo *>(InterlockedCompareExchangePointer(reinterpret_cast<PVOID volatile *>(&slot_memo[slot]),m,nullptr));
            if(previous) {delete m;m=previous;}
        }
    }
    memo=memo_enabled?m:nullptr;
#ifndef NO_RUNTIME_LOG
    shadow_slot=nullptr;
    if(trial_enabled && diagnostic_logging) {
        Shadow *h=slot_shadow[slot];
        if(!h) {
            try {h=new Shadow;}catch(...) {h=nullptr;}
            if(h) {
                auto *previous=static_cast<Shadow *>(InterlockedCompareExchangePointer(reinterpret_cast<PVOID volatile *>(&slot_shadow[slot]),h,nullptr));
                if(previous) {delete h;h=previous;}
            }
        }
        shadow_slot=h;
    }
#endif
    return true;
}
static Node *delegate(Obj ctx,unsigned start,const int *goals,int count,Node *buffer,int clear_bytes,unsigned flags) {
    // The only direct caller supplies these static slots. Unknown buffers retain
    // the native clear_bytes contract; never assume an arbitrary pointer owns 1.9MB.
    path_fast_core::clear_delegate(buffer,known_slot(buffer),skip_clear!=0);
    return original(ctx,start,goals,count,buffer,clear_bytes,flags);
}
inline void SearchCells::add(const Native &n) {
        visits+=n.visits;hits+=n.hits;probes+=n.probe_count;setup_ticks+=n.setup_ticks;began=n.began;broken=broken || n.broken;
        if(n.probe_region) {region=n.probe_region;probe_closed=true;}
#ifndef NO_RUNTIME_LOG
        if(n.shadow) {shadowed=true;drift_cells+=n.drift_cells;drift_bits|=n.drift_bits;
            if(n.drift_cells && !drift_cell) {drift_cell=n.drift_cell;drift_old=n.drift_old;drift_new=n.drift_new;}}
#endif
}
#ifndef NO_RUNTIME_LOG
// local266 diagnostics (user 2026-11-19): a search without a route spreads over everything reachable from the goal (about
// 20 ms for a whole-map failure, local265 path_fast_slow). Is the start shut in? After such a search the cells reachable from
// the start through allowed cells are counted, up to kStartRegionCap, with the same per-cell answers (mostly from the memo).
// The route exists exactly when start and goal share that region (the goal is never tested, the start is exempt), so a
// region closed within the cap means the search could have answered "no route" after that many cells. 0 = not measured,
// kStartRegionCap + 1 = still open at the cap. Time and LastError are kept out of the search's own figures.
// local268: the count is path_fast_core::closed_region (slot storage, no 48 KB vector per call); a search the probe already
// ended keeps the probe's answer.
static void measure_region(SearchCells *cells,Native &n,unsigned start,unsigned goal) {
    if(!cells || !diagnostic_logging || cells->probe_closed || !n.began || start>=path_fast_core::cells)return;
    const DWORD error=GetLastError();const LONGLONG t0=ticks();
    const unsigned region=path_fast_core::closed_region(*storage,start,goal,n.flags,n,kStartRegionCap);
    cells->region=region?region:kStartRegionCap+1;
    cells->region_ticks=ticks()-t0;SetLastError(error);
}
#endif
static Node *run_search(Obj ctx,unsigned start,unsigned goal,unsigned flags,Node *buffer,SearchCells *cells=nullptr,bool shadowed=false) {
#ifndef NO_RUNTIME_LOG
    if(focus_now && focus_check) {
        Native quick(ctx);quick.focus=true;
        const LONGLONG t0=ticks();
        Node *fast_result=path_fast_core::search(*storage,start,goal,flags,quick);
        const int quick_g=fast_result?fast_result->g:-1;
        const LONGLONG t1=ticks();
        Native plain(ctx);
        Node *result=path_fast_core::search(*storage,start,goal,flags,plain);
        const LONGLONG t2=ticks();
        const int plain_g=result?result->g:-1;
        if(cells) {cells->add(quick);cells->add(plain);}
        AcquireSRWLockExclusive(&day_lock);
        ++focus_calls;focus_ticks+=t1-t0;focus_plain_ticks+=t2-t1;
        if(quick.bad)++focus_bad;
        else if(quick_g!=plain_g && ++focus_mismatch<=16) {
            log_event("path_focus_mismatch",start,goal,static_cast<unsigned>(quick_g));
            log_event("path_focus_mismatch2",static_cast<unsigned>(plain_g),static_cast<unsigned>(quick.boost),0);
        }
        ReleaseSRWLockExclusive(&day_lock);
        return path_fast_core::materialize(buffer,result);
    }
#endif
#ifdef RUNTIME_COST_PROFILE
    // local322 ledger split: searches with a unit (ctx+0 set) or a bare cost lookup, re-filed as no-route when nothing is found
    // (a failed search spreads over everything reachable, local265 about 20 ms for a whole map).
    static const costprofile::Key k_unit("path_fast:unit_found"),k_unit_none("path_fast:unit_none"),
                                  k_cell("path_fast:cell_found"),k_cell_none("path_fast:cell_none");
    const bool with_unit=pointer(ctx,0)!=nullptr;
    costprofile::Scope search_scope(with_unit?k_unit:k_cell);
#endif
#ifndef NO_RUNTIME_LOG
    // path_alt check (see alt_flush): the same search without the landmark bound first; the kept answer is the second one.
    int alt_plain_g=-2;LONGLONG alt_plain_ticks=0,alt_t0=0;unsigned alt_plain_visits=0;
    if(alt_enabled && diagnostic_logging && (flags&5) && (InterlockedIncrement(&alt_sample)&63)==0) {
        Native plain(ctx);plain.focus=focus_now;plain.alt_allowed=false;
        const LONGLONG t0=ticks();
        Node *found=path_fast_core::search(*storage,start,goal,flags,plain);
        if(!plain.bad && !plain.broken) {alt_plain_g=found?found->g:-1;alt_plain_ticks=ticks()-t0;alt_plain_visits=plain.visits;}
        alt_t0=ticks();
    }
#endif
    Native native(ctx);native.focus=focus_now;
#ifndef NO_RUNTIME_LOG
    native.terms=diagnostic_logging && (InterlockedIncrement(&term_sample)&15)==3;
    if(shadowed)native.shadow=shadow_slot;
#else
    (void)shadowed;
#endif
    Node *result=path_fast_core::search(*storage,start,goal,flags,native);
#ifndef NO_RUNTIME_LOG
    if(alt_plain_g!=-2 && native.began && !native.bad && !native.broken && native.alt_k>0) {
        const LONGLONG fast_ticks=ticks()-alt_t0;const int fast_g=result?result->g:-1;
        AcquireSRWLockExclusive(&day_lock);
        ++alt_samples;alt_plain_total+=alt_plain_ticks;alt_fast_total+=fast_ticks;
        alt_plain_cells+=alt_plain_visits;alt_fast_cells+=native.visits;
        if((fast_g<0)!=(alt_plain_g<0))++alt_found_diff;
        else if(fast_g>alt_plain_g) {
            ++alt_worse;
            const unsigned excess=alt_plain_g>0?static_cast<unsigned>((static_cast<long long>(fast_g)-alt_plain_g)*1000/alt_plain_g):999;
            if(excess>alt_excess)alt_excess=excess>0xFFFF?0xFFFF:excess;
            if(alt_worse<=8)log_event("path_alt_worse",start|(goal<<16),static_cast<unsigned>(alt_plain_g),static_cast<unsigned>(fast_g)|((flags&0xFF)<<24));
        } else if(fast_g<alt_plain_g)++alt_better;
        ReleaseSRWLockExclusive(&day_lock);
    }
#endif
#ifndef NO_RUNTIME_LOG
    if(native.terms && native.began) {
        AcquireSRWLockExclusive(&day_lock);
        TermSum &t=term_sums[pointer(ctx,0)?0:1];
        ++t.searches;t.cells+=native.visits;t.allow+=native.c_allow;t.b410+=native.c_b410;t.terrain+=native.c_terrain;
        t.extra+=native.c_extra;t.adjust+=native.c_adjust;t.heur+=native.c_heur;
        ReleaseSRWLockExclusive(&day_lock);
    }
#endif
    if(cells)cells->add(native);
    if(native.bad || native.broken) {
        // local71 bound broken, or local268 a uniform search met a step other than 10000: repeat the ordinary way
        Native plain(ctx);plain.no_uniform=true;result=path_fast_core::search(*storage,start,goal,flags,plain);
        if(cells)cells->add(plain);
#ifndef NO_RUNTIME_LOG
        if(!result)measure_region(cells,plain,start,goal);
#endif
    }
#ifndef NO_RUNTIME_LOG
    else if(!result)measure_region(cells,native,start,goal);
#endif
#ifdef RUNTIME_COST_PROFILE
    if(!result)search_scope.retarget(with_unit?k_unit_none:k_cell_none);
#endif
    return path_fast_core::materialize(buffer,result);
}
// cost ledger (2026-11-24): the original search the fast path hands back to (a helper: path_body uses __try).
static Node *delegate_timed(Obj ctx,unsigned start,const int *goals,int count,Node *buffer,int clear_bytes,unsigned flags) {
    COST_ORIG("path_fast:original");
    Node *output=delegate(ctx,start,goals,count,buffer,clear_bytes,flags);
    const DWORD error=GetLastError();SetLastError(error);return output;
}
// local327 turn reuse (user 2026-11-24 "CF840 재사용", "새 스위치 없이": follows [performance] path_fast). The per-turn base
// evaluation CF840 (only caller B6CF0, CALL B6D08; frame update job at turn start) estimates each base's income several times
// (231740 from CF92D/CF950/CF9CC/CF9DE) and each estimate asks 2B1F00 -> 185710 for the same unit route (flags 4, a unit).
// local326 duplicate run: up to 81% of those searches had an earlier one with the same inputs that turn, never another
// result. While CF840 runs, on its thread only, a flags-4 unit search keeps its chain under its full input key (start, goal,
// flags and the context fields the search reads; dup_note's key, compared in full) and an equal later request gets the kept
// chain written back as the search writes it (replay_chain == materialize). Everything is dropped when CF840 returns.
// [diagnostics] path_fast_verify != 0 searches anyway on every reuse, returns the search and counts disagreements.
// One CALL-site link (E8 -> relay) for both the cost-limit queries and turn_reuse: a single primitive call site (feature_deps D6).
static bool prepare_call(CallLink &l,unsigned site,Obj relay) {return call_prepare(l,site,relay);}
namespace turn_reuse {
static bool season_on;   // compat1210: SAN14_SeasonRules.dll present (set by install)
struct Key {unsigned start,goal,flags,c10,c28,c2c;Obj unit,c8,c20;
    bool operator==(const Key &o) const {return start==o.start && goal==o.goal && flags==o.flags && c10==o.c10 && c28==o.c28 &&
        c2c==o.c2c && unit==o.unit && c8==o.c8 && c20==o.c20;}};
struct Entry {Key key;std::vector<path_fast_core::Saved> chain;};
static std::unordered_map<std::uint64_t,Entry> kept;   // only touched by the owner thread while it runs CF840
static volatile LONG owner;
static bool enabled;
static CallLink link;
static unsigned hits,stores,compared,mismatch;
static Key key_of(Obj ctx,unsigned start,unsigned goal,unsigned flags) {
    return Key{start,goal,flags,dword(ctx,0x10),dword(ctx,0x28),dword(ctx,0x2C),pointer(ctx,0),pointer(ctx,8),pointer(ctx,0x20)};
}
static std::uint64_t hash_of(const Key &k) {
    std::uint64_t h=0xcbf29ce484222325ull;
    for(std::uint64_t v:{static_cast<std::uint64_t>(k.start),static_cast<std::uint64_t>(k.goal),static_cast<std::uint64_t>(k.flags),
            reinterpret_cast<std::uint64_t>(k.unit),reinterpret_cast<std::uint64_t>(k.c8),static_cast<std::uint64_t>(k.c10),
            reinterpret_cast<std::uint64_t>(k.c20),static_cast<std::uint64_t>(k.c28),static_cast<std::uint64_t>(k.c2c)})h=(h^v)*0x100000001b3ull;
    return h;
}
// compat1210 (user 2026-12-10, only when detected): 계절 맵 changes step costs through its own hooks; a kept chain is reused only
// while its SeasonRules_RouteCostGen is even and the same as when CF840 began, else everything kept is dropped.
static int season_gen_at_start;
static bool season_same() {
    const volatile int *g=season_on?compat_gallery::season_cost_gen():nullptr;
    if(!g)return true;
    const int now=*g;
    return !(now&1) && now==season_gen_at_start;
}
static bool wanted(Obj ctx,unsigned flags) {
    return enabled && flags==4 && pointer(ctx,0) && static_cast<DWORD>(owner)==GetCurrentThreadId();
}
static bool verifying() {
#ifndef NO_RUNTIME_LOG
    return verify!=0;
#else
    return false;
#endif
}
static Entry *find(Obj ctx,unsigned start,unsigned goal,unsigned flags) {
    if(!season_same()) {kept.clear();return nullptr;}   // compat1210
    const Key k=key_of(ctx,start,goal,flags);
    auto it=kept.find(hash_of(k));
    return it!=kept.end() && it->second.key==k?&it->second:nullptr;
}
static Node *replay(Entry &e,Node *buffer) {++hits;return path_fast_core::replay_chain(buffer,e.chain.data(),e.chain.size());}
// After a real search: keep its chain, or (verify run, a kept chain existed) compare and count a disagreement.
static void after(Obj ctx,unsigned start,unsigned goal,unsigned flags,Entry *had,const Node *output) {
    const DWORD error=GetLastError();
    try {
        if(had) {
            std::vector<path_fast_core::Saved> now;path_fast_core::save_chain(output,now);
            ++compared;++hits;
            bool same=now.size()==had->chain.size();
            for(std::size_t i=0;same && i<now.size();++i)
                same=now[i].cell==had->chain[i].cell && now[i].g==had->chain[i].g && now[i].f==had->chain[i].f && now[i].state==had->chain[i].state;
            if(!same){++mismatch;had->chain.swap(now);}
        } else if(kept.size()<4096) {
            const Key k=key_of(ctx,start,goal,flags);
            Entry &e=kept[hash_of(k)];e.key=k;path_fast_core::save_chain(output,e.chain);++stores;
        }
    } catch(...) {kept.clear();}
    SetLastError(error);
}
using Eval=unsigned long long(__fastcall *)(Obj,Obj,Obj,Obj);
static unsigned long long __fastcall evaluate(Obj a,Obj b,Obj c,Obj d) {
    auto native_call=fn<Eval>(GA(GA_CF840));
    const DWORD self=GetCurrentThreadId();
    if(InterlockedCompareExchange(&owner,static_cast<LONG>(self),0)!=0)return native_call(a,b,c,d);   // never nested in practice
    hits=stores=compared=mismatch=0;
    if(season_on) {const volatile int *g=compat_gallery::season_cost_gen();season_gen_at_start=g?*g:0;}   // compat1210
#ifndef NO_RUNTIME_LOG
    const LONGLONG t0=ticks();
#endif
    const unsigned long long result=native_call(a,b,c,d);
#ifndef NO_RUNTIME_LOG
    if(diagnostic_logging)log_event("path_reuse_turn",hits,stores,(compared&0xFFFFF)|((mismatch<0xFFFu?mismatch:0xFFFu)<<20));
    if(diagnostic_logging)log_event("turn_eval_us",microseconds(ticks()-t0),0,0);
#endif
    kept.clear();
    InterlockedExchange(&owner,0);
    return result;
}
static void install() {
    const unsigned site=GA(GA_B6D08),target=GA(GA_CF840);
    int delta=0;if(site)memcpy(&delta,image+site+1,4);
    bool ok=site && target && image[site]==0xE8 && site+5+static_cast<unsigned>(delta)==target;
    Obj relay=ok?allocate_near(image+site):nullptr;
    if(!relay) {log_event("path_reuse_rejected",ok?1u:0u,0,0);return;}
    absolute_jump(relay,reinterpret_cast<void *>(&evaluate));
    DWORD old;
    ok=VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) && FlushInstructionCache(GetCurrentProcess(),relay,16);
    enabled=ok;   // before the CALL is published: evaluate() only runs once it is
    ok=ok && prepare_call(link,site,relay) && call_publish(link);
    if(!ok) {call_restore(link);enabled=false;}
    log_event(ok?"path_reuse_installed":"path_reuse_rejected",2,0,0);
}
}
// 2026-12-08 sort_cache (slow1208 trace, [performance] sort_cache): the turn-start evaluation (CF840 -> 2DEE10) and the
// xun city step (305390) reach 2FEE70, whose only sort call 2FF05A runs the list insertion sort 24D230 (only caller). Its
// comparator 254FA0 (only caller 24D230) reads 231770(commander, 0, 0xFFF) for both units at 2551D3/2551E5 on every
// comparison: O(n^2) stat calls, 1-2.5 million per 10 days on a large war save (each one walks the commander's treasures).
// The sort only relinks list nodes, so a commander's value cannot change inside one 24D230 call: while it runs, on its
// thread only, the first value per commander is kept and returned for every later comparison (same order, same result).
// [diagnostics] path_fast_verify != 0 calls 231770 anyway on every kept value and counts disagreements (sort_cache_day).
namespace sort_cache {
static bool enabled;
static CallLink sort_link,stat_links[2];
static thread_local unsigned depth;
struct Slot {Obj person;int value;};
static thread_local Slot slots[1024];   // open addressing, cleared per sort; full -> plain calls
static thread_local unsigned used;
static volatile LONG hits,misses,mismatch,sorts;
using Sort=void(__fastcall *)(Obj,unsigned long long,unsigned long long);
using Stat=int(__fastcall *)(Obj,int,int);
static void __fastcall sort(Obj list,unsigned long long index,unsigned long long flag) {
    auto native_sort=fn<Sort>(GA(GA_24D230));
    if(depth){native_sort(list,index,flag);return;}   // never nested in practice
    used=0;for(Slot &s:slots)s.person=nullptr;
    ++depth;native_sort(list,index,flag);--depth;
    InterlockedIncrement(&sorts);
}
static int __fastcall stat(Obj person,int ability,int mask) {
    auto native_stat=fn<Stat>(GA(GA_231770));
    if(!depth || ability!=0 || mask!=0xFFF || !person)return native_stat(person,ability,mask);
    unsigned i=static_cast<unsigned>((reinterpret_cast<uintptr_t>(person)>>4)*0x9E3779B1u)&1023u;
    for(unsigned probe=0;probe<1024;++probe,i=(i+1)&1023u) {
        Slot &s=slots[i];
        if(s.person==person) {
#ifndef NO_RUNTIME_LOG
            if(verify && native_stat(person,ability,mask)!=s.value)InterlockedIncrement(&mismatch);
#endif
            InterlockedIncrement(&hits);return s.value;
        }
        if(!s.person) {
            if(used>=768)break;   // keep probes short: past 3/4 full, plain calls
            const int value=native_stat(person,ability,mask);
            s.person=person;s.value=value;++used;InterlockedIncrement(&misses);return value;
        }
    }
    return native_stat(person,ability,mask);
}
#ifndef NO_RUNTIME_LOG
static void flush() {   // once per day with the path_fast day counters
    const LONG s=InterlockedExchange(&sorts,0),h=InterlockedExchange(&hits,0),m=InterlockedExchange(&misses,0),x=InterlockedExchange(&mismatch,0);
    if(enabled && (s || x))log_event("sort_cache_day",static_cast<unsigned>(s),static_cast<unsigned>(h),static_cast<unsigned>(m)|(static_cast<unsigned>(x<0xFFF?x:0xFFF)<<20));
}
#endif
static Obj relay_to(unsigned site,void *target) {
    Obj relay=allocate_near(image+site);if(!relay)return nullptr;
    absolute_jump(relay,target);DWORD old;
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),relay,16)){VirtualFree(relay,0,MEM_RELEASE);return nullptr;}
    return relay;
}
static bool call_to(unsigned site,unsigned target) {
    int delta=0;if(site)memcpy(&delta,image+site+1,4);
    return site && target && image[site]==0xE8 && site+5+static_cast<unsigned>(delta)==target;
}
static void install() {
    if(!mod_features.sort_cache)return;
    const unsigned sort_site=GA(GA_2FF05A),stat_sites[2]={GA(GA_2551D3),GA(GA_2551E5)};
    bool ok=call_to(sort_site,GA(GA_24D230)) && call_to(stat_sites[0],GA(GA_231770)) && call_to(stat_sites[1],GA(GA_231770));
    Obj sort_relay=ok?relay_to(sort_site,reinterpret_cast<void *>(&sort)):nullptr;
    Obj stat_relay=sort_relay?relay_to(stat_sites[0],reinterpret_cast<void *>(&stat)):nullptr;
    ok=stat_relay!=nullptr;
    // The stat sites go live first: outside a sort (depth 0) stat() is a plain call, so the order is safe either way.
    unsigned n=0;
    for(;ok && n<2;++n)ok=prepare_call(stat_links[n],stat_sites[n],stat_relay) && call_publish(stat_links[n]);
    ok=ok && prepare_call(sort_link,sort_site,sort_relay) && call_publish(sort_link);
    if(!ok) {
        call_restore(sort_link);for(unsigned i=n;i;)call_restore(stat_links[--i]);
        log_event("sort_cache_rejected",sort_relay?1u:0u,stat_relay?1u:0u,n);return;
    }
    enabled=true;log_event("sort_cache_installed",0,0,0);
}
}
// 2026-12-10 zoc_fast (user 「ZOC부터 진행」, local501: the daily move step 2DC550 spent 64 ms/day, of it ZOC 2B7BC0 35 ms at
// 17.7 us per call from the movement points 26AB00 -> 26AB61). Same answer in one walk: path_core::ZocTally. Every leaf fact is
// the original call the original makes (331780 alive, 231FD0 officer, 2C63D0, 22E690 force, 2CC630 hostility, 232F60 unit,
// 234DE0, 2315A0 building, 233FF0, 234570, 234F30) and the ring cells come from 2A9A80 itself (radius 1, 2, 3 give the ring
// boundaries, map edges included). Only the lists, the list lock and the repeated passes go. Nothing is kept between calls.
// local502 is a shadow: the diagnostic build runs both at the daily-move call only, returns the ORIGINAL value and counts
// disagreements (zoc_fast_day); 1 call in 8 also compares n1/n2/n3 with the original 26D240. A disagreement is re-run once
// (same both times = logic, else a race with another thread). local506 makes the fast walk live in both builds (see site()).
// The call site 26AB61 has one owner: face_timing then skips its site 50; the diagnostic wrapper times the fast walk under
// move_zoc_fast and the sampled original under move_zoc_2B7BC0. Only the daily-move site: CDE60 (4 sites) and B7D0 stay original.
namespace zoc_fast {
static CallLink link;
static bool enabled;
static volatile LONG calls,logic,race,fallback,samples,sample_diff,sample_tick,logged;
static volatile LONG64 orig_cycles,fast_cycles;
using Zoc=int(__fastcall *)(Obj,Obj);
using Count=int(__fastcall *)(Obj,int,unsigned);
using Ring=int(__fastcall *)(int *,int,int);
using Test=int(__fastcall *)(Obj);
using Officer=int(__fastcall *)(Obj,unsigned);
using Index=unsigned(__fastcall *)(Obj);
using Hostile=int(__fastcall *)(int,int);
using Building=Obj(__fastcall *)(Obj);
static int data(unsigned id) {return *reinterpret_cast<const int *>(image+GA(id));}
// false: the cell index is out of the table (the original then mixes the unit's cell and cell 0): the caller uses the original.
// walked: false when an early rule (trait 0x33, 2C63D0) answered 0 without counting.
static bool fast(Obj army,Obj target,int &value,path_core::ZocTally *out,bool *walked) {
    if(walked)*walked=false;
    const auto alive=fn<Test>(GA(GA_331780));
    unsigned char *base=*reinterpret_cast<unsigned char **>(image+GA(GA_2780F60));
    const auto officer=fn<Officer>(GA(GA_231FD0));
    for(unsigned i=0;i<9;++i) {   // 2B7BC0: an officer with trait 0x33 cancels the whole ZOC
        const int id=officer(army,i);
        Obj o=*reinterpret_cast<Obj *>(base+0x7dd18+(id<0x164?static_cast<long long>(id)*8:0));
        if(alive(o) && (o[0xb6]=='3' || o[0xba]=='3')) {value=0;return true;}
    }
    const unsigned cell=alive(target)?fn<Index>(GA(GA_22F830))(target):*reinterpret_cast<const unsigned short *>(army+0x2a);
    if(fn<Test>(GA(GA_2C63D0))(army)) {value=0;return true;}
    if(cell>=0xbd10)return false;
    const int w1=data(GA_1A4BC78),w2=data(GA_1A4BC84),wh=data(GA_1A4BC98),w3=data(GA_27D55F8);   // read every call
    const auto force_of=fn<Index>(GA(GA_22E690));
    const auto hostile_raw=fn<Hostile>(GA(GA_2CC630));
    const int force=static_cast<int>(force_of(army));
    signed char known[256];memset(known,-1,sizeof(known));
    auto hostile=[&](unsigned other)->bool {   // 2CC630(other, mover) is fixed inside one call
        if(other>=256)return hostile_raw(static_cast<int>(other),force)!=0;
        if(known[other]<0)known[other]=hostile_raw(static_cast<int>(other),force)!=0?1:0;
        return known[other]!=0;
    };
    Obj centre=reinterpret_cast<Obj *>(base+0xe270)[cell];
    const int id=static_cast<int>(fn<Index>(GA(GA_22F830))(centre));
    const auto ring_cells=fn<Ring>(GA(GA_2A9A80));
    int ring[36],scratch[36];
    const int c1=ring_cells(scratch,id,1),c2=ring_cells(scratch,id,2),c3=ring_cells(ring,id,3);
    const bool count_units=alive(army)!=0;   // 26D240 returns 0 for a dead unit; H is counted anyway
    const auto unit_at=fn<Test>(GA(GA_232F60));
    const auto listed=fn<Test>(GA(GA_234DE0));
    const auto building_at=fn<Building>(GA(GA_2315A0));
    const auto kind_a=fn<Test>(GA(GA_233FF0)),kind_b=fn<Test>(GA(GA_234570)),kind_c=fn<Test>(GA(GA_234F30));
    path_core::ZocTally t;
    for(int k=0;k<c3 && k<36;++k) {
        const unsigned idx=static_cast<unsigned>(ring[k]);
        if(idx>=0xbd10)continue;
        Obj c=reinterpret_cast<Obj *>(base+0xe270)[idx];
        if(!alive(c))continue;
        const int r=k<c1?1:(k<c2?2:3);
        t.cell(hostile(c[0x14]));
        if(!count_units)continue;
        const int uid=unit_at(c);
        if(uid!=0) {
            Obj a=*reinterpret_cast<Obj *>(base+0x7e838+(uid<0x1f5?static_cast<long long>(uid)*8:0));
            if(alive(a) && !listed(a) && hostile(force_of(a)) && !a[0x23] && !a[0x24] && !a[0x25])t.unit(r);
        }
        Obj b=building_at(c);
        if(alive(b) && (kind_a(b) || kind_b(b) || ((b[0x16]&1) && !kind_c(b))) && hostile(b[0x13]))
            t.hostile_building(reinterpret_cast<std::uintptr_t>(b),r);
    }
    value=t.value(w1,w2,w3,wh);
    if(out)*out=t;
    if(walked)*walked=true;
    return true;
}
#ifndef NO_RUNTIME_LOG
static volatile LONG nonzero,with_building,early,orig_n;
// local506 (hl1210-2, local503~505 runs: 336,232 calls, 0 disagreements, 0 races, 0 fallbacks; 41,735 n1/n2/n3 samples, 0 off):
// the fast walk is now the answer. The diagnostic build still runs the original on 1 call in 8 (timed, components compared);
// a disagreement there returns the original value and is re-run once (same twice = logic, else another thread moved units).
static int __fastcall site(Obj army,Obj target) {
    const auto native_zoc=fn<Zoc>(GA(GA_2B7BC0));
    int f=0;bool ok=false,walked=false;path_core::ZocTally t;
    const unsigned long long t0=__rdtsc();
    {COST_PROBE("move_zoc_fast");ok=fast(army,target,f,&t,&walked);}
    const unsigned long long t1=__rdtsc();
    InterlockedIncrement(&calls);InterlockedAdd64(&fast_cycles,static_cast<LONG64>(t1-t0));
    if(!ok) {InterlockedIncrement(&fallback);int o=0;{COST_PROBE("move_zoc_2B7BC0");o=native_zoc(army,target);}return o;}
    if(f)InterlockedIncrement(&nonzero);
    if(!walked)InterlockedIncrement(&early);
    else if(t.buildings)InterlockedIncrement(&with_building);
    if((InterlockedIncrement(&sample_tick)&7)!=0)return f;
    int o=0;
    const unsigned long long t2=__rdtsc();
    {COST_PROBE("move_zoc_2B7BC0");o=native_zoc(army,target);}
    InterlockedAdd64(&orig_cycles,static_cast<LONG64>(__rdtsc()-t2));InterlockedIncrement(&orig_n);
    bool differ=f!=o;
    int n[3]={0,0,0};
    if(walked) {   // components: the original 26D240 for radius 1..3, the game's call shape
        const auto count=fn<Count>(GA(GA_26D240));
        const unsigned cell=fn<Test>(GA(GA_331780))(target)?fn<Index>(GA(GA_22F830))(target):*reinterpret_cast<const unsigned short *>(army+0x2a);
        for(int r=1;r<=3;++r)n[r-1]=count(army,r,cell);
        InterlockedIncrement(&samples);
        if((n[0]!=t.within(1) || n[1]!=t.within(2) || n[2]!=t.within(3))) {InterlockedIncrement(&sample_diff);differ=true;}
    }
    if(!differ)return f;
    const int o2=native_zoc(army,target);int f2=0;fast(army,target,f2,nullptr,nullptr);
    if(o2==o && f2==f) {
        InterlockedIncrement(&logic);
        if(InterlockedIncrement(&logged)<=8) {
            log_event("zoc_fast_diff",static_cast<unsigned>(o),static_cast<unsigned>(f),
                      static_cast<unsigned>(*reinterpret_cast<const unsigned short *>(army+0x2a)));
            log_event("zoc_fast_diff_counts",static_cast<unsigned>(t.within(1)|t.within(2)<<8|t.within(3)<<16|t.hostile_cells<<24),
                      static_cast<unsigned>(n[0]|n[1]<<8|n[2]<<16),static_cast<unsigned>(t.buildings));
        }
    }
    else InterlockedIncrement(&race);
    return o2;   // a doubt answers with the original
}
static void flush() {   // once per day with the path_fast day counters
    if(!enabled)return;
    const LONG c=InterlockedExchange(&calls,0),l=InterlockedExchange(&logic,0),r=InterlockedExchange(&race,0),b=InterlockedExchange(&fallback,0);
    const LONG s=InterlockedExchange(&samples,0),sd=InterlockedExchange(&sample_diff,0);
    const LONG nz=InterlockedExchange(&nonzero,0),wb=InterlockedExchange(&with_building,0),e=InterlockedExchange(&early,0),on=InterlockedExchange(&orig_n,0);
    const LONG64 oc=InterlockedExchange64(&orig_cycles,0),fc=InterlockedExchange64(&fast_cycles,0);
    InterlockedExchange(&logged,0);
    if(!c)return;
    auto k=[](LONG64 v){const LONG64 m=v/1000;return m>0xFFFFFFFFll?0xFFFFFFFFu:static_cast<unsigned>(m);};
    auto w=[](LONG v){return static_cast<unsigned>(v<0xFFFF?v:0xFFFF);};
    log_event("zoc_fast_day",static_cast<unsigned>(c),w(l)|w(r)<<16,static_cast<unsigned>(b));
    // local506: army = original kcycles over the SAMPLED calls only (orig_n of them, zoc_fast_cover hex), value = fast kcycles over all
    log_event("zoc_fast_time_day",k(oc),k(fc),w(s)|w(sd)<<16);
    log_event("zoc_fast_cover",static_cast<unsigned>(nz),w(wb)|w(e)<<16,static_cast<unsigned>(on));
}
#else
static int __fastcall site(Obj army,Obj target) {   // release: the fast walk, the original where the cell is out of the table
    int f=0;
    if(fast(army,target,f,nullptr,nullptr))return f;
    return fn<Zoc>(GA(GA_2B7BC0))(army,target);
}
[[maybe_unused]] static void flush() {}
#endif
// Follows [performance] path_fast (「게임 렉 제거」, no key of its own): installed from path_fast's install, both builds.
static void install() {
    const unsigned s=GA(GA_26AB61);
    bool ok=GA(GA_1A4BC78) && GA(GA_1A4BC84) && GA(GA_1A4BC98) && GA(GA_27D55F8) && GA(GA_2780F60) &&
            sort_cache::call_to(s,GA(GA_2B7BC0));
    Obj relay=ok?sort_cache::relay_to(s,reinterpret_cast<void *>(&site)):nullptr;
    enabled=relay!=nullptr;   // before the CALL is published: flush() only counts once it is
    ok=enabled && prepare_call(link,s,relay) && call_publish(link);
    if(!ok) {call_restore(link);enabled=false;log_event("zoc_fast_rejected",relay?1u:0u,s,0);return;}
    log_event("zoc_fast_installed",static_cast<unsigned>(data(GA_1A4BC78)),
              static_cast<unsigned>(data(GA_1A4BC84)&0xFFFF)|static_cast<unsigned>(data(GA_27D55F8)&0xFFFF)<<16,
              static_cast<unsigned>(data(GA_1A4BC98)));
}
}
#ifndef NO_RUNTIME_LOG
// local346 shadow: the original's work for one segment, timed: the node clear the mod skips (as path_fast_verify>1 does
// before every sampled segment, run in game by local266/local332), then 184D60 itself on the same buffer.
static void shadow_original(ShadowSample &s,Obj ctx,unsigned start,const int *goals,int count,Node *buffer,int clear_bytes,
                            unsigned flags,DWORD error) {
    const LONGLONG t0=ticks();
    memset(buffer,0,path_fast_core::node_bytes);
    const LONGLONG t1=ticks();
    SetLastError(error);
    s.output=original(ctx,start,goals,count,buffer,clear_bytes,flags);
    s.error=GetLastError();
    s.clear=t1-t0;s.original=ticks()-t1;
    s.found=s.output!=nullptr;s.g=s.output?s.output->g:0;
    SetLastError(s.error);
}
// s66 (refactor1214-40): the same after a finished mod search; the mod's answer stays the result.
static Node *shadow_beside(ShadowSample &s,Node *result,Obj ctx,unsigned start,const int *goals,int count,Node *buffer,int clear_bytes,
                           unsigned flags,DWORD error) {
    s.found=result!=nullptr;s.g=result?result->g:0;   // no memory for the copy: nothing measured, no difference
    bool ran=false;
    return path_fast_core::measured_beside(result,buffer,ran,[&]() {shadow_original(s,ctx,start,goals,count,buffer,clear_bytes,flags,error);});
}
#endif
static Node *path_body(Obj ctx,unsigned start,const int *goals,int count,Node *buffer,int clear_bytes,unsigned flags) {
    const DWORD incoming_error=GetLastError();
#ifndef NO_RUNTIME_LOG
    const auto call=static_cast<std::uint64_t>(InterlockedIncrement64(&calls));
#endif
    if(count!=1 || !buffer || clear_bytes!=0xBD10 || !ctx || !goals || !path_fast_core::eligible(count,buffer,clear_bytes,dword(image,debug_rva),
            start,goals?static_cast<unsigned>(*goals):path_fast_core::cells,busy) || !acquire_storage(buffer)) {
        SetLastError(incoming_error);
        Node *output=delegate_timed(ctx,start,goals,count,buffer,clear_bytes,flags);
        const DWORD error=GetLastError();
#ifndef NO_RUNTIME_LOG
        record(false,false,false,false,call);
#endif
        SetLastError(error);return output;
    }
    busy=true;
    neighbour_fill();
    Node *output=nullptr;
#ifndef NO_RUNTIME_LOG
    bool compared=false,mismatch=false,dirty=false;
    Diagnostic detail;
    LONGLONG elapsed=0;
    SearchCells cells;
    bool timed=false;ShadowSample shadow;
#endif
    __try {
#ifndef NO_RUNTIME_LOG
        if(path_fast_core::verify_call(verify,call)) {
            detail.start=start;detail.goal=static_cast<unsigned>(*goals);detail.flags=flags;
            detail.ctx10=dword(ctx,0x10);detail.ctx28=dword(ctx,0x28);detail.ctx2c=dword(ctx,0x2C);
            if(verify==1)dirty=!path_fast_core::clean(buffer);
            else {
                // Sampled comparison shares the new clean-per-segment meaning:
                // clear ALL nodes before the original, even on later waypoints.
                // Thus every sampled segment is an exact comparison, never "multi".
                memset(buffer,0,path_fast_core::node_bytes);
            }
            SetLastError(incoming_error);
            output=original(ctx,start,goals,count,buffer,clear_bytes,flags);
            const DWORD native_error=GetLastError();
            Native native(ctx);
            Node *actual=path_fast_core::search(*storage,start,detail.goal,flags,native);
            if(native.broken) {Native plain(ctx);plain.no_uniform=true;actual=path_fast_core::search(*storage,start,detail.goal,flags,plain);}
            detail.trial=(native.uniform()?1u:0u)|(native.probe_count?2u:0u)|(native.probe_region?4u:0u)|(native.seen && pointer(ctx,0)?8u:0u)|
                         (native.broken?16u:0u);
            {Obj key=pointer(ctx,0x20);detail.key=key?dword(key,0):0x14000;}
            detail.original=output;detail.actual=actual;detail.valid=native.valid;detail.force=native.force;
            detail.difference=path_fast_core::compare(output,actual);
            mismatch=detail.difference.mismatch;compared=true;
            // N=1 always returns the original; samples publish new chains only on equality.
            output=path_fast_core::verified_result(verify,mismatch,output,actual,buffer);
            SetLastError(native_error);
        } else
#endif
        {
#ifndef NO_RUNTIME_LOG
            // local346 shadow sample: the original before the fast path on every other sample, after it on the rest (cache order)
            timed=shadow_on && (call&63)==17;
            const bool original_first=timed && (call&64)!=0;
            if(original_first)shadow_original(shadow,ctx,start,goals,count,buffer,clear_bytes,flags,incoming_error);
            const LONGLONG begin=ticks();
#endif
            SetLastError(incoming_error);
            // local327 turn reuse (see turn_reuse): a kept chain for the same inputs during CF840
            const bool reuse_wanted=turn_reuse::wanted(ctx,flags);
            turn_reuse::Entry *reuse=reuse_wanted?turn_reuse::find(ctx,start,static_cast<unsigned>(*goals),flags):nullptr;
            if(reuse && !turn_reuse::verifying())output=turn_reuse::replay(*reuse,buffer);
            else {
#ifndef NO_RUNTIME_LOG
            // local268 shadow sample: one in eight unit flag-1 searches (the known stays off for them)
            const bool shadowed=!timed && shadow_slot && diagnostic_logging && (call&7)==5 && (flags&1) && pointer(ctx,0);
            output=run_search(ctx,start,static_cast<unsigned>(*goals),flags,buffer,&cells,shadowed);
#else
            output=run_search(ctx,start,static_cast<unsigned>(*goals),flags,buffer);
#endif
            if(reuse_wanted)turn_reuse::after(ctx,start,static_cast<unsigned>(*goals),flags,reuse,output);
            }
#ifndef NO_RUNTIME_LOG
            DWORD result_error=GetLastError();
            elapsed=ticks()-begin-cells.region_ticks;   // local266: the start-region count is not part of the search
            if(timed) {
                shadow.fast=elapsed;shadow.first=original_first;shadow.reused=reuse && !turn_reuse::verifying();
                const bool fast_found=output!=nullptr;const int fast_g=output?output->g:0;
                if(!original_first) {
                    output=shadow_beside(shadow,output,ctx,start,goals,count,buffer,clear_bytes,flags,incoming_error);
                }
                shadow.diff=fast_found!=shadow.found || (fast_found && fast_g!=shadow.g);
                static volatile LONG diff_logged;   // army = start, value = goal, hex = mod cost | original cost << 16 (0 = no route)
                if(shadow.diff && InterlockedIncrement(&diff_logged)<=40)
                    log_event("path_fast_shadow_differ",start,static_cast<unsigned>(*goals),
                              (static_cast<unsigned>(fast_g)&0xFFFF)|static_cast<unsigned>(shadow.g)<<16);
            }
            // 2026-12-08 diagnostic (user 「길찾기가 느려지는경우 … 원작 함수도 측정」; local434 run: 원작 C7E50 asked 12 unit searches of
            // 0.7 s on average, 1 s at most): a search over 100 ms logs its blocked-cell list (ctx+0x20 key, the per-cell scan of
            // allowed_raw), the cells it visited, and the original 184D60 timed on the same request (the mod's answer stays, as in the
            // shadow sample). At most 200 per run.
            static volatile LONG slow_logged;
            if(!timed && elapsed>frequency/10 && InterlockedIncrement(&slow_logged)<=200) {
                unsigned blocked=0;
                {Obj key=pointer(ctx,0x20);const unsigned id_key=key?dword(key,0):0x14000;Obj lists=pointer(image,GA(GA_27D4140));
                 if(lists && id_key<dword(image,GA(GA_27D4170)))for(Obj item=pointer(lists,id_key*8);item && blocked<1000000;item=pointer(item,8))++blocked;}
                const bool fast_found=output!=nullptr;ShadowSample slow;
                output=shadow_beside(slow,output,ctx,start,goals,count,buffer,clear_bytes,flags,incoming_error);
                log_event("path_fast_slow",start,static_cast<unsigned>(*goals),microseconds(elapsed));   // army = start, value = goal, hex = mod us
                log_event("path_fast_slow_original",blocked,microseconds(slow.original),flags|(fast_found?1u<<16:0u)|(slow.found?1u<<17:0u));
                log_event("path_fast_slow_cells",cells.visits,cells.hits,pointer(ctx,0)!=nullptr?1u:0u);
            }
            SetLastError(result_error);
#endif
        }
#ifndef NO_RUNTIME_LOG
        const DWORD result_error=GetLastError();
        const LONGLONG book0=ticks();
        const SearchInfo info{start,static_cast<unsigned>(*goals),flags,pointer(ctx,0)!=nullptr,output!=nullptr,focus_now,cells.visits,cells.hits,cells.region,&cells};
        record(true,compared,mismatch,dirty,call,elapsed,&detail,buffer,&info,timed?&shadow:nullptr);
        if(!compared && diagnostic_logging && dup_enabled) {AcquireSRWLockExclusive(&day_lock);dup_note(ctx,start,static_cast<unsigned>(*goals),flags,output);ReleaseSRWLockExclusive(&day_lock);}
        InterlockedExchangeAdd64(&book_record,ticks()-book0);
        SetLastError(result_error);
#endif
    } __finally {busy=false;}
    const DWORD error=GetLastError();
    SetLastError(error);return output;
}
#if defined(RUNTIME_COST_PROFILE) && !defined(NO_RUNTIME_LOG)
// local323 caller ledger (user 2026-11-24 "who asks for paths"): each search is also filed under its asker,
// "pc:<u unit search | c cost lookup>:<x exe site | w exe site hooked by a mod DLL | m mod code>:<rva or dll<<24|offset>".
// The asker is the first frame above 185710 (frame 0); a mod DLL frame directly under an exe frame is a CALL-site hook.
// Names are made at run time (no fixed RVAs); 96 askers at most, the rest share pc:other.
static constexpr unsigned kAskers=96;
struct Asker {unsigned long long id;char name[40];alignas(costprofile::Key) unsigned char key[sizeof(costprofile::Key)];};
static Asker askers[kAskers];static volatile LONG asker_count;static SRWLOCK asker_lock=SRWLOCK_INIT;
__declspec(noinline) static const costprofile::Key &asker_key(bool unit) {
    static const costprofile::Key other("pc:other");
    void *frames[10]={};
    const USHORT got=RtlCaptureStackBackTrace(2,10,frames,nullptr);   // skip this function and path(): [0] returns into 185710
    unsigned site=0;char tag='?';
    // local324: the first exe frame above 185710; 'w' when mod DLL frames sit between (sortie_search_next and its wrapper
    // took two frames, local323 filed 25 ms/day under the wrapper). No exe frame in reach: 'm' with the first mod frame.
    for(USHORT i=1;i<got;++i) {
        const unsigned c=caller_code(frames[i]);
        if(c==0xFFFFFFFFu)break;
        if(!(c&0x80000000u)){site=c;tag=i==1?'x':'w';break;}
    }
    if(tag=='?' && got>=2){site=caller_code(frames[1])&0x7FFFFFFFu;tag='m';}
    const unsigned long long id=(static_cast<unsigned long long>(unit)<<40)|(static_cast<unsigned long long>(tag)<<32)|site;
    AcquireSRWLockShared(&asker_lock);
    const LONG used=asker_count;
    for(LONG i=0;i<used;++i)if(askers[i].id==id){ReleaseSRWLockShared(&asker_lock);return *reinterpret_cast<const costprofile::Key *>(askers[i].key);}
    ReleaseSRWLockShared(&asker_lock);
    AcquireSRWLockExclusive(&asker_lock);
    const costprofile::Key *found=&other;
    LONG i=0;for(;i<asker_count;++i)if(askers[i].id==id){found=reinterpret_cast<const costprofile::Key *>(askers[i].key);break;}
    if(i==asker_count && asker_count<static_cast<LONG>(kAskers)) {
        Asker &a=askers[asker_count];a.id=id;
        _snprintf_s(a.name,sizeof(a.name),_TRUNCATE,"pc:%c:%c:%X",unit?'u':'c',tag,site);
        found=new(a.key) costprofile::Key(a.name);
        InterlockedIncrement(&asker_count);
    }
    ReleaseSRWLockExclusive(&asker_lock);
    return *found;
}
#endif
// 2026-12-10 hl1210-12 (user 「중계점 찍을때마다 저렇게 번호가 1 2 3 4 5 나오는데 그 번호 옆에 같은 방식으로 N일이라고」): the route
// editor 7C5000 searches each segment with one 185710 call (count 1, flags (param_3 != 0) + 1, slot 0, a stack copy of the army in
// ctx+0). That CALL hands the fresh segment to move_days::leg_sink (route_display sets it while [officer_ui] route_display is on)
// while the copy lives; the search itself is the usual one, and with no sink the site only forwards. Installed with path_fast. (local510-512 sent these searches to the original 184D60 and
// compared both: 190 searches, no difference, so the straight lines on hover never came from the search; removed.)
namespace ui_route {
using Search=std::uint64_t(__fastcall *)(Obj,Obj,unsigned,Obj,int,unsigned,unsigned);
static Search next;
static CallLink link;
#ifndef NO_RUNTIME_LOG
// s66 (refactor1214-40): does a drawn segment still cross a castle the ring rule refuses? Reads only.
// path_ui_city_cross: army = start, value = goal, hex = the crossed cell | (search flags & 0x7FFF) << 16 | 1 << 31 when the rule does
// not apply to this search (no unit, or flags 4/8); at most 40 lines with the rule (none expected) and 10 without.
// path_ui_city_check, when the number of requests is a power of two: army = segments looked at with the rule, value = without the rule,
// hex = not looked at (no answer, several goals) | crossings with the rule << 16. No line = nothing was drawn, not "no crossing".
static void city_check(Obj result,Obj ctx,unsigned start,Obj goals,int count,unsigned flags,bool found) {
    static unsigned asked,looked,free_of_rule,other,crossed,crossed_free;
    if(!active || !city_ring_enabled || !diagnostic_logging)return;
    struct Tell {~Tell() {if(!(asked&(asked-1)))log_event("path_ui_city_check",looked,free_of_rule,(other<65535u?other:65535u)|(crossed<32767u?crossed:32767u)<<16);}} tell;
    ++asked;
    if(!found || count!=1 || !goals || !ctx || !result) {++other;return;}
    const bool rule=pointer(ctx,0) && !(flags&0xC);const unsigned goal=dword(goals,0);
    ++(rule?looked:free_of_rule);
    const auto list=reinterpret_cast<const unsigned *>(pointer(result,0));const unsigned n=dword(result,8);Obj root=world();
    if(!list || !root || n>0x14A0/4)return;
    for(unsigned i=0;i<n;++i) {
        const unsigned id=list[i];if(id>=path_fast_core::cells)return;
        Obj cell=pointer(root,0xE270+id*8);if(!cell || cell[0x10]!=0x10)continue;
        Obj city=fn<Obj(__fastcall *)(Obj)>(GA(GA_22C290))(cell);
        if(!fn<int(__fastcall *)(Obj)>(GA(GA_331780))(city))continue;
        if(!path_core::city_ring_refused(id,static_cast<unsigned>(fn<Unary>(GA(GA_22F190))(city)),goal,start))continue;
        if(++(rule?crossed:crossed_free)<=(rule?40u:10u))log_event("path_ui_city_cross",start,goal,id|(flags&0x7FFF)<<16|(rule?0u:1u<<31));
        return;
    }
}
#endif
static std::uint64_t __fastcall site(Obj result,Obj ctx,unsigned start,Obj goals,int count,unsigned flags,unsigned slot) {
    const std::uint64_t r=next(result,ctx,start,goals,count,flags,slot);
#ifndef NO_RUNTIME_LOG
    city_check(result,ctx,start,goals,count,flags,r!=0);
#endif
    if(count==1 && ::move_days::leg_sink)::move_days::leg_sink(result,ctx,start,goals);
    return r;
}
static void install() {
    const unsigned at=GA(GA_7C5000)?GA(GA_7C5000)+0x1DE:0u;   // CALL 185710 inside 7C5000, checked before it is taken
    if(!sort_cache::call_to(at,GA(GA_185710))) {log_event("path_ui_site_skip",at,0,0);return;}
    next=reinterpret_cast<Search>(image+GA(GA_185710));
    Obj relay=sort_cache::relay_to(at,reinterpret_cast<void *>(&site));
    if(!relay || !prepare_call(link,at,relay) || !call_publish(link)) {call_restore(link);log_event("path_ui_site_skip",at,0,1);return;}
    log_event("path_ui_installed",1,0,0);
}
}
static Node *__fastcall path(Obj ctx,unsigned start,const int *goals,int count,Node *buffer,int clear_bytes,unsigned flags) { COST_SCOPE_HOT("path");
    const DWORD error=GetLastError();
#ifndef NO_RUNTIME_LOG
    if(diagnostic_logging) {const LONGLONG c0=ticks();caller_capture();InterlockedExchangeAdd64(&book_capture,ticks()-c0);}
    else caller_now[0]=0;
#endif
    COST_SCOPE("path_fast");
#if defined(RUNTIME_COST_PROFILE) && !defined(NO_RUNTIME_LOG)
    costprofile::Scope asker_scope(asker_key(ctx && pointer(ctx,0)));
#endif
    focus_now=focus_enabled && flags==1 && count==1 && ctx && !pointer(ctx,0) && focus_caller();
    SetLastError(error);return path_body(ctx,start,goals,count,buffer,clear_bytes,flags);
}
// local72 cost limit queries (user 2026-11-12): conditions 43/55 (AF520, AF830) call 186950 -> 1861E0, the original search
// with a cost limit, and read only "found" and the total cost. Without a unit and with +0x10 = 0 the answer is "minimum
// cost <= limit" and that cost, so the fast search with the cost-only heuristic and the same limit gives the same pair.
// The four CALLs are redirected; anything else goes to the original. Follows [performance] path_fast.
// [diagnostics] path_count=2 also runs the original, returns its answer and logs path_bound_* per day.
using Bounded=int(__fastcall *)(Obj,Obj,unsigned,const int *,int,unsigned,unsigned,int);
static Node *bounded_search(Obj ctx,unsigned start,unsigned goal,int limit) {
    Native native(ctx);native.focus=true;native.bounded=true;native.limit=limit;
    Node *result=path_fast_core::search(*storage,start,goal,1,native);
    if(native.bad) {Native plain(ctx);plain.bounded=true;plain.limit=limit;result=path_fast_core::search(*storage,start,goal,1,plain);}
    return result;
}
static int __fastcall bounded_cost(Obj result,Obj ctx,unsigned start,const int *goals,int count,unsigned flags,unsigned slot,int limit) {
    auto native_call=fn<Bounded>(GA(GA_186950));
    Obj section=slot==2?pointer(image,GA(GA_1BB6D58)+slot*8):nullptr;
    if(!active || !bounded_enabled || !section || count!=1 || flags!=1 || !result || !ctx || !goals || pointer(ctx,0) || dword(ctx,0x10) ||
       start>=path_fast_core::cells || static_cast<unsigned>(*goals)>=path_fast_core::cells || busy)
        return native_call(result,ctx,start,goals,count,flags,slot,limit);
    const DWORD error=GetLastError();
    auto lock=reinterpret_cast<LPCRITICAL_SECTION>(section+0x10);
    Node *buffer=reinterpret_cast<Node *>(image+GA(GA_1BBAB50)+slot*path_fast_core::node_bytes);
    bool found=false,done=false;int cost=0;unsigned cells_out=0;
#ifndef NO_RUNTIME_LOG
    const LONGLONG t0=ticks();
#endif
    EnterCriticalSection(lock);
    __try {
        if(acquire_storage(buffer)) {
            busy=true;
            neighbour_fill();
            Node *node=bounded_search(ctx,start,static_cast<unsigned>(*goals),limit);
            auto list=reinterpret_cast<unsigned *>(image+GA(GA_1BB6D70)+slot*0x14A0);
            memset(list,0,0x14A0);
            *reinterpret_cast<Obj *>(result)=reinterpret_cast<Obj>(list);*reinterpret_cast<unsigned long long *>(result+8)=0;
            if(node) {
                found=true;cost=node->g;
                for(const Node *n=node;n && cells_out<0x14A0/4;n=n->parent)list[cells_out++]=n->cell;
                *reinterpret_cast<int *>(result+8)=static_cast<int>(cells_out);*reinterpret_cast<int *>(result+0xC)=cost;
            }
            done=true;
        }
    } __finally {busy=false;LeaveCriticalSection(lock);}
    SetLastError(error);
    if(!done)return native_call(result,ctx,start,goals,count,flags,slot,limit);
#ifndef NO_RUNTIME_LOG
    // local346: with shadow_on 1 in 64 queries (per thread) also run the original. s66 (refactor1214-40): only its time and answer are
    // read, the mod's answer and the slot's cell list stay; path_count=2 (development check) returns the original's answer.
    if(shadow_on)InterlockedIncrement(&bound_total);
    if(focus_check || (shadow_on && (++bound_seq&63)==9)) {
        alignas(8) unsigned char other[0x40]={};unsigned char kept[0x14A0];   // 186950 writes +0..0xF of its result (list, count, cost)
        const Obj native_result=focus_check?result:other;
        const Obj list=image+GA(GA_1BB6D70)+slot*0x14A0;
        EnterCriticalSection(lock);   // recursive: the original takes it again, nobody else writes this slot's list meanwhile
        if(!focus_check)memcpy(kept,list,sizeof(kept));
        const LONGLONG t1=ticks();
        const int native_found=native_call(native_result,ctx,start,goals,count,flags,slot,limit);
        const LONGLONG t2=ticks();
        if(!focus_check)memcpy(list,kept,sizeof(kept));
        LeaveCriticalSection(lock);
        const int native_cost=*reinterpret_cast<int *>(native_result+0xC);
        AcquireSRWLockExclusive(&day_lock);
        ++bound_calls;bound_ticks+=t1-t0;bound_plain_ticks+=t2-t1;
        if(((native_found!=0)!=found || (found && native_cost!=cost)) && ++bound_mismatch<=16) {
            log_event("path_bound_mismatch",start,static_cast<unsigned>(*goals),static_cast<unsigned>(limit));
            log_event("path_bound_mismatch2",static_cast<unsigned>(cost),static_cast<unsigned>(native_cost),(found?1u:0u)|(native_found?2u:0u));
        }
        ReleaseSRWLockExclusive(&day_lock);
        if(focus_check)return native_found;
        SetLastError(error);
    }
#endif
    return found?1:0;
}
static CallLink bounded_links[4];
static void bounded_install() {
    if(!bounded_enabled)return;
    const unsigned sites[4]={GA(GA_AF70A),GA(GA_AF7D5),GA(GA_AFA45),GA(GA_AFB11)},target=GA(GA_186950);
    bool ok=target && GA(GA_1BB6D58) && GA(GA_1BB6D70) && GA(GA_1BBAB50);
    for(unsigned site:sites) {
        int delta=0;if(ok && site)memcpy(&delta,image+site+1,4);
        ok=ok && site && image[site]==0xE8 && site+5+static_cast<unsigned>(delta)==target;
    }
    Obj relay=ok?allocate_near(image+sites[0]):nullptr;
    if(!relay) {bounded_enabled=false;log_event("path_bound_rejected",ok?1u:0u,0,0);return;}
    absolute_jump(relay,reinterpret_cast<void *>(&bounded_cost));
    DWORD old;unsigned n=0;
    ok=VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) && FlushInstructionCache(GetCurrentProcess(),relay,16);
    for(;ok && n<4;++n)ok=prepare_call(bounded_links[n],sites[n],relay);
    for(unsigned i=0;ok && i<4;++i)ok=call_publish(bounded_links[i]);
    if(!ok) {for(unsigned i=0;i<4;++i)call_restore(bounded_links[i]);bounded_enabled=false;}
    log_event(ok?"path_bound_installed":"path_bound_rejected",2,n,0);
}
static bool prepare(Obj relay) {
    if(!guards_match())return false;
    absolute_jump(relay,reinterpret_cast<void *>(&path));
    // 183A30: MOV RAX,RSP / MOV [RAX+20h],R9D; same gate as path_count.
    memcpy(relay+32,image+entry,7);
    relay[39]=0x49;relay[40]=0xBB;Obj continuation=image+entry+7;memcpy(relay+41,&continuation,8);
    relay[49]=0x41;relay[50]=0xFF;relay[51]=0xE3;
    original=reinterpret_cast<Path>(relay+32);
    auto runtime=reinterpret_cast<RUNTIME_FUNCTION *>(relay+64);
    runtime->BeginAddress=32;runtime->EndAddress=52;runtime->UnwindData=80;
    const unsigned char unwind[]={1,7,0,0};memcpy(relay+80,unwind,sizeof(unwind));
    if(!prepare_link(link,entry,0xE9,relay))return false;
    memset(link.modified+5,0x90,2);
    // REP affects only RCX/RDI and memory. Both registers and RAX are killed
    // before their next read; TEST R12,R12 replaces flags at 18448E.
    const unsigned char nop[]={0x90,0x90};
    return prepare_bytes(clear_link,GA(GA_1857B5),nop,sizeof(nop));
}
static bool install() {
#ifndef NO_RUNTIME_LOG
    const int interval=dev_group()?mod_setting(L"diagnostics",L"path_fast_verify",0):0;
    verify=interval>0?static_cast<unsigned>(interval):0;
    LARGE_INTEGER q;if(!QueryPerformanceFrequency(&q) || q.QuadPart<=0)return false;frequency=q.QuadPart;
    caller_ranges();
    focus_check=dev_group() && mod_setting(L"diagnostics",L"path_count",0)==2?1u:0u;
    dup_enabled=dev_group() && mod_setting(L"diagnostics",L"path_count",0)!=0;
    trial_enabled=verify!=0;   // local268 trial: only with sampled comparison (see trial_enabled)
    // local346: the same switch as the force-AI spans (native_progress.inl); never together with the sampled comparison
    shadow_on=!verify && diagnostic_logging && dev_group() && mod_setting(L"progress_native",L"profile",0,L"progress_native.ini")!=0;
#endif
    Obj relay=allocate_near(image+entry);if(!relay)return false;
    DWORD old;
    if(!prepare(relay) || !VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) ||
       !FlushInstructionCache(GetCurrentProcess(),relay,96)) {VirtualFree(relay,0,MEM_RELEASE);return false;}
    if(!RtlAddFunctionTable(reinterpret_cast<RUNTIME_FUNCTION *>(relay+64),1,reinterpret_cast<DWORD64>(relay))) {
        VirtualFree(relay,0,MEM_RELEASE);return false;
    }
    if(!publish_link(link)) {restore_link(link);return false;}
#ifndef NO_RUNTIME_LOG
    if(path_fast_core::elide_clear(verify))
#endif
    {
        InterlockedExchange(&skip_clear,1);
        if(!publish_link(clear_link)) {
            restore_link(clear_link);InterlockedExchange(&skip_clear,0);restore_link(link);return false;
        }
    }
    // local72: the three cost-only accelerations follow [performance] path_fast itself (no keys of their own).
    focus_enabled=GA(GA_9DAD7)!=0;memo_enabled=true;bounded_enabled=true;
    alt_enabled=mod_features.path_alt;   // 2026-12-08 path_alt (see AltSlot)
    // compat1210 (user 2026-12-10 「충돌부분만 동시에 돌아가게」, only when detected): with 계절 맵 its step-cost hooks (187880, 2B2550)
    // still answer every step of our searches, but its seasonal costs can fall below the BF1B0 terrain base the landmark bound is
    // built on. path_alt stays off then, so the routes are the original A* routes with the season's costs.
    turn_reuse::season_on=compat_gallery::season_map();
    if(alt_enabled && turn_reuse::season_on) {
        alt_enabled=false;log_event("path_alt_season_off",0,0,0);
        compat_report::add_yield(L"길찾기 지형 하한(path_alt)",GA(GA_184D60),L"계절 맵 이동비용을 그대로 쓰도록 끔(길찾기 빠르게는 그대로)",L"SAN14_SeasonRules.dll");
    }
    city_ring_enabled=mod_features.path_city_ring;   // 2026-12-09 path_city_ring (see path_core::city_ring_refused)
#ifndef NO_RUNTIME_LOG
    // path_fast_verify and path_count=2 compare whole chains with the original. local346 shadow timing (progress_native.profile)
    // stays on with it: its path_fast_shadow_diff then also counts the routes path_alt changes.
    if(verify || focus_check)alt_enabled=false;
#endif
    active=true;bounded_install();turn_reuse::install();   // local327: follows path_fast too
    sort_cache::install();   // 2026-12-08 [performance] sort_cache (child of path_fast)
    zoc_fast::install();   // 2026-12-10 ZOC in one walk at the daily-move call (local506: live, both builds)
    ui_route::install();   // 2026-12-10 hl1210-12: route editor segments -> route_display (move_days::leg_sink)
#ifndef NO_RUNTIME_LOG
    log_event("path_fast_installed",skip_clear?1:0,(focus_enabled?1u:0u)|(memo_enabled?2u:0u)|(bounded_enabled?4u:0u)|(trial_enabled?8u:0u)|
              (shadow_on?16u:0u)|(alt_enabled?32u:0u));
#endif
    return true;
}
#endif
}
#ifndef SPLIT_PACKAGE   // s54d: the convenience module's prepare and live row (the package's own prepare() checks them again)
static bool path_fast_guards_match() {return path_fast::guards_match();}
#endif
