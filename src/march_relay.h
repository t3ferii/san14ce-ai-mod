#pragma once
// The bases beside the road of an attacking group (mission_v2 corridor, user 2026-10-23; shared since te1222-40, user 2026-12-23
// 「둘이 같은 기능을 쓰니까 … 기능을 빌려 쓸 수 있는거 아니야?」): the original walks the group's own list of area centres (troops +18, ten of them)
// on its way to the goal and captures each. This puts up to three more in its empty places: areas next to the goal first, then those nearest
// to the departure, none of them more than one area off the shortest way over the area links. A castle is never walked through.
// Pure calculation, no state and no switch: SAN14_CombatAI.dll (native_campaign.inl) and SAN14_ScenarioEditor.dll (scenario_editor_march.h)
// both use it; who does the work is told by combat.links march_relays (service_contracts.h).
// G: unsigned next(area,i)  the i-th (0..7) linked area, 0 = none;  bool castle(area);  bool open(area)  may be walked through;
//    bool take(area)  an enemy's or nobody's, to capture;  unsigned centre(area)  its cell, >= NoHex = none
#include <algorithm>
#include <cstring>
#include <vector>
namespace march_relay {
constexpr unsigned Slots=10,NoHex=48400,Areas=500,Most=3,Longest=12;
template<class G> unsigned char distance(const G &g,unsigned from,unsigned goal,unsigned char *dist) {   // dist[Areas+1], 255 = out of reach
    memset(dist,255,Areas+1);dist[from]=0;unsigned queue[Areas],head=0,tail=0;queue[tail++]=from;
    while(head<tail) {
        const unsigned id=queue[head++];
        if(id!=from && g.castle(id))continue;   // castles end a chain
        for(unsigned i=0;i<8;++i) {
            const unsigned n=g.next(id,i);if(!n || n>Areas || dist[n]!=255)continue;
            if(n!=goal && !g.open(n))continue;
            dist[n]=static_cast<unsigned char>(dist[id]+1);if(tail<Areas)queue[tail++]=n;
        }
    }
    return dist[goal];
}
// Returns how many were added; shortest = the areas between the two (255 = no way).
template<class G> unsigned add(const G &g,unsigned from,unsigned to,unsigned short *list,unsigned &shortest) {
    shortest=255;
    if(!from || !to || from==to || from>Areas || to>Areas)return 0;
    unsigned char ds[Areas+1],dg[Areas+1];shortest=distance(g,from,to,ds);
    if(shortest==255 || shortest>Longest || distance(g,to,from,dg)==255)return 0;
    unsigned room=0;for(unsigned i=0;i<Slots;++i)room+=list[i]>=NoHex;
    unsigned short pick[Areas];unsigned n=0;
    for(unsigned r=1;r<=Areas;++r) {
        if(r==from || r==to || ds[r]==255 || dg[r]==255 || static_cast<unsigned>(ds[r]+dg[r])>shortest+1 || g.castle(r) || !g.take(r))continue;
        const unsigned centre=g.centre(r);if(centre>=NoHex)continue;
        bool listed=false;for(unsigned i=0;i<Slots;++i)listed|=list[i]==centre;
        if(!listed)pick[n++]=static_cast<unsigned short>(r);
    }
    // The goal's neighbours first (they carry the defender's adjacency bonus), then the nearest to the departure.
    std::sort(pick,pick+n,[&](unsigned a,unsigned b) {const bool na=dg[a]==1,nb=dg[b]==1;return na!=nb?na:ds[a]!=ds[b]?ds[a]<ds[b]:a<b;});
    n=(std::min)(n,(std::min)(Most,room));
    std::sort(pick,pick+n,[&](unsigned a,unsigned b) {return ds[a]!=ds[b]?ds[a]<ds[b]:a<b;});
    unsigned added=0;
    for(unsigned k=0;k<n;++k)for(unsigned i=0;i<Slots;++i)if(list[i]>=NoHex) {list[i]=static_cast<unsigned short>(g.centre(pick[k]));++added;break;}
    return added;
}
constexpr bool attack(unsigned kind) {return kind==8 || kind==9 || kind==10 || kind==11 || kind==22;}   // the kinds of a troops that goes for a castle or gate
// The next base on the road the leading army walks now (te1222-44, user 2026-12-23 「적이 실제로 진군하는건 전투 dll하고 시나리오편집기하고 같아야해」):
// the areas of its road in the order it enters them, a castle's left out; reach(cell) = the army finds a road to it. Returns the area's cell.
template<class G,class R> unsigned ahead(const G &g,const std::vector<unsigned> &areas,R &&reach) {
    for(const unsigned a:areas) {
        if(!a || a>Areas || g.castle(a) || !g.take(a))continue;
        const unsigned c=g.centre(a);if(c<NoHex && reach(c))return c;
    }
    return NoHex;
}
// ---- one road each (siegepath1224-7, user 2026-12-24 「둘 다 만들어」) --------------------------------------------------------------------------------
// The original draws the list of a group from its own few candidates: half at random, half the last one. The last one is mostly the walking road, so
// one road comes nearly every time (북평 -> 양평: the sea, eight of ten). Here the groups that leave one castle for one goal share the roads out: the
// first keeps what the original drew, each one after it takes the road that has the fewest areas in common with those the last three took.
// Further asked of G: bool gate(area);  bool port(area);  bool mine(area)  held by the army's force;  bool threat(area)  a castle or gate of an enemy
// who is not the one attacked;  unsigned span(a,b)  hexes between two centres;  unsigned area(cell).
constexpr unsigned RoadMost=7,RoadPorts=3,Kept=3,HomeHexes=12;   // areas of the shortest way; ports that rule a way out; roads remembered; still about to leave
constexpr size_t RoadsMost=200;
struct Road {std::vector<unsigned short> areas;unsigned gates=0,hexes=0;};   // both ends in it
template<class G> bool linked(const G &g,unsigned a,unsigned b) {
    const auto on=[&](unsigned x,unsigned y) {for(unsigned i=0;i<8;++i)if(g.next(x,i)==y)return true;return false;};
    return a && b && a<=Areas && b<=Areas && on(a,b) && on(b,a);
}
// Every way between two areas by the rule of 9DBF0: over the links, never through a castle, at most one area longer than the shortest (castles counted as
// open ground, 98F80), no way with three ports; a first area whose next one lies beside the start is left out. The original itself starts only from the area its
// walking road enters first (BC4F0, 331780): 북해 -> 양평 starts from 임치 alone, has three ports from there and finds nothing. Here every neighbour is a
// start, so the way over 황 is found. pass(area) = may be on the way. Shortest first, then without a gate, then by hexes.
template<class G,class P> std::vector<Road> roads(const G &g,unsigned from,unsigned to,P &&pass) {
    std::vector<Road> out;if(!from || !to || from>Areas || to>Areas || from==to)return out;
    std::vector<std::vector<unsigned short>> joined_to(Areas+1);std::vector<char> known(Areas+1,0);
    const auto next=[&](unsigned a)->const std::vector<unsigned short> & {
        std::vector<unsigned short> &l=joined_to[a];
        if(!known[a]) {known[a]=1;for(unsigned i=0;i<8;++i)if(const unsigned n=g.next(a,i);linked(g,a,n) && std::find(l.begin(),l.end(),n)==l.end())l.push_back(static_cast<unsigned short>(n));}
        return l;
    };
    std::vector<unsigned short> left(Areas+1,0),queue{static_cast<unsigned short>(to)};left[to]=1;   // 1 the goal, 0 no way
    for(size_t i=0;i<queue.size();++i)for(const unsigned short n:next(queue[i]))if(!left[n]) {left[n]=static_cast<unsigned short>(left[queue[i]]+1);queue.push_back(n);}
    const unsigned least=left[from]?left[from]-1u:0u;if(!least || least>RoadMost)return out;
    std::vector<unsigned short> way{static_cast<unsigned short>(from)};
    const auto keep=[&] {
        unsigned ports=0;for(size_t i=1;i+1<way.size();++i)ports+=g.port(way[i]);
        if(ports>=RoadPorts)return;
        Road r;r.areas=way;if(way.size()>2 && linked(g,from,way[2]))r.areas.erase(r.areas.begin()+1);
        for(const Road &o:out)if(o.areas==r.areas)return;
        for(size_t i=1;i+1<r.areas.size();++i)r.gates+=g.gate(r.areas[i]);
        for(size_t i=1;i<r.areas.size();++i)r.hexes+=g.span(r.areas[i-1],r.areas[i]);
        out.push_back(std::move(r));
    };
    const auto go=[&](const auto &self)->void {
        if(out.size()>=RoadsMost)return;
        const unsigned a=way.back();if(a==to) {keep();return;}
        for(const unsigned short n:next(a)) {
            if(!left[n] || way.size()+left[n]-1u>least+1u || std::find(way.begin(),way.end(),n)!=way.end() || (n!=to && (g.castle(n) || !pass(n))))continue;
            way.push_back(n);self(self);way.pop_back();
        }
    };
    go(go);
    std::sort(out.begin(),out.end(),[](const Road &a,const Road &b) {return a.areas.size()!=b.areas.size()?a.areas.size()<b.areas.size():a.gates!=b.gates?a.gates<b.gates:a.hexes!=b.hexes?a.hexes<b.hexes:a.areas<b.areas;});
    return out;
}
// A group as it was seen last. The number of a group is used again for the next one, often with the same goal, so its officers tell the two apart.
struct Seen {
    const void *root=nullptr;int day=0;unsigned short goal=0,who[10]={};
    bool fresh(const void *now,int today,unsigned aim,const unsigned short *men,unsigned n) {   // true = another group than last time, or another goal
        bool same=root==now && goal==aim && today>=day && today-day<=15,met=false;
        for(unsigned i=0;i<n && i<10;++i)for(const unsigned short o:who)met|=men[i] && men[i]==o;
        same=same && met;root=now;day=today;goal=static_cast<unsigned short>(aim);
        for(unsigned i=0;i<10;++i)who[i]=i<n?men[i]:0;
        return !same;
    }
};
// The roads taken from one castle to one goal, the latest last. Kept in memory only: another world, a day gone back (a save loaded) or the castle in other hands clears it.
struct Taken {unsigned short from=0,to=0;unsigned force=0;std::vector<std::vector<unsigned short>> roads;};
struct Book {
    const void *root=nullptr;int day=0;std::vector<Taken> pairs;
    Taken &at(const void *now,int today,unsigned from,unsigned to,unsigned force) {
        if(root!=now || today<day)pairs.clear();
        root=now;day=today;
        for(Taken &t:pairs)if(t.from==from && t.to==to) {if(t.force!=force) {t.force=force;t.roads.clear();}return t;}
        if(pairs.size()>=512)pairs.erase(pairs.begin());
        pairs.push_back({static_cast<unsigned short>(from),static_cast<unsigned short>(to),force,{}});return pairs.back();
    }
    static void put(Taken &t,std::vector<unsigned short> road) {if(road.empty())return;t.roads.push_back(std::move(road));if(t.roads.size()>Kept)t.roads.erase(t.roads.begin());}
};
struct Given {unsigned ways=0,pick=0,common=0;bool changed=false;};   // roads there were, the one written (1..), areas it shares with those before, was the list written
// home = the leading army has not gone far from the castle it left; otherwise its road is written down and left as it is. reach(cell) = it finds a road there.
// walk() = the areas of its own road to the goal, for a list the original left empty.
template<class G,class R,class W> Given share(const G &g,Taken &t,unsigned short *list,bool home,R &&reach,W &&walk) {
    Given out;const unsigned from=t.from,to=t.to;
    const std::vector<Road> all=roads(g,from,to,[&](unsigned a) {   // the owners as 9DBF0 minds them
        if((g.gate(a) && !g.mine(a)) || !g.open(a))return false;
        for(unsigned i=0;i<8;++i)if(const unsigned n=g.next(a,i);n && n!=to && g.threat(n))return false;
        return true;
    });
    out.ways=static_cast<unsigned>(all.size());
    const auto inner=[](const Road &r) {return std::vector<unsigned short>(r.areas.begin()+1,r.areas.end()-1);};
    if(home && all.size()>1 && !t.roads.empty()) {
        struct Rank {unsigned common,age,at;};std::vector<Rank> rank;
        for(unsigned k=0;k<all.size();++k) {
            const std::vector<unsigned short> mine=inner(all[k]);Rank r{0,0,k};   // age 0 never taken, 1 the longest ago
            for(unsigned j=0;j<t.roads.size();++j) {
                if(t.roads[j]==mine)r.age=j+1;
                for(const unsigned short a:mine)r.common+=std::find(t.roads[j].begin(),t.roads[j].end(),a)!=t.roads[j].end();
            }
            rank.push_back(r);
        }
        std::sort(rank.begin(),rank.end(),[](const Rank &a,const Rank &b) {return a.common!=b.common?a.common<b.common:a.age!=b.age?a.age<b.age:a.at<b.at;});
        std::vector<std::pair<unsigned short,bool>> asked;   // many roads begin with the same base: one search each (up to 200 roads)
        const auto found=[&](unsigned short c) {for(const auto &a:asked)if(a.first==c)return a.second;const bool yes=reach(c);asked.push_back({c,yes});return yes;};
        for(const Rank &r:rank) {
            const std::vector<unsigned short> mine=inner(all[r.at]);unsigned short made[Slots];unsigned n=0;std::fill(made,made+Slots,static_cast<unsigned short>(NoHex));
            for(const unsigned short a:mine)if(n<Slots && g.take(a) && !g.gate(a) && g.centre(a)<NoHex)made[n++]=static_cast<unsigned short>(g.centre(a));
            if(!n || !found(made[0]))continue;   // nothing to take on it, or walled off
            std::copy(made,made+Slots,list);Book::put(t,mine);out.pick=r.at+1;out.common=r.common;out.changed=true;return out;
        }
    }
    std::vector<unsigned short> got;   // what the original gave it
    for(unsigned i=0;i<Slots;++i)if(const unsigned a=list[i] && list[i]<NoHex?g.area(list[i]):0u;a && a!=to && a!=from && std::find(got.begin(),got.end(),a)==got.end())got.push_back(static_cast<unsigned short>(a));
    if(got.empty())got=walk();
    for(unsigned k=0;k<all.size() && !out.pick;++k) {   // the whole road: the original's list leaves areas out
        const std::vector<unsigned short> mine=inner(all[k]);size_t at=0;
        for(const unsigned short a:mine)if(at<got.size() && got[at]==a)++at;
        if(at==got.size() && !got.empty()) {got=mine;out.pick=k+1;}
    }
    Book::put(t,std::move(got));return out;
}
// The base the list sends it to now: the first that is not its own, never a castle or gate, nor the goal's area (relay_region of the group's daily step).
template<class G> unsigned aim(const G &g,const unsigned short *list,unsigned to) {
    for(unsigned i=0;i<Slots;++i) {
        const unsigned a=list[i] && list[i]<NoHex?g.area(list[i]):0u;
        if(a && a!=to && !g.castle(a) && !g.gate(a) && !g.mine(a))return list[i];
    }
    return NoHex;
}
inline bool first(unsigned short *list,unsigned cell) {   // to the head of the list, once
    if(cell>=NoHex)return false;
    for(unsigned i=0;i<Slots;++i)if(list[i]==cell)return false;
    for(unsigned i=Slots-1;i>0;--i)list[i]=list[i-1];
    list[0]=static_cast<unsigned short>(cell);return true;
}
}
