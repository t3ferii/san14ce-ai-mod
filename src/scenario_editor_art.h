#pragma once
// map1224-62..64·69·72: the pictures of a tactic, made here in the form the game reads by itself (zp1 holding one GT1G page of BC3, as the game's own 「무장 CG 추가 툴」 writes
// a face). A cut-in = 1024 x 1024, a writing = 1024 x 256 (four places of 256, one letter each: the layouts 00_86_01_unique_offset_txt_2/3/4 show them one by one)
// and 512 x 128 for the lists. No game call. docs/SCENARIO_SHARE_DESIGN.md 7.
#include "advisor_face_files.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <windows.h>
#include <wincodec.h>
#ifdef small
#undef small   // rpcndr.h
#endif
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"gdi32.lib")
#pragma comment(lib,"windowscodecs.lib")   // the WIC GUIDs only
namespace art {
struct Image {unsigned w=0,h=0;std::vector<uint8_t> px;   // R G B A, not premultiplied
    void size(unsigned x,unsigned y) {w=x;h=y;px.assign(static_cast<size_t>(x)*y*4,0);}
    uint8_t *at(unsigned x,unsigned y) {return &px[(static_cast<size_t>(y)*w+x)*4];}
    const uint8_t *at(unsigned x,unsigned y) const {return &px[(static_cast<size_t>(y)*w+x)*4];}};
constexpr unsigned CutSide=1024,BigWide=1024,BigHigh=256,SmallWide=512,SmallHigh=128,ThumbSide=512;
constexpr float SmallShown=0.9453125f;   // of the S picture the game shows the left part only (1414A5D40), over the whole width of the place
// ---- BC3
inline void block_of(const uint8_t (&p)[16][4],uint8_t *out) {
    int lo=255,hi=0;for(const auto &q:p) {lo=std::min<int>(lo,q[3]);hi=std::max<int>(hi,q[3]);}
    out[0]=static_cast<uint8_t>(hi);out[1]=static_cast<uint8_t>(lo);uint64_t bits=0;
    if(hi>lo)for(unsigned i=0;i<16;++i) {const int step=((hi-p[i][3])*7+(hi-lo)/2)/(hi-lo);const unsigned code=step==0?0u:step==7?1u:static_cast<unsigned>(step+1);bits|=static_cast<uint64_t>(code)<<(3*i);}
    for(unsigned k=0;k<6;++k)out[2+k]=static_cast<uint8_t>(bits>>(8*k));
    // colours: the ends of the longest way through what can be seen
    float mean[3]={},n=0;for(const auto &q:p)if(q[3]) {for(unsigned c=0;c<3;++c)mean[c]+=q[c];n+=1;}
    if(n==0) {memset(out+8,0,8);return;}
    for(float &m:mean)m/=n;
    float cov[3][3]={};for(const auto &q:p)if(q[3])for(unsigned a=0;a<3;++a)for(unsigned b=0;b<3;++b)cov[a][b]+=(q[a]-mean[a])*(q[b]-mean[b]);
    float way[3]={1,1,1};for(unsigned turn=0;turn<6;++turn) {float v[3];for(unsigned a=0;a<3;++a)v[a]=cov[a][0]*way[0]+cov[a][1]*way[1]+cov[a][2]*way[2];const float big=std::max({std::fabs(v[0]),std::fabs(v[1]),std::fabs(v[2])});if(big<1e-3f)break;for(unsigned a=0;a<3;++a)way[a]=v[a]/big;}
    const float len=way[0]*way[0]+way[1]*way[1]+way[2]*way[2];float from=0,to=0;
    for(const auto &q:p)if(q[3]) {const float t=((q[0]-mean[0])*way[0]+(q[1]-mean[1])*way[1]+(q[2]-mean[2])*way[2])/len;from=std::min(from,t);to=std::max(to,t);}
    const auto word=[&](float t) {const auto part=[&](unsigned c,int most) {const float v=std::max(0.f,std::min(255.f,mean[c]+way[c]*t));return static_cast<unsigned>(v*static_cast<float>(most)/255.f+0.5f);};return static_cast<uint16_t>(part(0,31)<<11|part(1,63)<<5|part(2,31));};
    uint16_t a=word(to),b=word(from);if(a<b)std::swap(a,b);
    int pal[4][3];const auto open=[&](uint16_t c,int *o) {o[0]=(c>>11)*255/31;o[1]=(c>>5&63)*255/63;o[2]=(c&31)*255/31;};open(a,pal[0]);open(b,pal[1]);
    for(unsigned c=0;c<3;++c) {pal[2][c]=(2*pal[0][c]+pal[1][c])/3;pal[3][c]=(pal[0][c]+2*pal[1][c])/3;}
    uint32_t pick=0;if(a!=b)for(unsigned i=0;i<16;++i) {int best=1<<30;unsigned k=0;for(unsigned j=0;j<4;++j) {int d=0;for(unsigned c=0;c<3;++c) {const int e=pal[j][c]-p[i][c];d+=e*e;}if(d<best) {best=d;k=j;}}pick|=k<<(2*i);}
    memcpy(out+8,&a,2);memcpy(out+10,&b,2);memcpy(out+12,&pick,4);
}
constexpr size_t PageHead=0x34;
inline std::string page_head(unsigned w,unsigned h) {   // one GT1G page, the head of the game's own tool with one level; the blocks still empty
    unsigned lw=0,lh=0;while((1u<<lw)<w)++lw;while((1u<<lh)<h)++lh;
    static const uint8_t head[0x34]={'G','T','1','G','0','6','0','0',0,0,0,0,0x1C,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,4,0,0,0,0x10,0x5B,0,0,0x11,0x10,0x21,0x10,0x0C,0,0,0,0,0,0,0,0,0,0,1};   // s14scn1225-8: "0600" (9570E0 refuses any other) and the last byte as in the original's own pictures of tactics
    std::string s(reinterpret_cast<const char *>(head),sizeof(head));s.resize(PageHead+static_cast<size_t>(w)*h);static_assert(sizeof(head)==PageHead,"head");s[0x22]=static_cast<char>(lh<<4|lw);
    const uint32_t all=static_cast<uint32_t>(s.size());memcpy(&s[8],&all,4);return s;
}
inline std::string page_of(const Image &m) {
    std::string s=page_head(m.w,m.h);uint8_t *to=reinterpret_cast<uint8_t *>(&s[PageHead]);uint8_t p[16][4];
    for(unsigned y=0;y<m.h;y+=4)for(unsigned x=0;x<m.w;x+=4,to+=16) {for(unsigned k=0;k<16;++k)memcpy(p[k],m.at(x+k%4,y+k/4),4);block_of(p,to);}
    return s;
}
inline bool read_page(const uint8_t *g,size_t n,unsigned page,Image &out) {   // BC3 (0x5B, 0x08) or BC1 (0x59, 0x06) of any size, the first level: what share::picture_ok lets through (audit1226-2)
    using face_files::u32;
    if(n<0x20 || memcmp(g,"GT1G",4))return false;
    const size_t table=u32(g+0xC),count=u32(g+0x10);if(page>=count || count>16 || table>n || 4*count>n-table)return false;
    const size_t head=table+u32(g+table+4*page);if(head>n || n-head<20)return false;
    const bool half=g[head+1]==0x59 || g[head+1]==0x06;if(!half && g[head+1]!=0x5B && g[head+1]!=0x08)return false;
    const unsigned w=1u<<(g[head+2]&15u),h=1u<<(g[head+2]>>4);if(w>4096 || h>4096 || w<4 || h<4)return false;
    const size_t more=u32(g+head+8);if(more>0x100)return false;
    const size_t data=head+8+more;if(data>n || n-data<static_cast<size_t>(w)*h/(half?2:1))return false;
    out.size(w,h);const uint8_t *from=g+data;uint8_t px[16][4];
    for(unsigned y=0;y<h;y+=4)for(unsigned x=0;x<w;x+=4,from+=half?8:16) {if(half)face_files::bc1_block(from,px);else face_files::bc3_block(from,px);for(unsigned k=0;k<16;++k)memcpy(out.at(x+k%4,y+k/4),px[k],4);}
    return true;
}
// The first level of a page as it is, block for block (nothing is lost on the way); empty = not that size, or another format.
inline std::string raw_page(const uint8_t *g,size_t n,unsigned page,unsigned w,unsigned h) {
    using face_files::u32;if(n<0x20 || memcmp(g,"GT1G",4))return {};
    const size_t table=u32(g+0xC),count=u32(g+0x10);if(page>=count || count>16 || table>n || 4*count>n-table)return {};
    const size_t head=table+u32(g+table+4*page);if(head>n || n-head<20 || (g[head+1]!=0x5B && g[head+1]!=0x08) || 1u<<(g[head+2]&15u)!=w || 1u<<(g[head+2]>>4)!=h)return {};
    const size_t more=u32(g+head+8);if(more>0x100)return {};
    const size_t data=head+8+more;if(data>n || n-data<static_cast<size_t>(w)*h)return {};
    std::string s=page_head(w,h);memcpy(&s[PageHead],g+data,static_cast<size_t>(w)*h);return s;
}
// ---- zp1: parts of 32 KB, each a zlib stream of its own. The system's MSZIP makes one deflate block a part ("CK" + block)
struct Squeezer {
    using Open=BOOL(WINAPI *)(DWORD,void *,HANDLE *);using Run=BOOL(WINAPI *)(HANDLE,const void *,SIZE_T,void *,SIZE_T,SIZE_T *);using Close=BOOL(WINAPI *)(HANDLE);
    Open open=nullptr;Run run=nullptr;Close close=nullptr;
    Squeezer() {
        HMODULE lib=LoadLibraryExW(L"cabinet.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);if(!lib)return;
        open=reinterpret_cast<Open>(reinterpret_cast<void *>(GetProcAddress(lib,"CreateCompressor")));run=reinterpret_cast<Run>(reinterpret_cast<void *>(GetProcAddress(lib,"Compress")));close=reinterpret_cast<Close>(reinterpret_cast<void *>(GetProcAddress(lib,"CloseCompressor")));
    }
    bool part(const char *in,size_t n,std::string &out) const {   // raw deflate; false = as it is
        HANDLE h=nullptr;if(!open || !run || !close || !open(2u|(1u<<29),nullptr,&h))return false;   // COMPRESS_ALGORITHM_MSZIP | COMPRESS_RAW
        out.resize(n+4096);SIZE_T made=0;const bool ok=run(h,in,n,&out[0],out.size(),&made)!=0;close(h);
        if(!ok || made<4 || out[0]!='C' || out[1]!='K')return false;
        out=out.substr(2,made-2);return true;
    }
};
constexpr size_t PartBytes=0x8000;
inline std::string zp1_of(const std::string &g,bool pack=true) {   // pack false (breath1229): for this very moment, nothing is made smaller or looked at again
    const Squeezer sq;const uint32_t plain=static_cast<uint32_t>(g.size()),size=static_cast<uint32_t>(PartBytes),n=static_cast<uint32_t>((g.size()+PartBytes-1)/PartBytes);if(!n || 16+4ull*n>0x800)return {};
    std::string s(0x800,'\0');memcpy(&s[0],"zp1",3);memcpy(&s[4],&plain,4);memcpy(&s[8],&size,4);memcpy(&s[12],&n,4);std::string block;std::vector<uint8_t> back;
    for(uint32_t i=0;i<n;++i) {
        const size_t from=i*PartBytes,len=std::min(PartBytes,g.size()-from);
        if(!pack && i+1<n) {s.resize((s.size()+0x7F)&~static_cast<size_t>(0x7F));memcpy(&s[16+4*i],&size,4);s.append(g,from,len);continue;}
        if(!pack || !sq.part(g.data()+from,len,block) || block.size()>=len+5) {const uint16_t a=static_cast<uint16_t>(len),b=static_cast<uint16_t>(~a);block.assign(1,'\1');block.append(reinterpret_cast<const char *>(&a),2);block.append(reinterpret_cast<const char *>(&b),2);block.append(g,from,len);}
        uint32_t x=1,y=0;for(size_t k=0;k<len;++k) {x=(x+static_cast<uint8_t>(g[from+k]))%65521u;y=(y+x)%65521u;}
        const uint32_t sum=y<<16|x;std::string z="\x78\x9C";z+=block;for(int k=3;k>=0;--k)z+=static_cast<char>(sum>>(8*k));
        const uint32_t inner=static_cast<uint32_t>(z.size()),whole=inner+4;s.resize((s.size()+0x7F)&~static_cast<size_t>(0x7F));
        if(i+1<n && whole>=size) {memcpy(&s[16+4*i],&size,4);s.append(g,from,len);continue;}   // it does not get smaller: 30AB30 takes such a part as it is, without a head (the last one is always packed)
        memcpy(&s[16+4*i],&whole,4);s.append(reinterpret_cast<const char *>(&inner),4);s+=z;
    }
    if(!pack)return s;
    return face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(s.data()),s.size(),back) && back.size()==g.size() && !memcmp(back.data(),g.data(),g.size())?s:std::string();
}
// s14scn1225-8: v19..v19.1.1 wrote "0060" in the head of a page, and the game takes no such page (9570E0). Shared files with those pictures are about: mended when they are taken out.
inline bool game_page(const std::vector<uint8_t> &g) {return g.size()>PageHead && !memcmp(g.data(),"GT1G",4) && !memcmp(g.data()+4,"0600",4);}
inline bool old_page(const std::vector<uint8_t> &g) {return g.size()>PageHead && !memcmp(g.data(),"GT1G0060",8);}
inline bool mend(std::string &z) {   // false = it could not be made good; one that is good stays as it is
    std::vector<uint8_t> g;if(!face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(z.data()),z.size(),g))return false;
    if(!old_page(g))return true;
    memcpy(&g[4],"0600",4);g[0x33]=1;std::string now=zp1_of(std::string(g.begin(),g.end()));if(now.empty())return false;
    z.swap(now);return true;
}
// ---- sizes
inline Image scaled(const Image &m,unsigned w,unsigned h) {   // area mean, weighed by what can be seen; also a little larger
    Image o;if(!m.w || !m.h || !w || !h)return o;
    o.size(w,h);const float sx=static_cast<float>(m.w)/w,sy=static_cast<float>(m.h)/h;
    for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x) {
        float x0=x*sx,x1=x0+sx,y0=y*sy,y1=y0+sy;if(sx<1) {x0=(x+.5f)*sx-.5f;x1=x0+1;}if(sy<1) {y0=(y+.5f)*sy-.5f;y1=y0+1;}
        x0=std::max(0.f,x0);y0=std::max(0.f,y0);x1=std::min<float>(static_cast<float>(m.w),x1);y1=std::min<float>(static_cast<float>(m.h),y1);
        float all=0,sum[4]={};
        for(unsigned v=static_cast<unsigned>(y0);v<m.h && v<y1;++v)for(unsigned u=static_cast<unsigned>(x0);u<m.w && u<x1;++u) {
            const float part=(std::min<float>(u+1.f,x1)-std::max<float>(static_cast<float>(u),x0))*(std::min<float>(v+1.f,y1)-std::max<float>(static_cast<float>(v),y0));if(part<=0)continue;
            const uint8_t *p=m.at(u,v);all+=part;sum[3]+=part*p[3];for(unsigned c=0;c<3;++c)sum[c]+=part*p[3]*p[c];
        }
        uint8_t *q=o.at(x,y);if(all>0 && sum[3]>0) {q[3]=static_cast<uint8_t>(sum[3]/all+.5f);for(unsigned c=0;c<3;++c)q[c]=static_cast<uint8_t>(std::min(255.f,sum[c]/sum[3]+.5f));}
    }
    return o;
}
inline void put(Image &to,const Image &m,int left,int top) {for(unsigned y=0;y<m.h;++y)for(unsigned x=0;x<m.w;++x) {const int u=left+static_cast<int>(x),v=top+static_cast<int>(y);if(u>=0 && v>=0 && u<static_cast<int>(to.w) && v<static_cast<int>(to.h))memcpy(to.at(static_cast<unsigned>(u),static_cast<unsigned>(v)),m.at(x,y),4);}}
inline Image fitted(const Image &m,unsigned wide,unsigned high,unsigned box_wide,bool down) {   // whole, in the middle of the left box_wide; down = standing on the lower edge
    Image o;o.size(wide,high);const double k=std::min(static_cast<double>(box_wide)/m.w,static_cast<double>(high)/m.h);
    const unsigned w=std::max(1u,std::min(box_wide,static_cast<unsigned>(m.w*k+.5))),h=std::max(1u,std::min(high,static_cast<unsigned>(m.h*k+.5)));
    put(o,scaled(m,w,h),static_cast<int>(box_wide-w)/2,static_cast<int>(high-h)/(down?1:2));return o;
}
inline Image trimmed(const Image &m) {   // the empty edges of a writing
    unsigned l=m.w,r=0,t=m.h,b=0;for(unsigned y=0;y<m.h;++y)for(unsigned x=0;x<m.w;++x)if(m.at(x,y)[3]>8) {l=std::min(l,x);r=std::max(r,x+1);t=std::min(t,y);b=std::max(b,y+1);}
    Image o;if(l>=r || t>=b)return o;o.size(r-l,b-t);for(unsigned y=t;y<b;++y)memcpy(o.at(0,y-t),m.at(l,y),static_cast<size_t>(r-l)*4);return o;
}
inline Image small_shown(const Image &m) {Image o;o.size(SmallWide,SmallHigh);put(o,scaled(m,static_cast<unsigned>(SmallWide*SmallShown+.5f),SmallHigh),0,0);return o;}
// ---- the two parts of a picture: L and S (nothing for M)
struct Parts {std::string large,small_;bool good() const {return !large.empty() && !small_.empty();}};
inline Parts cut_parts(const Image &m,std::string raw={}) {   // raw = the page as it was, when its size is right
    Parts p;if(!m.w || !m.h)return p;const bool same=m.w==CutSide && m.h==CutSide;const Image big=same?m:fitted(m,CutSide,CutSide,CutSide,true);p.large=zp1_of(raw.empty()?page_of(big):raw);p.small_=zp1_of(page_of(scaled(big,ThumbSide,ThumbSide)));return p;}
