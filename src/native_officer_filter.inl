// [officer_ui] native_filter (2026-12-08, user 「UI 우리도 원작처럼 구성할 수 있으면 작업바로 들어가줘」; design docs/NATIVE_PANELS.md).
// Officer select list (CDataSelectDlgBase<CPersonData>, vtable 13AF608, layout 00_03_00_list_re KTID A3B4A82E): a search/filter
// panel built the way the original builds its sub-panes, from ScreenLayout data, not drawn by the mod:
//   - A3B4A82E gets one 88-byte anchor node 37 (draws nothing; tools/build_native_panels.py). The other 35 select lists share the
//     layout and stay as they are: the panel is made only for the officer list classes (person_list).
//   - The panel is its own LCSK under the registered but never loaded name 12_01_01_help_offset_04_en (KTID A8EDFDA8): a copy of the
//     list body (frame 000_cmn_base_dialog_00 9-slice, 360x688) with Preset nodes 37..56 for the controls (local453: inline search
//     field, 능력 dropdown + number field, 충성, 부상, relation radios 연계/의형제/부모/혐오 with an info text, 조건 지우기, count).
//   - Loaded with 870470 (Layout svc_load_sublayout) and attached to anchor node 37 with 930640 (San14Library ui_button_guide 2.4):
//     the dialog's table owns it, so it is freed with the dialog. Controls: 9309C0 buttons and the original label sequence.
// Filtering changes only the rows on screen, never the caller's list (config +0 stays): 7E61A0 is the original "rows from a list"
// setter of a list page (the tab switch copies rows with it), the snapshot comes from 4C8680 (rows into a list). The selection is a
// row-index list per page (page +0x150/+0x158, manager 1B5F9E0): it is read as objects before and given back with vt+0x200 = 2F0A80
// (2F0840 maps objects to the new indices on every page, then vt+0x248 refreshes the footer). Greyed rows (config +0x38) are given
// back with 2EF250 the same way 2C2BA0 does. Selected officers always stay on screen. Rows keep the order they had when the list
// was built (a column sort made before filtering is not kept).
// Hooks (owner officer_filter, CALL sites only: slots 63/50 belong to recruit_ui and slot 2 to unified_dialogs):
//   2C37B1 = 2C2BA0's 92F440(dlg+0x130, out, 0x20) after the rows are built -> panel + controls.
//   2FD856 = 2FD830's 87ABC0(dlg) at the start of the dialog frame -> pending clicks, typed text, visibility sync.
// Typing: Layout wndproc_subscribe (no hook of its own; the scenario editor's way), see namespace field.
// Switch off / Layout DLL absent / panel KTID not in the bank: no hook or no panel, the original list.
#include "game_addresses.h"
#include "host_links.h"   // traits.extra (traits1227)
#include "scenario_editor_search.h"
#include "person_list_tables.h"
#include "drawn_field.h"   // s56d: the one copy of the drawn search field stays in this module (위임 창 publishes through core.runtime ui_links)
#include <functional>
namespace unified_dialogs {bool number_pad(int initial,int minimum,int maximum,std::function<void(bool,int)> done);
    bool number_pad_at(int x,int y,int initial,int minimum,int maximum,std::function<void(bool,int)> done);}   // native_unified_dialogs.inl (ui unit)
