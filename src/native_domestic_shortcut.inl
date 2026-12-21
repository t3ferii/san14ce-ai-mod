// 내정 단축 (user 2026-12-13, ui1213-1/2/4/6; development/USER_REQUESTS.md). Two switches of [domestic], both live (plan A: the hooks
// stay as installed at start and every entry reads its switch):
//  area_direct  — 거점 클릭 → 「지역내정」 opens that area's officer screen at once (no map-select screen, no camera move) with its
//                 지역담당 picker already open (ui1213-12); after its 결정 everything is the original flow (ui1213-14, restored ui1213-40).
//                 The 본성 → 지역내정 path stays original.
//  officer_quick — 본성 menu: the 내정 group and 도시내정 rows are not built, 지역내정 is a top row, and a panel beside the menu holds
//                 the 도시내정 screen's choices (내정방침, 모병담당, 훈련담당, 명령서), committed once when the 본성 menu closes.
// Original evidence (Steam 1a4a447d, read 2026-12-13 through decomp_cache / raw bytes):
//  - 76F930 index 0 (area menu 지역내정) calls 689820(manager,"CStrategyDomesticState",{city,0},functor 1450E10) at 76FC85;
//    893C00 case 3 passes {city,area}. The constructor 6A7800 stores them at +0x470 / +0x4A8; the entry 72B800 opens the area child
//    (CStrategyAreaDomesticState) at once when +0x4A8 is set.
//  - 72B800 moves the camera only between 72B892 and 72B9B0: [110D0()+0x50+0x1E0] < 3 or > 4 picks one of two moves, 3..4 skips
//    both (RBX is not read after 72B9B0 before 72BA04). No other domestic function moves the camera (callers of 189A90: 72B800 and
//    755440, the latter only from the district select states).
//  - The child's footer (76DDA0): 4 = 뒤로 (reverts, end code 0x7FFFFFFE), 5 = 결정 (hands the change to the parent through 755080,
//    end code 0x7FFFFFFD). The parent's completion functor 14501D0 slot 2 (7AB090) reads the child's end code. The change only lands
//    when the parent commits: footer 766980 case 4 -> 6CA6F0(state) (its only caller), case 5 -> +0x500 = 2 (735C70: 711DF0 says
//    whether anything changed; unchanged = end without the 0x56CA question).
//  - City menu (CStrategyUserCityHexState, entry 732C60): 13 rows through tree menu vt+0x188 (returns to 732FC9); click functor
//    1453928 slot 2 (7AA610 -> 771750(state,index) when +0x4BC != 0); hint functor 1453960 slot 2 (7A99F0 -> 6BC3F0, 13-entry
//    message tables: rows past 12 must not reach it). Row 4 = 도시내정: 6896B0(...,"CStrategyCityDomesticState",{city},1453AB0).
//    Outside click closes the menu through +0x4B8 = 1 (73A640).
//  - City domestic (14415F8, entry 729880, update 735720): +0x480 / +0x488 the 모병 / 훈련 name buttons, +0x490 the picker;
//    7724C0 / 775CA0 (state) open the picker for 모병 / 훈련 (functors 144F4B0 / 144F520 pass (state, control)).
#include "game_addresses.h"
#include "domestic_shortcut_bridge.h"
#include "pick_window.h"
namespace domestic_shortcut {
static uint64_t (__fastcall *next_area_open)(Obj,const char *,void *,void *);
static uint64_t (__fastcall *next_enter)(Obj);
static Obj (__fastcall *next_camera)();
static uint64_t (__fastcall *next_area_update)(Obj);
static uint64_t (__fastcall *next_area_enter)(Obj);
static uint64_t (__fastcall *next_hex_update)(Obj);
static uint64_t (__fastcall *next_hex_leave)(Obj,Obj);
static uint64_t (__fastcall *next_city_update)(Obj);

// ---- 지역내정 바로 열기 (UI thread only) ----
// ui1213-40 (user 2026-12-13 「거점클릭해서 내정 선택하는건 바로 무장선택창으로 보내고 카메라 스킵만 … 결정버튼 두번눌러서 월드맵으로복귀하는건
// 유지하기로 했어」): local587's flow, verified by the user (「잘되네」): no camera move, the area screen opens with its 지역담당 picker
// first, and after the picker everything is original (area screen 결정, region map 결정, back to the world map). Nothing is hidden.
static Obj pending_area;     // the area whose 지역내정 the area menu opened on our path, until the next domestic entry
static Obj direct_state;     // the CStrategyDomesticState opened on our path
static bool skip_camera;
static int area_pick;        // ui1213-12: frames left to open the 지역담당 picker on the area screen our path opened (0 = none)
// ui1213-59 (user 「무장선택하면서 뒤에서 원작의 지역내정 창을 열면 안되는거야? 끊기는 듯한 느낌이 싫은데 … 그냥 원작의 거점클릭 ->
// 지역내정 클릭에서 무장선택창만 땅겨서 하는방식은 없나」): the original area screen opens at once ({city, area}, camera move skipped), and
// its own 지역담당 picker (772350) is opened in the same entry call, right after 725350 returns: 725350 builds the picker +0x4C8 (70A1D0)
// and +0x4E0 (700E60) and shows the screen last (vt+0x38), so the picker opens on top in the first frame. 결정 is the original's
// (functor 1450898 -> 76B9C0). Nothing is hidden or moved.
static bool picker_open(Obj city,int kind,unsigned current,Obj area);
static Obj person(unsigned id);
// 72B89B reads [RAX+0x50+0x1E0]: 3 = the original's own no-move case.
alignas(16) static unsigned char fake_camera[0x240];
struct OpenParams {Obj city,area;};
static_assert(sizeof(OpenParams)==16,"689820 parameters: city, area");

uint64_t __fastcall area_open(Obj manager,const char *name,void *params,void *functor) { COST_SCOPE("domestic_shortcut::area_open");
    if(mod_features.area_direct && params && functor) {
        Obj hex_state=pointer(static_cast<Obj>(functor),8);   // 76F930 builds the functor with its own state in slot 1
        Obj tile=hex_state?pointer(hex_state,0x470):nullptr;
        Obj area=tile && valid(tile)?fn<Obj(__fastcall *)(Obj)>(GA(GA_22B8E0))(tile):nullptr;
        auto *p=static_cast<OpenParams *>(params);
        const bool ours=area && valid(area) && p->city && !p->area;
        if(ours) {p->area=area;pending_area=area;}
#ifndef NO_RUNTIME_LOG
        log_event("domestic_direct_open",ours?1u:0u,area?area[0x35]:0u,0);
#endif
    }
    return next_area_open(manager,name,params,functor);
}
// The picker's 결정: the 거점 menu's own call, made now (the 거점 state is still under the closed picker).
uint64_t __fastcall domestic_enter(Obj state) { COST_CRUMB("domestic_shortcut::domestic_enter",state);
    const bool ours=pending_area && state && pointer(state,0x4A8)==pending_area;
    pending_area=nullptr;
    if(ours) {direct_state=state;area_pick=600;}
    else if(state==direct_state)direct_state=nullptr;   // a new state at a reused address
    skip_camera=ours;
    uint64_t result;
    __try {result=next_enter(state);}
    __finally {skip_camera=false;}

#ifndef NO_RUNTIME_LOG
    if(ours)log_event("domestic_direct_enter",1,0,0);
#endif
    return result;
}
Obj __fastcall camera_get() { COST_SCOPE("domestic_shortcut::camera_get");
    if(skip_camera) {
        *reinterpret_cast<unsigned *>(fake_camera+0x50+0x1E0)=3;
#ifndef NO_RUNTIME_LOG
        log_event("domestic_direct_camera",0,0,0);
#endif
        return fake_camera;
    }
    return next_camera();
}
// ui1213-14 (user 2026-12-13 「결정누르고 나머지는 그냥 원작처럼」): after the area screen's 결정 the original flow runs unchanged
// (back to the parent region map, its 결정 6CA6F0 and the appointment narration); local583~586 ended the parent here instead.
// ui1213-12: on our path the area screen (CStrategyAreaDomesticState, entry 725350) opens its 지역담당 picker first. 772350 is
// what the officer card's click functor (vtable 1450828, thunk 7AB390) runs with the state alone; it needs the picker +4C8.
// ui1213-59: the area screen's own entry (CStrategyAreaDomesticState vt+8 = 725350; local598 called 772350 from the wrapper
// CStrategyDomesticState's entry 72B800, whose +0x4C8 is no picker, and crashed at 772442 vt+0x200). 72B800 only queues this state
// (688E10 "CStrategyAreaDomesticState"); 725350 builds the picker +0x4C8 and +0x4E0 and shows the screen last, so the picker opened
// here is on top from the first frame.
uint64_t __fastcall area_enter(Obj state) { COST_CRUMB("domestic_shortcut::area_enter",state);
    const uint64_t result=next_area_enter(state);
    if(area_pick>0 && direct_state && state && mod_features.area_direct && pointer(state,0)==image+GA(GA_1441890) &&
       pointer(state,0x4C8) && pointer(state,0x470) && pointer(state,0x488)) {
        area_pick=0;
        fn<void(__fastcall *)(Obj)>(GA(GA_772350))(state);
#ifndef NO_RUNTIME_LOG
        log_event("domestic_direct_pick",1,0,0);
#endif
    }
    return result;
}
uint64_t __fastcall area_update(Obj state) { COST_SCOPE("domestic_shortcut::area_update");
    if(area_pick>0 && state && direct_state && mod_features.area_direct && pointer(state,0)==image+GA(GA_1441890)) {   // fallback: no picker at entry
        --area_pick;
        Obj layout=pointer(state,0x488);
        if(pointer(state,0x4C8) && layout && fn<int(__fastcall *)(Obj)>(GA(GA_871600))(layout)!=0) {
            area_pick=0;
            fn<void(__fastcall *)(Obj)>(GA(GA_772350))(state);
#ifndef NO_RUNTIME_LOG
            log_event("domestic_direct_pick",2,0,0);
#endif
        }
#ifndef NO_RUNTIME_LOG
        else if(!area_pick)log_event("domestic_direct_pick",0,pointer(state,0x4C8)?1u:0u,layout?1u:0u);
#endif
    }
    return next_area_update(state);
}

// ---- 내정 창 (ui1213-11 B안 → ui1213-19~33, user 2026-12-13) ----
// The original 도시내정 screen (729880) moved into one mod panel beside the 본성 menu (user 「원작의 도시내정을 간이창으로 옮기는건데」):
//  - 내정방침 radio run (현상·상업·농업·병영·위임), 모병담당 / 훈련담당 rows (square portrait, name, 해임, change and cost lines as
//    781590 / 782AF0 compute them), and the 명령서 line (7806C0's costs).
//  - Choices stay pending and are committed once when the 본성 state leaves (7235F0), as the original 결정 76C350 does (user 「결정버튼은
//    없지만 원작처럼 내정방침 여러번 눌러도 최종 결정만 한번 바뀐것처럼 명령서 소비하게 처리해줘야하고 본성 메뉴 클릭에서 빠져나갈때
//    확인」): officers through the original commands 1F34F0 / 201A80 ({city, new id}; they spend their own 명령서), the policy with
//    76C350's own area loop (area +0x72) and 명령서 cost (force +0x14 - [141A4B564], clamped 0..200; user 2026-12-13 「dll 로 내부로직을
//    그렇게 짜면 되는거아니야?」).
//  - The name button opens the original officer select dialog directly over the map (ui1213-27/28: no 도시내정 screen underneath).
// Body: tools/build_native_panels.py DOM_PRESETS (list_re copy on the unused 06_03_05_naisei_city_en record, --layout).
static const char kOwner[]="domestic_shortcut";
static const char *const kPanelName=pick_window::kPanelLayout;
enum : int {nTitle=37,nInfo=38,nOrder=39,nFrame0=40,nPolTab=41,nPol0=42,nFrame1=47,nPicF0=48,nPic0=49,nName0=50,nFire0=51,nCost0=52,nChg0=53,nStat0=54,nFrame2=55,nPicF1=56,nPic1=57,nName1=58,nFire1=59,nCost1=60,nChg1=61,nStat1=62,nNodes=63};
// ui1213-49/51: one trait chip right of 해임 (tools/build_native_panels.py DOM_TRAIT_X, DOM_OFF_Y, row step), the card-sized
// original chip (cmn_mrker_en body rebuilt 158 x 40 as the officer card's). kRootPad: the panel's root is 47 taller than its frame
// (build_panel h+47) and the frame hangs at its bottom, so content sits 47 below the pane position (local593 photo: the chips 43..55 high).
static const int kTraitX=272,kRowY=50,kRowStep=158,kChipDY=52,kChipStep=166,kChips=1,kRootPad=47;   // title1217-3: right of the portrait
static const char *const kChipName=pick_window::kChipLayout;
static const int kPanelW=576,kPanelH=372,kPolicies=5;   // DOM_W, DOM_H
struct Panel {
    Obj pane=nullptr,state=nullptr,name[2]={},fire[2]={},pol[kPolicies]={};
    // ui1213-37 (user 「무장 초상화가 마지막에 선택된 무장으로 통일되어버림」): 932DD0 loads a picture into its pane's texture of the node's
    // part, and list_re's two face records share the dummy_face texture (lesson local510). The original shows several faces with one
    // control per face (7606C0); here the 훈련 face is the portrait node of a second instance of the same layout (pane2). pane2 is made
    // first, so it draws under the panel and every click still meets the panel's own controls: it shows the panel's background (Blur,
    // dialog base) and the 훈련 portrait with its frame; the panel itself hides those four nodes.
    Obj pane2=nullptr;
    Obj chip[2][kChips]={};   // ui1213-49: the original trait chip layout (cmn_mrker, as the officer card 8A03F0 / 8A6690)
    bool chip_on[2][kChips]={};
    long long note_key[2]={-1,-1},order_key=-1,info_key=-1;
    unsigned trait_id[2]={~0u,~0u};
    Obj area_ctl=nullptr;   // ui1213-54: the main-pane 지역내정 row control (index 3)
    int area_fixed=0;   // ui1213-36: 0 unread, 1 the original condition holds, 2 it does not (this opening)
    bool numbers_due=true;   // ui1213-25: once per opening and per officer change
    bool built=false,broken=false,shown=false;
    unsigned id[2]={~0u,~0u};   // the officers the name buttons show
    unsigned face[2]={~0u,~0u};   // the officers whose faces are up (one face per frame, pick_window::FaceTurn)
    bool fresh=false;   // built in this frame
    int x=-1,y=-1;
    // ui1213-33: pending choices of this opening of the 본성 menu
    Obj city=nullptr;
    bool session=false;
    unsigned orig[2]={},want[2]={};
    int policy=0,shown_policy=-1;
};
static Panel panel;
static volatile LONG pending_click;   // 1..2 name (모병/훈련), 3..4 해임, 10..14 내정방침 (현상·상업·농업·병영·위임)
static Obj person(unsigned id) {
    Obj w=world();
    return w && id && id<0x1771?pointer(w,0x158+id*8):nullptr;
}
static const wchar_t *person_name(unsigned id) {
    Obj p=person(id);
    const wchar_t *name=p && valid(p)?fn<const wchar_t *(__fastcall *)(Obj)>(GA(GA_230950))(p):nullptr;
    return name && *name?name:nullptr;
}
// ui1213-17 / ui1213-19 (user 2026-12-13 「도시내정 그대론대?」, 「내정버튼을 지역내정으로 바꾸고」): the 13-row city menu (732C60 ->
// 6ED8A0 through the terrain editor's menu build hook, domestic_shortcut_bridge) is built without row 4 (도시내정) and row 2 (the 내정
// group): 6ED8A0 skips a row whose enabled field (+0x10) is 0 and gives every built button its array index (+0x80), so the other
// rows keep their numbers for 7AA610 / 771750 and the hint tables. Row 3 (지역내정) becomes a top row (child 0, row 1's style and
// option); its index stays 3, so 7AA610 still runs 771750(state, 3) = CStrategyDomesticState.
static domestic_shortcut_bridge::Row city_menu_rows[13];
// report1220-3 (user 2026-12-20 「도시내정창이 안붙어서나왔어」): the panel could not be made once in this run. The menu then keeps the
// original rows; before, the rows were still replaced, so neither 도시내정 nor 지역내정 could be reached.
static bool panel_failed=false;
// report1220-11: not for the whole run. 20 s after a failure the next opening of the menu tries again, three times in a row at most.
static unsigned panel_fails;static ULONGLONG panel_retry_at;static bool panel_is_broken();
static const domestic_shortcut_bridge::Row *city_rows(void *,const domestic_shortcut_bridge::Row *in,int count,int *out_count) {
    if(panel_failed && panel_fails<3 && GetTickCount64()>=panel_retry_at && !panel_is_broken())panel_failed=false;
    if(!mod_features.officer_quick || panel_failed || !in || count!=13 || !out_count)return nullptr;   // no panel: the original 내정 rows
    {layout_client::UiScope scope(kOwner);if(!scope.ok) {fail_note::add("domestic_panel","no_scope");return nullptr;}}   // our hooks are refused, so no panel can come
    if(in[2].group!=2 || in[2].child!=0 || in[4].group!=2 || in[4].child==0)return nullptr;   // 내정 group, 도시내정 its child
    for(int i=0;i<13;++i)city_menu_rows[i]=in[i];
    city_menu_rows[4].enabled=0;
    city_menu_rows[2].enabled=0;
    city_menu_rows[3].child=0;
    city_menu_rows[3].style=in[1].style;
    city_menu_rows[3].option=in[1].option;
    *out_count=13;
#ifndef NO_RUNTIME_LOG
    log_event("domestic_city_row_hidden",static_cast<unsigned>(in[3].child)|static_cast<unsigned>(in[3].style)<<8,static_cast<unsigned>(in[1].style)|static_cast<unsigned>(in[1].option)<<8,static_cast<unsigned>(in[3].option));
#endif
    return city_menu_rows;
}
static void __cdecl panel_clicked(void *,void *ctx) {InterlockedExchange(&pending_click,static_cast<LONG>(reinterpret_cast<intptr_t>(ctx)));}
struct OfficerPair {Obj city;unsigned id,pad;};
static_assert(sizeof(OfficerPair)==16,"1F34F0 / 201A80 parameter: city, officer id");
// 76C350's officer commit: {city, new id} to 1F34F0 (모병) / 201A80 (훈련); each checks and spends its own 명령서 ([141A4B434] / [141A4B440]).
static unsigned set_officer(Obj city,int which,unsigned id) {
    OfficerPair p={city,id,0};
    const unsigned long long done=fn<unsigned long long(__fastcall *)(OfficerPair *)>(GA(which==1?GA_1F34F0:GA_201A80))(&p);
#ifndef NO_RUNTIME_LOG
    log_event("domestic_officer_set",static_cast<unsigned>(which),id,static_cast<unsigned>(done&0xFF));
#endif
    return static_cast<unsigned>(done&0xFF);
}
// The city's areas of its own force, as 729880 lists them for the screen (+0x500): 224C00 iteration, 22E650(area) == city vt+0xB0.
struct AreaIt {void *vt;Obj *node;Obj *end;int city;int pad;};
static_assert(sizeof(AreaIt)==32,"224C00 iterator");
static int city_vint(Obj city,int slot) {return reinterpret_cast<int(__fastcall *)(Obj)>(*reinterpret_cast<void **>(pointer(city,0)+slot))(city);}
static Obj city_force(Obj city) {return reinterpret_cast<Obj(__fastcall *)(Obj)>(*reinterpret_cast<void **>(pointer(city,0)+0x80))(city);}
static int city_areas(Obj city,Obj *areas,int cap) {
    const int force=city_vint(city,0xB0);
    AreaIt it{};fn<void(__fastcall *)(Obj,AreaIt *)>(GA(GA_224C00))(city,&it);
    int n=0;
    for(int guard=0;it.node && guard<4096;++guard) {
        Obj area=it.node[0];
        if(area && n<cap && fn<int(__fastcall *)(Obj)>(GA(GA_22E650))(area)==force)areas[n++]=area;
        do {it.node=reinterpret_cast<Obj *>(it.node[1]);}
        while(it.node && !reinterpret_cast<int(__fastcall *)(AreaIt *,Obj *)>(*reinterpret_cast<void **>(static_cast<Obj>(it.vt)+8))(&it,it.node));
    }
    return n;
}
static int game_int(unsigned id) {return static_cast<int>(dword(image,GA(id)));}
// 76C350's policy commit (radio 1 상업 / 2 농업 / 3 병영 / 4 위임; 0 현상 changes nothing): per area the kinds it can develop (+0x3C,
// +0x3E, +0x40 != 1000 -> 1, 2, 3); no valid area officer (+0x36) or no kind -> +0x72 = 0; the chosen kind if the area has it, else
// 696110(kinds, &area) clamped to 0..3. Then 명령서 -= [141A4B564], clamped 0..200.
static bool apply_policy(Obj city,int policy) {
    Obj force=city_force(city);
    const int cost=game_int(GA_1A4B564),held=force?force[0x14]:0;
    if(!force || policy<1 || policy>4 || held<cost) {
#ifndef NO_RUNTIME_LOG
        log_event("domestic_policy_refused",static_cast<unsigned>(policy),static_cast<unsigned>(held),static_cast<unsigned>(cost));
#endif
        return false;
    }
    Obj areas[64];
    const int n=city_areas(city,areas,64);
    for(int i=0;i<n;++i) {
        Obj a=areas[i];
        int kinds[3],m=0;
        if(*reinterpret_cast<const short *>(a+0x3C)!=1000)kinds[m++]=1;
        if(*reinterpret_cast<const short *>(a+0x3E)!=1000)kinds[m++]=2;
        if(*reinterpret_cast<const short *>(a+0x40)!=1000)kinds[m++]=3;
        Obj officer=person(word(a,0x36));
        if(!officer || fn<int(__fastcall *)(Obj)>(GA(GA_331780))(officer)==0 || !m) {a[0x72]=0;continue;}
        int dev=-1;
        if(policy<=3)for(int j=0;j<m;++j)if(kinds[j]==policy)dev=policy;
        if(dev<0) {
            Obj holder=a;
            const int *r=fn<const int *(__fastcall *)(int *,int *,Obj *)>(GA(GA_696110))(kinds,kinds+m,&holder);
            dev=r?*r:0;
            if(dev<0)dev=0;
            if(dev>3)dev=3;
        }
        a[0x72]=static_cast<unsigned char>(dev);
    }
    int left=held-cost;
    if(left<0)left=0;
    if(left>200)left=200;
    force[0x14]=static_cast<unsigned char>(left);
#ifndef NO_RUNTIME_LOG
    log_event("domestic_policy_set",static_cast<unsigned>(policy),static_cast<unsigned>(n),static_cast<unsigned>(left));
#endif
    return true;
}
// ---- 무장 선택 창 (ui1213-27) ----
// The original data-select dialog opened the way lord_change opens it (45D850 builds it in 27D6CF0, pushed as the state
// "CDialogOpenStateBase<CDataSelectDlgBase<Data>>", the result through a callable), configured like the city screen's picker (6C4960)
// / the area screen's (70A1D0): candidates 6D8E00(city), columns 141A33A20 (city) / 141A33AD0 (area), 141A2E830, one choice (1, 1, 1),
// title 30F010(0x32E); the current officer is preselected (7724C0 / 772350 hand it to vt+0x200).
struct Picker {GameList targets{},selected{};bool lists=false;int kind=0;Obj city=nullptr,area=nullptr,dialog=nullptr;};
static Picker picker;   // kind 1 모병, 2 훈련
// s65 (refactor1214-32, user 「등용창에서 아군의 모병,훈련담당관 리스트가 뜸」): the closed window leaves the shared slot before another
// screen of the game can show it again (pick_window.h). Called while the 본성 state is on top again: every way to another list window
// starts from a frame of that state.
static void picker_release() {
    if(!picker.dialog || picker.kind)return;
    Obj app=fn<Obj(__fastcall *)()>(GA(GA_14DAE0))();
    const pick_window::Released done=pick_window::release(reinterpret_cast<Obj *>(image+GA(GA_27D6CF0)),picker.dialog,&picker.selected,
        app?pointer(app,0x210):nullptr);
#ifndef NO_RUNTIME_LOG
    if(done!=pick_window::kWait)log_event("domestic_pick_window_released",static_cast<unsigned>(done),0,0);
#else
    (void)done;
#endif
}
static void picker_done(Obj) {   // dialog closed (an officer clicked, or 뒤로), game UI thread
    const int kind=picker.kind;
    if(!kind)return;
    picker.kind=0;
    Link *first=list_first(picker.selected);
    Obj who=first?first->value:nullptr;
    const unsigned id=who && valid(who)?word(who,0x10):0u;
#ifndef NO_RUNTIME_LOG
    log_event("domestic_pick_done",static_cast<unsigned>(kind),id,panel.session && panel.city==picker.city?1u:0u);
#endif
    if(!id)return;   // 뒤로 or nothing chosen: nothing changes
    const int k=kind-1;
    if(panel.session && panel.city==picker.city) {pick_window::assign(panel.want,k,id);panel.numbers_due=true;}   // refactor1214-30
    else set_officer(picker.city,kind,id);   // the 본성 menu already closed: commit now
}
static bool picker_open(Obj city,int kind,unsigned current,Obj area) {
    if(picker.kind || !city || !valid(city))return false;
    if(picker.lists) {list_free(picker.selected);list_free(picker.targets);picker.lists=false;}
    list_init(picker.targets,GA(GA_13466B0));list_init(picker.selected,GA(GA_13466B0));picker.lists=true;
    fn<void(__fastcall *)(Obj,GameList *)>(GA(GA_6D8E00))(city,&picker.targets);
    // ui1213-48 (user 「훈련담당관도 모집을 띄우는 창을 쓰고 있음 … 훈련선택창에는 교련탭이 있어야해」): the city screen has two pickers,
    // 모병 6C4960 (sort 69E520, columns 141A33A20) and 훈련 6C64C0 (sort 69E220, columns 141A33B90, the 교련 column).
    const bool train=kind==2;
    if(picker.targets.handle)fn<void(__fastcall *)(Obj,unsigned,int)>(GA(train?GA_69E220:GA_69E520))(image+GA(GA_27D4130),*picker.targets.handle,0);
    if(!list_first(picker.targets)) {
#ifndef NO_RUNTIME_LOG
        log_event("domestic_pick_empty",static_cast<unsigned>(kind),0,0);
#endif
        return false;
    }
    alignas(8) unsigned char config[0x400]={};
    fn<Obj(__fastcall *)(Obj)>(GA(GA_2528E0))(config);
    *reinterpret_cast<GameList **>(config)=&picker.targets;
    *reinterpret_cast<Obj *>(config+8)=image+GA(kind==3?GA_1A33AD0:train?GA_1A33B90:GA_1A33A20);
    *reinterpret_cast<Obj *>(config+16)=image+GA(GA_1A2E830);
    // s65 (refactor1214-31, user 「무장 선택하면 바로 무장선택창 닫고」): mode 1 as the 등용 screen's picker 74FDD0. A click on a row (0x514 ->
    // 90DEF0 -> vt+0x238 = 2F2E70) fills the list +0x80 and, with +0xA0 = 1 (the default, 74FDD0 leaves it), closes the window; only
    // 뒤로 is drawn below (2C2BA0 shows 결정 for mode 2 only). 뒤로 (2E4670) answers with the list the window opened with: empty.
    *reinterpret_cast<unsigned *>(config+0x18)=1;
    *reinterpret_cast<unsigned *>(config+0x1C)=1;
    *reinterpret_cast<unsigned *>(config+0x20)=1;   // as 6C4960 / 6C64C0
    *reinterpret_cast<Obj *>(config+0x28)=fn<Obj(__fastcall *)(unsigned)>(GA(GA_30F010))(0x32E);
    *reinterpret_cast<GameList **>(config+0x80)=&picker.selected;
    fn<void(__fastcall *)(Obj,int)>(GA(GA_45D850))(config,0);   // builds the dialog in slot 27D3CA0[0]
    Obj dialog=pointer(image,GA(GA_27D6CF0));
    if(!dialog) {
        fn<void(__fastcall *)(Obj)>(GA(GA_253450))(config);
#ifndef NO_RUNTIME_LOG
        log_event("domestic_pick_no_dialog",static_cast<unsigned>(kind),0,0);
#endif
        return false;
    }
    *reinterpret_cast<Obj *>(pointer(dialog,0x1A8)+0x80)=reinterpret_cast<Obj>(&picker.selected);
    // ui1213-50 (user 「담당관 임명칸 누르면 누가 있든지간에 다른무장으로 교체할 수 있어야지」): no pre-checked officer; the 담당 column marks him.
    (void)current;
    {GameList t;list_init(t,GA(GA_13466B0));Link *first=list_first(t);Obj none=nullptr;   // lord_change: the reset 45BE60 does
     fn<void(__fastcall *)(Obj,Link **,Obj *)>(GA(GA_2EF250))(pointer(dialog,0x180),&first,&none);list_free(t);}
    fn<void(__fastcall *)(Obj)>(GA(GA_253450))(config);
    picker.kind=kind;picker.city=city;picker.area=area;picker.dialog=dialog;
    alignas(16) unsigned char local[0x40]={};
    *reinterpret_cast<void ***>(local)=ui_callable::vtable;*reinterpret_cast<void (**)(Obj)>(local+8)=&picker_done;
    *reinterpret_cast<void **>(local+0x38)=local;
    Obj holder=dialog;
    fn<void(__fastcall *)(Obj,const char *,Obj *,void *)>(GA(GA_460F70))(fn<Obj(__fastcall *)()>(GA(GA_11040))(),
        "CDialogOpenStateBase<CDataSelectDlgBase<Data>>",&holder,local);
#ifndef NO_RUNTIME_LOG
    log_event("domestic_pick_open",static_cast<unsigned>(kind),current,0);
#endif
    return true;
}
// s65 (refactor1214-38): where an opening of the panel spends its time, one line per part: domestic_panel_ms (part, our µs, the original
// update 73A640 of the same frame in µs).
enum MsPart {kMsBuild=1,kMsText=2,kMsFace0=3,kMsFace1=4,kMsPicker=5};
static long long ms_original;   // QPC ticks
static long long ms_clock() {
#ifndef NO_RUNTIME_LOG
    LARGE_INTEGER t;QueryPerformanceCounter(&t);return t.QuadPart;
#else
    return 0;
#endif
}
static void ms_note(int part,long long start) {
#ifndef NO_RUNTIME_LOG
    static LONGLONG hz;
    if(!hz) {LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=f.QuadPart?f.QuadPart:1;}
    log_event("domestic_panel_ms",static_cast<unsigned>(part),static_cast<unsigned>((ms_clock()-start)*1000000/hz),static_cast<unsigned>(ms_original*1000000/hz));
#else
    (void)part;(void)start;
#endif
}
// 내정방침 choices, the original radio captions of 729880 (msgdata_exce 1: 0x2B8 현상, 0x2B3 상업, 0x2B4 농업, 0x2B5 병영, 0x286 위임)
static const wchar_t *const kPolicyNames[kPolicies]={L"현상",L"상업",L"농업",L"병영",L"위임"};
static bool panel_build() {
    unsigned why=0,made=0;
    {
        Obj q=static_cast<Obj>(layout_client::ui_sublayout(nullptr,kPanelName,0.0f,0.0f));
        if(!q || dword(q+0x130,0x10)!=static_cast<unsigned>(nNodes)) {if(q)layout_client::ui_show(q,0);}
        else {
            for(int n=4;n<nNodes;++n)if(n!=nPicF1 && n!=nPic1)layout_client::ui_node_visible(q,n,0);
            layout_client::ui_node_visible(q,nPic1,0);   // until a face is loaded
            if(layout_client::ui_activate(q)>=0)panel.pane2=q;
            else layout_client::ui_show(q,0);
        }
    }
    Obj p=static_cast<Obj>(layout_client::ui_sublayout(nullptr,kPanelName,0.0f,0.0f));
    if(!p)why=1;
    else if(dword(p+0x130,0x10)!=static_cast<unsigned>(nNodes)) {why=2;layout_client::ui_show(p,0);}   // the bank lacks our body
    else {
        panel.pane=p;
        const int names[2]={nName0,nName1},fires[2]={nFire0,nFire1};
        for(int k=0;k<2;++k) {
            panel.name[k]=static_cast<Obj>(layout_client::ui_button(p,names[k],3,0));
            panel.fire[k]=static_cast<Obj>(layout_client::ui_button(p,fires[k],3,0));
            if(panel.name[k]) {++made;layout_client::ui_click(panel.name[k],&panel_clicked,reinterpret_cast<void *>(static_cast<intptr_t>(1+k)));}
            if(panel.fire[k]) {++made;layout_client::ui_text(panel.fire[k],L"해임");
                layout_client::ui_click(panel.fire[k],&panel_clicked,reinterpret_cast<void *>(static_cast<intptr_t>(3+k)));}
        }
        for(int c=0;c<kPolicies;++c) {   // title1217-3: a column, so every radio is a piece of its own (0x13, kind 1, as the list rows)
            panel.pol[c]=static_cast<Obj>(layout_client::ui_button(p,nPol0+c,0x13,1));
            if(panel.pol[c]) {++made;layout_client::ui_text(panel.pol[c],kPolicyNames[c]);
                layout_client::ui_click(panel.pol[c],&panel_clicked,reinterpret_cast<void *>(static_cast<intptr_t>(10+c)));}
        }
        layout_client::ui_node_text(p,nPolTab,L"내정방침");
        layout_client::ui_node_visible(p,nPic0,0);layout_client::ui_node_visible(p,nPic1,0);
        if(layout_client::ui_activate(p)<0)why=3;
        else if(made!=4+kPolicies)why=4;
    }
    if(!why)   // made after the panel, so they draw over it; no click target of the panel lies under them
        for(int k=0;k<2;++k)for(int j=0;j<kChips;++j) {
            Obj c=static_cast<Obj>(layout_client::ui_sublayout(nullptr,kChipName,0.0f,0.0f));
            if(!c)continue;
            if(dword(c+0x130,0x10)!=7u || layout_client::ui_activate(c)<0) {layout_client::ui_show(c,0);continue;}
            layout_client::ui_show(c,0);
            panel.chip[k][j]=c;
        }
    if(!why) {   // the panel's own copies of what pane2 shows
        layout_client::ui_node_visible(p,2,0);layout_client::ui_node_visible(p,3,0);
        layout_client::ui_node_visible(p,nPicF1,0);layout_client::ui_node_visible(p,nPic1,0);
    }
#ifndef NO_RUNTIME_LOG
    log_event("domestic_panel_build",why|(panel.pane2?0x100u:0u),made,p?dword(p,0x40):0u);
    log_event("domestic_panel_textures",p?static_cast<unsigned>(reinterpret_cast<uintptr_t>(pointer(p,0x90))):0u,
        panel.pane2?static_cast<unsigned>(reinterpret_cast<uintptr_t>(pointer(panel.pane2,0x90))):0u,0);
#endif
    if(why || !panel.pane2)   // why: 1 no pane, 2 the screen data lack our body, 3 not activated, 4 buttons missing, 0 with pane2=0 the lower pane
        fail_note::add("domestic_panel","why=%u made=%u pane2=%u nodes=%u",why,made,panel.pane2?1u:0u,p?dword(p+0x130,0x10):0u);
    if(why || !panel.pane2) {if(p)layout_client::ui_show(p,0);if(panel.pane2)layout_client::ui_show(panel.pane2,0);return false;}
    panel.built=panel.fresh=true;
    return true;
}
// The two info rows as 781590 / 782AF0 compute them, with the pending officer.
// 모병: cost = 268170(city, officer) x the city's areas; 병사 gain = sum of 2BF6E0(area, {officer id, 2}) when the cost fits the gold
// (city vt+0x90); after = gain + city +0x3C, clamped to [0, city vt+0xC8].
// 훈련: cost = 268200(city, officer) per 순; 사기 after = city +0x44 + 26A850(city) when the cost fits, clamped to [0, 2304A0(city)].
struct GainArg {int id,kind;};
static void recruit_numbers(Obj city,Obj officer,int &before,int &after,int &cost) {
    before=static_cast<int>(dword(city,0x3C));after=before;cost=-1;
    if(!officer || fn<int(__fastcall *)(Obj)>(GA(GA_331780))(officer)==0)return;
    Obj areas[64];
    const int n=city_areas(city,areas,64);
    cost=fn<int(__fastcall *)(Obj,Obj)>(GA(GA_268170))(city,officer)*n;
    int gain=0;
    if(cost<=city_vint(city,0x90)) {
        GainArg arg{static_cast<int>(word(officer,0x10)),2};
        for(int i=0;i<n;++i)gain+=static_cast<int>(fn<unsigned long long(__fastcall *)(Obj,GainArg *)>(GA(GA_2BF6E0))(areas[i],&arg));
    }
    const int top=city_vint(city,0xC8);
    after=before+gain;
    if(after<0)after=0;
    if(after>top)after=top;
}
static void train_numbers(Obj city,Obj officer,int &before,int &after,int &cost) {
    before=static_cast<int>(*reinterpret_cast<const unsigned char *>(city+0x44));after=before;cost=-1;
    if(!officer || fn<int(__fastcall *)(Obj)>(GA(GA_331780))(officer)==0)return;
    cost=fn<int(__fastcall *)(Obj,Obj)>(GA(GA_268200))(city,officer);
    const int top=fn<int(__fastcall *)(Obj)>(GA(GA_2304A0))(city);
    // 26A850 reads the city's own 훈련담당 (+0xCC); with the pending officer the same conditions lead to 26A920(city, officer).
    const int gain=cost<=city_vint(city,0x90) && word(officer,0x10) && before<top && dword(city,0x3C)!=0?
        fn<int(__fastcall *)(Obj,Obj)>(GA(GA_26A920))(city,officer):0;
    after=before+gain;
    if(after<0)after=0;
    if(after>top)after=top;
}
// 7806C0's 명령서 sum: policy other than 현상 [141A4B564], a changed 모병담당 [141A4B434], a changed 훈련담당 [141A4B440].
static int order_cost() {
    return (panel.policy?game_int(GA_1A4B564):0)+(panel.want[0]!=panel.orig[0]?game_int(GA_1A4B434):0)+
        (panel.want[1]!=panel.orig[1]?game_int(GA_1A4B440):0);
}
// ui1213-43/49 (user 「원작은 저런식으로 관련개성이 저런디자인으로 뜬단말이야 … 원작 도시내정도 저렇게 보여줘」): the officer card of the city
// screen (729880 makes the 모병 card with kind 0xD, the 훈련 card with 0xE; 8A6690 fills its chips): every trait slot whose id passes
// 89D800(kind, id) gets a cmn_mrker chip, name text node 3 (trait +0x10), colour 859660(chip, trait +0xBE, 1). Up to kChips here.
static unsigned job_traits(Obj officer,unsigned kind,unsigned *out) {
    Obj w=world();
    if(!officer || !valid(officer) || !w)return 0;
    unsigned count=0;
    for(unsigned slot=0;slot<9 && count<kChips;++slot) {
        const unsigned id=fn<unsigned(__fastcall *)(Obj,unsigned)>(GA(GA_232030))(officer,slot);
        if(!id || id>0x163)continue;
        bool dup=false;for(unsigned i=0;i<count;++i)dup=dup || out[i]==id;
        if(dup || !fn<int(__fastcall *)(unsigned,int)>(GA(GA_89D800))(kind,static_cast<int>(id)))continue;
        out[count++]=id;
    }
    return count;
}
// ui1213-41 (user 「도시 이름이랑 금이 얼마있는지도 우측상단에」): the city's name as the advisor briefing reads it (hex 22F190 -> tile
// +0x12 -> place +0x10) and its gold (city vt+0x90, the value 781590 compares the cost with).
static const wchar_t *city_label(Obj city) {
    const unsigned hex=fn<unsigned short(__fastcall *)(Obj)>(GA(GA_22F190))(city);
    Obj tile=hex<48400?table(0xE270,hex,48399):nullptr;
    const unsigned area=tile && valid(tile)?word(tile,0x12):0;
    Obj place=area && area<=500?table(0x6CAF0,area,500):nullptr;
    const wchar_t *name=place && valid(place)?reinterpret_cast<const wchar_t *>(place+0x10):nullptr;
    return name && *name && wcsnlen(name,40)<40?name:nullptr;
}
static void panel_refresh(Obj city) {
    const unsigned *ids=panel.want;
    const int chg[2]={nChg0,nChg1},costs[2]={nCost0,nCost1};
    const bool numbers=ids[0]!=panel.id[0] || ids[1]!=panel.id[1] || panel.numbers_due;
    panel.numbers_due=false;
    if(panel.shown_policy!=panel.policy) {
        panel.shown_policy=panel.policy;
        for(int c=0;c<kPolicies;++c)if(panel.pol[c])layout_client::ui_select(panel.pol[c],c==panel.policy?1:0);
    }
    for(int k=0;k<2;++k) {
        if(ids[k]!=panel.id[k]) {
            panel.id[k]=ids[k];
            const wchar_t *name=person_name(ids[k]);
            wchar_t caption[64];
            swprintf_s(caption,L"%s",name && wcsnlen(name,40)<40?name:k==0?L"모병":L"훈련");   // title1217-8 (user 「무장선택안될때만 모병 적어주고 … 선택되면 무장이름만」)
            if(panel.name[k])layout_client::ui_text(panel.name[k],caption);
            if(panel.fire[k])layout_client::ui_enable(panel.fire[k],ids[k]?1:0);
        }
        if(!numbers)continue;
        int before=0,after=0,cost=-1;
        if(k==0)recruit_numbers(city,person(ids[0]),before,after,cost);
        else train_numbers(city,person(ids[1]),before,after,cost);
        const long long key=(static_cast<long long>(before)<<40)^(static_cast<long long>(after)<<20)^static_cast<long long>(cost+1)^
            (static_cast<long long>(ids[k])<<48);
        if(key==panel.note_key[k])continue;
        panel.note_key[k]=key;
        // ui1213-38/42, title1217-3: the value after this choice with its change behind it in the original's colour (781590 / 782AF0:
        // 30B930(2 or 3, 0) = 「^02~0~」 rise, 「^03~0~」 fall); the cost in ^02 while the gold covers it, ^03 when it does not (the original
        // then gives no gain). The value before the choice and the 「전 담당 대비」 line went with the mini panel.
        wchar_t text[128];
        const wchar_t *what=k==0?L"병사":L"사기";
        if(after==before)swprintf_s(text,L"%s %d",what,before);
        else swprintf_s(text,L"%s %s%d (%+d)^00",what,after>before?L"^02~0~":L"^03~0~",after,after-before);
        layout_client::ui_node_text(panel.pane,chg[k],text);
        {   // the abilities the gain reads: 모병 2BF6E0 무력 (231770 index 1), 훈련 26A920 통솔 and 무력 (0, 1)
            Obj who=person(ids[k]);
            wchar_t line[64]=L"";
            if(who && valid(who)) {
                const auto ability=fn<int(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_231770));
                if(k==0)swprintf_s(line,L"무력 %d",ability(who,1,0xFFF));
                else swprintf_s(line,L"통솔 %d  무력 %d",ability(who,0,0xFFF),ability(who,1,0xFFF));
            }
            layout_client::ui_node_text(panel.pane,k==0?nStat0:nStat1,line);
        }
        if(cost<0)text[0]=0;
        else swprintf_s(text,L"금 %s%d^00/%s",cost<=city_vint(city,0x90)?L"^02~0~":L"^03~0~",cost,k==0?L"월":L"순");
        layout_client::ui_node_text(panel.pane,costs[k],text);
#ifndef NO_RUNTIME_LOG
        log_event("domestic_panel_numbers",static_cast<unsigned>(k)|static_cast<unsigned>(before)<<8,static_cast<unsigned>(after),static_cast<unsigned>(cost));
#endif
    }
    {
        const int gold=city_vint(city,0x90);
        const long long ikey=static_cast<long long>(gold)<<32^reinterpret_cast<intptr_t>(city);
        if(ikey!=panel.info_key) {
            panel.info_key=ikey;
            const wchar_t *name=city_label(city);
            wchar_t text[96];
            layout_client::ui_node_text(panel.pane,nTitle,name?name:L"");
            swprintf_s(text,L"금 %d",gold);
            layout_client::ui_node_text(panel.pane,nInfo,text);
        }
        Obj w=world();
        for(int k=0;k<2 && w;++k) {
            if(ids[k]==panel.trait_id[k])continue;
            panel.trait_id[k]=ids[k];
            unsigned traits[kChips]={};
            const unsigned n=job_traits(person(ids[k]),k==0?0xDu:0xEu,traits);
#ifndef NO_RUNTIME_LOG
            log_event("domestic_panel_traits",static_cast<unsigned>(k),ids[k],n|(panel.chip[k][0]?0x100u:0u));
#endif
            for(unsigned j=0;j<static_cast<unsigned>(kChips);++j) {
                Obj c=panel.chip[k][j];
                if(!c)continue;
                Obj data=j<n?pointer(w,0x7DD18+traits[j]*8u):nullptr;
                panel.chip_on[k][j]=data!=nullptr;
                if(data) {
                    layout_client::ui_node_text(c,3,reinterpret_cast<const wchar_t *>(data+0x10));
                    fn<void(__fastcall *)(Obj,int,int)>(GA(GA_859660))(c,data[0xBE],1);
                }
                layout_client::ui_show(c,panel.shown && data?1:0);
            }
        }
    }
    // ui1213-32: the 명령서 line (7806C0 shows 「보유(-사용)」 and greys 결정 when the sum is over the holding)
    Obj force=city_force(city);
    const int held=force?force[0x14]:0,need=order_cost();
    const long long okey=static_cast<long long>(held)<<16|need;
    if(okey!=panel.order_key) {
        panel.order_key=okey;
        wchar_t text[96];
        // ui1213-53 (user 「명령서 11장 -> 8장 , 메뉴 닫을때 확정 이렇게만 표시해줘」); title1217-3: the mini panel has room for the numbers only
        if(!need)swprintf_s(text,L"명령서 %d장",held);
        else if(need<=held)swprintf_s(text,L"명령서 %d장 → %d장",held,held-need);
        else swprintf_s(text,L"명령서 %d장 → ^03~0~부족^00",held);
        layout_client::ui_node_text(panel.pane,nOrder,text);
    }
}
// s65 (refactor1214-38): measured openings of the panel took 45~75 ms after the first one, most of it 932DD0 waiting for two face files.
static void panel_faces() {
    const int pics[2]={nPic0,nPic1};
    pick_window::FaceTurn turn{!panel.fresh};
    panel.fresh=false;
    for(int k=0;k<2;++k) {
        if(panel.face[k]==panel.want[k])continue;
        Obj face_pane=k==0?panel.pane:panel.pane2;
        if(!face_pane) {panel.face[k]=panel.want[k];continue;}
        Obj who=person(panel.want[k]);
        const bool any=who && valid(who);
        if(!turn.take(any)) {layout_client::ui_node_visible(face_pane,pics[k],0);continue;}   // the next frame shows it; never the old face
        const long long start=ms_clock();
        const int r=any?layout_client::ui_node_image(face_pane,pics[k],10,static_cast<int>(word(who,0xA6))):-1;
        layout_client::ui_node_visible(face_pane,pics[k],r==0?1:0);
        panel.face[k]=panel.want[k];
#ifndef NO_RUNTIME_LOG
        log_event("domestic_panel_officer",static_cast<unsigned>(k),panel.want[k],static_cast<unsigned>(r));
#endif
        ms_note(kMsFace0+k,start);
    }
}
static void panel_show(bool on) {
    if(panel.pane && panel.shown!=on) {
        if(on)panel.numbers_due=true;   // a new opening of the 본성 menu (or the return from a dialog)
        layout_client::ui_show(panel.pane,on?1:0);panel.shown=on;
        if(panel.pane2)layout_client::ui_show(panel.pane2,on?1:0);
        for(int k=0;k<2;++k)for(int j=0;j<kChips;++j)if(panel.chip[k][j])layout_client::ui_show(panel.chip[k][j],on && panel.chip_on[k][j]?1:0);
    }
}
// Commit of one opening (the original 결정 76C350 order: officers, then the policy).
static void commit(Obj city) {
    if(!panel.session)return;
    panel.session=false;
    if(!city || !valid(city))return;
    // Only what the user changed in this opening: a slot the city changed meanwhile (the 지역내정 screen's 결정 also writes +0xCA /
    // +0xCC through 743290) is left alone, so nothing is reverted and no 명령서 is spent for a choice the user did not make here.
    unsigned done[2]={0,0};
    const unsigned now[2]={word(city,0xCA),word(city,0xCC)};
    for(int k=0;k<2;++k) {
        if(panel.want[k]==panel.orig[k])continue;
        if(now[k]!=panel.orig[k]) {done[k]=0xEE;continue;}
        done[k]=set_officer(city,k+1,panel.want[k]);
    }
    const bool policy=panel.policy && apply_policy(city,panel.policy);
#ifndef NO_RUNTIME_LOG
    log_event("domestic_commit",done[0]|done[1]<<8,static_cast<unsigned>(panel.policy)|(policy?0x100u:0u),word(city,0xCA)|word(city,0xCC)<<16);
#else
    (void)policy;
#endif
}
// ui1213-31 (user 「사진1의 위치 바로잡아주고」, local590 picture 11: the panel covered the menu): the menu is a window made at (x, y)
// by 86E590 and its panes sit inside it (local590 read the main pane's own position, 0, 0). The panel goes right of the 지역정보 row
// (button index 12 in the main pane's control table), bottom edges level; without that button, right of the main pane.
// 715E90 places the n-th button of the main pane (+0x17C counts them) on node 6D7D70(pane, n) with the rect 92F440(pane+0x130, node);
// 지역정보 is the last row of the main pane.
static bool row_rect(Obj pane,int &x,int &y,int &w,int &h,int &node) {
    const int built=static_cast<int>(dword(pane,0x17C));
    node=-1;
    if(built<1 || built>8)return false;
    node=fn<int(__fastcall *)(Obj,int)>(GA(GA_6D7D70))(pane,built-1);
    if(node<0)return false;
    alignas(8) int r[8]={};
    fn<void(__fastcall *)(Obj,int *,int)>(GA(GA_92F440))(pane+0x130,r,node);
    x=r[0];y=r[1];w=r[2];h=r[3];
    return w>0 && h>0 && w<1920 && h<1080;
}
// ui1213-36 (user 「본성의 지역내정이 누를수 없는상태임」, 「내정 버튼을 안타고 들어와도 지역내정 버튼 활성화 시키면 되잖아」): 759DD0 sets row 3
// (vt+0x178 -> 85CBA0: every control with +0x80 == 3 gets vt+0xD0) from the city's candidates (6D8E00 not empty) and 명령서 (force
// +0x14 >= [141A4B428]); 85CBA0's last pass then sets each main-pane control from its group's child controls (+0x40 bit 4), and the
// 내정 group the row came from has none now. So when the original condition holds and the row is off, it is set on the same way.
static bool area_row_allowed(Obj city) {
    // 759DD0's flag that turns every row off: the camera zoom level 5 < EAF0(110D0()) (as route_display reads it)
    Obj cam=fn<Obj(__fastcall *)()>(GA(GA_110D0))();
    if(cam && fn<int(__fastcall *)(Obj)>(GA(GA_EAF0))(cam)>5)return false;
    Obj force=city_force(city);
    if(!force || static_cast<int>(force[0x14])<game_int(GA_1A4B428))return false;
    GameList list;list_init(list,GA(GA_13466B0));
    fn<void(__fastcall *)(Obj,GameList *)>(GA(GA_6D8E00))(city,&list);
    const bool any=list_first(list)!=nullptr;
    list_free(list);
    return any;
}
static void area_row_on(Obj pane,Obj city) {
    Obj table=pane+0x130;
    const unsigned count=dword(table,0x10);
    for(unsigned i=0;i<count && i<512;++i) {
        Obj c=fn<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(table,static_cast<int>(i));
        if(!c || dword(c,0x84)!=1 || dword(c,0x80)!=3)continue;
        panel.area_ctl=c;
        if(c[0x40]&4)return;   // on already
        if(!panel.area_fixed) {   // the candidates are read once per opening
            const bool allowed=area_row_allowed(city);
#ifndef NO_RUNTIME_LOG
            Obj force=city_force(city);
            log_event("domestic_area_row",allowed?1u:0u,force?force[0x14]:0u,static_cast<unsigned>(game_int(GA_1A4B428)));
#endif
            panel.area_fixed=allowed?1:2;
        }
        if(panel.area_fixed!=1)return;
        reinterpret_cast<void(__fastcall *)(Obj,int)>(*reinterpret_cast<void **>(pointer(c,0)+0xD0))(c,1);
        return;
    }
}
static bool panel_is_broken() {return panel.broken;}   // the opening that failed keeps our rows until its screen is left
// Every frame of the 본성 (city hex) state after its own update 73A640 (which may close the menu).
static void panel_tick(Obj state) {
    Obj menu=pointer(state,0x4B0);
    Obj city=pointer(state,0x470);
    const bool open=mod_features.officer_quick && menu && dword(state,0x4BC)!=0 && dword(menu,0x130)==13 && city && valid(city);
    if(picker.dialog && !picker.kind && fn<bool(__fastcall *)(Obj)>(GA(GA_572670))(state))picker_release();
    // ui1213-20 (user 2026-12-13 「본성클릭하면 항상 나오게」): the panel follows the menu's main pane (6ED8A0 menu[0x8F] = +0x478).
    Obj pane=open?pointer(menu,0x478):nullptr;
    // ui1213-44/45 (user 「출진취소창 떴을때 우리 도시내정창을 잠깐 숨겼다가 출진취소창 사라지면 다시 띄울 수 있나?」, 「이동버튼 눌렀을때도」):
    // while a sub-list of the menu is up (6ED8A0 keeps them beside the main pane, menu[0x8F + group + 1]) the panel is hidden.
    unsigned sub=0;
    if(pane)for(int g=1;g<=31;++g) {Obj q=pointer(menu,0x478+8*g);if(q && fn<int(__fastcall *)(Obj)>(GA(GA_871600))(q)!=0)sub|=1u<<(g-1);}
    // 출진취소 (771750 case 1) pushes CStrategyPreparedArmyState over this state instead: 572670(state), the check the click path uses,
    // is false while another state is on top. Our own officer picker is such a state too; the panel stays for it.
    if(pane && !picker.kind && !fn<bool(__fastcall *)(Obj)>(GA(GA_572670))(state))sub|=0x80000000u;
    const bool want=pane && fn<int(__fastcall *)(Obj)>(GA(GA_871600))(pane)!=0 && !sub;
#ifndef NO_RUNTIME_LOG
    {   // every condition change is logged once (menu, open flag, 13 rows, main pane, shown)
        static unsigned last=~0u;
        const unsigned bits=(menu?1u:0u)|(menu && dword(state,0x4BC)!=0?2u:0u)|(menu && dword(menu,0x130)==13?4u:0u)|(pane?8u:0u)|(want?16u:0u);
        static unsigned last_sub=~0u;
        if(bits!=last || sub!=last_sub){last=bits;last_sub=sub;log_event("domestic_panel_state",bits,sub,picker.kind?1u:0u);}
    }
#endif
    if(!want) {
        if(panel.broken) {panel.area_ctl=nullptr;panel.area_fixed=0;}
        if(panel.built) {layout_client::UiScope scope(kOwner);if(scope.ok)panel_show(false);}
        InterlockedExchange(&pending_click,0);
        return;
    }
    layout_client::UiScope scope(kOwner);
    if(!scope.ok)return;
    if(!panel.built) {
        if(panel_failed && !panel.broken)return;   // a later opening: the original menu
        const long long start=ms_clock();
        if(panel.broken || !panel_build()) {   // the menu of this opening has our rows already: 지역내정 still works, the next one is the original
            if(!panel.broken) {++panel_fails;panel_retry_at=GetTickCount64()+20000;}
            panel.broken=panel_failed=true;
            area_row_on(pane,city);
            return;
        }
        panel.state=state;panel_fails=0;
        ms_note(kMsBuild,start);
    }
    if(!panel.session || panel.city!=city) {   // a new opening: the choices start from the city as it is
        if(panel.session)commit(panel.city);
        panel.session=true;panel.city=city;
        panel.orig[0]=panel.want[0]=word(city,0xCA);
        panel.orig[1]=panel.want[1]=word(city,0xCC);
        panel.policy=0;panel.shown_policy=-1;panel.numbers_due=true;panel.area_fixed=0;
#ifndef NO_RUNTIME_LOG
        log_event("domestic_session",panel.orig[0],panel.orig[1],word(city,0x10));
#endif
    }
    int mx=0,my=0,px=0,py=0,bx=0,by=0,bw=0,bh=0,node=-1;
    layout_client::ui_position(menu,&mx,&my);
    layout_client::ui_position(pane,&px,&py);
    const bool row=row_rect(pane,bx,by,bw,bh,node);
    // without the row rect: the buttons of picture 11 are about 170 wide (the pane's own +0x28 read 440 in local590)
    const int right=row?mx+px+bx+bw:mx+px+180;
    const int bottom=row?my+py+by+bh:my+py+static_cast<int>(dword(pane,0x2C));
    int x=right+12,y=bottom-kPanelH-kRootPad+2;   // title1217-3: the frame hangs kRootPad below the pane, 372 beside the menu's 368
    if(x+kPanelW>1920)x=mx+px-kPanelW-12;
    if(y+kRootPad+kPanelH>1080)y=1080-kPanelH-kRootPad;
    if(x<0)x=0;
    if(y<-kRootPad)y=-kRootPad;
    if(x!=panel.x || y!=panel.y) {
        layout_client::ui_move(panel.pane,x,y);panel.x=x;panel.y=y;
        if(panel.pane2)layout_client::ui_move(panel.pane2,x,y);
        for(int k=0;k<2;++k)for(int j=0;j<kChips;++j)
            if(panel.chip[k][j])layout_client::ui_move(panel.chip[k][j],x+kTraitX+j*kChipStep,y+kRootPad+kRowY+k*kRowStep+kChipDY);
#ifndef NO_RUNTIME_LOG
        log_event("domestic_panel_place",static_cast<unsigned>(mx)|static_cast<unsigned>(my)<<16,
            row?(static_cast<unsigned>(px+bx)|static_cast<unsigned>(py+by)<<16):0xFFFFFFFFu,static_cast<unsigned>(x)|static_cast<unsigned>(y)<<16);
        log_event("domestic_panel_rect",static_cast<unsigned>(bw)|static_cast<unsigned>(bh)<<16|static_cast<unsigned>(node&0xFF)<<24,
            static_cast<unsigned>(dword(pane,0x28))|static_cast<unsigned>(dword(pane,0x2C))<<16,static_cast<unsigned>(px)|static_cast<unsigned>(py)<<16);
#endif
    }
    const bool opening=!panel.shown;
    const long long text_start=ms_clock();
    panel_show(true);
    area_row_on(pane,city);
    const LONG click=InterlockedExchange(&pending_click,0);
#ifndef NO_RUNTIME_LOG
    if(click)log_event("domestic_panel_action",static_cast<unsigned>(click),panel.want[0],panel.want[1]);
#endif
    if(click==1 || click==2) {
        const long long start=ms_clock();
        if(picker_open(city,click,panel.want[click-1],nullptr))ms_note(kMsPicker,start);
    } else if(click==3 || click==4) {
        panel.want[click-3]=0;panel.numbers_due=true;
    } else if(click>=10 && click<10+kPolicies) {
        panel.policy=click-10;panel.shown_policy=-1;   // a click on the selected radio may toggle it natively: always redraw
    }
    panel_refresh(city);
    if(opening)ms_note(kMsText,text_start);
    panel_faces();
    {   // s65 (refactor1214-29, user 「마우스가 지나간자리에 하이라이트가 남음」): the hover light goes when the mouse has left
        Obj lit[4+kPolicies];int n=0;
        for(int k=0;k<2;++k) {lit[n++]=panel.name[k];lit[n++]=panel.fire[k];}
        for(Obj p:panel.pol)lit[n++]=p;
        layout_client::ui_hover_reset(reinterpret_cast<void *const *>(lit),n);
    }
}
// 73A640 closes the 본성 state (+0x4B8 = 1, then 124A0) on a click (870F70 input 4) whose control (86D760) is not in the menu's
// set (8506E0). A click on our panel is such a click, so on that frame the original update is skipped: the menu stays, and our
// button's callback (panel_clicked) acts in panel_tick. Any other click goes to the original as before.
static int panel_hit(Obj hit) {
    if(!hit)return 0;
    for(int k=0;k<2;++k) {
        if(hit==panel.name[k])return 1+k;
        if(hit==panel.fire[k])return 3+k;
    }
    for(int c=0;c<kPolicies;++c)if(hit==panel.pol[c])return 10+c;
    if(!hit)return 0;
    if(hit==panel.pane || hit==panel.pane2)return 5;
    for(int k=0;k<2;++k)for(int j=0;j<kChips;++j)if(hit==panel.chip[k][j])return 5;
    return 0;
}
uint64_t __fastcall hex_update(Obj state) { COST_SCOPE("domestic_shortcut::hex_update");
    if(((panel.shown && panel.pane) || panel.broken) && state && fn<bool(__fastcall *)(Obj)>(GA(GA_572670))(state)) {
        Obj input=fn<Obj(__fastcall *)()>(GA(GA_10F20))();
        if(input && fn<int(__fastcall *)(Obj,int)>(GA(GA_870F70))(input,4)!=0) {
            Obj under=fn<Obj(__fastcall *)(Obj)>(GA(GA_86D760))(input);
            // ui1213-54 (user 「본성에서 지역내정 눌렀더니 아무일도 안일어나네」, local593 log: the click reached the original update and nothing
            // opened): the row's click is handed to the menu's own handler as its click functor does (7AA610 -> 771750(state, index) when
            // state +0x4BC != 0; index 3 = CStrategyDomesticState), on the press frame, and the original update skips that frame.
            if(under && under==panel.area_ctl && (under[0x40]&4) && dword(state,0x4BC)!=0) {
#ifndef NO_RUNTIME_LOG
                log_event("domestic_area_row_click",1,0,0);
#endif
                fn<void(__fastcall *)(Obj,int)>(GA(GA_771750))(state,3);
                return 0;
            }
            const int hit=panel_hit(under);
#ifndef NO_RUNTIME_LOG
            log_event("domestic_panel_click",static_cast<unsigned>(hit),static_cast<unsigned>(pending_click),0);
#endif
            if(hit) {panel_tick(state);return 0;}
        }
    }
    const long long start=ms_clock();
    const uint64_t result=next_hex_update(state);
    ms_original=ms_clock()-start;
    if(state && (panel.built || mod_features.officer_quick))panel_tick(state);
    return result;
}
// 본성 state leave (7235F0): the pending choices are committed once (ui1213-33), then the panel goes with the original destroy
// sequence while its parent screen still exists.
uint64_t __fastcall hex_leave(Obj state,Obj next) { COST_SCOPE("domestic_shortcut::hex_leave");
#ifndef NO_RUNTIME_LOG
    log_event("domestic_hex_leave",panel.session?1u:0u,static_cast<unsigned>(picker.kind),0);
#endif
    if(panel.session)commit(panel.city);
    if(panel.built || panel.pane || panel.pane2 || panel.broken) {
        layout_client::UiScope scope(kOwner);
        const int released=scope.ok?layout_client::ui_release(kOwner,next):-1;
#ifndef NO_RUNTIME_LOG
        log_event("domestic_panel_released",static_cast<unsigned>(released));
#else
        (void)released;
#endif
        panel=Panel();
    }
    InterlockedExchange(&pending_click,0);
    return next_hex_leave(state,next);
}
uint64_t __fastcall city_update(Obj state) { COST_SCOPE("domestic_shortcut::city_update");
    return next_city_update(state);   // local589~590 opened pickers here; the panel no longer goes through the 도시내정 screen
}

