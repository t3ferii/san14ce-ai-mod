// 2026-12-23 map1223-47 (user 「둘 다 고치기」): a whole-map edit (지도시험 2, about 45,600 cells).
// 1. A load that comes while the last map's cells are still being given back must not leave them on the screen (「원작 관도대전시나리오에
//    저런게 섞여있음」): every texture ends as the original bytes.
// 2. A big load is drawn in one frame, with the same bytes in every texture as cell by cell.
// Real WARP device; every texture is compared whole.
#define WIN32_LEAN_AND_MEAN
#define COST_SCOPE(name) do {} while(0)
#define COST_ORIG(name) do {} while(0)
#define COST_EXTRA(name) do {} while(0)
#include <windows.h>
#include <d3d11.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <process.h>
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
static unsigned differ(const Words &a,const Words &b) {unsigned n=0;for(size_t i=0;i<a.size();++i)n+=a[i]!=b[i];return n;}
static unsigned rng=1;
static unsigned roll(unsigned n) {rng=rng*1664525u+1013904223u;return (rng>>8)%n;}
struct Edit {unsigned hex,terrain;int offset;unsigned flags;uint32_t copy;bool local;};
// what terrain_edit::sync_render does after a load
static bool load(const std::vector<Edit> &edits) {
    before_world_change();bool install=false;const bool resync=take_ui_work(install);
    set_base_terrain(base);
    if(resync) {begin_batch();for(const Edit &e:edits)mark(e.hex,e.terrain,base[e.hex],e.local,e.offset,e.flags,e.copy);end_batch();}
    return resync;
}
static unsigned most_uploads;   // of one frame
static unsigned drain() {unsigned frames=0;most_uploads=0;while(needs_present()) {
    on_present(context);
#ifndef NO_RUNTIME_LOG
    if(upload_calls>most_uploads)most_uploads=upload_calls;
#endif
    ++frames;require(frames<200000,"the queue ends");}return frames;}
