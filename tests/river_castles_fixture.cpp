// audit1226-24: which castles send 조타 ships out (src/river_castles.h). The original map's answer is the user's table to the letter; a map of its own
// follows the rule; the scenario's own list comes first.   river_castles_fixture
#include <cstdio>
#include <cstring>
#include <vector>
#include "../src/river_castles.h"
using namespace river_castles;
static unsigned checks,failed;
static void check(bool ok,const char *what,unsigned a=0) {++checks;if(!ok) {++failed;printf("FAIL %s %u\n",what,a);}}
static std::vector<uint8_t> land(Cells,3);
static unsigned at(unsigned h) {return land[h];}
static unsigned cell(int c,int r) {return static_cast<unsigned>(r)*Side+static_cast<unsigned>(c);}
static std::vector<unsigned> of(const Chosen &c,const std::vector<unsigned> &mine) {
    uint8_t out[Bases];const unsigned n=of_force(c,[&](unsigned id){return std::find(mine.begin(),mine.end(),id)!=mine.end();},out);return {out,out+n};
}
// a map with the numbers of the original around the seven castles: the water of each side laid down cell by cell
static std::vector<Castle> original_like() {
    std::fill(land.begin(),land.end(),uint8_t{3});std::vector<Castle> v;
    for(const Home &h:table)v.push_back({h.id,h.cell});
    for(int pass=0;pass<40;++pass)for(const Home &h:table) {   // the rings overlap: put or take until every side has its number
        unsigned now[6]={};within(h.cell,Near,[&](unsigned x){now[side_of(h.cell,x)]+=big(at(x));});
        within(h.cell,Near,[&](unsigned x) {const unsigned s=side_of(h.cell,x);if(now[s]<h.water[s] && !big(at(x))) {land[x]=14;++now[s];}else if(now[s]>h.water[s] && big(at(x))) {land[x]=3;--now[s];}});
    }
    return v;
}
int main() {
    // distances and neighbours: an even column lies half a cell lower (sortie_policy.h)
    for(unsigned h:{cell(10,10),cell(11,10)}) {unsigned n=0;within(h,1,[&](unsigned x){if(x!=h)++n;});check(n==6,"six neighbours",h);}
    check(distance(cell(10,10),cell(11,11))==1 && distance(cell(10,10),cell(11,9))==2 && distance(cell(11,10),cell(10,9))==1 && distance(cell(11,10),cell(10,11))==2,"the columns' halves");
    // the original map
    check(sizeof(table)/sizeof(*table)==7 && table[0].id==28 && table[1].id==25 && table[2].id==13 && table[3].id==35 && table[4].id==32 && table[5].id==36 && table[6].id==37,"시상 > 건업 > 여강 > 강릉 > 강하 > 장사 > 무릉");
    std::vector<Castle> cs=original_like();std::vector<Port> ps;
    cs.push_back({7,cell(100,20)});within(cell(100,20),8,[&](unsigned x){land[x]=14;});ps.push_back({7,cell(100,28)});   // 평원: a port at big water that is not in the table
    const Chosen o=choose(at,cs,ps);
    check(o.original && !o.written && o.n==7 && o.helped==28 && o.closed[33] && !o.rank[7],"the original map: the table",o.n);
    for(unsigned i=0;i<7;++i)check(o.id[i]==table[i].id,"in its order",i);
    check(of(o,{13,25,28,32,35,36,37,7})==std::vector<unsigned>({28,25,13,35,32,36,37}),"a force uses all of the seven it holds");
    check(of(o,{37,13,7})==std::vector<unsigned>({13,37}) && of(o,{7}).empty(),"and only those");
    {uint8_t own[Bases]={25};check(helped_of(o,own,1)==28,"only 시상 is helped, whoever holds it");}
    check(alone(o,[](unsigned id){return id!=7;}) && !alone(o,[](unsigned id){return id!=36;}),"one force on the whole river");
    // the officers' places on the original map: the loops of v19.3, word for word, against ours over 200,000 random crews
    static const unsigned old_order[7]={28,25,13,35,32,36,37};unsigned long long seed=0x1226;const auto roll=[&](unsigned n){seed=seed*6364136223846793005ull+1442695040888963407ull;return static_cast<unsigned>((seed>>33)%n);};
    unsigned other=0;
    for(unsigned round=0;round<200000;++round) {
        unsigned a[Bases]={},b[Bases]={};bool held[Bases]={};std::vector<unsigned> mine,stuck;std::vector<std::pair<unsigned,unsigned>> x,y;
        for(unsigned c:old_order) {if(roll(3)) {held[c]=true;mine.push_back(c);a[c]=b[c]=roll(4);}if(!roll(4))stuck.push_back(c);}
        const auto can=[&](unsigned d){return std::find(stuck.begin(),stuck.end(),d)==stuck.end();};
        for(unsigned i=0;i<7;++i) {
            const unsigned c=old_order[i];if(!held[c] || a[c])continue;
            for(unsigned j=6;j>i;--j) {const unsigned d=old_order[j];if(!held[d] || a[d]<2)continue;if(can(d)) {--a[d];++a[c];x.push_back({d,c});break;}}
        }
        unsigned to=0;for(unsigned c:old_order)if(held[c] && (!to || a[c]<a[to]))to=c;
        uint8_t order[Bases];const unsigned n=of_force(o,[&](unsigned id){return held[id];},order);
        if(n) {fill_empty(order,n,b,[&](unsigned d,unsigned c){if(!can(d))return false;y.push_back({d,c});return true;});}
        other+=n!=mine.size() || x!=y || memcmp(a,b,sizeof(a)) || to!=fewest(order,n,b);
    }
    check(!other,"every move of the officers as in v19.3",other);
    // officers, forces and small changes do not make a new map; another land does
    auto moved=cs;moved[1].cell+=3;check(original_map(at,moved),"a castle put a few cells aside");
    moved[1].cell+=20;check(!original_map(at,moved),"a castle far away");
    moved=cs;moved.erase(moved.begin()+2);check(!original_map(at,moved),"a castle that is gone");
    const auto was=land;unsigned dried=0;within(table[0].cell,Near,[&](unsigned x){if(big(at(x)) && dried<60) {land[x]=3;++dried;}});
    check(original_map(at,cs),"a bank filled up");within(table[1].cell,Near,[&](unsigned x){if(big(at(x)))land[x]=3;});
    check(!original_map(at,cs),"the river gone at 건업");land=was;
    // a map of its own: a river from left to right, castles on both banks
    std::fill(land.begin(),land.end(),uint8_t{3});
    for(int c=20;c<150;++c)for(int r=100;r<106;++r)land[cell(c,r)]=c%9?14:24;      // the big river
    within(cell(190,30),12,[&](unsigned x){land[x]=14;});                           // a far island's sea
    land[cell(190,30)]=3;
    for(int c=20;c<40;++c)land[cell(c,180)]=14;                                     // a brook: 20 cells
    for(int c=160;c<200;++c)for(int r=150;r<160;++r)land[cell(c,r)]=13;             // 강 (13) is no ship water
    cs={{28,cell(60,94)},{25,cell(62,112)},{13,cell(100,95)},{35,cell(120,112)},{99,cell(190,30)},{40,cell(30,178)},{41,cell(180,148)},{42,cell(60,60)}};
    ps={{28,cell(58,98)},{28,cell(66,98)},{25,cell(60,107)},{13,cell(100,98)},{35,cell(118,107)},{99,cell(188,18)},{99,cell(190,42)},{99,cell(196,20)},{40,cell(30,181)},{41,cell(180,160)},{42,cell(60,70)}};
    land[ps[5].cell]=18;
    Chosen n=choose(at,cs,ps);
    check(!n.original && !n.written && n.n==5 && !n.helped && !n.closed[33],"the rule: the banks and the island",n.n);
    check(n.id[0]==28 && n.id[n.n-1]==99,"two ports first, the island nobody faces last",n.id[n.n-1]);
    check(!n.rank[40] && !n.rank[41] && !n.rank[42],"no brook, no 강, no castle away from the water");
    check(of(n,{13,25,28,35,99}).size()==PerForce && of(n,{13,25,28,35,99})[0]==28,"three castles a force");
    check(of(n,{99,42})==std::vector<unsigned>({99}),"a force with the island alone uses it");
    {uint8_t own[Bases];const unsigned k=of_force(n,[](unsigned id){return id==13 || id==35;},own);check(k==2 && helped_of(n,own,k)==own[0],"its first castle is helped");}
    // the scenario's own list
    uint8_t castle[Bases]={},closed[Bases]={};castle[42]=2;castle[35]=1;castle[90]=3;closed[13]=1;
    Written w;w.castle=castle;w.closed=closed;w.helped=42;n=choose(at,cs,ps,w);
    check(n.written && n.n==2 && n.id[0]==35 && n.id[1]==42 && n.helped==42 && n.closed[13],"written: these, in this order; a castle that is not there is passed over",n.n);
    memset(castle,0,sizeof(castle));castle[28]=1;castle[25]=2;castle[13]=3;castle[35]=4;castle[99]=5;w.helped=77;n=choose(at,cs,ps,w);
    check(of(n,{13,25,28,35,99}).size()==5 && !n.helped,"written: no limit of three; a helped castle that sails no ships is nobody");
    memset(castle,0,sizeof(castle));w.helped=25;n=choose(at,cs,ps,w);check(!n.written && n.id[0]==28 && n.helped==25 && n.closed[13],"only the helped one and a closed river: the rule chooses the rest");
    // a map without a big river
    std::fill(land.begin(),land.end(),uint8_t{3});n=choose(at,cs,ps);check(!n.original && !n.n,"no big river: it rests",n.n);
    uint8_t own[Bases];check(!of_force(n,[](unsigned){return true;},own) && !helped_of(n,own,0),"and binds nobody");
    printf("{\"fixture\":\"river_castles\",\"checks\":%u,\"fails\":%u}\n",checks,failed);return failed?1:0;
}
