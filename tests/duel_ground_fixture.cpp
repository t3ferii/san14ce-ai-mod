// Where a duel is held on an edited map (src/native_duel_stage.inl, scenario_duel_stage.h; imjin1226-50): the original instructions of the unpacked EXE,
// mapped from disk, before and after the change. Never the live game.
//   duel_ground_fixture <unpacked game exe>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <stdarg.h>
#include <string>
#include <cmath>
#include <memory>
#include <vector>
#include <set>
#include "map_exe.h"
#include "../src/game_addresses.h"
#include "../src/layout_api.h"
#include "../src/scenario_editor_model.h"
using Obj=uint8_t *;
static Obj image;static const San14LayoutApiV1 *layout;static unsigned checks,failed;static std::vector<std::string> lines;
static void check(bool ok,const char *what,unsigned a=0) {++checks;if(!ok) {++failed;printf("FAIL %s %X\n",what,a);}}
static float steep[48400];   // stands in for 189A40 and, by the nearest cell, for BAAF50
static unsigned asked_ground;static bool no_field;static uint8_t field_object[16];static Obj application[0x43];
static void __fastcall asked_height(Obj,unsigned cell,float *out) {out[0]=out[2]=1;out[1]=steep[cell];}
static Obj __fastcall asked_application() {return reinterpret_cast<Obj>(application);}
static Obj __fastcall asked_field(Obj,Obj);
static float __fastcall asked_point(Obj,float,float);
static Obj pointer(Obj base,unsigned at) {return *reinterpret_cast<Obj *>(base+at);}
static void editor_log(const char *event,unsigned a=0,unsigned b=0) {lines.push_back(std::string(event)+" "+std::to_string(a)+" "+std::to_string(b));}
static Obj scene() {return image;}
template<class F> static F fn(unsigned id) {
    void *f=id==GA_189A40?reinterpret_cast<void *>(&asked_height):id==GA_14DAE0?reinterpret_cast<void *>(&asked_application):id==GA_3FF3C0?reinterpret_cast<void *>(&asked_field):
        id==GA_BAAF50?reinterpret_cast<void *>(&asked_point):nullptr;
    check(f!=nullptr,"a function of the original the test knows",id);return reinterpret_cast<F>(f);
}
namespace fail_note {static unsigned notes;static void add(const char *,const char *,...) {++notes;}}
#include "../src/native_duel_stage.inl"
using namespace duel_ground;
static Obj __fastcall asked_field(Obj root,Obj app) {check(root==image && app==reinterpret_cast<Obj>(&asked_ground),"3FF3C0 as 37C7F0 calls it");return no_field?nullptr:field_object;}
static float __fastcall asked_point(Obj f,float x,float z) {
    check(f==field_object,"BAAF50 on the ground's object");++asked_ground;const int h=duel_stage::cell_at(x,z);return h<0?700.0f:steep[h];
}
static unsigned most_asked;   // points of the ground in one frame
static void settle(const sedit::World &w) {   // the frames until the place is chosen
    for(unsigned i=0;i<400;++i) {const unsigned before=asked_ground;choose(w);most_asked=(std::max)(most_asked,asked_ground-before);if(!busy())return;}
    check(false,"the search ends");
}
static void again(const sedit::World &w) {dirty=true;settle(w);}
static unsigned hooks,refuse=~0u;static std::vector<std::pair<uint32_t,std::vector<uint8_t>>> taken;static std::vector<int> state;
static int bytes(const char *owner,uint32_t rva,const uint8_t *expect,const uint8_t *patch,uint32_t len,uint32_t flags) {
    check(!strcmp(owner,"scenario_editor_duel_ground") && flags==LAYOUT_ALL_OR_NONE,"one owner, all or none",rva);
    if(hooks==refuse || memcmp(image+rva,expect,len))return 0;
    memcpy(image+rva,patch,len);++hooks;taken.push_back({rva,std::vector<uint8_t>(expect,expect+len)});state.push_back(LAYOUT_STATE_INSTALLED);return static_cast<int>(taken.size());
}
static int state_of(int h) {return h>0 && h<=static_cast<int>(state.size())?state[static_cast<size_t>(h)-1]:-1;}
static int take_out(int h) {const auto &t=taken[static_cast<size_t>(h)-1];memcpy(image+t.first,t.second.data(),t.second.size());state[static_cast<size_t>(h)-1]=LAYOUT_STATE_REMOVED;--hooks;return LAYOUT_UNHOOK_REMOVED;}
static const float *read_by(const Site &s) {   // the number the instruction loads now
    const Obj from=image+GA(s.id)+s.at;int rel;memcpy(&rel,from+s.len-4,4);return reinterpret_cast<const float *>(from+s.len+rel);
}
static unsigned width(const Site &s) {return s.len==7?4u:1u;}
static std::vector<uint8_t> cells(sedit::HexCount*0x40),root(0x80000);
static sedit::World world() {return sedit::World{root.data(),nullptr};}
static void ground(unsigned t) {for(unsigned h=0;h<sedit::HexCount;++h) {cells[h*0x40+sedit::off::HexTerrain]=static_cast<uint8_t>(t);*reinterpret_cast<Obj *>(root.data()+sedit::off::HexTable+h*8)=cells.data()+h*0x40;}}
static void disc(int c,int r,int size,unsigned t) {for(int h=0;h<48400;++h)if(duel_stage::distance(h%220,h/220,c,r)<=size)cells[h*0x40+sedit::off::HexTerrain]=static_cast<uint8_t>(t);}
int main(int argc,char **argv) {
    if(argc<2 || !(image=map_exe(argv[1]))) {printf("cannot map the EXE\n");return 1;}
    DWORD old=0;VirtualProtect(image+0x1000,0x1341000,PAGE_EXECUTE_READWRITE,&old);
    *reinterpret_cast<Obj *>(image+GA(GA_27D4258))=image;application[0x42]=reinterpret_cast<Obj>(&asked_ground);
    San14LayoutApiV1 api{};api.size=sizeof(api);api.hook_bytes=&bytes;api.hook_state=&state_of;api.unhook=&take_out;layout=&api;
    // the ten constants of the EXE, and nothing else reads them
    std::set<unsigned> constants;std::vector<std::vector<float>> before;std::vector<std::vector<uint8_t>> code;
    for(const Site &s:sites) {
        const float *v=read_by(s);constants.insert(static_cast<unsigned>(reinterpret_cast<Obj>(const_cast<float *>(v))-image));
        before.emplace_back(v,v+width(s));code.emplace_back(image+GA(s.id)+s.at,image+GA(s.id)+s.at+s.len);
        const float *mine=reinterpret_cast<const float *>(reinterpret_cast<const uint8_t *>(&original)+cell_at[s.cell]);
        check(!memcmp(v,mine,width(s)*4),"our copy of the original's number",s.at);
        check(width(s)==1 || cell_at[s.cell]%16==0,"movaps reads an aligned cell",s.at);
    }
    check(constants.size()==10,"ten constants",static_cast<unsigned>(constants.size()));
    unsigned readers=0;for(unsigned at=0x1000;at<0x1342000;++at) {int rel;memcpy(&rel,image+at,4);if(constants.count(at+4+static_cast<unsigned>(rel)))++readers;}
    check(readers==kSites,"no other instruction reads one of them",readers);
    // a changed place: nothing is written
    image[GA(sites[5].id)+sites[5].at]^=1;install();image[GA(sites[5].id)+sites[5].at]^=1;
    check(!points && !hooks && lines.back().rfind("scenario_editor_duel_ground_refused",0)==0,"one changed place keeps the original");
    // audit1226-7: the manager takes the sixth place not in: the five before it go back, and nothing moves
    refuse=5;install();refuse=~0u;
    check(points && !hooks && fail_note::notes==1,"one place not taken in: the others go back",hooks);
    for(unsigned i=0;i<kSites;++i)check(!memcmp(image+GA(sites[i].id)+sites[i].at,code[i].data(),code[i].size()),"the original's instruction",sites[i].at);
    ground(14);disc(101,80,14,1);again(world());check(cell==duel_stage::Home && !dirty && points->x==original.x,"and the place stays the original's");
    points=nullptr;fail_note::notes=0;memset(handles,0,sizeof(handles));
    install();check(points && hooks==kSites && !fail_note::notes,"all the places",hooks);
    auto all=[&](float dx,float dz,const char *what) {
        for(unsigned i=0;i<kSites;++i) {
            const Site &s=sites[i];const float *v=read_by(s);const bool x=s.cell==X || s.cell==XB;
            if(width(s)==1)check(v[0]==before[i][0]+(x?dx:dz),what,s.at);
            else check(v[0]==before[i][0]+dx && v[1]==0 && v[2]==before[i][2]+dz && v[3]==before[i][3],what,s.at);
            check(!memcmp(image+GA(s.id)+s.at,code[i].data(),s.len-4u),"the instruction stays, only its distance changes",s.at);
        }
    };
    all(0,0,"no edited map: the original's place");
    // the original's own code: 37C9D0 puts a rider at the start of the ride
    alignas(16) static uint8_t rider[0x1C0];auto start=reinterpret_cast<void(__fastcall *)(Obj)>(image+GA(GA_37C9D0));float home[2][4];
    for(unsigned side=0;side<2;++side) {memset(rider,0,sizeof(rider));rider[0xA0]=static_cast<uint8_t>(side);start(rider);memcpy(home[side],rider+0xC0,16);}
    check(home[0][2]==41265 && home[1][2]==41265 && home[0][0]!=home[1][0],"the riders of the original");
    // the original's kind of place (sand all around): stays
    ground(3);again(world());check(cell==duel_stage::Home && !dirty,"sand: the original's place");all(0,0,"sand");
    // a report's map: the sea there, one plain elsewhere
    ground(14);disc(101,83,15,1);again(world());
    check(duel_stage::distance(cell%220,cell/220,101,80)<=6 && cell!=duel_stage::Home,"sea: the plain",cell);
    const float dx=duel_stage::shift_x(cell),dz=duel_stage::shift_z(cell);all(dx,dz,"sea");
    for(unsigned side=0;side<2;++side) {memset(rider,0,sizeof(rider));rider[0xA0]=static_cast<uint8_t>(side);start(rider);float v[4];memcpy(v,rider+0xC0,16);
        check(v[0]==home[side][0]+dx && v[2]==home[side][2]+dz && v[3]==home[side][3],"the original's code puts the riders there",side);}
    // the place lies on its cell, odd and even columns alike (terrain_render::center)
    for(unsigned c:{100u,101u})for(unsigned r:{60u,61u}) {
        const double x=37594.0+c*702.0,z=13335.3+r*810.5997779422346+(c%2==0?405.2998889711173:0);const unsigned h=r*220+c;
        check(fabs(48632+duel_stage::shift_x(h)-x)<250 && fabs(41265+duel_stage::shift_z(h)-z)<60,"the cell's own ground",h);
        check(fabs(46265+duel_stage::shift_z(h)-(z+6*810.5997779422346))<150,"the far point six rows on",h);
    }
    // no field at all: the original's place; and the next game is an ordinary one
    ground(14);again(world());check(cell==duel_stage::Home,"only sea: the original's place");all(0,0,"only sea");
    // audit1226-8: no field, but some land: the least bad of it, for both ends of the ride
    const auto on=[&](unsigned h,int c,int r,int size){return duel_stage::distance(static_cast<int>(h%220),static_cast<int>(h/220),c,r)<=size && duel_stage::distance(static_cast<int>(h%220),static_cast<int>(h/220)+6,c,r)<=size;};
    for(const unsigned t:{8u,9u,10u,16u}) {   // hills, high ground, mountains, a town as wide as an island
        ground(14);disc(150,60,7,t);const ULONGLONG from=GetTickCount64();again(world());const ULONGLONG took=GetTickCount64()-from;
        check(on(cell,150,60,7) && lines[lines.size()-2]=="scenario_editor_duel_ground "+std::to_string(cell)+" "+std::to_string(duel_stage::Bad),"no field: on the island, not in the sea",cell);
        all(duel_stage::shift_x(cell),duel_stage::shift_z(cell),"no field");check(took<400,"chosen quickly",static_cast<unsigned>(took));
    }
    ground(10);disc(60,150,9,8);again(world());check(on(cell,60,150,9),"no field: the low hills before the mountains",cell);
    // the place moves only when every instruction follows, and never while a duel is on
    ground(14);disc(101,80,14,1);const unsigned was=cell;
    state[state.size()-kSites+5]=LAYOUT_STATE_PENDING;dirty=true;choose(world());check(cell==was && dirty,"not all written yet: later");
    state[state.size()-kSites+5]=LAYOUT_STATE_INSTALLED;static uint8_t manager[0x20];*reinterpret_cast<Obj *>(image+GA(GA_2786780))=manager;manager[0x10]=1;
    choose(world());check(cell==was && dirty,"a duel is on: later");manager[0x10]=0;
    choose(world());check(cell==was && !dirty && busy(),"after it: the search begins, the old place holds");
    manager[0x10]=1;for(unsigned i=0;i<100;++i)choose(world());check(cell==was && busy(),"a duel in the middle of the search: it waits");manager[0x10]=0;
    settle(world());check(cell!=was && !dirty && duel_stage::distance(cell%220,cell/220,101,80)<=9,"and then the plain",cell);
    // the ground changes in the middle of the search: it begins again on the new one
    dirty=true;for(unsigned i=0;i<5;++i)choose(world());check(busy(),"searching");ground(14);disc(150,150,14,1);dirty=true;settle(world());
    check(duel_stage::distance(cell%220,cell/220,150,147)<=9,"a new ground in the middle of the search",cell);ground(14);disc(101,80,14,1);again(world());
    // the ground there changes while the game runs
    const unsigned plain=cell;looked=0;watch(world());check(!dirty,"nothing changed");
    disc(20,200,3,10);looked=0;watch(world());check(!dirty,"far away: nothing");
    disc(static_cast<int>(plain%220),static_cast<int>(plain/220),0,14);watch(world());check(!dirty,"looked at once a second");
    looked=0;watch(world());check(dirty,"water under the riders: seen");settle(world());check(cell!=plain,"and the place moves");
    state[state.size()-kSites+9]=LAYOUT_STATE_BYPASSED;again(world());check(cell==duel_stage::Home && !dirty && fail_note::notes==1,"one instruction does not follow any more: the original's place for all");all(0,0,"original again");
    state[state.size()-kSites+9]=LAYOUT_STATE_INSTALLED;
    ground(10);disc(150,60,14,1);again(world());check(cell!=duel_stage::Home,"mountains");ground(3);again(world());all(0,0,"an ordinary game after it");
    // the cost: a flat open ground beats one by the sea, a hill or water in the middle is none
    ground(1);const auto at=[&](unsigned h){return static_cast<unsigned>(cells[h*0x40+sedit::off::HexTerrain]);};const unsigned mid=100*220+100;
    check(duel_stage::place_cost(mid,at)==0,"a plain costs nothing");
    for(unsigned t:{9u,10u,12u,13u,14u,19u,20u,21u,22u,23u,24u}) {cells[mid*0x40+sedit::off::HexTerrain]=static_cast<uint8_t>(t);check(duel_stage::place_cost(mid,at)==duel_stage::Bad,"no duel on it",t);}
    ground(1);disc(100,115,6,10);const int hill=duel_stage::place_cost(mid,at);disc(100,115,6,14);check(hill>duel_stage::place_cost(mid,at) && hill<duel_stage::Bad,"a mountain near is worse than the sea");
    check(duel_stage::place_cost(5*220+5,at)==duel_stage::Bad && duel_stage::place_cost(204*220+100,at)==duel_stage::Bad,"not at the edge of the map");
    // the heights: of two plains the even one, and the original's own place moves only when it is really steep
    ground(14);disc(60,60,14,1);disc(150,150,14,1);for(int h=0;h<48400;++h)steep[h]=duel_stage::distance(h%220,h/220,60,60)<30?600.0f+(h/220)*150.0f:700.0f;
    again(world());check(duel_stage::distance(cell%220,cell/220,150,147)<=6,"the even plain, though it is farther",cell);
    ground(3);for(int h=0;h<48400;++h)steep[h]=700.0f+(h/220)*28.0f;again(world());check(cell==duel_stage::Home,"the original's own slope is no reason to move");
    memset(steep,0,sizeof(steep));again(world());check(cell==duel_stage::Home,"no heights known");
    // gamecheck1227-4, the map of Europe: a plain as good as any, and a mountain 13 columns east of it, where the first charge is filmed from.
    // The old choice looked at nine cells around the place and took it (the nearer of the two plains).
    ground(14);disc(60,60,12,1);disc(150,150,24,1);for(float &v:steep)v=700.0f;again(world());const unsigned near_one=cell;
    check(duel_stage::distance(near_one%220,near_one/220,60,57)<=5,"two plains and nothing in the way: the nearer one",near_one);
    const auto wall=[&](int column,int row,float high) {for(int y=row-9;y<=row+9;++y)for(int x=column;x<column+3;++x)if(x<220 && y>=0 && y<220) {cells[(y*220+x)*0x40+sedit::off::HexTerrain]=10;steep[y*220+x]=high;}};
    const int row=static_cast<int>(near_one/220)+6;wall(static_cast<int>(near_one%220)+13,row,1900.0f);
    looked=0;watch(world());check(dirty,"a mountain raised outside the nine cells, in the camera's way: seen");settle(world());
    check(cell!=near_one && duel_stage::distance(cell%220,cell/220,150,147)<=20,"a mountain before the first camera: the open plain, though it is farther",cell);
    {   // no line of the original's cameras is cut at the new place; at the old one some are
        const auto land_of=[&](unsigned h){return static_cast<unsigned>(cells[h*0x40+sedit::off::HexTerrain]);};const auto drawn=[&](double x,double z) {const int h=duel_stage::cell_at(x,z);return h<0?700.0:static_cast<double>(steep[h]);};
        check(duel_stage::view_cost(cell,land_of,drawn)==0,"every scene open",cell);check(duel_stage::view_cost(near_one,land_of,drawn)>=200,"the old place: the charge hidden");
        check(duel_stage::place_cost(near_one,land_of)==0,"though its own ground is as good as any");
        // the loser on the ground is filmed from 33 above it: a knee-high rise before the lens hides him
        const unsigned mid2=150u*220+150;for(float &v:steep)v=700.0f;check(duel_stage::view_cost(mid2,land_of,drawn)==0,"even ground: open");
        steep[mid2-220]=760.0f;check(duel_stage::view_cost(mid2,land_of,drawn)>=40,"a rise of 60 a row north: the result hidden");steep[mid2-220]=700.0f;
        // trees stand on the wood's cells
        for(int x=2;x<=5;++x)for(int y=5;y<=7;++y)cells[(mid2+y*220+x)*0x40+sedit::off::HexTerrain]=5;
        check(duel_stage::view_cost(mid2,land_of,drawn)>=40,"a wood in the camera's way");
    }
    check(most_asked<6000,"a frame asks a bounded part of the ground",most_asked);
    // the ground cannot be asked yet: the old way of choosing, and once more when it can
    ground(14);disc(60,60,12,1);disc(150,150,24,1);for(float &v:steep)v=700.0f;wall(static_cast<int>(near_one%220)+13,row,1900.0f);no_field=true;again(world());
    check(blind && duel_stage::distance(cell%220,cell/220,60,57)<=5,"no ground to ask: by the terrain alone",cell);looked=0;watch(world());check(!dirty,"still none");
    no_field=false;looked=0;watch(world());check(dirty,"the ground is there now");settle(world());check(!blind && duel_stage::distance(cell%220,cell/220,150,147)<=20,"and the open plain",cell);
    memset(steep,0,sizeof(steep));ground(3);again(world());all(0,0,"an ordinary game at the end");
    printf("{\"fixture\":\"duel_ground\",\"checks\":%u,\"fails\":%u}\n",checks,failed);return failed?1:0;
}