static std::vector<Edit> whole_map(unsigned seed,unsigned keep) {   // blobs of terrain like a preset, with the special cells
    rng=seed;std::vector<Edit> out;static const uint8_t kinds[]={1,1,2,3,4,5,6,7,8,9,10,11,12,13,14,19,21,24,1,5};
    std::vector<uint8_t> blob(56*56);for(auto &b:blob)b=kinds[roll(sizeof(kinds))];
    for(unsigned hex=0;hex<HexCount;++hex) {
        if(roll(100)>=keep)continue;
        Edit e={hex,blob[(hex/220/4)*56+hex%220/4],0,0,0,true};
        const unsigned r=roll(400);
        if(r==0)e.terrain=20;else if(r==1)e.terrain=25;else if(r==2 || r==3)e.terrain=15;else if(r<8)e.offset=static_cast<int>(roll(900))-450;
        else if(r<12)e.flags=1+roll(2);else if(r<15)e.flags=16;else if(r<18)e.flags=32;else if(r<22)e.copy=1+roll(HexCount);else if(r==22)e.local=false;
        if(e.terrain!=base[hex] || e.offset || e.flags || e.copy)out.push_back(e);
    }
    return out;
}
// map1223-69: a preset has a shape, corners and ground of another cell on nearly every cell
static bool load_shaped(const std::vector<Edit> &edits,bool batch=true) {
    before_world_change();bool install=false;const bool resync=take_ui_work(install);
    set_base_terrain(base);if(batch)begin_batch();
    for(const Edit &e:edits) {
        const unsigned r=e.hex*2654435761u>>12;
        set_shape(e.hex,terrain_shape::cell_word(static_cast<float>(300+r%2400),r%5?(e.hex+r)%HexCount:e.hex,r%23==0),0,0);
        if(r%3)set_corner(terrain_shape::corner_of(e.hex,r%6),static_cast<int>(350+r%2000));
        mark(e.hex,e.terrain,base[e.hex],e.local,e.offset,e.flags,e.copy);
    }
    if(batch)end_batch();
    return resync;
}
// the heights the game reads
static std::vector<unsigned char> field_bytes;
static Words field() {const auto *p=reinterpret_cast<const unsigned *>(field_bytes.data()+0x58);return Words(p,p+static_cast<size_t>(CtrlSize)*CtrlSize);}
static void field_make() {
    static int table;const size_t n=static_cast<size_t>(CtrlSize)*CtrlSize;field_bytes.assign(0x58+n*4,0);Obj o=field_bytes.data();
    *reinterpret_cast<void **>(o)=&table;memcpy(o+0x38,"_MHK0100",8);*reinterpret_cast<unsigned short *>(o+0x48)=*reinterpret_cast<unsigned short *>(o+0x4A)=static_cast<unsigned short>(CtrlSize-1);
    *reinterpret_cast<float *>(o+0x54)=4000.0f;
    for(size_t i=0;i<n;++i) {const double t=original_height[i]/4000.0f;reinterpret_cast<unsigned *>(o+0x58)[i]=static_cast<unsigned>((t<0?0:t>1?1:t)*4294967295.0+0.5);}
    heightfield_created(0,o,&table);require(heightfields[0]==o,"the game's heights");
}
int main(int argc,char **argv) {
    // the parts do not depend on each other: left, whole, shaped, shapes, once, late, play, quick, quickshape, quickfirst, quickundo (terrain_render_build.ps1 runs them side by side); no word = all
    const char *const word=argc>1?argv[1]:"";const bool measure=!strcmp(word,"time"),measure_shapes=!strcmp(word,"timeshape");
    auto part=[&](const char *name) {return (!*word && strcmp(name,"quickload")) || !strcmp(word,name);};bool ran=false;
    require(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context)),"WARP device");
    on_device(device);require(permitted && guards_match(),"guarded hook admits the device");
    rng=7;for(unsigned hex=0;hex<HexCount;++hex) {const unsigned k=(hex/220/9*5+hex%220/9*3)%11;base[hex]=static_cast<uint8_t>(k<5?1:k<7?5:k<9?8:k==9?13:3);}
    source[0].resize(static_cast<size_t>(CtrlSize)*CtrlSize);source[1].resize(source[0].size());source[2].resize(static_cast<size_t>(MaskSize)*MaskSize);
    std::vector<float> ground(source[1].size());
    for(unsigned z=0;z<CtrlSize;++z)for(unsigned x=0;x<CtrlSize;++x) {
        const size_t at=static_cast<size_t>(z)*CtrlSize+x;const unsigned o=ctrl_owner(static_cast<int>(x),static_cast<int>(z));const int m=material(base[o]);
        source[0][at]=0xff00ff00u|(static_cast<unsigned>(m)<<16);
        ground[at]=(base[o]==13?200.0f:base[o]==8?1500.0f:786.0f)+80*std::sin(x*0.023f)+90*std::cos(z*0.031f)+50*std::sin((x+z)*0.071f);
        memcpy(&source[1][at],&ground[at],4);
    }
    for(unsigned z=0;z<MaskSize;++z)for(unsigned x=0;x<MaskSize;++x)source[2][static_cast<size_t>(z)*MaskSize+x]=source[1][static_cast<size_t>(z+1)*CtrlSize+x+1];
    const DXGI_FORMAT f[3]={DXGI_FORMAT_B8G8R8A8_TYPELESS,DXGI_FORMAT_R32_TYPELESS,DXGI_FORMAT_R32_TYPELESS},wf[3]={DXGI_FORMAT_R8G8B8A8_TYPELESS,DXGI_FORMAT_R32_TYPELESS,DXGI_FORMAT_R32_TYPELESS};
    for(unsigned i=0;i<3;++i) {const unsigned size=i==2?MaskSize:CtrlSize;asset[i]=make(description(size,f[i],false),source[i].data(),size*4);}
    for(unsigned i=0;i<3;++i)work[i]=make(description(i==2?MaskSize:CtrlSize,wf[i],true),nullptr,0);
    require(ctrl_work_count==1 && height_work_count==1 && mask_work_count==1,"three work textures kept");
    for(unsigned i=0;i<3;++i) {   // a work texture = the same picture, with pixels of the game's own in it
        planted[i]=source[i];if(!i)for(auto &v:planted[i])v=to_rgba(v);
        for(size_t at=0;at<planted[i].size();at+=997)planted[i][at]^=i?0x00000100u:0x00000300u;
    }
    if(!measure && !measure_shapes) {   // map1223-72: every shore distance at once = one by one, the map's rims and a lone pixel too
        std::vector<unsigned char> water(static_cast<size_t>(CtrlSize)*CtrlSize,0),fast(water.size(),0),slow(water.size(),0);
        for(unsigned k=0;k<500;++k) {const unsigned x0=roll(CtrlSize),z0=roll(CtrlSize),w=1+roll(40),h=1+roll(40);for(unsigned z=z0;z<z0+h && z<CtrlSize;++z)for(unsigned x=x0;x<x0+w && x<CtrlSize;++x)water[static_cast<size_t>(z)*CtrlSize+x]^=1;}
        water[0]^=1;water.back()^=1;shore_all(fast,water);bool same=true;
        for(unsigned z=0;z<CtrlSize;z+=(z<30 || z>CtrlSize-30)?1:3)for(unsigned x=0;x<CtrlSize;++x) {
            shore_distance(slow,[&](int a,int b) {return water[static_cast<size_t>(b)*CtrlSize+static_cast<size_t>(a)]!=0;},static_cast<int>(x),static_cast<int>(z));
            same=same && slow[static_cast<size_t>(z)*CtrlSize+x]==fast[static_cast<size_t>(z)*CtrlSize+x];
        }
        require(same,"the shore distances at once are the ones worked out one by one");
    }
    plant();
    const auto big=whole_map(11,96),few=whole_map(12,3);
    if(measure_shapes) {
        double t=now_ms();load_shaped(big);printf("shaped %zu cells: load marks %.0f ms\n",big.size(),now_ms()-t);
        t=now_ms();const unsigned frames=drain();printf("draw %.0f ms in %u frames\n",now_ms()-t,frames);
        return 0;
    }
    if(measure) {
        printf("cells %zu / %zu\n",big.size(),few.size());
        double t=now_ms();load(big);printf("load marks %.0f ms\n",now_ms()-t);
        t=now_ms();unsigned frames=drain();printf("draw %.0f ms in %u frames\n",now_ms()-t,frames);
        t=now_ms();load({});printf("leave: give back marks %.0f ms\n",now_ms()-t);
        t=now_ms();frames=drain();printf("leave: draw %.0f ms in %u frames\n",now_ms()-t,frames);
        // the parts alone, one thread
        load(big);t=now_ms();unsigned n=0;for(unsigned h=0;h<HexCount;++h)n+=write_cell(shadow_ctrl,original_ctrl,h,cell_goal(h));printf("write_cell %.0f ms, %u pixels\n",now_ms()-t,n);
        t=now_ms();float sum=0;for(unsigned z=0;z<CtrlSize;++z)for(unsigned x=0;x<CtrlSize;++x)sum+=height_at(x,z);printf("height_at whole map %.0f ms (%f)\n",now_ms()-t,sum);
        t=now_ms();for(unsigned z=0;z<CtrlSize;++z)for(unsigned x=0;x<CtrlSize;++x)sum+=carve_change(water_masks[0],x,z);printf("carve whole map %.0f ms (%f)\n",now_ms()-t,sum);
        t=now_ms();for(unsigned h=0;h<HexCount;++h)for(unsigned z=ctrl_box(h).top;z<ctrl_box(h).bottom;++z)for(unsigned x=ctrl_box(h).left;x<ctrl_box(h).right;++x)n+=ctrl_owns(h,x,z);printf("ctrl_owns boxes %.0f ms (%u)\n",now_ms()-t,n);
        return 0;
    }
