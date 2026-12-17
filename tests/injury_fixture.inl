static void injury_expect(bool ok,unsigned line) {
    ++checks;if(!ok) {fprintf(stderr,"Injury fixture failed at line %u (check %u)\n",line,checks);exit(1);}
}
#define expect(value) injury_expect((value),__LINE__)
static unsigned injury_applies,injury_clears;
static int injury_capacity=3;
static Obj injury_controlled,injury_district,injury_selected_advisor;
static Obj injury_player;
static Obj __fastcall mock_injury_player(Obj) {return injury_player;}
static int policy_slots[5]={-1,-1,-1,-1,-1};   // -1: injury_capacity
static int __fastcall mock_injury_capacity(Obj,unsigned category) {expect(category<5);return policy_slots[category]>=0?policy_slots[category]:injury_capacity;}
static Obj __fastcall mock_injury_controlled(Obj) {return injury_controlled;}
static Obj __fastcall mock_injury_city_district(Obj) {return injury_district;}
static int __fastcall mock_injury_clear(Obj p,int reset,int retain) {
    expect(reset==1 && retain==0);put32(p,0x1E8,0);++injury_clears;return 1;
}
static void __fastcall mock_injury_apply(Obj force,unsigned category,GameList *list,int notifications) {
    expect(category<5 && notifications==0);++injury_applies;
    const unsigned base=0x54+category*0x1E;
    unsigned i=0;for(Link *l=list_first(*list);l;l=l->next,++i)put16(force,base+i*2,word(l->value,0x10));
    for(;i<7;++i)put16(force,base+i*2,0);
}
static unsigned __fastcall mock_injury_rumor(Obj,GameList *list,int) {
    for(Obj p:envoys)list_add(*list,p);return static_cast<unsigned>(envoys.size());
}
static Obj __fastcall mock_injury_selection(Obj,Obj,GameList *) {return injury_selected_advisor;}
// local264: policy cost 232350 (2 per officer here) and the force's government budget 232500.
static int injury_budget=1000;
static unsigned __fastcall mock_injury_cost(Obj p,unsigned *same,int discount) {expect(discount==0);if(same)*same=0;return p?2u:0u;}
static int __fastcall mock_injury_budget(Obj,int flag) {expect(flag==1);return injury_budget;}
static int __fastcall mock_policy_bonus(Obj,int) {return 0;}
static std::map<Obj,int> policy_wits;   // 231770(p,2,0xFFE): 지력 for the 군사 rule (ui1213-63)
static int __fastcall mock_policy_wits(Obj p,unsigned i,unsigned) {expect(i==2);auto it=policy_wits.find(p);return it==policy_wits.end()?50:it->second;}
static bool policy_cap_combat_yes() {return true;}
static bool policy_naval_yes(Obj) {return true;}
static bool policy_naval_no(Obj) {return false;}
static int policy_orders=200;
static Obj policy_orders_corps;
static Obj __fastcall mock_policy_corps(Obj) {policy_orders_corps[0x14]=static_cast<unsigned char>(policy_orders);return policy_orders_corps;}
static std::map<unsigned,Obj> policy_cities;
static Obj __fastcall mock_policy_city(Obj,unsigned id) {auto it=policy_cities.find(id);return it==policy_cities.end()?nullptr:it->second;}
static Obj __fastcall mock_policy_city_owner(Obj city) {return pointer(city,0x308);}
static unsigned __fastcall mock_policy_force_id(Obj o) {return word(o,0x300);}
static Obj policy_busy_officer;
static int __fastcall mock_policy_busy(Obj p,int) {return p && p==policy_busy_officer;}
// 2026-12-09 policy package (user 「인사를 최우선순위에 두고 그다음 지원 그다음 전투 그다음 내정 모략 이야」, COMBAT_REDESIGN 10.23).
static void test_policy_plan(Obj force) {
    struct Def {unsigned id,row;std::initializer_list<unsigned> effects;};
    const Def defs[]={{50,4,{37,38,14,40,41}},{39,4,{14}},{41,4,{41}},{37,4,{37}},{40,4,{40}},
        {47,1,{10,11,12,13,39,42}},{13,1,{13}},{10,1,{10}},{48,2,{19,20,21,23,24,25}},{19,2,{19}},{1,0,{1}}};
    std::vector<Obj> definitions,previous;
    for(const Def &d:defs) {
        Obj o=object(d.id);o[0xA0]=static_cast<unsigned char>(d.row);unsigned i=0;
        for(unsigned e:d.effects)o[0x98+i++]=static_cast<unsigned char>(e);
        previous.push_back(table(0x78D50,d.id,120));
        slot(0x78D50,d.id,o);definitions.push_back(o);
    }
    struct Man {unsigned id,policy,level;};
    const Man men[]={{2300,50,3},{2301,37,9},{2302,40,5},{2303,47,6},{2304,13,4},{2305,13,1},{2306,10,8},{2307,48,2},{2308,19,10},
        {2309,41,2},{2310,39,5},{2311,1,4}};
    std::map<unsigned,Obj> m;
    for(const Man &x:men) {
        Obj p=object(x.id);p[0xE0]=10;p[0xE6]=4;p[0x14D]=static_cast<unsigned char>(x.policy);p[0x182]=static_cast<unsigned char>(x.level);
        slot(0x158,x.id,p);owners[p]=force;m[x.id]=p;
    }
    Obj s50=m[2300],p37=m[2301],p40=m[2302],m47=m[2303],d13a=m[2304],d13b=m[2305],g10=m[2306],x48=m[2307],f19=m[2308],h41=m[2309],n39=m[2310],c1=m[2311];
    const bool saved_cap=mod_features.ai_policy_cap,saved_herbal=mod_features.injury_herbal;
    void *saved_wits=native_functions[0x231770];native_functions[0x231770]=reinterpret_cast<void *>(&mock_policy_wits);
    for(unsigned i=0;i<5*15;++i)put16(force,0x54+i*2,0);
    Obj chosen=nullptr;   // the 군사 returned (ui1213-63: may differ from the original's)
    auto run=[&](std::initializer_list<Obj> r4,std::initializer_list<Obj> r1,std::initializer_list<Obj> r2,Obj advisor)->std::vector<std::vector<Obj>> {
        GameList rows[5];for(auto &row:rows)list_init(row);
        for(Obj p:r4)list_add(rows[4],p);for(Obj p:r1)list_add(rows[1],p);for(Obj p:r2)list_add(rows[2],p);
        injury_selected_advisor=advisor;
        chosen=injury_government_selection(force,force,rows);
        std::vector<std::vector<Obj>> out(5);
        for(unsigned r=0;r<5;++r)for(Link *l=list_first(rows[r]);l;l=l->next)out[r].push_back(l->value);
        for(auto &row:rows)list_free(row);
        return out;
    };
    using V=std::vector<Obj>;
    mod_features.ai_policy_cap=true;mod_features.injury_herbal=true;policy_cap_combat=&policy_cap_combat_yes;
    policy_naval_flag=&policy_naval_no;injury_budget=1000;injury_capacity=3;
    // No wounded officer until step 7 (the caller sets the fixture's wounded officer healthy).
    // 1. Lists in order, 시설개발 kept at 7..9 beside 문사무비 6, the original's own pick (태학) after the lists.
    auto out=run({p40},{d13a},{f19},nullptr);
    expect(out[4]==(V{s50,p37,p40}));                 // 선종외시 > 정령철저, then the original's 태학 (37 level past 10 allowed in a list)
    expect(out[1]==(V{m47,d13b,g10}));                // 문사무비 6, 시설개발 1 (->7; the 4 would reach 10), 군제개혁
    expect(out[2]==(V{x48,f19}));                     // 상병벌모 > 화계연구
    expect(out[0]==(V{c1}) && out[3].empty());       // 어린강화
    // 2. Budget 8 (2 per officer): 인사 first, then 지원; 전투·모략 and the original's picks wait.
    injury_budget=8;out=run({p40},{d13a},{f19},nullptr);
    expect(out[4]==(V{s50,p37}) && out[1]==(V{m47,d13b}) && out[0].empty() && out[2].empty());
    injury_budget=1000;
    // 3. Row slots: 인사 2 -> 선종외시, 정령철저 only.
    policy_slots[4]=2;out=run({p40},{},{},nullptr);expect(out[4]==(V{s50,p37}));policy_slots[4]=-1;
    // 4. The advisor and a busy officer (234AB0) are never placed.
    policy_busy_officer=x48;out=run({p40},{},{},p37);
    expect(out[4]==(V{s50,p40}) && out[2]==(V{f19}));policy_busy_officer=nullptr;
    // 5. An officer already in the force's row wins a tie (no 명령서): 시설개발 1 sits in 지원 -> stays.
    put16(force,0x54+1*0x1E,2305);out=run({},{},{},nullptr);expect(out[1][1]==d13b);put16(force,0x54+1*0x1E,0);
    // 6. Naval flag (original 263520 step 1): 선종외시 and 수군육성 fill 함선 first, before 정령철저 (ui1213-62: judged on 함선
    //    alone, the higher level within the gap first: 수군육성 5, then 선종외시 3).
    policy_naval_flag=&policy_naval_yes;out=run({},{},{},nullptr);
    expect(out[4]==(V{n39,s50,p37}));
    // 14. ui1213-62: low 선종외시 officers no longer take the 인사 slots before 수군육성 (2 slots: old fill 선종외시 3 + 2 = 함선 5).
    {
        Obj s50b=object(2312);s50b[0xE0]=10;s50b[0xE6]=4;s50b[0x14D]=50;s50b[0x182]=2;slot(0x158,2312,s50b);owners[s50b]=force;
        policy_slots[4]=2;out=run({},{},{},nullptr);
        expect(out[4]==(V{n39,s50}));   // 함선 8
        policy_slots[4]=-1;slot(0x158,2312,nullptr);owners.erase(s50b);free(s50b);
    }
    // 15. ui1213-63: 인사 alone short of 10 -> another 군사 (지력 >= 70, with 함선) that makes 10; else Lv5 only.
    {
        Obj n39b=object(2313);n39b[0xE0]=10;n39b[0xE6]=4;n39b[0x14D]=39;n39b[0x182]=4;slot(0x158,2313,n39b);owners[n39b]=force;
        policy_slots[4]=2;
        out=run({},{},{},nullptr);                       // 인사 only: 수군육성 5 + 4 = 9; nobody may be 군사
        expect(out[4]==(V{n39,s50}) && chosen==nullptr);  // so Lv5: 수군육성 5, then 선종외시 by its list (not the second 수군육성)
        policy_wits[n39b]=72;out=run({},{},{},nullptr);  // 수군육성 4 as 군사: 4 + 5 + 3 = 12
        expect(out[4]==(V{n39,s50}) && chosen==n39b);
        policy_wits[n39b]=69;out=run({},{},{},nullptr);  // under 70: not a 군사
        expect(chosen==nullptr);
        policy_slots[4]=3;policy_wits[n39b]=72;out=run({},{},{},nullptr);   // 인사 alone reaches 10 (5+4+3): 군사 kept
        expect(chosen==nullptr && out[4]==(V{n39,n39b,s50}));
        policy_slots[4]=-1;policy_wits.clear();slot(0x158,2313,nullptr);owners.erase(n39b);free(n39b);
    }
    policy_naval_flag=&policy_naval_no;
    // 7. A wounded officer: 본초학 right after 선종외시 (본초학 level 3 < 10), inside the budget and the slots.
    Obj hurt=m[2302];hurt[0x161]=1;   // 태학 officer wounded (already placed officers stay eligible)
    out=run({},{},{},nullptr);
    expect(out[4]==(V{s50,h41,p37}));
    // 8. Mod command off: only the herb officer first, the original's rows follow unchanged (시설개발 not capped).
    mod_features.ai_policy_cap=false;out=run({p40},{d13a},{f19},nullptr);
    expect(out[4]==(V{h41,p40}) && out[1]==(V{d13a}) && out[2]==(V{f19}));
    // 13. ui1213-62: with the naval flag the 본초학 officer never pushes out a 함선 officer (인사 2 slots, both 함선 officers kept).
    policy_naval_flag=&policy_naval_yes;policy_slots[4]=2;
    out=run({s50,n39},{},{},nullptr);expect(out[4]==(V{s50,n39}));
    policy_slots[4]=3;out=run({s50,n39},{},{},nullptr);expect(out[4]==(V{s50,n39,h41}));   // a free slot: 본초학 after them
    policy_naval_flag=&policy_naval_no;policy_slots[4]=2;
    out=run({s50,n39},{},{},nullptr);expect(out[4]==(V{h41,s50}));   // no flag: as before
    policy_slots[4]=-1;
    hurt[0x161]=0;
    out=run({p40},{d13a},{f19},nullptr);   // nothing due: the original plan as it came
    expect(out[4]==(V{p40}) && out[1]==(V{d13a}) && out[2]==(V{f19}));
    // 9. Combat DLL absent: same as the mod command off.
    mod_features.ai_policy_cap=true;policy_cap_combat=&policy_cap_combat_loaded;
    out=run({p40},{d13a},{f19},nullptr);expect(out[1]==(V{d13a}));
    policy_cap_combat=&policy_cap_combat_yes;
    // 10. Player force (direct or delegated corps share its rows): untouched, even with a wounded officer.
    injury_player=force;hurt[0x161]=1;out=run({p40},{d13a},{f19},nullptr);
    expect(out[4]==(V{p40}) && out[1]==(V{d13a}) && out[2]==(V{f19}));
    injury_player=nullptr;hurt[0x161]=0;
    // 11. 명령서 (230270(force)+0x14): only officers new to their row spend it; a new advisor costs one.
    policy_orders=2;out=run({p40},{d13a},{f19},nullptr);
    expect(out[4]==(V{s50,p37}) && out[1].empty() && out[0].empty() && out[2].empty());
    policy_orders=0;put16(force,0x54+4*0x1E,2300);out=run({},{},{},nullptr);   // 선종외시 seated: free
    expect(out[4]==(V{s50}) && out[1].empty());put16(force,0x54+4*0x1E,0);
    policy_orders=1;out=run({},{},{},p37);   // the new advisor takes the only one
    expect(out[4].empty() && out[1].empty());
    policy_orders=200;
    // 12. The original's naval flag itself (263520 step 1): own and hostile (< 30) city in one province set.
    {
        auto saved_city=native_functions[0x32E3B0],saved_owner=native_functions[0x22E3E0];
        native_functions[0x32E3B0]=reinterpret_cast<void *>(&mock_policy_city);native_functions[0x22E3E0]=reinterpret_cast<void *>(&mock_policy_city_owner);
        void *vtable[13]={};vtable[12]=reinterpret_cast<void *>(&mock_policy_force_id);
        Obj other=object(2399);putptr(other,0,vtable);put16(other,0x300,9);
        putptr(force,0,vtable);put16(force,0x300,8);
        Obj a=object(1),b=object(2);putptr(a,0x308,force);putptr(b,0x308,other);policy_cities={{1,a},{2,b}};
        auto flag=[&](unsigned pa,unsigned pb,unsigned relation) {a[0xCE]=static_cast<unsigned char>(pa);b[0xCE]=static_cast<unsigned char>(pb);force[0x13+9]=static_cast<unsigned char>(relation);return policy_naval_flag_native(force);};
        expect(flag(5,12,10));        // 서주 and 양주: one set, relation 10
        expect(!flag(5,12,50));       // relation 50: not hostile
        expect(!flag(3,12,10));       // 기주 and 양주: different sets
        expect(flag(3,9,0));          // 기주 and 사례: the other set
        policy_cities.clear();putptr(force,0,nullptr);force[0x13+9]=0;free(a);free(b);free(other);
        native_functions[0x32E3B0]=saved_city;native_functions[0x22E3E0]=saved_owner;
    }
    mod_features.ai_policy_cap=saved_cap;mod_features.injury_herbal=saved_herbal;policy_cap_combat=&policy_cap_combat_loaded;
    policy_naval_flag=&policy_naval_flag_native;injury_selected_advisor=nullptr;native_functions[0x231770]=saved_wits;
    for(auto &kv:m) {slot(0x158,kv.first,nullptr);owners.erase(kv.second);free(kv.second);}
    {unsigned k=0;for(const Def &d:defs)slot(0x78D50,d.id,previous[k++]);}
    for(Obj o:definitions)free(o);
}
static void test_injury() {
    policy_naval_flag=&policy_naval_no;   // ui1213-62: the herb path asks for the flag too (the native one needs the city tables)
    native_functions[0x22ECF0]=reinterpret_cast<void *>(&mock_injury_capacity);
    native_functions[0x330B50]=reinterpret_cast<void *>(&mock_injury_controlled);
    native_functions[0x29DE10]=reinterpret_cast<void *>(&mock_injury_clear);
    native_functions[0x2EFA70]=reinterpret_cast<void *>(&mock_injury_apply);
    native_functions[0x6DD230]=reinterpret_cast<void *>(&mock_injury_rumor);
    native_functions[0x263520]=reinterpret_cast<void *>(&mock_injury_selection);
    native_functions[0x330B90]=reinterpret_cast<void *>(&mock_injury_player);
    native_functions[0x232350]=reinterpret_cast<void *>(&mock_injury_cost);
    native_functions[0x232500]=reinterpret_cast<void *>(&mock_injury_budget);
    native_functions[0x2ABF60]=reinterpret_cast<void *>(&mock_policy_bonus);
    native_functions[0x234AB0]=reinterpret_cast<void *>(&mock_policy_busy);
    void *saved_corps=native_functions[0x230270];
    native_functions[0x230270]=reinterpret_cast<void *>(&mock_policy_corps);policy_orders_corps=object(1);
    Obj force=object(2201),district=object(10),wounded=object(2202),herb=object(2203);
    Obj naval=object(2204),special=object(2205),ordinary=object(2206),city=object(11),node=object(1);
    district[0x10]=8;slot(0xDF30,8,force);slot(0xE0D0,10,district);
    Obj definition=object(41);definition[0xA0]=4;definition[0x98]=41;slot(0x78D50,41,definition);
    for(Obj p:{wounded,herb,naval,special,ordinary}) {
        p[0xE0]=10;p[0xE6]=4;slot(0x158,word(p,0x10),p);owners[p]=force;
    }
    herb[0x14D]=41;naval[0x14D]=39;special[0x14D]=50;ordinary[0x14D]=40;
    GameList herb_rows[5];for(auto &row:herb_rows)list_init(row);   // local264: injury_plan_herb takes the five rows
    GameList &actors=herb_rows[4];
    put32(node,0x38,1);put32(node,0x3C,2);
    for(unsigned state:{3u,2u,1u,0u}) {
        wounded[0x161]=static_cast<unsigned char>(state);
        for(unsigned rva:{0x53270u,0x533F0u,0x54110u,0x54BC0u})native_functions[rva]=reinterpret_cast<void *>(&mock_node);
        values={{1,ordinary},{2,wounded}};native_orders=0;
        for(Execute command:{&injury_dual_destruction,&injury_estrange,&injury_hidden_poison,&injury_spy_away}) {
            expect(command(node,node,node)==(state?2u:1u));
        }
        expect(native_orders==(state?0u:4u));
        envoys={wounded,herb,wounded};
        expect(injury_rumor_actors(district,&actors,0)==(state?1u:3u));
        expect(contains(actors,wounded)==(state==0));
        personnel_remove(actors,wounded);personnel_remove(actors,herb);
    }
    // Injury acquired after candidate selection is checked before native issue.
    wounded[0x161]=1;values={{1,wounded},{2,ordinary}};native_orders=0;
    expect(recruit_ai_command(node,node,node)==2 && native_orders==0);
    enabled=0;values={{1,ordinary},{2,wounded}};
    expect(injury_hidden_poison(node,node,node)==1 && native_orders==1);enabled=1;
    // Every nonzero state blocks creation before native mutates army/troop state.
    Obj army=object(1);put16(army,0x12,2202);list_add(actors,army);
    values={{1,reinterpret_cast<Obj>(&actors)}};native_functions[0x365A0]=reinterpret_cast<void *>(&mock_node);
    for(unsigned state:{1u,2u,3u,255u,0u}) {
        wounded[0x161]=static_cast<unsigned char>(state);native_orders=0;
        expect(injury_departure_create(node,node,node)==(state?2u:1u));
        expect(native_orders==(state?0u:1u));
    }
    // tribe_hands_off (user 2026-11-22): a wounded officer of a tribe force (46..50) is never held back, nor are his commands.
    slot(0xDF30,46,force);wounded[0x161]=1;native_orders=0;
    expect(injury_departure_create(node,node,node)==1 && native_orders==1);
    values={{1,ordinary},{2,wounded}};native_orders=0;
    expect(injury_hidden_poison(node,node,node)==1 && native_orders==1);
    expect(injury_government_selection(force,node,herb_rows)==injury_selected_advisor);
    slot(0xDF30,46,nullptr);values={{1,reinterpret_cast<Obj>(&actors)}};
    personnel_remove(actors,army);free(army);
    wounded[0x161]=1;herb[0x182]=1;   // 본초학 level 1 (a level 0 officer adds nothing)
    injury_controlled=district;injury_district=district;
    Obj context=object(1);putptr(root,0x871E8,context);
    void *vtable[17]={};vtable[16]=reinterpret_cast<void *>(&mock_injury_city_district);putptr(city,0,vtable);
    put16(city,0xCA,2202);put16(city,0xCC,2202);put32(wounded,0x1E8,1);
    put16(force,0x196,2202);force[0x19C]=8;injury_applies=injury_clears=0;
    injury_synchronize_city(city);
    expect(word(city,0xCA)==2202 && word(city,0xCC)==2202 && dword(wounded,0x1E8)==1 && injury_applies==0);
    injury_controlled=nullptr;injury_player=force;injury_synchronize_city(city);
    // Player force: wounded assignments are still released, government untouched.
    expect(word(city,0xCA)==0 && word(city,0xCC)==0 && injury_clears==1 && word(force,0x196)==0);
    expect(injury_applies==0 && word(force,0xCC)==0);
    injury_player=nullptr;put16(city,0xCA,2202);put16(city,0xCC,2202);put32(wounded,0x1E8,1);
    put16(force,0x196,2202);force[0x19C]=8;injury_clears=0;
    injury_synchronize_city(city);
    expect(word(city,0xCA)==0 && word(city,0xCC)==0 && injury_clears==1 && word(force,0x196)==0);
    // 2026-12-09 policy package: the wounded officer brings the 본초학 officer (the only one with a policy defined here) at once.
    expect(word(force,0xCC)==2203 && injury_applies==1);
    injury_synchronize_city(city);expect(injury_applies==1 && injury_clears==1); // idempotent: 본초학 officer present
    for(unsigned i=0;i<7;++i)put16(force,0xCC+i*2,0);
    herb[0x161]=1;injury_synchronize_city(city);expect(injury_applies==1);   // no healthy 본초학 officer: nothing written
    herb[0x161]=0;
    wounded[0x161]=0;
    test_policy_plan(force);
    envoys.clear();for(auto &row:herb_rows)list_free(row);putptr(root,0x871E8,nullptr);
    for(Obj p:{wounded,herb,naval,special,ordinary}) {slot(0x158,word(p,0x10),nullptr);owners.erase(p);free(p);}
    slot(0xDF30,8,nullptr);slot(0xE0D0,10,nullptr);slot(0x78D50,41,nullptr);
    free(force);free(district);free(city);free(node);free(context);free(definition);free(policy_orders_corps);native_functions[0x230270]=saved_corps;
}
static Obj injury_bridge_actor;
static GameList *injury_bridge_list;
static unsigned __fastcall mock_injury_bridge(Obj actor,GameList *list,int sort) {
    expect(actor==injury_bridge_actor && list==injury_bridge_list && sort==7);return 123;
}
static void test_injury_bridge() {
    // Execute the actual replacement MOV/CALL/JMP sequence on a private page.
    Obj page=static_cast<Obj>(VirtualAlloc(nullptr,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));expect(page!=nullptr);
    const unsigned char prologue[]={0x55,0x48,0x83,0xEC,0x70,0x48,0x8D,0x6C,0x24,0x60,0x48,0x89,0x0C,0x24};
    memcpy(page+0xC0,prologue,sizeof(prologue));memset(page+0xCE,0x90,0x1B);
    memcpy(page+0xE9,injury_rumor_call,9);
    const unsigned char epilogue[]={0x48,0x83,0xC4,0x70,0x5D,0xC3};memcpy(page+0xF2,epilogue,sizeof(epilogue));
    memcpy(page+512,injury_rumor_call,4);absolute_jump(page+516,reinterpret_cast<void *>(&mock_injury_bridge));
    Obj saved_image=image;image=page-0x2F760;CodeLink link;
    expect(prepare_link(link,0x2F849,0xE8,page+512));link.modified[14]=0xEB;link.modified[15]=2;
    expect(publish_link(link));image=saved_image;
    DWORD old=0;expect(VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old)!=0);FlushInstructionCache(GetCurrentProcess(),page,1024);
    injury_bridge_actor=reinterpret_cast<Obj>(0x12345678);injury_bridge_list=reinterpret_cast<GameList *>(0x34567890);
    expect(reinterpret_cast<unsigned(__fastcall *)(Obj,GameList *,int)>(page+0xC0)(injury_bridge_actor,injury_bridge_list,7)==123);
    image=page-0x2F760;restore_link(link);image=saved_image;
    expect(!memcmp(page+0xE9,injury_rumor_call,9));VirtualFree(page,0,MEM_RELEASE);
}
static void test_injury_publication() {
    test_injury_bridge();
    for(const auto &l:injury_links) {putptr(image,l.slot,image+l.original);memcpy(image+l.original,l.bytes,16);}
    memcpy(image+0x53CB2,injury_government_call,5);memcpy(image+0x2F849,injury_rumor_call,9);
    memcpy(image+0x2EFA70,injury_policy_apply_entry,16);memcpy(image+0x22ECF0,injury_policy_capacity_entry,16);
    memcpy(image+0x29DE10,injury_assignment_clear_entry,16);memcpy(image+0x263520,injury_policy_selection_entry,16);
    expect(injury_guards_match());
    for(const auto &l:injury_links) {
        image[l.original]^=1;expect(!injury_guards_match());image[l.original]^=1;
        putptr(image,l.slot,image);expect(!injury_guards_match());putptr(image,l.slot,image+l.original);
    }
    Obj relay=allocate_near(image+0x53CB2);expect(relay!=nullptr);InjuryCode code;
    expect(prepare_injury(code,relay));expect(publish_injury(code,true,true));
    for(const auto &l:injury_links)expect(pointer(image,l.slot)==reinterpret_cast<Obj>(l.replacement));
    expect(image[0x53CB2]==0xE8 && image[0x2F849]==0xE8 && image[0x2F84E]==0xEB);
    restore_injury(code);expect(injury_guards_match());
    expect(prepare_injury(code,relay));putptr(image,injury_links[2].slot,image);
    expect(!publish_injury(code,true,true));restore_injury(code);
    expect(pointer(image,injury_links[0].slot)==image+injury_links[0].original && pointer(image,injury_links[2].slot)==image);
    putptr(image,injury_links[2].slot,image+injury_links[2].original);
    expect(prepare_injury(code,relay));image[code.rumor.block]^=1;
    expect(!publish_injury(code,true,true));restore_injury(code);
    expect(!memcmp(image+0x53CB2,injury_government_call,5));image[code.rumor.block]^=1;
    expect(injury_guards_match());VirtualFree(relay,0,MEM_RELEASE);
}
#undef expect
