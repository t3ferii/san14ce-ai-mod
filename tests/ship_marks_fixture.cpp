// ships1226-14 (user 2026-12-26 「왜 부대깃발에는 이 표시가 안뜨지 부대깃발에 표시가 떠야하는데」): src/scenario_editor_ship_marks.inl on a real D3D11 device
// (WARP) and a table of picture records that answers as the original does. What the records hold (2 = a piece, the name that stays, 0 for a record that is
// left alone) is what the original machine code gave in tests/ship_original_emulate.py, 8b. A mock check, not an in-game check.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#undef small
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#include <memory>
#include <set>
#include "../src/scenario_editor_model.h"
#include "../src/advisor_face_files.h"
#include "../src/scenario_form_art.h"
static int failures=0,checks=0;
#define CHECK(c) do{++checks;if(!(c)){++failures;printf("FAIL %s:%d %s\n",__FILE__,__LINE__,#c);}}while(0)
using Obj=uint8_t *;
static Obj pointer(Obj p,unsigned off) {return *reinterpret_cast<Obj *>(p+off);}
static uint32_t &dword(Obj p,unsigned off) {return *reinterpret_cast<uint32_t *>(p+off);}
static std::vector<std::string> logged;
static void editor_log(const char *event,unsigned a=0,unsigned b=0) {logged.push_back(std::string(event)+" "+std::to_string(a)+" "+std::to_string(b));}
static unsigned times(const char *event) {unsigned n=0;for(const auto &s:logged)n+=s.compare(0,strlen(event)+1,std::string(event)+" ")==0;return n;}
// ---- the original's side
struct Named {std::string name;alignas(8) uint8_t record[0x20]{};};
struct Table {std::vector<std::unique_ptr<Named>> rows;};
struct Screen {alignas(8) uint8_t bytes[0x40]{},inner[0x40]{};Table table;
    Screen() {uint8_t *i=inner;memcpy(bytes+0x20,&i,8);Table *t=&table;memcpy(inner+0x10,&t,8);}};
