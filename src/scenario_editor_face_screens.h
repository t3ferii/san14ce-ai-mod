#pragma once
// edui1227 (user 2026-12-27 「원작 UI에서 큰그림 중간그림 작은그림 부르는 화면을 한화면에 호출해서」): nine windows of the game with a face in them, painted out of the game's own files for
// 「얼굴 맞추기」. The table (scenario_editor_face_screens.inl) says which part of which picture of ScreenLayout goes where; nothing of the game's art is in the mod. What cannot be read is left
// out, so a window that is not found at all is its ground with the face on it. Pure but for reading files; no game call, any thread.
#include "scenario_editor_face_art.h"
#include <cmath>
#include <map>
#include <string>
#include <vector>
namespace face_screens {
using art::Image;
struct Page {uint32_t key;int page;};
struct Stroke {short pic,src[4],box[4];uint32_t tint;short how,more;};   // pic: a place of pages; -1 the face, -2 words (src[0]: which, box in quarters), -3 a shape of src[0] corners. tint RRGGBBAA. how: 1 light, 2 turned (more: three corners), 4 round (more: its box)
struct Words {const wchar_t *text;short size,align,valign;uint32_t low;};   // size in quarters; low: the colour of the lower edge
struct Look {const wchar_t *name;int size;bool map;short part[4];int first,count,face;};   // size: 0 large, 1 middle, 2 small. part: what is shown of 1920 x 1080. face: its stroke
#include "scenario_editor_face_screens.inl"
constexpr unsigned Looks=sizeof(looks)/sizeof(looks[0]);
static_assert(Looks==9,"three for each size");
// ---- the files: ScreenLayout for the pictures, RRPreview for the letters. Read once, kept as they are stored while the page is open
struct Files {
    std::map<uint32_t,std::string> raw;std::string font;uint32_t font_body=0,font_at=0;   // the stored entries
    struct Glyph {int w=0,h=0,left=0,base=0,step=0;std::vector<uint8_t> px;};std::map<wchar_t,Glyph> letters;
    static bool part(const std::wstring &path,uint64_t from,size_t n,std::string &out) {
        const HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr);if(h==INVALID_HANDLE_VALUE)return false;
        LARGE_INTEGER at;at.QuadPart=static_cast<LONGLONG>(from);DWORD got=0;out.resize(n);const bool ok=n && n<=0x7FFFFFFF && SetFilePointerEx(h,at,nullptr,FILE_BEGIN) && ReadFile(h,&out[0],static_cast<DWORD>(n),&got,nullptr) && got==n;CloseHandle(h);if(!ok)out.clear();return ok;
    }
    static bool whole(const std::wstring &path,std::string &out) {
        WIN32_FILE_ATTRIBUTE_DATA a{};if(!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&a) || a.nFileSizeHigh || a.nFileSizeLow>64u<<20)return false;
        return part(path,0,a.nFileSizeLow,out);
    }
    template<class Want> static void take(const std::wstring &folder,const wchar_t *name,const Want &want,std::map<uint32_t,std::string> &out) {
        std::string b;std::vector<face_files::Entry> all;if(!whole(folder+name+L".rdb",b) || !face_files::parse_index(reinterpret_cast<const uint8_t *>(b.data()),b.size(),all))return;
        for(const auto &e:all)if(e.body && e.size && e.size<=face_files::kEntryLimit && want(e.ktid) && !out.count(e.ktid)) {std::string s;if(part(folder+face_files::bank_file(name,e.bank,e.sub),e.offset,static_cast<size_t>(e.size),s))out[e.ktid]=std::move(s);}
    }
    bool open(const std::wstring &game) {   // the folder of the game; false = nothing of the pictures is there
        const std::wstring folder=game+L"\\0002\\";
        take(folder,L"ScreenLayout",[](uint32_t k) {for(const Page &p:pages)if(p.key==k)return true;return false;},raw);
        std::map<uint32_t,std::string> f;take(folder,L"RRPreview",[](uint32_t k) {return k==0xBC32A530u;},f);std::vector<uint8_t> h;
        if(!f.empty()) {font.swap(f.begin()->second);if(range(font,0,0x40,h) && !memcmp(h.data(),"_N1G",4) && face_files::u32(h.data()+0x1C)>=4) {font_body=face_files::u32(h.data()+0x14);font_at=face_files::u32(h.data()+0x2C);}else font.clear();}
        return !raw.empty();
    }
    static bool range(const std::string &s,uint64_t from,size_t n,std::vector<uint8_t> &out) {return face_files::entry_range(reinterpret_cast<const uint8_t *>(s.data()),s.size(),from,n,out);}
    static bool cut(const std::string &s,unsigned page,int x0,int y0,int x1,int y1,Image &out) {   // that part of a page, BC3 or as it is, of any size
        std::vector<uint8_t> h,t,p,d;if(x0<0 || y0<0 || x1<=x0 || y1<=y0 || !range(s,0,0x14,h) || memcmp(h.data(),"GT1G",4))return false;
        const uint32_t at=face_files::u32(h.data()+0xC),count=face_files::u32(h.data()+0x10);if(page>=count || count>4096 || !range(s,at,4ull*count,t))return false;
        const uint64_t head=static_cast<uint64_t>(at)+face_files::u32(t.data()+4ull*page);if(!range(s,head,12,p))return false;
        const unsigned kind=p[1],pw=1u<<(p[2]&15),ph=1u<<(p[2]>>4);uint32_t gap=0;if(p[4]|p[5]|p[6]|p[7]) {gap=face_files::u32(p.data()+8);if(gap>0x20)gap=0;}
        const uint64_t data=head+8+gap;if(static_cast<unsigned>(x1)>pw || static_cast<unsigned>(y1)>ph)return false;
        out.size(static_cast<unsigned>(x1-x0),static_cast<unsigned>(y1-y0));
        if(kind==1) {
            if(!range(s,data+4ull*pw*static_cast<unsigned>(y0),4ull*pw*out.h,d))return false;
            for(unsigned v=0;v<out.h;++v)for(unsigned u=0;u<out.w;++u) {const uint8_t *q=&d[(static_cast<size_t>(v)*pw+static_cast<unsigned>(x0)+u)*4];uint8_t *o=out.at(u,v);o[0]=q[2];o[1]=q[1];o[2]=q[0];o[3]=q[3];}
            return true;
        }
        if(kind!=0x5B)return false;
        const unsigned line=pw/4*16,b0=static_cast<unsigned>(y0)/4,b1=(static_cast<unsigned>(y1)+3)/4;if(!line || !range(s,data+static_cast<uint64_t>(line)*b0,static_cast<size_t>(line)*(b1-b0),d))return false;
        uint8_t px[16][4];
        for(unsigned by=b0;by<b1;++by)for(unsigned bx=static_cast<unsigned>(x0)/4;bx<(static_cast<unsigned>(x1)+3)/4;++bx) {
            face_files::bc3_block(d.data()+static_cast<size_t>(by-b0)*line+bx*16,px);
            for(int i=0;i<16;++i) {const int x=static_cast<int>(bx)*4+i%4-x0,y=static_cast<int>(by)*4+i/4-y0;if(x>=0 && y>=0 && x<static_cast<int>(out.w) && y<static_cast<int>(out.h))memcpy(out.at(static_cast<unsigned>(x),static_cast<unsigned>(y)),px[i],4);}
        }
        return true;
    }
    const Image *cell(const Stroke &k) {   // nullptr = not there
        const uint64_t key=static_cast<uint64_t>(static_cast<uint16_t>(k.src[0]))<<48|static_cast<uint64_t>(static_cast<uint16_t>(k.src[1]))<<32|static_cast<uint64_t>(static_cast<uint16_t>(k.src[2])<<4)<<12|static_cast<uint64_t>(static_cast<uint16_t>(k.src[3]));
        std::map<uint64_t,Image> &had=by_page[k.pic];auto i=had.find(key);
        if(i==had.end()) {
            Image m;const auto r=raw.find(pages[k.pic].key);const int x0=std::min(k.src[0],k.src[2]),x1=std::max(k.src[0],k.src[2]),y0=std::min(k.src[1],k.src[3]),y1=std::max(k.src[1],k.src[3]);
            if(r!=raw.end() && cut(r->second,static_cast<unsigned>(pages[k.pic].page),x0,y0,x1,y1,m)) {
                if(k.src[0]>k.src[2])for(unsigned v=0;v<m.h;++v)for(unsigned u=0;u<m.w/2;++u)std::swap_ranges(m.at(u,v),m.at(u,v)+4,m.at(m.w-1-u,v));
                if(k.src[1]>k.src[3])for(unsigned v=0;v<m.h/2;++v)std::swap_ranges(m.at(0,v),m.at(0,v)+static_cast<size_t>(m.w)*4,m.at(0,m.h-1-v));
            } else m=Image{};
            i=had.emplace(key,std::move(m)).first;
        }
        return i->second.w?&i->second:nullptr;
    }
    const Glyph &letter(wchar_t c) {
        const auto i=letters.find(c);if(i!=letters.end())return i->second;
        Glyph g;std::vector<uint8_t> b;
        if(!font.empty() && range(font,font_at+2ull*c,2,b)) {
            const unsigned n=b[0]|b[1]<<8;
            if(range(font,font_at+(2ull<<16)+12ull*n,12,b)) {
                g.w=b[0];g.h=b[1];g.left=static_cast<int8_t>(b[2]);g.base=static_cast<int8_t>(b[3]);g.step=b[4];const uint64_t place=static_cast<uint64_t>(font_body)+face_files::u32(b.data()+8);const size_t line=static_cast<size_t>(g.w+1)/2;
                if(g.w && g.h && range(font,place,line*static_cast<size_t>(g.h),b)) {g.px.resize(static_cast<size_t>(g.w)*static_cast<size_t>(g.h));for(int y=0;y<g.h;++y)for(int x=0;x<g.w;++x) {const unsigned q=b[static_cast<size_t>(y)*line+static_cast<size_t>(x)/2];g.px[static_cast<size_t>(y)*static_cast<size_t>(g.w)+static_cast<size_t>(x)]=static_cast<uint8_t>((x&1?q&15u:q>>4)*17);}}
                else g.w=g.h=0;
            }
        }
        return letters.emplace(c,std::move(g)).first->second;
    }
    std::map<short,std::map<uint64_t,Image>> by_page;
};
// ---- the brush
inline void over(uint8_t *d,unsigned r,unsigned g,unsigned b,unsigned a) {   // one pixel over another; the lower one may be empty too
    if(!a)return;
    if(a==255) {d[0]=static_cast<uint8_t>(r);d[1]=static_cast<uint8_t>(g);d[2]=static_cast<uint8_t>(b);d[3]=255;return;}
    const unsigned low=d[3]*(255-a),all=a*255+low;const auto mixed=[&](unsigned s,unsigned t) {return static_cast<uint8_t>((s*a*255+t*low+all/2)/all);};
    d[0]=mixed(r,d[0]);d[1]=mixed(g,d[1]);d[2]=mixed(b,d[2]);d[3]=static_cast<uint8_t>((all+127)/255);
}
struct Brush {unsigned t[4];bool light;};
inline void dab(uint8_t *d,const uint8_t *s,const Brush &b,unsigned cover=255) {
    unsigned r=s[0]*b.t[0]/255,g=s[1]*b.t[1]/255,l=s[2]*b.t[2]/255,a=s[3]*b.t[3]/255;
    if(b.light) {a=a*std::max(r,std::max(g,l))/255;r=std::min(255u,r+40);g=std::min(255u,g+40);l=std::min(255u,l+40);}
    over(d,r,g,l,a*cover/255);
}
inline Brush brush(uint32_t tint,bool light) {return {{tint>>24,tint>>16&255,tint>>8&255,tint&255},light};}
inline void lay(Image &to,const Image &m,double x,double y,double w,double h,const Brush &b,const double *round=nullptr) {   // the picture in that box of `to`: the mean of what falls on a pixel, or smooth between the pixels when it gets larger. round: only inside that circle
    const int x0=static_cast<int>(std::floor(x+.5)),y0=static_cast<int>(std::floor(y+.5)),nx=static_cast<int>(std::floor(x+w+.5))-x0,ny=static_cast<int>(std::floor(y+h+.5))-y0;if(nx<1 || ny<1 || !m.w || !m.h)return;
    const int l=std::max(0,-x0),t=std::max(0,-y0),r=std::min(nx,static_cast<int>(to.w)-x0),e=std::min(ny,static_cast<int>(to.h)-y0);if(l>=r || t>=e)return;
    struct Span {unsigned from,n;float k[2];};   // which pixels, and how much of the first and the last
    const auto spans=[](int n,unsigned size,int from,int end,std::vector<Span> &o) {
        const double k=static_cast<double>(size)/n;o.resize(static_cast<size_t>(end-from));
        for(int i=from;i<end;++i) {
            Span &s=o[static_cast<size_t>(i-from)];
            if(k<=1) {const double c=std::max(0.0,std::min(size-1.0,(i+.5)*k-.5));s.from=static_cast<unsigned>(c);s.n=s.from+1<size?2:1;s.k[1]=static_cast<float>(c-s.from);s.k[0]=1-s.k[1];continue;}
            const double a=i*k,b=std::min<double>(size,(i+1)*k);s.from=static_cast<unsigned>(a);const unsigned last=std::min(size-1,static_cast<unsigned>(std::ceil(b))-1);s.n=last-s.from+1;s.k[0]=static_cast<float>(1-(a-s.from));s.k[1]=static_cast<float>(b-last);if(s.n==1)s.k[0]=static_cast<float>(b-a);
        }
    };
    std::vector<Span> u,v;spans(nx,m.w,l,r,u);spans(ny,m.h,t,e,v);
    for(int j=t;j<e;++j) {
        const Span &q=v[static_cast<size_t>(j-t)];
        for(int i=l;i<r;++i) {
            unsigned cover=255;
            if(round) {const double cx=(round[0]+round[2])/2,cy=(round[1]+round[3])/2,rx=(round[2]-round[0])/2,ry=(round[3]-round[1])/2,d=(1-std::hypot((x0+i+.5-cx)/rx,(y0+j+.5-cy)/ry))*rx;if(d<=-.5)continue;if(d<.5)cover=static_cast<unsigned>((d+.5)*255);}
            const Span &p=u[static_cast<size_t>(i-l)];float c[4]={},sum=0;
            for(unsigned a=0;a<q.n;++a) {const float ka=a==0?q.k[0]:a==q.n-1?q.k[1]:1.f;if(ka<=0)continue;const uint8_t *s=m.at(p.from,q.from+a);for(unsigned g=0;g<p.n;++g,s+=4) {const float k=ka*(g==0?p.k[0]:g==p.n-1?p.k[1]:1.f),ak=k*s[3];c[0]+=ak*s[0];c[1]+=ak*s[1];c[2]+=ak*s[2];c[3]+=ak;sum+=k;}}
            if(c[3]<=0)continue;
            const uint8_t s[4]={static_cast<uint8_t>(c[0]/c[3]+.5f),static_cast<uint8_t>(c[1]/c[3]+.5f),static_cast<uint8_t>(c[2]/c[3]+.5f),static_cast<uint8_t>(c[3]/sum+.5f)};
            dab(to.at(static_cast<unsigned>(x0+i),static_cast<unsigned>(y0+j)),s,b,cover);
        }
    }
}
inline void lay_turned(Image &to,const Image &m,const double (&p)[6],const Brush &b) {   // its upper left, upper right and lower left corner
    const double ax=p[2]-p[0],ay=p[3]-p[1],bx=p[4]-p[0],by=p[5]-p[1],det=ax*by-ay*bx;if(std::fabs(det)<.5)return;
    const double xs[4]={p[0],p[2],p[4],p[2]+bx},ys[4]={p[1],p[3],p[5],p[3]+by};const int x0=std::max(0,static_cast<int>(*std::min_element(xs,xs+4))),x1=std::min(static_cast<int>(to.w),static_cast<int>(*std::max_element(xs,xs+4))+2),y0=std::max(0,static_cast<int>(*std::min_element(ys,ys+4))),y1=std::min(static_cast<int>(to.h),static_cast<int>(*std::max_element(ys,ys+4))+2);
    for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x) {
        const double dx=x+.5-p[0],dy=y+.5-p[1],u=(dx*by-dy*bx)/det*m.w,v=(dy*ax-dx*ay)/det*m.h;if(u<0 || v<0 || u>=m.w || v>=m.h)continue;
        const double cu=std::max(0.0,std::min(m.w-1.0,u-.5)),cv=std::max(0.0,std::min(m.h-1.0,v-.5));const unsigned u0=static_cast<unsigned>(cu),v0=static_cast<unsigned>(cv),u1=std::min(m.w-1,u0+1),v1=std::min(m.h-1,v0+1);const double fu=cu-u0,fv=cv-v0;double c[4]={};
        const auto add=[&](unsigned a,unsigned d,double k) {const uint8_t *s=m.at(a,d);const double ak=k*s[3];c[0]+=ak*s[0];c[1]+=ak*s[1];c[2]+=ak*s[2];c[3]+=ak;};
        add(u0,v0,(1-fu)*(1-fv));add(u1,v0,fu*(1-fv));add(u0,v1,(1-fu)*fv);add(u1,v1,fu*fv);if(c[3]<=0)continue;
        const uint8_t s[4]={static_cast<uint8_t>(c[0]/c[3]+.5),static_cast<uint8_t>(c[1]/c[3]+.5),static_cast<uint8_t>(c[2]/c[3]+.5),static_cast<uint8_t>(c[3]+.5)};dab(to.at(static_cast<unsigned>(x),static_cast<unsigned>(y)),s,b);
    }
}
inline void write(Files &f,Image &to,const Words &w,double x,double y,double wide,double high,uint32_t up,double k) {   // as draw.write of the UI explorer: a line that is too wide is squeezed. k: how large `to` is of the game's screen
    const double size=w.size/4.0*k,unit=size/64;std::vector<std::wstring> lines(1);for(const wchar_t *c=w.text;*c;++c)if(*c==L'\n')lines.emplace_back();else lines.back()+=*c;
    double top=w.valign==1?y+(high-size*lines.size())/2:w.valign==2?y+high-size*lines.size():y;const Brush a=brush(up,false),b=brush(w.low,false);
    for(const std::wstring &s:lines) {
        double need=0;for(const wchar_t c:s)need+=f.letter(c).step*unit;const double q=need>0 && wide>0?std::min(1.0,wide/need):1;need*=q;double at=w.align==1?x+(wide-need)/2:w.align==2?x+wide-need:x;
        for(const wchar_t c:s) {
            const Files::Glyph &g=f.letter(c);
            if(g.w && !g.px.empty()) {
                Image m;m.size(static_cast<unsigned>(g.w),static_cast<unsigned>(g.h));const double t0=top+(64-g.base)*unit;
                for(int v=0;v<g.h;++v) {const double z=std::max(0.0,std::min(1.0,(v+.5)/g.h));for(int u=0;u<g.w;++u) {uint8_t *o=m.at(static_cast<unsigned>(u),static_cast<unsigned>(v));for(unsigned i=0;i<3;++i)o[i]=static_cast<uint8_t>(a.t[i]+(static_cast<double>(b.t[i])-a.t[i])*z+.5);o[3]=static_cast<uint8_t>(g.px[static_cast<size_t>(v)*static_cast<size_t>(g.w)+static_cast<size_t>(u)]*a.t[3]/255);}}
                lay(to,m,at+g.left*unit*q,t0,std::max(1.0,g.w*unit*q),std::max(1.0,g.h*unit),Brush{{255,255,255,255},false});
            }
            at+=g.step*unit*q;
        }
        top+=size;
    }
}
inline void shape(Image &to,const double *p,unsigned n,uint32_t tint) {
    double l=p[0],r=l,t=p[1],e=t;for(unsigned i=1;i<n;++i) {l=std::min(l,p[2*i]);r=std::max(r,p[2*i]);t=std::min(t,p[2*i+1]);e=std::max(e,p[2*i+1]);}
    const uint8_t s[4]={255,255,255,255};const Brush b=brush(tint,false);
    for(int y=std::max(0,static_cast<int>(t));y<std::min(static_cast<int>(to.h),static_cast<int>(e)+2);++y)for(int x=std::max(0,static_cast<int>(l));x<std::min(static_cast<int>(to.w),static_cast<int>(r)+2);++x) {
        unsigned hit=0;
        for(unsigned a=0;a<16;++a) {const double u=x+(a%4+.5)/4,v=y+(a/4+.5)/4;bool in=false;for(unsigned i=0,j=n-1;i<n;j=i++)if((p[2*i+1]>v)!=(p[2*j+1]>v) && u<(p[2*j]-p[2*i])*(v-p[2*i+1])/(p[2*j+1]-p[2*i+1])+p[2*i])in=!in;hit+=in;}
        if(hit)dab(to.at(static_cast<unsigned>(x),static_cast<unsigned>(y)),s,b,hit*255/16);
    }
}
inline void ground(Image &m,bool map) {   // behind a window: the night of the menus, or a stretch of land
    static const int land[4][3]={{74,92,52},{58,80,48},{88,98,62},{46,68,50}};
    const auto knot=[](int x,int y) {unsigned n=static_cast<unsigned>(x*374761393+y*668265263);n=(n^n>>13)*1274126177u;return (n^n>>16)&255u;};
    for(unsigned y=0;y<m.h;++y)for(unsigned x=0;x<m.w;++x) {
        uint8_t *p=m.at(x,y);p[3]=255;if(!map) {p[0]=14;p[1]=16;p[2]=24;continue;}
        const double u=x*5.0/m.w,v=y*3.0/m.h+7;const int a=static_cast<int>(u),b=static_cast<int>(v);const auto ease=[](double t) {return t*t*(3-2*t);};const double fu=ease(u-a),fv=ease(v-b);
        const double h=((knot(a,b)*(1-fu)+knot(a+1,b)*fu)*(1-fv)+(knot(a,b+1)*(1-fu)+knot(a+1,b+1)*fu)*fv)/256*3;const int i=std::min(2,static_cast<int>(h));const double k=h-i;
        for(unsigned c=0;c<3;++c)p[c]=static_cast<uint8_t>(land[i][c]+(land[i+1][c]-land[i][c])*k);
    }
}
// ---- one window: what lies under the face, and what lies over it
struct Shown {Image under,over_;};
inline Shown paint(Files &f,unsigned n,unsigned w,unsigned h) {   // so many pixels for its part of the screen
    Shown o;if(n>=Looks || !w || !h)return o;
    const Look &l=looks[n];const double k=static_cast<double>(w)/l.part[2],kh=static_cast<double>(h)/l.part[3];o.under.size(w,h);o.over_.size(w,h);ground(o.under,l.map);
    for(int i=0;i<l.count;++i) {
        if(i==l.face)continue;
        const Stroke &s=strokes[l.first+i];Image &to=i<l.face?o.under:o.over_;const short *q=s.more>=0?more[s.more]:nullptr;
        if(s.pic==-2) {write(f,to,words[s.src[0]],(s.box[0]/4.0-l.part[0])*k,(s.box[1]/4.0-l.part[1])*kh,s.box[2]/4.0*k,s.box[3]/4.0*kh,s.tint,k);continue;}
        double c[12]={};if(q)for(unsigned j=0;j<12;++j)c[j]=j%2?(q[j]/4.0-l.part[1])*kh:(q[j]/4.0-l.part[0])*k;
        if(s.pic==-3) {shape(to,c,static_cast<unsigned>(s.src[0]),s.tint);continue;}
        const Image *m=f.cell(s);if(!m)continue;
        const Brush b=brush(s.tint,s.how&1);
        if(s.how&2) {const double p[6]={c[0],c[1],c[2],c[3],c[4],c[5]};lay_turned(to,*m,p,b);}
        else lay(to,*m,(s.box[0]-l.part[0])*k,(s.box[1]-l.part[1])*kh,s.box[2]*k,s.box[3]*kh,b,s.how&4?c:nullptr);
    }
    return o;
}
struct Place {double x=0,y=0,w=0,h=0;};   // where the whole picture of the face lies in the window that is shown, in parts of it
inline Place face_place(unsigned n) {const Look &l=looks[n];const Stroke &s=strokes[l.first+l.face];return {static_cast<double>(s.box[0]-l.part[0])/l.part[2],static_cast<double>(s.box[1]-l.part[1])/l.part[3],static_cast<double>(s.box[2])/l.part[2],static_cast<double>(s.box[3])/l.part[3]};}
// The three-part portrait (cmn_ani_chara_3parts_cn) puts the same middle picture on six times, one on the other (8AAD30 gives all three parts one rectangle for 7000..7999): what is half
// transparent in the file is nearly solid on the screen, 1 - (1 - a)^6. The large and the small picture are put on once.
inline uint8_t six_times(uint8_t a) {const double rest=1-a/255.0;return static_cast<uint8_t>(std::lround(255*(1-rest*rest*rest*rest*rest*rest)));}
inline Image with_face(const Shown &g,unsigned n,const Image &one) {   // one: the part of the page the game shows (1024 x 1024, 636 x 900, 484 x 512), any scale
    Image six;const bool middle=looks[n].size==1;if(middle) {six=one;for(size_t i=3;i<six.px.size();i+=4)if(six.px[i] && six.px[i]<255)six.px[i]=six_times(six.px[i]);}const Image &face=middle?six:one;
    Image o=g.under;const Look &l=looks[n];const Stroke &s=strokes[l.first+l.face];const Place p=face_place(n);double c[4]={};
    if(s.how&4)for(unsigned j=0;j<4;++j)c[j]=(more[s.more][j]/4.0-l.part[j%2])*(j%2?o.h/static_cast<double>(l.part[3]):o.w/static_cast<double>(l.part[2]));
    lay(o,face,p.x*o.w,p.y*o.h,p.w*o.w,p.h*o.h,brush(s.tint,false),s.how&4?c:nullptr);
    for(size_t i=0;i+3<o.px.size();i+=4) {const uint8_t *t=&g.over_.px[i];over(&o.px[i],t[0],t[1],t[2],t[3]);}
    return o;
}
}
