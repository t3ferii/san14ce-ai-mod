// 확대전장의 진군로 셈(imjin1226-14): march_page.js가 부른다. 길 후보(roads)와 군세마다 나눠 주는 규칙(share)은 게임에 들어가는 src/march_relay.h 그대로다.
// 입력(글): H 48400칸의 지형·지역, 지역마다 중심·이웃 여덟·세력, 적대 표, 짝. 결과: 짝마다 길, 뽑힐 비율, 거점을 차례로 밟는 비용(원작 지형 비용 표).
#include <cstdio>
#include <cstdlib>
#include <map>
#include <queue>
#include <random>
#include <string>
#include "../../src/march_relay.h"
static constexpr unsigned Side=220,Cells=Side*Side;
static const unsigned Cost[32]={0,225,150,300,375,450,525,750,450,525,600,375,375,450,300,150,150,150,150,0,0,0,0,0,300};   // fixdata terrain +0x1A
static unsigned kind[Cells],land[Cells],centre_of[501],link[501][8],lord[501];static bool foe[64][64];
static unsigned area_kind(unsigned a) {return centre_of[a]<Cells?kind[centre_of[a]]:0u;}
static unsigned span_of(unsigned a,unsigned b) {
    const auto r=[](unsigned c) {const int x=static_cast<int>(c%Side);return static_cast<int>(c/Side)-(x+(x&1))/2;};
    const int p=static_cast<int>(a%Side)-static_cast<int>(b%Side),q=r(a)-r(b);return static_cast<unsigned>((std::max)({abs(p),abs(q),abs(p+q)}));
}
struct Map {   // who = 0: only the goal's places are the enemy's, all else is the army's (the picture of the land); else the owners of the first day
    unsigned who=0,target=0;const std::vector<char> *theirs=nullptr;
    unsigned next(unsigned a,unsigned i) const {return link[a][i];}
    bool castle(unsigned a) const {return area_kind(a)==16;} bool gate(unsigned a) const {return area_kind(a)==17;} bool port(unsigned a) const {return area_kind(a)==18;}
    bool take(unsigned a) const {return who?!lord[a] || (lord[a]!=who && foe[who][lord[a]]):(*theirs)[a]!=0;}
    bool open(unsigned a) const {return who?lord[a]==who || take(a):true;}
    bool mine(unsigned a) const {return who?lord[a]==who:!take(a);}
    bool threat(unsigned a) const {return who && lord[a] && lord[a]<46 && lord[a]!=target && lord[a]!=who && (castle(a) || gate(a)) && foe[who][lord[a]];}
    unsigned centre(unsigned a) const {return centre_of[a];}
    unsigned span(unsigned a,unsigned b) const {return span_of(centre_of[a],centre_of[b]);}
    unsigned area(unsigned c) const {return c<Cells?land[c]:0u;}
};
struct Walk {std::vector<unsigned> back;std::vector<unsigned> dist;};
static Walk walk(unsigned from,bool strong) {   // a castle on the way is a wall: its cells are entered, never left; a strong current only for ships that can pass it
    Walk w{std::vector<unsigned>(Cells,Cells),std::vector<unsigned>(Cells,~0u)};using Q=std::pair<unsigned,unsigned>;std::priority_queue<Q,std::vector<Q>,std::greater<Q>> q;w.dist[from]=0;q.push({0,from});
    while(!q.empty()) {
        const auto [d,c]=q.top();q.pop();if(d!=w.dist[c])continue;const bool inside=kind[c]==16 && land[c]!=land[from];const int x=static_cast<int>(c%Side),y=static_cast<int>(c/Side);
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {
            const int nx=x+dx,ny=y+dy;if((!dx && !dy) || nx<0 || ny<0 || nx>=static_cast<int>(Side) || ny>=static_cast<int>(Side))continue;
            const unsigned n=static_cast<unsigned>(ny)*Side+static_cast<unsigned>(nx);if(span_of(c,n)!=1)continue;
            const unsigned k=kind[n],e=Cost[k&31];if(!e || (k==24 && !strong) || (inside && k!=16))continue;
            if(d+e<w.dist[n]) {w.dist[n]=d+e;w.back[n]=c;q.push({d+e,n});}
        }
    }
    return w;
}
static std::vector<unsigned> cells(const Walk &w,unsigned to) {std::vector<unsigned> r;if(w.dist[to]==~0u)return r;for(unsigned c=to;c<Cells;c=w.back[c])r.push_back(c);std::reverse(r.begin(),r.end());return r;}
static std::vector<unsigned short> areas(const std::vector<unsigned> &v) {std::vector<unsigned short> r;for(const unsigned c:v)if(const unsigned a=land[c];a && std::find(r.begin(),r.end(),a)==r.end())r.push_back(static_cast<unsigned short>(a));return r;}
static void list(const std::vector<unsigned short> &v) {printf("[");for(size_t i=0;i<v.size();++i)printf("%s%u",i?",":"",v[i]);printf("]");}
int main(int argc,char **argv) {
    FILE *f=argc>1?fopen(argv[1],"r"):nullptr;if(!f)return 1;
    for(unsigned c=0;c<Cells;++c)if(fscanf(f,"%u %u",kind+c,land+c)!=2)return 2;
    for(auto &c:centre_of)c=Cells;
    unsigned n=0;if(fscanf(f,"%u",&n)!=1)return 2;
    while(n--) {unsigned a,c,l,s[8];if(fscanf(f,"%u %u %u %u %u %u %u %u %u %u %u",&a,&c,&l,s,s+1,s+2,s+3,s+4,s+5,s+6,s+7)!=11 || a>500)return 2;centre_of[a]=c;lord[a]=l;memcpy(link[a],s,sizeof s);}
    if(fscanf(f,"%u",&n)!=1)return 2;while(n--) {unsigned a,b;if(fscanf(f,"%u %u",&a,&b)!=2)return 2;foe[a&63][b&63]=foe[b&63][a&63]=true;}
    std::map<std::pair<unsigned,bool>,Walk> kept;if(fscanf(f,"%u",&n)!=1)return 2;printf("[");bool one=true;
    while(n--) {
        unsigned from,to,who,target,strong,count;if(fscanf(f,"%u %u %u %u %u %u",&from,&to,&who,&target,&strong,&count)!=6)return 2;
        std::vector<char> theirs(501,0);while(count--) {unsigned a;if(fscanf(f,"%u",&a)!=1)return 2;theirs[a]=1;}
        const Map g{who,target,&theirs};const bool sea=strong!=0;
        const auto step=[&](unsigned a)->const Walk & {const auto k=std::make_pair(a,sea);auto i=kept.find(k);if(i==kept.end())i=kept.emplace(k,walk(centre_of[a],sea)).first;return i->second;};
        const std::vector<unsigned> direct=cells(step(from),centre_of[to]);const std::vector<unsigned short> own=areas(direct);const unsigned least=direct.empty()?0u:step(from).dist[centre_of[to]];
        const std::vector<march_relay::Road> all=march_relay::roads(g,from,to,[](unsigned) {return true;});
        std::vector<unsigned> pool;   // what the original draws from: the ways that begin with the area its walking road enters first
        for(unsigned i=0;i<all.size();++i)if(own.size()>1 && all[i].areas.size()>1 && all[i].areas[1]==own[1])pool.push_back(i);
        std::vector<double> drawn(all.size(),0),shared(all.size(),0);std::vector<unsigned short> path(own.begin()+(own.empty()?0:1),own.end());while(!path.empty() && path.back()==to)path.pop_back();
        unsigned same=~0u;for(unsigned i=0;i<all.size();++i)if(std::vector<unsigned short>(all[i].areas.begin()+1,all[i].areas.end()-1)==path)same=i;
        for(const unsigned i:pool)drawn[i]+=.5/static_cast<double>(pool.size());
        if(same!=~0u)drawn[same]+=pool.empty()?1.:.5;
        const auto put=[&](unsigned short *l,const std::vector<unsigned short> &v) {std::fill(l,l+march_relay::Slots,static_cast<unsigned short>(march_relay::NoHex));unsigned k=0;for(const unsigned short a:v)if(k<march_relay::Slots && a!=from && a!=to && !g.castle(a) && !g.gate(a) && g.take(a))l[k++]=static_cast<unsigned short>(centre_of[a]);};
        std::mt19937 dice(20261226u+from*512u+to);const unsigned Trials=argc>2?static_cast<unsigned>(atoi(argv[2])):40u,Armies=6;unsigned total=0,lost=0;
        for(unsigned t=0;t<Trials;++t) {
            march_relay::Taken taken{static_cast<unsigned short>(from),static_cast<unsigned short>(to),who,{}};
            for(unsigned k=0;k<Armies;++k) {
                unsigned short l[march_relay::Slots];put(l,pool.empty() || dice()&1u?path:std::vector<unsigned short>(all[pool[dice()%pool.size()]].areas));
                march_relay::share(g,taken,l,true,[&](unsigned c) {return step(from).dist[c]!=~0u;},[&] {return path;});
                ++total;const std::vector<unsigned short> &got=taken.roads.empty()?path:taken.roads.back();bool hit=false;
                for(unsigned i=0;i<all.size();++i)if(std::vector<unsigned short>(all[i].areas.begin()+1,all[i].areas.end()-1)==got) {shared[i]+=1;hit=true;break;}
                lost+=!hit;
            }
        }
        printf("%s{\"from\":%u,\"to\":%u,\"who\":%u,\"least\":%u,\"walk\":",one?"":",",from,to,who,least);one=false;list(own);printf(",\"cells\":[");for(size_t i=0;i<direct.size();++i)printf("%s%u",i?",":"",direct[i]);
        printf("],\"other\":%.3f,\"ways\":[",static_cast<double>(lost)/total);
        for(size_t i=0;i<all.size();++i) {
            unsigned cost=0,water=0,steps=0;bool can=true;unsigned at=from;std::vector<unsigned> trod;
            for(size_t k=1;k<all[i].areas.size() && can;++k) {const unsigned a=all[i].areas[k];const Walk &w=step(at);can=w.dist[centre_of[a]]!=~0u;if(!can)break;cost+=w.dist[centre_of[a]];for(const unsigned c:cells(w,centre_of[a])) {trod.push_back(c);++steps;water+=kind[c]==14 || kind[c]==24;}at=a;}
            printf("%s{\"w\":",i?",":"");list(all[i].areas);printf(",\"g\":%u,\"cost\":%u,\"sea\":%.2f,\"q\":%.3f,\"m\":%.3f,\"c\":[",all[i].gates,can?cost:0u,steps?static_cast<double>(water)/steps:0.,drawn[i],shared[i]/total);
            for(size_t k=0;k<trod.size();++k)printf("%s%u",k?",":"",trod[k]);printf("]}");
        }
        printf("]}");
    }
    printf("]\n");return 0;
}
