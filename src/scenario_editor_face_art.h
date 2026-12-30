#pragma once
// audit1226-11: one picture of the player's becomes the three sizes of an officer's face (docs in development/audit_20261226/PICTURE_MAKER.md 1).
// Large 1024 x 1024 with the picture in x 122..902, y 1..1021; middle 1024 x 1024 with a narrower cut of the same in x 13..623, y 0..900; small
// 512 x 512 of which the game shows the left 484 (scenario_editor_art.h SmallShown). Measured on the game's own faces. Pure; no game call.
#include "scenario_editor_art.h"
namespace art {
struct FaceFrame {double cx=0,cy=0,side=0;};   // the box the small one shows, in pixels of the picture: its middle and its height; it is 484/512 as wide
constexpr unsigned FaceSide=1024,LargeLeft=122,LargeTop=1,LargeWide=780,LargeHigh=1020,MiddleLeft=13,MiddleWide=610,MiddleHigh=900,FaceSmall=512,FaceSmallWide=484;
struct Box {unsigned l=0,t=0,r=0,b=0;bool any() const {return l<r && t<b;}};
inline Box seen(const Image &m) {Box x{m.w,m.h,0,0};for(unsigned v=0;v<m.h;++v)for(unsigned u=0;u<m.w;++u)if(m.at(u,v)[3]>8) {x.l=std::min(x.l,u);x.r=std::max(x.r,u+1);x.t=std::min(x.t,v);x.b=std::max(x.b,v+1);}return x;}
inline bool see_through(const Image &m) {   // has it an empty background of its own: a tenth of the picture
    size_t n=0;for(size_t i=3;i<m.px.size();i+=4)n+=m.px[i]<=8;return n*10>=m.px.size()/4;
}
inline FaceFrame frame_default(const Image &m) {
    FaceFrame f;const double least=std::min(m.w,m.h);f.cx=m.w/2.0;f.side=least*.5;f.cy=m.h*.05+f.side/2;if(!see_through(m))return f;
    const Box b=seen(m);if(!b.any())return f;
    double sum=0,at=0;for(unsigned v=b.t;v<b.t+std::max(1u,(b.b-b.t)/4);++v)for(unsigned u=b.l;u<b.r;++u) {const double a=m.at(u,v)[3];sum+=a;at+=a*(u+.5);}
    f.side=std::max(16.0,(b.r-b.l)*.55);if(sum>0)f.cx=at/sum;f.cy=b.t+f.side*.44;return f;   // a little room over the head
}
inline Image cut(const Image &m,double left,double top,double wide,double high,unsigned w,unsigned h) {   // that box of the picture in w x h; nothing outside of it
    const int l=static_cast<int>(std::floor(left+.5)),t=static_cast<int>(std::floor(top+.5));const unsigned x=std::max(1u,static_cast<unsigned>(wide+.5)),y=std::max(1u,static_cast<unsigned>(high+.5));
    Image o;o.size(x,y);
    for(unsigned v=0;v<y;++v)for(unsigned u=0;u<x;++u) {const int a=l+static_cast<int>(u),b=t+static_cast<int>(v);if(a>=0 && b>=0 && a<static_cast<int>(m.w) && b<static_cast<int>(m.h))memcpy(o.at(u,v),m.at(static_cast<unsigned>(a),static_cast<unsigned>(b)),4);}
    return scaled(o,w,h);
}
// How the game's own faces end at their edges (the most of 60 officers, edui1227): per cent at every `step` pixels from the edge. The middle one does not fade below: the window cuts it there.
struct EdgeCurve {unsigned step,count;uint8_t part[12];constexpr unsigned reach() const {return step*(count?count-1:0);}
    double at(unsigned d) const {if(d>=reach())return 1;const unsigned k=d/step;const double t=static_cast<double>(d%step)/step;return (part[k]+(part[k+1]-part[k])*t)/100;}};
struct Edges {EdgeCurve side,top,below;};
inline constexpr Edges LargeEdges={{16,10,{4,17,30,44,55,64,74,84,94,100}},{8,9,{4,20,34,47,60,72,81,91,100}},{32,11,{4,18,31,44,54,64,76,84,91,97,100}}},
    MiddleEdges={{4,8,{4,13,25,42,58,77,93,100}},{8,6,{4,25,58,82,95,100}},{0,0,{}}};
inline void fade_edges(Image &m,const Edges &e) {   // only the sides the picture runs over: one that ends by itself stays as it is
    if(!m.w || !m.h || m.w<2*e.side.reach() || m.h<e.top.reach()+e.below.reach())return;
    bool l=false,r=false,t=false,b=false;for(unsigned v=0;v<m.h;++v) {l=l || m.at(0,v)[3]>8;r=r || m.at(m.w-1,v)[3]>8;}
    for(unsigned u=0;u<m.w;++u) {t=t || m.at(u,0)[3]>8;b=b || m.at(u,m.h-1)[3]>8;}
    for(unsigned v=0;v<m.h;++v)for(unsigned u=0;u<m.w;++u) {
        double k=1;if(l)k*=e.side.at(u);if(r)k*=e.side.at(m.w-1-u);if(t)k*=e.top.at(v);if(b)k*=e.below.at(m.h-1-v);
        uint8_t *p=m.at(u,v);p[3]=static_cast<uint8_t>(p[3]*k+.5);
    }
}
inline void on_sky(Image &m) {   // the small one has no holes: the colours of the original's
    static const double up[3]={0x5B,0x6B,0x82},low[3]={0xA9,0xB4,0xC2};
    for(unsigned v=0;v<m.h;++v)for(unsigned u=0;u<m.w;++u) {uint8_t *p=m.at(u,v);const double a=p[3]/255.0,g=v/static_cast<double>(std::max(1u,m.h-1));for(unsigned c=0;c<3;++c)p[c]=static_cast<uint8_t>(p[c]*a+(up[c]+(low[c]-up[c])*g)*(1-a)+.5);p[3]=255;}
}
// A background of one colour made empty, from the edges inwards (a white sleeve inside stays). The two upper corners say the colour: a body often fills the lower ones. false = they are not alike: nothing done.
inline bool key_out(Image &m) {
    if(m.w<8 || m.h<8)return false;
    const uint8_t *corner[2]={m.at(0,0),m.at(m.w-1,0)};int mean[3]={};
    for(unsigned c=0;c<3;++c) {int lo=255,hi=0;for(const uint8_t *p:corner) {lo=std::min<int>(lo,p[c]);hi=std::max<int>(hi,p[c]);mean[c]+=p[c];}if(hi-lo>24)return false;mean[c]/=2;}
    const size_t all=static_cast<size_t>(m.w)*m.h;std::vector<uint8_t> gone(all,0);std::vector<uint32_t> todo;
    const auto like=[&](size_t i) {int d=0;for(unsigned c=0;c<3;++c)d=std::max(d,std::abs(m.px[i*4+c]-mean[c]));return d<=36;};
    const auto take=[&](size_t i) {if(!gone[i] && like(i)) {gone[i]=1;todo.push_back(static_cast<uint32_t>(i));}};
    for(unsigned u=0;u<m.w;++u) {take(u);take(all-1-u);}
    for(unsigned v=0;v<m.h;++v) {take(static_cast<size_t>(v)*m.w);take(static_cast<size_t>(v)*m.w+m.w-1);}
    while(!todo.empty()) {const size_t i=todo.back();todo.pop_back();const size_t u=i%m.w,v=i/m.w;if(u)take(i-1);if(u+1<m.w)take(i+1);if(v)take(i-m.w);if(v+1<m.h)take(i+m.w);}
    for(unsigned v=0;v<m.h;++v)for(unsigned u=0;u<m.w;++u) {   // two pixels of soft edge
        const size_t i=static_cast<size_t>(v)*m.w+u;if(gone[i]) {m.px[i*4+3]=0;continue;}
        unsigned n=0,hit=0;for(int y=-2;y<=2;++y)for(int x=-2;x<=2;++x) {const int a=static_cast<int>(u)+x,b=static_cast<int>(v)+y;if(a<0 || b<0 || a>=static_cast<int>(m.w) || b>=static_cast<int>(m.h))continue;++n;hit+=gone[static_cast<size_t>(b)*m.w+static_cast<size_t>(a)];}
        if(hit)m.px[i*4+3]=static_cast<uint8_t>(m.px[i*4+3]*(n-hit)/n);
    }
    return true;
}
struct FaceImages {Image part[3];};   // large, middle, small: as the game shows them
// gamecheck1227-14: what each of the three shows of the picture, as a box in it: FaceFrame with the height of the box as its side; how wide it is goes by the size.
constexpr unsigned FaceSizes=3,FitWide[FaceSizes]={LargeWide,MiddleWide,FaceSmallWide},FitHigh[FaceSizes]={LargeHigh,MiddleHigh,FaceSmall};
constexpr double fit_ratio(unsigned size) {return static_cast<double>(FitWide[size])/FitHigh[size];}
// The box of the large one when the three go by one frame: all of its height for a picture that is wider; for a taller one all of its width, from the top (its feet go), unless it has an empty background: then whole, on the lower edge.
struct LargeBox {enum Way:unsigned {Wide,Tall,Whole} way=Wide;double k=0,left=0;int at=0,middle=0;};   // k: pixels made of one of the picture. at: where a whole one begins. middle: where the middle one begins in the large one
inline LargeBox large_box(unsigned w,unsigned h,bool empty,const FaceFrame &f) {   // empty: see_through of the picture, which looks at every pixel
    LargeBox b;
    if(static_cast<double>(w)/h>=static_cast<double>(LargeWide)/LargeHigh) {b.k=static_cast<double>(LargeHigh)/h;const double wide=LargeWide/b.k;b.left=std::max(0.0,std::min(w-wide,f.cx-wide/2));}
    else if(!empty) {b.way=LargeBox::Tall;b.k=static_cast<double>(LargeWide)/w;}
    else {b.way=LargeBox::Whole;b.k=static_cast<double>(LargeHigh)/h;b.at=static_cast<int>(LargeWide-std::max(1u,std::min(LargeWide,static_cast<unsigned>(w*b.k+.5))))/2;}
    b.middle=std::max(0,std::min(static_cast<int>(LargeWide-MiddleWide),static_cast<int>((f.cx-b.left)*b.k+b.at-MiddleWide/2.0+.5)));return b;
}
inline FaceFrame frame_of(unsigned size,unsigned w,unsigned h,bool empty,const FaceFrame &f) {   // the box one size has when the three go by the frame f
    if(size>1 || !w || !h)return f;
    const LargeBox b=large_box(w,h,empty,f);const double left=b.left-b.at/b.k,high=FitHigh[size]/b.k;return {left+((size?b.middle:0)+FitWide[size]/2.0)/b.k,high/2,high};
}
inline Image small_page(Image low) {   // 484 x 512 into the page of the small one
    on_sky(low);Image o;o.size(FaceSmall,FaceSmall);put(o,low,0,0);
    for(unsigned v=0;v<FaceSmall;++v)for(unsigned u=FaceSmallWide;u<FaceSmall;++u)memcpy(o.at(u,v),low.at(FaceSmallWide-1,v),4);   // what is not shown: no dark edge comes in from the side
    return o;
}
inline Image face_image(unsigned size,const Image &m,const FaceFrame &f,const Image *under=nullptr) {   // one size out of a box of its own. under: as in face_images
    Image o;if(size>=FaceSizes || !m.w || !m.h || !(f.side>=4))return o;
    const double wide=f.side*fit_ratio(size);Image box=cut(size==2 && under && under->w==m.w && under->h==m.h?*under:m,f.cx-wide/2,f.cy-f.side/2,wide,f.side,FitWide[size],FitHigh[size]);
    if(size==2)return small_page(std::move(box));
    fade_edges(box,size?MiddleEdges:LargeEdges);o.size(FaceSide,FaceSide);put(o,box,size?MiddleLeft:LargeLeft,size?0:LargeTop);return o;
}
inline FaceImages face_images(const Image &m,const FaceFrame &f,const Image *under=nullptr) {   // the three by one frame, which is the box of the small one. under: the small one is cut out of this picture (of the same size) and keeps its background
    FaceImages o;if(!m.w || !m.h || !(f.side>=4))return o;
    Image box;box.size(LargeWide,LargeHigh);const LargeBox b=large_box(m.w,m.h,see_through(m),f);
    if(b.way==LargeBox::Wide)box=cut(m,b.left,0,LargeWide/b.k,m.h,LargeWide,LargeHigh);
    else if(b.way==LargeBox::Tall)box=cut(m,0,0,m.w,LargeHigh/b.k,LargeWide,LargeHigh);
    else put(box,scaled(m,std::max(1u,std::min(LargeWide,static_cast<unsigned>(m.w*b.k+.5))),LargeHigh),b.at,0);
    Image less;less.size(MiddleWide,MiddleHigh);for(unsigned v=0;v<MiddleHigh;++v)memcpy(less.at(0,v),box.at(static_cast<unsigned>(b.middle),v),static_cast<size_t>(MiddleWide)*4);
    fade_edges(box,LargeEdges);fade_edges(less,MiddleEdges);
    o.part[0].size(FaceSide,FaceSide);put(o.part[0],box,LargeLeft,LargeTop);
    o.part[1].size(FaceSide,FaceSide);put(o.part[1],less,MiddleLeft,0);
    o.part[2]=face_image(2,m,f,under);
    return o;
}
struct FaceFiles {std::string part[3];bool good() const {return !part[0].empty() && !part[1].empty() && !part[2].empty();}};
inline FaceFiles face_parts(const FaceImages &i) {FaceFiles f;for(unsigned k=0;k<3;++k)if(i.part[k].w)f.part[k]=zp1_of(page_of(i.part[k]));return f;}
}
