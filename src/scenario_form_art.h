#pragma once
// edui1228-6: a picture of the player's, or one of our 29 troop shapes, as the picture of a formation: white, 48 x 48, and 24 x 24 with the black rim of the flags, at the size and place of the
// game's own (000_cmn_icon_jin_1..14: ink in columns 3..44 and rows 2..40). No game call. tools/ships/form_marks.py makes the 29 with the same numbers.
#include "scenario_editor_art.h"
#include "form_marks_data.inl"
namespace form_art {
constexpr unsigned Big=48,Small=24;
struct Cover {uint8_t big[Big*Big],small_[Small*Small*2];};   // alpha of a white picture; grey and alpha of the rimmed one
struct Room {unsigned size,left,right,top,bottom;};
constexpr Room BigRoom{48,3,45,3,41},SmallRoom{24,2,22,2,20};
// What is drawn on it, 0..255 for each pixel. A picture with see-through parts: what can be seen, its dark parts half so (one of dark ink the other way round). One without: what differs from the colour of its corners.
inline std::vector<uint8_t> ink_of(const art::Image &m) {
    std::vector<uint8_t> ink(static_cast<size_t>(m.w)*m.h,0);if(ink.empty())return ink;
    const auto light=[](const uint8_t *p) {return (p[0]*77+p[1]*150+p[2]*29)>>8;};
    size_t seen=0,clear=0;unsigned long long count[256]={};for(size_t i=0;i<ink.size();++i) {const uint8_t *p=&m.px[i*4];if(p[3]>=128) {++seen;++count[light(p)];}else ++clear;}
    if(!seen)return ink;
    unsigned l=m.w,r=0,t=m.h,b=0;for(unsigned y=0;y<m.h;++y)for(unsigned x=0;x<m.w;++x)if(m.at(x,y)[3]>8) {l=std::min(l,x);r=std::max(r,x);t=std::min(t,y);b=std::max(b,y);}
    const uint8_t *corner[4]={m.at(l,t),m.at(r,t),m.at(l,b),m.at(r,b)};bool plain=clear*50<ink.size() || seen*100>=static_cast<size_t>(r-l+1)*(b-t+1)*98;   // a full rectangle: its ground is a colour
    for(const uint8_t *c:corner) {plain=plain && c[3]>=250;for(unsigned k=0;k<3;++k)plain=plain && std::abs(static_cast<int>(c[k])-corner[0][k])<=24;}
    if(plain) {
        for(size_t i=0;i<ink.size();++i) {const uint8_t *p=&m.px[i*4];int far_=0;for(unsigned k=0;k<3;++k)far_=std::max(far_,std::abs(static_cast<int>(p[k])-corner[0][k]));ink[i]=static_cast<uint8_t>(p[3]*std::max(0,std::min(255,(far_-28)*2))/255);}
        return ink;
    }
    const auto at=[&](unsigned percent) {unsigned long long n=0;for(unsigned v=0;v<256;++v) {n+=count[v];if(n*100>=seen*static_cast<unsigned long long>(percent))return static_cast<int>(v);}return 255;};
    const int low=at(12),high=at(70);const bool dark=at(50)<90 && high-low>=38;const int from=dark?at(30):low,to=dark?at(88):high;
    for(size_t i=0;i<ink.size();++i) {
        const uint8_t *p=&m.px[i*4];int v=255;
        if(high-low>=38 || dark) {v=std::max(0,std::min(255,(light(p)-from)*255/std::max(1,to-from)));if(dark)v=255-v;v=90+v*165/255;}
        ink[i]=static_cast<uint8_t>(p[3]*v/255);
    }
    return ink;
}
inline std::vector<uint8_t> placed(const art::Image &ink,const Room &room) {   // ink: alpha of a picture cut to what is drawn; as large as it goes, in the middle
    const double k=std::min(static_cast<double>(room.right-room.left)/ink.w,static_cast<double>(room.bottom-room.top)/ink.h);
    const unsigned w=std::max(1u,std::min(room.right-room.left,static_cast<unsigned>(ink.w*k+.5))),h=std::max(1u,std::min(room.bottom-room.top,static_cast<unsigned>(ink.h*k+.5)));
    const art::Image s=art::scaled(ink,w,h);std::vector<uint8_t> out(static_cast<size_t>(room.size)*room.size,0);
    const unsigned x0=room.left+(room.right-room.left-w)/2,y0=room.top+(room.bottom-room.top-h)/2;
    for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x) {const int v=(static_cast<int>(s.at(x,y)[3])-20)*255/204;out[static_cast<size_t>(y0+y)*room.size+x0+x]=static_cast<uint8_t>(std::max(0,std::min(255,v)));}
    return out;
}
inline bool cover_of(const art::Image &m,Cover &o) {   // false = nothing is drawn on it
    memset(&o,0,sizeof(o));const std::vector<uint8_t> ink=ink_of(m);if(ink.empty())return false;
    unsigned l=m.w,r=0,t=m.h,b=0;for(unsigned y=0;y<m.h;++y)for(unsigned x=0;x<m.w;++x)if(ink[static_cast<size_t>(y)*m.w+x]>64) {l=std::min(l,x);r=std::max(r,x+1);t=std::min(t,y);b=std::max(b,y+1);}
    if(l>=r || t>=b)return false;
    art::Image part;part.size(r-l,b-t);for(unsigned y=t;y<b;++y)for(unsigned x=l;x<r;++x) {uint8_t *q=part.at(x-l,y-t);q[0]=q[1]=q[2]=255;q[3]=ink[static_cast<size_t>(y)*m.w+x];}
    const std::vector<uint8_t> big=placed(part,BigRoom),low=placed(part,SmallRoom);memcpy(o.big,big.data(),sizeof(o.big));
    const int n=static_cast<int>(Small);bool any=false;
    for(int y=0;y<n;++y)for(int x=0;x<n;++x) {   // the rim: whatever stands beside white
        int near_=0;for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {const int u=x+dx,v=y+dy;if(u>=0 && v>=0 && u<n && v<n)near_=std::max<int>(near_,low[static_cast<size_t>(v)*Small+static_cast<size_t>(u)]);}
        const int own=low[static_cast<size_t>(y)*Small+static_cast<size_t>(x)],alpha=std::min(255,near_*135/100);uint8_t *q=&o.small_[(static_cast<size_t>(y)*Small+static_cast<size_t>(x))*2];
        q[1]=static_cast<uint8_t>(alpha);q[0]=static_cast<uint8_t>(alpha?std::min(255,own*255/alpha):0);any=any || alpha>64;
    }
    return any;
}
inline bool shape_cover(unsigned shape,Cover &o) {   // of one of our troop shapes, 1..29
    static std::vector<uint8_t> px;using namespace form_marks;if(!shape || shape>kCount)return false;
    if(px.empty() && !face_files::inflate_zlib(reinterpret_cast<const std::uint8_t *>(kData),kPacked,px,kBytes))px.assign(1,0);
    if(px.size()!=kBytes)return false;
    const size_t k=shape-1u;for(size_t y=0;y<Big;++y)memcpy(o.big+y*Big,&px[(y*kCount+k)*Big],Big);
    for(size_t y=0;y<Small;++y)memcpy(o.small_+y*Small*2,&px[Big*kCount*Big+(y*kCount+k)*Small*2],Small*2);
    return true;
}
inline bool page_cover(const std::string &z,Cover &o) {   // the large part of a picture of the player's, as share keeps it
    std::vector<uint8_t> g;art::Image m;return face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(z.data()),z.size(),g) && art::read_page(g.data(),g.size(),0,m) && cover_of(m,o);
}
}
