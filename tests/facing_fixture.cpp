// facing1228: src/facing_rules.h, the rules alone. Mock data, not the game; the hooks run in the original's code in tests/bench/facing.py (src/scenario_editor_facing.inl).
#include "../src/facing_rules.h"
#include "../src/intercept_policy.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>
static int checks,failures;
static void ok(bool v,const char *what,int a=0,int b=0,int c=0) {++checks;if(!v) {++failures;if(failures<20)std::printf("FAIL %s (%d, %d, %d)\n",what,a,b,c);}}
using namespace facing;
// The neighbour as 2B0AB0 answers it, written on its own: 0 N, 1 NE, 2 SE, 3 S, 4 SW, 5 NW; -1 off the map.
static int step(int hex,int way) {
    int x=hex%Width,y=hex/Width;const bool odd=x&1;
    if(way==0)--y;else if(way==3)++y;
    else {const bool up=way==1 || way==5;x+=way==1 || way==2?1:-1;y+=up?(odd?-1:0):(odd?0:1);}
    return x<0 || y<0 || x>=Width || y>=Width?-1:y*Width+x;
}
static std::map<int,int> walk(int from) {   // distance by steps alone
    std::map<int,int> d{{from,0}};std::vector<int> edge{from};
    for(int k=1;k<=4;++k) {std::vector<int> next;for(int h:edge)for(int w=0;w<6;++w) {const int t=step(h,w);if(t>=0 && d.emplace(t,k).second)next.push_back(t);}edge=next;}
    return d;
}
int main() {
    for(int x:{0,1,2,100,101,217,218,219})for(int y:{0,1,2,100,101,217,218,219}) {
        const int from=y*Width+x;std::map<int,int> used;
        for(auto &p:walk(from)) {
            const Place at=place_of(from,p.first);
            ok(at.ring==(p.second>3?0:p.second),"the ring is the number of steps",from,p.first,at.ring);
            if(at.ring) {
                ok(at.index>=0 && at.index<6*at.ring && ++used[slot(at.ring,at.index)]==1,"every cell has its own place",from,p.first,at.index);
                const Place back=place_of(p.first,from);
                ok(back.ring==at.ring && back.index==wrap(at.index+3*at.ring,6*at.ring) && turn(angle_of(at),angle_of(back))==1800,"the way back is the other way round",from,p.first);
            }
        }
        for(int w=0;w<6;++w)for(int k=1,h=from;k<=3 && (h=step(h,w))>=0;++k) {const Place at=place_of(from,h);ok(at.ring==k && at.index==w*k && angle_of(at)==w*600 && ahead(from,w,k)==h,"straight ahead",from,w,k);}
    }
    ok(!place_of(-1,5).ring && !place_of(5,-1).ring && !place_of(Cells,5).ring && !place_of(5,Cells).ring && !place_of(5,5).ring && !place_of(219,220).ring,"off the map, itself, and across the edge: no place");
    for(int ring=1;ring<=3;++ring)for(int i=0;i+1<6*ring;++i)ok(angle_of({ring,i})<angle_of({ring,i+1}),"clockwise",ring,i);
    static const int reaches[Forms+1]={0,1,2,2,1,1,1,1,2,2,1};
    for(int f=1;f<=Forms;++f) {
        const Rule &r=*rule_of(f);
        ok(std::strlen(r.attack)==36 && std::strlen(r.zone)==36 && r.side>=50 && r.side<=300 && r.rear>=50 && r.rear<=300,"the table is whole",f);
        if(f<=10)ok(reach(r)==reaches[f],"reach",f,reach(r));
        for(int i=0;i<36;++i)ok(std::strchr("01",r.attack[i]) && std::strchr("fsr",r.zone[i]),"letters",f,i);
        for(int ring=1;ring<=3;++ring)for(int i=0;i<6*ring;++i)for(int m=0;m<6;++m) {
            const Place p{ring,i};const Place turned{ring,wrap(i+ring,6*ring)};
            ok(hits(r,p,m)==hits(r,turned,(m+1)%6) && percent(r,p,m)==percent(r,turned,(m+1)%6),"turning both changes nothing",f,ring,i);
        }
    }
    for(unsigned f=1;f<=Forms;++f)for(int own=0;own<=Rings;++own) {   // what a scenario says: nothing, one value at a time, everything. Nothing said = the original: every cell the troop reaches, no side and no rear
        const Rule &r=*rule_of(f);Own o;const auto first=[&](int i){return ring_of(i)<=own;};
        const Rule *n=own_rule(o,f,own,[](int){return 0u;},0,0);bool all=true;for(int i=0;i<36;++i)all=all && (n->attack[i]=='1')==first(i);ok(o.plain && all && !std::strcmp(n->zone,r.zone) && n->side==100 && n->rear==100,"nothing said: the original",f,own);
        for(int c=0;c<36;++c)for(unsigned v=1;v<=CellMost;++v) {
            n=own_rule(o,f,own,[&](int i){return i==c?v:0u;},0,0);const bool hit=v>3 || c==0;const char z="fsr"[(v-1)%3];
            ok(cell_code(v>3,z)==v && n->attack[c]==(hit?'1':'0') && n->zone[c]==z && o.plain==(hit==first(c)),"one cell: only another attack is not the original's",f,c,v);
            bool rest=true;for(int i=0;i<36;++i)if(i!=c)rest=rest && (n->attack[i]=='1')==first(i) && n->zone[i]==r.zone[i];ok(rest,"and no other",f,c,own);
        }
        for(unsigned v:{0u,1u,99u,100u,101u,400u,401u,65535u}) {
            const unsigned now=v && v<=400?v:100;
            n=own_rule(o,f,own,[](int){return 0u;},v,0);ok(n->side==now && n->rear==100 && o.plain==(now==100),"the side",f,v);n=own_rule(o,f,own,[](int){return 0u;},0,v);ok(n->rear==now && n->side==100 && o.plain==(now==100),"the rear",f,v);
        }
        n=own_rule(o,f,own,[](int i){return i%2?7u:255u;},0,0);ok(o.plain,"no such code: the original",f);
        n=own_rule(o,f,own,[](int){return 1u;},0,0);ok(reach(*n)==1 && face_to(*n,{1,2},0)==2 && !open(*n,{2,3},0) && open(*n,{1,0},0) && !open(*n,{1,1},0) && !o.plain,"everything off: the cell straight ahead stays",f);
        n=own_rule(o,f,own,[](int i){return i==18?4u:1u;},0,0);ok(reach(*n)==3 && face_to(*n,{3,3},0)==1 && open(*n,{3,3},1) && open(*n,{1,1},1) && !open(*n,{1,2},1) && !open(*n,{2,2},1),"three cells straight ahead, and the one beside it",f);
        // 「추천값」 with what it writes: the table for whoever reaches as far as the page thought; nothing for a formation whose table is the original's
        unsigned said[2+CellsAround]={};ok(recommend(f,own,[&](unsigned part,unsigned v) {said[part]=v;}),"a table to take",f);
        n=own_rule(o,f,own,[&](int i){return said[2+i];},said[0],said[1]);ok(!std::strcmp(n->attack,r.attack) && !std::strcmp(n->zone,r.zone) && n->side==r.side && n->rear==r.rear,"the recommended values make the table",f,own);
        unsigned many=0;for(const unsigned v:said)many+=v!=0;ok(o.plain==(many==0) || f==3,"none are written for a formation that is the original's already",f,own,static_cast<int>(many));
        if(f==3) {n=own_rule(o,f,3,[&](int i){return said[2+i];},said[0],said[1]);ok(reach(*n)==2,"안행 keeps to two cells when 숙련 설정 gives it three",own);}
    }
    {unsigned n=0;for(unsigned f=1;f<=Forms;++f) {static const int cells[Forms+1]={0,1,1,2,1,1,1,1,1,1,1,1,1,2,1};unsigned many=0;recommend(f,cells[f],[&](unsigned,unsigned v) {many+=v!=0;});n+=many!=0;}ok(n==9,"so many formations have recommended values",static_cast<int>(n));}
    ok(!recommend(0,1,[](unsigned,unsigned){}) && !recommend(15,1,[](unsigned,unsigned){}),"nothing to recommend");
    {Own o;ok(!own_rule(o,0,1,[](int){return 4u;},1,1) && !own_rule(o,15,1,[](int){return 4u;},1,1),"no table to start from");}
    ok(!rule_of(0) && !rule_of(15) && !rule_of(20) && !rule_of(255),"no table for other formations");
    ok(percent(*rule_of(3),{1,3},0)==150 && percent(*rule_of(3),{1,0},0)==100,"안행 from behind and from the front");
    static const int moved[7]={-1,5,0,1,4,3,2};for(unsigned v=0;v<7;++v)ok(face_of_move(v)==moved[v],"+0x36",v);ok(face_of_move(7)==-1 && face_of_move(255)==-1,"+0x36, no such value");
    ok(hurt(300,150,9000)==450 && hurt(0,150,9000)==0 && hurt(-1,150,9000)==-1 && hurt(1,50,9000)==1 && hurt(300,150,400)==400 && hurt(9000,150,20000)==9999 && hurt(300,100,1)==300 && hurt(500,150,400)==500,"damage and its limits");
    // The front goes to the enemy, whatever the cells are; the recommended values turn as they did when a troop looked for the facing that reaches (formrules1228-6)
    for(unsigned f=1;f<=Forms;++f)for(int i=0;i<36;++i)for(int now=-1;now<6;++now) {
        const Rule &r=*rule_of(f);const Place p=i<6?Place{1,i}:i<18?Place{2,i-6}:Place{3,i-18};int was=-1,o=0,by=0;
        for(int m=0;m<6;++m)if(hits(r,p,m)) {const int x=turn(angle_of(p),m*600),t=now<0?0:turn(m*600,now*600);if(was<0 || x<o || (x==o && t<by)) {was=m;o=x;by=t;}}
        const int is=face_to(r,p,now);ok(is>=0 && turn(angle_of(p),is*600)<=300,"it looks at him",f,i,now);if(was>=0)ok(is==was,"the recommended values turn as before",f,i,now);
    }
    ok(face_to(*rule_of(1),{0,0},2)==-1,"nobody around: no front");
    {   // the player's three tries of 2026-12-29: behind itself alone, two ahead alone, three ahead alone
        Own back,two,three;const Rule *b=own_rule(back,1,1,[](int i){return i==3?4u:1u;},0,0),*t=own_rule(two,2,1,[](int i){return i==6?4u:1u;},0,0),*h=own_rule(three,3,2,[](int i){return i==18?4u:1u;},0,0);
        const Target one[1]={{10,0x1B,1,{1,0}}},both[2]={{10,0x1B,1,{1,0}},{11,0x1B,2,{1,3}}},far_one[2]={{10,0x1B,1,{1,3}},{12,0x1B,2,{2,0}}};const Wish none[1]={};
        Choice c=choose(*b,0,one,1,none,1);ok(c.target==0 && c.face==0 && open(*b,{1,0},0),"어린: it looks at the enemy before it and attacks him");
        c=choose(*b,0,both,2,none,1);ok(c.face==0 && open(*b,{1,3},0) && open(*b,{1,0},0) && !open(*b,{1,2},0),"어린: the one behind it as well, nobody at its side");
        c=choose(*t,3,far_one,1,none,1);ok(c.target==0 && c.face==3 && open(*t,{1,3},3),"봉시: the one beside it is attacked");
        c=choose(*t,0,far_one,2,none,1);ok(c.target==1 && c.face==0 && open(*t,{2,0},0) && !open(*t,{1,3},0),"봉시: the one two cells ahead without a turn");
        c=choose(*h,0,one,1,none,1);ok(c.target==0 && open(*h,{1,0},0) && open(*h,{3,0},0) && !open(*h,{2,0},0),"안행: the one beside it and the one three cells ahead");
        for(unsigned f=1;f<=Forms;++f)for(int i=0;i<6;++i) {Own q;const Rule *w=own_rule(q,f,1,[](int){return 1u;},0,0);ok(hits(*w,{1,i},face_to(*w,{1,i},-1)),"whoever is beside a troop can be attacked, always",f,i);}
    }
    {   // the walk (formrules1228-11): every formation and place, against the plain question whether any of the six fronts that look at him attacks him
        for(unsigned f=1;f<=Forms;++f)for(int i=0;i<CellsAround;++i) {
            const Rule &r=*rule_of(f);const Place p=i<6?Place{1,i}:i<18?Place{2,i-6}:Place{3,i-18};int least=9999;bool any=false;
            for(int m=0;m<6;++m)least=(std::min)(least,turn(angle_of(p),m*600));
            for(int m=0;m<6;++m)any|=turn(angle_of(p),m*600)==least && hits(r,p,m);
            ok(meets(r,p)==any,"it can attack him by turning alone",f,i);
            for(int now=0;now<6;++now)ok(hits(r,p,face_to(r,p,now))==any,"whatever its front is now",f,i);
            for(const int was:{0,1}) {
                ok(walks(was,true,true,any)==(any?0:1),"a troop: it stands where it attacks and goes on where not",f,i);
                ok(walks(was,false,true,any)==(any?was:1),"a city within the original's reach: never earlier than the original",f,i);
                ok(walks(was,true,false,any)==was && walks(was,false,false,any)==was,"he is not around: as the original",f,i);
            }
        }
        ok(!meets(*rule_of(1),{0,0}),"not its own cell");
        // the walls (formrules1228-19): only a formation that attacks farther than the original's reach stops earlier at a city; walls that have 1 left are gone for
        for(unsigned f=1;f<=Forms;++f)for(int own=1;own<=3;++own) {
            Own plain,share,wide;const Rule *a=own_rule(plain,f,own,[](int){return 0u;},0,0),*b=own_rule(share,f,own,[](int){return 0u;},150,80),*c=own_rule(wide,f,own,[](int i){return i==18?4u:0u;},0,0);
            ok(plain.plain && plain.same && !longer(*a,own),"nothing said: the original's cells",f,own);ok(!share.plain && share.same && !longer(*b,own),"only the shares: the original's cells",f,own);
            ok(wide.same==(own==3) && longer(*c,own)==(own<3),"three cells ahead: farther than one or two",f,own);
        }
        ok(walks_up(0,false)==1 && walks_up(1,false)==1 && walks_up(1,true)==0 && walks_up(0,true)==0,"walls that have 1 left: on until it touches them");
    }
    {   // the gate of 호관 as it stood in the demo of 2026-12-29 (formrules1228-17): 안행 that attacks what is beside it and three cells straight ahead, two of them behind the gate with nobody in their reach
        const auto at=[](unsigned x,unsigned y) {return y*220+x;};const unsigned gate=at(108,52),foes[]={at(109,52),at(109,53),at(110,53)},stands[]={at(107,53),at(107,54),at(107,52)};
        Own mine;const Rule *r=own_rule(mine,3,2,[](int i){return i>=6 && i<18?1u:i==0 || i==18?4u:i<6?1u:0u;},0,0);
        const auto hits_one=[&](unsigned h) {for(unsigned f:foes)if(meets(*r,place_of(static_cast<int>(h),static_cast<int>(f))))return true;return false;};
        const auto open=[&](unsigned h) {return h!=gate && h!=at(108,53);};const auto pick=[&](unsigned now,const unsigned *taken,unsigned n) {return intercept::reaching(gate,foes,3,stands,3,taken,n,now,open,hits_one);};
        ok(!hits_one(at(107,53)) && !hits_one(at(107,54)),"where the two stood they attack nobody");ok(hits_one(at(106,53)) && hits_one(at(106,54)),"one cell back they do");
        const unsigned first=pick(at(107,53),nullptr,0);ok(first<48400 && hits_one(first) && open(first),"a place to attack from",static_cast<int>(first%220),static_cast<int>(first/220));
        const unsigned second=pick(at(107,54),&first,1);ok(second<48400 && second!=first && hits_one(second),"the second one has its own",static_cast<int>(second%220),static_cast<int>(second/220));
        ok(pick(first,nullptr,0)==first && pick(second,&first,1)==second,"who stands well stays");
        for(unsigned h:{first,second})for(unsigned f:foes)ok(intercept::distance(h,f)>1 && intercept::distance(h,f)>intercept::distance(gate,f),"behind the gate, beside nobody");
        ok(intercept::reaching(gate,foes,3,stands,3,nullptr,0u,48400u,open,[](unsigned){return false;})==48400,"nowhere: as before");
        ok(intercept::reaching(gate,foes,3,stands,3,nullptr,0u,at(106,53),open,[](unsigned h){return h==220*54+107 || h==220*53+106;})==at(107,54),"beside the gate goes before one step back");
    }
    // choose: every formation, every front, up to three enemies anywhere; half of them with cells of their own
    unsigned seed=1;const auto roll=[&](int n) {seed=seed*1103515245u+12345u;return static_cast<int>((seed>>16)%static_cast<unsigned>(n));};
    for(int run=0;run<200000;++run) {
        Own made;const Rule &r=run%2?*rule_of(1+roll(Forms)):*own_rule(made,1u+static_cast<unsigned>(roll(Forms)),1,[&](int){return roll(4)?1u:4u;},0,0);Target t[3];const int n=roll(4),now=roll(7)-1;
        for(int i=0;i<n;++i) {const int s=roll(36);t[i].id=i && run%3==0?1:i+1;t[i].kind=0x1B;t[i].at=s<6?Place{1,s}:s<18?Place{2,s-6}:Place{3,s-18};}
        const Wish w[2]={{roll(2)?0x1Bu:0xFFu,static_cast<unsigned>(1+roll(4))},{0xFF,0}};
        const Choice c=choose(r,now,t,n,w,2);bool any=false,named=false;
        for(int i=0;i<n;++i) {const bool can=hits(r,t[i].at,face_to(r,t[i].at,now));any|=can;named|=can && w[0].kind!=0xFF && w[0].id==t[i].id;}
        ok((c.target>=0)==(n>0),"it looks at somebody when there is one",run);
        if(c.target<0)continue;
        ok(c.face==face_to(r,t[c.target].at,now),"it looks at the chosen one",run);
        ok(hits(r,t[c.target].at,c.face)==any,"the chosen one is attacked when one of them can be",run);
        if(named)ok(t[c.target].id==w[0].id,"the named enemy first",run);
        const Wish again[2]={w[0],{0x1B,t[c.target].id}};const Choice d=choose(r,c.face,t,n,again,2);
        ok(t[d.target].id==t[c.target].id && d.face==c.face,"asked again on the same day: the same",run);
    }
    // what the map shows: red = open() and in reach, sides and rear only where they cost something, nothing off the map
    for(unsigned f=1;f<=Forms;++f)for(int face=-1;face<6;++face)for(int far_cells=1;far_cells<=Rings;++far_cells)for(int i=0;i<CellsAround;++i) {
        const Rule &r=*rule_of(f);const Place p=i<6?Place{1,i}:i<18?Place{2,i-6}:Place{3,i-18};const View v=view_of(r,far_cells,p,face);
        const bool hit=p.ring<=far_cells && (face<0 || open(r,p,face));
        ok((v==ViewAttack)==hit,"red is what it attacks",f,face,i);
        if(!hit)ok(v==(face<0 || p.ring>2 || percent(r,p,face)==100?ViewNone:zone(r,p,face)=='r'?ViewRear:ViewSide),"yellow and blue",f,face,i);
    }
    ok(view_of(*rule_of(2),1,{0,0},0)==ViewNone,"not its own cell");
    for(int hex:{0,1,Width-1,Width,Cells-Width,Cells-1,100*Width+100}) {std::map<int,int> used;for(int k=0;k<ViewSpan*ViewSpan;++k) {const int c=view_cell(hex,k);if(c>=0) {ok(c<Cells && ++used[c]==1 && std::abs(c%Width-hex%Width)<=Rings,"a cell of the map",hex,k,c);}}
        for(auto &w:walk(hex))if(w.second<=Rings)ok(used.count(w.first)==1,"every cell three steps away is in the square",hex,w.first);}
    std::printf("{\"status\":\"%s\",\"checks\":%d,\"failures\":%d,\"gameplay_verified\":false}\n",failures?"facing_fixture_failed":"facing_fixture_passed",checks,failures);
    return failures?1:0;
}
