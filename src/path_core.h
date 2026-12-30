#pragma once
// path_core.h (2026-12-08, user: "이동비용 길찾기 게임렉제거 모드에 통합 → 실게임 → 엔진도 같은 바탕"):
// landmark (ALT) lower bounds on a hex map where a step pays the cost of the cell it enters. No game access: the caller
// gives one entering cost per cell (0 = the cell is never entered) and six neighbours per cell (>= cells = none).
// Shared by the mod (native_path_fast.inl, [performance] path_alt) and the headless engine (San14Headless/native).
//
// Metric d(a->b) = sum of the costs of the cells entered from a to b (b counted, a not). The mod's 184D60 search grows
// from the goal and pays each entered cell, so a node v still owes exactly d(v->start) (start counted, v not).
// Triangle bounds for d(v->s) with landmark L: d(L->s) - d(L->v) and d(v->L) - d(s->L).
// A bound stays a lower bound for any search whose step costs are >= the costs given here (blocked cells, extra terms,
// occupied cells only raise the true cost), as long as no cell with cost 0 here is entered by that search.
#include <cstdint>
#include <cstddef>
#include <vector>
#include <queue>
#include <utility>
#include <functional>
#include <algorithm>

namespace path_core {
constexpr std::uint32_t kInf=0xFFFFFFFFu;

inline std::uint64_t hash_costs(const std::uint32_t *cost,unsigned cells) {
    std::uint64_t h=1469598103934665603ull;   // FNV-1a
    for(unsigned i=0;i<cells;++i) {h^=cost[i];h*=1099511628211ull;}
    return h;
}

// Dijkstra from src. reverse=false: dist[v]=d(src->v). reverse=true: dist[v]=d(v->src).
// Neighbours must be symmetric (hex grid). dist has cells entries.
inline void dijkstra(const std::uint32_t *cost,const unsigned *nb,unsigned cells,unsigned src,bool reverse,std::uint32_t *dist) {
    std::fill(dist,dist+cells,kInf);
    if(src>=cells)return;
    using Item=std::pair<std::uint32_t,unsigned>;
    std::vector<Item> store;store.reserve(cells);
    std::priority_queue<Item,std::vector<Item>,std::greater<Item>> open(std::greater<Item>(),std::move(store));
    dist[src]=0;open.push(Item{0,src});
    while(!open.empty()) {
        const Item top=open.top();open.pop();
        const unsigned u=top.second;
        if(top.first!=dist[u])continue;
        if(reverse && !cost[u])continue;   // u cannot be entered: no cell reaches the landmark through u
        for(unsigned k=0;k<6;++k) {
            const unsigned v=nb[static_cast<std::size_t>(u)*6+k];
            if(v>=cells)continue;
            std::uint32_t step;
            if(reverse)step=cost[u];        // v -> u pays u
            else {if(!cost[v])continue;step=cost[v];}
            const std::uint32_t nd=top.first+step;
            if(nd<dist[v]) {dist[v]=nd;open.push(Item{nd,v});}
        }
    }
}

struct Landmarks {
    unsigned cells=0,count=0;
    std::uint64_t hash=0;
    std::vector<unsigned> id;
    std::vector<std::uint32_t> from,to;   // from[l*cells+v]=d(L->v), to[l*cells+v]=d(v->L)

