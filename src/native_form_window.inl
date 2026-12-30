// 「진형 규칙」 of the start menu (formrules1228, user 2026-12-28): the window over the fourteen formations of the original, for the games of the original scenarios. SAN14_ScenarioEditor.dll,
// second unit (scenario_editor_rows.cpp); the switch is the editor's. native_ccz_title.inl draws the row and calls the table at the end (service title.forms). The screen data are two layouts of
// our own (tools/form_window_layout.py), the buttons and words the game's; the hexes and the table are drawn over the finished frame. What it shows and does: form_window_model.h.
#include <d3d11.h>
#pragma push_macro("min")   // the model is written without the macros of windows.h, as the first unit has it
#pragma push_macro("max")
#undef min
#undef max
#include "form_window_model.h"
#include "form_window_picture.h"
#pragma pop_macro("max")
#pragma pop_macro("min")
namespace form_window {
namespace model=form_window_model;using namespace form_window_layout;
static const char kOwner[]="ccz_title",kInputOwner[]="form_rules";
using form_window_picture::Picture;using form_window_picture::draw_hexes;using form_window_picture::draw_table;
constexpr int kInk=4,kInkChosen=5,kAskCode=1000;
struct Window {
    Obj state=nullptr,pane=nullptr,ask=nullptr,button[ButtonCount]={},answer[AskButtonCount]={};
    bool built=false,broken=false,open=false,held=false,ask_up=false;
    model::State now;ULONGLONG input_ms=0;
};
static Window w;
static volatile LONG visible,subscribed,drawn_table,drawn_ask;   // read by the window procedure and by Present
struct Event {int kind,a,b;};   // 1 a button, 2 a key, 3 a hex, 4 a cell of the table, 5 leave
static SRWLOCK qlock=SRWLOCK_INIT;static Event queue[32];static unsigned queued;
static void push(Event e) {AcquireSRWLockExclusive(&qlock);if(queued<32)queue[queued++]=e;ReleaseSRWLockExclusive(&qlock);}
static void clear_queue() {AcquireSRWLockExclusive(&qlock);queued=0;ReleaseSRWLockExclusive(&qlock);}
static void __cdecl clicked(void *,void *ctx) {push({1,static_cast<int>(reinterpret_cast<intptr_t>(ctx)),0});}

// ---- the two pictures (form_window_picture.h) and what Present knows of them
static SRWLOCK plock=SRWLOCK_INIT;static model::State shown;static volatile LONG revision,faulted;
static void share(bool changed) {   // the frame of the menu: what Present draws from now on
    AcquireSRWLockExclusive(&plock);shown=w.now;ReleaseSRWLockExclusive(&plock);
    InterlockedExchange(&drawn_table,w.now.table?1:0);InterlockedExchange(&drawn_ask,w.now.asking?1:0);if(changed)InterlockedIncrement(&revision);
}
namespace screen {
static ID3D11Texture2D *texture;static ID3D11Device *device;static DXGI_FORMAT format;static Picture picture;
static void drop() {if(texture)texture->Release();texture=nullptr;device=nullptr;}
static void copy(ID3D11DeviceContext *to,ID3D11Texture2D *back,int x0,int y0,int x1,int y1) {   // of the picture
    if(x1<=x0 || y1<=y0)return;
    const D3D11_BOX box{static_cast<UINT>(x0),static_cast<UINT>(y0),0,static_cast<UINT>(x1),static_cast<UINT>(y1),1};
    to->CopySubresourceRegion(back,0,static_cast<UINT>(picture.x+x0),static_cast<UINT>(picture.y+y0),0,texture,0,&box);
}
static void draw(void *swap_chain) {
    IDXGISwapChain *chain=static_cast<IDXGISwapChain *>(swap_chain);DXGI_SWAP_CHAIN_DESC sd{};if(FAILED(chain->GetDesc(&sd)) || !sd.OutputWindow)return;
    DWORD pid=0;GetWindowThreadProcessId(sd.OutputWindow,&pid);if(pid!=GetCurrentProcessId())return;
    ID3D11Texture2D *back=nullptr;if(FAILED(chain->GetBuffer(0,__uuidof(ID3D11Texture2D),reinterpret_cast<void **>(&back))) || !back)return;
    D3D11_TEXTURE2D_DESC bd{};back->GetDesc(&bd);ID3D11Device *now=nullptr;back->GetDevice(&now);ID3D11DeviceContext *context=nullptr;if(now)now->GetImmediateContext(&context);
    const bool rgba=bd.Format==DXGI_FORMAT_R8G8B8A8_UNORM || bd.Format==DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    const bool bgra=bd.Format==DXGI_FORMAT_B8G8R8A8_UNORM || bd.Format==DXGI_FORMAT_B8G8R8A8_UNORM_SRGB || bd.Format==DXGI_FORMAT_B8G8R8X8_UNORM || bd.Format==DXGI_FORMAT_B8G8R8X8_UNORM_SRGB;
    if(context && (rgba || bgra) && bd.SampleDesc.Count==1) {
        const double scale=bd.Height/1080.0,ox=(bd.Width-1920.0*scale)/2.0;const LONG rev=InterlockedCompareExchange(&revision,0,0);
        if(!texture || device!=now || format!=bd.Format || picture.rev!=rev || picture.scale!=scale) {
            model::State s;AcquireSRWLockShared(&plock);s=shown;ReleaseSRWLockShared(&plock);
            Picture p;p.table=s.table;p.rev=rev;p.scale=scale;
            p.x=static_cast<int>(ox+(kX+(s.table?kTableX:kHexX))*scale+0.5);p.y=static_cast<int>((kY+(s.table?kTableY:kHexY))*scale+0.5);
            if(s.table)draw_table(s,scale,p);else draw_hexes(s,scale,p);
            drop();picture=std::move(p);format=bd.Format;
            if(!picture.px.empty()) {
                if(rgba)for(unsigned &v:picture.px)v=(v&0xff00ff00u)|((v&255u)<<16)|((v>>16)&255u);
                D3D11_TEXTURE2D_DESC td={};td.Width=static_cast<UINT>(picture.w);td.Height=static_cast<UINT>(picture.h);td.MipLevels=1;td.ArraySize=1;td.Format=bd.Format;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;
                const D3D11_SUBRESOURCE_DATA init={picture.px.data(),static_cast<UINT>(picture.w)*4,0};
                if(FAILED(now->CreateTexture2D(&td,&init,&texture)))texture=nullptr;
            }
            device=now;
        }
        if(texture && picture.x>=0 && picture.y>=0 && picture.x+picture.w<=static_cast<int>(bd.Width) && picture.y+picture.h<=static_cast<int>(bd.Height)) {
            const bool ask=InterlockedCompareExchange(&drawn_ask,0,0)!=0;   // the question lies over the picture: its place stays free
            const int ax=static_cast<int>(ox+kAskX*scale)-picture.x,ay=static_cast<int>(kAskY*scale)-picture.y,bx=ax+static_cast<int>(kAskW*scale)+1,by=ay+static_cast<int>(kAskH*scale)+1;
            for(int y=0;y<picture.h;) {   // lines that go equally far together
                int end=y+1;const bool under=ask && y>=ay && y<by;
                while(end<picture.h && picture.left[end]==picture.left[y] && picture.right[end]==picture.right[y] && (ask && end>=ay && end<by)==under)++end;
                const int l=picture.left[y],r=picture.right[y];
                if(under) {copy(context,back,l,y,(std::min)(r,ax),end);copy(context,back,(std::max)(l,bx),y,r,end);}else copy(context,back,l,y,r,end);
                y=end;
            }
        }
    }
    if(context)context->Release();
    if(now)now->Release();
    back->Release();
}
static void __cdecl present(void *chain,void *) {
    if(!InterlockedCompareExchange(&visible,0,0) || InterlockedCompareExchange(&faulted,0,0))return;
    __try {draw(chain);}
    __except(EXCEPTION_EXECUTE_HANDLER) {InterlockedExchange(&faulted,1);}
}
}

// ---- the mouse on the pictures and the keys (the window's thread: noted here, done in the frame of the menu)
static int __cdecl window_proc(void *window,unsigned message,uintptr_t wparam,intptr_t lparam,void *) {
    if(!InterlockedCompareExchange(&visible,0,0))return 0;
    switch(message) {
    case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:{
        RECT c{};if(InterlockedCompareExchange(&drawn_ask,0,0) || !window || !GetClientRect(static_cast<HWND>(window),&c) || c.bottom<=0)return 0;
        const double scale=c.bottom/1080.0,ox=(c.right-1920.0*scale)/2.0;
        const double x=(static_cast<short>(LOWORD(static_cast<DWORD>(lparam)))-ox)/scale-kX,y=static_cast<short>(HIWORD(static_cast<DWORD>(lparam)))/scale-kY;
        if(InterlockedCompareExchange(&drawn_table,0,0)) {int a=-1,d=-1;if(!model::pair_at(static_cast<int>(std::floor(x))-kTableX,static_cast<int>(std::floor(y))-kTableY,&a,&d))return 0;push({4,a,d});return 1;}
        const int cell=model::cell_at(x-kHexX,y-kHexY);if(cell<0)return 0;
        push({3,cell,0});return 1;
    }
    case WM_RBUTTONDOWN:return 1;
    case WM_RBUTTONUP:push({5,0,0});return 1;
    case WM_KEYDOWN:{
        unsigned k=static_cast<unsigned>(wparam);if(k==VK_PROCESSKEY)k=MapVirtualKeyW(static_cast<UINT>(lparam>>16&255),MAPVK_VSC_TO_VK);   // the Korean input method has it
        if(k>=VK_NUMPAD0 && k<=VK_NUMPAD9)k=k-VK_NUMPAD0+'0';
        if((k>='0' && k<='9') || k==VK_BACK || k==VK_DELETE || k==VK_TAB || k==VK_RETURN || k==VK_ESCAPE)push({2,static_cast<int>(k),0});
        return 1;
    }
    case WM_CHAR:return 1;
    default:return 0;
    }
}
static bool subscribe() {
    const San14LayoutApiV1 *api=layout_client::get();if(InterlockedCompareExchange(&subscribed,0,0))return true;
    if(!api || !api->overlay_subscribe || !api->wndproc_subscribe || api->wndproc_subscribe(&window_proc,nullptr)<0)return false;
    InterlockedExchange(&subscribed,1);if(api->overlay_subscribe(&screen::present,nullptr)<0)InterlockedExchange(&faulted,1);
    HWND front=GetForegroundWindow();DWORD pid=0;if(front)GetWindowThreadProcessId(front,&pid);
    if(front && pid==GetCurrentProcessId() && api->wndproc_bind)api->wndproc_bind(GetAncestor(front,GA_ROOT));
    return true;
}
static void hold(bool on) {   // the keys are ours only while nothing of the game lies over the window
    InterlockedExchange(&visible,on?1:0);if(w.held==on)return;
    w.held=on;layout_client::input_block(kInputOwner,on?1:0);w.input_ms=GetTickCount64();
}

// ---- the window
static void show() {
    const model::State &s=w.now;const uint8_t page=s.table?PTable:PMain;
    for(int i=0;i<TextCount;++i) {
        const Text &t=kTexts[i];const bool on=(t.page&page)!=0;layout_client::ui_node_visible(w.pane,t.node,on?1:0);
        if(on) {const std::wstring v=model::text_of(s,i);layout_client::ui_node_text(w.pane,t.node,v.empty()?L" ":v.c_str());}
    }
    for(int i=0;i<ButtonCount;++i) {
        const Button &b=kButtons[i];const bool on=(b.page&page)!=0;layout_client::ui_show(w.button[i],on?1:0);if(!on)continue;
        const model::Words v=model::words_of(s,i);
        if(b.cells) {layout_client::ui_cell_text(w.button[i],0,v.left.c_str(),v.on?kInkChosen:kInk);layout_client::ui_cell_text(w.button[i],1,v.right.c_str(),v.on?kInkChosen:kInk);}
        else layout_client::ui_text(w.button[i],v.left.c_str());
        if(b.kind)layout_client::ui_select(w.button[i],v.on?1:0);else layout_client::ui_enable(w.button[i],model::enabled(s,i)?1:0);
    }
    if(w.ask_up!=s.asking) {w.ask_up=s.asking;layout_client::ui_show(w.ask,s.asking?1:0);}
    share(true);
}
static bool build() {
    unsigned why=0,made=0,cells=0;
    const auto make=[&](Obj pane,const Button &b,int code)->Obj {
        Obj c=static_cast<Obj>(layout_client::ui_button(pane,b.node,b.style,b.kind));if(!c)return nullptr;
        layout_client::ui_click(c,&clicked,reinterpret_cast<void *>(static_cast<intptr_t>(code)));++made;
        if(b.cells) {layout_client::ui_text(c,L" ");cells+=layout_client::ui_cells(c,b.cell,b.cells)==b.cells;}
        return c;
    };
    const auto load=[&](const char *name,int x,int y,int nodes)->Obj {
        Obj p=static_cast<Obj>(layout_client::ui_sublayout(nullptr,name,static_cast<float>(x),static_cast<float>(y)));
        if(!p)why=3;else if(dword(p+0x130,0x10)!=static_cast<unsigned>(nodes)) {why=4;layout_client::ui_show(p,0);return nullptr;}   // the screen data are not ours
        return p;
    };
    w.pane=load(kName,kX,kY,kNodes);
    if(!why)w.ask=load(kAskName,kAskX,kAskY,kAskNodes);
    if(!why) {
        unsigned rows=0;for(int i=0;i<ButtonCount;++i) {w.button[i]=make(w.pane,kButtons[i],i);rows+=kButtons[i].cells!=0;}
        static const wchar_t *const words[AskButtonCount]={L"저장하고 닫기",L"저장하지 않고 닫기",L"계속 고치기"};
        for(int i=0;i<AskButtonCount;++i) {w.answer[i]=make(w.ask,kAskButtons[i],kAskCode+i);if(w.answer[i])layout_client::ui_text(w.answer[i],words[i]);}
        layout_client::ui_node_text(w.ask,kAskTexts[TAskText].node,L"저장하지 않은 값이 있습니다.");
        if(made!=static_cast<unsigned>(ButtonCount+AskButtonCount))why=6;
        else if(cells!=rows)why=7;
        else if(layout_client::ui_activate(w.pane)<0 || layout_client::ui_activate(w.ask)<0)why=5;   // the question last: it lies on top
        else if(!subscribe())why=8;
    }
    if(w.ask)layout_client::ui_show(w.ask,0);
    log_event("form_window_build",why,made|cells<<16,w.pane?dword(w.pane,0x40):0u);
    if(why) {if(w.pane)layout_client::ui_show(w.pane,0);return false;}
    w.built=true;return true;
}
static void read_state() {   // the numbers a formation may have and what another mod holds
    const EditorFormsState t=editor_forms_state();
    for(unsigned k=0;k<sedit::CommonStats;++k)w.now.cap[k]=t.cap[k];
    w.now.front_blocked=t.front_blocked;w.now.match_blocked=t.match_blocked;
}
static bool __cdecl is_open() {return w.open;}
static bool __cdecl ready() {return package_core::ensure_bound() && mod_features.scenario_editor && !mod_features.trace_original;}
static bool __cdecl open(void *title) {
    Obj state=static_cast<Obj>(title);if(state!=w.state) {hold(false);w=Window();w.state=state;clear_queue();}
    if(w.broken || w.open || !ready())return false;
    layout_client::UiScope scope(kOwner);if(!scope.ok) {log_event("form_window_no_owner");return false;}
    if(!w.built && !build()) {w.broken=true;return false;}
    w.now=model::State();editor_forms_load(w.now.saved);w.now.value=w.now.saved;read_state();
    w.ask_up=false;clear_queue();layout_client::ui_show(w.pane,1);w.open=true;show();hold(true);
    const bool plain=sedit::common_plain(w.now.saved);log_event("form_window_open",plain?0u:1u);return true;
}
static void close(unsigned why) {
    if(!w.open)return;
    hold(false);
    {layout_client::UiScope scope(kOwner);if(scope.ok) {if(w.ask)layout_client::ui_show(w.ask,0);if(w.pane)layout_client::ui_show(w.pane,0);}}
    w.open=false;clear_queue();log_event("form_window_close",why,model::changed(w.now)?1u:0u);
}
static bool save() {
    const bool ok=editor_forms_save(w.now.value);log_event("form_window_save",ok?1u:0u);
    if(!ok) {w.now.note=L"저장하지 못했습니다. AI_TacticsMod 폴더의 기능설정.ini에 쓸 수 없습니다.";return false;}
    w.now.saved=w.now.value;read_state();
    if(!w.now.front_blocked && !w.now.match_blocked)w.now.note=L"저장했습니다. 다음에 시작하거나 불러오는 게임부터 적용합니다.";
    return true;
}
static void act(model::Act a) {
    if(a==model::Save)save();
    else if(a==model::Close || (a==model::SaveClose && save()))close(1);
}
static void __cdecl tick(void *title,unsigned phase,bool top) {
    if(!w.open)return;
    if(title!=w.state || phase!=0x13) {close(2);return;}
    if(!top) {hold(false);return;}
    layout_client::UiScope scope(kOwner);if(!scope.ok) {close(5);return;}
    bool dirty=false;if(!w.held) {clear_queue();hold(true);dirty=true;}
    Event events[32];AcquireSRWLockExclusive(&qlock);const unsigned n=queued;for(unsigned i=0;i<n;++i)events[i]=queue[i];queued=0;ReleaseSRWLockExclusive(&qlock);
    for(unsigned i=0;i<n && w.open;++i) {
        const Event &e=events[i];dirty=true;model::State &s=w.now;
        if(e.kind==1)act(e.a>=kAskCode?model::answer(s,e.a-kAskCode):model::press(s,e.a));
        else if(e.kind==2)act(model::key(s,e.a));
        else if(e.kind==3)model::pick_cell(s,e.a);
        else if(e.kind==4)model::pick_pair(s,e.a,e.b);
        else if(s.edit>=0)act(model::key(s,model::KeyEscape));   // the right button leaves the number first
        else act(model::leave(s));
    }
    if(!w.open)return;
    if(dirty)show();
    if(GetTickCount64()-w.input_ms>60000) {layout_client::input_block(kInputOwner,1);w.input_ms=GetTickCount64();}
    void *lit[ButtonCount+AskButtonCount];int k=0;
    for(Obj o:w.button)lit[k++]=o;
    for(Obj o:w.answer)lit[k++]=o;
    layout_client::ui_hover_reset(lit,k);
}
static void __cdecl leave(void *title,void *next) {   // the start menu goes: before the game destroys its windows
    if(title!=w.state)return;
    hold(false);
    if(w.pane || w.ask) {layout_client::UiScope scope(kOwner);const int n=scope.ok?layout_client::ui_release(kOwner,next):-1;log_event("form_window_released",static_cast<unsigned>(n));}
    w=Window();clear_queue();
}
static const San14TitleFormsV1 service={sizeof(San14TitleFormsV1),&ready,&open,&is_open,&tick,&leave};
}
