// Only deterministic, world-independent original geometry is accelerated.
// No game object, RNG, native order or worker scheduling is touched.
#include "game_addresses.h"
#include "progress_geometry.h"
#include "native_progress_profile.h"
#include "progress_distance_kernel.h"
#include "strategy_chain.h"
#include "ic_distance_table.h"
#include <intrin.h>   // _ReturnAddress (ic_distance)
#include <psapi.h>    // GetModuleInformation (ic_distance)
using ProgressDistance=int(__fastcall *)(int,int);
using ProgressAi=void(__fastcall *)(Obj);
static ProgressDistance original_progress_distance;
static ProgressAi original_progress_ai;
static progress_geometry::Grid progress_grid;
static volatile LONG progress_native_active;
static bool progress_native_profile=false;
static bool progress_native_geometry=true;
static LARGE_INTEGER progress_clock_frequency;
using ProgressPhase=void(__fastcall *)(Obj,Obj);
struct ProgressSample {LONGLONG ticks[3];unsigned calls[3];};
static thread_local ProgressSample *progress_sample;
static unsigned progress_microseconds(LONGLONG ticks) {
    double elapsed=static_cast<double>(ticks)*1000000.0/static_cast<double>(progress_clock_frequency.QuadPart);
    return elapsed>4294967295.0?UINT32_MAX:static_cast<unsigned>(elapsed);
}
#ifndef NO_RUNTIME_LOG
// local357 (user 2026-12-01 「로그는 일단 넣어보고」; local356 log: two AI turns of 31 s and 25 s, one force's corps tree): the thread's
// own CPU time next to the wall time, so one run tells CPU taken by other programs (cpu far below wall) from heavy work (cpu near
// wall). GetThreadTimes, 100 ns units, scheduler-tick granularity (about 15.6 ms): read only around whole calls of a second or more.
static unsigned long long progress_thread_cpu() {
    FILETIME created,exited,kernel,user;
    if(!GetThreadTimes(GetCurrentThread(),&created,&exited,&kernel,&user))return 0;
    return ((static_cast<unsigned long long>(kernel.dwHighDateTime)<<32)|kernel.dwLowDateTime)+
           ((static_cast<unsigned long long>(user.dwHighDateTime)<<32)|user.dwLowDateTime);
}
static unsigned progress_cpu_ms(unsigned long long from,unsigned long long to) {
    return to>from?static_cast<unsigned>((to-from)/10000ull):0u;
}
#endif
static void progress_phase(unsigned phase,unsigned rva,Obj manager,Obj subject) {
    ProgressSample *sample=progress_sample;
    if(!progress_native_active || !progress_native_profile || !sample) {fn<ProgressPhase>(rva)(manager,subject);return;}
#ifndef NO_RUNTIME_LOG
    const unsigned long long cpu_begin=phase==1?progress_thread_cpu():0;
#endif
    LARGE_INTEGER begin,end;QueryPerformanceCounter(&begin);
    fn<ProgressPhase>(rva)(manager,subject);
    QueryPerformanceCounter(&end);sample->ticks[phase]+=end.QuadPart-begin.QuadPart;++sample->calls[phase];
#ifndef NO_RUNTIME_LOG
    // local357: one corps tree (phase 1, subject = the corps of table W+0xE0D0) of a second or more. army = force (corps +0x10) |
    // corps index << 8 (255 = not found in the table), value = wall ms, hex = this thread's CPU ms over the same call.
    if(phase==1) {
        const unsigned wall_ms=progress_microseconds(end.QuadPart-begin.QuadPart)/1000u;
        if(wall_ms>=1000u) {
            const unsigned cpu_ms=progress_cpu_ms(cpu_begin,progress_thread_cpu());
            unsigned corps=255,force=255;
            for(unsigned i=0;i<=51;++i)if(subject && table(0xE0D0,i,51)==subject){corps=i;force=subject[0x10];break;}
            log_event("progress_district_slow",force|(corps<<8),wall_ms,cpu_ms);
        }
    }
#endif
}
static void __fastcall progress_force(Obj manager,Obj subject) {COST_PROBE("native_force_ai");progress_phase(0,GA(GA_D4DE0),manager,subject);}
static void __fastcall progress_district(Obj manager,Obj subject) {COST_PROBE("native_district_ai");progress_phase(1,GA(GA_D4D70),manager,subject);}
static void __fastcall progress_army(Obj manager,Obj subject) {COST_PROBE("native_army_ai");progress_phase(2,GA(GA_D4D00),manager,subject);}
static void progress_cost_original_ai(Obj context) {COST_PROBE("native_ai_root");original_progress_ai(context);}
static Obj progress_relay;   // distance kernel at +0, original 2ACB80 gate at +128
#ifndef NO_RUNTIME_LOG
// local346 one-run measurement (U51, user 2026-11-30, no A/B runs), same switch as the lines above ([progress_native] profile):
// progress_ai_span_us (begin us since progress_qpc_base, AI us, the previous root call's tail us = flush + log lines +
// distance batch after its AI end, i.e. mod work inside the gap between forces). progress_qpc_base (QPC low, high, QPC
// frequency) and progress_qpc_wall (FILETIME UTC low, high) are logged once, so spans line up with a WPR trace (QPC clock).
static LARGE_INTEGER progress_qpc_base;
static volatile LONG progress_tail_us;
static volatile LONG distance_shadow_day=-2;
static unsigned progress_us_since_base(LONGLONG qpc) {
    const double us=static_cast<double>(qpc-progress_qpc_base.QuadPart)*1000000.0/static_cast<double>(progress_clock_frequency.QuadPart);
    return us<0?0u:static_cast<unsigned>(static_cast<unsigned long long>(us)&0xFFFFFFFFull);   // wraps after 71 minutes
}
// local346 distance shadow, once per game day on the first AI root call: the same 2048 cell pairs (half anywhere on the map,
// half within 12 cells of each other) through the original 2ACB80 gate and the mod kernel, 8 rounds each, alternating.
// distance_shadow (original ns per call x100, kernel ns per call x100, results that differ); distance_shadow_cost (batch us).
static void distance_shadow(int day) {
    const auto kernel=reinterpret_cast<ProgressDistance>(progress_relay);
    const ProgressDistance plain=original_progress_distance;
    if(!kernel || !plain)return;
    constexpr unsigned kPairs=2048,kRounds=8,kColumns=220,kCells=48400;
    int a[kPairs],b[kPairs];
    unsigned seed=0x9E3779B9u^static_cast<unsigned>(day);
    auto next=[&seed]{seed=seed*1664525u+1013904223u;return seed>>8;};
    for(unsigned i=0;i<kPairs;++i) {
        a[i]=static_cast<int>(next()%kCells);
        if(i<kPairs/2) {b[i]=static_cast<int>(next()%kCells);continue;}
        const int row=a[i]/static_cast<int>(kColumns)+static_cast<int>(next()%25)-12,column=a[i]%static_cast<int>(kColumns)+static_cast<int>(next()%25)-12;
        const int r=row<0?0:row>=static_cast<int>(kCells/kColumns)?static_cast<int>(kCells/kColumns)-1:row;
        const int c=column<0?0:column>=static_cast<int>(kColumns)?static_cast<int>(kColumns)-1:column;
        b[i]=r*static_cast<int>(kColumns)+c;
    }
    LARGE_INTEGER t0,t1;QueryPerformanceCounter(&t0);
    unsigned differ=0;volatile int sink=0;
    for(unsigned i=0;i<kPairs;++i)if(kernel(a[i],b[i])!=plain(a[i],b[i]))++differ;   // warm-up and equality
    LONGLONG original_ticks=0,kernel_ticks=0;
    for(unsigned round=0;round<kRounds;++round) {
        LARGE_INTEGER x,y,z;int s=0;
        const bool kernel_first=(round&1)!=0;
        QueryPerformanceCounter(&x);
        for(unsigned i=0;i<kPairs;++i)s+=kernel_first?kernel(a[i],b[i]):plain(a[i],b[i]);
        QueryPerformanceCounter(&y);
        for(unsigned i=0;i<kPairs;++i)s+=kernel_first?plain(a[i],b[i]):kernel(a[i],b[i]);
        QueryPerformanceCounter(&z);
        (kernel_first?kernel_ticks:original_ticks)+=y.QuadPart-x.QuadPart;
        (kernel_first?original_ticks:kernel_ticks)+=z.QuadPart-y.QuadPart;
        sink=sink+s;
    }
    QueryPerformanceCounter(&t1);
    const double per_call=100.0*1e9/static_cast<double>(progress_clock_frequency.QuadPart)/static_cast<double>(kPairs*kRounds);
    log_event("distance_shadow",static_cast<unsigned>(static_cast<double>(original_ticks)*per_call),
              static_cast<unsigned>(static_cast<double>(kernel_ticks)*per_call),differ);
    log_event("distance_shadow_cost",progress_microseconds(t1.QuadPart-t0.QuadPart),kPairs*kRounds,static_cast<unsigned>(day));
}
#endif
static void __fastcall progress_native_ai(Obj context) { COST_CRUMB_HOT("progress_native_ai",context);
    if(!progress_native_active || !progress_native_profile) {original_progress_ai(context);return;}
    ProgressSample sample={};ProgressSample *previous=progress_sample;progress_sample=&sample;
    const unsigned start_ms=static_cast<unsigned>(GetTickCount64());   // local329: span on the day_stage clock
#ifndef NO_RUNTIME_LOG
    const unsigned long long cpu_begin=progress_thread_cpu();
#endif
    LARGE_INTEGER begin,end;QueryPerformanceCounter(&begin);
    __try {progress_cost_original_ai(context);}
    __finally {progress_sample=previous;}
    QueryPerformanceCounter(&end);
#ifndef NO_RUNTIME_LOG
    const unsigned long long cpu_end=progress_thread_cpu();
#endif
    services::run_progress_flush();
    // Scalar lines only after the root call. No per-subject IO in the timed AI.
    log_event("progress_original_ai_microseconds",0,progress_microseconds(end.QuadPart-begin.QuadPart),GetCurrentThreadId());
    log_event("progress_ai_span",start_ms,static_cast<unsigned>(GetTickCount64()),GetCurrentThreadId());
#ifndef NO_RUNTIME_LOG
    log_event("progress_ai_span_us",progress_us_since_base(begin.QuadPart),progress_microseconds(end.QuadPart-begin.QuadPart),
              static_cast<unsigned>(progress_tail_us));
    // local357: one force's AI root (its own thread): army = wall ms, value = this thread's CPU ms, hex = thread id
    log_event("progress_ai_cpu",progress_microseconds(end.QuadPart-begin.QuadPart)/1000u,progress_cpu_ms(cpu_begin,cpu_end),GetCurrentThreadId());
#endif
    const char *names[]={"progress_force_microseconds","progress_district_microseconds","progress_army_microseconds"};
    for(unsigned phase=0;phase<3;++phase)log_event(names[phase],sample.calls[phase],progress_microseconds(sample.ticks[phase]),GetCurrentThreadId());
#ifndef NO_RUNTIME_LOG
    if(diagnostic_logging && progress_native_geometry) {
        const LONG day=log_day;
        if(day>=0 && distance_shadow_day!=day && InterlockedExchange(&distance_shadow_day,day)!=day)distance_shadow(day);
    }
    LARGE_INTEGER tail;QueryPerformanceCounter(&tail);
    InterlockedExchange(&progress_tail_us,static_cast<LONG>(progress_microseconds(tail.QuadPart-end.QuadPart)));
#endif
}
struct ProgressNativeCode {CodeLink distance,ai,phases[3];};
static bool progress_native_guards_match() {
    return !ga::mcmp(image,GA_2ACB80,0,progress_distance_bytes,sizeof(progress_distance_bytes)) &&
           !ga::mcmp(image,GA_4403E0,0,progress_ai_entry_bytes,sizeof(progress_ai_entry_bytes)) &&
           !ga::mcmp(image,GA_440450,0,progress_force_call_bytes,16) &&
           !ga::mcmp(image,GA_4404D0,0,progress_district_call_bytes,16) &&
           !ga::mcmp(image,GA_440870,0,progress_army_call_bytes,16);
}
static bool prepare_progress_native(ProgressNativeCode &code,Obj relay) {
    if(!progress_native_guards_match())return false;
    // Distance: MOV R10D,EDX (3) + MOV EAX,imm32 (5).
    // AI: MOV RAX,RSP (3) + PUSH RBP (1) + PUSH R12 (2).
    // Complete instructions, no relative operands; FF25 jumps preserve GPRs.
    static_assert(sizeof(progress_kernel_bytes)<=128,"Distance relay/gate overlap");
    memcpy(relay,progress_kernel_bytes,sizeof(progress_kernel_bytes));
    memcpy(relay+128,progress_distance_bytes,8);absolute_jump(relay+136,image+GA(GA_2ACB88));
    original_progress_distance=reinterpret_cast<ProgressDistance>(relay+128);
    Obj coordinates=reinterpret_cast<Obj>(progress_grid.coordinates);
    Obj original=relay+128;
    memcpy(relay+progress_kernel_coordinates_offset,&coordinates,sizeof(coordinates));
    memcpy(relay+progress_kernel_original_offset,&original,sizeof(original));
    absolute_jump(relay+192,reinterpret_cast<void *>(&progress_native_ai));
    memcpy(relay+224,progress_ai_entry_bytes,6);
    // A memory JMP FF25 is recognized as an epilog by the x64 unwinder. These
    // PUSHs are not undone here, so use a volatile-register branch instead.
    relay[230]=0x49;relay[231]=0xBB;
    Obj continuation=image+GA(GA_4403E6);memcpy(relay+232,&continuation,8);
    relay[240]=0x41;relay[241]=0xFF;relay[242]=0xE3;
    original_progress_ai=reinterpret_cast<ProgressAi>(relay+224);
    if(!prepare_link(code.distance,GA(GA_2ACB80),0xE9,relay) || !prepare_link(code.ai,GA(GA_4403E0),0xE9,relay+192))return false;
    memset(code.distance.modified+5,0x90,3);code.ai.modified[5]=0x90;
    // The original gate executes two nonvolatile PUSHs. Register their unwind
    // information so exceptions/profiling inside this small prolog are valid.
    auto runtime=reinterpret_cast<RUNTIME_FUNCTION *>(relay+256);
    runtime->BeginAddress=224;runtime->EndAddress=243;runtime->UnwindData=272;
    const unsigned char unwind[]={1,6,2,0,6,0xC0,4,0x50};
    memcpy(relay+272,unwind,sizeof(unwind));
    const unsigned calls[]={GA(GA_440455),GA(GA_4404D2),GA(GA_440878)};
    const ProgressPhase wrappers[]={progress_force,progress_district,progress_army};
    for(unsigned phase=0;phase<3;++phase) {
        Obj stub=relay+288+phase*32;absolute_jump(stub,reinterpret_cast<void *>(wrappers[phase]));
        if(!prepare_link(code.phases[phase],calls[phase],0xE8,stub))return false;
    }
    return true;
}
static void restore_progress_native(ProgressNativeCode &code) {
    InterlockedExchange(&progress_native_active,0);
    for(unsigned phase=3;phase>0;--phase)restore_link(code.phases[phase-1]);
    restore_link(code.ai);restore_link(code.distance);
}
static bool publish_progress_native(ProgressNativeCode &code) {
    if(progress_native_geometry && !publish_link(code.distance)) {restore_progress_native(code);return false;}
    if(progress_native_profile) {
        if(!publish_link(code.ai)) {restore_progress_native(code);return false;}
        for(unsigned phase=0;phase<3;++phase)if(!publish_link(code.phases[phase])) {restore_progress_native(code);return false;}
    }
    InterlockedExchange(&progress_native_active,1);return true;
}
static bool install_progress_native() {
    // Switched by [performance] distance (caller). The old [progress_native] enabled / reuse_log_handle
    // duplicates are no longer read (2026-11-03); [diagnostics] reuse_handle is loaded with the log settings.
    log_event("progress_log_handle_reuse",0,reuse_log_handle?1:0);
    progress_native_profile=diagnostic_logging && dev_group() && mod_setting(L"progress_native",L"profile",0,L"progress_native.ini")!=0;
#ifdef RUNTIME_COST_PROFILE
    if(costprofile::on)progress_native_profile=true;
#endif
    // 2026-12-09 게임 렉 제거: [progress_native] geometry was a second switch for this same distance hook (retired, not read).
    progress_native_geometry=mod_features.distance;
    if(!progress_native_guards_match()) {log_event("progress_native_guard_rejected");return false;}
    if(!QueryPerformanceFrequency(&progress_clock_frequency) || progress_clock_frequency.QuadPart<=0)return false;
    progress_grid.initialize();
    Obj relay=allocate_near(image+GA(GA_2ACB80));if(!relay)return false;
    ProgressNativeCode code;
    if(!prepare_progress_native(code,relay)) {VirtualFree(relay,0,MEM_RELEASE);return false;}
    DWORD old;
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old)) {VirtualFree(relay,0,MEM_RELEASE);return false;}
    if(!FlushInstructionCache(GetCurrentProcess(),relay,384)) {VirtualFree(relay,0,MEM_RELEASE);return false;}
    if(!RtlAddFunctionTable(reinterpret_cast<RUNTIME_FUNCTION *>(relay+256),1,reinterpret_cast<DWORD64>(relay))) {
        VirtualFree(relay,0,MEM_RELEASE);return false;
    }
    // After any publication attempt retain the tiny relay: a game thread may
    // already be inside it. AI falls back to its gate; the distance kernel is
    // pure/equivalent even if an in-flight call finishes after entry rollback.
    progress_relay=relay;
