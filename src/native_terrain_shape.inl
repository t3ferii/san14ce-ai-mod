// te1222 terrain editing v3 (user 2026-12-22 「코드 시작」, docs/TERRAIN_EDIT_V3_PROPOSAL.md 11): the part of the terrain renderer that draws
// cells holding a shape of their own (terrain_shape.h: six shared corners, a centre, the original cell their fine relief comes from).
// Included inside namespace terrain_render by native_terrain_render.inl, after the older rules. A cell without a shape, whose corners and
// neighbours hold none, keeps the older result bit for bit (bent[] is false there), so old scenario files look as before.
//   height = S + the fine relief. S = the surface through the handles of the pixel's cell. The relief of a shaped cell is the original
//   heights minus the original surface at the same place of its source cell, times its roughness; of any other cell the older height minus
//   the surface through the older heights. The reliefs of neighbouring cells meet inside the seam width.
//   A whole copy (원작 지형 복사) shows its source's pixels unchanged; only the cells outside it bend toward them.
// All functions: ctrl_lock held.
static float old_height_at(unsigned px,unsigned pz);
static float old_carve_at(unsigned px,unsigned pz,float original_carve);
static bool shaped(unsigned hex) {return shape_word[hex]!=0;}
static uint32_t shape_of(unsigned hex) {return shape_word[hex]&0x3FFFFFFFu;}
static bool whole(unsigned hex) {return shaped(hex) && terrain_shape::cell_whole(shape_of(hex)) && !(has_goal[hex] && pad_on[hex]);}
static bool originals_ready_locked() {   // the original map in handles, made when the first shape needs it
    if(original_height.empty())return false;
    if(originals.ready())return true;
    auto at=[](unsigned x,unsigned z) {return static_cast<double>(original_height[static_cast<size_t>(z)*CtrlSize+x]);};
    originals.centre.resize(terrain_shape::Hexes);originals.corner.assign(terrain_shape::Corners,0.0f);
    for(unsigned h=0;h<HexCount;++h) {const auto p=terrain_shape::centre_of(h);originals.centre[h]=terrain_shape::sampled(at,p.x,p.z);}
    for(unsigned c=0;c<terrain_shape::Corners;++c)if(terrain_shape::corner_valid(c)) {const auto p=terrain_shape::corner_place(c);originals.corner[c]=terrain_shape::sampled(at,p.x,p.z);}
    originals.terrain.assign(terrain_shape::Hexes,0);   // the renderer never searches for similar cells
    return true;
}
// The heights the older rules give at the handles, kept until an older mark near them changes. Several threads may ask at once (map1223-69,
// spread): each works out the same value, so the kept one is read and written whole and the last writer changes nothing.
static float left_read(const float &v) {return *const_cast<const volatile float *>(&v);}
// map1223-80: true = nothing was worked out since every older height was forgotten, so forgetting again has nothing to do. A load marks
// 40,000 cells and each forgot 49 cells and their corners (0.08 s).
static volatile bool left_clean;static unsigned left_forgets;
static float left_keep(float &v,float now) {if(left_clean)left_clean=false;*const_cast<volatile float *>(&v)=now;return now;}
static float left_centre(unsigned hex) {
    if(original_height.empty())return 0;
    float &v=left_centres[hex];const float known=left_read(v);if(known>=-1.0e20f)return known;
    const auto p=terrain_shape::centre_of(hex);return left_keep(v,terrain_shape::sampled([](unsigned x,unsigned z) {return static_cast<double>(old_height_at(x,z));},p.x,p.z));
}
static float left_corner(unsigned id) {
    if(original_height.empty())return 0;
    float &v=left_corners[id];const float known=left_read(v);if(known>=-1.0e20f)return known;
    const auto p=terrain_shape::corner_place(id);return left_keep(v,terrain_shape::sampled([](unsigned x,unsigned z) {return static_cast<double>(old_height_at(x,z));},p.x,p.z));
}
static void forget_all_left_locked();
static void forget_left_locked(unsigned hex) {
    if(!shapes_live || left_clean)return;
    if(batch_depth && ++left_forgets>=8192) {forget_all_left_locked();return;}
    const int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);
    for(int r=row-3;r<=row+3;++r)for(int k=col-3;k<=col+3;++k)if(r>=0 && r<220 && k>=0 && k<220) {
        const unsigned h=static_cast<unsigned>(r*220+k);left_centres[h]=kUnknown;for(unsigned i=0;i<6;++i)left_corners[terrain_shape::corner_of(h,i)]=kUnknown;
    }
}
static void forget_all_left_locked() {std::fill(left_centres.begin(),left_centres.end(),kUnknown);std::fill(left_corners.begin(),left_corners.end(),kUnknown);left_forgets=0;left_clean=true;}
static float corner_now(unsigned id) {   // a place's flat ground first, then the stored height, else the older one
    if(any_pads) {
        unsigned q[3],in=0;float sum=0;const unsigned n=terrain_shape::cells_of_corner(id,q);
        for(unsigned i=0;i<n;++i)if(has_goal[q[i]] && pad_on[q[i]]) {sum+=pad_level[q[i]];++in;}
        if(in)return sum/static_cast<float>(in);
    }
    return corner_set[id]>=0?static_cast<float>(corner_set[id]):left_corner(id);
}
static float centre_now(unsigned hex) {
    if(has_goal[hex] && pad_on[hex])return pad_level[hex];
    return shaped(hex)?terrain_shape::cell_centre(shape_of(hex)):left_centre(hex);
}
static void handles_locked(unsigned hex,float out[7]) {for(unsigned k=0;k<6;++k)out[k]=corner_now(terrain_shape::corner_of(hex,k));out[6]=centre_now(hex);}
static void touch_locked(unsigned hex) {   // does this cell's picture differ from the older rules?
    bool on=shaped(hex);
    for(unsigned k=0;k<6 && !on;++k)on=corner_set[terrain_shape::corner_of(hex,k)]>=0;
    for(unsigned n=0;n<6 && !on;++n) {const int q=terrain_shape::neighbour(hex,n);on=q>=0 && shaped(static_cast<unsigned>(q));}
    bent[hex]=on;
    bool sunk=false;
    if(shaped(hex) && !whole(hex)) {float h[7];handles_locked(hex,h);for(float v:h)sunk=sunk || v<500.0f;}
    may_sink[hex]=sunk;
}
static Shift shift_of(unsigned hex) {   // whole pixels from a cell to its source: heights, ground pattern and river depth use the same step
    const uint32_t s=terrain_shape::cell_source(shape_of(hex));if(s>=HexCount || s==hex)return {0,0};
    const Center a=center(hex),b=center(s);return {static_cast<int>(std::lround((b.x-a.x)/100.0)),static_cast<int>(std::lround((b.z-a.z)/100.0))};
}
static size_t shifted(unsigned px,unsigned pz,Shift s,unsigned *qx,unsigned *qz) {
    const int x=std::clamp(static_cast<int>(px)+s.x,0,static_cast<int>(CtrlSize)-1),z=std::clamp(static_cast<int>(pz)+s.z,0,static_cast<int>(CtrlSize)-1);
    if(qx)*qx=static_cast<unsigned>(x);
    if(qz)*qz=static_cast<unsigned>(z);
    return static_cast<size_t>(z)*CtrlSize+static_cast<size_t>(x);
}
static double fine_relief(unsigned hex,unsigned px,unsigned pz) {   // the original minus the original surface, at the source
    if(terrain_shape::cell_source(shape_of(hex))>=HexCount || !originals.ready())return 0.0;
    unsigned x,z;const size_t at=shifted(px,pz,shift_of(hex),&x,&z);const unsigned o=pixel_owner(x,z);if(o>=HexCount)return 0.0;
    float h[7];originals.handles(o,h);const Center c=center(o);
    return original_height[at]-terrain_shape::surface(h,x*100.0-c.x,z*100.0-c.z);
}
static unsigned fine_of(unsigned hex) {return shape_fine[hex]?shape_fine[hex]:terrain_shape::FineNormal;}
static double ease(double t) {t=t<0?0:t>1?1:t;return t*t*(3.0-2.0*t);}
// The cells that have a say at a pixel: its owner with weight 1, a neighbour with ease(1 - distance to the shared edge / seam width).
// A whole copy is one-sided: inside it nothing else counts, outside it bends the ground toward itself (`pull`).
struct Say {unsigned hex;double weight;bool copy;};
static unsigned says_at(unsigned owner,unsigned px,unsigned pz,Say out[7]) {
    unsigned count=0;const bool copied=whole(owner);out[count++]={owner,1.0,copied};
    const bool flat=has_goal[owner] && pad_on[owner];   // the ground of a place gives way to a copy only in its last pixel: the copy does not move, and the middle has to stay flat
    const Center c=center(owner);const double x=px*100.0,z=pz*100.0,own=(x-c.x)*(x-c.x)+(z-c.z)*(z-c.z);
    const double width=terrain_shape::SeamWidth[terrain_shape::fine_seam(fine_of(owner))];
    for(unsigned n=0;n<6;++n) {
        const int q=terrain_shape::neighbour(owner,n);if(q<0)continue;
        const unsigned h=static_cast<unsigned>(q);const bool copy=whole(h);if(copied && !copy)continue;
        const Center o=center(h);const double edge=((x-o.x)*(x-o.x)+(z-o.z)*(z-o.z)-own)/(2.0*RowHeight);
        const double w=copy && !copied?(flat?80.0:(std::max)(width,260.0)):0.5*(width+terrain_shape::SeamWidth[terrain_shape::fine_seam(fine_of(h))]);
        if(edge>=w)continue;
        out[count++]={h,ease(1.0-edge/w),copy};
    }
    return count;
}
static float shape_height(unsigned owner,unsigned px,unsigned pz) {
    float h[7];handles_locked(owner,h);const Center c=center(owner);const double dx=px*100.0-c.x,dz=pz*100.0-c.z,s=terrain_shape::surface(h,dx,dz);
    Say says[7];const unsigned count=says_at(owner,px,pz,says);const bool copied=says[0].copy;
    bool left_known=false;double left=0,sum=0,weight=0,copy_sum=0,copy_weight=0,pull=0,calm=0;
    const bool flat=has_goal[owner] && pad_on[owner];   // the ground of a place: no neighbour's relief comes in, and theirs fades out toward it (`calm`)
    for(unsigned i=0;i<count;++i) {
        const unsigned q=says[i].hex;
        if(says[i].copy) {const double v=original_height[shifted(px,pz,shift_of(q))];copy_sum+=says[i].weight*v;copy_weight+=says[i].weight;pull=(std::max)(pull,says[i].weight);continue;}
        if(flat)continue;
        if(has_goal[q] && pad_on[q]) {calm=(std::max)(calm,says[i].weight);continue;}
        double relief=0;
        if(shaped(q))relief=fine_relief(q,px,pz)*terrain_shape::fine_rough(fine_of(q))/static_cast<double>(terrain_shape::RoughNormal);
        else {
            if(!left_known) {float l[7];for(unsigned k=0;k<6;++k)l[k]=left_corner(terrain_shape::corner_of(owner,k));l[6]=left_centre(owner);left=old_height_at(px,pz)-terrain_shape::surface(l,dx,dz);left_known=true;}
            relief=left;
        }
        sum+=says[i].weight*relief;weight+=says[i].weight;
    }
    double value=weight>0?s+sum/weight*(1.0-calm):s;
    if(copy_weight>0) {const double v=copy_sum/copy_weight;value=copied?v:value+pull*(v-value);}
    if(ice_flag[owner]>0)value=(std::max)(value,static_cast<double>(kIceSurface));
    return static_cast<float>(value<0?0:value);
}
static float height_at(unsigned px,unsigned pz) {
    if(!shapes_live)return old_height_at(px,pz);
    const unsigned owner=pixel_owner(px,pz);
    return owner<HexCount && bent[owner]?shape_height(owner,px,pz):old_height_at(px,pz);
}
// ---- ground pattern
static int hand_material(int x,int z,unsigned owner) {   // 바닥 무늬 painted by hand: -1 none
    if(!hand_live || x<0 || z<0 || x>=static_cast<int>(CtrlSize) || z>=static_cast<int>(CtrlSize))return -1;
    if(!dabs.empty()) {
        const uint32_t w=dabs[static_cast<size_t>(z/2)*terrain_shape::DabWide+static_cast<size_t>(x/3)];
        if(w)if(const unsigned v=terrain_shape::paint_field(w,static_cast<unsigned>((z%2)*3+x%3)))return static_cast<int>(v)-1;
    }
    if(owner<HexCount && cell_paint[owner]) {
        const Center c=center(owner);if(const unsigned v=terrain_shape::paint_field(cell_paint[owner],terrain_shape::triangle_of(x*100.0-c.x,z*100.0-c.z)))return static_cast<int>(v)-1;
    }
    return -1;
}
static bool land_drawn(unsigned hex) {return !water_terrain(has_goal[hex]?mark_terrain[hex]:base_terrain[hex]);}
// map1223-72: while a whole map is drawn, the heights worked out for it already (the same values; NaN = not that pixel). A shore pixel asks for up
// to 25 of them, and each was worked out again.
static const float *drawn_heights;
static bool sunken(unsigned owner,int x,int z) {   // a land cell's pixel that its shape put under the water
    if(original_height.empty())return false;   // map1223-63: between a height asset going and the next one there is no ground to compare
    if(owner>=HexCount || !may_sink[owner] || !land_drawn(owner) || (has_goal[owner] && pad_on[owner]))return false;
    const bool own=!has_goal[owner] || goals[owner]==RestoreOriginal;
    if(own && original_height[static_cast<size_t>(z)*CtrlSize+static_cast<size_t>(x)]<terrain_shape::WaterLevel)return false;   // it always was
    if(drawn_heights) {const float h=drawn_heights[static_cast<size_t>(z)*CtrlSize+static_cast<size_t>(x)];if(h==h)return h<terrain_shape::WaterLevel;}
    return height_at(static_cast<unsigned>(x),static_cast<unsigned>(z))<terrain_shape::WaterLevel;
}
static bool goes_with(int ground,int seen) {   // the original's own speckles and rims of a ground
    return seen==ground || (ground==1 && seen==13) || (ground==2 && seen==11) || (ground==7 && seen==12) || (ground==8 && seen==16);
}
static unsigned patterned(unsigned hex,int goal,unsigned x,unsigned z) {   // the painted ground with the source cell's pattern (길가, 자갈 ...)
    const unsigned pure=0xff00ff00u|(static_cast<unsigned>(goal)<<16);
    if(!shaped(hex) || terrain_shape::cell_source(shape_of(hex))>=HexCount)return pure;
    const unsigned v=original_ctrl[shifted(x,z,shift_of(hex))];
    if(mark_terrain[hex]>=15 && mark_terrain[hex]<=18 && static_cast<int>((v>>16)&0xFFu)!=kWaterMaterial)return v;   // map1223-61: a place shows its source's whole picture
    return goes_with(goal,static_cast<int>((v>>16)&0xFFu)) && (!(v&0xFFu) || goes_with(goal,static_cast<int>((v>>8)&0xFFu)))?v:pure;
}
static unsigned with_hand(unsigned v,int x,int z,unsigned owner) {   // the painted pattern over it; its rim mixes in one pixel around
    if(!hand_live)return v;
    const int here=hand_material(x,z,owner);
    if(here>=0)v=0xff00ff00u|(static_cast<unsigned>(here)<<16);
    static constexpr int step[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
    for(const auto &s:step) {
        const int qx=x+s[0],qz=z+s[1];if(qx<0 || qz<0 || qx>=static_cast<int>(CtrlSize) || qz>=static_cast<int>(CtrlSize))continue;
        const int m=hand_material(qx,qz,ctrl_owner(qx,qz));
        if(m>=0 && m!=static_cast<int>((v>>16)&0xFFu))return 0xff000000u|(v&0xff0000u)|(static_cast<unsigned>(m)<<8)|kShoreMix;
    }
    return v;
}
// ---- river depth. The sides are the water and the land of the ground pattern (material 9), without the season's paint and the hand-painted
// pattern: a frozen river or gravel on its bed keeps its depth.
static bool wet_original(size_t at) {return ((original_ctrl[at]>>16)&0xFFu)==static_cast<unsigned>(kWaterMaterial);}
static bool wet_drawn(unsigned owner,unsigned x,unsigned z) {
    const size_t at=static_cast<size_t>(z)*CtrlSize+x;if(owner>=HexCount)return wet_original(at);
    if(whole(owner))return wet_original(shifted(x,z,shift_of(owner)));
    const int goal=has_goal[owner]?goals[owner]:RestoreOriginal;
    if(goal==kWaterMaterial)return true;
    return (goal==RestoreOriginal && wet_original(at)) || sunken(owner,static_cast<int>(x),static_cast<int>(z));
}
constexpr unsigned kShoreReach=10;
static bool wet_refresh_locked(unsigned hex) {   // after a cell's pixels were written: did its water move?
    if(!shapes_live || wet_now.empty())return false;
    const D3D11_BOX box=ctrl_box(hex);bool changed=false;
    for(unsigned z=box.top;z<box.bottom;++z)for(unsigned x=box.left;x<box.right;++x)if(ctrl_owns(hex,static_cast<int>(x),static_cast<int>(z))) {
        unsigned char &w=wet_now[static_cast<size_t>(z)*CtrlSize+x];const unsigned char v=wet_drawn(hex,x,z)?1:0;
        if(w!=v) {w=v;changed=true;}
    }
    if(changed) {   // the kept distances that could have seen those pixels
        const unsigned l=box.left>kShoreReach?box.left-kShoreReach:0,t=box.top>kShoreReach?box.top-kShoreReach:0,r=(std::min)(CtrlSize,box.right+kShoreReach),b=(std::min)(CtrlSize,box.bottom+kShoreReach);
        for(unsigned z=t;z<b;++z)memset(&shore_drawn[static_cast<size_t>(z)*CtrlSize+l],0,r-l);
    }
    return changed;
}
template<class Wet> float shore_distance(std::vector<unsigned char> &kept_at,const Wet &is_wet,int x,int z) {   // pixels to the other side, + on land, - in water, at most kShoreReach
    volatile unsigned char &place=kept_at[static_cast<size_t>(z)*CtrlSize+static_cast<size_t>(x)];unsigned char known=place;   // as left_centre: several threads, one value. squared distance, the top bit = water; 0 = not worked out
    if(!known) {
        const bool here=is_wet(x,z);constexpr int reach=static_cast<int>(kShoreReach);int best=reach*reach;
        for(int ring=1;ring<=reach && ring*ring<best;++ring)for(int dz=-ring;dz<=ring;++dz) {
            const int step=std::abs(dz)==ring?1:2*ring;
            for(int dx=-ring;dx<=ring;dx+=step) {
                const int qx=x+dx,qz=z+dz,d=dx*dx+dz*dz;
                if(d<best && qx>=0 && qz>=0 && qx<static_cast<int>(CtrlSize) && qz<static_cast<int>(CtrlSize) && is_wet(qx,qz)!=here)best=d;
            }
        }
        known=static_cast<unsigned char>(best|(here?128:0));place=known;
    }
    const float d=std::sqrt(static_cast<float>(known&127));return known&128?-d:d;
}
// map1223-72: shore_distance of every pixel at once, the same numbers: how far the other side lies in each row, then the nearest of the 21 rows. One by
// one a pixel far from any shore looked at 440 others, most of the time a whole map took. wet: 1 = water.
static void shore_all(std::vector<unsigned char> &kept_at,const std::vector<unsigned char> &wet) {
    constexpr int reach=static_cast<int>(kShoreReach),size=static_cast<int>(CtrlSize);constexpr unsigned char none=static_cast<unsigned char>(kShoreReach);
    std::vector<unsigned char> to[2];   // [0] to the nearest land, [1] to the nearest water of the row, at most `none`
    try {for(auto &v:to)v.resize(wet.size());} catch(...) {return;}   // one by one then
    spread(CtrlSize,[&](unsigned z) {
        const unsigned char *w=wet.data()+static_cast<size_t>(z)*CtrlSize;
        for(unsigned side=0;side<2;++side) {
            unsigned char *d=to[side].data()+static_cast<size_t>(z)*CtrlSize;unsigned char run=none;
            for(int x=0;x<size;++x) {run=(w[x]!=0)==(side!=0)?static_cast<unsigned char>(0):run<none?static_cast<unsigned char>(run+1):none;d[x]=run;}
            run=none;for(int x=size-1;x>=0;--x) {run=(w[x]!=0)==(side!=0)?static_cast<unsigned char>(0):run<none?static_cast<unsigned char>(run+1):none;if(run<d[x])d[x]=run;}
        }
    });
    spread(CtrlSize,[&](unsigned row) {
        const int z=static_cast<int>(row);unsigned char best[2][CtrlSize];memset(best,reach*reach,sizeof(best));
        for(int q=(std::max)(0,z-reach+1);q<=(std::min)(size-1,z+reach-1);++q)for(unsigned side=0;side<2;++side) {
            const unsigned char *d=to[side].data()+static_cast<size_t>(q)*CtrlSize;unsigned char *b=best[side];const int dz=(q-z)*(q-z);
            for(int x=0;x<size;++x) {const int v=d[x]*d[x]+dz;b[x]=static_cast<unsigned char>(v<b[x]?v:b[x]);}
        }
        const unsigned char *w=wet.data()+static_cast<size_t>(row)*CtrlSize;unsigned char *k=kept_at.data()+static_cast<size_t>(row)*CtrlSize;
        for(int x=0;x<size;++x)k[x]=w[x]?static_cast<unsigned char>(best[0][x]|128):best[1][x];
    });
}
// map1223-72 (user 「그런데 렉같은게 있어.. 부드럽게 불러오고 싶은데」): a whole map's cells side by side. A cell inside the map writes only pixels no
// other cell has; the rim's keep their order, as in bulk_locked. moved[i]: cells[i]'s water is not where it was.
static void wet_refresh_all_locked(const std::vector<unsigned short> &cells,std::vector<unsigned char> &moved) {
    constexpr unsigned kPart=64;const unsigned count=static_cast<unsigned>(cells.size());moved.assign(count,0);
    if(!shapes_live || wet_now.empty())return;
    spread((count+kPart-1)/kPart,[&](unsigned i) {for(unsigned k=i*kPart;k<count && k<(i+1)*kPart;++k)if(!outer_cell(cells[k]))moved[k]=wet_refresh_locked(cells[k])?1:0;});
    for(unsigned k=0;k<count;++k)if(outer_cell(cells[k]))moved[k]=wet_refresh_locked(cells[k])?1:0;
}
static bool wet_ready_locked() {   // every cell's drawn water; needs both assets. true = worked out just now
    if(!wet_now.empty() || original_ctrl.empty() || original_height.empty())return false;
    shore_drawn.assign(original_ctrl.size(),0);shore_first.assign(original_ctrl.size(),0);wet_now.resize(original_ctrl.size());for(size_t i=0;i<wet_now.size();++i)wet_now[i]=wet_original(i)?1:0;
    shore_all(shore_first,wet_now);   // still the original water
    std::vector<unsigned short> cells;std::vector<unsigned char> moved;
    for(unsigned h=0;h<HexCount;++h)if(has_goal[h] || bent[h])cells.push_back(static_cast<unsigned short>(h));
    wet_refresh_all_locked(cells,moved);return true;
}
// The mask minus the ground at a pixel. carve0(at) = the original one. Where the shore lies as far away as at the source, the source's own
// depth stays (exactly); where it moved, the measured shore profile takes over.
template<class Carve> float carve_now(unsigned px,unsigned pz,const Carve &carve0) {
    const size_t at=static_cast<size_t>(pz)*CtrlSize+px;const float own=carve0(at);
    const unsigned owner=shapes_live?pixel_owner(px,pz):HexCount;
    if(owner>=HexCount || wet_now.empty() || !near_shape[owner])return own+old_carve_at(px,pz,own);
    const float now=shore_distance(shore_drawn,[](int x,int z) {return wet_now[static_cast<size_t>(z)*CtrlSize+static_cast<size_t>(x)]!=0;},static_cast<int>(px),static_cast<int>(pz));
    auto from=[&](Shift s)->double {
        unsigned x,z;const size_t q=shifted(px,pz,s,&x,&z);
        const float then=shore_distance(shore_first,[](int a,int b) {return wet_original(static_cast<size_t>(b)*CtrlSize+static_cast<size_t>(a));},static_cast<int>(x),static_cast<int>(z));
        const float have=carve0(q);if(then==now)return have;
        const double same=1.0-(std::min)(std::fabs(static_cast<double>(now)-then)/3.0,1.0);
        return same*have+(1.0-same)*shore_profile(now<0,std::fabs(now));
    };
    Say says[7];const unsigned count=says_at(owner,px,pz,says);double sum=0,weight=0,copy_sum=0,copy_weight=0,pull=0;
    if(count==1 && !shaped(owner) && !has_goal[owner])return static_cast<float>(from({0,0}));
    for(unsigned i=0;i<count;++i) {
        const unsigned q=says[i].hex;double v;
        if(says[i].copy) {copy_sum+=says[i].weight*from(shift_of(q));copy_weight+=says[i].weight;pull=(std::max)(pull,says[i].weight);continue;}
        if(shaped(q))v=from(shift_of(q));
        else if(has_goal[q] && goals[q]!=RestoreOriginal)v=own+old_carve_at(px,pz,own);
        else v=from({0,0});
        sum+=says[i].weight*v;weight+=says[i].weight;
    }
    double value=weight>0?sum/weight:own;
    if(copy_weight>0) {const double v=copy_sum/copy_weight;value=says[0].copy?v:value+pull*(v-value);}
    return static_cast<float>(value);
}
// ---- the calls of terrain_edit (begin_batch .. end_batch around them)
static bool shapes_room_locked() {   // the arrays, once; false = no memory, the cells then keep the older rules
    if(shapes_live)return true;
    try {
        left_centres.assign(HexCount,kUnknown);left_corners.assign(terrain_shape::Corners,kUnknown);
        if(corner_set.empty())corner_set.assign(terrain_shape::Corners,static_cast<short>(-1));
        shapes_live=true;return true;
    } catch(...) {return false;}
}
static unsigned char redraw_due[HexCount];static bool touches_due;   // map1223-80: in a batch a cell is noted here too, a corner or shape asked for the same 25 cells again and again
static void redraw_rings_locked(unsigned hex) {
    const int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);
    for(int r=row-2;r<=row+2;++r)for(int k=col-2;k<=col+2;++k)if(r>=0 && r<220 && k>=0 && k<220)enqueue_locked(static_cast<unsigned>(r*220+k));
}
static void redraw_note_locked(unsigned hex) {   // the queue keeps its order (pixels of the map's rim belong to two cells); the heights wait for redraws_settle_locked
    if(!redraw_due[hex])redraw_rings_locked(hex);
    redraw_due[hex]=(std::max)(redraw_due[hex],static_cast<unsigned char>(season_cause?1:2));touches_due=true;
}
static void redraw_around_locked(unsigned hex) {   // the cell and its six neighbours: heights; two rings: ground pattern and river depth
    if(batch_depth) {redraw_note_locked(hex);return;}
    const bool outer=batching;batching=true;
    cpu_or_stamp_locked(hex);for(unsigned n=0;n<6;++n) {const int q=terrain_shape::neighbour(hex,n);if(q>=0)cpu_or_stamp_locked(static_cast<unsigned>(q));}
    redraw_rings_locked(hex);
    batching=outer;if(!outer)cpu_pixels_locked();
}
// map1223-69: inside a batch (a load has 40,000 shaped cells) a cell is only noted and looked at once at its end; every marked cell and
// every one whose flags changed is drawn after that, so a Present in between leaves nothing old. 1 = only the season asked, 2 = an edit did.
static unsigned char touch_due[HexCount],near_due[HexCount];
static void touch_note(unsigned char &d) {d=(std::max)(d,static_cast<unsigned char>(season_cause?1:2));touches_due=true;}
static void touch_around_locked(unsigned hex) {
    if(batch_depth) {touch_note(touch_due[hex]);return;}
    touch_locked(hex);for(unsigned n=0;n<6;++n) {const int q=terrain_shape::neighbour(hex,n);if(q>=0)touch_locked(static_cast<unsigned>(q));}
}
static bool shape_near(int r,int k) {
    for(int a=r-2;a<=r+2;++a)for(int b=k-2;b<=k+2;++b)if(a>=0 && a<220 && b>=0 && b<220 && shaped(static_cast<unsigned>(a*220+b)))return true;
    return false;
}
static void near_locked(unsigned hex) {   // within two rings of a shaped cell the river depth follows the drawn shore
    if(batch_depth) {touch_note(near_due[hex]);return;}
    const int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);
    for(int r=row-2;r<=row+2;++r)for(int k=col-2;k<=col+2;++k)if(r>=0 && r<220 && k>=0 && k<220) {
        near_shape[r*220+k]=shape_near(r,k);
    }
}
static void redraws_settle_locked() {   // redraw_around_locked of every noted cell, each cell around them once
    static unsigned char heights[HexCount],pattern[HexCount];memset(heights,0,sizeof(heights));memset(pattern,0,sizeof(pattern));
    for(unsigned h=0;h<HexCount;++h)if(const unsigned char t=redraw_due[h]) {
        heights[h]=(std::max)(heights[h],t);for(unsigned n=0;n<6;++n) {const int q=terrain_shape::neighbour(h,n);if(q>=0)heights[q]=(std::max)(heights[q],t);}
        const int row=static_cast<int>(h/220),col=static_cast<int>(h%220);
        for(int r=(std::max)(row-2,0);r<=(std::min)(row+2,219);++r)memset(pattern+r*220+(std::max)(col-2,0),1,static_cast<size_t>((std::min)(col+2,219)-(std::max)(col-2,0)+1));
    }
    for(unsigned h=0;h<HexCount;++h) {
        if(heights[h]) {season_cause=heights[h]<2;cpu_or_stamp_locked(h);}
        if(pattern[h])enqueue_locked(h);
    }
    season_cause=false;memset(redraw_due,0,sizeof(redraw_due));
}
static void touches_settle_locked() {
    if(!touches_due)return;
    touches_due=false;
    if(shapes_live) {
        static unsigned char look[HexCount],ring[HexCount];memset(look,0,sizeof(look));memset(ring,0,sizeof(ring));
        for(unsigned h=0;h<HexCount;++h) {
            if(const unsigned char t=touch_due[h]) {look[h]=(std::max)(look[h],t);for(unsigned n=0;n<6;++n) {const int q=terrain_shape::neighbour(h,n);if(q>=0)look[q]=(std::max)(look[q],t);}}
            if(const unsigned char t=near_due[h]) {const int row=static_cast<int>(h/220),col=static_cast<int>(h%220);
                for(int r=row-2;r<=row+2;++r)for(int k=col-2;k<=col+2;++k)if(r>=0 && r<220 && k>=0 && k<220)ring[r*220+k]=(std::max)(ring[r*220+k],t);}
        }
        static unsigned char draw[HexCount];
        spread(220,[](unsigned row) {   // a cell writes only its own flags; the older heights it asks for are kept as in left_centre
            for(unsigned h=row*220;h<row*220+220;++h) {
                const bool was[3]={bent[h],may_sink[h],near_shape[h]};
                if(ring[h])near_shape[h]=shape_near(static_cast<int>(row),static_cast<int>(h%220));
                if(look[h])touch_locked(h);
                draw[h]=was[0]!=bent[h] || was[1]!=may_sink[h] || was[2]!=near_shape[h];
            }
        });
        for(unsigned h=0;h<HexCount;++h) {   // the marked cell as mark() does; no wider, the work textures hold pixels of the game's own
            if(touch_due[h] && (bent[h] || near_shape[h])) {season_cause=touch_due[h]<2;redraw_note_locked(h);}
            if(draw[h]) {season_cause=look[h]<2 && ring[h]<2;cpu_or_stamp_locked(h);enqueue_locked(h);}
        }
        season_cause=false;
    }
    redraws_settle_locked();touches_due=false;
    memset(touch_due,0,sizeof(touch_due));memset(near_due,0,sizeof(near_due));
}
// word = terrain_shape::cell_word, kNoShape = the cell goes back to the older rules; fine / paint 0 = the usual ones. Before mark() of the cell.
static void set_shape(unsigned hex,uint32_t word,uint32_t fine,uint32_t paint) {
    if(hex>=HexCount || !active())return;
    AcquireSRWLockExclusive(&ctrl_lock);
    const bool on=word!=kNoShape && terrain_shape::cell_valid(word);const uint32_t stored=on?word|0x80000000u:0u;
    if(!terrain_shape::fine_valid(fine) || fine==terrain_shape::FineNormal)fine=0;
    if(!terrain_shape::paint_valid(paint))paint=0;
    if(!render_failed && (stored || paint || shape_word[hex] || cell_paint[hex]) && (shape_word[hex]!=stored || shape_fine[hex]!=fine || cell_paint[hex]!=paint)) {
        if((!stored && !shape_word[hex]) || (shapes_room_locked() && (original_height.empty() || originals_ready_locked()))) {
            const bool was=shaped(hex);
            shape_word[hex]=stored;shape_fine[hex]=static_cast<uint8_t>(fine);cell_paint[hex]=paint;if(paint)hand_live=true;
            if(shapes_live) {
                if(was!=on) {forget_left_locked(hex);near_locked(hex);}
                touch_around_locked(hex);
            }
            redraw_around_locked(hex);
        }
        if(!batching)publish_pending_locked();
    }
    ReleaseSRWLockExclusive(&ctrl_lock);
}
static void set_corner(unsigned id,int height) {   // -1 = the older height
    if(id>=terrain_shape::Corners || !active())return;
    AcquireSRWLockExclusive(&ctrl_lock);
    if(height>static_cast<int>(terrain_shape::Highest))height=static_cast<int>(terrain_shape::Highest);
    if(!render_failed && shapes_room_locked() && corner_set[id]!=static_cast<short>(height<0?-1:height)) {
        corner_set[id]=static_cast<short>(height<0?-1:height);
        unsigned q[3];const unsigned n=terrain_shape::cells_of_corner(id,q);
        for(unsigned i=0;i<n;++i) {if(batch_depth)touch_note(touch_due[q[i]]);else touch_locked(q[i]);redraw_around_locked(q[i]);}
        if(!batching)publish_pending_locked();
    }
    ReleaseSRWLockExclusive(&ctrl_lock);
}
static void set_dab(unsigned id,uint32_t word) {   // the small brush: six pixels, 0 = none
    if(id>=terrain_shape::Dabs || !active())return;
    AcquireSRWLockExclusive(&ctrl_lock);
    if(!terrain_shape::paint_valid(word))word=0;
    bool room=!dabs.empty();
    if(!room && word) {try {dabs.assign(terrain_shape::Dabs,0u);room=true;} catch(...) {}}
    if(!render_failed && room && dabs[id]!=word) {
        dabs[id]=word;if(word)hand_live=true;
        const int x=static_cast<int>(id%terrain_shape::DabWide)*3,z=static_cast<int>(id/terrain_shape::DabWide)*2;
        for(int dz=-1;dz<=2;++dz)for(int dx=-1;dx<=3;++dx) {
            const int px=x+dx,pz=z+dz;if(px<0 || pz<0 || px>=static_cast<int>(CtrlSize) || pz>=static_cast<int>(CtrlSize))continue;
            const unsigned o=ctrl_owner(px,pz);if(o<HexCount)enqueue_locked(o);
        }
        if(!batching)publish_pending_locked();
    }
    ReleaseSRWLockExclusive(&ctrl_lock);
}
static void clear_shapes_locked() {
    memset(shape_word,0,sizeof(shape_word));memset(shape_fine,0,sizeof(shape_fine));memset(cell_paint,0,sizeof(cell_paint));
    memset(bent,0,sizeof(bent));memset(may_sink,0,sizeof(may_sink));memset(near_shape,0,sizeof(near_shape));
    std::fill(corner_set.begin(),corner_set.end(),static_cast<short>(-1));std::vector<uint32_t>().swap(dabs);
    std::vector<unsigned char>().swap(wet_now);shapes_live=hand_live=false;
}
static void shapes_settle_locked() {   // new ground heights or new older marks everywhere: every shaped cell's neighbourhood again
    if(!shapes_live)return;
    originals=terrain_shape::Original();originals_ready_locked();forget_all_left_locked();std::vector<unsigned char>().swap(wet_now);
    for(unsigned h=0;h<HexCount;++h)if(bent[h] || shaped(h)) {touch_locked(h);cpu_or_stamp_locked(h);enqueue_around_locked(h);}
}
// The editor reads: the drawn handles of a cell (its corners, then its centre), and the original map in handles.
[[maybe_unused]] static bool cell_handles(unsigned hex,float out[7]) {
    if(hex>=HexCount)return false;
    AcquireSRWLockExclusive(&ctrl_lock);   // exclusive: the older heights are kept as they are worked out
    const bool ok=!original_height.empty() && shapes_room_locked();if(ok)handles_locked(hex,out);
    ReleaseSRWLockExclusive(&ctrl_lock);return ok;
}
[[maybe_unused]] static bool original_handles(float *centres,float *corners) {
    AcquireSRWLockExclusive(&ctrl_lock);
    bool ok=false;try {ok=originals_ready_locked();} catch(...) {}
    if(ok) {memcpy(centres,originals.centre.data(),HexCount*sizeof(float));memcpy(corners,originals.corner.data(),terrain_shape::Corners*sizeof(float));}
    ReleaseSRWLockExclusive(&ctrl_lock);return ok;
}
[[maybe_unused]] static bool original_picture(unsigned hex,unsigned side,float *heights,uint8_t *materials) {   // an original cell for the editor's pictures
    if(hex>=HexCount || !side)return false;
    AcquireSRWLockShared(&ctrl_lock);
    const bool ok=original_height.size()>=static_cast<size_t>(CtrlSize)*CtrlSize && original_ctrl.size()>=static_cast<size_t>(CtrlSize)*CtrlSize;
    if(ok) {
        const Center c=center(hex);auto pixel=[](double v) {const int p=static_cast<int>(std::lround(v/100));return static_cast<size_t>(p<0?0:p>=static_cast<int>(CtrlSize)?static_cast<int>(CtrlSize)-1:p);};
        for(unsigned j=0;j<side;++j)for(unsigned i=0;i<side;++i) {
            const double x=c.x+((i+0.5)/side-0.5)*936.0,z=c.z+((j+0.5)/side-0.5)*RowHeight;
            heights[j*side+i]=terrain_shape::sampled([](unsigned px,unsigned pz) {return static_cast<double>(original_height[static_cast<size_t>(pz)*CtrlSize+px]);},x,z);
            materials[j*side+i]=static_cast<uint8_t>(original_ctrl[pixel(z)*CtrlSize+pixel(x)]>>16);
        }
    }
    ReleaseSRWLockShared(&ctrl_lock);return ok;
}
