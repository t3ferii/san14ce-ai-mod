// 등용 조언 (hireadv1218): the adviser beside an officer window of the recruit screen. The head follows the pointer late and at a distance
// inside a free area, his words come letter by letter and new words take their place at once (no queue), 수락 / 거절 go back to the caller.
// SAN14F_personnel.dll says what and where every frame (recruit_advice_bridge.h); with no call for kAliveMs everything is gone. Text,
// fonts, pipeline and the adviser's face are native_advisor_overlay.inl's (same unit, included right after it). While it is up the usual
// head and its messages wait: there are never two heads.
#include "advisor_companion.h"
#include "recruit_advice_bridge.h"
namespace briefing_overlay {
namespace companion {
static constexpr ULONGLONG kAliveMs=400;
struct State {Rect area{};std::wstring text;unsigned serial=0;bool buttons=false;ULONGLONG at=0;};
static SRWLOCK guard=SRWLOCK_INIT;
static State state;                             // under guard, as the next three
static advisor_messages::Typing typing;static unsigned typed_serial=~0u;
static Rect shown_box{};static unsigned shown_serial=~0u;static bool shown_buttons=false;   // the last frame, for the hit test
static unsigned pressed=0,pressed_serial=0;     // 1 수락, 2 거절; taken by the caller
static int armed_hit=0;static unsigned armed_serial=0;   // window procedure only
static volatile LONG64 alive_at;
static advisor_companion::Follow follow;static ULONGLONG moved_at;   // render thread, as the rest
static ID3D11Texture2D *text_texture;static ID3D11ShaderResourceView *text_view;
static std::wstring text_drawn;static int text_w=0,text_h=0;static bool text_buttons=false,text_srgb=false;
static std::vector<TypedLine> text_lines;
static bool active() {
    const LONG64 at=InterlockedCompareExchange64(&alive_at,0,0);
    return at && static_cast<LONG64>(GetTickCount64())-at<=static_cast<LONG64>(kAliveMs) && !flag(&duel_hide) && !scenario_editor_link::active();
}
bool needs_draw() {return active();}
static void __cdecl show(const recruit_advice_bridge::View *v) {
    if(!v || v->size<sizeof(*v))return;
    const ULONGLONG now=GetTickCount64();
    AcquireSRWLockExclusive(&guard);
    if(!state.at)typed_serial=~0u;
    state.area={v->area[0],v->area[1],v->area[2],v->area[3]};state.text=v->text?v->text:L"";state.serial=v->serial;state.buttons=v->buttons;
    state.at=now;
    ReleaseSRWLockExclusive(&guard);
    InterlockedExchange64(&alive_at,static_cast<LONG64>(now));
}
static void __cdecl hide() {
    if(!InterlockedExchange64(&alive_at,0))return;
    AcquireSRWLockExclusive(&guard);state=State{};shown_serial=~0u;pressed=0;ReleaseSRWLockExclusive(&guard);
    InterlockedExchange(&block_buttons,0);
}
static unsigned __cdecl take(uint32_t serial) {
    AcquireSRWLockExclusive(&guard);const unsigned p=pressed_serial==serial?pressed:0;if(p)pressed=0;ReleaseSRWLockExclusive(&guard);return p;
}
static void release() {drop(text_view);drop(text_texture);text_drawn.clear();text_w=0;}
// 1 수락, 2 거절, 3 the words. Under guard.
static int hit_at(float x,float y) {
    if(shown_serial!=state.serial || !shown_box.contains(x,y))return 0;
    return shown_buttons && advisor_companion::button(shown_box,true).contains(x,y)?1:shown_buttons && advisor_companion::button(shown_box,false).contains(x,y)?2:3;
}
bool input(HWND hwnd,UINT message,WPARAM,LPARAM lparam) {
    if(!active()) {if(armed_hit){armed_hit=0;InterlockedExchange(&block_buttons,0);}return false;}
    if(message!=WM_LBUTTONDOWN && message!=WM_LBUTTONDBLCLK && message!=WM_LBUTTONUP && message!=WM_MOUSEMOVE)return false;
    RECT client{};GetClientRect(hwnd,&client);float x=0,y=0;
    const bool mapped=client_point(static_cast<short>(LOWORD(lparam)),static_cast<short>(HIWORD(lparam)),client.right,client.bottom,unified_overlay::buffer_width,unified_overlay::buffer_height,x,y);
    AcquireSRWLockExclusive(&guard);
    const int hit=mapped?hit_at(x,y):0;const unsigned serial=state.serial;bool consume=hit!=0;
    if(message==WM_LBUTTONUP) {
        if(armed_hit && armed_hit==hit && armed_serial==serial) {
            if(hit==3)typing.finish();else {pressed=static_cast<unsigned>(hit);pressed_serial=serial;}
        }
        consume=consume || armed_hit!=0;armed_hit=0;
    } else if(message!=WM_MOUSEMOVE){armed_hit=hit;armed_serial=serial;}
    const bool block=hit!=0 || armed_hit!=0;
    ReleaseSRWLockExclusive(&guard);
    InterlockedExchange(&block_buttons,block?1:0);   // the game reads its buttons through DirectInput: nothing under the words is clicked
    return consume;
}
static bool raster_text(ID3D11DeviceContext *c,const std::wstring &text,int w,bool buttons) {
    if(text_view && text==text_drawn && w==text_w && buttons==text_buttons && text_srgb==srgb_target)return true;
    if(text_srgb!=srgb_target)release();
    HDC dc=CreateCompatibleDC(nullptr);if(!dc)return false;
    auto oldfont=SelectObject(dc,cached_font(dc,0));
    TEXTMETRICW tm{};GetTextMetricsW(dc,&tm);const int pitch=(std::max)(20,static_cast<int>(tm.tmHeight)+6);
    std::vector<std::wstring> lines=wrap_text(dc,text,w-44);
    if(lines.size()>9){lines.resize(9);lines.back()+=L"…";}
    const int body=(std::max)(buttons?44:72,static_cast<int>(lines.size())*pitch+28),h=body+(buttons?46:0);
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;
    bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    void *bits=nullptr;HBITMAP bm=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!bm){SelectObject(dc,oldfont);DeleteDC(dc);return false;}auto old=SelectObject(dc,bm);
    auto rgb=[](unsigned v){return RGB((v>>16)&255,(v>>8)&255,v&255);};
    auto frame=[&](RECT r,unsigned fill,int radius){HPEN pen=CreatePen(PS_SOLID,1,rgb(look::kGoldBorder));HBRUSH brush=CreateSolidBrush(rgb(fill));
        auto op=SelectObject(dc,pen),ob=SelectObject(dc,brush);RoundRect(dc,r.left,r.top,r.right,r.bottom,radius,radius);
        SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(brush);DeleteObject(pen);};
    RECT full{0,0,w,h};HBRUSH fill=CreateSolidBrush(rgb(look::kPanelBottom));FillRect(dc,&full,fill);DeleteObject(fill);
    frame({1,1,w-1,h-1},look::kPanelBottom,14);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,rgb(look::kText));
    const int top=(body-static_cast<int>(lines.size())*pitch)/2;std::vector<TypedLine> typed;
    for(size_t i=0;i<lines.size();++i) {
        RECT r{22,top+static_cast<int>(i)*pitch,w-22,top+static_cast<int>(i+1)*pitch};
        DrawTextW(dc,lines[i].c_str(),static_cast<int>(lines[i].size()),&r,DT_LEFT|DT_SINGLELINE|DT_NOPREFIX);
        typed.push_back(typed_line(dc,lines[i],22,static_cast<int>(r.top),pitch));
    }
    if(buttons) {
        SelectObject(dc,cached_font(dc,2));SetTextColor(dc,rgb(look::kTitle));
        for(const bool accept:{true,false}) {
            const Rect b=advisor_companion::button({0,0,static_cast<float>(w),static_cast<float>(h)},accept);
            RECT r{static_cast<LONG>(b.x),static_cast<LONG>(b.y),static_cast<LONG>(b.x+b.w),static_cast<LONG>(b.y+b.h)};
            frame(r,look::kButtonFill,8);DrawTextW(dc,accept?L"수락":L"거절",-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
        }
    }
    const bool ok=upload(c,text_texture,text_view,static_cast<unsigned>(w),static_cast<unsigned>(h),static_cast<const unsigned *>(bits));
    SelectObject(dc,oldfont);SelectObject(dc,old);DeleteObject(bm);DeleteDC(dc);
    if(ok){text_drawn=text;text_w=w;text_h=h;text_buttons=buttons;text_srgb=srgb_target;text_lines.swap(typed);}
    return ok;
}
void draw(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC &desc) {
    if(!active()){follow.placed=false;return;}
    if(!initialize(d))return;
    install_mouse_filter();follow_target(desc);take_face_offer(d,c);
    if((!flag(&portrait_captured) || !portrait_view) && !avatar_view) {
        enter_model_lock(true);const Model now_model=model;leave_model_lock(true);
        if(!raster(c,now_model,Layer::Avatar))return;
    }
    AcquireSRWLockShared(&guard);const State s=state;ReleaseSRWLockShared(&guard);
    if(!s.at)return;
    const double scale=(std::min)(desc.Width/1920.0,desc.Height/1080.0),ox=(desc.Width-1920*scale)/2,oy=(desc.Height-1080*scale)/2;
    const ULONGLONG now=GetTickCount64();
    // The pointer itself, not the last window message: the game takes the moves over its own windows.
    POINT p{};float px=0,py=0;RECT client{};HWND hwnd=unified_overlay::bound_window();
    const bool pointed=hwnd && GetCursorPos(&p) && ScreenToClient(hwnd,&p) && GetClientRect(hwnd,&client) &&
        client_point(p.x,p.y,client.right,client.bottom,static_cast<int>(desc.Width),static_cast<int>(desc.Height),px,py);
    if(now-moved_at>1000)follow.placed=false;   // another window opened since
    const bool words=!s.text.empty() && raster_text(c,s.text,static_cast<int>(advisor_companion::box_width(s.area)),s.buttons);
    follow.advance(advisor_companion::head_area(s.area,words?static_cast<float>(text_h):0.0f),s.area.contains(px,py),pointed,px,py,(now-moved_at)/1000.0);moved_at=now;
    const Rect box=words?advisor_companion::box(s.area,follow.x,follow.y,static_cast<float>(text_h)):Rect{};
    const size_t total=words?letters(text_lines):0;size_t shown=0;
    AcquireSRWLockExclusive(&guard);
    if(typed_serial!=s.serial){typed_serial=s.serial;typing.start(total,now);}
    typing.advance(now,false);shown=typing.shown();
    shown_box=box;shown_serial=words?s.serial:~0u;shown_buttons=words && s.buttons;
    ReleaseSRWLockExclusive(&guard);
    const unsigned black=0xff000000u,gold=0xffb79960u,fill=0xff000000u|look::kPanelBottom;
    if((!shadow_view && !upload(c,shadow_texture,shadow_view,1,1,&black)) || (!ring_view && !upload(c,ring_texture,ring_view,1,1,&gold)) ||
       (!cover_view && !upload(c,cover_texture,cover_view,1,1,&fill)))return;
    ID3D11RenderTargetView *target=nullptr;if(FAILED(d->CreateRenderTargetView(back,nullptr,&target)))return;
    {
        PipelineState saved(c);bind_pipeline(c,target);
        const Rect face{follow.x-44,follow.y-44,88,88};
        quad({face.x-6,face.y-4,100,100},scale,ox,oy,-2,.28f,shadow_view);
        quad({face.x-2,face.y-2,92,92},scale,ox,oy,46,.8f,ring_view);
        quad(face,scale,ox,oy,44,1,flag(&portrait_captured) && portrait_view?portrait_view:avatar_view);
        if(words) {
            quad(box,scale,ox,oy,12,1,text_view);
            if(shown<total)cover_letters(text_lines,shown,box,scale,ox,oy);
        }
        drawing_context=nullptr;
    }
    target->Release();
}
static const recruit_advice_bridge::Companion table={sizeof(recruit_advice_bridge::Companion),&show,&hide,&take};
#ifndef SPLIT_PACKAGE
[[maybe_unused]] static const bool bound=(recruit_advice_bridge::companion=&table,true);
#endif
}
static bool companion_active() {return companion::active();}
static void companion_release() {companion::release();}
}