    // Farthest-point choice: the first landmark is the enterable cell farthest from the first enterable cell, each next one
    // the cell farthest (by the smallest forward distance) from those already chosen.
    bool build(const std::uint32_t *cost,const unsigned *nb,unsigned n,unsigned want) {
        cells=n;count=0;id.clear();hash=hash_costs(cost,n);
        unsigned first=n;
        for(unsigned i=0;i<n;++i)if(cost[i]) {first=i;break;}
        if(first>=n || !want)return false;
        from.assign(static_cast<std::size_t>(want)*n,kInf);to.assign(static_cast<std::size_t>(want)*n,kInf);
        std::vector<std::uint32_t> scratch(n),closest(n,kInf);
        dijkstra(cost,nb,n,first,false,scratch.data());
        // te1222-29: an edited map can close a pocket around the first cell. Landmarks inside it would know nothing of the rest (the routes stay
        // right, only slower), so the start moves to a part of the map that holds at least half of the enterable cells, else the largest part.
        {
            std::size_t all=0,part=0;for(unsigned i=0;i<n;++i)if(cost[i]) {++all;part+=scratch[i]!=kInf;}
            if(part*2<all) {
                std::vector<std::uint8_t> seen(n,0);std::vector<unsigned> stack;std::size_t most=0;
                for(unsigned i=0;i<n;++i)if(cost[i] && !seen[i]) {
                    std::size_t size=0;stack.assign(1,i);seen[i]=1;
                    while(!stack.empty()) {
                        const unsigned u=stack.back();stack.pop_back();++size;
                        for(unsigned k=0;k<6;++k) {const unsigned v=nb[static_cast<std::size_t>(u)*6+k];if(v<n && cost[v] && !seen[v]) {seen[v]=1;stack.push_back(v);}}
                    }
                    if(size>most) {most=size;first=i;}
                }
                dijkstra(cost,nb,n,first,false,scratch.data());
            }
        }
        unsigned pick=first;std::uint32_t best=0;
        for(unsigned i=0;i<n;++i)if(cost[i] && scratch[i]!=kInf && scratch[i]>best) {best=scratch[i];pick=i;}
        for(unsigned l=0;l<want;++l) {
            std::uint32_t *f=&from[static_cast<std::size_t>(l)*n],*t=&to[static_cast<std::size_t>(l)*n];
            dijkstra(cost,nb,n,pick,false,f);
            dijkstra(cost,nb,n,pick,true,t);
            id.push_back(pick);count=l+1;
            unsigned next=n;best=0;
            for(unsigned i=0;i<n;++i) {
                if(f[i]<closest[i])closest[i]=f[i];
                if(cost[i] && closest[i]!=kInf && closest[i]>best) {best=closest[i];next=i;}
            }
            if(next>=n)break;
            pick=next;
        }
        return count>0;
    }
    // Lower bound of d(v->s); 0 when nothing is known.
    std::uint32_t bound(unsigned v,unsigned s) const {
        if(v>=cells || s>=cells || v==s)return 0;
        std::uint32_t best=0;
        for(unsigned l=0;l<count;++l) {
            const std::size_t base=static_cast<std::size_t>(l)*cells;
            const std::uint32_t fs=from[base+s],fv=from[base+v],tv=to[base+v],ts=to[base+s];
            if(fs!=kInf && fv!=kInf && fs>fv && fs-fv>best)best=fs-fv;
            if(tv!=kInf && ts!=kInf && tv>ts && tv-ts>best)best=tv-ts;
        }
        return best;
    }
};

// City ring rule (2026-12-09, user: "성은 중심 1헥스 인접 1헥스 총 7헥스까지가 성범위라서 부대가 이동할수 없는 타일인데 …
// 예상 루트가 성 인접헥스를 가로질러가는것처럼보여"; 2026-12-10 hl1210-21 「아군성도 둘레를 돌아가야지.. 성은 원래 가로질러서 못가
// 실제 이동경로를 보고 싶은거야」). Original 18B410 for a unit and a city cell (terrain 16, 7 per castle): the whole castle is open
// to a unit standing on its centre (param_5), and to a unit ordered to occupy (0xE) / 0x10 or targeting that city while its own
// cell is 3 or more from the centre (San14Library docs/orig/functions.md 18B410). The route editor keeps the unit copy on the
// departure city for every leg (7C5000), so a leg from a relay crossed the departure castle; a route planned from afar crossed an
// attacked castle. The re-planned daily move walks around both. With the rule on, every castle cell the original allows is refused
// except: the goal cell, any cell of the goal castle (centre as goal), and the castle the search itself starts on (leaving it
// through the ring). Own castles too (12-10). Game-free: the engine passes the same facts from its own map.
inline bool city_ring_refused(unsigned cell,unsigned centre,unsigned goal,unsigned start) {
    return !(cell==goal || centre==goal || start==centre);
}

// ZOC (2026-12-10, user 「ZOC부터 진행」; original 2B7BC0, read by the daily movement points 26AB00). The original builds
// six lists per call (26D240 for radius 1, 2, 3: units 2AA0A0 + buildings 2A9E30) and one more for the hostile cells,
// each under the game's list lock. The answer only needs one walk over the 36 cells within 3 hexes (centre excluded):
//   n_r = hostile units on cells within r (no dedupe, one per cell) + distinct hostile buildings with a cell within r
//   H   = cells within 3 owned by a hostile force
//   zoc = w1*n1 + w2*(n2-n1) + w3*(n3-n2) + wh*(H-n3)   (int, wrapping as the original's 32-bit arithmetic)
// Nothing is remembered between calls: units move and cells change owner inside one tick. Game-free: the caller decides
// what is hostile and passes ring numbers (1..3); the headless engine passes the same facts from its own map.
struct ZocTally {
    int units[4]={0,0,0,0};
    int hostile_cells=0;
    int buildings=0;
    std::uintptr_t building[36]={};
    unsigned char building_ring[36]={};
    void unit(int ring) {if(ring>=1 && ring<=3)++units[ring];}
    void cell(bool hostile) {if(hostile)++hostile_cells;}
    void hostile_building(std::uintptr_t id,int ring) {   // one building can cover several cells (a city has 7)
        if(ring<1 || ring>3)return;
        for(int i=0;i<buildings;++i)if(building[i]==id) {
            if(ring<building_ring[i])building_ring[i]=static_cast<unsigned char>(ring);
            return;
        }
        if(buildings<36) {building[buildings]=id;building_ring[buildings]=static_cast<unsigned char>(ring);++buildings;}
    }
    int within(int r) const {
        int n=0;
        for(int d=1;d<=r && d<=3;++d)n+=units[d];
        for(int i=0;i<buildings;++i)if(building_ring[i]<=r)++n;
        return n;
    }
    int value(int w1,int w2,int w3,int wh) const {
        const unsigned n1=static_cast<unsigned>(within(1)),n2=static_cast<unsigned>(within(2)),n3=static_cast<unsigned>(within(3));
        const unsigned h=static_cast<unsigned>(hostile_cells);
        return static_cast<int>((n3-n2)*static_cast<unsigned>(w3)+(h-n3)*static_cast<unsigned>(wh)+
                                (n2-n1)*static_cast<unsigned>(w2)+static_cast<unsigned>(w1)*n1);
    }
};
}   // namespace path_core