namespace briefing_overlay { void hold_keys(bool on); }   // native_advisor_overlay.inl (same DLL): DirectInput keys held while typing
namespace unified_overlay { HWND bound_window(); }       // native_unified_overlay.inl: the game window the overlay subclassed
// local471 (user 「원작 ui로」「입력창은 … 꺼질때 동시에 안꺼지고 늦게 꺼지네」): the search word and the number are original label nodes
// 58 / 59 over the field buttons 38 / 41 (no drawn fields: they close with the list in the same frame). The window procedure takes a
// press on either field by its node rectangle (design px, measured every frame of the list) before the native controls see it.
namespace field_rects {
static SRWLOCK lock=SRWLOCK_INIT;
static int field[4],value[4],ge[4];   // x, y, w, h (design px); w 0 = none (ge: ▲ 이상 / ▼ 이하, local473)
static int hit(HWND hwnd,LPARAM lp) {   // window thread: 0 none, 1 search field, 3 number field, 5 이상/이하
    RECT client{};GetClientRect(hwnd,&client);
    const double cw=(std::max)(1L,client.right),ch=(std::max)(1L,client.bottom),sc=ch/1080.0,ox=(cw-1920.0*sc)/2.0;
    const int dx=static_cast<int>((static_cast<short>(LOWORD(lp))-ox)/sc),dy=static_cast<int>(static_cast<short>(HIWORD(lp))/sc);
    AcquireSRWLockShared(&lock);
    auto in=[dx,dy](const int r[4]){return r[2]>0 && dx>=r[0] && dy>=r[1] && dx<r[0]+r[2] && dy<r[1]+r[3];};
    const int h=in(value)?3:in(field)?1:in(ge)?5:0;
    ReleaseSRWLockShared(&lock);
    return h;
}
}
namespace officer_filter {
static const char kOwner[]="officer_filter";
static const char kPanelName[]="12_01_01_help_offset_04_en";   // KTID A8EDFDA8 (registered _en twin of a _cn name the EXE loads)
static const unsigned kInitCall=GA(GA_2C37B1),kFrameCall=GA(GA_2FD856),kTabsCall=GA(GA_2C2CA2);
// local451 (user test of local450: no panel on the sortie 「무장선택」 nor on 「무장일람」): those windows are classes derived from
// CDataSelectDlgBase<CPersonData> with their own vtables whose window build reaches 2C2BA0 (callers of 2C2BA0 + ghidra uislot) and whose
// frame starts with 2FD830: the sortie pick CStrategyUnitMakePersonSelectList 145C708 (slot 63 7D6F40 -> 2C2BA0, frame 7F6450 ->
// 2FD830), 무장일람 and the detail screens' 「무장」 lists CInfoListDlgBase<CPersonData> 13F41A0 (45F2E0), the 군단장 pick CPersonSelectDlg
// 143F228 (72E590), CSelectGovernmentSlotDlg 1445768, CHistoryPersonReflectSelectList 141DF48. The detail screens (CInfoDetail*) also
// reach 2C2BA0 but are no lists and stay excluded.
static bool person_list(Obj dialog) {
    const Obj vt=pointer(dialog,0);
    return vt==image+GA(GA_13AF608) || vt==image+GA(GA_145C708) || vt==image+GA(GA_13F41A0) || vt==image+GA(GA_143F228) ||
           vt==image+GA(GA_1445768) || vt==image+GA(GA_141DF48);
}
// local453 (user test of local452: 「우리 맵에디터처럼 검색어 바로 입력되는 필드 … 찾는곳 이름만 이런거 빼고 그냥 검색어 입력하면 무장이름,
// 개성중에서 검색 … 연계 누르면 그 무장하고 연계인 무장들 별표 쌍동그라미 동그라미 … 의형제 부모 혐오무장 … 통무지정매 드롭다운으로 선택하게하고
// 옆에 숫자입력기 하나 둬서 그숫자 이상」): Preset nodes 37..56 (tools/build_native_panels.py PANEL_PRESETS).
// local457 (user mockup, 「충성칸은 빼도 괜찮아」): 262 wide, 충성 removed, 「이상」 label and a × clear button added.
// local475 (user ui1209-59/60): the panel is a copy of the delegate body (06_07_01_jinji_search_cn, 56 nodes).
// local477 (user ui1209-66..74, design v2 「이대로 만들어」): one search field (a plate with the original white image 0x2BA and text
// records on it, presses by rect), 조건 rows 능력 / 내면, 관계 group with its result box, a summary line, and the 내면 picker (items,
// description, 단계, 결정 / 뒤로). 소속도시 / 전법 / 시정 are gone (ui1209-69). Node numbers: tools/build_native_panels.py PANEL_ENUM.
// ui1214-2 (user 「연계기준창 지워버리고 그자리에 최근 검색어를 4개까지」): four recent-word buttons appended after the texts (112..115),
// the relation box and its lines stay hidden.
enum : int {kAnchor=37,kListNodes=38,kPanelNodes=116,kPanelW=360,NRecent0=112,kRecent=4,
    NStatPick=56,NStatValue=57,NStatGe=58,NInnerPick=59,NInnerValue=60,NLink=61,NSworn=62,NParent=63,NHate=64,NSummary0=65,NClear=67,
    NCount=68,NStatItem0=69,kStatItems=6,NInnerItem0=75,kInnerItems=8,NStage0=83,kStages=6,NPickOk=89,NPickBack=90,
    NSearchPlate=91,NField=92,NCondPlate=93,NRelPlate=94,NRelBox=95,NDescBox=96,
    NSearchCap=97,NFieldLight=98,NFieldTxt=100,NFieldHint=101,NCondCap=102,NRelCap=103,NRelLine0=104,kRelLines=5,NDesc0=109,kDescLines=3};
// one bit a control: singles 0..6, relations 7..10, 능력 items 11..16, 내면 items 17..24, 단계 25..30 (local477 review: a shift past
// bit 31 made 뒤로 a dead 0)
enum : LONG {PPickBack=1,PStatPick=2,PStatValue=4,PInner=8,PPickOk=16,PClear=32,PStatGe=64,PRel0=0x80,PItem0=0x800,
    PInnerItem0=PItem0<<6,PStage0=PItem0<<14};
static_assert((static_cast<unsigned long long>(PStage0)<<5)<(1ull<<31) && PRel0<<3<PItem0 && (PItem0<<5)<PInnerItem0 && (PInnerItem0<<7)<PStage0,
              "officer_filter: every control bit fits a LONG");
enum : int {MNone=0,MStat=1,MInner=2};   // open: 능력 items / 내면 picker
// 내면 (San14Library structs.md person +0x16A s16[12], -20..20, shown as (v+30)/10 = 1..5): picker items 의리 야망 / 한조 호전 /
// 외교 건설 / 물자 전체 -> aptitude slot (-1 물자: the highest of 금 3 / 군량 4 / 병사 5, -2 전체)
static const wchar_t *const kInnerText[8]={L"의리",L"야망",L"한조",L"호전",L"외교",L"건설",L"물자",L"전체"};
static const int kInnerSlot[7]={1,9,8,0,7,11,-1};
static const wchar_t *const kGoods[3]={L"금",L"군량",L"병사"};
static const wchar_t *const kInnerDesc[8]={
    L"의리: 주군과 동료를 저버리지 않는 정도입니다. 높을수록 충성이 잘 떨어지지 않습니다.",
    L"야망: 더 높은 자리를 바라는 정도입니다. 높을수록 독립이나 배신을 꾀하기 쉽습니다.",
    L"한조: 한 왕실을 받드는 정도입니다. 높을수록 한 왕실을 따르는 세력을 좋아합니다.",
    L"호전: 싸움을 바라는 정도입니다. 높을수록 전쟁을 좋아합니다.",
    L"외교: 다른 세력과 사귀려는 정도입니다. 높을수록 외교를 중시합니다.",
    L"건설: 시설 짓기를 중시하는 정도입니다. 높을수록 건설을 바랍니다.",
    L"물자: 가장 중시하는 물자입니다. 금, 군량, 병사 가운데에서 고릅니다.",
    L"전체: 내면 조건을 쓰지 않습니다."};
// Relation modes. The keyword names a base officer (rows first, then every officer: exact name first, else the best ksearch score);
// the list shows officers related to him, and he stays on screen.
//   연계  = the original affinity grade 2A8C90(p, base, 1) >= 3 (1..5, the grade the sortie list's 연계 columns show through 7D8E70;
//          the battle 연계 count uses the same >= 3). Its mark is the original grade text 30DF60(grade) (text 0x818 + grade, the
//          sortie list column callbacks 7B4620.. use it).
//   의형제 = the original judge 2CBF80(p, base) (same non-zero sworn group +0xBC, not the same officer).
//   부모  = the officers whose id is base +0xB4 (father) or +0xB6 (mother) (rules_people); their names go to the info text.
//   혐오  = the original judge 2343A0(base, p) (p's id in base's dislike list +0xD0 u16[8], San14Library ai/conditions 47).
enum : int {RNone=0,RLink=1,RSworn=2,RParent=3,RHate=4};
using Lookup=Obj(__fastcall *)(Obj,Obj,int);
using Frame=void(__fastcall *)(Obj);
using NodeShow=void(__fastcall *)(Obj,int,int);
static Lookup next_lookup;   // 92F440
static Frame next_frame;     // 87ABC0
static NodeShow next_tabs;   // 931DA0 (CALL 2C2CA2, ui1214-3/7)

// ---- inline text field (the scenario editor's way: Layout wndproc_subscribe, the game window thread) ----
// A click on the field (UI thread) only asks for the focus; the window procedure takes it, attaches the default IME context, reads
// keys, WM_CHAR and IME results into the shared text and drops every key from the game (window messages consumed here, DirectInput
// keys through briefing_overlay::hold_keys). Enter, Esc, a click elsewhere, focus loss or 500 ms without a list frame end it. The list
// frame reads the text by revision: the native field text and the filter follow every key.
namespace field {
enum : int {None=0,Keyword=1,Number=2};
static SRWLOCK lock=SRWLOCK_INIT;
static std::wstring text[3],comp;      // [Keyword], [Number]; comp = the IME composition being typed
static volatile LONG target,want,revision,subscribed;   // want: >0 focus that field, -1 focus off (from the UI thread)
static volatile LONG64 alive_until;    // GetTickCount64 deadline renewed by every list frame
static wchar_t expect_char;            // a character already made from its WM_KEYDOWN (its WM_CHAR is skipped)
// Enter/Esc end typing on their WM_KEYDOWN; the keys stay held (window messages and DirectInput) until that key's WM_KEYUP or 400 ms,
// so the list never sees them as a fresh press (Esc closes it, Enter confirms it).
static WPARAM release_vk;
static ULONGLONG release_at;
namespace ime {
using GetFn=HIMC(WINAPI *)(HWND);using ReleaseFn=BOOL(WINAPI *)(HWND,HIMC);using StringFn=LONG(WINAPI *)(HIMC,DWORD,LPVOID,DWORD);
using AssocFn=HIMC(WINAPI *)(HWND,HIMC);using AssocExFn=BOOL(WINAPI *)(HWND,HIMC,DWORD);
static GetFn get;static ReleaseFn put;static StringFn string;static AssocFn assoc;static AssocExFn assoc_ex;
static bool tried,ready,attached;
static HIMC prior;
static HWND window;
static bool load() {
    if(tried)return ready;
    tried=true;
    HMODULE dll=GetModuleHandleW(L"imm32.dll");
    if(!dll)dll=LoadLibraryExW(L"imm32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(dll) {
        get=reinterpret_cast<GetFn>(GetProcAddress(dll,"ImmGetContext"));put=reinterpret_cast<ReleaseFn>(GetProcAddress(dll,"ImmReleaseContext"));
        string=reinterpret_cast<StringFn>(GetProcAddress(dll,"ImmGetCompositionStringW"));assoc=reinterpret_cast<AssocFn>(GetProcAddress(dll,"ImmAssociateContext"));
        assoc_ex=reinterpret_cast<AssocExFn>(GetProcAddress(dll,"ImmAssociateContextEx"));
    }
    ready=get && put && string && assoc && assoc_ex;
    return ready;
}
static void attach(HWND hwnd) {
    if(attached || !load())return;
    prior=assoc(hwnd,nullptr);assoc_ex(hwnd,nullptr,IACE_DEFAULT);
    window=hwnd;attached=true;
}
static void detach() {
    if(!attached)return;
    assoc(window,prior);attached=false;prior=nullptr;
}
static std::wstring read(HWND hwnd,DWORD kind) {
    std::wstring s;
    if(!ready)return s;
    HIMC c=get(hwnd);if(!c)return s;
    const LONG bytes=string(c,kind,nullptr,0);
    if(bytes>0 && bytes<512) {s.resize(static_cast<size_t>(bytes)/2);string(c,kind,&s[0],static_cast<DWORD>(bytes));}
    put(hwnd,c);
    return s;
}
}
static void set_comp(const std::wstring &t) {AcquireSRWLockExclusive(&lock);comp=t;ReleaseSRWLockExclusive(&lock);InterlockedIncrement(&revision);}
static void focus_on(HWND hwnd,int which) {
    if(which==Keyword)ime::attach(hwnd);else ime::detach();
    expect_char=0;InterlockedExchange(&target,which);set_comp(L"");
    briefing_overlay::hold_keys(true);
}
static unsigned eaten_down,eaten_char;   // keys taken while a field has focus (logged on focus_off)
static void focus_off(WPARAM until_up=0) {
    ime::detach();
    const bool had=InterlockedExchange(&target,None)!=None;
    if(had){log_event("officer_filter_keys",eaten_down,eaten_char,layout_client::input_blocked()?1u:0u);eaten_down=eaten_char=0;}
    if(had)set_comp(L"");
    if(until_up && had) {release_vk=until_up;release_at=GetTickCount64()+400;}   // keep holding until the key comes up
    else if(had || release_vk) {release_vk=0;briefing_overlay::hold_keys(false);}
}
static void put_char(wchar_t ch) {
    const int which=static_cast<int>(InterlockedCompareExchange(&target,0,0));
    AcquireSRWLockExclusive(&lock);
    std::wstring &t=text[which==Number?Number:Keyword];
    if(which==Number){if(ch>=L'0' && ch<=L'9' && t.size()<3)t.push_back(ch);}
    else if(ch>=32 && ch!=127 && t.size()<40)t.push_back(ch);   // ui1214-1: room for 「a, b, c」
    ReleaseSRWLockExclusive(&lock);
    InterlockedIncrement(&revision);
}
static void back_char() {
    const int which=static_cast<int>(InterlockedCompareExchange(&target,0,0));
    AcquireSRWLockExclusive(&lock);
    std::wstring &t=text[which==Number?Number:Keyword];if(!t.empty())t.pop_back();
    ReleaseSRWLockExclusive(&lock);
    InterlockedIncrement(&revision);
}
// local466 (user local464: 「무장찾기 할때 키보드 입력이 단축키로 게임에 입력되서 백스페이스 누르면 뭐 이상해지고」): window messages were
// consumed and DirectInput keys held, yet keys still reached the game. The game imports GetKeyState (and no GetAsyncKeyState), which
// reads the thread's key state the message loop updates before the window procedure runs, so a consumed WM_KEYDOWN still reads down.
// While a field has the focus every key message is consumed and its key cleared from the thread's key state (SetKeyboardState).
// Counters per path go to officer_filter_keys when the focus ends (key messages eaten, chars eaten, key states cleared).
static wchar_t translate_key(WPARAM vk,LPARAM lp) {   // the game's message loop may not translate keys (scenario editor translate_key)
    BYTE keys[256];if(!GetKeyboardState(keys))return 0;
    wchar_t out[4]={};
    const int n=ToUnicode(static_cast<UINT>(vk),static_cast<UINT>((lp>>16)&255),keys,out,4,4);   // flag 4: keyboard state unchanged
    return n==1 && out[0]>=32 && out[0]!=127?out[0]:0;
}
// local468 diagnostics (user local467 「아예 입력자체가 안되잖아.. 선택도 안되고」, cause not seen in the log): left presses this procedure saw
// while a list was alive, the last one's client x|y<<16, and presses taken by the drawn fields; one officer_filter_input line when
// the list is gone (next message after it).
static unsigned diag_down,diag_taken,diag_xy;
static volatile LONG diag_clicks;   // clicked() calls of the panel's native buttons (UI thread)
static void request_value();        // defined after `pending`: the number field asks the frame for the pad
static void request_ge();           // 이상/이하 switch (local473)
static int inner(HWND hwnd,unsigned message,WPARAM wp,LPARAM lp) {
    if(const LONG w=InterlockedExchange(&want,0)) {if(w>0)focus_on(hwnd,static_cast<int>(w));else focus_off();}
    const bool alive=static_cast<ULONGLONG>(InterlockedCompareExchange64(&alive_until,0,0))>=GetTickCount64();
    if(!alive && (diag_down || diag_taken || InterlockedCompareExchange(&diag_clicks,0,0))) {
        log_event("officer_filter_input",diag_down,diag_taken|(static_cast<unsigned>(InterlockedExchange(&diag_clicks,0))<<16),diag_xy);
        diag_down=diag_taken=0;
    }
    if(alive && (message==WM_LBUTTONDOWN || message==WM_LBUTTONDBLCLK || message==WM_LBUTTONUP)) {
        if(message!=WM_LBUTTONUP){++diag_down;diag_xy=static_cast<unsigned>(lp);}
        // the two fields take their own presses by their node rectangles (field_rects)
        if(const int h=field_rects::hit(hwnd,lp)) {
            if(message==WM_LBUTTONUP)return 1;
            ++diag_taken;
            if(h==3){if(InterlockedCompareExchange(&target,0,0))focus_off();request_value();return 1;}
            if(h==5){request_ge();return 1;}
            if(InterlockedCompareExchange(&target,0,0)!=Keyword)focus_on(hwnd,Keyword);
            return 1;
        }
    }
    if(release_vk && !InterlockedCompareExchange(&target,0,0)) {   // Enter/Esc that ended typing: swallow until it comes up
        const bool up=message==WM_KEYUP && wp==release_vk;
        if(up || GetTickCount64()>release_at) {release_vk=0;briefing_overlay::hold_keys(false);}
        if(up || ((message==WM_KEYDOWN || message==WM_CHAR) && (wp==VK_RETURN || wp==VK_ESCAPE || wp==13 || wp==27)))return 1;
    }
    if(!InterlockedCompareExchange(&target,0,0))return 0;
    if(static_cast<ULONGLONG>(InterlockedCompareExchange64(&alive_until,0,0))<GetTickCount64()) {focus_off();return 0;}   // the list is gone
    // local470: the name field has the focus as soon as the list opens, so Esc is not kept: it ends typing and reaches the list (closes
    // it as in the original); Enter still only ends typing
    if(message==WM_KEYDOWN && wp==VK_ESCAPE){focus_off();return 0;}
    if(message==WM_KEYDOWN || message==WM_SYSKEYDOWN || message==WM_KEYUP || message==WM_SYSKEYUP)++eaten_down;   // key state: Layout's block
    else if(message==WM_CHAR || message==WM_SYSCHAR || message==WM_DEADCHAR)++eaten_char;
    switch(message) {
    case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:case WM_RBUTTONDOWN:
        focus_off();return 0;   // a click ends typing; a click on the field itself asks for the focus again through its button
    case WM_KEYDOWN:
        if(wp==VK_RETURN || wp==VK_ESCAPE) {focus_off(wp);return 1;}
        if(wp==VK_BACK) {back_char();return 1;}
        if(wp!=VK_PROCESSKEY)if(const wchar_t ch=translate_key(wp,lp)) {put_char(ch);expect_char=ch;}
        return 1;
    case WM_KEYUP:case WM_SYSKEYDOWN:case WM_SYSKEYUP:case WM_SYSCHAR:case WM_DEADCHAR:return 1;   // every key stays with the field
    case WM_CHAR: {
        const wchar_t ch=static_cast<wchar_t>(wp);
        if(ch==expect_char) {expect_char=0;return 1;}
        if(ch>=32 && ch!=127)put_char(ch);
        return 1;
    }
    case WM_IME_STARTCOMPOSITION:case WM_IME_ENDCOMPOSITION:case WM_IME_COMPOSITION:case WM_IME_CHAR:
        if(message==WM_IME_COMPOSITION) {
            if(lp&GCS_RESULTSTR) {for(wchar_t ch:ime::read(hwnd,GCS_RESULTSTR))if(ch>=32)put_char(ch);set_comp(L"");}
            if(lp&GCS_COMPSTR)set_comp(ime::read(hwnd,GCS_COMPSTR));
        } else if(message==WM_IME_ENDCOMPOSITION)set_comp(L"");
        return 1;   // the field shows the composition itself (no default composition window)
    case WM_KILLFOCUS:case WM_CAPTURECHANGED:focus_off();return 0;
    case WM_ACTIVATEAPP:if(!wp)focus_off();return 0;
    default:return 0;
    }
}
static int __cdecl proc(void *window,unsigned message,uintptr_t wp,intptr_t lp,void *) {
    __try {return inner(static_cast<HWND>(window),message,static_cast<WPARAM>(wp),static_cast<LPARAM>(lp));}
    __except(EXCEPTION_EXECUTE_HANDLER) {InterlockedExchange(&target,None);release_vk=0;briefing_overlay::hold_keys(false);return 0;}
}
// UI thread: subscribe once and make sure the game window is subclassed. The overlay binds the swap chain's OutputWindow only when one
// of its rows draws; that window is used when it is known. Otherwise the process's foreground top-level window is bound (the game has
// one window). A refused bind (another window already bound) still leaves the subscription on the bound game window.
static unsigned last_bind;   // log: 1 overlay window bound, 2 foreground bound, 3 refused (another window), 4 no window
static bool ready() {
    const San14LayoutApiV1 *api=layout_client::get();
    if(!api)return false;
    if(!InterlockedCompareExchange(&subscribed,0,0) && api->wndproc_subscribe(&proc,nullptr)>=0)InterlockedExchange(&subscribed,1);
    HWND hwnd=unified_overlay::bound_window();bool overlay=hwnd!=nullptr;
    if(!hwnd) {
        HWND fg=GetForegroundWindow();DWORD pid=0;
        if(fg)GetWindowThreadProcessId(fg,&pid);
        if(fg && pid==GetCurrentProcessId())hwnd=GetAncestor(fg,GA_ROOT);
    }
    last_bind=!hwnd?4u:api->wndproc_bind(hwnd)!=0?(overlay?1u:2u):3u;
    return InterlockedCompareExchange(&subscribed,0,0)!=0 && last_bind!=4;
}
static void request(int which) {InterlockedExchange(&want,which);}
static void clear() {AcquireSRWLockExclusive(&lock);text[1].clear();text[2].clear();comp.clear();ReleaseSRWLockExclusive(&lock);InterlockedIncrement(&revision);}
}

// ---- the original number pad for the 「N 이상」 field (user local456: 「숫자 입력기 (원작 디자인)도 같이 떠야지 입력도 뜨고」):
// unified_dialogs::number (the original calculator dialog through 4603F0, as the 조조전 editor uses it). OK writes the value into
// field::text[Number]; typing keeps working while the pad is up (both write the same text).
namespace calc {
// While the pad is up the list may skip frames; the reopen check (frame_work) must not take that gap for a new list.
static unsigned long long guard_until=0;   // game UI thread only
// local470 (user 「숫자입력기는 숫자 누른칸에서 보여야지」): `at` = the 「N 이상」 field's node rectangle (design px x,y,w,h; w 0 = unknown).
// The pad (302x372) opens right under it, right edges aligned (the field sits at the screen's right side), above it when it would run
// off the bottom; no rectangle = the original centred pad.
static void open(int now,const int at[4]) {   // game UI thread (frame_work)
    guard_until=GetTickCount64()+120000;   // the close callback shortens it; a lost callback only delays the reset
    const int start=now<0?0:now>150?150:now;
    const int pw=302,ph=372;int px=-1,py=-1;
    if(at[2]>0) {
        px=at[0]+at[2]-pw;py=at[1]+at[3]+4;
        if(py+ph>1080-8)py=at[1]-4-ph;
        px=(std::max)(8,(std::min)(px,1920-8-pw));py=(std::max)(8,(std::min)(py,1080-8-ph));
    }
    auto done=[](bool ok,int v) {
        if(ok) {
            v=v<0?0:v>150?150:v;
            AcquireSRWLockExclusive(&field::lock);field::text[field::Number]=v?std::to_wstring(v):std::wstring();ReleaseSRWLockExclusive(&field::lock);
            InterlockedIncrement(&field::revision);
        }
        field::request(-1);guard_until=GetTickCount64()+1000;
        log_event("officer_filter_calc",ok?2u:1u,static_cast<unsigned>(v));
    };
    const bool opened=px>=0?unified_dialogs::number_pad_at(px,py,start,0,150,done):unified_dialogs::number_pad(start,0,150,done);
    if(!opened)guard_until=0;
    log_event("officer_filter_calc",0,static_cast<unsigned>(start),opened?1u:0u);
    log_event("officer_filter_calc_at",static_cast<unsigned>(px),static_cast<unsigned>(py),static_cast<unsigned>(at[0]));
}
}   // namespace calc

// ---- one active officer list (game UI thread only) ----
struct State {
    Obj dialog=nullptr,pane=nullptr;bool texts=false;   // local473: texts = the text nodes 42/45/50 are written (ui_node_text)
    Obj button[kPanelNodes]={};
    std::vector<Obj> all;          // rows of the list when it was built (4C8680), in their order
    std::wstring keyword;          // field text as typed (letters are also matched as 2-beolsik Hangul by ksearch)
    int stat=0,stat_value=0,rel=0;bool stat_below=false;   // stat_below: 「이하」 (user ui1209-45 「이상 이하로 필터링」)   // stat 0 = 전체, 1..5 = 통솔 무력 지력 정치 매력 (231770 index stat-1)
    int menu=MNone;
    int inner=-1,inner_value=0;    // 내면 condition: picker item 0..6 (-1 none), value 1..5 (물자: 1 금 / 2 군량 / 3 병사)
    int pick_item=-1,pick_value=0; // the picker's choice before 결정
    std::wstring field_shown;bool field_focus=false;   // local480: what the drawn white field shows
    std::vector<std::wstring> terms;   // ui1214-1: the keyword cut at 「,」 / 「，」 (OR)
    std::vector<Obj> bases;        // relation mode: the officer each term names (nullptr = not found), same order as terms
    unsigned frames=0,shown=0;
    int moved=0;
    LONG revision=-1;int focus=0;  // last field revision / focus seen by the frame
    unsigned long long last_tick=0;   // last frame_work: a cached dialog opened again after a gap gets a fresh snapshot
    bool last_visible=false,last_open=false;   // last_open: the dialog's +0x40 bit 0x20 (8637F0 clears it first when it closes)
    bool page_filtered=false;      // local484: apply() changed the page rows since the last snapshot
    Obj face=nullptr;int face_set_x=0x7FFFFFFF,face_set_y=0x7FFFFFFF;unsigned face_scans=0;bool face_logged=false;   // local484: the hover face window
};
static State state;
// hireadv1218-14 (user 「검색기는 두창다 있었으면하는데」): the recruit screen keeps its 대상무장 window while 실행무장 is built anew, and the one
// state above followed the newest window, so the kept window came back without its panel. The state before the newest is kept here and
// taken back when its window shows again. Two windows at most: an older panel is forgotten in the Layout ledger (build).
static State prior_window;
static volatile LONG pending,pending_recent;   // pending_recent: one bit a recent-word button (ui1214-2)
namespace field {static void request_value(){InterlockedOr(&pending,PStatValue);}static void request_ge(){InterlockedOr(&pending,PStatGe);}}

static std::wstring person_name(Obj p) {
    const wchar_t *name=valid(p)?fn<const wchar_t *(__fastcall *)(Obj)>(GA(GA_230950))(p):nullptr;
    return name?std::wstring(name):std::wstring();
}
static std::wstring trait_name(unsigned t) {
    Obj trait=t>355?host_links::extra_trait(t):t?table(0x7DD18,t,355):nullptr;std::wstring out;if(!valid(trait))return out;
    const wchar_t *s=reinterpret_cast<const wchar_t *>(trait+0x10);for(unsigned i=0;i<6 && s[i];++i)out.push_back(s[i]);
    return out;
}
// 보유 전법 (user local456 「개성 보유전법 소속도시 으로도 검색」): the ten tactic slots as 22BD60 reads them (drag_learn), names from
// the CTacticsData object at world +0x774D0 (name at +0x10 as CPersonalityData; read only while the chars are printable).
static std::wstring owned_tactic_name(unsigned t) {
    Obj tactic=t && t<=200?pointer(world(),0x774D0+t*8):nullptr;std::wstring out;if(!valid(tactic))return out;
    const wchar_t *s=reinterpret_cast<const wchar_t *>(tactic+0x10);
    for(unsigned i=0;i<12 && s[i];++i) {if(s[i]<0x20 || s[i]>=0xF900)return std::wstring();out.push_back(s[i]);}
    return out;
}
// local484 (user 「정책도 우리 검색되잖아? 정책도 넣어야지」): the officer's 정책, person +0x14D u8 (San14Library structs.md 3.13), name from
// the policy object at world +0x78D50 (name at +0x10, as the scenario editor's policy_name).
static std::wstring policy_name(unsigned id) {
    Obj policy=id && id<=120?table(0x78D50,id,120):nullptr;std::wstring out;if(!valid(policy))return out;
    const wchar_t *s=reinterpret_cast<const wchar_t *>(policy+0x10);
    for(unsigned i=0;i<8 && s[i];++i) {if(s[i]<0x20 || s[i]>=0xF900)return std::wstring();out.push_back(s[i]);}
    return out;
}
// 소속 도시: person +0xE2 base id -> 32E3B0 base -> its hex's area name (advisor_briefing city_name). Cached per base id.
static std::wstring base_names[256];static bool base_known[256];
static const std::wstring &base_name(unsigned id) {
    static const std::wstring none;
    if(!id || id>=256)return none;
    if(!base_known[id]) {
        base_known[id]=true;
        Obj root=world();Obj base=root?fn<Obj(__fastcall *)(Obj,unsigned)>(GA(GA_32E3B0))(root,id):nullptr;
        if(valid(base) && word(base,0x4E)==id) {
            const unsigned hex=fn<unsigned short(__fastcall *)(Obj)>(GA(GA_22F190))(base);
            Obj tile=hex<48400?table(0xE270,hex,48399):nullptr;const unsigned area=valid(tile)?word(tile,0x12):0;
            Obj place=area && area<=500?table(0x6CAF0,area,500):nullptr;
            if(valid(place)) {const wchar_t *n=reinterpret_cast<const wchar_t *>(place+0x10);for(unsigned i=0;i<12 && n[i];++i)base_names[id].push_back(n[i]);}
        }
    }
    return base_names[id];
}
// local475 (user 「신야 검색했는데 신위천관 전법갖고있는 마초가 검색된다거나」): the word must stand in the text as typed (ksearch::plain_hit)
static bool text_hit(const ksearch::Query &q,const std::wstring &name) {return ksearch::plain_hit(q,name);}
static unsigned tactic_slot(Obj p,unsigned i) {return fn<unsigned(__fastcall *)(Obj,unsigned)>(GA(GA_22BD60))(p,i);}
static int ability_of(Obj p,int i) {return fn<int(__fastcall *)(Obj,int,int)>(GA(GA_231770))(p,i,0xFFF);}
static int grade(Obj p,Obj b) {return fn<char(__fastcall *)(Obj,Obj,int)>(GA(GA_2A8C90))(p,b,1);}

static const wchar_t *const kStatText[6]={L"전체",L"통솔",L"무력",L"지력",L"정치",L"매력"};
static const wchar_t *const kRelText[5]={L"",L"연계",L"의형제",L"부모",L"혐오"};

static Obj person_by_id(unsigned id) {Obj p=id<6000?game_view::world::person_by_id(world(),id):nullptr;return valid(p)?p:nullptr;}
// The officer a relation keyword names: rows of the list first, then every officer; lowest ksearch score (an exact name is lowest).
static Obj find_base(const std::wstring &keyword) {
    const ksearch::Query q=ksearch::prepare(keyword);
    if(q.empty)return nullptr;
    Obj best=nullptr;int best_score=-1;
    auto consider=[&](Obj p) {
        if(!valid(p))return;
        const int sc=ksearch::score(q,person_name(p),word(p,0x10));
        if(sc>=0 && (best_score<0 || sc<best_score)) {best=p;best_score=sc;}
    };
    for(Obj p:state.all)consider(p);
    if(best_score<0 || best_score>=100)for(unsigned id=0;id<6000;++id)if(Obj p=person_by_id(id))consider(p);
    return best;
}
static bool related_to(Obj p,Obj b) {
    if(!b || !p || p==b)return false;
    switch(state.rel) {
    case RLink:return grade(p,b)>=3;
    case RSworn:return fn<char(__fastcall *)(Obj,Obj)>(GA(GA_2CBF80))(p,b)!=0;
    case RParent: {const unsigned id=word(p,0x10);return id==word(b,0xB4) || id==word(b,0xB6);}
    case RHate:return fn<char(__fastcall *)(Obj,Obj)>(GA(GA_2343A0))(b,p)!=0;
    }
    return false;
}
// ui1214-1: related to any base the terms name (「조조, 하후돈」 + 연계 = officers in 연계 with 조조 or with 하후돈)
static bool related(Obj p) {for(Obj b:state.bases)if(related_to(p,b))return true;return false;}
static bool is_base(Obj p) {return p && std::find(state.bases.begin(),state.bases.end(),p)!=state.bases.end();}
// ui1214-1 (user 「검색어1, 검색어2, 검색어3, .. 이렇게 연결하면 or처럼 작동하게해주라」): the word is cut at 「,」 / 「，」 into terms,
// spaces around a term dropped, at most 8. A row passes if any term matches; each term keeps the local475 plain_hit rule.
static std::vector<std::wstring> split_terms(const std::wstring &raw) {
    std::vector<std::wstring> out;std::wstring cur;
    auto flush=[&] {
        const size_t a=cur.find_first_not_of(L" \t"),b=cur.find_last_not_of(L" \t");
        if(a!=std::wstring::npos && out.size()<8)out.push_back(cur.substr(a,b-a+1));
        cur.clear();
    };
    for(wchar_t c:raw) {if(c==L',' || c==0xFF0C)flush();else cur.push_back(c);}
    flush();
    return out;
}
// The keyword always matches the name OR a trait (user: no 「찾는 곳」 choice).
static int aptitude(Obj p,int slot) {return *reinterpret_cast<const short *>(p+0x16A+slot*2);}
static int inner_level(Obj p,int item) {   // 1..5, 물자: 1 금 / 2 군량 / 3 병사 (the highest; the first on a tie)
    const int slot=kInnerSlot[item];
    if(slot<0) {int best=0;for(int k=1;k<3;++k)if(aptitude(p,3+k)>aptitude(p,3+best))best=k;return best+1;}
    const int v=(aptitude(p,slot)+30)/10;return v<1?1:v>5?5:v;
}
static std::wstring inner_value_text(int item,int value) {
    if(item<0 || value<=0)return L"전체";
    return kInnerSlot[item]<0?std::wstring(kGoods[(value-1)%3]):std::to_wstring(value)+L"단계";
}
static bool term_hit(Obj p,const ksearch::Query &q) {
    if(q.empty)return false;
    if(q.number>=0)return word(p,0x10)==static_cast<unsigned>(q.number);   // 「#12」 / 「12」: officer number
    if(text_hit(q,person_name(p)))return true;
    for(unsigned k=0;k<9;++k){const unsigned t=host_links::officer_trait(p,k);if(t && text_hit(q,trait_name(t)))return true;}
    for(unsigned i=0;i<10;++i)if(text_hit(q,owned_tactic_name(tactic_slot(p,i))))return true;
    if(const unsigned pol=*reinterpret_cast<const unsigned char *>(p+0x14D))if(text_hit(q,policy_name(pol)))return true;
    return text_hit(q,base_name(word(p,0xE2)));
}
static bool matches(Obj p,const std::vector<ksearch::Query> &qs) {
    if(!valid(p))return false;
    if(state.stat>0 && state.stat_value>0) {const int a=ability_of(p,state.stat-1);if(state.stat_below?a>state.stat_value:a<state.stat_value)return false;}
    if(state.inner>=0 && state.inner_value>0 && inner_level(p,state.inner)!=state.inner_value)return false;
    if(state.rel && !state.terms.empty())return related(p);
    if(qs.empty())return true;
    for(const ksearch::Query &q:qs)if(term_hit(p,q))return true;
    return false;
}
// ui1214-3/4 (user 「연계누르면 현재 무장일람, 무장선택창에 연계탭이 생겼으면 좋겠고 내면누르면 내면탭 의형제누르면 관계탭인가? 원작에 뜨는
// 탭」「탭이 무장일람인지 무장선택인지에따라서 안뜨는게 있고 뜨는게 있어 그런거 상관없이 누르면 뜨게끔」; proposal 「진행」: the tabs are
// there from the open, a press goes to its tab).
// Original tab tables (names = msgdata_exce block 1, Steam 1a4a447d): 무장일람 1A33810 = 소속 능력 진형 전법1 전법2 정책 개성 공로 임무
// 개인 (0x451: 성별 연령 주의 부친 모친 배우자 의형) 내면 (0x7E8: 의리 .. 건설); 출진 무장선택 (dialog +0x2F0, built by 7D6F40) = 기본 진형
// 연계 (0x235, columns per unit member, ids at dialog +0x398) 전법1 전법2 개성. No list has a 「관계」 tab: 의형제 / 부모 / 혐오 go to 개인.
// 2C2BA0 reads the tab table (config +8) and the column table (+0x10) of the dialog's own config copy (dialog +0x1A8, filled by 253CE0)
// when it builds the tab bar (+0x9C block, 84DA40) and the list (2C1360 through vt+0x1E0). CALL 2C2CA2 (its 931DA0(dlg+0x130, 0xE, 0),
// right after the config copy, before both) swaps them for copies with the missing tabs appended; the caller's config and the original tables are not written:
//   - columns = the original 1A2E830 (213; traits9's 217 while traits9 is on, and its tabs for 1A33810: person_list_tables, since its
//     2C1360 stub no longer sees the original pointers): a column copy + three 연계 columns (grade mark 30DF60(2A8C90(row, base, 1)) against the first three
//     bases of the search, 「기준」 on the base; header 「연계(name)」 by +8 with +0x48 = -1); tabs + 연계 / 개인 / 내면 when missing.
//   - the sortie pick (vt 145C708; columns = its own copy at +0x3C8 (0xDD) or traits9's copy of it (0xE1)): a per-open column copy +
//     the three 연계 columns as 「검색 연계」 beside its member 연계 (ui1214-6), tabs + 개인 / 내면.
//   - any other table (the recruit copy, mod dialogs): untouched.
// A tab is added only when every column it names is present (record +0 dword = id); its first column is the table's first column
// (the name). Records keep the table's style: a name pointer with -1 (sortie: 30F010 text) or a null name with the message id (일람).
namespace extra_tabs {
constexpr unsigned kColRec=0x60,kTabRec=0x18,kMaxTabs=20,kLinkCols=3,kSlots=16,kSortieCols=0xD4,kListCols=213,kSwornCol=33;
constexpr int kMsgLink=0x235,kMsgPersonal=0x451,kMsgInner=0x7E8;
constexpr unsigned kSortieColsAt=0x3C8;   // the sortie pick's own column table inside the dialog (7D6F40)
constexpr unsigned kNoTabSelect=~0u;   // officer_filter_tab_missing: a list class without a known tab select
struct Tab {const int *ids;const wchar_t *name;int msg;int pad;};
static_assert(sizeof(Tab)==kTabRec,"native tab record ABI");
static const int kPersonalCols[7]={29,28,24,30,31,32,33},kInnerCols[7]={186,187,188,189,190,191,192};
static wchar_t link_head[kLinkCols][24];
static Obj link_bases[kLinkCols];
static void name_link_heads(const std::vector<Obj> &bases) {   // UI thread (apply): the first three bases found
    unsigned k=0;
    for(Obj b:bases)if(b && k<kLinkCols)link_bases[k++]=b;
    for(unsigned i=k;i<kLinkCols;++i)link_bases[i]=nullptr;
    for(unsigned i=0;i<kLinkCols;++i) {
        std::wstring h=link_bases[i]?L"연계("+person_name(link_bases[i])+L")":i==0?std::wstring(L"연계"):std::wstring();
        if(h.size()>22)h.resize(22);
        wcscpy_s(link_head[i],h.c_str());
    }
}
static int link_grade(Obj p,Obj b) {return !p || !b?-1:p==b?99:grade(p,b);}
template<unsigned K> static void *link_value(void *row) {
    Obj p=static_cast<Obj>(row),b=link_bases[K];
    if(!b || !valid(p))return const_cast<wchar_t *>(L"");
    if(p==b)return const_cast<wchar_t *>(L"기준");
    const wchar_t *t=fn<const wchar_t *(__fastcall *)(int)>(GA(GA_30DF60))(grade(p,b));
    return const_cast<wchar_t *>(t?t:L"");
}
template<unsigned K,int Up> static intptr_t link_sort(void *a,void *b) {   // true = a first; strict both ways like the original pairs (345250/344590 give 0 on ties)
    const int ga=link_grade(static_cast<Obj>(a),link_bases[K]),gb=link_grade(static_cast<Obj>(b),link_bases[K]);
    return Up?ga<gb:gb<ga;
}
// Column copies with the three 연계 columns after `count` records. 2C1360 writes +0x5C of named records: writable heap copies.
// A fixed table (1A2E830, traits9's) is copied once (owner null). A sortie dialog's own table (+0x3C8, or traits9's copy of it; 7D6F40
// refills it at every open) is copied again at every open into that dialog's slot (owner = dialog; ring like traits9's t9sortie).
constexpr unsigned kColSlots=8,kSortieOwnCols=0xDD;
struct ColCopy {const unsigned char *base;Obj owner;unsigned count,cap;unsigned char *out;};
static ColCopy col_copies[kColSlots];static unsigned next_col;
static void fill_cols(unsigned char *out,const unsigned char *base,unsigned count,unsigned model) {
    memcpy(out,base,static_cast<size_t>(count)*kColRec);
    void *const value[kLinkCols]={reinterpret_cast<void *>(&link_value<0>),reinterpret_cast<void *>(&link_value<1>),reinterpret_cast<void *>(&link_value<2>)};
    void *const up[kLinkCols]={reinterpret_cast<void *>(&link_sort<0,1>),reinterpret_cast<void *>(&link_sort<1,1>),reinterpret_cast<void *>(&link_sort<2,1>)};
    void *const down[kLinkCols]={reinterpret_cast<void *>(&link_sort<0,0>),reinterpret_cast<void *>(&link_sort<1,0>),reinterpret_cast<void *>(&link_sort<2,0>)};
    for(unsigned k=0;k<kLinkCols;++k) {
        unsigned char *r=out+(count+k)*kColRec;
        memcpy(r,base+model*kColRec,kColRec);                       // 「의형」 (a 132 px name column) as the model
        const uint64_t number=count+k;memcpy(r,&number,8);
        const wchar_t *head=link_head[k];memcpy(r+8,&head,8);      // header text by +8 (unified_dialogs 「선택 항목」 does the same)
        const int no_message=-1;memcpy(r+0x48,&no_message,4);
        void *none=nullptr;memcpy(r+0x20,&none,8);memcpy(r+0x28,&none,8);
        memcpy(r+0x18,&value[k],8);memcpy(r+0x30,&up[k],8);memcpy(r+0x38,&down[k],8);
    }
}
static unsigned char *copy_cols(const unsigned char *base,unsigned count,Obj owner) {
    for(ColCopy &c:col_copies)if(c.out && c.owner==owner && (owner || c.base==base)) {
        if(!owner)return c.count==count?c.out:nullptr;
        if(c.cap<count+kLinkCols)break;
        c.base=base;c.count=count;fill_cols(c.out,base,count,kSwornCol);return c.out;
    }
    ColCopy *slot=nullptr;
    for(ColCopy &c:col_copies)if(c.out && c.owner==owner && owner){slot=&c;break;}   // this dialog's slot, too small
    if(!slot)for(ColCopy &c:col_copies)if(!c.out){slot=&c;break;}
    if(!slot && owner)for(unsigned t=0;t<kColSlots && !slot;++t) {   // reuse the oldest dialog slot, never a fixed table's
        ColCopy &c=col_copies[next_col];next_col=(next_col+1)%kColSlots;if(c.owner)slot=&c;
    }
    if(!slot)return nullptr;
    if(!slot->out || slot->cap<count+kLinkCols) {
        if(slot->out)HeapFree(GetProcessHeap(),0,slot->out);
        slot->out=static_cast<unsigned char *>(HeapAlloc(GetProcessHeap(),0,(count+kLinkCols)*kColRec));
        slot->cap=slot->out?count+kLinkCols:0;
    }
    if(!slot->out){*slot={};return nullptr;}
    slot->base=base;slot->owner=owner;slot->count=count;
    fill_cols(slot->out,base,count,kSwornCol);
    return slot->out;
}
// The 연계 tab of the mod has its own name (msg -1: 2C2BA0's tab bar then shows +8): 「연계」 where the list has none, 「검색 연계」
// beside the sortie's own member 연계 (user 「연계탭이 검색어 무장기준으로 정렬…이 안되고」).
static const wchar_t kLinkName[]=L"연계",kFoundLinkName[]=L"검색 연계";
static bool link_tab(const Tab &t) {return t.name==kLinkName || t.name==kFoundLinkName;}
// id lists of the added tabs (lead = the table's name column), and the tab tables (a list keeps +0x150 = the table for its life)
struct IdSet {int lead,link_first;int link[kLinkCols+2],personal[9],inner[9];};
static IdSet id_sets[8];static unsigned id_count;
static const IdSet *ids_for(int lead,int link_first) {
    for(unsigned i=0;i<id_count;++i)if(id_sets[i].lead==lead && id_sets[i].link_first==link_first)return &id_sets[i];
    if(id_count>=8)return nullptr;
    IdSet &s=id_sets[id_count++];s.lead=lead;s.link_first=link_first;
    s.link[0]=lead;for(unsigned k=0;k<kLinkCols;++k)s.link[1+k]=link_first+static_cast<int>(k);s.link[kLinkCols+1]=-1;
    s.personal[0]=s.inner[0]=lead;
    for(unsigned k=0;k<7;++k){s.personal[1+k]=kPersonalCols[k];s.inner[1+k]=kInnerCols[k];}
    s.personal[8]=s.inner[8]=-1;
    return &s;
}
struct Built {Tab tabs[kMaxTabs+4];unsigned n;};
static Built *built;static unsigned next_built;
static const Tab *keep_tabs(const Tab *t,unsigned n) {   // n records + the end record; identical tables share a slot
    if(!built)built=static_cast<Built *>(HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(Built)*kSlots));
    if(!built || n+1>kMaxTabs+4)return nullptr;
    for(unsigned i=0;i<kSlots;++i)if(built[i].n==n+1 && !memcmp(built[i].tabs,t,sizeof(Tab)*(n+1)))return built[i].tabs;
    Built &b=built[next_built];next_built=(next_built+1)%kSlots;
    memcpy(b.tabs,t,sizeof(Tab)*(n+1));b.n=n+1;
    return b.tabs;
}
// Records in a sortie column table: its own +0x3C8 table (0xDD), or traits9's per-dialog copy of it (published count), else only the
// original columns below 0xD4 are trusted (no 연계 copy).
static unsigned sortie_count(Obj dialog,const unsigned char *cols,bool *copyable) {
    *copyable=true;
    if(cols==dialog+kSortieColsAt)return kSortieOwnCols;
    const person_list_tables::Published &t9=person_list_tables::traits9();
    if(mod_features.traits9 && t9.sortie_bufs && t9.sortie_buf_size && cols>=t9.sortie_bufs &&
       cols<t9.sortie_bufs+static_cast<size_t>(t9.sortie_slots)*t9.sortie_buf_size &&
       (cols-t9.sortie_bufs)%t9.sortie_buf_size==0)return t9.sortie_cols;
    *copyable=false;
    return kSortieCols;
}
// 0 = tabs added; 1 no config, 2 no tables, 3 tab count, 4 other table, 5 name column missing, 6 nothing missing, 7 no room
static unsigned extend(Obj dialog,unsigned *added) {
    Obj cfg=pointer(dialog,0x1A8);if(!cfg)return 1;
    const Tab *tabs=reinterpret_cast<const Tab *>(pointer(cfg,8));const unsigned char *cols=pointer(cfg,0x10);
    if(!tabs || !cols)return 2;
    const unsigned char *original=image+GA(GA_1A2E830);
    const bool own=cols==original,sortie=pointer(dialog,0)==image+GA(GA_145C708);
    bool copyable=own;
    unsigned count=own?kListCols:sortie?sortie_count(dialog,cols,&copyable):0;
    if(!count)return 4;
    if(own && mod_features.traits9) {   // the traits9 stub in 2C1360 swaps each table by itself: columns whenever they are 1A2E830
        const person_list_tables::Published &t9=person_list_tables::traits9();
        if(t9.cols && t9.pages && t9.col_count>kListCols) {
            cols=t9.cols;count=t9.col_count;
            if(reinterpret_cast<const unsigned char *>(tabs)==image+GA(GA_1A33810))tabs=reinterpret_cast<const Tab *>(t9.pages);
        }
    }
    unsigned n=0;while(n<kMaxTabs && tabs[n].ids)++n;
    if(!n || n>=kMaxTabs)return 3;
    auto has=[&](int id){return id>=0 && static_cast<unsigned>(id)<count && dword(const_cast<Obj>(cols),static_cast<unsigned>(id)*kColRec)==static_cast<unsigned>(id);};
    auto text=[](int msg){return fn<const wchar_t *(__fastcall *)(unsigned)>(GA(GA_30F010))(static_cast<unsigned>(msg));};
    auto present=[&](int msg) {
        const wchar_t *want=text(msg);
        for(unsigned i=0;i<n;++i)if(tabs[i].msg==msg || (tabs[i].name && want && !wcscmp(tabs[i].name,want)))return true;
        return false;
    };
    for(unsigned i=0;i<n;++i)if(link_tab(tabs[i]))return 6;   // already ours (a config kept from an earlier open)
    const int lead=tabs[0].ids[0];
    if(!has(lead) || !has(static_cast<int>(kSwornCol)))return 5;
    const IdSet *ids=ids_for(lead,static_cast<int>(count));if(!ids)return 7;
    Tab out[kMaxTabs+4];memcpy(out,tabs,sizeof(Tab)*n);unsigned m=n;
    const bool named=tabs[0].name!=nullptr;
    auto add=[&](const int *list,int msg){out[m++]=Tab{list,named?text(msg):nullptr,named?-1:msg,0};};
    unsigned char *link_cols=nullptr;
    if(copyable && (link_cols=copy_cols(cols,count,own?nullptr:dialog))!=nullptr)
        out[m++]=Tab{ids->link,present(kMsgLink)?kFoundLinkName:kLinkName,-1,0};
    bool all=true;for(int id:kPersonalCols)all=all && has(id);
    if(all && !present(kMsgPersonal))add(ids->personal,kMsgPersonal);
    all=true;for(int id:kInnerCols)all=all && has(id);
    if(all && !present(kMsgInner))add(ids->inner,kMsgInner);
    if(m==n)return 6;
    out[m]=tabs[n];   // the table's own end record
    const Tab *kept=keep_tabs(out,m);if(!kept)return 7;
    const unsigned char *cols_out=link_cols?link_cols:cols;
    memcpy(cfg+8,&kept,8);memcpy(cfg+0x10,&cols_out,8);
    *added=m-n;
    return 0;
}
static unsigned guarded_extend(Obj dialog,unsigned *added) {   // no C++ objects here (__try); 8 = fault while reading the tables
    __try {return extend(dialog,added);}
    __except(EXCEPTION_EXECUTE_HANDLER) {return 8;}
}
// A press goes to its tab the way the game picks a tab itself (ui1214-7/8: the bar under the title must move too). The bar is
// dialog +0x190 (2C2BA0 param_1[0x32], 84DA40, vtable 1470038); 84F5D0 (its vt+0x188) puts its buttons at +0x130 (count +0x140,
// button +0x80 = index) into the group +0x138 and gives each the click functor 14709A0, whose call 862820 writes bar +0x80 = index and
// sends 0x44C -> 459300 -> dialog vt+0x230 = 2F3C60 -> 2DE5B0(list, bar +0x80). 523920(group, index) is the original programmatic
// pick (callers 4E0B20, 5D0460, …; 84DA40's bar gets it with cfg +0xAC at setup): it lights that button and sends it 0x7FFFFFFE, the
// click. After it the list's tab is checked; without the bar, or if the tab did not change, the page alone is switched as 2F3C60 does
// (list class 13AFFA0 -> 2DE5B0, 13B0910 -> 2DE3F0). (2F4360 is the column sort, 85FC00 another group: neither is used.)
static int find_tab(Obj list,int msg) {
    const Tab *tabs=reinterpret_cast<const Tab *>(pointer(list,0x150));if(!tabs)return -1;
    const int n=static_cast<int>(dword(list,0x20C));
    if(msg==kMsgLink)for(int i=0;i<n && i<static_cast<int>(kMaxTabs)+4 && tabs[i].ids;++i)if(link_tab(tabs[i]))return i;   // ours first
    const wchar_t *want=fn<const wchar_t *(__fastcall *)(unsigned)>(GA(GA_30F010))(static_cast<unsigned>(msg));
    for(int i=0;i<n && i<static_cast<int>(kMaxTabs)+4 && tabs[i].ids;++i)
        if(tabs[i].msg==msg || (tabs[i].name && want && !wcscmp(tabs[i].name,want)))return i;
    return -1;
}
static bool press_bar(Obj dialog,Obj list,int i) {
    Obj bar=pointer(dialog,0x190);
    if(!bar || pointer(bar,0)!=image+GA(GA_1470038))return false;
    const int n=static_cast<int>(dword(bar,0x140));Obj buttons=pointer(bar,0x130),group=pointer(bar,0x138);
    if(!buttons || !group || i<0 || i>=n || n!=static_cast<int>(dword(list,0x20C)))return false;
    Obj b=pointer(buttons,static_cast<unsigned>(i)*8);
    if(!b || static_cast<int>(dword(b,0x80))!=i)return false;
    fn<void(__fastcall *)(Obj,int)>(GA(GA_523920))(group,i);
    return static_cast<int>(dword(list,0x208))==i;
}
static bool select(Obj dialog,Obj list,int i,unsigned msg) {
    if(press_bar(dialog,list,i)){log_event("officer_filter_tab",msg,static_cast<unsigned>(i),1);return true;}
    if(static_cast<int>(dword(list,0x208))==i){log_event("officer_filter_tab",msg,static_cast<unsigned>(i),2);return true;}
    const Obj vt=pointer(list,0);
    const unsigned go=vt==image+GA(GA_13AFFA0)?GA(GA_2DE5B0):vt==image+GA(GA_13B0910)?GA(GA_2DE3F0):0u;
    if(!go){log_event("officer_filter_tab_missing",msg,kNoTabSelect);return false;}
    fn<void(__fastcall *)(Obj,int)>(go)(list,i);
    log_event("officer_filter_tab",msg,static_cast<unsigned>(i),0);
    return true;
}
// ui1214-8 (user 「연계탭해제해도 연계창이 안사라짐」): a relation press remembers the tab it left; turning the relation off goes back
// there while the list still shows the tab the press chose.
static Obj back_dialog;static int back_tab=-1,landed_tab=-1;
static void show(Obj dialog,int msg,bool remember) {   // game UI thread (frame_work)
    Obj list=dialog?pointer(dialog,0x180):nullptr;if(!list)return;
    const int i=find_tab(list,msg);
    if(i<0){log_event("officer_filter_tab_missing",static_cast<unsigned>(msg),dword(list,0x20C));return;}
    const int now=static_cast<int>(dword(list,0x208));
    if(now==i)return;
    const bool held=back_dialog==dialog && back_tab>=0;   // 연계 then 의형제: still back to the tab before 연계
    if(select(dialog,list,i,static_cast<unsigned>(msg)) && remember){if(!held){back_dialog=dialog;back_tab=now;}landed_tab=i;}
}
static void go_back(Obj dialog) {
    Obj list=dialog?pointer(dialog,0x180):nullptr;
    if(list && back_dialog==dialog && back_tab>=0 && static_cast<int>(dword(list,0x208))==landed_tab &&
       back_tab<static_cast<int>(dword(list,0x20C)))select(dialog,list,back_tab,0);
    back_dialog=nullptr;back_tab=landed_tab=-1;
}
// ui1214-8 (user 「첫번째 무장만나옴」: headers 2 and 3 stayed empty after the search grew): the 연계 headers are rebuilt from the
// column table on the open tab by 2D8BF0(list, tab), as the sortie does for its member 연계 after a pick (7F2F30 -> 2D8BF0(list, 2)).
static void refresh_heads(Obj dialog) {
    Obj list=dialog?pointer(dialog,0x180):nullptr;
    if(!list || pointer(list,0)!=image+GA(GA_13AFFA0))return;
    const Tab *tabs=reinterpret_cast<const Tab *>(pointer(list,0x150));if(!tabs)return;
    const int now=static_cast<int>(dword(list,0x208));
    if(now<0 || now>=static_cast<int>(dword(list,0x20C)) || now>=static_cast<int>(kMaxTabs)+4 || !link_tab(tabs[now]))return;
    fn<void(__fastcall *)(Obj,int)>(GA(GA_2D8BF0))(list,now);
}
// ui1214-5 (튕김 06:43:35, officer_filter::apply -> list_first): config +0x38 is a list of the caller of 2C2BA0 (the sortie's own,
// gone once the window is open). Its rows are copied while 2C2BA0 runs; apply greys those again.
static std::vector<Obj> greyed,kept_greyed;static Obj greyed_owner,kept_greyed_owner;   // kept_*: of the window before (see prior_window)
static void capture_greyed(Obj dialog) {
    if(greyed_owner!=dialog){kept_greyed.swap(greyed);kept_greyed_owner=greyed_owner;}
    greyed.clear();greyed_owner=dialog;
    Obj cfg=pointer(dialog,0x1A8);Obj g=cfg?pointer(cfg,0x38):nullptr;
    if(!g)return;
    for(Link *l=list_first(*reinterpret_cast<GameList *>(g));l && greyed.size()<6000;l=l->next)greyed.push_back(l->value);
}
}   // namespace extra_tabs
static bool filtering() {return !state.keyword.empty() || (state.stat && state.stat_value) || (state.inner>=0 && state.inner_value>0);}

