#pragma once
// 부대 배치판 (groupmove1224-04·05): which relay cells make a group arrive sooner. Pure, checked by tests/group_board_fixture.cpp.
// Two means, both from the original's own rules of movement: (1) a way of its own for an army whose shortest way is crowded, held by relay cells
// where the shortest way would turn off it; (2) two neighbours change places when the faster stands behind (2DB9A0 -> 2F8190: each wants the
// other's cell and both have the points), by a first relay on each other's cell. A change is kept only when a tick by tick walk of the whole
// group (one army a cell, points as 2DB9A0 earns them) arrives sooner on the whole and the last one not later; changing places puts the slow one
// a cell back, so there the last may lose up to one day (12 ticks). Relays set by hand stay.
#include <algorithm>
#include <climits>
#include <functional>
#include <queue>
#include <utility>
#include <vector>
#include "encircle_outline.h"
namespace group_board_route {
constexpr int kRelays=5,kDay=12,kTicks=6000;
// The cell that lies from `cell` as `to` lies from `from`: a group moved as it stands. -1 off the map.
inline int carried(int cell,int from,int to,bool even_down) {
    using encircle_outline::kSide;using encircle_outline::shift;const auto row=[&](int c) {return c/kSide*2+shift(c%kSide,even_down);};   // half cells down
    const int x=cell%kSide+to%kSide-from%kSide;if(x<0 || x>=kSide)return -1;
    const int y=row(cell)+row(to)-row(from)-shift(x,even_down);return y<0 || y/2>=kSide?-1:y/2*kSide+x;
}
struct Man {int start=-1,goal=-1,points=0,have=0;bool before=false;std::vector<int> hand;};   // before: stops on the cell before the goal (공격, 화계)
struct Map {int cells=0;std::function<int(int)> cost;std::function<int(int,int)> next;};       // cost of entering, <= 0 closed; next(cell, 0..5), -1 none
struct Plan {std::vector<std::vector<int>> relays;long long sum_before=0,sum_after=0;int last_before=0,last_after=0,swaps=0,ways=0;};
using Path=std::vector<int>;
class Search {
    const Map &map;std::vector<int> dist,from,mark;int run=0;
public:
    explicit Search(const Map &m):map(m),dist(static_cast<size_t>(m.cells)),from(static_cast<size_t>(m.cells)),mark(static_cast<size_t>(m.cells),0) {}
    // The cheapest way start -> goal, both in it; empty = none. use: how many of the group already go over a cell (null = the plain cost).
    Path way(int start,int goal,const std::vector<int> *use=nullptr,int most=30000) {
        if(start<0 || goal<0 || start>=map.cells || goal>=map.cells)return {};
        ++run;std::priority_queue<std::pair<int,int>,std::vector<std::pair<int,int>>,std::greater<>> open;
        const auto put=[&](int c,int d,int f) {const size_t i=static_cast<size_t>(c);if(mark[i]==run && dist[i]<=d)return;mark[i]=run;dist[i]=d;from[i]=f;open.push({d,c});};
        put(start,0,-1);
        while(!open.empty() && most--) {
            const auto [d,c]=open.top();open.pop();
            if(d>dist[static_cast<size_t>(c)])continue;
            if(c==goal) {Path p;for(int q=c;q>=0;q=from[static_cast<size_t>(q)])p.push_back(q);std::reverse(p.begin(),p.end());return p;}
            for(int k=0;k<6;++k) {
                const int n=map.next(c,k);if(n<0)continue;
                int w=n==goal?(std::max)(1,map.cost(n)):map.cost(n);if(w<=0)continue;   // the goal may be a castle or an enemy
                if(use)w+=w*(*use)[static_cast<size_t>(n)]/2;
                put(n,d+w,c);
            }
        }
        return {};
    }
};
struct Result {std::vector<int> at;long long sum=0;int last=0;};
inline Result walk(const std::vector<Man> &men,const std::vector<Path> &paths,const Map &map) {
    const size_t n=men.size();Result r;r.at.assign(n,0);
    std::vector<size_t> step(n,0);std::vector<int> have(n);std::vector<std::pair<int,size_t>> stand;   // who stands where
    size_t open=0;
    for(size_t i=0;i<n;++i) {have[i]=men[i].have;if(paths[i].size()>1) {r.at[i]=kTicks;++open;}stand.push_back({men[i].start,i});}
    const auto done=[&](size_t i) {return step[i]+1>=paths[i].size();};
    const auto enter=[&](size_t i,int c,int tick) {++step[i];have[i]-=c;stand[i].first=paths[i][step[i]];if(done(i)) {r.at[i]=tick;--open;}};
    for(int tick=1;tick<=kTicks && open;++tick)for(size_t i=0;i<n;++i) {
        if(done(i))continue;
        const int to=paths[i][step[i]+1],c=(std::max)(1,map.cost(to));
        if(have[i]<c)have[i]=(std::min)(1000,have[i]+men[i].points);
        if(have[i]<c)continue;
        size_t who=n;for(const auto &s:stand)if(s.first==to && s.second!=i) {who=s.second;break;}
        if(who==n) {enter(i,c,tick);continue;}
        if(done(who) || paths[who][step[who]+1]!=paths[i][step[i]])continue;
        const int back=(std::max)(1,map.cost(paths[i][step[i]]));
        if(have[who]>=back) {enter(i,c,tick);enter(who,back,tick);}
    }
    for(int a:r.at) {r.sum+=a;r.last=(std::max)(r.last,a);}
    return r;
}
// The relay cells that keep the plain search on p from its place `at` on; false = more than room.
inline bool pins(Search &s,const Path &p,size_t at,int room,std::vector<int> &out) {
    while(at+1<p.size()) {
        size_t good=at+1;
        const auto same=[&](size_t j) {const Path q=s.way(p[at],p[j]);return q.size()==j-at+1 && std::equal(q.begin(),q.end(),p.begin()+static_cast<std::ptrdiff_t>(at));};
        if(same(p.size()-1))return true;
        size_t low=at+1,high=p.size()-1;   // the farthest cell the plain search reaches along p: a part of a cheapest way is one too
        while(low<high) {const size_t mid=(low+high+1)/2;if(same(mid))low=mid;else high=mid-1;}
        good=low;
        if(room--<=0)return false;
        out.push_back(p[good]);at=good;
    }
    return true;
}
inline Plan plan(const std::vector<Man> &men,const Map &map,const std::function<bool()> &late) {
    const size_t n=men.size();Plan out;out.relays.assign(n,{});
    Search s(map);std::vector<Path> path(n);std::vector<bool> free(n,false),turned(n,false);
    const auto cut=[&](size_t i,Path p) {if(men[i].before && p.size()>1)p.pop_back();return p;};
    for(size_t i=0;i<n;++i) {
        const Man &m=men[i];Path p(1,m.start);bool ok=m.points>0 && m.goal>=0 && m.goal!=m.start;std::vector<int> stops=m.hand;stops.push_back(m.goal);
        for(size_t k=0;ok && k<stops.size();++k) {const Path q=s.way(p.back(),stops[k]);ok=!q.empty();if(ok)p.insert(p.end(),q.begin()+1,q.end());}
        path[i]=ok?cut(i,p):Path(1,m.start);free[i]=ok && m.hand.empty();   // no way known: it only stands there
    }
    Result now=walk(men,path,map);out.sum_before=out.sum_after=now.sum;out.last_before=out.last_after=now.last;
    const auto better=[&](const Result &r,int slack) {return r.sum<now.sum && r.last<=now.last+slack;};
    std::vector<size_t> order(n);for(size_t i=0;i<n;++i)order[i]=i;
    std::stable_sort(order.begin(),order.end(),[&](size_t a,size_t b) {return now.at[a]>now.at[b];});
    for(const size_t i:order) {   // a way of its own, the latest first
        if(!free[i] || late())continue;
        std::vector<int> use(static_cast<size_t>(map.cells),0);
        for(size_t k=0;k<n;++k)if(k!=i)for(const int c:path[k])++use[static_cast<size_t>(c)];
        Path p=s.way(men[i].start,men[i].goal,&use);if(p.empty())continue;
        std::vector<int> hold;if(!pins(s,p,0,kRelays-1,hold) || hold.empty())continue;   // one relay stays for changing places
        std::vector<Path> trial=path;trial[i]=cut(i,p);const Result r=walk(men,trial,map);
        if(better(r,0)) {path=std::move(trial);now=r;out.relays[i]=hold;++out.ways;}
    }
    for(size_t b=0;b<n;++b)for(size_t a=0;a<n;++a) {   // b behind a, faster, its first step is a's cell
        if(a==b || !free[a] || !free[b] || turned[a] || turned[b] || path[b].size()<3 || path[a].size()<2 || path[b][1]!=men[a].start || men[b].points<=men[a].points || late())continue;
        const Path rest=s.way(men[b].start,men[a].goal);if(rest.empty())continue;
        Path mine(1,men[a].start);mine.insert(mine.end(),rest.begin(),rest.end());
        if(out.relays[b].size()>=static_cast<size_t>(kRelays))continue;
        std::vector<Path> trial=path;trial[a]=cut(a,mine);const Result r=walk(men,trial,map);
        if(!better(r,out.last_before+kDay-now.last))continue;   // one day in all, not one for every pair
        path=std::move(trial);now=r;turned[a]=turned[b]=true;++out.swaps;
        out.relays[a]={men[b].start};out.relays[b].insert(out.relays[b].begin(),men[a].start);
    }
    out.sum_after=now.sum;out.last_after=now.last;return out;
}
// 「대열 그대로 진군」 (march1227-2, user 2026-12-27 「중계점을 찍어서 앞부대 뒤를 따라가라는거야」): the foremost army's way, moved to every other army's place,
// held cell by cell with the five relays. An army whose next cell is a relay waits for it (303590 has no other way to it) where it would step out of
// the ranks round a moving friend (188D50 adds 100 only). from, to: how the group is moved. held: goals of armies outside the ranks. The relays end before
// those and before the goal of an army that stands further ahead: one that has arrived never makes room. An army whose moved way is shut goes its own way, held as well. Relays set by hand stay (empty here).
inline std::vector<std::vector<int>> march(const std::vector<Man> &men,const Map &map,int from,int to,bool even_down,const std::vector<bool> &held) {
    using encircle_outline::kSide;using encircle_outline::shift;
    const size_t n=men.size();std::vector<std::vector<int>> out(n);if(n<2 || from<0 || to<0 || from==to)return out;
    const auto row=[&](int c) {return c/kSide*2+shift(c%kSide,even_down);};
    const int vx=to%kSide-from%kSide,vr=row(to)-row(from);
    size_t lead=0;std::vector<long long> ahead(n);
    for(size_t i=0;i<n;++i) {ahead[i]=static_cast<long long>(men[i].start%kSide)*3*vx+static_cast<long long>(row(men[i].start))*vr;if(ahead[i]>ahead[lead])lead=i;}
    Search s(map);Path first(1,men[lead].start);std::vector<int> stops=men[lead].hand;stops.push_back(men[lead].goal);
    for(const int c:stops) {const Path q=s.way(first.back(),c);if(q.empty())return out;first.insert(first.end(),q.begin()+1,q.end());}
    const size_t enough=(std::min)(first.size(),static_cast<size_t>(kRelays)+1);
    for(size_t i=0;i<n;++i) {
        const Man &m=men[i];if(!m.hand.empty() || m.goal<0 || m.goal==m.start)continue;
        Path p(1,m.start);
        for(size_t k=0;k+1<first.size() && p.back()!=m.goal;++k) {const int c=carried(p.back(),first[k],first[k+1],even_down);if(c<0 || map.cost(c)<=0)break;p.push_back(c);}
        if(p.size()<enough && p.back()!=m.goal)p=s.way(m.start,m.goal);
        const auto taken=[&](int c) {if(held[static_cast<size_t>(c)])return true;for(size_t j=0;j<n;++j)if(j!=i && men[j].goal==c && ahead[j]>=ahead[i])return true;return false;};
        for(size_t k=1;k<p.size() && p[k]!=m.goal && out[i].size()<static_cast<size_t>(kRelays) && !taken(p[k]);++k)out[i].push_back(p[k]);
    }
    return out;
}
}
