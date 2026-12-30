static std::vector<Obj> sortie_people;
static unsigned sortie_issued,sortie_cancelled,sortie_deleted,sortie_skills,sortie_fail_at;
static Obj sortie_city,sortie_district;
static unsigned sortie_last_command[30];
static unsigned sortie_blocked_target=48400;
static unsigned sortie_search_calls;
static unsigned sortie_mock_gate_override=~0u;
static bool sortie_mock_player=false;static unsigned sortie_mock_planned=0,sortie_mock_dry=0;
static int __fastcall sortie_mock_player_corps(Obj) {return sortie_mock_player?1:0;}
static uint64_t __fastcall sortie_mock_planner(Obj,Obj,Obj) {++sortie_mock_planned;sortie_mock_dry=sortie_probe?1:0;return 77;}
static void __fastcall sortie_mock_people(Obj,GameList *out) {for(Obj p:sortie_people)list_add(*out,p);}
static void __fastcall sortie_mock_filter(GameList *) {}
static void __fastcall sortie_mock_filter2(GameList *,int,int,int) {}
static Obj __fastcall sortie_mock_manual(Obj) {return district;}
static int __fastcall sortie_mock_capacity(Obj p) {return static_cast<int>(dword(p,0x1D0));}
static int __fastcall sortie_mock_ability(Obj p,unsigned,unsigned) {return p[0xEC];}
static int __fastcall sortie_mock_owned(Obj p,unsigned f) {return (dword(p,0x12C)&(1u<<f))!=0;}
static int __fastcall sortie_mock_policy_effect(Obj,unsigned) {return 0;}   // 10.9 stage 2: 진형강화 (41E570) level 0
static void __fastcall sortie_mock_defaults(Obj,Obj target,Obj person,unsigned *cmd,unsigned troops) {
    bool gate=word(target,0x4E)>51;
    cmd[0]=word(person,0x10);cmd[2]=troops;cmd[3]=gate && (dword(person,0x12C)&(1u<<9))?9:1;
    if(gate && sortie_mock_gate_override!=~0u)cmd[3]=sortie_mock_gate_override;
    cmd[4]=11;cmd[13]=gate?5:4;cmd[14]=gate?6:5;cmd[15]=word(target,0x4E);
}
static void __fastcall sortie_mock_skills(Obj,Obj f,unsigned *cmd) {++sortie_skills;cmd[5]=word(f,0x10);}
static Obj __fastcall sortie_mock_dispatch(unsigned *cmd,int spend) {
    memcpy(sortie_last_command,cmd,sizeof(sortie_last_command));
    if(spend!=1)abort();
    if(sortie_fail_at && sortie_issued+1==sortie_fail_at)return nullptr;
    unsigned n=sortie_issued++,id=60+n;
    Obj army=object(1);army_ids[army]=id;army[0x1A]=100;slot(0x7E838,id,army);army[0x150]=2;
    put16(army,0x12,cmd[0]);put16(army,0x16,cmd[2]);army[0x1B]=static_cast<unsigned char>(cmd[3]);
    put16(army,0x58,100+n);put16(army,0x2A,22050);put16(army,0x48,48400);
    Obj t=object(1);slot(0x7F8D8,100+n,t);
    *reinterpret_cast<unsigned *>(sortie_city+0x3C)-=cmd[2];--sortie_district[0x14];
    *reinterpret_cast<float *>(army+0x180)=10.0f-static_cast<float>(n);
    return army;
}
static void __fastcall sortie_mock_delete(Obj t) {++sortie_deleted;put16(t,0x10,0);}
static void __fastcall sortie_mock_cancel(Obj t) {
    ++sortie_cancelled;
    for(unsigned i=1;i<=500;++i) {Obj a=table(0x7E838,i,500);if(valid(a) && belongs_to_troops(a,t)) {
        *reinterpret_cast<unsigned *>(sortie_city+0x3C)+=word(a,0x16);put16(a,0x10,0);
    }}
    put16(t,0x10,0);
}
static Obj __fastcall sortie_mock_group(GameList *list) {
    Obj group=object(1);slot(0x7F8D8,150,group);
    for(Link *l=list_first(*list);l;l=l->next)put16(l->value,0x58,150);
    return group;
}
static Obj __fastcall sortie_mock_origin(Obj) {return sortie_city;}
static Obj __fastcall sortie_mock_home(Obj,unsigned) {return sortie_city;}
static Obj ijok_bases[52];static unsigned ijok_friend_asks;static unsigned char ijok_friendship;static int ijok_hostility=1;
static Obj __fastcall ijok_mock_base(Obj,unsigned id) {return id<52?ijok_bases[id]:nullptr;}
static Obj __fastcall ijok_mock_owner(Obj base) {return table(0xDF30,base[0x150],51);}
static unsigned __fastcall ijok_mock_hex(Obj base) {return word(base,0x2A);}
static unsigned char __fastcall ijok_mock_friend(Obj,Obj) {++ijok_friend_asks;return ijok_friendship;}
static int __fastcall ijok_mock_hostile(unsigned a,unsigned b) {return a!=b && ijok_hostility;}
// refactor1214-52: the condition callback slot 1B98D10 with the original, the tribe mod's function or a stranger's in it
static unsigned ijok_slot_calls[3],ijok_slot_ticks;static bool ijok_slot_args;
static uint64_t ijok_slot_answer(unsigned who,unsigned op,unsigned char negate,Obj entity,int *args,int count) {
    ++ijok_slot_calls[who];ijok_slot_args=op==0x4C && negate==1 && entity==reinterpret_cast<Obj>(0x77) && args && args[0]==5 && count==3;return 0x10u+who;
}
static uint64_t __fastcall ijok_slot_original(unsigned op,unsigned char n,Obj,Obj e,int *a,int c) {return ijok_slot_answer(0,op,n,e,a,c);}
static uint64_t __fastcall ijok_slot_peer(unsigned op,unsigned char n,Obj,Obj e,int *a,int c) {return ijok_slot_answer(1,op,n,e,a,c);}
static uint64_t __fastcall ijok_slot_stranger(unsigned op,unsigned char n,Obj,Obj e,int *a,int c) {return ijok_slot_answer(2,op,n,e,a,c);}
static Obj __fastcall ijok_slot_blackboard(Obj) {++ijok_slot_ticks;return nullptr;}   // the daily tick asks for it first
static void __fastcall sortie_mock_join(Obj army,unsigned group) {put16(army,0x58,group);}
static unsigned __fastcall sortie_mock_goal_hex(Obj) {return 25350;}
static float __fastcall sortie_mock_power(Obj army) {return static_cast<float>(word(army,0x16));}
static float __fastcall sortie_mock_speed(Obj army,Obj,int,int,Obj) {return *reinterpret_cast<float *>(army+0x180);}
static Obj __fastcall sortie_mock_formation(Obj army) {return table(0x77428,army[0x1B],20);}
static int sortie_hex_distance(int a,int b) {
    int ax=a%220,ay=a/220-(ax+(ax&1))/2,bx=b%220,by=b/220-(bx+(bx&1))/2;
    int dx=ax-bx,dy=ay-by;return (abs(dx)+abs(dy)+abs(dx+dy))/2;
}
static int __fastcall sortie_mock_search(SortieNativePath *out,Obj,unsigned from,unsigned *to,int,int,int) {
    ++sortie_search_calls;
    static int cells[48400];out->data=cells;out->count=0;out->capacity=48400;
    if(!path_available || *to==sortie_blocked_target)return 0;
    cells[out->count++]=static_cast<int>(from);
    while(from!=*to && out->count<48400) {
        unsigned best=48400;int range=sortie_hex_distance(from,*to);
        for(unsigned d=0;d<6;++d) {
            unsigned h=sortie::neighbor(from,d);int candidate=sortie_hex_distance(h,*to);
            if(h<48400 && candidate<range) {range=candidate;best=h;}
        }
        if(best>=48400)break;cells[out->count++]=static_cast<int>(best);from=best;
    }
    return out->count>1;
}
static void __fastcall sortie_mock_path(Obj army) {
    unsigned from=word(army,0x2A),to=word(army,0x2C);
    if(to>=48400)to=word(army,0x3A);
    SortieNativePath out={};int result=sortie_search(&out,nullptr,from,&to,1,1,0);
    put16(army,0x48,result && out.count>1?static_cast<unsigned>(out.data[1]):48400);
}
static int __fastcall sortie_mock_likes(Obj,Obj) {return 0;}   // 234880 친애 (local58 roster bonus): nobody by default
#include "campaign_reinforcement_fixture.inl"
#include "campaign_departure_fixture.inl"
// gate_intercept (user 2026-11-13 "관문 1헥스 범위에 딱붙여야돼"): the stand touching a gate, pure geometry (intercept_policy.h).
static std::vector<unsigned> intercept_ring(unsigned c,int r) {
    std::vector<unsigned> out;
    for(unsigned h=c-4*220-4;h<=c+4*220+4;++h)if(intercept::distance(h,c)==r)out.push_back(h);
    return out;
}
static void intercept_tests() {
    // 2026-12-19: gate, the castle it belongs to (any distance), then the nearest other castle within reach
    check(intercept::source_order(true,false,0,30)<intercept::source_order(false,true,60,30) &&
          intercept::source_order(false,true,60,30)<intercept::source_order(false,false,1,30) &&
          intercept::source_order(false,false,5,30)<intercept::source_order(false,false,30,30) &&
          !intercept::source_order(false,false,31,30),"gate intercept leaves from the gate, then its own castle");
    for(unsigned c:{100u*220u+100u,100u*220u+101u})for(unsigned d=0;d<6;++d) {
        const unsigned a2=sortie::neighbor(sortie::neighbor(c,d),d),m2=sortie::neighbor(sortie::neighbor(c,(d+3)%6),(d+3)%6);
        check(intercept::distance(c,a2)==sortie_hex_distance(static_cast<int>(c),static_cast<int>(a2)) &&
              intercept::distance(a2,m2)==sortie_hex_distance(static_cast<int>(a2),static_cast<int>(m2)),"intercept distance equals the fixture hex distance");
        check(intercept::mirror(c,a2)==m2,"mirror of an attacker two hexes out is two hexes out on the far side");
        // one-hex gate: attacker - gate - stand all touching
        const unsigned a1=sortie::neighbor(c,d),m1=sortie::neighbor(c,(d+3)%6);
        std::vector<unsigned> ring1=intercept_ring(c,1);
        check(intercept::pick(c,&a1,1,ring1.data(),static_cast<unsigned>(ring1.size()))==m1,"one-hex gate: attacker - gate - stand in a line, all touching");
        // seven-hex gate (center + six): the stand touches the gate on the far side and is as near the attacker as possible
        std::vector<unsigned> ring2=intercept_ring(c,2);
        const unsigned s=intercept::pick(c,&a2,1,ring2.data(),static_cast<unsigned>(ring2.size()));
        check(s<intercept::none && intercept::distance(s,c)==2 && intercept::distance(s,a2)==3,"seven-hex gate: far side, three hexes from the attacker");
        // only the attacker's side is open: no stand
        std::vector<unsigned> front;for(unsigned h:ring1)if(intercept::distance(h,a1)<=1)front.push_back(h);
        check(intercept::pick(c,&a1,1,front.data(),static_cast<unsigned>(front.size()))==intercept::none,"no hex behind the gate = no stand");
        // the straight stand taken: the next one behind, never next to the attacker
        std::vector<unsigned> rest;for(unsigned h:ring1)if(h!=m1)rest.push_back(h);
        const unsigned r=intercept::pick(c,&a1,1,rest.data(),static_cast<unsigned>(rest.size()));
        check(r<intercept::none && intercept::distance(r,a1)==2,"a taken stand falls back to another hex behind the gate");
        // two attackers, the nearer one decides the side
        const unsigned distant=sortie::neighbor(sortie::neighbor(sortie::neighbor(c,(d+1)%6),(d+1)%6),(d+1)%6);
        const unsigned both[2]={distant,a1};
        check(intercept::pick(c,both,2,ring1.data(),static_cast<unsigned>(ring1.size()))==m1,"the nearest attacker sets the far side");
        // local179: a lone gate in open ground has one ring of free hexes (one side): no attack stand, pick() order kept
        unsigned order[8]={},front_count=9;
        const unsigned listed=intercept::ranked(c,&a1,1,ring1.data(),static_cast<unsigned>(ring1.size()),order,8,&front_count);
        bool far_ok=listed==3;for(unsigned k=0;k<listed;++k)far_ok=far_ok && intercept::distance(order[k],a1)==2;
        check(far_ok && front_count==0 && order[0]==m1 && intercept::ranked(c,&a1,1,ring1.data(),6,nullptr,0)==3,
              "open-ground gate: three far hexes listed, none across a wall, the straight one first");
        unsigned none_front=9;
        check(intercept::ranked(c,&a1,1,front.data(),static_cast<unsigned>(front.size()),order,8,&none_front)==0 && none_front==0,
              "no hex behind the gate: no ranked stand");
    }
    // local179 (user 2026-11-15 "동관은 저렇게 3칸이고 양평관, 검각은 1칸"): the free hexes touching the gate tiles
    // (terrain 17) on the original map, MapExCe.bin; the attacker stands at the gate on the enemy side.
    struct GateCase {const char *name;unsigned center;std::vector<unsigned> open;unsigned attacker;std::vector<unsigned> stands;};
    const GateCase gates[]={
        {"dongguan",16138,{15917,15919,16137,16139,16357,16359,16577,16579},16139,{15917,16137,16357}},
        {"yangping",19178,{19177,19180,19399,19618,19619},19399,{19177}},
        {"jiange",24241,{23802,24022,24239,24240,24243,24460},24240,{24022}},
    };
    for(const GateCase &g:gates) {
        unsigned out[16]={},front_n=0;
        const unsigned n=intercept::ranked(g.center,&g.attacker,1,g.open.data(),static_cast<unsigned>(g.open.size()),out,16,&front_n);
        std::vector<unsigned> got(out,out+(std::min)(front_n,n));std::sort(got.begin(),got.end());
        std::vector<unsigned> want=g.stands;std::sort(want.begin(),want.end());
        check(got==want && intercept::pick(g.center,&g.attacker,1,g.open.data(),static_cast<unsigned>(g.open.size()))<intercept::none,
              (std::string("gate attack stands across the wall: ")+g.name).c_str());
    }
    check(intercept::mirror(0,1)==intercept::none,"mirror off the left edge is none");
}
static void sortie_tests() {
    intercept_tests();
    for(unsigned x:{0u,1u,100u,101u,218u,219u})for(unsigned y:{0u,1u,100u,218u,219u})
        for(unsigned d=0;d<6;++d) {
            unsigned h=y*220+x,n=sortie::neighbor(h,d);
            check(n==48400 || sortie::neighbor(n,(d+3)%6)==h,"even/odd column and edge neighbor reciprocity");
        }
    sortie::Officer facts[7];unsigned selected[sortie::seats],capacity[sortie::seats]={},allocation[sortie::seats];
    sortie::Officer swift_pair[2]={{1,1u<<7,8000,0,90},{2,1u<<7,8000,0,80}};
    check(sortie::roster(swift_pair,2,selected,16000) && selected[0]<2 && selected[6]<2 &&
          sortie::formation(swift_pair[selected[0]],0)==7 && sortie::formation(swift_pair[selected[6]],6)==7,
        "formation-seven-only officers can fill front and center seats without exclusion");
    for(unsigned i=0;i<7;++i) {facts[i]={i+1,0x1E,10000,i==3?3u:0u,80};capacity[i]=i==3?1000:10000;}
    check(sortie::roster(facts,7,selected),"overlapping role masks produce unique seven officer matching");
    bool used[7]={};for(unsigned i=0;i<7;++i) {check(!used[selected[i]],"commander cannot occupy two seats");used[selected[i]]=true;}
    check(sortie::allocate(capacity,40000,allocation),"40k boundary can be split");
    unsigned sum=0;for(unsigned i=0;i<7;++i) {sum+=allocation[i];check(allocation[i]>=(i==3?1000u:sortie::role(i)==0?3000u:1500u) && allocation[i]<=capacity[i],"native capacity respected");}
    check(allocation[3]==1000,"support receives exactly one thousand soldiers");
    check(sum==40000 && allocation[0]>allocation[6],"soldiers conserved with heavier front line");
    check(sortie::allocate(capacity,39999,allocation),"39999 mobilizes without a forty thousand cliff");
    for(unsigned i=0;i<7;++i)capacity[i]=i==0 || i==1 || i==6?20000:0;
    check(sortie::allocate(capacity,40000,allocation) && allocation[3]==0,"three unit cohort does not require support or seven units");
    sortie::Officer pair[2]={{1,(1u<<1)|(1u<<4),20000,0,90},{2,(1u<<1)|(1u<<4),20000,0,80}};
    check(sortie::roster(pair,2,selected) && selected[0]<2 && selected[6]<2 && sortie::formation(pair[selected[6]],6)==4,
        "two twenty thousand defensive units can move together without a mandatory ranged or seventh unit");
    check(sortie::roster(facts,7,selected,12000),"twelve thousand selects a smaller roster");
    unsigned seats=0;for(unsigned i=0;i<7;++i) {capacity[i]=selected[i]<7?(i==3?1000:10000):0;seats+=capacity[i]!=0;}
    // sortie1228-1: 12,000 = front 0, center 6 and the support seat (three main units from 15,000 on).
    check(seats==3 && selected[3]<7 && selected[2]==128 && selected[1]==128 && selected[4]==128 && selected[5]==128,
        "small army keeps one front, one center and one support instead of seven underfilled units");
    check(sortie::roster(facts,7,selected,15000) && selected[2]<7 && selected[1]==128,"15,000 adds the third main seat");
    check(sortie::allocate(capacity,12000,allocation),"small army allocation remains valid");
    sum=0;for(unsigned i=0;i<7;++i)sum+=allocation[i];
    check(sum==12000 && allocation[3]==1000 && allocation[0]>allocation[6],"small budget conserves soldiers and protects a lighter rear");
    for(auto &p:facts)p.support=0;
    check(sortie::roster(facts,7,selected) && selected[3]==128,"missing female support still forms a field cohort");
    {   // 10.9 stage 2 (proposal G): the power roster against the user's table on an ordinary officer list. Twelve officers: six 안행
        // holders (one also 방원), six 어린/방원 holders, 통솔 72..90, one 응원 woman (support), 10,000 soldiers each.
        sortie::Officer list[13];sortie::Facts power[13];
        for(unsigned i=0;i<12;++i) {
            const bool wedge=i%2==0;
            list[i]={i+1,wedge?((1u<<3)|(i==0?(1u<<4):0u)):((1u<<1)|(1u<<4)),10000,0,static_cast<int>(90-i)};
            power[i].lead=90-static_cast<int>(i);
        }
        list[12]={13,(1u<<1)|(1u<<3),1000,1,250};power[12].lead=50;
        const sortie::Coefficients coef=sortie::default_coefficients();
        struct Row {unsigned budget,fronts,wedges;bool support;const char *label;};
        // sortie1228-1 (user 2026-12-28 「5만명 6만명 기준으로 늘려서」): both sides of every step, 10,000 soldiers an officer. Units are added past
        // the table only while its officers cannot lead every soldier. One support seat for the one woman there is.
        const Row rows[]={{4500,1,1,false,"sortie1228: 4,500 = 2 units, no room for the support seat"},{5499,1,1,false,"sortie1228: 5,499 = still no support seat"},
                          {5500,1,1,true,"sortie1228: 5,500 = 2 units + support"},{14999,1,1,true,"sortie1228: 14,999 = 2 units"},
                          {15000,2,1,true,"sortie1228: 15,000 = 3 units"},{29999,2,1,true,"sortie1228: 29,999 = 3 units"},
                          {30000,2,2,true,"sortie1228: 30,000 = 4 units"},{40000,2,2,true,"sortie1228: 40,000 = 4 units, all led"},
                          {40001,2,3,true,"sortie1228: 40,001 = a fifth unit, four officers lead 40,000"},{49999,2,3,true,"sortie1228: 49,999 = 5 units"},
                          {50000,2,3,true,"sortie1228: 50,000 = 5 units"},{50001,3,3,true,"sortie1228: 50,001 = a sixth unit, five officers lead 50,000"},
                          {60000,3,3,true,"sortie1228: 60,000 = 6 units"},{200000,3,3,true,"sortie1228: never more than 6 main units"}};
        const unsigned steps[][3]={{0,0,0},{4499,0,0},{4500,2,2},{8999,2,2},{9000,2,3},{14999,2,3},{15000,3,3},{15999,3,3},{16000,3,4},{23999,3,4},{24000,3,5},
                                   {29999,3,5},{30000,4,5},{31999,4,5},{32000,4,6},{49999,4,6},{50000,5,6},{59999,5,6},{60000,6,6},{0xFFFFFFFFu,6,6}};
        for(const auto &t:steps)check(sortie::unit_count(t[0])==t[1] && sortie::unit_count_most(t[0])==t[2] && t[1]<=t[2],"sortie1228: the table and the most units it may grow to");
        check(sortie::support_count(4499)==0 && sortie::support_count(4500)==1 && sortie::support_count(15000)==2 && sortie::support_count(30000)==3 && sortie::support_count(60000)==3,
              "sortie1228: 1, 2, 3 support seats with 2, 3, 4 main units");
        for(const Row &r:rows) {
            unsigned f=0,w=0;
            const bool ok=sortie::power_roster(list,power,nullptr,13,13,13,coef,selected,r.budget,7,&f,&w);
            check(ok && f==r.fronts && w==r.wedges && (selected[3]<13)==r.support,r.label);
            for(unsigned s:{6u,2u,4u})if(selected[s]<13)check((list[selected[s]].mask&(1u<<3))!=0,"10.9: every wedge seat is an 안행 holder");
            for(unsigned s:{0u,1u,5u})if(selected[s]<13)check((list[selected[s]].mask&(1u<<3))==0 || list[selected[s]].mask&((1u<<1)|(1u<<4)),
                "10.9: a front seat holds 어린 or 방원");
        }
        {   // the 안행 holder with 통솔 90 sits in a wedge seat although he also holds 방원 (안행 first)
            unsigned f=0,w=0;sortie::power_roster(list,power,nullptr,13,13,13,coef,selected,16000,7,&f,&w);
            bool wedge_top=false;for(unsigned s:{6u,2u,4u})if(selected[s]==0)wedge_top=true;
            check(wedge_top,"10.9: the strongest 안행 holder goes to a wedge seat first");
        }
        {   // 친애 and trait steps raise a unit: with equal 통솔 the bonded / stepped 방원 is the front pick
            sortie::Officer two[4]={{1,1u<<3,10000,0,80},{2,1u<<4,10000,0,80},{3,1u<<4,10000,0,80},{4,1u<<3,10000,0,80}};
            sortie::Facts pf[4];for(auto &x:pf)x.lead=80;pf[2].self_steps=4;
            unsigned f=0,w=0;
            check(sortie::power_roster(two,pf,nullptr,4,4,4,coef,selected,4500,7,&f,&w) && selected[0]==2,"10.9: a 방원 with defense trait steps takes the front");
            pf[2].self_steps=0;unsigned char likes[16]={};likes[1*4+0]=likes[0*4+1]=1;
            check(sortie::power_roster(two,pf,likes,4,4,4,coef,selected,15000,7,&f,&w),"10.9: a roster with a 친애 pair forms");
        }
        {   // officers who lead more: the table alone decides
            sortie::Officer big[13];for(unsigned i=0;i<13;++i) {big[i]=list[i];if(i<12)big[i].capacity=20000;}
            unsigned f=0,w=0;
            check(sortie::power_roster(big,power,nullptr,13,13,13,coef,selected,49999,7,&f,&w) && f+w==4,"sortie1228: 49,999 with 20,000 an officer = 4 units");
            for(unsigned i=0;i<12;++i)big[i].capacity=3000;
            check(sortie::power_roster(big,power,nullptr,13,13,13,coef,selected,40000,7,&f,&w) && f+w==6,"sortie1228: officers who lead 3,000 = the most units, the roster that leads the most");
            check(sortie::power_roster(big,power,nullptr,13,13,13,coef,selected,15999,7,&f,&w) && f+w==3,"sortie1228: never past the number of the table before");
        }
        {   // too few officers for the number of the table: one unit fewer at a time, the weak ones before that
            unsigned f=0,w=0;
            for(unsigned have=2;have<=5;++have)
                check(sortie::power_roster(list,power,nullptr,13,have,have,coef,selected,60000,7,&f,&w) && f+w==have,"sortie1228: as many units as there are officers");
            check(sortie::power_roster(list,power,nullptr,13,3,12,coef,selected,60000,7,&f,&w) && f+w==6,"sortie1228: weaker officers join before the number goes down");
            check(!sortie::power_roster(list,power,nullptr,13,1,1,coef,selected,60000,7),"sortie1228: one officer is no roster");
        }
        {   // sortie1228-4 (user 2026-12-28 「응원무장 자리를 늘려서 응원 보좌 악주 개성이 거기에 들어가게 해줘」)
            sortie::Officer crew[18];sortie::Facts lead[18];
            for(unsigned i=0;i<12;++i) {crew[i]=list[i];lead[i]=power[i];}
            auto add=[&](unsigned at,unsigned support,unsigned aid,int l) {crew[at]={at+1,(1u<<1)|(1u<<3),support?1000u:10000u,support,l};crew[at].aid=aid;lead[at]={};lead[at].lead=l;};
            add(12,1,sortie::aid_cheer,60);add(13,1,sortie::aid_cheer,55);add(14,1,sortie::aid_music,40);add(15,0,sortie::aid_assist,50);add(16,1,0,75);add(17,0,sortie::aid_assist,45);
            unsigned f=0,w=0;
            auto three=[&](unsigned a,unsigned b,unsigned c) {return selected[3]==a && selected[7]==b && selected[8]==c;};
            check(sortie::power_roster(crew,lead,nullptr,18,12,18,coef,selected,40000,7,&f,&w) && f+w==4 && three(12,15,14),"sortie1228: 응원, 보좌, 악주 one each, 통솔 first");
            check(sortie::power_roster(crew,lead,nullptr,18,12,18,coef,selected,15000,7,&f,&w) && f+w==3 && three(12,15,128),"sortie1228: two support seats with three units");
            check(sortie::power_roster(crew,lead,nullptr,18,12,18,coef,selected,14999,7,&f,&w) && three(12,128,128),"sortie1228: one support seat with two units");
            crew[14].aid=crew[15].aid=crew[17].aid=0;crew[14].support=0;
            check(sortie::power_roster(crew,lead,nullptr,18,12,18,coef,selected,40000,7,&f,&w) && three(12,13,16),"sortie1228: the same trait again after that, 경국 last");
            for(unsigned i=12;i<18;++i) {crew[i].aid=0;crew[i].support=0;}
            check(sortie::power_roster(crew,lead,nullptr,18,12,18,coef,selected,40000,7,&f,&w) && three(128,128,128),"sortie1228: nobody with the traits = no support unit");
            crew[0].aid=sortie::aid_assist;   // the strongest 안행 holder has 보좌: he leads a main unit, not 1,000 soldiers
            check(sortie::power_roster(crew,lead,nullptr,18,12,18,coef,selected,40000,7,&f,&w) && three(128,128,128) &&
                  (selected[6]==0 || selected[2]==0 || selected[4]==0),"sortie1228: a strong man with 보좌 keeps his main seat");
            unsigned cap[sortie::seats]={10000,10000,10000,1000,0,0,10000,1000,1000},out[sortie::seats];
            check(sortie::allocate(cap,40000,out) && out[3]==1000 && out[7]==1000 && out[8]==1000 && out[0]+out[1]+out[2]+out[6]==37000,"sortie1228: 1,000 in every support seat, the rest to the main units");
            check(!sortie::allocate(cap,3000*2+1500*2+2999,out),"sortie1228: no room for the third support unit");
            {   // sortie1228-11 (user 2026-12-28 「1000명 고정하지말고 통솔 80이상 보좌 악주 응원 장수들」)
                sortie::Officer he={1,1u<<3,9000,0,97};he.led=9000;
                check(sortie::seat_capacity(he,97,3)==1000,"sortie1228-11: 통솔 97 without the traits stays at 1,000 in a support seat");
                for(unsigned aid:{sortie::aid_cheer,sortie::aid_music,sortie::aid_assist}) {
                    he.aid=aid;
                    check(sortie::seat_capacity(he,79,3)==1000 && sortie::seat_capacity(he,80,3)==9000 && sortie::seat_capacity(he,97,8)==9000,"sortie1228-11: 통솔 79 = 1,000, 80 = what he can lead, each trait");
                    check(sortie::seat_capacity(he,97,6)==9000 && sortie::seat_capacity(he,50,0)==9000,"sortie1228-11: main seats keep their capacity");
                }
                he.led=1000;check(sortie::seat_capacity(he,97,3)==1000,"sortie1228-11: never under 1,000");he.led=0;check(sortie::seat_capacity(he,97,3)==1000,"sortie1228-11: unknown capacity = 1,000");
                sortie::Officer she={2,1u<<3,1000,1,85};she.aid=sortie::aid_cheer;she.led=8000;
                check(sortie::seat_capacity(she,85,7)==8000 && she.capacity==1000,"sortie1228-11: a woman of 통솔 85 too, and no main seat takes her");
                const unsigned mains[4]={0,1,2,6};
                for(unsigned stock:{10000u,10001u,15000u,20000u,30000u,40000u,41000u,49000u,50000u,65535u}) {
                    unsigned plain[sortie::seats]={10000,10000,10000,1000,0,0,10000,0,0},strong[sortie::seats]={10000,10000,10000,9000,0,0,10000,0,0},a[sortie::seats],b[sortie::seats];
                    const bool one=sortie::allocate(plain,stock,a),two=sortie::allocate(strong,stock,b);
                    check(one==two && one,"sortie1228-11: the same armies can leave as with 1,000");
                    unsigned placed=0,least=~0u;for(unsigned n:b)placed+=n;for(unsigned i:mains)least=(std::min)(least,b[i]);
                    check(placed==(std::min)(stock,49000u) && b[3]>=1000 && b[3]<=9000 && b[3]<=least,"sortie1228-11: every soldier placed once, the support unit is never above a main unit");
                    if(stock>=15000)check(b[3]>1000 && a[3]==1000,"sortie1228-11: more than 1,000 for 통솔 80");
                }
                unsigned few[sortie::seats]={10000,0,0,9000,0,0,10000,0,0};
                check(sortie::allocate(few,5500,out) && out[3]==1000 && !sortie::allocate(few,5499,out),"sortie1228-11: the smallest army is as before");
            }
        }
        check(!sortie::power_roster(list,power,nullptr,13,13,13,coef,selected,4000,7),"10.9: under 4,500 soldiers no power roster (the original plan goes)");
    }
    BIND(0x330B50,sortie_mock_manual);BIND(0x2D9530,sortie_mock_people);BIND(0x2A26B0,sortie_mock_filter);
    BIND(0xD4350,sortie_mock_filter2);BIND(0x232C00,sortie_mock_capacity);BIND(0x231770,sortie_mock_ability);
    BIND(0x233CF0,sortie_mock_owned);BIND(0x43A50,sortie_mock_defaults);BIND(0xD1120,sortie_mock_skills);
    BIND(0x2842E0,sortie_mock_delete);BIND(0x2DB610,sortie_mock_group);BIND(0x9F860,sortie_mock_cancel);
    BIND(0xB6F50,sortie_mock_power);BIND(0x234880,sortie_mock_likes);BIND(0x41E570,sortie_mock_policy_effect);
    original_sortie_dispatch=sortie_mock_dispatch;original_sortie_movement=sortie_mock_speed;original_sortie_search=sortie_mock_search;
    {NativePhase dispatch_phase("sortie_dispatch");SortieNativePath path={};unsigned target=48400;
        unsigned calls=sortie_search_calls;
        check(!sortie_search(&path,nullptr,22050,&target,1,1,2) && sortie_search_calls==calls,
            "native dispatch rejects no-destination sentinel before touching the native search buffer");
        target=22051;
        check(!sortie_search(&path,nullptr,48400,&target,1,1,2) && sortie_search_calls==calls,
            "native dispatch rejects invalid source tile before native search");
        sortie_search(&path,nullptr,22050,&target,1,1,2);
        check(sortie_search_calls==calls+1,"valid native departure path still reaches the original function");
    }
    sortie_city=object(2);putptr(sortie_city,0,pointer(origin,0));put16(sortie_city,0x4E,2);
    sortie_district=object(2);sortie_district[0x14]=20;slot(0xE0D0,2,sortie_district);
    Obj node=object(1);*reinterpret_cast<unsigned *>(node+0x88)=6000;*reinterpret_cast<unsigned *>(node+0x4C)=8;
    *reinterpret_cast<int *>(node+0x84)=1;putptr(node,0x60,goal);put16(goal,0x4E,1);
    GameList sources,outputs;list_init(sources);list_init(outputs);list_add(sources,sortie_city);
    putptr(node,0x78,&sources);memcpy(node+0x98,&outputs,sizeof(outputs));
    for(unsigned f=1;f<=14;++f)slot(0x77428,f,object(f));
    for(unsigned i=0;i<7;++i) {
        Obj p=object(200+i);p[0xE0]=2;p[0xEC]=80;*reinterpret_cast<unsigned *>(p+0x12C)=0x1E;
        *reinterpret_cast<unsigned *>(p+0x1D0)=10000;slot(0x158,200+i,p);sortie_people.push_back(p);
    }
    Obj support=sortie_people[3];support[0xA9]=1;put16(support,0x118,23);put16(support,0x11A,94);put16(support,0x11C,96);
    check(sortie_support(support)==3,"three support traits and native female field decoded");
    support[0xA9]=0;check(sortie_support(support)==0,"male traits do not fill the female support seat");support[0xA9]=1;
    // local174: the cap needs a female 응원/악주 holder with 통솔 below 60 (mock ability = person +0xEC).
    {   // sortie1228-4: the traits of anyone, in the original five slots only
        Obj man=sortie_people[4];check(sortie_aid(support)==(sortie::aid_cheer|sortie::aid_music) && sortie_aid(man)==0,"응원 and 악주 are support traits, 경국 alone is not");
        put16(man,0x118,192);check(sortie_aid(man)==sortie::aid_assist && sortie_support(man)==0,"a man with 보좌 can support and stays a main candidate");
        put16(man,0x118,0);put16(man,0x118+5*2,192);check(sortie_aid(man)==0,"the sixth slot does not count");put16(man,0x118+5*2,0);
        put16(man,0x120,96);check(sortie_aid(man)==sortie::aid_cheer,"a man with 응원 in the fifth slot can support");put16(man,0x120,0);
    }
    support[0xEC]=59;check(sortie_female_capped(support),"female 응원/악주 support seat under 통솔 60 keeps the 1,000-soldier rule");
    support[0xEC]=60;check(!sortie_female_capped(support),"female 응원/악주 with 통솔 60 leaves with a full unit");
    support[0xEC]=59;put16(support,0x118,94);put16(support,0x11C,0);
    check(!sortie_female_capped(support),"female without 응원/악주 is not capped");
    put16(support,0x11C,96);check(sortie_female_capped(support),"응원 in any of the five slots caps her");
    put16(support,0x118,23);support[0xEC]=80;
    {   // local58b / local174: a female ally-area trait holder without 응원/악주 and a male officer keep a full unit.
        Obj other=sortie_people[5];other[0xA9]=1;
        put16(other,0x118,46);other[0xEC]=50;
        check(sortie_area_trait(other) && !sortie_female_capped(other),"female 독려 holder without 응원/악주 keeps a full unit");
        put16(other,0x118,96);other[0xA9]=0;
        check(!sortie_female_capped(other),"male 응원 holder under 통솔 60 keeps a full unit");
        put16(other,0x118,0);other[0xEC]=80;
        put16(other,0x11A,11);check(sortie_area_trait(other),"male 용장 counts as an ally-area trait");put16(other,0x11A,0);
    }
    campaign_reinforcement_tests();
    campaign_departure_tests();
    BIND(0x22E3E0,reinforcement_owner);
    *reinterpret_cast<unsigned *>(sortie_city+0x3C)=4499;
    check(!sortie_departure(node) && sortie_issued==0,"under minimum deployable roster retains native departure");
    *reinterpret_cast<unsigned *>(sortie_city+0x3C)=15000;
    check(!sortie_departure(node) && sortie_issued==0 && dword(sortie_city,0x3C)==15000,
        "less than twenty thousand available waits before forming a siege cohort");
    for(unsigned i=0;i<7;++i)slot(0x7E838,60+i,nullptr);sortie_issued=0;sortie_district[0x14]=20;
    *reinterpret_cast<unsigned *>(sortie_city+0x3C)=46000;
    putptr(node,0x60,sortie_city);
    check(!sortie_departure(node) && sortie_issued==0 && dword(sortie_city,0x3C)==46000 && sortie_district[0x14]==20,
        "friendly relief target cannot trigger the custom offensive cohort or spend resources");
    putptr(node,0x60,goal);
    support[0x161]=1;
    check(sortie_departure(node) && sortie_issued==5,"wounded support excluded while five units mobilize 42k");
    SortieGroup six=sortie_groups[150];check(six.army[3]==nullptr && six.army[6] && six.army[0],"variable roster tracks actual seats");
    check(dword(sortie_city,0x3C)==4000,"cohort retains exactly four thousand city soldiers");
    for(Obj a:six.army)if(a)check(word(a,0x12)!=203,"injured commander never dispatched");
    sortie_mock_cancel(six.group);sortie_groups[150]={};
    for(unsigned i=0;i<7;++i)slot(0x7E838,60+i,nullptr);
    sortie_issued=0;support[0x161]=0;sortie_district[0x14]=1;
    check(!sortie_departure(node) && sortie_issued==0,"fewer than two command points falls through before mutation");
    sortie_district[0x14]=6;
    check(sortie_departure(node) && sortie_issued==6,"six command points are enough for five units and the support");
    SortieGroup affordable=sortie_groups[150];sortie_mock_cancel(affordable.group);sortie_groups[150]={};
    for(unsigned i=0;i<7;++i)slot(0x7E838,60+i,nullptr);sortie_issued=0;
    sortie_district[0x14]=20;money=0;
    for(unsigned f=1;f<=14;++f)put16(table(0x77428,f,20),0x9A,100);
    check(!sortie_departure(node),"aggregate formation costs checked before creating first unit");money=10000;
    sortie_fail_at=3;unsigned cancellations=sortie_cancelled;
    check(!sortie_departure(node) && sortie_issued==2 && sortie_cancelled==cancellations+2,"partial creation cancels native temporary groups");
    check(dword(sortie_city,0x3C)==46000,"partial cancellation returns actual soldiers");
    sortie_fail_at=0;sortie_issued=0;sortie_district[0x14]=20;
    for(unsigned i=0;i<7;++i)slot(0x7E838,60+i,nullptr);
    {   // sortie1228-4: a real departure with three support units (42,000 leave, 12,000 an officer = four main units; the woman and two men with 보좌 / 악주)
        Obj one=sortie_people[5],two=sortie_people[6];one[0xEC]=two[0xEC]=72;put16(one,0x118,192);put16(two,0x118,23);
        const unsigned saved_two=two[0xE0];
        auto lead=[&](unsigned most) {for(Obj p:sortie_people)*reinterpret_cast<unsigned *>(p+0x1D0)=most;};lead(12000);
        auto again=[&](unsigned stock) {if(sortie_groups[150].group)sortie_mock_cancel(sortie_groups[150].group);sortie_groups[150]={};
            for(unsigned i=0;i<9;++i)slot(0x7E838,60+i,nullptr);sortie_issued=0;sortie_district[0x14]=20;*reinterpret_cast<unsigned *>(sortie_city+0x3C)=stock;};
        auto small=[&] {unsigned n=0;for(unsigned i=0;i<9;++i) {Obj a=table(0x7E838,60+i,500);if(valid(a) && word(a,0x16)==1000)++n;}return n;};
        support[0xEC]=79;
        again(46000);check(sortie_departure(node) && sortie_issued==7 && small()==3 && dword(sortie_city,0x3C)==4000,"four main units and three support units leave together, 4,000 stay");
        again(46000);sortie_district[0x14]=5;check(sortie_departure(node) && sortie_issued==5 && small()==1,"short of command points: the added support units stay first");
        again(46000);const int saved_money=money;money=500;for(unsigned f=1;f<=14;++f)put16(table(0x77428,f,20),0x9A,50);
        check(sortie_departure(node) && sortie_issued==5 && small()==1,"short of gold: the added support units stay, the army leaves");
        for(unsigned f=1;f<=14;++f)put16(table(0x77428,f,20),0x9A,100);money=saved_money;
        again(46000);two[0xE0]=3;check(sortie_departure(node) && small()==2,"a support officer of another corps stays, the army leaves");
        two[0xE0]=static_cast<unsigned char>(saved_two);
        {   // sortie1228-11: the woman with 통솔 80 leaves with more than 1,000, the two men of 72 with 1,000
            auto hers=[&] {for(unsigned i=0;i<9;++i) {Obj a=table(0x7E838,60+i,500);if(valid(a) && word(a,0x12)==203)return static_cast<unsigned>(word(a,0x16));}return 0u;};
            support[0xEC]=80;again(46000);
            check(sortie_departure(node) && sortie_issued==7 && small()==2 && hers()>1000 && hers()<=12000 && dword(sortie_city,0x3C)==4000,"통솔 80 support unit leaves with more than 1,000, 4,000 stay");
            const unsigned saved_mask=dword(support,0x118);put16(support,0x118,94);put16(support,0x11C,0);again(46000);
            check(sortie_departure(node) && (hers()==0 || hers()==1000),"경국 alone with 통솔 80 stays at 1,000");
            *reinterpret_cast<unsigned *>(support+0x118)=saved_mask;put16(support,0x11C,96);support[0xEC]=79;
        }
        support[0xEC]=79;one[0xEC]=two[0xEC]=80;put16(one,0x118,0);put16(two,0x118,0);again(46000);lead(6900);   // six main units are needed to lead the 42,000: every seat of the formation is filled below
    }
    check(sortie_departure(node) && sortie_issued==7,"native creation and group registration for seven eligible officers");
    for(Obj p:sortie_people)*reinterpret_cast<unsigned *>(p+0x1D0)=10000;
    SortieGroup g=sortie_groups[150];check(g.commander[3]==203 && word(g.group,0x14)==8 && word(g.group,0x16)==1,"female support role and strategic campaign retained");
    check(sortie_member(g.army[6]),"delegated district is eligible even if its force is player owned");
    {   // local18 delegated_exclude: the same delegated district inside the player force (mock force = army+0x150)
        const unsigned char saved_force=g.army[6][0x150];g.army[6][0x150]=static_cast<unsigned char>(player_force());
        check(player_force() && sortie_member(g.army[6]),"off: a player delegated corps keeps the v15.7.1 sortie rules");
        Obj context=pointer(world(),0x871E8);const unsigned char saved_player=context[0x3A];const auto saved_corps=functions[0x2350F0];
        BIND(0x2350F0,sortie_mock_player_corps);context[0x3A]=1;sortie_mock_player=true;
        mod_features.delegated_exclude=true;
        {   // report-12: no departure of a player delegated corps is formed or changed by the mod
            Obj officer=table(0x158,word(g.army[6],0x12),6000),corps=table(0xE0D0,officer[0xE0],51);
            check(sortie_player_corps(corps) && !sortie_auto_person(officer),"player delegated corps: its officers are no computer officers");
            unsigned order[30]={};order[0]=200;order[2]=20000;order[3]=7;order[13]=5;order[14]=6;order[15]=52;
            const unsigned issued=sortie_issued;sortie_dispatch(order,1);
            check(sortie_issued==issued+1 && sortie_last_command[2]==20000 && sortie_last_command[3]==7,"player delegated corps: the original order leaves as it is");
            for(unsigned n=issued;n<sortie_issued;++n) {slot(0x7E838,60+n,nullptr);slot(0x7F8D8,100+n,nullptr);}
            sortie_issued=issued;*reinterpret_cast<unsigned *>(sortie_city+0x3C)+=20000;
            const auto saved_planner=original_sortie_planners[0];sortie_mock_planned=0;
            original_sortie_planners[0]=&sortie_mock_planner;
            check(sortie_plan(node,nullptr,corps,0)==77 && sortie_mock_planned==1 && sortie_mock_dry==0,"player delegated corps: the original planner runs once, without the mod's dry run");
            sortie_mock_player=false;sortie_mock_planned=0;
            check(sortie_plan(node,nullptr,corps,0)==77 && sortie_mock_dry==1,"computer corps: the planner is still asked in a dry run");
            sortie_mock_player=true;original_sortie_planners[0]=saved_planner;
            context[0x3A]=0;check(!sortie_player_corps(corps),"demo play: every corps is a computer's");context[0x3A]=1;
        }
        check(!sortie_member(g.army[6]) && !campaign_controlled(g.army[6]),"on: the player delegated corps leaves the sortie and campaign rules");
        g.army[6][0x150]=saved_force;sortie_mock_player=false;
        check(sortie_member(g.army[6]),"on: a computer force keeps the rules");
        functions[0x2350F0]=saved_corps;context[0x3A]=saved_player;
        mod_features.delegated_exclude=false;
    }check(sortie_member(g.army[6]),"delegated_exclude off = v15.7.1 (delegated corps eligible again)");
    Obj p=table(0x158,word(g.army[6],0x12),6000);unsigned char saved_d=p[0xE0];p[0xE0]=1;slot(0xE0D0,1,district);district[0x14]=20;
    check(!sortie_member(g.army[6]),"direct player district cannot be controlled");p[0xE0]=saved_d;
    BIND(0x22CAD0,sortie_mock_formation);
    float slowest=sortie_mock_speed(g.army[6],nullptr,0,0,nullptr);
    for(Obj a:g.army)if(a && sortie_mock_speed(a,nullptr,0,0,nullptr)<slowest)slowest=sortie_mock_speed(a,nullptr,0,0,nullptr);
    check(sortie_movement(g.army[0],nullptr,0,0,nullptr)==slowest,"movement reduced to actual cohort minimum without boosting slow units");
    check(sortie_movement(g.army[0],nullptr,1,0,nullptr)==slowest,"preview and actual group movement share the same common speed");
    unsigned command[30]={};command[0]=200;command[2]=3000;command[3]=9;command[4]=11;
    sortie_planner_node=node;unsigned saved_stock=dword(sortie_city,0x3C);
    sortie_dispatch(command,1);check(!sortie::siege(sortie_last_command[3]) && command[3]==9,"siege demotion rebuilds skills on a private command copy");
    command[2]=20000;
    put16(goal,0x4E,52);sortie_dispatch(command,1);
    check(sortie_last_command[3]==9 && sortie_last_command[2]==8000 && command[2]==20000,"final gate retains native siege choice with eight thousand limit and immutable input");
    put16(goal,0x4E,1);sortie_planner_node=nullptr;sortie_people[0][0xE0]=1;sortie_dispatch(command,1);sortie_people[0][0xE0]=2;check(sortie_last_command[3]==9,"direct player district dispatcher is untouched");
    check(sortie_last_command[2]==20000,"direct human command keeps native siege soldiers");
    {   // [combat] tribe_full_sortie (refactor1214-50, user 2026-12-16 「세력이 이민족일때만 적용해 다른 컴퓨터군단에는 적용하면 안돼」)
        using tribe_sortie::order;using tribe_sortie::soldiers;
        check(order(true,7,27) && !order(false,7,27) && !order(true,4,5) && !order(true,5,6) && !order(true,7,5) && !order(true,11,27),
              "tribe sortie: only a tribe officer sent against an army");
        check(soldiers(1500,20000,300000)==20000 && soldiers(4000,12000,300000)==12000 && soldiers(4000,25000,300000)==20000,
              "tribe sortie: what the commander leads, at most 20,000");
        check(soldiers(1500,20000,30000)==10000 && soldiers(1500,20000,20000)==1500 && soldiers(3000,20000,22000)==3000 && soldiers(1000,0,300000)==1000,
              "tribe sortie: the base keeps 20,000 and the original number is never lowered");
        const bool saved_key=mod_features.tribe_full_sortie;const unsigned saved_home=dword(sortie_city,0x3C),saved_leads=dword(sortie_people[0],0x1D0);
        const unsigned saved_issued=sortie_issued;const Obj saved_own=table(0xDF30,2,51),tribe_slot=table(0xDF30,49,51),bandit_slot=table(0xDF30,51,51);
        Obj own=object(1);slot(0xDF30,2,own);   // mock_person_force answers slot 2
        const unsigned saved_base=word(sortie_people[0],0xE2);const auto saved_lookup=functions[0x32E3B0];
        put16(sortie_people[0],0xE2,word(sortie_city,0x4E));BIND(0x32E3B0,sortie_mock_home);   // the officer stands in sortie_city
        unsigned react[30]={};react[0]=200;react[2]=1500;react[3]=14;react[4]=11;react[13]=7;react[14]=27;react[15]=60;
        auto sent=[&](unsigned *c)->unsigned {
            *reinterpret_cast<unsigned *>(sortie_city+0x3C)=300000;sortie_fail_at=1;sortie_issued=0;
            memset(sortie_last_command,0,sizeof(sortie_last_command));sortie_dispatch(c,1);sortie_fail_at=0;return sortie_last_command[2];
        };
        *reinterpret_cast<unsigned *>(sortie_people[0]+0x1D0)=20000;
        slot(0xDF30,49,own);   // the officer's force is 산월 now
        mod_features.tribe_full_sortie=true;
        check(sent(react)==20000 && react[2]==1500 && sortie_last_command[0]==200 && sortie_last_command[3]==14 && sortie_last_command[15]==60,
              "tribe sortie on: 20,000 leave on a private copy, the rest of the order is the original's");
        unsigned castle[30]={};memcpy(castle,react,sizeof(castle));castle[13]=4;castle[14]=5;castle[15]=1;
        check(sent(castle)==1500,"tribe sortie on: a castle attack keeps the original number");
        mod_features.tribe_full_sortie=false;check(sent(react)==1500,"tribe sortie off = the original number");
        mod_features.tribe_full_sortie=true;check(sent(react)==20000,"tribe sortie on again = the same as before");
        slot(0xDF30,49,tribe_slot);slot(0xDF30,51,own);
        sortie_people[0][0xE0]=1;   // an officer the sortie rules do not take (bandits, the player): the order passes as it is
        check(sent(react)==1500,"tribe sortie: a force that is no tribe keeps the original number (bandits, player)");
        sortie_people[0][0xE0]=2;check(sent(react)==1500,"tribe sortie: another computer force keeps the original number");
        slot(0xDF30,51,bandit_slot);slot(0xDF30,2,saved_own);put16(sortie_people[0],0xE2,saved_base);functions[0x32E3B0]=saved_lookup;
        mod_features.tribe_full_sortie=saved_key;*reinterpret_cast<unsigned *>(sortie_city+0x3C)=saved_home;
        *reinterpret_cast<unsigned *>(sortie_people[0]+0x1D0)=saved_leads;sortie_issued=saved_issued;
    }
    {   // sam14 이민족 모드 (compat_ijok.h/.inl, refactor1214-48): nothing of ours changes unless that DLL runs and lets the computer attack
        using namespace compat_ijok;
        check(state_of({false,false,1,1,2,2})==kAbsent && mode_of({false,true,1,1,2,2})==0,"tribe mod absent: no change whatever the rest says");
        check(state_of({true,true,0,0,0,2})==kWaiting && state_of({true,true,7,1,2,2})==kWaiting && mode_of({true,true,7,1,2,2})==0,"tribe mod not decided yet: our ban stands");
        check(mode_of({true,true,1,1,2,0})==2 && mode_of({true,true,1,1,1,2})==1 && mode_of({true,true,1,1,0,2})==0 && mode_of({true,true,1,0,2,2})==0,"tribe mod running: its own answer, not its ini");
        check(mode_of({true,true,3,1,2,2})==0 && state_of({true,true,6,0,0,2})==kRefused,"tribe mod that refused itself: our ban stands");
        check(mode_of({true,false,0,0,0,2})==2 && mode_of({true,false,0,0,0,1})==1 && mode_of({true,false,0,0,0,0})==0,"another build of the tribe mod: its ini");
        check(enough(95000,100000) && !enough(94999,100000) && enough(0xFFFFFFFFu,100000),"tribe castle: what leaves + 5,000 reaches the garrison");
        const auto saved_lookup=functions[0x32E3B0],saved_owner=functions[0x22E3E0],saved_hex=functions[0x22F190],saved_hostile=functions[0x2CC630],saved_friend=functions[0x2AF940];
        const bool saved_ban=mod_features.no_tribe_target;
        BIND(0x32E3B0,ijok_mock_base);BIND(0x22E3E0,ijok_mock_owner);BIND(0x22F190,ijok_mock_hex);BIND(0x2AF940,ijok_mock_friend);BIND(0x2CC630,ijok_mock_hostile);
        Obj saved_force[52]={};for(unsigned f:{2u,3u,46u,47u,48u,49u,50u}) {saved_force[f]=table(0xDF30,f,51);Obj o=object(f);putptr(o,0,pointer(player,0));slot(0xDF30,f,o);}   // the player force object has the id method
        for(unsigned id=1;id<52;++id)ijok_bases[id]=nullptr;
        for(unsigned id=47;id<=51;++id) {   // castles 47..51 of the forces 46..50, far from each other
            Obj b=object(id);put16(b,0x4E,id);b[0x150]=static_cast<unsigned char>(id-1);put16(b,0x2A,20000+(id-47)*1000);*reinterpret_cast<unsigned *>(b+0x3C)=100000;ijok_bases[id]=b;
        }
        Obj own=object(60),gate=object(61);put16(own,0x4E,3);own[0x150]=2;ijok_bases[3]=own;free(gate);
        mod_features.no_tribe_target=true;
        Seen mod{true,true,1,1,2,2};
        const unsigned at=20010;   // ten hexes from castle 47
        check(no_tribe_target_on() && !compat_ijok::open(2,46) && !nearer_castle(2,3,at,200000,101),"without the tribe mod: ban on, no tribe castle, no tribe front");
        seam=&mod;
        check(!no_tribe_target_on(),"with it: the ban is off, the key stays as the player left it");
        check(compat_ijok::open(2,46) && compat_ijok::open(2,50) && !compat_ijok::open(2,3) && !compat_ijok::open(2,51) && !compat_ijok::open(46,47) && !compat_ijok::open(51,46),"only forces 1..45 against the tribes 46..50");
        check(nearer_castle(2,3,at,95000,101)==ijok_bases[47],"a castle within reach whose garrison the soldiers reach is picked");
        check(!nearer_castle(2,3,at,94999,101),"too few soldiers: the ordinary target stands");
        check(!nearer_castle(2,3,at,200000,10) && nearer_castle(2,3,at,200000,11)==ijok_bases[47],"only when nearer than the nearest enemy castle");
        check(!nearer_castle(2,3,48400,200000,101),"no hex, no target");
        table(0xDF30,46,51)[0x194]=3;check(!compat_ijok::open(2,46) && !nearer_castle(2,3,at,200000,101),"a tribe that depends on a force is left alone");table(0xDF30,46,51)[0x194]=0;
        ijok_friendship=5;ijok_friend_asks=0;
        check(compat_ijok::open(2,46) && ijok_friend_asks==0,"its mode 2 attacks close friends too");
        mod.ai=1;check(!compat_ijok::open(2,46) && ijok_friend_asks==1,"its mode 1 leaves a close friend out");
        ijok_friendship=4;check(compat_ijok::open(2,46),"its mode 1: less than close is open");mod.ai=2;
        ijok_hostility=0;check(!nearer_castle(2,3,at,200000,101),"a truce holds");ijok_hostility=1;
        {   // the player's own force never follows this
            const Obj saved_player=player;player=table(0xDF30,2,51);const bool mine=player_force()==2;
            check(mine && !compat_ijok::open(2,46) && !nearer_castle(2,3,at,200000,101),"the player's force is never sent");player=saved_player;
        }
        ijok_bases[47][0x150]=3;check(!nearer_castle(2,3,at,200000,101),"a castle that a force took is an ordinary one again");ijok_bases[47][0x150]=46;
        {   // front: region 480 of city 3 borders region 481 on tribe land
            Obj a=object(480),b=object(481),t=object(1),sa=table(0x6CAF0,480,500),sb=table(0x6CAF0,481,500),st=table(0xE270,48390,48399);
            a[0x35]=3;a[0x66]=1;put16(a,0x56,481);put16(b,0x3A,48390);t[0x14]=46;slot(0x6CAF0,480,a);slot(0x6CAF0,481,b);slot(0xE270,48390,t);
            check(trade_hire::front_city(3,2),"front: a city next to tribe land while the tribe mod runs");
            seam=nullptr;check(!trade_hire::front_city(3,2),"front: the same city is no front without it");
            t[0x14]=3;check(trade_hire::front_city(3,2),"front: an ordinary enemy border is one either way");
            slot(0x6CAF0,480,sa);slot(0x6CAF0,481,sb);slot(0xE270,48390,st);free(a);free(b);free(t);
        }
        mod_features.no_tribe_target=false;seam=nullptr;check(!no_tribe_target_on(),"the player's own switch off stays off without the tribe mod");
        {   // refactor1214-52: whoever took the condition callback first, the daily tick of the computer forces runs and nobody's function is lost
            Obj memory=static_cast<Obj>(VirtualAlloc(nullptr,0x2790000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));check(memory!=nullptr,"slot memory");
            void **cell=reinterpret_cast<void **>(memory+GA(GA_1B98D10));putptr(memory,0x2780F60,world());
            const Obj saved_image=image;const auto saved_original=functions[0xC36A0],saved_board=functions[0x1137FF0];
            const auto saved_features=mod_features;const auto saved_enabled=enabled;const int saved_day=fixture_day;
            image=memory;BIND(0xC36A0,ijok_slot_original);BIND(0x1137FF0,ijok_slot_blackboard);
            enabled=1;mod_features.saturated_departures=true;mod_features.ai_max_aggression=false;
            Obj tree=object(62);int args[3]={5,0,0};
            auto start=[&](void *first,const void *peer) {
                bt_condition_state=0;bt_condition_next=nullptr;*cell=first;seam_code=peer;ijok_slot_calls[0]=ijok_slot_calls[1]=ijok_slot_calls[2]=ijok_slot_ticks=0;ijok_slot_args=false;
                ++fixture_day;ensure_bt_condition();ensure_bt_condition();
                return reinterpret_cast<BtCondition>(*cell)(0x4C,1,tree,reinterpret_cast<Obj>(0x77),args,3);   // as the game calls it
            };
            void *const original=image+GA(GA_C36A0),*const ours=reinterpret_cast<void *>(&bt_condition);
            void *const peer=reinterpret_cast<void *>(&ijok_slot_peer),*const stranger=reinterpret_cast<void *>(&ijok_slot_stranger);
            *cell=original;bt_condition_state=0;seam_code=nullptr;ensure_bt_condition();
            check(*cell==ours && bt_condition_state==1 && !bt_condition_next,"callback slot: the original is replaced as before");
            check(bt_condition(0x4C,1,nullptr,reinterpret_cast<Obj>(0x77),args,3)==0x10 && ijok_slot_calls[0]==1 && ijok_slot_args,"callback slot: without the tribe mod the original answers");
            check(start(peer,peer)==0x11 && *cell==ours && bt_condition_state==1 && bt_condition_next==&ijok_slot_peer,"callback slot: the tribe mod was first, ours goes in front of its function");
            check(ijok_slot_calls[1]==1 && !ijok_slot_calls[0] && ijok_slot_args && ijok_slot_ticks==1,"callback slot: the daily tick runs, the tribe mod's function gets the same arguments once");
            check(start(stranger,peer)==0x12 && *cell==stranger && bt_condition_state==2 && !bt_condition_next && !ijok_slot_ticks,"callback slot: a stranger's function is left alone");
            check(start(peer,nullptr)==0x11 && *cell==peer && bt_condition_state==2 && !bt_condition_next,"callback slot: the same function without the tribe mod is a stranger's");
            *cell=nullptr;bt_condition_state=0;ensure_bt_condition();check(!*cell && !bt_condition_state,"callback slot: empty, asked again later");
            bt_condition_state=0;bt_condition_next=nullptr;seam_code=nullptr;image=saved_image;functions[0xC36A0]=saved_original;functions[0x1137FF0]=saved_board;
            mod_features=saved_features;enabled=saved_enabled;fixture_day=saved_day;free(tree);VirtualFree(memory,0,MEM_RELEASE);
        }
        mod_features.no_tribe_target=saved_ban;
        for(unsigned f:{2u,3u,46u,47u,48u,49u,50u})slot(0xDF30,f,saved_force[f]);
        functions[0x32E3B0]=saved_lookup;functions[0x22E3E0]=saved_owner;functions[0x22F190]=saved_hex;functions[0x2CC630]=saved_hostile;functions[0x2AF940]=saved_friend;
    }
    {   // sortie_plan dry run (2026-10-21): native dispatches are counted and refused, nothing is issued.
        unsigned probe_command[30]={};probe_command[0]=200;probe_command[2]=12000;probe_command[3]=1;
        memset(sortie_last_command,0,sizeof(sortie_last_command));
        SortieProbe probe={};sortie_probe=&probe;
        Obj first=sortie_dispatch(probe_command,1),second=sortie_dispatch(probe_command,1);
        sortie_people[0][0xE0]=1;sortie_dispatch(probe_command,1);sortie_people[0][0xE0]=2;sortie_probe=nullptr;
        check(!first && !second && probe.calls==3 && probe.soldiers==36000 && probe.foreign && sortie_last_command[2]==0,
            "planner dry run records native dispatches (and a player-corps officer) without issuing any army");
    }
    {   // local226: one native command of 20,000+ soldiers is taken over; two of 10,000 are not
        unsigned c10[30]={};c10[0]=200;c10[2]=10000;c10[3]=1;
        SortieProbe two={};sortie_probe=&two;sortie_dispatch(c10,1);sortie_dispatch(c10,1);sortie_probe=nullptr;
        check(two.soldiers==20000 && two.largest==10000 && !sortie_big_single(two),"big army takeover: two 10,000 armies do not count");
        unsigned c20[30]={};c20[0]=200;c20[2]=20000;c20[3]=1;
        SortieProbe one={};sortie_probe=&one;sortie_dispatch(c20,1);sortie_probe=nullptr;
        check(one.largest==20000 && one.largest_city==campaign_goal(word(sortie_people[0],0xE2)) && sortie_big_single(one)==(one.largest_city!=nullptr),
              "big army takeover: one 20,000 army counts, from its officer's city");
        SortieProbe mixed={};sortie_probe=&mixed;sortie_dispatch(c20,1);sortie_people[0][0xE0]=1;sortie_dispatch(c10,1);sortie_people[0][0xE0]=2;sortie_probe=nullptr;
        check(!sortie_big_single(mixed),"big army takeover: a plan with a player-corps officer is left to the original");
    }
    {   // local226 ctac::strong_set: the strong tactic plus up to two trade tactics (137 아수라진, 138 안식사법, 139 구갑대열)
        unsigned out[3];
        const unsigned a[]={50,6,139,137};ctac::strong_set(50,a,4,out);
        check(out[0]==50 && out[1]==137 && out[2]==139,"strong set: strong tactic, then the trade tactics in 137..139 order");
        const unsigned b[]={50,6,12};ctac::strong_set(50,b,3,out);
        check(out[0]==50 && out[1]==0 && out[2]==0,"strong set: no trade tactic - the strong one alone");
        const unsigned c[]={137,138,139};ctac::strong_set(138,c,3,out);
        check(out[0]==138 && out[1]==137 && out[2]==139,"strong set: a trade tactic as the strong one is not repeated");
        const unsigned d[]={137,138,139,50};ctac::strong_set(50,d,4,out);
        check(out[0]==50 && out[1]==137 && out[2]==138,"strong set: at most two trade tactics");
    }
    sortie_auto_departure_scope=1;command[14]=6;sortie_dispatch(command,1);
    check(sortie_last_command[2]==8000 && sortie_last_command[3]==9,"ordinary automatic command scope also caps gate siege soldiers");
    sortie_auto_departure_scope=0;
    *reinterpret_cast<unsigned *>(sortie_city+0x3C)=30000;
    unsigned enemy_stock=dword(goal,0x3C);*reinterpret_cast<unsigned *>(goal+0x3C)=9999;
    command[13]=4;command[14]=5;command[15]=1;sortie_planner_node=node;
    sortie_dispatch(command,1);
    check(!sortie::siege(sortie_last_command[3]),"a weak ordinary castle cannot bypass field-formation priority");
    *reinterpret_cast<unsigned *>(sortie_city+0x3C)=30000;
    unsigned field_mask=dword(sortie_people[0],0x12C);*reinterpret_cast<unsigned *>(sortie_people[0]+0x12C)=1u<<9;
    sortie_dispatch(command,1);
    check(sortie_last_command[3]==9 && sortie_last_command[2]==8000,"siege-only commander against a weak castle still obeys eight thousand cap");
    *reinterpret_cast<unsigned *>(sortie_people[0]+0x12C)=field_mask;*reinterpret_cast<unsigned *>(goal+0x3C)=enemy_stock;sortie_planner_node=nullptr;
    *reinterpret_cast<unsigned *>(sortie_city+0x3C)=saved_stock;
    unsigned intercept_before=sortie_issued,intercept_stock=dword(sortie_city,0x3C);unsigned char intercept_points=sortie_district[0x14];
    command[3]=7;command[2]=8000;command[13]=7;command[14]=27;command[15]=1;
    sortie_dispatch(command,1);
    check(sortie_last_command[3]==7 && sortie_last_command[2]==8000 && sortie_last_command[13]==7 && sortie_last_command[14]==27 && command[3]==7,
        "automatic native interception retains formation seven and its ordinary troop count");
    *reinterpret_cast<unsigned *>(sortie_people[0]+0x12C)=1u<<7;unsigned no_field_issued=sortie_issued;
    check(valid(sortie_dispatch(command,1)) && sortie_issued==no_field_issued+1,"formation-seven-only officer is no longer barred from a native interceptor departure");
    *reinterpret_cast<unsigned *>(sortie_people[0]+0x12C)=field_mask;
    sortie_people[0][0xE0]=1;sortie_dispatch(command,1);sortie_people[0][0xE0]=2;
    check(sortie_last_command[3]==7,"player direct formation-seven orders retain native behavior");
    for(unsigned n=intercept_before;n<sortie_issued;++n) {slot(0x7E838,60+n,nullptr);slot(0x7F8D8,100+n,nullptr);}
    sortie_issued=intercept_before;*reinterpret_cast<unsigned *>(sortie_city+0x3C)=intercept_stock;sortie_district[0x14]=intercept_points;
    for(unsigned i=67;i<80;++i)slot(0x7E838,i,nullptr);
    // Native order generator, geometry and cadence; fail one path after other
    // seats have been planned to verify all-or-nothing order restoration.
    BIND(0x2ACB80,sortie_hex_distance);BIND(0x26E260,sortie_mock_path);
    Obj corridor_area=object(10);put16(corridor_area,0x3A,22050);slot(0x6CAF0,10,corridor_area);
    for(unsigned y=96;y<=125;++y)for(unsigned x=44;x<=58;++x) {
        Obj t=object(y*220+x);t[0x14]=2;put16(t,0x12,10);tile_areas[t]=corridor_area;slot(0xE270,y*220+x,t);
    }
    g.center=22050;g.facing=0;
    *reinterpret_cast<float *>(g.army[6]+0x180)=1.25f;
    check(sortie_movement(g.army[0],nullptr,0,0,nullptr)==1.25f,"actual movement adapts to a newly slower member rather than a fixed tile budget");
    for(unsigned i=0;i<7;++i)if(g.army[i])put16(g.army[i],0x2A,sortie::slot_hex(g.center,i,g.facing));
    check(sortie_place(g,sortie::neighbor(g.center,0),0),"one common center generates distinct front rear and support destinations");
    unsigned old_target=word(g.army[0],0x3A);path_available=false;
    check(!sortie_place(g,sortie::neighbor(g.center,2),2) && word(g.army[0],0x3A)==old_target,"failed member route restores every native order");path_available=true;
    sortie_district[0x14]=0;
    check(sortie_valid_group(g),"running out of city command points does not dissolve an existing army");
    unsigned char saved_formation=g.army[0][0x1B];g.army[0][0x1B]=7;
    check(sortie_valid_group(g),"formation seven remains eligible in a running siege cohort");g.army[0][0x1B]=saved_formation;
    g.army[0][0x37]=13;check(sortie_valid_group(g),"native idle after waypoint arrival does not dissolve the formation");g.army[0][0x37]=1;
    p[0x161]=1;check(sortie_valid_group(g),"already deployed injured commander is not removed from a cohort");p[0x161]=0;
    sortie_district[0x14]=20;
    BIND(0x22F190,sortie_mock_goal_hex);fixture_day=100;
    // An outward march uses one full native destination; only the final
    // adjacent base activates the per-hex formation behavior tested below.
    Obj castle_area=object(11);put16(castle_area,0x3A,25350);castle_area[0x34]=1;
    put16(castle_area,0x56,10);castle_area[0x66]=1;slot(0x6CAF0,11,castle_area);
    put16(corridor_area,0x56,11);corridor_area[0x66]=1;
    Obj castle_tile=table(0xE270,25350,48399);put16(castle_tile,0x12,11);
    put16(corridor_area,0x3A,22054);
    for(Obj actor:g.army)if(actor)put16(actor,0x2A,22050);
    g.rallied=false;g.day=-1;g.last_motion=100;g.motion_hex=22050;g.route_count=0;sortie_commit(150,g);
    check(campaign_group_marching(g.army[6]),"departure cannot build before reaching a castle-adjacent base");
    check(sortie_step(g.army[6]) && word(g.army[6],0x3A)==22054 &&
        sortie_groups[150].route_count==0 && distance(word(g.army[6],0x2A),word(g.army[6],0x3A))>1,
        "outward cohort moves to the full adjacent-base destination without a first-hex barrier");
    put16(g.army[6],0x2A,22054);
    check(!sortie_rally_arrived(sortie_groups[150]),"leader arrival alone cannot authorize construction while escorts are far behind");
    for(unsigned i=0;i<7;++i)if(g.army[i])put16(g.army[i],0x2A,sortie::slot_hex(22054,i,0));
    check(sortie_rally_arrived(sortie_groups[150]) && !campaign_group_marching(g.army[6]),
        "whole cohort at an owned castle-adjacent base can start its shared construction phase");
    put16(corridor_area,0x3A,22050);put16(castle_tile,0x12,10);slot(0x6CAF0,11,nullptr);
    corridor_area[0x66]=0;
    g.rallied=true;g.center=22050;
    Progress *march_lead=observe_capture(g.army[6]);march_lead->region_target=48400;
    // No building opportunity in this fixture area; region candidates empty.
    region_tiles.clear();put16(area,0x3A,100);table(0xE270,100,48399)[0x14]=3;
    cap_reached=true;legal_facilities=0;
    for(unsigned i=0;i<7;++i)if(g.army[i])put16(g.army[i],0x2A,sortie::slot_hex(g.center,i,g.facing));
    g.facing=sortie_facing(g.center,sortie_mock_goal_hex(goal));
    for(unsigned i=0;i<7;++i)if(g.army[i])put16(g.army[i],0x2A,sortie::slot_hex(g.center,i,g.facing));
    g.steps=0;g.route_count=0;g.day=-1;g.last_motion=100;g.motion_hex=g.center;g.demolisher=0;
    sortie_commit(150,g);
    check(sortie_step(g.army[6]),"cohort native AI callback creates a waypoint chain");g=sortie_groups[150];
    check(g.route_count==2 && g.steps==1,"shared native march takes one adjacent hex and tracks every role seat");
    check(sortie_hex_distance(g.route[0],g.route[1])==1,"common path begins with exactly one native adjacent hex");
    SortieGroup original_march=g;
    unsigned blocked_hex=sortie::slot_hex(g.center,0,g.facing);Obj blocked_tile=table(0xE270,blocked_hex,48399);
    sortie_blocked_target=blocked_hex;SortieGroup narrow=g;narrow.center=narrow.route[0];narrow.route_count=0;
    check(sortie_advance(narrow,narrow.destination) && narrow.steps>g.steps,
        "unavailable rear ring tile uses a forward column instead of freezing the whole formation");
    sortie_blocked_target=48400;(void)blocked_tile;
    // All seven units may depart from the castle tile together, without
    // first occupying seven exact ring offsets. Turning also travels forward.
    for(Obj a:g.army)if(a)put16(a,0x2A,22050);
    g.center=22050;g.route_count=0;g.day=-1;g.facing=(g.facing+3)%6;g.steps=0;
    sortie_commit(150,g);
    check(sortie_step(g.army[6]) && sortie_groups[150].steps==1 && sortie_groups[150].center!=22050,
        "unassembled seven-unit castle departure moves forward while changing facing");
    g=original_march;sortie_commit(150,g);
    for(unsigned i=0;i<7;++i)if(g.army[i])put16(g.army[i],0x2A,sortie::slot_hex(g.route[0],i,g.facing));
    // Arrival tolerance is one native turn, not exact waypoint equality.
    for(unsigned i=0;i<7;++i)if(g.army[i])put16(g.army[i],0x2A,sortie::slot_hex(g.center,i,g.facing));
    unsigned tail=sortie::slot_hex(g.center,3,g.facing);
    for(unsigned k=0;k<3;++k)tail=sortie::neighbor(tail,(g.facing+3)%6);
    put16(g.army[3],0x2A,tail);
    check(!sortie_settled(g),"shared next hex waits for its assigned rear seat to arrive");
    for(unsigned k=0;k<18;++k)tail=sortie::neighbor(tail,(g.facing+3)%6);
    put16(g.army[3],0x2A,tail);
    check(!sortie_settled(g),"a rear more than one native turn behind prevents unbounded formation separation");
    for(unsigned i=0;i<7;++i)if(g.army[i])put16(g.army[i],0x2A,sortie::slot_hex(g.route[0],i,g.facing));
    check(sortie_route_orders(g),"original spaced order is restored after departure and lag experiments");

    for(unsigned slot=0;slot<7;++slot)if(g.army[slot]) {
        unsigned previous=word(g.army[slot],0x2A);
        for(unsigned k=0;k+1<g.route_count;++k) {
            unsigned relay=word(g.army[slot],0x3A);
            check(relay==sortie::slot_hex(g.route[k+1],slot,g.facing) && sortie_hex_distance(previous,relay)<=1,
                "each role receives the next shared center or holds its current seat");
            previous=relay;
        }
    }
    unsigned queued=g.steps;
    unsigned between=sortie::neighbor(sortie::slot_hex(g.route[1],0,g.facing),g.facing);
    put16(g.army[0],0x2A,between);
    check(sortie_route_issue(g,0) && word(g.army[0],0x3A)==g.march_target[0],
        "army between spaced samples continues to the next sample instead of marching back to the previous one");
    put16(g.army[0],0x2A,sortie::slot_hex(g.route[0],0,g.facing));put16(g.army[0],0x48,word(g.army[0],0x2A));
    check(sortie_route_orders(g) && word(g.army[0],0x48)!=word(g.army[0],0x2A),
        "identical march order with a stale self next-hop regenerates a real native first step");
    check(sortie_step(g.army[0]) && sortie_groups[150].steps==queued && word(g.army[0],0x3A)==g.march_target[0],
        "another callback preserves the full five relay order without queuing an extra chunk");
    put16(g.army[6],0x2A,sortie::slot_hex(g.route[1],6,g.facing));
    check(sortie_movement(g.army[6],nullptr,0,0,nullptr)>0.0f,
        "one earlier waypoint arrival never stops the entire formation");
    for(unsigned slot=0;slot<7;++slot)if(g.army[slot])put16(g.army[slot],0x2A,sortie::slot_hex(g.route[1],slot,g.facing));
    check(sortie_movement(g.army[0],nullptr,0,0,nullptr)==1.25f,
        "movement resumes at the actual minimum once every member reaches that relay");
    for(unsigned slot=0;slot<7;++slot)if(g.army[slot])put16(g.army[slot],0x2A,sortie::slot_hex(g.center,slot,g.facing));
    unsigned endpoint=g.center;
    check(sortie_step(g.army[6]) && sortie_groups[150].steps>queued && sortie_groups[150].route[0]==endpoint,
        "native arrival can queue the next relay chain on the same day with no artificial daily or turn tile cap");
    g=sortie_groups[150];
    // Complete this chunk for the shared construction check.
    for(unsigned slot=0;slot<7;++slot)if(g.army[slot])put16(g.army[slot],0x2A,sortie::slot_hex(g.center,slot,g.facing));
    g.route_count=0;fixture_day=110;
    // An unfinished fortress is a shared mission, including the cached worker callback.
    g.working=true;g.builder=4;g.day=-1;g.site=static_cast<unsigned short>(sortie::slot_hex(g.center,4,g.facing));g.last_motion=110;
    Progress *worker=observe_capture(g.army[4]);worker->facility=4;worker->construction_hex=g.site;
    Obj work_tile=table(0xE270,g.site,48399);put16(work_tile,0x1A,1);
    building[0x12]=4;building[0x13]=2;put16(building,0x14,500);
    sortie_commit(150,g);unsigned before_center=g.center;
    check(sortie_step(g.army[6]) && sortie_groups[150].working && sortie_groups[150].center==before_center,
        "whole army waits around its sole unfinished builder");
    check(sortie_step(g.army[4]) && g.army[4][0x37]==8,"same day worker callback cannot overwrite construction with marching");
    put16(work_tile,0x1A,0);worker->facility=0;g.working=false;g.builder=7;g.active=false;sortie_commit(150,g);
    g.active=true;g.army[4][0x46]=0;g.army[4][0x37]=1;
    for(unsigned i=0;i<7;++i)if(g.army[i])put16(g.army[i],0x2A,sortie::slot_hex(g.center,i,g.facing));
    unsigned regional=sortie::neighbor(g.center,3);Obj regional_tile=table(0xE270,regional,48399);
    Obj regional_area=object(15);put16(regional_area,0x3A,regional);regional_tile[0x14]=3;
    tile_areas[regional_tile]=regional_area;region_tiles={regional_tile};
    slot(0x6CAF0,15,regional_area);put16(regional_tile,0x12,15);
    put16(corridor_area,0x56,15);corridor_area[0x66]=1;
    put16(regional_area,0x56,10);regional_area[0x66]=1;
    Obj onward_castle=object(16);put16(onward_castle,0x3A,25350);onward_castle[0x34]=1;
    slot(0x6CAF0,16,onward_castle);put16(castle_tile,0x12,16);
    put16(regional_area,0x58,16);regional_area[0x66]=3;
    Progress *campaign=observe_capture(g.army[6]);campaign->region_target=48400;
    g.day=-1;sortie_commit(150,g);fixture_day=111;
    check(sortie_step(g.army[6]) && sortie_groups[150].destination==regional &&
        (dword(g.army[6],0x1F0)&2),"native-path capture target retains its occupation flag without a region-chain plan");
    put16(castle_tile,0x12,10);slot(0x6CAF0,16,nullptr);
    g=sortie_groups[150];region_tiles.clear();tile_areas.erase(regional_tile);regional_tile[0x14]=2;put16(regional_tile,0x12,10);
    Obj previous_army=current_army;current_army=g.army[6];unsigned retreats=original_nodes;
    BIND(0x1137FF0,mock_blackboard);BIND(0xB28D20,mock_variable);
    auto retreat_result=retreat_node(node,node,current_army);
    check(retreat_result==1 && original_nodes==retreats,
        "healthy field army bypasses native retreat and retains active field work");
    current_army=previous_army;
    g.active=false;sortie_commit(150,g);
    // After a restart, reconstruct the large field formation from native group members.
    sortie_groups[150]={};SortieGroup recovered;unsigned recovered_id=0;
    check(sortie_snapshot(g.army[6],recovered,recovered_id,true) && recovered_id==150,
        "large saved field group can recover without external sidecar state");
    recovered.active=false;sortie_commit(150,recovered);
    SortieGroup priority_group=recovered;priority_group.active=true;sortie_commit(150,priority_group);
    Obj priority_army=priority_group.army[0];unsigned previous_soldiers=word(priority_army,0x16);
    put16(priority_army,0x16,2000);Progress *individual=observe_capture(priority_army);
    individual->motion_day=fixture_day-39;Obj previous_current=current_army;current_army=priority_army;
    unsigned cohort_original=original_nodes;
    retreat_node(node,node,priority_army);
    check(!individual->forced_return && original_nodes==cohort_original+1,
        "a two-thousand rear seat follows the native <=3,000 retreat decision (2026-10-21)");
    individual->motion_day=fixture_day-40;
    individual->credit=false;individual->build_chain=false;individual->facility=0;individual->morale_recovering=false;
    check(apply_priority(priority_army,node,node) && individual->forced_return && priority_army[0x37]==11 && !sortie_groups[150].active,
        "individual four turn noncombat stationary retreat overrides and releases a large cohort");
    put16(priority_army,0x16,previous_soldiers);individual->forced_return=false;individual->returning=false;individual->motion_day=fixture_day;
    current_army=previous_current;
    // A stalled cohort retains native group membership and formation targets.
    auto policy_states=std::vector<Progress>(progress,progress+501);
    SortieGroup stalled=priority_group;stalled.active=true;stalled.rallied=true;stalled.force_march=false;stalled.day=-1;stalled.route_count=0;
    put16(stalled.group,0x14,10);put16(stalled.group,0x16,stalled.city);
    for(Obj member:stalled.army)if(member) {Progress *state=observe_capture(member);state->forced_return=false;state->returning=false;
        state->combat_city=0;state->combat_target=0;state->forced_siege_city=0;state->facility=0;state->credit=false;state->build_chain=false;
        state->morale_recovering=false;state->motion_day=fixture_day-29;}
    sortie_commit(150,stalled);
    check(!campaign_forced_siege_priority(stalled.army[6],progress[army_id(stalled.army[6])]),"cohesive group does not force march at twenty-nine days");
    for(Obj member:stalled.army)if(member)progress[army_id(member)].motion_day=fixture_day-30;
    check(campaign_forced_siege_priority(stalled.army[6],progress[army_id(stalled.army[6])]) && sortie_groups[150].active && sortie_groups[150].force_march &&
        sortie_groups[150].destination==sortie_mock_goal_hex(goal),"thirty days restores the shared final castle destination without dissolving the cohort");
    for(Obj member:stalled.army)if(member)check(campaign_castle_locked(member) && progress[army_id(member)].forced_siege_reason==3 && word(member,0x58)==150,
        "thirty-day movement lock preserves every native cohort member and its assigned formation");
    std::copy(policy_states.begin(),policy_states.end(),progress);priority_group.active=false;sortie_commit(150,priority_group);
    // Retain one ordinary attacker and release every previously deployed support candidate.
    Obj lead=g.army[6];for(unsigned i=60;i<=65;++i)slot(0x7E838,i,nullptr);
    BIND(0x22BFE0,sortie_mock_origin);BIND(0x243630,sortie_mock_join);
    *reinterpret_cast<unsigned *>(sortie_city+0x3C)=7000;sortie_district[0x14]=20;
    unsigned before_support=sortie_issued;
    unsigned char lead_formation=lead[0x1B];lead[0x1B]=7;
    sortie_support_attach(node,g.group);
    check(sortie_issued==before_support+1,"formation seven can trigger an ordinary female support departure");lead[0x1B]=lead_formation;
    sortie_support_attach(node,g.group);
    check(sortie_issued==before_support+1 && sortie_last_command[2]==1000 && dword(sortie_city,0x3C)==6000,
        "small native attack gets one thousand support soldiers without consuming its garrison reserve");
    Obj escort=table(0x7E838,60+before_support,500);
    check(escort && belongs_to_troops(escort,g.group) && sortie_escort_member(escort),"new support joins the actual native attack group");
    check(sortie_support_step(escort) && word(escort,0x3A)<48400 && sortie_hex_distance(word(escort,0x3A),word(lead,0x2A))<=3,
        "small army support follows consecutive relay points toward its strongest attacker's rear tile");
    put16(escort,0x16,499);check(!sortie_escort_member(escort),"heavily depleted support can use the original retreat policy");put16(escort,0x16,1000);
    sortie_escorts[army_id(escort)]={};check(sortie_escort_member(escort),"saved one thousand support escort also reconstructs from its native group");
    {   // sortie1228-4: a man in a support seat is known by 보좌, 응원 or 악주; a plain man of 1,000 is not
        Obj who=table(0x158,word(escort,0x12),6000);const unsigned char woman=who[0xA9];unsigned short had[5];
        for(unsigned i=0;i<5;++i) {had[i]=word(who,0x118+i*2);put16(who,0x118+i*2,0);}
        who[0xA9]=0;sortie_escorts[army_id(escort)]={};check(!sortie_escort_member(escort),"a man of 1,000 without the traits is no support unit");
        put16(who,0x118,192);sortie_escorts[army_id(escort)]={};check(sortie_escort_member(escort),"a man with 보좌 in a siege group is a support unit");
        who[0xA9]=woman;for(unsigned i=0;i<5;++i)put16(who,0x118+i*2,had[i]);sortie_escorts[army_id(escort)]={};
    }
    unsigned after_support=sortie_issued;sortie_support_attach(node,g.group);
    check(sortie_issued==after_support,"existing support is not dispatched twice");
    lead[0x1B]=7;
    check(sortie_escort_member(escort) && sortie_support_step(escort),"cached support continues when its target uses formation seven");
    sortie_escorts[army_id(escort)]={};
    check(sortie_escort_member(escort),"support recovery accepts a formation-seven target in a saved native group");lead[0x1B]=lead_formation;
    for(unsigned i=60;i<85;++i)slot(0x7E838,i,nullptr);
    sortie_issued=0;sortie_district[0x14]=20;*reinterpret_cast<unsigned *>(sortie_city+0x3C)=46000;
    for(Obj person:sortie_people)*reinterpret_cast<unsigned *>(person+0x12C)|=(1u<<9);
    put16(goal,0x4E,52);
    check(sortie_departure(node),"forty thousand gate army can still form around native siege rear units");
    unsigned gate_command[30];Obj field_person=sortie_people[0];
    *reinterpret_cast<unsigned *>(field_person+0x12C)&=~(1u<<9);
    // report-12: the seat's own formation stands; the original's fastest formation (추행 7) no longer replaces it at a gate
    sortie_mock_gate_override=7;sortie_command(node,goal,field_person,3,3000,gate_command);
    check(gate_command[3]==3,"gate rear without an engine leaves in 안행, not in the original's 추행");
    sortie_command(node,goal,field_person,8,3000,gate_command);
    check(gate_command[3]==8,"gate rear with an engine keeps the engine");
    {
        sortie::Officer o={1,(1u<<7)|(1u<<3)|(1u<<9),8000,0,80,true};
        check(sortie::formation(o,2)==9 && sortie::formation(o,6)==9,"gate middle and rear: the engine comes before 안행 and 추행");
        o.mask=(1u<<7)|(1u<<3);check(sortie::formation(o,2)==3,"gate middle and rear: 안행 comes before 추행");
        o.mask=1u<<7;check(sortie::formation(o,2)==7,"an officer with 추행 alone still leaves");
    }
    sortie_mock_gate_override=~0u;
    *reinterpret_cast<unsigned *>(field_person+0x12C)|=(1u<<9);
    SortieGroup gate_group=sortie_groups[150];unsigned engines=0;
    for(unsigned i=0;i<7;++i)if(gate_group.army[i] && sortie::siege(gate_group.army[i][0x1B])) {
        ++engines;check(word(gate_group.army[i],0x16)<=8000,"every gate siege unit is capped at eight thousand");
    }
    check(engines>0 && sortie_valid_group(gate_group),"gate priority is preserved while native group remains valid");
    sortie_assault(gate_group.army[0],52,true);
    check(gate_group.army[0][0x37]==5 && gate_group.army[0][0x38]==6 && word(gate_group.army[0],0x3A)==1,
        "gate engagement uses its distinct native attack action, target kind and the gate number - 51 (local354)");
    sortie_groups[150]={};memset(sortie_escorts,0,sizeof(sortie_escorts));put16(goal,0x4E,1);
    BIND(0x22BFE0,mock_origin);BIND(0x22E3E0,mock_goal_force);BIND(0x22F190,mock_goal_hex);fixture_day=120;legal_facilities=~0u;
    for(unsigned i=60;i<85;++i)slot(0x7E838,i,nullptr);
    for(unsigned i=100;i<125;++i)slot(0x7F8D8,i,nullptr);slot(0x7F8D8,150,nullptr);
    list_free(sources);list_free(outputs);
    BIND(0x2ACB80,mock_distance);BIND(0x26E260,mock_finalize);BIND(0x22CAD0,mock_active_formation);
    // 사용자 결정 2026-10-30: 통합패치·발탁장수 공존을 위해 첫머리 훅을 호출 자리로 이동
    auto dos=reinterpret_cast<IMAGE_DOS_HEADER *>(image);dos->e_lfanew=0x80;
    auto pe=reinterpret_cast<IMAGE_NT_HEADERS64 *>(image+0x80);pe->OptionalHeader.SizeOfImage=0x2800000;
    for(const auto &e:sortie_entries)memcpy(image+e.rva,e.bytes,16);
    auto seed=[](unsigned site,unsigned target) {image[site]=0xE8;int d=static_cast<int>(target-site-5);memcpy(image+site+1,&d,4);};
    for(unsigned i=0;i<5;++i)seed(sortie_plan_sites[i],sortie_entries[i].rva);
    for(unsigned site:sortie_search_sites)seed(site,0x185710);
    for(unsigned site:sortie_movement_sites)seed(site,0x2B2550);
    Obj relay=allocate_near(image+0x49900,8192);SortieCode code;
    check(relay && prepare_sortie(code,relay),"all graph-derived search callers, movement callers and dispatch gate prepared");
    image[sortie_plan_sites[3]]=0xCC;
    check(publish_sortie(code),"changed planner site is skipped without failing other sites");
    check(image[sortie_plan_sites[0]]==0xE8 && image[sortie_plan_sites[3]]==0xCC,"other planner published and foreign opcode preserved");
    for(unsigned i:{0u,1u,2u,3u,4u,6u,7u})check(!memcmp(image+sortie_entries[i].rva,sortie_entries[i].bytes,16),"all seven native entries preserved");
    restore_sortie(code);
    for(unsigned i=0;i<3;++i)check(sortie_call_target(sortie_plan_sites[i],sortie_entries[i].rva)==image+sortie_entries[i].rva,"earlier caller edits restored");
    seed(sortie_plan_sites[3],sortie_entries[3].rva);
    VirtualFree(relay,0,MEM_RELEASE);
}