#ifndef BEFORE_FIX
    bulk_draw=false;   // cell by cell: the load below must come while cells are waiting
#endif
    // 1. leave the big map, and load again after one frame of giving back
    if(part("left")) {ran=true;
    require(load(few),"load takes the cells");drain();
    load({});on_present(context);require(needs_present(),"cells still wait to be given back");
    load({});drain();
    Picture p=picture();
    for(unsigned i=0;i<3;++i) {const unsigned n=differ(p.t[i],source[i]);if(n)fprintf(stderr,"%s: %u pixels of the left map\n",names[i],n);require(!n,"a second load leaves nothing of the first map");}
    }
#ifndef BEFORE_FIX
    // 2. one frame or cell by cell: the same bytes, the same heights for the game, and the game's own pixels kept
    for(int shaped_map=0;shaped_map<3;++shaped_map)if(part(shaped_map==2?"shapes":shaped_map?"shaped":"whole")) {ran=true;
        const auto edits=shaped_map?whole_map(21,12):big;Picture two[2],back[2];unsigned frames[2]={};
        for(int k=0;k<2;++k) {
            bulk_draw=k==1;plant();if(shaped_map==2)load_shaped(edits);else load(edits);
            if(shaped_map==1) {begin_batch();for(unsigned h:{23110u,23111u}) {set_shape(h,terrain_shape::cell_word(1400,h,false),0,0);mark(h,5,base[h]);}end_batch();require(shapes_live,"a shaped cell");}
            frames[k]=drain();two[k]=picture();
            load({});drain();back[k]=picture();
        }
        require(frames[1]==1 && frames[0]>20,"a big load is one frame");
        for(unsigned i=0;i<6;++i) {
            const unsigned n=differ(two[0].t[i],two[1].t[i]);if(n)fprintf(stderr,"%s: %u pixels\n",names[i],n);
            require(!n,"one frame draws what cell by cell draws");
            require(!differ(back[0].t[i],back[1].t[i]),"and gives the same back");
            if(i<3)require(!differ(back[1].t[i],source[i]) && differ(two[1].t[i],source[i]),"drawn, then the original again");
        }
    }
    // map1223-69: the cells looked at once at the end of a batch give what looking at each at once gives (the way of a single mark, one thread)
    if(part("once")) {ran=true;
        field_make();const auto edits=whole_map(31,2);Picture two[2];Words heights[2];std::vector<bool> flags[2];const Words clean=field();
        for(int k=0;k<2;++k) {
            bulk_draw=k==1;plant();load_shaped(edits,k==1);heights[k]=field();
            for(unsigned h=0;h<HexCount;++h) {flags[k].push_back(bent[h]);flags[k].push_back(near_shape[h]);flags[k].push_back(may_sink[h]);}
            drain();two[k]=picture();load({});drain();require(!differ(field(),clean),"the game's heights are the original ones again");
        }
        require(differ(heights[0],clean)>100000 && edits.size()>500,"a map of its own");
        unsigned off[3]={};for(size_t i=0;i<flags[0].size();++i)off[i%3]+=flags[0][i]!=flags[1][i];
        if(off[0] || off[1] || off[2])fprintf(stderr,"bent %u near %u sink %u\n",off[0],off[1],off[2]);
        for(unsigned i=0;i<6;++i) {const unsigned n=differ(two[0].t[i],two[1].t[i]);if(n)fprintf(stderr,"%s: %u pixels\n",names[i],n);}
        const unsigned h=differ(heights[0],heights[1]);if(h)fprintf(stderr,"game heights: %u\n",h);
        require(!off[0] && !off[1] && !off[2] && !h,"the same cells and the same heights for the game");
        for(unsigned i=0;i<6;++i)require(!differ(two[0].t[i],two[1].t[i]),"the same picture");
    }
    // a texture that comes after the marks (or comes again) asks for the whole map: one frame again, with the same bytes
    if(part("late")) {ran=true;
        bulk_draw=true;plant();load(big);drain();const Picture early=picture();
        for(unsigned i=0;i<3;++i) {
            const unsigned size=i==2?MaskSize:CtrlSize;auto next=make(description(size,wf[i],true),nullptr,0);
            context->UpdateSubresource(next,0,nullptr,planted[i].data(),size*4,0);
            require(needs_present() && drain()==1,"a late work texture is filled in one frame");
            require(!differ(read(next),early.t[3+i]),"with the same bytes as an early one");next->Release();
        }
        auto again=make(description(MaskSize,f[2],false),source[2].data(),MaskPitch);
        require(needs_present() && drain()<=2 && mask_selected==1,"a second river depth is filled at once");
        require(!differ(read(again),early.t[2]),"with the same bytes as the first");again->Release();
    }
    // a change during play (no load, no batch) keeps the 3 ms budget
    if(part("play")) {ran=true;
        load({});drain();bulk_draw=true;for(const Edit &e:big)if(e.hex<8000)mark(e.hex,e.terrain,base[e.hex]);
        on_present(context);require(needs_present(),"single marks never take a whole frame");drain();
        begin_batch();for(unsigned hex=20000;hex<24000;++hex)mark(hex,25,base[hex],false);end_batch(false);
        on_present(context);require(needs_present(),"nor does a season's day");drain();
        begin_batch();mark(500,25,base[500],false);mark(47000,25,base[47000],false);end_batch(false);
        require(!quick_map::memo_key && quick_map::memo.empty(),"a few cells far apart are not a whole map");
    }
