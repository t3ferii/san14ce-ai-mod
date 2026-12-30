// CTitleState: native ninth menu row, original UI thread only. Existing IDs stay unchanged.
// Layout E7A28866: 37 -> 39 nodes, node37 clones menu row32, node38 clones its art33.
// 2026-12-02 (scenario editor v2, user 「조조전 버튼 위쪽에」): 39 -> 41 nodes, node39 = row 「시나리오 편집」 directly above 조조전, node40
// its art. The row exists only when SAN14_ScenarioEditor.dll is loaded and its hooks stand (title.menu ready()); pressing it asks the
// editor for an edit session and runs the original 새로시작 handler 4A6140 (52F8B0 case 0x14 shape: title, control, title).
// ABI comes from retained 504670/4E81D0/50B800/4F9310 C+asm and running .text checks.
// compat1210 (user 2026-12-10 「시작화면에 모드 버튼 추가」, 「모드 버튼도 그 위에 표시되는걸 원하는데」): 41 -> 43 nodes, node41 = row
// 「모드」 above 「시나리오 편집」, node42 its art. hire1217 (user 2026-12-17 「모드와 시나리오편집기 버튼보단 아래에」): 43 -> 45 nodes, node43 = the
// fourth slot, node44 its art. The present rows fill the slots 37, 39, 41, 43 bottom-up (조조전 if on, 고용무장 편집기 while SAN14F_hire.dll's
// rules run, 시나리오 편집 if the editor is ready, 모드 always), so 「모드」 alone sits where 조조전 would. Pressing it opens the mod window (native_mod_window.inl).
// title1217-1 (user 2026-12-17 「우측하단에 모드 버튼하나만 남기고 … 나머지 버튼을 아래에서 위로 펼쳐지는 드롭다운식으로」): 45 -> 47 nodes, node45 = a
// fifth slot, node46 its art. 「모드」 sits in the lowest slot and only folds / unfolds the rows above it: 설정 (the mod window), 시나리오 편집,
// 고용무장 편집기, 조조전, bottom-up, absent ones leave no gap. A pick folds them, and so does the menu going out.
// title1217-2 (user 「원작 버튼들은 저렇게 일찍 사라지는데 모드로 만든 버튼들은 좀 늦게 사라지더라」): the menu handlers play "menu_out" (874890) and push their
// own state, so the title's frame 50DEC0 and the sync in it stop while our rows still stand. The root's submit (vt+0x18, 875280 calls it every
// frame for every layout, whichever state is on top) does the sync now and follows the animation (871190 playing, node alpha +0x113).
// formrules1228 (user 2026-12-28 「시작화면 모드 버튼에서 눌러서 편집할 수 있게」): 47 -> 49 nodes, node47 = a sixth slot, node48 its art: 「진형 규칙」 above 시나리오 편집 while the editor
// offers its window (service title.forms). It works like the 고용무장 row: open, a tick a frame, the rows hidden meanwhile.
#include "game_addresses.h"
#include "native_ui_call_trace.inl"
#include "host_links.h"   // title.menu (service_contracts.h)
#ifndef TITLE_EDITOR_ONLY
#include "native_mod_window.inl"
#include "hire_title_bridge.h"   // 고용무장 편집기 window (SAN14F_hire.dll)
#else
// edui1228-16: SAN14_ScenarioEditor.dll compiles this file for a game without SAN14_Convenience.dll (scenario_editor_rows.cpp, the only definer of TITLE_EDITOR_ONLY). The one row is
// 「시나리오 편집」, in the lowest slot and always shown: the windows of the other rows are not in that DLL.
namespace mod_window {static bool is_open() {return false;}static bool open(Obj) {return false;}static void tick(Obj,unsigned,bool) {}static void leave(Obj,Obj) {}}
namespace ccz_settings {static void abandon() {}static void tick(Obj) {}static bool show() {return false;}}
namespace hire_title_bridge {
struct Window {bool (*open)(void *),(*is_open)();void (*tick)(void *,unsigned,bool),(*leave)(void *,void *);};
static const Window *const window=nullptr;static bool ready() {return false;}
}
#endif
namespace ccz_title {
const unsigned kVtable=GA(GA_13E7E98),kRoot=GA(GA_13E7D08),kPane=GA(GA_13E7F10),kButton=37,kCount=39,kEditorButton=39,kEditorCount=41,kModButton=41,kModCount=43,kHireNode=43,kHireCount=45,kTopNode=45,kTopCount=47,kFormsNode=47,kFormsCount=49;
static Obj current,pane,button,editor_pane,editor_button,initializing;static bool requested,editor_requested,visibility_logged,initializing_button_added;
static Obj mod_pane,mod_button;static bool mod_requested;   // 「설정」
static Obj fold_pane,fold_button;static bool fold_requested,unfolded;   // 「모드」 and whether the rows above it show
static bool menu_gone;   // "menu_out" was played last (not "menu_in")
static Obj hire_pane,hire_button;static bool hire_requested;   // hire1217
static bool hire_open() {return hire_title_bridge::window && hire_title_bridge::window->is_open();}
static Obj forms_pane,forms_button;static bool forms_requested;   // formrules1228
static bool forms_open() {const San14TitleFormsV1 *t=host_links::title_forms();return t && t->is_open();}
static bool window_open() {return mod_window::is_open() || hire_open() || forms_open();}   // one at a time
static unsigned logged_phase=~0u;
// Edit request in flight: 4A6140 pushes CWaitState -> scenario list onto the state stack and the title stays in phase 0x13 underneath
// (local365 live), and between two setup screens the title is the top state (572670) for a frame or two (local366/367 live: dropped
// at 13.5 s). So the request is given up only after the title was the top state in phase 0x13 for 2 s without a break.
static bool editor_waiting,editor_covered;static ULONGLONG editor_click_ms,editor_idle_since;
static constexpr int menu_ids[]={13,20,22,24,26,28,30,32,37,39,41,43,45,47};
constexpr unsigned kMenuRows=sizeof(menu_ids)/sizeof(menu_ids[0]);
static Obj intro_rows[kMenuRows]={};static unsigned intro_visible[kMenuRows]={};
static Obj cover_rows[kMenuRows]={};static bool covering;   // compat1210: rows hidden while the mod window is up
// The 「시나리오 편집」 row's entry (2026-12-12): the title.menu extension point on SAN14_Host.dll's service broker (service_contracts.h);
// the editor adds its entry at its initialize and the list is read again whenever the broker changed, so load order does not matter.
// Without Host or without an entry on it there is no row (host_links.h). Original UI thread only (no locking here).
namespace editor_link {
static host_links::Title link;
static void link_log(const char *event,unsigned a,unsigned b){log_event(event,a,b);}
static bool on(){return link.on(&link_log);}
static void idle(){link.idle(&link_log);}
static bool request(){return link.request(&link_log);}
}
using Initialize=unsigned long long(__fastcall *)(Obj);
using Frame=void(__fastcall *)(Obj,Obj,Obj);
using Leave=void(__fastcall *)(Obj,Obj);
using Attach=void(__fastcall *)(Obj,int,Obj,int);
// Layout manager: next of each registered hook (original unless another mod chained first).
static Initialize next_initialize;static Leave next_leave;static Frame next_frame;static Attach next_attach;
using Submit=void(__fastcall *)(Obj,Obj);static Submit next_submit;
struct Guard {unsigned rva,size;unsigned long long hash;};
const Guard guards[]={
    {GA(GA_506ED0),0x4B,GH(0x6D4E7756D1B610FDull)},{GA(GA_50DEC0),0x8EC,GH(0x42C5F566CA400955ull)},{GA(GA_4FBB70),0x395,GH(0x7564701720EF57D5ull)},
    {GA(GA_4EAA10),64,GH(0x9A30B2A4A2B432BFull)},{GA(GA_930640),64,GH(0x52CE0FE803B4D1DEull)},
    {GA(GA_870470),64,GH(0x6122B6C28963243Bull)},{GA(GA_9309C0),64,GH(0x9E958B8BA0592979ull)},
    {GA(GA_8685C0),64,GH(0x252F19DCF7D4ED48ull)},{GA(GA_1A4FB0),64,GH(0xE43B2ECC7CA86245ull)},
    {GA(GA_875720),64,GH(0x969C21695CF7490Aull)},{GA(GA_AD44E0),64,GH(0xC00A304A0AB2CAD1ull)},
    {GA(GA_875800),64,GH(0xCB505E563FFF6C99ull)},
    {GA(GA_871190),0x38,GH(0x5F5515D4C47C5DF8ull)},{GA(GA_875170),64,GH(0xB7E7B0926972D791ull)}};
#ifndef NO_RUNTIME_LOG
// Bounded construction/phase snapshots on the native caller thread. Raw float
// fields are logged as their uint32 bits; no new recorder or live memory writer.
struct TraceCall {
    unsigned rva,id;LARGE_INTEGER begin;ULONG64 cycles;
    TraceCall(unsigned r,unsigned i):rva(r),id(i),cycles(0){QueryThreadCycleTime(GetCurrentThread(),&cycles);QueryPerformanceCounter(&begin);}
    ~TraceCall(){
        LARGE_INTEGER end,freq;ULONG64 finish=0;QueryPerformanceCounter(&end);QueryThreadCycleTime(GetCurrentThread(),&finish);QueryPerformanceFrequency(&freq);
        log_event("ccz_title_call_us",rva,id,static_cast<unsigned>((end.QuadPart-begin.QuadPart)*1000000/freq.QuadPart));
        log_event("ccz_title_call_cycles",rva,id,static_cast<unsigned>(finish-cycles));
    }
};
static unsigned vtable_rva(Obj object){
    if(!object)return 0;uintptr_t value=reinterpret_cast<uintptr_t>(pointer(object,0)),base=reinterpret_cast<uintptr_t>(image);
    return value>=base && value-base<0x3000000?static_cast<unsigned>(value-base):~0u;
}
static void trace_object(unsigned stage,unsigned id,Obj object){
    unsigned key=(stage<<16)|id;
    log_event("ccz_title_object",key,static_cast<unsigned>(reinterpret_cast<uintptr_t>(object)),static_cast<unsigned>(reinterpret_cast<uintptr_t>(object)>>32));
    if(!object)return;
    log_event("ccz_title_flags",key,dword(object,0x40),vtable_rva(object));
    log_event("ccz_title_xy",key,dword(object,0x20),dword(object,0x24)); // 874600 position setter
    log_event("ccz_title_cache",key,dword(object,0x10),dword(object,0x30));
    Obj parent=pointer(object,8);
    for(unsigned depth=1;parent && depth<=4;++depth){
        log_event("ccz_title_parent",key,depth,dword(parent,0x40));
        log_event("ccz_title_parent_xy",key,dword(parent,0x20),dword(parent,0x24));
        if(pointer(parent,8)==parent)break;parent=pointer(parent,8);
    }
}
static void trace_binding(unsigned stage,Obj root,unsigned id,Obj object){
    trace_object(stage,id,object);
    Obj resource=root?pointer(root,0x98):nullptr;
    Obj model=resource?pointer(resource,0x10):nullptr;
    // Same read-only node lookup used inside 866230, on its original UI thread.
    Obj node=model?fn<Obj(__fastcall *)(Obj,int)>(GA(GA_AD44E0))(model,id):nullptr;
    unsigned key=(stage<<16)|id;
    log_event("ccz_title_binding",key,node?1:0,object?dword(object,0x80):0);
    if(node){
        log_event("ccz_title_node",key,dword(node,0x104),dword(node,0x10C));
        log_event("ccz_title_node_size",key,dword(node,0xF0),dword(node,0xF4));
        log_event("ccz_title_node_scale",key,dword(node,0xF8),dword(node,0xD0));
        Obj matrix=pointer(node,0xD0)?pointer(node,0xE0):pointer(node,0xE8);
        if(matrix)log_event("ccz_title_node_xy_bits",key,dword(matrix,0x30),dword(matrix,0x34));
    }
}
static void trace_phase(Obj root,unsigned phase,unsigned sample){
    unsigned stage=0x100+phase+(sample<<8);
    trace_object(stage,0xFFFF,root);
    constexpr int ids[]={3,5,8,9,10,11,12,13,20,22,24,26,28,30,32,34,35,36,37};
    for(int id:ids)trace_binding(stage,root,id,fn<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(root+0x130,id));
    if(button)trace_object(stage,0xFFFE,button);
}
#else
struct TraceCall {TraceCall(unsigned,unsigned){}};
static void trace_binding(unsigned,Obj,unsigned,Obj){}
static void trace_phase(Obj,unsigned,unsigned){}
#endif
static unsigned phase_frames;
static bool guards_match(){
    // Slot/CALL ownership is judged by the Layout hook manager; the function bodies are fingerprinted below.
    for(const auto &g:guards){unsigned long long h=0xCBF29CE484222325ull;for(unsigned i=0;i<g.size;++i)h=(h^image[g.rva+i])*0x100000001B3ull;if(h!=g.hash) {start_state::add("title code_changed at=%X",g.rva);return false;}}
    return true;
}
static void start_click_trace(){ui_call_trace::start(reinterpret_cast<uintptr_t>(image),[](const char *kind,unsigned a,unsigned b,unsigned c){log_event(kind,a,b,c);});}
#ifndef NO_RUNTIME_LOG
// Forward all six callable operations unchanged; trace even before show() runs.
static void *__fastcall callback_copy(void *self,void *where){ COST_SCOPE("callback_copy");return ui_call_trace::call(ui_call_trace::CallbackCopy,0,reinterpret_cast<void *(__fastcall *)(void *,void *)>(ui_callable::vtable[0]),self,where);}
static void *__fastcall callback_move(void *self,void *where){ COST_SCOPE("callback_move");return ui_call_trace::call(ui_call_trace::CallbackMove,0,reinterpret_cast<void *(__fastcall *)(void *,void *)>(ui_callable::vtable[1]),self,where);}
static void __fastcall callback_invoke(void *self,Obj *arg){ COST_SCOPE("callback_invoke");start_click_trace();ui_call_trace::memory(ui_call_trace::CallbackInvoke,self,16);ui_call_trace::call(ui_call_trace::CallbackInvoke,0,reinterpret_cast<void(__fastcall *)(void *,Obj *)>(ui_callable::vtable[2]),self,arg);}
static void *__fastcall callback_type(void *self){ COST_SCOPE("callback_type");return ui_call_trace::call(ui_call_trace::CallbackType,0,reinterpret_cast<void *(__fastcall *)(void *)>(ui_callable::vtable[3]),self);}
static void __fastcall callback_delete(void *self,bool heap){ COST_SCOPE("callback_delete");ui_call_trace::call(ui_call_trace::CallbackDelete,0,reinterpret_cast<void(__fastcall *)(void *,bool)>(ui_callable::vtable[4]),self,heap);}
static void *__fastcall callback_get(void *self){ COST_SCOPE("callback_get");return ui_call_trace::call(ui_call_trace::CallbackGet,0,reinterpret_cast<void *(__fastcall *)(void *)>(ui_callable::vtable[5]),self);}
static void *callback_vtable[]={reinterpret_cast<void *>(&callback_copy),reinterpret_cast<void *>(&callback_move),reinterpret_cast<void *>(&callback_invoke),reinterpret_cast<void *>(&callback_type),reinterpret_cast<void *>(&callback_delete),reinterpret_cast<void *>(&callback_get)};
#endif
static void clicked(Obj control){
    start_click_trace();
    ui_call_trace::run(ui_call_trace::Clicked,[&]{
        log_event("ccz_title_clicked",control==button?1u:control==editor_button?2u:control==mod_button?3u:control==hire_button?4u:control==fold_button?5u:control==forms_button?6u:0u,current?dword(current,0x470):~0u,control?dword(control,0x40):0);
        if(current && control && dword(current,0x470)==0x13 && !(dword(control,0x40)&8)){
            if(control==button)requested=true;
            else if(control==editor_button)editor_requested=true;
            else if(control==mod_button)mod_requested=true;
            else if(control==hire_button)hire_requested=true;
            else if(control==fold_button)fold_requested=true;
            else if(control==forms_button)forms_requested=true;
        }
    });
}
static void destroy_pane(Obj object){if(object)reinterpret_cast<void(__fastcall *)(Obj,int)>(pointer(pointer(object,0),0))(object,1);}
static bool make_row(Obj root,unsigned node,const wchar_t *text,Obj &row_pane,Obj &row_button){
    Obj object=fn<Obj(__fastcall *)(size_t)>(GA(GA_3F90E0))(0x178);if(!object)return false;
    memset(object,0,0x178);fn<void(__fastcall *)(Obj)>(GA(GA_866FA0))(object);
    *reinterpret_cast<Obj *>(object)=image+GA(GA_1345530);fn<void(__fastcall *)(Obj)>(GA(GA_92D020))(object+0x130);*reinterpret_cast<Obj *>(object)=image+kPane;
    {TraceCall trace(GA(GA_870470),static_cast<int>(node));fn<unsigned long long(__fastcall *)(Obj,int,int,Obj,const char *,int,unsigned long long)>(GA(GA_870470))(object,0,0,root,"02_01_menu_btn_offset_00_cn",0,0);}
    trace_binding(1,root,static_cast<int>(node),object);
    Obj control;
    {TraceCall trace(GA(GA_9309C0),static_cast<int>(node));control=fn<Obj(__fastcall *)(Obj,int,int,int,int,int)>(GA(GA_9309C0))(object+0x130,2,0x1A,0,1,0);}
    if(!control){destroy_pane(object);return false;}
    {TraceCall trace(GA(GA_930640),static_cast<int>(node));fn<void(__fastcall *)(Obj,int,Obj,int,int,int)>(GA(GA_930640))(root+0x130,static_cast<int>(node),object,8,1,0);}
    trace_binding(2,root,static_cast<int>(node),object);
    if(fn<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(root+0x130,static_cast<int>(node))!=object){destroy_pane(object);return false;}
    *reinterpret_cast<unsigned *>(control+0x80)=node;*reinterpret_cast<unsigned *>(control+0x84)=1;
    reinterpret_cast<void(__fastcall *)(Obj,const wchar_t *)>(pointer(pointer(control,0),0x1D8))(control,text);
    alignas(16) unsigned char local[64]={};*reinterpret_cast<void ***>(local)=ui_callable::vtable;
#ifndef NO_RUNTIME_LOG
    *reinterpret_cast<void ***>(local)=callback_vtable;
#endif
    *reinterpret_cast<void (**)(Obj)>(local+8)=&clicked;*reinterpret_cast<void **>(local+56)=local;
    fn<void(__fastcall *)(Obj,int,void *)>(GA(GA_1A4FB0))(control,0x7FFFFFFE,local);
    reinterpret_cast<void(__fastcall *)(Obj,int)>(pointer(pointer(object,0),0xA0))(object,0);
    // Match native construction: input stays paused until the title menu resumes.
    *reinterpret_cast<unsigned *>(object+0x40)|=8;
    *reinterpret_cast<unsigned *>(control+0x40)|=8;
    {TraceCall trace(GA(GA_8685C0),static_cast<int>(node));fn<void(__fastcall *)(Obj,int,Obj,int)>(GA(GA_8685C0))(root,static_cast<int>(node),object,-1);}
    trace_binding(3,root,static_cast<int>(node),object);
    row_pane=object;row_button=control;
    return true;
}
// Rows bottom-up into the slots the layout has (39 nodes: 37; then one more slot per two nodes up to 47): 「모드」 at the bottom, above it 설정,
// 시나리오 편집 and 진형 규칙 with the editor ready, 고용무장 편집기 with its package running, 조조전 with the 조조전 feature. An older layout install gets fewer
// slots and loses the upper rows; with one slot there is nothing to fold, so that row is 「모드」 and opens the mod window itself.
static bool title_said;   // start_state: one line a run
static bool add_button(Obj state){
    Obj root=pointer(state,0x4B8);
    const unsigned count=root && pointer(root,0)==image+kRoot?dword(root+0x130,0x10):0;
    if(count!=kCount && count!=kEditorCount && count!=kModCount && count!=kHireCount && count!=kTopCount && count!=kFormsCount){if(!title_said) {title_said=true;start_state::add("title no_screen_data nodes=%u",count);}log_event("ccz_title_layout_missing",count);return false;}
    const unsigned slots[]={kButton,kEditorButton,kModButton,kHireNode,kTopNode,kFormsNode};
    const unsigned have=(count-kCount)/2+1;
    unsigned next=0,where=0;
    Obj p=nullptr,b=nullptr,ep=nullptr,eb=nullptr,mp=nullptr,mb=nullptr,hp=nullptr,hb=nullptr,fp=nullptr,fb=nullptr,rp=nullptr,rb=nullptr;
    auto row=[&](const wchar_t *text,Obj &row_pane,Obj &row_button,unsigned shift){
        if(next>=have)return;
        if(make_row(root,slots[next],text,row_pane,row_button)){if(shift<32)where|=slots[next]<<shift;}else row_pane=row_button=nullptr;
        ++next;
    };
    const bool editor=editor_link::on(),hire=hire_title_bridge::ready();const San14TitleFormsV1 *forms=host_links::title_forms();
#ifndef TITLE_EDITOR_ONLY
    if(have>1)row(L"모드",fp,fb,32);
    row(have>1?L"설정":L"모드",mp,mb,16);
#endif
    if(editor)row(L"시나리오 편집",ep,eb,8);
    if(forms && forms->ready())row(L"진형 규칙",rp,rb,32);
    if(hire)row(L"고용무장 편집기",hp,hb,24);
    if(mod_features.ccz_sprites)row(L"조조전",p,b,0);
    log_event("ccz_title_button_added",(p?1u:0u)|(ep?2u:0u)|(editor?4u:0u)|(mp?8u:0u)|(hp?16u:0u)|(fp?32u:0u)|(rp?64u:0u),count,where);
    if(!title_said) {title_said=true;start_state::add("title mod_button=%d nodes=%u",fp || mp?1:0,count);}   // the first title screen of a run
    if(!p && !ep && !mp && !hp && !fp && !rp)return false;
    current=state;pane=p;button=b;editor_pane=ep;editor_button=eb;mod_pane=mp;mod_button=mb;hire_pane=hp;hire_button=hb;fold_pane=fp;fold_button=fb;forms_pane=rp;forms_button=rb;
    requested=editor_requested=mod_requested=hire_requested=fold_requested=forms_requested=false;
    unfolded=!fp;menu_gone=false;   // folded at first; without 「모드」 there is nothing to open the rows with
    return true;
}
// The ninth row must be attached while the native title constructor is still
// building its output tree. The original 866230 call remains first.
static void __fastcall attach_after_native(Obj root,int id,Obj object,int order){ COST_SCOPE("attach_after_native");
    {TraceCall trace(GA(GA_8685C0),id);next_pick(next_attach,GA(GA_8685C0))(root,id,object,order);}
    if(initializing && root==pointer(initializing,0x4B8))trace_binding(4,root,id,object);
    if(id!=32 || !initializing || initializing_button_added)return;
    if(root!=pointer(initializing,0x4B8) || pointer(root,0)!=image+kRoot)return;
    if(add_button(initializing))initializing_button_added=true;
}
static void intro_visibility(Obj state);
static unsigned long long __fastcall initialize(Obj state){ COST_SCOPE("initialize");
    visibility_logged=false;logged_phase=~0u;phase_frames=0;initializing=state;initializing_button_added=false;
#ifndef TITLE_EDITOR_ONLY   // no mod window there: nothing is switched while the game runs
    const LONG visit=InterlockedIncrement(&settings_live::title_visits);   // read by layout_residue::group_allowed: counted in release builds too (hire1217-26)
    log_event("settings_live_title_visit",static_cast<unsigned>(visit),0,0);   // compat1211-20
#endif
    memset(intro_rows,0,sizeof(intro_rows));
    unsigned long long result;
    {TraceCall trace(GA(GA_506ED0),0);result=next_pick(next_initialize,GA(GA_506ED0))(state);}
    if(current==state)trace_phase(pointer(state,0x4B8),dword(state,0x470),0);
    if(current==state)intro_visibility(state);
    initializing=nullptr;return result;
}
static void __fastcall leave(Obj state,Obj arg){ COST_SCOPE("leave");
    if(hire_title_bridge::window)hire_title_bridge::window->leave(state,arg);   // hire1217: both windows belong to this screen
    if(const San14TitleFormsV1 *t=host_links::title_forms())t->leave(state,arg);   // formrules1228
    mod_window::leave(state,arg);   // compat1210: the mod window pane goes before the native destroy sequence
    if(current==state){ccz_settings::abandon();current=pane=button=editor_pane=editor_button=nullptr;mod_pane=mod_button=hire_pane=hire_button=fold_pane=fold_button=forms_pane=forms_button=nullptr;forms_requested=hire_requested=fold_requested=unfolded=menu_gone=false;requested=editor_requested=editor_waiting=mod_requested=false;memset(intro_rows,0,sizeof(intro_rows));memset(cover_rows,0,sizeof(cover_rows));covering=false;}
    next_pick(next_leave,GA(GA_4FBB70))(state,arg);   // native owns the extra pane through its layout manager
}
// 86F250 requires both low visibility bits. The old 0xA mask copied the
// enabled/focus bits but dropped bit 0, so the dynamically added pane/button
// could be registered and clickable while remaining invisible.
static void sync(Obj own,Obj source,bool shown,unsigned alpha){
    if(!own || !source)return;
    unsigned before=dword(own,0x40),after=(before&~0xBu)|(dword(source,0x40)&(shown?0xBu:0xAu));
    if(before!=after){
        *reinterpret_cast<unsigned *>(own+0x40)=after;
        // Native 86F250 caches inherited visibility at +10. Flag changes must
        // invalidate descendants as well (873370), just as native parent changes do.
        fn<void(__fastcall *)(Obj,int)>(GA(GA_875720))(own,1);
    }
    // 2026-11-03 live trace: native row32 alpha=255, added row37 alpha=0
    // despite flags=7 and valid render nodes. Both were initialized with A0(0),
    // but the ninth row has no native alpha animation. Use the original setter
    // so inherited alpha/render caches follow menu fades and modal transitions.
    if(dword(own,0x30)!=alpha)
        fn<void(__fastcall *)(Obj,int)>(GA(GA_875800))(own,static_cast<int>(alpha));
}
static Obj title_node(Obj root,int id){   // the lookup 866230 does
    Obj resource=pointer(root,0x98);Obj model=resource?pointer(resource,0x10):nullptr;
    return model?fn<Obj(__fastcall *)(Obj,int)>(GA(GA_AD44E0))(model,id):nullptr;
}
static bool playing(Obj root,const char *name){return fn<int(__fastcall *)(Obj,const char *)>(GA(GA_871190))(root,name)!=0;}
// Every row of ours takes the state of the original row 32: its low flags, its alpha, and while the menu goes out the alpha the animation gives
// its node (ACC880 keeps own x parent at node +0x113; the curve sits on their common parent node 12). Once "menu_out" has run to its end the
// rows are fully out and folded, until "menu_in" plays. Folded rows only lose the visibility bit.
static void follow(Obj root){
    Obj peer=fn<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(root+0x130,32);if(!peer)return;
    Obj peer_button=fn<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(peer+0x130,2);
    const bool out=playing(root,"menu_out"),in=playing(root,"menu_in");
    if(out)menu_gone=true;else if(in)menu_gone=false;
    unsigned alpha=dword(peer,0x30);
    unsigned native=256;   // 256 = not read
    if(menu_gone){
        Obj node=out?title_node(root,32):nullptr;
        native=node?node[0x113]:0u;
        if(native<alpha)alpha=native;
        if(!out && fold_pane)unfolded=false;
    }
    struct Row {Obj pane,button;bool shown;};
    const Row rows[]={{fold_pane,fold_button,true},{mod_pane,mod_button,unfolded},{editor_pane,editor_button,unfolded},{forms_pane,forms_button,unfolded},{hire_pane,hire_button,unfolded},{pane,button,unfolded}};
    for(const Row &r:rows){
        if(!r.pane)continue;
        sync(r.pane,peer,r.shown,alpha);
        if(peer_button)sync(r.button,peer_button,true,dword(peer_button,0x30));
    }
#ifndef NO_RUNTIME_LOG
    {   // title1217-2: when the original rows and ours go, one line per change (node alpha of row 32 and of our lowest row, object alphas)
        static unsigned last_a=~0u,last_b=~0u;static ULONGLONG since=0;static bool was=false;static unsigned lines=0;
        if(menu_gone && !was)since=GetTickCount64();
        was=menu_gone;
        Obj a=title_node(root,32),o=title_node(root,kButton);
        const unsigned key=(out?1u:0u)|(in?2u:0u)|(menu_gone?4u:0u)|(unfolded?8u:0u)|((dword(peer,0x40)&0xB)<<8)|((dword(root,0x40)&0xB)<<16);
        const unsigned levels=(a?a[0x113]:0u)|(o?o[0x113]:0u)<<8|(dword(peer,0x30)&0xFF)<<16|(alpha&0xFF)<<24;
        if((key!=last_a || levels!=last_b) && lines<600){last_a=key;last_b=levels;++lines;log_event("title_fade",key,levels,since?static_cast<unsigned>(GetTickCount64()-since):0u);}
    }
#endif
}
// Root vt+0x18 (875170, called by 875280 for every layout once a frame, also under another state): ours follow first, then the original submit.
static void __fastcall submit(Obj root,Obj arg){ COST_SCOPE("submit");
    if(current && root && root==pointer(current,0x4B8) && pointer(root,0)==image+kRoot && dword(current,0x470)>=12)follow(root);
    next_pick(next_submit,GA(GA_875170))(root,arg);
}
// Native phase 12 starts title_out/menu_in (50B800); phases below it are
// logos/loading. Suppress menu rows only, never the title root/logo layers.
// Restore just our visibility bit before native menu transitions can change it.
static void intro_visibility(Obj state){
    Obj root=pointer(state,0x4B8);if(!root || pointer(root,0)!=image+kRoot)return;
    bool intro=dword(state,0x470)<12;
    const unsigned rows=dword(root+0x130,0x10);
    for(unsigned i=0;i<kMenuRows;++i){
        if(static_cast<unsigned>(menu_ids[i])>=rows)continue;
        Obj row=fn<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(root+0x130,menu_ids[i]);
        if(!row)continue;
        if(intro){
            if(!intro_rows[i]){intro_rows[i]=row;intro_visible[i]=dword(row,0x40)&1;}
            if(dword(row,0x40)&1){
                *reinterpret_cast<unsigned *>(row+0x40)&=~1u;
                fn<void(__fastcall *)(Obj,int)>(GA(GA_875720))(row,1);
            }
        }else if(intro_rows[i]==row){
            *reinterpret_cast<unsigned *>(row+0x40)=(dword(row,0x40)&~1u)|intro_visible[i];
            fn<void(__fastcall *)(Obj,int)>(GA(GA_875720))(row,1);intro_rows[i]=nullptr;
        }
    }
}
// compat1210: while the mod window is up every menu row (native and ours) is hidden the way the intro phases hide them (bit 0, 875720),
// so no row takes a click or the focus under the window; the rows this hid come back when it closes.
static void cover(Obj state,bool on){
    if(!on && !covering)return;
    Obj root=pointer(state,0x4B8);if(!root || pointer(root,0)!=image+kRoot)return;
    const unsigned rows=dword(root+0x130,0x10);
    for(unsigned i=0;i<kMenuRows;++i){
        if(static_cast<unsigned>(menu_ids[i])>=rows)continue;
        Obj row=fn<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(root+0x130,menu_ids[i]);
        if(!row)continue;
        if(on){
            if(dword(row,0x40)&1){*reinterpret_cast<unsigned *>(row+0x40)&=~1u;fn<void(__fastcall *)(Obj,int)>(GA(GA_875720))(row,1);cover_rows[i]=row;}
        }else{
            if(cover_rows[i]==row){*reinterpret_cast<unsigned *>(row+0x40)|=1u;fn<void(__fastcall *)(Obj,int)>(GA(GA_875720))(row,1);}
            cover_rows[i]=nullptr;
        }
    }
    if(covering!=on)log_event("ccz_title_cover",on?1u:0u,dword(state,0x470),0);
    covering=on;
}
static void __fastcall frame(Obj state,Obj a,Obj b){ COST_SCOPE("frame");
    if(current==state)intro_visibility(state);
    if(ui_call_trace::sample(ui_call_trace::TitleFrame,4))ui_call_trace::call(ui_call_trace::TitleFrame,GA(GA_50DEC0),next_pick(next_frame,GA(GA_50DEC0)),state,a,b);
    else next_pick(next_frame,GA(GA_50DEC0))(state,a,b);
    if(current!=state || (!pane && !editor_pane && !mod_pane && !hire_pane && !fold_pane && !forms_pane))return;
    Obj root=pointer(state,0x4B8);if(!root)return;
    Obj peer=fn<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(root+0x130,32);
    follow(root);
    intro_visibility(state);
    Obj shown=fold_pane?fold_pane:mod_pane?mod_pane:pane?pane:editor_pane?editor_pane:hire_pane?hire_pane:forms_pane;
    Obj shown_button=fold_pane?fold_button:mod_pane?mod_button:pane?button:editor_pane?editor_button:hire_pane?hire_button:forms_button;
    if(!visibility_logged && peer){
        visibility_logged=true;log_event("ccz_title_visibility_flags",dword(peer,0x40),dword(shown,0x40),shown_button?dword(shown_button,0x40):0);
    }
    unsigned phase=dword(state,0x470);
    if(logged_phase!=phase){
        logged_phase=phase;phase_frames=0;
        log_event("ccz_title_phase",phase,dword(root,0x40),peer?dword(peer,0x40):0);
        log_event("ccz_title_row_flags",phase,dword(shown,0x40),dword(shown_button,0x40));
        trace_phase(root,phase,1);
    }
    ++phase_frames;
    if(phase==19 && (phase_frames==2 || phase_frames==8 || phase_frames==30))trace_phase(root,phase,phase_frames);
    if(fold_pane){   // title1217-1
        if((requested || editor_requested || mod_requested || hire_requested || forms_requested) && unfolded){unfolded=false;follow(root);}   // a pick folds the rows
        if(fold_requested){
            fold_requested=false;
            if(phase==0x13 && !menu_gone && !(dword(fold_button,0x40)&8) && !window_open()){
                unfolded=!unfolded;follow(root);
                log_event("ccz_title_fold",unfolded?1u:0u,phase);
            }
        }
    }
    if(editor_pane){
        // Back at the menu with the request unused (list closed, setup or start failed): the title is the top state in phase 0x13 for
        // 2 s without a break. The editor itself also drops it when a later list opens (a normal 새로시작) and consumes it at the
        // session start.
        if(editor_waiting){
            const bool top=fn<bool(__fastcall *)(Obj)>(GA(GA_572670))(state);
            const ULONGLONG now=GetTickCount64(),waited=now-editor_click_ms;
            if(!top || phase!=0x13){
                if(!top && !editor_covered)log_event("ccz_title_editor_covered",phase,static_cast<unsigned>(waited));
                if(!top)editor_covered=true;
                editor_idle_since=0;
            } else if(!editor_idle_since){
                editor_idle_since=now;
            } else if(now-editor_idle_since>=2000){
                editor_waiting=false;
                log_event("ccz_title_editor_idle",editor_covered?1u:0u,static_cast<unsigned>(waited));
                editor_link::idle();
            }
        }
        if(editor_requested){
            editor_requested=false;
            if(phase==0x13 && !(dword(editor_button,0x40)&8)){
                const bool ok=editor_link::request();
                log_event("ccz_title_editor_start",ok?1u:0u,phase);
                if(ok){
                    editor_waiting=true;editor_covered=false;editor_click_ms=GetTickCount64();editor_idle_since=0;
                    fn<void(__fastcall *)(Obj,Obj,Obj,Obj)>(GA(GA_4A6140))(state,editor_button,state,nullptr);
                    const bool still_top=fn<bool(__fastcall *)(Obj)>(GA(GA_572670))(state);
                    log_event("ccz_title_editor_pushed",dword(state,0x470),still_top?1u:0u);
                }
            }
        }
    }
    if(mod_pane){
        if(mod_requested){
            mod_requested=false;
            if(phase==0x13 && !(dword(mod_button,0x40)&8) && !window_open()){
                const bool ok=mod_window::open(state);
                log_event("ccz_title_mod_open",ok?1u:0u,phase);
            }
        }
        if(mod_window::is_open())mod_window::tick(state,phase,fn<bool(__fastcall *)(Obj)>(GA(GA_572670))(state));
    }
    if(hire_pane){   // hire1217
        if(hire_requested){
            hire_requested=false;
            if(phase==0x13 && !(dword(hire_button,0x40)&8) && hire_title_bridge::ready() && !window_open()) {
                const bool ok=hire_title_bridge::window->open(state);   // outside log_event: release builds drop its arguments (hire1217-26)
                log_event("ccz_title_hire_open",ok?1u:0u,phase);
            }
        }
        if(hire_open())
            hire_title_bridge::window->tick(state,phase,fn<bool(__fastcall *)(Obj)>(GA(GA_572670))(state));
    }
    if(forms_pane)if(const San14TitleFormsV1 *t=host_links::title_forms()){   // formrules1228
        if(forms_requested){
            forms_requested=false;
            if(phase==0x13 && !(dword(forms_button,0x40)&8) && t->ready() && !window_open()){
                const bool ok=t->open(state);
                log_event("ccz_title_forms_open",ok?1u:0u,phase);
            }
        }
        if(t->is_open())t->tick(state,phase,fn<bool(__fastcall *)(Obj)>(GA(GA_572670))(state));
    }
    if(mod_pane || hire_pane || forms_pane)cover(state,window_open());
    if(!pane)return;
    ccz_settings::tick(state);
    if(!requested)return;requested=false;
    if(dword(state,0x470)!=0x13 || (dword(button,0x40)&8))return;
    ui_call_trace::run(ui_call_trace::Show,[]{return ccz_settings::show();});   // next native title frame opens the asynchronous game editor
}
bool install(){
    if(!guards_match()){log_event("ccz_title_guard_rejected");return false;}
    const unsigned kAttachSite=GA(GA_4EAC33);
    layout_client::Transaction tx;
    // Lifetime handlers first; the initialize slot last, so native initialization only creates our objects once
    // everything else is in place (Layout installs in registration order). The CALL target is judged by Layout.
    if(!layout_client::vt(kVtable+16,reinterpret_cast<void *>(&leave),reinterpret_cast<void **>(&next_leave)) ||
       !layout_client::vt(kVtable+40,reinterpret_cast<void *>(&frame),reinterpret_cast<void **>(&next_frame)) ||
       !layout_client::vt(GA(GA_13E7D20),reinterpret_cast<void *>(&submit),reinterpret_cast<void **>(&next_submit)) ||
       !layout_client::call(kAttachSite,reinterpret_cast<void *>(&attach_after_native),reinterpret_cast<void **>(&next_attach)) ||
       !layout_client::vt(kVtable+8,reinterpret_cast<void *>(&initialize),reinterpret_cast<void **>(&next_initialize))) {
        log_event("ccz_title_register_rejected");return false;
    }
    tx.done=true;log_event("ccz_title_installed");log_event("ccz_title_trace_revision",3,kCount,4);return true;
}
}
