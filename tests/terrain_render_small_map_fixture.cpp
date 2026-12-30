// map1223-62: the small map's picture (native_small_map.inl) on a real D3D11 device: the page of the UI atlas is taken by its bytes, only the blocks
// over changed ground are drawn, the shipped bytes come back without edits, and a save's own picture can stand in for this world's.
#define WIN32_LEAN_AND_MEAN
#define COST_SCOPE(name) do {} while(0)
#define COST_ORIG(name) do {} while(0)
#define COST_EXTRA(name) do {} while(0)
#include <windows.h>
#include <d3d11.h>
#include <cstdio>
#include <cstring>
#include <vector>
static bool enabled=true;
static struct {bool convenience=true,terrain_edit=true;unsigned terrain_diag_mode=0;bool season_map=false,season_tiles=false,season_rain=false,season_cloud=false;unsigned season_probe=0;} mod_features;
// 2026-11-16: native_terrain_render.inl carries the season bake/probe (local110+); they read the world only when a season switch is on.
using Obj=unsigned char *;
static Obj world(){return nullptr;}
static Obj pointer(Obj p,unsigned off){return *reinterpret_cast<Obj *>(p+off);}
static unsigned checks;
static void require(bool ok,const char *label){++checks;if(!ok){fprintf(stderr,"FAIL %s (%u)\n",label,checks);ExitProcess(1);}}
#ifndef NO_RUNTIME_LOG
struct Event {const char *name;unsigned a,b,c;};
static std::vector<Event> events;
static void log_event(const char *name,unsigned a,unsigned b,unsigned c=0){events.push_back({name,a,b,c});}
#endif
#include <string>
static volatile LONG diagnostic_logging=0;   // native_core.inl's [diagnostics] switch (3f3e1f58 texture-create watch): off, no samples
#include "../src/native_terrain_render.inl"
using namespace terrain_render;
static ID3D11Device *device;
static ID3D11DeviceContext *context;
using Bytes=std::vector<unsigned char>;
static constexpr unsigned Page=small_map::Pitch*(small_map::Atlas/4);
static Bytes read(ID3D11Texture2D *t) {
    D3D11_TEXTURE2D_DESC d={};t->GetDesc(&d);d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D *staging=nullptr;require(SUCCEEDED(device->CreateTexture2D(&d,nullptr,&staging)),"staging texture");context->CopyResource(staging,t);
    D3D11_MAPPED_SUBRESOURCE map={};require(SUCCEEDED(context->Map(staging,0,D3D11_MAP_READ,0,&map)),"readback");Bytes out(Page);
    for(unsigned z=0;z<small_map::Atlas/4;++z)memcpy(out.data()+static_cast<size_t>(z)*small_map::Pitch,static_cast<unsigned char *>(map.pData)+static_cast<size_t>(z)*map.RowPitch,small_map::Pitch);
    context->Unmap(staging,0);staging->Release();return out;
}
static Bytes region(const Bytes &page) {
    Bytes out(small_map::Bytes);
    for(unsigned z=0;z<small_map::Down;++z)memcpy(out.data()+static_cast<size_t>(z)*small_map::RowBytes,page.data()+static_cast<size_t>(z)*small_map::Pitch+small_map::Left/4*16,small_map::RowBytes);
    return out;
}
static Bytes with(Bytes page,const Bytes &part) {
    for(unsigned z=0;z<small_map::Down;++z)memcpy(page.data()+static_cast<size_t>(z)*small_map::Pitch+small_map::Left/4*16,part.data()+static_cast<size_t>(z)*small_map::RowBytes,small_map::RowBytes);
    return page;
}
static small_map::Colour pixel(const Bytes &part,unsigned hex) {   // the picture's colour over a cell's centre
    const Center c=center(hex),a=center(0),b=center(HexCount-1);
    const unsigned x=static_cast<unsigned>(5+(221-5)*(c.x-a.x)/(b.x-a.x)),z=static_cast<unsigned>(3+(252-3)*(c.z-a.z)/(b.z-a.z));
    const unsigned char *k=part.data()+static_cast<size_t>(z/4)*small_map::RowBytes+static_cast<size_t>(x/4)*16;small_map::Colour s[4];small_map::steps(k+8,s);
    unsigned bits;memcpy(&bits,k+12,4);return s[(bits>>(2*((z&3)*4+(x&3))))&3u];
}
static void present() {unsigned n=0;while(needs_present() && n<4000){on_present(context);++n;}require(n<4000,"the queue empties");}
int main() {
    require(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context)),"WARP device");on_device(device);
    auto make=[&](unsigned size,DXGI_FORMAT f,const void *p,unsigned pitch) {
        D3D11_TEXTURE2D_DESC d={};d.Width=d.Height=size;d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;d.Format=f;d.Usage=D3D11_USAGE_IMMUTABLE;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        ID3D11Texture2D *t=nullptr;D3D11_SUBRESOURCE_DATA i={p,pitch,0};require(SUCCEEDED(device->CreateTexture2D(&d,&i,&t)),"CreateTexture2D");return t;};
    Bytes page(Page);for(size_t i=0;i<page.size();++i)page[i]=static_cast<unsigned char>((i*37)^(i>>9));
    auto other=make(small_map::Atlas,DXGI_FORMAT_BC3_UNORM,page.data(),small_map::Pitch);require(!small_map::texture && read(other)==page,"a page with another picture there is not taken");other->Release();
    const Bytes shipped=region(page);small_map::known=small_map::stamp(shipped);
    auto t=make(small_map::Atlas,DXGI_FORMAT_BC3_UNORM,page.data(),small_map::Pitch);D3D11_TEXTURE2D_DESC got={};t->GetDesc(&got);
    require(small_map::texture==t && got.Usage==D3D11_USAGE_DEFAULT && read(t)==page,"the page is taken with its bytes as they were");
    static uint8_t ground[HexCount];memset(ground,1,sizeof(ground));Bytes part(small_map::Bytes),same;
    require(!needs_present() && !small_map_call(part.data(),small_map::Bytes,0),"nothing is drawn before the heights are known");
    std::vector<unsigned> ctrl(static_cast<size_t>(CtrlSize)*CtrlSize,0xff00ff00u);std::vector<float> high(ctrl.size(),800.0f);
    auto c=make(CtrlSize,DXGI_FORMAT_B8G8R8A8_TYPELESS,ctrl.data(),CtrlPitch);auto h=make(CtrlSize,DXGI_FORMAT_R32_TYPELESS,high.data(),CtrlPitch);
    bool install=false;take_ui_work(install);set_base_terrain(ground);present();
    require(read(t)==page && !small_map_call(part.data(),small_map::Bytes,0),"no edit: every byte stays");
    // ice and a flood are the season's, not the map's: no change, also when the picture is worked out again
    for(unsigned k=30;k<40;++k)mark(40*220+k,25,14,false);for(unsigned k=60;k<70;++k)mark(40*220+k,14,1,false);
    small_map::due=true;shade_due_locked();present();
    require(read(t)==page && !small_map_call(part.data(),small_map::Bytes,0),"ice and floods leave the shipped map");
    for(unsigned k=30;k<40;++k)mark(40*220+k,14,14,false);for(unsigned k=60;k<70;++k)mark(40*220+k,1,1,false);present();
    // a lake in the middle: only its surroundings, and the rest of the page never
    begin_batch();for(unsigned r=100;r<112;++r)for(unsigned k=100;k<112;++k)mark(r*220+k,14,1);end_batch();present();
    const Bytes lake=read(t),drawn=region(lake);require(with(page,drawn)==lake && drawn!=shipped,"only the small map's part of the page is written");
    size_t blocks=0;bool alpha=true;for(size_t i=0;i<drawn.size();i+=16) {blocks+=memcmp(&drawn[i],&shipped[i],16)!=0;alpha=alpha && !memcmp(&drawn[i],&shipped[i],8);}
    printf("lake: %zu blocks of %u\n",blocks,small_map::Bytes/16);require(blocks>=9 && blocks<=49 && alpha,"a 12x12 lake touches only the blocks near it, never their opacity");
    const auto w=pixel(drawn,106*220+106);require(w.b>w.r+8 && w.b<90,"the lake is water on the small map");
    require(small_map_call(part.data(),small_map::Bytes,0)==1 && part==drawn,"a save gets this world's picture");
    // a save window: another save's picture, the shipped one, then this world's again
    Bytes saved(small_map::Bytes);for(size_t i=0;i<saved.size();++i)saved[i]=static_cast<unsigned char>(i*11);
    require(small_map_call(saved.data(),small_map::Bytes,1)==1 && needs_present(),"a save's picture is asked for");present();require(region(read(t))==saved,"and shown");
    require(small_map_call(part.data(),small_map::Bytes,0)==1 && part==drawn,"saving meanwhile still keeps this world's");
    small_map_call(nullptr,0,2);present();require(read(t)==page,"a save without edits shows the shipped map");
    small_map_call(nullptr,0,3);present();require(read(t)==lake,"the window closed: this world's picture");
    require(!small_map_call(saved.data(),100,1) && !small_map_call(nullptr,0,0),"a wrong size is refused");
    auto t2=make(small_map::Atlas,DXGI_FORMAT_BC3_UNORM,page.data(),small_map::Pitch);present();require(small_map::texture==t2 && read(t2)==lake,"the atlas made again gets the picture again");
    // undone, and a whole other map
    begin_batch();for(unsigned r=100;r<112;++r)for(unsigned k=100;k<112;++k)mark(r*220+k,1,1);end_batch();present();require(read(t2)==page,"undone: every byte back");
    begin_batch();for(unsigned i=0;i<HexCount;++i)mark(i,14,1);end_batch();present();
    {const Bytes n=region(read(t2));bool sea=true;for(unsigned r=5;r<215;r+=7)for(unsigned k=5;k<215;k+=7) {const auto q=pixel(n,r*220+k);sea=sea && q.b>q.r+8;}
     require(sea,"a map that is all sea shows no land");
     for(unsigned r=90;r<130;++r)for(unsigned k=90;k<130;++k)mark(r*220+k,25,14,false);
     present();small_map::due=true;shade_due_locked();present();const auto iced=pixel(region(read(t2)),110*220+110);require(iced.b>iced.r+8,"frozen water stays water on another map");}
    before_world_change();take_ui_work(install);set_base_terrain(ground);present();require(read(t2)==page,"a world without edits: the shipped map");
    t2->Release();t->Release();c->Release();h->Release();restore();context->Release();device->Release();
    printf("{\"terrain_small_map_checks\":%u,\"failed\":0,\"real_d3d11_warp\":true,\"gameplay_verified\":false}\n",checks);
}
