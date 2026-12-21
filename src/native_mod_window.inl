// compat1210 (user 2026-12-10 「우리 모드 설정을 게임 안으로 옮기고 시작화면에 모드 버튼 추가, 호환성 체크는 게임 안에서」, 「모드 칸 만들기는
// … 한번에 가자」): the mod window opened from the title row 「모드」 (native_ccz_title.inl). A ScreenLayout copy like the 명품 board
// (tools/build_native_panels.py MOD_PRESETS, UI_ADD_GUIDE 7.6a): eight tabs as one original radio run, one original radio per setting
// whose texts are made inside it (Layout ui_cells: name / note / 켬·끔), orange = on, the wheel scrolls the list (slim track + thumb), a
// keyword chip with the clicked row's effect, 저장 / 닫기. Settings come from src/mod_settings_catalog.h (installer_map.json) and go to
// 기능설정.ini only on 저장 (changed keys only); the DLLs read them at the next start. Screen-layout keys and value lists without off
// are shown only (「설치기에서 변경」, model::editable); number keys go off and back to their saved value. The 호환 tab also lists the running gallery mods
// and this run's lines of ai행동교정모드호환성.log. While the window is up the title menu rows are hidden (native_ccz_title.inl) and the
// game gets no key (Layout input_block); right click or Esc closes it. Node numbers = MOD_PRESETS order from 37; another node count =
// no window (the row then does nothing, logged).
#include "compat_report.h"
#include "mod_window_model.h"
#include "settings_live_signal.h"   // compat1211-13: tells the running modules that the file changed
namespace mod_window {
namespace cat=mod_settings_catalog;
namespace model=mod_window_model;
static const char kName[]="11_01_01_00_info_seiryoku0_en";
static const char kOwner[]="ccz_title";        // UI owner = the title hooks (layout_registry.h ccz_title rows)
static const char kInputOwner[]="mod_window";
const int kRows=11,kTabs=8,kThumbs=9,kX=320,kY=80;
enum : int {
    nFrame=37,nChipState=38,nChipDesc=39,nTitle=40,nState=41,nDesc=42,nHint=43,nTrack=44,nThumb0=45,nTab0=54,nRow0=62,nSave=73,nClose=74,nBar=75,nNodes=100
};
static_assert(nThumb0+kThumbs==nTab0 && nTab0+kTabs==nRow0 && nRow0+kRows==nSave && nSave+1==nClose && nClose+1==nBar,"MOD_PRESETS order");
static_assert(kTabs==cat::TabCount,"window tabs = catalog tabs");
// Click codes in their own ranges (lesson ui1210-12: node numbers as codes collided with tab codes).
enum : int {cTab0=100,cRow0=1000,cSave=900,cClose=901};
// Row cells relative to the row's top-left (x, y, w, h, size, align 3 left / 4 centre): name, note, 켬·끔.
const int kCells=3,kInk=4,kInkChosen=5,kInkLocked=6;   // 931710 presets: 4 dark text, 5 gold (chosen), 6 grey 646464 (compat1212-07)
const int kInkLockedOn=67;   // refactor1214-18: deep red b92407, the 「켬」 of a locked row that is on (an ink, not a ^07 code: the cell is centred)
static const wchar_t kRestartInk[]=L"^07~65~";   // compat1212-07: dark blue 012eaf (table 64) for 「다시 시작 후」 on the cream bar
static const int kCell[kCells*6]={20,10,700,28,24,3, 740,10,300,28,22,4, 1052,10,128,28,24,4};
// Wheel area on the 1920x1080 design screen: the whole window.
const int kLeft=kX,kRight=kX+1280,kTop=kY,kBottom=kY+872;
struct Window {
    Obj state=nullptr,pane=nullptr,tab[kTabs]={},row[kRows]={},save=nullptr,close=nullptr;
    bool built=false,broken=false,open=false,held=false;
    int tab_now=0,top=0,focus=-1,thumb=-2;
    int pick=-1,pick_top=0;   // compat1211-21: the number row whose value list is shown (-1 = the tab list), the list position to go back to
    std::vector<int> value,saved;
    std::vector<model::Line> lines;
    std::wstring note,path;
    ULONGLONG input_ms=0;
};
static Window w;
static volatile LONG wheel,subscribed,visible,close_asked;
static SRWLOCK qlock=SRWLOCK_INIT;static int queue[16];static unsigned queued;
static int seg_style(int c,int n) {return c==0?0x12:c==n-1?0x14:0x13;}
static void __cdecl clicked(void *,void *ctx) {
    AcquireSRWLockExclusive(&qlock);
    if(queued<16)queue[queued++]=static_cast<int>(reinterpret_cast<intptr_t>(ctx));
    ReleaseSRWLockExclusive(&qlock);
}
static void text(int node,const std::wstring &v) {layout_client::ui_node_text(w.pane,node,v.empty()?L" ":v.c_str());}
static void cell(Obj row,int i,const std::wstring &v,bool chosen,bool locked=false) {
    layout_client::ui_cell_text(row,i,v.empty()?L" ":v.c_str(),locked?kInkLocked:chosen?kInkChosen:kInk);
}
// ---- game window thread: wheel, right click and Esc are counted here and applied on the title frame ----
static int __cdecl window_proc(void *window,unsigned message,uintptr_t wparam,intptr_t lparam,void *) {
    if(InterlockedCompareExchange(&visible,0,0)==0)return 0;
    if(message==WM_RBUTTONDOWN || message==WM_RBUTTONUP || (message==WM_KEYDOWN && wparam==VK_ESCAPE)) {
        if(message!=WM_RBUTTONDOWN)InterlockedExchange(&close_asked,1);
        return 1;
    }
    if(message!=WM_MOUSEWHEEL)return 0;
    POINT pt{static_cast<short>(LOWORD(static_cast<DWORD>(lparam))),static_cast<short>(HIWORD(static_cast<DWORD>(lparam)))};
    HWND hwnd=static_cast<HWND>(window);RECT client{};
    if(!hwnd || !ScreenToClient(hwnd,&pt) || !GetClientRect(hwnd,&client) || client.bottom<=0)return 1;
    const double sc=client.bottom/1080.0,ox=(client.right-1920.0*sc)/2.0;
    const int x=static_cast<int>((pt.x-ox)/sc),y=static_cast<int>(pt.y/sc);
    if(x>=kLeft && x<kRight && y>=kTop && y<kBottom)InterlockedExchangeAdd(&wheel,GET_WHEEL_DELTA_WPARAM(static_cast<WPARAM>(wparam))>0?-2:2);
    return 1;   // nothing under the window scrolls
}
static void subscribe() {   // once, when the window is built (UI_ADD_GUIDE 7.2)
    const San14LayoutApiV1 *api=layout_client::get();
    if(!api || InterlockedCompareExchange(&subscribed,0,0))return;
    if(api->wndproc_subscribe(&window_proc,nullptr)<0)return;
    InterlockedExchange(&subscribed,1);
    HWND hwnd=nullptr,fg=GetForegroundWindow();DWORD pid=0;
    if(fg)GetWindowThreadProcessId(fg,&pid);
    if(fg && pid==GetCurrentProcessId())hwnd=GetAncestor(fg,GA_ROOT);
    const int bound=hwnd?api->wndproc_bind(hwnd):-1;
    log_event("mod_window_input",bound<0?0u:1u,static_cast<unsigned>(bound),0);
}
// The wheel / close gate and the key block: on while the window is up, off on every way out (close, leave, other state, rebuild).
static void hold(bool on) {
    InterlockedExchange(&visible,on?1:0);
    if(on)InterlockedExchange(&close_asked,0);
    if(w.held==on)return;
    w.held=on;
    const int r=layout_client::input_block(kInputOwner,on?1:0);
    w.input_ms=on?GetTickCount64():0;
    log_event("mod_window_hold",on?1u:0u,static_cast<unsigned>(r),0);
}
// ---- list lines of the current tab ----
static std::wstring started_text() {   // this process's start, local time, 5 s early (the log header comes later)
    FILETIME c{},e{},k{},u{};SYSTEMTIME t{};
    if(!GetProcessTimes(GetCurrentProcess(),&c,&e,&k,&u))return L"9999";
    ULARGE_INTEGER v;v.LowPart=c.dwLowDateTime;v.HighPart=c.dwHighDateTime;v.QuadPart-=50000000ull;
    c.dwLowDateTime=v.LowPart;c.dwHighDateTime=v.HighPart;FILETIME local{};
    if(!FileTimeToLocalFileTime(&c,&local) || !FileTimeToSystemTime(&local,&t))return L"9999";
    wchar_t s[32];swprintf_s(s,32,L"%04u-%02u-%02u %02u:%02u:%02u",unsigned(t.wYear),unsigned(t.wMonth),unsigned(t.wDay),unsigned(t.wHour),unsigned(t.wMinute),unsigned(t.wSecond));
    return s;
}
static std::wstring report_text() {   // ai행동교정모드호환성.log (UTF-8, at most 512 KB by compat_report)
    wchar_t dir[MAX_PATH];if(!compat_report::game_directory(dir,MAX_PATH))return std::wstring();
    std::wstring path=std::wstring(dir)+L"\\"+compat_report::file_name();
    HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr);
    if(f==INVALID_HANDLE_VALUE)return std::wstring();
    LARGE_INTEGER size{};std::string raw;
    if(GetFileSizeEx(f,&size) && size.QuadPart>0 && size.QuadPart<=2*1024*1024) {
        raw.resize(static_cast<size_t>(size.QuadPart));DWORD got=0;
        if(!ReadFile(f,&raw[0],static_cast<DWORD>(raw.size()),&got,nullptr))got=0;
        raw.resize(got);
    }
    CloseHandle(f);
    if(raw.empty())return std::wstring();
    const int n=MultiByteToWideChar(CP_UTF8,0,raw.data(),static_cast<int>(raw.size()),nullptr,0);
    std::wstring out(static_cast<size_t>(n>0?n:0),L'\0');
    if(n>0)MultiByteToWideChar(CP_UTF8,0,raw.data(),static_cast<int>(raw.size()),&out[0],n);
    return out;
}
static void make_lines() {
    w.lines.clear();
    if(w.pick>=0) {   // compat1211-21: the value list of one number row (the installer's labels), 「돌아가기」 first
        w.lines.push_back(model::Line{-1,L"← 돌아가기 · "+std::wstring(cat::kRows[w.pick].label),std::wstring(),L"목록으로 돌아갑니다",-2});
        for(const model::Option &o:model::options(w.pick))
            w.lines.push_back(model::Line{-1,o.label,o.value==w.saved[w.pick]?L"저장된 값":std::wstring(),cat::kRows[w.pick].effect,o.value});
        return;
    }
    for(int i:model::tab_rows(w.tab_now))w.lines.push_back(model::Line{i,std::wstring(),std::wstring(),std::wstring()});
    if(w.tab_now!=cat::kCompatTab)return;
    int count=0;const model::Mod *mods=model::gallery_mods(count);unsigned found=0;
    for(int m=0;m<count;++m) {
        const wchar_t *hit=nullptr;
        for(const wchar_t *const *name=mods[m].modules;*name && !hit;++name)if(GetModuleHandleW(*name))hit=*name;
        if(!hit)continue;
        ++found;
        w.lines.push_back(model::Line{-1,std::wstring(mods[m].name)+L" ("+hit+L")",L"실행 중",std::wstring(mods[m].name)+L" 실행 중: "+hit});
    }
    if(!found)w.lines.push_back(model::Line{-1,L"실행 중인 다른 모드 없음",std::wstring(),L"감지 대상: sam14 모드 모음, 통합패치, 통합편의, 기색, 계절 맵"});
    const std::vector<std::wstring> log=model::session_lines(report_text(),started_text());
    for(const std::wstring &l:log)w.lines.push_back(model::short_line(l));
    if(log.empty())w.lines.push_back(model::Line{-1,L"이번 실행의 호환 기록 없음",std::wstring(),L"겹친 자리·양보·선택이 생기면 ai행동교정모드호환성.log에 적고 여기에 보입니다."});
    log_event("mod_window_compat",found,static_cast<unsigned>(log.size()),0);
}
static int clamp_top(int top) {return (std::max)(0,(std::min)(top,static_cast<int>(w.lines.size())-kRows));}
static void thumb() {   // one of kThumbs fixed thumb nodes is shown; no track when the list fits
    const int n=static_cast<int>(w.lines.size());
    const int want=n<=kRows?-1:(w.top*(kThumbs-1)+(n-kRows)/2)/(n-kRows);
    if(want==w.thumb)return;
    layout_client::ui_node_visible(w.pane,nTrack,want>=0?1:0);
    for(int k=0;k<kThumbs;++k)layout_client::ui_node_visible(w.pane,nThumb0+k,k==want?1:0);
    w.thumb=want;
}
static std::wstring row_tag(int i) {
    if(model::compat_off(i))return L"통합패치 감지 안 됨";
    if(!model::editable(i))return L"설치기에서 변경";
    const int need=model::missing(w.value,i);
    if(need>=0)return L"필요: "+model::clip(cat::kRows[need].label,10);
    const bool live=model::applies_now(i);   // compat1211-20
    if(model::changed(w.value,w.saved,i))return live?L"바뀜 · 바로":L"바뀜 · 다음 실행";
    return live?L"바로 적용":L"다시 시작 후";   // compat1212-07: a restart row always says so
}
static void show() {
    w.top=clamp_top(w.top);
    for(int c=0;c<kTabs;++c)layout_client::ui_select(w.tab[c],c==w.tab_now?1:0);
    for(int r=0;r<kRows;++r) {
        const size_t k=static_cast<size_t>(w.top+r);
        const model::Line *l=k<w.lines.size()?&w.lines[k]:nullptr;
        const bool row=l && l->row>=0,picked=l && l->pick>=0 && w.pick>=0 && w.value[w.pick]==l->pick;
        const int kind=row?model::row_kind(l->row):model::KindNow;
        const bool locked=kind==model::KindLocked;   // compat1212-07: grey text, no orange bar, the value still reads 켬/끔 (켬 in its own ink)
        const bool on=(row && !locked && model::shown_on(w.value,l->row)) || picked;
        layout_client::ui_enable(w.row[r],l?1:0);
        layout_client::ui_select(w.row[r],on?1:0);
        if(!l){cell(w.row[r],0,L"",false);cell(w.row[r],1,L"",false);cell(w.row[r],2,L"",false);continue;}
        cell(w.row[r],0,model::clip(row?model::row_label(l->row):l->label,30),on,locked);
        std::wstring tag=row?row_tag(l->row):model::clip(l->tag,12);
        if(kind==model::KindRestart && !tag.empty() && tag.compare(0,3,L"필요:"))tag=kRestartInk+tag+L"^00";
        cell(w.row[r],1,tag,on,locked);
        const int value=row?model::shown_value(w.value,l->row):0;   // compat1212-02: a child under an off parent reads 「끔」
        if(row && model::locked_on(w.value,l->row))layout_client::ui_cell_text(w.row[r],2,model::value_text(l->row,value).c_str(),kInkLockedOn);
        else cell(w.row[r],2,row?model::value_text(l->row,value):picked?std::wstring(L"고름"):std::wstring(),on,locked);
    }
    thumb();
    std::wstring desc=w.pick>=0?L"값을 누르면 고르고 돌아갑니다 · 오른쪽 클릭이나 Esc로 돌아갑니다":
        L"줄을 누르면 켜고 끕니다(숫자 줄은 값 목록) · 휠로 넘깁니다 · 오른쪽 클릭이나 Esc로 닫습니다";
    if(w.focus>=0 && static_cast<size_t>(w.focus)<w.lines.size()) {
        const model::Line &l=w.lines[static_cast<size_t>(w.focus)];
        if(l.row<0)desc=w.pick>=0 && l.pick>=0?l.label:l.full.empty()?l.label:l.full;
        else {
            const int need=model::missing(w.value,l.row);
            desc=model::compat_off(l.row)?std::wstring(L"통합패치를 감지하지 못해 이 호환 줄은 꺼져 있습니다(저장된 선택은 그대로)"):
                 !model::editable(l.row)?std::wstring(L"설치기에서 바꿉니다: ")+cat::kRows[l.row].effect:
                 need>=0?std::wstring(L"먼저 켜야 함: ")+cat::kRows[need].label:
                 model::row_kind(l.row)==model::KindRestart?std::wstring(L"다시 시작하면 적용: ")+cat::kRows[l.row].effect:
                 std::wstring(cat::kRows[l.row].effect);
        }
    }
    text(nDesc,model::clip(desc,54));
    const int n=model::changed_count(w.value,w.saved);
    text(nHint,!w.note.empty()?w.note:n?L"바뀐 설정 "+std::to_wstring(n)+L"개 · 「저장」을 누르세요":std::wstring(L"설정은 기능설정.ini에 저장됩니다"));
    layout_client::ui_enable(w.save,n?1:0);
}
static bool build() {
    unsigned why=0,made=0,cells=0;
    Obj p=static_cast<Obj>(layout_client::ui_sublayout(nullptr,kName,static_cast<float>(kX),static_cast<float>(kY)));
    if(!p)why=3;
    else if(dword(p+0x130,0x10)!=static_cast<unsigned>(nNodes)){why=4;layout_client::ui_show(p,0);}   // the bank lacks our body
    else {
        w.pane=p;
        auto make=[&](int node,int code,int style,int kind)->Obj {
            Obj c=static_cast<Obj>(layout_client::ui_button(p,node,style,kind));
            if(c){layout_client::ui_click(c,&clicked,reinterpret_cast<void *>(static_cast<intptr_t>(code)));++made;}
            return c;
        };
        for(int c=0;c<kTabs;++c){w.tab[c]=make(nTab0+c,cTab0+c,seg_style(c,kTabs),1);if(w.tab[c])layout_client::ui_text(w.tab[c],cat::kTabNames[c]);}
        for(int r=0;r<kRows;++r) {   // one radio per row, its texts made inside it
            w.row[r]=make(nRow0+r,cRow0+r,0x13,1);
            if(w.row[r]){layout_client::ui_text(w.row[r],L" ");if(layout_client::ui_cells(w.row[r],kCell,kCells)==kCells)++cells;}
        }
        w.save=make(nSave,cSave,3,0);w.close=make(nClose,cClose,3,0);
        if(w.save)layout_client::ui_text(w.save,L"저장");
        if(w.close)layout_client::ui_text(w.close,L"닫기");
        text(nTitle,L"모드 설정");
        text(nState,L"일부는 바로 적용");   // compat1211-21 (user: the small box squeezed the longer text): row tags say which rows
        layout_client::ui_node_visible(p,nTrack,0);
        for(int k=0;k<kThumbs;++k)layout_client::ui_node_visible(p,nThumb0+k,0);
        for(int k=nBar;k<nNodes;++k)layout_client::ui_node_visible(p,k,0);   // the 고용무장 편집기's bar page in the same body (hire1217-14)
        if(layout_client::ui_activate(p)<0)why=5;
        else if(made!=static_cast<unsigned>(kTabs+kRows+2))why=6;
        else if(cells!=static_cast<unsigned>(kRows))why=7;   // rows without their texts: no window
    }
    log_event("mod_window_build",why,made|(cells<<16),p?dword(p,0x40):0u);
    if(why){if(p)layout_client::ui_show(p,0);w.pane=nullptr;return false;}
    w.built=true;w.thumb=-2;
    subscribe();
    return true;
}
bool is_open() {return w.open;}
static void attach(Obj state) {
    if(state==w.state)return;
    hold(false);
    w=Window();w.state=state;
    AcquireSRWLockExclusive(&qlock);queued=0;ReleaseSRWLockExclusive(&qlock);
}
// Title frame, phase 0x13, after a click on the 「모드」 row.
bool open(Obj state) {
    model::live_now=[](int i){return settings_live::now(cat::kRows[i].section,cat::kRows[i].key);};   // compat1211-20
    model::live_later=[](int i){return settings_live::later(cat::kRows[i].section,cat::kRows[i].key);};   // refactor1214-18
    attach(state);
    if(w.broken)return false;
    layout_client::UiScope scope(kOwner);
    if(!scope.ok){log_event("mod_window_no_owner");return false;}
    if(!w.built && !build()){w.broken=true;log_event("mod_window_broken");return false;}
    wchar_t path[MAX_PATH];
    if(!mod_ini_path(path,L"기능설정.ini")){log_event("mod_window_no_ini");return false;}
    w.path=path;w.value=model::load(path);w.saved=w.value;
    model::compat_peer=[]()->bool {return GetModuleHandleW(L"SAN14_ModCore.dll") || GetModuleHandleW(L"SAN14_IntegratedConvenience.dll");};
    w.note.clear();w.focus=-1;w.top=0;w.pick=-1;
    make_lines();
    InterlockedExchange(&wheel,0);
    layout_client::ui_show(w.pane,1);
    w.open=true;
    hold(true);
    show();
    log_event("mod_window_open",static_cast<unsigned>(cat::kRowCount),static_cast<unsigned>(w.tab_now),0);
    return true;
}
void close(unsigned why) {
    if(!w.open)return;
    {layout_client::UiScope scope(kOwner);if(scope.ok && w.pane)layout_client::ui_show(w.pane,0);}
    w.open=false;
    hold(false);
    AcquireSRWLockExclusive(&qlock);queued=0;ReleaseSRWLockExclusive(&qlock);
    log_event("mod_window_close",why,static_cast<unsigned>(model::changed_count(w.value,w.saved)),0);
}
static void do_save() {
    // compat1211-13: rows marked RowLive change in the running game (settings_live.h, the combat module re-reads the file when the
    // generation moves); a live key that was off at this start still waits for the next launch.
    // compat1211-20: this DLL applies its live keys here, at once (settings_live::apply); the combat DLL follows the generation.
    int live=0,later=0;
    std::vector<int> now_rows;   // compat1211-21: read back after apply - a row that could not switch is counted as held
    for(int i=0;i<cat::kRowCount;++i)if(model::changed(w.value,w.saved,i)){if(model::applies_now(i)){++live;now_rows.push_back(i);}else ++later;}
    const int n=model::save(w.path.c_str(),w.value,w.saved);
    if(n<0){w.note=L"저장 못 함 (기능설정.ini 쓰기 실패)";log_event("mod_window_save",0,0,1);return;}
    const LONG generation=n>0?settings_live_signal::bump():0;   // after the whole file is written
    int held=0;
    if(n>0 && InterlockedCompareExchange(&settings_live::started,0,0)) {
        settings_live::apply(generation);
        // number rows that ride another row's switch are not read back; a value-list row that is its key's only switch (merit,
        // population, duel_relay: 0 = off) is (compat1211-25)
        for(int i:now_rows)
            if((!model::choice_of(i) || settings_live::sole(cat::kRows[i].section,cat::kRows[i].key)) &&
               settings_live::current(cat::kRows[i].section,cat::kRows[i].key)!=(w.value[i]!=0 ?1:0))++held;
        live-=held;later+=held;
    }
    // The title row needs a loaded module next start (the [groups] masters never change here: model::editable).
    const bool row=model::title_row_next_start(w.value) && !model::trace_only(w.value);
    if(!row)w.note=L"저장함 · 다음 실행엔 「모드」 줄 없음(설치기로 다시 켬)";
    else if(held)w.note=L"저장함 · "+std::to_wstring(held)+L"개는 지금 못 바꿔 다음 실행";
    else if(live && !later)w.note=L"저장함 · 바로 적용";
    else if(live)w.note=L"저장함 · 일부 바로, 나머지 다음 실행";
    else w.note=L"저장함 · 다음 실행부터 적용";
    // compat1211-25 (user 「우리모드 훅이 정상 작동하는지 … 어떻게 알 수 가있지?」): every live row read back after the apply
    if(n>0 && settings_live::verify_all) {
        unsigned places=0;
        const unsigned bad=settings_live::verify_all(&places);
        if(bad)w.note+=L" · 훅 점검 이상 "+std::to_wstring(bad)+L"곳(로그 settings_live_verify)";
        else if(places)w.note+=L" · 훅 점검 정상 "+std::to_wstring(places)+L"곳";
    }
    log_event("mod_window_save",static_cast<unsigned>(n),(row?1u:0u)|(static_cast<unsigned>(held)<<8),static_cast<unsigned>(live|(later<<8)|(generation<<16)));
}
static void leave_pick() {   // back to the tab list, at the place the value list was opened from
    if(w.pick<0)return;
    const int row=w.pick;
    w.pick=-1;make_lines();w.top=clamp_top(w.pick_top);
    w.focus=-1;
    for(size_t k=0;k<w.lines.size();++k)if(w.lines[k].row==row) {w.focus=static_cast<int>(k);break;}
}
static void handle(int code) {
    if(code==cClose){close(1);return;}
    if(code==cSave){leave_pick();do_save();return;}
    w.note.clear();
    if(code>=cTab0 && code<cTab0+kTabs){w.pick=-1;w.tab_now=code-cTab0;w.top=0;w.focus=-1;make_lines();return;}
    if(code>=cRow0 && code<cRow0+kRows) {
        const size_t k=static_cast<size_t>(w.top+(code-cRow0));
        if(k>=w.lines.size())return;
        w.focus=static_cast<int>(k);
        const model::Line &l=w.lines[k];
        if(w.pick>=0) {   // compat1211-21 value list
            if(l.pick>=0) {
                w.value[w.pick]=l.pick;
                log_event("mod_window_pick",static_cast<unsigned>(w.pick),static_cast<unsigned>(l.pick),0);
                leave_pick();
            } else if(l.pick==-2)leave_pick();
            return;
        }
        const int i=l.row;
        if(i>=0 && model::ready(w.value,i) && !model::compat_off(i) && model::editable(i) && model::choice_of(i)) {   // number row with a list: open it
            w.pick=i;w.pick_top=w.top;w.top=0;w.focus=-1;make_lines();
            log_event("mod_window_pick_open",static_cast<unsigned>(i),static_cast<unsigned>(w.value[i]),0);
            return;
        }
        if(i>=0 && model::ready(w.value,i) && !model::compat_off(i) && model::toggle(w.value,w.saved,i))
            log_event("mod_window_toggle",static_cast<unsigned>(i),static_cast<unsigned>(w.value[i]),0);
    }
}
// Every title frame (after the original frame) while the window is up.
void tick(Obj state,unsigned phase,bool top) {
    if(!w.open)return;
    if(state!=w.state || phase!=0x13 || !top){close(state!=w.state?2:phase!=0x13?3:4);return;}
    layout_client::UiScope scope(kOwner);
    if(!scope.ok){close(5);return;}
    if(InterlockedExchange(&close_asked,0)) {
        if(w.pick<0){close(6);return;}
        leave_pick();show();   // compat1211-21: right click / Esc in a value list goes back to the tab list
    }
    bool dirty=false;
    int codes[16];unsigned n=0;
    AcquireSRWLockExclusive(&qlock);n=queued;for(unsigned i=0;i<n;++i)codes[i]=queue[i];queued=0;ReleaseSRWLockExclusive(&qlock);
    for(unsigned i=0;i<n && w.open;++i){handle(codes[i]);dirty=true;}
    if(!w.open)return;
    if(const LONG d=InterlockedExchange(&wheel,0)){w.top=clamp_top(w.top+d);dirty=true;}
    if(dirty)show();
    if(GetTickCount64()-w.input_ms>60000){layout_client::input_block(kInputOwner,1);w.input_ms=GetTickCount64();}   // lease 10 min
    Obj lit[kTabs+kRows+2];int k=0;   // clicked bars keep no hover light (lesson BB)
    for(Obj o:w.tab)lit[k++]=o;
    for(Obj o:w.row)lit[k++]=o;
    lit[k++]=w.save;lit[k++]=w.close;
    layout_client::ui_hover_reset(reinterpret_cast<void *const *>(lit),k);
}
// Title leave (4FBB70): the pane goes with the original destroy sequence while its parent still exists.
void leave(Obj state,Obj next) {
    if(w.state!=state)return;
    if(w.built) {
        layout_client::UiScope scope(kOwner);
        const int released=scope.ok?layout_client::ui_release(kOwner,next):-1;
        log_event("mod_window_released",static_cast<unsigned>(released));
    }
    hold(false);
    w=Window();
    AcquireSRWLockExclusive(&qlock);queued=0;ReleaseSRWLockExclusive(&qlock);
}
}   // namespace mod_window
