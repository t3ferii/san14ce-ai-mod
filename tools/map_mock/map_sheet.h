#pragma once
// map1223-61 (user 2026-12-23 「절벽이나 뭐 그런거 원작처럼 고저맵이런거 해서 자연스럽게 이어줘야해 지금처럼 헥스나 바꾸고 땡이아니야」): the ground of a
// whole-map preset. A sheet names, for every cell, its terrain, the original cell it shows and the place of the original map it enlarges.
// The heights are worked out here from the original map's own handles, so the file carries none of them:
//   a cell = its source cell's own seven heights + the difference of the wide lie of the land between the enlarged place and the source.
// Pure: the scenario editor and the fixture use it. terrain_shape.h has the handles.
#include "../../src/terrain_shape.h"
namespace map_sheet {
namespace ts=terrain_shape;
struct Cell {uint8_t terrain=0;uint16_t place=0,source=0,x=0,z=0;};   // x, z: 1/64 columns and rows of the original map (row 0 = the top of column 1)
struct Ground {std::vector<uint32_t> word;std::vector<uint16_t> corner;};   // terrain_shape::cell_word, corner heights (0xFFFF none)
struct Lie {   // how far the land stands above what its terrain usually has, over a few cells
    std::vector<float> value;
    void read(const ts::Original &o) {
        std::vector<float> sum(ts::Hexes,0.0f),weight(ts::Hexes,0.0f);
        for(unsigned h=0;h<ts::Hexes;++h) {const unsigned t=o.terrain[h];if(ts::water(t) || t==18 || t==20 || t==22 || t==23)continue;sum[h]=o.centre[h]-ts::usual(t);weight[h]=1.0f;}
        for(unsigned turn=0;turn<6;++turn) {
            std::vector<float> s=sum,w=weight;
            for(unsigned h=0;h<ts::Hexes;++h) {
                float a=sum[h]*2,b=weight[h]*2;for(unsigned n=0;n<6;++n) {const int q=ts::neighbour(h,n);if(q>=0) {a+=sum[q];b+=weight[q];}}
                s[h]=a/8;w[h]=b/8;
            }
            sum.swap(s);weight.swap(w);
        }
        value.resize(ts::Hexes);for(unsigned h=0;h<ts::Hexes;++h)value[h]=weight[h]>1e-4f?sum[h]/weight[h]:0.0f;
    }
    float at(double col,double row) const {   // between the cells
        double s=0,w=0;const int c0=static_cast<int>(std::floor(col));
        for(int c=c0-1;c<=c0+2;++c) {
            if(c<0 || c>=static_cast<int>(ts::Side))continue;
            const double shift=(c&1)?0.0:0.5;const int r0=static_cast<int>(std::floor(row-shift));
            for(int r=r0-1;r<=r0+2;++r) {
                if(r<0 || r>=static_cast<int>(ts::Side))continue;
                const double dx=(c-col)*0.8660254,dz=r+shift-row,d=1.0-(dx*dx+dz*dz)/2.25;if(d<=0)continue;
                s+=d*d*value[static_cast<unsigned>(r)*ts::Side+static_cast<unsigned>(c)];w+=d*d;
            }
        }
        return w>0?static_cast<float>(s/w):0.0f;
    }
};
// map1224-38 (user 「이렇게 돌기같은거 대체뭐야」): land brought down below the water showed as a sheet of shallow water with the middle of every cell
// sticking out, because only the middles were kept above it. Every handle of the land goes through this instead: high land as it is, low land level just above the water.
inline float dry(float v) {constexpr float knee=520.0f,floor=480.0f;return v>=knee?v:floor+(knee-floor)*std::exp((v-knee)/(knee-floor));}
inline bool wet_kind(unsigned t) {return ts::water(t) || t==18;}   // a harbour stands in the water
inline unsigned drowned(const Ground &g,const std::vector<Cell> &cells) {   // corners between land cells only that lie under the water
    unsigned bad=0;for(unsigned id=0;id<ts::Corners;++id) {
        unsigned q[3];const unsigned n=ts::cells_of_corner(id,q);bool land=n>0;for(unsigned i=0;i<n;++i)land=land && !wet_kind(cells[q[i]].terrain);
        if(land && g.corner[id]<ts::WaterLevel)++bad;}
    return bad;
}
inline Ground ground(const ts::Original &o,const std::vector<Cell> &cells) {
    Ground out;if(!o.ready() || cells.size()!=ts::Hexes)return out;
    Lie lie;lie.read(o);std::vector<float> centre(ts::Hexes),lift(ts::Hexes);
    auto shown=[&](unsigned h) {return static_cast<unsigned>(cells[h].terrain);};
    for(unsigned h=0;h<ts::Hexes;++h) {
        const Cell &c=cells[h];const unsigned s=c.source<ts::Hexes?c.source:h,t=shown(h);
        lift[h]=ts::water(t) || t==18?0.0f:lie.at(c.x/64.0,c.z/64.0)-lie.value[s];
        centre[h]=ts::keep_side(wet_kind(t)?o.centre[s]+lift[h]:dry(o.centre[s]+lift[h]),t);
    }
    // mapfix1230 (user 2026-12-30 「산길인데 직관적이지가 안잖아」, 「성은 들어서면 평평하게 기능 써야되는거아니야? 지형에 파묻히면 대충만든티가 나잖아」): the heights are worked out
    // cell by cell above, so a castle lay at the foot of cliffs and a mountain path jumped from cell to cell. Measured on the original map: the 12 cells round a castle
    // stand 4 above it (median; 98 at most), the next ring 66 (90 %: 134), joined path cells differ by 17, the mountains beside a path stand 70 above it.
    auto castle=[&](unsigned h) {if(shown(h)!=16)return false;for(unsigned n=0;n<6;++n) {const int q=ts::neighbour(h,n);if(q<0 || shown(static_cast<unsigned>(q))!=16)return false;}return true;};
    auto rings=[&](unsigned h,unsigned reach,auto &&visit) {   // visit(cell, distance), nearest first
        std::vector<unsigned> ring{h},seen{h};
        for(unsigned d=1;d<=reach;++d) {std::vector<unsigned> next;
            for(unsigned x:ring)for(unsigned n=0;n<6;++n) {const int q=ts::neighbour(x,n);if(q<0)continue;const unsigned u=static_cast<unsigned>(q);if(std::find(seen.begin(),seen.end(),u)!=seen.end())continue;seen.push_back(u);next.push_back(u);visit(u,d);}
            ring.swap(next);}
    };
    auto set=[&](unsigned h,float to) {lift[h]+=to-centre[h];centre[h]=to;};
    auto path=[&](unsigned h) {const unsigned t=shown(h);return t==2 || t==11;};
    auto beside=[&](unsigned h,auto &&of,float &mean) {float sum=0;unsigned n=0;for(unsigned k=0;k<6;++k) {const int q=ts::neighbour(h,k);if(q>=0 && of(static_cast<unsigned>(q))) {sum+=centre[static_cast<unsigned>(q)];++n;}}if(n)mean=sum/static_cast<float>(n);return n>0;};
    std::vector<unsigned> castles;for(unsigned h=0;h<ts::Hexes;++h)if(castle(h))castles.push_back(h);
    std::vector<uint8_t> held(ts::Hexes,0);
    {   // the castle and its yard share the lift of the middle, the next two rings lead over to the land around
        const std::vector<float> own=lift;
        for(unsigned h:castles) {held[h]=1;rings(h,4,[&](unsigned u,unsigned d) {if(wet_kind(shown(u)))return;if(!held[u])lift[u]=own[u]+(own[h]-own[u])*(d<=2?1.0f:d==3?0.6f:0.3f);if(d<=2 && (path(u) || shown(u)==16))held[u]=1;});}
        for(unsigned h=0;h<ts::Hexes;++h) {const unsigned s=cells[h].source<ts::Hexes?cells[h].source:h,t=shown(h);centre[h]=ts::keep_side(wet_kind(t)?o.centre[s]+lift[h]:dry(o.centre[s]+lift[h]),t);}
    }
    {   // a road climbs evenly
        std::vector<float> z=centre;
        for(unsigned turn=0;turn<60;++turn) {std::vector<float> y=z;
            for(unsigned h=0;h<ts::Hexes;++h)if(path(h) && !held[h]) {float a=0;unsigned k=0;for(unsigned n=0;n<6;++n) {const int q=ts::neighbour(h,n);if(q<0)continue;const unsigned u=static_cast<unsigned>(q),t=shown(u);if(path(u) || (t>=15 && t<=17)) {a+=z[u];++k;}}if(k)y[h]=0.4f*z[h]+0.6f*a/static_cast<float>(k);}
            z.swap(y);}
        for(unsigned h=0;h<ts::Hexes;++h)if(path(h) && !held[h])set(h,z[h]);
    }
    const std::vector<float> road=centre;   // the open ground beside a road keeps its level, the mountains beside a mountain path stand above it but do not wall it in
    for(unsigned h=0;h<ts::Hexes;++h) {const unsigned t=shown(h);float at=0;if(!held[h] && !path(h) && t<=6 && beside(h,path,at))set(h,(std::min)((std::max)(road[h],at-40.0f),at+60.0f));}
    for(unsigned h=0;h<ts::Hexes;++h) {const unsigned t=shown(h);float at=0;if(held[h] || t<8 || t>10 || !beside(h,[&](unsigned u){return shown(u)==11;},at))continue;const float step=static_cast<float>(t-7u);set(h,(std::min)((std::max)(road[h],at+30.0f*step),at+80.0f*step));}
    // The land around a place rises step by step; without it the cliff only moved one cell out. The steps are the original's own 90 % (castle ring 3: 134, town 31 / 195 / 521,
    // mountain path ring 2: 754, ring 3: 829). Gates stand between walls there as well (811), they have none.
    auto slope=[&](unsigned h,std::initializer_list<float> above) {
        rings(h,static_cast<unsigned>(above.size()),[&](unsigned u,unsigned d) {const unsigned t=shown(u);const float top=centre[h]+*(above.begin()+(d-1));if(centre[u]>top && !held[u] && !path(u) && !wet_kind(t) && (t<15 || t==19 || t==22 || t==23))set(u,top);});};
    for(unsigned h=0;h<ts::Hexes;++h)if(shown(h)==11 && !held[h])slope(h,{240.0f,600.0f,900.0f});
    for(unsigned h=0;h<ts::Hexes;++h)if(shown(h)==15)slope(h,{40.0f,200.0f,520.0f,890.0f});
    for(unsigned h:castles)slope(h,{0.0f,60.0f,130.0f,280.0f,480.0f,750.0f});
    // a cliff drops away from the ground beside it (original: 109 below the walked cells, 90 % at least 17 below), it is no wall
    for(unsigned h=0;h<ts::Hexes;++h) {if(shown(h)!=20)continue;float at=1e9f;for(unsigned n=0;n<6;++n) {const int q=ts::neighbour(h,n);if(q<0)continue;const unsigned t=shown(static_cast<unsigned>(q));if((t>=1 && t<=5) || t==11 || (t>=15 && t<=17))at=(std::min)(at,centre[static_cast<unsigned>(q)]);}
        if(at<1e8f && centre[h]>at-20.0f)set(h,at-20.0f);}
    out.word.resize(ts::Hexes);out.corner.assign(ts::Corners,static_cast<uint16_t>(0xFFFF));
    for(unsigned h=0;h<ts::Hexes;++h)out.word[h]=ts::cell_word(centre[h],cells[h].source,false);
    for(unsigned id=0;id<ts::Corners;++id) {
        unsigned q[3];const unsigned n=ts::cells_of_corner(id,q);if(!n)continue;
        float sum[3]={},from=0,low=1e9f,high=-1e9f;unsigned have[3]={};bool like=true;
        for(unsigned i=0;i<n;++i) {
            const ts::Kind k=ts::kind(shown(q[i]));const unsigned slot=k==ts::Water?0u:k==ts::Flat?1u:2u;sum[slot]+=centre[q[i]];++have[slot];
            unsigned at=0;while(at<6 && ts::corner_of(q[i],at)!=id)++at;
            const unsigned s=cells[q[i]].source,twin=ts::corner_of(s,at<6?at:0);const float v=o.corner[twin]+lift[q[i]];
            from+=v;low=(std::min)(low,v);high=(std::max)(high,v);
            // the source's corner lies between the same kinds of ground
            unsigned p[3],there[3]={};const unsigned m=ts::cells_of_corner(twin,p);for(unsigned j=0;j<m;++j) {const ts::Kind z=ts::kind(o.terrain[p[j]]);++there[z==ts::Water?0u:z==ts::Flat?1u:2u];}
            unsigned here[3]={};for(unsigned j=0;j<n;++j) {const ts::Kind z=ts::kind(shown(q[j]));++here[z==ts::Water?0u:z==ts::Flat?1u:2u];}
            like=like && m==n && std::equal(here,here+3,there);
        }
        const float wet=have[0]?sum[0]/have[0]:0,flat=have[1]?sum[1]/have[1]:0,peak=have[2]?sum[2]/have[2]:0;
        const float land=!have[2]?flat:!have[1]?peak:flat+(have[2]>have[1]?0.33f:have[0]?0.2f:0.11f)*(peak-flat);
        float v=!have[0]?land:have[0]==n?wet:have[0]*2>n?0.33f*land+0.486f*wet:0.546f*land+0.449f*wet;
        if(like)v=from/n;else if(have[0]==0 && (have[1]==0 || have[2]==0))v=0.5f*v+0.5f*from/n;
        bool ashore=true;for(unsigned i=0;i<n;++i)ashore=ashore && !wet_kind(shown(q[i]));
        if(ashore)v=dry(v);
        out.corner[id]=static_cast<uint16_t>(ts::height_word(v));
    }
    // The editor's own 「평평하게」 brush (terrain_shape::level) over every castle with its yard, and over every gate: the places' automatic pads (terrain_render pad_on) stay
    // off where the original map had water (map1223-61: 44 of 315 castle cells of 역경), so a castle stood half flat.
    struct Drawn:ts::View {
        const Ground &g;const std::vector<Cell> &c;Drawn(const Ground &a,const std::vector<Cell> &b):g(a),c(b) {}
        unsigned now(unsigned h) const override {return c[h].terrain;}float centre(unsigned h) const override {return ts::cell_centre(g.word[h]);}
        float corner(unsigned id) const override {return g.corner[id];}bool shaped(unsigned) const override {return true;}unsigned source(unsigned h) const override {return c[h].source;}
    };
    auto flat=[&](const std::vector<unsigned> &yard,float to) {
        const ts::Change change=ts::level(Drawn(out,cells),yard,to);
        for(const auto &x:change.cell)out.word[x.first]=ts::cell_word(x.second.centre,x.second.source,false);
        for(const auto &x:change.corner) {unsigned q[3];const unsigned n=ts::cells_of_corner(x.first,q);bool wet=false;for(unsigned i=0;i<n;++i)wet=wet || wet_kind(shown(q[i]));if(!wet)out.corner[x.first]=static_cast<uint16_t>(ts::height_word(x.second));}
    };
    std::vector<uint8_t> done(ts::Hexes,0);
    for(unsigned h:castles) {std::vector<unsigned> yard{h};rings(h,2,[&](unsigned u,unsigned d) {if(d==1 || (path(u) && !wet_kind(shown(u))))yard.push_back(u);});flat(yard,ts::cell_centre(out.word[h]));}
    for(unsigned h=0;h<ts::Hexes;++h)if(shown(h)==17 && !done[h]) {
        std::vector<unsigned> gate{h};done[h]=1;for(size_t i=0;i<gate.size();++i)for(unsigned n=0;n<6;++n) {const int q=ts::neighbour(gate[i],n);if(q>=0 && shown(static_cast<unsigned>(q))==17 && !done[static_cast<unsigned>(q)]) {done[static_cast<unsigned>(q)]=1;gate.push_back(static_cast<unsigned>(q));}}
        std::vector<float> v;for(unsigned x:gate)v.push_back(ts::cell_centre(out.word[x]));std::nth_element(v.begin(),v.begin()+static_cast<std::ptrdiff_t>(v.size()/2),v.end());flat(gate,v[v.size()/2]);
    }
    return out;
}
// 「산길 흙」 of the editor's 바닥 무늬 (terrainpaint): by itself a mountain path that was not one on the original map gets the floor of the mountains, the original's 494 path cells have this one.
inline uint32_t soil(unsigned terrain) {uint32_t w=0;if(terrain==11)for(unsigned k=0;k<6;++k)w=ts::paint_with(w,k,4);return w;}
}
