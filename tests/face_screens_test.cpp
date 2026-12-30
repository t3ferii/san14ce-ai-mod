// edui1227: the nine windows of 「얼굴 맞추기」, painted by the mod's own code out of the game's files (read only). A tool for this PC: it says how long it took and what was not found, and
// writes the pictures for tools/editor_faces/compare.py. They hold the game's art: they stay in build\. Without arguments: only the boxes and the edges (the registered check). face_screens_test.exe <game folder> <folder for the pictures> [picture of a face]
#define NOMINMAX
#include "../src/scenario_editor_face_screens.h"
#include "../src/scenario_editor_breath.h"
#include <cstdio>
// breath1229: the two curves of a face that breathes: what the hand can do at the ends of its reach, the edits, and the page the game reads
static int breath_checks() {
    using namespace breath;int bad=0;const auto need=[&](bool ok,const char *what) {if(!ok) {++bad;printf("MISS breath: %s\n",what);}};
    for(const double chin:{-1e6,0.0,345.0,899.0,1e6})for(const double head:{0.0,430.0,1e6}) {Curve c=first_curve(chin,head);need(good(c),"the first curve");const Bounds b=bounds(c);for(int x=0;x<Wide;++x)if(b.y[1][x]-b.y[0][x]<Gap-.01f) {need(false,"the two stay apart");break;}}
    Curve c=first_curve();uint32_t v[Cells];to_cells(c,v);Curve d;need(from_cells(v,d) && d==c,"there and back");for(const uint32_t x:v)need(x<=PointMost,"in the range");v[1]=0;need(!from_cells(v,d),"without its first point");
    for(int l=0;l<2;++l)for(int k=-1;k<3;++k)for(const double far_:{-1e6,1e6}) {const Curve m=moved(c,{l,k},far_,far_);need(good(m),"pulled as far as it goes");const Curve n=moved(m,{l,k},-far_,-far_);need(good(n),"and the other way");}
    Curve m=c;unsigned added=0;for(int x=1;x<Wide;++x) {const Twice t=pressed_twice(m,x,at(m.line[0],x));added+=t==Twice::Added;if(t==Twice::Gone)break;need(good(m),"with a point more");}need(m.line[0].size()<=Room,"eight at most");
    Curve full;full.on=true;for(int i=0;i<8;++i) {full.line[0].push_back({i==7?Wide:i*90,300});full.line[1].push_back({i==7?Wide:i*90,700});}need(good(full) && pressed_twice(full,53,300)==Twice::Full,"a ninth");need(pressed_twice(full,0,300)==Twice::End && pressed_twice(full,300,50)==Twice::None,"an end, and beside it");
    for(int i=6;i>=1;--i)need(pressed_twice(full,full.line[0][static_cast<size_t>(i)].x,300)==Twice::Gone,"a point goes");need(full.line[0].size()==2 && good(full),"two are left");
    Curve near_=c;need(pressed_twice(near_,Side-1+Wide/2+12,at(near_.line[0],Wide/2+31))!=Twice::Added || good(near_),"close to another");
    // the page: whole where a piece ends under another, nothing outside of the picture, and the same bytes out of the file as into it
    art::Image p;p.size(art::FaceSide,art::FaceSide);for(unsigned y=0;y<p.h;++y)for(unsigned x=0;x<p.w;++x) {uint8_t *q=p.at(x,y);q[0]=static_cast<uint8_t>(x/4);q[1]=static_cast<uint8_t>(y/4);q[2]=90;q[3]=y>100?255:0;}
    for(const Curve &one:{c,moved(c,{0,-1},0,-1e6),moved(c,{0,-1},0,1e6),moved(c,{1,-1},0,-1e6),full}) {
        const std::string g=page_of_pieces(p,one);const std::string z=art::zp1_of(g,false);std::vector<uint8_t> back;need(!g.empty() && face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(z.data()),z.size(),back) && back.size()==g.size() && !memcmp(back.data(),g.data(),g.size()),"the file");
        art::Image s;if(!art::read_page(back.data(),back.size(),0,s)) {need(false,"the page");continue;}
        unsigned thin=0,loose=0;for(unsigned y=0;y<s.h;y+=3)for(unsigned x=0;x<static_cast<unsigned>(Wide);x+=5) {double open_=1;for(const int left:PieceLeft) {const double a=s.at(x+static_cast<unsigned>(left),y)[3]/255.0;open_*=(1-a)*(1-a);}if(y>104 && y<896)thin+=open_>.02;if(y<96 || y>=900)loose+=open_<1;}
        need(!thin,"nothing shines through");need(!loose,"nothing beside the picture");
    }
    need(page_of_pieces(art::Image{},c).empty() && page_of_pieces(p,Curve{}).empty(),"no picture, no curve");return bad;
}
int wmain(int n,wchar_t **a) {
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);using namespace face_screens;
    // the boxes the game's own code gives (checked in the machine code by the UI explorer, 2026-12-27), and the middle picture that lies six times on itself
    static const int box[Looks][5]={{0,637,209,646,646},{0,-1,23,972,972},{0,561,-35,798,798},{1,396,214,369,522},{1,52,182,636,900},{1,106,184,636,900},{2,873,176,300,317},{2,46,326,176,186},{2,105,785,151,160}};
    for(unsigned k=0;k<Looks;++k) {const Look &l=looks[k];const Stroke &q=strokes[l.first+l.face];const int is[5]={l.size,q.box[0],q.box[1],q.box[2],q.box[3]};for(unsigned j=0;j<5;++j)if(std::abs(is[j]-box[k][j])>1) {printf("MISS the box of the face in %u: %d %d %d %d %d\n",k,is[0],is[1],is[2],is[3],is[4]);return 5;}}
    if(six_times(0) || six_times(255)!=255 || std::abs(six_times(51)-188)>1 || std::abs(six_times(102)-243)>1) {printf("MISS six times\n");return 5;}
    if(art::LargeEdges.side.reach()!=144 || art::LargeEdges.top.reach()!=64 || art::LargeEdges.below.reach()!=320 || art::MiddleEdges.side.reach()!=28 || art::MiddleEdges.top.reach()!=40 || art::MiddleEdges.below.reach()) {printf("MISS the edges of the game's faces\n");return 5;}
    if(breath_checks())return 7;
    if(n<3) {printf("face_screens passed: %u boxes, the edges\n",Looks);return 0;}   // without a folder: only what stands in the table
    CreateDirectoryW(a[2],nullptr);
    const auto now=[] {LARGE_INTEGER t,f;QueryPerformanceCounter(&t);QueryPerformanceFrequency(&f);return static_cast<double>(t.QuadPart)*1000/static_cast<double>(f.QuadPart);};
    double t=now();Files f;const bool there=f.open(a[1]);printf("open %d: %.0f ms, %zu of the pictures' files, font %d\n",there,now()-t,f.raw.size(),!f.font.empty());
    art::Image own;if(n>3 && !art::load(a[3],own))return 3;
    art::FaceImages faces;if(own.w)faces=art::face_images(own,art::frame_default(own));
    for(unsigned k=0;k<Looks;++k) {
        t=now();const Look &l=looks[k];const Shown s=paint(f,k,static_cast<unsigned>(l.part[2]),static_cast<unsigned>(l.part[3]));const double painted=now()-t;
        art::Image face;if(own.w)face=l.size==0?faces.part[0]:l.size==1?art::cut(faces.part[1],0,0,636,900,636,900):art::cut(faces.part[2],0,0,484,512,484,512);else {face.size(8,8);for(size_t i=0;i<face.px.size();++i)face.px[i]=i%4==1?0:255;}
        t=now();const art::Image m=with_face(s,k,face);const double put=now()-t;const std::string png=art::png_of(m);
        const std::wstring path=std::wstring(a[2])+L"\\"+std::to_wstring(k)+L".png";FILE *o=nullptr;if(_wfopen_s(&o,path.c_str(),L"wb") || !o)return 4;
        fwrite(png.data(),1,png.size(),o);fclose(o);unsigned lost=0;for(int i=0;i<l.count;++i) {const Stroke &q=strokes[l.first+i];lost+=q.pic>=0 && !f.cell(q);}
        printf("%u: %.0f ms, the face %.1f ms, %u of %d strokes not found\n",k,painted,put,lost,l.count);
    }
    {   // as the page asks for them: nine small ones, each with its own part of the files
        Files g;t=now();g.open(a[1]);const double opened=now()-t;double all=0,put=0,most=0;art::Image face;face.size(1024,1024);for(size_t i=0;i<face.px.size();++i)face.px[i]=i%4==1?0:255;
        for(unsigned k=0;k<Looks;++k) {t=now();const Shown s=paint(g,k,565,317);const double d=now()-t;all+=d;most=std::max(most,d);t=now();const art::Image m=with_face(s,k,own.w?looks[k].size==0?faces.part[0]:looks[k].size==1?art::cut(faces.part[1],0,0,636,900,636,900):art::cut(faces.part[2],0,0,484,512,484,512):face);put+=now()-t;}
        printf("small: %.0f ms to open, %.0f ms for the nine (%.0f the slowest), %.0f ms for their faces\n",opened,all,most,put);
        if(own.w) {t=now();const art::FaceImages i=art::face_images(own,art::frame_default(own));printf("the three faces out of %u x %u: %.0f ms\n",own.w,own.h,now()-t);}
    }
    return 0;
}