static Obj find_record(Obj table,const char *name) {for(auto &r:reinterpret_cast<Table *>(table)->rows)if(r->name==name)return r->record;return nullptr;}
static Obj __fastcall o_find(Obj table,const char *name) {return find_record(table,name);}
static Obj __fastcall o_put(Obj table,const char *name,Obj piece,int again) {
    Obj r=find_record(table,name);
    if(r && !again && static_cast<int>(dword(r,0))!=-1)return nullptr;
    if(!r) {auto &rows=reinterpret_cast<Table *>(table)->rows;rows.push_back(std::make_unique<Named>());rows.back()->name=name;r=rows.back()->record;}
    dword(r,0)=2;memcpy(r+8,&piece,8);memcpy(r+0x10,&table,8);return r;
}
static Obj __fastcall o_piece(Obj p,Obj heap) {memset(p,0,0x60);memcpy(p+0x48,&heap,8);return p;}
enum {GA_AC54F0=1,GA_AD4610,GA_AD51B0};
template<class T> static T fn(unsigned id) {return reinterpret_cast<T>(id==GA_AC54F0?reinterpret_cast<void *>(&o_piece):id==GA_AD4610?reinterpret_cast<void *>(&o_find):reinterpret_cast<void *>(&o_put));}
static bool lit=true,hooked=true;
namespace ships {
static bool on() {return lit;}
struct Subject {unsigned place,id;};static thread_local Subject drawing;   // as scenario_editor_ship_hooks.inl: the troop's number and what stands there for it
static std::vector<uint32_t> covers;static bool empty_picture;   // edui1228-6: which pictures were read, in the order they were
static uint64_t form_key(unsigned mark) {return mark>=7990?0:mark>=7000 && mark<7010?0x200000000ull|7:mark>=7000?0x200000000ull|mark:0x100000000ull|mark;}   // 7990..: no file. 7000..7009 hold the same picture
static bool form_cover(unsigned mark,form_art::Cover &o) {
    covers.push_back(mark);if(empty_picture)return false;
    if(mark<7000)return form_art::shape_cover(mark-0x100,o);
    memset(&o,0,sizeof(o));for(unsigned i=0;i<48*48;++i)o.big[i]=static_cast<uint8_t>(i*7+mark);for(unsigned i=0;i<24*24*2;++i)o.small_[i]=static_cast<uint8_t>(i*5+mark);return true;
}
#include "../src/scenario_editor_ship_marks.inl"
static bool pictures() {return hooked && InterlockedCompareExchange(&mark_state,0,0)!=2;}   // as scenario_editor_ship_hooks.inl
}
alignas(8) static uint8_t atlas[0x40],originals[0x400][0x60];
static bool loaded=true;static unsigned asked_last;
static Obj __fastcall o_picture(Obj,Obj screen,unsigned number,const char *name,int again) {   // 8AAFC0
    asked_last=number;if(!number || number>=0x400)return nullptr;   // 1A8AC20 has no name for 7010h: nothing is drawn
    char own[32];sprintf_s(own,"picture_%x",number);const char *use=name?name:own;Obj table=pointer(pointer(screen,0x20),0x10);
    if(!again)if(Obj r=find_record(table,use))if(static_cast<int>(dword(r,0))!=-1)return r;
    if(!loaded) {Obj r=o_put(table,use,nullptr,1);dword(r,0)=0;return r;}
    return o_put(table,use,originals[number],again);
}
static unsigned __fastcall o_mark(Obj,unsigned f) {static const unsigned v[4]={0x1A3,0x1A4,0x1A5,0x1A6};return f>=10 && f<=13?v[f-10]:0x1A2;}
static unsigned __fastcall o_edge(Obj,unsigned f) {static const unsigned v[4]={0x1B1,0x1B2,0x1B3,0x1B4};return f>=10 && f<=13?v[f-10]:0x1B0;}
static ID3D11Device *device;static ID3D11DeviceContext *context;
static bool make_atlas() {   // as the live game has it (read 2026-12-26): +0 the texture, +8 and +10h two views of it, +30h 800h x 800h; two views of different kinds
    if(FAILED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context)))return false;
    D3D11_TEXTURE2D_DESC d{};d.Width=d.Height=2048;d.MipLevels=d.ArraySize=1;d.SampleDesc.Count=1;d.Format=DXGI_FORMAT_BC3_TYPELESS;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    ID3D11Texture2D *t=nullptr;if(FAILED(device->CreateTexture2D(&d,nullptr,&t)))return false;
    memcpy(atlas,&t,8);const DXGI_FORMAT f[2]={DXGI_FORMAT_BC3_UNORM,DXGI_FORMAT_BC3_UNORM_SRGB};
    for(unsigned k=0;k<2;++k) {
        D3D11_SHADER_RESOURCE_VIEW_DESC v{};v.Format=f[k];v.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;v.Texture2D.MipLevels=1;ID3D11ShaderResourceView *s=nullptr;
        if(FAILED(device->CreateShaderResourceView(t,&v,&s)))return false;
        memcpy(atlas+8+8*k,&s,8);
    }
    const uint16_t size[2]={2048,2048};memcpy(atlas+0x30,size,4);
    for(auto &p:originals) {uint8_t *a=atlas;memcpy(p+0x38,&a,8);p[0x50]=1;}
    return true;
}
static std::vector<uint8_t> pixels(ID3D11Texture2D *t,unsigned w,unsigned h) {
    D3D11_TEXTURE2D_DESC d{};t->GetDesc(&d);d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;ID3D11Texture2D *s=nullptr;std::vector<uint8_t> out;
    if(FAILED(device->CreateTexture2D(&d,nullptr,&s)))return out;
    context->CopyResource(s,t);D3D11_MAPPED_SUBRESOURCE m{};
    if(SUCCEEDED(context->Map(s,0,D3D11_MAP_READ,0,&m))) {out.resize(static_cast<size_t>(w)*h*4);for(unsigned y=0;y<h;++y)memcpy(&out[static_cast<size_t>(y)*w*4],static_cast<uint8_t *>(m.pData)+static_cast<size_t>(y)*m.RowPitch,static_cast<size_t>(w)*4);context->Unmap(s,0);}
    s->Release();return out;
}
// The flag (1A8140) and the windows, as 9318A0 -> 931B20 ask: the number of the formation, then the picture under the name the flag's record already has.
// A ship of ours stands in the place of 누선 for the troop; the original's own numbers go as they are.
static Obj ask(Screen &s,unsigned id,bool edge,const char *name,int again) {const unsigned formation=sedit::our_form(id)?13u:id;ships::drawing={formation,id};const unsigned n=edge?ships::hook_edge(nullptr,formation):ships::hook_mark(nullptr,formation);ships::drawing={};return ships::hook_picture(nullptr,s.bytes,n,name,again);}
static bool original(Obj r,unsigned number) {return r && dword(r,0)==2 && pointer(r,8)==originals[number];}
// ---- edui1228-6: the picture of a file as the picture of a formation
static unsigned filled(const uint8_t *p,unsigned n,unsigned step,unsigned at,unsigned over=128) {unsigned k=0;for(unsigned i=0;i<n;++i)k+=p[i*step+at]>over;return k;}
static art::Image sheet(unsigned w,unsigned h,uint32_t ground,uint32_t ink) {   // a ring with a bar through it, r g b a from the top byte
    art::Image m;m.size(w,h);const auto put=[&](unsigned x,unsigned y,uint32_t c) {uint8_t *q=m.at(x,y);q[0]=static_cast<uint8_t>(c>>24);q[1]=static_cast<uint8_t>(c>>16);q[2]=static_cast<uint8_t>(c>>8);q[3]=static_cast<uint8_t>(c);};
    const double cx=w*.5,cy=h*.5,r=std::min(w,h)*.3;
    for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x) {const double d=std::hypot(x+.5-cx,y+.5-cy);put(x,y,(d<r && d>r*.55) || (std::fabs(y+.5-cy)<r*.12 && std::fabs(x+.5-cx)<r*1.3)?ink:ground);}
    return m;
}
static void art_checks() {
    using namespace form_art;Cover first{},c{};
    CHECK(cover_of(sheet(600,600,0x000000FF,0xFFFFFFFF),first));
    const unsigned n=filled(first.big,48*48,1,0);CHECK(n>250 && n<1200);
    // the same drawing in any colours, on a ground or on none: the same white picture
    for(const auto &v:std::vector<std::pair<uint32_t,uint32_t>>{{0xFFFFFFFF,0x000000FF},{0x00000000,0xFFFFFFFF},{0x00000000,0x101010FF},{0xFF00FF00,0x20C040FF},{0x203060FF,0xE0D0A0FF},{0xC0C0C0FF,0x802020FF},{0x00000000,0xC08030FF}}) {
        CHECK(cover_of(sheet(600,600,v.first,v.second),c));unsigned off=0;for(unsigned i=0;i<48*48;++i)off+=std::abs(static_cast<int>(c.big[i])-first.big[i])>90;CHECK(off<40);if(off>=40)printf("  ground %08X ink %08X: %u differ, %u filled\n",v.first,v.second,off,filled(c.big,48*48,1,0));
    }
    // of any size, the smallest and the longest; nothing outside the room the game's own keep
    for(const auto &s:std::vector<std::pair<unsigned,unsigned>>{{1024,1024},{48,48},{20,20},{3000,300},{200,2000},{7,9},{1024,1021}}) {
        CHECK(cover_of(sheet(s.first,s.second,0,0xFFFFFFFF),c));unsigned l=48,r=0,t=48,b=0;for(unsigned y=0;y<48;++y)for(unsigned x=0;x<48;++x)if(c.big[y*48+x]) {l=std::min(l,x);r=std::max(r,x);t=std::min(t,y);b=std::max(b,y);}
        CHECK(l>=3 && r<=44 && t>=3 && b<=40 && r>=l && b>=t && (r-l>=34 || b-t>=30));CHECK(filled(c.small_,24*24,2,1)>30 && filled(c.small_,24*24,2,0)>10);
        for(unsigned i=0;i<24*24;++i)CHECK(c.small_[i*2+1] || !c.small_[i*2]);
    }
    // the rim: black around all that is white
    for(unsigned y=1;y<23;++y)for(unsigned x=1;x<23;++x)if(first.small_[(y*24+x)*2]>200)for(const int d:{-24,-1,1,24})CHECK(first.small_[(static_cast<int>(y*24+x)+d)*2+1]>150);
    // nothing on it
    art::Image none;CHECK(!cover_of(none,c));none.size(64,64);CHECK(!cover_of(none,c));CHECK(!cover_of(sheet(64,64,0x336699FF,0x336699FF),c));none.size(1,1);CHECK(!cover_of(none,c));
    // a photo without a ground of one colour: the whole of it, not nothing
    art::Image photo;photo.size(300,200);unsigned seed=7;for(size_t i=0;i<photo.px.size();i+=4) {seed=seed*1103515245u+12345u;photo.px[i]=static_cast<uint8_t>(seed>>16);photo.px[i+1]=static_cast<uint8_t>(seed>>20);photo.px[i+2]=static_cast<uint8_t>(i/300);photo.px[i+3]=255;}
    CHECK(cover_of(photo,c) && filled(c.big,48*48,1,0,60)>500);
    // our 32 shapes: all there, no two alike; through the page a picture is kept as
    std::vector<std::string> seen;for(unsigned k=1;k<=sedit::TroopShapes;++k) {CHECK(shape_cover(k,c));const unsigned f=filled(c.big,48*48,1,0);CHECK(f>120 && f<1700 && filled(c.small_,24*24,2,1)>25);std::string s(reinterpret_cast<const char *>(c.big),sizeof(c.big));for(const auto &o:seen)CHECK(o!=s);seen.push_back(s);}
    CHECK(!shape_cover(0,c) && !shape_cover(sedit::TroopShapes+1,c) && form_marks::kCount==sedit::TroopShapes);
    const art::Parts kept=art::cut_parts(sheet(500,400,0,0xFFFFFFFF));CHECK(kept.good() && page_cover(kept.large,c));unsigned off=0;Cover plain{};CHECK(cover_of(sheet(500,400,0,0xFFFFFFFF),plain));for(unsigned i=0;i<48*48;++i)off+=std::abs(static_cast<int>(c.big[i])-plain.big[i])>90;CHECK(off<20);
    CHECK(!page_cover(std::string(),c) && !page_cover(std::string(200,'x'),c) && !page_cover(kept.large.substr(0,kept.large.size()/2),c));
    LARGE_INTEGER f,a,b;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&a);for(int i=0;i<10;++i)page_cover(kept.large,c);QueryPerformanceCounter(&b);printf("one picture of a file: %.1f ms\n",(b.QuadPart-a.QuadPart)*100.0/f.QuadPart);
}
int main() {
    using ships::covers;using ships::empty_picture;
    if(!make_atlas()) {printf("FAIL no WARP device\n");return 1;}
    ships::next_mark=&o_mark;ships::next_edge=&o_edge;ships::next_picture=&o_picture;
    // the numbers: ours where a new ship stands in the place, the original's for all others and for a number nobody is drawn with, 누선's where ours cannot be drawn
    const auto number=[&](unsigned f,bool edge) {return edge?ships::hook_edge(nullptr,f):ships::hook_mark(nullptr,f);};
    for(unsigned f=1;f<=20;++f)for(bool edge:{false,true}) {
        const unsigned theirs=edge?o_edge(nullptr,f):o_mark(nullptr,f);
        ships::drawing={};CHECK(number(f,edge)==theirs);   // 15..18 of a supply troop too
        ships::drawing={f,f};CHECK(number(f,edge)==theirs);
        ships::drawing={f==13?12u:13u,16};CHECK(number(f,edge)==theirs);   // another formation is drawn while a troop's flag is (a window over it)
        for(unsigned ship=15;ship<=18;++ship) {
            ships::drawing={f,ship};CHECK(ship==f || number(f,edge)==(edge?0x7010u:0x7000u)+ship-15);
            hooked=false;CHECK(ship==f || number(f,edge)==(edge?0x1B4u:0x1A6u));hooked=true;
            lit=false;CHECK(number(f,edge)==theirs);lit=true;
        }
        sedit::form_rules().defs[21].base=12;ships::drawing={f,21};CHECK(number(f,edge)==(edge?o_edge(nullptr,12):o_mark(nullptr,12)));   // the player's own: the picture of what it was made from
        ships::drawing={f,10};CHECK(number(f,edge)==(edge?o_edge(nullptr,10):o_mark(nullptr,10)));   // an original in another's place
    }
    ships::drawing={};sedit::form_rules().defs[21].base=0;
    Screen flag;
    // a flag before the pictures of the game are there: nothing of ours is made of it, and it says so
    loaded=false;Obj r=ask(flag,15,true,"flag_icon",1);CHECK(r && dword(r,0)==0 && ships::mark_state==0 && times("scenario_editor_ship_mark_wait")==1);
    loaded=true;
    // the report of the user: a flag of 판옥선, 거북선, 안택선, 세키부네 shows its own ship, and the record keeps its name
    CHECK(original(ask(flag,13,true,"flag_icon",1),0x1B4));
    for(unsigned f=15;f<=18;++f) {
        r=ask(flag,f,true,"flag_icon",1);CHECK(r && dword(r,0)==2 && pointer(r,8)==ships::mark_pieces[1][f-15] && r==find_record(reinterpret_cast<Obj>(&flag.table),"flag_icon"));
        CHECK(ships::mark_state==1 && times("scenario_editor_ship_marks")==1);
    }
    if(ships::mark_state!=1) {printf("FAIL the pictures were never made: every new ship has the picture of 누선\n");return 1;}
    // ashore the land formation again, on water the ship again; a second flag has a record of its own
    CHECK(original(ask(flag,12,true,"flag_icon",1),0x1B3));r=ask(flag,16,true,"flag_icon",1);CHECK(r && pointer(r,8)==ships::mark_pieces[1][1]);
    r=ask(flag,18,true,"flag_icon_2",1);CHECK(r && pointer(r,8)==ships::mark_pieces[1][3] && pointer(find_record(reinterpret_cast<Obj>(&flag.table),"flag_icon"),8)==ships::mark_pieces[1][1]);
    // a window that asks without a name: a name of our own, the same record the next time, another one in another window
    Screen window;for(unsigned f=15;f<=18;++f)for(bool edge:{false,true}) {
        r=ask(window,f,edge,nullptr,0);CHECK(r && dword(r,0)==2 && pointer(r,8)==ships::mark_pieces[edge][f-15] && ask(window,f,edge,nullptr,0)==r);
        Screen other;Obj o=ask(other,f,edge,nullptr,0);CHECK(o && o!=r && pointer(o,8)==pointer(r,8));
    }
    CHECK(window.table.rows.size()==8);
    // the pieces: their corners in pixels, on a texture of ours with the user's pictures, seen through the same two kinds of view
    auto *ours=reinterpret_cast<ID3D11Texture2D *>(pointer(ships::mark_texture,0));D3D11_TEXTURE2D_DESC d{};ours->GetDesc(&d);
    CHECK(d.Width==ship_marks::kW && d.Height==ship_marks::kH && *reinterpret_cast<uint16_t *>(ships::mark_texture+0x30)==ship_marks::kW && *reinterpret_cast<uint16_t *>(ships::mark_texture+0x32)==ship_marks::kH);
    for(unsigned k=0;k<2;++k) {
        auto *v=reinterpret_cast<ID3D11ShaderResourceView *>(pointer(ships::mark_texture,8+8*k));D3D11_SHADER_RESOURCE_VIEW_DESC q{};v->GetDesc(&q);ID3D11Resource *of=nullptr;v->GetResource(&of);
        CHECK(q.Format==(k?DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:DXGI_FORMAT_R8G8B8A8_UNORM) && of==ours);if(of)of->Release();
    }
    std::vector<uint8_t> grey;CHECK(face_files::inflate_zlib(reinterpret_cast<const std::uint8_t *>(ship_marks::kData),ship_marks::kPacked,grey,ship_marks::kBytes));
    const auto px=pixels(ours,ship_marks::kW,ship_marks::kH);CHECK(px.size()==static_cast<size_t>(ship_marks::kW)*ship_marks::kH*4 && grey.size()*2==px.size());
    bool same=!px.empty();for(size_t i=0;i*4<px.size() && i*2<grey.size();++i)same=same && px[i*4]==grey[i*2] && px[i*4+1]==grey[i*2] && px[i*4+2]==grey[i*2] && px[i*4+3]==grey[i*2+1];
    CHECK(same);
    std::vector<std::vector<uint8_t>> seen;
    for(unsigned edge=0;edge<2;++edge)for(unsigned k=0;k<sedit::NewShips;++k) {
        const uint8_t *p=ships::mark_pieces[edge][k];float uv[8];memcpy(uv,p+0x18,32);const auto w=[&](unsigned i) {return static_cast<int>(uv[i]*ship_marks::kW+0.5f);};const auto h=[&](unsigned i) {return static_cast<int>(uv[i]*ship_marks::kH+0.5f);};
        const int x0=static_cast<int>(k)*48,y0=edge?48:0,z=edge?24:48;
        CHECK(p[0x50]==1 && *reinterpret_cast<uint8_t *const *>(p+0x38)==ships::mark_texture);
        CHECK(w(0)==x0 && h(1)==y0 && w(2)==x0+z && h(3)==y0 && w(4)==x0 && h(5)==y0+z && w(6)==x0+z && h(7)==y0+z);   // the order of the original's: left top, right top, left bottom, right bottom
        std::vector<uint8_t> part;unsigned filled=0;for(int y=0;y<z && !px.empty();++y)for(int x=0;x<z;++x) {const uint8_t a=px[(static_cast<size_t>(y0+y)*ship_marks::kW+x0+x)*4+3];part.push_back(a);filled+=a>128;}
        CHECK(filled*5>static_cast<unsigned>(z*z));for(const auto &o:seen)CHECK(o!=part);seen.push_back(part);   // a picture is there, and no two are the same
    }
    // ---- edui1228-6: a formation of the player's with a picture of its own
    auto &defs=sedit::form_rules().defs;const auto set=[&](unsigned id,unsigned base,unsigned mark) {defs[id].base=static_cast<uint8_t>(base);defs[id].mark=static_cast<uint16_t>(mark);sedit::form_rules().on=1;ships::marks_follow(id);};
    const auto of=[&](unsigned id,bool edge,unsigned place=3) {ships::drawing={place,id};const unsigned v=number(place,edge);ships::drawing={};return v;};
    for(const unsigned id:{21u,120u})for(unsigned mark=0;mark<=18;++mark)for(bool edge:{false,true}) {   // an original's or one of our ships': their own numbers
        if(mark==11 || !(sedit::land_place(mark) || sedit::ship_number(mark) || !mark))continue;
        set(id,2,mark);CHECK(of(id,edge)==(!mark?(edge?o_edge(nullptr,2):o_mark(nullptr,2)):mark<15?(edge?o_edge(nullptr,mark):o_mark(nullptr,mark)):sedit::ship_mark(mark,edge)));CHECK(!ships::piece_of[id]);
        hooked=false;CHECK(of(id,edge)==(mark<15?(edge?o_edge(nullptr,mark?mark:2):o_mark(nullptr,mark?mark:2)):(edge?0x1B4u:0x1A6u)));hooked=true;
    }
    CHECK(covers.empty() && !ships::form_piece_count);
    set(21,3,0x101);set(22,3,0x101);set(23,12,0x11D);set(24,3,7003);set(25,12,7005);set(120,3,7100);
    CHECK(covers.size()==4 && ships::form_piece_count==4 && ships::piece_of[21]==1 && ships::piece_of[22]==1 && ships::piece_of[23]==2 && ships::piece_of[24]==3 && ships::piece_of[25]==3 && ships::piece_of[120]==4);   // one piece for one content
    CHECK(of(21,false)==0x7100 && of(22,true)==0x7300 && of(23,false)==0x7101 && of(120,true)==0x7303 && of(24,false)==0x7102);
    hooked=false;CHECK(of(21,false)==o_mark(nullptr,3) && of(23,true)==0x1B3);hooked=true;lit=false;CHECK(of(21,false)==o_mark(nullptr,3));lit=true;
    {   // before the game's pictures are there, and the flag asks again once ours is: what it shows says so
        const uint32_t before=ships::drawn_as(23);Screen early;loaded=false;ships::drawing={3,23};unsigned n=ships::hook_edge(nullptr,3);ships::drawing={};Obj q=ships::hook_picture(nullptr,early.bytes,n,"flag",1);
        CHECK(n==0x7301 && q && dword(q,0)==0 && asked_last==0x1B3 && ships::form_pieces[1]->state==0 && ships::drawn_as(23)==before);loaded=true;
        n=of(23,true);q=ships::hook_picture(nullptr,early.bytes,n,"flag",1);CHECK(q && dword(q,0)==2 && pointer(q,8)==ships::form_pieces[1]->piece[1] && ships::form_pieces[1]->state==1 && ships::drawn_as(23)!=before);
    }
    Screen forms;for(const unsigned id:{21u,22u,23u,24u,25u,120u})for(bool edge:{false,true}) {
        ships::FormPiece &f=*ships::form_pieces[ships::piece_of[id]-1u];const unsigned n=of(id,edge);
        Obj q=ships::hook_picture(nullptr,forms.bytes,n,nullptr,0);CHECK(q && dword(q,0)==2 && pointer(q,8)==f.piece[edge] && f.state==1 && ships::hook_picture(nullptr,forms.bytes,n,nullptr,0)==q);
        q=ships::hook_picture(nullptr,forms.bytes,n,"flag_icon",1);CHECK(q && pointer(q,8)==f.piece[edge] && q==find_record(reinterpret_cast<Obj>(&forms.table),"flag_icon"));
        // the pixels under the piece's corners are the picture
        auto *tex=reinterpret_cast<ID3D11Texture2D *>(pointer(f.texture,0));D3D11_TEXTURE2D_DESC t{};tex->GetDesc(&t);CHECK(t.Width==72 && t.Height==48 && *reinterpret_cast<uint16_t *>(f.texture+0x30)==72);const auto p=pixels(tex,72,48);
        float uv[8];memcpy(uv,f.piece[edge]+0x18,32);const unsigned x0=static_cast<unsigned>(uv[0]*72+.5f),x1=static_cast<unsigned>(uv[2]*72+.5f),y1=static_cast<unsigned>(uv[5]*48+.5f),z=edge?24:48;CHECK(x0==(edge?48u:0u) && x1==x0+z && y1==z && uv[1]==0 && uv[3]==0 && uv[4]==uv[0] && uv[6]==uv[2] && uv[7]==uv[5]);
        bool good=p.size()==72*48*4;for(unsigned y=0;y<z && good;++y)for(unsigned x=0;x<z;++x) {const uint8_t *c=&p[(y*72+x0+x)*4];good=good && (edge?c[0]==f.cover.small_[(y*24+x)*2] && c[3]==f.cover.small_[(y*24+x)*2+1]:c[0]==255 && c[3]==f.cover.big[y*48+x]);}
        CHECK(good && *reinterpret_cast<uint8_t *const *>(f.piece[edge]+0x38)==f.texture && f.piece[edge][0x50]==1);
    }
    CHECK(times("scenario_editor_form_mark")==4);
    {   // what a flag shows changes with the picture, the base and the formation, and only then
        std::set<uint32_t> looks;const auto look=[&](unsigned base,unsigned mark) {set(30,base,mark);return ships::drawn_as(30);};
        for(const auto &v:std::vector<std::pair<unsigned,unsigned>>{{3,0},{4,0},{3,5},{3,16},{3,0x101},{3,0x11D},{3,7003},{3,7100}})CHECK(looks.insert(look(v.first,v.second)).second);
        CHECK(look(3,7003)==look(3,7005) && look(3,0)==look(9,3) && ships::drawn_as(5)==5 && ships::drawn_as(16)==16 && (ships::drawn_as(30)&0xFFu)==30);
    }
    // no file under the number, nothing drawn on it: the picture of the original it was made from, and no try for every picture that is drawn
    set(31,2,7995);CHECK(!ships::piece_of[31] && of(31,false)==o_mark(nullptr,2));empty_picture=true;const size_t read=covers.size();set(31,2,7200);CHECK(!ships::piece_of[31] && of(31,true)==o_edge(nullptr,2) && covers.size()==read+1);
    for(int i=0;i<50;++i)CHECK(of(31,false)==o_mark(nullptr,2));CHECK(covers.size()==read+1);empty_picture=false;ships::marks_follow();CHECK(ships::piece_of[31]);
    // the scenario is left: nothing of it is asked for any more, the pieces the game's records hold are still whole
    const LONG made=ships::form_piece_count;sedit::reset_form_tables(sedit::form_rules());ships::marks_follow();for(unsigned id=21;id<=120;++id)CHECK(!ships::piece_of[id]);CHECK(ships::form_piece_count==made && ships::form_pieces[0]->state==1);
    // a texture that cannot be made: the original's picture then and ever after, asked for once
    set(40,2,7300);originals[0x1A2][0x50]=0;originals[0x1B0][0x50]=0;Screen bad;{const unsigned n=of(40,false);Obj q=ships::hook_picture(nullptr,bad.bytes,n,nullptr,0);CHECK(q && pointer(q,8)==originals[0x1A2] && ships::form_pieces[ships::piece_of[40]-1u]->state==2 && of(40,false)==0x1A2 && of(40,true)==0x1B0);}
    originals[0x1A2][0x50]=1;originals[0x1B0][0x50]=1;
    // more pictures than there is room for: the last ones have the original's, the first ones stay
    for(unsigned k=0;k<300;++k)set(21+k%100,3,7400+k);CHECK(ships::form_piece_count==static_cast<LONG>(sedit::FormMarks) && times("scenario_editor_form_mark_full")>0);
    for(unsigned k=200;k<300;++k)CHECK(ships::piece_of[21+k%100]?of(21+k%100,false)==0x7100u+ships::piece_of[21+k%100]-1u:of(21+k%100,false)==o_mark(nullptr,3));
    {unsigned at=9;bool edge=false;CHECK(sedit::form_mark_number(0x71FF,at,edge) && at==255 && !edge && sedit::form_mark_number(0x73FF,at,edge) && at==255 && edge && !sedit::form_mark_number(0x7200,at,edge) && !sedit::form_mark_number(0x7400,at,edge) && !sedit::form_mark_number(0x70FF,at,edge) && !sedit::mark_number(0x7100,at,edge) && !sedit::mark_number(0x7300,at,edge));}
    CHECK(ships::hook_picture(nullptr,bad.bytes,0x73FFu+1u,nullptr,0)==nullptr);
    sedit::reset_form_tables(sedit::form_rules());ships::marks_follow();
    art_checks();
    // turned off: the original's numbers and nothing of ours is asked for
    lit=false;CHECK(original(ask(flag,13,true,"flag_icon",1),0x1B4));lit=true;
    CHECK(times("scenario_editor_ship_mark")<=8 && times("scenario_editor_ship_mark")>0 && times("scenario_editor_ship_marks")==1);
    printf("{\"ship_marks\":{\"checks\":%d,\"failures\":%d}}\n",checks,failures);
    return failures?1:0;
}