#ifndef NO_RUNTIME_LOG
// ---- 좌상단 패널 조사 (ui1213-3/5): node table of the top-left panel layouts, once per layout name ----
static void dump_nodes(Obj layout,unsigned which) {
    Obj table=layout+0x130;
    const unsigned count=dword(table,0x10);
    log_event("top_panel_layout",which,count,0);
    if(!count || count>256)return;
    Obj desc=pointer(table,0),nodes=pointer(table,8);
    for(unsigned id=0;id<count;++id) {
        Obj c=fn<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(table,static_cast<int>(id));
        const unsigned kind=desc?dword(desc,id*0x30)&0xFFu:255u;
        if(c && valid(c)) {
            log_event("top_panel_control",(which<<16)|id,(dword(c,0x20)&0xFFFFu)|(dword(c,0x24)<<16),
                (dword(c,0x28)&0xFFFFu)|(dword(c,0x2C)<<16)|(kind<<28));
            continue;
        }
        Obj nd=nodes?pointer(nodes,id*8):nullptr;
        if(!nd || !valid(nd))continue;
        const unsigned long long xy=fn<unsigned long long(__fastcall *)(Obj)>(GA(GA_92F050))(nd);
        Obj parent=pointer(nd,0xD0);int parent_id=-1;
        for(unsigned j=0;parent && j<count;++j)if(pointer(nodes,j*8)==parent){parent_id=static_cast<int>(j);break;}
        log_event("top_panel_node",(which<<16)|id,(static_cast<unsigned>(xy)&0xFFFFu)|(static_cast<unsigned>(xy>>32)<<16),
            (static_cast<unsigned>(word(nd,0xF0)))|(static_cast<unsigned>(word(nd,0xF2))<<16));
        log_event("top_panel_node_kind",(which<<16)|id,kind,static_cast<unsigned>(parent_id));
    }
}
static volatile LONG dumped[3];
static void __cdecl panel_built(void *layout,void *ctx) {
    const unsigned which=static_cast<unsigned>(reinterpret_cast<uintptr_t>(ctx));
    if(which>=3 || !layout || InterlockedExchange(&dumped[which],1))return;
    __try {dump_nodes(static_cast<Obj>(layout),which);}
    __except(EXCEPTION_EXECUTE_HANDLER) {log_event("top_panel_fault",which,0,0);}
}
#endif

