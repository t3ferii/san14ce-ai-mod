#include "campaign_priority_fixture.inl"
// local271: a ship's own way (retake_path water_only), the reason when there is none, the launch hex of a ship on land and
// the points an order still sails through. Map x 100..124, y 110..118: land (1) with water (14) rows y=110 and y=118 and a
// water column x=110 joining them; uniform hex cost (mock_hex_cost), distance = revision_distance.
static void helm_way_tests() {
    std::vector<unsigned> placed;
    auto put_tile=[&](unsigned x,unsigned y,unsigned char terrain) {
        const unsigned h=y*220+x;Obj t=table(0xE270,h,48399);
        if(!valid(t)) {t=object(h);slot(0xE270,h,t);placed.push_back(h);}
        t[0x10]=terrain;t[0x11]=0;t[0x14]=0;
    };
    for(unsigned y=110;y<=118;++y)for(unsigned x=100;x<=124;++x)put_tile(x,y,(y==110 || y==118 || x==110)?14:1);
    const unsigned a=118*220+102,b=110*220+102;std::vector<unsigned> cells;unsigned why=99;
    bool all_water=retake_path(2,a,b,cells,0,1,true,&why) && why==kPathFound && cells.size()>2 && cells.front()==a && cells.back()==b;
    for(unsigned c:cells)all_water=all_water && helm_water(c);
    check(all_water && cells.size()>10,"water-only way sails round by the channel instead of crossing the land between two river hexes");
    const bool crossed=retake_path(2,a,b,cells,0,1);
    bool any_land=false;for(unsigned c:cells)any_land=any_land || !helm_water(c);
    check(crossed && any_land && cells.size()<=10,"the plain way still takes the short land crossing");
    for(unsigned y=111;y<=117;++y)put_tile(110,y,1);   // the channel closed: the two rows meet only over land
    why=99;check(!retake_path(2,a,b,cells,0,1,true,&why) && why==kPathNone,"water-only way with no water connection fails as searched without a way");
    why=99;bool land_ok=retake_path(2,a,b,cells,0,kHelmLandMul,false,&why);any_land=false;for(unsigned c:cells)any_land=any_land || !helm_water(c);
    check(land_ok && why==kPathFound && any_land,"a land hex costing kHelmLandMul times is still crossed when no water way exists (local270 건업 island)");
    // local355: the channel is 강 (13). Before, a ship's way sailed it at water cost; now every ship way leaves it closed.
    for(unsigned y=111;y<=117;++y)put_tile(110,y,13);
    auto on_channel=[&]() {bool hit=false;for(unsigned c:cells) {Obj t=table(0xE270,c,48399);hit=hit || (valid(t) && t[0x10]==13);}return hit;};
    check(!helm_water(114*220+110),"강 (13) is not ship water; 대하 (14) and 격류 (24) are (local355)");
    why=99;check(!retake_path(2,a,b,cells,0,1,true,&why) && why==kPathNone,"a water-only way never sails a 강 channel (local355)");
    why=99;const bool priced=retake_path(2,a,b,cells,0,kHelmLandMul,false,&why);
    check(priced && why==kPathFound && !on_channel(),"a ship's land-priced way crosses land rather than the cheaper 강 channel (local355)");
    check(retake_path(2,114*220+108,114*220+110,cells,0,kHelmLandMul) && cells.back()==114*220+110,"a 강 hex may still be a ship way's target");
    check(retake_path(2,111*220+110,117*220+110,cells,0,1),"a land unit's way still crosses 강");
    for(unsigned y=111;y<=117;++y)put_tile(110,y,1);
    why=99;check(!retake_path(2,a,120*220+102,cells,0,1,true,&why) && why==kPathTarget,"a target with no passable tile is reported as target closed");
    put_tile(120,130,1);
    why=99;check(!retake_path(2,130*220+120,b,cells,0,1,true,&why) && why==kPathStart,"a start with every neighbour closed is reported as start closed");
    why=99;check(!retake_path(2,110*220+100,110*220+160,cells,0,1,true,&why) && why==kPathRange,"a way over forty hexes is reported as out of range");
    // a bank goal (land next to the y=110 row): the target itself may be land
    why=99;check(retake_path(2,110*220+106,111*220+102,cells,0,1,true,&why) && why==kPathFound && cells.back()==111*220+102,"water-only way may end on a bank hex");
    // baseid-117: a gate's wall cells are ground by cost and closed all the same; its centre is open
    {
        for(unsigned y=98;y<=108;++y)for(unsigned x=100;x<=112;++x)put_tile(x,y,x==106?((y>=103 && y<=105)?17:6):1);
        const unsigned centre=104*220+106,walls[2]={103*220+106,105*220+106};
        Obj gate=object(52),was=table(0x6DA98,52,3000);slot(0x6DA98,52,gate);put16(gate,0x10,static_cast<unsigned short>(centre));
        for(unsigned c:{centre,walls[0],walls[1]})put16(table(0xE270,c,48399),0x1A,52);
        check(gate_wall_cell(table(0xE270,walls[0],48399),walls[0]) && gate_wall_cell(table(0xE270,walls[1],48399),walls[1]) &&
            !gate_wall_cell(table(0xE270,centre,48399),centre) && !gate_wall_cell(table(0xE270,100*220+100,48399),100*220+100),
            "only the cells beside a gate's centre are its walls");
        const bool through=retake_path(2,103*220+108,103*220+104,cells,0,1);bool on_wall=false;
        for(unsigned c:cells)on_wall=on_wall || c==walls[0] || c==walls[1];
        check(through && !on_wall && cells.back()==103*220+104,"a way past a gate goes through its centre or round it, never over the wall");
        const unsigned behind=103*220+105;
        const bool out=retake_path(2,centre,behind,cells,0,1);on_wall=false;for(unsigned c:cells)on_wall=on_wall || c==walls[0] || c==walls[1];
        check(out && !on_wall && cells.size()<=3,"a unit leaves its gate on the side it is sent to");
        for(unsigned c:{centre,walls[0],walls[1]})put16(table(0xE270,c,48399),0x1A,0);
        slot(0x6DA98,52,valid(was)?was:nullptr);
    }
    unsigned steps=99;const unsigned inland=114*220+105,launch=helm_launch(2,inland,&steps);
    check(launch<48400 && helm_water(launch) && revision_distance(static_cast<int>(inland),static_cast<int>(launch))==4 && steps==4,
        "a ship inland walks to the nearest water hex first (four hexes to either river row)");
    check(helm_launch(2,a,&steps)>=48400 && steps==0,"a ship afloat has no launch hex");
    Obj ship=object(77);
    for(unsigned j=0;j<5;++j)put16(ship,0x2C+2*j,48400);
    put16(ship,0x2C,a);put16(ship,0x2E,b);put16(ship,0x30,b+1);
    unsigned ahead[6];const unsigned na=helm_points_ahead(ship,b+1,ahead);
    check(na==3 && ahead[0]==a && ahead[1]==b && ahead[2]==b+1,"points ahead are the relays not yet reached, the goal once at the end");
    put16(ship,0x2C,48400);put16(ship,0x2E,48400);put16(ship,0x30,48400);
    check(helm_points_ahead(ship,b,ahead)==1 && ahead[0]==b,"an order with no relay left sails to its goal alone");
    free(ship);
    for(unsigned h:placed) {Obj t=table(0xE270,h,48399);slot(0xE270,h,nullptr);free(t);}
}
// gamecheck1227-9 (user 2026-12-27 「지역수복이 이상한곳에서 자꾸 나왔다가 들어갔다가 하네」)
static void retake_errand_tests() {
    namespace rp=retake_policy;
    check(rp::order_stands(100,100,1,9,7000,6800,7000,0),"retake: today's move to the unit's base stands");
    check(rp::order_stands(100,100,1,9,7300,6800,7000,7300),"retake: today's move stands when its chain ends beyond the base");
    check(!rp::order_stands(110,100,1,9,7300,6800,7000,7300) && !rp::order_stands(100,100,1,9,7400,6800,7000,7300) &&
          !rp::order_stands(100,100,1,9,7300,48400,7000,7300) && !rp::order_stands(100,100,3,9,7300,6800,7000,7300) && !rp::order_stands(100,100,1,9,0,6800,7000,0),
          "retake: not one of another day, to another place, without a first hex, or of another kind");
    check(rp::guard_rests(0,false) && rp::guard_rests(29,false) && !rp::guard_rests(30,false) && !rp::guard_rests(-1,false) && !rp::guard_rests(5000,false),"retake: a base rests thirty days after an empty trip");
    check(rp::guard_rests(9,true) && !rp::guard_rests(10,true),"retake: ten when the enemy walks through its region");
    std::vector<unsigned> placed;std::vector<std::pair<unsigned,Obj>> areas;
    const unsigned base=60*220+60,other=60*220+80;
    for(unsigned y=44;y<=76;++y)for(unsigned x=44;x<=96;++x) {
        const unsigned h=y*220+x;if(valid(table(0xE270,h,48399)))continue;
        Obj t=object(h);slot(0xE270,h,t);placed.push_back(h);t[0x10]=1;t[0x14]=2;put16(t,0x12,x<72?401:402);
    }
    for(const auto &one:{std::pair<unsigned,unsigned>{401,base},{402,other}}) {
        areas.push_back({one.first,table(0x6CAF0,one.first,500)});Obj r=object(one.first);put16(r,0x3A,static_cast<unsigned short>(one.second));slot(0x6CAF0,one.first,r);
    }
    auto owner=[&](unsigned x,unsigned y,unsigned char f) {table(0xE270,y*220+x,48399)[0x14]=f;};
    check(!retake_region_broken(2,base),"retake: nothing but our own tiles in the region");
    owner(66,60,5);check(retake_region_broken(2,base),"retake: one hostile tile of the region ends the rest early");
    Obj foe=object(480);army_ids[foe]=480;foe[0x150]=5;put16(foe,0x12,1);put16(foe,0x2A,static_cast<unsigned short>(60*220+67));Obj was=table(0x7E838,480,500);slot(0x7E838,480,foe);
    check(!retake_region_broken(2,base),"retake: a tile beside a hostile army does not");
    slot(0x7E838,480,valid(was)?was:nullptr);
    owner(66,60,2);owner(74,60,5);check(!retake_region_broken(2,base),"retake: nor a hostile tile of another region");
    owner(74,60,2);owner(60,76,5);check(!retake_region_broken(2,base),"retake: nor one farther than a tour goes");owner(60,76,2);
    check(retake_rest::since(2,base)>=1000,"retake: a base no unit came home from does not rest");
    retake_rest::note(2,base);check(retake_rest::since(2,base)==0 && retake_rest::since(3,base)>=1000 && retake_rest::since(2,other)>=1000,"retake: an empty trip is kept by force and region");
    // gamecheck1227-10: a 조타 ship's goal as asked from a castle farther away than one sweep
    {
        const unsigned castle=60*220+46,near_foe=60*220+66,clear=66*220+70;
        areas.push_back({403,table(0x6CAF0,403,500)});Obj r=object(403);put16(r,0x3A,static_cast<unsigned short>(60*220+72));slot(0x6CAF0,403,r);
        for(unsigned y=44;y<=76;++y)for(unsigned x=64;x<=80;++x) {Obj t=table(0xE270,y*220+x,48399);put16(t,0x12,403);t[0x10]=14;t[0x14]=2;}
        owner(66,60,5);owner(70,66,5);
        check(helm_pick(2,403,castle,nullptr)==near_foe,"helm: from afar the nearest hostile hex is the goal");
        put16(foe,0x2A,static_cast<unsigned short>(61*220+66));slot(0x7E838,480,foe);
        check(helm_pick(2,403,castle,nullptr)==clear,"helm: not when a hostile army stands beside it, where no way ends");
        const unsigned tried[1]={clear};const unsigned again=helm_pick(2,403,castle,nullptr,nullptr,nullptr,kHelmSweep,tried,1);
        check(again!=clear && again!=near_foe,"helm: another try leaves the goal that failed out");
        slot(0x7E838,480,valid(was)?was:nullptr);
    }
    // the first day: an order whose chain ends beyond the base is left as it is, and the unit is not sent home
    Obj unit=object(481);army_ids[unit]=481;unit[0x150]=2;unit[0x37]=1;unit[0x38]=9;put16(unit,0x3A,static_cast<unsigned short>(base+5));put16(unit,0x48,static_cast<unsigned short>(base-3));put16(unit,0x2A,static_cast<unsigned short>(base-4));
    Progress mine{};mine.retake=true;mine.region_target=mine.retake_base=static_cast<unsigned short>(base);mine.retake_goal=static_cast<unsigned short>(base+5);mine.retake_day=game_day();
    std::vector<unsigned char> before(unit,unit+0x60);
    check(retake_step(unit,mine) && !mine.returning && !memcmp(before.data(),unit,0x60),"retake: the unit that left today with a chain keeps its order");
    const Progress fresh{};check(!fresh.retake_goal && !fresh.retake_worked,"retake: a new record has neither");
    army_ids.erase(unit);army_ids.erase(foe);free(unit);free(foe);
    for(auto &one:areas) {Obj r=table(0x6CAF0,one.first,500);slot(0x6CAF0,one.first,valid(one.second)?one.second:nullptr);free(r);}
    for(unsigned h:placed) {Obj t=table(0xE270,h,48399);slot(0xE270,h,nullptr);free(t);}
}
// gamecheck1227-19·20: the crew of a 조타 ship comes from the ship's own threshold (cmd[4], here 11), not from the land formation's
static unsigned helm_mock_ship=30,helm_mock_land=60,helm_mock_wide_asked;static int helm_mock_cut;
static unsigned char __fastcall helm_mock_band(Obj f,int wide) {if(wide)++helm_mock_wide_asked;return static_cast<unsigned char>(word(f,0x10)==11?helm_mock_ship:helm_mock_land);}
static int __fastcall helm_mock_trait(Obj,unsigned effect) {return effect==0xE?helm_mock_cut:0;}
template<class Reset> static void helm_crew_tests(Obj officer,const Reset &reset) {
    BIND(0x2B3860,helm_mock_band);BIND(0x2B5120,helm_mock_trait);
    const unsigned short trait=word(officer,0x118);const unsigned forms=dword(officer,0x12C),lead=dword(officer,0x1D0);
    put16(officer,0x118,kHelmTrait);*reinterpret_cast<unsigned *>(officer+0x12C)=(1u<<1)|(1u<<5);*reinterpret_cast<unsigned *>(officer+0x1D0)=20000;
    unsigned why=0;
    auto sail=[&](unsigned stock,unsigned ship,int cut) {
        reset();*reinterpret_cast<unsigned *>(sortie_city+0x3C)=stock;helm_mock_ship=ship;helm_mock_cut=cut;why=0;
        Obj a=campaign_paid_single(sortie_city,sortie_city,22054,kHelmSoldiers,true,false,0,true,true,&why);
        return valid(a)?static_cast<unsigned>(word(a,0x16)):0u;
    };
    check(sail(13526,30,0)==4000 && dword(sortie_city,0x3C)==9526 && sortie_last_command[3]==5,"helm crew: 누선 takes its 3,000 and 1,000 more, 학익 on land");
    check(sail(30000,80,0)==9000 && dword(sortie_city,0x3C)==21000,"helm crew: 몽충 takes its 8,000 and 1,000 more");
    check(sail(13526,80,0)==3000 && dword(sortie_city,0x3C)==10526,"helm crew: 몽충 leaves with 3,000 when 8,000 cannot be spared");
    check(sail(9000,30,0)==3000 && dword(sortie_city,0x3C)==6000,"helm crew: six thousand always stay");
    check(sail(8999,30,0)==0 && why==1 && !sortie_issued,"helm crew: no ship under nine thousand");
    check(sail(30000,80,30)==6600,"helm crew: 영명 lowers the ship's threshold by thirty percent");
    check(!helm_mock_wide_asked,"helm crew: the widest band is not asked for");
    *reinterpret_cast<unsigned *>(officer+0x1D0)=2000;check(sail(30000,30,0)==0 && why==6,"helm crew: an officer who leads fewer than 3,000 stays");
    *reinterpret_cast<unsigned *>(officer+0x1D0)=lead;*reinterpret_cast<unsigned *>(officer+0x12C)=forms;put16(officer,0x118,trait);reset();
}
static void campaign_departure_tests() {
    check(!campaign::siege_departure(19999,0),"under twenty thousand available does not create a siege cohort");
    check(campaign::siege_departure(20000,25000),"twenty thousand can depart against exactly twenty-five thousand");
    check(!campaign::siege_departure(20000,25001) && !campaign::siege_departure(20000,27000),"twenty thousand waits against twenty-seven thousand");
    check(campaign::siege_departure(39999,44999) && !campaign::siege_departure(39999,45000),"intermediate budget uses the inclusive five thousand margin");
    check(campaign::siege_departure(40000,0xFFFFFFFFu),"forty thousand departs regardless of target garrison");
    check(campaign::siege_departure(campaign::available(70000),3540),"Jianye seventy thousand against Wu 3540 passes the troop condition");
    auto saved_functions=functions;
    auto saved_progress=std::vector<Progress>(progress,progress+501);
    unsigned stock=dword(sortie_city,0x3C),enemy=dword(goal,0x3C);int day=fixture_day;
    BIND(0x32E3B0,reinforcement_goal);BIND(0x22E3E0,reinforcement_owner);
    BIND(0x22F190,revision_city_hex);BIND(0x2ACB80,revision_distance);BIND(0x26E260,mock_finalize);
    put16(sortie_city,0x3A,22050);put16(goal,0x3A,22074);
    Obj first=sortie_people[0];unsigned char female=first[0xA9];unsigned home=word(first,0xE2);
    put16(first,0xE2,2);sortie_planner_node=nullptr;
    auto reset=[&]() {
        for(unsigned i=60;i<70;++i) {slot(0x7E838,i,nullptr);slot(0x7F8D8,100+i-60,nullptr);progress[i]={};}
        sortie_issued=0;sortie_fail_at=0;sortie_district[0x14]=20;money=10000;
    };
    reset();*reinterpret_cast<unsigned *>(sortie_city+0x3C)=5000;
    Obj worker=campaign_paid_single(sortie_city,sortie_city,22070,1000,true);
    check(valid(worker) && word(worker,0x16)==1000 && dword(sortie_city,0x3C)==4000,
        "independent capture worker uses exactly one thousand above the four thousand garrison");
    check(worker && progress[army_id(worker)].regional_worker && !progress[army_id(worker)].siege_city,
        "capture worker retains its regional mission instead of entering city assault");
    check(!campaign_paid_single(sortie_city,sortie_city,22074,1000,true) && sortie_issued==1,
        "a second worker cannot drain the fixed garrison");
    reset();*reinterpret_cast<unsigned *>(sortie_city+0x3C)=10000;
    unsigned capture_command[30];sortie_command(nullptr,goal,first,7,6000,capture_command);
    unsigned original_capture[30];memcpy(original_capture,capture_command,sizeof(original_capture));
    Obj parked=sortie_issue(capture_command,1);
    check(valid(parked) && sortie_last_command[13]==4 && sortie_last_command[14]==5 &&
          sortie_last_command[15]==1 && sortie_last_command[2]==6000,
        "formation seven castle departure retains native assault and is not parked or capped");
    check(!memcmp(original_capture,capture_command,sizeof(original_capture)) &&
          !progress[army_id(parked)].regional_worker,
        "formation alone never changes a native castle assault into a capture worker");
    reset();*reinterpret_cast<unsigned *>(sortie_city+0x3C)=10000;put16(sortie_city,0x3A,48400);
    check(valid(sortie_issue(capture_command,1)) && sortie_issued==1,
        "formation seven no longer has a mod-specific source parking requirement");
    put16(sortie_city,0x3A,22050);
    reset();*reinterpret_cast<unsigned *>(sortie_city+0x3C)=10000;*reinterpret_cast<unsigned *>(goal+0x3C)=9999;
    Obj solo=campaign_paid_single(sortie_city,goal,48400,8000,false);
    check(valid(solo) && sortie_issued==1 && word(solo,0x16)==6000 && dword(sortie_city,0x3C)==4000,
        "weak city gets a single native departure without the twenty thousand cohort gate");
    check(solo && progress[army_id(solo)].siege_city==1 && solo[0x37]==4 && solo[0x38]==5 && word(solo,0x3A)==1,
        "weak-city solo attack retains a typed city goal instead of a regional capture detour");
    reset();*reinterpret_cast<unsigned *>(sortie_city+0x3C)=4000;
    check(!campaign_paid_single(sortie_city,goal,48400,8000,false) && sortie_issued==0,
        "weak city does not override the four thousand garrison floor");
    // local174: the cap is for a female 응원/악주 holder under 통솔 60 only.
    const unsigned short first_trait=word(first,0x118);const unsigned char first_lead=first[0xEC];
    reset();*reinterpret_cast<unsigned *>(sortie_city+0x3C)=10000;first[0xA9]=1;put16(first,0x118,96);first[0xEC]=50;
    unsigned cmd[30];sortie_command(nullptr,goal,first,1,6000,cmd);
    Obj woman=sortie_issue(cmd,1);
    check(valid(woman) && word(woman,0x16)==1000 && cmd[2]==6000 && dword(sortie_city,0x3C)==9000,
        "automatic female 응원 departure under 통솔 60 is capped at one thousand without modifying the caller command");
    reset();*reinterpret_cast<unsigned *>(sortie_city+0x3C)=10000;first[0xEC]=60;
    Obj strong=sortie_issue(cmd,1);
    check(valid(strong) && word(strong,0x16)==6000,"female 응원 holder with 통솔 60 leaves with the full command");
    put16(first,0x118,first_trait);first[0xEC]=first_lead;
    reset();Obj saved_root=root;
    Obj ownforce=table(0xDF30,2,51);Obj formations[21]={};for(unsigned i=1;i<=20;++i)formations[i]=table(0x77428,i,20);
    root=static_cast<Obj>(calloc(1,0x90000));putptr(image,0x2780F60,root);putptr(root,0x871E8,player);
    slot(0xDF30,2,ownforce);slot(0xE0D0,2,sortie_district);
    for(unsigned i=1;i<=20;++i)slot(0x77428,i,formations[i]);
    for(Obj person:sortie_people)slot(0x158,word(person,0x10),person);
    Obj actor=object(59);army_ids[actor]=59;actor[0x150]=2;put16(actor,0x12,240);put16(actor,0x16,6000);put16(actor,0x2A,22050);
    Obj commander=object(240);commander[0xE0]=2;slot(0x158,240,commander);slot(0x7E838,59,actor);
    Obj home_area=object(10),neighbor=object(12),target_area=object(13);
    put16(home_area,0x3A,22050);put16(home_area,0x56,12);home_area[0x66]=1;home_area[0x34]=1;
    put16(neighbor,0x3A,22060);put16(neighbor,0x56,13);neighbor[0x66]=1;
    put16(target_area,0x3A,22074);put16(target_area,0x56,12);target_area[0x66]=1;target_area[0x34]=1;
    slot(0x6CAF0,10,home_area);slot(0x6CAF0,12,neighbor);slot(0x6CAF0,13,target_area);
    for(unsigned y=96;y<=105;++y)for(unsigned x=45;x<=76;++x) {
        unsigned h=y*220+x;Obj tile=object(h);tile[0x14]=x<56?2:1;put16(tile,0x12,x<56?10:x<72?12:13);slot(0xE270,h,tile);
    }
    campaign_priority_tests(actor,home_area,neighbor,target_area);
    helm_way_tests();
    retake_errand_tests();
    helm_crew_tests(first,reset);
    auto saved_force=campaign_departure_force[2],saved_city=campaign_departure_city[2];
    campaign_departure_force[2]={};campaign_departure_city[2]={};first[0xA9]=0;
    *reinterpret_cast<unsigned *>(sortie_city+0x3C)=28000;*reinterpret_cast<unsigned *>(goal+0x3C)=9999;
    campaign_proactive_departures(actor);
    check(sortie_issued>2 && progress[60].regional_worker && word(table(0x7E838,60,500),0x16)==1000 && sortie_groups[150].active,
        "one AI callback issues a home worker and a real siege cohort even when the target has under ten thousand");
    unsigned issued=sortie_issued;campaign_proactive_departures(actor);
    check(sortie_issued==issued,"repeated callbacks cannot duplicate periodic city departures in the same turn");
    reset();campaign_departure_force[2]={};campaign_departure_city[2]={};sortie_groups[150]={};
    *reinterpret_cast<unsigned *>(sortie_city+0x3C)=28000;*reinterpret_cast<unsigned *>(goal+0x3C)=10000;
    campaign_proactive_departures(actor);
    check(sortie_issued>2 && sortie_groups[150].active && dword(sortie_city,0x3C)==4000,
        "twenty-eight thousand city also proactively forms a real paid cohort and preserves four thousand");
#ifdef BASE_ROSTER_TEST
    {   // baseid-10: the kinds of the numbers (base_roster.h), with and without new bases
        unsigned char kinds[256]={};kinds[62]=6;kinds[127]=5;uint32_t last=127;
        const San14BaseRosterV1 roster={sizeof(roster),kinds,&last};
        check(!base_roster::extended() && base_roster::last()==61 && base_roster::last_city()==51 && base_roster::city(51) && base_roster::gate(52) && base_roster::gate(61) && !base_roster::base(0) && !base_roster::base(62) && !base_roster::base(127),"without new bases the numbers are the original's");
        base_roster::test_table()=&roster;
        check(base_roster::extended() && base_roster::last_city()==127 && base_roster::gate(62) && !base_roster::city(62) && !base_roster::base(63) && base_roster::city(127) && !base_roster::base(128),"a new gate and a new city have their kinds");
        base_roster::test_table()=nullptr;
    }
#endif
    sortie_groups[150]={};campaign_departure_force[2]=saved_force;campaign_departure_city[2]=saved_city;
    root=saved_root;putptr(image,0x2780F60,root);
    reset();first[0xA9]=female;put16(first,0xE2,home);
    *reinterpret_cast<unsigned *>(sortie_city+0x3C)=stock;*reinterpret_cast<unsigned *>(goal+0x3C)=enemy;
    std::copy(saved_progress.begin(),saved_progress.end(),progress);functions=saved_functions;fixture_day=day;
}
