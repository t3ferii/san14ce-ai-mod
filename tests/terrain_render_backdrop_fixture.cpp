// map1223-73: the painted picture around the map of the screens before a game (native_start_backdrop.inl) on a real D3D11 device: taken by its bytes,
// plain paper on another map, every shipped byte back on the shipped one. With a file (4096*4096 bytes of BC3) as argument: writes the paper beside it.
#define WIN32_LEAN_AND_MEAN
#define COST_SCOPE(name) do {} while(0)
#define COST_ORIG(name) do {} while(0)
#define COST_EXTRA(name) do {} while(0)
#include <windows.h>
#include <d3d11.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>
static bool enabled=true;
static struct {bool convenience=true,terrain_edit=true;unsigned terrain_diag_mode=0;bool season_map=false,season_tiles=false,season_rain=false,season_cloud=false;unsigned season_probe=0;} mod_features;
using Obj=unsigned char *;
static Obj world(){return nullptr;}
static Obj pointer(Obj p,unsigned off){return *reinterpret_cast<Obj *>(p+off);}
static unsigned checks;
static void require(bool ok,const char *label){++checks;if(!ok){fprintf(stderr,"FAIL %s (%u)\n",label,checks);ExitProcess(1);}}
#ifndef NO_RUNTIME_LOG
static void log_event(const char *,unsigned,unsigned,unsigned=0){}
#endif
static volatile LONG diagnostic_logging=0;
#include "../src/native_terrain_render.inl"
using namespace terrain_render;
static ID3D11Device *device;
static ID3D11DeviceContext *context;
using Bytes=std::vector<unsigned char>;
static constexpr unsigned Page=backdrop::Pitch*(backdrop::Size/4);
static Bytes read(ID3D11Texture2D *t) {
    D3D11_TEXTURE2D_DESC d={};t->GetDesc(&d);d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D *staging=nullptr;require(SUCCEEDED(device->CreateTexture2D(&d,nullptr,&staging)),"staging texture");context->CopyResource(staging,t);
    D3D11_MAPPED_SUBRESOURCE map={};require(SUCCEEDED(context->Map(staging,0,D3D11_MAP_READ,0,&map)),"readback");Bytes out(Page);
    for(unsigned z=0;z<backdrop::Size/4;++z)memcpy(out.data()+static_cast<size_t>(z)*backdrop::Pitch,static_cast<unsigned char *>(map.pData)+static_cast<size_t>(z)*map.RowPitch,backdrop::Pitch);
    context->Unmap(staging,0);staging->Release();return out;
}
static unsigned opacity(const Bytes &b,unsigned x,unsigned z) {   // of a picture pixel
    const unsigned char *k=b.data()+static_cast<size_t>(z/4)*backdrop::Pitch+x/4*16;unsigned long long bits=0;memcpy(&bits,k+2,6);
    const unsigned i=static_cast<unsigned>(bits>>(3*((z&3)*4+(x&3))))&7u,a=k[0],c=k[1];if(i==0)return a;if(i==1)return c;
    return a>c?((8-i)*a+(i-1)*c)/7:i==6?0:i==7?255:((6-i)*a+(i-1)*c)/5;
}
// a picture as tools/map_mock/backdrop_picture.py writes it: colours (JPEG) and cover (PNG), in base64
static std::string encoded(REFGUID kind,unsigned wide,unsigned high,const Bytes &bgr) {
    IWICImagingFactory *f=nullptr;IWICBitmapEncoder *e=nullptr;IWICBitmapFrameEncode *p=nullptr;IStream *s=nullptr;WICPixelFormatGUID format=GUID_WICPixelFormat24bppBGR;
    require(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&f))) && SUCCEEDED(CreateStreamOnHGlobal(nullptr,TRUE,&s)) && SUCCEEDED(f->CreateEncoder(kind,nullptr,&e)) &&
        SUCCEEDED(e->Initialize(s,WICBitmapEncoderNoCache)) && SUCCEEDED(e->CreateNewFrame(&p,nullptr)) && SUCCEEDED(p->Initialize(nullptr)) && SUCCEEDED(p->SetSize(wide,high)) && SUCCEEDED(p->SetPixelFormat(&format)) &&
        SUCCEEDED(p->WritePixels(high,wide*3,static_cast<UINT>(bgr.size()),const_cast<BYTE *>(bgr.data()))) && SUCCEEDED(p->Commit()) && SUCCEEDED(e->Commit()),"a test picture");
    STATSTG at={};s->Stat(&at,STATFLAG_NONAME);Bytes file(static_cast<size_t>(at.cbSize.QuadPart));LARGE_INTEGER zero={};ULONG got=0;s->Seek(zero,STREAM_SEEK_SET,nullptr);s->Read(file.data(),static_cast<ULONG>(file.size()),&got);
    p->Release();e->Release();s->Release();f->Release();
    static const char *const digits="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";std::string out;
    for(size_t i=0;i<file.size();i+=3) {const unsigned n=static_cast<unsigned>((std::min)(size_t(3),file.size()-i)),v=file[i]<<16|(n>1?file[i+1]<<8:0)|(n>2?file[i+2]:0);for(unsigned k=0;k<4;++k)out+=k<=n?digits[v>>(18-6*k)&63]:'=';}
    return out;
}
static void present() {ULONGLONG until=GetTickCount64()+20000;while(needs_present() && GetTickCount64()<until){on_present(context);Sleep(0);}require(!needs_present(),"the queue empties and the paper arrives");}
static void ground_all(unsigned terrain,unsigned cells=HexCount) {begin_batch();for(unsigned i=0;i<cells;++i)mark(i,terrain,1);end_batch();}
int main(int argc,char **argv) {
    require(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context)),"WARP device");on_device(device);
    auto make=[&](unsigned size,DXGI_FORMAT f,const void *p,unsigned pitch) {
        D3D11_TEXTURE2D_DESC d={};d.Width=d.Height=size;d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;d.Format=f;d.Usage=D3D11_USAGE_IMMUTABLE;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        ID3D11Texture2D *t=nullptr;D3D11_SUBRESOURCE_DATA i={p,pitch,0};require(SUCCEEDED(device->CreateTexture2D(&d,&i,&t)),"CreateTexture2D");return t;};
    Bytes page(Page);for(size_t i=0;i<page.size();++i)page[i]=static_cast<unsigned char>((i*37)^(i>>9));
    if(argc>1) {FILE *f=nullptr;require(!fopen_s(&f,argv[1],"rb") && f && fread(page.data(),1,Page,f)==Page,"the picture file");fclose(f);}
    auto part=[&](const Bytes &b) {Bytes out(backdrop::Bytes);for(unsigned z=0;z<backdrop::Down;++z)memcpy(out.data()+static_cast<size_t>(z)*backdrop::RowBytes,b.data()+static_cast<size_t>(z)*backdrop::Pitch,backdrop::RowBytes);return out;};
    if(argc>1)require(backdrop::stamp(part(page))==backdrop::known,"the shipped picture is known");
    else {
        auto other=make(backdrop::Size,DXGI_FORMAT_BC3_UNORM,page.data(),backdrop::Pitch);D3D11_TEXTURE2D_DESC g={};other->GetDesc(&g);
        require(!backdrop::texture && g.Usage==D3D11_USAGE_IMMUTABLE && read(other)==page,"another picture of that size is left alone");other->Release();backdrop::known=backdrop::stamp(part(page));
    }
    static uint8_t ground[HexCount];memset(ground,1,sizeof(ground));
    std::vector<unsigned> ctrl(static_cast<size_t>(CtrlSize)*CtrlSize,0xff00ff00u);std::vector<float> high(ctrl.size(),800.0f);
    auto c=make(CtrlSize,DXGI_FORMAT_B8G8R8A8_TYPELESS,ctrl.data(),CtrlPitch);auto h=make(CtrlSize,DXGI_FORMAT_R32_TYPELESS,high.data(),CtrlPitch);
    bool install=false;take_ui_work(install);set_base_terrain(ground);
    auto t=make(backdrop::Size,DXGI_FORMAT_BC3_UNORM,page.data(),backdrop::Pitch);D3D11_TEXTURE2D_DESC got={};t->GetDesc(&got);
    require(backdrop::texture==t && got.Usage==D3D11_USAGE_DEFAULT,"the picture is taken");present();require(read(t)==page && !backdrop::job,"the shipped map: every byte stays and nothing is worked out");
    ground_all(14,HexCount/3);present();require(read(t)==page && !backdrop::job,"an edited part of the shipped map keeps the picture");
    ground_all(14);require(backdrop::job!=nullptr,"another map: the paper is begun at the load");LARGE_INTEGER a,b,q;QueryPerformanceFrequency(&q);QueryPerformanceCounter(&a);
    while(!backdrop::job->state.load())Sleep(1);QueryPerformanceCounter(&b);printf("paper %.0f ms\n",static_cast<double>(b.QuadPart-a.QuadPart)*1000/static_cast<double>(q.QuadPart));
    present();const Bytes paper=read(t);require(paper!=page,"another map: the paper");
    bool rest=true;for(unsigned z=0;z<backdrop::Size/4;++z) {const size_t from=static_cast<size_t>(z)*backdrop::Pitch+(z<backdrop::Down?backdrop::RowBytes:0);rest=rest && !memcmp(&paper[from],&page[from],static_cast<size_t>(z+1)*backdrop::Pitch-from);}
    require(rest,"nothing beside the picture is written");
    require(opacity(paper,2060,1460)==0 && opacity(paper,1700,1030)==0 && opacity(paper,2420,1900)==0,"clear over the cells, the corners too");
    require(opacity(paper,1628,1460)==255 && opacity(paper,2496,1460)==255 && opacity(paper,2060,950)==255 && opacity(paper,2060,1970)==255 && opacity(paper,2650,1200)==255,"closed outside them");
    if(argc>1) {FILE *f=nullptr;const std::string to=std::string(argv[1])+".paper";if(!fopen_s(&f,to.c_str(),"wb") && f) {fwrite(paper.data(),1,Page,f);fclose(f);}}
    auto t2=make(backdrop::Size,DXGI_FORMAT_BC3_UNORM,page.data(),backdrop::Pitch);present();require(backdrop::texture==t2 && read(t2)==paper,"the picture made again on another map: the paper again");
    ground_all(1);present();require(read(t2)==page,"the shipped ground again: every shipped byte");
    ground_all(14);present();require(read(t2)==paper,"another map again: the same paper");
    // a preset with its own land around: the west land with mountains, the east sea
    Bytes cells(backdrop::AroundCells);for(unsigned i=0;i<cells.size();++i) {const unsigned x=i%backdrop::AroundWide;cells[i]=static_cast<unsigned char>(x<20?0:x>=400?1:2+x%14);}
    if(argc>2) {FILE *f=nullptr;require(!fopen_s(&f,argv[2],"rb") && f && fread(cells.data(),1,cells.size(),f)==cells.size(),"the cells file");fclose(f);}
    const auto plain=backdrop::shown;backdrop_call(cells.data(),500,375);present();const Bytes near_map=read(t2);require(backdrop::shown!=plain && near_map!=paper,"a preset's own land is drawn");
    if(argc>2) {FILE *f=nullptr;const std::string to=std::string(argv[2])+".paper";if(!fopen_s(&f,to.c_str(),"wb") && f) {fwrite(near_map.data(),1,Page,f);fclose(f);}}
    auto bright=[&](const Bytes &b,unsigned x,unsigned z) {float s=0;for(unsigned k=0;k<16;++k) {small_map::Colour c4[4];small_map::steps(b.data()+static_cast<size_t>(z/4+k/4)*backdrop::Pitch+(x/4+k%4)*16+8,c4);s+=small_map::light(c4[0])+small_map::light(c4[1]);}return s;};
    if(argc<2)require(bright(near_map,3600,1500)<bright(paper,3600,1500)*0.85f && bright(near_map,900,1500)>bright(paper,900,1500),"the sea is darker than the paper, the land lighter");
    bool same=true;for(unsigned z=0;z<backdrop::Down;++z)for(unsigned x=0;x<backdrop::Across;++x) {const size_t k=static_cast<size_t>(z)*backdrop::Pitch+x*16u;same=same && !memcmp(&near_map[k],&paper[k],8);}require(same,"the opening over the cells stays");
    const auto kept=backdrop::job;backdrop_call(cells.data(),500,375);present();require(backdrop::job==kept,"the same land again is not worked out again");
    backdrop_call(cells.data(),499,375);present();require(read(t2)==paper,"a wrong size, or a scenario without one: the plain paper");
    backdrop_call(cells.data(),500,375);ground_all(1);present();require(read(t2)==page,"no changed cell: the shipped picture, whatever was given");backdrop_call(nullptr,0,0);
    before_world_change();take_ui_work(install);set_base_terrain(ground);present();require(read(t2)==page,"a world without edits: every shipped byte");
    before_world_change();ground_all(14);present();
    // map1223-82: a preset's own painted picture: its colours, its cover over the cells, closed outside them whatever it says
    {
        const HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        Bytes colour(static_cast<size_t>(2000)*1500*3),cover(static_cast<size_t>(1000)*750*3);
        for(size_t i=0;i<colour.size();i+=3) {const bool east=i/3%2000>=1500;colour[i]=east?120:20;colour[i+1]=60;colour[i+2]=east?30:140;}
        for(size_t i=0;i<cover.size();i+=3)cover[i]=cover[i+1]=cover[i+2]=static_cast<unsigned char>(i/3%1000<500?0:128);
        std::string text=encoded(GUID_ContainerFormatJpeg,2000,1500,colour)+" "+encoded(GUID_ContainerFormatPng,1000,750,cover);if(SUCCEEDED(com))CoUninitialize();
        if(argc>3) {FILE *f=nullptr;require(!fopen_s(&f,argv[3],"rb") && f,"the picture's text");text.clear();int ch;while((ch=fgetc(f))!=EOF)if(ch!='\n' && ch!='\r')text+=static_cast<char>(ch);fclose(f);}
        const Bytes before=read(t2);backdrop_picture(text.data(),static_cast<unsigned>(text.size()));backdrop_call(cells.data(),500,375);LARGE_INTEGER p,r;QueryPerformanceCounter(&p);present();QueryPerformanceCounter(&r);
        printf("painted %.0f ms\n",static_cast<double>(r.QuadPart-p.QuadPart)*1000/static_cast<double>(q.QuadPart));
        const Bytes own=read(t2);require(backdrop::shown && backdrop::shown->painted_ok && own!=before,"the painted picture is shown");
        if(argc>3) {FILE *f=nullptr;const std::string to=std::string(argv[3])+".paper";if(!fopen_s(&f,to.c_str(),"wb") && f) {fwrite(own.data(),1,Page,f);fclose(f);}}
        else {
            auto near_to=[&](unsigned x,unsigned z,float red,float green,float blue) {small_map::Colour c4[4];small_map::steps(own.data()+static_cast<size_t>(z/4)*backdrop::Pitch+x/4*16+8,c4);return std::fabs(c4[0].r-red)<12 && std::fabs(c4[0].g-green)<12 && std::fabs(c4[0].b-blue)<12;};
            require(near_to(800,1500,140,60,20) && near_to(3600,1500,30,60,120),"its colours, red and blue in their places");
            require(opacity(own,1800,1460)==0 && opacity(own,2200,1460)>=127 && opacity(own,2200,1460)<=129,"its cover over the cells");
            require(opacity(own,1488,1460)==255 && opacity(own,2520,1460)==255 && opacity(own,1800,920)==255 && opacity(own,1800,1970)==255 && opacity(own,1800,940)==0,"closed outside what the shipped picture opens, a flag's room above the cells stays");
        }
        const auto shown=backdrop::job;backdrop_picture(text.data(),static_cast<unsigned>(text.size()));present();require(backdrop::job==shown,"the same picture again is not worked out again");
        const std::string broken="AAAAAAAAAAAA AAAAAAAAAAAA";backdrop_picture(broken.data(),static_cast<unsigned>(broken.size()));present();require(read(t2)==near_map,"a picture that cannot be read: the land around");
        backdrop_picture(nullptr,0);backdrop_call(nullptr,0,0);present();require(read(t2)==paper,"none: the paper");
    }
    t2->Release();t->Release();c->Release();h->Release();restore();require(!backdrop::texture,"let go at the end");context->Release();device->Release();
    printf("{\"terrain_backdrop_checks\":%u,\"failed\":0,\"real_d3d11_warp\":true,\"gameplay_verified\":false}\n",checks);
}
