#pragma once
// breath1229 (user 2026-12-29): one picture of a face becomes the three pieces the game's own faces breathe with (docs/SCENARIO_EDITOR.md 「새 얼굴 숨쉬기」). The original draws, over one another,
// the lower body b (still), the upper body a (1 -> 1.008 -> 1 about 318,450) and head and shoulders c (up 5, right .5), each twice, out of one page of 2048 x 1024: 636 x 900 at x 0 (a), 637 (b), 1274 (c).
// Two curves say where the pieces end: between head and upper body, and between upper and lower body. Pure; no game call.
#include "scenario_editor_face_art.h"
#include <atomic>
#include <thread>
namespace breath {
constexpr int Wide=636,High=900,Gap=60,Least=5,Side=20,Room=8;   // of a piece; between the two curves; from the upper and the lower edge; between two points; points of a curve
constexpr unsigned PageWide=2048,PageHigh=1024,Lines=2,Cells=1+Lines*Room;
struct Point {int x=0,y=0;bool operator==(const Point &o) const {return x==o.x && y==o.y;}bool operator!=(const Point &o) const {return !(*this==o);}};
using Line=std::vector<Point>;
struct Curve {bool on=false;Line line[Lines];bool operator==(const Curve &o) const {return on==o.on && line[0]==o.line[0] && line[1]==o.line[1];}bool operator!=(const Curve &o) const {return !(*this==o);}};   // 0 under head and shoulders, 1 under the upper body
inline int lim(double y) {return static_cast<int>(std::max<double>(Least,std::min<double>(High-Least,std::floor(y+.5))));}
inline bool good(const Line &l) {
    if(l.size()<2 || l.size()>Room || l.front().x!=0 || l.back().x!=Wide)return false;
    for(size_t i=0;i<l.size();++i)if(l[i].y<Least || l[i].y>High-Least || (i && l[i].x-l[i-1].x<Side))return false;
    return true;
}
inline bool good(const Curve &c) {return good(c.line[0]) && good(c.line[1]);}
constexpr double ChinUsual=345,HeadUsual=430;   // of the game's own middle pictures: where the chin is, and how high the box of the small one stands in them
inline Curve first_curve(double chin=ChinUsual,double head=HeadUsual) {   // where the curves begin: 160 under the chin of a head of the usual size
    const double y=std::max(180.0,std::min(720.0,chin+160*std::max(.6,std::min(1.4,head/HeadUsual))));Curve c;c.on=true;
    c.line[0]={{0,lim(y-60)},{Wide/2,lim(y)},{Wide,lim(y-60)}};c.line[1]={{0,lim(std::max(780.0,y+Gap))},{Wide/2,lim(std::max(840.0,y+Gap))},{Wide,lim(std::max(780.0,y+Gap))}};return c;
}
inline Curve curve_for(const art::FaceFrame &small_,const art::FaceFrame &middle) {   // both as boxes in the same picture: the chin stands .27 under the middle of the small one
    if(!(small_.side>=4) || !(middle.side>=4))return first_curve();
    const double k=High/middle.side;return first_curve((small_.cy+small_.side*.27-(middle.cy-middle.side/2))*k,small_.side*k);
}
inline double at(const Line &p,double x) {   // through the points and never beyond them
    const size_t n=p.size();if(n<2)return n?p[0].y:0;
    double h[Room],m[Room],t[Room];for(size_t i=0;i+1<n;++i) {h[i]=p[i+1].x-p[i].x;m[i]=(p[i+1].y-p[i].y)/h[i];}
    for(size_t i=0;i<n;++i)t[i]=!i?m[0]:i+1==n?m[n-2]:m[i-1]*m[i]<=0?0:2*m[i-1]*m[i]/(m[i-1]+m[i]);
    size_t i=0;while(i+2<n && x>p[i+1].x)++i;
    const double u=(x-p[i].x)/h[i],v=u*u,w=v*u;return (2*w-3*v+1)*p[i].y+(w-2*v+u)*h[i]*t[i]+(3*v-2*w)*p[i+1].y+(w-v)*h[i]*t[i+1];
}
struct Bounds {float y[Lines][Wide];};
inline Bounds bounds(const Curve &c) {Bounds b;for(int x=0;x<Wide;++x) {const double a=at(c.line[0],x);b.y[0][x]=static_cast<float>(a);b.y[1][x]=static_cast<float>(std::max(a+Gap,at(c.line[1],x)));}return b;}
inline float soft(float y,float a,float b) {const float t=std::max(0.f,std::min(1.f,(y-a)/(b-a)));return t*t*(3-2*t);}
inline void parts_at(const Bounds &b,int x,int y,float (&k)[3]) {   // how much of the picture is in a, b, c; what lies under an edge is whole there, so nothing shines through
    const float v=static_cast<float>(y),up=b.y[0][x],low=b.y[1][x];k[0]=soft(v,up-150,up-90)*(1-soft(v,low-50,low+50));k[1]=soft(v,low-160,low-90);k[2]=1-soft(v,up-50,up+50);
}
// ---- the edits: OpKind::FaceBreath, a = the face, b = the cell, c = its value. Cell 0: 1 breathes, 0 does not; then eight points of each curve, x << 16 | y, 0 = none.
constexpr uint32_t PointMost=static_cast<uint32_t>(Wide)<<16|static_cast<uint32_t>(High-Least);
inline bool cell_ok(uint32_t cell,uint32_t v) {return cell<Cells && (!cell?v<=1:!v || ((v>>16)<=static_cast<uint32_t>(Wide) && (v&0xFFFFu)>=static_cast<uint32_t>(Least) && (v&0xFFFFu)<=static_cast<uint32_t>(High-Least)));}
inline void to_cells(const Curve &c,uint32_t (&v)[Cells]) {
    for(uint32_t &x:v)x=0;
    v[0]=c.on;for(unsigned l=0;l<Lines;++l)for(size_t i=0;i<c.line[l].size() && i<Room;++i)v[1+l*Room+i]=static_cast<uint32_t>(c.line[l][i].x)<<16|static_cast<uint32_t>(c.line[l][i].y);
}
inline bool from_cells(const uint32_t (&v)[Cells],Curve &c) {   // false = nothing is said, or no curve: the face stands still
    Curve o;o.on=v[0]==1;for(unsigned l=0;l<Lines;++l)for(unsigned i=0;i<Room;++i)if(const uint32_t p=v[1+l*Room+i])o.line[l].push_back({static_cast<int>(p>>16),static_cast<int>(p&0xFFFFu)});
    if(!good(o))return false;
    c=std::move(o);return true;
}
// ---- the pieces. The original puts a middle picture of ours on six times (three nodes, twice each) and a piece twice: the half transparent edges come out alike with 1 - (1 - a)^3.
struct Thirds {uint8_t v[256];Thirds() {for(int i=0;i<256;++i) {const double r=1-i/255.0;v[i]=static_cast<uint8_t>(255*(1-r*r*r)+.5);}}};
inline uint8_t thirds(uint8_t a) {static const Thirds t;return t.v[a];}
template<class F> inline void side_by_side(unsigned n,const F &f) {   // a few threads: the picture is made while the window waits
    const unsigned most=std::min(4u,std::max(1u,std::thread::hardware_concurrency()/2));std::atomic<unsigned> next{0};const auto run=[&] {for(unsigned i;(i=next++)<n;)f(i);};
    std::vector<std::thread> t;t.reserve(most);for(unsigned i=1;i<most;++i) {try {t.emplace_back(run);} catch(...) {break;}}
    run();for(std::thread &x:t)x.join();
}
constexpr int PieceLeft[3]={0,637,1274};
inline std::string page_of_pieces(const art::Image &m,const Curve &c) {   // m: the middle picture, 1024 x 1024; the page as the game reads it (GT1G), empty = no such picture
    if(m.w!=art::FaceSide || m.h!=art::FaceSide || !good(c))return {};
    const Bounds b=bounds(c);std::string s=art::page_head(PageWide,PageHigh);uint8_t *const to=reinterpret_cast<uint8_t *>(&s[art::PageHead]);
    side_by_side(PageHigh/4,[&](unsigned row) {
        uint8_t p[16][4];uint8_t *q=to+static_cast<size_t>(row)*PageWide*4;
        for(unsigned bx=0;bx<PageWide;bx+=4,q+=16) {
            bool any=false;
            for(unsigned k=0;k<16;++k) {
                const int x=static_cast<int>(bx+k%4),y=static_cast<int>(row*4+k/4),n=x>=PieceLeft[2]?2:x>=PieceLeft[1]?1:0,u=x-PieceLeft[n];memset(p[k],0,4);if(y>=High || u>=Wide)continue;
                const uint8_t *from=m.at(static_cast<unsigned>(u),static_cast<unsigned>(y));if(!from[3])continue;
                float w[3];parts_at(b,u,y,w);const uint8_t a=static_cast<uint8_t>(thirds(from[3])*w[n]+.5f);if(!a)continue;
                memcpy(p[k],from,3);p[k][3]=a;any=true;
            }
            if(any)art::block_of(p,q);else memset(q,0,16);
        }
    });
    return s;
}
inline bool middle_of(const std::string &z,art::Image &m) {   // out of the file of the middle size (ours or the game's own tool's)
    std::vector<uint8_t> g;return face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(z.data()),z.size(),g) && art::read_page(g.data(),g.size(),0,m) && m.w==art::FaceSide && m.h==art::FaceSide;
}
// ---- how it moves (the layout cmn_ani_chara_3parts_cn), for the picture in the editor: 0 at rest .. 1 breathed in
constexpr double Seconds=3.33;   // about; the game takes its own time
inline double breath_at(double seconds) {return (1-std::cos(seconds/Seconds*6.283185307179586))/2;}
struct Pieces {art::Image px[3];};   // any scale of 636 x 900, premultiplied: a, b, c
inline Pieces pieces_of(const art::Image &m,const Curve &c,unsigned w,unsigned h) {   // m: 636 x 900 or more of the middle picture
    Pieces o;if(m.w<static_cast<unsigned>(Wide) || m.h<static_cast<unsigned>(High) || !w || !h || !good(c))return o;
    const Bounds b=bounds(c);art::Image whole;whole.size(Wide,High);for(unsigned y=0;y<whole.h;++y)memcpy(whole.at(0,y),m.at(0,y),static_cast<size_t>(Wide)*4);
    const art::Image less=art::scaled(whole,w,h);
    for(art::Image &p:o.px)p.size(w,h);
    for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x) {
        const uint8_t *q=less.at(x,y);if(!q[3])continue;
        float k[3];parts_at(b,std::min(Wide-1,static_cast<int>((x+.5)*Wide/w)),static_cast<int>((y+.5)*High/h),k);
        for(unsigned n=0;n<3;++n) {const double one=thirds(q[3])/255.0*k[n],a=1-(1-one)*(1-one);uint8_t *to=o.px[n].at(x,y);for(unsigned i=0;i<3;++i)to[i]=static_cast<uint8_t>(q[i]*a+.5);to[3]=static_cast<uint8_t>(a*255+.5);}   // twice, as the game
    }
    return o;
}
inline void lay(art::Image &to,const art::Image &p,double zoom,double cx,double cy,double dx,double dy) {   // zoom about cx, cy, then moved; between the pixels
    if(!p.w || !to.w)return;
    for(unsigned y=0;y<to.h;++y) {
        const double v=(y+.5-dy-cy)/zoom+cy-.5;const int v0=static_cast<int>(std::floor(v));const int fv=static_cast<int>((v-v0)*256);if(v0<-1 || v0>=static_cast<int>(p.h))continue;
        for(unsigned x=0;x<to.w;++x) {
            const double u=(x+.5-dx-cx)/zoom+cx-.5;const int u0=static_cast<int>(std::floor(u)),fu=static_cast<int>((u-u0)*256);if(u0<-1 || u0>=static_cast<int>(p.w))continue;
            int sum[4]={};for(int j=0;j<2;++j)for(int i=0;i<2;++i) {const int a=u0+i,b=v0+j,w=(i?fu:256-fu)*(j?fv:256-fv);if(!w || a<0 || b<0 || a>=static_cast<int>(p.w) || b>=static_cast<int>(p.h))continue;const uint8_t *q=p.at(static_cast<unsigned>(a),static_cast<unsigned>(b));for(int c=0;c<4;++c)sum[c]+=q[c]*w;}
            const int a=sum[3]>>16;if(!sum[3])continue;
            uint8_t *q=to.at(x,y);for(int c=0;c<3;++c)q[c]=static_cast<uint8_t>(std::min(255,(sum[c]>>16)+q[c]*(255-a)/255));q[3]=static_cast<uint8_t>(a+q[3]*(255-a)/255);
        }
    }
}
inline void draw(art::Image &to,const Pieces &p,double in) {   // to: the same size, the ground already in it
    const double k=static_cast<double>(p.px[0].h)/High;
    lay(to,p.px[1],1,0,0,0,0);lay(to,p.px[0],1+.008*in,318*k,450*k,0,0);lay(to,p.px[2],1,0,0,.5*in*k,-5*in*k);
}
// ---- the hand
struct Hit {int line=-1,point=-1;};   // point -1: the curve itself
inline double shown_x(const Point &p) {return std::max(16.0,std::min(Wide-16.0,static_cast<double>(p.x)));}   // a point at the edge can be taken too
inline Hit hit(const Curve &c,double x,double y,double near_point=30,double near_line=24) {
    Hit h;double best=near_point;for(int l=0;l<static_cast<int>(Lines);++l)for(size_t i=0;i<c.line[l].size();++i) {const double d=std::hypot(shown_x(c.line[l][i])-x,c.line[l][i].y-y);if(d<best) {best=d;h={l,static_cast<int>(i)};}}
    if(h.line>=0 || !good(c))return h;
    const double u=std::max(0.0,std::min<double>(Wide,x)),d[2]={std::fabs(at(c.line[0],u)-y),std::fabs(at(c.line[1],u)-y)};const int l=d[0]<=d[1]?0:1;if(d[l]<near_line)h.line=l;
    return h;
}
inline Curve moved(const Curve &from,const Hit &h,double dx,double dy) {   // from: as it was when it was taken
    Curve c=from;if(h.line<0)return c;
    Line &l=c.line[h.line];if(h.point<0) {int lo=High,hi=0;for(const Point &p:l) {lo=std::min(lo,p.y);hi=std::max(hi,p.y);}const int m=static_cast<int>(std::max<double>(Least-lo,std::min<double>(High-Least-hi,std::floor(dy+.5))));for(Point &p:l)p.y+=m;return c;}
    const size_t i=static_cast<size_t>(h.point);if(i>=l.size())return c;
    l[i].y=lim(l[i].y+dy);if(i && i+1<l.size())l[i].x=static_cast<int>(std::max<double>(l[i-1].x+Side,std::min<double>(l[i+1].x-Side,std::floor(l[i].x+dx+.5))));
    return c;
}
enum class Twice {None,Added,Gone,Full,Tight,End};
inline Twice pressed_twice(Curve &c,double x,double y) {   // on a point: it goes. On the curve: a new one
    const Hit h=hit(c,x,y);if(h.line<0)return Twice::None;
    Line &l=c.line[h.line];
    if(h.point>=0) {const size_t i=static_cast<size_t>(h.point);if(!i || i+1==l.size())return Twice::End;l.erase(l.begin()+h.point);return Twice::Gone;}
    if(l.size()>=Room)return Twice::Full;
    const int u=static_cast<int>(std::floor(x+.5));size_t n=1;while(n<l.size() && l[n].x<=u)++n;
    if(n>=l.size() || u-l[n-1].x<Side || l[n].x-u<Side)return Twice::Tight;
    l.insert(l.begin()+static_cast<std::ptrdiff_t>(n),Point{u,lim(at(l,u))});return Twice::Added;
}
}