#endif
    // 3. map1223-50: the quick map file: the same bytes as working it out, and never a wrong one (quick: a plain map, quickshape: with shapes)
    for(int shaped_map=0;shaped_map<2;++shaped_map)if(part(shaped_map?"quickshape":"quick")) {ran=true;bulk_draw=true;
        wchar_t file[MAX_PATH];GetTempPathW(MAX_PATH,file);swprintf_s(file+wcslen(file),60,L"san14_quick_%lu.s14map",GetCurrentProcessId());DeleteFileW(file);
        auto there=[&] {return GetFileAttributesW(file)!=INVALID_FILE_ATTRIBUTES;};
        auto edits=shaped_map?whole_map(21,12):big;
        auto start=[&](unsigned how) {
            quick_map::call(file,how);load(edits);
            if(shaped_map) {begin_batch();for(unsigned h:{23110u,23111u}) {set_shape(h,terrain_shape::cell_word(1400,h,false),0,0);mark(h,5,base[h]);}
                set_corner(terrain_shape::corner_of(30110,0),900);set_dab(70000,1u);end_batch();}
        };
        auto same=[&](const Picture &a,const char *label,unsigned skip=6) {const Picture b=picture();for(unsigned i=0;i<6;++i)if(i!=skip) {const unsigned n=differ(a.t[i],b.t[i]);if(n)fprintf(stderr,"%s: %u pixels\n",names[i],n);require(!n,label);}};
        plant();load(edits);load({});drain();plant();
        start(2);drain();const Picture worked=picture();const auto touched=cpu_touched;require(!quick_map::used,"nothing to use yet");
        for(unsigned i=0;i<200 && !there();++i)Sleep(20);
        require(there(),"the first drawing makes the file");Sleep(50);
        if(shaped_map)mark(24000,3,base[24000]);else mark(24000,3,base[24000]);
        drain();const Picture edited=picture();
        load({});drain();plant();start(1);require(drain()==1 && quick_map::used==1,"the file is used");same(worked,"the file draws what the marks draw");
        require(cpu_touched==touched,"and the game's own heights take the same pixels");
        mark(24000,3,base[24000]);drain();same(edited,"a later edit goes on from it");
        // another map with the same file: worked out, and a save keeps the file
        load({});drain();plant();const auto before=edits;edits[edits.size()/2].terrain=edits[edits.size()/2].terrain==5?6:5;
        start(0);drain();const Picture other=picture();load({});drain();plant();
        start(1);drain();require(quick_map::used==1,"other marks do not take it");same(other,"they are worked out");
        // the season's paint is not in the file
        {const short paint=7;AcquireSRWLockExclusive(&ctrl_lock);for(unsigned h=20000;h<20040;++h) {season_has[h]=true;season_goal[h]=paint;enqueue_around_locked(h);}publish_pending_locked();ReleaseSRWLockExclusive(&ctrl_lock);}
        drain();const Picture painted=picture();
        require(quick_map::call(file,3)==2,"a save makes the file at once");same(painted,"and changes nothing on the screen");
        {AcquireSRWLockExclusive(&ctrl_lock);memset(season_has,0,sizeof(season_has));memset(season_goal,0,sizeof(season_goal));ReleaseSRWLockExclusive(&ctrl_lock);}
        load({});for(unsigned h=20000;h<20040;++h)enqueue_around_locked(h);publish_pending_locked();drain();plant();
        start(1);{AcquireSRWLockExclusive(&ctrl_lock);for(unsigned h=20000;h<20040;++h) {season_has[h]=true;season_goal[h]=7;enqueue_around_locked(h);}publish_pending_locked();ReleaseSRWLockExclusive(&ctrl_lock);}
        drain();require(quick_map::used==2,"a painted season uses it too");same(painted,"with its paint on top");
        {AcquireSRWLockExclusive(&ctrl_lock);memset(season_has,0,sizeof(season_has));memset(season_goal,0,sizeof(season_goal));for(unsigned h=20000;h<20040;++h)enqueue_around_locked(h);publish_pending_locked();ReleaseSRWLockExclusive(&ctrl_lock);}
        drain();same(other,"and the ground under it",3);   // the game's own planted pixels in the painted cells were painted over
        // a broken file
        {FILE *q=nullptr;_wfopen_s(&q,file,L"r+b");require(q!=nullptr,"the file opens");fseek(q,200000,SEEK_SET);const int c=fgetc(q);fseek(q,200000,SEEK_SET);fputc(c^0x55,q);fclose(q);}
        load({});drain();plant();start(1);drain();require(quick_map::used==2,"a broken file is not used");same(other,"and the map is worked out");
        // a map without edits leaves none
        load({});drain();require(quick_map::call(file,3)==0 && !there(),"no file for a map with few changes");
    }
    // 4. the first map after the program starts (the river depth's texture is matched at the first Present, after the marks): its file is
    // whole, another process takes all of it, a wrong depth is not believed, and a save while cells wait makes the file after them
