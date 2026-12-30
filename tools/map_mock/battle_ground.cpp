// map1223-61: the ground of a battle map. Reads the sheet of battle_sheet.js, works out the heights from the original ground (map_sheet.h) with the
// mod's own terrain renderer, adds them to the scenario file as packed terraincell / terraincorner lines, and writes the drawn textures for a picture.
//   battle_ground <ctrl.bin> <height.bin> <base.bin> <map.sheet> <scenario.s14scn> <picture prefix or ->
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define COST_SCOPE(name) do {} while(0)
#define COST_ORIG(name) do {} while(0)
#define COST_EXTRA(name) do {} while(0)
#include <windows.h>
#include <d3d11.h>
#include <sstream>
#include <cstdio>
#include <cstring>
#include <vector>
#include <process.h>
#include <string>
static bool enabled=true;
static struct {bool convenience=true,terrain_edit=true;unsigned terrain_diag_mode=0;bool season_map=false,season_tiles=false,season_rain=false,season_cloud=false;unsigned season_probe=0;} mod_features;
using Obj=unsigned char *;
static Obj world(){return nullptr;}
static Obj pointer(Obj p,unsigned off){return *reinterpret_cast<Obj *>(p+off);}
static unsigned ground_checks;
static void require(bool ok,const char *label){++ground_checks;if(!ok){fprintf(stderr,"FAIL %s (%u)\n",label,ground_checks);ExitProcess(1);}}
#ifndef NO_RUNTIME_LOG
static void log_event(const char *,unsigned,unsigned,unsigned=0){}
#endif
static volatile LONG diagnostic_logging=0;
#include "../../src/native_terrain_render.inl"
#include "map_sheet.h"
#include "../../src/scenario_editor_model.h"
#include "../../src/scenario_duel_stage.h"
using namespace terrain_render;
static ID3D11Device *device;
static ID3D11DeviceContext *context;
static double now_ms() {LARGE_INTEGER t,f;QueryPerformanceCounter(&t);QueryPerformanceFrequency(&f);return t.QuadPart*1000.0/f.QuadPart;}
static D3D11_TEXTURE2D_DESC description(unsigned size,DXGI_FORMAT format,bool work) {
    D3D11_TEXTURE2D_DESC d={};d.Width=d.Height=size;d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;d.Format=format;
    d.Usage=work?D3D11_USAGE_DEFAULT:D3D11_USAGE_IMMUTABLE;d.BindFlags=D3D11_BIND_SHADER_RESOURCE|(work?D3D11_BIND_RENDER_TARGET|D3D11_BIND_UNORDERED_ACCESS:0);return d;
}
static ID3D11Texture2D *make(const D3D11_TEXTURE2D_DESC &d,const void *source,unsigned pitch) {
    ID3D11Texture2D *t=nullptr;D3D11_SUBRESOURCE_DATA initial={source,pitch,0};
    require(SUCCEEDED(device->CreateTexture2D(&d,source?&initial:nullptr,&t)),"texture");return t;
}
using Words=std::vector<unsigned>;
static Words read(ID3D11Texture2D *t) {
    D3D11_TEXTURE2D_DESC d={};t->GetDesc(&d);const unsigned size=d.Width;
    d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    auto staging=make(d,nullptr,0);context->CopyResource(staging,t);
    D3D11_MAPPED_SUBRESOURCE map={};require(SUCCEEDED(context->Map(staging,0,D3D11_MAP_READ,0,&map)),"readback");
    Words out(static_cast<size_t>(size)*size);
    for(unsigned z=0;z<size;++z)memcpy(out.data()+static_cast<size_t>(z)*size,static_cast<unsigned char *>(map.pData)+static_cast<size_t>(z)*map.RowPitch,size*4);
    context->Unmap(staging,0);staging->Release();return out;
}
static ID3D11Texture2D *asset[3],*work[3];   // ground pattern, height, river depth
static Words source[3],planted[3];
static uint8_t base[HexCount];
static const char *const names[6]={"ground pattern","height","river depth","ground pattern work","height work","river depth work"};
struct Picture {Words t[6];};
static Picture picture() {Picture p;for(unsigned i=0;i<3;++i) {p.t[i]=read(asset[i]);p.t[3+i]=read(work[i]);}return p;}
static void plant() {for(unsigned i=0;i<3;++i)context->UpdateSubresource(work[i],0,nullptr,planted[i].data(),(i==2?MaskSize:CtrlSize)*4,0);}
static std::vector<unsigned char> file(const char *p) {FILE *f=nullptr;fopen_s(&f,p,"rb");require(f!=nullptr,p);fseek(f,0,SEEK_END);std::vector<unsigned char> b(static_cast<size_t>(ftell(f)));fseek(f,0,SEEK_SET);require(fread(b.data(),1,b.size(),f)==b.size(),"read");fclose(f);return b;}
int main(int argc,char **argv) {
    require(argc==7 || argc==8,"ctrl height base sheet scenario picture [atlas page]");
    require(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context)),"WARP");on_device(device);
    const auto c=file(argv[1]),g=file(argv[2]),t=file(argv[3]),sh=file(argv[4]);memcpy(base,t.data(),HexCount);
    source[0].resize(static_cast<size_t>(CtrlSize)*CtrlSize);source[1]=source[0];source[2].resize(static_cast<size_t>(MaskSize)*MaskSize);
    memcpy(source[0].data(),c.data(),source[0].size()*4);memcpy(source[1].data(),g.data(),source[1].size()*4);
    for(unsigned z=0;z<MaskSize;++z)for(unsigned x=0;x<MaskSize;++x)source[2][static_cast<size_t>(z)*MaskSize+x]=source[1][static_cast<size_t>(z+1)*CtrlSize+x+1];
    const DXGI_FORMAT f[3]={DXGI_FORMAT_B8G8R8A8_TYPELESS,DXGI_FORMAT_R32_TYPELESS,DXGI_FORMAT_R32_TYPELESS},wf[3]={DXGI_FORMAT_R8G8B8A8_TYPELESS,DXGI_FORMAT_R32_TYPELESS,DXGI_FORMAT_R32_TYPELESS};
    for(unsigned i=0;i<3;++i) {const unsigned size=i==2?MaskSize:CtrlSize;asset[i]=make(description(size,f[i],false),source[i].data(),size*4);}
    for(unsigned i=0;i<3;++i)work[i]=make(description(i==2?MaskSize:CtrlSize,wf[i],true),nullptr,0);
    planted[0]=source[0];for(auto &v:planted[0])v=to_rgba(v);planted[1]=source[1];planted[2]=source[2];plant();
    std::vector<map_sheet::Cell> cells(HexCount);for(unsigned h=0;h<HexCount;++h) {const unsigned char *p=sh.data()+h*9;auto w=[&](unsigned o) {return static_cast<uint16_t>(p[o]|p[o+1]<<8);};cells[h]={p[0],w(1),w(3),w(5),w(7)};}
    if(argc==8) {   // the small map: the UI atlas page (4 MB BC3)
        const auto a=file(argv[7]);make(description(2048,DXGI_FORMAT_BC3_UNORM,false),a.data(),8192);require(small_map::texture!=nullptr,"the small map's page");
    }
    terrain_shape::Original o;o.centre.resize(HexCount);o.corner.assign(terrain_shape::Corners,0.0f);require(original_handles(o.centre.data(),o.corner.data()),"original handles");o.terrain.assign(base,base+HexCount);
    double a=now_ms();const auto ground=map_sheet::ground(o,cells);printf("heights %.0f ms\n",now_ms()-a);require(map_sheet::drowned(ground,cells)==0,"no land corner under the water");
    before_world_change();bool install=false;take_ui_work(install);set_base_terrain(base);a=now_ms();begin_batch();
    for(unsigned i=0;i<terrain_shape::Corners;++i)if(ground.corner[i]!=0xFFFF)set_corner(i,ground.corner[i]);
    for(unsigned h=0;h<HexCount;++h) {set_shape(h,ground.word[h],0,map_sheet::soil(cells[h].terrain));mark(h,cells[h].terrain,base[h]);}
    printf("marks %.0f ms\n",now_ms()-a);a=now_ms();end_batch();printf("cpu %.0f ms\n",now_ms()-a);a=now_ms();unsigned frames=0;while(needs_present()) {on_present(context);require(++frames<200000,"the queue ends");}printf("draw %.0f ms %u frames\n",now_ms()-a,frames);
    const Picture p=picture();
    {   // imjin1226-50, gamecheck1227-4: where the game will hold the duels of this map (native_duel_stage.inl), on the ground as it is drawn: even, and
        // nothing between the original's camera and the riders
        const auto drawn=[&](double x,double z) {   // A0BBE0: a point every 100 units, between them in a straight line
            x=(std::min)((std::max)(x/100,0.0),CtrlSize-1.001);z=(std::min)((std::max)(z/100,0.0),CtrlSize-1.001);const size_t i=static_cast<size_t>(x),j=static_cast<size_t>(z);const double u=x-i,v=z-j;
            const auto h=[&](size_t a,size_t b){float f;memcpy(&f,&p.t[4][b*CtrlSize+a],4);return static_cast<double>(f);};return (h(i,j)*(1-u)+h(i+1,j)*u)*(1-v)+(h(i,j+1)*(1-u)+h(i+1,j+1)*u)*v;};
        const auto land=[&](unsigned h){return static_cast<unsigned>(cells[h].terrain);};const auto tall=[&](unsigned h){return static_cast<float>((ground.word[h]>>16)&0x1FFFu);};
        const auto spot=duel_stage::choose(land,tall,drawn);float low=1e9f,high=0;
        for(const auto &x:duel_stage::around(spot.cell%220))if(x.d<=1) {const float v=tall(spot.cell+x.dy*220+x.dx);low=(std::min)(low,v);high=(std::max)(high,v);}
        float first=1e9f,last=0;for(const auto &x:duel_stage::around(0))if(x.d<=1) {const float v=o.centre[duel_stage::Home+x.dy*220+x.dx];first=(std::min)(first,v);last=(std::max)(last,v);}
        printf("일기토 자리 [%u,%u] 값 %d (가림 %d) 높이 %.0f~%.0f (원작 자리 %.0f~%.0f)\n",spot.cell%220,spot.cell/220,spot.cost,spot.view,low,high,first,last);
        fflush(stdout);require(spot.cost<=duel_stage::Poor && low>=460.0f && high-low<=700.0f,"일기토를 열 벌판이 있어야 함(그 둘레 9칸이 평지이고 물·산에서 떨어졌으며, 동쪽 17칸까지 카메라를 막는 산이 없는 곳)");
        require(spot.view<100,"일기토 카메라가 무장을 볼 수 있어야 함(벌판 동쪽 17칸, 폭 9칸에 산이 없는 곳이 하나 있어야 함)");
    }
    {   // the scenario file: without older ground lines, then the cells and the corners, each kind one run
        const auto old=file(argv[5]);sedit::Scenario s;unsigned lost=0;const bool read=sedit::parse_scenario(std::string(old.begin(),old.end()),s,&lost);
        if(lost) {   // which lines the game would not read
            std::istringstream lines(std::string(old.begin(),old.end()));std::string line;std::getline(lines,line);
            while(std::getline(lines,line)) {sedit::Scenario one;unsigned bad=0;sedit::parse_scenario(std::string(sedit::ScenarioHeader)+"\nbase 4\n"+line+"\n",one,&bad);if(bad)fprintf(stderr,"읽지 못한 줄: %s\n",line.substr(0,200).c_str());}
        }
        require(read && !lost,"scenario");
        auto &ops=s.edits.ops;ops.erase(std::remove_if(ops.begin(),ops.end(),[](const sedit::Op &x){return sedit::ground_shape_op(x.kind);}),ops.end());
        for(unsigned h=0;h<HexCount;++h)ops.push_back({sedit::OpKind::TerrainCell,h,0,ground.word[h]});
        for(unsigned i=0;i<terrain_shape::Corners;++i)if(ground.corner[i]!=0xFFFF)ops.push_back({sedit::OpKind::TerrainCorner,i,0,ground.corner[i]});
        unsigned paths=0;for(unsigned h=0;h<HexCount;++h)if(const uint32_t soil=map_sheet::soil(cells[h].terrain)) {ops.push_back({sedit::OpKind::TerrainPaint,h,0,soil});++paths;}   // mapfix1230: the picture above has it, the file needs it too
        for(const auto &x:ops)require(sedit::op_valid(x),"a valid op");
        const std::string text=sedit::serialize_scenario(s);sedit::Scenario back;a=now_ms();require(sedit::parse_scenario(text,back,&lost) && !lost && back.edits.ops.size()==ops.size(),"read back");
        {unsigned soils=0,trails=0;for(const auto &x:back.edits.ops)soils+=x.kind==sedit::OpKind::TerrainPaint;for(const auto &x:cells)trails+=x.terrain==11;require(soils==trails && paths==trails,"every mountain path has its floor in the file");printf("산길 바닥 %u칸\n",soils);}
        printf("scenario %zu ops, %zu bytes, read %.0f ms\n",ops.size(),text.size(),now_ms()-a);
        FILE *q=nullptr;fopen_s(&q,argv[5],"wb");require(q!=nullptr,"write");fwrite(text.data(),1,text.size(),q);fclose(q);
    }
    if(!strcmp(argv[6],"-"))return 0;
    if(argc==8) {std::vector<unsigned char> b(small_map::Bytes);printf("small map %u, blocks %u\n",small_map_call(b.data(),small_map::Bytes,0),small_map::own_blocks);
        FILE *q=nullptr;fopen_s(&q,(std::string(argv[6])+"_small.bin").c_str(),"wb");require(q!=nullptr,"small");fwrite(b.data(),1,b.size(),q);fclose(q);}
    const char *n[3]={"ctrl","height","mask"};for(unsigned i=0;i<3;++i) {const std::string name=std::string(argv[6])+"_"+n[i]+".bin";FILE *q=nullptr;fopen_s(&q,name.c_str(),"wb");fwrite(p.t[i].data(),4,p.t[i].size(),q);fclose(q);}
    return 0;
}
