// Shared-overlay part of the mod (development/features.json shared-overlay): included once by native_auto_commands.inl in the
// Convenience unity build, before namespace auto_commands; officer_filter (무장 찾기) and pick_native (제외 고르기 창) publish to it.
#pragma once
#include <d3d11.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
// ---- local480: the code-drawn white search field (user 2026-12-09 「원작 ui에 검색창만 코드로」「제외무장 제외소속도시도 이것만 하얀색
// 검색창으로」「우리가 무장일람 창을 닫거나 출진에서 무장목록 고르는거 닫으면 같이 닫으면 되잖아」) ----
// Only the search field is drawn (GDI -> texture -> back buffer, the overlay row "delegate_panel"); every other part stays original.
// It closes with its window, not by a frame timeout (local468 drew until 500 ms after the last frame: 「늦게 닫혀」): at each present the
// draw reads the owning window's own visible bit (+0x40 bit 0, the bit officer_filter's frame reads) and its vtable; the pick window
// clears its slot in the same player frame that hides it. Clicks still go to the original nodes under the field.
// local488 (user 「시간차 코드 지우고 정확히 우측에 같이 뜨는 창이나 무장일람 이런게 사라지면 같이 꺼지게」「원작 디컴파일 코드를
// 확인하던지 … 대도서관도 찾아보고」): the original's own "may be shown" test is 871600 (대도서관 cycle notes: UI control updates call it
// after 87ABC0 every frame): a window is shown only while its flags +0x40 have both low bits set ((f & 3) == 3) and its parent (+0x8,
// set by 876940) passes the same test (the parent's answer cached at +0x10, -1 = not known). local485 tested bit 0 only; the 출진 list
// keeps bit 0 after it closes (local484/485 logs: every 출진 close came from the 100 ms timer, reason 1). The field now applies 871600's
// test to our panel and every window above it at each present, plus a vtable / parent link change (the window was destroyed or moved),
// and goes off in that same present. No timer (local484~485's 100 ms timer is gone). Logged on close: drawn_field_closed(slot, ms since
// publish, level<<4 | 2 vtable / 3 not shown / 4 parent changed; local489: 1 = the list's frames stopped).
// local489 (user 「무장일람처럼 어떤 단계 안거치로 무장창 띄우는것만 바로 해제하네. 출진이나 등용 전법서처럼무장 띄우는게 어디에
// 소속되어있으면 해제가 안돼」; local488 log: in 출진 / 등용 the list closed with every window of the chain still shown and linked, the
// field went off only 0.6 s .. 11.8 s later when our panel was destroyed): a list opened inside another screen is closed by the game
// without touching its flags: the game stops running that list (its per-frame update 2FD830 -> our frame hook, which publishes, is
// not called any more) and stops drawing it in the same frame. So the field is also tied to the list's own frames, counted in screen
// draws, not in milliseconds: it is drawn only while the list ran within the last kFramesLate presents (a list runs once per present;
// 3 allows one late update). Closing therefore takes at most 3 drawn frames (local484 took 110 ms by a clock, about 7 frames).
namespace drawn_field {
enum : int {SOfficerList=0,SPick=1,kSlots=2};
struct Slot {bool on=false;int x=0,y=0,w=0,h=0;std::wstring text,hint;bool focus=false;Obj watch=nullptr,watch_vt=nullptr;ULONGLONG at=0;LONG mark=0;Obj owner=nullptr,owner_vt=nullptr;bool owner_open=false;
    enum : unsigned {kChain=12};Obj chain[kChain]={},chain_vt[kChain]={},chain_up[kChain]={};unsigned chain_n=0;};
static SRWLOCK lock=SRWLOCK_INIT;
static Slot slot[kSlots];
static volatile LONG gen=1,any_on,presents;
// local490 (user 「원작이 저 무장창 뒤로 버튼 누를때 호출하는함수가 마우스 우클릭이나 바깥 클릭하면 호출하는거같은데 거기에 같이 끼워서
// 퇴장시키면 안돼?」, advice from Fable on the modal state machine): the back button, right click and decide all end the select dialog
// through its slot vt+0x190 = 6C1040 (exit value to +0x178), which calls 8637F0, the shared vt+0x198 of every officer list class
// (13AF608, 145C708 and 13F41A0 all hold 8637F0 there). 8637F0's first act is to clear bit 0x20 of the dialog's flags (+0x40), then
// it starts the close (vt+0x40, event 100). So the dialog (owner) is watched for that bit: set when published, clear now = closing,
// in the same frame the game begins to close it. A closed owner stays refused until its bit is set again (the dialog is reused).
enum : unsigned {kOwnerOpen=0x20};
static Obj closed_owner;   // under lock
enum : LONG {kFramesLate=3};
struct Tex {ID3D11Texture2D *t=nullptr;ID3D11Device *d=nullptr;unsigned w=0,h=0;LONG gen=0;DXGI_FORMAT f=DXGI_FORMAT_UNKNOWN;void release(){if(t)t->Release();t=nullptr;d=nullptr;w=h=0;}};
static Tex tex[kSlots];
// 글꼴 (user 2026-12-08 「맵에디터가 쓰던 글꼴 그 noto sans kr」): Noto Sans KR from AI_TacticsMod\fonts (FR_PRIVATE), else 맑은 고딕
static const wchar_t *face=L"Noto Sans KR";
static void load_fonts() {
    static bool tried;if(tried)return;tried=true;
    static const wchar_t *const files[2]={L"fonts\\NotoSansKR-Regular.ttf",L"distribution\\fonts\\NotoSansKR-Regular.ttf"};
    unsigned added=0;
    for(const wchar_t *f:files) {
        wchar_t path[MAX_PATH];
        if(mod_ini_path(path,f) && GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES && AddFontResourceExW(path,FR_PRIVATE,nullptr)>0)++added;
    }
    HDC dc=CreateCompatibleDC(nullptr);wchar_t got[LF_FACESIZE]={};
    HFONT f=CreateFontW(-16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,HANGUL_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,face);
    if(dc && f){HGDIOBJ o=SelectObject(dc,f);GetTextFaceW(dc,LF_FACESIZE,got);SelectObject(dc,o);}
    if(f)DeleteObject(f);if(dc)DeleteDC(dc);
    if(wcscmp(got,face))face=L"맑은 고딕";
    log_event("drawn_field_font",added,wcscmp(face,L"맑은 고딕")?1u:0u);
}
static void count_locked(){LONG n=0;for(const Slot &q:slot)if(q.on)n=1;InterlockedExchange(&any_on,n);}
static unsigned image_bytes;
static bool in_image(Obj p){return p>=image && p<image+image_bytes;}
static void read_chain(Slot &n) {   // UI thread: the watched window and its ancestors as they stand now
    if(!image_bytes)image_bytes=ga::image_size_of(reinterpret_cast<const unsigned char *>(image));
    n.chain_n=0;
    __try {
        Obj node=n.watch;
        while(node && n.chain_n<Slot::kChain) {
            Obj vt=pointer(node,0);if(!in_image(vt))break;
            const unsigned k=n.chain_n++;
            n.chain[k]=node;n.chain_vt[k]=vt;n.chain_up[k]=pointer(node,8);
            node=n.chain_up[k];
        }
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {}
}
// 871600's test on a window and its ancestors (read only; the original's +0x10 cache is not used)
static bool shown(Obj w) {
    if(!image_bytes)image_bytes=ga::image_size_of(reinterpret_cast<const unsigned char *>(image));
    __try {
        for(unsigned k=0;w && k<Slot::kChain;++k,w=pointer(w,8)) {if(!in_image(pointer(w,0)))return false;if((dword(w,0x40)&3)!=3)return false;}
        return true;
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
// UI thread: r = x, y, w, h (design px of the 1920x1080 UI); watch = the window whose visible bit the field follows (null: none)
static bool owner_bit(Obj w){__try{return w && (dword(w,0x40)&kOwnerOpen)!=0;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
static unsigned owner_flags(Obj w){__try{return w?dword(w,0x40):0u;}__except(EXCEPTION_EXECUTE_HANDLER){return 0u;}}
static void publish(int i,const int r[4],const std::wstring &text,const std::wstring &hint,bool focus,Obj watch,Obj owner=nullptr) {
    Slot n;n.on=r[2]>0 && r[3]>0;n.owner=owner;n.owner_vt=owner?pointer(owner,0):nullptr;n.owner_open=owner_bit(owner);n.x=r[0];n.y=r[1];n.w=r[2];n.h=r[3];n.text=text;n.hint=hint;n.focus=focus;
    n.watch=watch;n.watch_vt=watch?pointer(watch,0):nullptr;n.at=GetTickCount64();n.mark=InterlockedCompareExchange(&presents,0,0);read_chain(n);
    AcquireSRWLockExclusive(&lock);
    if(owner && owner==closed_owner){if(n.owner_open)closed_owner=nullptr;else n.on=false;}   // the dialog closed by 8637F0 and not reopened
    const Slot &o=slot[i];
    const bool changed=n.on!=o.on || n.x!=o.x || n.y!=o.y || n.w!=o.w || n.h!=o.h || n.text!=o.text || n.hint!=o.hint || n.focus!=o.focus || n.watch!=o.watch || n.owner!=o.owner || n.owner_open!=o.owner_open || n.chain_n!=o.chain_n || memcmp(n.chain,o.chain,sizeof(n.chain))!=0;
    const bool shown=n.on && !o.on;
    if(changed){slot[i]=n;InterlockedIncrement(&gen);}else{slot[i].at=n.at;slot[i].mark=n.mark;}
    count_locked();
    ReleaseSRWLockExclusive(&lock);
    if(shown)log_event("drawn_field_show",static_cast<unsigned>(i),1u,static_cast<unsigned>(r[0])|(static_cast<unsigned>(r[1])<<16));
    if(shown && owner){log_event("drawn_field_owner",static_cast<unsigned>(i),owner_flags(owner),static_cast<unsigned>(reinterpret_cast<uintptr_t>(n.owner_vt)-reinterpret_cast<uintptr_t>(image)));}
}
static void clear(int i) {
    AcquireSRWLockExclusive(&lock);
    const bool was=slot[i].on;if(was){slot[i].on=false;InterlockedIncrement(&gen);}
    count_locked();
    ReleaseSRWLockExclusive(&lock);
    if(was)log_event("drawn_field_show",static_cast<unsigned>(i),0u);
}
// A list window that has just opened (report1220-8): the game may build it at the address of the one that closed last, and a class that
// does not set bit 0x20 would stay refused for good.
static void fresh(Obj owner) {
    AcquireSRWLockExclusive(&lock);if(closed_owner==owner)closed_owner=nullptr;ReleaseSRWLockExclusive(&lock);
}
[[maybe_unused]] static unsigned state_of(int i,Obj owner) {   // diagnostics: 1 drawn, 2 refused as closed, 4 the owner's open bit
    AcquireSRWLockShared(&lock);const unsigned s=(slot[i].on?1u:0u)|(owner && closed_owner==owner?2u:0u);ReleaseSRWLockShared(&lock);
    return s|(owner_bit(owner)?4u:0u);
}
static bool active(){return InterlockedCompareExchange(&any_on,0,0)!=0;}
// present thread: 0 = every window of the chain still shown and linked; else level<<4 | 2 vtable / 3 hidden / 4 parent changed
static unsigned chain_down(const Slot &f) {
    __try {
        if(f.owner && f.owner_open && (pointer(f.owner,0)!=f.owner_vt || (dword(f.owner,0x40)&kOwnerOpen)==0))return 15u<<4|5;   // 8637F0 began the close
        for(unsigned k=0;k<f.chain_n;++k) {
            Obj node=f.chain[k];
            if(pointer(node,0)!=f.chain_vt[k])return k<<4|2;
            if((dword(node,0x40)&3)!=3)return k<<4|3;   // 871600: both low bits
            if(pointer(node,8)!=f.chain_up[k])return k<<4|4;
        }
        return 0;
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {return 2;}
}
// the field's pixels (BGRA): white box, gold edge (2 px while typing), grey magnifier, the word in ink or the hint in grey
static bool render(unsigned w,unsigned h,double s,const Slot &f,std::vector<unsigned> &px) {
    HDC dc=CreateCompatibleDC(nullptr);if(!dc)return false;
    BITMAPINFO info={};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=static_cast<LONG>(w);info.bmiHeader.biHeight=-static_cast<LONG>(h);
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;void *bits=nullptr;
    HBITMAP bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!bmp || !bits){if(bmp)DeleteObject(bmp);DeleteDC(dc);return false;}
    HGDIOBJ ob=SelectObject(dc,bmp);
    auto X=[s](double v){return static_cast<int>(v*s+0.5);};
    const int W=static_cast<int>(w),H=static_cast<int>(h);
    RECT all{0,0,W,H};
    HBRUSH edge=CreateSolidBrush(RGB(176,150,96));FillRect(dc,&all,edge);DeleteObject(edge);
    const int e=(std::max)(1,X(f.focus?3:2));
    RECT in{e,e,W-e,H-e};HBRUSH fill=CreateSolidBrush(RGB(253,252,248));FillRect(dc,&in,fill);DeleteObject(fill);
    const int cy=H/2,r=(std::max)(4,X(8)),mx=X(16);
    HPEN pen=CreatePen(PS_SOLID,(std::max)(1,X(2.5)),RGB(140,134,120));
    HGDIOBJ op=SelectObject(dc,pen),obr=SelectObject(dc,GetStockObject(NULL_BRUSH));
    Ellipse(dc,mx,cy-r-X(2),mx+2*r,cy+r-X(2));
    MoveToEx(dc,mx+2*r-X(3),cy+r-X(5),nullptr);LineTo(dc,mx+2*r+X(4),cy+r+X(2));
    SelectObject(dc,obr);SelectObject(dc,op);DeleteObject(pen);
    const bool empty=f.text.empty();
    // local484: the longer hint (정책 added) at 19
    HFONT font=CreateFontW(-(std::max)(10,X(empty?19:21)),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,HANGUL_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY,DEFAULT_PITCH,face);
    HGDIOBJ of=SelectObject(dc,font);SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,empty?RGB(150,144,130):RGB(46,40,30));
    RECT tr{mx+2*r+X(14),0,W-X(12),H};
    DrawTextW(dc,empty?f.hint.c_str():f.text.c_str(),-1,&tr,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
    GdiFlush();
    px.assign(static_cast<unsigned *>(bits),static_cast<unsigned *>(bits)+static_cast<size_t>(w)*h);
    for(auto &v:px)v|=0xff000000u;
    SelectObject(dc,of);DeleteObject(font);SelectObject(dc,ob);DeleteObject(bmp);DeleteDC(dc);
    return true;
}
static void draw_raw(ID3D11Device *device,ID3D11DeviceContext *context,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC &desc,bool rgba) {
    if(!active())return;
    const LONG pc=InterlockedIncrement(&presents);   // local489: one per drawn frame
    Slot copy[kSlots];
    AcquireSRWLockShared(&lock);for(int i=0;i<kSlots;++i)copy[i]=slot[i];ReleaseSRWLockShared(&lock);
    const LONG g=InterlockedCompareExchange(&gen,0,0);
    const double sc=desc.Height/1080.0,ox=(static_cast<double>(desc.Width)-1920.0*sc)/2.0;
    for(int i=0;i<kSlots;++i) {
        const Slot &f=copy[i];
        if(!f.on)continue;
        unsigned down=f.watch?chain_down(f):0;
        if(!down && f.watch && pc-f.mark>kFramesLate)down=1;   // local489: the list's own frames stopped (closed inside another screen)
        if(down) {   // the window closed: the slot goes off now (no more reads of that window, the gate falls)
            AcquireSRWLockExclusive(&lock);
            const bool was=slot[i].on && slot[i].watch==f.watch && (down!=1 || slot[i].mark==f.mark);if(was){slot[i].on=false;InterlockedIncrement(&gen);}
            if(was && (down&15u)==5)closed_owner=f.owner;
            count_locked();
            ReleaseSRWLockExclusive(&lock);
            if(was)log_event("drawn_field_closed",static_cast<unsigned>(i),static_cast<unsigned>(GetTickCount64()-f.at),down?down:1u);
            continue;
        }
        const int x=static_cast<int>(ox+f.x*sc+0.5),y=static_cast<int>(f.y*sc+0.5),w=static_cast<int>(f.w*sc+0.5),h=static_cast<int>(f.h*sc+0.5);
        if(w<=0 || h<=0 || x<0 || y<0 || x+w>static_cast<int>(desc.Width) || y+h>static_cast<int>(desc.Height))continue;
        Tex &t=tex[i];
        if(!t.t || t.d!=device || t.gen!=g || t.w!=static_cast<unsigned>(w) || t.h!=static_cast<unsigned>(h) || t.f!=desc.Format) {
            load_fonts();
            std::vector<unsigned> px;
            if(!render(static_cast<unsigned>(w),static_cast<unsigned>(h),sc,f,px))continue;
            if(rgba)for(auto &v:px)v=(v&0xff00ff00u)|((v&255u)<<16)|((v>>16)&255u);
            t.release();
            D3D11_TEXTURE2D_DESC td={};td.Width=static_cast<UINT>(w);td.Height=static_cast<UINT>(h);td.MipLevels=1;td.ArraySize=1;td.Format=desc.Format;
            td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;
            D3D11_SUBRESOURCE_DATA init={px.data(),static_cast<UINT>(w)*4,0};
            if(FAILED(device->CreateTexture2D(&td,&init,&t.t))){t.t=nullptr;continue;}
            t.d=device;t.w=static_cast<unsigned>(w);t.h=static_cast<unsigned>(h);t.f=desc.Format;t.gen=g;
        }
        context->CopySubresourceRegion(back,0,static_cast<UINT>(x),static_cast<UINT>(y),0,t.t,0,nullptr);
    }
}
static void draw(ID3D11Device *device,ID3D11DeviceContext *context,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC &desc,bool rgba) {
    __try {draw_raw(device,context,back,desc,rgba);}
    __except(EXCEPTION_EXECUTE_HANDLER) {InterlockedExchange(&any_on,0);}
}
}   // namespace drawn_field
