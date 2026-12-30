// [game_flow] auto-commands (2026-11-09, user request): the two bottom-left toggles.
// 2026-12-08 (user): one 「위임」 button replaces them; its upward menu (탐색 / 포상 / 설정) and the settings window are drawn by the mod (delegate_panel below).
// State belongs to one save (sidecar .autocmd, end of this file; every new world starts off); the installer switches
// decide whether the module is prepared at all, and a toggle enables its pass. No settings key.
// 자동포상: the player strategy frame (44ED30) calls 17B990 every interactive frame of the player turn
// (never in the turn-start/progress phases). The redirect calls the original first, then one award pass
// per 10-day turn while the toggle is on (local17; local16 keyed it on the game day). Eligible officer: same force as the player's ruler corps,
// p+E6 != 1, loyalty p+E8 <= threshold and < 100, not busy (233BE0 == 0, 234AB0(p,0) == 0).
// The award command is the original one-per-base command (253F0 init, 18C30 ticket slot, 1F3C90 issue,
// 9E00 cleanup); a base is only touched when its corps (vtable+0x80) is the player's corps, and the
// decision table skips gold-short bases and stops when the corps has no command ticket left.
#include "base_roster.h"
#include "auto_commands_policy.h"
#include "scenario_editor_link.h"   // v4 scenario editor: 탐색/포상위임 buttons stay hidden while its panel stands
#include "scenario_editor_search.h"  // 위임 설정 무장 검색: the editor's Korean search (pure header)
#include <functional>
namespace unified_dialogs {bool number_pad(int initial,int minimum,int maximum,std::function<void(bool,int)> done);
    bool number_pad_at(int x,int y,int initial,int minimum,int maximum,std::function<void(bool,int)> done);}   // native_unified_dialogs.inl (ui unit)
