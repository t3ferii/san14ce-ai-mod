// encircle_core.h: the pair search and the minimum cut against a plain search, on random maps (mock check, not in-game). With a file
// argument (id edge owner n neighbours...) it also times the real map.
#include "../src/encircle_core.h"
#include <chrono>
#include <cstdio>
#include <map>
#include <random>
using namespace encircle_core;
static int failed;
#define CHECK(x) do{if(!(x)){std::printf("FAILED %d: %s\n",__LINE__,#x);++failed;}}while(0)
static void link(Map &m,int a,int b) {m.adj[a][m.n[a]++]=static_cast<uint16_t>(b);m.adj[b][m.n[b]++]=static_cast<uint16_t>(a);}
static Map grid(std::mt19937 &r,int w,int hgt,int forces,int own) {
    Map m;
    for(int y=0;y<hgt;++y)for(int x=0;x<w;++x) {
        const int i=1+y*w+x;
        if(x+1<w && r()%10)link(m,i,i+1);
        if(y+1<hgt && r()%10)link(m,i,i+w);
        if(x+1<w && y+1<hgt && r()%3==0)link(m,i,i+w+1);
        m.edge[i]=x==0 || y==0 || x==w-1 || y==hgt-1 || r()%20==0;
        m.owner[i]=static_cast<uint8_t>(static_cast<int>(r()%100)<own?1:r()%forces);
    }
    return m;
}
static std::vector<Find> plain(const Map &m,const Hostile &h,int p,const bool (&from)[kForces]) {
    std::vector<Find> out;const Set own=held(m,p);std::vector<Set> one(kRegions);
    const auto can=[&](int r) {return m.live(r) && !own[r] && from[m.owner[r]] && h.h[p][m.owner[r]];};
    for(int a=1;a<kRegions;++a)if(can(a)) {one[a]=gain(m,h,p,own,{a});if(one[a].any())out.push_back({static_cast<uint8_t>(p),static_cast<uint16_t>(a),0,static_cast<uint16_t>(one[a].count()),0,one[a]});}
    for(int a=1;a<kRegions;++a)if(can(a))for(int b=a+1;b<kRegions;++b)if(can(b) && !one[a][b] && !one[b][a]) {
        const Set g=gain(m,h,p,own,{a,b});
        if((g&~one[a]&~one[b]).any())out.push_back({static_cast<uint8_t>(p),static_cast<uint16_t>(a),static_cast<uint16_t>(b),static_cast<uint16_t>(g.count()),0,g});
    }
    return out;
}
static bool same(std::vector<Find> a,std::vector<Find> b) {
    order(a);order(b);
    if(a.size()!=b.size())return false;
    for(size_t i=0;i<a.size();++i)if(a[i].a!=b[i].a || a[i].b!=b[i].b || a[i].gain!=b[i].gain)return false;
    return true;
}
int main(int argc,char **argv) {
    std::mt19937 rng(1218);
    Hostile h;for(int a=1;a<kForces;++a)for(int b=0;b<kForces;++b)h.h[a][b]=a!=b;
    bool all[kForces];for(bool &b:all)b=true;
    {   // ring: centre 5 of a 3 x 3 block inside an edge frame
        Map m;const int w=5;
        for(int y=0;y<w;++y)for(int x=0;x<w;++x) {const int i=1+y*w+x;if(x+1<w)link(m,i,i+1);if(y+1<w)link(m,i,i+w);m.edge[i]=!x || !y || x==w-1 || y==w-1;m.owner[i]=2;}
        const int c=13;m.owner[c-1]=m.owner[c+1]=m.owner[c-w]=1;
        std::vector<Find> v;solve(m,h,1,all,0,true,v);
        CHECK(!v.empty());
        bool found=false;for(const Find &f:v)if(f.a==c+w && !f.b)found=f.gain.count()==1 && f.gain[c];
        CHECK(found);
        Answer a=plan(m,h,1,{c});CHECK(a.plan==Plan::Ok && a.take.size()==1 && a.take[0]==c+w && a.gain[c]);
        CHECK(plan(m,h,1,{1}).plan==Plan::Edge);CHECK(plan(m,h,1,{c-1}).plan==Plan::Nothing);
        m.owner[c+w]=1;CHECK(plan(m,h,1,{c}).plan==Plan::Closed);
        m.owner[c+w]=3;Hostile ally=h;ally.h[1][3]=false;{const Answer no=plan(m,ally,1,{c});CHECK(no.plan==Plan::Ally && no.take.empty());}   // an ally's region is never in the plan
        m.owner[c+w]=2;v.clear();solve(m,h,1,all,2,false,v);CHECK(!v.empty() && v[0].lost==v[0].size);
        v.clear();solve(m,h,1,all,4,true,v);CHECK(v.empty());   // nobody of force 4 here
        m.edge[c]=true;v.clear();solve(m,h,1,all,0,false,v);for(const Find &f:v)CHECK(!f.gain[c]);   // an edge region never falls
    }
    {   // a picked region: what is around it, castles too (user 2026-12-18 「직접찍은곳만」)
        Map m;link(m,1,2);link(m,2,3);link(m,2,4);link(m,3,5);link(m,4,5);m.edge[5]=true;for(int r=1;r<=5;++r)m.owner[r]=2;
        link(m,3,6);link(m,4,6);m.edge[6]=true;m.owner[6]=2;
        m.hard[2]=m.hard[3]=m.hard[5]=true;
        const Answer a=plan(m,h,1,{1});CHECK(a.plan==Plan::Ok && a.take==std::vector<int>{2} && a.gain.count()==1);   // a castle is in the plan, and no way further out
        const Answer b=plan(m,h,1,{1,2});CHECK(b.plan==Plan::Ok && b.take==(std::vector<int>{3,4}) && b.gain.count()==2 && b.gain[1] && b.gain[2]);
        std::vector<Find> v;solve(m,h,1,all,0,true,v);order(v);for(size_t i=1;i<v.size();++i)CHECK(v[i-1].hard<=v[i].hard);
    }
    int finds=0,cuts=0;
    for(int t=0;t<150;++t) {
        const Map m=grid(rng,9,8,5,25+t%40);
        Hostile hh=h;if(t%3==0)hh.h[1][3]=hh.h[3][1]=false;
        std::vector<Find> v;solve(m,hh,1,all,0,true,v);
        CHECK(same(v,plain(m,hh,1,all)));finds+=static_cast<int>(v.size());
        // the plan is the regions around the picked ones and nothing else, and it does what it says
        const Set own=held(m,1);
        for(int r=1;r<=72;++r) {
            std::vector<int> pk{r};if(r%2)for(int k=0;k<m.n[r];++k)if(rng()%2)pk.push_back(m.adj[r][k]);
            const Answer a=plan(m,hh,1,pk);
            Set want;for(int x:pk)if(!own[x])want.set(x);
            CHECK((a.gain&~want).none());
            if(a.plan!=Plan::Ok)continue;
            ++cuts;CHECK(a.gain.any() && (a.gain&~gain(m,hh,1,own,a.take)).none());
            Set taken;for(int x:a.take) {taken.set(x);bool near_=false;for(int k=0;k<m.n[x];++k)near_|=want[m.adj[x][k]];CHECK(near_ && hh.h[1][m.owner[x]] && !own[x] && !want[x]);}
            for(int x=1;x<kRegions;++x)if(want[x])for(int k=0;k<m.n[x];++k) {const int q=m.adj[x][k];CHECK(own[q] || want[q] || taken[q]);}
        }
    }
    CHECK(finds>100 && cuts>100);
    if(argc>1) {
        Map m;FILE *f=nullptr;fopen_s(&f,argv[1],"r");int id,e,o,n;
        while(f && fscanf_s(f,"%d %d %d %d",&id,&e,&o,&n)==4) {m.edge[id]=e!=0;m.owner[id]=static_cast<uint8_t>(o);m.n[id]=static_cast<uint8_t>(n);for(int k=0;k<n;++k) {int q=0;if(fscanf_s(f,"%d",&q)==1)m.adj[id][k]=static_cast<uint16_t>(q);}}
        if(f)std::fclose(f);
        int asym=0;for(int r=1;r<kRegions;++r)for(int k=0;k<m.n[r];++k) {bool back=false;for(int j=0;j<m.n[m.adj[r][k]];++j)back|=m.adj[m.adj[r][k]][j]==r;asym+=!back;}
        for(int p=1;p<45;++p) {
            if(held(m,p).count()<20)continue;
            const auto t0=std::chrono::steady_clock::now();std::vector<Find> v;solve(m,h,p,all,0,true,v);
            const auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-t0).count();
            std::printf("force %d regions %zu finds %zu us %lld asym %d\n",p,held(m,p).count(),v.size(),static_cast<long long>(us),asym);
            CHECK(same(v,plain(m,h,p,all)));
        }
    }
    std::printf("{\"ok\":%s,\"finds\":%d,\"plans\":%d}\n",failed?"false":"true",finds,cuts);
    return failed?1:0;
}