static Obj current_page(Obj list,Obj *pages=nullptr,int *count=nullptr) {
    if(!list)return nullptr;
    Obj array=pointer(list,0x130);const int n=static_cast<int>(dword(list,0x20C)),cur=static_cast<int>(dword(list,0x208));
    if(pages)*pages=array;if(count)*count=n;
    return array && cur>=0 && cur<n?pointer(array,static_cast<unsigned>(cur)*8):nullptr;
}
// Selected rows of a page as objects: page +0x158 = handle of an int list (row indices) in manager 1B5F9E0 (877390 / 2F0840).
static void selected_objects(Obj page,std::vector<Obj> &out) {
    const unsigned *handle=*reinterpret_cast<unsigned **>(page+0x158);
    Obj heads=pointer(image,GA(GA_1B5F9F0));
    if(!handle || !heads || *handle>=dword(image,GA(GA_1B5FA20)))return;
    Obj rows=pointer(page,0x198);const int count=static_cast<int>(dword(page,0x1A0));
    unsigned guard=0;
    for(Obj node=pointer(heads,*handle*8);node && guard<6000;node=pointer(node,8),++guard) {
        const int index=*reinterpret_cast<int *>(node);
        if(rows && index>=0 && index<count)out.push_back(pointer(rows,static_cast<unsigned>(index)*8));
    }
}
// Shown keyword: letters typed with the IME off read as 2-beolsik Hangul (the scenario editor's display); ksearch matches both.
// ui1214-1: per comma term (「whdwh, gkgnehs」 shows 「조조, 하후돈」).
static std::wstring shown_term(const std::wstring &seg) {
    const size_t a=seg.find_first_not_of(L' ');if(a==std::wstring::npos)return seg;
    const std::wstring body=seg.substr(a);
    bool letters=true;for(wchar_t c:body)if(!((c>=L'a' && c<=L'z') || (c>=L'A' && c<=L'Z')))letters=false;
    return letters?seg.substr(0,a)+ksearch::keys_to_hangul(body):seg;
}
static std::wstring shown_keyword(const std::wstring &raw) {
    std::wstring out,seg;
    for(wchar_t c:raw) {if(c==L',' || c==0xFF0C){out+=shown_term(seg);out.push_back(c);seg.clear();}else seg.push_back(c);}
    return out+shown_term(seg);
}
// The search field: text records on the field plate show the word and the IME composition (dark, with a light outline); the grey
// hint 「이름·개성·전법·도시」 while empty. local477 (user 「커서 깜빡임? 때문인지 글자가 왔다갔다 한다
// 저런거 없애주고 … 없어도 상관없으니까 지워줘」): no caret.
static void put_node(int node,const std::wstring &t) {if(state.pane && state.texts)layout_client::ui_node_text(state.pane,node,t.c_str());}
static void show_node(int node,bool on) {if(state.pane && state.texts)layout_client::ui_node_visible(state.pane,node,on?1:0);}
// button text (dark on the light standard button, as the 위임 menu; local473: a text record over a button is drawn under it)
static void put(Obj b,const std::wstring &t) {if(b && state.texts)layout_client::ui_text(b,t.c_str());}
static void measure_fields(bool on);   // defined after the list frame (namespace officer_filter, below)
static void update_field() {   // inside a UiScope
    std::wstring key,number,comp;
    AcquireSRWLockShared(&field::lock);key=field::text[field::Keyword];number=field::text[field::Number];comp=field::comp;ReleaseSRWLockShared(&field::lock);
    const int focus=static_cast<int>(InterlockedCompareExchange(&field::target,0,0));
    const std::wstring shown=shown_keyword(key)+(focus==field::Keyword?comp:std::wstring());
    const bool empty=shown.empty();
    // local480: the word shows in the code-drawn white field (drawn_field, published by measure_fields); the light text record under it
    // is seen only without the overlay row
    state.field_shown=shown;state.field_focus=focus==field::Keyword;
    put_node(NFieldLight,shown);show_node(NFieldLight,!empty);show_node(NFieldLight+1,false);show_node(NFieldTxt,false);
    show_node(NFieldHint,empty);
    put(state.button[NStatValue],number);
}
// Text records draw one line (local477 photo 5: 「연계 기준: 장비◎ 하후씨」 on one line), so long text is cut into lines of at most
// `width` characters at spaces, one node a line.
static std::vector<std::wstring> wrap(const std::wstring &text,size_t width,size_t lines) {
    std::vector<std::wstring> out;std::wstring cur;size_t i=0;
    while(i<text.size()) {
        size_t j=text.find(L' ',i);if(j==std::wstring::npos)j=text.size();
        std::wstring w=text.substr(i,j-i);i=j+1;
        if(!cur.empty() && cur.size()+1+w.size()>width){out.push_back(cur);cur.clear();}
        cur+=(cur.empty()?L"":L" ")+w;
    }
    if(!cur.empty())out.push_back(cur);
    if(out.size()>lines){out.resize(lines);out.back()+=L"…";}
    return out;
}
static void put_lines(int first,int count,const std::vector<std::wstring> &lines) {
    for(int i=0;i<count;++i)put_node(first+i,i<static_cast<int>(lines.size())?lines[i]:std::wstring());
}
// ui1214-2 (user 「연계기준창 지워버리고 그자리에 최근 검색어를 4개까지 저장할 수 있게」): the relation box is gone. What it carried moved:
// base names and 「찾지 못함」 to the 「적용 중」 line, 연계 grade marks to the 연계 tab, 부·모 names to the 개인 tab (ui1214-3). In its
// place four standard buttons hold the last words searched (newest first), kept while the game runs (no file, no ini write). A word
// is recorded when typing ends (Enter, a click elsewhere, focus loss) and when a button brings it back; one press searches it again.
namespace recent {
static std::vector<std::wstring> words;   // game UI thread only
static void note(const std::wstring &raw) {
    const size_t a=raw.find_first_not_of(L" \t,"),b=raw.find_last_not_of(L" \t,");
    if(a==std::wstring::npos)return;
    const std::wstring w=raw.substr(a,b-a+1);
    words.erase(std::remove(words.begin(),words.end(),w),words.end());
    words.insert(words.begin(),w);
    if(words.size()>static_cast<size_t>(kRecent))words.resize(kRecent);
}
static std::wstring label(const std::wstring &w) {   // a 152 px button holds about 8 characters
    std::wstring t=shown_keyword(w);
    return t.size()>8?t.substr(0,7)+L"…":t;
}
}
static void update_info() {   // inside a UiScope: relation box hidden, recent-word buttons
    if(!state.pane || !state.texts)return;
    show_node(NRelBox,false);for(int i=0;i<kRelLines;++i)show_node(NRelLine0+i,false);
    for(int i=0;i<kRecent;++i)if(Obj b=state.button[NRecent0+i]) {
        const bool on=state.menu==MNone && i<static_cast<int>(recent::words.size());
        layout_client::ui_show(b,on?1:0);
        if(on)put(b,recent::label(recent::words[static_cast<size_t>(i)]));
    }
}
static std::wstring summary_text() {   // 「적용 중: …」 (design v2: why these officers are listed)
    std::vector<std::wstring> parts;
    if(!state.keyword.empty() && !state.rel)parts.push_back(L"「"+shown_keyword(state.keyword)+L"」");
    if(state.rel) {   // ui1214-1/2: every base the terms name, then the terms that named nobody
        std::wstring names,lost;
        for(size_t i=0;i<state.terms.size();++i) {
            Obj b=i<state.bases.size()?state.bases[i]:nullptr;
            if(b)names+=(names.empty()?L"":L"·")+person_name(b);else lost+=(lost.empty()?L"":L"·")+shown_term(state.terms[i]);
        }
        if(state.terms.empty())names=L"이름을 입력하세요";
        parts.push_back(std::wstring(kRelText[state.rel])+(names.empty()?std::wstring():L"("+names+L")"));
        if(!lost.empty())parts.push_back(L"찾지 못함: "+lost);
    }
    if(state.stat && state.stat_value)parts.push_back(std::wstring(kStatText[state.stat])+L" "+std::to_wstring(state.stat_value)+(state.stat_below?L" 이하":L" 이상"));
    if(state.inner>=0 && state.inner_value>0)parts.push_back(std::wstring(kInnerText[state.inner])+L" "+inner_value_text(state.inner,state.inner_value));
    if(parts.empty())return {};   // s65: update_labels shows the comma hint in this place
    std::wstring t=L"적용 중: ";for(size_t i=0;i<parts.size();++i)t+=(i?L" · ":L"")+parts[i];
    return t;
}
static void update_picker() {   // inside a UiScope: the picker's marks, description and 단계 / 물자 labels
    for(int i=0;i<kInnerItems;++i)if(Obj b=state.button[NInnerItem0+i])
        put(b,(state.pick_item==i || (i==7 && state.pick_item<0)?L"● ":L"")+std::wstring(kInnerText[i]));
    const int item=state.pick_item;const bool goods=item>=0 && kInnerSlot[item]<0;
    put_lines(NDesc0,kDescLines,wrap(kInnerDesc[item<0?7:item],18,kDescLines));
    for(int i=0;i<kStages;++i) {
        Obj b=state.button[NStage0+i];if(!b)continue;
        // 1단계 .. 5단계 + 전체; 물자: 금 / 군량 / 병사 + 전체 (the last two hidden)
        const bool on=state.menu==MInner && item>=0 && (goods?i<4:true);
        layout_client::ui_show(b,on?1:0);
        if(!on)continue;
        const int last=goods?3:5,value=i==last?0:i+1;
        const std::wstring t=i==last?std::wstring(L"전체"):goods?std::wstring(kGoods[i]):std::to_wstring(i+1)+L"단계";
        put(b,(state.pick_value==value?L"● ":L"")+t);
    }
}
static void update_labels() {   // inside a UiScope
    {wchar_t text[96];swprintf_s(text,L"표시 %u / 전체 %u",state.shown,static_cast<unsigned>(state.all.size()));put_node(NCount,text);}
    put_node(NStatGe,state.stat_below?L"이하":L"이상");   // press: switch (field_rects ge; local477 words, no arrow)
    for(int r=RLink;r<=RHate;++r)if(Obj b=state.button[NLink+r-RLink])
        layout_client::ui_text(b,(state.rel==r?L"● "+std::wstring(kRelText[r]):std::wstring(kRelText[r])).c_str());
    put(state.button[NStatPick],L"능력: "+std::wstring(kStatText[state.stat]));   // local477 (ui1209-68): no dropdown arrow
    put(state.button[NInnerPick],L"내면: "+std::wstring(state.inner>=0?kInnerText[state.inner]:L"전체"));
    put(state.button[NInnerValue],state.inner>=0 && kInnerSlot[state.inner]<0?L"물자: "+inner_value_text(state.inner,state.inner_value):
                                  L"단계: "+inner_value_text(state.inner,state.inner_value));
    put_node(NCondCap,state.menu==MInner?L"내면 항목 고르기":L"조건");
    // s65 (refactor1214-37, user 「검색창에 "," <- 이거로 추가 검색어 설정할 수 있다는거 보여주고 싶은데 칸이 너무 적네」): no condition = the two
    // lines say how to search several names; the field keeps its size and place.
    static const std::vector<std::wstring> hint={L"쉼표(,)로 여러 개 찾기",L"예: 장료, 관우"};
    const std::wstring summary=summary_text();
    put_lines(NSummary0,2,summary.empty()?hint:wrap(summary,22,2));
    update_picker();
    update_field();update_info();
}
// 능력 items (six buttons under the pick) and the 내면 picker (inside a UiScope). The picker covers 조건 .. the count: every normal
// control under the field is hidden while it is open; 결정 applies the choice, 뒤로 (or any normal control) drops it.
static void set_menu(int menu) {   // MNone closes both
    state.menu=menu;unsigned fails=0;
    auto show=[&](int n,bool on){if(Obj b=state.button[n])fails+=layout_client::ui_show(b,on?1:0)<0;};
    for(int i=0;i<kStatItems;++i)show(NStatItem0+i,menu==MStat);
    const bool normal=menu!=MInner;
    for(int n:{NStatPick,NStatValue,NClear})show(n,normal);
    for(int n:{NInnerPick,NInnerValue,NLink,NSworn,NParent,NHate})show(n,menu==MNone);
    for(int i=0;i<kInnerItems;++i)show(NInnerItem0+i,menu==MInner);
    for(int n:{NPickOk,NPickBack})show(n,menu==MInner);
    for(int n:{static_cast<int>(NStatGe),static_cast<int>(NSummary0),NSummary0+1,static_cast<int>(NCount)})show_node(n,normal);
    for(int n:{NRelPlate,NRelCap})show_node(n,menu==MNone);
    show_node(NDescBox,menu==MInner);for(int i=0;i<kDescLines;++i)show_node(NDesc0+i,menu==MInner);
    if(menu==MInner){state.pick_item=state.inner;state.pick_value=state.inner_value;}
    update_picker();
    update_info();   // ui1214-2: recent-word buttons only while no dropdown / picker is open
    if(fails)log_event("officer_filter_dropdown_fail",static_cast<unsigned>(menu)|0x100,fails);   // set_visible refused
}
static void snapshot(Obj dialog);   // defined below (panel part)
static void apply() {
    Obj dialog=state.dialog,list=pointer(dialog,0x180),pages=nullptr;int count=0;
    Obj page=current_page(list,&pages,&count);
    // local484 (user 「내면에서 골라도 키워드가없으면 필터가 안되서 안나와」, log 16:02:22 officer_filter_reopen with 0 rows, then
    // officer_filter_apply_skipped): the reopen snapshot can come before the original refills the rows. While our filter has not
    // changed the page yet, the page still holds the original rows: take them again here.
    if(page && !state.page_filtered){snapshot(dialog);log_event("officer_filter_resnap",static_cast<unsigned>(state.all.size()));}
    if(!page || state.all.empty()) {log_event("officer_filter_apply_skipped",page?1u:0u,static_cast<unsigned>(state.all.size()));return;}
    std::vector<Obj> before;selected_objects(page,before);
    state.terms=split_terms(state.keyword);
    std::vector<ksearch::Query> qs;for(const std::wstring &t:state.terms)qs.push_back(ksearch::prepare(t));
    GameList rows;list_init(rows);
    std::vector<Obj> shown;shown.reserve(state.all.size());
    // Selected officers stay on screen whatever the conditions say (search A, tick, search B keeps A ticked and decidable).
    // Relation modes: the base officer stays on screen too.
    state.bases.clear();
    if(state.rel)for(const std::wstring &t:state.terms)state.bases.push_back(find_base(t));
    extra_tabs::name_link_heads(state.bases);   // ui1214-3: the 연계 tab's columns follow the bases
    for(Obj p:state.all)if((matches(p,qs) || is_base(p) || std::find(before.begin(),before.end(),p)!=before.end()) &&
                           list_add(rows,p))shown.push_back(p);
    for(int i=0;i<count;++i)if(Obj pg=pointer(pages,static_cast<unsigned>(i)*8))fn<void(__fastcall *)(Obj,GameList *)>(GA(GA_7E61A0))(pg,&rows);
    list_free(rows);
    GameList keep;list_init(keep);unsigned kept=0;
    for(Obj p:before)if(std::find(shown.begin(),shown.end(),p)!=shown.end() && list_add(keep,p))++kept;
    // ui1214-6 (사진1: 출진 연계 머리글에 조조·하후연이 거듭 나옴): the base 2F0A80 (2F0840 + vt+0x248), not vt+0x200: the sortie's
    // 7E8F30 also puts every given officer not ticked before into a free unit slot (27D6BA0 × 9), and the refill above cleared the ticks
    fn<void(__fastcall *)(Obj,GameList *)>(GA(GA_2F0A80))(dialog,&keep);
    list_free(keep);
    Obj config=pointer(dialog,0x1A8);
    if(config && extra_tabs::greyed_owner==dialog && !extra_tabs::greyed.empty()) {   // greyed rows as 2C2BA0 gave them (copied then)
        GameList grey;list_init(grey);
        for(Obj p:extra_tabs::greyed)list_add(grey,p);
        Link *first=list_first(grey);Obj none=nullptr;
        fn<void(__fastcall *)(Obj,Link **,Obj *)>(GA(GA_2EF250))(list,&first,&none);   // 2EF250 maps objects to indices
        list_free(grey);
    }
    state.shown=static_cast<unsigned>(shown.size());state.page_filtered=true;
    log_event("officer_filter_applied",state.shown,static_cast<unsigned>(state.all.size()),
              (kept<<16)|(static_cast<unsigned>(before.size())&0xFFFF));
}

