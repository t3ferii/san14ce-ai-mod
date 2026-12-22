// User/Claude 2026-10-29: standalone fixture instrumentation declaration.
#ifndef COST_SCOPE
#define COST_SCOPE(name) do {} while(0)
#define COST_ORIG(name) do {} while(0)
#define COST_EXTRA(name) do {} while(0)
#endif
// User/Claude 2026-10-29 local48: production cliff profiles, CPU and WARP GPU.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <cmath>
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
static volatile LONG diagnostic_logging=0;   // native_core.inl's [diagnostics] switch (3f3e1f58 texture-create watch): off, no samples
#include "../src/native_terrain_render.inl"
using namespace terrain_render;
static unsigned encoded(float h,float low,float high) {
    double t=(h-low)/(high-low);t=t<0?0:t>1?1:t;
    return static_cast<unsigned>(t*4294967295.0+0.5);
}
struct Cpu {
    std::vector<unsigned long long> memory;
    float low,high;
    Cpu(float l,float h):memory((0x58+static_cast<size_t>(CtrlSize)*CtrlSize*4+7)/8),low(l),high(h) {
        auto o=object();*reinterpret_cast<const void **>(o)=heightfield_vtable;
        memcpy(o+0x38,"_MHK0100",8);
        *reinterpret_cast<unsigned short *>(o+0x48)=CtrlSize-1;
        *reinterpret_cast<unsigned short *>(o+0x4a)=CtrlSize-1;
        *reinterpret_cast<float *>(o+0x50)=low;*reinterpret_cast<float *>(o+0x54)=high;
        reset();
    }
    unsigned char *object(){return reinterpret_cast<unsigned char *>(memory.data());}
    unsigned *data(){return reinterpret_cast<unsigned *>(object()+0x58);}
    void reset(){for(size_t at=0;at<original_height.size();++at)data()[at]=encoded(original_height[at],low,high);}
};
static ID3D11Device *device;
static ID3D11DeviceContext *context;
static ID3D11Texture2D *staging;
static void make_texture(ID3D11Texture2D **out,DXGI_FORMAT format,const void *source) {
    D3D11_TEXTURE2D_DESC d={};d.Width=d.Height=CtrlSize;d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;
    d.Format=format;d.Usage=D3D11_USAGE_DEFAULT;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA initial={source,CtrlPitch,0};
    require(SUCCEEDED(device->CreateTexture2D(&d,&initial,out)),"fixture GPU texture creation");
}
static std::vector<float> read_gpu(ID3D11Texture2D *texture) {
    context->CopyResource(staging,texture);D3D11_MAPPED_SUBRESOURCE mapped={};
    require(SUCCEEDED(context->Map(staging,0,D3D11_MAP_READ,0,&mapped)),"independent WARP height readback");
    std::vector<float> result(original_height.size());
    for(unsigned z=0;z<CtrlSize;++z)memcpy(result.data()+static_cast<size_t>(z)*CtrlSize,
        static_cast<unsigned char *>(mapped.pData)+static_cast<size_t>(z)*mapped.RowPitch,CtrlPitch);
    context->Unmap(staging,0);return result;
}
static void upload_asset() {
    shadow_height=original_height;
    context->UpdateSubresource(height_texture,0,nullptr,original_height.data(),CtrlPitch,0);
    for(auto texture:height_work)context->UpdateSubresource(texture,0,nullptr,original_height.data(),CtrlPitch,0);
}
static void verify_box(unsigned hex,Cpu &a,Cpu &b) {
    height_cell_locked(context,hex);
    auto gpu=read_gpu(height_texture),work0=read_gpu(height_work[0]),work1=read_gpu(height_work[1]);
    Center c=center(hex);int cx=static_cast<int>(center_pixel(c.x)),cz=static_cast<int>(center_pixel(c.z));
    for(int z=cz-11;z<=cz+11;++z)for(int x=cx-11;x<=cx+11;++x) {
        size_t at=static_cast<size_t>(z)*CtrlSize+x;float expected=height_at(x,z);
        require(gpu[at]==expected && work0[at]==expected && work1[at]==expected,"asset and both GPU work textures use height_at");
        require(a.data()[at]==encoded(expected,a.low,a.high) && b.data()[at]==encoded(expected,b.low,b.high),"both CPU ranges encode the same height_at");
    }
}
static float sample(double x,double z){return height_at(center_pixel(x),center_pixel(z));}
static void set_center(unsigned hex,float value) {
    Center c=center(hex);original_height[static_cast<size_t>(center_pixel(c.z))*CtrlSize+center_pixel(c.x)]=value;
}
int main() {
    require(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context)),"real WARP device");
    original_height.assign(static_cast<size_t>(CtrlSize)*CtrlSize,800.0f);
    original_ctrl.assign(original_height.size(),0xff00ff00u);shadow_ctrl=original_ctrl;
    make_texture(&ctrl_texture,DXGI_FORMAT_B8G8R8A8_TYPELESS,original_ctrl.data());ctrl_device=device;
    make_texture(&height_texture,DXGI_FORMAT_R32_TYPELESS,original_height.data());height_device=device;
    for(auto &texture:height_work)make_texture(&texture,DXGI_FORMAT_R32_TYPELESS,original_height.data());
    height_work_count=MaxWork;
    D3D11_TEXTURE2D_DESC d={};height_texture->GetDesc(&d);d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    require(SUCCEEDED(device->CreateTexture2D(&d,nullptr,&staging)),"read-only R32 staging");
    static const unsigned fake_vtable=1;heightfield_vtable=&fake_vtable;
    Cpu a(0,6966.2f),b(-1000,7966.2f);
    heightfields[0]=a.object();heightfields[1]=b.object();
    require(height_change(20,1)==0 && height_change(20,19)==0 && height_change(20,20)==0,"cliffs never add a height delta");
    for(unsigned col: {100u,101u}) {
        unsigned hex=100*220+col;Center c=center(hex);
        // Independent neighbour construction tests all six directions in both parities.
        unsigned neighbours[6]={hex-220,hex+220,hex-1,hex+1,
            static_cast<unsigned>(static_cast<int>(hex)-1+(col%2==0?220:-220)),
            static_cast<unsigned>(static_cast<int>(hex)+1+(col%2==0?220:-220))};
        for(unsigned direction=0;direction<6;++direction) {
            clear_targets_locked();std::fill(original_height.begin(),original_height.end(),800.0f);
            unsigned hi=neighbours[direction],lo=neighbours[direction^1];
            // Opposite direction is not required: use the actual high-low vector.
            set_center(hi,1600);set_center(lo,400);a.reset();b.reset();upload_asset();
#ifndef NO_RUNTIME_LOG
            unsigned count=static_cast<unsigned>(events.size());
#endif
            mark(hex,20,1);CliffSection section=cliff_section(hex);
            require(cliff[hex] && height_delta[hex]==0 && section.hi==1600 && section.lo==400,"six adjacent centres supply high/low with correct parity");
#ifndef NO_RUNTIME_LOG
            require(events.size()==count+1 && !strcmp(events.back().name,"terrain_cliff") && events.back().a==hex && events.back().b==1200 && events.back().c==1,"one mark diagnostic for slope mode");
#endif
            Center h=center(hi),l=center(lo);double dx=h.x-l.x,dz=h.z-l.z,len=std::sqrt(dx*dx+dz*dz);dx/=len;dz/=len;
            float high=sample(c.x+dx*385,c.z+dz*385),low=sample(c.x-dx*385,c.z-dz*385);
            require(high>1580 && low<420,"high-side edge approaches hi and low-side edge approaches lo");
            float middle=sample(c.x+dx*100,c.z+dz*100)-sample(c.x-dx*100,c.z-dz*100);
            float outer=high-sample(c.x+dx*200,c.z+dz*200);
            require(middle>600 && middle>outer*3,"sigmoid concentrates the steep fall near the centre");
            auto box=hex_box(hex);
            for(unsigned z=box.top;z<box.bottom;++z)for(unsigned x=box.left;x<box.right;++x)
                require((pixel_owner(x,z)==hex)==owns_pixel(hex,x,z),"profile owner matches material owner");
            for(unsigned z=center_pixel(c.z)-11;z<=center_pixel(c.z)+11;++z)for(unsigned x=center_pixel(c.x)-11;x<=center_pixel(c.x)+11;++x)
                if(!owns_pixel(hex,x,z))require(height_at(x,z)==original_height[static_cast<size_t>(z)*CtrlSize+x],"cliff leaves every neighbouring pixel unchanged");
            verify_box(hex,a,b);
            mark(hex,1,1);verify_box(hex,a,b);
            require(!cliff[hex] && shadow_height==original_height,"original terrain restores every GPU shadow float exactly");
        }
    }
    unsigned hex=22100;Center c=center(hex);unsigned x=center_pixel(c.x),z=center_pixel(c.z);size_t at=static_cast<size_t>(z)*CtrlSize+x;
    clear_targets_locked();std::fill(original_height.begin(),original_height.end(),800.0f);a.reset();b.reset();upload_asset();
    mark(hex,20,1);
    require(height_at(x,z)==1200 && sample(c.x+300,c.z)==1200,"flat plateau centre and inner area rise by 400");
    require(sample(c.x+400,c.z)==800,"plateau outer edge returns to original height");
    unsigned transition_pixels=0;
    for(unsigned pz=z-5;pz<=z+5;++pz)for(unsigned px=x-5;px<=x+5;++px)if(owns_pixel(hex,px,pz)) {
        double dx=px*100.0-c.x,dz=pz*100.0-c.z,r=std::sqrt(dx*dx+dz*dz)/468.0;
        if(r>0.70 && r<0.82) {
            float h=height_at(px,pz);require(h>800 && h<1200,"plateau transition pixels fall sharply in 0.70..0.82 radius");++transition_pixels;
        }
    }
    require(transition_pixels>0,"actual pixel grid samples plateau transition");
