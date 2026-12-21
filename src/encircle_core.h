#pragma once
// 포위점령 rules as pure calculation (encircle1218, user 2026-12-18 「이건 나중에 컴퓨터가 수비에쓸 판단에도 쓸거니까 … 여러기능이 빌려쓸 수 있게」).
// No state, no game call: any DLL includes it and fills Map / Hostile itself (docs/NEW_FEATURE_GUIDE.md 5, calculation only = shared header).
// Original (1a4a447d; San14Library docs/orig/rules_movement.md 10.1): 42E5A0 looks, for every region a force newly holds, at the hostile
// neighbours (42C0F0, hostile = 2CC630) and floods from each over regions the force does not hold (42D1D0). The flood fails when it
// meets a region with flag +0x38 bit 0x40 (edge). A flood that does not fail is taken whole, whoever held its regions.
#include <algorithm>
#include <bitset>
#include <cstdint>
#include <vector>
namespace encircle_core {
constexpr int kRegions=501,kForces=52;
using Set=std::bitset<kRegions>;
struct Map {
    uint16_t adj[kRegions][8]={};
    uint8_t n[kRegions]={};        // neighbours in adj
    bool edge[kRegions]={};        // +0x38 bit 0x40
    uint8_t owner[kRegions]={};    // holder of the region's base cell
    bool hard[kRegions]={};        // a castle or a gate: outposts and ports are proposed before it (user 2026-12-18 「성은 점령하기 어렵잖아」)
    bool live(int r) const {return r>0 && r<kRegions && n[r]>0;}
};
struct Hostile {bool h[kForces][kForces]={};};   // [force][holder], 2CC630
inline Set held(const Map &m,int p) {Set s;for(int r=1;r<kRegions;++r)if(m.live(r) && m.owner[r]==p)s.set(r);return s;}
// What force p takes by encirclement when it newly holds the regions of taken, on top of own.
inline Set gain(const Map &m,const Hostile &h,int p,const Set &own,const std::vector<int> &taken) {
    Set mine=own,out,open;
    for(int x:taken)mine.set(x);
    std::vector<int> stack;
    for(int x:taken)for(int k=0;k<m.n[x];++k) {
        const int s=m.adj[x][k];
        if(mine[s] || out[s] || open[s] || m.edge[s] || !h.h[p][m.owner[s]])continue;
        Set seen;bool closed=true;
        stack.assign(1,s);seen.set(s);
        while(!stack.empty()) {
            const int r=stack.back();stack.pop_back();
            if(m.edge[r])closed=false;   // keep flooding: the whole open part is known afterwards
            for(int j=0;j<m.n[r];++j) {const int q=m.adj[r][j];if(!mine[q] && !seen[q]) {seen.set(q);stack.push_back(q);}}
        }
        if(closed)out|=seen;else open|=seen;
    }
    return out;
}
struct Find {uint8_t force;uint16_t a,b;uint16_t size,lost;Set gain;uint8_t hard=0;};   // b = 0: one region; lost = regions of gain held by victim; hard = castles and gates of a, b (victim 0 only)
// Cut vertices of the graph of regions not in mine, seen from outside (the edge regions): cut[y] = taking y closes something off.
struct Cuts {
    const Map &m;const Set &mine;int disc[kRegions]={},low[kRegions]={},clock=0;Set cut;
    Cuts(const Map &map,const Set &own):m(map),mine(own) {
        for(int r=1;r<kRegions;++r)if(m.live(r) && m.edge[r] && !mine[r] && !disc[r])walk(r,0);
    }
    int walk(int r,int from) {
        disc[r]=low[r]=++clock;
        if(m.edge[r])low[r]=0;   // an edge region hangs on the outside itself
        for(int k=0;k<m.n[r];++k) {
            const int q=m.adj[r][k];
            if(q==from || mine[q] || !m.live(q))continue;
            if(disc[q])low[r]=(std::min)(low[r],disc[q]);
            else {
                const int l=walk(q,r);low[r]=(std::min)(low[r],l);
                if(l>=disc[r])cut.set(r);
            }
        }
        return low[r];
    }
};
// Every one region, and every pair of regions, held by a holder in from[] whose taking by p encircles something. A pair is listed only
// when it takes more than its two regions do one by one. victim > 0: only finds that cost the victim at least one region.
inline void solve(const Map &m,const Hostile &h,int p,const bool (&from)[kForces],int victim,bool pairs,std::vector<Find> &out) {
    const Set own=held(m,p),theirs=victim>0?held(m,victim):Set();
    const auto can=[&](int r) {return m.live(r) && !own[r] && from[m.owner[r]] && h.h[p][m.owner[r]];};
    const auto add=[&](int a,int b,const Set &g) {
        const Set lost=g&theirs;
        if(victim>0 && lost.none())return;
        out.push_back({static_cast<uint8_t>(p),static_cast<uint16_t>(a),static_cast<uint16_t>(b),static_cast<uint16_t>(g.count()),
                       static_cast<uint16_t>(lost.count()),g,static_cast<uint8_t>(victim>0?0:(m.hard[a]?1:0)+(b && m.hard[b]?1:0))});
    };
    std::vector<Set> one(kRegions);
    for(int a=1;a<kRegions;++a)if(can(a)) {one[a]=gain(m,h,p,own,{a});if(one[a].any())add(a,0,one[a]);}
    if(!pairs)return;
    for(int a=1;a<kRegions;++a)if(can(a)) {
        Set mine=own;mine.set(a);
        const Cuts c(m,mine);
        for(int b=1;b<kRegions;++b) {
            if(b==a || !c.cut[b] || !can(b) || one[a][b] || one[b][a])continue;
            if(b<a) {   // found from b's side already, when a was a cut there
                Set other=own;other.set(b);
                const Cuts back(m,other);if(back.cut[a])continue;
            }
            const Set g=gain(m,h,p,own,{a,b});
            if((g&~one[a]&~one[b]).any())add((std::min)(a,b),(std::max)(a,b),g);
        }
    }
}
// What needs no castle first, then the smallest first (user 2026-12-18 「적은곳부터 오름차순 … 실전에서 쓸모가 있으니까」);
// for the victim's side the regions it loses count first.
inline void order(std::vector<Find> &v) {
    std::sort(v.begin(),v.end(),[](const Find &x,const Find &y) {
        if(x.hard!=y.hard)return x.hard<y.hard;
        if(x.lost!=y.lost)return x.lost<y.lost;
        if(x.size!=y.size)return x.size<y.size;
        if((x.b!=0)!=(y.b!=0))return x.b==0;
        if(x.force!=y.force)return x.force<y.force;
        return x.a!=y.a?x.a<y.a:x.b<y.b;
    });
}
// What p has to take so that exactly the picked regions are encircled: every region around them, castles and gates too (user 2026-12-18
// 「찍은지역만 계산하도록 바꿔 직접찍기는 성포함해서 … 직접찍은곳만~」). It is not the fewest takes: a line further out may be shorter, but it
// takes in land nobody picked.
enum class Plan {Ok,Edge,Ally,Closed,Nothing};   // Edge: a wanted region is an edge region; Ally: a region around is held by a force p
                                                 // cannot attack, or nothing starts the flood; Closed: nothing around is left to take
struct Answer {Plan plan=Plan::Nothing;std::vector<int> take;Set gain;};   // gain: the picked regions that fall
inline Answer plan(const Map &m,const Hostile &h,int p,const std::vector<int> &picked) {
    Answer a;const Set own=held(m,p);
    Set want,around;
    for(int r:picked)if(m.live(r) && !own[r]) {if(m.edge[r]) {a.plan=Plan::Edge;return a;}want.set(r);}
    if(want.none())return a;
    for(int r=1;r<kRegions;++r)if(want[r])for(int k=0;k<m.n[r];++k) {const int q=m.adj[r][k];if(m.live(q) && !own[q] && !want[q])around.set(q);}
    if(around.none()) {a.plan=Plan::Closed;a.gain=want;return a;}
    a.plan=Plan::Ally;
    for(int r=1;r<kRegions;++r)if(around[r] && !h.h[p][m.owner[r]])return a;
    for(int r=1;r<kRegions;++r)if(around[r])a.take.push_back(r);
    a.gain=gain(m,h,p,own,a.take)&want;
    if(a.gain.none())a.take.clear();else a.plan=Plan::Ok;
    return a;
}
}   // namespace encircle_core