static bool guards_match() {
    // The Layout hook manager judges every slot and CALL target; these are the instruction shapes around the call sites.
    static const unsigned char open_site[]={0x48,0x8D,0x15};             // 76FC7E lea rdx,"CStrategyDomesticState"
    static const unsigned char camera_after[]={0x48,0x8D,0x58,0x50,0x8B,0x83,0xE0,0x01,0x00,0x00,0x83,0xF8,0x03,0x7D};
    unsigned failed=0;
    if(ga::mcmp_at(image,GA(GA_76FC85)-7,open_site,sizeof(open_site)))failed|=1;
    if(ga::mcmp(image,GA_72B892,5,camera_after,sizeof(camera_after)))failed|=2;
    if(failed)log_event("domestic_shortcut_guard_rejected",failed,0,0);
    return failed==0;
}
static bool install() {
    if(!guards_match())return false;
    layout_client::Transaction tx;
    if(!layout_client::call(GA(GA_76FC85),reinterpret_cast<void *>(&area_open),reinterpret_cast<void **>(&next_area_open)) ||
       !layout_client::vt(GA(GA_1441688),reinterpret_cast<void *>(&domestic_enter),reinterpret_cast<void **>(&next_enter)) ||
       !layout_client::call(GA(GA_72B892),reinterpret_cast<void *>(&camera_get),reinterpret_cast<void **>(&next_camera)) ||
       !layout_client::vt(GA(GA_1441898),reinterpret_cast<void *>(&area_enter),reinterpret_cast<void **>(&next_area_enter)) ||
       !layout_client::vt(GA(GA_14418B8),reinterpret_cast<void *>(&area_update),reinterpret_cast<void **>(&next_area_update)) ||
       !layout_client::vt(GA(GA_143F548),reinterpret_cast<void *>(&hex_update),reinterpret_cast<void **>(&next_hex_update)) ||
       !layout_client::vt(GA(GA_143F530),reinterpret_cast<void *>(&hex_leave),reinterpret_cast<void **>(&next_hex_leave)) ||
       !layout_client::vt(GA(GA_1441620),reinterpret_cast<void *>(&city_update),reinterpret_cast<void **>(&next_city_update))) {
        log_event("domestic_shortcut_register_rejected");return false;
    }
#ifndef NO_RUNTIME_LOG
    if(const San14LayoutApiV1 *api=layout_client::get()) {
        static const char *const names[3]={"00_02_00_mein_offset_10","00_02_00_mein_offset_10_cn","00_02_00_mein_offset_12"};
        for(uintptr_t i=0;i<3;++i)api->on_layout_built(0,names[i],&panel_built,reinterpret_cast<void *>(i));
    }
#endif
    tx.done=true;
    domestic_shortcut_bridge::city_rows=&city_rows;
    log_event("domestic_shortcut_installed",mod_features.area_direct?1u:0u,mod_features.officer_quick?1u:0u,0);
    return true;
}
}