#ifndef NO_RUNTIME_LOG
    require(events.back().b==0 && events.back().c==2,"flat-mode diagnostic");
#endif
    verify_box(hex,a,b);
    // A later adjacent mountain edit must update the already-marked cliff as well.
    mark(hex+1,19,1);float revised=height_at(x,z);
    require(cliff_section(hex).hi-cliff_section(hex).lo>=150 && revised!=1200,"later neighbour delta changes cliff mode and height");
    verify_box(hex+1,a,b);
    mark(hex+1,1,1);verify_box(hex+1,a,b);
    require(height_at(x,z)==1200,"removing neighbour edit restores plateau");
    // Regression: an existing east-west cliff changes direction when its north
    // neighbour rises. Some south-edge pixels are outside that neighbour's box.
    mark(hex+1,19,1);mark(hex-220,19,1);
    require(queued[hex],"later neighbour edit queues cliff owner for complete GPU profile refresh");
    auto owned=hex_box(hex);
    for(unsigned pz=owned.top;pz<owned.bottom;++pz)for(unsigned px=owned.left;px<owned.right;++px)if(owns_pixel(hex,px,pz)) {
        size_t index=static_cast<size_t>(pz)*CtrlSize+px;float h=height_at(px,pz);
        require(a.data()[index]==encoded(h,a.low,a.high) && b.data()[index]==encoded(h,b.low,b.high),"neighbour edits refresh all owned CPU pixels including opposite edge");
    }
    on_present(context);auto updated=read_gpu(height_texture);
    for(unsigned pz=owned.top;pz<owned.bottom;++pz)for(unsigned px=owned.left;px<owned.right;++px)if(owns_pixel(hex,px,pz))
        require(updated[static_cast<size_t>(pz)*CtrlSize+px]==height_at(px,pz),"Present refreshes every owned GPU cliff pixel after neighbour edit");
    mark(hex+1,1,1);mark(hex-220,1,1);verify_box(hex,a,b);
    // Fresh collision objects must reapply zero-delta cliff targets.
    a.reset();heightfields[0]=nullptr;heightfield_created(0,a.object(),heightfield_vtable);
    require(a.data()[at]==encoded(1200,a.low,a.high),"fresh CPU collision object reapplies zero-delta cliff");
    bool install=false;resync_needed=true;require(take_ui_work(install),"full sidecar resync requested");
    require(!cliff[hex] && !has_goal[hex],"resync clears omitted cliff flag");verify_box(hex,a,b);
    mark(hex,20,1);before_world_change();require(!cliff[hex] && has_goal[hex] && world_transition,"world boundary clears cliff while retaining material goal");
    mark(hex,1,1);require(!cliff[hex],"world rollback cannot revive cliff");
    require(take_ui_work(install),"world boundary requests full resync");verify_box(hex,a,b);
    mark(hex,20,1);mark(hex,3,1);require(!cliff[hex],"reconcile to another terrain clears cliff");
    mark(hex,20,20);require(!cliff[hex],"original cliff remains original geometry");
    // Boundary hexes exercise clipped neighbour lists and absence of row wrapping.
    for(unsigned edge: {0u,219u,48180u,48399u}) {
        mark(edge,20,1);CliffSection section=cliff_section(edge);
        require(section.lo==800 && section.hi==800,"map boundary only samples valid adjacent centres");
        Center e=center(edge);require(sample(e.x,e.z)==1200,"boundary plateau remains finite");
        mark(edge,1,1);
    }
    // local382 (user 2026-12-04 「바다를 평지로 바꾸면 평지가 바다보다 엄청 높아보여」): an edit that changes the kind of ground stands at
    // the height that kind has around it; floods / season cells (local=false), same-kind, water and ice targets keep height_change.
    {
        clear_targets_locked();std::fill(original_height.begin(),original_height.end(),800.0f);
        static uint8_t base[HexCount];std::fill(base,base+HexCount,static_cast<uint8_t>(1));
        for(unsigned h=0;h<HexCount;++h) {   // sea west of column 60 (bed 100), coast columns 60..62 (550), inland flats (800)
            const unsigned col=h%220;
            if(col<60) {base[h]=14;set_center(h,100);} else if(col<=62)set_center(h,550);
        }
        for(unsigned r=15;r<=45;++r)for(unsigned k=150;k<=175;++k) {base[r*220+k]=19;set_center(r*220+k,2500);}   // highland (험산 2072)
        for(unsigned r=29;r<=31;++r)for(unsigned k=165;k<=167;++k) {base[r*220+k]=1;set_center(r*220+k,2300);}   // its flat patch
        a.reset();b.reset();upload_asset();
        const unsigned shore=100*220+59,deep=100*220+20,inland=100*220+100,high=30*220+160,inside=100*220+58;
        mark(shore,1,14);require(height_delta[shore]==height_change(1,14),"before the base terrain arrives an edit keeps the median gap");
        set_base_terrain(base);
        require(std::fabs(height_delta[shore]-450.0f)<0.01f,"the base terrain recomputes the marked edit: sea -> flat next to a 550 coast stands at 550");
        mark(shore,1,14,false);require(height_delta[shore]==height_change(1,14),"a flood / season mark keeps the median gap");
        mark(shore,1,14);require(std::fabs(height_delta[shore]-450.0f)<0.01f,"sea -> flat at the coast height, not bed + 708");
        {   // local392: water made ground fills its pixels up to its level (centre 100 + 450) and lifts no pixel above it
            const Center s=center(shore);
            // te1221 round 1: a fill cell with land beside it (2 of 6 neighbours, land share 0.68) reaches the coast level at its centre
            // (the user's 「물가에서도 정상적으로 올라와」 kept, the outer cells of a filled group no longer dip); never above it
            {const float mid=sample(s.x,s.z);require(mid>300.0f && mid<=550.5f,"sea -> flat rises from the bed to the coast level, never above it (local396, te1221)");}
            require(sample(s.x+200.0,s.z)==800.0f,"a pixel above the level keeps its own height (no lip on the old bank)");
            require(std::fabs(sample(s.x+300.0,s.z)-800.0f)<0.01f && fill_on[shore],"the fill flag stays with the edit");
        }
        verify_box(shore,a,b);
        mark(deep,1,14);require(std::fabs(height_delta[deep]-450.0f)<0.01f,"open sea -> flat takes the median coast height");
        mark(high,1,19);require(std::fabs(height_delta[high]+200.0f)<0.01f,"highland -> flat takes the nearby flats (2300), not 2500 - 1286");
        mark(inland,5,1);require(height_delta[inland]==height_change(5,1),"same-kind edits keep the median gap");
        mark(inland,13,1);require(height_delta[inland]==height_change(13,1),"water targets keep the median gap");
        mark(deep,25,14);require(height_delta[deep]==height_change(25,14) && ice_flag[deep]>0,"ice keeps the ice surface");
        mark(deep,14,14);mark(inland,1,1);
        mark(shore,1,14,true,250);require(std::fabs(height_delta[shore]-700.0f)<0.01f,"the editor's own height goes on top");
        mark(shore,14,14,true,-100);require(height_delta[shore]==-100.0f && goals[shore]==RestoreOriginal && has_goal[shore],"a height alone on the original terrain");
        verify_box(shore,a,b);
        // Order does not matter: a cell the snapshot had wrong (sea) corrects itself and the edits around it.
        set_center(inside,700);base[inside]=14;set_base_terrain(base);
        mark(shore,1,14);require(std::fabs(height_delta[shore]-450.0f)<0.01f,"the snapshot's sea cell is no sample");
        mark(inside,5,1);const float first=height_delta[shore];
        require(base_terrain[inside]==1 && std::fabs(first-500.0f)<0.01f,"the corrected cell (flat, 700) joins the samples of the edit beside it");
        mark(inside,1,1,false);mark(shore,14,14);set_base_terrain(base);require(base_terrain[inside]==14,"snapshot again");
        mark(inside,5,1);mark(shore,1,14);
        require(height_delta[shore]==first,"marks in either order give the same height");
        mark(inside,1,1,false);mark(shore,14,14);set_center(inside,100);base[inside]=14;set_base_terrain(base);
        // New ground heights after the marks: the next UI work recomputes the edits.
        mark(shore,1,14);
        for(unsigned h=0;h<HexCount;++h)if(h%220>=60 && h%220<=62)set_center(h,650);
        a.reset();b.reset();upload_asset();
        heights_recompute=true;bool idle=false;require(!take_ui_work(idle),"no resync");
        require(std::fabs(height_delta[shore]-550.0f)<0.01f && !heights_recompute,"new heights recompute the edits");
        verify_box(shore,a,b);
        mark(shore,14,14);mark(deep,14,14);mark(high,19,19);
        // local385 (advisor: at a load the editor writes its tiles before its marks, so the snapshot holds the painted values and every
        // replayed mark moves a base): 2000 editor cells in one batch over a wrong snapshot give the right snapshot's heights, fast.
        std::vector<unsigned> blob;for(unsigned r=120;r<170;++r)for(unsigned k=20;k<60;++k)blob.push_back(r*220+k);
        auto target=[](unsigned h){return ((h/220)+(h%220))%3==0?19u:1u;};
        auto run=[&](bool wrong)->double {
            clear_targets_locked();a.reset();b.reset();upload_asset();
            static uint8_t snap[HexCount];memcpy(snap,base,sizeof(snap));
            if(wrong)for(unsigned h:blob)snap[h]=static_cast<uint8_t>(target(h));
            set_base_terrain(snap);
            LARGE_INTEGER f,t0,t1;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&t0);
            begin_batch();for(unsigned h:blob)mark(h,target(h),14);end_batch();
            QueryPerformanceCounter(&t1);return static_cast<double>(t1.QuadPart-t0.QuadPart)*1000.0/static_cast<double>(f.QuadPart);
        };
        const double right_ms=run(false);std::vector<float> right;for(unsigned h:blob)right.push_back(height_delta[h]);
        bool varied=false;for(float value:right)varied=varied || value!=right[0];
        require(varied,"the blob's heights differ (coast, flats, mountains)");
        const double wrong_ms=run(true);bool same=true;for(size_t i=0;i<blob.size();++i)same=same && height_delta[blob[i]]==right[i];
        require(same,"a wrong snapshot (the painted values) gives the right snapshot's heights after one batch");
        require(base_terrain[blob[0]]==14 && !batch_recompute && !batching && !batch_depth,"the batch ends clean, with the marks' originals");
        verify_box(blob.front(),a,b);verify_box(blob[blob.size()/2],a,b);verify_box(blob.back(),a,b);
        printf("{\"terrain_render_editor_batch\":{\"cells\":%u,\"right_snapshot_ms\":%.1f,\"wrong_snapshot_ms\":%.1f}}\n",static_cast<unsigned>(blob.size()),right_ms,wrong_ms);
        // Measured 2026-12-04: one batch 22-28 ms either way; the same marks one by one over the wrong snapshot 2007 ms.
        require(wrong_ms<right_ms*5.0+100.0,"a wrong snapshot costs about what the right one does (one recompute at the batch end)");
        // A batch inside a batch ends with the outer one.
        clear_targets_locked();a.reset();b.reset();upload_asset();set_base_terrain(base);
        begin_batch();begin_batch();mark(blob[0],1,14);end_batch();require(batching && batch_depth==1,"the inner end keeps the outer batch");
        end_batch();require(!batching && !batch_depth,"the outer end closes it");verify_box(blob[0],a,b);
        mark(blob[0],14,14);
    }
    clear_targets_locked();require(!cliff[hex],"target reset clears all cliff flags");
    heightfields[0]=heightfields[1]=nullptr;restore();staging->Release();context->Release();device->Release();
    printf("{\"terrain_render_cliff_checks\":%u,\"failed\":0,\"real_d3d11_warp\":true,\"gameplay_verified\":false}\n",checks);
}
