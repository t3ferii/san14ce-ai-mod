#pragma once
// report1222-3 (2026-12-22, user 「이동 N일도 그렇고 설치해도 안보이는 기능이 있나봐」): moved from the combat module (native_sortie_links.inl)
// to SAN14F_info.dll, beside the route display that needs the count, so 「N일」 and the screen's days no longer need 「모드 전투 지휘」. The
// text below is the moved one. Only this DLL hooks 267D90.
// 2026-12-10 hl1209-4 (user 「출진할떄 나오는 이동 x일 소요도 zoc계산에 포함안되어 부정확한데 이것도 같이 고칠수 있나?」, counter-proposal
// item 2 confirmed 「역제안대로 진행해줘」): the sortie screen's 「이동 N일 소요」 is 267D90(army, route) = int(sum over the route of
// int(terrain cost of the cell entered / int(2B2550(copy on the previous cell, formation of the cell ENTERED, 1))) / 12): no ZOC,
// the next cell's formation, no leftover move points. The daily move (2DB9A0) earns 26AB00(army) = int(100 x 2B2550(army,
// formation of its CURRENT cell, 1) / (ZOC + 100)) points every tick (12 a day, at most 1000 kept) and enters the next cell once
// the points reach its terrain cost, keeping the rest. [officer_ui] move_estimate, the screen's call only (7C7550; the computer
// callers CF150 and 267B80 keep the original answer): the same route is walked tick by tick on a copy of the army with 26AB00
// itself (ZOC from the enemies where they stand now, the formation of the cell the army stands on, the copy's leftover points);
// the day count keeps the original's int(ticks / 12). The original still runs first: it frees the route list it was handed.
// A route it cannot walk (no cost, no points, over the tick cap) keeps the original answer. Off = original.
#include "move_days_core.inl"
namespace sortie_days {
using Days=int(__fastcall *)(Obj,Obj);
static Days gate;
static unsigned computer_return[2];   // rva after the CALLs in CF150 and 267B80
static constexpr unsigned kMaxCells=2048;
// The walk itself: move_days (move_days_core.inl, shared with the route display).
#ifndef NO_RUNTIME_LOG
static volatile LONG fail_logged,target_set;
#endif
static bool estimate(Obj army,const std::vector<unsigned> &cells,int &days,unsigned &ticks_out,std::vector<unsigned long long> *at=nullptr) {
    // 267D90 copies its army with 9580 without an alive check (the screen's army is a temporary one), so only null is refused
    if(cells.size()<2 || !army) {
#ifndef NO_RUNTIME_LOG
        if(InterlockedIncrement(&fail_logged)<=40)log_event("move_estimate_days_fail",army?5u:6u,static_cast<unsigned>(cells.size()),0);
#endif
        return false;
    }
    alignas(16) unsigned char copy[0x400];   // 9580 writes up to +0x200 (267D90 keeps 0x200 for it)
    move_days::State s;
    const bool set=move_days::begin(copy,army,cells.back(),s);
#ifndef NO_RUNTIME_LOG
    if(set)InterlockedIncrement(&target_set);
#else
    (void)set;
#endif
    move_days::Fail f;
    if(at)at->assign(cells.size(),0);
    const bool ok=move_days::walk(copy,cells.data(),cells.size(),s,at?at->data():nullptr,f);
    move_days::end(copy);
#ifndef NO_RUNTIME_LOG
    // Diagnostic builds, first 40: move_estimate_days_fail (reason 1 cell / 2 cost / 3 no points / 4 tick cap | step << 8 |
    // targets set so far << 20, cost, points; reason 5 = fewer than 2 route cells, 6 = no army, 7 = no route list: value = cells);
    // the screen then keeps the original answer.
    if(!ok && InterlockedIncrement(&fail_logged)<=40)
        log_event("move_estimate_days_fail",f.why|(f.step&0xFFF)<<8|(static_cast<unsigned>(target_set)&0xFFF)<<20,
                  static_cast<unsigned>(f.cost),static_cast<unsigned>(f.points));
#endif
    if(!ok)return false;
    ticks_out=static_cast<unsigned>(s.ticks);
    days=move_days::days_of(s.ticks);
    return true;
}
#ifndef NO_RUNTIME_LOG
static volatile LONG logged;
#endif
// 2026-12-10 hl1210-16/17: each screen count also goes to the route display's editing labels (move_days::RoutePanel,
// route_panel below). The UI thread writes, the convenience DLL's map tick (UI thread too) copies; the lock is cheap.
// One count = the units until a commander comes again (the editor counts every frame; the screen's army is one temporary copy, so
// its pointer says nothing), on the same top state, at most 16.
static SRWLOCK panel_lock=SRWLOCK_INIT;
static move_days::RoutePanel panel;
static unsigned panel_leader[move_days::RoutePanel::kUnits];
static Obj top_state() {   // the state manager 11040: count +0x10, states +0x20 (as advisor_briefing::top_state)
    Obj m=fn<Obj(__fastcall *)()>(GA(GA_11040))();if(!m)return nullptr;
    const auto count=*reinterpret_cast<const unsigned long long *>(m+0x10);
    Obj states=pointer(m,0x20);return states && count && count<=256?pointer(states,static_cast<unsigned>((count-1)*8)):nullptr;
}
static void panel_note(Obj army,const std::vector<unsigned> &cells,const std::vector<unsigned long long> &at,int days) {
    using P=move_days::RoutePanel;
    const ULONGLONG now=GetTickCount64();
    const unsigned long long state=reinterpret_cast<unsigned long long>(top_state());
    const unsigned leader=word(army,0x12);
    const unsigned n=static_cast<unsigned>((std::min)(cells.size(),static_cast<size_t>(P::kCells)));
    AcquireSRWLockExclusive(&panel_lock);
    bool again=false;for(unsigned i=0;i<panel.units && i<P::kUnits;++i)again=again || panel_leader[i]==leader;
    if(again || panel.units>=P::kUnits || panel.state!=state || !panel.units) {   // a new count of the panel
        panel.units=0;panel.time=now;panel.state=state;panel.cells=n;
        for(unsigned i=0;i<n;++i)panel.cell[i]=cells[i];
    }
    const unsigned u=panel.units;panel_leader[u]=leader;
    bool same=cells.size()==panel.cells && at.size()==cells.size();
    for(unsigned i=0;same && i<n;++i)same=panel.cell[i]==cells[i];
    panel.days[u]=static_cast<unsigned>(days);panel.same[u]=same?1:0;
    if(same)for(unsigned i=0;i<n;++i)panel.ticks[u][i]=at[i]>0xFFFFFFFFull?0xFFFFFFFFu:static_cast<unsigned>(at[i]);
    panel.units=u+1;panel.version=P::kVersion;
    if(!++panel.seq)panel.seq=1;
    ReleaseSRWLockExclusive(&panel_lock);
}
// s53b (2026-12-15, refactor1214-11, switch independence): the hook is a backend of two switches. [officer_ui] move_estimate
// replaces the screen's days; [officer_ui] route_display only needs the walk for its editing labels (panel_note), so with
// move_estimate off the screen keeps the original days and the labels still get the count. s53e: the subscriber list is the hub's
// (native_core.inl sortie_days_wanted), so this module reads no other module's switch.
static bool wanted() {return sortie_days_wanted();}
static int __fastcall days(Obj army,Obj route) {
    const uintptr_t back=reinterpret_cast<uintptr_t>(_ReturnAddress())-reinterpret_cast<uintptr_t>(image);
    if(!wanted() || back==computer_return[0] || back==computer_return[1])return gate(army,route);
    const bool replace=mod_features.move_estimate;
    if(!route) {
#ifndef NO_RUNTIME_LOG
        if(InterlockedIncrement(&fail_logged)<=40)log_event("move_estimate_days_fail",7,0,0);
#endif
        return gate(army,route);
    }
    std::vector<unsigned> cells;
    {
        Obj handle=pointer(route,8);const unsigned id=handle?dword(handle,0):~0u;Obj pool=pointer(image,GA(GA_1B5F9F0));
        if(pool && id<dword(image,GA(GA_1B5FA20)))
            for(Obj n=pointer(pool,id*8ull);n && cells.size()<kMaxCells;n=pointer(n,8))cells.push_back(dword(n,0));
    }
    const int original=gate(army,route);   // frees the route list
    int estimate_days=0;unsigned ticks=0;std::vector<unsigned long long> at;
    if(!estimate(army,cells,estimate_days,ticks,&at))return original;
    panel_note(army,cells,at,estimate_days);
    if(!replace)return original;   // s53b: route display only, the screen keeps its own days (no move_estimate_days line)
#ifndef NO_RUNTIME_LOG
    // Diagnostic builds, first 80 screen calls: move_estimate_days (original days | new days << 16, route cells, ticks).
    if(InterlockedIncrement(&logged)<=80)
        log_event("move_estimate_days",static_cast<unsigned>(original&0xFFFF)|static_cast<unsigned>(estimate_days&0xFFFF)<<16,
                  static_cast<unsigned>(cells.size()),ticks);
#endif
    return estimate_days;
}
static bool call_ok(unsigned site,unsigned target) {
    int delta=0;if(site)memcpy(&delta,image+site+1,4);
    return site && target && image[site]==0xE8 && site+5+static_cast<unsigned>(delta)==target;
}
// The entry of an original function goes to ours, and *next is the original (its first whole instructions, copied, and on). Not published yet. 0 = ready; 2 no room
// near the game, 3 no right to run there, 4 the place is not free. Also the outline's (native_move_outline.inl).
enum class Entry {Days,Outline};
static unsigned entry_link(CodeLink &link,Entry which,const unsigned char *entry,size_t len,void *to,void **next) {
    const unsigned rva=which==Entry::Outline?GA(GA_B7D0):GA(GA_267D90);Obj relay=allocate_near(image+rva);if(!relay)return 2;
    absolute_jump(relay,to);
    Obj g=relay+32;memcpy(g,entry,len);absolute_jump(g+len,image+rva+len);
    DWORD old;
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),relay,64)) {VirtualFree(relay,0,MEM_RELEASE);return 3;}
    *next=g;
    return prepare_link(link,rva,0xE9,relay)?0:4;
}
static bool prepare(CodeLink &link) {
    if(!wanted())return false;
    const unsigned rva=GA(GA_267D90),cf=GA(GA_CF150),rt=GA(GA_267B80);
    static const unsigned char entry[5]={0x48,0x8B,0xC4,0x55,0x56};   // MOV RAX,RSP / PUSH RBP / PUSH RSI
    const bool callers=cf && rt && call_ok(cf+0x1DA,rva) && call_ok(rt+0x1AC,rva);
    if(!rva || !callers || memcmp(image+rva,entry,sizeof(entry))!=0) {log_event("move_estimate_days_skip",rva,callers?1u:0u,0);return false;}
    if(const unsigned why=entry_link(link,Entry::Days,entry,sizeof(entry),reinterpret_cast<void *>(&days),reinterpret_cast<void **>(&gate))) {
        log_event("move_estimate_days_skip",rva,why,0);return false;}
    computer_return[0]=cf+0x1DF;computer_return[1]=rt+0x1B1;
    return true;
}
// 2026-12-10 hl1210-16/17: the route display (native_route_display.inl, same DLL) reads the panel's last count (move_days::RoutePanelGet).
static unsigned route_panel(unsigned version,unsigned known,move_days::RoutePanel *out) {
    using P=move_days::RoutePanel;
    if(version!=P::kVersion || !out)return 0;
    AcquireSRWLockShared(&panel_lock);
    const P &p=panel;const unsigned seq=p.seq;
    if(seq && seq!=known) {
        out->version=p.version;out->seq=seq;out->units=p.units;out->cells=p.cells;out->time=p.time;out->state=p.state;
        memcpy(out->cell,p.cell,sizeof(unsigned)*p.cells);
        for(unsigned u=0;u<p.units;++u) {
            out->days[u]=p.days[u];out->same[u]=p.same[u];
            if(p.same[u])memcpy(out->ticks[u],p.ticks[u],sizeof(unsigned)*p.cells);
        }
    }
    ReleaseSRWLockShared(&panel_lock);
    return seq;
}
static CodeLink link;
static bool install() {
    if(!prepare(link))return false;
    const bool in=publish_link(link);   // outside log_event: release builds drop its arguments (hire1217-26)
    log_event(in?"move_estimate_days_installed":"move_estimate_days_skip",GA(GA_267D90),6,0);
    return in;
}
}