#ifndef NO_RUNTIME_LOG
    if(part("whole")) {   // map1223-80: a preset's map (every cell, its own height) goes up in rectangles; the rim's cells alone were some 24,000 uploads
        load({});drain();plant();std::vector<Edit> every;for(unsigned h=0;h<HexCount;++h)every.push_back({h,h/220/4%2?3u:5u,120,0,0,true});
        load(every);drain();printf("uploads of a whole map: %u\n",most_uploads);fflush(stdout);require(most_uploads<6000,"a whole map goes up in rectangles, its rim too");
        load({});drain();printf("uploads of the way back: %u\n",most_uploads);fflush(stdout);require(most_uploads<6000,"and back again");
    }
#endif
    if(part("quickfirst") || part("quickload")) {ran=true;bulk_draw=true;const bool child=!strcmp(word,"quickload");
        wchar_t file[MAX_PATH];if(child)MultiByteToWideChar(CP_ACP,0,argv[2],-1,file,MAX_PATH);
        else {GetTempPathW(MAX_PATH,file);swprintf_s(file+wcslen(file),60,L"san14_first_%lu.s14map",GetCurrentProcessId());DeleteFileW(file);}
        auto wait=[&](uint64_t key) {std::shared_ptr<quick_map::Picture> p;for(unsigned i=0;i<200;++i) {p=quick_map::fetch(file);if(p && (!key || p->key==key))break;Sleep(20);}return p;};
        load({});drain();   // the other parts have matched the texture; alone, this process has not
        if(*word)require(!child || !quick_map::mask_locked(),"the depth texture is not matched yet");
        quick_map::call(file,child?1:2);load(big);drain();const Picture first=picture();
        if(child) {
            require(quick_map::used==1 && quick_map::depth_used==1,"the first map of a run takes heights, pattern and depths");
            load({});drain();plant();load(big);drain();const Picture again=picture();for(unsigned i=0;i<6;++i)require(!differ(first.t[i],again.t[i]),"as they are worked out");
        } else {
            auto p=wait(0);require(p && p->depth_on,"the first file of a run has the depths");
            char name[MAX_PATH],exe[MAX_PATH],quoted[MAX_PATH+2];WideCharToMultiByte(CP_ACP,0,file,-1,name,MAX_PATH,nullptr,nullptr);GetModuleFileNameA(nullptr,exe,MAX_PATH);sprintf_s(quoted,"\"%s\"",name);
            fflush(stdout);require(_spawnl(_P_WAIT,exe,"bulk","quickload",quoted,nullptr)==0,"another process uses it whole");
            for(unsigned z=700;z<900;++z)for(unsigned x=700;x<900;++x)p->depth[static_cast<size_t>(z)*MaskSize+x]^=0x00400000u;
            require(quick_map::store(*p,file),"a file with wrong depths");const unsigned before=quick_map::depth_used;
            load({});drain();plant();quick_map::call(file,1);load(big);drain();require(quick_map::used==1 && quick_map::depth_used==before,"its depths are not believed");
            const Picture right=picture();load({});drain();plant();load(big);drain();const Picture worked=picture();for(unsigned i=0;i<6;++i)require(!differ(right.t[i],worked.t[i]),"they are worked out");
            mark(24000,3,base[24000]);require(quick_map::call(file,3)==1,"a save before the last cells are drawn waits");drain();
            require(wait(quick_map::state_key_locked())->key==quick_map::state_key_locked(),"and makes the file after them");
            DeleteFileW(file);
        }
    }
    // (drawn between two loads: ten pixels of the map's rim belong to two cells and follow the order of the queue)
    // 5. an edit taken back leaves the state a fresh load has: the file made at a save is the one the next start asks for (map1223-58)
    if(part("quickundo")) {ran=true;bulk_draw=true;load(big);drain();const uint64_t fresh=quick_map::state_key_locked();const Picture seen=picture();
        unsigned painted=0,bare=0;for(unsigned h=24000;h<HexCount && !(painted && bare);++h)if(has_goal[h] && goals[h]!=RestoreOriginal)painted=painted?painted:h;else if(!has_goal[h])bare=bare?bare:h;
        for(unsigned h:{painted,bare}) {const unsigned was=has_goal[h]?mark_terrain[h]:base[h];
            for(unsigned t:{0u,3u,5u,8u,10u,12u,15u,20u,23u}) {
                begin_batch();set_shape(h,kNoShape,0,0);mark(h,t,base[h]);end_batch();drain();
                begin_batch();set_shape(h,kNoShape,0,0);mark(h,was,base[h]);end_batch();drain();
                if(quick_map::state_key_locked()!=fresh)fprintf(stderr,"cell %u (%s) terrain %u then %u\n",h,h==painted?"painted":"bare",t,was);
                require(quick_map::state_key_locked()==fresh,"a terrain taken back");load({});drain();load(big);drain();require(quick_map::state_key_locked()==fresh,"a load again");
            }
            begin_batch();set_shape(h,terrain_shape::cell_word(1400,h,false),0,0);mark(h,was,base[h]);end_batch();drain();
            begin_batch();set_shape(h,kNoShape,0,0);mark(h,was,base[h]);end_batch();drain();
            if(quick_map::state_key_locked()!=fresh)fprintf(stderr,"cell %u (%s) shape, live %d hand %d\n",h,h==painted?"painted":"bare",shapes_live,hand_live);
            require(quick_map::state_key_locked()==fresh,"a shape taken back");{const Picture now=picture();for(unsigned i=0;i<6;++i)if(const unsigned n=differ(now.t[i],seen.t[i])) {
                size_t at=0;while(now.t[i][at]==seen.t[i][at])++at;const unsigned wide=now.t[i].size()==source[2].size()?MaskSize:CtrlSize;
                fprintf(stderr,"%s: %u pixels, first %zu,%zu %08x %08x; cell %u at %.0f,%.0f\n",names[i],n,at%wide,at/wide,now.t[i][at],seen.t[i][at],h,center(h).x/100,center(h).z/100);}
                for(unsigned i=0;i<6;++i)require(!differ(now.t[i],seen.t[i]),"with the same picture");}load({});drain();load(big);drain();require(quick_map::state_key_locked()==fresh,"a load again (shape)");
        }
    }
    require(ran,"a known part");
    printf("{\"terrain_render_bulk_checks\":%u,\"failed\":0,\"real_d3d11_warp\":true,\"gameplay_verified\":false}\n",checks);
}
