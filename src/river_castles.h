// Which castles send 조타 ships out (audit1226-24, user 2026-12-27 「시나리오 새맵에서도 이식되게할 일반규칙」, 「원작맵 시나리오 조타는 안건드리는조건으로」).
// Pure: the map's terrain numbers, its castles and its ports in, the castles out. Used by native_river_castles.inl (combat module), the tests and
// tools/map_mock/helm_castles.cpp (the check of a battlefield). The rule's text for people: the skill san14-battle-preset, section 1-3.
//  1. The original map keeps the user's own seven castles of the 장강 with their order; no rule touches it.
//  2. A map of its own: a castle with a port at big water (대하 14 / 격류 24, 150 joined cells or more) and 60 cells of big water within 15 cells.
//     First those with a port of another castle within 24 cells (a far island has nobody to face), then the most such ports, then the most water. Every force uses the first three it holds, and only its first one is helped by
//     the others, as 시상 is on the original map.
//  3. No such castle: nobody is bound to one and no ship sails.
//  4. What the scenario's file says (OpKind::RiverRule) comes before 2 and 3.
#pragma once
#include <stdint.h>
#include <algorithm>
#include <vector>
namespace river_castles {
constexpr unsigned Side=220,Cells=Side*Side,Bases=128;
constexpr int Near=15,Reach=2,Moved=5,Across=24;   // the ring of a castle; a port's distance to its water; how far one of the seven may stand from its old place; a port that faces another
constexpr unsigned Body=150,Water=60,PerForce=3;   // joined cells of big water; cells of it in the ring; castles a force uses
struct Castle {unsigned id,cell;};
struct Port {unsigned city,cell;};
// The user's table for the original map, in his order (local184, local185): 시상 28 > 건업 25 > 여강 13 > 강릉 35 > 강하 32 > 장사 36 > 무릉 37.
constexpr unsigned Seven=7,TableHelped=28,TableClosed=33;   // 33 신야: the 한수 above 경릉 (2026-12-07)
struct Home {unsigned id,cell,water[6];};   // its place on the original map and the big water within Near cells, by the side it lies on
constexpr Home table[Seven]={
#include "river_castles_table.inl"
};
struct Chosen {
    bool original=false,written=false;
    unsigned n=0;uint8_t id[Bases]={};             // in order
    uint8_t rank[Bases]={};                        // by base number: its place in the order from 1, 0 = none
    uint8_t closed[Bases]={};                      // the river regions of this city are not sailed
    unsigned helped=0;                             // 0 = each force's own first castle
    void add(unsigned c) {if(c && c<Bases && !rank[c]) {id[n++]=static_cast<uint8_t>(c);rank[c]=static_cast<uint8_t>(n);}}
};
inline bool big(unsigned t) {return t==14 || t==24;}
inline int distance(unsigned a,unsigned b) {   // an even column lies half a cell lower (sortie_policy.h neighbor)
    const auto cube=[](unsigned h,int &x,int &z) {const int c=static_cast<int>(h%Side);x=c;z=static_cast<int>(h/Side)-(c+(c&1))/2;};
    int xa,za,xb,zb;cube(a,xa,za);cube(b,xb,zb);
    const int dx=xa-xb,dz=za-zb,dy=-dx-dz;return (std::max)({dx<0?-dx:dx,dy<0?-dy:dy,dz<0?-dz:dz});
}
template<class F> void within(unsigned at,int r,const F &f) {   // every cell at most r cells from `at`, `at` too
    if(at>=Cells)return;
    const int c=static_cast<int>(at%Side),y=static_cast<int>(at/Side);
    for(int j=(std::max)(0,y-r-1);j<=(std::min)(static_cast<int>(Side)-1,y+r+1);++j)for(int i=(std::max)(0,c-r);i<=(std::min)(static_cast<int>(Side)-1,c+r);++i) {
        const unsigned h=static_cast<unsigned>(j)*Side+static_cast<unsigned>(i);if(distance(at,h)<=r)f(h);
    }
}
inline unsigned side_of(unsigned from,unsigned h) {   // 0..5: left / right, and of each the upper, the middle and the lower part
    const int dx=static_cast<int>(h%Side)-static_cast<int>(from%Side),dy=static_cast<int>(h/Side)-static_cast<int>(from/Side);
    return (dx<0?0u:3u)+(dy<-5?0u:dy<=5?1u:2u);
}
// The original land along the 장강: the seven castles stand (within five cells) where they stood, and the water around their old places is nine
// tenths the old one. Officers, forces and small changes of the ground do not make a new map.
template<class Terrain> bool original_map(const Terrain &terrain,const std::vector<Castle> &castles) {
    unsigned all=0,off=0;
    for(const Home &h:table) {
        const auto c=std::find_if(castles.begin(),castles.end(),[&](const Castle &x){return x.id==h.id;});
        if(c==castles.end() || c->cell>=Cells || distance(c->cell,h.cell)>Moved)return false;
        unsigned now[6]={};within(h.cell,Near,[&](unsigned x){if(big(terrain(x)))++now[side_of(h.cell,x)];});
        for(unsigned k=0;k<6;++k) {all+=h.water[k];off+=now[k]>h.water[k]?now[k]-h.water[k]:h.water[k]-now[k];}
    }
    return off*10<=all;
}
struct Seen {unsigned id,ports,water,facing;};   // what the rule counted for a castle; facing = ports of other castles across its water
template<class Terrain> std::vector<Seen> count(const Terrain &terrain,const std::vector<Castle> &castles,const std::vector<Port> &ports) {
    std::vector<uint8_t> wide(Cells,0),seen(Cells,0);std::vector<unsigned> run;
    for(unsigned h=0;h<Cells;++h)if(!seen[h] && big(terrain(h))) {
        run.assign(1,h);seen[h]=1;
        for(size_t i=0;i<run.size();++i) {const unsigned at=run[i];within(at,1,[&](unsigned x){if(!seen[x] && big(terrain(x))) {seen[x]=1;run.push_back(x);}});}
        if(run.size()>=Body)for(unsigned x:run)wide[x]=1;
    }
    std::vector<Seen> out;std::vector<Port> open;
    for(const Port &p:ports) {bool on=false;within(p.cell,Reach,[&](unsigned x){on=on || wide[x];});if(on)open.push_back(p);}
    for(const Castle &c:castles) {
        if(!c.id || c.id>=Bases || c.cell>=Cells)continue;
        Seen s{c.id,0,0,0};within(c.cell,Near,[&](unsigned x){s.water+=wide[x];});
        for(const Port &p:open)if(p.city==c.id)++s.ports;
            else for(const Port &q:open)if(q.city==c.id && distance(p.cell,q.cell)<=Across) {++s.facing;break;}
        out.push_back(s);
    }
    std::stable_sort(out.begin(),out.end(),[](const Seen &a,const Seen &b){return !a.facing!=!b.facing?a.facing>0:a.ports!=b.ports?a.ports>b.ports:a.water!=b.water?a.water>b.water:a.id<b.id;});
    return out;
}
// What the scenario says, by base number: castle = its place in the order (0 = not named), helped = this one, closed = its rivers.
struct Written {const volatile uint8_t *castle=nullptr,*closed=nullptr;unsigned helped=0;};
template<class Terrain> Chosen choose(const Terrain &terrain,const std::vector<Castle> &castles,const std::vector<Port> &ports,const Written &w={}) {
    Chosen r;
    std::vector<std::pair<unsigned,unsigned>> named;
    if(w.castle)for(const Castle &c:castles)if(c.id && c.id<Bases && w.castle[c.id])named.push_back({w.castle[c.id],c.id});
    r.written=!named.empty();r.original=!r.written && original_map(terrain,castles);
    if(r.written) {std::sort(named.begin(),named.end());for(const auto &p:named)r.add(p.second);}
    else if(r.original) {for(const Home &h:table)r.add(h.id);r.helped=TableHelped;r.closed[TableClosed]=1;}
    else for(const Seen &s:count(terrain,castles,ports))if(s.ports && s.water>=Water)r.add(s.id);
    if(w.helped && r.rank[w.helped<Bases?w.helped:0u])r.helped=w.helped;
    if(w.closed)for(unsigned c=1;c<Bases;++c)if(w.closed[c])r.closed[c]=1;
    return r;
}
// The castles a force uses: all it holds of the table and of what the scenario names, else its first three. holds(id) = the force owns it.
template<class Holds> unsigned of_force(const Chosen &c,const Holds &holds,uint8_t *out) {   // out: Bases bytes
    unsigned n=0;const unsigned most=c.original || c.written?Bases:PerForce;
    for(unsigned i=0;i<c.n && n<most;++i)if(holds(c.id[i]))out[n++]=c.id[i];
    return n;
}
inline unsigned helped_of(const Chosen &c,const uint8_t *own,unsigned n) {return c.helped?c.helped:n?own[0]:0u;}
// Officers with 조타: a castle of the order that has none takes one from the last castle that has two or more (local184). move(from, to) = one went.
template<class Move> void fill_empty(const uint8_t *order,unsigned n,unsigned *crew,const Move &move) {
    for(unsigned i=0;i<n;++i) {
        const unsigned c=order[i];if(crew[c])continue;
        for(unsigned j=n-1;j>i;--j) {const unsigned d=order[j];if(crew[d]>=2 && move(d,c)) {--crew[d];++crew[c];break;}}
    }
}
inline unsigned fewest(const uint8_t *order,unsigned n,const unsigned *crew) {unsigned to=0;for(unsigned i=0;i<n;++i)if(!to || crew[order[i]]<crew[to])to=order[i];return to;}
// Nobody else is on the river: every castle of the list is the force's own (local153 「한세력이 모두 점령하고 있으면 고정할필요 없지 않아?」).
template<class Holds> bool alone(const Chosen &c,const Holds &holds) {for(unsigned i=0;i<c.n;++i)if(!holds(c.id[i]))return false;return true;}
}
