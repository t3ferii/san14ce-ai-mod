#include "game_addresses.h"
#include "patch_journal.h"
#include <climits>
// Two extra progress-speed buttons: >>>> (4x of >>>) and >>>>> (8x of >>>), v12.8.
// Evidence: REA_Analysis/speed_20261018/README.md, research/speed_buttons/.
// - CChangeSpeedLayout (vtable 1473DC8) slot 49 = 882540 builds buttons 2/4/6.
//   After it returns, the same native sequence adds buttons 8/10 into the
//   patched layout nodes 8..11 (ScreenLayout patch; skipped if absent).
// - Clicks reach 891720 only through the std::function tail jump at 898957.
//   Our buttons select native speed 2 (>>>) and remember the multiplier.
// - Day progress 44BCA0 (vtable slot 13D6698) advances one step when
//   counter(+470) % interval == 0 at phase(+484) 0. interval = 2*(fps/30) at >>>,
//   so one day start per frame is only 2x at 30 fps / 4x at 60 fps. A fractional
//   accumulator sets that counter to 0/1, and when the native day already
//   finished inside this frame (idle again at phase 0) the original frame is run
//   once more: at most two day starts per frame (8x needs 60 fps).
//   The saved speed setting stays 0..2. All calls run on the original callers.
namespace speed_buttons {
static const unsigned kSetupSlot=GA(GA_1476FE0),kSetup=GA(GA_8848E0),kFrameSlot=GA(GA_13D9728),kFrame=GA(GA_44DEE0),
    kClickJump=GA(GA_89ABF7),kClick=GA(GA_893A10),kInterval=GA(GA_1A4AC10),kIntervalTable=GA(GA_13D70E8),kFunctorVtable=GA(GA_1479D20);
static const unsigned long long kHoverHash=GH(0xc51824632ee37dd5ull),kSetupHash=GH(0x2049a9ee73755694ull),kClickHash=GH(0x37e81fab5bce15edull),kFrameHash=GH(0x37437641c74238efull);
static const unsigned char kDoCall[16]={0x48,0x8B,0x12,0x48,0x8B,0x49,0x08,0xE9,0x14,0x8E,0xFF,0xFF,0xCC,0xCC,0xCC,0xCC};
static const int kIntervals[3]={8,2,1};
// compat1212-13 (user 2026-12-12 「더 쉬운길로 가자 … 글자는 안넣어도 돼」): the installer no longer puts in the speed atlas
// 301526D7 (통합패치 31번 주메뉴 그래픽 owns it) nor the sprite table FEA5F28C, only the popup (nodes 8..11) and HUD records.
// Both new buttons wear the native >>> art: the image nodes 9/11 already name spd3_0 (normal), the button states take the >>>
// row of the native state table 1476EF0 the way 8848E0 sets it: 3 = row[0], 5/6 = row[1], 8/9 = row[2], 11 = row[3].
// The native >> and >>> keep their own grey art (no retarget).
static const int kFastRow[4]={210,211,212,213};   // spd3: >>> row
static const unsigned kHoverSlot=GA(GA_1477190),kHover=GA(GA_88E5D0);           // CChangeSpeed host (vtable 14740F8) slot 1
static Obj extra_buttons[2];                                           // UI thread only
static volatile LONG mode;                   // 0 native, 1 = x4, 2 = x8 (of >>>)
static double accumulator;                   // day-progress thread only
using Setup=unsigned long long(__fastcall *)(Obj,unsigned long long,unsigned long long,unsigned long long);
using Click=void(__fastcall *)(Obj,Obj);
using Frame=void(__fastcall *)(Obj);
// 2026-11-10 (user: speed buttons off since the combat group came on): the combat DLL's route_hook redirects the
// CALL 44E50D -> 2E6E00 inside the day-frame body 44DEE0 (its own relay, the original still runs). The fingerprint
// hashes that CALL as the original rel32, so only the destination of this one CALL may differ.
static unsigned char hashed_byte(unsigned at) {
    const unsigned call=GA(GA_44E50D);
    if(call && at>call && at<=call+4 && image[call]==0xE8) {
        const int original=static_cast<int>(GA(GA_2E6E00))-static_cast<int>(call+5);
        return static_cast<unsigned char>(static_cast<unsigned>(original)>>((at-call-1)*8));
    }
    // compat1211-23: this module's own CALLs in the body (duel_multi 44DF40, season_rules 44E7D0) hash as the game's bytes, so the first
    // install at the title passes the same check as at start (the CALL 44E50D above belongs to the combat DLL, outside this record).
    return patch_journal::original_byte(image+at);
}
static unsigned long long fingerprint(unsigned rva,unsigned size) {
    unsigned long long h=0xcbf29ce484222325ull;
    for(unsigned i=0;i<size;++i)h=(h^hashed_byte(rva+i))*0x100000001b3ull;
    return h;
}
// Layout P3: slot ownership and the E9 at 898957 are judged by the hook manager (chain / yield / refuse); only the
// function bodies, the seven bytes before the tail jump and the interval table are checked here.
static Setup next_setup=reinterpret_cast<Setup>(0);
static Click next_click;
static Frame next_frame;
static void (__fastcall *next_hover)(Obj);
// compat1210d: bit k set = check k differs (0 call bytes, 1 interval table, 2 setup, 3 click, 4 frame, 5 hover); 0 = all match.
static unsigned guard_fail_mask() {
    return (ga::mcmp(image,GA_89ABF0,0,kDoCall,7)?1u:0u) | (ga::mcmp_at(image,kIntervalTable,kIntervals,sizeof(kIntervals))?2u:0u) |
        (fingerprint(kSetup,0x4C8)!=kSetupHash?4u:0u) | (fingerprint(kClick,0xBB)!=kClickHash?8u:0u) |
        (fingerprint(kFrame,0x9C4)!=kFrameHash?16u:0u) | (fingerprint(kHover,0xF6)!=kHoverHash?32u:0u);
}
[[maybe_unused]] static bool guards_match() {return guard_fail_mask()==0;}   // fixtures; install logs the mask
static int native_speed() {return fn<int(__fastcall *)(Obj)>(GA(GA_3EC3A0))(fn<Obj(__fastcall *)()>(GA(GA_3EC1A0))());}
static void select(Obj layout,int index) {
    if(Obj group=pointer(layout,0x178))fn<void(__fastcall *)(Obj,int)>(GA(GA_523920))(group,index);
}
static void add_button(Obj layout,unsigned k) {
    // Mirrors one iteration of 882540 for button id 8/10 (layout nodes 8..11).
    Obj table=layout+0x130;const int id=8+2*static_cast<int>(k);
    if(id>=static_cast<int>(dword(table,0x10)) || fn<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(table,id))return;
    Obj group=pointer(layout,0x178),box=pointer(layout,0x1A0);
    if(!group || !box)return;
    Obj button=fn<Obj(__fastcall *)(size_t)>(GA(GA_3F90E0))(0x1A0);
    if(!button)return;
    button=fn<Obj(__fastcall *)(Obj)>(GA(GA_84D630))(button);
    reinterpret_cast<void(__fastcall *)(Obj,int,int,Obj,int)>(pointer(pointer(button,0),0x190))(button,0,0,layout,6);
    const int states[6]={3,5,6,8,9,11},sprites[6]={kFastRow[0],kFastRow[1],kFastRow[1],kFastRow[2],kFastRow[2],kFastRow[3]};
    for(int i=0;i<6;++i)fn<void(__fastcall *)(Obj,int,int,Obj,int,int)>(GA(GA_931AB0))(button+0x130,states[i],sprites[i],button,1,0);
    fn<void(__fastcall *)(Obj,int,Obj,int,int,int)>(GA(GA_930640))(table,id,button,8,1,0);
    alignas(16) unsigned char local[0x40]={},handler[0x40]={};
    Obj vtable=image+kFunctorVtable;
    *reinterpret_cast<Obj *>(local)=vtable;*reinterpret_cast<Obj *>(local+8)=layout;*reinterpret_cast<void **>(local+0x38)=local;
    void *impl=reinterpret_cast<void *(__fastcall *)(void *,void *)>(pointer(vtable,0))(local,handler);
    *reinterpret_cast<void **>(handler+0x38)=impl;
    fn<void(__fastcall *)(Obj,int,void *)>(GA(GA_869690))(button+0x70,0x7FFFFFFE,handler);
    reinterpret_cast<void(__fastcall *)(void *,bool)>(pointer(vtable,0x20))(local,false);
    fn<void(__fastcall *)(Obj,Obj)>(GA(GA_452510))(group,button);
    fn<void(__fastcall *)(Obj,Obj)>(GA(GA_89D1B0))(box,button);
    // Layout image node (9/11) references spd3_0 by name: the native >>> normal art stays.
    extra_buttons[k]=button;
}
static unsigned long long __fastcall setup(Obj layout,unsigned long long a,unsigned long long b,unsigned long long c) { COST_SCOPE("speed_setup");
    unsigned long long result=next_pick(next_setup,kSetup)(layout,a,b,c);
    if(enabled && mod_features.speed_buttons) {   // compat1211-20: the mod window can switch it off
        extra_buttons[0]=extra_buttons[1]=nullptr;
        // compat1210h: without our popup record (nodes 8..11 - the installer left the speed records out) the popup stays the
        // original: no extra buttons, native speeds only.
        if(static_cast<int>(dword(layout+0x130,0x10))<12) {
            InterlockedExchange(&mode,0);
            static bool logged;
            if(!logged) {logged=true;log_event("speed_buttons_unpatched",dword(layout+0x130,0x10),0,0);}
            return result;
        }
        add_button(layout,0);add_button(layout,1);
        static bool art_logged;   // compat1212-13: army = buttons made (bit k), value = popup node count
        if(!art_logged) {art_logged=true;log_event("speed_buttons_native_art",(extra_buttons[0]?1u:0u)|(extra_buttons[1]?2u:0u),dword(layout+0x130,0x10),0);}
        // 5210E0 ran before our buttons existed: run it again so all five get their
        // enabled/checked state. It re-fires the click of the selected button.
        const LONG m=mode;const int speed=native_speed();
        select(layout,m && speed==2?2+static_cast<int>(m):speed);
    }
    return result;
}
static void __fastcall click(Obj layout,Obj button) { COST_SCOPE("speed_click");
    const int id=static_cast<int>(dword(button,0x80));
    if(enabled && mod_features.speed_buttons && (id==8 || id==10)) {
        InterlockedExchange(&mode,id==8?1:2);
        // The radio group (4502D0, event 100000) already checks this button. Do not
        // call 5210E0 here: it re-fires this click.
        if(Obj fastest=pointer(layout,0x190))next_pick(next_click,kClick)(layout,fastest);   // native speed 2 (>>>)
        return;
    }
    if(id==2 || id==4 || id==6)InterlockedExchange(&mode,0);
    next_pick(next_click,kClick)(layout,button);
}
static bool idle(Obj manager) {
    return !dword(manager,0x484) && !dword(manager,0x474) && !dword(manager,0x478) && !dword(manager,0x47C) && !dword(manager,0x480);
}
#ifndef NO_RUNTIME_LOG
// Diagnostics (2026-10-25, user: wait between 전략중 and day 1 with many forces). Every change of the
// day manager's state, read at frame end: day_stage army=new state value=µs in the previous state
// hex=GetTickCount64 low 32 bits (ms; same clock as the function_cost CSV), then day_stage_cpu
// army=44BCA0 calls value=µs spent inside 44BCA0 during that state (CPU-bound vs waiting/not called).
// state = phase(+484) low byte | nonzero +474/+478/+47C/+480 as bits 8..11. Day-progress thread only.
// Switch: [diagnostics] day_stage=1 (기타(개발용) tab), read once at install.
static bool stage_on;
static unsigned stage_last=~0u,stage_frames;
// Reasons: 1 = pending count changed; 2 = not topmost; 3 = pending count unchanged but nonzero.
static volatile unsigned long long second_skips[2]; // retain diagnostic counters in optimized builds
static unsigned second_skip_last;
static void second_skip_note(unsigned reason,unsigned pending_delta) {
    if(reason)++second_skips[reason==2?1:0]; // pending / not-top counters
    if(reason!=second_skip_last && reason)log_event("speed_second_skip",reason,pending_delta,0);
    second_skip_last=reason;
}
static LONGLONG stage_since,stage_inside,stage_hz;
static unsigned stage_us(LONGLONG ticks) {
    const LONGLONG us=ticks*1000000/stage_hz;return us>0xFFFFFFFFll?0xFFFFFFFFu:static_cast<unsigned>(us);
}
static void stage_note(Obj manager,LONGLONG inside) {
    if(!stage_hz) {LARGE_INTEGER hz;QueryPerformanceFrequency(&hz);stage_hz=hz.QuadPart;}
    const unsigned s=(dword(manager,0x484)&0xFF)|(dword(manager,0x474)?0x100:0)|(dword(manager,0x478)?0x200:0)|
                     (dword(manager,0x47C)?0x400:0)|(dword(manager,0x480)?0x800:0);
    stage_inside+=inside;++stage_frames;
    if(s==stage_last)return;
    LARGE_INTEGER now;QueryPerformanceCounter(&now);
    if(stage_last!=~0u) {
        log_event("day_stage",s,stage_us(now.QuadPart-stage_since),static_cast<unsigned>(GetTickCount64()));
        log_event("day_stage_cpu",stage_frames,stage_us(stage_inside),stage_last);
    }
    stage_last=s;stage_since=now.QuadPart;stage_inside=0;stage_frames=0;
}
#endif
static void run_frame(Obj manager) {
    COST_PROBE("speed_frame:native");   // local144 probe: the original frame (its self time = what no mod scope inside it covers)
    COST_LOGIC_DAY(game_day());   // cost ledger: this thread is the logic thread, rows carry this day
#ifndef NO_RUNTIME_LOG
    if(stage_on && diagnostic_logging) {
        LARGE_INTEGER a,b;QueryPerformanceCounter(&a);next_pick(next_frame,kFrame)(manager);QueryPerformanceCounter(&b);
        stage_note(manager,b.QuadPart-a.QuadPart);return;
    }
#endif
    next_pick(next_frame,kFrame)(manager);
}
static void __fastcall frame(Obj manager) { COST_SCOPE("speed_frame");
    const LONG m=mode;bool again=false;
    if(enabled && mod_features.speed_buttons && m && idle(manager) && native_speed()==2) {
        const int interval=*reinterpret_cast<int *>(image+kInterval);
        if(interval>=2) {
            accumulator+=(m==1?4.0:8.0)/interval;
            if(accumulator>2.0)accumulator=2.0;   // never bank more than this frame can use
            if(accumulator>=1.0){accumulator-=1.0;*reinterpret_cast<int *>(manager+0x470)=0;again=accumulator>=1.0;}
            else *reinterpret_cast<int *>(manager+0x470)=1;
        }
    }
    // 2026-10-28 (근거: 1a4a447d 이전 기록, docs/HISTORY.md): 110E0 Obj() returns 1B620B0 on this
    // original UI caller. Both 12540 (pop; INC qword [+30] at 125C0) and
    // 830820 (push) enqueue work in +30. 570840 assigns state+50 from a
    // four-slot coroutine pool; popping a state yielding in 571EF0 leaks it.
    Obj state_manager=fn<Obj(__fastcall *)()>(GA(GA_11040))();
#ifndef NO_RUNTIME_LOG
    const auto before=*reinterpret_cast<unsigned long long *>(state_manager+0x30);
#endif
    run_frame(manager);
    const auto after=*reinterpret_cast<unsigned long long *>(state_manager+0x30);
#ifndef NO_RUNTIME_LOG
    unsigned skip_reason=0;
#endif
    // Second start only from the same state as a native frame start: the day
    // finished at phase 0, with no pending push/pop, and still topmost.
    // A turn-ending pop also resets phase 0: never start another child then.
    // Claude review 2026-10-28: 570840 drains +30 at update start. A yielded
    // frame can resume after that reset and enqueue a new pop with the same
    // count as before. Only after==0 permits a second start, regardless of owner.
    if(again && enabled && mode==m && idle(manager) && native_speed()==2) {
        const auto count=*reinterpret_cast<unsigned long long *>(state_manager+0x10);
        Obj stack=pointer(state_manager,0x20);
        const bool top=count && stack && reinterpret_cast<Obj *>(stack)[count-1]==manager;
        if(after==0 && top) {
            accumulator-=1.0;*reinterpret_cast<int *>(manager+0x470)=0;
            run_frame(manager);
        }
#ifndef NO_RUNTIME_LOG
        else skip_reason=after?(after!=before?1u:3u):2u;
#endif
    }
#ifndef NO_RUNTIME_LOG
    second_skip_note(skip_reason,static_cast<unsigned>(after-before));
#endif
}
// 88C2E0 keeps the popup open only while the hovered control is the popup or one
// of its three native buttons (popup+180..190); anything else closes it at once
// (decoded: 88C373..88C3CF). Our two buttons sit at the popup's edge, so a cursor
// a few pixels off them closed the popup. Safety margin (v12.17): the popup also
// stays open while the cursor is within kHoverMargin UI units of the popup or our
// buttons, or for kHoverGraceMs after it last was on a recognised control. In
// those cases the hovered control temporarily stands in the third button slot,
// exactly like our own buttons do. Read-only geometry; no native call added.
static constexpr int kHoverMargin=28;
static constexpr ULONGLONG kHoverGraceMs=300;
static ULONGLONG hover_seen;                                           // UI thread only
static bool absolute_rect(Obj control,int &x,int &y,int &w,int &h) {
    if(!control)return false;
    w=static_cast<int>(dword(control,0x28));h=static_cast<int>(dword(control,0x2C));
    x=0;y=0;Obj c=control;
    for(unsigned depth=0;c && depth<30;++depth) {x+=static_cast<int>(dword(c,0x20));y+=static_cast<int>(dword(c,0x24));c=pointer(c,8);}
    return !c && w>0 && h>0 && w<1920 && h<1080;
}
// Cursor in the native 1920x1080 UI space of the window this UI thread owns.
static bool cursor_ui(int &x,int &y) {
    HWND window=GetActiveWindow();POINT pt;RECT rc;
    if(!window || !GetCursorPos(&pt) || !ScreenToClient(window,&pt) || !GetClientRect(window,&rc))return false;
    double cw=rc.right-rc.left,ch=rc.bottom-rc.top;if(cw<16 || ch<16)return false;
    double scale=(std::min)(cw/1920.0,ch/1080.0),ox=(cw-1920.0*scale)/2,oy=(ch-1080.0*scale)/2;
    x=static_cast<int>((pt.x-ox)/scale);y=static_cast<int>((pt.y-oy)/scale);return true;
}
static bool near_popup(Obj popup) {
    int left=INT_MAX,top=INT_MAX,right=INT_MIN,bottom=INT_MIN,x,y,w,h;
    for(Obj c:{popup,extra_buttons[0],extra_buttons[1]})
        if(absolute_rect(c,x,y,w,h)) {left=(std::min)(left,x);top=(std::min)(top,y);right=(std::max)(right,x+w);bottom=(std::max)(bottom,y+h);}
    int cx,cy;
    return left<right && cursor_ui(cx,cy) && cx>=left-kHoverMargin && cx<right+kHoverMargin && cy>=top-kHoverMargin && cy<bottom+kHoverMargin;
}
static void __fastcall hover(Obj host) { COST_SCOPE("speed_hover");
    Obj popup=enabled && mod_features.speed_buttons?pointer(host,0x180):nullptr;Obj swapped=nullptr,saved=nullptr;bool stand_in=false;
    if(popup && (extra_buttons[0] || extra_buttons[1]) && (dword(popup,0x40)&3)==3) {
        Obj hovered=fn<Obj(__fastcall *)(Obj)>(GA(GA_86D760))(fn<Obj(__fastcall *)()>(GA(GA_10F20))());
        ULONGLONG now=GetTickCount64();
        bool ours=hovered && (hovered==extra_buttons[0] || hovered==extra_buttons[1]);
        bool native=hovered && (hovered==popup || hovered==pointer(host,0x188) || hovered==pointer(popup,0x180) ||
                                hovered==pointer(popup,0x188) || hovered==pointer(popup,0x190));
        if(ours || native)hover_seen=now;
        stand_in=ours || (!native && (now-hover_seen<kHoverGraceMs || near_popup(popup)));
        if(stand_in) {swapped=hovered;saved=pointer(popup,0x190);*reinterpret_cast<Obj *>(popup+0x190)=hovered;}
    }
    next_pick(next_hover,kHover)(host);
    if(stand_in && pointer(popup,0x190)==swapped)*reinterpret_cast<Obj *>(popup+0x190)=saved;
}
static bool installed;
// Four registrations (design 8.1 rows 1-4); Layout publishes them together, yields all four to the R1 integrated
// progress-speed extension (owner speed_buttons, Q8) and rolls back all four when one is refused.
bool install() {
    if(installed)return false;
    if(const unsigned bad=guard_fail_mask()) {log_event("speed_buttons_guard_rejected",bad);return false;}
#ifndef NO_RUNTIME_LOG
    stage_on=dev_group() && mod_setting(L"diagnostics",L"day_stage",0)!=0;
    if(const San14LayoutApiV1 *api=layout_client::get())   // Q8: R1 FPS120 may coexist; recorded only
        if(api->peer_for_owner("fps120_note"))log_event("layout_fps120_present",1,0,0);
#endif
    layout_client::Transaction tx;
    // Order: the setup/frame/hover slots first, the click tail jump last (same reachability as before).
    if(!layout_client::vt(kFrameSlot,reinterpret_cast<void *>(&frame),reinterpret_cast<void **>(&next_frame)) ||
       !layout_client::jump(kClickJump,reinterpret_cast<void *>(&click),reinterpret_cast<void **>(&next_click)) ||
       !layout_client::vt(kSetupSlot,reinterpret_cast<void *>(&setup),reinterpret_cast<void **>(&next_setup)) ||
       !layout_client::vt(kHoverSlot,reinterpret_cast<void *>(&hover),reinterpret_cast<void **>(&next_hover))) {
        log_event("speed_buttons_register_rejected");return false;
    }
    tx.done=true;installed=true;log_event("speed_buttons_installed");return true;
}
}
