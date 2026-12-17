// [diagnostics] cost_profile only (2026-10-25, user: 0-day wait after 전략중 in 영웅난무). Times the
// original face setter 1B91E0(face node, person) at each of its 7 direct call sites; results go to the
// function_cost CSV as face_1B91E0_<site> (calls, total, max per 1 s window). No behaviour change.
// Evidence (REA carrier REA_Analysis/turnstart_20261025, (근거: 1a4a447d 이전 기록, docs/HISTORY.md)): 1B91E0 sets five face
// images (sizes 7/0x10/0x18/0x1E/0x20) through 9307B0; CPU samples of the 0-day wait put ~0.9 s of
// 4.7 s in its 9307B0->930840->872170->8A6DE0->8AB113 path. Army flag panels reach it via 1B3523.
// Sites (caller): 1990EF/199203 (198FA0), 199727 (1995E0), 19A0A1/19A0C1 (19A080), 1A95CB (1A957D
// chunk), 1B3523 (1B3450). Args: RCX, RDX only (1B91E0 prologue); callers ignore RAX.
#include "game_addresses.h"
#include <tlhelp32.h>
#ifndef PSAPI_VERSION
#define PSAPI_VERSION 2
#endif
#include <psapi.h>
#include "pc_speed_probe.h"
namespace face_timing {
static const unsigned kFace=GA(GA_1BA4E0),kSites[7]={GA(GA_19A3BF),GA(GA_19A4D3),GA(GA_19A9F7),GA(GA_19B371),GA(GA_19B391),GA(GA_1AA8CB),GA(GA_1B4823)};
using Face=void(__fastcall *)(Obj,Obj);
static void __fastcall s0(Obj f,Obj p) {COST_SCOPE("face_1B91E0_1990EF");fn<Face>(kFace)(f,p);}
static void __fastcall s1(Obj f,Obj p) {COST_SCOPE("face_1B91E0_199203");fn<Face>(kFace)(f,p);}
static void __fastcall s2(Obj f,Obj p) {COST_SCOPE("face_1B91E0_199727");fn<Face>(kFace)(f,p);}
static void __fastcall s3(Obj f,Obj p) {COST_SCOPE("face_1B91E0_19A0A1");fn<Face>(kFace)(f,p);}
static void __fastcall s4(Obj f,Obj p) {COST_SCOPE("face_1B91E0_19A0C1");fn<Face>(kFace)(f,p);}
static void __fastcall s5(Obj f,Obj p) {COST_SCOPE("face_1B91E0_1A95CB");fn<Face>(kFace)(f,p);}
static void __fastcall s6(Obj f,Obj p) {COST_SCOPE("face_1B91E0_1B3523");fn<Face>(kFace)(f,p);}
static CallLink links[7];
// local159 (user 2026-11-14 "내정때문이라면 내정쪽 우리 모드에도 호출기달고 원작에도 달아서 원인 알아보자"): the 순-boundary stutter is
// one long original day frame (speed_frame:native 89-122 ms, nearly all outside the mod's scopes). Each case call of the day frame
// 44DEE0 (San14Sim/docs/orig/rules_time.md 2절) and the per-순 / month calls (305390 children, 2593E0, 42FDC0) get a timing wrapper
// at its E8 site, so the function_cost CSV and the long-frame record (native_cost_profile.h) name the original stage. The wrappers
// pass eight integer arguments and RAX through unchanged (no target takes float arguments or more than five arguments; 2BE030,
// with more, is left out). A site that is not the expected E8 (another hook owns it, e.g. 44E50D speed_buttons, 44E7D0 the
// season engine) is skipped and logged. Diagnostic builds with [diagnostics] cost_profile=1 only; no behaviour change.
struct DaySite {unsigned site,target;};
static const DaySite kDay[]={
    {GA(GA_44E332),GA(GA_2035D0)},{GA(GA_44E34D),GA(GA_4048D0)},{GA(GA_44E36A),GA(GA_405A40)},{GA(GA_44E37D),GA(GA_457C90)},
    {GA(GA_44E38F),GA(GA_458520)},{GA(GA_44E399),GA(GA_2E38E0)},{GA(GA_44E3A3),GA(GA_2E3BC0)},{GA(GA_44E3B6),GA(GA_2CCC60)},
    {GA(GA_44E3F7),GA(GA_2B2390)},{GA(GA_44E4B0),GA(GA_2DC550)},{GA(GA_44E4F6),GA(GA_43C9F0)},{GA(GA_44E517),GA(GA_303020)},
    {GA(GA_44E52A),GA(GA_2EA1D0)},{GA(GA_44E545),GA(GA_17B9E0)},{GA(GA_44E560),GA(GA_18F9D0)},{GA(GA_44E56A),GA(GA_28A890)},
    {GA(GA_44E57D),GA(GA_2EABE0)},{GA(GA_44E587),GA(GA_2FF450)},{GA(GA_44E59B),GA(GA_272720)},{GA(GA_44E5C8),GA(GA_2BDFB0)},
    {GA(GA_44E647),GA(GA_2A3CF0)},{GA(GA_44E650),GA(GA_2A3510)},{GA(GA_44E6E2),GA(GA_2E6BD0)},{GA(GA_44E6F4),GA(GA_18FB90)},
    {GA(GA_44E706),GA(GA_43E660)},{GA(GA_44E715),GA(GA_43F4C0)},{GA(GA_44E71C),GA(GA_4512A0)},{GA(GA_44E723),GA(GA_2901A0)},
    {GA(GA_44E728),GA(GA_301AF0)},{GA(GA_44E72F),GA(GA_2902C0)},{GA(GA_44E736),GA(GA_276250)},{GA(GA_44E743),GA(GA_2FEE70)},
    {GA(GA_44E74A),GA(GA_2D4630)},
    {GA(GA_431824),GA(GA_305390)},{GA(GA_30554D),GA(GA_297070)},{GA(GA_305555),GA(GA_27BF90)},{GA(GA_30555F),GA(GA_303240)},
    {GA(GA_3055A9),GA(GA_2E9640)},{GA(GA_44CC1D),GA(GA_2593E0)},{GA(GA_44ECFF),GA(GA_42FDC0)},
    {GA(GA_44DD5F),GA(GA_572670)},{GA(GA_44DE78),GA(GA_934D60)},{GA(GA_44DDE6),GA(GA_935D40)},
    {GA(GA_43CA75),GA(GA_2B69C0)},{GA(GA_43CAEC),GA(GA_574750)},
    // 2026-12-09 hl1209-3 (user 「진단판 먼저 만들어봐」): inside the movement step 2DB9A0 (case 8, 2DC550 -> 2DB9A0, 12 times a day
    // per army) and its movement points 26AB00 = int(100 x mobility 2B2550 / (100 + ZOC 2B7BC0)) (San14Library rules_movement.md 5-6).
    // 2B2550's own call 26AB48 belongs to the combat DLL's sortie_movement link, so mobility = 26AB00 minus its ZOC call.
    {GA(GA_2DB9FC),GA(GA_2F1AC0)},{GA(GA_2DBA04),GA(GA_2B7450)},{GA(GA_2DBA6D),GA(GA_303EA0)},{GA(GA_2DBA75),GA(GA_26AB00)},
    {GA(GA_2DBA85),GA(GA_303590)},{GA(GA_26AB61),GA(GA_2B7BC0)},
    // s65 (refactor1214-38): the player's turn starts with two modal waits in 458380 (CReportWaitState, then CReportDisplayState); one run
    // stood there about 65 ms, another about 250 ms. turn_report_wait names the half that differs.
    {GA(GA_458442),GA(GA_574750)},{GA(GA_458493),GA(GA_574750)}};
constexpr unsigned kDayCount=sizeof(kDay)/sizeof(kDay[0]);
using Any8=uint64_t(__fastcall *)(uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
static volatile DWORD logic_thread;   // thread of the day frame 44DEE0 (render-stall sampler role 2)
#define DAY_SITE(i,name) static uint64_t __fastcall d##i(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f,uint64_t g,uint64_t h) \
    {COST_PROBE(name);logic_thread=GetCurrentThreadId();return reinterpret_cast<Any8>(image+kDay[i].target)(a,b,c,d,e,f,g,h);}
DAY_SITE(0,"day_c00_events_2035D0") DAY_SITE(1,"day_c01_pre_4048D0") DAY_SITE(2,"day_c01_turn_block_405A40") DAY_SITE(3,"day_c02_status_457C90")
DAY_SITE(4,"day_c02_extra_458520") DAY_SITE(5,"day_c03_duel_cmd_2E38E0") DAY_SITE(6,"day_c04_orders_2E3BC0") DAY_SITE(7,"day_c05_duel_2CCC60")
DAY_SITE(8,"day_c07_collect_2B2390") DAY_SITE(9,"day_c08_move_2DC550") DAY_SITE(10,"day_c09_appear_43C9F0") DAY_SITE(11,"day_c0b_paint_303020")
DAY_SITE(12,"day_c0c_take_2EA1D0") DAY_SITE(13,"day_c0d_combat_17B9E0") DAY_SITE(14,"day_c0e_facility_18F9D0") DAY_SITE(15,"day_c0f_build_start_28A890")
DAY_SITE(16,"day_c10_build_2EABE0") DAY_SITE(17,"day_c11_traits_2FF450") DAY_SITE(18,"day_c12_morale_272720") DAY_SITE(19,"day_c13_wounded_2BDFB0")
DAY_SITE(20,"day_c14_fire_2A3CF0") DAY_SITE(21,"day_c14_fire_2A3510") DAY_SITE(22,"day_c15_demolish_2E6BD0") DAY_SITE(23,"day_c16_attack_18FB90")
DAY_SITE(24,"day_c17_fire_damage_43E660") DAY_SITE(25,"day_c18_poison_43F4C0") DAY_SITE(26,"day_c19_capture_4512A0") DAY_SITE(27,"day_c1a_list_2901A0")
DAY_SITE(28,"day_c1a_list_301AF0") DAY_SITE(29,"day_c1b_cleanup_2902C0") DAY_SITE(30,"day_c1c_options_276250") DAY_SITE(31,"day_c1d_traits_2FEE70")
DAY_SITE(32,"day_c1e_misc_2D4630")
DAY_SITE(33,"xun_city_305390") DAY_SITE(34,"xun_district_297070") DAY_SITE(35,"xun_27BF90") DAY_SITE(36,"xun_training_303240")
DAY_SITE(37,"xun_repair_2E9640") DAY_SITE(38,"xun_orders_2593E0") DAY_SITE(39,"month_events_42FDC0")
DAY_SITE(45,"move_pre_2F1AC0") DAY_SITE(46,"move_target_2B7450") DAY_SITE(47,"move_repath_303EA0") DAY_SITE(48,"move_points_26AB00")
DAY_SITE(49,"move_step_303590") DAY_SITE(50,"move_zoc_2B7BC0")
#undef DAY_SITE
// local329 (user 2026-11-24 "전략중이 좀 느린데" -> "둘다"): the computer forces' strategy turns. Each force has a
// COtherStrategyState whose per-frame update 44DD30 (San14Sim/docs/orig/ai/schedule.md) acts only while it is the top of the
// state stack (572670, CALL 44DD5F), submits the force AI job (934D60, CALL 44DE78), polls it every frame and finishes it
// (935D40, CALL 44DDE6) before popping itself. local328 run: the strategy phase took ~3.7 s for ~1.4 s of force AI work. These
// wrappers log, on the GetTickCount64 clock of day_stage, when the top of the stack changes (another state = its vtable RVA),
// each submit and each finish, so the time between forces gets a name. They call the original once with the same
// registers and return its RAX; the only extra game call is 11040 (the state-stack getter 572670 itself calls). Diagnostic only.
static Obj strat_last_top;
static uintptr_t strat_top_vtable(unsigned &count) {
    count=0;
    __try {
        Obj stack=reinterpret_cast<Obj(__fastcall *)()>(image+GA(GA_11040))();
        if(!stack)return 0;
        const unsigned long long n=*reinterpret_cast<unsigned long long *>(stack+0x10);
        if(!n || n>64)return 0;
        count=static_cast<unsigned>(n);
        Obj top=*reinterpret_cast<Obj *>(*reinterpret_cast<Obj *>(stack+0x20)+(n-1)*8);
        if(top==strat_last_top)return 1;
        strat_last_top=top;
        const uintptr_t vt=top?*reinterpret_cast<uintptr_t *>(top):0;
        return vt>=reinterpret_cast<uintptr_t>(image)?vt-reinterpret_cast<uintptr_t>(image):2;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return 0;}
}
// local379 (user 2026-12-03 「여전히 전략중에 멈추고」): a state address is reused by the next force, so strat_top_self alone hid which force
// a state served. strat_state logs every change of (state, sub-state +0x470: 0 new, 1 AI job out, 2 이민족 path) with the force number
// (state +0x478 matched in the world force table): army = force | sub-state << 8, value = tick, hex = state low 32 bits. strat_top_self's
// hex gains the same force | sub-state. d40 also keeps the state-manager object (11040, as strat_top_vtable reads it) for the sampler's
// watchdog and names its thread as the logic thread (the day-frame sites do not run while the strategy phase stands).
static volatile Obj strat_stack_cached;static Obj strat_last_state;static unsigned strat_last_sub=~0u;
static unsigned strat_force_number(Obj force) {
    if(!force)return 0;
    __try {Obj w=world();if(!w)return 0;for(unsigned i=1;i<=51;++i)if(pointer(w,0xDF30+i*8)==force)return i;}
    __except(EXCEPTION_EXECUTE_HANDLER) {}
    return 0;
}
static void strat_gate_note(uint64_t state,bool top) {
    if(!diagnostic_logging)return;
    const unsigned tick=static_cast<unsigned>(GetTickCount64());
    if(top) {
        const Obj s=reinterpret_cast<Obj>(state);unsigned sub=0xFF;Obj force=nullptr;
        __try {sub=dword(s,0x470)&0xFFu;force=pointer(s,0x478);} __except(EXCEPTION_EXECUTE_HANDLER) {}
        const bool moved=s!=strat_last_top;
        if(moved || s!=strat_last_state || sub!=strat_last_sub) {
            const unsigned who=strat_force_number(force)|(sub<<8);
            if(moved) {strat_last_top=s;log_event("strat_top_self",static_cast<unsigned>(state),tick,who);}
            strat_last_state=s;strat_last_sub=sub;log_event("strat_state",who,tick,static_cast<unsigned>(state));
        }
        return;
    }
    unsigned count=0;const uintptr_t vt=strat_top_vtable(count);
    if(vt>2)log_event("strat_top_other",static_cast<unsigned>(vt),tick,count);
}
static uint64_t __fastcall d40(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f,uint64_t g,uint64_t h) {
    COST_PROBE("strat_gate_572670");
    const uint64_t r=reinterpret_cast<Any8>(image+kDay[40].target)(a,b,c,d,e,f,g,h);
    if(diagnostic_logging) {
        logic_thread=GetCurrentThreadId();
        if(!strat_stack_cached)strat_stack_cached=reinterpret_cast<Obj(__fastcall *)()>(image+GA(GA_11040))();
    }
    strat_gate_note(a,(r&0xFF)!=0);return r;
}
static uint64_t __fastcall d41(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f,uint64_t g,uint64_t h) {
    COST_PROBE("strat_submit_934D60");
    if(diagnostic_logging)log_event("strat_submit",static_cast<unsigned>(a-0x480),static_cast<unsigned>(GetTickCount64()),0);
    return reinterpret_cast<Any8>(image+kDay[41].target)(a,b,c,d,e,f,g,h);
}
static uint64_t __fastcall d42(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f,uint64_t g,uint64_t h) {
    COST_PROBE("strat_done_935D40");
    if(diagnostic_logging)log_event("strat_done",static_cast<unsigned>(a-0x480),static_cast<unsigned>(GetTickCount64()),0);
    return reinterpret_cast<Any8>(image+kDay[42].target)(a,b,c,d,e,f,g,h);
}
// local335 (user 2026-11-25 "진단 넣어"): the first day after the strategy phase froze the day frame 130-745 ms in case 9
// 43C9F0 (local332 run; 140-180 ms in earlier runs). wait_census: the day thread sleeps in 574750 (CALL 43CAEC), the modal wait
// for the CAppearArmyState 43C9F0 just queued (San14Sim/docs/orig/functions.md: modal answer wait). d43 keeps the number of
// appearing armies (2B69C0's return, CALL 43CA75); d44 times the wait and counts the Presents during it with the longest
// gap between two Presents (as seen by the render-stall sampler): appear_wait (armies, wait us, presents | longest gap ms
// << 16) and appear_wait_tick (GetTickCount64 at the end, the clock of render_stall rows, whose gap stacks show what the
// render thread did). Many short frames = the state itself lasts long; few frames with a long gap = the render thread
// stalled. Original calls unchanged; diagnostic only.
static unsigned appear_armies;static volatile LONG64 present_count,present_gap_max;   // written by stall_sampler::run
static uint64_t __fastcall d43(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f,uint64_t g,uint64_t h) {
    const uint64_t r=reinterpret_cast<Any8>(image+kDay[43].target)(a,b,c,d,e,f,g,h);
    appear_armies=static_cast<unsigned>(r);return r;
}
// One modal wait through 574750: its length in us, the Presents during it (low 16 bits) and their longest gap in ms (high 16).
static uint64_t timed_wait(unsigned site,unsigned &wait_us,unsigned &shown,uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f,uint64_t g,uint64_t h) {
    LARGE_INTEGER t0,t1,fq;QueryPerformanceCounter(&t0);
    const LONG64 presents=InterlockedCompareExchange64(&face_timing::present_count,0,0);InterlockedExchange64(&face_timing::present_gap_max,0);
    const uint64_t r=reinterpret_cast<Any8>(image+kDay[site].target)(a,b,c,d,e,f,g,h);
    QueryPerformanceCounter(&t1);QueryPerformanceFrequency(&fq);
    const LONG64 frames=InterlockedCompareExchange64(&face_timing::present_count,0,0)-presents;
    const LONG64 gap=fq.QuadPart?InterlockedCompareExchange64(&face_timing::present_gap_max,0,0)*1000/fq.QuadPart:0;
    const LONG64 us=fq.QuadPart?(t1.QuadPart-t0.QuadPart)*1000000/fq.QuadPart:0;
    wait_us=static_cast<unsigned>(us);shown=static_cast<unsigned>((frames<0xFFFF?frames:0xFFFF)|(gap<0xFFFF?gap:0xFFFF)<<16);
    return r;
}
static uint64_t __fastcall d44(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f,uint64_t g,uint64_t h) {
    COST_PROBE("appear_wait_574750");
    if(!diagnostic_logging)return reinterpret_cast<Any8>(image+kDay[44].target)(a,b,c,d,e,f,g,h);
    unsigned us=0,shown=0;const uint64_t r=timed_wait(44,us,shown,a,b,c,d,e,f,g,h);
    log_event("appear_wait",appear_armies,us,shown);
    log_event("appear_wait_tick",static_cast<unsigned>(GetTickCount64()),appear_armies,0);
    return r;
}
// turn_report_wait: army = 1 CReportWaitState / 2 CReportDisplayState, value = us, hex = presents | longest gap ms << 16.
static uint64_t __fastcall d51(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f,uint64_t g,uint64_t h) {
    COST_PROBE("turn_report_wait_574750");
    if(!diagnostic_logging)return reinterpret_cast<Any8>(image+kDay[51].target)(a,b,c,d,e,f,g,h);
    unsigned us=0,shown=0;const uint64_t r=timed_wait(51,us,shown,a,b,c,d,e,f,g,h);log_event("turn_report_wait",1,us,shown);return r;
}
static uint64_t __fastcall d52(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f,uint64_t g,uint64_t h) {
    COST_PROBE("turn_report_show_574750");
    if(!diagnostic_logging)return reinterpret_cast<Any8>(image+kDay[52].target)(a,b,c,d,e,f,g,h);
    unsigned us=0,shown=0;const uint64_t r=timed_wait(52,us,shown,a,b,c,d,e,f,g,h);log_event("turn_report_wait",2,us,shown);return r;
}
static_assert(kDayCount==53,"one wrapper per day site");
static CallLink day_links[kDayCount];
static void install_day_sites() {
    static const Any8 wrappers[kDayCount]={d0,d1,d2,d3,d4,d5,d6,d7,d8,d9,d10,d11,d12,d13,d14,d15,d16,d17,d18,d19,
        d20,d21,d22,d23,d24,d25,d26,d27,d28,d29,d30,d31,d32,d33,d34,d35,d36,d37,d38,d39,d40,d41,d42,d43,d44,d45,d46,d47,d48,d49,d50,d51,d52};
    bool use[kDayCount]={};unsigned wanted=0;
    // s68: sam14's 이민족 모드 compares the bytes of 431820 once after the start and leaves its castle refill rule out when they differ;
    // a timing wrapper must not cost a player that, so the site stays untouched on a PC that has the mod (this measurement only).
    const bool tribe_mod=compat_ijok::on_this_pc();
    for(unsigned i=0;i<kDayCount;++i) {const unsigned site=kDay[i].site,target=kDay[i].target;
        if(tribe_mod && target==GA(GA_305390)) {log_event("day_timing_site_left",site,target,i);continue;}
        if(!site || !target || image[site]!=0xE8 || site+5+*reinterpret_cast<int *>(image+site+1)!=target) {log_event("day_timing_site_skipped",site,target,i);continue;}
        use[i]=true;++wanted;}
    if(!wanted)return;
    Obj relay=allocate_near(image+kDay[2].site);if(!relay) {log_event("day_timing_relay_rejected");return;}
    DWORD old;bool ok=true;
    for(unsigned i=0;i<kDayCount && ok;++i)if(use[i]) {absolute_jump(relay+32*i,reinterpret_cast<void *>(wrappers[i]));ok=call_prepare(day_links[i],kDay[i].site,relay+32*i);}
    if(!ok || !VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),relay,kDayCount*32)) {
        VirtualFree(relay,0,MEM_RELEASE);log_event("day_timing_prepare_rejected");return;
    }
    unsigned published=0;
    for(unsigned i=0;i<kDayCount;++i)if(use[i]) {if(call_publish(day_links[i]))++published;else {use[i]=false;log_event("day_timing_publish_rejected",kDay[i].site,i);}}
    log_event("day_timing_installed",published,wanted,kDayCount);
}
// local203 (user 2026-11-16 "응, 진단판 만들어"): render-stall sampler. The 10-day hitch is one 140-235 ms gap between two Present
// entries during the computer forces' strategy turns (development/USER_REQUESTS.md 2026-11-16, docs/MOD_DEV_LESSONS.md D4); our
// own draw is 0.2 ms of it, so the render thread waits on something in the original. A thread of ours watches the Present clock
// (costprofile::present_qpc, written by unified_overlay's frame_perf). When a gap reaches 50 ms it lists this process's threads
// and their CPU time; at 60 ms and then every 30 ms (local265; before 80 / 40 ms; at most 5 samples per gap, gaps that end under
// 100 ms are not written) it reads the context and the top 48 KB of the
// stack of the render thread, the day-frame thread, the window thread and every thread that used >= 2 ms CPU since the previous
// reading. While a thread is suspended the sampler only calls GetThreadContext and copies stack memory into a fixed buffer (no
// allocation, lock, log or game call); return-address candidates (values in a module's code that follow a CALL) are picked after
// ResumeThread. Rows go to data/performance/render_stall_<pid>.csv when the gap ends; tools/render_stall_report.py summarizes
// them. Reads only: no game call, no game memory write. Diagnostic builds with [diagnostics] cost_profile=1 only.
// local325 (user 2026-11-24 "측정해": what the render thread's per-frame job batch waits for): local324 showed the first reading
// landing at ~160 ms (the toolhelp snapshot + OpenThread of every thread ran when the gap was armed) and the next four 5 ms apart,
// and the busy filter (GetThreadTimes, 15.6 ms ticks) missed most pool workers. Now the thread list is refreshed every 2 s outside
// gaps, readings are 30 ms apart from the current gap time, every thread of the process is read (written when it has a game frame
// or a role; up to 48 per reading), busy = >= 3 M cycles (QueryThreadCycleTime) since the previous reading, and every gap >= 50 ms
// is counted in 10 ms buckets (#gaps rows every 10 s) so the length distribution is not cut at the first reading.
// local379 (user 2026-12-03 「여전히 전략중에 멈추고」): state-stack watchdog on the sampler thread (every 200 ms, reads only, no game call;
// the state-manager object comes from d40). It reads the top state's vtable RVA and the stack depth, and for the strategy phase
// (CStrategyState, vt = slot 13DA3C0 - 8) among the top 4 entries: the force at its list iterator (+0x470 node, 0xFF at the end +0x478) and
// its turn-order bar +0x498 (target +0x10, shown +0x14, count +0x18; 44E8B0 ends the phase only when shown == target == count - 1).
// strat_watch_top: every change of the reading (first 600): army = top vtable RVA, value = depth | strategy entry (1..4, 0 none) << 8 |
// iterator force << 16, hex = bar target | shown << 8 | count << 16. strat_watch_stuck: the same reading held for 3 s (once per reading).
namespace strat_watch {
static uint64_t last_key;static unsigned lines;static ULONGLONG since;static bool stuck_logged;
static void tick(ULONGLONG now) {
    const Obj stack=strat_stack_cached;if(!stack || !diagnostic_logging || !GA(GA_13DA3C0))return;
    unsigned vt=0,depth=0,entry=0,force=0,bar=0;
    __try {
        const unsigned long long n=*reinterpret_cast<unsigned long long *>(stack+0x10);
        if(!n || n>64)return;
        depth=static_cast<unsigned>(n);
        const Obj list=pointer(stack,0x20);if(!list)return;
        const uintptr_t base=reinterpret_cast<uintptr_t>(image),strategy=base+GA(GA_13DA3C0)-8;
        const Obj top=pointer(list,(depth-1)*8);
        const uintptr_t v=top?*reinterpret_cast<uintptr_t *>(top):0;
        vt=v>base?static_cast<unsigned>(v-base):0;
        for(unsigned k=0;k<4 && k<depth;++k) {
            const Obj s=pointer(list,(depth-1-k)*8);
            if(!s || *reinterpret_cast<uintptr_t *>(s)!=strategy)continue;
            entry=k+1;
            const Obj node=pointer(s,0x470),end=pointer(s,0x478);
            force=node && node!=end?dword(node,0)&0xFFu:0xFFu;
            if(const Obj b=pointer(s,0x498))bar=(dword(b,0x10)&0xFFu)|((dword(b,0x14)&0xFFu)<<8)|((dword(b,0x18)&0xFFu)<<16);
            break;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {return;}
    const unsigned value=depth|(entry<<8)|(force<<16);
    const uint64_t key=(static_cast<uint64_t>(vt)<<32)^(static_cast<uint64_t>(value)<<8)^bar;
    if(key!=last_key) {
        last_key=key;since=now;stuck_logged=false;
        if(lines<600) {++lines;log_event("strat_watch_top",vt,value,bar);}
        return;
    }
    if(!stuck_logged && now-since>=3000) {stuck_logged=true;log_event("strat_watch_stuck",vt,value,bar);}
}
}
namespace stall_sampler {
constexpr unsigned kStackBytes=48*1024,kFrames=28,kSamplesPerGap=5,kThreadsPerSample=48,kMaxGaps=600,kMaxThreads=512,kMaxModules=192;
constexpr unsigned kRefreshMs=2000,kGapBuckets=100;constexpr ULONGLONG kBusyCycles=3000000;
enum : unsigned {kRender=1,kLogic=2,kWindow=4,kBusy=8};
struct Range {uintptr_t begin,end;};
struct Module {uintptr_t base,end;Range code[4];unsigned code_count;char name[24];};
static Module modules[kMaxModules];static unsigned module_count;static ULONGLONG modules_tick;
static uintptr_t lowest=~uintptr_t(0),highest;
static void load_modules() {
    HMODULE list[kMaxModules];DWORD need=0;HANDLE self=GetCurrentProcess();
    if(!EnumProcessModules(self,list,sizeof(list),&need))return;
    unsigned n=need/sizeof(HMODULE);if(n>kMaxModules)n=kMaxModules;
    const HMODULE exe=GetModuleHandleW(nullptr);
    unsigned count=0;uintptr_t lo=~uintptr_t(0),hi=0;
    for(unsigned i=0;i<n;++i) {
        MODULEINFO info={};if(!GetModuleInformation(self,list[i],&info,sizeof(info)))continue;
        Module &m=modules[count];m.base=reinterpret_cast<uintptr_t>(info.lpBaseOfDll);m.end=m.base+info.SizeOfImage;m.code_count=0;
        char name[MAX_PATH]={};
        if(list[i]==exe)strcpy_s(name,"exe");else if(!GetModuleBaseNameA(self,list[i],name,MAX_PATH))strcpy_s(name,"?");
        for(char *c=name;*c;++c)if(*c>='A' && *c<='Z')*c=static_cast<char>(*c+32);
        if(char *dot=strrchr(name,'.'))if(!strcmp(dot,".dll"))*dot=0;
        strncpy_s(m.name,name,_TRUNCATE);
        const auto *dos=reinterpret_cast<const IMAGE_DOS_HEADER *>(m.base);
        const auto *nt=reinterpret_cast<const IMAGE_NT_HEADERS64 *>(m.base+static_cast<uintptr_t>(dos->e_lfanew));
        const IMAGE_SECTION_HEADER *section=IMAGE_FIRST_SECTION(nt);
        for(unsigned k=0;k<nt->FileHeader.NumberOfSections && m.code_count<4;++k)
            if((section[k].Characteristics&IMAGE_SCN_MEM_EXECUTE) && section[k].Misc.VirtualSize>8)   // +8: a CALL before the return is readable
                m.code[m.code_count++]={m.base+section[k].VirtualAddress+8,m.base+section[k].VirtualAddress+section[k].Misc.VirtualSize};
        if(m.base<lo)lo=m.base;
        if(m.end>hi)hi=m.end;
        ++count;
    }
    module_count=count;lowest=lo;highest=hi;modules_tick=GetTickCount64();
}
static const Module *find(uintptr_t a) {
    if(a<lowest || a>=highest)return nullptr;
    for(unsigned i=0;i<module_count;++i)if(a>=modules[i].base && a<modules[i].end)return &modules[i];
    return nullptr;
}
static bool in_code(const Module *m,uintptr_t a) {for(unsigned i=0;i<m->code_count;++i)if(a>=m->code[i].begin && a<m->code[i].end)return true;return false;}
// p = return address: the bytes before it end a CALL (rel32, [rip+disp32], register, [reg], [reg+disp8/32], REX.B forms).
static bool after_call(const unsigned char *p) {
    if(p[-5]==0xE8 || (p[-6]==0xFF && p[-5]==0x15))return true;
    if(p[-2]==0xFF && ((p[-1]&0xF8)==0xD0 || ((p[-1]&0xF8)==0x10 && (p[-1]&7)!=4 && (p[-1]&7)!=5)))return true;
    if(p[-3]==0x41 && p[-2]==0xFF && ((p[-1]&0xF8)==0xD0 || (p[-1]&0xF8)==0x10))return true;
    if(p[-3]==0xFF && (p[-2]&0xF8)==0x50 && (p[-2]&7)!=4)return true;
    if(p[-4]==0xFF && p[-3]==0x54)return true;
    if(p[-4]==0x41 && p[-3]==0xFF && (p[-2]&0xF8)==0x50)return true;
    if(p[-6]==0xFF && (p[-5]&0xF8)==0x90 && (p[-5]&7)!=4)return true;
    if(p[-7]==0xFF && p[-6]==0x94)return true;
    if(p[-7]==0x41 && p[-6]==0xFF && (p[-5]&0xF8)==0x90)return true;
    return false;
}
struct BasicInfo {LONG status;void *teb;void *process,*thread;ULONG_PTR affinity;LONG priority,base;};   // THREAD_BASIC_INFORMATION
using QueryThread=LONG(NTAPI *)(HANDLE,int,void *,ULONG,ULONG *);
static QueryThread query_thread;
static uintptr_t stack_base(HANDLE h) {
    BasicInfo info={};
    if(!query_thread || query_thread(h,0,&info,sizeof(info),nullptr)<0 || !info.teb)return 0;
    return *reinterpret_cast<const uintptr_t *>(static_cast<const char *>(info.teb)+8);   // NT_TIB.StackBase
}
static ULONGLONG cycles(HANDLE h) {ULONG64 c=0;return QueryThreadCycleTime(h,&c)?c:0;}   // local325: was GetThreadTimes (15.6 ms ticks)
struct Slot {DWORD id;HANDLE handle;uintptr_t stack;ULONGLONG cpu;unsigned roles,used_us;};   // cpu = cycle count, used_us = kcycles since the previous reading
static Slot slots[kMaxThreads],fresh[kMaxThreads];static unsigned slot_count;
// local325: refreshed every 2 s outside gaps; handles of threads still alive are kept, exited ones closed.
static void refresh_threads() {
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);if(snap==INVALID_HANDLE_VALUE)return;
    THREADENTRY32 entry={};entry.dwSize=sizeof(entry);
    const DWORD pid=GetCurrentProcessId(),me=GetCurrentThreadId();unsigned n=0;
    for(BOOL ok=Thread32First(snap,&entry);ok && n<kMaxThreads;entry.dwSize=sizeof(entry),ok=Thread32Next(snap,&entry)) {
        if(entry.th32OwnerProcessID!=pid || entry.th32ThreadID==me)continue;
        unsigned i=0;for(;i<slot_count;++i)if(slots[i].id==entry.th32ThreadID && slots[i].handle)break;
        if(i<slot_count) {fresh[n++]=slots[i];slots[i].handle=nullptr;continue;}
        HANDLE h=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT|THREAD_QUERY_INFORMATION,FALSE,entry.th32ThreadID);
        if(h)fresh[n++]={entry.th32ThreadID,h,stack_base(h),cycles(h),0,0};
    }
    CloseHandle(snap);
    for(unsigned i=0;i<slot_count;++i)if(slots[i].handle)CloseHandle(slots[i].handle);
    memcpy(slots,fresh,n*sizeof(Slot));slot_count=n;
}
static void baseline() {for(unsigned i=0;i<slot_count;++i)slots[i].cpu=cycles(slots[i].handle);}
struct Sample {DWORD thread;unsigned roles,sample,at_ms,cpu_us,count;uintptr_t rip,frames[kFrames];char scope[200];};
static Sample samples[kSamplesPerGap*kThreadsPerSample];static unsigned sample_count;
alignas(16) static CONTEXT context;
static unsigned char stack_copy[kStackBytes];
static bool copy_stack(const void *from,size_t bytes) {__try {memcpy(stack_copy,from,bytes);return true;} __except(EXCEPTION_EXECUTE_HANDLER) {return false;}}
static bool capture(const Slot &t,Sample &s) {
    if(SuspendThread(t.handle)==static_cast<DWORD>(-1))return false;
    // Suspended: GetThreadContext and a copy into the fixed buffer only.
    context.ContextFlags=CONTEXT_CONTROL;
    const bool got=GetThreadContext(t.handle,&context)!=0;
    size_t bytes=0;
    if(got && t.stack>context.Rsp) {bytes=static_cast<size_t>(t.stack-context.Rsp);if(bytes>kStackBytes)bytes=kStackBytes;if(!copy_stack(reinterpret_cast<const void *>(context.Rsp),bytes))bytes=0;}
    ResumeThread(t.handle);
    if(!got)return false;
    s.rip=context.Rip;s.count=0;
    for(size_t at=0;at+8<=bytes && s.count<kFrames;at+=8) {
        uintptr_t value;memcpy(&value,stack_copy+at,8);
        const Module *m=find(value);
        if(m && in_code(m,value) && after_call(reinterpret_cast<const unsigned char *>(value)))s.frames[s.count++]=value;
    }
    return true;
}
static bool game_frame(const Sample &s) {
    const Module *m=find(s.rip);if(m && !strcmp(m->name,"exe"))return true;
    for(unsigned k=0;k<s.count;++k)if((m=find(s.frames[k])) && !strcmp(m->name,"exe"))return true;
    return false;
}
static DWORD window_thread;
static BOOL CALLBACK find_window(HWND h,LPARAM) {
    DWORD pid=0;const DWORD tid=GetWindowThreadProcessId(h,&pid);
    if(pid==GetCurrentProcessId() && IsWindowVisible(h) && !GetWindow(h,GW_OWNER)) {window_thread=tid;return FALSE;}
    return TRUE;
}
static void take(unsigned sample,unsigned at_ms) {
    const DWORD render=static_cast<DWORD>(InterlockedCompareExchange(&costprofile::present_thread,0,0)),logic=logic_thread;
    for(unsigned i=0;i<slot_count;++i) {
        Slot &t=slots[i];const ULONGLONG cpu=cycles(t.handle),used=cpu>t.cpu?cpu-t.cpu:0;t.cpu=cpu;t.used_us=static_cast<unsigned>(used/1000);
        t.roles=(t.id==render?kRender:0)|(t.id==logic?kLogic:0)|(t.id==window_thread?kWindow:0)|(used>=kBusyCycles?kBusy:0);
    }
    // local325: named roles, then busy threads, then every other thread; a thread without a role is kept only when its RIP or a
    // candidate is in the game EXE (system, driver and audio threads are dropped), up to kThreadsPerSample per reading.
    unsigned taken=0;
    for(unsigned pass=0;pass<3;++pass)
        for(unsigned i=0;i<slot_count && taken<kThreadsPerSample && sample_count<kSamplesPerGap*kThreadsPerSample;++i) {
            const Slot &t=slots[i];const bool named=(t.roles&(kRender|kLogic|kWindow))!=0;
            if(pass==0?!named:pass==1?(named || !(t.roles&kBusy)):(t.roles!=0))continue;
            Sample &s=samples[sample_count];s.thread=t.id;s.roles=t.roles;s.sample=sample;s.at_ms=at_ms;s.cpu_us=t.used_us;s.scope[0]=0;
            if(!capture(t,s))continue;
            if(!named && !game_frame(s))continue;
            costprofile::ledger::scope_text(t.id,s.scope,sizeof(s.scope));++sample_count;++taken;   // local324: ledger scopes, read after ResumeThread
        }
}
static wchar_t out_path[MAX_PATH];
static void label(char *out,size_t size,uintptr_t a) {
    if(const Module *m=find(a))_snprintf_s(out,size,_TRUNCATE,"%s+%llX",m->name,static_cast<unsigned long long>(a-m->base));
    else _snprintf_s(out,size,_TRUNCATE,"?%llX",static_cast<unsigned long long>(a));
}
static void append(const char *text,size_t size) {
    HANDLE file=CreateFileW(out_path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return;
    DWORD written=0;WriteFile(file,text,static_cast<DWORD>(size),&written,nullptr);CloseHandle(file);
}
static void write_gap(unsigned gap,ULONGLONG start_tick,unsigned total) {
    static char text[1<<19];size_t used=0;
    for(unsigned i=0;i<sample_count;++i) {
        const Sample &s=samples[i];char a[48];label(a,sizeof(a),s.rip);
        int n=_snprintf_s(text+used,sizeof(text)-used,_TRUNCATE,"%llu,%u,%u,%u,%u,%lu,%u,%u,%s",start_tick,gap,total,s.sample,s.at_ms,s.thread,s.roles,s.cpu_us,a);
        if(n<0)break;
        used+=static_cast<size_t>(n);
        for(unsigned k=0;k<s.count;++k) {label(a,sizeof(a),s.frames[k]);n=_snprintf_s(text+used,sizeof(text)-used,_TRUNCATE,",%s",a);if(n<0)break;used+=static_cast<size_t>(n);}
        if(used+2>=sizeof(text))break;
        text[used++]='\r';text[used++]='\n';
        // local324: the ledger scopes of that thread as a comment row (#scope,gap,sample,thread,outer>...>inner)
        if(s.scope[0]) {
            n=_snprintf_s(text+used,sizeof(text)-used,_TRUNCATE,"#scope,%u,%u,%lu,%s\r\n",gap,s.sample,s.thread,s.scope);
            if(n<0)break;
            used+=static_cast<size_t>(n);
        }
    }
    append(text,used);
    log_event("render_stall_sampled",total,sample_count,gap);
}
// local323 wait census (user 2026-11-24 "find every Sleep/wait between player turns"): every 20 ms, gaps or not, the render
// and day-frame threads are read the same way (suspend, context, stack copy, resume). A reading whose RIP is in ntdll, win32u
// or kernelbase (a wait or sleep) is counted under its first three return-address candidates; any other reading counts as
// running. Every 10 s the window's counts go to wait_census_<pid>.csv (tick, role, readings in the window, count, rip,
// frame0..2; rip 0 = running) and the table starts over. Reads only, same rules as the gap sampler.
constexpr unsigned kCensusKeys=512,kCensusMs=20,kCensusFlushMs=10000;
struct CensusEntry {unsigned role;uintptr_t rip,frame[3];unsigned count;};
static CensusEntry census[kCensusKeys];static unsigned census_used,census_total[2],census_lost;
static Slot census_slot[2];static DWORD census_id[2];
static wchar_t census_path[MAX_PATH];
static bool census_open(unsigned i,DWORD id) {
    if(id && census_id[i]==id && census_slot[i].handle)return true;
    if(census_slot[i].handle){CloseHandle(census_slot[i].handle);census_slot[i].handle=nullptr;}
    census_id[i]=id;if(!id)return false;
    HANDLE h=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT|THREAD_QUERY_INFORMATION,FALSE,id);if(!h)return false;
    census_slot[i]={id,h,stack_base(h),0,0,0};return true;
}
static bool waiting(uintptr_t rip) {
    const Module *m=find(rip);
    return m && (!strcmp(m->name,"ntdll") || !strcmp(m->name,"win32u") || !strcmp(m->name,"kernelbase"));
}
static void census_take() {
    const DWORD ids[2]={static_cast<DWORD>(InterlockedCompareExchange(&costprofile::present_thread,0,0)),logic_thread};
    for(unsigned i=0;i<2;++i) {
        if(!census_open(i,ids[i]))continue;
        Sample s={};if(!capture(census_slot[i],s))continue;
        ++census_total[i];
        CensusEntry key={i+1,0,{0,0,0},0};
        if(waiting(s.rip)) {key.rip=s.rip;for(unsigned k=0;k<3 && k<s.count;++k)key.frame[k]=s.frames[k];}
        unsigned e=0;
        for(;e<census_used;++e)if(census[e].role==key.role && census[e].rip==key.rip && !memcmp(census[e].frame,key.frame,sizeof(key.frame)))break;
        if(e==census_used) {if(census_used==kCensusKeys){++census_lost;continue;}census[census_used++]=key;}
        ++census[e].count;
    }
}
static void census_flush() {
    static char text[1<<16];size_t used=0;const ULONGLONG tick=GetTickCount64();
    for(unsigned e=0;e<census_used;++e) {
        const CensusEntry &c=census[e];char r[48]="0",f[3][48]={"0","0","0"};
        if(c.rip)label(r,sizeof(r),c.rip);
        for(unsigned k=0;k<3;++k)if(c.frame[k])label(f[k],sizeof(f[k]),c.frame[k]);
        const int n=_snprintf_s(text+used,sizeof(text)-used,_TRUNCATE,"%llu,%u,%u,%u,%s,%s,%s,%s\r\n",tick,c.role,census_total[c.role-1],c.count,r,f[0],f[1],f[2]);
        if(n<0)break;
        used+=static_cast<size_t>(n);
    }
    if(census_lost) {const int n=_snprintf_s(text+used,sizeof(text)-used,_TRUNCATE,"%llu,0,0,%u,lost,0,0,0\r\n",tick,census_lost);if(n>0)used+=static_cast<size_t>(n);}
    if(used) {
        HANDLE file=CreateFileW(census_path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file!=INVALID_HANDLE_VALUE){DWORD written=0;WriteFile(file,text,static_cast<DWORD>(used),&written,nullptr);CloseHandle(file);}
    }
    census_used=0;census_total[0]=census_total[1]=0;census_lost=0;
}
// local325: every Present gap >= 50 ms, 10 ms buckets (the last bucket = 1000 ms and longer), flushed every 10 s as
// #gaps,<tick>,<bucket start ms>,<count> rows into render_stall_<pid>.csv.
static unsigned gap_hist[kGapBuckets];
static void gap_count(unsigned ms) {unsigned b=ms/10;if(b>=kGapBuckets)b=kGapBuckets-1;++gap_hist[b];}
static void gap_flush() {
    char text[4096];size_t used=0;const ULONGLONG tick=GetTickCount64();
    for(unsigned b=0;b<kGapBuckets;++b)if(gap_hist[b]) {
        const int n=_snprintf_s(text+used,sizeof(text)-used,_TRUNCATE,"#gaps,%llu,%u,%u\r\n",tick,b*10,gap_hist[b]);
        if(n<0)break;
        used+=static_cast<size_t>(n);gap_hist[b]=0;
    }
    if(used)append(text,used);
}
static DWORD WINAPI run(void *) {
    SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_ABOVE_NORMAL);
    LARGE_INTEGER hz;QueryPerformanceFrequency(&hz);
    LONGLONG gap_from=0,present_seen=0;ULONGLONG start_tick=0;unsigned gap_id=0,next_ms=0,taken=0;bool armed=false;
    ULONGLONG census_due=0,census_flush_due=GetTickCount64()+kCensusFlushMs,refresh_due=0,watch_due=0;
    for(;;) {
        Sleep(5);
        {const ULONGLONG now=GetTickCount64();
         if(now>=watch_due) {strat_watch::tick(now);watch_due=now+200;}   // local379 state-stack watchdog
         if(census_path[0] && now>=census_due) {
             if(!module_count || now-modules_tick>10000)load_modules();
             census_take();census_due=now+kCensusMs;
         }
         if(census_path[0] && now>=census_flush_due){census_flush();gap_flush();census_flush_due=now+kCensusFlushMs;}
         // local325: thread list and window thread outside gaps, so arming a gap costs only the cycle baseline
         if(!armed && now>=refresh_due) {
             if(!module_count || now-modules_tick>10000)load_modules();
             if(!window_thread)EnumWindows(find_window,0);
             refresh_threads();refresh_due=now+kRefreshMs;
         }}
        const LONGLONG last=InterlockedCompareExchange64(&costprofile::present_qpc,0,0);
        if(!last)continue;
        if(last!=present_seen) {   // local335: Present count / longest gap for appear_wait
            if(present_seen && last>present_seen && last-present_seen>InterlockedCompareExchange64(&face_timing::present_gap_max,0,0))
                InterlockedExchange64(&face_timing::present_gap_max,last-present_seen);
            InterlockedIncrement64(&face_timing::present_count);present_seen=last;
        }
        if(armed && last!=gap_from) {   // the gap ended at the Present entry 'last'
            // local265: samples start at 60 ms (every 30 ms) so the 100-150 ms hitches get stacks too; gaps under 100 ms are dropped.
            const unsigned gap_ms=static_cast<unsigned>((last-gap_from)*1000/hz.QuadPart);
            gap_count(gap_ms);
            if(sample_count && gap_ms>=100)write_gap(++gap_id,start_tick,gap_ms);
            armed=false;sample_count=0;
            continue;
        }
        LARGE_INTEGER now;QueryPerformanceCounter(&now);
        const LONGLONG gap=(now.QuadPart-last)*1000/hz.QuadPart;
        if(!armed) {
            if(gap<50 || gap>=1000 || gap_id>=kMaxGaps || !slot_count)continue;
            baseline();armed=true;gap_from=last;start_tick=GetTickCount64()-static_cast<ULONGLONG>(gap);next_ms=60;taken=0;sample_count=0;
            continue;
        }
        // local325: the next reading is 30 ms after the current one (local324 took the rest 5 ms apart once the first was late)
        if(taken<kSamplesPerGap && gap>=next_ms) {take(taken++,static_cast<unsigned>(gap));next_ms=static_cast<unsigned>(gap)+30;}
    }
}
static void start() {
    if(!costprofile::file_path[0])return;
    wcscpy_s(out_path,costprofile::file_path);
    wchar_t *slash=wcsrchr(out_path,L'\\');if(!slash)return;
    swprintf_s(slash+1,MAX_PATH-static_cast<size_t>(slash+1-out_path),L"render_stall_%lu.csv",GetCurrentProcessId());
    query_thread=reinterpret_cast<QueryThread>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQueryInformationThread"));
    static const char header[]="# local325 gap_start_tick,gap,gap_ms,sample,at_ms,thread,roles(1 render 2 day-frame 4 window 8 busy >= 3M cycles; 0 = other thread with a game frame),"
                               "kcycles_since_previous,rip,return-address candidates innermost first (module+rva; exe = game)\r\n";
    append(header,sizeof(header)-1);
    wcscpy_s(census_path,out_path);
    if(wchar_t *s=wcsrchr(census_path,L'\\'))swprintf_s(s+1,MAX_PATH-static_cast<size_t>(s+1-census_path),L"wait_census_%lu.csv",GetCurrentProcessId());
    {HANDLE file=CreateFileW(census_path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
     if(file!=INVALID_HANDLE_VALUE) {
         static const char census_header[]="# wait_census: tick,role(1 render 2 day-frame),readings_in_window,count,rip(0 = running),frame0,frame1,frame2\r\n";
         DWORD written=0;WriteFile(file,census_header,sizeof(census_header)-1,&written,nullptr);CloseHandle(file);
     }}
    HANDLE thread=CreateThread(nullptr,0,run,nullptr,0,nullptr);
    log_event("render_stall_sampler",thread?1u:0u,query_thread?1u:0u,0);
    if(thread)CloseHandle(thread);
}
}
static bool install_face();
bool install() {install_face();install_day_sites();stall_sampler::start();
    pc_speed_probe::start([](const char *name,unsigned army,unsigned value,unsigned hex){log_event(name,army,value,hex);});return true;}
static bool install_face() {
    // 1B3523 belongs to face_keep when it is installed (its wrapper keeps the same timing key).
    const unsigned count=face_keep::installed?6:7;
    for(unsigned i=0;i<count;++i) {const unsigned site=kSites[i];
        if(image[site]!=0xE8 || site+5+*reinterpret_cast<int *>(image+site+1)!=kFace) {log_event("face_timing_guard_rejected",site);return false;}}
    Obj relay=allocate_near(image+kFace);if(!relay)return false;
    const Face wrappers[7]={s0,s1,s2,s3,s4,s5,s6};
    DWORD old;bool ok=true;
    for(unsigned i=0;i<count && ok;++i) {absolute_jump(relay+32*i,reinterpret_cast<void *>(wrappers[i]));ok=call_prepare(links[i],kSites[i],relay+32*i);}
    if(!ok || !VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),relay,count*32)) {
        VirtualFree(relay,0,MEM_RELEASE);log_event("face_timing_prepare_rejected");return false;
    }
    for(unsigned i=0;i<count;++i)if(!call_publish(links[i])) {log_event("face_timing_publish_rejected",i);while(i)call_restore(links[--i]);return false;}
    log_event("face_timing_installed");return true;
}
}
