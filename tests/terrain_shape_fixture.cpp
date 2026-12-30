// te1222 (user 2026-12-22 「코드 시작」): terrain editing v3.
// Part 1 pins the pixels of the edits the older scenario files hold: heights, ground pattern and river depth of every old kind of mark are
// hashed on a synthetic map, and the hash was taken from the renderer before v3 existed (commit c9a0756d). Mock check, no game.
#define COST_SCOPE(name) do {} while(0)
#define COST_ORIG(name) do {} while(0)
#define COST_EXTRA(name) do {} while(0)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <vector>
#include <cmath>
#include <algorithm>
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
static uint8_t land[HexCount];
static std::vector<float> mask0;   // the original water mask on the height map's own grid (offset 0, scale 1)
static uint32_t mix(uint32_t v) {v^=v>>13;v*=0x5bd1e995u;v^=v>>15;return v;}
static uint32_t noise(int x,int z) {return mix(static_cast<uint32_t>(x)*73856093u^static_cast<uint32_t>(z)*19349663u);}
// Integer arithmetic only, so the hash does not hang on a math library: a river of 5 columns, plains, a mountain block, a wood, a marsh.
static void synthetic() {
    for(unsigned h=0;h<HexCount;++h) {
        const int r=static_cast<int>(h/220),c=static_cast<int>(h%220);
        unsigned t=1;
        if(c>=100 && c<=104)t=c==102?14u:13u;else if(c>=120 && c<=130)t=r%3==0?10u:8u;else if(c>=90 && c<=93)t=5;else if(c>=110 && c<=112)t=r%2?4u:3u;
        land[h]=static_cast<uint8_t>(t);
    }
    original_height.assign(static_cast<size_t>(CtrlSize)*CtrlSize,0);original_ctrl.assign(original_height.size(),0);mask0.assign(original_height.size(),0);
    for(int z=0;z<static_cast<int>(CtrlSize);++z)for(int x=0;x<static_cast<int>(CtrlSize);++x) {
        const size_t at=static_cast<size_t>(z)*CtrlSize+static_cast<size_t>(x);const unsigned o=pixel_owner(x,z),t=o<HexCount?land[o]:1u;
        const int n=static_cast<int>(noise(x/2,z/2)%64u),m=static_cast<int>(noise(x/5,z/5)%512u);
        const int h=water_terrain(t)?60+n:t==8?1100+m+n:t==10?1500+m+n:760+n+m/16;
        original_height[at]=static_cast<float>(h);mask0[at]=static_cast<float>(h+(water_terrain(t)?-1500-m:0));
        original_ctrl[at]=0xff00ff00u|(static_cast<unsigned>(material(t))<<16);
    }
    shadow_ctrl=original_ctrl;shadow_height=original_height;
}
static uint64_t fnv(uint64_t h,const void *p,size_t n) {const auto *b=static_cast<const unsigned char *>(p);for(size_t i=0;i<n;++i){h^=b[i];h*=1099511628211ull;}return h;}
struct Hashes {uint64_t height,ctrl,mask;};
static Hashes picture(unsigned r0,unsigned r1,unsigned c0,unsigned c1) {
    std::vector<unsigned> px=original_ctrl;Hashes h={14695981039346656037ull,14695981039346656037ull,14695981039346656037ull};
    for(unsigned r=r0;r<=r1;++r)for(unsigned c=c0;c<=c1;++c)write_cell(px,original_ctrl,r*220+c,cell_goal(r*220+c));
    const Center a=center(r0*220+c0),b=center(r1*220+c1);
    for(unsigned z=center_pixel(a.z);z<=center_pixel(b.z);++z)for(unsigned x=center_pixel(a.x);x<=center_pixel(b.x);++x) {
        const size_t at=static_cast<size_t>(z)*CtrlSize+x;const float v=height_at(x,z),m=v-original_height[at]+old_carve_at(x,z,mask0[at]-original_height[at]);
        h.height=fnv(h.height,&v,4);h.mask=fnv(h.mask,&m,4);h.ctrl=fnv(h.ctrl,&px[at],4);
    }
    return h;
}
static void old_marks() {
    begin_batch();
    auto put=[](unsigned r,unsigned c,unsigned t,int offset=0,unsigned flags=0,uint32_t copy=0) {const unsigned h=r*220+c;mark(h,t,land[h],true,offset,flags,copy);};
    for(unsigned c=100;c<=104;++c)put(100,c,1);                       // the river filled
    put(103,102,1);put(104,102,1,120,1);put(105,103,5,-80,2);          // single filled cells, narrow and wide edges
    for(unsigned c=121;c<=125;++c)for(unsigned r=100;r<=103;++r)put(r,c,1);   // mountain made plain
    put(106,122,1,300,16);put(107,123,8,-900,32);put(108,124,10,-2000);        // heights with the inside flat / bumpy, a deep one
    put(100,107,20);put(101,108,20,200);put(102,122,20);               // cliffs
    put(104,95,13);put(105,95,13);put(105,96,14,-100);put(106,95,12);put(107,95,24);put(108,95,21);   // land made water
    put(110,95,17);put(110,96,17);put(111,95,18,150,4);put(112,96,16,0,8);     // place pads
    put(113,95,1,0,0,((113u*220u+122u)|(static_cast<uint32_t>(static_cast<uint16_t>(-300))<<16))+1u);        // a copied cell with a level
    put(113,96,8,60,1,((114u*220u+124u)|(static_cast<uint32_t>(150)<<16))+1u);
    put(115,108,25);put(115,102,25);put(116,91,2,0,64);put(117,92,1,55);
    end_batch();
    mark(118*220+99,1,land[118*220+99]);mark(118*220+100,3,land[118*220+100],true,40);mark(119*220+101,12,land[119*220+101],false);
}
// ---- Part 2: cells with a shape of their own (terrain_shape.h, native_terrain_shape.inl)
namespace ts=terrain_shape;
static ts::Original orig;
static std::vector<uint8_t> drawn;
struct Now : ts::View {
    unsigned now(unsigned h) const override {return drawn[h];}
    float centre(unsigned h) const override {float o[7];cell_handles(h,o);return o[6];}
    float corner(unsigned id) const override {unsigned q[3];if(!ts::cells_of_corner(id,q))return 0;float o[7];cell_handles(q[0],o);for(unsigned k=0;k<6;++k)if(ts::corner_of(q[0],k)==id)return o[k];return 0;}
    bool shaped(unsigned h) const override {return terrain_render::shaped(h);}
    unsigned source(unsigned h) const override {return terrain_render::shaped(h)?ts::cell_source(shape_of(h)):h;}
};
static void apply(const ts::Change &c,uint32_t fine=0) {
    begin_batch();
    for(const auto &k:c.corner)set_corner(k.first,static_cast<int>(ts::height_word(k.second)));
    for(const auto &k:c.cell) {set_shape(k.first,ts::cell_word(k.second.centre,k.second.source,k.second.whole),fine,0);mark(k.first,drawn[k.first],land[k.first]);}
    end_batch();
}
static ts::Change paint(const std::vector<unsigned> &cells,unsigned t) {
    const ts::Change c=ts::paint(orig,Now(),cells,std::vector<uint8_t>(cells.size(),static_cast<uint8_t>(t)));for(unsigned h:cells)drawn[h]=static_cast<uint8_t>(t);return c;
}
static void fresh() {clear_targets_locked();shadow_ctrl=original_ctrl;shadow_height=original_height;drawn.assign(land,land+HexCount);set_base_terrain(land);}
static std::vector<unsigned> block(unsigned r0,unsigned r1,unsigned c0,unsigned c1) {std::vector<unsigned> v;for(unsigned r=r0;r<=r1;++r)for(unsigned c=c0;c<=c1;++c)v.push_back(r*220+c);return v;}
// What the game sees: on_present's work without a device, `per_frame` cells a turn, heights into shadow_height, the mask into `m`.
static void upload(unsigned per_frame,std::vector<float> &m) {
    if(m.empty())m=mask0;
    while(dirty_count) {
        std::vector<std::pair<unsigned,int>> done;
        for(unsigned i=0;i<per_frame && dirty_count;++i) {
            const unsigned h=dirty_hex[dirty_head];dirty_head=(dirty_head+1)%HexCount;--dirty_count;queued[h]=false;
            write_cell(shadow_ctrl,original_ctrl,h,cell_goal(h));if(shapes_live)wet_ready_locked();
            done.push_back({h,wet_refresh_locked(h)?kShoreReach:0});
        }
        for(const auto &d:done) {
            const Center c=center(d.first);const int px=static_cast<int>(std::floor(c.x/100+0.5)),pz=static_cast<int>(std::floor(c.z/100+0.5)),r=11+d.second;
            for(int z=(std::max)(0,pz-r);z<=(std::min)(2048,pz+r);++z)for(int x=(std::max)(0,px-r);x<=(std::min)(2048,px+r);++x) {
                const size_t at=static_cast<size_t>(z)*CtrlSize+static_cast<size_t>(x);shadow_height[at]=height_at(x,z);
                const float own=mask0[at]-original_height[at];const unsigned o=pixel_owner(x,z);
                const float carve_to=o<HexCount && shapes_live && near_shape[o]?carve_now(x,z,[](size_t q) {return mask0[q]-original_height[q];}):own+old_carve_at(x,z,own);
                const float offset=shadow_height[at]-original_height[at]+(carve_to-own);m[at]=offset!=0.0f?mask0[at]+offset:mask0[at];
            }
        }
    }
}
static bool same(const std::vector<float> &a,const std::vector<float> &b) {return !memcmp(a.data(),b.data(),a.size()*4);}
struct Range {double lo,mid,hi;};
static Range spread(std::vector<double> v) {std::sort(v.begin(),v.end());return v.empty()?Range{0,0,0}:Range{v[v.size()/20],v[v.size()/2],v[v.size()*19/20]};}
static void geometry() {
    for(unsigned h:{0u,219u,220u*50+7,220u*50+8,48399u,48180u})for(unsigned k=0;k<6;++k) {
        const unsigned id=ts::corner_of(h,k);const auto p=ts::corner_place(id),c=ts::centre_of(h);
        require(id<ts::Corners && std::fabs(p.x-c.x-ts::CornerX[k])<0.01 && std::fabs(p.z-c.z-ts::CornerZ[k])<0.01,"a corner stands where its cell says");
        unsigned q[3];const unsigned n=ts::cells_of_corner(id,q);bool has=false;for(unsigned i=0;i<n;++i)has=has || q[i]==h;
        require(has,"a corner knows its cells");
        const int o=ts::neighbour(h,k);if(o>=0) {unsigned shared=0;for(unsigned j=0;j<6;++j)for(unsigned i=0;i<2;++i)shared+=ts::corner_of(static_cast<unsigned>(o),j)==ts::corner_of(h,(k+i)%6)?1u:0u;require(shared==2,"neighbours share an edge");}
    }
    const float h[7]={10,20,30,40,50,60,100};
    for(unsigned k=0;k<6;++k)require(std::fabs(ts::surface(h,ts::CornerX[k],ts::CornerZ[k])-h[k])<0.01,"the surface goes through its corners");
    require(ts::surface(h,0,0)==100.0,"and its centre");
    require(ts::cell_centre(ts::cell_word(1234,77,true))==1234 && ts::cell_source(ts::cell_word(1,77,false))==77 && ts::cell_whole(ts::cell_word(1,77,true)) && !ts::cell_valid(1u<<30),"stored words");
    for(unsigned s=0;s<ts::ShapeCount;++s)for(int i=-4;i<=4;++i)require(std::fabs(ts::shape_at(s,i/4.0,0.25))<=1.05,"a shape stays inside its height difference");
}
// The height steps from pixel to pixel, as far as they stand out of the steps right before and after them (a steep slope is no step): inside a cell,
// and where one cell meets the next (both in `in`, or one of them = the rim of the group).
struct Steps {std::vector<double> inside,seam,rim;};
static Steps steps_of(const std::vector<float> &at,const std::vector<unsigned> &cells) {
    Steps s;const std::set<unsigned> in(cells.begin(),cells.end());std::set<size_t> seen;
    for(unsigned h:cells) {const D3D11_BOX b=hex_box(h);for(unsigned z=b.top;z<b.bottom;++z)for(unsigned x=b.left;x<b.right;++x) {
        const size_t i=static_cast<size_t>(z)*CtrlSize+x;if(!seen.insert(i).second)continue;
        const unsigned a=pixel_owner(x,z);
        for(int d=0;d<2;++d) {
            const unsigned o=pixel_owner(d?x:x+1,d?z+1:z);const bool ia=in.count(a)!=0,io=in.count(o)!=0;if(!ia && !io)continue;
            const size_t k=d?CtrlSize:1u;const double v=(std::max)(0.0,std::fabs(static_cast<double>(at[i])-at[i+k])-(std::max)(std::fabs(static_cast<double>(at[i-k])-at[i]),std::fabs(static_cast<double>(at[i+k])-at[i+2*k])));(a==o?s.inside:ia && io?s.seam:s.rim).push_back(v);
        }
    }}
    return s;
}
// te1222: 물가 over several cells keeps each land cell's middle, and most of the cell, above the water.
static void shores(const char *name,const std::vector<std::vector<unsigned>> &groups) {
    for(const auto &cells:groups)for(int difference:{300,-300,700}) {
        fresh();std::vector<float> m=mask0;for(unsigned h:cells)drawn[h]=1;
        ts::Change c=ts::form(Now(),cells,ts::ShapeShore,0,static_cast<float>(difference),500);
        for(auto &x:c.cell) {float h[ts::Handles];for(unsigned k=0;k<6;++k)h[k]=c.corner[ts::corner_of(x.first,k)];h[6]=x.second.centre;const std::vector<unsigned> f=ts::similar(orig,1,h,0,1);if(!f.empty())x.second.source=f[0];}   // as the editor
        apply(c);upload(1000,m);
        unsigned middles=0,wet=0,all=0;
        for(unsigned h:cells) {const Center mid=center(h);middles+=height_at(center_pixel(mid.x),center_pixel(mid.z))<450.0f;const D3D11_BOX b=hex_box(h);
            for(unsigned z=b.top;z<b.bottom;++z)for(unsigned x=b.left;x<b.right;++x)if(pixel_owner(x,z)==h) {++all;wet+=height_at(x,z)<450.0f;}}
        printf("{\"map\":\"%s\",\"shore cells\":%zu,\"difference\":%d,\"middles under water\":%u,\"wet\":%u,\"of\":%u}\n",name,cells.size(),difference,middles,wet,all);
        require(!middles,"no land cell of a shore has its middle under water");require(wet>0 && wet*3<all,"a shore is wet at its rim only");
    }
}
static void seams(const char *name,const char *what,const std::vector<unsigned> &cells,unsigned to) {   // no cell edge stands out of what is around it
    fresh();std::vector<float> m=mask0;apply(paint(cells,to));upload(1000,m);
    const Steps now=steps_of(shadow_height,cells);const Range i=spread(now.inside),s=spread(now.seam),r=spread(now.rim);
    printf("{\"map\":\"%s\",\"seams\":\"%s\",\"inside\":[%.0f,%.0f],\"between\":[%.0f,%.0f],\"rim\":[%.0f,%.0f]}\n",name,what,i.mid,i.hi,s.mid,s.hi,r.mid,r.hi);
    if(to==1u) {const Steps was=steps_of(original_height,cells);const Range a=spread(was.inside),b=spread(was.seam),c=spread(was.rim);
        printf("{\"map\":\"%s\",\"original there\":1,\"inside\":[%.0f,%.0f],\"between\":[%.0f,%.0f],\"rim\":[%.0f,%.0f]}\n",name,a.mid,a.hi,b.mid,b.hi,c.mid,c.hi);}
    fflush(stdout);
    if(strcmp(name,"shipped"))return;   // the made map's ground stands in sheer walls where two kinds meet: only the real one says anything here
    require(s.hi<=(std::max)(i.hi*1.5,40.0),"the edge between two painted cells is no step");
    // The rim folds where a mountain comes down 1400 within a cell: 99 as measured on 2026-12-22, the same at every seam width (so no mismatch of two cells).
    require(r.hi<=130.0,"nor is the edge of the painted group");
}
static void pads(unsigned city,const std::vector<unsigned> &around) {   // 성 터 on and beside cells with a shape of their own
    const auto place=[&](bool on) {begin_batch();mark(city,on?16u:drawn[city],land[city]);end_batch();};
    fresh();std::vector<float> m=mask0;apply(paint(around,8));upload(1000,m);const std::vector<float> bare=shadow_height,bare_mask=m;const std::vector<unsigned> bare_ctrl=shadow_ctrl;
    place(true);upload(5,m);require(has_goal[city] && pad_on[city],"a city on a shaped cell has flat ground");
    const Center c=center(city);const float level=height_at(center_pixel(c.x),center_pixel(c.z));
    for(int z=-2;z<=2;++z)for(int x=-2;x<=2;++x)require(std::fabs(height_at(center_pixel(c.x)+x,center_pixel(c.z)+z)-level)<12.0f,"the ground under the city is flat");
    require(level>=450.0f,"and above the water");
    const std::vector<float> first=shadow_height;
    const Steps st=steps_of(shadow_height,{city});const Range rim=spread(st.rim);const Range usual=spread(steps_of(bare,around).inside);
    printf("{\"pad\":%.0f,\"rim\":[%.0f,%.0f],\"slope_around\":[%.0f,%.0f]}\n",level,rim.mid,rim.hi,usual.mid,usual.hi);
    fflush(stdout);require(rim.hi<=(std::max)(usual.hi*2.0,60.0),"no wall around the city");
    place(false);upload(5,m);require(same(bare,shadow_height) && same(bare_mask,m) && bare_ctrl==shadow_ctrl,"the city taken away, the shape is back bit for bit");
    // the other way round: the city first, the shapes after it
    fresh();m=mask0;begin_batch();mark(city,16,land[city]);end_batch();upload(9,m);
    const ts::Change ch=paint(around,8);begin_batch();for(const auto &k:ch.corner)set_corner(k.first,static_cast<int>(ts::height_word(k.second)));
    for(const auto &k:ch.cell) {set_shape(k.first,ts::cell_word(k.second.centre,k.second.source,k.second.whole),0,0);mark(k.first,k.first==city?16u:drawn[k.first],land[k.first]);}
    end_batch();upload(9,m);
    require(pad_on[city] && std::fabs(height_at(center_pixel(c.x)+2,center_pixel(c.z))-height_at(center_pixel(c.x),center_pixel(c.z)))<12.0f,"painting around a city leaves its ground flat");
    double worst=0;for(size_t i=0;i<first.size();++i)worst=(std::max)(worst,static_cast<double>(std::fabs(first[i]-shadow_height[i])));
    printf("{\"pad_order_difference\":%.0f}\n",worst);
}
// 성 터 with cells copied from far higher (or lower) ground all around it: the copies stay as they are, and the flat ground stays flat.
static void pad_in_copies(unsigned city,unsigned from) {
    fresh();std::vector<float> m=mask0;ts::Change copy;
    for(unsigned n=0;n<6;++n) {const int q=ts::neighbour(city,n);if(q<0)continue;const unsigned h=static_cast<unsigned>(q);
        ts::Cell c;c.centre=orig.centre[from];c.source=from;c.whole=true;copy.cell[h]=c;drawn[h]=land[from];for(unsigned k=0;k<6;++k)copy.corner[ts::corner_of(h,k)]=orig.corner[ts::corner_of(from,k)];}
    apply(copy);begin_batch();mark(city,16,land[city]);end_batch();upload(1000,m);
    const Center c=center(city);const float level=height_at(center_pixel(c.x),center_pixel(c.z));float worst=0;
    for(int z=-2;z<=2;++z)for(int x=-2;x<=2;++x)worst=(std::max)(worst,std::fabs(height_at(center_pixel(c.x)+x,center_pixel(c.z)+z)-level));
    printf("{\"pad_in_copies\":%.0f,\"copied\":%.0f,\"off\":%.0f}\n",level,static_cast<double>(orig.centre[from]),worst);fflush(stdout);
    require(pad_on[city] && worst<12.0f,"the ground of a city between copied cells is flat");
    for(const auto &k:copy.cell) {const Center o=center(k.first);const int x=center_pixel(o.x),z=center_pixel(o.z);
        require(height_at(x,z)==original_height[shifted(x,z,shift_of(k.first))],"and the copies keep their source's heights");}
}
static void shapes(const char *name,unsigned river_row,unsigned river_col,const std::vector<unsigned> &mountains,const std::vector<unsigned> &river) {
    fresh();orig=ts::Original();orig.centre.resize(HexCount);orig.corner.resize(ts::Corners);orig.terrain.assign(land,land+HexCount);
    require(original_handles(orig.centre.data(),orig.corner.data()),"the original map in handles");orig.index();
    std::vector<float> m;
    // the original handles over the cell's own relief are the original
    const std::vector<unsigned> few=block(river_row,river_row+3,river_col,river_col+3);ts::Change back;
    for(unsigned h:few) {ts::Cell c;c.centre=orig.centre[h];c.source=h;back.cell[h]=c;for(unsigned k=0;k<6;++k)back.corner[ts::corner_of(h,k)]=orig.corner[ts::corner_of(h,k)];}
    apply(back);upload(1000,m);double off=0,deep=0;
    for(size_t i=0;i<m.size();++i) {off=(std::max)(off,static_cast<double>(std::fabs(shadow_height[i]-original_height[i])));deep=(std::max)(deep,static_cast<double>(std::fabs(m[i]-mask0[i]-(shadow_height[i]-original_height[i]))));}
    require(off<=0.51 && deep<=0.01,"original handles over the own relief give the original heights and river depth");
    // taken back: every bit
    begin_batch();for(const auto &c:back.corner)set_corner(c.first,-1);for(unsigned h:few) {set_shape(h,kNoShape,0,0);mark(h,land[h],land[h]);}end_batch();upload(1000,m);
    require(same(shadow_height,original_height) && same(m,mask0) && !memcmp(shadow_ctrl.data(),original_ctrl.data(),original_ctrl.size()*4),"taken back, the map is the original bit for bit");
    // mountains and a river made plain: the same twice, in any order, in small frames
    std::vector<double> centre_rise,edge_step,edge_first;
    for(const auto &cells:{mountains,river}) {
        fresh();m=mask0;const ts::Change once=paint(cells,1);apply(once);upload(1000,m);const std::vector<float> first=shadow_height,first_mask=m;const std::vector<unsigned> first_ctrl=shadow_ctrl;
        apply(paint(cells,1));upload(3,m);require(same(first,shadow_height) && same(first_mask,m) && first_ctrl==shadow_ctrl,"painting the same cells again changes nothing");
        fresh();std::vector<unsigned> turned(cells.rbegin(),cells.rend());apply(paint(turned,1));shadow_height=original_height;shadow_ctrl=original_ctrl;std::vector<float> m2=mask0;upload(2,m2);
        require(same(first,shadow_height) && same(first_mask,m2) && first_ctrl==shadow_ctrl,"the order of the cells and the size of a frame change nothing");
        for(unsigned h:cells) {const Center c=center(h);require(height_at(center_pixel(c.x),center_pixel(c.z))>450.0f,"the middle of a land cell stands above the water");}
        double worst=0;std::vector<double> steps;std::set<unsigned> in(cells.begin(),cells.end());
        for(unsigned h:cells) {const D3D11_BOX b=hex_box(h);for(unsigned z=b.top;z<b.bottom;++z)for(unsigned x=b.left;x<b.right;++x)if(in.count(pixel_owner(x,z))) {
            const double d=std::fabs(shadow_height[static_cast<size_t>(z)*CtrlSize+x]-shadow_height[static_cast<size_t>(z)*CtrlSize+x+1]);steps.push_back(d);worst=(std::max)(worst,d);}}
        const Range s=spread(steps);printf("{\"map\":\"%s\",\"painted_plain\":%u,\"pixel_step_mid\":%.0f,\"p95\":%.0f,\"max\":%.0f}\n",name,static_cast<unsigned>(cells.size()),s.mid,s.hi,worst);
        for(const auto &c:once.corner)edge_first.push_back(c.second);
        // frozen and thawed: the depth comes back
        begin_batch();for(unsigned h:cells)mark(h,13,land[h],false);end_batch();upload(50,m2);begin_batch();for(unsigned h:cells)mark(h,1,land[h]);end_batch();upload(50,m2);
        require(same(first,shadow_height) && same(first_mask,m2),"flood water that comes and goes leaves the shape and the depth");
        // a painted river (shaped cells drawn as water) that freezes: ice just over the water, then the same river again
        fresh();m2=mask0;std::vector<unsigned> wide=mountains;apply(paint(wide,14));upload(1000,m2);const std::vector<float> river_height=shadow_height,river_mask=m2;const std::vector<unsigned> river_ctrl=shadow_ctrl;
        begin_batch();for(unsigned h:wide)mark(h,25,14,false);end_batch();upload(40,m2);
        for(unsigned h:wide) {const Center c=center(h);const float v=height_at(center_pixel(c.x),center_pixel(c.z));require(v>=kIceSurface && v<kIceSurface+250.0f && ice_flag[h]>0,"ice lies just over the water of a painted river");}
        begin_batch();for(unsigned h:wide)mark(h,14,land[h]);end_batch();upload(40,m2);
        require(same(river_height,shadow_height) && same(river_mask,m2) && river_ctrl==shadow_ctrl,"a painted river thaws as it was");
        // back to the plain ground of the checks below
        fresh();m2=mask0;apply(paint(cells,1));upload(1000,m2);require(same(first,shadow_height) && same(first_mask,m2),"painted once more");
        // taken back: every bit
        begin_batch();for(const auto &c:once.corner)set_corner(c.first,-1);for(unsigned h:cells) {set_shape(h,kNoShape,0,0);mark(h,land[h],land[h]);}end_batch();upload(7,m2);
        require(same(shadow_height,original_height) && same(m2,mask0) && !memcmp(shadow_ctrl.data(),original_ctrl.data(),original_ctrl.size()*4),"a painted group taken back is the original bit for bit");
    }
    const Range e=spread(edge_first);printf("{\"map\":\"%s\",\"corner_heights\":[%.0f,%.0f,%.0f]}\n",name,e.lo,e.mid,e.hi);
    seams(name,"hills to plain",mountains,1);seams(name,"hills to high mountain",mountains,10);seams(name,"river to plain",river,1);shores(name,{{mountains[0]},mountains,river});seams(name,"hills to river",mountains,14);
    pads(mountains[mountains.size()/2],mountains);
    {unsigned high=0,low=0;const auto inland=[](unsigned h){return h/220>5 && h/220<214 && h%220>5 && h%220<214;};
     for(unsigned h=0;h<HexCount;++h)if(inland(h)) {if(!high || orig.centre[h]>orig.centre[high])high=h;if(land[h]==1 && (!low || orig.centre[h]<orig.centre[low]))low=h;}
     pad_in_copies(mountains[mountains.size()/2],high);pad_in_copies(mountains[mountains.size()/2],low);}
    // a whole copy: its pixels are the source's
    fresh();m=mask0;ts::Change copy;const std::vector<unsigned> to=block(river_row,river_row+2,river_col+20,river_col+22);
    for(unsigned h:to) {const unsigned s=h-20;ts::Cell c;c.centre=orig.centre[s];c.source=s;c.whole=true;copy.cell[h]=c;drawn[h]=land[s];for(unsigned k=0;k<6;++k)copy.corner[ts::corner_of(h,k)]=orig.corner[ts::corner_of(s,k)];}
    apply(copy);upload(5,m);
    for(unsigned h:to) {const Shift s=shift_of(h);const D3D11_BOX b=hex_box(h);for(unsigned z=b.top;z<b.bottom;++z)for(unsigned x=b.left;x<b.right;++x)if(pixel_owner(x,z)==h) {
        const size_t at=static_cast<size_t>(z)*CtrlSize+x,q=shifted(x,z,s);require(shadow_height[at]==original_height[q],"a copied cell shows its source's heights unchanged");}}
    // flat: the relief inside goes as well, and a raised group moves once
    fresh();m=mask0;const unsigned mid=mountains[mountains.size()/2];const std::vector<unsigned> seven={mid,mid+1,mid+220};
    apply(ts::level(Now(),seven,1000),ts::fine_word(0,ts::SeamNormal));upload(100,m);
    {const Center c=center(mid);for(int z=-1;z<=1;++z)for(int x=-1;x<=1;++x)require(std::fabs(height_at(center_pixel(c.x)+x,center_pixel(c.z)+z)-1000.0f)<1.0f,"평평하게 leaves no bumps inside the cell");}
    const float before=Now().centre(mid);apply(ts::move(Now(),{mid,mid,mid},100));require(std::fabs(Now().centre(mid)-before-100)<1.0f,"a cell listed three times moves once");
    apply(ts::move(Now(),{mid},-3000));require(Now().centre(mid)>=ts::LandFloor,"a land cell's middle never sinks");
}
static void real(const char *dir,const char *map_file) {   // the shipped maps, when their dumps are there
    auto read=[](const std::string &path,void *to,size_t bytes) {FILE *f=nullptr;if(fopen_s(&f,path.c_str(),"rb") || !f)return false;const bool ok=fread(to,1,bytes,f)==bytes;fclose(f);return ok;};
    std::vector<unsigned char> tiles(4+HexCount*16);const std::string d=dir;std::vector<float> sea(static_cast<size_t>(MaskSize)*MaskSize);
    if(!read(d+"/terrain_height.bin",original_height.data(),original_height.size()*4) || !read(d+"/terrain_ctrl.bin",original_ctrl.data(),original_ctrl.size()*4) ||
        !read(d+"/terrain_mask.bin",sea.data(),sea.size()*4) || !read(map_file,tiles.data(),tiles.size())) {printf("{\"shipped_maps\":\"not here, skipped\"}\n");return;}
    for(unsigned h=0;h<HexCount;++h)land[h]=tiles[4+h*16+4];
    mask0=original_height;for(unsigned z=0;z<MaskSize;++z)for(unsigned x=0;x<MaskSize;++x)mask0[static_cast<size_t>(z+1)*CtrlSize+x+1]=sea[static_cast<size_t>(z)*MaskSize+x];
    originals=ts::Original();clear_targets_locked();
    std::vector<unsigned> hills,water;unsigned rr=60,rc=60;
    for(unsigned r=40;r<180 && hills.empty();++r)for(unsigned c=40;c<170;++c) {bool ok=true;for(unsigned h:block(r,r+5,c,c+5))ok=ok && ts::kind(land[h])==ts::Mountain && land[h]<20;if(ok) {hills=block(r+1,r+3,c+1,c+4);break;}}
    for(unsigned r=60;r<180 && water.empty();++r)for(unsigned c=60;c<150;++c)if(land[r*220+c]==14 && land[(r+1)*220+c]==14 && land[(r-1)*220+c]==1 && land[(r+3)*220+c]!=14) {water={r*220+c,(r+1)*220+c,r*220+c+1};rr=r;rc=c;break;}
    require(!hills.empty() && !water.empty(),"test ground on the shipped map");
    shapes("shipped",rr,rc,hills,water);
    LARGE_INTEGER f,a,b;QueryPerformanceFrequency(&f);std::vector<float> m=mask0;fresh();
    QueryPerformanceCounter(&a);const std::vector<unsigned> big=block(100,119,100,119);apply(paint(big,1));QueryPerformanceCounter(&b);
    const double set=1000.0*static_cast<double>(b.QuadPart-a.QuadPart)/static_cast<double>(f.QuadPart);QueryPerformanceCounter(&a);upload(64,m);QueryPerformanceCounter(&b);
    printf("{\"shipped\":\"400 cells\",\"paint_ms\":%.1f,\"upload_ms\":%.1f}\n",set,1000.0*static_cast<double>(b.QuadPart-a.QuadPart)/static_cast<double>(f.QuadPart));
}
int main(int argc,char **argv) {
    synthetic();set_base_terrain(land);
    for(unsigned h=0;h<HexCount;h+=997)require(original_height[center_pixel(center(h).z)*static_cast<size_t>(CtrlSize)+center_pixel(center(h).x)]==height_at(center_pixel(center(h).x),center_pixel(center(h).z)),"an unedited map is the original");
    old_marks();
    const Hashes old=picture(96,122,86,130);
    if(argc>1 && !strcmp(argv[1],"--print")) {printf("height %016llx ctrl %016llx mask %016llx\n",static_cast<unsigned long long>(old.height),static_cast<unsigned long long>(old.ctrl),static_cast<unsigned long long>(old.mask));return 0;}
    require(old.height==0xbbccde39fb92c848ull,"the old marks' heights are the ones of c9a0756d");
    require(old.ctrl==0xdb5f9d6800f445d8ull,"the old marks' ground pattern is the one of c9a0756d");
    require(old.mask==0x5c1ad2012b119ee8ull,"the old marks' river depth is the one of c9a0756d");
    geometry();
    shapes("made",100,99,block(100,103,122,126),block(100,103,100,104));
    if(argc>2)real(argv[1],argv[2]);
    printf("{\"fixture\":\"terrain_shape\",\"checks\":%u,\"height\":\"%016llx\",\"ctrl\":\"%016llx\",\"mask\":\"%016llx\"}\n",checks,
        static_cast<unsigned long long>(old.height),static_cast<unsigned long long>(old.ctrl),static_cast<unsigned long long>(old.mask));
    return 0;
}