#include <string>
// PW25b: native_advisor_overlay.inl (briefing_overlay) is included later in this translation unit by
// native_unified_overlay.inl; the same-TU forward declaration keeps the toast call here.
namespace briefing_overlay { bool available(); void toast(const std::wstring &); void toast_for(const std::wstring &,unsigned); void hold_input(bool on); void hold_input_mode(int mode); void hold_keys(bool on); void hold_keys_by(int owner,bool on); }
// PW36a: the military-report card (add_item in native_advisor_briefing.inl) and its switch [game_flow] advisor_briefing reach this module through
// these links (module boundary 2026-11-16, feature_deps D1/D4/D5). The split install hub fills them (native_split_install.inl
// split_bind_links, first thing in split_prepare); the switch goes by address, so a later split_feature_off is seen as before.
namespace auto_commands_links {static bool (*brief_item)(const std::wstring &text);static const bool *briefing;
// multiplay (2026-11-24): a third main-screen text button (2P hotseat) built, shown and dropped with the two toggles.
static unsigned char *(*extra_build)(unsigned char *layout,unsigned node);static void (*extra_visible)(bool on);static void (*extra_dropped)();}
#ifndef SPLIT_PACKAGE   // s56d: in SAN14F_quick.dll package_ui_links.h has the same names (the state is the convenience module's)
#include "drawn_field.h"   // local481: the code-drawn white search field (shared-overlay; officer_filter and pick_native publish)
#endif
namespace auto_commands {
static bool search_on_state=false,reward_on_state=false;
static int last_date=-1,search_turn=-1;
// 위임 설정 (user 2026-12-08): 포상 기준 (공통, 의리 단계별, 고른 성·관문의 태수), 탐색 제외 무장·제외 거점(소속 무장 전체). 세이브별(.autocmd v3).
static auto_commands_policy::RewardRule reward_rule;
static std::vector<unsigned short> excluded_officers;
static std::vector<unsigned char> excluded_bases,governor_bases;
static void delegate_toggle_menu();
static void delegate_close_all();
static void delegate_drop();                 // the panes are gone with their layout (layout_dtor)
static void delegate_resume();               // after a picker / calculator: back to the settings window
static void(__fastcall *next_frame_call)(Obj);   // Layout registry chain of 44EDD1 -> 17B990 (auto_buttons row)
static int(__fastcall *next_progress_call)(Obj);  // Layout registry chain of 44F281 -> 453310 (auto_buttons row)
static void __fastcall reward_site(Obj a);
static int __fastcall search_site(Obj a);
bool search_on() {return search_on_state;}
bool reward_on() {return reward_on_state;}
int reward_threshold() {return reward_rule.common;}
static Obj manager(){return fn<Obj(__fastcall *)()>(GA(GA_11040))();}
static Obj top_state() { COST_SCOPE("auto_commands:top_state");
    Obj m=manager();if(!m)return nullptr;
    const auto count=*reinterpret_cast<const unsigned long long *>(m+0x10);
    Obj states=pointer(m,0x20);return states && count && count<=256?pointer(states,static_cast<unsigned>((count-1)*8)):nullptr;
}
// Absolute game day, same arithmetic as 32BA50(context+34): (year*12+month)*30+day-31 (pure read).
static int game_day_read() { COST_SCOPE("auto_commands:game_day_read");
    Obj root=world();Obj context=root?pointer(root,0x871E8):nullptr;if(!context)return -1;
    Obj d=context+0x34;return (static_cast<int>(*reinterpret_cast<short *>(d))*12+static_cast<signed char>(d[2]))*30+static_cast<signed char>(d[3])-31;
}
#ifndef NO_RUNTIME_LOG
static unsigned log_lines;
static void log_capped(const char *kind,unsigned a=0,unsigned b=0,unsigned c=0) { COST_SCOPE("auto_commands:log_capped");
    if(log_lines>=200)return;
    ++log_lines;log_event(kind,a,b,c);
}
#endif
// PW36b (user 2026-11-09): the main screen 00_02_00_mein_pk is CGameLayout (vtable GA_13D90E0), setup slot 49
// (GA_13D9268) = GA_4452B0, destroy slot 0 = GA_43BE70. The two toggles are built inside the original setup, right
// after the native icon loop's 0x8685C0 call runs with index 0x4C (GA_44616D) or the dmode 0x52 call (GA_445FA6).
// The patched layout has 92 nodes (86-node KTID 0x24E16FBE) or 96 (90-node KTID 0x036BB544); copy roots are 86/89
// and 90/93 (research/auto_commands/build_main_buttons.py). local330 (2026-11-24): the bank carries a third copy (95/99
// nodes, root 92/96 at x=872) for multiplay's 2P label; 92E430 builds one control per unbound node, so the 2P label
// can no longer borrow the 포상위임 root (layout_ui_clone_unavailable 93 in local326-329). The older 92/96 bank still
// gets both toggles, without the 2P label.
// PW33 (user 2026-11-09, local9): the previous icon copy drew a filter icon and crashed on ui_text. The Layout DLL
// builds both controls itself (clone_control = 92E430) with the native text-button style (hanyou_defo), owns their
// Korean text and click, and releases them in layout_dtor.
void toggle_search();   // defined below; the click functors call them
void toggle_reward();
static const char kButtonsOwner[]="auto_buttons";
static const unsigned kSetupSlot=GA(GA_13D9268),kDtorSlot=GA(GA_13D90E0),
    kNormalSite=GA(GA_44616D),kDmodeSite=GA(GA_445FA6);
static const unsigned kNodes86[3]={86,89,0},kNodes90[3]={90,93,0},kNodes89[3]={86,89,92},kNodes93[3]={90,93,96};   // copy roots (0 = none)
static const int kButtonStyle=3,kButtonKind=0;   // style 3 = hanyou_defo, kind 0 = general text button
// 4452B0 takes five arguments (the fifth on the stack). Forwarding only four made the original read a stale stack slot
// and crash in 86E920 on load (user 2026-11-09, local11 dump: 445327 -> 8704A1 -> 86E9A4, parent pointer -2).
static unsigned long long(__fastcall *next_layout_setup)(Obj,unsigned long long,unsigned long long,unsigned long long,unsigned long long);
static void(__fastcall *next_layout_dtor)(Obj,unsigned long long,unsigned long long,unsigned long long);
static void(__fastcall *next_control_site)(void *,unsigned,void *,unsigned);
static Obj buttons_layout,button_search,button_reward;   // UI thread only
static Obj building_layout;                              // set only while the original layout setup runs
static bool search_ready,reward_ready;                  // install() results, not settings
// PW33: the Layout DLL owns these controls (make_button), so ui_text is the only text path. The old vt+0x1D8
// fallback wrote a text id into the icon-class button and crashed on the next click; it is gone on purpose.
static void set_button_label(Obj button,const wchar_t *text) { COST_SCOPE("auto_commands:set_button_label");
    if(!button)return;
    if(layout_client::ui_text(button,text)!=0) {
#ifndef NO_RUNTIME_LOG
        static bool rejected_logged;
        if(!rejected_logged) {rejected_logged=true;log_event("auto_buttons_text_rejected",0,0,0);}
#endif
    }
}
static void refresh_button_labels() { COST_SCOPE("auto_commands:refresh_button_labels");
    if(!buttons_layout)return;
    // user 2026-12-08: one 「위임」 button (the old 탐색위임 node); 탐색·포상 live in its upward menu.
    // user 2026-12-08 「위임 1/2 2/2 라고 표시」: how many of the two passes are on.
    const unsigned on=(search_on_state?1u:0u)+(reward_on_state?1u:0u);
    set_button_label(button_search,on==2?L"위임 2/2":on==1?L"위임 1/2":L"위임");
}
// ui_text needs an open ui scope (layout_api.h); the click and confirm paths run outside the build hook.
static void refresh_button_labels_scoped() { COST_SCOPE("auto_commands:refresh_button_labels_scoped");
    if(!buttons_layout)return;
    layout_client::UiScope scope(kButtonsOwner);
    if(scope.ok)refresh_button_labels();
}
// multiplay's 2P button lives under this owner's scope: relabel it from outside the build hook (UI thread).
void label_control(Obj control,const wchar_t *text) { COST_SCOPE("auto_commands:label_control");
    if(!buttons_layout || !control)return;
    layout_client::UiScope scope(kButtonsOwner);
    if(scope.ok)set_button_label(control,text);
}
#ifndef NO_RUNTIME_LOG
static unsigned button_flag_word(Obj button) {return button?*reinterpret_cast<unsigned *>(button+0x40):0;}
static unsigned button_flag_pair(Obj button) { COST_SCOPE("auto_commands:button_flag_pair");
    return static_cast<unsigned>(*reinterpret_cast<int *>(button+0x20)) |
           (static_cast<unsigned>(*reinterpret_cast<int *>(button+0x24))<<16);
}
#endif
static void show_toggle_toast(unsigned which,const std::wstring &text) { COST_SCOPE("auto_commands:show_toggle_toast");
    bool shown=false;
    if(auto_commands_links::briefing && *auto_commands_links::briefing && briefing_overlay::available()) {briefing_overlay::toast_for(text,(which+1)<<24);shown=true;}   // group (advisor_messages.h): the same button pressed again replaces its message
#ifndef NO_RUNTIME_LOG
    log_event("auto_toast",which,shown?1u:0u,0);
#else
    (void)which;
#endif
}
// local148 (user 2026-11-14 "전략중일때 숨겼다가 다시 플레이어턴에 보이게"): 44ED30 runs the computer phase in states
// 5 -> 6 -> 3 -> 4 (43C1A0 starts the strategy worker, the 「전략중…」 banner) and never reaches the 17B990 frame there.
// search_site (453310(0), the call right before state 5) hides both toggles; reward_site (17B990, the player frame)
// shows them again. Both run on the 44ED30 UI thread.
static bool buttons_hidden;
static void set_buttons_visible(bool on) { COST_SCOPE("auto_commands:set_buttons_visible");
    if(!buttons_layout || buttons_hidden==!on)return;
    layout_client::UiScope scope(kButtonsOwner);
    if(!scope.ok)return;
    if(!on)delegate_close_all();
    if(button_search)layout_client::ui_show(button_search,on?1:0);
    if(auto_commands_links::extra_visible)auto_commands_links::extra_visible(on);
    buttons_hidden=!on;
}
static void button_clicked(unsigned which) { COST_SCOPE("auto_commands:button_clicked");
    if(which==0)delegate_toggle_menu();
#ifndef NO_RUNTIME_LOG
    log_event("auto_buttons_click",which,search_on_state?1u:0u,reward_on_state?1u:0u);
#endif
}
// PW36b: the click functor runs on the input thread path, so it only queues a pending bit. reward_site drains it on
// the player strategy frame (44ED30 -> 17B990 call site) and runs button_clicked there, where UI work is allowed.
static volatile LONG pending_clicks;
static volatile LONG labels_dirty;   // set by the per-save restore (load host); drained in reward_site
static void __cdecl auto_button_click(void *,void *ctx) { COST_SCOPE("auto_commands:auto_button_click");
    const unsigned which=static_cast<unsigned>(reinterpret_cast<uintptr_t>(ctx));
    if(which<2)InterlockedOr(&pending_clicks,1L<<which);
}
static Obj make_button(Obj layout,unsigned node,unsigned which) { COST_SCOPE("auto_commands:make_button");
    Obj button=static_cast<Obj>(layout_client::ui_button(layout,static_cast<int>(node),kButtonStyle,kButtonKind));
    if(!button)return nullptr;
    set_button_label(button,L"위임");
    layout_client::ui_click(button,&auto_button_click,reinterpret_cast<void *>(static_cast<uintptr_t>(which)));
    return button;
}
// PW36b: controls created after the build function returned stay registered but invisible (docs/UI_ADD_GUIDE.md
// answer summary item 3), so the two toggles are made inside the original CGameLayout setup, right after the native
// icon build call (0x8685C0) that runs for index 0x4C / 0x52. The patched table has 92 or 96 nodes.
// 2026-12-08 (user: retired 포상위임/2P copies leave the screen data): the bank now holds one copy, 86+3 = 89 and 90+3 = 93 nodes
// (research/auto_commands/build_single_button.py). The older three-copy banks still map to their first root only.
static const unsigned kCount86=92,kCount90=96,kCount89=95,kCount93=99,kSingle86=89,kSingle90=93;
static const unsigned kSingleNodes86[3]={86,0,0},kSingleNodes90[3]={90,0,0};
static const unsigned *copy_roots(unsigned nodes) {
    return nodes==kSingle86?kSingleNodes86:nodes==kSingle90?kSingleNodes90:
        nodes==kCount86?kNodes86:nodes==kCount90?kNodes90:nodes==kCount89?kNodes89:nodes==kCount93?kNodes93:nullptr;
}
static void build_buttons(Obj layout) { COST_SCOPE("auto_commands:build_buttons");
    const unsigned nodes=dword(layout+0x130,0x10);
    const unsigned *roots=copy_roots(nodes);
    if(!roots)return;
    layout_client::UiScope scope(kButtonsOwner);
    if(!scope.ok)return;
    if(layout!=buttons_layout) {buttons_layout=layout;button_search=button_reward=nullptr;buttons_hidden=false;}
    // user 2026-12-08: one 「위임」 button on the first copy root; the second root (old 포상위임) is left unbuilt.
    if((search_ready || reward_ready) && !button_search)button_search=make_button(layout,roots[0],0);
    if(roots[2] && auto_commands_links::extra_build)auto_commands_links::extra_build(layout,roots[2]);   // 2P: its own copy root (x=872)
    refresh_button_labels();
#ifndef NO_RUNTIME_LOG
    log_event("auto_buttons_built",nodes,button_search?1u:0u,button_reward?1u:0u);
    if(button_search)log_event("auto_buttons_flags",0,button_flag_word(button_search),button_flag_pair(button_search));
    if(button_reward)log_event("auto_buttons_flags",1,button_flag_word(button_reward),button_flag_pair(button_reward));
#endif
}
// 8685C0(layout,index,object,mode): called twice for the 0x4B/0x4C icon loop and once for dmode 0x52. Run the
// original first, then build on the last icon of the active branch. The layout owner is 4452B0's own param.
static void __fastcall control_site(void *layout,unsigned index,void *object,unsigned z) { COST_SCOPE("auto_commands:control_site");
    next_control_site(layout,index,object,z);
    if(index==0x4C || index==0x52) {
        Obj owner=building_layout?building_layout:static_cast<Obj>(layout);
        if(owner)build_buttons(owner);
    }
}
static unsigned long long __fastcall layout_setup(Obj layout,unsigned long long a,unsigned long long b,unsigned long long c,unsigned long long d) { COST_SCOPE("auto_commands:layout_setup");
    // The setup wrapper only marks the layout as "being built" for the duration of the original call, so the
    // call-site wrapper knows the CGameLayout owner even when the 8685C0 layout argument differs.
    if(layout)building_layout=layout;
    const unsigned long long result=next_layout_setup(layout,a,b,c,d);
#ifndef NO_RUNTIME_LOG
    if(layout) {
        const unsigned nodes=dword(layout+0x130,0x10);
        if(!copy_roots(nodes))log_event("auto_buttons_skip",nodes,0,0);
        log_event("auto_buttons_setup",nodes,button_search?1u:0u,button_reward?1u:0u);
    }
#endif
    if(layout==building_layout)building_layout=nullptr;
    return result;
}
// Before the original destroy, while the parent still exists (UI_RESOURCE_LIFECYCLE 10).
static void __fastcall layout_dtor(Obj layout,unsigned long long a,unsigned long long b,unsigned long long c) { COST_SCOPE("auto_commands:layout_dtor");
    {
        layout_client::UiScope scope(kButtonsOwner);
        // local444 (user 「시작메뉴로 갔는데 게임이 튕겼어」): slot 0 (43BE70) is the scalar deleting destructor, so `a` is its flag (1), not a
        // leave context. The menu pane (the first pane of this owner) then got vt+0x28(pane, 1), faulted halfway (layout_ui_fault 5) and
        // the main layout's destroy crashed on it (17ADF70 under 43BEAE). Release with the application's context, as the original
        // dialog detach does (14DAE0 +0x210; unified_dialogs dispose_sidebar / 45B620).
        Obj application=fn<Obj(__fastcall *)()>(GA(GA_14DAE0))();
        Obj context=application?pointer(application,0x210):nullptr;
        if(scope.ok)layout_client::ui_release(kButtonsOwner,context);
        log_event("auto_buttons_release",context?1u:0u,static_cast<unsigned>(a),0);
    }
    if(layout==building_layout)building_layout=nullptr;
    if(layout==buttons_layout) {buttons_layout=nullptr;button_search=button_reward=nullptr;buttons_hidden=false;delegate_drop();if(auto_commands_links::extra_dropped)auto_commands_links::extra_dropped();}
    next_layout_dtor(layout,a,b,c);
}
static bool install_layout_hooks() { COST_SCOPE("auto_commands:install_layout_hooks");
    layout_client::Transaction tx;
    if(!layout_client::vt(kSetupSlot,reinterpret_cast<void *>(&layout_setup),reinterpret_cast<void **>(&next_layout_setup)) ||
       !layout_client::vt(kDtorSlot,reinterpret_cast<void *>(&layout_dtor),reinterpret_cast<void **>(&next_layout_dtor)) ||
       !layout_client::call(kNormalSite,reinterpret_cast<void *>(&control_site),reinterpret_cast<void **>(&next_control_site)) ||
       !layout_client::call(kDmodeSite,reinterpret_cast<void *>(&control_site),reinterpret_cast<void **>(&next_control_site)) ||
       !layout_client::call(GA(GA_44EDD1),reinterpret_cast<void *>(&reward_site),reinterpret_cast<void **>(&next_frame_call)) ||
       !layout_client::call(GA(GA_44F281),reinterpret_cast<void *>(&search_site),reinterpret_cast<void **>(&next_progress_call))) {
        log_event("auto_buttons_register_rejected",0,0,0);return false;
    }
    tx.done=true;log_event("auto_buttons_registered");return true;
}
// 자동탐색 (PW36b, user 2026-11-09): the main-screen toggle only turns the pass on or off. It no longer queues
// CStrategyAutoSearchState - pushing that screen from the main screen crashed in its setup (727000 -> 6C80D0 ->
// 7161D0 -> 717130). The conditions are the ones the original 인재 > 탐색 > 자동탐색 screen already saved at
// save+0x17B0/0x17B8/0x17B4; search_run reads them right before 진행.
static Obj player_ctx() { COST_SCOPE("auto_commands:player_ctx");
    Obj root=world();Obj save=root?pointer(root,0x871E8):nullptr;if(!save)return nullptr;
    return fn<Obj(__fastcall *)(Obj)>(GA(GA_230270))(fn<Obj(__fastcall *)(Obj)>(GA(GA_330B90))(save));
}
// user 2026-12-08: the menu's 탐색 / 포상 buttons turn a pass on or off; it runs with the settings saved in the 설정 window.
void toggle_search() {
    search_on_state=!search_on_state;
    if(search_on_state)search_turn=-1;   // turning on mid-turn still searches at the next 진행
#ifndef NO_RUNTIME_LOG
    log_event("auto_search_toggle",search_on_state?1u:0u,static_cast<unsigned>(excluded_officers.size()),static_cast<unsigned>(excluded_bases.size()));
#endif
    show_toggle_toast(0,search_on_state?L"주공, 이제부터 탐색은 제가 맡겠습니다. 위임 설정의 조건으로 매 턴 진행 직전에 탐색을 보내겠습니다. 명령서가 모자라면 보내지 않습니다."
                                       :L"주공, 탐색 위임을 거두셨으니 이제부터 탐색은 주공께서 직접 명해 주십시오.");
}
void toggle_reward() {
    reward_on_state=!reward_on_state;
#ifndef NO_RUNTIME_LOG
    log_event("auto_reward_toggle",reward_on_state?1u:0u,static_cast<unsigned>(reward_rule.common),static_cast<unsigned>(governor_bases.size()));
#endif
    show_toggle_toast(1,reward_on_state?L"주공, 이제부터 포상은 제가 맡겠습니다. 위임 설정의 충성 기준으로 매 턴 포상하겠습니다."
                                       :L"주공, 포상 위임을 거두셨으니 이제부터 포상은 주공께서 직접 내려 주십시오.");
}
// One original award command: every eligible officer is written into the command's id slots.
static void issue_award(const unsigned short *ids,unsigned count,Obj base) { COST_SCOPE("auto_commands:issue_award");
    unsigned char cmd[0x18];
    fn<void(__fastcall *)(void *)>(GA(GA_253F0))(cmd);
    unsigned *handle=*reinterpret_cast<unsigned **>(cmd+8);
    const unsigned key=handle?*handle:0;
    for(unsigned i=0;i<count;++i) {
        unsigned *slot=fn<unsigned *(__fastcall *)(Obj,unsigned,int)>(GA(GA_18C30))(image+GA(GA_1B5F9E0),key,1);
        if(slot)*slot=ids[i];
    }
    *reinterpret_cast<Obj *>(cmd+0x10)=base;
    fn<void(__fastcall *)(void *)>(GA(GA_1F3C90))(cmd);
    fn<void(__fastcall *)(void *)>(GA(GA_9E00))(cmd);
}
// Owned cities (ids 1..51) and their 태수 (CITY +0x2E, San14Library structs.md 3.7); owner = 22E3E0 + vt+0x60, as the briefing does.
static bool city_of_force(Obj city,unsigned force) {
    Obj f=fn<Obj(__fastcall *)(Obj)>(GA(GA_22E3E0))(city);
    if(!valid(f))return false;
    return (*reinterpret_cast<unsigned(__fastcall **)(Obj)>(pointer(f,0)+0x60))(f)==force;
}
static int person_stars(Obj p) {return auto_commands_policy::loyalty_stars(*reinterpret_cast<const short *>(p+0x16C));}
// 태수 기준 (user 2026-12-08 「태수는 성 목록 선택하는거 없애자 그냥 소유한 모든 성 관문 태수에 자동으로」): the 태수 (base +0x2E) of every base
// the force holds, gates included (owned_bases), when the 태수 is ours.
static std::vector<unsigned> owned_bases(unsigned force);
static std::vector<unsigned short> force_governors(unsigned force) {
    std::vector<unsigned short> out;Obj root=world();if(!root)return out;
    for(unsigned id:owned_bases(force)) {
        Obj b=fn<Obj(__fastcall *)(Obj,unsigned)>(GA(GA_32E3B0))(root,id);if(!valid(b))continue;
        const unsigned short g=word(b,0x2E);Obj gp=g && g<=6000?table(0x158,g,6000):nullptr;
        if(valid(gp) && fn<unsigned(__fastcall *)(Obj)>(GA(GA_22E870))(gp)==force)out.push_back(g);
    }
    return out;
}
// Award candidates of the force: not E6==1, not busy, and reward_eligible (공통 / 의리 단계별 기준, 고른 성의 태수는 태수 기준).
static void reward_candidates(unsigned force,std::vector<auto_commands_policy::RewardCandidate> &out,const std::vector<unsigned short> &governors) {
    unsigned seen=0,lowest=255,lowest_id=0,busy=0;   // auto_reward_scan: why nobody was picked
    for(unsigned id=1;id<=6000;++id) {
        Obj p=table(0x158,id,6000);
        if(!valid(p))continue;
        if(fn<unsigned(__fastcall *)(Obj)>(GA(GA_22E870))(p)!=force)continue;
        if(p[0xE6]==1)continue;
        const unsigned char loyalty=p[0xE8];
        ++seen;if(loyalty<lowest){lowest=loyalty;lowest_id=id;}
        const bool governor=std::find(governors.begin(),governors.end(),static_cast<unsigned short>(id))!=governors.end();
        if(!auto_commands_policy::reward_eligible(loyalty,person_stars(p),governor,reward_rule))continue;
        // the original award check (1F0D70: not busy 234FF0/234AB0, not already rewarded this turn +0x15E bit 2, loyalty < 100, ...):
        // user 2026-12-08 「원작은 한턴에 포상주면 그 무장은 두번은 포상 못줘」 - the second pass of a turn only catches who was missed.
        if(fn<int(__fastcall *)(Obj)>(GA(GA_1F0D70))(p)==0 || fn<int(__fastcall *)(Obj)>(GA(GA_233BE0))(p)!=0){++busy;continue;}
        out.push_back({static_cast<unsigned short>(id),loyalty,governor});
    }
#ifndef NO_RUNTIME_LOG
    log_capped("auto_reward_scan",seen|(static_cast<unsigned>(governors.size())<<16),lowest|(lowest_id<<8),
               static_cast<unsigned>(out.size())|(busy<<16));
#else
    (void)seen;(void)lowest;(void)lowest_id;(void)busy;
#endif
}
static void reward_turn() { COST_SCOPE("auto_commands:reward_turn");
    Obj root=world();Obj save=root?pointer(root,0x871E8):nullptr;if(!save)return;
    Obj ctx=fn<Obj(__fastcall *)(Obj)>(GA(GA_230270))(fn<Obj(__fastcall *)(Obj)>(GA(GA_330B90))(save));
    if(!ctx)return;
    const unsigned char force=ctx[0x10];
    unsigned tokens=ctx[0x14];
    // user 2026-11-09: one award at the ruler's base, paid from that base's gold, for eligible officers of EVERY corps
    // of the force (the native 포상 window lists them all; the old per-base pass skipped other corps, e.g. 곽유지).
    // Ruler: force object root+0xDF30+force*8 (force < 0x34), ruler person id at +0x10 (San14Sim/docs/orig/structs.md FORCE).
    // 2026-11-19: this read +0x52 until local257 because 717130 also reads that field; structs.md says +0x52 is the 군사, so the
    // award ran at the 군사's base whenever the 군사 lived in another city.
    Obj force_object=pointer(root,0xDF30+(force<0x34?force:0u)*8);
    const unsigned ruler_id=force_object?word(force_object,0x10):0;
    Obj ruler=ruler_id && ruler_id<=6000?table(0x158,ruler_id,6000):nullptr;
    const unsigned short base_id=valid(ruler)?word(ruler,0xE2):0;
    Obj base=base_id?fn<Obj(__fastcall *)(Obj,unsigned)>(GA(GA_32E3B0))(root,base_id):nullptr;
    if(!valid(base)) {
#ifndef NO_RUNTIME_LOG
        log_capped("auto_reward_skip",0,9,ruler_id);
#endif
        return;
    }
    std::vector<auto_commands_policy::RewardCandidate> candidates;
    reward_candidates(force,candidates,force_governors(force));
    Obj vtable=*reinterpret_cast<Obj *>(base);
    const int gold=static_cast<int>(reinterpret_cast<int(__fastcall *)(Obj)>(*reinterpret_cast<void **>(vtable+0x90))(base));
    const std::vector<unsigned short> chosen=auto_commands_policy::reward_pick(candidates,gold,static_cast<int>(tokens));
#ifndef NO_RUNTIME_LOG
    log_capped("auto_reward_ruler",ruler_id,base_id,static_cast<unsigned>(candidates.size()));
    if(chosen.empty())log_capped("auto_reward_skip",base_id,candidates.empty()?3u:tokens<1?2u:1u,static_cast<unsigned>(candidates.size()));
    else log_capped("auto_reward_base",base_id,static_cast<unsigned>(chosen.size()),static_cast<unsigned>(gold));
#endif
    [[maybe_unused]] unsigned awarded_bases=0,awarded_officers=0;
    std::vector<unsigned short> rewarded;   // PW36a: officers the awards actually covered
    if(!chosen.empty()) {
        issue_award(chosen.data(),static_cast<unsigned>(chosen.size()),base);
        rewarded=chosen;awarded_bases=1;awarded_officers=static_cast<unsigned>(chosen.size());
    }
#ifndef NO_RUNTIME_LOG
    log_event("auto_reward_turn",awarded_bases,awarded_officers,static_cast<unsigned>(reward_rule.common));
#endif
    // PW36a (R8d §7-C): report the pass in the military briefing, but only when an award was really issued.
    if(awarded_officers && auto_commands_links::briefing && *auto_commands_links::briefing) {
        const auto officer_name=[](unsigned short id) -> std::wstring {
            Obj p=table(0x158,id,6000);
            if(!valid(p))return {};
            const wchar_t *name=fn<const wchar_t *(__fastcall *)(Obj)>(GA(GA_230950))(p);
            return name?std::wstring(name):std::wstring();
        };
        const unsigned n=awarded_officers;
        std::wstring first,second;
        for(size_t i=0;i<rewarded.size() && (first.empty() || second.empty());++i) {
            std::wstring name=officer_name(rewarded[i]);
            if(name.empty())continue;
            if(first.empty())first=name;else second=name;
        }
        std::wstring text=L"주공을 대신해 ";
        if(!first.empty()) {
            if(n==1)text+=first+L"에게 포상했습니다";
            else if(!second.empty())text+=first+L", "+second+(n>2?L" 외 "+std::to_wstring(n-2)+L"명":std::wstring())+L"에게 포상했습니다";
            else text+=first+L" 외 "+std::to_wstring(n-1)+L"명에게 포상했습니다";
        } else text+=L"장수 "+std::to_wstring(n)+L"명에게 포상했습니다";
        [[maybe_unused]] const bool added=auto_commands_links::brief_item && auto_commands_links::brief_item(text);
#ifndef NO_RUNTIME_LOG
        log_event("auto_reward_brief",n,static_cast<unsigned>(text.size()),added?1u:0u);
#endif
    }
}
static void __fastcall reward_site(Obj a) { COST_SCOPE("auto_commands::reward_site");
    next_frame_call(a);
    set_buttons_visible(!scenario_editor_link::active());
    // PW36b: the main-screen toggles queue a pending bit; drain it here, on the player strategy frame, after the
    // original call. UI work (labels, popup, toast) then runs on the game UI thread that owns this frame.
    if(const LONG clicks=InterlockedExchange(&pending_clicks,0)) {
        if(clicks&1)button_clicked(0);
    }
    if(InterlockedAnd(&labels_dirty,~1L)&1)refresh_button_labels_scoped();
    delegate_resume();
    if(!reward_on_state)return;
    Obj top=top_state();
    if(!top || pointer(top,0)!=image+GA(GA_13D9430))return;
    if(!auto_commands_policy::turn_changed(auto_commands_policy::turn_of(game_day_read()),last_date))return;   // local17: once per turn
    reward_turn();
}
// One search pass at 진행: the same registry the native confirm fills (7161D0) and the same per-officer command
// pair (6DF1B0 -> 1F3F50), capped by the 명령서 the corps holds. 7205C0 never clears person+0x15E bit 0x40, so
// clear it ourselves for every officer of our list (7AAC90 treats 0x40 as excluded).
// user 2026-12-08 (위임 창): the same pass also counts for the window (issue=false): 명령서, officers the native list offers, and
// those left after the window's exclusions (excluded officers and the 태수 of excluded cities). An excluded officer no longer
// uses up a slot: the walk goes on until `tokens` officers are issued.
// 소속 거점 (user 2026-12-08 「제외도시 진류 고르면 소속이 진류인 무장들은 탐색 안하게」): person +0xE2 home base (San14Library structs.md
// PERSON), +0xE4 the current location. local440 excluded by +0xE2 alone and still sent everyone from the chosen cities, so both count
// until the auto_search_candidate log settles which one the 소속 column of the original list shows.
static unsigned home_base(Obj p) {const unsigned h=word(p,0xE2);return base_roster::base(h)?h:word(p,0xE4);}
static unsigned candidate_logs;
struct SearchCount {int tokens=0,cost=0,paper=0;unsigned listed=0,allowed=0,issued=0;bool built=false;};
static SearchCount search_pass(auto_commands_policy::SearchWidgets shown,const std::vector<unsigned short> &officers,
                               const std::vector<unsigned char> &bases,bool issue) { COST_SCOPE("auto_commands:search_pass");
    SearchCount out;
    Obj root=world();Obj save=root?pointer(root,0x871E8):nullptr;if(!save)return out;
    Obj ctx=player_ctx();if(!ctx)return out;
    const int cost=fn<int(__fastcall *)()>(GA(GA_6D5A60))();
    const int tokens=cost>0?static_cast<int>(ctx[0x14])/cost:0;
    out.cost=cost;out.tokens=tokens;out.paper=ctx[0x14];
    if(issue && tokens<1) {
#ifndef NO_RUNTIME_LOG
        log_event("auto_search_skip",1,0,0);
#endif
        return out;
    }
    Obj pool=image+GA(GA_27D4178),registry=image+GA(GA_27D4130);
    alignas(16) static unsigned char state[0x4D0];
    memset(state,0,sizeof(state));
    *reinterpret_cast<Obj *>(state+0x470)=ctx;
    Obj node=fn<Obj(__fastcall *)(Obj,unsigned,Obj)>(GA(GA_18AC0))(pool,0,nullptr);
    if(!node) {
#ifndef NO_RUNTIME_LOG
        log_event("auto_search_skip",2,0,0);
#endif
        return out;
    }
    *reinterpret_cast<Obj *>(state+0x4B0)=image+GA(GA_13466B0);
    *reinterpret_cast<Obj *>(state+0x4B8)=node;
    const unsigned key=*reinterpret_cast<unsigned *>(node);
    Obj table_slot=image+GA(GA_27812C8);Obj old_table=*reinterpret_cast<Obj *>(table_slot);
    alignas(16) static unsigned char areas[0xBB88];
    memset(areas,0,sizeof(areas));
    *reinterpret_cast<Obj *>(table_slot)=areas;
#ifndef NO_RUNTIME_LOG
    // PW36b: keeps the last thing the mod does before entering the original registry build (7161D0 -> 717130) so a
    // crash dump in there can be told apart from a crash in this module's own list walk.
    log_event("auto_search_run_begin",static_cast<unsigned>(tokens),issue?1u:0u,0);
#endif
    // user 2026-11-09 (local11 dump, fault 7178D2): 7161D0 hands 717130 one std::map per corps of the force as
    // state+0x478 + index*0x10 ({head,size}, node 0x30, key at +0x20, int at +0x28). The zeroed state had no array, so
    // 717130 read head 0. Build empty maps with the original head allocator (59170), clear (59230) and free the heads
    // (4EA20, size 0x30) after the call, exactly as 7161D0 handles its own local map of the same node type.
    struct MapHead {Obj head;unsigned long long size;};
    static const unsigned kCorpsMaps=128;
    alignas(16) static MapHead maps[kCorpsMaps];
    for(auto &map:maps) {map.head=fn<Obj(__fastcall *)(Obj)>(GA(GA_59170))(nullptr);map.size=0;}
    *reinterpret_cast<MapHead **>(state+0x478)=maps;
    // user 2026-11-09 ("원작은 금방 뜨던데"): the per-officer distance 2AEC00 is a lookup in the city distance table
    // 2147F38 when it exists, and a full path search (2B0CB0) when it does not. The original 탐색 screen builds the
    // table on enter (72F2D0/730C50 -> 2CF820, constant data) and frees it on leave (722530/722AB0 -> 2FCE60). Do the
    // same around the registry build, and free it only when this pass created it.
    const bool own_distance=!pointer(image,GA(GA_2147F38));
    if(own_distance)fn<void(__fastcall *)()>(GA(GA_2CF820))();
#ifndef NO_RUNTIME_LOG
    LARGE_INTEGER build_from,build_to,build_hz;QueryPerformanceCounter(&build_from);
#endif
    fn<void(__fastcall *)(Obj,Obj,int,int,int)>(GA(GA_7161D0))(state,state+0x4B0,shown.scope,shown.basis,shown.region);
    if(own_distance)fn<void(__fastcall *)()>(GA(GA_2FCE60))();
#ifndef NO_RUNTIME_LOG
    QueryPerformanceCounter(&build_to);QueryPerformanceFrequency(&build_hz);
    log_event("auto_search_build_us",static_cast<unsigned>((build_to.QuadPart-build_from.QuadPart)*1000000/build_hz.QuadPart),own_distance?1u:0u,0);
#endif
    for(auto &map:maps) {
        fn<void(__fastcall *)(MapHead *)>(GA(GA_59230))(&map);
        fn<void(__fastcall *)(Obj,unsigned long long,unsigned long long)>(GA(GA_4EA20))(map.head,1,0x30);
        map.head=nullptr;
    }
    struct Node {Obj person;Node *next;};
    Node *head=nullptr;
    const unsigned key_limit=dword(image,GA(GA_27D4170));
    Obj heads=pointer(image,GA(GA_27D4140));
    if(heads && key<key_limit)head=*reinterpret_cast<Node **>(heads+key*8);
    unsigned count=0;
    for(Node *p=head;p;p=p->next)++count;
    unsigned issued=0,allowed=0;
    for(Node *p=head;p;p=p->next) {
        if(!p->person)continue;
        const unsigned pid=word(p->person,0x10);
        if(pid>6000)continue;
        const unsigned e2=word(p->person,0xE2),e4=word(p->person,0xE4);
        const bool out_=auto_commands_policy::search_excluded(static_cast<unsigned short>(pid),e2,officers,bases) ||
                        auto_commands_policy::search_excluded(static_cast<unsigned short>(pid),e4,officers,bases);
        if(issue && candidate_logs<120){++candidate_logs;log_event("auto_search_candidate",pid,e2|(e4<<16),(out_?1u:0u)|(static_cast<unsigned>(bases.size())<<8));}
        if(out_)continue;
        ++allowed;
        if(!issue || static_cast<int>(issued)>=tokens)continue;
        const unsigned long long area=*reinterpret_cast<unsigned long long *>(areas+pid*8);
        Obj target=fn<Obj(__fastcall *)(Obj,Obj,unsigned long long)>(GA(GA_6DF1B0))(ctx,p->person,area);
        if(!target)continue;
        struct Pair {unsigned long long target,person;} pair{
            reinterpret_cast<unsigned long long>(target),reinterpret_cast<unsigned long long>(p->person)};
        fn<void(__fastcall *)(void *,Obj)>(GA(GA_1F3F50))(&pair,fn<Obj(__fastcall *)(Obj)>(GA(GA_235300))(ctx));
        ++issued;
#ifndef NO_RUNTIME_LOG
        log_capped("auto_search_officer",pid,static_cast<unsigned>(area),0);
#endif
    }
    for(Node *q=head;q;q=q->next)if(q->person)q->person[0x15E]&=static_cast<unsigned char>(~0x40);
    fn<void(__fastcall *)(Obj,unsigned)>(GA(GA_186D0))(registry,key);
    fn<void(__fastcall *)(Obj,Obj)>(GA(GA_18790))(pool,node);
    *reinterpret_cast<Obj *>(table_slot)=old_table;
#ifndef NO_RUNTIME_LOG
    if(issue)log_event("auto_search_run",issued,count,static_cast<unsigned>(tokens));
    else log_event("auto_search_count",allowed,count,static_cast<unsigned>(tokens));
#endif
    out.listed=count;out.allowed=allowed;out.issued=issued;out.built=true;
    return out;
}
static auto_commands_policy::SearchSettings saved_search_settings() {
    Obj root=world();Obj save=root?pointer(root,0x871E8):nullptr;
    if(!save)return {0,1,1};
    return {*reinterpret_cast<int *>(save+0x17B0),*reinterpret_cast<int *>(save+0x17B8),*reinterpret_cast<int *>(save+0x17B4)};
}
static void search_run() { COST_SCOPE("auto_commands:search_run");
    Obj ctx=player_ctx();if(!ctx)return;
    search_pass(auto_commands_policy::widgets_from_save(saved_search_settings()),excluded_officers,excluded_bases,true);
}
// ---------------------------------------------------------------- 위임 패널 (user 2026-12-08 「군사보고 형식으로 다시 만들어 … 시안처럼」)
// local472 (user 2026-12-09 「원작 ui로 하겠다고 했잖아」「안쓰는 코드 확실하게 분리해서 지우고 제대로 겹치는 코드 없이 그려」): the menu
// above the 「위임」 button, the settings window (delegate_native) and its pick window (pick_native) are original-layout windows only; the
// mod draws nothing (the GDI regions of local466..471 are in legacy/delegate_region_removed_20261209). Everything a click changes lives
// in `model` (lock); what touches the game (reading lists, saving to the save block, toggling) is queued to the player frame
// (reward_site -> panel_game_tick). The overlay row "delegate_panel" draws nothing: it takes the window messages while the window is up
// (keys under Layout's keyboard block, right click = back, the wheel scrolls the pick list, typed characters go to the pick search).
#include "delegate_model.h"
namespace delegate_panel {
using namespace auto_commands_policy;
static SRWLOCK lock=SRWLOCK_INIT;
static Model model;
static volatile LONG generation=1,visible,pending,keys_held,held;
enum Act:LONG {AOpen=1,ASave=2,AToggleSearch=4,AToggleReward=8,AListOfficers=16,AListBases=32,AListGovernors=64};
static const int kPickRows=10;   // pick_native's row bars (tools/build_native_panels.py PICK_ROWS)
static bool gate() {return InterlockedCompareExchange(&visible,0,0)!=0 || ::drawn_field::active();}   // local480: or a drawn field is up
static void changed() {   // under lock
    InterlockedIncrement(&generation);
    InterlockedExchange(&visible,model.settings?1:0);
    // DirectInput: the wheel only (no map zoom); the native windows take their clicks through window messages
    const LONG want=model.settings?2:0;
    if(InterlockedExchange(&held,want)!=want)briefing_overlay::hold_input_mode(static_cast<int>(want));
    // local471 (user 「숫자입력기 … 키보드 입력할때 게임 원본에 입력하는거 막아달라」): the keyboard block (Layout) stays on while the
    // window is open, its pick window and the original number pad included (no key reaches the game behind them)
    const LONG keys=model.settings?1:0;
    if(InterlockedExchange(&keys_held,keys)!=keys)briefing_overlay::hold_keys_by(2,keys!=0);
}
// a delegate_panel code from either window (player frame, lock held); the 포상 number fields go to delegate_native::pad_open first
static void click(Model &m,int code) {
    if(m.list) {
        const std::vector<const Row *> rows=filtered(m);
        if(code==CListDone) {
            auto name=[&m](unsigned id){return row_name(m,id);};
            if(m.list==1)m.officer_label=summary(m.officers,name,L"명");
            else if(m.list==2)m.base_label=summary(m.bases,name,L"곳");
            else m.governor_label=summary(m.governors,name,L"곳");
            m.list=0;m.typing=false;m.query.clear();m.rows.clear();return;
        }
        if(code==CQuery)m.typing=true;
        else if(code==CQueryClear){m.query.clear();m.scroll=0;m.typing=true;}
        else if(code>=CRow0 && code<CRow0+kPickRows) {
            const int first=(std::max)(0,(std::min)(m.scroll,(std::max)(0,static_cast<int>(rows.size())-kPickRows)));
            const size_t at=static_cast<size_t>(first+code-CRow0);
            if(at<rows.size()) {
                const unsigned id=rows[at]->id;
                if(m.list==1)toggle_member(m.officers,static_cast<unsigned short>(id));
                else toggle_member(m.list==2?m.bases:m.governors,static_cast<unsigned char>(id));
            }
        }
        return;
    }
    if(code==CTab0)m.tab=0;else if(code==CTab1)m.tab=1;
    else if(code==CClose)m.settings=false;
    else if(code==CSave){InterlockedOr(&pending,ASave);}
    else if(code>=CScope0 && code<CScope0+4)m.w.scope=code-CScope0;
    else if(code>=CBasis0 && code<CBasis0+3)m.w.basis=code-CBasis0;
    else if(code>=CRegion0 && code<CRegion0+2)m.w.region=code-CRegion0;
    else if(code==COfficers){InterlockedOr(&pending,AListOfficers);}
    else if(code==CBases){InterlockedOr(&pending,AListBases);}
    else if(code==CGovBases){InterlockedOr(&pending,AListGovernors);}
}
static void scroll_by(Model &m,int d) {
    const int count=static_cast<int>(filtered(m).size());
    m.scroll=(std::max)(0,(std::min)(m.scroll+d,(std::max)(0,count-kPickRows)));
}
// ---- input (window procedure thread): the native buttons take their own clicks ----
static bool input(HWND,UINT message,WPARAM wparam,LPARAM) {
    if(InterlockedCompareExchange(&visible,0,0)==0)return false;   // the drawn field alone takes no input
    AcquireSRWLockExclusive(&lock);
    Model &m=model;bool used=false,dirty=false;
    if(!m.settings){ReleaseSRWLockExclusive(&lock);return false;}
    if(message==WM_MOUSEWHEEL || message==WM_RBUTTONDOWN || message==WM_RBUTTONUP) {
        used=true;   // no map zoom or right click under the window
        if(message==WM_RBUTTONDOWN && !m.pad_busy) {   // right click = back: the pick window to the settings window, the settings window closes
            if(m.list){m.list=0;m.typing=false;m.query.clear();}else m.settings=false;
            dirty=true;
        } else if(message==WM_MOUSEWHEEL && m.list){scroll_by(m,GET_WHEEL_DELTA_WPARAM(wparam)>0?-3:3);dirty=true;}
    } else if(m.pad_busy) {   // the pad is up: keys are blocked (Layout), the pad takes clicks
    } else if(message==WM_KEYUP || message==WM_SYSKEYDOWN || message==WM_SYSKEYUP) {
        used=true;   // every key stays with the window while it is open; Layout's block clears the key state and the bound actions
    } else if(message==WM_CHAR || message==WM_KEYDOWN || message==WM_IME_CHAR) {
        used=true;
        if(message==WM_KEYDOWN && wparam==VK_ESCAPE){if(m.typing)m.typing=false;else if(m.list){m.list=0;m.query.clear();}else m.settings=false;dirty=true;}
        else if((message==WM_CHAR || message==WM_IME_CHAR) && (m.list==1 || m.list==2) && m.typing) {
            const wchar_t c=static_cast<wchar_t>(wparam);
            if(c==8){if(!m.query.empty())m.query.pop_back();}
            else if(c==13 || c==27)m.typing=false;
            else if(c>=32 && m.query.size()<20)m.query+=c;
            m.scroll=0;dirty=true;
        }
    }
    if(dirty)changed();
    ReleaseSRWLockExclusive(&lock);
    return used;
}
}   // namespace delegate_panel
// ---- 위임 설정: the original-layout window (local453, user 「UI 우리도 원작처럼 구성」, docs/NATIVE_PANELS.md 3-3, 3-6) ----
// The ScreenLayout record 4478851E under the registered, never loaded name 09_01_01_event_list_offset_00_en
// (tools/build_native_panels.py build_delegate): the original auto-search settings window 06_07_01_jinji_search_cn, its three original
// radio rows (styles 0x12/0x13/0x14 as 727000 makes them) and nodes 56..96: title, tabs, 제외 rows, the 포상 tab (의리 plates as
// wide as the number fields under them, user ui1209-20), gold tab lines and 저장/닫기. A click queues its delegate_panel code, the player
// frame runs it. Load failure (record missing, other node count): a toast and the log line auto_delegate_native.
// Runs on the player frame (reward_site) inside the kButtonsOwner scope; the pane goes with ui_release of that owner (layout_dtor).
namespace delegate_native {
using namespace delegate_panel;
static const char kName[]="09_01_01_event_list_offset_00_en";   // KTID 4478851E
// local474: the five captions (제외 무장/도시, 공통·의리별·태수 기준) sit on copies of the original 실행 무장 plate (plates 78..82,
// texts 88..92 after the 의리 texts), node numbers = tools/build_native_panels.py DELEGATE_ALL
enum : int {kNodes=97,kX=438,kY=240,kW=1044,NPlate0=73,NCapPlate0=78,NLoy0=83,NLineTab0=93,NLineTab1a=94,NLineTab1b=95,
    NTitle=56,NTabSearch=57,NTabReward=58,NExOff=59,NExBase=60,NHint=61,NSave=62,NClose=63,
    NCommon=64,NStar0=65,NStarHint=70,NGov=71,NGovHint=72,NExOffCap=88,NExBaseCap=89,NCommonCap=90,NStarCap=91,NGovCap=92};
static const int kRows[3]={6,21,33},kCaps[3]={8,0x17,0x23};
static const int kRadio[9]={9,12,15,18,24,27,30,36,39},kRadioStyle[9]={0x12,0x13,0x13,0x14,0x12,0x13,0x14,0x12,0x14};
static const int kRadioCode[9]={CScope0,CScope0+1,CScope0+2,CScope0+3,CBasis0,CBasis0+1,CBasis0+2,CRegion0,CRegion0+1};
static const int kPadW=302,kPadH=372;   // the original number pad (design px)
static Obj pane,tab[2],radio[9],btn[kNodes];
static bool shown;
static LONG synced=-1;
static SRWLOCK qlock=SRWLOCK_INIT;
static int queue[16];static unsigned queued;
// local473 (user 「원작 창을 1자로 활용하면서 글자를 띄워서」): titles, captions and hints are original text records (no plate; a runtime
// label draws a gold-edged dark plate behind its text), written with ui_node_text (tools/build_native_panels.py TEXT_SPECS)
static void text(int node,const std::wstring &t){if(pane)layout_client::ui_node_text(pane,node,t.c_str());}
static void __cdecl clicked(void *,void *ctx) {   // input path: queue the delegate_panel code, the player frame acts
    AcquireSRWLockExclusive(&qlock);
    if(queued<16)queue[queued++]=static_cast<int>(reinterpret_cast<intptr_t>(ctx));
    ReleaseSRWLockExclusive(&qlock);
}
static Obj make_button(int node,int style,int kind,int code) {
    Obj b=static_cast<Obj>(layout_client::ui_button(pane,node,style,kind));
    if(b)layout_client::ui_click(b,&clicked,reinterpret_cast<void *>(static_cast<intptr_t>(code)));
    return b;
}
static void put(Obj o,const std::wstring &t){if(o)layout_client::ui_text(o,t.c_str());}
// texts, radio states and which tab's parts are visible, from the model (scope held)
static void sync(const Model &m) {
    static const wchar_t *const caps[3]={L"실행 무장",L"귀환 일수",L"중시 항목"};
    for(int i=0;i<3;++i)layout_client::ui_node_text(pane,kCaps[i],caps[i]);
    for(int i=0;i<9;++i)if(radio[i]) {
        const bool scope=i<4,basis=i>=4 && i<7;const int k=scope?i:basis?i-4:i-7;
        put(radio[i],scope?m.scope[k]:basis?m.basis[k]:m.region[k]);
        layout_client::ui_select(radio[i],(scope?m.w.scope:basis?m.w.basis:m.w.region)==k?1:0);
    }
    for(int t=0;t<2;++t)if(tab[t])layout_client::ui_select(tab[t],m.tab==t?1:0);
    put(btn[NExOff],m.officers.empty()?std::wstring(L"고른 무장 없음"):m.officer_label);
    put(btn[NExBase],m.bases.empty()?std::wstring(L"고른 도시 없음"):m.base_label);
    put(btn[NCommon],limit_text(m.rule.common));
    for(int i=0;i<5;++i){const int v=m.rule.stars[i];put(btn[NStar0+i],v==kCommon?std::wstring(L"공통"):std::to_wstring(clamp_threshold(v)));}
    text(NStarHint,L"「공통」 칸은 공통 기준(충성 "+std::to_wstring(clamp_threshold(m.rule.common))+L" 이하)을 따릅니다. 칸을 누르면 그 칸 아래에 숫자판이 뜹니다.");
    put(btn[NGov],limit_text(m.rule.governor));
    const int search=m.tab==0?1:0,reward=1-search;
    for(int r:kRows)layout_client::ui_node_visible(pane,r,search);
    for(Obj r:radio)if(r)layout_client::ui_show(r,search);
    for(int n:{(int)NExOffCap,(int)NExBaseCap,NCapPlate0+0,NCapPlate0+1})layout_client::ui_node_visible(pane,n,search);
    for(int n:{NCapPlate0+2,NCapPlate0+3,NCapPlate0+4})layout_client::ui_node_visible(pane,n,reward);
    for(int n:{(int)NExOff,(int)NExBase})if(btn[n])layout_client::ui_show(btn[n],search);
    for(int n:{(int)NCommonCap,(int)NStarCap,(int)NStarHint,(int)NGovCap,(int)NGovHint,NLoy0+0,NLoy0+1,NLoy0+2,NLoy0+3,NLoy0+4})layout_client::ui_node_visible(pane,n,reward);
    for(int i=0;i<5;++i)layout_client::ui_node_visible(pane,NPlate0+i,reward);
    layout_client::ui_node_visible(pane,NLineTab0,search);
    for(int n:{(int)NLineTab1a,(int)NLineTab1b})layout_client::ui_node_visible(pane,n,reward);
    for(int n:{(int)NCommon,NStar0+0,NStar0+1,NStar0+2,NStar0+3,NStar0+4,(int)NGov})if(btn[n])layout_client::ui_show(btn[n],reward);
}
// player frame, inside panel_open: open (or show again) the window; false = no window (a toast)
static bool open() {
    layout_client::UiScope scope(kButtonsOwner);
    if(!scope.ok) {log_event("auto_delegate_native",1,0,0);return false;}
    // local468: still ours (a destroyed pane leaves the Layout ledger: ui_node_rects refuses it). Registered once (vt+0x38 adds a
    // list entry on every call), so the reuse path only shows it again.
    static int alive[5];
    if(pane && layout_client::ui_node_rects(pane,alive,1)>=0) {
        layout_client::ui_show(pane,1);shown=true;synced=-1;
        log_event("auto_delegate_native",0,dword(pane,0x40),1);return true;
    }
    pane=nullptr;tab[0]=tab[1]=nullptr;for(Obj &r:radio)r=nullptr;for(Obj &b:btn)b=nullptr;shown=false;
    unsigned why=0,made=0;
    Obj p=static_cast<Obj>(layout_client::ui_sublayout(nullptr,kName,static_cast<float>(kX),static_cast<float>(kY)));
    if(!p)why=3;
    else if(dword(p+0x130,0x10)!=static_cast<unsigned>(kNodes)) {why=4;layout_client::ui_show(p,0);}   // the name fell back elsewhere
    else {
        pane=p;
        for(int i=0;i<9;++i)if((radio[i]=make_button(kRadio[i],kRadioStyle[i],1,kRadioCode[i])))++made;
        if((tab[0]=make_button(NTabSearch,9,1,CTab0)))++made;
        if((tab[1]=make_button(NTabReward,10,1,CTab1)))++made;
        static const int plain[][2]={{NExOff,COfficers},{NExBase,CBases},{NSave,CSave},{NClose,CClose},{NCommon,CCommon},
            {NStar0,CStar0},{NStar0+1,CStar0+1},{NStar0+2,CStar0+2},{NStar0+3,CStar0+3},{NStar0+4,CStar0+4},{NGov,CGovernor}};
        for(const auto &d:plain)if((btn[d[0]]=make_button(d[0],3,0,d[1])))++made;
        for(int i=0;i<5;++i)text(NLoy0+i,L"의리 "+std::to_wstring(i+1));
        put(tab[0],L"탐색 위임");put(tab[1],L"포상 위임");put(btn[NSave],L"저장");put(btn[NClose],L"닫기");
        text(NTitle,L"위임 설정");text(NExOffCap,L"제외 무장");text(NExBaseCap,L"제외 도시");
        text(NHint,L"저장하면 두 탭이 함께 저장됩니다");
        text(NCommonCap,L"공통 기준");text(NStarCap,L"의리별 기준");
        text(NGovCap,L"태수 기준");text(NGovHint,L"의리와 상관없이 모든 성과 관문의 태수");
        if(layout_client::ui_activate(pane)<0)why=5;
        else if(made!=22)why=6;
        shown=true;synced=-1;
        int x=0,y=0;layout_client::ui_position(pane,&x,&y);
        log_event("auto_delegate_native_position",static_cast<unsigned>(x),static_cast<unsigned>(y),made);
    }
    log_event("auto_delegate_native",why,pane?dword(pane,0x40):0u,0);
    if(why==5) {layout_client::ui_show(pane,0);shown=false;}
    return pane && why!=5;
}
// local470/472 (user 「숫자입력기는 숫자 누른칸에서 보여야지」): the pad's top-left under the pressed field node (ui_node_rects, design px),
// left edges aligned; above the field when it would run off the bottom; kept on the 1920x1080 design screen (scope held)
static void pad_place(Model &m,int code) {
    const int node=code==CCommon?NCommon:code==CGovernor?NGov:code>=CStar0 && code<CStar0+5?NStar0+code-CStar0:-1;
    static int r[kNodes*5];
    const int n=node>=0?layout_client::ui_node_rects(pane,r,kNodes):0;
    const int *f=node>=0?r+node*5:r;
    if(n>=kNodes && f[2]>0 && f[3]>0) {
        m.pad_x=f[0];m.pad_y=f[1]+f[3]+6;
        if(m.pad_y+kPadH>1080-8)m.pad_y=f[1]-6-kPadH;
    } else {m.pad_x=kX+kW+8;m.pad_y=kY+120;}
    m.pad_x=(std::max)(8,(std::min)(m.pad_x,1920-8-kPadW));m.pad_y=(std::max)(8,(std::min)(m.pad_y,1080-8-kPadH));
}
// 공통 / 의리 1..5 / 태수 fields: the original number pad (user local456 「숫자 입력기 (원작 디자인)」). 의리 0 = 공통 기준 (kCommon).
// False = not a number field or the pad did not open.
static bool pad_open(int code) {   // player frame, scope and model lock held
    int target=-1,now=0;
    if(code==CCommon){target=0;now=model.rule.common;}
    else if(code==CGovernor){target=6;now=model.rule.governor;}
    else if(code>=CStar0 && code<CStar0+5){target=code-CStar0+1;const int v=model.rule.stars[target-1];now=v==kCommon?0:v;}
    if(target<0)return false;
    now=now<0?0:now>100?100:now;
    pad_place(model,code);
    const bool opened=unified_dialogs::number_pad_at(model.pad_x,model.pad_y,now,0,100,[target](bool ok,int v) {
        AcquireSRWLockExclusive(&lock);
        model.pad_busy=false;
        if(ok) {
            v=v<0?0:v>100?100:v;
            if(target==0)model.rule.common=clamp_threshold(v);
            else if(target==6)model.rule.governor=clamp_threshold(v);
            else model.rule.stars[target-1]=v==0?kCommon:clamp_threshold(v);
        }
        changed();
        ReleaseSRWLockExclusive(&lock);
        log_event("auto_delegate_pad",static_cast<unsigned>(target),ok?static_cast<unsigned>(v):9999u,1);
    });
    log_event("auto_delegate_pad",static_cast<unsigned>(target),static_cast<unsigned>(now),opened?0u:2u);
    log_event("auto_delegate_pad_at",static_cast<unsigned>(model.pad_x),static_cast<unsigned>(model.pad_y),static_cast<unsigned>(code));
    if(opened)model.pad_busy=true;
    return opened;
}
// player frame (delegate_resume): queued clicks into the model, then texts and visibility when the model changed
static void tick() {
    if(!pane)return;
    layout_client::UiScope scope(kButtonsOwner);
    if(!scope.ok)return;
    if(shown) {   // s65 (refactor1214-29, user 「마우스가 지나간자리에 하이라이트가 남음」): the hover light goes when the mouse has left
        Obj lit[2+9+kNodes];int m=0;
        for(Obj t:tab)lit[m++]=t;
        for(Obj r:radio)lit[m++]=r;
        for(Obj b:btn)if(b)lit[m++]=b;
        layout_client::ui_hover_reset(reinterpret_cast<void *const *>(lit),m);
    }
    int codes[16];unsigned n=0;
    AcquireSRWLockExclusive(&qlock);n=queued;for(unsigned i=0;i<n;++i)codes[i]=queue[i];queued=0;ReleaseSRWLockExclusive(&qlock);
    if(n) {
        AcquireSRWLockExclusive(&lock);
        for(unsigned i=0;i<n;++i)if(model.settings && model.native && !model.list && !model.pad_busy && !pad_open(codes[i]))click(model,codes[i]);
        changed();
        ReleaseSRWLockExclusive(&lock);
    }
    const LONG gen=InterlockedCompareExchange(&generation,0,0);
    if(gen==synced)return;
    AcquireSRWLockShared(&lock);const Model m=model;ReleaseSRWLockShared(&lock);
    synced=gen;
    // a list opens the pick window (pick_native) in its place; this one stays up until the pick window is shown (no empty frame)
    const bool want=m.settings && m.native && (!m.list || !m.native_pick);
    if(want!=shown){layout_client::ui_show(pane,want?1:0);shown=want;}
    if(want)sync(m);
}
static void drop() {pane=nullptr;tab[0]=tab[1]=nullptr;for(Obj &r:radio)r=nullptr;for(Obj &b:btn)b=nullptr;shown=false;synced=-1;}
}   // namespace delegate_native
// ---- local461: the pick window for 제외 무장 / 제외 도시 (user mockups v5/v6/v8) as an original-layout window ----
// Layout 11_01_08_00_item_en (KTID 4ACE73EE, tools/build_native_panels.py PICK_*): list frame 640x640, title, search field (officers)
// or note (cities), five column captions, nine row buttons with five cells, ▲/▼, hint, 뒤로/결정. Columns: officers 무장 / 소속 / 신분 /
// 개성 (user 「제외 무장 고르기에 신분 개성 같이 보이게」; the 개성 cell runs into the empty fifth, each trait in 「[ ]」), cities 거점 /
// 종류 / 태수 / 소속 무장 / 군단. Rows, filter, scroll and the chosen ids stay in delegate_panel's model; the search types through the
// overlay row's window input (m.typing, WM_CHAR), focused when the officer list opens. Chosen rows read 「✓ 이름」 (a standard button has
// no selected skin). 뒤로 restores the ids as they were when the window opened. Failure to open: the list closes with a toast.
namespace pick_native {
using namespace delegate_panel;
static const char kName[]="11_01_08_00_item_en";
// local473: text nodes (title 37, note 40, column captions 41..49, hint 142) are original text records written with ui_node_text.
// local475 (user 「제외무장 선택 패널이랑 제외도시 선택 패널을 폭을 좀 넓히란거야」「지금 아무것도 안보여」): 1200 wide; each row is a run of
// original radio segments, one per column (0x12 / 0x13 / 0x14, kind 1), each showing its own text; officers 4 columns (nodes 50..89),
// cities 5 (90..139), one set visible. A row's segments share the click code and ui_select (orange = chosen); empty rows stay as
// disabled bars. tools/build_native_panels.py PICK_PRESETS gives the node order.
enum : int {kNodes=145,kX=360,kY=136,kSegO=4,kSegC=5,
    NTitle=37,NField=38,NClear=39,NNote=40,NHeadO=41,NHeadC=45,NSegO=50,NSegC=90,NUp=140,NDown=141,NHint=142,NBack=143,NOk=144};
static const int kSegStyle[3]={0x12,0x13,0x14};
static int seg_node(bool officers,int r,int c){return officers?NSegO+r*kSegO+c:NSegC+r*kSegC+c;}
enum : int {PBack=-1,PUp=-2,PDown=-3};   // codes of this window only (the others are delegate_panel codes)
static Obj pane,btn[kNodes];
static bool shown;static int open_list;
static LONG synced=-1;
static std::vector<unsigned short> keep_officers;static std::vector<unsigned char> keep_bases;
static SRWLOCK qlock=SRWLOCK_INIT;
static int queue[16];static unsigned queued;
static void __cdecl clicked(void *,void *ctx) {
    AcquireSRWLockExclusive(&qlock);
    if(queued<16)queue[queued++]=static_cast<int>(reinterpret_cast<intptr_t>(ctx));
    ReleaseSRWLockExclusive(&qlock);
}
static void put(Obj o,const std::wstring &t){if(o)layout_client::ui_text(o,t.c_str());}
struct Cell {Obj b=nullptr;std::wstring t;int has=-1,sel=-1;};   // local480: what sync last wrote to a row segment
static Cell seen[kNodes];
static void text(int node,const std::wstring &t){if(pane)layout_client::ui_node_text(pane,node,t.c_str());}
// local468 (user local467 「무장위임에 결정 뒤로 버튼도 없어서」): registered with the UI manager once on creation (vt+0x38; local461..467
// never did, so the frame and texts were neither drawn nor updated); the reuse path only shows it again (ui_node_rects = still ours).
static bool open() {   // scope held
    static int alive[5];
    if(pane && layout_client::ui_node_rects(pane,alive,1)>=0){layout_client::ui_show(pane,1);return true;}
    pane=nullptr;for(Obj &b:btn)b=nullptr;
    unsigned why=0,made=0;
    Obj p=static_cast<Obj>(layout_client::ui_sublayout(nullptr,kName,static_cast<float>(kX),static_cast<float>(kY)));
    if(!p)why=3;
    else if(dword(p+0x130,0x10)!=static_cast<unsigned>(kNodes)){why=4;layout_client::ui_show(p,0);}
    else {
        pane=p;
        auto make=[&](int node,int code,int style,int kind){Obj b=static_cast<Obj>(layout_client::ui_button(pane,node,style,kind));
            if(b){layout_client::ui_click(b,&clicked,reinterpret_cast<void *>(static_cast<intptr_t>(code)));btn[node]=b;++made;}};
        make(NField,CQuery,3,0);make(NClear,CQueryClear,3,0);make(NUp,PUp,3,0);make(NDown,PDown,3,0);make(NBack,PBack,3,0);make(NOk,CListDone,3,0);
        for(int set=0;set<2;++set) {
            const int n=set?kSegC:kSegO;
            for(int r=0;r<kPickRows;++r)for(int c=0;c<n;++c)make(seg_node(set==0,r,c),CRow0+r,kSegStyle[c==0?0:c==n-1?2:1],1);
        }
        put(btn[NClear],L"지우기");put(btn[NUp],L"▲");put(btn[NDown],L"▼");put(btn[NBack],L"뒤로");put(btn[NOk],L"결정");
        if(layout_client::ui_activate(pane)<0)why=5;
        else if(made!=6+kPickRows*(kSegO+kSegC))why=6;
    }
    log_event("auto_delegate_pick",why,made,pane?dword(pane,0x40):0u);
    return pane && why!=5 && why!=6;
}
static void sync(const Model &m) {   // scope held
    const bool officers=m.list==1;
    const std::vector<const Row *> rows=filtered(m);
    const int count=static_cast<int>(rows.size()),first=(std::max)(0,(std::min)(m.scroll,(std::max)(0,count-kPickRows)));
    text(NTitle,officers?L"제외 무장 선택":L"제외 도시 선택");
    text(NNote,!officers?std::wstring(L"고른 성과 관문에 소속된 무장은 탐색을 보내지 않습니다."):
        count?std::wstring():std::wstring(L"찾는 조건에 맞는 무장이 없습니다. 검색어를 지워 보세요."));
    // local480: both lists search (user 「제외무장 제외소속도시도 … 하얀색 검색창」); the word shows in the drawn white field over node 38
    if(btn[NField])layout_client::ui_show(btn[NField],1);
    if(btn[NClear])layout_client::ui_show(btn[NClear],1);
    {   // typed English letters show (and match) as Hangul
        bool letters=!m.query.empty();for(wchar_t c:m.query)if(!((c>=L'a' && c<=L'z') || (c>=L'A' && c<=L'Z')))letters=false;
        const std::wstring q=letters?ksearch::keys_to_hangul(m.query):m.query;
        const std::wstring hint=officers?L"이름, 개성, 소속으로 찾기":L"거점, 태수 이름으로 찾기";
        put(btn[NField],q.empty()?hint:q);   // under the drawn field (seen only without the overlay row)
        static int r[kNodes*5];
        if(layout_client::ui_node_rects(pane,r,kNodes)>NField)::drawn_field::publish(::drawn_field::SPick,r+NField*5,q,hint,m.typing,nullptr);
    }
    static const wchar_t *const ho[kSegO]={L"무장",L"소속",L"신분",L"개성"},*const hc[kSegC]={L"거점",L"종류",L"태수",L"소속 무장",L"군단"};
    for(int c=0;c<kSegO;++c){text(NHeadO+c,ho[c]);layout_client::ui_node_visible(pane,NHeadO+c,officers?1:0);}
    for(int c=0;c<kSegC;++c){text(NHeadC+c,hc[c]);layout_client::ui_node_visible(pane,NHeadC+c,officers?0:1);}
    for(int set=0;set<2;++set) {   // the other set is hidden
        const bool mine=(set==0)==officers;const int n=set?kSegC:kSegO;
        for(int r=0;r<kPickRows;++r)for(int c=0;c<n;++c)if(Obj b=btn[seg_node(set==0,r,c)])if(!mine){layout_client::ui_show(b,0);seen[seg_node(set==0,r,c)]=Cell{};}
    }
    const int n=officers?kSegO:kSegC;
    for(int r=0;r<kPickRows;++r) {
        const bool has=first+r<count;
        std::wstring cell[kSegC];bool sel=false;
        if(has) {
            const Row &row=*rows[static_cast<size_t>(first+r)];
            for(int c=0;c<3 && c<static_cast<int>(row.cells.size());++c)cell[c]=row.cells[static_cast<size_t>(c)];
            if(officers) {   // 개성 (local474 user 「[] 이거 없애고 … 개성1, 개성2, 개성3」)
                std::wstring t;for(const std::wstring &x:row.traits){if(!t.empty())t+=L", ";t+=x;}
                cell[3]=t.empty()?std::wstring(L"—"):t;
            } else for(int c=3;c<kSegC && c<static_cast<int>(row.cells.size());++c)cell[c]=row.cells[static_cast<size_t>(c)];
            sel=chosen(m,row.id);
        }
        for(int c=0;c<n;++c)if(Obj b=btn[seg_node(officers,r,c)]) {   // local480: only what changed (a sync used to rewrite all 40 cells)
            Cell &k=seen[seg_node(officers,r,c)];
            if(k.b!=b){k=Cell{};k.b=b;}
            const bool fresh=k.has<0;
            if(fresh)layout_client::ui_show(b,1);
            if(k.has!=(has?1:0)){layout_client::ui_enable(b,has?1:0);k.has=has?1:0;}   // empty rows: disabled bars (user 「휑하네」)
            if(fresh || k.t!=cell[c]){put(b,cell[c]);k.t=cell[c];}
            if(k.sel!=(sel?1:0)){layout_client::ui_select(b,sel?1:0);k.sel=sel?1:0;}
        }
    }
    const size_t picked=officers?m.officers.size():m.bases.size();
    std::wstring hint=std::to_wstring(picked)+(officers?L"명 선택":L"곳 선택");
    if(!officers) {   // 소속 무장 of the chosen bases (the fourth cell of their rows)
        int men=0;for(const Row &row:m.rows)if(std::find(m.bases.begin(),m.bases.end(),static_cast<unsigned char>(row.id))!=m.bases.end() && row.cells.size()>3)men+=_wtoi(row.cells[3].c_str());
        hint+=L" · "+std::to_wstring(men)+L"명 제외";
    } else hint+=L" · 누르면 선택, 다시 누르면 해제";
    text(NHint,hint);
    if(btn[NUp])layout_client::ui_show(btn[NUp],count>kPickRows?1:0);
    if(btn[NDown])layout_client::ui_show(btn[NDown],count>kPickRows?1:0);
}
// player frame (delegate_resume), before delegate_native::tick
static void tick() {
    AcquireSRWLockShared(&lock);const int list=model.settings && model.native?model.list:0;const bool pick=model.native_pick;ReleaseSRWLockShared(&lock);
    const bool want=list==1 || list==2;
    if(!want) {
        ::drawn_field::clear(::drawn_field::SPick);   // local480: the field goes in the frame the window hides
        if(shown){layout_client::UiScope scope(kButtonsOwner);if(scope.ok && pane)layout_client::ui_show(pane,0);shown=false;}
        if(pick){AcquireSRWLockExclusive(&lock);model.native_pick=false;changed();ReleaseSRWLockExclusive(&lock);}
        open_list=0;AcquireSRWLockExclusive(&qlock);queued=0;ReleaseSRWLockExclusive(&qlock);
        return;
    }
    layout_client::UiScope scope(kButtonsOwner);
    if(!scope.ok)return;
    if(!shown || open_list!=list) {
        if(!open()) {   // no window: close the list again
            AcquireSRWLockExclusive(&lock);model.list=0;model.typing=false;model.query.clear();changed();ReleaseSRWLockExclusive(&lock);
            show_toggle_toast(0,L"주공, 고르기 창을 열지 못했습니다. 로그를 확인해 주십시오.");
            return;
        }
        shown=true;open_list=list;synced=-1;
        AcquireSRWLockExclusive(&lock);
        model.native_pick=true;model.typing=true;keep_officers=model.officers;keep_bases=model.bases;changed();   // the search is focused
        ReleaseSRWLockExclusive(&lock);
    }
    {   // s65 (refactor1214-29): as the 위임 설정 window; the other list's rows are hidden, so only this one's
        Obj lit[kNodes];int m=0;
        const int from=list==1?NSegO:NSegC,to=list==1?NSegC:NUp;
        for(int node=0;node<kNodes;++node)if(btn[node] && (node<NSegO || node>=NUp || (node>=from && node<to)))lit[m++]=btn[node];
        layout_client::ui_hover_reset(reinterpret_cast<void *const *>(lit),m);
    }
    int codes[16];unsigned n=0;
    AcquireSRWLockExclusive(&qlock);n=queued;for(unsigned i=0;i<n;++i)codes[i]=queue[i];queued=0;ReleaseSRWLockExclusive(&qlock);
    if(n) {
        AcquireSRWLockExclusive(&lock);
        for(unsigned i=0;i<n;++i) {
            const int code=codes[i];
            if(code==PUp){scroll_by(model,-kPickRows);continue;}
            if(code==PDown){scroll_by(model,kPickRows);continue;}
            if(code==PBack){model.officers=keep_officers;model.bases=keep_bases;click(model,CListDone);continue;}
            click(model,code);
        }
        changed();
        ReleaseSRWLockExclusive(&lock);
    }
    const LONG gen=InterlockedCompareExchange(&generation,0,0);
    if(gen==synced)return;
    AcquireSRWLockShared(&lock);const Model m=model;ReleaseSRWLockShared(&lock);
    if(m.list!=1 && m.list!=2)return;
    synced=gen;sync(m);
}
static void drop(){::drawn_field::clear(::drawn_field::SPick);for(Cell &k:seen)k=Cell{};pane=nullptr;for(Obj &b:btn)b=nullptr;shown=false;open_list=0;synced=-1;}
}   // namespace pick_native
// ---- 위임 패널: the player-frame side (game memory, the save block, toggles) ----
static std::wstring native_text(unsigned id,const wchar_t *fallback) {
    const wchar_t *t=reinterpret_cast<const wchar_t *>(fn<unsigned long long(__fastcall *)(unsigned)>(GA(GA_30F010))(id));
    return t && *t?std::wstring(t):std::wstring(fallback);
}
static std::wstring person_name(Obj p) {
    const wchar_t *name=valid(p)?fn<const wchar_t *(__fastcall *)(Obj)>(GA(GA_230950))(p):nullptr;
    return name?std::wstring(name):std::wstring();
}
// 성·관문: city ids 1..51, gate ids 0x34..0x3D (San14Library structs.md 3.7/3.8)
static Obj base_object(unsigned id);
static std::wstring base_name(unsigned id);
static Obj base_object(unsigned id) {
    Obj root=world();if(!root || !base_roster::base(id))return nullptr;
    Obj b=fn<Obj(__fastcall *)(Obj,unsigned)>(GA(GA_32E3B0))(root,id);
    if(!valid(b))return nullptr;
    return id>51 || word(b,0x4E)==id?b:nullptr;   // gates (0x34..0x3D): the object 32E3B0 returns for the id
}
static std::wstring base_name(unsigned id) {
    Obj b=base_object(id);std::wstring name;
    if(b && base_roster::city(id)) {
        const unsigned hex=fn<unsigned short(__fastcall *)(Obj)>(GA(GA_22F190))(b);
        Obj tile=hex<48400?table(0xE270,hex,48399):nullptr;
        const unsigned area=valid(tile)?word(tile,0x12):0;
        Obj place=area && area<=500?table(0x6CAF0,area,500):nullptr;
        if(valid(place)) {const wchar_t *s=reinterpret_cast<const wchar_t *>(place+0x10);for(unsigned i=0;i<100 && s[i];++i)name.push_back(s[i]);}
    } else if(b) {const wchar_t *s=reinterpret_cast<const wchar_t *>(b+0x12);for(unsigned i=0;i<16 && s[i];++i)name.push_back(s[i]);}
    return name.empty()?L"거점 "+std::to_wstring(id):name;
}
// Bases of the force for the lists: the owned cities, and every base (성 or 관문) an officer of the force belongs to or stands in
// (local441 log: officers in gates 53..55 kept searching with 「제외 도시」 all chosen - the city owner test 22E3E0 does not take gates).
static std::vector<unsigned> owned_bases(unsigned force) {
    bool has[base_roster::kSlots]={};
    for(unsigned id=1;id<=base_roster::last_city();++id)if(Obj b=base_roster::city(id)?base_object(id):nullptr)if(city_of_force(b,force))has[id]=true;
    for(unsigned id=1;id<=6000;++id) {
        Obj p=table(0x158,id,6000);
        if(!valid(p) || fn<unsigned(__fastcall *)(Obj)>(GA(GA_22E870))(p)!=force)continue;
        for(unsigned at:{0xE2u,0xE4u}){const unsigned b=word(p,at);if(base_roster::base(b) && base_object(b))has[b]=true;}
    }
    std::vector<unsigned> out;for(unsigned id=1;id<base_roster::kSlots;++id)if(has[id])out.push_back(id);
    return out;
}
static std::wstring trait_name(unsigned t) {
    Obj trait=t>355?host_links::extra_trait(t):t?table(0x7DD18,t,355):nullptr;std::wstring out;if(!valid(trait))return out;
    const wchar_t *s=reinterpret_cast<const wchar_t *>(trait+0x10);for(unsigned i=0;i<6 && s[i];++i)out.push_back(s[i]);
    return out;
}
static void panel_flags(delegate_panel::Model &m) {   // under the panel lock
    m.search_on=search_on_state;m.reward_on=reward_on_state;m.search_ok=search_ready;m.reward_ok=reward_ready;
}
static void panel_open() {
    using namespace delegate_panel;
    static const unsigned scope_ids[4]={0x377,0x378,0x379,0x37A},basis_ids[3]={0x446,0x447,0x448},region_ids[2]={0x37B,0x37C};
    static const wchar_t *const scope_fb[4]={L"모든 무장",L"각 담당관 외",L"지역담당관 외",L"도시담당관 외"};
    static const wchar_t *const basis_fb[3]={L"10일 이내",L"20일 이내",L"제한 없음"},*const region_fb[2]={L"군사추천 우선",L"능력 우선"};
    Model next;
    for(int i=0;i<4;++i)next.scope[i]=native_text(scope_ids[i],scope_fb[i]);
    for(int i=0;i<3;++i)next.basis[i]=native_text(basis_ids[i],basis_fb[i]);
    for(int i=0;i<2;++i)next.region[i]=native_text(region_ids[i],region_fb[i]);
    next.w=auto_commands_policy::widgets_from_save(saved_search_settings());
    next.officers=excluded_officers;next.bases=excluded_bases;next.governors=governor_bases;next.rule=reward_rule;
    auto officer=[](unsigned id){return person_name(table(0x158,id,6000));};
    next.officer_label=summary(next.officers,officer,L"명");
    next.base_label=summary(next.bases,&base_name,L"곳");
    next.governor_label=summary(next.governors,&base_name,L"곳");
    const bool native=delegate_native::open();   // the original-layout window (texts on the next tick)
    next.native=native;
    AcquireSRWLockExclusive(&lock);
    next.tab=model.tab;next.menu_x=model.menu_x;next.menu_y=model.menu_y;next.settings=native;next.menu=false;   // local466: no window, nothing (old page retired)
    model=std::move(next);panel_flags(model);changed();
    ReleaseSRWLockExclusive(&lock);
    log_event("auto_delegate_open",native?1u:0u,0,0);
    if(!native)show_toggle_toast(0,L"주공, 위임 설정 창을 열지 못했습니다. 로그를 확인해 주십시오.");
}
static void panel_save() {
    using namespace delegate_panel;
    AcquireSRWLockExclusive(&lock);
    const auto_commands_policy::SearchWidgets w=model.w;
    excluded_officers=model.officers;excluded_bases=model.bases;governor_bases=model.governors;reward_rule=model.rule;
    model.settings=false;changed();
    ReleaseSRWLockExclusive(&lock);
    Obj root=world();Obj save=root?pointer(root,0x871E8):nullptr;
    if(save) {   // the original screen's save-back (734620): the window keeps the last search settings for both
        const auto_commands_policy::SearchSettings s=auto_commands_policy::save_from_widgets(w,saved_search_settings());
        *reinterpret_cast<int *>(save+0x17B0)=s.scope;*reinterpret_cast<int *>(save+0x17B8)=s.basis;*reinterpret_cast<int *>(save+0x17B4)=s.region;
    }
    // local474 (user 「설정에서 저장하면 자동으로 두개다 켬 상태로 두고」): saving turns both passes on (the player frame, as the menu toggles)
    if(search_ready && !search_on_state)toggle_search();
    if(reward_ready && !reward_on_state)toggle_reward();
    AcquireSRWLockExclusive(&lock);panel_flags(model);changed();ReleaseSRWLockExclusive(&lock);
    refresh_button_labels_scoped();
    log_event("auto_delegate_saved",static_cast<unsigned>(excluded_officers.size()),static_cast<unsigned>(excluded_bases.size()),
              static_cast<unsigned>(governor_bases.size()));
    for(size_t i=0;i<excluded_bases.size() && i<16;++i)log_event("auto_delegate_saved_base",static_cast<unsigned>(i),excluded_bases[i],0);
    show_toggle_toast(0,L"주공, 위임 설정을 받들었습니다. 탐색과 포상 위임을 켜고 다음 턴부터 이 설정으로 하겠습니다.");
}
static void panel_list(int list) {
    using namespace delegate_panel;
    Obj ctx=player_ctx();const unsigned force=ctx?ctx[0x10]:0u;Obj root=world();if(!force || !root)return;
    std::vector<Row> rows;
    const std::vector<unsigned> bases=owned_bases(force);
    std::vector<unsigned short> governors;
    for(unsigned b:bases)if(Obj o=base_object(b)){const unsigned short g=word(o,0x2E);if(g)governors.push_back(g);}
    if(list==1) {
        Obj f=pointer(root,0xDF30+(force<0x34?force:0u)*8);
        for(unsigned id=1;id<=6000;++id) {
            Obj p=table(0x158,id,6000);
            if(!valid(p) || fn<unsigned(__fastcall *)(Obj)>(GA(GA_22E870))(p)!=force)continue;
            Row r;r.id=id;const std::wstring name=person_name(p);if(name.empty())continue;
            const std::wstring post=f && word(f,0x10)==id?L"군주":f && word(f,0x52)==id?L"군사":
                std::find(governors.begin(),governors.end(),static_cast<unsigned short>(id))!=governors.end()?L"태수":L"일반";
            r.cells={name,base_name(home_base(p)),post};
            for(unsigned k=0;k<9;++k){const std::wstring t=trait_name(host_links::officer_trait(p,k));if(!t.empty())r.traits.push_back(t);}
            for(size_t k=0;k<5;++k)r.cells.push_back(k<r.traits.size()?r.traits[k]:std::wstring(L"—"));
            rows.push_back(std::move(r));
        }
        std::sort(rows.begin(),rows.end(),[](const Row &a,const Row &b){return a.cells[0]<b.cells[0];});
    } else {
        unsigned members[256]={};   // 소속 무장 per base (home base +0xE2), the pick window's fourth column (user mockup v5)
        for(unsigned id=1;id<=6000;++id) {
            Obj p=table(0x158,id,6000);
            if(valid(p) && fn<unsigned(__fastcall *)(Obj)>(GA(GA_22E870))(p)==force){const unsigned h=home_base(p);if(h<256)++members[h];}
        }
        for(unsigned b:bases) {
            Obj o=base_object(b);const unsigned short g=o?word(o,0x2E):0;
            Row r;r.id=b;const std::wstring who=g?person_name(table(0x158,g,6000)):std::wstring();
            // local468 (v7 v-e 군단): the base's corps slot City +0x30 (native_ai_trace base_corps), its order W+0xE0D0[slot] +0x11
            std::wstring corps=L"—";
            if(Obj city=base_roster::base(b)?fn<Obj(__fastcall *)(Obj,unsigned)>(GA(GA_32E3B0))(root,b):nullptr)
                if(*reinterpret_cast<unsigned short *>(city+0x4E)==b && city[0x30]<52)
                    if(Obj d=pointer(root,0xE0D0+city[0x30]*8))if(d[0x11]>=1 && d[0x11]<=9)corps=L"제"+std::to_wstring(d[0x11])+L"군단";
            r.cells={base_name(b),base_roster::city(b)?L"성":L"관문",who.empty()?std::wstring(L"—"):who,std::to_wstring(members[b<256?b:0])+L"명",corps};
            rows.push_back(std::move(r));
        }
    }
    AcquireSRWLockExclusive(&lock);
    if(model.settings){model.rows=std::move(rows);model.list=list;model.scroll=0;model.query.clear();model.typing=false;changed();}
    ReleaseSRWLockExclusive(&lock);
    log_event("auto_delegate_list",static_cast<unsigned>(list),0,0);
}
static void panel_game_tick() {   // the player frame (reward_site)
    using namespace delegate_panel;
    const LONG a=InterlockedExchange(&pending,0);
    if(!a)return;
    if(a&AToggleSearch && search_ready)toggle_search();
    if(a&AToggleReward && reward_ready)toggle_reward();
    if(a&(AToggleSearch|AToggleReward)) {
        AcquireSRWLockExclusive(&lock);panel_flags(model);changed();ReleaseSRWLockExclusive(&lock);
        refresh_button_labels_scoped();
    }
    if(a&AOpen)panel_open();
    if(a&ASave)panel_save();
    if(a&AListOfficers)panel_list(1);
    else if(a&AListBases)panel_list(2);
    else if(a&AListGovernors)panel_list(3);
}
// The menu (user 2026-12-08 「위임하고 같은버튼을 쓰고 위임바로위에 같은 폭과 너비로 드롭다운」): three native text buttons, the 위임 button's
// own style (hanyou_defo, kind 0) and size (150x48, the bank's copy root), stacked right above it in a Layout pane of this owner.
static Obj menu_pane,menu_ctl[3];static bool menu_open,menu_broken;
static volatile LONG menu_close_req;
static const int kMenuBtnW=150,kMenuBtnH=48,kMenuStep=50;
static void __cdecl menu_click(void *,void *ctx) {   // input path: queue only
    const unsigned i=static_cast<unsigned>(reinterpret_cast<uintptr_t>(ctx));
    InterlockedOr(&delegate_panel::pending,i==0?delegate_panel::AToggleSearch:i==1?delegate_panel::AToggleReward:delegate_panel::AOpen);
    // local474 (user 「위임눌러서 끄게만들고 두개다키면 닫게만들자 한개만 설정했을땐 놔두고」): 설정 closes the menu; a toggle closes it
    // only when every available pass is on after the toggle (delegate_resume checks after panel_game_tick ran it); 위임 itself toggles it
    InterlockedExchange(&menu_close_req,i==2?1:2);
}
static void menu_labels() {   // scope held
    if(!menu_pane)return;
    set_button_label(menu_ctl[0],search_on_state?L"탐색 켬":L"탐색");
    set_button_label(menu_ctl[1],reward_on_state?L"포상 켬":L"포상");
    set_button_label(menu_ctl[2],L"설정");
    if(menu_ctl[0])layout_client::ui_enable(menu_ctl[0],search_ready?1:0);
    if(menu_ctl[1])layout_client::ui_enable(menu_ctl[1],reward_ready?1:0);
}
static void menu_show(bool on) {   // scope held
    if(!menu_pane)return;
    layout_client::ui_show(menu_pane,on?1:0);menu_open=on;
}
static void delegate_toggle_menu() { COST_SCOPE("auto_commands:delegate_toggle_menu");
    if(!buttons_layout || !button_search)return;
    layout_client::UiScope scope(kButtonsOwner);
    if(!scope.ok)return;
    if(!menu_pane && !menu_broken) {
        const int bx=static_cast<int>(dword(button_search,0x20)),by=static_cast<int>(dword(button_search,0x24));
        struct Desc {int type,x,y,w,h,r14,id,r1c;const wchar_t *text;int minus1,r2c;};
        static_assert(sizeof(Desc)==0x30,"descriptor entry is 0x30 bytes");
        Desc d[3]={};
        for(int i=0;i<3;++i){d[i].type=2;d[i].x=0;d[i].y=i*kMenuStep;d[i].w=kMenuBtnW;d[i].h=kMenuBtnH;d[i].id=0x2BA;d[i].minus1=-1;}
        menu_pane=static_cast<Obj>(layout_client::ui_window(buttons_layout,bx,by-3*kMenuStep,kMenuBtnW,3*kMenuStep,d,3));
        log_event("auto_delegate_menu_pane",(static_cast<unsigned>(bx)<<16)|(static_cast<unsigned>(by)&0xFFFFu),menu_pane?1u:0u,0);
        if(!menu_pane){menu_broken=true;return;}
        for(int i=0;i<3;++i) {
            menu_ctl[i]=static_cast<Obj>(layout_client::ui_button(menu_pane,i,kButtonStyle,kButtonKind));
            if(menu_ctl[i])layout_client::ui_click(menu_ctl[i],&menu_click,reinterpret_cast<void *>(static_cast<uintptr_t>(i)));
        }
        layout_client::ui_activate(menu_pane);
        menu_open=true;
    } else menu_show(!menu_open);
    menu_labels();
}
static void delegate_close_all() {   // set_buttons_visible holds the scope
    menu_show(false);
    using namespace delegate_panel;
    AcquireSRWLockExclusive(&lock);
    if(model.menu || model.settings){model.menu=false;model.settings=false;model.list=0;model.typing=false;changed();}
    ReleaseSRWLockExclusive(&lock);
}
static void delegate_drop() {   // layout gone: its panes went with ui_release
    menu_pane=nullptr;menu_ctl[0]=menu_ctl[1]=menu_ctl[2]=nullptr;menu_open=menu_broken=false;
    delegate_native::drop();pick_native::drop();
    using namespace delegate_panel;
    AcquireSRWLockExclusive(&lock);model.settings=false;model.menu=false;changed();ReleaseSRWLockExclusive(&lock);
}
static void delegate_resume() {
    pick_native::tick();
    delegate_native::tick();   // its clicks queue list/save bits that panel_game_tick then runs in the same frame
    panel_game_tick();
    const LONG req=InterlockedExchange(&menu_close_req,0);
    if(req && menu_pane) {   // 1 = 설정 (close), 2 = a toggle (close when both are on, else keep it open with fresh labels)
        layout_client::UiScope scope(kButtonsOwner);
        const bool all_on=(!search_ready || search_on_state) && (!reward_ready || reward_on_state);
        if(scope.ok){if(req==1 || all_on)menu_show(false);else menu_labels();}
    }
}
// Progress block of 44ED30: the original call 453310(0) at 44F281, one search pass first while the toggle is on.
// local14 WPR (user 2026-11-09 "탐색위임 끄니까 끊기는거 사라지긴한다"): this site runs on every day of 진행, and each
// pass rebuilt the 7161D0 registry (path search per officer, ~300 ms main-thread stall). Search once per 10-day turn.
// local164 (user 2026-11-15 "자동탐색처럼 진행턴 누르면 한번하고 지금처럼 턴시작할때 한번하고 탐색위임보다 먼저 실행해야해 그래야 탐색으로
// 빠져서 포상못받는거 방지"): one more award pass at 진행 (once per turn, own guard), before the search pass takes officers away.
static int progress_reward_turn=-1;
static int __fastcall search_site(Obj a) { COST_SCOPE("auto_commands::search_site");
    if(reward_ready && reward_on_state &&
       auto_commands_policy::turn_changed(auto_commands_policy::turn_of(game_day_read()),progress_reward_turn))reward_turn();
    if(mod_features.auto_search && search_on_state &&
       auto_commands_policy::turn_changed(auto_commands_policy::turn_of(game_day_read()),search_turn))search_run();
    set_buttons_visible(false);
    return next_progress_call(a);
}
bool install() {
    // Layout hooks only when at least one pass is enabled (rule 1): both off leaves the original screen untouched.
    // 2026-12-08 (user 「ui변화는 layout.dll에 등록하는거 알지?」): the player frame 44EDD1 (clicks, menu and windows, award pass) and
    // the 진행 site 44F281 (hides the button and closes the windows, search pass) are auto_buttons rows of layout_registry.h now,
    // not this module's own call patches, so every UI call runs at a Layout-registered hook (UI_RESOURCE_LIFECYCLE 10-5).
    if(!mod_features.auto_search && !mod_features.auto_reward)return true;
    const bool ok=install_layout_hooks();
    reward_ready=ok && mod_features.auto_reward;search_ready=ok && mod_features.auto_search;
#ifdef SPLIT_PACKAGE
    if(ok)package_ui::delegate_panel(&delegate_panel::gate,&delegate_panel::input);   // the same row; its draw is the convenience module's drawn_field::draw
#else
    if(ok)services::delegate_panel={&delegate_panel::gate,&::drawn_field::draw,&delegate_panel::input};   // the overlay row "delegate_panel": input, and the drawn search field (local480)
#endif
    return ok;
}
#if defined(SPLIT_BASE) || defined(SPLIT_PACKAGE)
// user 2026-11-09: "세이브가 달라져도 새 시나리오를 시작해도 그대로 켜져 있다" - the delegation settings belong to one save.
// Sidecar <save>.<sha256>.autocmd: v2 since 2026-12-08 (위임 창: 의리 기준, 제외 무장·도시), format in auto_commands_policy.h
// (side_encode/side_decode); a v1 file (44 bytes) still loads as "no exclusions, 의리 5단계". Every load (new scenario included:
// restore(nullptr)) starts off at limit 70.
static auto_commands_policy::SideState saved_side;
static SidecarCache side_cache;
static void side_reset() {
    search_on_state=false;reward_on_state=false;reward_rule=auto_commands_policy::RewardRule{};
    excluded_officers.clear();excluded_bases.clear();governor_bases.clear();search_turn=-1;last_date=-1;progress_reward_turn=-1;
}
static void side_snapshot() { COST_SCOPE("auto_commands:side_snapshot");
    saved_side.search=search_on_state;saved_side.reward=reward_on_state;saved_side.rule=reward_rule;
    saved_side.bases=excluded_bases;saved_side.governors=governor_bases;saved_side.officers=excluded_officers;
}
static bool side_write(const merit::SaveCoordinator::Completed &job,save_host::Written &out) { COST_SCOPE("auto_commands:side_write");
    const std::vector<uint8_t> bytes=auto_commands_policy::side_encode(saved_side,job.binding.data());
    return save_host::store(self_module,save_host::Job{job.name,job.binding},L"autocmd",bytes,side_cache,out);
}
static bool side_restore(const merit::SaveCoordinator::Completed *job) { COST_SCOPE("auto_commands:side_restore");
    side_reset();bool restored=false;
    if(job) {
        wchar_t path[MAX_PATH];
        if(save_host::path(self_module,save_host::Job{job->name,job->binding},L"autocmd",path,MAX_PATH,false)) {
            HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(file!=INVALID_HANDLE_VALUE) {
                LARGE_INTEGER length={};
                if(GetFileSizeEx(file,&length) && length.QuadPart>=static_cast<LONGLONG>(auto_commands_policy::kSideV1) &&
                   length.QuadPart<=static_cast<LONGLONG>(auto_commands_policy::kSideMax)) {
                    std::vector<unsigned char> bytes(static_cast<size_t>(length.QuadPart));DWORD got=0;
                    auto_commands_policy::SideState state;
                    if(ReadFile(file,bytes.data(),static_cast<DWORD>(bytes.size()),&got,nullptr) && got==bytes.size() &&
                       auto_commands_policy::side_decode(bytes.data(),bytes.size(),job->binding.data(),state)) {
                        search_on_state=state.search && mod_features.auto_search;
                        reward_on_state=state.reward && mod_features.auto_reward;
                        reward_rule=state.rule;excluded_officers=state.officers;excluded_bases=state.bases;governor_bases=state.governors;
                        restored=true;
                    }
                }
                CloseHandle(file);
            }
        }
    }
    InterlockedOr(&labels_dirty,1);   // the load host is no UI frame: reward_site redraws the labels
#ifndef NO_RUNTIME_LOG
    log_event("auto_commands_load",search_on_state?1u:0u,reward_on_state?1u:0u,static_cast<unsigned>(reward_rule.common)|(restored?0x100u:0u));
#endif
    return restored;
}
static const save_host::SidecarPlugin sidecar_plugin={"auto_commands",L"autocmd",3,"auto_commands_save_written","auto_commands_save_write_failed",
    []() {return mod_features.auto_search || mod_features.auto_reward;},
    []() {side_snapshot();},
    [](const save_host::Job &job,save_host::Written &out) {return side_write(*static_cast<const merit::SaveCoordinator::Completed *>(job.source),out);},
    []() {side_cache.clear();side_reset();},
    [](const save_host::Job *job) {return side_restore(job?static_cast<const merit::SaveCoordinator::Completed *>(job->source):nullptr);},true};
#endif
}
#if defined(TACTICS_FIXTURE)
// Unit-test shell only: the pure policy checks travel with the module source so the fixture build compiles them.
#include "../tests/auto_commands_fixture.inl"
#endif
