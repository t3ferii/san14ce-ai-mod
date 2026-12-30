#pragma once
// te1222 (user 2026-12-22 「코드 시작」, docs/TERRAIN_EDIT_V3_PROPOSAL.md): the shape of a map cell in seven handles - its six corners and its
// centre - and what the scenario editor works out with them. Pure arithmetic: no game, no D3D, no lock. Both sides use this one file: the
// renderer (SAN14_Convenience.dll, native_terrain_render.inl) draws from the stored handles, the editor (SAN14_ScenarioEditor.dll) sets them.
// Every variable here is constexpr or passed in, so two DLLs holding a copy each is harmless.
// Heights are heightmap units (the original map 0..6966, sea and river surface 450; the editor shows them minus 450).
// Measured on the shipped maps (2026-12-22): seven handles leave a median error of 19 on a cliff cell (one flat height 118), 46 on a hill, 5
// on a plain. A corner between land cells only stands 22 off the mean of their centres; with one water cell of three it is 0.546 land +
// 0.449 water, with two 0.33 land + 0.486 water; between flat ground and mountains it stays low: 0.11 / 0.33 of the rise with one / two
// mountain cells of three.
#include <stdint.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <vector>
namespace terrain_shape {
constexpr unsigned Hexes=48400,Side=220,Wide=222,Corners=Wide*Wide*2,Handles=7,Map=2049;
constexpr double Radius=468.0,RowStep=810.5997779422346;   // map units; a pixel is 100
constexpr float WaterLevel=450.0f,LandFloor=470.0f,WaterCeiling=440.0f,Highest=6900.0f;
struct Point {double x,z;};
inline Point centre_of(int row,int col) {return {37594.0+col*702.0,13335.3+row*RowStep+((col%2==0)?RowStep/2:0)};}
inline Point centre_of(unsigned hex) {return centre_of(static_cast<int>(hex/Side),static_cast<int>(hex%Side));}
inline int cell_at(double x,double z) {   // the cell a place of the map lies in (the nearest centre), -1 off the map
    const int col=static_cast<int>(std::lround((x-37594.0)/702.0));int best=-1;double least=RowStep*RowStep;
    for(int c=col-1;c<=col+1;++c) {
        if(c<0 || c>=static_cast<int>(Side))continue;
        const int row=static_cast<int>(std::lround((z-centre_of(0,c).z)/RowStep));if(row<0 || row>=static_cast<int>(Side))continue;
        const Point p=centre_of(row,c);const double d=(p.x-x)*(p.x-x)+(p.z-z)*(p.z-z);if(d<least) {least=d;best=row*static_cast<int>(Side)+c;}
    }
    return least<=Radius*Radius?best:-1;
}
// Corner k = 60 degrees * k from +x toward +z: 0 east, 1 south-east, 2 south-west, 3 west, 4 north-west, 5 north-east (rows grow southward).
constexpr double CornerX[6]={468.0,234.0,-234.0,-468.0,-234.0,234.0};
constexpr double CornerZ[6]={0.0,RowStep/2,RowStep/2,0.0,-RowStep/2,-RowStep/2};
// Neighbour n lies across the edge between corners n and n+1: 0 south-east, 1 south, 2 south-west, 3 north-west, 4 north, 5 north-east.
inline void step_to(int row,int col,unsigned n,int &r,int &c) {
    const bool low=(col&1)==0;   // even columns stand half a row lower
    switch(n) {
    case 0:c=col+1;r=low?row+1:row;break;case 1:c=col;r=row+1;break;case 2:c=col-1;r=low?row+1:row;break;
    case 3:c=col-1;r=low?row:row-1;break;case 4:c=col;r=row-1;break;default:c=col+1;r=low?row:row-1;break;
    }
}
inline int neighbour(unsigned hex,unsigned n) {   // -1 off the map
    int r,c;step_to(static_cast<int>(hex/Side),static_cast<int>(hex%Side),n,r,c);
    return r<0 || c<0 || r>=static_cast<int>(Side) || c>=static_cast<int>(Side)?-1:r*static_cast<int>(Side)+c;
}
// A corner belongs to three cells and is the east corner of exactly one place of the grid or the west corner of exactly one. Its number is
// that place (one ring wider than the map) * 2 + west. So a shared corner has one height and a seam between two cells cannot open.
inline unsigned corner_at(int row,int col,bool west) {return ((static_cast<unsigned>(row+1)*Wide+static_cast<unsigned>(col+1))<<1)|(west?1u:0u);}
inline unsigned corner_of(unsigned hex,unsigned k) {
    const int row=static_cast<int>(hex/Side),col=static_cast<int>(hex%Side);int r=row,c=col;
    switch(k) {
    case 0:return corner_at(row,col,false);
    case 1:step_to(row,col,0,r,c);return corner_at(r,c,true);
    case 2:step_to(row,col,2,r,c);return corner_at(r,c,false);
    case 3:return corner_at(row,col,true);
    case 4:step_to(row,col,3,r,c);return corner_at(r,c,false);
    default:step_to(row,col,5,r,c);return corner_at(r,c,true);
    }
}
inline unsigned cells_of_corner(unsigned id,unsigned out[3]) {   // the cells of the map that share it (0..3)
    if(id>=Corners)return 0;
    const bool west=(id&1u)!=0;const int row=static_cast<int>((id>>1)/Wide)-1,col=static_cast<int>((id>>1)%Wide)-1;unsigned n=0;
    auto add=[&](int r,int c) {if(r>=0 && c>=0 && r<static_cast<int>(Side) && c<static_cast<int>(Side))out[n++]=static_cast<unsigned>(r)*Side+static_cast<unsigned>(c);};
    add(row,col);int r,c;
    step_to(row,col,west?2u:0u,r,c);add(r,c);step_to(row,col,west?3u:5u,r,c);add(r,c);
    return n;
}
inline Point corner_place(unsigned id) {
    const Point c=centre_of(static_cast<int>((id>>1)/Wide)-1,static_cast<int>((id>>1)%Wide)-1);
    return {c.x+((id&1u)?-Radius:Radius),c.z};
}
inline bool corner_valid(unsigned id) {unsigned cells[3];return cells_of_corner(id,cells)>0;}
// The surface through the seven handles (h[0..5] corners, h[6] centre) at a place relative to the centre: six triangles. Across an edge
// two cells read the same two corners, so the surface is continuous over the whole map.
inline double surface(const float h[Handles],double x,double z) {
    const double a=x/Radius,b=z/(RowStep/2);   // a = the corner axis, b = 1 on the flat top and bottom edges
    // corner k at (1,0) (.5,1) (-.5,1) (-1,0) (-.5,-1) (.5,-1)
    static constexpr double cx[6]={1.0,0.5,-0.5,-1.0,-0.5,0.5},cz[6]={0.0,1.0,1.0,0.0,-1.0,-1.0};
    unsigned k;
    if(b>=0)k=a>=0.5*b?0u:a>=-0.5*b?1u:2u;else k=a<=0.5*b?3u:a<=-0.5*b?4u:5u;
    const unsigned n=(k+1)%6;const double det=cx[k]*cz[n]-cx[n]*cz[k];
    const double u=(a*cz[n]-cx[n]*b)/det,v=(cx[k]*b-a*cz[k])/det;
    return h[6]+u*(static_cast<double>(h[k])-h[6])+v*(static_cast<double>(h[n])-h[6]);
}
// ---- stored words (scenario_editor_model.h OpKind TerrainCell.., service_contracts.h). A height is 13 bits, 0..8191.
constexpr uint32_t NoSource=65535u;
inline uint32_t height_word(float h) {return static_cast<uint32_t>(std::lround((std::min)((std::max)(h,0.0f),Highest)));}
inline uint32_t cell_word(float centre,uint32_t source,bool whole) {return (source&0xFFFFu)|(height_word(centre)<<16)|(whole?1u<<29:0u);}
inline float cell_centre(uint32_t w) {return static_cast<float>((w>>16)&0x1FFFu);}
inline uint32_t cell_source(uint32_t w) {return w&0xFFFFu;}
inline bool cell_whole(uint32_t w) {return (w>>29)&1u;}
inline bool cell_valid(uint32_t w) {return (w>>30)==0 && cell_centre(w)<=Highest && (cell_source(w)<Hexes || cell_source(w)==NoSource) && (!cell_whole(w) || cell_source(w)<Hexes);}
constexpr unsigned RoughSteps=20,RoughNormal=10,SeamSteps=5,SeamNormal=2;   // roughness in tenths of the original fine relief
constexpr double SeamWidth[SeamSteps]={40.0,90.0,160.0,260.0,380.0};
constexpr uint32_t fine_word(unsigned rough,unsigned seam) {return rough|(seam<<5);}
constexpr uint32_t FineNormal=fine_word(RoughNormal,SeamNormal);
constexpr unsigned fine_rough(uint32_t w) {return w&31u;}
constexpr unsigned fine_seam(uint32_t w) {return (w>>5)&7u;}
constexpr bool fine_valid(uint32_t w) {return (w>>8)==0 && fine_rough(w)<=RoughSteps && fine_seam(w)<SeamSteps;}
// Ground patterns painted by hand: six fields of five bits (0 = automatic, else the material + 1). A cell's fields are its six triangles
// (between corners k and k+1); a dab's are the pixels of a 3 x 2 block of the control map.
constexpr unsigned Materials=17,DabWide=683,DabRows=1025,Dabs=DabWide*DabRows;
constexpr unsigned paint_field(uint32_t w,unsigned k) {return (w>>(k*5))&31u;}
constexpr uint32_t paint_with(uint32_t w,unsigned k,unsigned value) {return (w&~(31u<<(k*5)))|((value&31u)<<(k*5));}
constexpr bool paint_valid(uint32_t w) {
    if(w>>30)return false;
    for(unsigned k=0;k<6;++k)if(paint_field(w,k)>Materials || paint_field(w,k)==16u)return false;   // material 15 does not exist
    return true;
}
inline unsigned triangle_of(double x,double z) {   // which of a cell's six triangles a place lies in
    const double a=x/Radius,b=z/(RowStep/2);
    return b>=0?(a>=0.5*b?0u:a>=-0.5*b?1u:2u):(a<=0.5*b?3u:a<=-0.5*b?4u:5u);
}
// ---- terrain kinds
enum Kind : unsigned {Water=0,Flat,Mountain,Cliff};
constexpr bool water(unsigned t) {return t==12 || t==13 || t==14 || t==21 || t==24;}
constexpr bool mixed(unsigned t) {return t==12 || t==18;}   // a ford and a port may stand partly under water
constexpr Kind kind(unsigned t) {return water(t)?Water:t==20?Cliff:t==8 || t==9 || t==10 || t==11 || t==19 || t==22 || t==23?Mountain:Flat;}
inline float usual(unsigned t) {   // the median centre height of the shipped cells
    static constexpr float table[26]={786,786,809,803,772,807,851,840,1162,1445,1526,1243,627,319,78,836,829,834,626,2062,698,141,2090,1654,67,786};
    return t<26?table[t]:786.0f;
}
inline float keep_side(float centre,unsigned t) {   // a land cell keeps its middle above the water, a water cell its bed below it
    centre=(std::min)((std::max)(centre,0.0f),Highest);
    if(mixed(t))return centre;
    return water(t)?(std::min)(centre,WaterCeiling):(std::max)(centre,LandFloor);
}
// ---- the original map in handles
struct Original {
    std::vector<float> centre,corner;std::vector<uint8_t> terrain;std::vector<unsigned> cells[26];
    bool ready() const {return centre.size()==Hexes && corner.size()==Corners && terrain.size()==Hexes;}
    void index() {
        for(auto &list:cells)list.clear();
        for(unsigned h=0;h<Hexes && h<terrain.size();++h) {
            const unsigned r=h/Side,c=h%Side;
            if(terrain[h]<26 && r>1 && c>1 && r<Side-2 && c<Side-2)cells[terrain[h]].push_back(h);
        }
    }
    void handles(unsigned hex,float out[Handles]) const {for(unsigned k=0;k<6;++k)out[k]=corner[corner_of(hex,k)];out[6]=centre[hex];}
};
template<class Height> float sampled(const Height &height,double x,double z) {   // height(px,pz) -> float; a small mean around a place (map units)
    auto at=[&](double px,double pz) {
        px=(std::min)((std::max)(px,0.0),Map-1.001);pz=(std::min)((std::max)(pz,0.0),Map-1.001);
        const unsigned i=static_cast<unsigned>(px),j=static_cast<unsigned>(pz);const double a=px-i,b=pz-j;
        return (height(i,j)*(1-a)+height(i+1,j)*a)*(1-b)+(height(i,j+1)*(1-a)+height(i+1,j+1)*a)*b;
    };
    x/=100;z/=100;
    return static_cast<float>((2*at(x,z)+at(x+1,z)+at(x-1,z)+at(x,z+1)+at(x,z-1))/6.0);
}
// ---- the most similar original cells: their fine relief is laid over the handles. Compared are the corners against the centre, the lie of
// the water around, and (weakly) the centre itself.
inline unsigned water_sides(const uint8_t *terrain,unsigned hex) {
    unsigned bits=0;for(unsigned n=0;n<6;++n) {const int o=neighbour(hex,n);if(o>=0 && water(terrain[o]))bits|=1u<<n;}return bits;
}
inline std::vector<unsigned> similar(const Original &o,unsigned terrain,const float want[Handles],unsigned sides,unsigned count,unsigned self=Hexes) {
    if(terrain==25)terrain=1;
    std::vector<unsigned> out;if(!o.ready() || terrain>=26 || !count)return out;
    const std::vector<unsigned> &list=o.cells[terrain].empty()?o.cells[1]:o.cells[terrain];
    std::vector<std::pair<float,unsigned>> best;
    for(unsigned h:list) {
        float have[Handles];o.handles(h,have);float cost=0;
        for(unsigned k=0;k<6;++k) {const float d=(want[k]-want[6])-(have[k]-have[6]);cost+=d*d;}
        const float level=(want[6]-have[6])*0.2f;cost+=level*level;
        if(best.size()==count && cost>=best.back().first)continue;
        for(unsigned bits=sides^water_sides(o.terrain.data(),h);bits;bits&=bits-1)cost+=3600.0f;
        if(h==self)cost=-1.0f;
        if(best.size()==count && cost>=best.back().first)continue;
        const std::pair<float,unsigned> item(cost,h);best.insert(std::upper_bound(best.begin(),best.end(),item),item);if(best.size()>count)best.pop_back();
    }
    for(const auto &b:best)out.push_back(b.second);
    return out;
}
// ---- a change: the corners and centres it sets
struct Cell {float centre=0;unsigned source=NoSource;bool whole=false;};
struct Change {std::map<unsigned,float> corner;std::map<unsigned,Cell> cell;};
// The map as it stood before the running change (a stroke, a slider): now = the drawn terrain, centre / corner = the drawn handles,
// shaped = the cell holds handles of its own.
struct View {
    virtual ~View() {}
    virtual unsigned now(unsigned hex) const=0;
    virtual float centre(unsigned hex) const=0;
    virtual float corner(unsigned id) const=0;
    virtual bool shaped(unsigned hex) const=0;
    virtual unsigned source(unsigned hex) const=0;   // the cell whose fine relief it shows (itself = its own)
};
struct Memo {unsigned terrain=0,sides=0,source=NoSource;float want[Handles]={};};   // the similar cell found before, a long stroke asks for the same ones again
inline uint32_t scramble(uint32_t v) {v^=v>>13;v*=0x5bd1e995u;v^=v>>15;return v;}
inline std::set<unsigned> corners_of(const std::vector<unsigned> &cells) {std::set<unsigned> out;for(unsigned h:cells)for(unsigned k=0;k<6;++k)out.insert(corner_of(h,k));return out;}
// 땅 칠하기: every cell of `cells` becomes `terrain` (one per cell). The heights come from the cells outside the group only (and the original
// map), so the order of the cells and painting the same group again change nothing.
inline Change paint(const Original &o,const View &v,const std::vector<unsigned> &cells,const std::vector<uint8_t> &terrain,std::map<unsigned,Memo> *memo=nullptr) {
    Change out;if(!o.ready() || cells.size()!=terrain.size())return out;
    std::map<unsigned,unsigned> group;for(size_t i=0;i<cells.size();++i)if(cells[i]<Hexes)group[cells[i]]=terrain[i];
    auto after=[&](unsigned h) {const auto i=group.find(h);return i==group.end()?v.now(h):i->second;};
    auto near_water=[&](unsigned h) {for(unsigned n=0;n<6;++n) {const int q=neighbour(h,n);if(q>=0 && water(after(static_cast<unsigned>(q))))return true;}return false;};
    std::map<unsigned,float> centre;
    for(const auto &g:group) {
        const unsigned h=g.first,t=g.second;const Kind to=kind(t);
        if(t==o.terrain[h]) {centre[h]=o.centre[h];continue;}
        if(to==Cliff)continue;   // below, from the ground on both sides
        struct Sample {float distance,value;bool same,bank;};std::vector<Sample> near_cells;
        const int row=static_cast<int>(h/Side),col=static_cast<int>(h%Side);const Point c=centre_of(h);
        for(int r=row-7;r<=row+7;++r)for(int k=col-8;k<=col+8;++k) {
            if(r<0 || k<0 || r>=static_cast<int>(Side) || k>=static_cast<int>(Side))continue;
            const unsigned n=static_cast<unsigned>(r)*Side+static_cast<unsigned>(k);if(group.count(n))continue;
            const unsigned nt=v.now(n);const Kind nk=kind(nt);if(nk==Cliff || (nk==Water)!=(to==Water))continue;
            const Point p=centre_of(n);const double d=std::sqrt((p.x-c.x)*(p.x-c.x)+(p.z-c.z)*(p.z-c.z))/RowStep;if(d>6.25)continue;
            near_cells.push_back({static_cast<float>(d),v.centre(n)+(to==Water && nt==t?0.0f:usual(t)-usual(nt)),nk==to,near_water(n)});
        }
        const bool from_water=water(o.terrain[h]);double limit=-1;bool bank=false,same=true;
        if(from_water && to!=Water) {   // made out of water: the banks, not the ground far inland
            bank=true;
            for(int ring=1;ring<=6 && limit<0;++ring) {unsigned n=0;for(const Sample &s:near_cells)if(s.same && s.bank && s.distance<=ring+0.25)++n;if(n>=2)limit=ring+0.25;}
            if(limit<0)bank=false;
        }
        for(int ring=1;ring<=6 && limit<0;++ring) {unsigned n=0;for(const Sample &s:near_cells)if(s.same && s.distance<=ring+0.25)++n;if(n>=3)limit=ring+0.25;}
        if(limit<0)for(const Sample &s:near_cells)if(s.same) {limit=6.25;break;}
        if(limit<0) {same=false;limit=3.25;}
        double sum=0,weight=0;
        for(const Sample &s:near_cells)if((!same || s.same) && (!bank || s.bank) && s.distance<=limit) {const double w=1.0/(0.5+s.distance);sum+=w*s.value;weight+=w;}
        float level=weight>0?static_cast<float>(sum/weight):to==Water?usual(t):650.0f+usual(t)-usual(1);
        if(to==Mountain) {   // peaks and saddles instead of one table land; the same cell always gets the same share
            const float rise=(std::max)(level-700.0f,0.0f);level+=rise*(static_cast<float>(scramble(h*2654435761u)&0xFFFFu)/65535.0f-0.5f)*0.3f;
        }
        centre[h]=keep_side(level,t);
    }
    for(unsigned turn=0;turn<4;++turn) {   // neighbouring cells of one kind reached different rings: let them meet
        std::map<unsigned,float> next=centre;
        for(auto &c:next) {
            const unsigned h=c.first,t=group[h];if(t==o.terrain[h])continue;
            float sum=0;unsigned n=0;
            for(unsigned k=0;k<6;++k) {
                const int q=neighbour(h,k);if(q<0 || kind(after(static_cast<unsigned>(q)))!=kind(t))continue;
                const auto i=centre.find(static_cast<unsigned>(q));if(i==centre.end() && group.count(static_cast<unsigned>(q)))continue;
                sum+=i==centre.end()?v.centre(static_cast<unsigned>(q)):i->second;++n;
            }
            if(n)c.second=keep_side(c.second*0.7f+0.3f*sum/static_cast<float>(n),t);
        }
        centre=next;
    }
    auto height=[&](unsigned h) {const auto i=centre.find(h);return i==centre.end()?v.centre(h):i->second;};
    // A cliff joins the low ground beside it to the high ground: an even ramp over about 16 pixels (the shipped cliffs), nothing invented
    // where both sides are level (the 절벽 shape makes the height).
    struct Ramp {float lo,hi;double dx,dz;Point at;};std::map<unsigned,Ramp> ramps;
    for(const auto &g:group)if(kind(g.second)==Cliff && !centre.count(g.first)) {
        const unsigned h=g.first;const Point c=centre_of(h);Ramp ramp={0,0,0,0,c};bool found=false;Point low=c,high=c;
        for(int reach=1;reach<=3 && !found;++reach) {
            const int row=static_cast<int>(h/Side),col=static_cast<int>(h%Side);
            for(int r=row-reach;r<=row+reach;++r)for(int k=col-reach;k<=col+reach;++k) {
                if(r<0 || k<0 || r>=static_cast<int>(Side) || k>=static_cast<int>(Side))continue;
                const unsigned n=static_cast<unsigned>(r)*Side+static_cast<unsigned>(k);if(n==h || kind(after(n))==Cliff)continue;
                const Point p=centre_of(n);if(std::hypot(p.x-c.x,p.z-c.z)>reach*RowStep+1)continue;
                const float e=height(n);if(!found || e<ramp.lo) {ramp.lo=e;low=p;}if(!found || e>ramp.hi) {ramp.hi=e;high=p;}found=true;
            }
        }
        const double length=std::hypot(high.x-low.x,high.z-low.z);if(length>1) {ramp.dx=(high.x-low.x)/length;ramp.dz=(high.z-low.z)/length;}
        if(!found)ramp.lo=ramp.hi=v.centre(h);
        ramps[h]=ramp;
    }
    auto on_ramp=[](const Ramp &r,double x,double z) {
        const double t=((x-r.at.x)*r.dx+(z-r.at.z)*r.dz)/1600.0+0.5;return r.lo+(r.hi-r.lo)*static_cast<float>(t<0?0:t>1?1:t);
    };
    for(const auto &r:ramps)centre[r.first]=keep_side(on_ramp(r.second,r.second.at.x,r.second.at.z),20);
    for(unsigned id:corners_of(cells)) {
        unsigned q[3];const unsigned n=cells_of_corner(id,q);if(!n)continue;
        bool as_drawn=true,as_original=true,outside_shaped=false;
        for(unsigned i=0;i<n;++i) {
            as_drawn=as_drawn && kind(after(q[i]))==kind(v.now(q[i]));as_original=as_original && kind(after(q[i]))==kind(o.terrain[q[i]]);
            outside_shaped=outside_shaped || (!group.count(q[i]) && v.shaped(q[i]));
        }
        if(as_drawn && outside_shaped) {out.corner[id]=v.corner(id);continue;}   // it is also the corner of a cell shaped before
        bool cliff_cell=false;float value=0;unsigned count=0;const Point p=corner_place(id);
        if(as_original) {out.corner[id]=o.corner[id];continue;}
        for(unsigned i=0;i<n;++i) {const auto r=ramps.find(q[i]);if(r!=ramps.end()) {cliff_cell=true;value+=on_ramp(r->second,p.x,p.z);++count;}}
        if(cliff_cell) {out.corner[id]=value/static_cast<float>(count);continue;}
        float sum[3]={};unsigned have[3]={};
        for(unsigned i=0;i<n;++i) {const Kind k=kind(after(q[i]));const unsigned slot=k==Water?0u:k==Flat?1u:2u;sum[slot]+=height(q[i]);++have[slot];}
        const float wet=have[0]?sum[0]/static_cast<float>(have[0]):0,flat=have[1]?sum[1]/static_cast<float>(have[1]):0,high=have[2]?sum[2]/static_cast<float>(have[2]):0;
        const float land=!have[2]?flat:!have[1]?high:flat+(have[2]>have[1]?0.33f:have[0]?0.2f:0.11f)*(high-flat);
        out.corner[id]=!have[0]?land:have[0]==n?wet:have[0]*2>n?0.33f*land+0.486f*wet:0.546f*land+0.449f*wet;
    }
    for(const auto &g:group) {
        const unsigned h=g.first;Cell c;c.centre=centre.count(h)?centre[h]:v.centre(h);
        if(g.second==o.terrain[h])c.source=h;
        else {
            float want[Handles];for(unsigned k=0;k<6;++k)want[k]=out.corner[corner_of(h,k)];
            want[6]=c.centre;unsigned sides=0;for(unsigned n=0;n<6;++n) {const int q=neighbour(h,n);if(q>=0 && water(after(static_cast<unsigned>(q))))sides|=1u<<n;}
            Memo *m=memo?&(*memo)[h]:nullptr;
            if(m && m->source!=NoSource && m->terrain==g.second && m->sides==sides && std::equal(want,want+Handles,m->want))c.source=m->source;
            else {
                const std::vector<unsigned> found=similar(o,g.second,want,sides,1);c.source=found.empty()?NoSource:found[0];
                if(m) {m->terrain=g.second;m->sides=sides;m->source=c.source;std::copy(want,want+Handles,m->want);}
            }
        }
        out.cell[h]=c;
    }
    return out;
}
inline Cell kept(const View &v,unsigned h) {Cell c;c.centre=v.centre(h);c.source=v.source(h);return c;}
// ---- the brushes and the shapes. All of them start from the view (the state before the stroke), so a cell passed twice moves once.
inline Change move(const View &v,const std::vector<unsigned> &cells,float by) {   // 올리기 / 내리기: a corner moves by the share of its cells that move
    Change out;const std::set<unsigned> group(cells.begin(),cells.end());
    for(unsigned id:corners_of(cells)) {
        unsigned q[3],in=0;const unsigned n=cells_of_corner(id,q);for(unsigned i=0;i<n;++i)in+=group.count(q[i])?1u:0u;
        if(n)out.corner[id]=(std::min)((std::max)(v.corner(id)+by*static_cast<float>(in)/static_cast<float>(n),0.0f),Highest);
    }
    for(unsigned h:group) {Cell c=kept(v,h);c.centre=keep_side(c.centre+by,v.now(h));out.cell[h]=c;}
    return out;
}
inline Change level(const View &v,const std::vector<unsigned> &cells,float to) {   // 평평하게 / 높이 칠하기: every handle of the cells
    Change out;
    for(unsigned h:cells) {Cell c=kept(v,h);c.centre=keep_side(to,v.now(h));out.cell[h]=c;}
    for(unsigned id:corners_of(cells)) {   // land and water cells of one stroke end at their own limits; a corner between them takes the mean
        unsigned q[3];const unsigned n=cells_of_corner(id,q);float sum=0;unsigned in=0;
        for(unsigned i=0;i<n;++i) {const auto c=out.cell.find(q[i]);if(c!=out.cell.end()) {sum+=c->second.centre;++in;}}
        out.corner[id]=in?sum/static_cast<float>(in):to;
    }
    return out;
}
inline Change smooth(const View &v,const std::vector<unsigned> &cells) {   // 이음새 부드럽게: half way to the mean of what lies around
    Change out;
    for(unsigned id:corners_of(cells)) {
        unsigned q[3];const unsigned n=cells_of_corner(id,q);float sum=0;for(unsigned i=0;i<n;++i)sum+=v.centre(q[i]);
        if(n)out.corner[id]=0.4f*v.corner(id)+0.6f*sum/static_cast<float>(n);
    }
    for(unsigned h:cells) {float sum=0;for(unsigned k=0;k<6;++k)sum+=v.corner(corner_of(h,k));Cell c=kept(v,h);c.centre=keep_side(0.5f*c.centre+sum/12.0f,v.now(h));out.cell[h]=c;}
    return out;
}
// 둘레에 맞춰 자동: the outer corners of the group stay, everything inside is stretched between them.
inline Change stretch(const View &v,const std::vector<unsigned> &cells) {
    Change out;const std::set<unsigned> group(cells.begin(),cells.end());std::set<unsigned> inner;
    for(unsigned id:corners_of(cells)) {
        unsigned q[3];const unsigned n=cells_of_corner(id,q);bool inside=n==3;for(unsigned i=0;i<n;++i)inside=inside && group.count(q[i]);
        out.corner[id]=v.corner(id);if(inside)inner.insert(id);
    }
    float mean=0;unsigned n_outer=0;for(const auto &c:out.corner)if(!inner.count(c.first)) {mean+=c.second;++n_outer;}
    if(n_outer)for(unsigned id:inner)out.corner[id]=mean/static_cast<float>(n_outer);
    for(unsigned h:group)out.cell[h]=kept(v,h);
    for(unsigned turn=0;turn<200;++turn) {
        float moved=0;
        for(unsigned h:group) {float sum=0;for(unsigned k=0;k<6;++k)sum+=out.corner[corner_of(h,k)];const float to=keep_side(sum/6.0f,v.now(h));moved=(std::max)(moved,std::fabs(to-out.cell[h].centre));out.cell[h].centre=to;}
        for(unsigned id:inner) {unsigned q[3];const unsigned n=cells_of_corner(id,q);float sum=0;for(unsigned i=0;i<n;++i)sum+=out.cell[q[i]].centre;const float to=sum/static_cast<float>(n);moved=(std::max)(moved,std::fabs(to-out.corner[id]));out.corner[id]=to;}
        if(moved<0.5f || inner.empty())break;
    }
    return out;
}
enum Shape : unsigned {ShapeFlat=0,ShapeSlope,ShapeBend,ShapeCliff,ShapeFoot,ShapeBrink,ShapeSpur,ShapeGully,ShapeRidge,ShapeValley,ShapeHill,ShapeBowl,ShapePeak,ShapeDip,ShapeSaddle,ShapeShore,ShapeCount};
// x points to the high side, x and z run -1..1 over the chosen cells; the answer is a share of the height difference.
inline double shape_at(unsigned shape,double x,double z) {
    const double az=std::fabs(z),r=std::sqrt(x*x+z*z);
    switch(shape) {
    case ShapeSlope:return x/2;case ShapeBend:return (x+0.7*x*z)/3.4*1.7;case ShapeCliff:return std::tanh(2.6*x)/2;
    case ShapeFoot:return x>0?std::pow(x,1.3):0.0;case ShapeBrink:return x<0?-std::pow(-x,1.3):0.0;
    case ShapeSpur:return (x-1.1*az)/2;case ShapeGully:return (x+1.1*az)/2;
    case ShapeRidge:return (std::max)(0.0,1-az);case ShapeValley:return -(std::max)(0.0,1-az);
    case ShapeHill:return (std::max)(0.0,1-r);case ShapeBowl:return -(std::max)(0.0,1-r);
    case ShapePeak:return std::exp(-((x-1)*(x-1)+z*z)*2.2);case ShapeDip:return -std::exp(-((x-1)*(x-1)+z*z)*2.2);
    case ShapeSaddle:return (x*x-z*z)/2;case ShapeShore:return 0.15+x/2;
    default:return 0.0;
    }
}
constexpr bool turns(unsigned shape) {return shape!=ShapeFlat && shape!=ShapeHill && shape!=ShapeBowl;}   // has a direction
// The chosen cells become one shape. angle = degrees from +x toward +z (the high side), base = the level it stands on (ShapeShore: the water).
inline Change form(const View &v,const std::vector<unsigned> &cells,unsigned shape,double angle,float difference,float base) {
    Change out;if(cells.empty())return out;
    const std::set<unsigned> ids=corners_of(cells);const double a=angle*3.14159265358979323846/180.0,ux=std::cos(a),uz=std::sin(a);
    double x0=1e18,x1=-1e18,z0=1e18,z1=-1e18;
    auto along=[&](const Point &p,double &x,double &z) {x=p.x*ux+p.z*uz;z=-p.x*uz+p.z*ux;};
    for(unsigned id:ids) {double x,z;along(corner_place(id),x,z);x0=(std::min)(x0,x);x1=(std::max)(x1,x);z0=(std::min)(z0,z);z1=(std::max)(z1,z);}
    const double hx=(std::max)((x1-x0)/2,1.0),hz=(std::max)((z1-z0)/2,1.0);if(shape==ShapeShore)base=WaterLevel;
    // te1222 (watch of local696): over several cells the water line of 물가 lay a third of the way in, so whole land cells were under water. It
    // stays within the outer half of the lowest cells however many are chosen, and the beach rises quickly behind it.
    const double wide=2*hx,wet=(std::min)(0.35*wide,250.0);
    auto shore=[&](const Point &p) {double x,z;along(p,x,z);const double d=difference<0?x1-x:x-x0,rise=std::fabs(difference);
        return static_cast<float>(base+rise*(d<wet?-0.35*(1-d/wet):0.65*std::pow((std::min)(1.0,(d-wet)/(std::max)(1.0,wide-wet)),0.6)));};
    auto value=[&](const Point &p) {if(shape==ShapeShore)return shore(p);double x,z;along(p,x,z);return static_cast<float>(base+difference*shape_at(shape,(x-(x0+x1)/2)/hx,(z-(z0+z1)/2)/hz));};
    for(unsigned id:ids)out.corner[id]=(std::min)((std::max)(value(corner_place(id)),0.0f),Highest);
    for(unsigned h:cells) {Cell c=kept(v,h);c.centre=keep_side(value(centre_of(h)),v.now(h));out.cell[h]=c;}
    return out;
}
}
