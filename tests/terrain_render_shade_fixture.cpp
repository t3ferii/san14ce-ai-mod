// te1222-7: the dark band of the 격류 cells (native_terrain_shade.inl) on a real D3D11 device: taken when it is created, erased where a
// 격류 cell became something else, drawn where a cell became 격류, and the original bytes back when the edits are gone.
// With two files as arguments (the raw BC1 bytes of the game's picture, the 48,400 shipped terrains) the same checks run on the real picture.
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
static Bytes read(ID3D11Texture2D *t) {
    D3D11_TEXTURE2D_DESC d={};t->GetDesc(&d);d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D *staging=nullptr;require(SUCCEEDED(device->CreateTexture2D(&d,nullptr,&staging)),"staging texture");context->CopyResource(staging,t);
    D3D11_MAPPED_SUBRESOURCE map={};require(SUCCEEDED(context->Map(staging,0,D3D11_MAP_READ,0,&map)),"readback");
    Bytes out(static_cast<size_t>(rapid_shade::Pitch)*rapid_shade::Blocks);
    for(unsigned z=0;z<rapid_shade::Blocks;++z)memcpy(out.data()+static_cast<size_t>(z)*rapid_shade::Pitch,static_cast<unsigned char *>(map.pData)+static_cast<size_t>(z)*map.RowPitch,rapid_shade::Pitch);
    context->Unmap(staging,0);staging->Release();return out;
}
static int light_at(const Bytes &b,unsigned hex) {
    const Center c=center(hex);const unsigned x=center_pixel(c.x),z=center_pixel(c.z);unsigned char v[16];
    rapid_shade::unpack(b.data()+static_cast<size_t>(z/4)*rapid_shade::Pitch+static_cast<size_t>(x/4)*8,v);return v[(z&3)*4+(x&3)];
}
static unsigned present() {unsigned n=0;while(needs_present() && n<2000){on_present(context);++n;}require(n<2000,"the queue empties");return n;}
static Bytes picture(const uint8_t *terrain) {   // the shape the game ships: 격류 cells blurred with sigma 4
    std::vector<float> a(static_cast<size_t>(2048)*2048),b(a.size());
    for(int z=0;z<2048;++z)for(int x=0;x<2048;++x) {const unsigned h=pixel_owner(x,z);a[static_cast<size_t>(z)*2048+x]=h<HexCount && terrain[h]==24?1.0f:0.0f;}
    for(int pass=0;pass<2;++pass) {
        for(int z=0;z<2048;++z)for(int x=0;x<2048;++x) {float s=0;for(int q=-14;q<=14;++q) {const int u=pass?z+q:z,v=pass?x:x+q;if(u>=0 && v>=0 && u<2048 && v<2048)s+=rapid_shade::kernel(q)*a[static_cast<size_t>(u)*2048+v];}b[static_cast<size_t>(z)*2048+x]=s;}
        a.swap(b);
    }
    Bytes out(static_cast<size_t>(rapid_shade::Pitch)*rapid_shade::Blocks);
    for(unsigned z=0;z<512;++z)for(unsigned x=0;x<512;++x) {unsigned char v[16];for(unsigned i=0;i<16;++i)v[i]=static_cast<unsigned char>(255.5f-255.0f*(std::min)(1.0f,a[(static_cast<size_t>(z)*4+i/4)*2048+x*4+(i&3)]));rapid_shade::pack(v,out.data()+static_cast<size_t>(z)*4096+x*8);}
    return out;
}
static Bytes file(const char *name) {FILE *f=nullptr;fopen_s(&f,name,"rb");require(f!=nullptr,"input file");fseek(f,0,SEEK_END);Bytes b(static_cast<size_t>(ftell(f)));fseek(f,0,SEEK_SET);require(fread(b.data(),1,b.size(),f)==b.size(),"input read");fclose(f);return b;}
int main(int argc,char **argv) {
    require(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context)),"WARP device");
    static uint8_t shipped[HexCount];
    if(argc==3) {const Bytes t=file(argv[2]);require(t.size()==HexCount,"terrain file size");memcpy(shipped,t.data(),HexCount);}
    else {memset(shipped,14,sizeof(shipped));for(unsigned r=100;r<104;++r)for(unsigned c=40;c<140;++c)shipped[r*220+c]=24;}
    const Bytes game=argc==3?file(argv[1]):picture(shipped);require(game.size()==static_cast<size_t>(rapid_shade::Pitch)*rapid_shade::Blocks,"picture size");
    on_device(device);
    D3D11_TEXTURE2D_DESC d={};d.Width=d.Height=2048;d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;d.Format=DXGI_FORMAT_BC1_TYPELESS;d.Usage=D3D11_USAGE_IMMUTABLE;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    auto make=[&](const Bytes &b) {ID3D11Texture2D *t=nullptr;D3D11_SUBRESOURCE_DATA i={b.data(),rapid_shade::Pitch,0};require(SUCCEEDED(device->CreateTexture2D(&d,&i,&t)),"CreateTexture2D");return t;};
    Bytes other(game.size());for(size_t i=0;i<other.size();++i)other[i]=static_cast<unsigned char>(i*37);
    auto plain=make(other);require(!rapid_shade::texture,"another 2048 BC1 picture is not taken");plain->Release();
    plain=make(Bytes(game.size(),0xFF));require(!rapid_shade::texture,"an all-white picture is not taken");plain->Release();
    auto t=make(game);D3D11_TEXTURE2D_DESC got={};t->GetDesc(&got);
    require(rapid_shade::texture==t && got.Usage==D3D11_USAGE_DEFAULT && read(t)==game,"the band's picture is taken with its bytes as they were");
    require(!needs_present(),"nothing is drawn before the map's terrain is known");
    set_base_terrain(shipped);require(needs_present(),"known terrain asks for a look");present();
    require(rapid_shade::texture==t && read(t)==game,"no edit: every byte stays");
    std::vector<unsigned> rapids;for(unsigned h=0;h<HexCount;++h)if(shipped[h]==24)rapids.push_back(h);
    // one cell changed: only its surroundings
    const unsigned one=rapids[rapids.size()/2];mark(one,1,24);present();
    {const Bytes now=read(t);require(now!=game,"a changed cell is drawn");size_t blocks=0;for(size_t i=0;i<now.size();i+=8)blocks+=memcmp(&now[i],&game[i],8)!=0;require(blocks<=100,"one cell touches only the blocks around it");
     require(light_at(now,one)>light_at(game,one)+40,"the changed cell is lighter");}
    mark(one,24,24);present();require(read(t)==game,"undone: every byte back");
    // every 격류 cell made land: no band; ice over 격류 keeps it
    begin_batch();for(unsigned h:rapids)mark(h,1,24);end_batch();const unsigned frames=present();
    {const Bytes now=read(t);int darkest=255;for(size_t i=0;i<now.size();i+=8){unsigned char v[16];rapid_shade::unpack(&now[i],v);for(unsigned char q:v)darkest=(std::min)(darkest,static_cast<int>(q));}
     printf("all made land: darkest %d of 255, %u frames\n",darkest,frames);require(darkest>=235,"no band is left when every 격류 cell is land");}
    begin_batch();for(unsigned h:rapids)mark(h,25,24);end_batch();present();require(read(t)==game,"ice over 격류 keeps the original band");
    begin_batch();for(unsigned h:rapids)mark(h,24,24);end_batch();present();require(read(t)==game,"all undone: every byte back");
    // new 격류 cells far from the old ones
    std::vector<unsigned> fresh;for(unsigned r=150;r<153;++r)for(unsigned c=20;c<30;++c)fresh.push_back(r*220+c);
    begin_batch();for(unsigned h:fresh)mark(h,24,14);end_batch();present();
    {const Bytes now=read(t);const int middle=light_at(now,151*220+25),old=light_at(game,rapids[rapids.size()/2]);printf("new cell light %d, shipped cell %d\n",middle,old);
     require(middle<60,"a new 격류 cell gets the band");require(light_at(now,158*220+25)>250,"cells away from it stay lit");}
    mark(fresh[0],14,14,false);present();require(light_at(read(t),fresh[0])<200,"a flood's temporary mark does not change the band");
    // the world is loaded again without the edits
    before_world_change();bool install=false;present();
    {std::vector<unsigned> ctrl(static_cast<size_t>(CtrlSize)*CtrlSize,0xff00ff00u);auto cd=d;cd.Width=cd.Height=CtrlSize;cd.Format=DXGI_FORMAT_B8G8R8A8_TYPELESS;D3D11_SUBRESOURCE_DATA i={ctrl.data(),CtrlPitch,0};ID3D11Texture2D *c=nullptr;
     require(SUCCEEDED(device->CreateTexture2D(&cd,&i,&c)),"control texture");require(take_ui_work(install),"the load forgets the edits");set_base_terrain(shipped);present();require(read(t)==game,"a load without edits shows the original bytes");
     mark(one,1,24);present();require(read(t)!=game,"edits work after the load");c->Release();}
    // another map: its 격류 cells are not the dark ones
    auto t2=make(game);require(rapid_shade::texture==t2,"a new creation replaces the old one");
    present();{const Bytes now=read(t2);require(light_at(now,one)>light_at(game,one)+40,"the edit is drawn on the new picture too");}
    auto t3=make(game);static uint8_t none[HexCount];memset(none,14,sizeof(none));for(unsigned c=0;c<50;++c)none[200*220+c]=24;clear_targets_locked();set_base_terrain(none);present();
    require(!rapid_shade::texture && read(t3)==game,"a picture that does not match the map is left alone");
    t3->Release();t2->Release();t->Release();restore();context->Release();device->Release();
    printf("{\"terrain_render_shade_checks\":%u,\"failed\":0,\"real_d3d11_warp\":true,\"gameplay_verified\":false}\n",checks);
}
