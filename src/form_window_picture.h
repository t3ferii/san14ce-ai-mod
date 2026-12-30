#pragma once
// The two pictures of the 「진형 규칙」 window (formrules1228): the hexes around a troop and the table of 상성, drawn with GDI. The colours and sizes are those of the approved design
// (development/proposals/form_rules_title/explorer/make.py). No game, no screen: tests/form_window_fixture.cpp draws them too.
#include <windows.h>
#include <cmath>
#include <vector>
#include "form_window_model.h"
namespace form_window_picture {
namespace model=form_window_model;using namespace form_window_layout;
struct Picture {int x=0,y=0,w=0,h=0;bool table=false;std::vector<unsigned> px;std::vector<int> left,right;LONG rev=0;double scale=0;};   // left, right: of each line, what is drawn
inline const wchar_t *serif() {   // the letters of the game's own windows look like these
    static const wchar_t *face;if(face)return face;
    HDC dc=GetDC(nullptr);face=L"맑은 고딕";
    for(const wchar_t *name:{L"Noto Serif KR",L"함초롬바탕",L"바탕"}) {
        bool have=false;LOGFONTW f{};f.lfCharSet=DEFAULT_CHARSET;wcscpy_s(f.lfFaceName,name);
        EnumFontFamiliesExW(dc,&f,[](const LOGFONTW *,const TEXTMETRICW *,DWORD,LPARAM p)->int{*reinterpret_cast<bool *>(p)=true;return 0;},reinterpret_cast<LPARAM>(&have),0);
        if(have) {face=name;break;}
    }
    ReleaseDC(nullptr,dc);return face;
}
struct Sheet {   // drawn larger and made smaller, so the edges are smooth
    HDC dc=nullptr;HBITMAP bmp=nullptr;HGDIOBJ was=nullptr;unsigned *bits=nullptr;int w=0,h=0,times=1;double k=1;HFONT fonts[4]={};
    Sheet(int width,int height,double scale,int more):w(static_cast<int>(width*scale+0.5)),h(static_cast<int>(height*scale+0.5)),times(more),k(scale*more) {
        BITMAPINFO info={};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=w*times;info.bmiHeader.biHeight=-h*times;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
        dc=CreateCompatibleDC(nullptr);void *p=nullptr;bmp=dc?CreateDIBSection(dc,&info,DIB_RGB_COLORS,&p,nullptr,0):nullptr;bits=static_cast<unsigned *>(p);
        if(bmp && bits) {was=SelectObject(dc,bmp);SetBkMode(dc,TRANSPARENT);SelectObject(dc,GetStockObject(NULL_PEN));}
    }
    ~Sheet() {for(HFONT f:fonts)if(f)DeleteObject(f);if(was)SelectObject(dc,was);if(bmp)DeleteObject(bmp);if(dc)DeleteDC(dc);}
    Sheet(const Sheet &)=delete;Sheet &operator=(const Sheet &)=delete;
    int at(double v) const {return static_cast<int>(v*k+0.5);}
    void polygon(const POINT *p,int n,COLORREF c) {HBRUSH b=CreateSolidBrush(c);HGDIOBJ o=SelectObject(dc,b);Polygon(dc,p,n);SelectObject(dc,o);DeleteObject(b);}
    void hexagon(double x,double y,double r,COLORREF c) {POINT p[6];for(int i=0;i<6;++i) {const double a=i*3.14159265358979/3;p[i]={at(x+r*std::cos(a)),at(y+r*std::sin(a))};}polygon(p,6,c);}
    void box(double x,double y,double wide,double high,COLORREF c) {RECT r{at(x),at(y),at(x+wide),at(y+high)};HBRUSH b=CreateSolidBrush(c);FillRect(dc,&r,b);DeleteObject(b);}
    void word(double x,double y,const std::wstring &t,int font,int px,COLORREF c) {
        if(!fonts[font])fonts[font]=CreateFontW(-at(px),0,0,0,FW_BOLD,FALSE,FALSE,FALSE,HANGUL_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,serif());
        HGDIOBJ o=SelectObject(dc,fonts[font]);SetTextColor(dc,c);RECT r{at(x-100),at(y-40),at(x+100),at(y+40)};DrawTextW(dc,t.c_str(),-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);SelectObject(dc,o);
    }
    void finish(Picture &p) {   // the mean of each group of dots; a dot nobody drew on (0) stays the screen's
        GdiFlush();p.w=w;p.h=h;p.px.assign(static_cast<size_t>(w)*h,0);p.left.assign(h,w);p.right.assign(h,0);
        for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
            unsigned r=0,g=0,b=0,n=0;
            for(int j=0;j<times;++j)for(int i=0;i<times;++i) {const unsigned v=bits[static_cast<size_t>(y*times+j)*(w*times)+x*times+i]&0xFFFFFF;if(!v)continue;++n;r+=v>>16;g+=v>>8&255;b+=v&255;}
            if(n*2<static_cast<unsigned>(times*times) || !n) {p.px[static_cast<size_t>(y)*w+x]=0xFF16150F;continue;}   // between two hexes: as dark as the window
            p.px[static_cast<size_t>(y)*w+x]=0xFF000000u|(r/n)<<16|(g/n)<<8|b/n;
            if(x<p.left[y])p.left[y]=x;
            p.right[y]=x+1;
        }
    }
};
inline void draw_hexes(const model::State &s,double scale,Picture &p) {
    const unsigned form=model::chosen(s);facing::Own own;const facing::Rule *r=sedit::common_front(s.value,form,own);if(!r)return;
    Sheet d(kHexW,kHexH,scale,scale>1.5?2:3);if(!d.bits)return;
    const auto cell=[&](model::Spot at,COLORREF fill,COLORREF edge,double line){d.hexagon(at.x,at.y,kHexR-2,edge);d.hexagon(at.x,at.y,kHexR-2-line,fill);};
    for(int i=0;i<facing::CellsAround;++i) {
        const model::Spot at=model::spot_of(i);const bool hit=r->attack[i]=='1';const int z=r->zone[i]=='s'?1:r->zone[i]=='r'?2:0;
        static const COLORREF plain[]={RGB(38,37,28),RGB(64,53,20),RGB(22,44,82)},edge[]={RGB(96,92,74),RGB(214,176,48),RGB(58,132,232)};static const wchar_t *const name[]={L"앞",L"옆",L"뒤"};
        cell(at,hit?RGB(150,34,30):plain[z],edge[z],z?3:1.5);
        d.word(at.x,at.y-(hit?11:0),name[z],0,21,hit || z?RGB(236,226,200):RGB(150,142,118));if(hit)d.word(at.x,at.y+14,L"공격",1,17,RGB(255,222,150));
    }
    const model::Spot c{kHexW/2.0,kHexH/2.0};cell(c,RGB(226,214,180),RGB(214,176,92),3);
    const POINT up[3]={{d.at(c.x),d.at(c.y-34)},{d.at(c.x+12),d.at(c.y-15)},{d.at(c.x-12),d.at(c.y-15)}};d.polygon(up,3,RGB(153,45,12));
    d.word(c.x,c.y+8,sedit::common_name(form),2,23,RGB(42,32,22));d.finish(p);
}
inline void draw_table(const model::State &s,double scale,Picture &p) {
    Sheet d(kTableW,kTableH,scale,scale>1.5?1:2);if(!d.bits)return;
    d.box(0,0,kTableW,kTableH,RGB(92,86,64));
    for(int a=-1;a<model::Places;++a)for(int b=-1;b<model::Places;++b) {
        const double x=b<0?0:kLeftW+b*kCellW,y=(a+1)*kCellH,wide=b<0?kLeftW:kCellW;const bool head=a<0 || b<0;
        const unsigned from=a<0?0:sedit::common_form(static_cast<unsigned>(a)),to=b<0?0:sedit::common_form(static_cast<unsigned>(b));
        const bool plain=head || sedit::common_match_plain(s.value,from,to);const int blow=plain?300:sedit::common_blow(s.value,from,to,300);
        if(!head && a==s.form && b==s.foe) {d.box(x+1,y+1,wide-2,kCellH-2,RGB(255,226,120));d.box(x+3,y+3,wide-6,kCellH-6,blow>300?RGB(44,72,42):blow<300?RGB(92,40,30):RGB(32,31,23));}
        else d.box(x+1,y+1,wide-2,kCellH-2,head?RGB(58,54,38):blow>300?RGB(44,72,42):blow<300?RGB(92,40,30):RGB(32,31,23));
        const std::wstring t=a<0 && b<0?L"":a<0?sedit::common_name(to):b<0?sedit::common_name(from):plain?L"·":model::short_match(s,from,to);
        const int font=t.size()<6?0:t.size()<10?1:2;static const int px[]={20,17,13};
        if(!t.empty())d.word(x+wide/2,y+kCellH/2.0,t,font,px[font],head || !plain?RGB(236,226,200):RGB(150,142,118));
    }
    d.finish(p);
}
}