#ifndef NO_RUNTIME_LOG
    // local346: QPC base of progress_ai_span_us with its UTC wall time; relay address for WPR samples in the kernel
    FILETIME wall;QueryPerformanceCounter(&progress_qpc_base);GetSystemTimePreciseAsFileTime(&wall);
#endif
    if(!publish_progress_native(code)) {log_event("progress_native_publish_rejected");return false;}
#ifndef NO_RUNTIME_LOG
    if(progress_native_profile) {
        log_event("progress_qpc_base",static_cast<unsigned>(progress_qpc_base.QuadPart&0xFFFFFFFF),
                  static_cast<unsigned>(static_cast<unsigned long long>(progress_qpc_base.QuadPart)>>32),
                  static_cast<unsigned>(progress_clock_frequency.QuadPart));
        log_event("progress_qpc_wall",wall.dwLowDateTime,wall.dwHighDateTime,0);
        const auto address=reinterpret_cast<unsigned long long>(relay);
        log_event("progress_relay_address",static_cast<unsigned>(address&0xFFFFFFFF),static_cast<unsigned>(address>>32),384);
    }
#endif
    log_event("progress_native_hooks_installed",progress_native_geometry?48400:0,progress_native_profile?1:0,(progress_native_geometry?1:0)+(progress_native_profile?4:0));return true;
}
// 2026-12-09 strategy_chain (perf1209-2: user 「영웅난무에서 너무느려」, counter-proposal 「세력 사이 대기 줄이기」 → 「진행해」). Part of
// [groups] performance 「게임 렉 제거」, no key of its own. The state manager 573040 runs once per frame (frame driver 14C5E0, its only
// caller, CALL 14C829). It applies the queued state commands (+0x30 count, +0x40 {int kind, state}: 124A0 queues kind 1 = pop, 434AF0
// kind 0 = push) once no state's busy query (slot 6, 5727C0) holds them, then updates the stack (+0x10 count, +0x20 array) bottom to top,
// one pool job per state that it waits for (lambda vtable 1400B80, invoke slot 1400B90 = 5747F0: the state's slot 5 update when its busy
// query is 0 and +0x68 is 0), and returns as soon as an update queued a new command. So a computer force hands the strategy phase to the
// next one in two more frames: force A's COtherStrategyState (vtable 13DA440, update 44DD30) sees its AI job done and queues its pop; the
// next frame pops it and CStrategyState (vtable 13DA3B8, update 44E8B0), on top again, queues the push of force B's COtherStrategyState;
// the frame after pushes it and B submits its AI job (local496 영웅난무 run, 38 forces: median 62 ms from one force's AI end to the next
// submit, frames of 23-30 ms).
// When 573040 returns with exactly that one command queued (the pop of a COtherStrategyState sitting on CStrategyState, or the push of a
// COtherStrategyState onto CStrategyState) and no state has an update job in flight (+0x50), the same frame calls 573040 again, at most
// twice (strategy_chain.h). In such an extra pass the update job runs only for the state on top, and only when that pass applied the
// command (+0x30 is 0 at update time): CRootState (input devices), CMotorGameState, CGameState (screen, BGM) and every other state below
// keep exactly one update per real frame. A pass that changed nothing ends the chain for this frame. The strategy states see the same
// commands and updates in the same order, in fewer frames; the 4065D0/4065C0 sound-queue flush of each pass plays queued sounds a frame
// earlier. local347-348's version (no hold, alternating days) always refused because those three states update every frame (removed 12-01).
namespace strategy_chain {
static CallLink link;
static volatile LONG active;
static Obj volatile extra_manager;   // set by frame() on the frame thread for one extra pass, read by update_job on the pool threads
using Manager=unsigned long long(__fastcall *)(Obj,unsigned long long,unsigned long long,unsigned long long);
using Job=void(__fastcall *)(Obj);
static strategy_chain_core::Ids ids() {   // the two vtables from their slot 5 (update) rows
    const uintptr_t base=reinterpret_cast<uintptr_t>(image);
    return {base+GA(GA_13DA3E0)-0x28,base+GA(GA_13DA468)-0x28};
}
static strategy_chain_core::Verdict judge(Obj manager) {
    __try {return strategy_chain_core::judge(manager,ids());}
    __except(EXCEPTION_EXECUTE_HANDLER) {strategy_chain_core::Verdict v;v.reason=strategy_chain_core::kFault;return v;}
}
static strategy_chain_core::Shape shape(Obj manager) {
    __try {return strategy_chain_core::shape(manager);}
    __except(EXCEPTION_EXECUTE_HANDLER) {return strategy_chain_core::Shape{};}
}
#ifndef NO_RUNTIME_LOG
// Diagnostics ([diagnostics] enabled): strategy_chain_frame for every hand-over the first check accepted (steps landed | stop reason << 8
// | first step << 16, tick on the strat_state clock, stack size); strategy_chain_day once a day (day, chained pops | pushes << 16, passes
// that changed nothing | refusals for a job in flight << 10 | several commands under a strategy state << 20, 10 bits each);
// strategy_chain_jobs once a day (day, update jobs run in extra passes, jobs held back); strategy_chain_stack for the first two chained
// hand-overs of a run (index | size << 8, vtable rva, +0x68 | +0x6c << 16); strategy_chain_other for another shape or several commands with
// a strategy state on top (first 16 a day: reason | kind << 8 | count << 16, top vtable rva, subject vtable rva).
static LONG stat_day=-1;
static unsigned pops,pushes,no_progress,in_flight,several,other_lines,stack_dumps;
static volatile LONG jobs_run,jobs_held;
static unsigned cap10(unsigned n) {return n<0x3FF?n:0x3FF;}
static unsigned rva_of(const unsigned char *state) {
    __try {
        const uintptr_t vt=strategy_chain_core::vtable(state),base=reinterpret_cast<uintptr_t>(image);
        return vt>=base?static_cast<unsigned>(vt-base):0;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return 0;}
}
static void day_roll() {
    const LONG day=log_day;
    if(day==stat_day)return;
    const unsigned run=static_cast<unsigned>(InterlockedExchange(&jobs_run,0)),held=static_cast<unsigned>(InterlockedExchange(&jobs_held,0));
    if(stat_day>=0 && (pops || pushes || no_progress || in_flight || several)) {
        log_event("strategy_chain_day",static_cast<unsigned>(stat_day),(pops&0xFFFF)|(pushes<<16),cap10(no_progress)|(cap10(in_flight)<<10)|(cap10(several)<<20));
        log_event("strategy_chain_jobs",static_cast<unsigned>(stat_day),run,held);
    }
    stat_day=day;pops=pushes=no_progress=in_flight=several=other_lines=0;
}
static void dump_stack(Obj manager) {
    __try {
        const unsigned long long n=strategy_chain_core::u64(manager,strategy_chain_core::kCount);
        const unsigned char *states=strategy_chain_core::ptr(manager,strategy_chain_core::kStates);
        for(unsigned long long i=0;i<n && i<64;++i) {
            const unsigned char *s=strategy_chain_core::ptr(states,static_cast<unsigned>(i*8));
            log_event("strategy_chain_stack",static_cast<unsigned>(i|(n<<8)),rva_of(s),
                      (static_cast<unsigned>(strategy_chain_core::u64(s,strategy_chain_core::kHeld))&0xFFFF)|
                      (static_cast<unsigned>(strategy_chain_core::u64(s,strategy_chain_core::kFade))<<16));
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
}
static void note(Obj manager,const strategy_chain_core::Verdict &v,unsigned) {
    if(!diagnostic_logging)return;
    day_roll();
    using namespace strategy_chain_core;
    if(v.reason==kChain) {
        if(v.step==1)++pops;else ++pushes;
        if(stack_dumps<2) {++stack_dumps;dump_stack(manager);}
        return;
    }
    if(v.reason==kInFlight) {++in_flight;return;}
    if(v.reason!=kShape && v.reason!=kSeveral)return;
    const unsigned top=rva_of(v.top);
    if(top!=GA(GA_13DA3E0)-0x28 && top!=GA(GA_13DA468)-0x28)return;   // no strategy state on top: not a hand-over
    if(v.reason==kSeveral)++several;
    if(other_lines<16) {
        ++other_lines;
        log_event("strategy_chain_other",v.reason|((static_cast<unsigned>(v.kind)&0xFF)<<8)|(v.pending<<16),rva_of(v.top),rva_of(v.subject));
    }
}
static void note_frame(Obj manager,unsigned result) {
    if(!diagnostic_logging || !(result>>16))return;   // the first check saw no strategy hand-over
    if(((result>>8)&0xFF)==strategy_chain_core::kNoProgress)++no_progress;
    log_event("strategy_chain_frame",result,static_cast<unsigned>(GetTickCount64()),static_cast<unsigned>(shape(manager).size));
}
#else
static void note(Obj,const strategy_chain_core::Verdict &,unsigned) {}
static void note_frame(Obj,unsigned) {}
#endif
// Invoke slot of 573040's update job: outside an extra pass it is 5747F0 unchanged.
static void __fastcall update_job(Obj job) {
    const Obj manager=extra_manager;
    if(manager) {
        bool run=false;
        __try {run=strategy_chain_core::allow_update(manager,strategy_chain_core::job_state(job));}
        __except(EXCEPTION_EXECUTE_HANDLER) {run=false;}
#ifndef NO_RUNTIME_LOG
        InterlockedIncrement(run?&jobs_run:&jobs_held);
#endif
        if(!run)return;
    }
    fn<Job>(GA(GA_5747F0))(job);
}
struct Ops {
    Obj manager;unsigned long long b,c,d,r;
    strategy_chain_core::Verdict judge() const {return strategy_chain::judge(manager);}
    strategy_chain_core::Shape shape() const {return strategy_chain::shape(manager);}
    void note(const strategy_chain_core::Verdict &v,unsigned extra) const {strategy_chain::note(manager,v,extra);}
    void pass() {
        const Manager original=fn<Manager>(GA(GA_573040));
        auto call=[&] {r=original(manager,b,c,d);};
        strategy_chain_core::guarded_pass(extra_manager,manager,call);
    }
};
static unsigned long long __fastcall frame(Obj manager,unsigned long long b,unsigned long long c,unsigned long long d) {
    Ops ops{manager,b,c,d,fn<Manager>(GA(GA_573040))(manager,b,c,d)};
    if(active && manager)note_frame(manager,strategy_chain_core::run(ops));
    return ops.r;
}
static bool install() {
    const unsigned site=GA(GA_14C829),target=GA(GA_573040);
    int delta=0;if(site)memcpy(&delta,image+site+1,4);
    bool ok=site && target && GA(GA_1400B90) && GA(GA_5747F0) && GA(GA_13DA3E0) && GA(GA_13DA468) &&
            image[site]==0xE8 && site+5+static_cast<unsigned>(delta)==target;
    Obj relay=ok?allocate_near(image+site):nullptr;
    if(!relay) {log_event("strategy_chain_rejected",ok?1u:0u,site,0);return false;}
    absolute_jump(relay,reinterpret_cast<void *>(&frame));
    DWORD old;
    ok=VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) && FlushInstructionCache(GetCurrentProcess(),relay,16);
    // The job slot first: with no extra pass it only forwards to 5747F0 (refused when another mod changed it). Then the CALL.
    const bool slot=ok && patch_pointer(GA(GA_1400B90),GA(GA_5747F0),reinterpret_cast<void *>(&update_job));
    InterlockedExchange(&active,1);   // before the CALL is published: frame() only runs once it is
    ok=slot && call_prepare(link,site,relay) && call_publish(link);
    if(!ok) {
        InterlockedExchange(&active,0);call_restore(link);
        if(slot)restore_pointer(GA(GA_1400B90),GA(GA_5747F0),reinterpret_cast<void *>(&update_job));
    }
    log_event(ok?"strategy_chain_installed":"strategy_chain_rejected",ok?2u:3u,slot?1u:0u,0);
    return ok;
}
}

// compat1212-18 (lag1212 CPU trace, user 2026-12-12 「렉도 엄청심해」): the integrated patch's IC 2번 자동 인사 calls 2AEC00 (distance
// between two cities) for every officer when progress starts (44F281). Without the city table 142147F38 - which the original builds
// only while the 탐색 screen is open (2CF820 on enter, 2FCE60 on leave) - every call is a full 2B0CB0 route search: two frames of
// 2.4 s and 2.6 s in that run. Calls returning into SAN14_IntegratedConvenience.dll only are answered from the same table
// (ic_distance_table.h, the 2CF820 constants); every other caller, and any id outside 1..61, runs the original. The game global is
// never touched (force AI threads call 2AEC00 too, 1F2630 / 1F3F50). IC compares the 2AEC00 body at start, so this publishes from
// the IC late worker only (native_adapter.cpp ic_late_publish), with [performance] on, and passes through when the switch is off.
namespace ic_distance {
static CodeLink link;
static Obj gate;
static uintptr_t ic_low,ic_high;
static volatile LONG answered,passed;
using Distance=unsigned(__fastcall *)(Obj,Obj);
// compat1212-19 diagnosis (local568 played: no ic_distance_answered at all, yet day_c00_events still 2.8 s): every call we do not
// answer is timed; a call over 20 ms logs who called (EXE rva, or IC offset with 0x80000000) so the next run shows which path pays the
// route search. Logs are capped (64 slow lines; the first passing call of each kind once).
static volatile LONG slow_logged,first_kind[3];
static LARGE_INTEGER qpc_rate;
static unsigned timed(Distance original,Obj from,Obj to,uintptr_t back,unsigned kind) {
    LARGE_INTEGER t0,t1;QueryPerformanceCounter(&t0);
    const unsigned value=original(from,to);
    QueryPerformanceCounter(&t1);
    const unsigned k=kind&3u;
    const unsigned where=back>=ic_low && back<ic_high?0x80000000u|static_cast<unsigned>(back-ic_low):
        back>=reinterpret_cast<uintptr_t>(image) && back<reinterpret_cast<uintptr_t>(image)+0x4000000?static_cast<unsigned>(back-reinterpret_cast<uintptr_t>(image)):0xFFFFFFFFu;
    const unsigned ids=(from?*reinterpret_cast<unsigned short *>(from+0x4E):0u)*10000u+(to?*reinterpret_cast<unsigned short *>(to+0x4E):0u);
    const unsigned us=qpc_rate.QuadPart?static_cast<unsigned>((t1.QuadPart-t0.QuadPart)*1000000/qpc_rate.QuadPart):0u;
#ifndef NO_RUNTIME_LOG
    if(k<3 && !InterlockedExchange(&first_kind[k],1))log_event("ic_distance_first",where,us,k*100000000u+ids);
    if(us>=20000 && InterlockedIncrement(&slow_logged)<=64)log_event("ic_distance_slow",where,us,k*100000000u+ids);
#else
    (void)k;(void)where;(void)ids;(void)us;
#endif
    return value;
}
static unsigned __fastcall distance(Obj from,Obj to) {
    const auto back=reinterpret_cast<uintptr_t>(_ReturnAddress());
    const Distance original=reinterpret_cast<Distance>(gate);
    const bool from_ic=back>=ic_low && back<ic_high;
    if(!from_ic || !mod_features.strategy_chain || !from || !to)return timed(original,from,to,back,from_ic?1u:0u);
    const unsigned a=*reinterpret_cast<unsigned short *>(from+0x4E),b=*reinterpret_cast<unsigned short *>(to+0x4E);
    if(a<1 || a>61 || b<1 || b>61) {InterlockedIncrement(&passed);return timed(original,from,to,back,2u);}
    const LONG n=InterlockedIncrement(&answered);
#ifndef NO_RUNTIME_LOG
    if(n==1 || !(n&1023))log_event("ic_distance_answered",static_cast<unsigned>(n),static_cast<unsigned>(passed),a*100+b);
#else
    (void)n;
#endif
    return ic_distance_data::kTable[(a-1)*61+(b-1)];
}
static volatile bool kIcDistanceGivenUp=true;   // volatile: no C4702 on the dead path
static void install() {
    // compat1212-24 (사용자 「논공가챠 말고는 겹치는 코드 싹다 우리가 포기」): this IC compat hook is given up; kept compiled for the fixture.
    if(kIcDistanceGivenUp)return;
    if(!mod_features.strategy_chain || link.published)return;
    HMODULE ic=GetModuleHandleW(L"SAN14_IntegratedConvenience.dll");
    MODULEINFO info{};
    if(!ic || !GetModuleInformation(GetCurrentProcess(),ic,&info,sizeof(info))) {log_event("ic_distance_skipped",1,0,0);return;}
    static const unsigned char prologue[6]={0x40,0x57,0x48,0x83,0xEC,0x50};
    const unsigned rva=GA(GA_2AEC00);
    if(!rva || memcmp(image+rva,prologue,sizeof(prologue))) {log_event("ic_distance_skipped",2,rva,image[rva]);return;}
    Obj relay=allocate_near(image+rva);
    if(!relay) {log_event("ic_distance_skipped",3,0,0);return;}
    absolute_jump(relay,reinterpret_cast<void *>(&distance));
    gate=relay+32;memcpy(gate,prologue,sizeof(prologue));absolute_jump(gate+sizeof(prologue),image+rva+sizeof(prologue));
    ic_low=reinterpret_cast<uintptr_t>(info.lpBaseOfDll);ic_high=ic_low+info.SizeOfImage;
    QueryPerformanceFrequency(&qpc_rate);
    DWORD old;
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),relay,64) ||
       !prepare_link(link,rva,0xE9,relay) || !publish_link(link)) {log_event("ic_distance_skipped",4,0,0);return;}
    log_event("ic_distance_installed",rva,static_cast<unsigned>(info.SizeOfImage),0);
}
}
