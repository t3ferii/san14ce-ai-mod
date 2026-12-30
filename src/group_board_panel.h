#pragma once
// The pictures of 부대 배치판 (groupmove1224): the list on the left, the round portraits at the top and on the map. Pure (files through a callback, no
// game), checked by tests/group_board_fixture.cpp. Frames: group_board_art.h (the user's art). Letters: the game's own font G1N. Formation marks: the
// sprites of the army flags and lists.
#include <windows.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "advisor_face_files.h"
#include "group_board_art.h"
#include "ship_marks_data.inl"   // ships1226
namespace group_board_panel {
namespace art=group_board_art;
// 1080-line units. The original's own things: the title in the upper left corner to y 70, the bar from y 920, the order box from x 1530.
// From the top: the title in the frame, one line that says what to do (kFoot), the rows, two big buttons (kKeep), the frame's lower edge. x = 0 is the rows' left side.
constexpr int kX=17,kY=104,kW=376,kTitleH=53,kFoot=32,kHeadH=kTitleH+kFoot,kRow=81,kRows=7,kBtnH=92,kKeep=kBtnH+8,kBaseH=23,kBarX=kW+5,kBarW=20,kAll=kBarX+kBarW,kBtnW=198,kPad=14,kFrame=kAll+2*kPad;
constexpr int kStripW=224,kStripH=70;                                                       // the wide cut of a 512 x 512 portrait, half size
constexpr int kBubble=84,kName=24,kCellH=kBubble+kName,kStepX=94,kStepY=112,kLine=12,kTop=10,kCols=8,kMark=58;
constexpr unsigned kMaxMen=60;
enum Hit {None=0,Inside=1,Bar=2,KeepAt=3,UndoAt=4,RowAt=100,BubbleAt=1000,MarkAt=2000};
struct Face {std::vector<std::uint8_t> strip,head;};   // RGBA: kStripW x kStripH; face_files::kPixelBytes
struct Row {std::wstring name,command;unsigned id=0,face=0;int mark=1,days=-1;bool set=false,away=false;};   // set: has an order (given here or before); away: the portrait stands on the map, not at 12
struct Model {std::vector<Row> rows;bool keep=false;int current=-1,scroll=0,hover=0;std::wstring note;};
// What a record of the original (kind 0) carries: action number -> the word of the original's button.
inline std::wstring command_word(int action,const std::wstring &facility) {
    switch(action) {
        case 1:return L"진군";case 2:case 3:return L"입성";case 4:case 5:case 6:case 7:return L"공격";
        case 8:return facility.empty()?L"건설":facility+L" 건설";
        case 9:return L"보수";case 10:return L"철거";case 11:case 12:return L"퇴각";case 0x10:return L"화계";case 0x11:return L"위보";default:return L"명령";
    }
}
inline std::wstring row_word(bool set,int action,const std::wstring &facility,int relays) {
    const std::wstring via=relays?L"중계 "+std::to_wstring(relays):std::wstring();
    return set?(relays?via+L" ":via)+command_word(action,facility):relays?via:L"명령 없음";
}
// The formation number of an army -> the number in the name of its sprite (the switch of 8AB5E0 and 8AB6B0: they are not the same number).
// 100h | 15..18 = 판옥선, 거북선, 안택선, 세키부네 of the scenario editor (host_links::form_look), with pictures of their own (16..19 here).
inline int mark_picture(int formation) {
    if(formation>=0x10F && formation<=0x112)return formation-0x100+1;
    switch(formation) {case 5:return 6;case 6:return 7;case 7:return 5;case 14:return 15;default:break;}
    return formation>=17 && formation<=20?14:formation>=2 && formation<=13?formation:1;
}
// The next officer without a command after `now`, round the list; -1 when every one has one.
inline int next_open(const std::vector<bool> &set,int now) {
    const int n=static_cast<int>(set.size());
    for(int k=1;k<=n;++k) {const int i=((now<0?-1:now)+k+n)%n;if(!set[static_cast<size_t>(i)])return i;}
    return -1;
}
inline float scale(int screen_h) {return (std::max)(0.5f,screen_h/1080.0f);}
inline int seen(const Model &m) {return (std::min)(kRows,static_cast<int>(m.rows.size()));}
inline int height(const Model &m) {return kHeadH+seen(m)*kRow+kKeep+kBaseH;}
inline int max_scroll(const Model &m) {return (std::max)(0,static_cast<int>(m.rows.size())-kRows);}
inline int hit(const Model &m,float x,float y) {   // design units from the list's corner
    if(m.rows.empty() || x<-kPad || y<0 || y>=height(m) || x>=kAll+kPad)return None;
    const int i=static_cast<int>(y-kHeadH),list=seen(m)*kRow;if(y<kHeadH || i>=list+kKeep || x<0 || x>=kAll)return Inside;
    if(i>=list)return i<list+4 || i>=list+4+kBtnH?Inside:x<kBtnW?KeepAt:x>=kAll-kBtnW?UndoAt:Inside;
    return x<kW?RowAt+i/kRow+m.scroll:max_scroll(m)?Bar:Inside;
}
inline int scroll_at(const Model &m,float y) {
    const int most=max_scroll(m);const float len=static_cast<float>(kRow*kRows),grip=len*kRows/(std::max)(kRows,static_cast<int>(m.rows.size())),room=len-grip;
    return room>0?(std::max)(0,(std::min)(most,static_cast<int>((y-kHeadH-grip/2)*most/room+0.5f))):0;
}
// The round portraits at 12 o'clock: those whose portrait is not on the map, armies of one formation side by side (「같은 진형끼리 몰려있었으면」), a small gap
// between two formations, each line in the middle. A formation that does not fit in the rest of a line starts the next one, but never more than one line
// over the least there can be: then the lines are simply filled. Upper left corners in design units, in the order of `marks`.
constexpr int kGap=24,kMost=kLine*kStepX+kGap;
inline std::vector<std::array<float,2>> bubble_places(const std::vector<int> &marks,float middle) {
    std::vector<std::array<float,2>> at(marks.size());std::map<int,std::vector<size_t>> sort;for(size_t i=0;i<marks.size();++i)sort[marks[i]].push_back(i);
    struct Line {std::vector<std::pair<size_t,int>> in;int wide=0;};
    const int least=(static_cast<int>(marks.size())+kLine-1)/kLine;std::vector<Line> lines;
    for(int pass=0;pass<2;++pass) {
        lines.assign(1,{});
        for(const auto &g:sort) {
            const int all=static_cast<int>(g.second.size())*kStepX;bool first=true;
            if(!pass && lines.back().wide && lines.back().wide+kGap+all>kMost)lines.push_back({});
            for(const size_t i:g.second) {
                int gap=first && lines.back().wide?kGap:0;if(lines.back().wide+gap+kStepX>kMost || static_cast<int>(lines.back().in.size())>=kLine) {lines.push_back({});gap=0;}
                Line &l=lines.back();l.in.push_back({i,l.wide+gap});l.wide+=gap+kStepX;first=false;
            }
        }
        if(static_cast<int>(lines.size())<=least+1)break;
    }
    for(size_t n=0;n<lines.size();++n)for(const auto &o:lines[n].in)at[o.first]={middle-static_cast<float>(lines[n].wide)*0.5f+static_cast<float>(o.second)+(kStepX-kBubble)*0.5f,static_cast<float>(kTop+static_cast<int>(n)*kStepY)};
    return at;
}
inline bool on_bubble(float x,float y,float left,float top,float size) {return std::hypot(x-left-size*0.489f,y-top-size*0.489f)<=size*0.48f;}
// The eye line of a portrait page (512 x 512), 448 x 140 texels -> half size: the long picture of the original's lists.
inline bool strip_from_g1t(const std::uint8_t *g,size_t n,unsigned page,std::vector<std::uint8_t> &out) {
    using namespace face_files;
    HalfPage from;if(!half_page(g,n,page,from))return false;
    out.assign(static_cast<size_t>(kStripW)*kStripH*4,0);std::vector<Sums> sums(static_cast<size_t>(kStripW)*kStripH);std::uint8_t px[16][4];
    for(int by=25;by<60;++by)for(int bx=8;bx<120;++bx) {
        half_block(from,static_cast<unsigned>(bx),static_cast<unsigned>(by),px);
        for(int k=0;k<16;++k) {
            const std::uint8_t *p=px[k];Sums &s=sums[static_cast<size_t>(((by-25)*4+k/4)/2)*kStripW+static_cast<size_t>(((bx-8)*4+k%4)/2)];
            s.a+=p[3];s.ar+=p[0]*p[3];s.ag+=p[1]*p[3];s.ab+=p[2]*p[3];s.r+=p[0];s.g+=p[1];s.b+=p[2];
        }
    }
    for(size_t i=0;i<sums.size();++i)put_pixel(&out[i*4],sums[i],4);
    return true;
}
// ---------------------------------------------------------------- pictures and letters out of the game's files
struct Icon {std::vector<std::uint8_t> px;unsigned w=0,h=0;};   // RGBA
struct Glyph {int w=0,h=0,left=0,base=0,step=0;std::vector<std::uint8_t> px;};   // one byte a pixel; base = the top above the base line
// The game's font (type 786dcd84 in RRPreview.rdb), kept as stored: "_N1G0000", +0x14 first glyph byte, +0x1C fonts, +0x20 their places. A font is
// 65,536 u16 (letter -> record) and 12-byte records (width, height, left, base, step, .., u32 place); four bits a pixel, the high half first.
constexpr std::uint32_t kTypeFont=0x786dcd84u,kFontA=0xbc32a530u,kFontB=0x7764456bu,kMarkTable=0xfea5f28cu,kMarkTable2=0xd23d4956u;
struct Font {
    std::vector<std::uint8_t> raw;std::uint32_t body=0,at=0;std::unordered_map<wchar_t,Glyph> cache;
    bool open(std::vector<std::uint8_t> &&stored) {
        std::vector<std::uint8_t> h;raw=std::move(stored);cache.clear();at=0;
        if(!face_files::entry_range(raw.data(),raw.size(),0,0x40,h) || std::memcmp(h.data(),"_N1G",4) || face_files::u32(h.data()+0x1C)<4) {raw.clear();return false;}
        body=face_files::u32(h.data()+0x14);at=face_files::u32(h.data()+0x2C);return true;   // the fourth one: 64 pixels
    }
    bool read(wchar_t c,Glyph &g) {
        std::vector<std::uint8_t> b;if(!at || !face_files::entry_range(raw.data(),raw.size(),at+2ull*c,2,b))return false;
        const unsigned i=b[0]|b[1]<<8;if(!i || !face_files::entry_range(raw.data(),raw.size(),at+(1ull<<17)+12ull*i,12,b))return false;
        g.w=b[0];g.h=b[1];g.left=static_cast<std::int8_t>(b[2]);g.base=static_cast<std::int8_t>(b[3]);g.step=b[4];const std::uint64_t place=body+static_cast<std::uint64_t>(face_files::u32(b.data()+8));
        if(!g.w || !g.h)return true;
        const size_t line=static_cast<size_t>(g.w+1)/2;if(!face_files::entry_range(raw.data(),raw.size(),place,line*static_cast<size_t>(g.h),b))return false;
        g.px.resize(static_cast<size_t>(g.w)*static_cast<size_t>(g.h));
        for(int y=0;y<g.h;++y)for(int x=0;x<g.w;++x) {const unsigned q=b[static_cast<size_t>(y)*line+static_cast<size_t>(x)/2];g.px[static_cast<size_t>(y)*static_cast<size_t>(g.w)+static_cast<size_t>(x)]=static_cast<std::uint8_t>((x&1?q&15:q>>4)*17);}
        return true;
    }
    static void other(wchar_t c,Glyph &g) {   // a letter the game's font does not have, or no font: the system's
        HDC dc=CreateCompatibleDC(nullptr);HFONT f=CreateFontW(-56,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,HANGUL_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"맑은 고딕");
        if(dc && f) {
            HGDIOBJ old=SelectObject(dc,f);GLYPHMETRICS m{};const MAT2 one={{0,1},{0,0},{0,0},{0,1}};const DWORD n=GetGlyphOutlineW(dc,c,GGO_GRAY8_BITMAP,&m,0,nullptr,&one);
            if(n!=GDI_ERROR)g.step=m.gmCellIncX;
            if(n && n!=GDI_ERROR) {
                std::vector<std::uint8_t> b(n);GetGlyphOutlineW(dc,c,GGO_GRAY8_BITMAP,&m,n,b.data(),&one);
                g.w=static_cast<int>(m.gmBlackBoxX);g.h=static_cast<int>(m.gmBlackBoxY);g.left=m.gmptGlyphOrigin.x;g.base=m.gmptGlyphOrigin.y;const size_t line=static_cast<size_t>(g.w+3)&~size_t(3);
                g.px.resize(static_cast<size_t>(g.w)*static_cast<size_t>(g.h));
                for(size_t y=0;y<static_cast<size_t>(g.h);++y)for(size_t x=0;x<static_cast<size_t>(g.w);++x)if(y*line+x<b.size())g.px[y*static_cast<size_t>(g.w)+x]=static_cast<std::uint8_t>((std::min)(255,b[y*line+x]*4));
            }
            SelectObject(dc,old);
        }
        if(f)DeleteObject(f);
        if(dc)DeleteDC(dc);
    }
    const Glyph &get(wchar_t c) {
        const auto it=cache.find(c);if(it!=cache.end())return it->second;
        Glyph g;if(!read(c,g)) {g=Glyph{};other(c,g);}
        if(c==L' ')g.step=18;else if(c==L'\u00b7')g.step=(std::min)(g.step,28);else if(!g.step)g.step=32;
        return cache.emplace(c,std::move(g)).first->second;
    }
};
struct Block {int x=0,y=0,w=0,h=0;std::vector<float> px;};   // a part of the art at the size of the screen, kept
struct Assets {std::vector<std::uint8_t> art;std::array<Icon,20> marks;std::array<Icon,4> faces;std::array<Icon,3> scroll;Font font;std::map<std::array<float,8>,Block> kept;unsigned got=0;};   // got: 1 art, 2 marks 1-14, 4 mark 15, 8 font, 16 the buttons and the scroll bar. One painter at a time
inline bool load_art(Assets &a) {
    if(face_files::inflate_zlib(reinterpret_cast<const std::uint8_t *>(art::kData),art::kPacked,a.art,art::kBytes) && a.art.size()==art::kBytes)a.got|=1;else a.art.clear();
    return !a.art.empty();
}
inline void trim(Icon &o) {   // only the button itself: no empty rim, no shadow
    unsigned l=o.w,t=o.h,r=0,b=0;for(unsigned y=0;y<o.h;++y)for(unsigned x=0;x<o.w;++x)if(o.px[(static_cast<size_t>(y)*o.w+x)*4+3]>150) {l=(std::min)(l,x);t=(std::min)(t,y);r=(std::max)(r,x+1);b=(std::max)(b,y+1);}
    if(r<l+4 || b<t+16) {o=Icon{};return;}
    Icon n;n.w=r-l;n.h=b-t;for(unsigned y=t;y<b;++y) {const auto p=o.px.begin()+static_cast<std::ptrdiff_t>((static_cast<size_t>(y)*o.w+l)*4);n.px.insert(n.px.end(),p,p+static_cast<std::ptrdiff_t>(n.w)*4);}
    o=std::move(n);
}
inline void load_ship_marks(Assets &a) {   // ships1226: 48 x 48 each, grey and alpha, from the mod's own data
    std::vector<std::uint8_t> grey;
    if(!face_files::inflate_zlib(reinterpret_cast<const std::uint8_t *>(ship_marks::kData),ship_marks::kPacked,grey,ship_marks::kBytes) || grey.size()!=ship_marks::kBytes)return;
    for(unsigned k=0;k<4;++k) {
        Icon &o=a.marks[16+k];o.w=o.h=48;o.px.resize(48*48*4);
        for(unsigned y=0;y<48;++y)for(unsigned x=0;x<48;++x) {
            const std::uint8_t *p=&grey[(static_cast<size_t>(y)*ship_marks::kW+k*48+x)*2];std::uint8_t *q=&o.px[(static_cast<size_t>(y)*48+x)*4];q[0]=q[1]=q[2]=p[0];q[3]=p[1];
        }
    }
}
template<class Read> inline void load_marks(Assets &a,const std::vector<face_files::Entry> &entries,Read read) {
    using namespace face_files;load_ship_marks(a);
    for(int t=0;t<2;++t) {
        const Entry *table=nullptr,*g1t=nullptr;
        for(const Entry &e:entries)if(e.body && e.type==kTypeSprite && e.ktid==(t?kMarkTable2:kMarkTable)) {table=&e;break;}
        if(!table)continue;
        for(const Entry &e:entries)if(e.body && e.type==kTypeG1T && e.bank==table->bank && e.sub==table->sub && table->offset>=e.offset+e.size && table->offset-(e.offset+e.size)<16) {g1t=&e;break;}
        std::vector<std::uint8_t> raw,plain;if(!g1t || !read(*table,raw) || !decompress_entry(raw.data(),raw.size(),plain) || !read(*g1t,raw))continue;
        bool all=true;
        for(int i=t?15:1;i<(t?16:15);++i) {
            Cell c;Icon &o=a.marks[static_cast<size_t>(i)];const std::string name="000_cmn_icon_jin_"+std::to_string(i);
            if(!sprite_cell(plain.data(),plain.size(),name.c_str(),c) || !cell_from_g1t_entry(raw.data(),raw.size(),c,o.px,o.w,o.h)) {o=Icon{};all=false;}
        }
        if(all)a.got|=t?4u:2u;
        if(t)continue;
        all=true;   // the game's own button in the same table: 0 as it is, 1 under the mouse, 2 pressed, 3 not to be pressed (user 2026-12-24 「버튼 그림만 쫌 바꿀까 아 너무 AI티가나고」)
        static const char *const kScroll[3]={"000_cmn_scr_base","000_cmn_scr_bar_1","000_cmn_scr_bar_2"};   // the line, the gold handle (never the white one), the handle held
        for(int i=0;i<7;++i) {
            Cell c;Icon &o=i<4?a.faces[static_cast<size_t>(i)]:a.scroll[static_cast<size_t>(i-4)];const std::string name=i<4?"000_cmn_btn_hanyo_l_"+std::to_string(i):kScroll[i-4];
            if(sprite_cell(plain.data(),plain.size(),name.c_str(),c) && cell_from_g1t_entry(raw.data(),raw.size(),c,o.px,o.w,o.h))trim(o);else o=Icon{};
            all=all && !o.px.empty();
        }
        if(all)a.got|=16u;
    }
}
template<class Read> inline void load_font(Assets &a,const std::vector<face_files::Entry> &entries,Read read) {
    for(const std::uint32_t id:{kFontA,kFontB})for(const face_files::Entry &e:entries)if(!(a.got&8) && e.body && e.type==kTypeFont && e.ktid==id) {
        std::vector<std::uint8_t> raw;if(read(e,raw) && a.font.open(std::move(raw)))a.got|=8;
    }
}
// ---------------------------------------------------------------- painting
struct Picture {std::vector<unsigned> px;int w=0,h=0;};   // 0xAARRGGBB, colours multiplied by the alpha
using Faces=std::unordered_map<unsigned,std::shared_ptr<const Face>>;
struct Ink {float r,g,b;};
constexpr Ink kIvory={238,228,200},kDim={204,194,170},kGold={240,204,120},kDark={52,34,20},kDarkDim={104,84,60},kWine={134,26,18};
struct Canvas {
    int w,h;float k;std::vector<float> px;   // premultiplied r, g, b, a in 0..1 of alpha, 0..255 of colour
    Canvas(int w_,int h_,float k_):w(w_),h(h_),k(k_),px(static_cast<size_t>(w_)*static_cast<size_t>(h_)*4,0.0f) {}
    void put(int x,int y,float r,float g,float b,float a) {   // premultiplied
        if(x<0 || y<0 || x>=w || y>=h || a<=0)return;
        float *d=&px[(static_cast<size_t>(y)*static_cast<size_t>(w)+static_cast<size_t>(x))*4];const float q=1-a;d[0]=r+d[0]*q;d[1]=g+d[1]*q;d[2]=b+d[2]*q;d[3]=a+d[3]*q;
    }
    // A part of an RGBA picture (sx.. in its pixels) over x, y, ww, hh in design units: the mean of the pixels under each of ours.
    template<class Paint> void sample(const std::uint8_t *p,int pw,int ph,int ch,float sx,float sy,float sw,float sh,float x,float y,float ww,float hh,Paint paint) {
        x*=k;y*=k;ww*=k;hh*=k;if(ww<=0 || hh<=0 || !p)return;
        const float du=sw/ww,dv=sh/hh;const int nx=(std::max)(1,(std::min)(6,static_cast<int>(std::ceil(du)))),ny=(std::max)(1,(std::min)(6,static_cast<int>(std::ceil(dv))));
        for(int j=static_cast<int>(std::floor(y));j<y+hh;++j)for(int i=static_cast<int>(std::floor(x));i<x+ww;++i) {
            if(i<0 || j<0 || i>=w || j>=h)continue;
            float sum[4]={};
            for(int b=0;b<ny;++b)for(int a=0;a<nx;++a) {
                const float u=sx+(i+(a+0.5f)/nx-x)*du-0.5f,v=sy+(j+(b+0.5f)/ny-y)*dv-0.5f;if(u<sx-0.5f || v<sy-0.5f || u>sx+sw-0.5f || v>sy+sh-0.5f)continue;
                const int iu=static_cast<int>(std::floor(u)),iv=static_cast<int>(std::floor(v));const float fu=u-iu,fv=v-iv;
                for(int q=0;q<4;++q) {
                    const int xx=(std::max)(0,(std::min)(pw-1,iu+(q&1))),yy=(std::max)(0,(std::min)(ph-1,iv+(q>>1)));const float f=(q&1?fu:1-fu)*(q>>1?fv:1-fv);
                    const std::uint8_t *s=p+(static_cast<size_t>(yy)*static_cast<size_t>(pw)+static_cast<size_t>(xx))*static_cast<size_t>(ch);for(int c=0;c<ch;++c)sum[c]+=s[c]*f;
                }
            }
            for(float &s:sum)s/=static_cast<float>(nx*ny);
            paint(i,j,sum);
        }
    }
    void piece(Assets &a,int i,float from,float rows,float x,float y,float ww,float hh,float light) {   // rows `from`.. of the part
        const art::Part &p=art::kPart[i];if(a.art.empty())return;
        if(a.kept.size()>120)a.kept.clear();                          // another screen size
        Block &o=a.kept[{static_cast<float>(i),from,rows,x,y,ww,hh,k}];
        if(o.px.empty()) {
            o.x=(std::max)(0,static_cast<int>(std::floor(x*k)));o.y=(std::max)(0,static_cast<int>(std::floor(y*k)));
            o.w=(std::max)(0,(std::min)(w,static_cast<int>(std::ceil((x+ww)*k)))-o.x);o.h=(std::max)(0,(std::min)(h,static_cast<int>(std::ceil((y+hh)*k)))-o.y);
            o.px.assign(static_cast<size_t>(o.w)*static_cast<size_t>(o.h)*4+4,0.0f);
            sample(a.art.data()+p.at,p.w,p.h,4,0,from,static_cast<float>(p.w),rows,x,y,ww,hh,[&](int px_,int py_,const float *s) {
                if(px_<o.x+o.w && py_<o.y+o.h)std::copy(s,s+4,&o.px[(static_cast<size_t>(py_-o.y)*static_cast<size_t>(o.w)+static_cast<size_t>(px_-o.x))*4]);});
        }
        const float *s=o.px.data();
        for(int j=0;j<o.h;++j)for(int q=0;q<o.w;++q,s+=4) {const auto l=[&](float v) {return (std::min)(s[3],v*light);};put(q+o.x,j+o.y,l(s[0]),l(s[1]),l(s[2]),s[3]/255);}
    }
    void part(Assets &a,int i,float x,float y,float ww,float hh,float light=1) {piece(a,i,0,static_cast<float>(art::kPart[i].h),x,y,ww,hh,light);}
    // A button of the game, or a part of its scroll bar: the corners keep their size, the rest is pulled. Without the file: its middle colour.
    void button(const Icon &o,const Ink &plain,float left,float W,float H,float c=6) {
        const int pw=static_cast<int>(o.w),ph=static_cast<int>(o.h);
        const auto from=[c](float d,float all,int n) {const float m=static_cast<float>(n);return (d<c?d:d>all-c?m-(all-d):c+(d-c)*(m-2*c)/(all-2*c))-0.5f;};
        const int x0_=static_cast<int>(left*k+0.5f),x1_=(std::min)(w,static_cast<int>((left+W)*k+0.5f));
        for(int j=0;j<h;++j)for(int i=x0_;i<x1_;++i) {
            if(o.px.empty()) {put(i,j,plain.r,plain.g,plain.b,1);continue;}
            const float u=from((i+0.5f)/k-left,W,pw),v=from((j+0.5f)/k,H,ph);const int iu=static_cast<int>(std::floor(u)),iv=static_cast<int>(std::floor(v));float s[4]={};
            for(int q=0;q<4;++q) {
                const int x=(std::max)(0,(std::min)(pw-1,iu+(q&1))),y=(std::max)(0,(std::min)(ph-1,iv+(q>>1)));const float f=(q&1?u-iu:1-u+iu)*(q>>1?v-iv:1-v+iv);
                const std::uint8_t *p=&o.px[(static_cast<size_t>(y)*o.w+static_cast<size_t>(x))*4];const float a=p[3]*f/255;s[3]+=a;for(int e=0;e<3;++e)s[e]+=p[e]*a;
            }
            put(i,j,s[0],s[1],s[2],s[3]);
        }
    }
    void stain(Assets &a,int i,float x,float y,float ww,float hh,const Ink &c) {   // the shape of a part of the art in one colour
        const art::Part &p=art::kPart[i];if(a.art.empty())return;
        sample(a.art.data()+p.at,p.w,p.h,4,0,0,static_cast<float>(p.w),static_cast<float>(p.h),x,y,ww,hh,[&](int px_,int py_,const float *s) {const float q=s[3]/255;put(px_,py_,c.r*q,c.g*q,c.b*q,q);});
    }
    void portrait(const std::vector<std::uint8_t> &p,int pw,int ph,float sx,float sy,float sw,float sh,float x,float y,float ww,float hh,float round=0) {
        if(p.size()<static_cast<size_t>(pw)*static_cast<size_t>(ph)*4)return;
        sample(p.data(),pw,ph,4,sx,sy,sw,sh,x,y,ww,hh,[&](int i,int j,const float *s) {
            float a=s[3]/255;if(round>0)a*=(std::max)(0.0f,(std::min)(1.0f,round*k+0.5f-std::hypot(i+0.5f-(x+ww/2)*k,j+0.5f-(y+hh/2)*k)));
            put(i,j,s[0]*a,s[1]*a,s[2]*a,a);});
    }
    // Shapes go into `shape` once (0..1 over the box x0.. in pixels), then onto the picture: a dark edge round them, then the colour.
    std::vector<float> shape;int x0=0,y0=0,bw=0,bh=0;
    void begin(float x,float y,float ww,float hh) {x0=static_cast<int>(std::floor(x*k))-3;y0=static_cast<int>(std::floor(y*k))-3;bw=static_cast<int>(std::ceil(ww*k))+7;bh=static_cast<int>(std::ceil(hh*k))+7;shape.assign(static_cast<size_t>(bw)*static_cast<size_t>(bh),0.0f);}
    void add(int i,int j,float v) {i-=x0;j-=y0;if(i>=0 && j>=0 && i<bw && j<bh) {float &d=shape[static_cast<size_t>(j)*static_cast<size_t>(bw)+static_cast<size_t>(i)];d=(std::min)(1.0f,(std::max)(d,v));}}
    void flush(const Ink &c,bool edge) {
        const float reach=1.4f*(std::max)(1.0f,k);const int n=static_cast<int>(std::ceil(reach));
        for(int pass=edge?0:1;pass<2;++pass)for(int j=0;j<bh;++j)for(int i=0;i<bw;++i) {
            float v=0;
            if(pass)v=shape[static_cast<size_t>(j)*static_cast<size_t>(bw)+static_cast<size_t>(i)];
            else for(int b=-n;b<=n;++b)for(int a=-n;a<=n;++a) {
                if(i+a<0 || j+b<0 || i+a>=bw || j+b>=bh)continue;
                const float s=shape[static_cast<size_t>(j+b)*static_cast<size_t>(bw)+static_cast<size_t>(i+a)];if(s>v)v=(std::max)(v,s*(std::max)(0.0f,(std::min)(1.0f,reach+1-std::hypot(static_cast<float>(a),static_cast<float>(b))))*0.9f);
            }
            const Ink t=pass?c:Ink{14,11,9};if(v>0)put(i+x0,j+y0,t.r*v,t.g*v,t.b*v,v);
        }
    }
    void mark(const Icon &o,float cx,float cy,float size,const Ink &c) {   // white in the file: its shape is the alpha
        if(o.px.empty())return;
        const float x=cx-size/2,y=cy-size/2;begin(x,y,size,size);
        sample(o.px.data(),static_cast<int>(o.w),static_cast<int>(o.h),4,0,0,static_cast<float>(o.w),static_cast<float>(o.h),x,y,size,size,[&](int i,int j,const float *s) {add(i,j,s[3]/255);});
        flush(c,true);
    }
    static float width(Assets &a,const std::wstring &s,float size) {float n=0;for(const wchar_t c:s)n+=static_cast<float>(a.font.get(c).step);return n*size/64;}
    // One line of the game's letters, `size` high, its middle at cy; smaller when it would not fit. how: 0 left, 1 middle, 2 right.
    float text(Assets &a,const std::wstring &s,float x,float cy,float room,float size,const Ink &c,int how=0,bool edge=false) {
        float n=width(a,s,size);if(n>room && n>0) {size=(std::max)(size*0.6f,size*room/n);n=width(a,s,size);}
        x+=how==1?(room-n)/2:how==2?room-n:0;const float f=size/64,base=cy+size*0.36f;if(n<=0)return 0;
        begin(x-size*0.2f,cy-size,n+size*0.4f,size*2);
        for(const wchar_t q:s) {
            const Glyph &g=a.font.get(q);
            if(!g.px.empty())sample(g.px.data(),g.w,g.h,1,0,0,static_cast<float>(g.w),static_cast<float>(g.h),x+g.left*f,base-g.base*f,g.w*f,g.h*f,[&](int i,int j,const float *v) {add(i,j,v[0]/255*1.15f);});
            x+=g.step*f;
        }
        flush(c,edge);
        return n;
    }
    void take(Picture &out) const {
        out.w=w;out.h=h;out.px.resize(static_cast<size_t>(w)*static_cast<size_t>(h));
        for(size_t i=0;i<out.px.size();++i) {
            const float *d=&px[i*4];const auto b=[](float v) {return static_cast<unsigned>((std::max)(0.0f,(std::min)(255.0f,v+0.5f)));};
            out.px[i]=b(d[3]*255)<<24|b(d[0])<<16|b(d[1])<<8|b(d[2]);
        }
    }
};
inline bool bright(const Assets &a,int i) {   // is the place of the letters light? then the ink is dark
    if(a.art.empty())return false;
    const art::Part &p=art::kPart[i];double sum=0;int n=0;
    for(int y=p.h/3;y<p.h*2/3;y+=3)for(int x=p.w*62/100;x<p.w*92/100;x+=5) {const std::uint8_t *s=a.art.data()+p.at+(static_cast<size_t>(y)*static_cast<size_t>(p.w)+static_cast<size_t>(x))*4;sum+=s[0]*0.3+s[1]*0.6+s[2]*0.1;++n;}
    return n && sum/n>120;
}
// The places inside a row of the art, as parts of its width and height: the portrait, the round place, the letters. The two row pictures differ a little.
struct Place {float x,y,w,h,dot_x,dot_y;};
constexpr Place kPlain={0.0435f,0.176f,0.3864f,0.647f,0.520f,0.504f},kPicked={0.0531f,0.219f,0.3701f,0.564f,0.5279f,0.505f};
constexpr float kTextX=0.605f,kTextR=0.955f;
// Every part of the window is a picture of its own, painted again only when what it shows changes: one more officer or another choice never touches the rest.
enum Kind {Title,Foot,Keep,KeepLit,KeepDown,Undo,UndoLit,UndoDown,Body,Base,Head,Line,Track,Grip,GripDown};
struct Tile {int kind=0;unsigned id=0;std::wstring key;Row row;bool on=false;std::wstring text;int n=0;};
inline std::wstring count_word(const Model &m) {size_t set=0;for(const Row &r:m.rows)set+=r.set?1u:0u;return L"여러 부대 이동  "+std::to_wstring(set)+L"/"+std::to_wstring(m.rows.size());}
// The buttons under the list. The first (user 2026-12-24 「조조 위로 6헥스 찍으면 다른부대도 자기 위치에서 위로 6헥스」): on = the next cell pressed sends all of
// them 진군, each as far and the same way from where it stands as the chosen one; then it is off again. The other takes all orders away (「모두 명령 취소가 필요해」, no button for one officer).
constexpr const wchar_t *kKeepWord=L"대열 그대로 진군",*kUndoWord=L"모두 명령 취소",*kKeepNote=L"칸을 누르면 모두 대열 그대로 진군",*kListNote=L"초상화를 끌어 놓으면 진군합니다";
inline float grip_length(size_t rows) {return static_cast<float>(kRow*kRows)*kRows/static_cast<float>((std::max)(static_cast<size_t>(kRows),rows));}
inline float grip_top(const Model &m) {const int most=max_scroll(m);return most?(static_cast<float>(kRow*kRows)-grip_length(m.rows.size()))*static_cast<float>(m.scroll)/static_cast<float>(most):0.0f;}
// All the window needs, what is on the screen first. `seed` = whatever else a picture depends on (the size of the screen).
inline std::vector<Tile> tiles(const Model &m,const Faces &faces,const std::wstring &seed) {
    std::vector<Tile> v;if(m.rows.empty())return v;
    const auto add=[&](int kind,unsigned id,const std::wstring &key) -> Tile & {v.push_back({});v.back().kind=kind;v.back().id=id;v.back().key=seed+key;return v.back();};
    const auto look=[&](const Row &r) {const auto f=faces.find(r.face);return r.name+L"|"+std::to_wstring(r.mark)+(f!=faces.end() && f->second?L"|f":L"|");};
    const int n=static_cast<int>(m.rows.size());
    for(int i=0;i<n;++i) {const Row &r=m.rows[static_cast<size_t>(i)];const bool on=i==m.current;Tile &t=add(Head,r.id,look(r)+(on?L"|1":L"|0"));t.row=r;t.on=on;}
    for(int pass=0;pass<2;++pass) {
        for(int i=0;i<n;++i)if((i>=m.scroll && i<m.scroll+kRows)==(pass==0)) {
            const Row &r=m.rows[static_cast<size_t>(i)];const bool on=i==m.current;
            Tile &t=add(Line,r.id,look(r)+(on?L"|1|":L"|0|")+(r.set?L"1|":L"0|")+std::to_wstring(r.days)+L"|"+r.command);t.row=r;t.on=on;
        }
        if(pass)break;
        const std::wstring c=count_word(m);add(Title,0,c).text=c;add(Foot,0,m.note).text=m.note;add(Body,0,L"");add(Base,0,L"");
        for(const int q:{Keep,KeepLit})add(q,0,m.keep?L"1":L"0").on=m.keep;
        add(KeepDown,0,L"");add(UndoDown,0,L"");   // these and the Lit ones are there before the mouse is
        {   // lit when there is an order (or relays) to take away
            const bool any=std::any_of(m.rows.begin(),m.rows.end(),[](const Row &q) {return q.away;});
            for(const int q:{Undo,UndoLit})add(q,0,any?L"1":L"0").on=any;
        }
        add(Track,0,std::to_wstring(seen(m))).n=seen(m);if(max_scroll(m))for(const int q:{Grip,GripDown})add(q,0,std::to_wstring(n)).n=n;
    }
    return v;
}
inline void size_of(const Tile &t,float &w,float &h) {
    switch(t.kind) {
        case Title:w=kFrame;h=kTitleH;break;case Foot:w=kAll;h=kFoot;break;case Keep:case KeepLit:case KeepDown:case Undo:case UndoLit:case UndoDown:w=kBtnW;h=kBtnH;break;case Body:w=kFrame;h=4;break;case Base:w=kFrame;h=kBaseH;break;case Head:w=kBubble;h=kCellH;break;case Line:w=kW;h=kRow;break;
        case Track:w=kBarW;h=static_cast<float>(kRow*t.n);break;default:w=kBarW;h=grip_length(static_cast<size_t>(t.n));break;
    }
}
inline bool paint(const Tile &t,const Faces &faces,Assets &a,float k,Picture &out) {
    if(a.art.empty())return false;
    float w,h;size_of(t,w,h);Canvas c(static_cast<int>(w*k+0.5f),static_cast<int>(h*k+0.5f),k);const Row &r=t.row;
    const auto f=faces.find(r.face);const bool face=f!=faces.end() && f->second;const Icon &mark=a.marks[static_cast<size_t>(r.mark<1 || r.mark>19?1:r.mark)];
    if(t.kind==Title) {c.part(a,art::kTitle,0,0,kFrame,kTitleH);c.text(a,t.text,60,kTitleH*0.52f,kFrame-120,29,kIvory,1,true);}
    else if(t.kind==Foot) {c.text(a,t.text,6,kFoot*0.5f,kAll-12,23,kGold,1,true);}
    else if(t.kind==Body)c.part(a,art::kBody,0,0,kFrame,4);
    else if(t.kind==Base)c.part(a,art::kBase,0,0,kFrame,kBaseH);
    else if(t.kind<=UndoDown) {   // on, or pressed: red, and the icon and the word lie deeper. On stays red under the mouse, or a press would not show
        const bool keep=t.kind<=KeepDown,down=t.kind==KeepDown || t.kind==UndoDown;const int s=down || (keep && t.on)?2:!keep && !t.on?3:t.kind==KeepLit || t.kind==UndoLit?1:0;const float y=down?2.5f:0;
        static constexpr Ink plain[4]={{216,212,190},{246,192,48},{112,46,24},{52,51,51}},ink[4]={{40,34,26},{48,30,10},{250,236,206},{130,128,122}};
        c.button(a.faces[static_cast<size_t>(s)],plain[s],0,kBtnW,kBtnH);
        c.stain(a,keep?art::kForm:art::kUndo,kBtnW/2-27,8+y,54,43,ink[s]);c.text(a,keep?kKeepWord:kUndoWord,11,69+y,kBtnW-22,26,ink[s],1,false);
    }
    else if(t.kind==Track)c.button(a.scroll[0],Ink{197,202,189},kBarW/2-2,4,h,1);
    else if(t.kind==Grip)c.button(a.scroll[1],Ink{249,192,40},kBarW/2-8,16,h);
    else if(t.kind==GripDown)c.button(a.scroll[2],Ink{112,49,24},kBarW/2-8,16,h);
    else if(t.kind==Head) {   // the round portrait, the officer's name under it; the map uses the round part alone
        const float b=kBubble,mid=b*0.489f,in=b*0.434f,all=static_cast<float>(face_files::kLarge);
        c.part(a,art::kRing,1,1,b-2,b-2,t.on?1.25f:1.0f);   // march1227-3 (user 2026-12-27 「테두리 더 가늘게」): a thin rim, the face fills the rest; the badge lies over the face
        if(face)c.portrait(f->second->head,static_cast<int>(face_files::kLarge),static_cast<int>(face_files::kLarge),0,0,all,all,mid-in,mid-in,in*2,in*2,in);
        c.part(a,art::kBadge,1,1,b-2,b-2);c.mark(mark,b*0.79f,b*0.78f,27,kIvory);c.text(a,r.name,2,b+kName*0.45f,b-4,20,t.on?kGold:kIvory,1,true);
    } else {
        const int part=t.on?art::kPick:r.set?art::kDone:art::kRow;h=kRow-1;c.part(a,part,0,0,kW,h);
        const Place &q=t.on?kPicked:kPlain;const float pw=kW*q.w,ph=h*q.h,cut=kStripH*pw/ph;
        if(face)c.portrait(f->second->strip,kStripW,kStripH,(std::max)(0.0f,(kStripW-cut)/2),0,(std::min)(cut,static_cast<float>(kStripW)),kStripH,kW*q.x,h*q.y,pw,ph);
        c.mark(mark,kW*q.dot_x,h*q.dot_y,31,kIvory);
        const bool light=bright(a,part);const Ink ink=light?kDark:kIvory,low=light?(r.set?kWine:kDarkDim):(r.set?kGold:kDim);const float tx=kW*kTextX,tw=kW*(kTextR-kTextX);
        const std::wstring day=r.days>=0?std::to_wstring(r.days)+L"일":std::wstring();const float dw=day.empty()?0:c.text(a,day,tx,h*0.33f,tw,21,low,2,!light)+6;
        c.text(a,r.name,tx,h*0.33f,tw-dw,26,ink,0,!light);c.text(a,r.command,tx,h*0.67f,tw,21,low,0,!light);
    }
    c.take(out);return true;
}
// A thing that glides to its place and comes in gently. `part` of the way each frame.
struct Glide {float x=0,y=0,a=0;};
inline float glide_part(float ms) {return 1-std::exp(-(std::max)(0.0f,(std::min)(100.0f,ms))/70);}
inline void glide(Glide &g,float x,float y,float part) {g.x+=(x-g.x)*part;g.y+=(y-g.y)*part;g.a+=(1-g.a)*part;if(std::fabs(x-g.x)<0.3f)g.x=x;if(std::fabs(y-g.y)<0.3f)g.y=y;if(g.a>0.99f)g.a=1;}
}