static void sortie_abi_tests() {
    const unsigned char planner_tail[]={0x48,0x89,0xC8,0x48,0x31,0xD0,0x4C,0x31,0xC0,0x41,0x5C,0x5D,0xC3};
    const unsigned char dispatch_tail[]={0x48,0x89,0xC8,0x48,0x31,0xD0,0x41,0x5C,0x5F,0x5E,0x5D,0xC3};
    const unsigned char speed_tail[]={0x48,0x89,0x11,0x44,0x89,0x41,0x08,0x44,0x89,0x49,0x0C,
        0x48,0x8B,0x44,0x24,0x40,0xF3,0x0F,0x10,0x00,0x41,0x5E,0x41,0x5D,0x5F,0xC3};   // pops the three pushes of the first six bytes (push rdi, r13, r14)
    const unsigned char search_tail[]={0x8B,0x44,0x24,0x28,0x03,0x44,0x24,0x30,0x03,0x44,0x24,0x38,0xC3};
    enabled=0;
    for(unsigned i=0;i<8;++i) {
        const auto &e=sortie_entries[i];DWORD old=0;
        check(VirtualProtect(image+(e.rva&~0xFFFu),0x1000,PAGE_EXECUTE_READWRITE,&old)!=0,
            "synthetic sortie native tail is executable");
        const unsigned char *tail=i<5?planner_tail:i==5?dispatch_tail:i==6?speed_tail:search_tail;
        size_t length=i<5?sizeof(planner_tail):i==5?sizeof(dispatch_tail):i==6?sizeof(speed_tail):sizeof(search_tail);
        memcpy(image+e.rva+e.size,tail,length);FlushInstructionCache(GetCurrentProcess(),image+e.rva,64);
        if(i<5) {
            auto installed=reinterpret_cast<SortiePlanner>(image+sortie_plan_sites[i]+5+*reinterpret_cast<int *>(image+sortie_plan_sites[i]+1));
            Obj a=reinterpret_cast<Obj>(0x11223344ull),b=reinterpret_cast<Obj>(0x55667788ull),c=reinterpret_cast<Obj>(0x123456789ABCDEF0ull);
            uint64_t expected=reinterpret_cast<uint64_t>(a)^reinterpret_cast<uint64_t>(b)^reinterpret_cast<uint64_t>(c);
            check(original_sortie_planners[i](a,b,c)==expected && installed(a,b,c)==expected,
                "all five native planners and installed caller relays preserve three arguments and 64 bit return");
        } else if(i==5) {
            unsigned command[30]={};auto installed=reinterpret_cast<SortieDispatch>(image+e.rva);
            Obj expected=reinterpret_cast<Obj>(reinterpret_cast<uintptr_t>(command)^7);
            check(original_sortie_dispatch(command,7)==expected && installed(command,7)==expected,
                "departure dispatcher preserves command pointer spend argument and all four pushed registers");
        } else if(i==6) {
            uint64_t forwarded[2]={};float value=3.75f;Obj form=reinterpret_cast<Obj>(0x123456789ABCDEF0ull);
            auto installed=reinterpret_cast<SortieMovement>(image+sortie_movement_sites[0]+5+*reinterpret_cast<int *>(image+sortie_movement_sites[0]+1));
            check(original_sortie_movement(reinterpret_cast<Obj>(forwarded),form,7,13,reinterpret_cast<Obj>(&value))==value &&
                forwarded[0]==reinterpret_cast<uint64_t>(form) && forwarded[1]==(13ull<<32|7),
                "native movement preserves fifth tile pointer and four register arguments with float return");
            forwarded[0]=forwarded[1]=0;
            check(installed(reinterpret_cast<Obj>(forwarded),form,7,13,reinterpret_cast<Obj>(&value))==value &&
                forwarded[0]==reinterpret_cast<uint64_t>(form) && forwarded[1]==(13ull<<32|7),
                "installed movement caller relay and callback preserve native fifth pointer ABI");
        }
        else {
            auto installed=reinterpret_cast<SortieSearch>(image+sortie_search_sites[0]+5+*reinterpret_cast<int *>(image+sortie_search_sites[0]+1));SortieNativePath path={};unsigned target=1;
            check(original_sortie_search(&path,nullptr,0,&target,7,11,13)==31 &&
                installed(&path,nullptr,0,&target,7,11,13)==31,
                "path capture caller relay and installed callback forward all seven arguments including three stack arguments");
        }
    }
    enabled=1;
}
