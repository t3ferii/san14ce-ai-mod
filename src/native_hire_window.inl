// [game_flow] hire_editor (hire1217): the 「고용무장 편집기」 window of the title screen. Body = the mod window's layout data (100 nodes,
// native_mod_window.inl, tools/build_native_panels.py MOD_PRESETS): seven of its tabs, one bar per value, 적용 / 뒤로. A number opens the
// original number pad under its bar. The row itself belongs to native_ccz_title.inl (SAN14_Convenience.dll), which calls the table at the
// end of this file (hire_title_bridge.h). Values go to 기능설정.ini [hire_editor] on 적용, so every save follows them.
#include "hire_title_bridge.h"
namespace hire_window {
namespace model=hire_model;
static const char kName[]="11_01_01_00_info_seiryoku0_en",kOwner[]="ccz_title",kInputOwner[]="hire_editor";
constexpr int kRows=11,kTabs=7,kTabNodes=8,kThumbs=9,kX=320,kY=80;
enum : int {nTitle=40,nState=41,nDesc=42,nHint=43,nTrack=44,nThumb0=45,nTab0=54,nRow0=62,nSave=73,nClose=74,
    nPart0=75,nBarFrame=79,nShine=80,nMark0=81,nMarkLit=84,nTag0=85,nTagLit=88,nValue0=89,nName0=92,nZero=96,nFull=97,nSum=98,nGold=99,nNodes=100};
static_assert(nThumb0+kThumbs==nTab0 && nTab0+kTabNodes==nRow0 && nRow0+kRows==nSave,"MOD_PRESETS order");
enum : int {cTab0=100,cRow0=1000,cSave=900,cClose=901};
enum : int {TCount,TType0,TType3=TType0+3,TResign,TReset};
constexpr int kBarRows=5,kBarX=76,kBarW=1100,kBarY=212,kBarH=84,kEdgeY=15,kTagW=100,kTagH=56,kNeedleW=40,kShineW=240,kBarArt=148,kTrackX=1228,kTrackY=136,kTrackH=568,kGoldH=80;   // 개성 수: one bar of 100 over the first five rows (HIRE_PRESETS)
enum : int {OMark,OStat,OResign,OPick,OReset};
constexpr int kCells=3,kInk=4,kInkChosen=5;
static const int kCell[kCells*6]={20,10,700,28,24,3, 740,10,300,28,22,4, 1052,10,128,28,24,4};
static const wchar_t *const kTabNames[kTabs]={L"개성 수",model::kTypeNames[0],model::kTypeNames[1],model::kTypeNames[2],model::kTypeNames[3],L"하야",L"원작값"};
static const wchar_t *const kStatNames[model::kStats]={L"통솔",L"무력",L"지력",L"정치",L"매력"};
static const wchar_t *const kTypeNote[model::kTypes]={L"원작에서 저돌·난폭·금강이 나오는 유형",L"원작에서 규율·침착·불굴이 나오는 유형",L"원작에서 공명·선동·여망이 나오는 유형",L"원작에서 법률·문화·농정이 나오는 유형"};
struct Line {int op,a,b;bool on;std::wstring name,note,value,desc;};
struct Window {
    Obj state=nullptr,pane=nullptr,tab[kTabs]={},row[kRows]={},save=nullptr,close=nullptr;
    bool built=false,broken=false,open=false,held=false,pad=false,picking=false,asked=false,repaint=false;
    int tab_now=0,top=0,focus=-1,thumb=-2,pad_frames=0;
    model::Config value,saved;std::vector<Line> lines;std::wstring note;
    wchar_t path[MAX_PATH]={};ULONGLONG input_ms=0;
};
static Window w;
static volatile LONG wheel,subscribed,visible,close_asked;
static SRWLOCK qlock=SRWLOCK_INIT;static int queue[16];static unsigned queued;
static void __cdecl clicked(void *,void *ctx) {
    AcquireSRWLockExclusive(&qlock);if(queued<16)queue[queued++]=static_cast<int>(reinterpret_cast<intptr_t>(ctx));ReleaseSRWLockExclusive(&qlock);
}
static void clear_queue() {AcquireSRWLockExclusive(&qlock);queued=0;ReleaseSRWLockExclusive(&qlock);}
// hire1217-18/20: a press on a mark of the bar or on the scroll track takes it and it follows the mouse until the button is up (the way of
// the 명품 board, UI_ADD_GUIDE 7.6a). This thread only notes places on the 1920x1080 design screen; the title frame applies them.
enum : LONG {DNone,DMark,DScroll};
static volatile LONG drag,drag_from,drag_x,drag_y,grip,mark_x[model::kMarks];   // grip: what can be taken now
static volatile LONG tag_x[model::kMarks],drag_tag,hover_x,hover_y;   // title1217-11: a plate pushed aside by its neighbour is taken by the plate (drag_tag = mark + 1)
static int tag_at(int x,int y) {
    if(y<kBarY-kEdgeY-kTagH || y>=kBarY-kEdgeY)return 0;
    for(int i=0;i<model::kMarks;++i) {const int d=x-static_cast<int>(InterlockedCompareExchange(&tag_x[i],0,0));if(d>-kTagW/2 && d<kTagW/2)return i+1;}
    return 0;
}
static int __cdecl window_proc(void *window,unsigned message,uintptr_t wparam,intptr_t lparam,void *) {   // game window thread: counted here, applied in the title frame
    if(!InterlockedCompareExchange(&visible,0,0)) {InterlockedExchange(&drag,DNone);return 0;}
    if(message==WM_LBUTTONDOWN || message==WM_LBUTTONDBLCLK || message==WM_MOUSEMOVE || message==WM_LBUTTONUP) {
        const bool press=message==WM_LBUTTONDOWN || message==WM_LBUTTONDBLCLK;
        if(!press && message!=WM_MOUSEMOVE && !InterlockedCompareExchange(&drag,0,0))return 0;
        if(message==WM_LBUTTONUP) {InterlockedExchange(&drag,DNone);return 1;}
        if(message==WM_MOUSEMOVE && !(wparam&MK_LBUTTON) && InterlockedCompareExchange(&drag,0,0)) {InterlockedExchange(&drag,DNone);return 0;}   // let go outside the window
        HWND hwnd=static_cast<HWND>(window);RECT c{};if(!hwnd || !GetClientRect(hwnd,&c) || c.bottom<=0)return 0;
        const double sc=c.bottom/1080.0,ox=(c.right-1920.0*sc)/2.0;
        const int x=static_cast<int>((static_cast<short>(LOWORD(static_cast<DWORD>(lparam)))-ox)/sc)-kX,y=static_cast<int>(static_cast<short>(HIWORD(static_cast<DWORD>(lparam)))/sc)-kY;
        InterlockedExchange(&hover_x,x);InterlockedExchange(&hover_y,y);
        if(press) {
            const LONG can=InterlockedCompareExchange(&grip,0,0);bool hit=false;
            const int tag=can==DMark?tag_at(x,y):0;hit=tag!=0;
            if(can==DMark && !tag && y>=kBarY-kEdgeY && y<kBarY+kBarH+28)for(volatile LONG &m:mark_x) {const int d=x-static_cast<int>(InterlockedCompareExchange(&m,0,0));hit=hit || (d>=-22 && d<=22);}
            if(can==DScroll)hit=x>=kTrackX-10 && x<kTrackX+22 && y>=kTrackY-10 && y<kTrackY+kTrackH+10;
            if(!hit)return 0;
            InterlockedExchange(&drag_tag,tag);InterlockedExchange(&drag_from,x);InterlockedExchange(&drag_x,x);InterlockedExchange(&drag_y,y);InterlockedExchange(&drag,can);
            return 1;
        }
        if(InterlockedCompareExchange(&drag,0,0)) {InterlockedExchange(&drag_x,x);InterlockedExchange(&drag_y,y);}
        return 0;
    }
    if(message==WM_RBUTTONDOWN || message==WM_RBUTTONUP || (message==WM_KEYDOWN && wparam==VK_ESCAPE)) {
        if(message!=WM_RBUTTONDOWN)InterlockedExchange(&close_asked,1);
        return 1;
    }
    if(message!=WM_MOUSEWHEEL)return 0;
    InterlockedExchangeAdd(&wheel,GET_WHEEL_DELTA_WPARAM(static_cast<WPARAM>(wparam))>0?-2:2);
    return 1;
}
static void subscribe() {
    const San14LayoutApiV1 *api=layout_client::get();
    if(!api || InterlockedCompareExchange(&subscribed,0,0) || api->wndproc_subscribe(&window_proc,nullptr)<0)return;
    InterlockedExchange(&subscribed,1);
    HWND fg=GetForegroundWindow();DWORD pid=0;if(fg)GetWindowThreadProcessId(fg,&pid);
    if(fg && pid==GetCurrentProcessId())api->wndproc_bind(GetAncestor(fg,GA_ROOT));
}
static void hold(bool on) {   // keys, wheel and right click are ours only while nothing of the game lies over the window
    InterlockedExchange(&visible,on?1:0);
    if(!on)InterlockedExchange(&drag,DNone);
    if(w.held==on)return;
    if(on)InterlockedExchange(&close_asked,0);
    w.held=on;layout_client::input_block(kInputOwner,on?1:0);w.input_ms=GetTickCount64();
}
static bool changed() {return !model::same(w.value,w.saved);}
static std::wstring percent(int v) {return std::to_wstring(v)+L"%";}
static int shown_on(int type) {   // the traits that are on, without the ones the game shows as none (hire1217-17)
    const bool tell=hire::can_tell();int n=0;
    for(int id=1;id<model::kTraits;++id)if(w.value.on[type][id] && !(tell && hire::hidden(id)))++n;
    return n;
}
static void make_lines() {
    static const model::Config d;const model::Config &c=w.value;
    w.lines.clear();
    if(w.tab_now==TCount) {
        for(int i=0;i<model::kMarks;++i)
            w.lines.push_back({OMark,i,0,model::mark(c,i)!=model::mark(d,i),L"마커 "+std::to_wstring(i+1)+L" · 개성 "+std::to_wstring(i)+L"개와 "+std::to_wstring(i+1)+L"개의 경계",
                L"원작 "+percent(model::mark(d,i)),percent(model::mark(c,i)),i==0?L"0%로 두면 개성이 없는 무장은 나오지 않습니다.":L"옆 마커를 넘지 않는 숫자를 넣습니다."});
    } else if(w.tab_now>=TType0 && w.tab_now<=TType3) {
        const int y=w.tab_now-TType0;   // hire1217-23: everything of one type on its tab, eleven rows
        w.lines.push_back({OPick,y,0,memcmp(c.on[y],d.on[y],sizeof(c.on[y]))!=0 || memcmp(c.prob[y],d.prob[y],sizeof(c.prob[y]))!=0,std::wstring(model::kTypeNames[y])+L"의 개성 고르기",std::to_wstring(shown_on(y))+L"개 켜짐 · 원작 "+std::to_wstring(model::enabled(d,y)),L"열기",
            L"이 유형에게 나올 개성을 켜고 끄고, 개성마다 확률을 정합니다."});
        for(int s=0;s<model::kStats;++s)for(int high=0;high<2;++high) {
            const int now=high?c.hi[y][s]:c.lo[y][s],was=high?d.hi[y][s]:d.lo[y][s];
            w.lines.push_back({OStat,s,high,now!=was,std::wstring(kStatNames[s])+(high?L" 최대":L" 최소"),L"원작 "+std::to_wstring(was),std::to_wstring(now),
                L"누르면 숫자를 넣습니다 · "+std::wstring(model::kTypeNames[y])+L"만 바뀝니다."});
        }
    } else if(w.tab_now==TResign) {
        w.lines.push_back({OResign,0,0,!c.resign,L"부대가 격파되면 하야",L"원작 켬",c.resign?L"켬":L"끔",
            c.resign?L"격파되어 붙잡힐 때 고용무장이 세력을 떠납니다(원작).":L"고용무장이 떠나지 않고 다른 무장처럼 거점으로 물러납니다."});
    } else {
        static const wchar_t *const names[]={L"개성 수를 원작값으로",L"네 유형의 능력치를 원작값으로",L"하야를 원작값으로",L"네 유형의 개성 목록과 확률을 원작값으로",L"모두 원작값으로"};
        for(int i=0;i<5;++i)w.lines.push_back({OReset,i,0,false,names[i],L"",L"되돌리기",L"되돌린 뒤 「적용」을 눌러야 저장됩니다."});
    }
}
static int first_row() {return w.tab_now==TCount?kBarRows:0;}
static void text(int node,const std::wstring &v);
static int base_x,base_y;   // what the game adds to a preset's own place (measured once on 「0%」 when the window is built)
static void place(int node,int x,int y,int wide) {   // the duel gauge's own pair (8269A0): width, then place; x, y from the body's top left
    Obj table=w.pane+0x130;
    if(wide>0)fn<void(__fastcall *)(Obj,int,int)>(GA(GA_9338A0))(table,node,wide);
    fn<void(__fastcall *)(Obj,int,int,int)>(GA(GA_932500))(table,node,x+base_x,y+base_y);
}
// title1217-11 (user 「0-100 막대도 뭔가 이미지로 동적으로 할 수 있나? 지금은 너무 딱딱이라서」): painted pieces (item picture 148, tools/make_hire_bar.py).
// The shares slide to a new value, the mark under the mouse or in the hand is lit, and a faint sheen crosses the bar. The fabric and the
// frame are one fixed picture over the plain fills, so a wider share does not stretch them.
static double seat[model::kMarks];static bool seated,painted;static int held_mark=-1,lit_now=-2;   // seat: where a mark is drawn, 0..100
static int at(double v) {return kBarX+static_cast<int>(kBarW*v/100.0+0.5);}
static int lit_mark() {
    if(held_mark>=0)return held_mark;
    const int x=static_cast<int>(InterlockedCompareExchange(&hover_x,0,0)),y=static_cast<int>(InterlockedCompareExchange(&hover_y,0,0));
    if(const int tag=tag_at(x,y))return tag-1;
    int best=-1,far_off=23;
    if(y>=kBarY-kEdgeY && y<kBarY+kBarH+28)for(int i=0;i<model::kMarks;++i) {int d=x-static_cast<int>(InterlockedCompareExchange(&mark_x[i],0,0));d=d<0?-d:d;if(d<far_off) {far_off=d;best=i;}}
    return best;
}
static void bar_places() {
    double cut[model::kMarks+2]={0,0,0,0,100};for(int i=0;i<model::kMarks;++i)cut[i+1]=seat[i];
    const int lit=lit_mark();
    for(int i=0;i<=model::kMarks;++i) {
        const int wide=at(cut[i+1])-at(cut[i]);
        layout_client::ui_node_visible(w.pane,nPart0+i,wide>0 && painted?1:0);
        if(wide>0)place(nPart0+i,at(cut[i]),kBarY,wide);
        layout_client::ui_node_visible(w.pane,nName0+i,wide>=120?1:0);   // a narrow part: its number stands in the line below
        if(wide>=120)place(nName0+i,at(cut[i])+wide/2-100,kBarY+26,0);
    }
    int plate[model::kMarks];for(int i=0;i<model::kMarks;++i)plate[i]=at(cut[i+1]);
    model::spread(plate,kTagW-12,kBarX-10,kBarX+kBarW+10);   // marks close together: their plates move apart
    for(int i=0;i<model::kMarks;++i) {
        const int x=at(cut[i+1]);InterlockedExchange(&mark_x[i],at(static_cast<double>(model::mark(w.value,i))));InterlockedExchange(&tag_x[i],plate[i]);
        place(nMark0+i,x-kNeedleW/2,kBarY-kEdgeY,0);place(nTag0+i,plate[i]-kTagW/2,kBarY-kEdgeY-kTagH,0);
        place(nValue0+i,plate[i]-50,kBarY-kEdgeY-kTagH+6,0);
        layout_client::ui_node_visible(w.pane,nMark0+i,painted && i!=lit?1:0);layout_client::ui_node_visible(w.pane,nTag0+i,painted && i!=lit?1:0);
    }
    if(lit>=0) {place(nMarkLit,at(cut[lit+1])-kNeedleW/2,kBarY-kEdgeY,0);place(nTagLit,plate[lit]-kTagW/2,kBarY-kEdgeY-kTagH,0);}
    layout_client::ui_node_visible(w.pane,nMarkLit,painted && lit>=0?1:0);layout_client::ui_node_visible(w.pane,nTagLit,painted && lit>=0?1:0);
    lit_now=lit;
}
static void bar() {
    const bool on=w.tab_now==TCount;const model::Config &c=w.value;const model::Config d;
    for(int k=nPart0;k<nGold;++k)layout_client::ui_node_visible(w.pane,k,on && k!=nShine && (painted || k>=nValue0)?1:0);
    if(!on)layout_client::ui_node_visible(w.pane,nShine,0);
    for(int r=0;r<kBarRows;++r)layout_client::ui_show(w.row[r],on?0:1);
    InterlockedExchange(&grip,on?DMark:static_cast<int>(w.lines.size())>kRows?DScroll:DNone);
    if(!on) {seated=false;lit_now=-2;return;}
    if(!seated) {for(int i=0;i<model::kMarks;++i)seat[i]=model::mark(c,i);seated=true;}
    int cut[model::kMarks+2]={0,0,0,0,100};for(int i=0;i<model::kMarks;++i)cut[i+1]=model::mark(c,i);
    for(int i=0;i<=model::kMarks;++i)text(nName0+i,std::to_wstring(i)+L"개 "+percent(cut[i+1]-cut[i]));
    for(int i=0;i<model::kMarks;++i)text(nValue0+i,percent(cut[i+1]));
    bar_places();
    text(nZero,L"0%");text(nFull,L"100%");
    const auto shares=[](const model::Config &v,const wchar_t *head) {return std::wstring(head)+percent(v.count[3])+L" · 1개 "+percent(v.count[0])+L" · 2개 "+percent(v.count[1])+L" · 3개 "+percent(v.count[2]);};
    text(nSum,shares(c,L"개성 0개 ")+L"   ("+shares(d,L"원작 0개 ")+L")");
}
static void bar_frame() {   // every title frame with the 개성 수 page up
    if(w.tab_now!=TCount || !seated)return;
    bool moved=false;
    for(int i=0;i<model::kMarks;++i) {
        const double to=model::mark(w.value,i),by=to-seat[i];
        if(by==0.0)continue;
        seat[i]=by<0.05 && by>-0.05?to:seat[i]+by*0.3;moved=true;
    }
    if(moved || lit_mark()!=lit_now)bar_places();
    if(!painted)return;
    const int t=static_cast<int>(GetTickCount64()%5200),span=kBarW+kShineW,x=kBarX-kShineW+span*t/1700;   // 1.7 s across, then 3.5 s of rest
    const int left=(std::max)(x,kBarX),right=(std::min)(x+kShineW,kBarX+kBarW);
    const bool seen=t<1700 && right-left>8;
    layout_client::ui_node_visible(w.pane,nShine,seen?1:0);
    if(seen)place(nShine,left,kBarY,right-left);
}
static int clamp_top(int top) {return (std::max)(0,(std::min)(top,static_cast<int>(w.lines.size())-kRows));}
static void text(int node,const std::wstring &v) {layout_client::ui_node_text(w.pane,node,v.empty()?L" ":v.c_str());}
static void show() {
    make_lines();w.top=clamp_top(w.top);bar();
    for(int c=0;c<kTabs;++c)layout_client::ui_select(w.tab[c],c==w.tab_now?1:0);
    for(int r=0;r<kRows;++r) {
        const size_t k=static_cast<size_t>(w.top+r-first_row());const Line *l=r>=first_row() && k<w.lines.size()?&w.lines[k]:nullptr;
        if(r>=first_row())layout_client::ui_show(w.row[r],l?1:0);   // title1217-11: no black bars below the last line (as title1217-6)
        layout_client::ui_enable(w.row[r],l?1:0);layout_client::ui_select(w.row[r],l && l->on?1:0);
        const std::wstring cell[kCells]={l?l->name:std::wstring(),l?l->note:std::wstring(),l?l->value:std::wstring()};
        for(int i=0;i<kCells;++i)layout_client::ui_cell_text(w.row[r],i,cell[i].empty()?L" ":cell[i].c_str(),l && l->on?kInkChosen:kInk);
    }
    const int n=static_cast<int>(w.lines.size()),want=n<=kRows?-1:(w.top*(kTrackH-kGoldH)+(n-kRows)/2)/(n-kRows);
    if(want!=w.thumb) {   // hire1217-20: the gold box of the 명품 board, not the pale frame
        layout_client::ui_node_visible(w.pane,nTrack,want>=0?1:0);layout_client::ui_node_visible(w.pane,nGold,want>=0?1:0);
        if(want>=0)place(nGold,kTrackX,kTrackY+want,12);
        w.thumb=want;
    }
    const bool focus=w.focus>=0 && w.focus<n;
    text(nDesc,focus?w.lines[static_cast<size_t>(w.focus)].desc:w.tab_now==TCount?std::wstring(L"마커를 마우스로 끌거나, 아래 줄을 눌러 숫자로 넣습니다 · 네 유형 공통"):
        w.tab_now>=TType0 && w.tab_now<=TType3?std::wstring(kTypeNote[w.tab_now-TType0])+L" · 남녀 모두 있음 · 이 유형만 바뀝니다":
        std::wstring(L"줄을 눌러 바꿉니다 · 오른쪽 클릭이나 Esc로 닫습니다"));
    const bool dirty=changed();
    text(nHint,!w.note.empty()?w.note:dirty?std::wstring(L"바뀐 값이 있습니다 · 「적용」을 누르세요"):std::wstring(L"다음 달 후보부터 적용됩니다"));
    layout_client::ui_enable(w.save,dirty?1:0);
}
static bool build() {
    unsigned why=0,made=0,cells=0;
    Obj p=static_cast<Obj>(layout_client::ui_sublayout(nullptr,kName,static_cast<float>(kX),static_cast<float>(kY)));
    if(!p)why=3;
    else if(dword(p+0x130,0x10)!=static_cast<unsigned>(nNodes)) {why=4;layout_client::ui_show(p,0);}   // the bank lacks our body
    else {
        w.pane=p;
        auto make=[&](int node,int code,int style,int kind)->Obj {
            Obj c=static_cast<Obj>(layout_client::ui_button(p,node,style,kind));
            if(c) {layout_client::ui_click(c,&clicked,reinterpret_cast<void *>(static_cast<intptr_t>(code)));++made;}
            return c;
        };
        for(int c=0;c<kTabs;++c) {w.tab[c]=make(nTab0+c,cTab0+c,c==0?0x12:c==kTabs-1?0x14:0x13,1);if(w.tab[c])layout_client::ui_text(w.tab[c],kTabNames[c]);}
        for(int c=kTabs;c<kTabNodes;++c)layout_client::ui_node_visible(p,nTab0+c,0);   // the mod window has one more
        for(int r=0;r<kRows;++r) {
            w.row[r]=make(nRow0+r,cRow0+r,0x13,1);
            if(w.row[r]) {layout_client::ui_text(w.row[r],L" ");if(layout_client::ui_cells(w.row[r],kCell,kCells)==kCells)++cells;}
        }
        w.save=make(nSave,cSave,3,0);w.close=make(nClose,cClose,3,0);
        if(w.save)layout_client::ui_text(w.save,L"적용");
        if(w.close)layout_client::ui_text(w.close,L"뒤로");
        text(nTitle,L"고용무장 편집기");text(nState,L"모든 세이브 적용");
        {int at[2]={};fn<void(__fastcall *)(Obj,int *,int)>(GA(GA_92EE30))(p+0x130,at,nZero);base_x=at[0]-(kBarX-40);base_y=at[1]-(kBarY+kBarH+30);}
        {   // one load fills the texture all the pieces are cut from; the fills, marks and frame stay hidden when it fails (numbers and rows still work)
            const int r=layout_client::ui_node_image(p,nBarFrame,0x11,kBarArt);painted=r==0;seated=false;lit_now=-2;held_mark=-1;
            log_event("hire_bar_picture",static_cast<unsigned>(kBarArt),static_cast<unsigned>(r));
        }
        log_event("hire_bar_base",static_cast<unsigned>(base_x),static_cast<unsigned>(base_y));
        layout_client::ui_node_visible(p,nTrack,0);
        for(int k=0;k<kThumbs;++k)layout_client::ui_node_visible(p,nThumb0+k,0);   // the mod window's
        layout_client::ui_node_visible(p,nGold,0);
        if(layout_client::ui_activate(p)<0)why=5;
        else if(made!=static_cast<unsigned>(kTabs+kRows+2))why=6;
        else if(cells!=static_cast<unsigned>(kRows))why=7;
    }
    log_event("hire_window_build",why,made|(cells<<16),p?dword(p,0x40):0u);
    if(why) {if(p)layout_client::ui_show(p,0);w.pane=nullptr;return false;}
    w.built=true;w.thumb=-2;subscribe();
    return true;
}
static bool __cdecl is_open() {return w.open;}
static bool __cdecl ready() {return mod_features.hire_editor && InterlockedCompareExchange(&hire::installed,0,0)!=0;}
static bool __cdecl open(void *title) {
    Obj state=static_cast<Obj>(title);
    if(state!=w.state) {hold(false);w=Window();w.state=state;clear_queue();}
    if(w.broken || w.open || !ready())return false;
    layout_client::UiScope scope(kOwner);
    if(!scope.ok) {log_event("hire_window_no_owner");return false;}
    if(!w.built && !build()) {w.broken=true;return false;}
    if(!mod_ini_path(w.path,L"기능설정.ini")) {log_event("hire_window_no_ini");return false;}
    w.saved=w.value=hire_settings::load(w.path);
    w.note.clear();w.focus=-1;w.top=0;w.asked=w.pad=w.picking=w.repaint=false;
    InterlockedExchange(&wheel,0);clear_queue();layout_client::ui_show(w.pane,1);w.open=true;hold(true);show();
    log_event("hire_window_open",hire::traits_now(w.value,0),hire::traits_now(w.value,2));
    return true;
}
static void close(unsigned why) {
    if(!w.open)return;
    {layout_client::UiScope scope(kOwner);if(scope.ok && w.pane)layout_client::ui_show(w.pane,0);}
    w.open=false;hold(false);clear_queue();
    log_event("hire_window_close",why,changed()?1u:0u);
}
static void ask_close(unsigned why) {   // values not applied yet: the first press says so
    if(changed() && !w.asked) {w.asked=true;w.note=L"적용하지 않은 값이 있습니다 · 한 번 더 누르면 버립니다";return;}
    close(why);
}
static void apply() {
    if(!hire_settings::save(w.path,w.value)) {w.note=L"저장 못 함 (기능설정.ini 쓰기 실패)";log_event("hire_window_save",0);return;}
    const LONG generation=settings_live_signal::bump();   // after the whole section is written
    w.saved=w.value;w.note=L"적용했습니다 · 다음 달 후보부터";
    log_event("hire_window_save",1,static_cast<unsigned>(generation),w.value.resign?0u:1u);
    log_event("hire_window_traits",hire::traits_now(w.value,0),hire::traits_now(w.value,2));
}
static void pad(int row,int now,int low,int high,int op,int a,int b) {   // the original number pad under the pressed bar
    static int r[nNodes*5];int x=kX+900,y=kY+200;
    if(layout_client::ui_node_rects(w.pane,r,nNodes)>=nNodes && r[(nRow0+row)*5+2]>0) {
        const int *v=r+(nRow0+row)*5;x=(std::max)(8,(std::min)(v[0]+v[2]-302,1920-310));y=v[1]+v[3]+4;
        if(y+372>1072)y=(std::max)(8,v[1]-376);
    }
    const int type=w.tab_now-TType0;
    hold(false);   // the pad takes the number keys
    w.pad_frames=0;
    w.pad=unified_dialogs::number_pad_at(x,y,now,low,high,[op,a,b,type](bool ok,int v) {
        if(!w.open || !w.pad)return;
        w.pad=false;w.repaint=true;
        if(!ok)return;
        if(op==OMark)model::set_mark(w.value,a,v);else model::set_stat(w.value,type,a,b!=0,v);
    });
    if(!w.pad)w.note=L"숫자판을 열지 못했습니다";
    log_event("hire_window_pad",w.pad?1u:0u,static_cast<unsigned>(op),static_cast<unsigned>(now));
}
static bool drag_frame() {   // title frame: the taken mark or scroll box follows the mouse
    static int held=-1,start=0;static bool was=false;
    const LONG kind=InterlockedCompareExchange(&drag,0,0);
    if(!kind || kind!=InterlockedCompareExchange(&grip,0,0)) {held_mark=-1;if(was && w.tab_now==TCount)log_event("hire_mark_drag",static_cast<unsigned>(held+1),static_cast<unsigned>(held<0?0:model::mark(w.value,held)));was=false;held=-1;return false;}
    const int x=static_cast<int>(InterlockedCompareExchange(&drag_x,0,0)),from=static_cast<int>(InterlockedCompareExchange(&drag_from,0,0)),n=static_cast<int>(w.lines.size());
    was=true;
    if(kind==DScroll) {
        const int span=kTrackH-kGoldH,y=(std::max)(0,(std::min)(static_cast<int>(InterlockedCompareExchange(&drag_y,0,0))-kTrackY-kGoldH/2,span));
        const int top=clamp_top((y*(n-kRows)+span/2)/span);
        if(top==w.top)return false;
        w.top=top;return true;
    }
    if(held<0) {
        const int tag=static_cast<int>(InterlockedCompareExchange(&drag_tag,0,0));
        held=tag?tag-1:model::pick_mark(w.value,(from-kBarX)*100/kBarW,x-from);if(held<0)return false;
        held_mark=held;
        start=model::mark(w.value,held);w.focus=held;w.asked=false;w.note.clear();
    }
    const int moved=x-from,v=start+(moved*100+(moved<0?-kBarW/2:kBarW/2))/kBarW,before=model::mark(w.value,held);
    model::set_mark(w.value,held,v);
    return model::mark(w.value,held)!=before;
}
static void handle(int code) {
    if(code==cClose) {ask_close(1);return;}
    w.asked=false;w.note.clear();
    if(code==cSave) {if(changed())apply();return;}
    if(code>=cTab0 && code<cTab0+kTabs) {w.tab_now=code-cTab0;w.top=0;w.focus=-1;make_lines();return;}   // a row press of the same frame sees the new lines
    const int row=code-cRow0,k=w.top+row-first_row();
    if(row<first_row() || row>=kRows || k>=static_cast<int>(w.lines.size()))return;
    w.focus=k;
    const Line l=w.lines[static_cast<size_t>(k)];const model::Config d;model::Config &c=w.value;const int type=w.tab_now-TType0;
    switch(l.op) {
    case OMark:pad(row,model::mark(c,l.a),model::mark_low(c,l.a),model::mark_high(c,l.a),l.op,l.a,0);break;
    case OStat:pad(row,l.b?c.hi[type][l.a]:c.lo[type][l.a],1,100,l.op,l.a,l.b);break;
    case OResign:c.resign=!c.resign;break;
    case OPick:
        hold(false);
        if(hire_picker::open(c,l.a)) {w.picking=true;layout_client::ui_show(w.pane,0);}
        else w.note=L"개성 창을 열지 못했습니다";
        break;
    case OReset:
        if(l.a==0 || l.a==4)memcpy(c.count,d.count,sizeof(c.count));
        if(l.a==1 || l.a==4) {memcpy(c.lo,d.lo,sizeof(c.lo));memcpy(c.hi,d.hi,sizeof(c.hi));}
        if(l.a==2 || l.a==4)c.resign=d.resign;
        if(l.a==3 || l.a==4) {memcpy(c.on,d.on,sizeof(c.on));memcpy(c.prob,d.prob,sizeof(c.prob));}
        break;
    default:break;
    }
}
static void picker_back() {   // the list window closed and left its slot
    w.picking=false;w.note.clear();
    if(hire_picker::accepted) {
        memcpy(w.value.on,hire_picker::cfg.on,sizeof(w.value.on));memcpy(w.value.prob,hire_picker::cfg.prob,sizeof(w.value.prob));
        if(changed())w.note=L"개성을 골랐습니다 · 「적용」을 누르세요";
    }
    layout_client::UiScope scope(kOwner);
    if(!scope.ok) {close(5);return;}
    layout_client::ui_show(w.pane,1);clear_queue();InterlockedExchange(&wheel,0);w.top=0;w.focus=-1;hold(true);show();
}
static void __cdecl tick(void *title,unsigned phase,bool top) {
    if(!w.open)return;
    if(title!=w.state || phase!=0x13) {if(w.picking) {hire_picker::drop();w.picking=false;}close(2);return;}
    if(w.picking) {
        if(!hire_picker::finished)hire_picker::tick();
        else if(top && hire_picker::release())picker_back();
        return;
    }
    if(w.pad) {   // the pad's own callback ends this; the title on top for 2 s without one = the pad is gone
        w.pad_frames=top?w.pad_frames+1:0;
        if(w.pad_frames<120)return;
        w.pad=false;log_event("hire_window_pad_lost");
    }
    if(!top) {if(w.held)hold(false);return;}   // something of the game lies over the window (the pad closing)
    layout_client::UiScope scope(kOwner);
    if(!scope.ok) {close(5);return;}
    if(!w.held) {hold(true);clear_queue();w.repaint=true;}
    bool dirty=w.repaint;w.repaint=false;
    if(InterlockedExchange(&close_asked,0)) {ask_close(6);if(!w.open)return;dirty=true;}
    int codes[16];unsigned n=0;
    AcquireSRWLockExclusive(&qlock);n=queued;for(unsigned i=0;i<n;++i)codes[i]=queue[i];queued=0;ReleaseSRWLockExclusive(&qlock);
    for(unsigned i=0;i<n && w.open && !w.pad && !w.picking;++i) {handle(codes[i]);dirty=true;}
    if(!w.open)return;
    if(const LONG by=InterlockedExchange(&wheel,0)) {w.top=clamp_top(w.top+by);dirty=true;}
    if(drag_frame())dirty=true;
    if(dirty)show();
    bar_frame();
    if(w.held && GetTickCount64()-w.input_ms>60000) {layout_client::input_block(kInputOwner,1);w.input_ms=GetTickCount64();}   // lease 10 min
    Obj lit[kTabs+kRows+2];int k=0;
    for(Obj o:w.tab)lit[k++]=o;
    for(Obj o:w.row)lit[k++]=o;
    lit[k++]=w.save;lit[k++]=w.close;
    layout_client::ui_hover_reset(reinterpret_cast<void *const *>(lit),k);
}
static void __cdecl leave(void *title,void *next) {   // title leave 4FBB70: the pane goes while its parent still exists
    if(title!=w.state)return;
    if(w.picking)hire_picker::drop();
    if(w.built) {
        layout_client::UiScope scope(kOwner);
        const int n=scope.ok?layout_client::ui_release(kOwner,next):-1;
        log_event("hire_window_released",static_cast<unsigned>(n));
    }
    hold(false);w=Window();clear_queue();
}
static const hire_title_bridge::Window bridge={sizeof(hire_title_bridge::Window),&ready,&open,&is_open,&tick,&leave};
}
