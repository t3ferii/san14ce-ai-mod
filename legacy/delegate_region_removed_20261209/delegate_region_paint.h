// Offline-shareable part of the delegation window's mod-drawn regions (local466; user 2026-12-09 preview tool): the model, the GDI
// painter and paint_reward / paint_pick. Included by src/native_auto_commands.inl (the DLL) and tests/ui_preview_tool.cpp (the offline
// preview painter, tools/ui_preview.py), so the preview PNG shows exactly what the game draws. No game access in here.
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <algorithm>
#include <string>
#include <vector>
#include "auto_commands_policy.h"
#include "scenario_editor_search.h"
namespace delegate_panel {
using namespace auto_commands_policy;
struct Row {unsigned id=0;std::vector<std::wstring> cells;std::vector<std::wstring> traits;};
struct RegionRect {int x=0,y=0,w=0,h=0;};
struct Model {
    bool menu=false,settings=false;int menu_x=40,menu_y=900;int tab=0;
    bool native=false;   // local453: the main page is the original-layout window (delegate_native); the mod draws only its list and number pad
    bool native_pick=false;   // local461: the open list is the original-layout pick window (pick_native); the mod list page stays hidden
    SearchWidgets w{};std::vector<unsigned short> officers;std::vector<unsigned char> bases,governors;RewardRule rule;
    bool search_on=false,reward_on=false,search_ok=false,reward_ok=false;
    int list=0,list_tab=0,scroll=0;std::vector<Row> rows;std::wstring query;bool typing=false;   // list: 1 officers, 2 제외 거점, 3 태수 거점
    int sort_col=-1;bool sort_desc=false;                                                          // header click: sort, again = reverse
    RegionRect reward_r,pick_r;   // local466: the drawn regions in design pixels (w 0 = not measured: nothing drawn)
    bool pad_busy=false;          // the original number pad is up (the regions hide: the overlay would cover it)
    int pad_x=1470,pad_y=366;     // local470 (user 「숫자입력기는 숫자 누른칸에서 보여야지」): the pad's top-left (design px), under the pressed field
    std::wstring scope[4],basis[3],region[2];
    std::wstring officer_label,base_label,governor_label;   // summaries of the chosen ids
};
enum Code:int {CNone=0,CMenuSearch,CMenuReward,CMenuSettings,CTab0,CTab1,CSave,CClose,CScope0,CBasis0=CScope0+4,CRegion0=CBasis0+3,
    COfficers=CRegion0+2,CBases,CCommon,CStar0,CGovernor=CStar0+5,CGovBases,CListDone,CListTab0,CListTab1,CQuery,CQueryClear,CUp,CDown,
    CRow0,CTrack=CRow0+64,CThumb,CSort0,CNum0=CSort0+16,CNumBack=CNum0+10,CNumCommon,CNumOk,CNumCancel,CPanel};
// colours of the design (rgb)
struct Hit {RECT r;int code;};
// ---- painter: design coordinates; null dc = hits only ----
struct Painter {
    HDC dc=nullptr;double s=1;std::vector<Hit> *hits=nullptr;HFONT fonts[4]={};
    int X(int v)const{return static_cast<int>(v*s+0.5);}
    void box(int x,int y,int w,int h,COLORREF fill,COLORREF edge,int code=CNone,int line=1) {
        if(hits && code!=CNone)hits->push_back({{x,y,x+w,y+h},code});
        if(!dc)return;
        HBRUSH b=CreateSolidBrush(fill);RECT r{X(x),X(y),X(x+w),X(y+h)};FillRect(dc,&r,b);DeleteObject(b);
        if(edge!=CLR_INVALID){HPEN p=CreatePen(PS_SOLID,(std::max)(1,X(line)),edge);HGDIOBJ op=SelectObject(dc,p),ob=SelectObject(dc,GetStockObject(NULL_BRUSH));
            Rectangle(dc,r.left,r.top,r.right,r.bottom);SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(p);}
    }
    void frame(int x,int y,int w,int h,COLORREF edge,int line=1) {   // edge only
        if(!dc)return;
        HPEN p=CreatePen(PS_SOLID,(std::max)(1,X(line)),edge);HGDIOBJ op=SelectObject(dc,p),ob=SelectObject(dc,GetStockObject(NULL_BRUSH));
        Rectangle(dc,X(x),X(y),X(x+w),X(y+h));SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(p);
    }
    void text(int x,int y,int w,int h,const std::wstring &t,COLORREF c,int size=1,UINT align=DT_CENTER) {
        if(!dc)return;
        SelectObject(dc,fonts[size]);SetTextColor(dc,c);SetBkMode(dc,TRANSPARENT);
        RECT r{X(x),X(y),X(x+w),X(y+h)};DrawTextW(dc,t.c_str(),-1,&r,align|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
    }
};
// 「하후돈 외 2명」 from the chosen ids and a name lookup
template<class T,class Name>static std::wstring summary(const std::vector<T> &ids,Name name,const wchar_t *unit) {
    if(ids.empty())return L"없음";
    const std::wstring first=name(static_cast<unsigned>(ids[0]));
    return ids.size()==1?first:first+L" 외 "+std::to_wstring(ids.size()-1)+unit;
}
static std::wstring row_name(const Model &m,unsigned id) {
    for(const Row &r:m.rows)if(r.id==id && !r.cells.empty())return r.cells[0];
    return L"#"+std::to_wstring(id);
}
// rows of the open list after the 검색 filter
static std::vector<const Row *> filtered(const Model &m) {
    std::vector<const Row *> out;
    const ksearch::Query q=ksearch::prepare(m.query);
    for(const Row &r:m.rows) {
        bool ok=q.empty || (!r.cells.empty() && ksearch::score(q,r.cells[0],r.id)>=0);
        for(size_t i=0;!ok && i<r.traits.size();++i) {   // 개성: exact or prefix, typed Hangul or English keys read as Hangul
            const int a=ksearch::score_text(q.text,r.traits[i]),b=q.keys.empty()?-1:ksearch::score_text(q.keys,r.traits[i]);
            ok=(a>=0 && a<30000) || (b>=0 && b<30000);
        }
        if(!ok && !q.empty && m.list==1 && r.cells.size()>1) {   // 소속 (local461 pick window: 「이름·개성·소속」)
            const int a=ksearch::score_text(q.text,r.cells[1]),b=q.keys.empty()?-1:ksearch::score_text(q.keys,r.cells[1]);
            ok=(a>=0 && a<30000) || (b>=0 && b<30000);
        }
        if(ok)out.push_back(&r);
    }
    if(m.sort_col>=0) {   // numbers by value, text by code point; stable so equal rows keep the list order
        const size_t c=static_cast<size_t>(m.sort_col);const bool desc=m.sort_desc;
        std::stable_sort(out.begin(),out.end(),[c,desc](const Row *a,const Row *b){
            const std::wstring &x=c<a->cells.size()?a->cells[c]:std::wstring(),&y=c<b->cells.size()?b->cells[c]:std::wstring();
            const bool nx=!x.empty() && iswdigit(x[0]),ny=!y.empty() && iswdigit(y[0]);
            int cmp=nx && ny?(_wtoi(x.c_str())<_wtoi(y.c_str())?-1:_wtoi(x.c_str())>_wtoi(y.c_str())?1:0):x.compare(y);
            return desc?cmp>0:cmp<0;
        });
    }
    return out;
}
static bool chosen(const Model &m,unsigned id) {
    if(m.list==1)return std::find(m.officers.begin(),m.officers.end(),static_cast<unsigned short>(id))!=m.officers.end();
    const auto &v=m.list==2?m.bases:m.governors;return std::find(v.begin(),v.end(),static_cast<unsigned char>(id))!=v.end();
}
// ---- local466: the inner regions the mod draws inside the original-layout windows (user local464 「위임설정 공통설정기능등 이거 바꾸라니까
// 시안처럼.. 나머지는 원작처럼하고 저부분만 우리가 코드나 frontend로」, mockup v7 8aJuY6Y1Lsi1WLeWPi74xS). The original frame, title, tabs, gold
// tab line, 저장/닫기 (delegate_native) and title, hint, 뒤로/결정 (pick_native) stay native. The mod draws only:
//   region 1: the 포상 tab criteria (공통 기준 / 의리별 기준 / 태수 기준) inside the settings window,
//   region 2: the 제외 무장 / 제외 도시 pick window's search line, column captions, rows and scroll bar.
// Each region's rectangle (1920x1080 design pixels) is measured by the game thread from the native nodes (ui_node_rects) once the native
// window is visible, so nothing is drawn before the frame is up; hidden while the original number pad is open (the overlay is drawn last
// and would cover it). The old mod-drawn window, lists, number pad and menu were retired to legacy/delegate_gdi_removed_20261209.
const COLORREF cPanel=RGB(36,29,17),cGoldLine=RGB(208,190,119),cGoldDim=RGB(143,122,62),cHead=RGB(232,211,137),cInk=RGB(243,234,208),
    cSub=RGB(185,170,120),cInset=RGB(22,17,9),cCream=RGB(236,230,210),cCreamEdge=RGB(169,158,120),cRowInk=RGB(58,50,38),
    cPick=RGB(196,82,28),cPickEdge=RGB(255,208,138),cPickInk=RGB(255,243,204),cChipFill=RGB(236,230,207),cChipEdge2=RGB(157,144,104),cChipInk=RGB(61,52,36);
const int kRowStep=38,kRowTop=92;
static int pick_rows(int h){const int n=(h-kRowTop-8)/kRowStep;return n<3?3:n>20?20:n;}
static std::wstring threshold_text(int v){return std::to_wstring(clamp_threshold(v));}
// a vertical gradient (8 bands), used by the option buttons and the inline field
static void grad(Painter &p,int x,int y,int w,int h,COLORREF top,COLORREF bottom) {
    for(int i=0;i<8;++i) {
        const int a=y+h*i/8,b=y+h*(i+1)/8;const double f=i/7.0;
        auto mix=[f,top,bottom](int s){return static_cast<int>(((top>>s)&0xFF)*(1-f)+((bottom>>s)&0xFF)*f);};
        p.box(x,a,w,b-a,RGB(mix(0),mix(8),mix(16)),CLR_INVALID);
    }
}
// local468 (user local467 「탐색 탭도 시안처럼」, mockup v7 .b / .b.on): a cream option button, the chosen one orange
static void option(Painter &p,int x,int y,int w,int h,const std::wstring &t,bool on,int code) {
    if(p.hits && code!=CNone)p.hits->push_back({{x,y,x+w,y+h},code});
    if(on)grad(p,x,y,w,h,RGB(226,128,63),RGB(156,58,18));else grad(p,x,y,w,h,RGB(251,247,230),RGB(213,201,157));
    p.frame(x,y,w,h,on?cPickEdge:RGB(248,242,218));
    p.text(x+6,y,w-12,h,t,on?cPickInk:cChipInk,2,DT_CENTER);
}
// ---- local470 (user 2026-12-09 「디자인 전체적으로 싹다 고쳐 … 내가 보여준 시안처럼」「입력칸은 저렇게 흰색 칸으로」, mockup v8
// f7ad9137 / XathmY3ek9nGuaRst5ENYr): white (cream) inset fields with dark ink, a label column at the left of each row, original-size
// type (body 18 px), square trait tags. The native frame, tabs, title and buttons stay the game's.
const COLORREF cField=RGB(251,248,239),cFieldEdge=RGB(107,90,56),cFieldShade=RGB(224,214,188),cFieldInk=RGB(42,32,19),
    cFieldDim=RGB(150,134,98),cFocus=RGB(224,160,64),cLabel=RGB(240,226,189),cRule=RGB(104,90,58),
    cTagFill=RGB(222,209,174),cTagEdge=RGB(176,158,114),cTagInk=RGB(58,46,27);
const int kLabelX=24,kLabelW=130,kContentX=kLabelX+kLabelW+14;
// a white inset field: dark text, dim text when it only says what goes there, an amber ring while it has the focus
static void cream(Painter &p,int x,int y,int w,int h,const std::wstring &t,UINT align,int code,bool focus=false,bool dim=false) {
    if(focus)p.box(x-3,y-3,w+6,h+6,cFocus,CLR_INVALID);
    p.box(x,y,w,h,cField,cFieldEdge,code,1);
    p.box(x+1,y+1,w-2,2,cFieldShade,CLR_INVALID);   // inner shadow under the top edge
    p.text(x+12,y,w-24,h,t,dim?cFieldDim:cFieldInk,1,align);
}
static void row_label(Painter &p,int y,int h,const std::wstring &t){p.text(kLabelX,y,kLabelW,h,t,cLabel,1,DT_LEFT);}
static void rule_line(Painter &p,int y,int w){p.box(kLabelX,y,w-2*kLabelX,1,cRule,CLR_INVALID);}
// a square trait tag (user 「개성을 네모칸으로 표시하면 저렇게 길필요는 없지」); returns its width, 0 when it does not fit in `room`
static int tag(Painter &p,int x,int y,int h,const std::wstring &t,int room) {
    const int w=static_cast<int>(t.size())*15+14;
    if(w>room)return 0;
    p.box(x,y,w,h,cTagFill,cTagEdge);p.text(x,y,w,h,t,cTagInk,0,DT_CENTER);
    return w;
}
// the pick window's search field: magnifier, text or a dim hint, caret, × while there is text
struct FieldLook {std::wstring text,placeholder;bool focus=false,icon=true,clear=true;UINT align=DT_LEFT;};
static void paint_field(Painter &p,const FieldLook &f,int w,int h,int clear_code=CNone) {
    p.box(0,0,w,h,cField,f.focus?cFocus:cFieldEdge,CNone,f.focus?2:1);
    p.box(2,2,w-4,2,cFieldShade,CLR_INVALID);
    int x=10;
    if(f.icon && p.dc) {   // magnifier: a ring and a handle in brown
        const int cy=h/2,r=6;HPEN pen=CreatePen(PS_SOLID,(std::max)(1,p.X(2)),RGB(122,106,72));
        HGDIOBJ op=SelectObject(p.dc,pen),ob=SelectObject(p.dc,GetStockObject(NULL_BRUSH));
        Ellipse(p.dc,p.X(x),p.X(cy-r-2),p.X(x+2*r),p.X(cy+r-2));
        MoveToEx(p.dc,p.X(x+2*r-2),p.X(cy+r-4),nullptr);LineTo(p.dc,p.X(x+2*r+4),p.X(cy+r+2));
        SelectObject(p.dc,ob);SelectObject(p.dc,op);DeleteObject(pen);
    }
    if(f.icon)x+=26;
    const bool x_on=f.clear && !f.text.empty();const int right=x_on?40:12;
    if(f.text.empty() && !f.focus)p.text(x,0,w-x-right,h,f.placeholder,cFieldDim,1,f.align);
    else if(f.text.empty())p.text(x,0,w-x-right,h,L"|  "+f.placeholder,cFieldDim,1,f.align);
    else p.text(x,0,w-x-right,h,f.text+(f.focus?L"|":L""),cFieldInk,1,f.align);
    if(x_on) {
        if(p.hits && clear_code!=CNone)p.hits->push_back({{w-38,0,w,h},clear_code});
        p.box(w-32,(h-22)/2,22,22,RGB(216,204,174),CLR_INVALID);p.text(w-32,(h-22)/2,22,22,L"×",cTagInk,1,DT_CENTER);
    }
}
// the footer note (the native plate 63 is hidden): plain dim text at the bottom of the region, both tabs
static void footer_note(Painter &p,int w,int h){p.text(kLabelX,h-32,w-2*kLabelX,24,L"저장하면 두 탭이 함께 저장됩니다",cSub,0,DT_LEFT);}
// 「충성 [97] 이하인 무장에게 포상합니다」
static void loyalty_row(Painter &p,int y,int value,const wchar_t *who,int code,bool focus) {
    p.text(kContentX,y,44,40,L"충성",cInk,1,DT_LEFT);
    cream(p,kContentX+50,y,96,40,threshold_text(value),DT_RIGHT,code,focus);
    p.text(kContentX+160,y,420,40,std::wstring(L"이하인 ")+who+L"에게 포상합니다",cInk,1,DT_LEFT);
}
static void paint_reward(Painter &p,const Model &m,int w,int h) {
    p.box(0,0,w,h,cPanel,CLR_INVALID,CPanel);
    const int cw=w-kContentX-kLabelX;
    row_label(p,16,40,L"공통 기준");
    loyalty_row(p,16,m.rule.common,L"무장",CCommon,false);
    row_label(p,96,40,L"의리별 기준");
    const int colw=(cw-4*10)/5;
    for(int i=0;i<5;++i) {
        const int x=kContentX+i*(colw+10),v=m.rule.stars[i];
        p.text(x,70,colw,22,L"의리 "+std::to_wstring(i+1),cSub,0,DT_LEFT);
        if(v==kCommon)cream(p,x,96,colw,40,L"공통",DT_RIGHT,CStar0+i,false,true);
        else cream(p,x,96,colw,40,threshold_text(v),DT_RIGHT,CStar0+i);
    }
    p.text(kContentX,142,cw,24,L"「공통」 칸은 공통 기준("+threshold_text(m.rule.common)+L")을 따릅니다. 칸을 누르면 그 칸 아래에 숫자판이 뜹니다.",cSub,0,DT_LEFT);
    rule_line(p,180,w);
    row_label(p,198,40,L"태수 기준");
    loyalty_row(p,198,m.rule.governor,L"태수",CGovernor,false);
    p.text(w-kLabelX-300,198,300,40,L"의리와 상관없이 모든 성과 관문의 태수",cSub,0,DT_RIGHT);
    footer_note(p,w,h);
}
// local470 (v8 탐색 위임): a label column, the option buttons in the same four columns on every row (the chosen one orange), 제외 무장 /
// 제외 도시 as a white summary field with a 「고르기」 button. Codes are the native radios' (CScope0.., CBasis0.., CRegion0..) and buttons'
// (COfficers, CBases), so delegate_panel::click handles them as before.
static void paint_search(Painter &p,const Model &m,int w,int h) {
    p.box(0,0,w,h,cPanel,CLR_INVALID,CPanel);
    const int gap=8,cw=w-kContentX-kLabelX,bw=(cw-3*gap)/4;
    row_label(p,16,40,L"실행 무장");
    for(int i=0;i<4;++i)option(p,kContentX+i*(bw+gap),16,bw,40,m.scope[i],m.w.scope==i,CScope0+i);
    row_label(p,68,40,L"귀환 일수");
    for(int i=0;i<3;++i)option(p,kContentX+i*(bw+gap),68,bw,40,m.basis[i],m.w.basis==i,CBasis0+i);
    row_label(p,120,40,L"중시 항목");
    for(int i=0;i<2;++i)option(p,kContentX+i*(bw+gap),120,bw,40,m.region[i],m.w.region==i,CRegion0+i);
    rule_line(p,176,w);
    const int fw=cw-108-gap;
    row_label(p,192,40,L"제외 무장");
    cream(p,kContentX,192,fw,40,m.officers.empty()?std::wstring(L"고른 무장 없음"):m.officer_label,DT_LEFT,COfficers,false,m.officers.empty());
    option(p,kContentX+fw+gap,192,108,40,L"고르기",false,COfficers);
    row_label(p,244,40,L"제외 도시");
    cream(p,kContentX,244,fw,40,m.bases.empty()?std::wstring(L"고른 도시 없음"):m.base_label,DT_LEFT,CBases,false,m.bases.empty());
    option(p,kContentX+fw+gap,244,108,40,L"고르기",false,CBases);
    footer_note(p,w,h);
}
// pick columns: (caption, width; 0 = the rest) and cell index (-1 = the traits) of the officer / city rows (panel_list cells)
static void pick_columns(const Model &m,int inner,std::vector<std::pair<std::wstring,int>> &cols,std::vector<int> &idx) {
    if(m.list==1){cols={{L"",30},{L"이름",100},{L"소속",80},{L"신분",62},{L"개성",0}};idx={-2,0,1,2,-1};}
    else {cols={{L"",30},{L"거점",0},{L"종류",70},{L"태수",100},{L"소속 무장",90},{L"군단",96}};idx={-2,0,1,2,3,4};}
    int fixed=0;for(auto &c:cols)fixed+=c.second;
    for(auto &c:cols)if(!c.second)c.second=(std::max)(80,inner-fixed);
}
// local470 (v8 제외 무장 고르기, user 「제외 무장 고르기에 신분 개성 같이 보이게」): a white search field over the whole width, column
// captions, cream rows with a check box (the chosen ones warmer, the box orange) and the traits as square tags.
static void paint_pick(Painter &p,const Model &m,int w,int h) {
    const bool officers=m.list==1;
    p.box(0,0,w,h,cPanel,CLR_INVALID);
    if(officers) {   // typed English letters show (and match) as Hangul
        bool letters=!m.query.empty();for(wchar_t c:m.query)if(!((c>=L'a' && c<=L'z') || (c>=L'A' && c<=L'Z')))letters=false;
        FieldLook f;f.text=letters?ksearch::keys_to_hangul(m.query):m.query;f.placeholder=L"이름, 개성, 소속, 신분으로 찾기";f.focus=m.typing;
        if(p.hits)p.hits->push_back({{0,0,w,40},CQuery});
        paint_field(p,f,w,40,CQueryClear);
    } else p.text(4,0,w-8,40,L"고른 성과 관문에 소속된 무장은 탐색을 보내지 않습니다.",cSub,0,DT_LEFT);
    const int bar=14,inner=w-bar-8,rows=pick_rows(h);
    std::vector<std::pair<std::wstring,int>> cols;std::vector<int> idx;pick_columns(m,inner,cols,idx);
    int x=0;
    for(size_t c=0;c<cols.size();++c){if(!cols[c].first.empty())p.text(x+8,54,cols[c].second-10,30,cols[c].first,cSub,0,DT_LEFT);x+=cols[c].second;}
    p.box(0,86,inner,1,cRule,CLR_INVALID);
    const std::vector<const Row *> list=filtered(m);
    const int count=static_cast<int>(list.size()),first=(std::max)(0,(std::min)(m.scroll,(std::max)(0,count-rows)));
    if(!count)p.text(0,kRowTop,inner,40,m.query.empty()?L"목록이 비어 있습니다":L"찾는 조건에 맞는 무장이 없습니다. 검색어를 지워 보세요.",cSub,1,DT_CENTER);
    for(int i=0;i<rows && first+i<count;++i) {
        const Row &r=*list[static_cast<size_t>(first+i)];const bool on=chosen(m,r.id);const int y=kRowTop+i*kRowStep;
        p.box(0,y,inner,34,on?RGB(255,238,200):cCream,on?cPick:cCreamEdge,CRow0+i);
        x=0;
        for(size_t c=0;c<cols.size();++c) {
            const int cw=cols[c].second;
            if(idx[c]==-2) {   // the check box
                p.box(x+8,y+8,18,18,on?cPick:cField,on?cPickEdge:RGB(140,122,82));
                if(on)p.text(x+8,y+8,18,18,L"✓",cPickInk,2,DT_CENTER);
            } else if(idx[c]==-1) {   // traits as square tags, 「+N」 for the ones that do not fit
                int tx=x+6;size_t k=0;
                for(;k<r.traits.size();++k){const int tw=tag(p,tx,y+5,24,r.traits[k],x+cw-tx-34);if(!tw)break;tx+=tw+4;}
                if(k<r.traits.size())p.text(tx,y,32,34,L"+"+std::to_wstring(r.traits.size()-k),cRowInk,0,DT_LEFT);
                if(r.traits.empty())p.text(x+8,y,cw-10,34,L"—",cFieldDim,0,DT_LEFT);
            } else {
                const std::wstring t=static_cast<size_t>(idx[c])<r.cells.size()?r.cells[static_cast<size_t>(idx[c])]:std::wstring(L"—");
                p.text(x+8,y,cw-10,34,t,cRowInk,idx[c]==0?2:0,DT_LEFT);
            }
            x+=cw;
        }
    }
    const int ty=kRowTop,th=rows*kRowStep-4,tx=w-bar;   // scroll bar: a click above / below the middle pages up / down
    p.box(tx,ty,bar,th,RGB(60,50,32),RGB(110,95,60),CTrack);
    if(count>rows) {
        const int thumb=(std::max)(30,th*rows/count),pos=(th-thumb)*first/(std::max)(1,count-rows);
        p.box(tx+2,ty+pos,bar-4,thumb,RGB(236,226,196),RGB(201,164,90),CTrack);
    }
}
// geometry in back-buffer pixels: the game's 1920x1080 UI scaled by height and centred
struct Place {int x,y,w,h;double s;};
static Place region_place(const RegionRect &r,unsigned bw,unsigned bh) {
    const double s=bh/1080.0;const double ox=(static_cast<double>(bw)-1920.0*s)/2.0;
    return {static_cast<int>(ox+r.x*s+0.5),static_cast<int>(r.y*s+0.5),static_cast<int>(r.w*s+0.5),static_cast<int>(r.h*s+0.5),s};
}
// which region is up: 1 the 포상 criteria, 2 the pick list, 0 none (only after the native window measured its rectangle)
// local468: 3 the 탐색 tab (same rectangle as the 포상 criteria). The region stays drawn while the original number pad is up (user
// local467 「포상위임에 숫자 입력하면 나머지버튼이 다사라지는거」): the pad opens right of the region (delegate_native kPadX/kPadY) and the
// draw leaves its rectangle out.
static int region_mode(const Model &m) {
    if(!m.settings)return 0;
    if(m.list && m.native_pick && m.pick_r.w>0)return 2;
    if(!m.list && m.reward_r.w>0)return m.tab==1?1:3;
    return 0;
}
// 글꼴 (user 2026-12-08 「맵에디터가 쓰던 글꼴 그 noto sans kr」): the scenario editor's Noto Sans KR (load_fonts in the DLL, a private
// font in the preview tool); 맑은 고딕 when the face is not realized.
static const wchar_t *face=L"Noto Sans KR";
static void paint_region(Painter &p,const Model &m,int mode) {
    if(mode==1)paint_reward(p,m,m.reward_r.w,m.reward_r.h);else if(mode==2)paint_pick(p,m,m.pick_r.w,m.pick_r.h);
    else if(mode==3)paint_search(p,m,m.reward_r.w,m.reward_r.h);
}
// The region's pixels (BGRA, opaque) at scale s. Also used by the offline preview tool (tests/ui_preview_tool.cpp, tools/ui_preview.py)
// so the preview PNG shows exactly what this code draws.
template<class Paint>static bool render_with(unsigned w,unsigned h,double s,Paint paint,std::vector<unsigned> &px);
static bool render_pixels(unsigned w,unsigned h,double s,int mode,const Model &m,std::vector<unsigned> &px) {
    return render_with(w,h,s,[&](Painter &p){paint_region(p,m,mode);},px);
}
template<class Paint>static bool render_with(unsigned w,unsigned h,double s,Paint paint,std::vector<unsigned> &px) {
    HDC dc=CreateCompatibleDC(nullptr);if(!dc)return false;
    BITMAPINFO info={};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=static_cast<LONG>(w);info.bmiHeader.biHeight=-static_cast<LONG>(h);
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;void *bits=nullptr;
    HBITMAP bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!bmp || !bits){if(bmp)DeleteObject(bmp);DeleteDC(dc);return false;}
    HGDIOBJ ob=SelectObject(dc,bmp);
    Painter p;p.dc=dc;p.s=s;
    const int sizes[4]={15,18,18,24};   // 0 small, 1 body, 2 heading (bold), 3 large (bold); local470: original-size type
    for(int i=0;i<4;++i)p.fonts[i]=CreateFontW(-(std::max)(10,static_cast<int>(sizes[i]*s+0.5)),0,0,0,i>=2?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,HANGUL_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,face);
    HGDIOBJ of=SelectObject(dc,p.fonts[1]);
    paint(p);
    GdiFlush();
    px.assign(static_cast<unsigned *>(bits),static_cast<unsigned *>(bits)+static_cast<size_t>(w)*h);
    for(auto &v:px)v|=0xff000000u;
    SelectObject(dc,of);for(auto f:p.fonts)if(f)DeleteObject(f);
    SelectObject(dc,ob);DeleteObject(bmp);DeleteDC(dc);
    return true;
}
}  // namespace delegate_panel