inline unsigned places_of(size_t letters) {return static_cast<unsigned>(std::max<size_t>(2,std::min<size_t>(4,letters)));}   // the game shows two to four
// ---- a writing taken apart into its letters (artmix1226-6). The battle shows the places of 256 one by one, each at a height and in a size of its own (00_86_01_unique_offset_txt_2/3/4:
// 401, 316, 333 and 367 of the screen), so a letter that stands over the edge between two places comes in two pieces that do not fit.
struct Letters {unsigned n=0,at[5]={};double ink=0;};
inline Letters letters_at(const Image &t,unsigned n) {   // the edges of n letters: the emptiest columns near the even ones; ink = the fullest of these, 1 = as full as the rest. n = 0: there are not so many
    std::vector<double> col(t.w);double mean=0;for(unsigned x=0;x<t.w;++x) {for(unsigned y=0;y<t.h;++y)col[x]+=t.at(x,y)[3]>8?t.at(x,y)[3]:0;mean+=col[x]/t.w;}
    Letters l;l.n=n;l.at[n]=t.w;
    for(unsigned k=1;k<n;++k) {
        const unsigned mid=t.w*k/n,room=t.w/(5*n);unsigned best=mid;for(unsigned d=1;d<=room;++d)for(const unsigned c:{mid-d,mid+d})if(c<t.w && col[c]<col[best])best=c;
        if(col[best]<=0) {unsigned a=best,b=best;while(a>0 && col[a-1]<=0)--a;while(b+1<t.w && col[b+1]<=0)++b;best=(a+b+1)/2;}
        l.at[k]=best;l.ink=std::max(l.ink,std::min(1.0,mean>0?col[best]/mean:1.0));
    }
    for(unsigned k=0;k<n;++k) {double sum=0;for(unsigned x=l.at[k];x<l.at[k+1];++x)sum+=col[x];if(sum<=0)return {};}
    return l;
}
inline Letters letters_in(const Image &t,size_t name) {   // letters are about as wide as high and nothing is cut through; the count of the name decides when two fit as well
    Letters best;double low=1e9;
    for(unsigned n=1;n<=4;++n) {const Letters l=letters_at(t,n);if(!l.n)continue;const double off=std::fabs(std::log(static_cast<double>(t.w)/n/t.h))+.5*l.ink-(n==name?.12:0.);if(off<low) {low=off;best=l;}}
    return best;
}
inline Image apart(const Image &t,const Letters &l) {   // each letter in the middle of its own place, all in one scale
    Image o;o.size(BigWide,BigHigh);Image one[4];unsigned wide=1;
    for(unsigned k=0;k<l.n;++k) {
        unsigned from=l.at[k+1],to=l.at[k];for(unsigned x=l.at[k];x<l.at[k+1];++x)for(unsigned y=0;y<t.h;++y)if(t.at(x,y)[3]>8) {from=std::min(from,x);to=x+1;break;}
        if(from>=to)continue;
        one[k].size(to-from,t.h);for(unsigned y=0;y<t.h;++y)memcpy(one[k].at(0,y),t.at(from,y),static_cast<size_t>(to-from)*4);wide=std::max(wide,to-from);
    }
    const double by=std::min(248.0/wide,static_cast<double>(BigHigh)/t.h);
    for(unsigned k=0;k<l.n;++k)if(one[k].w) {const Image s=scaled(one[k],std::max(1u,static_cast<unsigned>(one[k].w*by+.5)),std::max(1u,std::min(BigHigh,static_cast<unsigned>(t.h*by+.5))));put(o,s,static_cast<int>(256*k+(256-s.w)/2),static_cast<int>(BigHigh-s.h)/2);}
    return o;
}
inline Image writing_look(const Image &m,size_t name) {   // what the battle shows of it; without pixels = no writing in it
    const Image t=trimmed(m);if(!t.w)return {};
    const Letters l=letters_in(t,name);return l.n?apart(t,l):Image{};
}
inline Parts writing_parts(const Image &m,size_t name) {   // a picture of the player's: the writing in it. name = letters of the tactic; the picture may have another count
    Parts p;const Image t=trimmed(m);if(!t.w)return p;
    const Letters l=letters_in(t,name);if(!l.n)return p;
    const Image big=apart(t,l),low=fitted(t,SmallWide,SmallHigh,SmallWide,false);p.large=zp1_of(page_of(big));p.small_=zp1_of(page_of(small_shown(low)));return p;
}
inline unsigned places_in(const Image &m) {   // how many places (256 wide) the writing of a large page fills, 0 = nothing there; a few columns of glow do not count
    unsigned r=0;for(unsigned y=0;y<m.h;++y)for(unsigned x=m.w;x>r;--x)if(m.at(x-1,y)[3]>8) {r=x;break;}
    return r?std::max(2u,std::min(4u,(r+255u-24u)/256u)):0u;
}
inline Parts writing_pages(const Image &small_page,const Image &big,std::string raw={}) {Parts p;if(big.w!=BigWide || big.h!=BigHigh || small_page.w!=SmallWide || small_page.h!=SmallHigh)return p;p.large=zp1_of(raw.empty()?page_of(big):raw);p.small_=zp1_of(page_of(small_shown(small_page)));return p;}
// A texture of ScreenLayout somebody put his own picture in: a cut-in (one page) or a writing (512 x 128, 1024 x 256).
inline Parts texture_parts(const uint8_t *g,size_t n,bool letter) {
    Parts p;Image big,low;if(!read_page(g,n,letter?1u:0u,big))return p;
    if(!letter) {p=cut_parts(big,raw_page(g,n,0,CutSide,CutSide));return p;}
    if(!read_page(g,n,0,low))return p;
    return writing_pages(low,big,raw_page(g,n,1,BigWide,BigHigh));
}
// ---- the writing of a name: the brush letters of the system in the colours of the original
inline bool strokes(const std::wstring &s,unsigned wide,unsigned high,double letter,double step,double left,std::vector<uint8_t> &out) {   // cover 0..255; each letter in the middle of its place
    constexpr int Fine=4;const int w=static_cast<int>(wide)*Fine,h=static_cast<int>(high)*Fine;out.assign(static_cast<size_t>(wide)*high,0);
    HDC dc=CreateCompatibleDC(nullptr);if(!dc)return false;
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(info.bmiHeader);info.bmiHeader.biWidth=w;info.bmiHeader.biHeight=-h;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;void *bits=nullptr;
    HBITMAP bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    HFONT font=CreateFontW(-static_cast<int>(letter*Fine),0,0,0,FW_BOLD,0,0,0,HANGUL_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,DEFAULT_PITCH|FF_SCRIPT,L"궁서");
    const bool ok=bmp && font && bits;
    if(ok) {
        const HGDIOBJ was=SelectObject(dc,bmp),old=SelectObject(dc,font);memset(bits,0,static_cast<size_t>(w)*h*4);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,255,255));
        for(size_t i=0;i<s.size();++i) {const double x=left+step*static_cast<double>(i);RECT r{static_cast<LONG>((x-step)*Fine),0,static_cast<LONG>((x+2*step)*Fine),h};DrawTextW(dc,&s[i],1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_NOCLIP);}
        GdiFlush();const uint32_t *p=static_cast<const uint32_t *>(bits);
        for(unsigned y=0;y<high;++y)for(unsigned x=0;x<wide;++x) {unsigned n=0;for(int v=0;v<Fine;++v)for(int u=0;u<Fine;++u)n+=(p[(static_cast<size_t>(y)*Fine+v)*w+static_cast<size_t>(x)*Fine+u]&0xFFu)!=0;out[static_cast<size_t>(y)*wide+x]=static_cast<uint8_t>(n*255/(Fine*Fine));}
        SelectObject(dc,was);SelectObject(dc,old);
    }
    if(font)DeleteObject(font);
    if(bmp)DeleteObject(bmp);
    DeleteDC(dc);return ok;
}
inline void blur(std::vector<float> &a,unsigned w,unsigned h,int r) {   // box, both ways
    std::vector<float> b(a.size());
    for(unsigned y=0;y<h;++y) {float s=0;for(int x=-r;x<static_cast<int>(w);++x) {if(x+r<static_cast<int>(w))s+=a[static_cast<size_t>(y)*w+static_cast<size_t>(x+r)];if(x-r-1>=0)s-=a[static_cast<size_t>(y)*w+static_cast<size_t>(x-r-1)];if(x>=0)b[static_cast<size_t>(y)*w+static_cast<size_t>(x)]=s/static_cast<float>(2*r+1);}}
    for(unsigned x=0;x<w;++x) {float s=0;for(int y=-r;y<static_cast<int>(h);++y) {if(y+r<static_cast<int>(h))s+=b[static_cast<size_t>(y+r)*w+x];if(y-r-1>=0)s-=b[static_cast<size_t>(y-r-1)*w+x];if(y>=0)a[static_cast<size_t>(y)*w+x]=s/static_cast<float>(2*r+1);}}
}
inline bool lettering(const std::wstring &s,unsigned wide,unsigned high,double letter,double step,double left,bool green,Image &out) {
    std::vector<uint8_t> ink;if(!strokes(s,wide,high,letter,step,left,ink))return false;
    const float k=high/256.f;const int r=std::max(1,static_cast<int>(5*k+.5f)),edge=std::max(1,static_cast<int>(2*k+.5f));
    std::vector<float> glow(ink.begin(),ink.end()),deep=glow;for(unsigned t=0;t<3;++t)blur(glow,wide,high,r);for(unsigned t=0;t<2;++t)blur(deep,wide,high,edge);
    const float top[3]={green?226.f:255.f,green?240.f:240.f,green?70.f:170.f},low[3]={green?40.f:255.f,green?170.f:122.f,green?16.f:16.f},rim[3]={green?235.f:255.f,green?255.f:246.f,green?120.f:176.f},halo[3]={green?28.f:176.f,green?104.f:44.f,green?0.f:0.f};
    out.size(wide,high);
    for(unsigned y=0;y<high;++y) {
        const float g=std::max(0.f,std::min(1.f,(y/static_cast<float>(high)-.12f)/.76f));
        for(unsigned x=0;x<wide;++x) {
            const size_t i=static_cast<size_t>(y)*wide+x;const float in=ink[i]/255.f,out_=std::min(1.f,glow[i]/255.f*2.6f)*.92f,near_edge=std::max(0.f,1.f-deep[i]/255.f)*in*1.5f,a=in+out_*(1-in);uint8_t *q=out.at(x,y);if(a<=.004f)continue;
            q[3]=static_cast<uint8_t>(a*255.f+.5f);
            for(unsigned c=0;c<3;++c) {float v=top[c]+(low[c]-top[c])*g;v+=(rim[c]-v)*std::min(1.f,near_edge);q[c]=static_cast<uint8_t>(std::max(0.f,std::min(255.f,(v*in+halo[c]*out_*(1-in))/a+.5f)));}
        }
    }
    return true;
}
inline Parts name_parts(std::wstring s,bool green,Image *big_=nullptr,Image *low_=nullptr) {
    Parts p;s.erase(std::remove(s.begin(),s.end(),L' '),s.end());if(s.empty() || s.size()>8)return p;
    const double room=s.size()==1?256.0:places_of(s.size())*256.0,step=room/static_cast<double>(s.size()),letter=std::min(212.0,step*.98),small_letter=std::min(100.0,440.0/static_cast<double>(s.size())),small_step=small_letter*.92;
    Image big,low;if(!lettering(s,BigWide,BigHigh,s.size()==1?212.0:letter,step,0,green,big) || !lettering(s,SmallWide,SmallHigh,small_letter,small_step,(SmallWide-small_step*static_cast<double>(s.size()))/2,green,low))return p;
    p=writing_pages(low,big);if(big_)*big_=big;if(low_)*low_=low;return p;
}
// ---- a picture file of the player's (PNG, JPG, BMP, whatever the system reads)
enum Opened:unsigned {OpenedGood=0,OpenedNot,OpenedTooBig};   // audit1226-31
// A picture of the player's: a file (path) or what a program put on the clipboard (bytes). most: a larger one comes in smaller, its sides at most that long (0 = as it is).
inline unsigned open_picture(const wchar_t *path,const uint8_t *bytes,size_t n,unsigned most,Image &out,unsigned *whole=nullptr) {
    const HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    IWICImagingFactory *factory=nullptr;IWICStream *stream=nullptr;IWICBitmapDecoder *decoder=nullptr;IWICBitmapFrameDecode *frame=nullptr;IWICBitmapScaler *less=nullptr;IWICFormatConverter *convert=nullptr,*back=nullptr;UINT w=0,h=0;unsigned r=OpenedNot;
    try {
        bool ok=SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
        if(ok && path)ok=SUCCEEDED(factory->CreateDecoderFromFilename(path,nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&decoder));
        else ok=ok && bytes && n && n<=0x7FFFFFFFu && SUCCEEDED(factory->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromMemory(const_cast<BYTE *>(bytes),static_cast<DWORD>(n))) && SUCCEEDED(factory->CreateDecoderFromStream(stream,nullptr,WICDecodeMetadataCacheOnDemand,&decoder));
        ok=ok && SUCCEEDED(decoder->GetFrame(0,&frame)) && SUCCEEDED(frame->GetSize(&w,&h)) && w && h;
        if(ok && (w>8192 || h>8192)) {r=OpenedTooBig;ok=false;}
        if(ok && whole) {whole[0]=w;whole[1]=h;}
        const bool smaller=most && std::max(w,h)>most;   // the scaler answers in B G R A whatever it is given: made smaller first, R G B A last
        ok=ok && SUCCEEDED(factory->CreateFormatConverter(&convert)) && SUCCEEDED(convert->Initialize(frame,smaller?GUID_WICPixelFormat32bppPBGRA:GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
        IWICBitmapSource *from=convert;
        if(ok && smaller) {
            const double k=static_cast<double>(most)/std::max(w,h);w=std::max(1u,static_cast<unsigned>(w*k+.5));h=std::max(1u,static_cast<unsigned>(h*k+.5));
            ok=SUCCEEDED(factory->CreateBitmapScaler(&less)) && SUCCEEDED(less->Initialize(convert,w,h,WICBitmapInterpolationModeFant)) &&
                SUCCEEDED(factory->CreateFormatConverter(&back)) && SUCCEEDED(back->Initialize(less,GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));from=back;
        }
        if(ok) {out.size(w,h);if(SUCCEEDED(from->CopyPixels(nullptr,w*4,w*h*4,out.px.data())))r=OpenedGood;}
    } catch(...) {r=OpenedNot;}
    if(back)back->Release();
    if(less)less->Release();
    if(convert)convert->Release();
    if(frame)frame->Release();
    if(decoder)decoder->Release();
    if(stream)stream->Release();
    if(factory)factory->Release();
    if(SUCCEEDED(com))CoUninitialize();
    return r;
}
inline std::string png_of(const Image &m) {   // gamecheck1227-14: the bytes of a .png with the same pixels; empty = not made
    std::string s;if(!m.w || !m.h)return s;
    const HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);IWICImagingFactory *factory=nullptr;IStream *to=nullptr;IWICBitmapEncoder *encoder=nullptr;IWICBitmapFrameEncode *frame=nullptr;
    try {
        std::vector<uint8_t> px=m.px;for(size_t i=0;i<px.size();i+=4)std::swap(px[i],px[i+2]);   // B G R A: the encoder takes that one as it is
        WICPixelFormatGUID form=GUID_WICPixelFormat32bppBGRA;HGLOBAL all=nullptr;STATSTG st{};
        if(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))) && SUCCEEDED(CreateStreamOnHGlobal(nullptr,TRUE,&to)) && SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder)) &&
            SUCCEEDED(encoder->Initialize(to,WICBitmapEncoderNoCache)) && SUCCEEDED(encoder->CreateNewFrame(&frame,nullptr)) && SUCCEEDED(frame->Initialize(nullptr)) && SUCCEEDED(frame->SetSize(m.w,m.h)) && SUCCEEDED(frame->SetPixelFormat(&form)) &&
            IsEqualGUID(form,GUID_WICPixelFormat32bppBGRA) && SUCCEEDED(frame->WritePixels(m.h,m.w*4,static_cast<UINT>(px.size()),px.data())) && SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit()) && SUCCEEDED(to->Stat(&st,STATFLAG_NONAME)) && SUCCEEDED(GetHGlobalFromStream(to,&all)))
            if(const void *p=GlobalLock(all)) {s.assign(static_cast<const char *>(p),static_cast<size_t>(st.cbSize.QuadPart));GlobalUnlock(all);}
    } catch(...) {s.clear();}
    if(frame)frame->Release();
    if(encoder)encoder->Release();
    if(to)to->Release();
    if(factory)factory->Release();
    if(SUCCEEDED(com))CoUninitialize();
    return s;
}
inline bool load(const std::wstring &path,Image &out) {return open_picture(path.c_str(),nullptr,0,0,out)==OpenedGood;}
// CF_DIB and CF_DIBV5 are the file of a .bmp without its first 14 bytes; empty = not such a thing.
inline std::string bmp_of(const uint8_t *d,size_t n) {
    using face_files::u32;if(!d || n<44 || n>0x7FFFFF00u)return {};
    const uint32_t head=u32(d),how=u32(d+16),used=u32(d+32);const unsigned bits=d[14]|static_cast<unsigned>(d[15])<<8;if(head<40 || head>n || used>256 || !bits || bits>32)return {};
    const size_t at=head+(head==40?how==3?12u:how==6?16u:0u:0u)+4*static_cast<size_t>(used?used:bits<=8?1u<<bits:0u);if(at>=n)return {};
    std::string s(14,'\0');s[0]='B';s[1]='M';const uint32_t all=static_cast<uint32_t>(14+n),pixels=static_cast<uint32_t>(14+at);memcpy(&s[2],&all,4);memcpy(&s[10],&pixels,4);
    s.append(reinterpret_cast<const char *>(d),n);return s;
}
inline void make_full(Image &m) {for(size_t i=3;i<m.px.size();i+=4)m.px[i]=255;}   // a program leaves anything in the fourth byte of a CF_DIB
inline bool picture_name(const std::wstring &n) {
    const size_t dot=n.rfind(L'.');if(dot==std::wstring::npos)return false;
    for(const wchar_t *e:{L".png",L".jpg",L".jpeg",L".bmp",L".webp"})if(!_wcsicmp(n.c_str()+dot,e))return true;
    return false;
}
inline std::vector<std::wstring> dropped(const uint8_t *d,size_t n) {   // CF_HDROP: files copied in the Explorer. DROPFILES: +0 where the names begin, +0x10 whether they are wide
    std::vector<std::wstring> out;if(!d || n<20)return out;
    const uint32_t at=face_files::u32(d);const bool wide=face_files::u32(d+16)!=0;if(at<20 || at>=n || !wide)return out;
    std::wstring one;for(size_t i=at;i+2<=n;i+=2) {const wchar_t c=static_cast<wchar_t>(d[i]|d[i+1]<<8);if(c) {one+=c;if(one.size()>32000)break;continue;}if(one.empty())break;out.push_back(one);one.clear();if(out.size()>=4000)break;}
    return out;
}
}
