#pragma once
// The 포위점령 helper's window: places, hit test and picture (encircle1218-03~06, look 1218-13). No game access;
// tests/encircle_panel_fixture.cpp checks the places and writes pictures of it. One design size (1080 lines), scaled by the screen height.
// Look (encircle1218-17, user 「게임내에서 너무 튀지않게」): flat ink, a double hairline of dull gold with notched corners and a dragon over the
// title, all from the user's own pictures (encircle_art.h; the lines are drawn here to stay sharp). Noto Sans KR (shipped with the mod), else 맑은 고딕.
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "encircle_art.h"
namespace encircle_panel {
enum Tab : int {Attack,Danger,Pick,kTabs};
enum Hit : int {None=0,Inside=1,Title,Close,Badge,TabAt=10,CountAt=20,PickMode=30,PickClear=31,Bar=40,RowAt=100};
enum Tone : int {Plain,Target,Take};   // the small mark in front of a row: land to encircle (orange), a region to take (the force colour)
struct Row {std::wstring text,right;Tone tone=Plain;};
struct Model {
    bool picking=true;COLORREF tint=RGB(176,148,96);   // tint: the colour of the force that takes the regions, as on the map
    int tab=Attack,count=0;      // count: 0 = one region, 1 = two regions
    int have[2][2]={};           // rows of [Attack, Danger][count], for the buttons' numbers
    int selected=-1,scroll=0,hover=0;
    std::vector<Row> rows;std::wstring note;
};
// kF: the margin; everything else is inside it.
constexpr int kF=14,kIn=318,kW=kIn+kF*2,kTitle=78,kTab=34,kSub=40,kRow=28,kRows=9,kNote=86,kBarW=10;
constexpr int kTabY=kF+kTitle,kSubY=kTabY+kTab,kListY=kSubY+kSub,kListH=kRow*kRows,kNoteY=kListY+kListH+8,kH=kNoteY+kNote+kF;
struct Size {int w,h;};
inline float scale(int screen_h) {return screen_h/1080.0f;}
inline int px(float k,int v) {return static_cast<int>(v*k+0.5f);}
inline Size size(float k) {return {px(k,kW),px(k,kH)};}
inline int max_scroll(const Model &m) {return (std::max)(0,static_cast<int>(m.rows.size())-kRows);}
// The grip of the scroll bar, design units from the list's top.
inline void grip(const Model &m,int &y,int &h) {
    const int n=static_cast<int>(m.rows.size()),most=max_scroll(m);
    h=n>kRows?(std::max)(28,kListH*kRows/n):kListH;
    y=most?(kListH-h)*(std::min)(m.scroll,most)/most:0;
}
inline int scroll_at(const Model &m,float y) {   // the scroll that puts the grip's top at y
    int at,h;grip(m,at,h);const int room=kListH-h,most=max_scroll(m);
    return room>0?(std::max)(0,(std::min)(most,static_cast<int>(y*most/room+0.5f))):0;
}
inline int hit(const Model &m,float k,int sx,int sy) {   // sx, sy: pixels from the window's corner
    const Size s=size(k);
    if(sx<0 || sy<0 || sx>=s.w || sy>=s.h)return None;
    const int x=static_cast<int>(sx/k),y=static_cast<int>(sy/k),in=x-kF;
    if(y<kTabY)return x>=kW-kF-34 && x<kW-kF && y>=kF && y<kF+34?Close:Title;
    if(in<0 || in>=kIn || y>=kH-kF)return Inside;
    if(y<kSubY)return TabAt+(std::min)(2,in*3/kIn);
    if(y<kListY)return (m.tab==Pick?PickMode:CountAt)+(in>=kIn/2?1:0);
    if(y<kListY+kListH) {
        if(in>=kIn-kBarW-10 && max_scroll(m))return Bar;
        const int i=(y-kListY)/kRow+m.scroll;
        return i<static_cast<int>(m.rows.size())?RowAt+i:Inside;
    }
    return Inside;
}
// The land that gets encircled is orange, the regions to take carry the colour of the force that takes them (user 2026-12-18); next to an
// orange, yellow or red force the land is violet, so the two never look alike.
inline COLORREF land_colour(COLORREF force) {
    const int off=std::abs(GetRValue(force)-255)+std::abs(GetGValue(force)-140)+std::abs(GetBValue(force)-32);
    return off<130?RGB(196,112,255):RGB(255,140,32);
}
inline const wchar_t *&face() {static const wchar_t *f=L"Noto Sans KR";return f;}
// Once, before the first picture: the mod's own font files for this process only; 맑은 고딕 when GDI does not give Noto afterwards.
inline bool load_fonts(const std::vector<std::wstring> &folders) {
    for(const std::wstring &d:folders) {
        if(GetFileAttributesW((d+L"NotoSansKR-Bold.ttf").c_str())==INVALID_FILE_ATTRIBUTES)continue;
        AddFontResourceExW((d+L"NotoSansKR-Regular.ttf").c_str(),FR_PRIVATE,nullptr);AddFontResourceExW((d+L"NotoSansKR-Bold.ttf").c_str(),FR_PRIVATE,nullptr);break;
    }
    HDC dc=CreateCompatibleDC(nullptr);if(!dc)return false;
    HFONT f=CreateFontW(-16,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,HANGUL_CHARSET,0,0,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Noto Sans KR");
    HGDIOBJ old=SelectObject(dc,f);wchar_t got[LF_FACESIZE]={};GetTextFaceW(dc,LF_FACESIZE,got);
    SelectObject(dc,old);DeleteObject(f);DeleteDC(dc);
    const bool noto=!wcsncmp(got,L"Noto Sans KR",12);
    if(!noto)face()=L"맑은 고딕";
    return noto;
}
// A DIB that code (gradients, pictures) and GDI (text) both write.
struct Canvas {
    HDC dc=nullptr;HBITMAP bmp=nullptr;HGDIOBJ old=nullptr;unsigned *bits=nullptr;int w,h;float k;HFONT normal,bold,title,small_;
    Canvas(int w_,int h_,float k_):w(w_),h(h_),k(k_) {
        BITMAPINFO i={};i.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);i.bmiHeader.biWidth=w;i.bmiHeader.biHeight=-h;i.bmiHeader.biPlanes=1;i.bmiHeader.biBitCount=32;
        dc=CreateCompatibleDC(nullptr);void *p=nullptr;bmp=dc?CreateDIBSection(dc,&i,DIB_RGB_COLORS,&p,nullptr,0):nullptr;bits=static_cast<unsigned *>(p);
        if(bmp)old=SelectObject(dc,bmp);
        const auto font=[&](int size_,int weight) {return CreateFontW(-(std::max)(10,px(k,size_)),0,0,0,weight,FALSE,FALSE,FALSE,HANGUL_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,face());};
        normal=font(15,FW_NORMAL);bold=font(15,FW_BOLD);title=font(20,FW_BOLD);small_=font(13,FW_NORMAL);
        if(dc)SetBkMode(dc,TRANSPARENT);
    }
    ~Canvas() {
        if(dc) {SelectObject(dc,GetStockObject(SYSTEM_FONT));if(old)SelectObject(dc,old);}
        DeleteObject(normal);DeleteObject(bold);DeleteObject(title);DeleteObject(small_);if(bmp)DeleteObject(bmp);if(dc)DeleteDC(dc);
    }
    Canvas(const Canvas &)=delete;Canvas &operator=(const Canvas &)=delete;
    void mix(int x,int y,float r,float g,float b,float a) {
        if(x<0 || y<0 || x>=w || y>=h || a<=0)return;
        unsigned &d=bits[y*w+x];const auto m=[&](int s,float v) {return static_cast<unsigned>((std::max)(0.0f,(std::min)(255.0f,(d>>s&255)*(1-a)+v*a+0.5f)))<<s;};
        d=m(16,r)|m(8,g)|m(0,b);
    }
    // Colour from the top (left) to the bottom (right); alpha the same way.
    void shade(int x,int y,int ww,int hh,COLORREF c0,COLORREF c1,float a0=1,float a1=1,bool across=false) {
        const int l=px(k,x),t=px(k,y),r=px(k,x+ww),b=(std::max)(t+1,px(k,y+hh));
        for(int j=t;j<b;++j)for(int i=l;i<r;++i) {
            const float f=across?(i-l+0.5f)/(r-l):(j-t+0.5f)/(b-t);
            mix(i,j,GetRValue(c0)*(1-f)+GetRValue(c1)*f,GetGValue(c0)*(1-f)+GetGValue(c1)*f,GetBValue(c0)*(1-f)+GetBValue(c1)*f,a0*(1-f)+a1*f);
        }
    }
    void frame(int x,int y,int ww,int hh,COLORREF c,float a=1) {
        const int l=px(k,x),t=px(k,y),r=px(k,x+ww)-1,b=px(k,y+hh)-1;
        const auto p=[&](int i,int j) {mix(i,j,GetRValue(c),GetGValue(c),GetBValue(c),a);};
        for(int i=l;i<=r;++i) {p(i,t);p(i,b);}
        for(int j=t+1;j<b;++j) {p(l,j);p(r,j);}
    }
    // A picture over design place x, y, ww, hh; u and v run through shape(fx, fy, u, v) -> alpha (fx, fy 0..1 in the place).
    template<class F> void picture(const encircle_art::Img &im,float x,float y,float ww,float hh,F shape) {
        const int l=static_cast<int>(x*k+0.5f),t=static_cast<int>(y*k+0.5f),r=static_cast<int>((x+ww)*k+0.5f),b=static_cast<int>((y+hh)*k+0.5f);
        for(int j=t;j<b;++j)for(int i=l;i<r;++i) {
            float c[3]={},a=0;
            for(int q=0;q<4;++q) {   // 2 x 2 samples a pixel, each between four picture points
                const float fx=(i-l+0.25f+0.5f*(q&1))/(r-l),fy=(j-t+0.25f+0.5f*(q>>1))/(b-t);float u=fx,v=fy;
                const float al=shape(fx,fy,u,v);a+=al*0.25f;
                const float sx=(std::max)(0.0f,(std::min)(im.w-1.001f,u*im.w-0.5f)),sy=(std::max)(0.0f,(std::min)(im.h-1.001f,v*im.h-0.5f));
                const int ix=static_cast<int>(sx),iy=static_cast<int>(sy);const float dx=sx-ix,dy=sy-iy;
                for(int s=0;s<3;++s) {
                    const auto at=[&](int xx,int yy) {return static_cast<float>(im.px[yy*im.w+xx]>>(16-8*s)&255);};
                    c[s]+=0.25f*((at(ix,iy)*(1-dx)+at(ix+1,iy)*dx)*(1-dy)+(at(ix,iy+1)*(1-dx)+at(ix+1,iy+1)*dx)*dy);
                }
            }
            mix(i,j,c[0],c[1],c[2],a);
        }
    }
    void text(const std::wstring &s,int x,int y,int ww,int hh,COLORREF c,HFONT f,UINT how) {
        GdiFlush();SelectObject(dc,f);
        const RECT at={px(k,x),px(k,y),px(k,x+ww),px(k,y+hh)};
        RECT r=at;SetTextColor(dc,c);DrawTextW(dc,s.c_str(),-1,&r,how|DT_NOPREFIX);GdiFlush();
    }
    void take(std::vector<unsigned> &out) {GdiFlush();out.assign(bits,bits+static_cast<size_t>(w)*h);for(unsigned &v:out)v|=0xFF000000u;}
};
constexpr COLORREF kGold=RGB(176,148,96),kText=RGB(214,209,198),kBright=RGB(238,222,184),kDim=RGB(142,138,128),kTop=RGB(25,27,30),kBase=RGB(23,24,28),
    kLine=RGB(58,58,58);
// Paints into pixels of size(): 0xAARRGGBB, opaque. false = GDI failed.
inline bool paint(const Model &m,float k,std::vector<unsigned> &out,Size &s) {
    s=size(k);
    Canvas c(s.w,s.h,k);if(!c.bits)return false;
    const UINT one=DT_SINGLELINE|DT_VCENTER;
    static std::vector<unsigned> still;static int still_w,still_h;   // the parts that never change (the slow pictures); one painting thread
    if(still_w==s.w && still_h==s.h)std::copy(still.begin(),still.end(),c.bits);
    else {
    c.shade(0,0,kW,kH,kTop,kBase);
    constexpr float wide=kW-24.0f,tall=wide*392.0f/1237.0f;   // the place it has in the user's card, inside the inner line
    c.picture(encircle_art::kHead,12,12,wide,tall,[](float fx,float fy,float &,float &) {
        const auto ease=[](float q) {q=(std::max)(0.0f,(std::min)(1.0f,q));return q*q*(3-2*q);};
        return ease(fx/0.12f)*ease((1-fy)/0.30f);});
    c.text(L"포위점령 도우미",kF+10,kF+8,200,36,kBright,c.title,one);
    c.shade(kF+6,kNoteY-5,kIn-12,1,kLine,kLine);
    c.frame(0,0,kW,kH,RGB(8,9,10));c.frame(11,11,kW-22,kH-22,kGold,0.55f);
    constexpr int o=8,n=8;   // the outer line steps in by n at each corner
    const auto h=[&](int x,int y,int ww) {c.shade(x,y,ww,1,kGold,kGold,0.75f,0.75f);};const auto v=[&](int x,int y,int hh) {c.shade(x,y,1,hh,kGold,kGold,0.75f,0.75f);};
    for(const int y:{o,kH-o-1})h(o+n,y,kW-2*(o+n));
    for(const int x:{o,kW-o-1})v(x,o+n,kH-2*(o+n));
    for(const int y:{o+n,kH-o-n-1}) {h(o,y,n);h(kW-o-n,y,n);}
    for(const int x:{o+n,kW-o-n-1}) {v(x,o,n);v(x,kH-o-n,n);}
    GdiFlush();still.assign(c.bits,c.bits+static_cast<size_t>(s.w)*s.h);still_w=s.w;still_h=s.h;
    }
    if(m.hover==Close)c.shade(kW-kF-32,kF+4,28,26,kBright,kBright,0.12f,0.12f);
    c.shade(kW-kF-25,kF+16,14,2,m.hover==Close?kBright:kText,m.hover==Close?kBright:kText);
    static const wchar_t *const names[kTabs]={L"공격",L"위험",L"직접 찍기"};
    for(int t=0;t<kTabs;++t) {
        const int x=kF+kIn*t/3,w=kF+kIn*(t+1)/3-x;const bool on=m.tab==t;
        c.shade(x,kTabY+kTab-1,w,1,kLine,kLine);
        if(on)c.shade(x+14,kTabY+kTab-2,w-28,2,kGold,kGold);
        else if(m.hover==TabAt+t)c.shade(x,kTabY,w,kTab-1,kBright,kBright,0.06f,0.06f);
        c.text(names[t],x,kTabY,w,kTab-2,on?kBright:kDim,on?c.bold:c.normal,one|DT_CENTER);
    }
    for(int i=0;i<2;++i) {
        const int w=(kIn-18)/2,x=kF+6+i*(w+6),y=kSubY+7,h=kSub-13;
        std::wstring label;bool on=false;
        if(m.tab==Pick) {label=i?L"모두 지우기":m.picking?L"지도 찍기 켜짐":L"지도 찍기 꺼짐";on=!i && m.picking;}
        else {label=(i?L"2곳 ":L"1곳 ")+std::wstring(m.tab==Attack?L"점령":L"뺏김")+L"  "+std::to_wstring(m.have[m.tab][i]);on=m.count==i;}
        const bool over=m.hover==(m.tab==Pick?PickMode:CountAt)+i;
        if(on || over)c.shade(x,y,w,h,kGold,kGold,on?0.20f:0.08f,on?0.20f:0.08f);
        c.frame(x,y,w,h,on?kGold:kLine,on?0.8f:1.0f);
        c.text(label,x,y,w,h,on?kBright:kDim,on?c.bold:c.normal,one|DT_CENTER);
    }
    const bool bar=max_scroll(m)>0;const int lx=kF+6,lw=kIn-12-(bar?kBarW+6:0);
    for(int i=0;i<kRows;++i) {
        const int at=i+m.scroll,y=kListY+i*kRow;
        if(at>=static_cast<int>(m.rows.size()))continue;
        const Row &r=m.rows[static_cast<size_t>(at)];const bool on=at==m.selected;
        if(on) {c.shade(lx,y,lw,kRow,kGold,kGold,0.22f,0.10f,true);c.shade(lx,y+4,2,kRow-8,kGold,kGold);}
        else if(m.hover==RowAt+at)c.shade(lx,y,lw,kRow,kBright,kBright,0.06f,0.06f);
        int x=lx+10;
        if(r.tone!=Plain) {{const COLORREF g=r.tone==Take?m.tint:land_colour(m.tint);c.shade(x,y+9,10,10,g,g);}x+=17;}
        c.text(r.text,x,y,lx+lw-84-x,kRow-1,on?kBright:kText,on?c.bold:c.normal,one|DT_END_ELLIPSIS);
        c.text(r.right,lx+lw-92,y,86,kRow-1,on?kBright:kDim,c.small_,one|DT_RIGHT);
    }
    if(bar) {
        int y,h;grip(m,y,h);const int x=kF+kIn-kBarW-5;
        c.shade(x+kBarW/2-1,kListY,2,kListH,kLine,kLine);
        const COLORREF g=m.hover==Bar?kBright:kGold;c.shade(x+1,kListY+y,kBarW-2,h,g,g);
    }
    c.text(m.note,kF+12,kNoteY+2,kIn-24,kNote-4,kText,c.small_,DT_WORDBREAK);
    c.take(out);return true;
}
// A slot of the game's colour tables (1A29690 the map's, 1A29590 the windows'): entry 60 is white, entry 0 says the byte order, which the game
// turns round at its start (331BF0): RRGGBBAA before, AABBGGRR after (red is the lowest byte; checked against the flags on the user's
// screenshot of 2026-12-18: slot 0 blue, 1 green, 2 red). False: not the table.
inline bool force_rgb(const unsigned (&t)[62],unsigned slot,COLORREF &c) {
    if(t[60]!=~0u || t[61]!=0 || slot>=60)return false;
    const bool low=(t[0]&255)==255,high=t[0]>>24==255;if(low==high)return false;
    const unsigned v=t[slot];c=low?RGB(v>>24,v>>16&255,v>>8&255):RGB(v&255,v>>8&255,v>>16&255);return true;
}
// The colour a force's border gets: its own hue, never so dark or grey that it drowns in the map.
inline COLORREF vivid(COLORREF c) {
    float v[3]={GetRValue(c)/255.0f,GetGValue(c)/255.0f,GetBValue(c)/255.0f};
    const float top=(std::max)(v[0],(std::max)(v[1],v[2]));
    if(top<0.05f)return RGB(205,205,210);
    for(float &x:v)x=top<0.82f?x*0.82f/top:x;
    const float grey=v[0]*0.3f+v[1]*0.59f+v[2]*0.11f,lift=(std::max)(0.0f,0.34f-grey);   // deep blue and red: a little white in it
    for(float &x:v)x=(std::min)(1.0f,x+lift*(1-x));
    return RGB(static_cast<int>(v[0]*255+0.5f),static_cast<int>(v[1]*255+0.5f),static_cast<int>(v[2]*255+0.5f));
}
inline float cover(float inside) {return (std::max)(0.0f,(std::min)(1.0f,inside+0.5f));}   // pixels inside the shape -> how much of the pixel
struct Over {   // one pixel built from layers, kept multiplied by its alpha (the blend of the draw)
    float c[3]={},a=0;
    void put(float r,float g,float b,float al) {const float v[3]={r,g,b};for(int i=0;i<3;++i)c[i]=c[i]*(1-al)+v[i]*al;a=a*(1-al)+al;}
    void put(COLORREF q,float al) {put(GetRValue(q),GetGValue(q),GetBValue(q),al);}
    unsigned pixel(float keep) const {
        const auto b=[&](float v) {return static_cast<unsigned>((std::max)(0.0f,(std::min)(255.0f,v*keep+0.5f)));};
        return b(a*255)<<24|b(c[0])<<16|b(c[1])<<8|b(c[2]);
    }
};
// One name on the map; number > 0: a gold-rimmed round number in front of it. Pixels multiplied by their alpha.
inline bool paint_label(const std::wstring &text,int number,COLORREF tint,float k,std::vector<unsigned> &out,Size &s) {
    RECT m={0,0,2000,0};
    {Canvas c(1,1,k);if(!c.bits)return false;SelectObject(c.dc,c.bold);DrawTextW(c.dc,text.c_str(),-1,&m,DT_CALCRECT|DT_SINGLELINE|DT_NOPREFIX);}
    const int d=px(k,34),left=number?d/2:0,in=number?d+px(k,5):px(k,12);
    s={in+static_cast<int>(m.right)+px(k,13),d};
    Canvas c(s.w,s.h,k);if(!c.bits)return false;
    const float h=26*k,r=h/2,cy=d*0.5f,round=d*0.5f;
    std::vector<float> keep(static_cast<size_t>(s.w)*s.h);
    for(int j=0;j<s.h;++j)for(int i=0;i<s.w;++i) {
        const float x=i+0.5f,y=j+0.5f-cy,mid=(std::max)(left+r,(std::min)(s.w-r,x)),pill=r-std::hypot(x-mid,y),ball=number?round-std::hypot(x-round,y):-9.0f;
        Over p;p.put(RGB(8,9,10),cover(pill));p.put(tint,cover(pill-1.2f*k)*0.95f);p.put(RGB(22,24,28),cover(pill-2.6f*k));
        if(number) {p.put(RGB(8,9,10),cover(ball));p.put(RGB(206,170,100),cover(ball-1.0f*k));p.put(RGB(20,20,22),cover(ball-3.4f*k));p.put(tint,cover(ball-4.6f*k)*0.45f);}
        const unsigned v=p.pixel(1);c.bits[j*s.w+i]=v&0xFFFFFF;keep[static_cast<size_t>(j)*s.w+i]=p.a;
    }
    const auto write=[&](const std::wstring &q,int x,int w,HFONT f) {
        GdiFlush();SelectObject(c.dc,f);
        RECT b={x+1,1,x+w+1,s.h+1};SetTextColor(c.dc,RGB(0,0,0));DrawTextW(c.dc,q.c_str(),-1,&b,DT_SINGLELINE|DT_CENTER|DT_VCENTER|DT_NOPREFIX|DT_NOCLIP);
        RECT a={x,0,x+w,s.h};SetTextColor(c.dc,RGB(250,244,230));DrawTextW(c.dc,q.c_str(),-1,&a,DT_SINGLELINE|DT_CENTER|DT_VCENTER|DT_NOPREFIX|DT_NOCLIP);GdiFlush();
    };
    write(text,in,static_cast<int>(m.right),c.bold);if(number)write(std::to_wstring(number),0,d,c.title);
    out.assign(c.bits,c.bits+static_cast<size_t>(s.w)*s.h);
    for(size_t i=0;i<out.size();++i)out[i]=(out[i]&0xFFFFFF)|static_cast<unsigned>(keep[i]*255+0.5f)<<24;
    return true;
}
// ---- the round button that hides behind the 패도 / 왕도 circle (user 2026-12-18 「초승달처럼 숨겨져있다가」).
// The game's bar there ends in a half circle: middle (kCapX, kCapY), radius kCapR in 1080-line units, measured on two screenshots of the
// user (710 and 1050 lines high, both within one unit). The mod draws over the game, so what would lie behind that cap is left out.
// The button is as large as that cap (user 2026-12-18), without a rod.
constexpr float kCapX=554.5f,kCapY=77.0f,kCapR=57.5f,kBallR=57.5f,kPeep=15.0f,kOver=7.0f;
constexpr float kBallBox=kBallR+1.5f;   // half of the picture of the button
// When the helper is open (user 2026-12-18 「마우스 갖다대면 나오게 바꾸고 자동으로 숨기지말자 아이콘 클릭해야 숨기게하자」): the mouse on the button
// opens it, or the first zoom out; only a click on the button or the window's own mark closes it, never the mouse leaving or a zoom in.
struct Toggle {
    bool open=false,by_hand=false,mute=false,far_out=false;   // by_hand: closed by a click, the zoom leaves it so; mute: not again before the mouse has left
    unsigned long long at=0;
    void zoom(bool out) {if(out && !far_out && !by_hand)open=true;far_out=out;}
    void mouse(bool on,bool ready,unsigned long long now) {   // ready: the button is all the way out
        if(!on)mute=false;
        else if(!open && !mute && ready) {open=true;by_hand=false;at=now;}
    }
    void close() {open=false;by_hand=mute=true;}
    void click(unsigned long long now) {   // on the button; a click that came with the hover means "open"
        if(!open) {open=true;by_hand=false;at=now;}
        else if(now-at>=400)close();
    }
};
inline float ball_x(float slide) {   // slide 0 hidden .. 1 out
    const float e=slide*slide*(3-2*slide),in=kCapX+kCapR+kPeep-kBallR,far_=kCapX+kCapR+kBallR-kOver;return in+(far_-in)*e;
}
// The button's opacity follows the game's panel: down at once, up no faster than 0.12 s from nothing (the panel can come back without a fade).
inline float dock_step(float now,float want,float passed) {
    want=(std::max)(0.0f,(std::min)(1.0f,want));
    return want<=now?want:(std::min)(want,now+(std::max)(0.0f,(std::min)(0.05f,passed))/0.12f);
}
inline bool on_badge(float x,float y,float slide) {   // screen place in design units
    const float b=ball_x(slide),dy=y-kCapY;
    if(std::hypot(x-kCapX,dy)<kCapR-3 || x<kCapX)return false;
    return std::hypot(x-b,dy)<kBallR+3;
}
inline bool on_cap(float x,float y) {return std::hypot(x-kCapX,y-kCapY)<kCapR+2;}   // 패도 and its half circle: the mouse there brings the button out too (a click stays the game's)
// The first x of the screen the button may be drawn at in this row: the half circle of the game lies over it.
inline float cap_edge(float y) {const float dy=y-kCapY;return std::fabs(dy)<kCapR?kCapX+std::sqrt(kCapR*kCapR-dy*dy):-1000.0f;}
inline void paint_badge(bool lit,float k,std::vector<unsigned> &out,Size &s) {
    s.w=s.h=static_cast<int>(2*kBallBox*k+0.5f);out.assign(static_cast<size_t>(s.w)*s.h,0);
    const float bx=s.w*0.5f/k;const encircle_art::Img &im=encircle_art::kIcon;const float light=lit?1.18f:1.0f;
    for(int j=0;j<s.h;++j)for(int i=0;i<s.w;++i) {
        const float x=(i+0.5f)/k,dy=(j+0.5f)/k-bx,ball=kBallR-std::hypot(x-bx,dy);
        if(ball<-1)continue;
        Over p;
        {
            p.put(RGB(14,9,8),cover(ball*k));
            float c[3]={};   // the user's picture, rim included; four samples a pixel
            for(int n4=0;n4<4;++n4) {
                const float q=2*(kBallR-0.6f),u=((x+((n4&1)-0.5f)*0.5f/k-bx)/q+0.5f)*im.w-0.5f,v=((dy+((n4>>1)-0.5f)*0.5f/k)/q+0.5f)*im.h-0.5f;
                const float su=(std::max)(0.0f,(std::min)(im.w-1.001f,u)),sv=(std::max)(0.0f,(std::min)(im.h-1.001f,v));
                const int ix=static_cast<int>(su),iy=static_cast<int>(sv);const float fx=su-ix,fy=sv-iy;
                for(int n=0;n<3;++n) {
                    const auto at=[&](int xx,int yy) {return static_cast<float>(im.px[yy*im.w+xx]>>(16-8*n)&255);};
                    c[n]+=((at(ix,iy)*(1-fx)+at(ix+1,iy)*fx)*(1-fy)+(at(ix,iy+1)*(1-fx)+at(ix+1,iy+1)*fx)*fy)*0.25f;
                }
            }
            p.put((std::min)(255.0f,c[0]*light),(std::min)(255.0f,c[1]*light),(std::min)(255.0f,c[2]*light),cover((ball-1.0f)*k));
        }
        out[static_cast<size_t>(j)*s.w+i]=p.pixel(1);
    }
}
}