// ---- panel ----
static void clicked(void *,void *ctx) {   // input path: only remember it, the frame acts
    const int node=static_cast<int>(reinterpret_cast<intptr_t>(ctx));
    LONG bit=node==NStatPick?PStatPick:node==NStatValue?PStatValue:node==NInnerPick || node==NInnerValue?PInner:node==NClear?PClear:
             node==NPickOk?PPickOk:node==NPickBack?PPickBack:0;
    if(node>=NLink && node<=NHate)bit=PRel0<<(node-NLink);
    if(node>=NStatItem0 && node<NStatItem0+kStatItems)bit=PItem0<<(node-NStatItem0);
    if(node>=NInnerItem0 && node<NInnerItem0+kInnerItems)bit=PInnerItem0<<(node-NInnerItem0);
    if(node>=NStage0 && node<NStage0+kStages)bit=PStage0<<(node-NStage0);
    if(bit)InterlockedOr(&pending,bit);
    if(node>=NRecent0 && node<NRecent0+kRecent)InterlockedOr(&pending_recent,1L<<(node-NRecent0));
    InterlockedIncrement(&field::diag_clicks);
}
// Room for the panel: the dialog moves left only as far as the panel would leave the 1920 screen (again at every open: a cached
// dialog may be placed back by the original).
static void make_room(Obj dialog) {
    int x=0,y=0;layout_client::ui_position(dialog,&x,&y);
    const int over=x+1546+kPanelW+8-1920;
    if(over>0 && layout_client::ui_move(dialog,x-over,y)==0)state.moved+=over;
    log_event("officer_filter_position",static_cast<unsigned>(x),static_cast<unsigned>(y),static_cast<unsigned>(state.moved));
}
static void snapshot(Obj dialog) {   // rows the original put on the current page (every page starts from the same list)
    state.all.clear();state.page_filtered=false;
    if(Obj page=current_page(pointer(dialog,0x180))) {
        GameList rows;list_init(rows);
        fn<void(__fastcall *)(Obj,GameList *)>(GA(GA_4C8680))(page,&rows);
        for(Link *l=list_first(rows);l;l=l->next)if(state.all.size()<6000)state.all.push_back(l->value);
        list_free(rows);
    }
    state.shown=static_cast<unsigned>(state.all.size());
}
static void reset_conditions() {
    field::request(-1);field::clear();
    state.keyword.clear();state.stat=state.stat_value=state.rel=0;state.stat_below=false;state.terms.clear();state.bases.clear();extra_tabs::name_link_heads(state.bases);
    state.inner=-1;state.inner_value=0;
}
// v18.3.3: the pane each kept pick dialog got at its last open (forgotten in the Layout ledger at the next open)
struct PaneOf {Obj dialog,pane;};constexpr unsigned kPaneOf=8;static PaneOf panes_of[kPaneOf];static unsigned next_pane_of;
static void build(Obj dialog) {
    const Obj older=prior_window.pane,before=state.dialog==dialog?state.pane:nullptr;
    if(state.pane && state.dialog!=dialog)prior_window=std::move(state);
    else if(prior_window.dialog==dialog)prior_window=State{};   // built anew at that address: its old panel is gone
    state=State{};state.dialog=dialog;InterlockedExchange(&pending,0);InterlockedExchange(&pending_recent,0);
    extra_tabs::back_dialog=nullptr;extra_tabs::back_tab=extra_tabs::landed_tab=-1;
    field::request(-1);field::clear();
    Obj table=dialog+0x130;
    snapshot(dialog);
    unsigned why=0,made=0;
    layout_client::UiScope scope(kOwner);
    if(!scope.ok)why=1;
    else if(fn<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(table,kAnchor))why=2;   // anchor already bound
    else {
        // v18.3.3 (user report: 「시간이 조금만 지나면 … 비활성화」, the Layout ledger full of officer_filter entries): the dialog is
        // kept (45D850) and every open reloads it, so the pane of the last open stays its child and stays in the 256-entry ledger with
        // its ~50 controls. Before loading this open's pane, the last one is forgotten (not destroyed: the dialog still owns it).
        // v18.3.5 (user report: the game makes a new list window at every open, so the same-window lookup found nothing and 8 closed
        // windows x 36 entries filled the ledger again): forget every entry of this owner; only one list window is open at a time.
        // hireadv1218-14: but the window before this one may be shown again (대상무장 behind 실행무장), so its panel stays.
        {int gone=0;
         if(!prior_window.pane)gone=layout_client::ui_forget(nullptr);
         else for(Obj p:{older,before})if(p && p!=prior_window.pane)gone+=(std::max)(0,layout_client::ui_forget(p));
         log_event("officer_filter_forget",static_cast<unsigned>(gone<0?0:gone));}
        for(PaneOf &o:panes_of)o=PaneOf{};
        Obj pane=static_cast<Obj>(layout_client::ui_sublayout(dialog,kPanelName,0,0));
        if(pane) {   // remember it whatever happens below (4/5 keep it tracked and hidden too)
            PaneOf *slot=nullptr;
            for(PaneOf &o:panes_of)if(o.dialog==dialog){slot=&o;break;}
            if(!slot)for(PaneOf &o:panes_of)if(!o.dialog){slot=&o;break;}
            if(!slot){slot=&panes_of[next_pane_of];next_pane_of=(next_pane_of+1)%kPaneOf;}
            slot->dialog=dialog;slot->pane=pane;
        }
        if(!pane)why=3;
        else if(dword(pane+0x130,0x10)!=static_cast<unsigned>(kPanelNodes))why=4;   // name fell back to another layout: not ours
        else if(layout_client::ui_attach(dialog,kAnchor,pane)<0)why=5;
        // 4/5: 870470 already registered the unattached pane with the dialog; it stays hidden and goes with the dialog (Layout keeps
        // failed loads the same way, svc_load_sublayout). Destroying it here would leave the dialog a freed child (local438).
        if(pane && (why==4 || why==5))layout_client::ui_show(pane,0);
        else if(!why) {
            state.pane=pane;
            // {node, style, kind}: 3 = standard button (hanyou_defo). local453 used the small radios 21/22/23 (kind 1) for the four
            // relation buttons: on this copied Preset record they drew as bare faded text (user local456), so all are standard again
            // and the chosen one is marked in its text.
            // node 51 (the old 「× 지우기」) stays empty: 「조건 지우기」 clears the word
            static const int buttons[][3]={{NStatPick,3,0},{NStatValue,3,0},{NInnerPick,3,0},{NInnerValue,3,0},
                {NLink,3,0},{NSworn,3,0},{NParent,3,0},{NHate,3,0},{NClear,3,0},{NPickOk,3,0},{NPickBack,3,0},
                {NStatItem0,3,0},{NStatItem0+1,3,0},{NStatItem0+2,3,0},{NStatItem0+3,3,0},{NStatItem0+4,3,0},{NStatItem0+5,3,0},
                {NInnerItem0,3,0},{NInnerItem0+1,3,0},{NInnerItem0+2,3,0},{NInnerItem0+3,3,0},{NInnerItem0+4,3,0},{NInnerItem0+5,3,0},
                {NInnerItem0+6,3,0},{NInnerItem0+7,3,0},
                {NStage0,3,0},{NStage0+1,3,0},{NStage0+2,3,0},{NStage0+3,3,0},{NStage0+4,3,0},{NStage0+5,3,0},
                {NRecent0,3,0},{NRecent0+1,3,0},{NRecent0+2,3,0},{NRecent0+3,3,0}};   // ui1214-2 recent words. ui1214-9 tried hanyou (style 2): local606
                // crashed in the original draw (AD0710) as soon as the first recent button showed (4 runs, 07:31~07:33); standard again
            for(const auto &d:buttons) {
                Obj b=static_cast<Obj>(layout_client::ui_button(pane,d[0],d[1],d[2]));
                if(!b)continue;
                state.button[d[0]]=b;++made;
                layout_client::ui_click(b,&clicked,reinterpret_cast<void *>(static_cast<intptr_t>(d[0])));
            }
            if(Obj b=state.button[NClear])layout_client::ui_text(b,L"조건 지우기");
            if(Obj b=state.button[NPickOk])layout_client::ui_text(b,L"결정");
            if(Obj b=state.button[NPickBack])layout_client::ui_text(b,L"뒤로");
            for(int r=RLink;r<=RHate;++r)if(Obj b=state.button[NLink+r-RLink])layout_client::ui_text(b,kRelText[r]);
            for(int i=0;i<kStatItems;++i)if(Obj b=state.button[NStatItem0+i])layout_client::ui_text(b,i?kStatText[i]:L"전체");
            // local471 (user 「무장찾기같은 네모칸 너무 유치」, mockup v8): no title plate and no status bar; the relation base line goes
            // to the top of the info text, which shows only in a relation mode
            state.texts=true;   // text records: no runtime label
            put_node(NSearchCap,L"검색창");   // local475 (ui1209-59): the caption on the copied delegate plate
            put_node(NRelCap,L"관계");put_node(NFieldHint,L"이름·개성·전법·정책·도시");
            drawn_field::clear(drawn_field::SOfficerList);drawn_field::fresh(dialog);
            set_menu(MNone);
            update_labels();
            if(made!=sizeof(buttons)/sizeof(buttons[0]))why=6;
            make_room(dialog);
            // local469 (user local467 「아예 입력자체가 안되잖아.. 선택도 안되고」): the window procedure was subscribed only after a
            // native panel button click reached clicked(); with no click (local467 log: no officer_filter_field at all) the drawn
            // fields' own presses and the officer_filter_input diagnostics never ran either. Subscribe as soon as the panel exists.
            // local470 (user 「검색입력받는거 … 클릭해야 활성화 되는거 거북해」): the name field takes the focus when the list opens.
            if(field::ready())field::request(field::Keyword);
        }
    }
    log_event("officer_filter_built",why,static_cast<unsigned>(state.all.size()),
              (state.pane?dword(state.pane,0x40)&0xFF:0u)|((static_cast<unsigned>(reinterpret_cast<uintptr_t>(pointer(dialog,0))-
              reinterpret_cast<uintptr_t>(image))&0xFFFFFF)<<8));
    if(why==6)log_event("officer_filter_controls",made);
    if(!state.pane)state.dialog=nullptr;
}
// local484 (user 「아직도 초상화가 좌측에 뜨는데? … 코드를 찾든말든 이거좀 해결해줘 마우스오버했을때 네모난 사진 우측에 뜨게」): the hover
// portrait is not part of the row. Every cmn_btn_list_set row creator (6C5390 and 30 others, xref 013B08F0) hides the row's face
// nodes 0x25/0x27, so the local475 row-layout move (FACE_ROW_KTID) could not show. The portrait is a face window of its own: 852A20
// (virtual, no direct callers) loads the sublayout cmn_face_type_<n> through 86E920 at the x, y its caller gives, keeps the type at
// +0x190 (4 = cmn_face_type_04) and +0x178 = *(+0x138)+8. It is found here by that fingerprint among the pointers of the dialog, its
// list (+0x180) and the current page.
// local485 (user 「너무 오른쪽으로 가있다 … 무장이 위에있으면 아래 있으면 위에 중간에 있으면 아래」「오프셋이 너무 과도해 이름 근처 위아래에서
// 보여져야해」; local484 photo: +400 put it over 통솔 and the header tabs cut its top): absolute place, list coordinates. local484 log
// officer_filter_face (where 0x1140 = list +0x140): the original puts the face at x -189, y = -61 + 48 * row (row pitch 48); the face is
// about 106 tall and its top 69 above the row top (photo 39 at scale 0.667). Now x = kFaceX (left edge on the 무장 name column) and y
// one row below the hovered row (gap 4), or above it when below would pass the list bottom (rows 10..). The game places it again at
// each hover (y changes; x stays where we put it), so any position other than the one we set is the game's and is placed again. Our
// offsets (+121 / -41) are not multiples of 48, so a hover never writes exactly our last y.
// local488 (user 「현재 마우스 오버레이된 무장을 가려버리면 어떡해」; photo 40: with +121 the face top sat 10 px below the hovered row's
// top and covered its name): the face is 147 tall (photo 40: 98 px at 0.667) and the row top is the game's y + 106, so below = row top +
// 48 + 2 = y + 154, above = row top - 147 - 6 = y - 47; below while it ends inside the list (bottom 645: rows 0..8), else above.
// local489 (user 「조금만 더 우측으로 … 아래에 있는 무장들 이름도 안가릴정도로 … 세력정도 위치의 유비를 가리는정도」; photo 43: face left 30 px,
// the 세력 column starts at 95 px, 0.667 scale): x = -4 + 98 = 94, the face over the second column, the name column stays clear.
enum : int {kFaceX=94,kFaceBelow=154,kFaceAbove=-47,kFaceListBottom=645,kFaceH=147};
static unsigned face_image_size;   // SizeOfImage, read once (frame thread)
static bool face_like(Obj q) {
    if(!face_image_size)face_image_size=ga::image_size_of(reinterpret_cast<const unsigned char *>(image));
    const unsigned size=face_image_size;
    __try {
        if(!q || (reinterpret_cast<uintptr_t>(q)&7))return false;
        Obj vt=pointer(q,0);if(vt<image || vt>=image+size)return false;
        if(dword(q,0x190)!=4)return false;
        Obj t=pointer(q,0x138);return t && pointer(q,0x178)==pointer(t,8);
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
// local490 (user 「렉 조사해」): the cost ledger (data/performance function_cost_Convenience_*.csv) shows one officer_filter::frame of
// about 200 ms at the first list open of every session since local484 (16:59 190 ms, 17:33 199 ms, 17:48 214 ms, 17:49 200 ms,
// 18:00 200 ms; up to 2 ms before). That was this scan: it followed hundreds of pointer-sized words of the dialog, the list and the
// page, and wrong ones raised access violations caught by __try (exception dispatch, the diagnostic build's handler included). Every
// local484~489 log found the face at list +0x140 (officer_filter_face where 0x1140), so only that word is read now.
enum : unsigned {kFaceSlot=0x140};
static Obj find_face(Obj dialog,unsigned *where) {
    Obj list=pointer(dialog,0x180);if(!list)return nullptr;
    Obj q=pointer(list,kFaceSlot);
    if(q && face_like(q)){*where=(1u<<12)|kFaceSlot;return q;}
    return nullptr;
}
#ifndef NO_RUNTIME_LOG
// local491 diagnostics (user 「진형 연계 뭐이렇게 탭바꾸면 네모 초상화가 뒤로밀리는 버그」; photo: in the 진형 tab the rows cover the face,
// in 기본 they do not). The face is made on a hover by 305E60 (list +0x140, 84D140, vt+0x188 = 852A20) and the UI manager appends a
// registered window at the tail of its layer (869120 -> 18D50 tail), so the order may come from layers (+0x14), from registration or
// from the parent tree. One line per (face, page) pair: layers, registration (870ED0) and the face's parent.
static Obj face_diag_face,face_diag_page;
static unsigned face_reg(Obj w){__try{return w && fn<int(__fastcall *)(Obj)>(GA(GA_870ED0))(w)?1u:0u;}__except(EXCEPTION_EXECUTE_HANDLER){return 2u;}}
static unsigned face_layer(Obj w){__try{return w?dword(w,0x14)&0xFFu:0xFFu;}__except(EXCEPTION_EXECUTE_HANDLER){return 0xFEu;}}
// local494 (지휘 세션 조언: render nodes are appended to their scene's list in creation order, AD3900 -> AD4CB0, node +0xD8 = owner,
// +0x10E = number in the owner's list): owner and number of the scene nodes behind a window's +0x90 and +0xA0. Low 32 bits of the
// owner, number in the high 16 bits of each value.
static unsigned node_key(Obj w,unsigned field) {
    __try {
        Obj n=w?pointer(w,field):nullptr;if(!n)return 0;
        const unsigned owner=static_cast<unsigned>(reinterpret_cast<uintptr_t>(pointer(n,0xD8)))&((1u<<16)-1u);
        return owner|(static_cast<unsigned>(word(n,0x10E))<<16);
    }__except(EXCEPTION_EXECUTE_HANDLER){return ~0u;}
}
static void face_diag(Obj dialog) {
    Obj list=pointer(dialog,0x180),page=current_page(list),face=state.face;
    if(face==face_diag_face && page==face_diag_page)return;
    face_diag_face=face;face_diag_page=page;
    Obj up=face?pointer(face,8):nullptr;
    const unsigned rel=up==list?1u:up==page?2u:up==dialog?3u:up?4u:0u;
    log_event("officer_filter_face_z",face_layer(face)|(face_layer(page)<<8)|(face_layer(list)<<16)|(face_layer(dialog)<<24),
        face_reg(face)|(face_reg(page)<<2)|(face_reg(list)<<4)|(face_reg(dialog)<<6)|(rel<<8)|(dword(list,0x208)<<12),
        page?static_cast<unsigned>(reinterpret_cast<uintptr_t>(pointer(page,0))-reinterpret_cast<uintptr_t>(image)):0u);
    // local493 (local492 renewal did not help: draw order is neither registration nor creation): who holds each page and the face,
    // and their scene roots (+0x90 own root, +0xA0 control root), for page 0 (drawn under the face) and the current page (over it).
    {Obj pages=nullptr;int n=0;current_page(list,&pages,&n);Obj p0=pages && n>0?pointer(pages,0):nullptr;
     auto who=[&](Obj w)->unsigned{Obj u=w?pointer(w,8):nullptr;return u==list?1u:u==dialog?2u:u==page?3u:u==p0?4u:u?5u:0u;};
     log_event("officer_filter_face_tree",who(face)|(who(p0)<<4)|(who(page)<<8)|((face && pointer(face,0x90)==(page?pointer(page,0x90):nullptr))?(1u<<12):0u),
        static_cast<unsigned>(reinterpret_cast<uintptr_t>(face?pointer(face,0x90):nullptr)),static_cast<unsigned>(reinterpret_cast<uintptr_t>(page?pointer(page,0x90):nullptr)));
     log_event("officer_filter_face_root",static_cast<unsigned>(reinterpret_cast<uintptr_t>(p0?pointer(p0,0x90):nullptr)),
        static_cast<unsigned>(reinterpret_cast<uintptr_t>(list?pointer(list,0x90):nullptr)),static_cast<unsigned>(reinterpret_cast<uintptr_t>(dialog?pointer(dialog,0x90):nullptr)));}
    {Obj pages=nullptr;int n=0;current_page(list,&pages,&n);Obj p0=pages && n>0?pointer(pages,0):nullptr;
     log_event("officer_filter_face_node90",node_key(face,0x90),node_key(p0,0x90),node_key(page,0x90));
     log_event("officer_filter_face_nodeA0",node_key(face,0xA0),node_key(p0,0xA0),node_key(page,0xA0));}
    if(up && rel==4)log_event("officer_filter_face_up",static_cast<unsigned>(reinterpret_cast<uintptr_t>(pointer(up,0))-reinterpret_cast<uintptr_t>(image)),face_layer(up),face_reg(up));
}
#endif
// local496 (user ui1209-98 「탭바꾸면 네모 초상화가 뒤로밀리는 버그」, 「초상화도 탭바꾸는 내용 이후에 다시 그리면 되잖아」; local495 trial,
// one method per tab, user 「전법2부터 보이더라 나머진 안보였어」 + log officer_filter_trial 0x144 / 0x155): a tab change (2DE3F0) runs
// vt+0x40 on every page and vt+0x38 on the shown one, so the shown page is registered with the UI manager again after the face and is
// drawn over it. Remaking the face in the switch frame (연계) or at the first hover (전법1) did not help; the same pair on the face,
// vt+0x40 (8638B0: 86B600 out of the manager + table off) then vt+0x38 (863680: 869210 back in + table on), at the first hover after
// the tab change (전법2) did; the later tabs showed it too (a remake one frame after the switch there, or the pair lasting, cannot be told
// apart). The pair is kept (no object is destroyed) and runs again after every page change, so it does not depend on lasting. It runs for
// every list tab and every list dialog this hook sees (user 「탭이 사실 엄청 많아 … 다 빠짐없이 적용해야해」), once per page change,
// when the game places the face for a hover (the tab's rows exist by then).
static Obj raise_page;
static bool raise_pending;
static int face_reactivate(Obj face) {
    __try {
        reinterpret_cast<void(__fastcall *)(Obj)>(pointer(pointer(face,0),0x40))(face);
        reinterpret_cast<void(__fastcall *)(Obj)>(pointer(pointer(face,0),0x38))(face);
    }__except(EXCEPTION_EXECUTE_HANDLER){return 3;}
    return 1;
}
static void face_raise(Obj dialog) {
    Obj list=pointer(dialog,0x180);if(!list)return;
    Obj page=current_page(list);if(!page)return;
    if(page!=raise_page){raise_page=page;raise_pending=true;return;}
    Obj face=pointer(list,kFaceSlot);
    if(!raise_pending || !face || !face_like(face))return;
    int x=0,y=0;if(layout_client::ui_position(face,&x,&y)<0 || (!x && !y))return;
    if(face==state.face && x==state.face_set_x && y==state.face_set_y)return;   // still where we put it: no hover yet
    raise_pending=false;
    const int r=face_reactivate(face);
#ifndef NO_RUNTIME_LOG
    static volatile LONG lines;
    if(InterlockedIncrement(&lines)<=200)log_event("officer_filter_face_raise",dword(list,0x208),static_cast<unsigned>(r));
#else
    (void)r;
#endif
}
static void move_face(Obj dialog) {   // inside a UiScope, every frame of an open person list
    if(state.face && !face_like(state.face))state.face=nullptr;
    unsigned where=0;
    if(!state.face && state.face_scans<600){++state.face_scans;state.face=find_face(dialog,&where);state.face_set_x=state.face_set_y=0x7FFFFFFF;}
    if(!state.face) {
        if(state.face_scans==600 && !state.face_logged){state.face_logged=true;log_event("officer_filter_face",~0u,0u,state.face_scans);}
        return;
    }
    int x=0,y=0;if(layout_client::ui_position(state.face,&x,&y)<0)return;
    if(!state.face_logged){state.face_logged=true;
        log_event("officer_filter_face",where,(static_cast<unsigned>(x)&0xFFFF)|(static_cast<unsigned>(y)<<16),state.face_scans);}
#ifndef NO_RUNTIME_LOG
    face_diag(dialog);
#endif
    if((x==state.face_set_x && y==state.face_set_y) || (!x && !y))return;   // ours, or not placed yet
    const int game_y=y;   // the game's y for the hovered row (x may still be ours: the game sets only y on a hover)
    const int ty=game_y+kFaceBelow+kFaceH>kFaceListBottom?game_y+kFaceAbove:game_y+kFaceBelow;
    if(layout_client::ui_move(state.face,kFaceX,ty)==0){state.face_set_x=kFaceX;state.face_set_y=ty;}
}
static void frame_work(Obj dialog) {
    ++state.frames;
    LONG bits=InterlockedExchange(&pending,0);
    const LONG recent_bits=InterlockedExchange(&pending_recent,0);
    std::wstring recent_pick;bool recent_hit=false;int recent_index=-1;   // resolved now: a focus-loss note below may reorder the list
    for(int i=0;i<kRecent && !recent_hit;++i)if(recent_bits&(1L<<i) && i<static_cast<int>(recent::words.size()))
        {recent_pick=recent::words[static_cast<size_t>(i)];recent_hit=true;recent_index=i;}
    layout_client::UiScope scope(kOwner);
    if(!scope.ok)return;
    // A select dialog is prepared once and kept (45D850, ui_native 「무장 선택창」): opened again, the original refills the rows without
    // the init slot. A gap in frames or a hidden -> shown change starts over: fresh snapshot, conditions cleared, room made again.
    const unsigned long long now=GetTickCount64();
    const bool visible=(dword(dialog,0x40)&1)!=0;
    if(state.frames>1 && visible && (!state.last_visible || now-state.last_tick>400) && now>calc::guard_until) {
        snapshot(dialog);reset_conditions();set_menu(MNone);bits=0;state.revision=-1;
        state.face=nullptr;state.face_scans=0;state.face_logged=false;raise_page=nullptr;raise_pending=false;
        make_room(dialog);update_labels();drawn_field::fresh(dialog);
        log_event("officer_filter_reopen",static_cast<unsigned>(state.all.size()),static_cast<unsigned>(now-state.last_tick));
        if(field::ready())field::request(field::Keyword);   // local469: no native click needed; local470: typing goes to the name field
    }
    state.last_tick=now;state.last_visible=visible;state.last_open=(dword(dialog,0x40)&0x20)!=0;
    if(visible)InterlockedExchange64(&field::alive_until,static_cast<LONG64>(now+500));
    else if(InterlockedCompareExchange(&field::target,0,0))field::request(-1);
    layout_client::ui_follow(state.pane,dialog);   // the attached pane has no open animation of its own (ui_button_guide 2.4 step 8)
    // local490 (user 「무장창 계속 껐다 켰다 하니까 이렇게 안밀리고 중앙에 생기기도하네」; log: reopen gaps 438..813 ms, make_room ran only in
    // build and in the reopen branch (gap > 400 ms), so a quick toggle left the dialog where the original put it): every visible frame
    // the dialog moves left when the panel would leave the 1920 screen (a position read; a move and its log only when needed).
    if(visible) {int x=0,y=0;if(layout_client::ui_position(dialog,&x,&y)==0 && x+1546+kPanelW+8>1920)make_room(dialog);}
    measure_fields(visible);
    if(visible)face_raise(dialog);   // before move_face: it sees the game's own place for the hover
    if(visible)move_face(dialog);
    if(state.frames==1 || state.frames==30) {
        int x=0,y=0;layout_client::ui_position(dialog,&x,&y);
        log_event("officer_filter_frame",state.frames,(static_cast<unsigned>(x)&0xFFFF)|(static_cast<unsigned>(y)<<16),
                  (dword(state.pane,0x40)&0xFF)|(dword(state.pane,0x30)<<8));
#ifndef NO_RUNTIME_LOG
        // report1220-8 (user 2026-12-20 「검색창이 저렇게 선택불가능할때가 있더라」): army = drawn_field::state_of, value = 1 the game window is
        // bound (needs the Present hook) | 2 the field takes input, hex = screens drawn while a field was up
        const unsigned field_state=drawn_field::state_of(drawn_field::SOfficerList,dialog);
        const unsigned input_state=(unified_overlay::bound_window()?1u:0u)|(field::ready()?2u:0u);
        log_event("officer_filter_field_state",field_state,input_state,
                  static_cast<unsigned>(InterlockedCompareExchange(&drawn_field::presents,0,0)));
#endif
    }
    bool changed=false,labels=bits!=0;
    // typed text (window thread) -> keyword / number, live filter
    const LONG rev=InterlockedCompareExchange(&field::revision,0,0);
    const int focus=static_cast<int>(InterlockedCompareExchange(&field::target,0,0));
    if(rev!=state.revision || focus!=state.focus) {
        std::wstring key,number;
        AcquireSRWLockShared(&field::lock);key=field::text[field::Keyword];number=field::text[field::Number];ReleaseSRWLockShared(&field::lock);
        const int value=number.empty()?0:_wtoi(number.c_str());
        if(key!=state.keyword) {state.keyword=key;changed=true;}
        if(value!=state.stat_value) {state.stat_value=value;changed=changed || state.stat>0;}
        // ui1214-2: typing ended (Enter, a click elsewhere, focus loss) -> the word joins the recent list
        if(state.focus==field::Keyword && focus!=field::Keyword && !key.empty()){recent::note(key);update_info();}
        if(focus!=state.focus)log_event("officer_filter_field",static_cast<unsigned>(focus)|(field::last_bind<<8),static_cast<unsigned>(key.size()),
                                        static_cast<unsigned>(number.size()));
        state.revision=rev;state.focus=focus;
        update_field();
    }
    if(recent_hit) {   // ui1214-2: search it again
        const std::wstring w=recent_pick;
        AcquireSRWLockExclusive(&field::lock);field::text[field::Keyword]=w;field::comp.clear();ReleaseSRWLockExclusive(&field::lock);
        InterlockedIncrement(&field::revision);
        if(InterlockedCompareExchange(&field::target,0,0))field::request(-1);
        if(w!=state.keyword){state.keyword=w;changed=true;}
        recent::note(w);update_field();labels=true;
        log_event("officer_filter_recent",static_cast<unsigned>(recent_index),static_cast<unsigned>(w.size()));
    }
    int want_tab=0;   // ui1214-3: the tab a press asks for (연계 / 개인 / 내면 message id)
    bool rel_off=false;   // ui1214-8: a relation turned off goes back to the tab it left
    if(bits) {
        const int was_open=state.menu;
        if(bits&PStatValue) {
            if(field::ready())field::request(field::Number);
            else log_event("officer_filter_field_unbound",static_cast<unsigned>(field::Number),field::last_bind);
            if(bits&PStatValue) {   // local470: the pad under the 「N 이상」 field
                static int r[kPanelNodes*5];int at[4]={};
                if(state.pane && layout_client::ui_node_rects(state.pane,r,kPanelNodes)>=kPanelNodes) {
                    const int *v=r+NStatValue*5;
                    if(v[2]>20 && v[3]>20 && v[0]>=0 && v[1]>=0 && v[0]+v[2]<=1920 && v[1]+v[3]<=1080){at[0]=v[0];at[1]=v[1];at[2]=v[2];at[3]=v[3];}
                }
                calc::open(state.stat_value,at);
            }
        }
        const LONG picks=bits&(PStatPick|PInner);
        if(picks) {   // a pick opens its dropdown / the picker; the same pick again closes it
            const int m=bits&PStatPick?MStat:MInner;
            set_menu(was_open==m?MNone:m);
            if(m==MInner)want_tab=extra_tabs::kMsgInner;
        }
        for(int i=0;i<kStatItems;++i)if(bits&(PItem0<<i)) {state.stat=i;changed=true;}
        // picker: an item or a 단계 only marks the choice (design v2 「바로 선택하게하지말고」); 결정 applies it, 뒤로 drops it
        bool inside=false;
        for(int i=0;i<kInnerItems;++i)if(bits&(PInnerItem0<<i)) {
            const int item=i==7?-1:i;if(item!=state.pick_item){state.pick_item=item;state.pick_value=0;}inside=true;}
        for(int i=0;i<kStages;++i)if(bits&(PStage0<<i)) {
            const bool goods=state.pick_item>=0 && kInnerSlot[state.pick_item]<0;state.pick_value=i==(goods?3:5)?0:i+1;inside=true;}
        if(bits&PPickOk && was_open==MInner) {
            state.inner=state.pick_item;state.inner_value=state.pick_item<0?0:state.pick_value;changed=true;
            log_event("officer_filter_inner",static_cast<unsigned>(state.inner+1),static_cast<unsigned>(state.inner_value));
        }
        if(inside)update_picker();
        else if(was_open && !picks)set_menu(MNone);   // 결정 / 뒤로 / an item of 능력 / any other control closes it
        if(bits&PStatGe) {state.stat_below=!state.stat_below;changed=state.stat>0 && state.stat_value>0;}
        for(int r=RLink;r<=RHate;++r)if(bits&(PRel0<<(r-RLink))) {   // again = off; with no name yet the field takes the focus
            state.rel=state.rel==r?RNone:r;changed=!state.keyword.empty() || changed;
            if(state.rel)want_tab=r==RLink?extra_tabs::kMsgLink:extra_tabs::kMsgPersonal;else rel_off=true;
            if(state.rel && state.keyword.empty() && field::ready())field::request(field::Keyword);
        }
        if(bits&PClear) {rel_off=state.rel!=0;changed=filtering() || state.rel;reset_conditions();set_menu(MNone);}
    }
    if(changed)apply();
    if(changed || labels)update_labels();
    if(changed)extra_tabs::refresh_heads(dialog);   // ui1214-8: 연계 headers follow the bases while that tab is open
    if(want_tab)extra_tabs::show(dialog,want_tab,want_tab!=extra_tabs::kMsgInner);   // after apply: filtered rows, fresh headers
    else if(rel_off)extra_tabs::go_back(dialog);
}

// ---- hooks ----
static Obj __fastcall lookup(Obj table,Obj out,int node) { COST_SCOPE("officer_filter::lookup");   // only CALL 2C37B1
    Obj result=next_pick(next_lookup,GA(GA_92F440))(table,out,node);
    Obj dialog=table-0x130;
    if(mod_features.officer_filter && node==0x20 && person_list(dialog) &&
       dword(table,0x10)==static_cast<unsigned>(kListNodes))
        build(dialog);
    return result;
}
// ui1214-3/7: before 2C2BA0 builds the tab bar (its +0x9C block reads config +8) and the list (extra_tabs). CALL 2C2CA2 =
// 931DA0(dlg+0x130, 0xE, 0), the last node of the six it resets after the config copy (253CE0 at 2C2C13). ui1214-3 used CALL 2C3214
// (after the bar): the list got the tabs, the bar did not (사진3·4).
static void __fastcall tabs_prepare(Obj table,int node,int on) { COST_SCOPE("officer_filter::tabs_prepare");   // only CALL 2C2CA2
    Obj dialog=table-0x130;
    if(mod_features.officer_filter && node==0xE && person_list(dialog)) {
        extra_tabs::capture_greyed(dialog);
        unsigned why=9,added=0;
        why=extra_tabs::guarded_extend(dialog,&added);
        static unsigned logged;   // once a reason
        if(why<32 && !(logged&(1u<<why))) {logged|=1u<<why;
            log_event("officer_filter_tabs",why,added,(static_cast<unsigned>(reinterpret_cast<uintptr_t>(pointer(dialog,0))-reinterpret_cast<uintptr_t>(image)))&0xFFFFFF);}
    }
    next_pick(next_tabs,GA(GA_931DA0))(table,node,on);
}
// The window before the newest is open again and the newest is closed (or stopped): its panel takes over. `dialog` is in its own frame, so
// it is alive, and an equal address means the same window (a new one there would have gone through build).
static void take_back(Obj dialog) {
    if(!prior_window.pane || prior_window.dialog!=dialog || (dword(dialog,0x40)&0x21)!=0x21)return;
    if(state.pane && state.last_open && GetTickCount64()-state.last_tick<=250)return;
    std::swap(state,prior_window);
    if(extra_tabs::kept_greyed_owner==dialog){extra_tabs::greyed.swap(extra_tabs::kept_greyed);std::swap(extra_tabs::greyed_owner,extra_tabs::kept_greyed_owner);}
    extra_tabs::back_dialog=nullptr;extra_tabs::back_tab=extra_tabs::landed_tab=-1;
    InterlockedExchange(&pending,0);InterlockedExchange(&pending_recent,0);
    state.last_visible=false;state.frames=(std::max)(state.frames,2u);   // frame_work starts it over as a reopened window
    log_event("officer_filter_back",static_cast<unsigned>(state.all.size()),prior_window.pane?1u:0u);
}
static void __fastcall frame(Obj dialog) { COST_SCOPE("officer_filter::frame");   // only CALL 2FD856 (all select dialogs)
    next_pick(next_frame,GA(GA_87ABC0))(dialog);
    if(dialog!=state.dialog && dialog==prior_window.dialog && person_list(dialog))take_back(dialog);
    if(state.dialog && dialog==state.dialog && state.pane && person_list(dialog))frame_work(dialog);
}
static bool guards_match() {
    static const unsigned char before_init[]={0x41,0xB8,0x20,0x00,0x00,0x00,0x48,0x8D,0x54,0x24,0x70,0x49,0x8B,0xCD};   // mov r8d,20h; lea rdx,[rsp+70h]; mov rcx,r13
    static const unsigned char before_tabs[]={0x45,0x33,0xC0,0x41,0x8D,0x50,0x0E,0x49,0x8B,0xCD};   // xor r8d,r8d; lea edx,[r8+0Eh]; mov rcx,r13
    static const unsigned char before_frame[]={0x48,0x89,0x9C,0x24,0xB8,0x00,0x00,0x00,0x48,0x8B,0xD9};                 // mov [rsp+0B8h],rbx; mov rbx,rcx
    return !ga::mcmp_at(image,kInitCall-sizeof(before_init),before_init,sizeof(before_init)) &&
           !ga::mcmp_at(image,kFrameCall-sizeof(before_frame),before_frame,sizeof(before_frame)) &&
           !ga::mcmp_at(image,kTabsCall-sizeof(before_tabs),before_tabs,sizeof(before_tabs));
}
static bool install() {
    if(!guards_match()) {log_event("officer_filter_guard_rejected");return false;}
    layout_client::Transaction tx;
    if(!layout_client::call(kInitCall,reinterpret_cast<void *>(&lookup),reinterpret_cast<void **>(&next_lookup)) ||
       !layout_client::call(kFrameCall,reinterpret_cast<void *>(&frame),reinterpret_cast<void **>(&next_frame)) ||
       !layout_client::call(kTabsCall,reinterpret_cast<void *>(&tabs_prepare),reinterpret_cast<void **>(&next_tabs))) {
        log_event("officer_filter_register_rejected");return false;
    }
    tx.done=true;log_event("officer_filter_installed");return true;
}
}
namespace officer_filter {
// UI thread (inside a UiScope): the two fields' rectangles from the panel's nodes (38 field, 41 number) for the window procedure
static void measure_fields(bool on) {
    int fr[4]={},vr[4]={},gr[4]={};
    if(on && state.pane) {
        static int r[kPanelNodes*5];
        if(layout_client::ui_node_rects(state.pane,r,kPanelNodes)>=kPanelNodes) {
            const int *f=r+NField*5,*v=r+NStatValue*5,*g=r+NStatGe*5;
            auto sane=[](const int *q){return q[2]>20 && q[3]>20 && q[0]>=0 && q[1]>=0 && q[0]+q[2]<=1920 && q[1]+q[3]<=1080;};
            if(sane(f))memcpy(fr,f,sizeof(fr));
            // local477: the 내면 picker covers the number field and 이상 / 이하 (their hidden rects would take the picker's presses)
            if(sane(v) && state.menu!=MInner)memcpy(vr,v,sizeof(vr));
            if(g[2]>20 && g[3]>20 && g[0]>=0 && g[1]>=0 && state.menu!=MInner)memcpy(gr,g,sizeof(gr));
        }
    }
    // local480: the drawn white field follows the list window itself (its visible bit, read at each present), not a frame timeout
    // local488: our panel and every window above it, by the original's shown test (871600); never published while not shown
    if(fr[2]>0 && drawn_field::shown(state.pane))drawn_field::publish(drawn_field::SOfficerList,fr,state.field_shown,L"이름·개성·전법·정책·도시",state.field_focus,state.pane,state.dialog);
    else drawn_field::clear(drawn_field::SOfficerList);
    AcquireSRWLockExclusive(&field_rects::lock);memcpy(field_rects::field,fr,sizeof(fr));memcpy(field_rects::value,vr,sizeof(vr));memcpy(field_rects::ge,gr,sizeof(gr));ReleaseSRWLockExclusive(&field_rects::lock);
}
}

// ---- [diagnostics] native_panel_test: step 2 test window (docs/NATIVE_PANELS.md 4) ----
// Map screen, Ctrl+Shift+F11: a top-level 820x600 window from ScreenLayout data under the registered, never loaded name
// 06_07_03_item_en (KTID 52337EC8, tools/build_native_panels.py): the list frame 000_cmn_base_dialog_00 stretched to 820x600, two tab
// radios (skins tab_l/tab_r), a text label and two standard buttons. It checks that a second new name loads and that the 9-slice
// frame stretches. It borrows the officer_filter UI owner (a Layout scope needs an installed hook owner), so it opens only while
// [officer_ui] officer_filter is on. Off: nothing is polled, nothing is made. Logs: panel_test_open(why, pane +0x40, reused),
// panel_test_position(x, y), panel_test_click(node).
namespace panel_test {
static const char kName[]="06_07_03_item_en";   // KTID 52337EC8
enum : int {kNodes=43,NTitle=37,NTab1=38,NTab2=39,NBody=40,NOk=41,NClose=42,kW=820,kH=600};
enum : LONG {PTab1=1,PTab2=2,POk=4,PClose=8};
static Obj pane,body,tab[2];
static int tab_now,ok_count;
static bool key_was_down;
static volatile LONG pending;
static void clicked(void *,void *ctx) {   // input path: remember only, the map tick acts
    const LONG node=static_cast<LONG>(reinterpret_cast<intptr_t>(ctx));
    log_event("panel_test_click",static_cast<unsigned>(node));
    InterlockedOr(&pending,node==NTab1?PTab1:node==NTab2?PTab2:node==NOk?POk:node==NClose?PClose:0);
}
static void update() {
    wchar_t text[256];
    swprintf_s(text,L"%ls\n원작 틀(000_cmn_base_dialog_00)을 820x600으로 늘인 시험 창입니다.\n확인 버튼을 누른 횟수: %d",
               tab_now==0?L"첫째 탭: 새 화면 자료 이름(06_07_03_item_en)을 불러왔습니다.":L"둘째 탭: 탭을 바꾸면 이 글이 바뀝니다.",ok_count);
    if(body)layout_client::ui_text(body,text);
    for(int i=0;i<2;++i)if(tab[i])layout_client::ui_select(tab[i],i==tab_now?1:0);
}
static unsigned open() {   // map tick (game UI thread)
    layout_client::UiScope scope(officer_filter::kOwner);
    if(!scope.ok)return 1;
    if(pane && layout_client::ui_activate(pane)==0) {   // still ours (a destroyed pane leaves the Layout ledger, ui_activate refuses)
        layout_client::ui_show(pane,1);update();
        log_event("panel_test_open",0,dword(pane,0x40),1);return 0;
    }
    pane=body=nullptr;tab[0]=tab[1]=nullptr;tab_now=0;
    unsigned why=0;
    Obj p=static_cast<Obj>(layout_client::ui_sublayout(nullptr,kName,static_cast<float>((1920-kW)/2),static_cast<float>(200)));
    if(!p)why=3;
    else if(dword(p+0x130,0x10)!=static_cast<unsigned>(kNodes)) {why=4;layout_client::ui_show(p,0);}   // the name fell back elsewhere
    else {
        pane=p;
        static const int buttons[4][3]={{NTab1,9,1},{NTab2,10,1},{NOk,3,0},{NClose,3,0}};
        unsigned made=0;
        for(const auto &b:buttons) {
            Obj c=static_cast<Obj>(layout_client::ui_button(pane,b[0],b[1],b[2]));
            if(!c)continue;
            ++made;layout_client::ui_click(c,&clicked,reinterpret_cast<void *>(static_cast<intptr_t>(b[0])));
            if(b[0]==NTab1) {tab[0]=c;layout_client::ui_text(c,L"첫째 탭");}
            if(b[0]==NTab2) {tab[1]=c;layout_client::ui_text(c,L"둘째 탭");}
            if(b[0]==NOk)layout_client::ui_text(c,L"확인");
            if(b[0]==NClose)layout_client::ui_text(c,L"닫기");
        }
        if(Obj t=static_cast<Obj>(layout_client::ui_label(pane,NTitle)))layout_client::ui_text(t,L"원작식 시험 창");
        body=static_cast<Obj>(layout_client::ui_label(pane,NBody));
        update();
        if(layout_client::ui_activate(pane)<0)why=5;
        else if(made!=4 || !body)why=6;
        int x=0,y=0;layout_client::ui_position(pane,&x,&y);
        log_event("panel_test_position",static_cast<unsigned>(x),static_cast<unsigned>(y));
    }
    log_event("panel_test_open",why,pane?dword(pane,0x40):0u,0);
    return why;
}
static void map_tick() {
    if(!mod_features.native_panel_test)return;
    DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
    const bool down=pid==GetCurrentProcessId() && (GetAsyncKeyState(VK_F11)&0x8000) && (GetAsyncKeyState(VK_CONTROL)&0x8000) &&
                    (GetAsyncKeyState(VK_SHIFT)&0x8000);
    const bool pressed=down && !key_was_down;key_was_down=down;
    if(pressed && mod_features.officer_filter)open();
    const LONG bits=InterlockedExchange(&pending,0);
    if(!bits || !pane)return;
    layout_client::UiScope scope(officer_filter::kOwner);
    if(!scope.ok)return;
    if(bits&PTab1)tab_now=0;
    if(bits&PTab2)tab_now=1;
    if(bits&POk)++ok_count;
    if(bits&PClose) {layout_client::ui_show(pane,0);return;}
    update();
}
}
