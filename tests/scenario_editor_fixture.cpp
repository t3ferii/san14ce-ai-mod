// Mock check of the scenario editor model (src/scenario_editor_model.h) on a fake world. Not an in-game check.
#include "../src/scenario_editor_model.h"
#include "../src/scenario_editor_search.h"
#include "../src/scenario_editor_names.h"
#include <stdio.h>
#include <stdlib.h>
#include <memory>
using namespace sedit;
static int failures=0,checks=0;
#define CHECK(c) do{++checks;if(!(c)){++failures;printf("FAIL %s:%d %s\n",__FILE__,__LINE__,#c);}}while(0)
struct Fake {
    std::vector<uint8_t> root=std::vector<uint8_t>(0x90000,0);   // v7: the geo table is at +0x85990
    std::vector<std::unique_ptr<uint8_t[]>> objects;
    uint8_t *make(unsigned table,unsigned id,size_t size=0x200) {
        objects.emplace_back(new uint8_t[size]());uint8_t *o=objects.back().get();
        *reinterpret_cast<uint8_t **>(root.data()+table+static_cast<size_t>(id)*8)=o;return o;
    }
    World world() {return World{root.data(),nullptr};}
};
static uint8_t *P(Fake &f,unsigned id) {return person_num(f.world(),id);}
// Two forces: force 1 (ruler 10, corps 1 order 1 + corps 2 order 2, bases 1 and 52), force 2 (ruler 20, corps 3, base 2).
static void build(Fake &f) {
    for(unsigned h=0;h<HexCount;++h) {uint8_t *x=f.make(off::HexTable,h,0x40);field<uint8_t>(x,off::HexTerrain)=1;field<uint16_t>(x,off::HexArea)=h<100?1:2;}
    for(unsigned a=1;a<=3;++a)f.make(off::AreaTable,a,0x100);
    field<uint16_t>(area_at(f.world(),1),off::AreaTiles)=100;field<uint16_t>(area_at(f.world(),2),off::AreaTiles)=static_cast<uint16_t>(HexCount-100);
    field<uint8_t>(area_at(f.world(),1),off::AreaInitialForce)=1;field<uint8_t>(area_at(f.world(),2),off::AreaInitialForce)=2;
    for(unsigned id=1;id<=MaxForce;++id)f.make(off::ForceTable,id,0x200);
    for(unsigned id=1;id<=MaxCorps;++id)f.make(off::CorpsTable,id,0x40);
    for(unsigned id=0;id<=MaxPerson;++id) {   // v4 fields reach +0x139; v5: number = slot here, the +0x158 table points at it
        uint8_t *p=f.make(off::PersonTable,id,0x200);field<uint16_t>(p,off::PersonNumber)=static_cast<uint16_t>(id);
        if(id)*reinterpret_cast<uint8_t **>(f.root.data()+off::PersonNumbers+static_cast<size_t>(id)*8)=p;
    }
    for(unsigned id=1;id<=MaxBuilding;++id)f.make(off::BuildingTable,id,0x40);
    for(unsigned id=1;id<FirstGate;++id)f.make(off::CityTable,id,0x100);
    for(unsigned i=0;i<11;++i) {uint8_t *g=f.make(off::GateTable,i,0x100);field<uint8_t>(g,off::GateNumber)=static_cast<uint8_t>(i);}   // local378: like the game, +0x10 = table index 1..10, #0 empty
    World w=f.world();
    field<uint16_t>(force_at(w,1),off::ForceRuler)=10;field<uint16_t>(force_at(w,2),off::ForceRuler)=20;
    field<uint8_t>(force_at(w,2),off::ForceFriendBase+1)=80;field<uint8_t>(force_at(w,2),off::ForceAllianceBase+1)=1;
    auto corps=[&](unsigned s,unsigned force,unsigned order,unsigned leader){uint8_t *c=corps_at(w,s);field<uint8_t>(c,off::CorpsForce)=static_cast<uint8_t>(force);field<uint8_t>(c,off::CorpsOrder)=static_cast<uint8_t>(order);field<uint16_t>(c,off::CorpsLeader)=static_cast<uint16_t>(leader);};
    corps(1,1,1,10);corps(2,1,2,11);corps(3,2,1,20);
    auto base=[&](unsigned b,unsigned slot,unsigned gov){uint8_t *o=base_at(w,b);field<uint8_t>(o,off::BaseCorps)=static_cast<uint8_t>(slot);field<uint16_t>(o,off::BaseGovernor)=static_cast<uint16_t>(gov);field<uint8_t>(o,off::BaseMorale)=70;field<uint16_t>(o,off::BaseDurabilityCap)=5000;
        uint8_t *bd=building_at(w,b);field<uint8_t>(bd,off::BuildingOwner)=static_cast<uint8_t>(corps_force(w,slot));field<uint16_t>(bd,off::BuildingDurability)=3000;};
    base(1,1,12);base(52,2,11);base(2,3,20);
    field<uint8_t>(building_at(w,100),off::BuildingOwner)=1;
    auto person=[&](unsigned id,unsigned slot,unsigned st,unsigned home,unsigned loc){uint8_t *p=person_num(w,id);field<uint8_t>(p,off::PersonCorps)=static_cast<uint8_t>(slot);field<uint8_t>(p,off::PersonStatus)=static_cast<uint8_t>(st);
        field<uint16_t>(p,off::PersonHome)=static_cast<uint16_t>(home);field<uint16_t>(p,off::PersonLocation)=static_cast<uint16_t>(loc);field<uint8_t>(p,off::PersonLoyalty)=90;field<uint8_t>(p,off::PersonPost)=1;};
    person(10,1,StRuler,1,1);person(11,2,StViceroy,52,52);person(12,1,StGovernor,1,1);person(13,1,StPlain,1,70);person(14,2,StPlain,52,52);
    person(20,3,StRuler,2,2);person(21,3,StPlain,2,2);person(30,0,StFree,0,600);
}
static void test_text() {
    EditSet s;s.name=L"조조 독주 시험";s.base=3;
    CHECK(s.put({OpKind::Terrain,500,5,0}));CHECK(s.put({OpKind::Terrain,500,8,0}));CHECK(s.ops.size()==1 && s.ops[0].b==8);
    CHECK(!s.put({OpKind::Terrain,500,16,0}));CHECK(!s.put({OpKind::Terrain,HexCount,1,0}));
    CHECK(s.put({OpKind::HexArea,501,3,0}));CHECK(s.put({OpKind::AreaBase,3,5,0}));CHECK(!s.put({OpKind::AreaBase,3,52,0}));   // local378: an area home is a city (242340 clamps to 0..0x33)
    CHECK(s.put({OpKind::PersonMove,21,1,1}));CHECK(s.put({OpKind::PersonKill,21,0,0}));CHECK(s.count(false)==2 && s.ops.back().kind==OpKind::PersonKill);   // structural ops keep their order
    CHECK(s.put({OpKind::ForceAbsorb,2,1,0}));CHECK(!s.put({OpKind::ForceAbsorb,2,2,0}));CHECK(s.put({OpKind::CorpsMerge,2,0,0}));
    std::string text=serialize(s);EditSet back;unsigned skipped=9;
    CHECK(parse(text,back,&skipped));CHECK(skipped==0);CHECK(back.name==s.name);CHECK(back.base==3);CHECK(back.ops.size()==s.ops.size());
    for(size_t i=0;i<back.ops.size() && i<s.ops.size();++i)CHECK(back.ops[i].kind==s.ops[i].kind && back.ops[i].a==s.ops[i].a && back.ops[i].b==s.ops[i].b && back.ops[i].c==s.ops[i].c);
    std::string crlf="\xEF\xBB\xBF" "san14-scenario-edit 1\r\nname x\r\nbogus 1 2 3\r\nterrain 7 16 0\r\nterrain 7 13 0\r\n";
    CHECK(parse(crlf,back,&skipped));CHECK(skipped==2);CHECK(back.ops.size()==1 && back.ops[0].b==13);
    CHECK(!parse("not an edit set\n",back));
    CHECK(s.remove(OpKind::PersonMove,21));CHECK(s.find(OpKind::PersonKill,21) && s.find(OpKind::PersonKill,21)->kind==OpKind::PersonKill);
}
static void test_geometry() {
    unsigned n[6];
    CHECK(hex_neighbors(0,n)==3);CHECK(hex_neighbors(220*5+6,n)==6);
    CHECK(hex_disc(220*50+50,1).size()==7);CHECK(hex_disc(220*50+51,1).size()==7);CHECK(hex_disc(220*50+50,2).size()==19);CHECK(hex_disc(0,0).size()==1);
    // even column 50 at row 50: neighbour below-right is (51,51), odd column 51: above-right is (52,49)
    unsigned c=hex_neighbors(220*50+50,n);bool found=false;for(unsigned i=0;i<c;++i)if(n[i]==220*51+51)found=true;CHECK(found);
    c=hex_neighbors(220*50+51,n);found=false;for(unsigned i=0;i<c;++i)if(n[i]==220*49+52)found=true;CHECK(found);
}
static void test_map() {
    Fake f;build(f);World w=f.world();
    field<uint8_t>(hex_at(w,600),off::HexTerrain)=16;field<uint16_t>(hex_at(w,600),off::HexFacility)=1;
    f.make(off::ArmyTable,7,0x40);field<uint16_t>(entry(w,off::ArmyTable,7),off::ArmyCell)=601;
    EditSet s;s.put({OpKind::Terrain,599,13,0});s.put({OpKind::Terrain,601,5,0});
    Op city={OpKind::Terrain,600,5,0};
    CHECK(!apply_map_op(w,city,false));
    Counts live=apply_map(w,s,true);CHECK(live.applied==1 && live.refused==1);
    CHECK(field<uint8_t>(hex_at(w,599),off::HexTerrain)==13);CHECK(field<uint8_t>(hex_at(w,601),off::HexTerrain)==1);
    Counts load=apply_map(w,s,false);CHECK(load.applied==2 && load.refused==0);CHECK(field<uint8_t>(hex_at(w,601),off::HexTerrain)==5);
    EditSet a;a.put({OpKind::HexArea,10,2,0});a.put({OpKind::HexArea,11,3,0});a.put({OpKind::AreaBase,3,5,0});a.put({OpKind::AreaBase,2,40,0});
    Counts c=apply_map(w,a,true);CHECK(c.applied==4 && c.refused==0);
    CHECK(field<uint16_t>(hex_at(w,10),off::HexArea)==2);CHECK(field<uint16_t>(area_at(w,1),off::AreaTiles)==98);
    CHECK(field<uint16_t>(area_at(w,2),off::AreaTiles)==HexCount-99);CHECK(field<uint16_t>(area_at(w,3),off::AreaTiles)==1);
    CHECK(field<uint8_t>(area_at(w,3),off::AreaHomeBase)==5);
    CHECK(field<uint8_t>(area_at(w,3),off::AreaInitBase)==5 && field<uint8_t>(area_at(w,2),off::AreaInitBase)==40);   // local378: the rebuild copies +0x34 into +0x35
    c=apply_map(w,a,true);CHECK(c.applied==4);CHECK(field<uint16_t>(area_at(w,1),off::AreaTiles)==98);
    Op missing={OpKind::HexArea,12,4,0};CHECK(!apply_map_op(w,missing,true));
    // local378: gate base n = gate table entry n-51 (+0x10 = 1..10); #0 is the empty gate and never a base
    CHECK(base_at(w,52)==entry(w,off::GateTable,1) && base_at(w,61)==entry(w,off::GateTable,10) && !base_at(w,62));
    for(unsigned b=FirstGate;b<=MaxBase;++b)CHECK(base_at(w,b)!=entry(w,off::GateTable,0));
}
static void test_disband() {
    Fake f;build(f);World w=f.world();EditSet s;s.put({OpKind::ForceDisband,1,0,0});
    Counts c=apply_structure(w,s);CHECK(c.applied==1 && c.refused==0);
    CHECK(!force_alive(w,1));CHECK(field<uint8_t>(force_at(w,1),off::ForceRank)==EmptyRank);
    CHECK(field<uint8_t>(force_at(w,1),off::ForceFriendBase+1)==SelfFavor);CHECK(field<uint8_t>(force_at(w,1),off::ForceFriendBase+2)==EmptyFavor);
    CHECK(field<uint8_t>(force_at(w,2),off::ForceFriendBase+1)==EmptyFavor);CHECK(field<uint8_t>(force_at(w,2),off::ForceAllianceBase+1)==0);
    for(unsigned b:{1u,52u}) {uint8_t *o=base_at(w,b);CHECK(field<uint8_t>(o,off::BaseCorps)==0);CHECK(field<uint16_t>(o,off::BaseGovernor)==0);CHECK(field<uint8_t>(building_at(w,b),off::BuildingOwner)==0);CHECK(field<uint16_t>(building_at(w,b),off::BuildingDurability)==3000);CHECK(field<uint32_t>(o,off::BaseTroops)==0);}
    CHECK(field<uint8_t>(base_at(w,2),off::BaseCorps)==3);
    CHECK(field<uint8_t>(area_at(w,1),off::AreaInitialForce)==0);CHECK(field<uint8_t>(building_at(w,100),off::BuildingOwner)==0);
    for(unsigned id:{10u,11u,12u,13u,14u}) {CHECK(field<uint8_t>(P(f,id),off::PersonStatus)==StFree);CHECK(field<uint8_t>(P(f,id),off::PersonCorps)==0);CHECK(field<uint8_t>(P(f,id),off::PersonPost)==FreePost);}
    CHECK(field<uint16_t>(P(f,13),off::PersonLocation)==1);
    CHECK(corps_force(w,1)==0 && corps_force(w,2)==0 && corps_force(w,3)==2);
    CHECK(field<uint8_t>(P(f,21),off::PersonStatus)==StPlain);
    c=apply_structure(w,s);CHECK(c.refused==1);
}
static void test_absorb() {
    Fake f;build(f);World w=f.world();EditSet s;s.put({OpKind::ForceAbsorb,1,2,0});
    Counts c=apply_structure(w,s);CHECK(c.applied==1);
    for(unsigned b:{1u,52u}) {uint8_t *o=base_at(w,b);CHECK(field<uint8_t>(o,off::BaseCorps)==3);CHECK(field<uint8_t>(building_at(w,b),off::BuildingOwner)==2);CHECK(field<uint16_t>(building_at(w,b),off::BuildingDurability)==5000);}
    CHECK(field<uint16_t>(base_at(w,1),off::BaseGovernor)==12);
    CHECK(field<uint8_t>(P(f,10),off::PersonStatus)==StPlain);CHECK(field<uint8_t>(P(f,11),off::PersonStatus)==StPlain);CHECK(field<uint8_t>(P(f,12),off::PersonStatus)==StGovernor);
    for(unsigned id:{10u,11u,12u,13u,14u})CHECK(field<uint8_t>(P(f,id),off::PersonCorps)==3);
    CHECK(field<uint8_t>(area_at(w,1),off::AreaInitialForce)==2);CHECK(field<uint8_t>(building_at(w,100),off::BuildingOwner)==2);
    CHECK(!force_alive(w,1));CHECK(force_alive(w,2));
}
static void test_corps_and_people() {
    Fake f;build(f);World w=f.world();EditSet s;
    s.put({OpKind::CorpsMerge,2,0,0});s.put({OpKind::CorpsMerge,1,0,0});
    s.put({OpKind::PersonMove,21,1,52});s.put({OpKind::PersonFree,12,0,0});s.put({OpKind::PersonKill,30,0,0});s.put({OpKind::PersonKill,10,0,0});
    s.put({OpKind::PersonMove,13,2,1});
    Counts c=apply_structure(w,s);
    CHECK(c.applied==5);CHECK(c.refused==2);
    CHECK(corps_force(w,2)==0);CHECK(field<uint8_t>(base_at(w,52),off::BaseCorps)==1);CHECK(field<uint8_t>(P(f,11),off::PersonStatus)==StPlain);CHECK(field<uint8_t>(P(f,11),off::PersonCorps)==1);
    CHECK(field<uint8_t>(P(f,21),off::PersonCorps)==1);CHECK(field<uint16_t>(P(f,21),off::PersonHome)==52);CHECK(field<uint16_t>(P(f,21),off::PersonLocation)==52);
    CHECK(field<uint8_t>(P(f,12),off::PersonStatus)==StFree);CHECK(field<uint16_t>(base_at(w,1),off::BaseGovernor)==0);
    CHECK(field<uint8_t>(P(f,30),off::PersonStatus)==StDead);CHECK(field<uint8_t>(P(f,10),off::PersonStatus)==StRuler);
    CHECK(field<uint8_t>(P(f,13),off::PersonCorps)==3);CHECK(field<uint16_t>(P(f,13),off::PersonHome)==2);
    CHECK(person_force(w,13)==2);CHECK(person_force(w,30)==0);
}
// v2 base owner op + live owner preview
static void test_base_owner() {
    Fake f;build(f);World w=f.world();
    field<uint8_t>(area_at(w,1),off::AreaHomeBase)=1;field<uint8_t>(area_at(w,2),off::AreaHomeBase)=2;field<uint8_t>(area_at(w,3),off::AreaHomeBase)=52;
    EditSet s;CHECK(s.put({OpKind::BaseOwner,52,2,0}));CHECK(s.put({OpKind::BaseOwner,1,2,0}));CHECK(s.put({OpKind::BaseOwner,2,1,0}));
    CHECK(!s.put({OpKind::BaseOwner,62,1,0}));CHECK(!s.put({OpKind::BaseOwner,1,52,0}));
    Counts c=apply_structure(w,s);
    CHECK(c.applied==1 && c.refused==2);   // 52 moves; 1 is force 1's ruler home; 2 is force 2's last base
    CHECK(base_force(w,52)==2);CHECK(field<uint8_t>(base_at(w,52),off::BaseCorps)==3);CHECK(field<uint16_t>(base_at(w,52),off::BaseGovernor)==0);
    CHECK(field<uint8_t>(building_at(w,52),off::BuildingOwner)==2);CHECK(field<uint16_t>(building_at(w,52),off::BuildingDurability)==5000);
    for(unsigned id:{11u,14u}) {CHECK(field<uint16_t>(P(f,id),off::PersonHome)==1);CHECK(field<uint16_t>(P(f,id),off::PersonLocation)==1);CHECK(person_force(w,id)==1);}
    CHECK(field<uint8_t>(P(f,11),off::PersonStatus)==StViceroy);
    CHECK(field<uint8_t>(area_at(w,3),off::AreaInitialForce)==2);
    CHECK(base_force(w,1)==1 && base_force(w,2)==2);
    CHECK(apply_base_owner(w,52,0));CHECK(base_force(w,52)==0);CHECK(field<uint8_t>(base_at(w,52),off::BaseMorale)==0);
    CHECK(field<uint8_t>(building_at(w,52),off::BuildingOwner)==0);CHECK(field<uint16_t>(building_at(w,52),off::BuildingDurability)==5000);   // v6: durability stays
    CHECK(apply_base_owner(w,52,0));   // already no owner
    CHECK(!apply_base_owner(w,52,9));  // force 9 has no ruler
    field<uint16_t>(hex_at(w,5),off::HexArea)=3;
    unsigned changed=recompute_owners(w);
    CHECK(changed==HexCount-1);   // area 1 cells -> 1, area 2 cells -> 2, the area 3 cell (base 52, no owner) stays 0
    CHECK(field<uint8_t>(hex_at(w,0),off::HexOwner)==1);CHECK(field<uint8_t>(hex_at(w,200),off::HexOwner)==2);CHECK(field<uint8_t>(hex_at(w,5),off::HexOwner)==0);
    CHECK(recompute_owners(w)==0);
    // click order is replay order: base 52 to force 2, then force 2 disbanded -> base 52 has no owner (a pass order would refuse the move)
    Fake g;build(g);World v=g.world();
    EditSet t;CHECK(t.put({OpKind::BaseOwner,52,2,0}));CHECK(t.put({OpKind::ForceDisband,2,0,0}));
    Counts d=apply_structure(v,t);CHECK(d.applied==2 && d.refused==0);CHECK(base_force(v,52)==0);CHECK(!force_alive(v,2));
}
static void test_scenario_file() {
    Scenario s;s.name=L"황건의 난 편집 1";s.intro=L"첫 줄\n둘째 줄 \\ 끝";s.base=1;s.base_check=0x0123456789ABCDEFull;
    s.edits.put({OpKind::Terrain,500,5,0});s.edits.put({OpKind::BaseOwner,52,2,0});s.edits.put({OpKind::PersonKill,21,0,0});
    std::string text=serialize_scenario(s);Scenario back;unsigned skipped=9;
    CHECK(text.find("\nintro 첫 줄\\n둘째 줄 \\\\ 끝\n")!=std::string::npos);
    CHECK(parse_scenario(text,back,&skipped));CHECK(skipped==0);
    CHECK(back.name==s.name);CHECK(back.intro==s.intro);CHECK(back.base==1);CHECK(back.base_check==s.base_check);
    CHECK(back.edits.ops.size()==3);CHECK(back.edits.base==1);CHECK(back.edits.name==s.name);
    CHECK(back.edits.find(OpKind::BaseOwner,52) && back.edits.find(OpKind::BaseOwner,52)->b==2);
    std::string crlf="\xEF\xBB\xBF" "san14-scenario 1\r\n# memo\r\nname 손으로 고친 이름\r\nbase 3\r\nbogus 1\r\nterrain 7 13 0\r\n";
    CHECK(parse_scenario(crlf,back,&skipped));CHECK(skipped==1);CHECK(back.name==L"손으로 고친 이름");CHECK(back.base==3);CHECK(back.edits.ops.size()==1);
    CHECK(!parse_scenario("san14-scenario 1\nname x\nbase 105\n",back));   // a base must be an original scenario
    CHECK(!parse_scenario("san14-scenario-edit 1\nname x\nbase 1\n",back));
    // header patch on a synthetic original header
    std::string h(0x300,'\0');h[0]=0x66;memcpy(&h[4],"SN14SCEXVER0001",15);h[HeaderNumberAt]=1;h[HeaderCategoryAt]=1;
    put_header_text(h,HeaderNameAt,NameChars,L"황건의 난");put_header_text(h,HeaderIntroAt,IntroChars,L"소개");
    CHECK(header_number(h)==1);CHECK(header_name(h)==L"황건의 난");CHECK(header_intro(h)==L"소개");
    std::string body_before=h.substr(HeaderSize);
    CHECK(patch_scenario_header(h,105,L"아주 긴 이름이 열여섯 글자를 넘어갑니다",L"새 소개"));
    CHECK(header_number(h)==105);CHECK(header_name(h).size()==NameChars);CHECK(header_intro(h)==L"새 소개");CHECK(h[HeaderCategoryAt]==1);
    CHECK(h[HeaderNameAt+2*NameChars]==0 && h[HeaderNameAt+2*NameChars+1]==0);
    CHECK(h.substr(HeaderSize)==body_before);
    CHECK(!patch_scenario_header(h,104,L"x",L"y"));CHECK(!patch_scenario_header(h,150,L"x",L"y"));
    std::string bad=h;bad[0]=0x5C;CHECK(!patch_scenario_header(bad,105,L"x",L"y"));CHECK(header_name(bad).empty());
    CHECK(file_check("a")!=file_check("b"));
    // v6 year / fact (header bytes; the body is compressed)
    h[HeaderYearAt]=static_cast<char>(194);h[HeaderYearAt+1]=0;h[HeaderFactAt]=1;
    CHECK(header_year(h)==194 && header_fact(h)==1);
    CHECK(patch_scenario_header(h,105,L"n",L"i",200,0));CHECK(header_year(h)==200 && header_fact(h)==0);
    CHECK(patch_scenario_header(h,105,L"n",L"i"));CHECK(header_year(h)==200 && header_fact(h)==0);   // 0 / -1 keep them
    Scenario y;y.name=L"y";y.base=3;y.year=210;y.fact=0;Scenario yb;
    CHECK(parse_scenario(serialize_scenario(y),yb) && yb.year==210 && yb.fact==0);
    s.year=0;s.fact=-1;CHECK(serialize_scenario(s).find("\nyear ")==std::string::npos);
    CHECK(parse_scenario("san14-scenario 2\nname x\nbase 1\nyear 900\nfact 5\n",yb) && yb.year==0 && yb.fact==-1);
    // numbers
    std::vector<std::wstring> files={L"a.s14scn",L"b.s14scn",L"c.s14scn"};
    std::vector<unsigned> n=assign_numbers(files,{{107,L"b.s14scn"},{105,L"x.s14scn"},{200,L"c.s14scn"}});
    CHECK(n.size()==3 && n[0]==105 && n[1]==107 && n[2]==106);
    std::vector<std::wstring> many;for(unsigned i=0;i<46;++i)many.push_back(std::to_wstring(i));
    n=assign_numbers(many,{});CHECK(n[0]==FirstNumber && n[44]==LastNumber && n[45]==0);
    std::vector<std::pair<unsigned,std::wstring>> rows={{105,L"황건 편집.s14scn"},{120,L"b.s14scn"}};
    auto parsed=parse_numbers(serialize_numbers(rows));CHECK(parsed.size()==2 && parsed[0].first==105 && parsed[0].second==rows[0].second && parsed[1].first==120);
    CHECK(parse_numbers("junk\n105 a\n").empty());
    CHECK(auto_name(L"황건의 난",{L"황건의 난 편집 1"})==L"황건의 난 편집 2");
    CHECK(auto_name(L"열네글자가넘는아주긴시나리오이름",{}).size()==NameChars);
}
// v4 (2026-12-02): officer field ops and the new force op (text form, coalescing, ordered replay, the deferred split).
static void test_fields_and_new_force() {
    Fake f;build(f);World w=f.world();
    uint8_t *p=P(f,13);field<uint8_t>(p,0xEC)=70;field<uint8_t>(p,0xF2)=30;field<uint8_t>(p,0xED)=60;field<uint8_t>(p,0xF3)=7;
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldStat,95}));CHECK(field<uint8_t>(p,0xEC)==95 && field<uint8_t>(p,0xF2)==5);
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldStat+1,110}));CHECK(field<uint8_t>(p,0xED)==110 && field<uint8_t>(p,0xF3)==7);   // other relation kept
    CHECK(!apply_person_field(w,{OpKind::PersonFieldSet,13,FieldStat,0}));CHECK(!apply_person_field(w,{OpKind::PersonFieldSet,13,FieldStat,201}));
    // v8: 121..200 are valid ops; the written value is clamped to the live cap (120 without stats200, 200 with it)
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldStat,121}));CHECK(field<uint8_t>(p,0xEC)==120 && field<uint8_t>(p,0xF2)==0);
    live_stat_cap()=StatCapWide;
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldStat,150}));CHECK(field<uint8_t>(p,0xEC)==150 && field<uint8_t>(p,0xF2)==0);
    CHECK(person_field_max(*person_field(FieldStat))==200 && person_field_max(*person_field(FieldLoyalty))==255);
    live_stat_cap()=StatCapBase;
    CHECK(person_field_max(*person_field(FieldStat+4))==120);
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldStat,95}));CHECK(field<uint8_t>(p,0xEC)==95 && field<uint8_t>(p,0xF2)==5);
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldTrait+8,355}));CHECK(field<uint16_t>(p,0x128)==355);
    CHECK(!apply_person_field(w,{OpKind::PersonFieldSet,13,FieldTrait+8,356}));
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldTactic+9,200}));CHECK(field<uint8_t>(p,0x139)==200);
    CHECK(!apply_person_field(w,{OpKind::PersonFieldSet,13,7,1}));   // no such field
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldLoyalty,40}));CHECK(field<uint8_t>(p,off::PersonLoyalty)==40);
    // local408 내면: op value = s16 + 20; local409 field 61 renamed 정령 -> 건설
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldInner+1,5}));CHECK(field<int16_t>(p,0x16C)==-15);CHECK(read_person_field(p,*person_field(FieldInner+1))==5);
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldInner+9,40}));CHECK(field<int16_t>(p,0x17C)==20);
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldInner+11,40}));CHECK(field<int16_t>(p,0x180)==20);
    CHECK(!op_valid({OpKind::PersonFieldSet,13,FieldInner+1,41}));CHECK(person_field(FieldInner+11) && std::wcscmp(person_field(FieldInner+11)->label,L"건설")==0 && !person_field(FieldInner+12));
    // local409 공로·랭크·지휘병사/담당지역 선택지 (free choice, non-ruler only)
    CHECK(!person_field_allowed(w,10,FieldMerit) && !person_field_allowed(w,10,FieldMeritRank));   // ruler disallowed
    CHECK(person_field_allowed(w,13,FieldMerit) && person_field_allowed(w,30,FieldMeritRank) && person_field_allowed(w,30,FieldMeritTroops));
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldMeritRank,2}));CHECK(field<uint8_t>(p,off::PersonMeritRank)==2);
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldMerit,0}));CHECK(field<int16_t>(p,off::PersonMerit)==-1000);
    CHECK(read_person_field(p,*person_field(FieldMerit))==0);
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldMerit,3100}));CHECK(field<int16_t>(p,off::PersonMerit)==2100);
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldMerit,MeritEncodedMax}));CHECK(field<int16_t>(p,off::PersonMerit)==12000);
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldMeritTroops,3}));CHECK(field<uint8_t>(p,off::PersonMeritTroops)==3 && field<uint8_t>(p,off::PersonMeritArea)==0);
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldMeritArea,2}));CHECK(field<uint8_t>(p,off::PersonMeritArea)==2 && field<uint8_t>(p,off::PersonMeritTroops)==0);
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldMeritTroops,1}));CHECK(field<uint8_t>(p,off::PersonMeritTroops)==1 && field<uint8_t>(p,off::PersonMeritArea)==0);
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldMeritArea,0}));CHECK(field<uint8_t>(p,off::PersonMeritArea)==0 && field<uint8_t>(p,off::PersonMeritTroops)==1);
    CHECK(!op_valid({OpKind::PersonFieldSet,13,FieldMeritRank,7}) && !op_valid({OpKind::PersonFieldSet,13,FieldMerit,MeritEncodedMax+1}));
    CHECK(!op_valid({OpKind::PersonFieldSet,13,FieldMeritTroops,4}) && !op_valid({OpKind::PersonFieldSet,13,FieldMeritArea,4}));
    CHECK(!apply_person_field(w,{OpKind::PersonFieldSet,10,FieldLoyalty,40}));CHECK(!apply_person_field(w,{OpKind::PersonFieldSet,30,FieldLoyalty,40}));   // ruler, 재야
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,10,FieldAffinity,149}));CHECK(field<uint8_t>(P(f,10),0xBE)==149);   // a ruler's other fields
    EditSet s;
    CHECK(s.put({OpKind::PersonFieldSet,13,FieldStat,80}));CHECK(s.put({OpKind::PersonFieldSet,13,FieldStat,81}));CHECK(s.ops.size()==1 && s.ops[0].c==81);
    CHECK(s.put({OpKind::PersonMove,13,2,2}));CHECK(s.put({OpKind::PersonFieldSet,13,FieldStat,82}));CHECK(s.ops.size()==3);   // not merged across the move
    CHECK(s.put({OpKind::PersonFieldSet,13,FieldLoyalty,30}));CHECK(s.ops.size()==4);
    CHECK(s.put({OpKind::NewForce,21,2,0}));CHECK(!s.put({OpKind::NewForce,21,0,0}));CHECK(s.put({OpKind::PersonFieldSet,21,FieldStat,90}));
    CHECK(first_deferred(s)==4);
    std::string text=serialize(s);EditSet back;unsigned skipped=9;
    CHECK(parse(text,back,&skipped) && skipped==0 && back.ops.size()==6 && back.ops[4].kind==OpKind::NewForce && back.ops[5].kind==OpKind::PersonFieldSet);
    Fake g;build(g);World v=g.world();
    Counts c=apply_structure(v,s,first_deferred(s));
    CHECK(c.applied==4 && c.refused==0);
    uint8_t *q=person_num(v,13);
    CHECK(field<uint8_t>(q,0xEC)==82);CHECK(field<uint8_t>(q,off::PersonLoyalty)==30);CHECK(corps_force(v,field<uint8_t>(q,off::PersonCorps))==2);   // move then fields
    CHECK(field<uint8_t>(person_num(v,21),0xEC)==0);   // after the new force: waits
    {   // local383: the live new force writes the base values 2DA030 changed right after the NewForce op; they are deferred and replay
        // after it, so a boost that differs on replay (a treasure applied before the rebuild) ends on the screen values.
        EditSet e;CHECK(e.put({OpKind::BaseFieldSet,3,BaseFieldMorale,85}));CHECK(e.put({OpKind::NewForce,21,3,0}));
        uint8_t *b3=base_at(v,3);field<uint32_t>(b3,0x3C)=6000;field<uint8_t>(b3,0x44)=85;
        const BaseValues before=read_base_values(v,3);
        field<uint32_t>(b3,0x3C)=8520;field<uint8_t>(b3,0x44)=92;   // what the live 2DA030 left
        const BaseValues after=read_base_values(v,3);
        CHECK(before.v[BaseFieldTroops]==6000 && after.v[BaseFieldMorale]==92);
        CHECK(put_base_changes(e,3,before,after)==2);
        CHECK(e.ops.size()==4 && first_deferred(e)==1);
        CHECK(e.ops[2].kind==OpKind::BaseFieldSet && e.ops[2].b==BaseFieldTroops && e.ops[2].c==8520);
        CHECK(e.ops[3].kind==OpKind::BaseFieldSet && e.ops[3].b==BaseFieldMorale && e.ops[3].c==92);
        CHECK(put_base_changes(e,3,after,after)==0 && e.ops.size()==4);   // nothing changed, nothing written
        for(size_t i=first_deferred(e)+1;i<e.ops.size();++i)CHECK(!map_level(e.ops[i].kind) && !load_level(e.ops[i]) && !treasure_op(e.ops[i].kind));   // deferred
        field<uint8_t>(b3,0x44)=93;   // the replayed 2DA030 with the treasure's 통솔
        for(size_t i=first_deferred(e)+1;i<e.ops.size();++i)CHECK(apply_structure_op(v,e.ops[i]));
        CHECK(field<uint8_t>(b3,0x44)==92 && field<uint32_t>(b3,0x3C)==8520);
        std::string t2=serialize(e);EditSet e2;CHECK(parse(t2,e2) && e2.ops.size()==4 && e2.ops[3].c==92);
        // a user edit of the same field right after replaces only the last written op (tail join)
        CHECK(e.put({OpKind::BaseFieldSet,3,BaseFieldMorale,70}));CHECK(e.ops.size()==4 && e.ops[3].c==70);
    }
    {   // local384: a gate the independence call moved to the new force sends the old force's governor / officers home
        Fake h;build(h);World x=h.world();
        std::vector<unsigned> before(MaxBase+1,0u);for(unsigned i=1;i<=MaxBase;++i)before[i]=base_force(x,i);
        CHECK(before[52]==1 && before[2]==2);
        uint8_t *gate=base_at(x,52),*p14=person_num(x,14);
        field<uint16_t>(gate,off::BaseGovernor)=14;field<uint8_t>(p14,off::PersonStatus)=StGovernor;field<uint16_t>(p14,off::PersonHome)=52;
        const unsigned ruler_home=field<uint16_t>(force_ruler(x,1),off::PersonHome);
        CHECK(ruler_home==1);
        field<uint8_t>(gate,off::BaseCorps)=static_cast<uint8_t>(main_corps(x,2));   // what 2D9A50 does to the base list
        CHECK(base_force(x,52)==2);
        unsigned expect=0;
        each_person(x,[&](unsigned,uint8_t *p) {
            const unsigned st=field<uint8_t>(p,off::PersonStatus);
            if(st>StRuler && st<=StPlain && person_force_of(x,p)==1 && (field<uint16_t>(p,off::PersonHome)==52 || field<uint16_t>(p,off::PersonLocation)==52))++expect;
        });
        CHECK(expect>=1 && rehome_after_new_force(x,before,2)==expect);
        CHECK(field<uint16_t>(p14,off::PersonLocation)==1 && field<uint16_t>(p14,off::PersonHome)==1);
        CHECK(field<uint8_t>(p14,off::PersonStatus)==StPlain && field<uint16_t>(gate,off::BaseGovernor)==0);
        CHECK(rehome_after_new_force(x,before,2)==0);   // nothing left to move
        CHECK(rehome_after_new_force(x,before,1)==0);   // bases that did not change to that force are left alone
    }
    EditSet none;CHECK(first_deferred(none)==0);
    // new force precondition: officer of the holding force standing in a base that is neither the ruler's home nor the last one
    Fake h;build(h);World u=h.world();
    CHECK(new_force_allowed(u,14,52));          // plain officer of force 1 in gate 52 (force 1 keeps base 1)
    CHECK(!new_force_allowed(u,12,1));          // ruler home
    CHECK(!new_force_allowed(u,21,2));          // force 2's last base
    CHECK(!new_force_allowed(u,13,52));         // stands elsewhere (location 70)
    CHECK(!new_force_allowed(u,11,52));         // corps leader
    CHECK(!new_force_allowed(u,30,1));          // 재야
    CHECK(!new_force_allowed(u,14,2));          // base of another force
}
// v5 (2026-12-03): officer numbers (a tribe ruler whose number is not his slot), version 1 conversion, relations, revive, years,
// ruler move + empty base, tribe extinction, the free-officer new force shape, trait / tactic definitions, searches.
static void tribe(Fake &f) {
    World w=f.world();
    uint8_t *p=person_slot(w,1500);field<uint16_t>(p,off::PersonNumber)=5001;
    *reinterpret_cast<uint8_t **>(f.root.data()+off::PersonNumbers+5001*8)=p;
    field<uint16_t>(force_at(w,46),off::ForceRuler)=5001;
    uint8_t *c=corps_at(w,4);field<uint8_t>(c,off::CorpsForce)=46;field<uint8_t>(c,off::CorpsOrder)=1;field<uint16_t>(c,off::CorpsLeader)=5001;
    uint8_t *b=base_at(w,47);field<uint8_t>(b,off::BaseCorps)=4;field<uint16_t>(b,off::BaseGovernor)=5001;
    field<uint8_t>(building_at(w,47),off::BuildingOwner)=46;
    field<uint8_t>(p,off::PersonCorps)=4;field<uint8_t>(p,off::PersonStatus)=StRuler;field<uint16_t>(p,off::PersonHome)=47;field<uint16_t>(p,off::PersonLocation)=47;
    uint8_t *q=person_num(w,41);field<uint8_t>(q,off::PersonCorps)=4;field<uint8_t>(q,off::PersonStatus)=StPlain;field<uint16_t>(q,off::PersonHome)=47;field<uint16_t>(q,off::PersonLocation)=47;
}
static void test_numbers() {
    Fake f;build(f);tribe(f);World w=f.world();
    CHECK(person_num(w,5001)==person_slot(w,1500));CHECK(person_num(w,1500)==nullptr);   // the +0x158 entry 1500 holds number 5001
    CHECK(force_ruler(w,46)==person_slot(w,1500));CHECK(person_force(w,5001)==46);
    std::vector<uint8_t *> index;CHECK(build_number_index(w,index)==MaxPerson);   // slot 0 has number 0
    World x=w;x.by_number=index.data();
    memset(f.root.data()+off::PersonNumbers,0,(MaxPersonNumber+1)*8);   // before the rebuild the table is not valid
    CHECK(person_num(w,5001)==nullptr);CHECK(person_num(x,5001)==person_slot(w,1500));CHECK(person_num(x,13)==person_slot(w,13));
    EditSet s;unsigned skipped=9;
    CHECK(parse("san14-scenario-edit 1\nname x\npersonkill 1500 0 0\npersonfield 13 0 90\nterrain 5 8 0\n",s,&skipped) && skipped==0 && s.legacy_slots);
    CHECK(convert_legacy(x,s)==1);CHECK(s.ops[0].a==5001 && s.ops[1].a==13 && !s.legacy_slots);CHECK(convert_legacy(x,s)==0);
    CHECK(serialize(s).rfind("san14-scenario-edit 2\n",0)==0);
    Scenario sc;CHECK(parse_scenario("san14-scenario 1\nname y\nbase 2\npersonkill 1500 0 0\n",sc) && sc.edits.legacy_slots);
    sc.edits.legacy_slots=false;CHECK(serialize_scenario(sc).rfind("san14-scenario 2\n",0)==0);
    Op big{OpKind::PersonKill,5001,0,0};CHECK(op_valid(big));Op over{OpKind::PersonKill,6001,0,0};CHECK(!op_valid(over));
}
static void test_people_v5() {
    Fake f;build(f);tribe(f);World w=f.world();
    EditSet s;
    CHECK(s.put({OpKind::PersonRelation,13,0,21}));CHECK(s.put({OpKind::PersonRelation,13,9,5001}));CHECK(s.put({OpKind::PersonRelation,13,0,14}));
    CHECK(s.ops.size()==2 && s.ops[0].c==14);   // keyed: same officer and slot replaces in place
    CHECK(!s.put({OpKind::PersonRelation,13,0,13}));CHECK(!s.put({OpKind::PersonRelation,13,RelSlots,14}));
    Counts c=apply_structure(w,s);CHECK(c.applied==2 && c.refused==0);
    CHECK(field<uint16_t>(P(f,13),off::PersonLikes)==14);CHECK(field<uint16_t>(P(f,13),off::PersonHates+2)==5001);
    // v11 family slots (부친·모친·배우자·의형제): +0xB4 / +0xB6 / +0xBA / +0xBC; only the sworn group may hold the officer's own number
    {EditSet r;
     CHECK(r.put({OpKind::PersonRelation,13,RelFather,21}));CHECK(r.put({OpKind::PersonRelation,13,RelSpouse,14}));CHECK(r.put({OpKind::PersonRelation,14,RelSpouse,13}));
     CHECK(r.put({OpKind::PersonRelation,14,RelSworn,14}));CHECK(r.put({OpKind::PersonRelation,13,RelSworn,14}));
     CHECK(!r.put({OpKind::PersonRelation,13,RelMother,13}));CHECK(!r.put({OpKind::PersonRelation,13,RelSlots,14}));
     Counts rc=apply_structure(w,r);CHECK(rc.applied==5 && rc.refused==0);
     CHECK(field<uint16_t>(P(f,13),off::PersonFather)==21 && field<uint16_t>(P(f,13),off::PersonSpouse)==14 && field<uint16_t>(P(f,14),off::PersonSpouse)==13);
     CHECK(field<uint16_t>(P(f,13),off::PersonSworn)==14 && field<uint16_t>(P(f,14),off::PersonSworn)==14);
     bool spouse=false,sworn=false,child=false;
     for(const BondRow &br:bonds_of(w,13)) {if(br.number==14 && br.kind==BondSpouse)spouse=true;if(br.number==14 && br.kind==BondSworn)sworn=true;}
     for(const BondRow &br:bonds_of(w,21))if(br.number==13 && br.kind==BondChild)child=true;
     CHECK(spouse && sworn && child);
     CHECK(relation_offset(RelFather)==off::PersonFather && relation_offset(RelSworn)==off::PersonSworn && relation_offset(15)==off::PersonHates+14);}
    // years for the dead, then revive
    uint8_t *d=P(f,40);field<uint8_t>(d,off::PersonStatus)=StDead;
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,40,FieldYear+2,260}));CHECK(field<uint16_t>(d,off::PersonDeath)==260);
    CHECK(!apply_person_field(w,{OpKind::PersonFieldSet,40,FieldStat,50}));   // other fields stay closed for the dead
    CHECK(apply_structure_op(w,{OpKind::PersonRevive,40,2,0}));CHECK(field<uint8_t>(d,off::PersonStatus)==StFree);
    CHECK(field<uint16_t>(d,off::PersonHome)==2 && field<uint16_t>(d,off::PersonLocation)==2 && field<uint8_t>(d,off::PersonPost)==FreePost);
    CHECK(!apply_structure_op(w,{OpKind::PersonRevive,13,2,0}));   // a serving officer is not revived
    // 빈 성으로: base 1 is force 1's ruler home -> the ruler moves to gate 52 first; base 2 is force 2's last; 47 is a tribe's
    unsigned to=9;
    CHECK(empty_base_check(w,1,to)==EmptyRulerHome && to==52);CHECK(empty_base_check(w,2,to)==EmptyLast);CHECK(empty_base_check(w,47,to)==EmptyTribe);
    CHECK(empty_base_check(w,3,to)==EmptyAlready);CHECK(empty_base_check(w,52,to)==EmptyOk);
    CHECK(new_force_base_ok(w,3) && new_force_base_ok(w,52) && !new_force_base_ok(w,1) && !new_force_base_ok(w,2));
    CHECK(apply_structure_op(w,{OpKind::RulerMove,1,52,0}));
    CHECK(field<uint16_t>(P(f,10),off::PersonHome)==52 && field<uint16_t>(base_at(w,52),off::BaseGovernor)==10 && field<uint8_t>(base_at(w,52),off::BaseCorps)==1);
    CHECK(empty_base_check(w,1,to)==EmptyOk);
    CHECK(apply_structure_op(w,{OpKind::BaseOwner,1,0,0}));CHECK(base_force(w,1)==0);
    CHECK(!apply_structure_op(w,{OpKind::RulerMove,1,2,0}));   // not a base of force 1
    // tribe extinction: members die, the city is left empty
    CHECK(apply_structure_op(w,{OpKind::ForceExtinct,46,0,0}));
    CHECK(!force_alive(w,46));CHECK(base_force(w,47)==0);CHECK(field<uint16_t>(base_at(w,47),off::BaseGovernor)==0);
    CHECK(field<uint8_t>(P(f,5001),off::PersonStatus)==StDead && field<uint8_t>(P(f,41),off::PersonStatus)==StDead);
    CHECK(empty_base_check(w,47,to)==EmptyAlready);
    // new force by a free officer in an empty base
    CHECK(!new_force_allowed(w,40,47));
    CHECK(apply_structure_op(w,{OpKind::PersonRevive,40,47,0}));   // a 재야 officer is moved to the base
    CHECK(field<uint8_t>(d,off::PersonStatus)==StFree && field<uint16_t>(d,off::PersonLocation)==47);
    CHECK(new_force_allowed(w,40,47));CHECK(!new_force_allowed(w,40,52));
    // searches
    field<uint16_t>(P(f,13),off::PersonTraits+6)=77;field<uint16_t>(P(f,21),off::PersonTraits)=77;
    std::vector<unsigned> h=trait_holders(w,77);CHECK(h.size()==2 && h[0]==13 && h[1]==21);CHECK(trait_holders(w,0).empty());
    field<uint16_t>(P(f,13),off::PersonFather)=10;field<uint16_t>(P(f,14),off::PersonFather)=10;field<uint16_t>(P(f,13),off::PersonSworn)=99;field<uint16_t>(P(f,12),off::PersonSworn)=99;
    field<uint16_t>(P(f,21),off::PersonLikes+4)=13;field<uint16_t>(P(f,13),off::PersonSpouse)=30;
    std::vector<BondRow> b=bonds_of(w,13);
    auto has=[&](unsigned n,unsigned k){for(const BondRow &r:b)if(r.number==n && r.kind==k)return true;return false;};
    CHECK(has(10,BondFather));CHECK(has(14,BondSibling));CHECK(has(12,BondSworn));CHECK(has(21,BondLikedBy));CHECK(has(14,BondLikes));
    CHECK(has(30,BondSpouse));CHECK(has(5001,BondHates));CHECK(!has(13,BondSibling));
    std::vector<BondRow> fb=bonds_of(w,10);bool child=false;for(const BondRow &r:fb)if(r.number==13 && r.kind==BondChild)child=true;CHECK(child);
}
static void test_definitions() {
    Fake f;build(f);World w=f.world();
    for(unsigned id=1;id<=MaxTrait;++id)f.make(off::TraitTable,id,0xE8);
    for(unsigned id=1;id<=MaxTactic;++id)f.make(off::TacticTable,id,0x90);
    EditSet s;
    CHECK(s.put({OpKind::TraitDef,5,1,static_cast<uint32_t>(-3000)}));CHECK(s.put({OpKind::TraitDef,5,2,21}));CHECK(s.put({OpKind::TraitDef,5,7,40}));
    CHECK(s.put({OpKind::TraitDef,5,8,static_cast<uint32_t>(-15)}));CHECK(s.put({OpKind::TraitDef,5,TraitFieldSelf,static_cast<uint32_t>(-1)}));
    CHECK(!s.put({OpKind::TraitDef,5,0,256}));CHECK(!s.put({OpKind::TraitDef,5,TraitFieldSelf,3}));CHECK(!s.put({OpKind::TraitDef,356,0,1}));
    CHECK(s.put({OpKind::TraitDef,5,2,22}));CHECK(s.ops.size()==5);   // keyed replace
    for(const Op &o:trait_name_ops(300,L"신개성이름길다"))CHECK(s.put(o));
    CHECK(s.put({OpKind::TacticDef,3,4,77}));CHECK(s.put({OpKind::TacticDef,3,TacticFieldMask,0x7E}));CHECK(!s.put({OpKind::TacticDef,3,TacticFieldMask,0x7F}));
    CHECK(!s.put({OpKind::TacticDef,3,0,256}));CHECK(!s.put({OpKind::TacticDef,201,0,1}));
    CHECK(load_level(s.ops[4]) && !load_level(s.ops[0]));
    Counts c=apply_structure(w,s);CHECK(c.applied==7 && c.refused==0);   // 4 trait fields + 3 name pairs; the self field and tactics wait for the DLL
    uint8_t *t=trait_at(w,5);
    CHECK(read_trait_field(t,1)==-3000);CHECK(field<int32_t>(t,0xA8)==-3000);CHECK(field<uint8_t>(t,0xAC)==22);CHECK(field<uint8_t>(t,0xBA)==40);CHECK(field<int16_t>(t,0xBC)==-15);
    CHECK(field<int16_t>(t,off::TraitSelf)==0);
    CHECK(trait_name(w,300)==L"신개성이름");
    CHECK(apply_trait_def(w,{OpKind::TraitDef,5,TraitFieldSelf,static_cast<uint32_t>(-1)}));CHECK(read_trait_field(t,TraitFieldSelf)==-1);
    CHECK(apply_tactic_plain(w,{OpKind::TacticDef,3,4,77}));CHECK(field<uint8_t>(tactic_at(w,3),0x66)==77);CHECK(read_tactic_field(tactic_at(w,3),4)==77);
    CHECK(apply_tactic_plain(w,{OpKind::TacticDef,3,7,9}));CHECK(field<uint8_t>(tactic_at(w,3),0x69)==9);
    CHECK(apply_tactic_plain(w,{OpKind::TacticDef,3,TacticFieldMask,0x7E}));CHECK(field<uint32_t>(tactic_at(w,3),0x6C)==0x7E);
    CHECK(tactic_code_entry(0)==1 && tactic_code_key(0)==7 && tactic_code_entry(3)==4 && tactic_code_key(3)==1 && tactic_code_entry(5)==6 && tactic_code_key(5)==3 && tactic_code_entry(7)==8 && tactic_code_key(7)==5);
    std::string text=serialize(s);EditSet back;unsigned skipped=9;
    CHECK(parse(text,back,&skipped) && skipped==0 && back.ops.size()==s.ops.size() && back.ops[0].c==static_cast<uint32_t>(-3000));
}
static void test_transfer_and_brush() {
    Fake f;build(f);World w=f.world();
    field<uint8_t>(area_at(w,1),off::AreaHomeBase)=1;field<uint8_t>(area_at(w,2),off::AreaHomeBase)=2;
    field<uint16_t>(building_at(w,1),off::BuildingCell)=0;field<uint8_t>(hex_at(w,0),off::HexTerrain)=16;   // base 1's own cell (a city)
    unsigned counts[MaxBase+1];count_base_hexes(w,counts);CHECK(counts[1]==100 && counts[2]==HexCount-100);
    field<uint16_t>(hex_at(w,50),off::HexFacility)=3;   // a facility cell never moves
    // row 0 is base 1 (a chain from its city at cell 0): only the far end can go without cutting the rest off, so it shrinks from 99
    std::vector<Op> ops=plan_transfer(w,1,2,5);
    CHECK(ops.size()==5);
    if(ops.size()==5) {CHECK(ops[0].a==99 && ops[1].a==98 && ops[2].a==97 && ops[4].a==95);for(const Op &o:ops)CHECK(o.kind==OpKind::HexArea && o.b==2);}
    for(const Op &o:ops)apply_map_op(w,o,false);
    count_base_hexes(w,counts);CHECK(counts[1]==95);
    std::vector<Op> rest=plan_transfer(w,1,2,90);CHECK(rest.size()==44);   // 94..51; the facility cell 50 holds the rest
    CHECK(plan_transfer(w,1,1,3).empty());CHECK(plan_transfer(w,1,2,0).empty());
    // natural brush: pairs come from the map; a new pair is never made
    Fake g;build(g);World v=g.world();
    const unsigned c0=220*100+100;std::vector<unsigned> rings;std::vector<unsigned> disc=hex_disc(c0,3,&rings);
    CHECK(disc.size()==37 && rings.size()==37 && rings[0]==0 && rings[36]==3);
    for(size_t i=0;i<disc.size();++i)field<uint8_t>(hex_at(v,disc[i]),off::HexTerrain)=static_cast<uint8_t>(rings[i]>=2?8:(rings[i]==1?9:10));
    PairTable pairs;learn_pairs(v,pairs);
    CHECK(pairs.seen[1][8] && pairs.seen[8][9] && pairs.seen[9][10] && !pairs.seen[1][9] && !pairs.seen[1][10] && !pairs.seen[10][10]);
    const unsigned c1=220*40+40;
    std::vector<Op> a=plan_natural(v,pairs,c1,4,0,7),b=plan_natural(v,pairs,c1,4,0,7);
    CHECK(!a.empty());CHECK(a.size()==b.size());
    for(const Op &o:a) {CHECK(o.kind==OpKind::Terrain && (o.b==8 || o.b==9 || o.b==10));apply_map_op(v,o,false);}
    bool fine=true;
    for(const Op &o:a) {unsigned n[6];const unsigned k=hex_neighbors(o.a,n);for(unsigned i=0;i<k;++i)if(!pairs.seen[o.b][field<uint8_t>(hex_at(v,n[i]),off::HexTerrain)])fine=false;}
    CHECK(fine);
    field<uint8_t>(hex_at(v,c1+2),off::HexTerrain)=16;   // a city cell is never painted
    for(const Op &o:plan_natural(v,pairs,c1,4,0,8))CHECK(o.a!=c1+2);
    {   // v9 outline and blend: counts, same seed = same ops, the edge wanders off the hex rings, no new pair, base cells stay
        Fake h;build(h);World u=h.world();
        for(size_t i=0;i<disc.size();++i)field<uint8_t>(hex_at(u,disc[i]),off::HexTerrain)=static_cast<uint8_t>(rings[i]>=2?8:(rings[i]==1?9:10));
        PairTable pt;learn_pairs(u,pt);
        CHECK(pt.count[8][9]>0 && pt.total[8]>=pt.count[8][9] && pair_freq(pt,1,1)>0.9 && pair_freq(pt,10,9)==1.0 && pair_freq(pt,30,1)==0.0);
        const unsigned c2=220*60+60;
        field<uint16_t>(hex_at(u,c2+1),off::HexFacility)=7;   // a base's own cell
        std::vector<unsigned> r2;const std::vector<unsigned> d2=hex_disc(c2,6,&r2);
        bool kept_inside=false,spilled=false,same=true,fine2=true,allowed=true,base_kept=true,any=false;
        for(uint32_t seed=1;seed<=24;++seed) {
            const std::vector<Op> p=plan_natural(u,pt,c2,4,0,seed),q=plan_natural(u,pt,c2,4,0,seed);
            same=same && p.size()==q.size();any=any || !p.empty();
            for(size_t i=0;i<p.size() && i<q.size();++i)same=same && p[i].a==q[i].a && p[i].b==q[i].b;
            std::vector<uint8_t> hit(d2.size(),0);
            for(const Op &o:p) {
                for(size_t i=0;i<d2.size();++i)if(d2[i]==o.a)hit[i]=1;
                allowed=allowed && (o.b==1 || o.b==3 || o.b==4 || o.b==5 || o.b==6 || o.b==8 || o.b==9 || o.b==10);
                base_kept=base_kept && o.a!=c2+1;
            }
            for(size_t i=0;i<d2.size();++i) {if(r2[i]==4 && !hit[i])kept_inside=true;if(r2[i]==5 && hit[i])spilled=true;}
            std::vector<uint8_t> old;for(const Op &o:p) {old.push_back(field<uint8_t>(hex_at(u,o.a),off::HexTerrain));apply_map_op(u,o,false);}
            for(const Op &o:p) {unsigned nb[6];const unsigned m=hex_neighbors(o.a,nb);for(unsigned i=0;i<m;++i)if(!pt.seen[o.b][field<uint8_t>(hex_at(u,nb[i]),off::HexTerrain)&31])fine2=false;}
            for(size_t i=p.size();i-->0;)field<uint8_t>(hex_at(u,p[i].a),off::HexTerrain)=old[i];
        }
        CHECK(any && same && fine2 && allowed && base_kept);
        CHECK(kept_inside && spilled);   // not a filled hex disc: some ring-4 cells stay, some ring-5 cells change
    }
    CHECK(hex_distance(220*50+50,220*51+51)==1);CHECK(hex_distance(220*50+50,220*50+53)==3);CHECK(hex_distance(5,5)==0);
}
// v6 (2026-12-03): base values, 등장 도시, empty base, treasures, formations, area transfer and adjacency, scenario info.
static void test_v6() {
    Fake f;build(f);World w=f.world();
    // base values: tail join, gate refuses gold, durability up to the cap
    EditSet s;
    CHECK(s.put({OpKind::BaseFieldSet,1,BaseFieldTroops,5000}));CHECK(s.put({OpKind::BaseFieldSet,1,BaseFieldTroops,6000}));CHECK(s.ops.size()==1 && s.ops[0].c==6000);
    CHECK(s.put({OpKind::BaseOwner,52,0,0}));CHECK(s.put({OpKind::BaseFieldSet,1,BaseFieldTroops,7000}));CHECK(s.ops.size()==3);   // not moved before other ops
    CHECK(!s.put({OpKind::BaseFieldSet,52,BaseFieldGold,10}));CHECK(s.put({OpKind::BaseFieldSet,52,BaseFieldTroops,10}));
    CHECK(!s.put({OpKind::BaseFieldSet,1,BaseFieldMorale,101}));
    CHECK(apply_base_field(w,{OpKind::BaseFieldSet,1,BaseFieldGold,1234}));CHECK(read_base_field(w,1,BaseFieldGold)==1234);
    CHECK(apply_base_field(w,{OpKind::BaseFieldSet,1,BaseFieldMorale,90}));CHECK(field<uint8_t>(base_at(w,1),off::BaseMorale)==90);
    CHECK(apply_base_field(w,{OpKind::BaseFieldSet,52,BaseFieldWounded,300}));CHECK(read_base_field(w,52,BaseFieldWounded)==300);
    CHECK(apply_base_field(w,{OpKind::BaseFieldSet,1,BaseFieldDurability,4000}));CHECK(read_base_field(w,1,BaseFieldDurability)==4000);
    CHECK(!apply_base_field(w,{OpKind::BaseFieldSet,1,BaseFieldDurability,6000}));   // cap 5000
    // empty base = original empty city: troops / wounded / morale 0, gold / food / durability stay
    CHECK(!apply_base_owner(w,52,0));   // local391: corps leader 11 lives there
    field<uint8_t>(base_at(w,3),off::BaseCorps)=1;field<uint16_t>(building_at(w,3),off::BuildingDurability)=3000;
    field<uint32_t>(base_at(w,3),off::BaseTroops)=800;field<uint32_t>(base_at(w,3),off::BaseGold)=55;field<uint8_t>(base_at(w,3),off::BaseMorale)=70;
    {uint8_t *p=P(f,15);field<uint8_t>(p,off::PersonCorps)=1;field<uint8_t>(p,off::PersonStatus)=StGovernor;field<uint16_t>(p,off::PersonHome)=3;field<uint16_t>(p,off::PersonLocation)=3;}
    field<uint16_t>(base_at(w,3),off::BaseGovernor)=15;
    CHECK(apply_base_owner(w,3,0));
    CHECK(read_base_field(w,3,BaseFieldTroops)==0 && field<uint8_t>(base_at(w,3),off::BaseMorale)==0 && field<uint32_t>(base_at(w,3),off::BaseGold)==55);
    CHECK(field<uint16_t>(base_at(w,3),off::BaseGovernor)==0 && field<uint8_t>(P(f,15),off::PersonStatus)==StFree && field<uint8_t>(P(f,15),off::PersonCorps)==0 &&
          field<uint16_t>(P(f,15),off::PersonHome)==3);   // local391: the base's officers become 재야 there, the governor is cleared
    // 등장 도시: only officers serving nobody
    field<uint8_t>(P(f,40),off::PersonStatus)=StUnfound;
    CHECK(apply_person_home(w,{OpKind::PersonHomeSet,40,2,0}));CHECK(field<uint16_t>(P(f,40),off::PersonHome)==2 && field<uint16_t>(P(f,40),off::PersonLocation)==2);
    CHECK(apply_person_home(w,{OpKind::PersonHomeSet,30,52,0}));CHECK(!apply_person_home(w,{OpKind::PersonHomeSet,21,1,0}));
    CHECK(s.put({OpKind::PersonHomeSet,40,2,0}));const size_t before=s.ops.size();CHECK(s.put({OpKind::PersonHomeSet,40,1,0}));CHECK(s.ops.size()==before && s.ops.back().b==1);
    // officer formation / policy fields
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,21,FieldFormation,0x7E}));CHECK(field<uint32_t>(P(f,21),0x12C)==0x3E);   // local402: six land formations -> the first five
    CHECK(!op_valid({OpKind::PersonFieldSet,21,FieldFormation,0x7F}));CHECK(!op_valid({OpKind::PersonFieldSet,21,FieldPrinciple,7}));
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,21,FieldPolicyLevel,5}));CHECK(field<uint16_t>(P(f,21),0x182)==5);
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,21,FieldPolicy,37}));CHECK(field<uint8_t>(P(f,21),0x14D)==37);
    // treasures
    for(unsigned id=1;id<=MaxTreasure;++id)f.make(off::TreasureTable,id,0x80);
    uint8_t *horse=treasure_at(w,1),*seal=treasure_at(w,123),*spare=treasure_at(w,201);
    field<uint8_t>(horse,off::TreasureKind)=11;field<uint8_t>(horse,off::TreasureState)=1;field<uint16_t>(horse,off::TreasureOwner)=10;field<uint8_t>(horse,off::TreasurePicture)=7;field<uint8_t>(horse,0x4F)=1;
    field<uint8_t>(seal,off::TreasureKind)=SealTreasure;field<uint8_t>(seal,off::TreasureState)=1;
    CHECK(free_treasure_slot(w)==201);
    CHECK(!op_valid({OpKind::TreasureSet,201,TreasureFieldKind,SealTreasure}));CHECK(!op_valid({OpKind::TreasureSet,201,TreasureFieldKind,0}));
    CHECK(!treasure_movable(w,201));   // an empty spare slot has no kind yet
    CHECK(apply_treasure_set(w,{OpKind::TreasureSet,201,TreasureFieldKind,11}));CHECK(apply_treasure_set(w,{OpKind::TreasureSet,201,TreasureFieldTemplate,1}));
    CHECK(field<uint8_t>(spare,off::TreasurePicture)==7 && field<uint8_t>(spare,0x4F)==1);
    for(const Op &o:treasure_name_ops(201,L"한혈보마이름"))CHECK(apply_treasure_name(w,o));
    CHECK(treasure_name(w,201)==L"한혈보마이름");CHECK(field<uint16_t>(spare,off::TreasureNameCopy)==L'한' && field<uint16_t>(spare,off::TreasureNameCopy+12)==0);
    // local378: the ops the panel sends (owner in c); local377 put the owner in b and op_valid refused every 주기 / 빼앗기
    CHECK(op_valid(treasure_give_op(201,21)) && treasure_give_op(201,21).c==21 && treasure_give_op(201,21).b==0);
    CHECK(op_valid(treasure_hide_op(1,2)) && treasure_hide_op(1,2).c==TreasureHidden+2);
    CHECK(!op_valid(Op{OpKind::TreasureOwner,201,21,0}));   // the local377 shape stays refused
    CHECK(treasure_movable(w,201));CHECK(apply_treasure_owner(w,treasure_give_op(201,21)));
    CHECK(field<uint8_t>(spare,off::TreasureState)==1 && field<uint16_t>(spare,off::TreasureOwner)==21);
    CHECK(apply_treasure_owner(w,treasure_hide_op(1,2)));
    CHECK(field<uint8_t>(horse,off::TreasureState)==2 && field<uint16_t>(horse,off::TreasureOwner)==0 && field<uint16_t>(horse,off::TreasureLocation)==2);
    CHECK(!apply_treasure_owner(w,{OpKind::TreasureOwner,123,0,21}));CHECK(!apply_treasure_set(w,{OpKind::TreasureSet,123,1,3}));   // 옥새
    CHECK(free_treasure_slot(w)==200);
    field<uint16_t>(building_at(w,2),off::BuildingCell)=300;CHECK(treasure_hide_area(w,21)==2);
    // treasure ops are applied before the rebuild even after a NewForce (the deferred split)
    Fake g;build(g);World v=g.world();for(unsigned id=1;id<=MaxTreasure;++id)g.make(off::TreasureTable,id,0x80);
    field<uint8_t>(treasure_at(v,5),off::TreasureKind)=1;field<uint8_t>(treasure_at(v,5),off::TreasureState)=2;
    EditSet t;t.put({OpKind::NewForce,21,2,0});t.put({OpKind::TreasureOwner,5,0,13});t.put({OpKind::PersonKill,13,0,0});
    Counts c=apply_structure(v,t,first_deferred(t));CHECK(c.applied==1);CHECK(field<uint16_t>(treasure_at(v,5),off::TreasureOwner)==13);CHECK(field<uint8_t>(P(g,13),off::PersonStatus)==StPlain);
    // formations
    for(unsigned id=0;id<=MaxFormation;++id)f.make(off::FormationTable,id,0xC8);
    CHECK(op_valid({OpKind::FormationDef,5,1,45}));CHECK(op_valid({OpKind::FormationDef,5,1,FormationCap}));CHECK(!op_valid({OpKind::FormationDef,5,1,FormationCap+1}));CHECK(!op_valid({OpKind::FormationDef,21,0,10}));CHECK(!op_valid({OpKind::FormationDef,5,4,0}));
    CHECK(apply_formation_plain(w,{OpKind::FormationDef,5,4,33}));CHECK(field<uint8_t>(formation_at(w,5),0x86)==33);
    CHECK(load_level({OpKind::FormationDef,5,4,33}) && keyed(OpKind::FormationDef));
    // area centre cells never move; area transfer from the border inward
    field<uint16_t>(area_at(w,1),off::AreaCenter)=0;field<uint16_t>(area_at(w,2),off::AreaCenter)=5000;
    CHECK(!apply_map_op(w,{OpKind::HexArea,0,2,0},false));CHECK(!apply_map_op(w,{OpKind::HexArea,5000,1,0},false));
    std::vector<Op> moves=plan_area_transfer(w,1,2,3);
    CHECK(moves.size()==3);if(moves.size()==3)CHECK(moves[0].a==99 && moves[1].a==98 && moves[2].a==97 && moves[0].b==2);
    CHECK(plan_area_transfer(w,1,1,3).empty());CHECK(plan_area_transfer(w,1,3,3).empty());   // area 3 touches nothing
    std::vector<unsigned> cells;count_area_cells(w,cells);CHECK(cells[1]==100 && cells[2]==HexCount-100);
    CHECK(area_name(w,1).empty());
    // adjacency: only what the edits changed; area 3 gets cell 150 (inside area 2), so 2 and 3 become neighbours, 1 and 3 do not
    field<uint16_t>(area_at(w,1),off::AreaAdjacent)=2;field<uint8_t>(area_at(w,1),off::AreaAdjMask)=0xFE;
    field<uint16_t>(area_at(w,2),off::AreaAdjacent)=1;field<uint16_t>(area_at(w,2),off::AreaAdjacent+2)=9;field<uint8_t>(area_at(w,2),off::AreaAdjMask)=0xFF;
    EditSet adj;adj.put({OpKind::HexArea,450,3,2});apply_map(w,adj,false);
    std::vector<Adjacency> next;std::vector<uint8_t> changed;
    CHECK(compute_adjacency(w,adj,next,changed)==2);
    CHECK(changed[2] && changed[3] && !changed[1]);
    CHECK(next[2].slot[0]==1 && next[2].slot[1]==9 && next[2].slot[2]==3);   // the designer's 9 stays (never touched by cells)
    CHECK(next[3].slot[0]==2 && (next[3].mask&1));
    CHECK(next[1].mask==0xFE);
    EditSet legacy;legacy.put({OpKind::HexArea,450,3,0});std::vector<Adjacency> n2;CHECK(compute_adjacency(w,legacy,n2,changed)==0);   // v5 op: original unknown
    write_adjacency(w,3,next[3]);CHECK(field<uint16_t>(area_at(w,3),off::AreaAdjacent)==2);
    CHECK(moves_cells(adj) && !moves_cells(s));
    // scenario info on the runtime CWorldData
    std::vector<uint8_t> wd(0x80,0);field<uint16_t>(wd.data(),off::WorldStartYear)=194;field<uint16_t>(wd.data(),off::WorldNowYear)=194;
    CHECK(patch_world_data(wd.data(),L"군웅할거 편집 1",200,194)==3);
    CHECK(field<uint16_t>(wd.data(),off::WorldStartYear)==200 && field<uint16_t>(wd.data(),off::WorldNowYear)==200);
    CHECK(field<uint16_t>(wd.data(),off::WorldName)==L'군' && field<uint16_t>(wd.data(),off::WorldName+16)==0);
    CHECK(patch_world_data(wd.data(),L"",210,194)==0);   // the years no longer hold the original: nothing
}
// v7 지역이점: op checks, the table walk (city -> 주 -> advantage), the description limit and the edit file round trip
static void test_geo() {
    Fake f;build(f);World w=f.world();
    CHECK(op_valid({OpKind::GeoDef,1,GeoFieldNeed,1}) && op_valid({OpKind::GeoDef,17,GeoFieldNeed,GeoNeedMax}));
    CHECK(!op_valid({OpKind::GeoDef,1,GeoFieldNeed,0}) && !op_valid({OpKind::GeoDef,1,GeoFieldNeed,GeoNeedMax+1}));
    CHECK(!op_valid({OpKind::GeoDef,0,1,1}) && !op_valid({OpKind::GeoDef,MaxGeo+1,1,1}) && !op_valid({OpKind::GeoDef,3,GeoFields,1}));
    CHECK(op_valid({OpKind::GeoDef,3,1,13}) && !op_valid({OpKind::GeoDef,3,2,14}) && op_valid({OpKind::GeoDef,3,4,255}) && !op_valid({OpKind::GeoDef,3,4,256}));
    CHECK(op_valid({OpKind::GeoDef,3,GeoFieldLook,17}) && !op_valid({OpKind::GeoDef,3,GeoFieldLook,0}) && !op_valid({OpKind::GeoDef,3,GeoFieldLook,18}));
    CHECK(load_level({OpKind::GeoDef,3,1,5}) && keyed(OpKind::GeoDef));
    for(unsigned id=1;id<=MaxGeo;++id)f.make(GeoTable,id,0xB8);
    for(unsigned st=0;st<=MaxState;++st) {uint8_t *o=f.make(StateTable,st,0x40);o[StateGeo]=static_cast<uint8_t>(st==4 || st==7?5:0);}
    for(unsigned b=1;b<FirstGate;++b)if(uint8_t *c=base_at(w,b))c[CityState]=static_cast<uint8_t>(b<=3?4:b<=5?7:1);
    CHECK(geo_city_count(w,5)==5 && geo_city_count(w,6)==0);
    uint8_t *g=geo_at(w,5);
    field<uint16_t>(g,GeoName)=0xACF5;field<uint16_t>(g,GeoName+2)=0xC7A5;CHECK(geo_name(w,5)==L"공장");
    CHECK(!geo_at(w,0) && !geo_at(w,MaxGeo+1) && state_at(w,MaxState) && !state_at(w,MaxState+1));
    // descriptions stay inside the 51 characters of the object and keep the first effect whole
    for(unsigned k1=0;k1<=names::GeoKinds;++k1)for(unsigned k2=0;k2<=names::GeoKinds;++k2) {
        int lo1=0,hi1=0,lo2=0,hi2=0;names::geo_value_range(k1,lo1,hi1);names::geo_value_range(k2,lo2,hi2);
        const std::wstring d=names::geo_description(k1,hi1,k2,hi2,GeoDescChars);
        CHECK(d.size()<=GeoDescChars);
        CHECK(d.compare(0,names::geo_effect_text(k1,hi1).size(),names::geo_effect_text(k1,hi1))==0 || names::geo_effect_text(k1,hi1).size()>GeoDescChars);
    }
    CHECK(names::geo_description(3,20,4,20,GeoDescChars).find(L"20%")!=std::wstring::npos);
    CHECK(names::geo_short_pair(13,0,12,30)==L"충성 유지, 봉록 −30%");CHECK(names::geo_short_pair(0,0,0,0)==L"효과 없음");
    EditSet s;s.put({OpKind::GeoDef,5,GeoFieldLook,9});s.put({OpKind::GeoDef,5,1,2});s.put({OpKind::GeoDef,5,3,4});s.put({OpKind::GeoDef,5,1,3});
    CHECK(s.ops.size()==3 && s.ops[1].c==3);   // keyed: the same field is replaced in place
    std::string text=serialize(s);EditSet back;unsigned skipped=9;
    CHECK(text.find("geo 5 5 9")!=std::string::npos);
    CHECK(parse(text,back,&skipped) && skipped==0 && back.ops.size()==3 && back.ops[0].kind==OpKind::GeoDef && back.ops[0].b==GeoFieldLook && back.ops[2].c==4);
}
// v8: 교역 특전 / 지역 인구·치안 / 성 규모 ops, and the verification model (probes, 기대값 표, integrity rules)
static uint32_t fake_dll(const World &,const Probe &p) {return p.kind==PrPerk?777u+p.target:ProbeMissing;}
static void test_v8() {
    Fake f;build(f);World w=f.world();
    // perks: cell range, keyed + load level, file word
    CHECK(op_valid({OpKind::PerkDef,0,0,120}) && op_valid({OpKind::PerkDef,9,0,100}) && !op_valid({OpKind::PerkDef,9,0,101}) && !op_valid({OpKind::PerkDef,PerkCells,0,1}));
    CHECK(!op_valid({OpKind::PerkDef,6,0,9}) && op_valid({OpKind::PerkDef,6,0,10}) && !op_valid({OpKind::PerkDef,0,1,120}));   // 전륜왕 ≥ 10, b = 0
    CHECK(keyed(OpKind::PerkDef) && load_level({OpKind::PerkDef,3,0,7}));
    for(unsigned i=0;i<PerkCells;++i)CHECK(op_valid({OpKind::PerkDef,i,0,perk_cell(i).original}));
    // area values: 인구 0..60000, 치안 0..100, keyed, scenario data (applied with the structure, not load level)
    CHECK(op_valid({OpKind::AreaFieldSet,1,AreaFieldPopulation,PopulationMax}) && !op_valid({OpKind::AreaFieldSet,1,AreaFieldPopulation,PopulationMax+1}));
    CHECK(op_valid({OpKind::AreaFieldSet,2,AreaFieldSecurity,100}) && !op_valid({OpKind::AreaFieldSet,2,AreaFieldSecurity,101}) && !op_valid({OpKind::AreaFieldSet,0,0,5}));
    CHECK(keyed(OpKind::AreaFieldSet) && !load_level({OpKind::AreaFieldSet,1,0,5}));
    CHECK(apply_area_field(w,{OpKind::AreaFieldSet,1,AreaFieldPopulation,45000}) && field<uint16_t>(area_at(w,1),off::AreaPopulation)==45000);
    CHECK(apply_area_field(w,{OpKind::AreaFieldSet,1,AreaFieldSecurity,95}) && read_area_field(w,1,AreaFieldSecurity)==95 && read_area_field(w,1,AreaFieldPopulation)==45000);
    EditSet a;a.put({OpKind::AreaFieldSet,2,AreaFieldSecurity,40});
    CHECK(apply_structure(w,a).applied==1 && read_area_field(w,2,AreaFieldSecurity)==40);
    // 규모: cities 1..4 at +0xB8, never a gate, never 0
    CHECK(op_valid({OpKind::BaseFieldSet,1,BaseFieldSize,4}) && !op_valid({OpKind::BaseFieldSet,1,BaseFieldSize,0}) && !op_valid({OpKind::BaseFieldSet,1,BaseFieldSize,5}));
    CHECK(!op_valid({OpKind::BaseFieldSet,52,BaseFieldSize,2}));
    CHECK(apply_base_field(w,{OpKind::BaseFieldSet,1,BaseFieldSize,3}) && field<uint8_t>(base_at(w,1),0xB8)==3 && read_base_field(w,1,BaseFieldSize)==3);
    CHECK(read_base_field(w,52,BaseFieldSize)==0);
    // file round trip of the new words
    EditSet s;s.put({OpKind::PerkDef,4,0,9});s.put({OpKind::AreaFieldSet,1,AreaFieldPopulation,30000});s.put({OpKind::BaseFieldSet,1,BaseFieldSize,4});s.put({OpKind::PerkDef,4,0,11});
    CHECK(s.ops.size()==3 && s.ops[0].c==11);
    std::string text=serialize(s);EditSet back;unsigned skipped=9;
    CHECK(text.find("perk 4 0 11")!=std::string::npos && text.find("areafield 1 0 30000")!=std::string::npos && text.find("basefield 1 6 4")!=std::string::npos);
    CHECK(parse(text,back,&skipped) && skipped==0 && back.ops.size()==3 && back.ops[1].kind==OpKind::AreaFieldSet && back.ops[0].kind==OpKind::PerkDef);
    // probes: what an edit decides; a structural op adds every base owner and force ruler
    EditSet e;e.put({OpKind::Terrain,7,3,0});e.put({OpKind::AreaFieldSet,1,AreaFieldSecurity,95});e.put({OpKind::PerkDef,2,0,9});
    std::vector<Probe> ps=probes_of(e);
    CHECK(ps.size()==3);
    e.put({OpKind::PersonMove,21,1,1});
    ps=probes_of(e);CHECK(ps.size()==3+3+MaxBase+2*MaxForce);
    field<uint8_t>(hex_at(w,7),off::HexTerrain)=3;
    CHECK(probe_value(w,{PrTerrain,0,7},fake_dll)==3 && probe_value(w,{PrAreaField,AreaFieldSecurity,1},fake_dll)==95 && probe_value(w,{PrPerk,0,2},fake_dll)==779);
    CHECK(probe_value(w,{PrPersonForce,0,21},fake_dll)==2 && probe_value(w,{PrBaseOwner,0,2},fake_dll)==2 && probe_value(w,{PrForceRuler,0,1},fake_dll)==10);
    CHECK(probe_value(w,{PrRulerLocation,0,2},fake_dll)==2 && probe_value(w,{PrAreaField,0,499},fake_dll)==ProbeMissing && probe_value(w,{PrFormation,0,1},nullptr)==ProbeMissing);
    std::vector<Expect> want;for(const Probe &p:ps)want.push_back({p,probe_value(w,p,fake_dll)});
    std::vector<Expect> read;CHECK(parse_expect(serialize_expect(want),read) && read.size()==want.size());
    bool same=read.size()==want.size();for(size_t i=0;same && i<read.size();++i)same=read[i].p==want[i].p && read[i].v==want[i].v;
    CHECK(same);CHECK(!parse_expect("perk 1 2 3\n",read));
    // fixed values: map cells and common data only, the last op of a probe wins
    EditSet x;x.put({OpKind::Terrain,7,3,0});x.put({OpKind::Terrain,7,5,0});x.put({OpKind::PerkDef,2,0,9});x.put({OpKind::AreaFieldSet,1,0,5});x.put({OpKind::TraitDef,4,0,3});
    std::vector<Expect> fixed;fixed_expect(x,fixed);
    CHECK(fixed.size()==2 && fixed[0].p.kind==PrTerrain && fixed[0].v==5 && fixed[1].p.kind==PrPerk && fixed[1].v==9);
    // integrity: the fake world breaks rule 1 (no home bases) and rule 7 (규모 0) until they are set
    IntegrityRule r[IntegrityRules];integrity(w,r);
    CHECK(r[0].total==HexCount && r[0].bad==0);
    CHECK(r[1].total==2 && r[1].bad==2);
    CHECK(r[2].total==6 && r[2].bad==0 && r[3].total==2 && r[3].bad==0 && r[4].bad==0 && r[5].total==3 && r[5].bad==0 && r[6].total==0);
    CHECK(r[7].bad==FirstGate-2 && r[7].first==0x1002);   // city 1 has 규모 3 now
    field<uint8_t>(area_at(w,1),off::AreaHomeBase)=1;field<uint8_t>(area_at(w,2),off::AreaHomeBase)=2;
    for(unsigned b=1;b<FirstGate;++b)field<uint8_t>(base_at(w,b),0xB8)=1;
    integrity(w,r);unsigned bad=0;for(unsigned k=0;k<IntegrityRules;++k)bad+=r[k].bad;
    CHECK(bad==0);
    field<uint16_t>(P(f,21),off::PersonLocation)=1;field<uint16_t>(hex_at(w,5),off::HexArea)=400;field<uint16_t>(force_at(w,2),off::ForceRuler)=21;
    integrity(w,r);
    CHECK(r[2].bad==1 && r[2].first==21 && r[2].detail==1);
    CHECK(r[0].bad==1 && r[0].first==5 && r[0].detail==400);
    CHECK(r[3].bad==1 && r[3].first==2 && r[3].detail==21);
    CHECK(r[8].total==MaxBase && r[8].bad==0 && r[9].total==MaxForce && r[9].bad==0);
    // local378 rules 8 and 9: gate 53 without a corps whose building names force 3 (dead) = the local377 「흡수」 state of gates 58..61
    field<uint8_t>(building_at(w,53),off::BuildingOwner)=3;
    integrity(w,r);
    CHECK(r[8].bad==1 && r[8].first==53 && r[8].detail==(3u<<8));
    CHECK(r[9].bad==1 && r[9].first==3 && r[9].detail==(1u<<8));
    // the game's check (World::valid) disagreeing with the ruler field is rule 9 too
    World g=w;g.valid=[](uint8_t *)->bool {return true;};
    field<uint8_t>(building_at(w,53),off::BuildingOwner)=0;
    integrity(g,r);
    CHECK(r[9].bad==MaxForce-2 && r[9].first==3 && r[9].detail==1);
}
// v10 (user 2026-12-04 「높이를 따로 지정할 수 있게」): a Terrain op's c = the cell's own height, signed, ±HeightMax, 0 in old files.
static void test_v10() {
    CHECK(op_valid({OpKind::Terrain,5,1,0}) && op_valid({OpKind::Terrain,5,1,as_word(HeightMax)}) && op_valid({OpKind::Terrain,5,1,as_word(-HeightMax)}));
    CHECK(!op_valid({OpKind::Terrain,5,1,as_word(HeightMax+1)}) && !op_valid({OpKind::Terrain,5,1,as_word(-HeightMax-1)}));
    CHECK(op_height({OpKind::Terrain,5,1,as_word(-350)})==-350 && op_height({OpKind::HexArea,5,1,as_word(-350)})==0 && HeightMax%HeightStep==0);
    EditSet s;s.name=L"높이";
    CHECK(s.put({OpKind::Terrain,7,14,as_word(-400)}) && s.put({OpKind::Terrain,8,1,as_word(250)}) && s.put({OpKind::Terrain,7,1,as_word(-400)}));
    CHECK(s.ops.size()==2 && s.ops[0].b==1 && op_height(s.ops[0])==-400);   // one op per cell, the height goes with it
    EditSet back;CHECK(parse(serialize(s),back) && back.ops.size()==2 && op_height(back.ops[0])==-400 && op_height(back.ops[1])==250);
    EditSet old;CHECK(parse("san14-scenario-edit 2\nname x\nbase 1\nterrain 9 1\n",old) && old.ops.size()==1 && op_height(old.ops[0])==0);
    Fake f;build(f);World w=f.world();
    uint8_t *h=hex_at(w,9);const uint8_t before=field<uint8_t>(h,off::HexTerrain);
    CHECK(apply_map_op(w,{OpKind::Terrain,9,before,as_word(300)},true) && field<uint8_t>(h,off::HexTerrain)==before);   // the height alone keeps the terrain
    // 「새로 저장」 names: the trailing number goes up from 2, the smallest free one, 16 characters
    CHECK(fork_name(L"반동탁연합 편집 1",{L"반동탁연합 편집 1"})==L"반동탁연합 편집 2");
    CHECK(fork_name(L"반동탁연합 편집 1",{L"반동탁연합 편집 1",L"반동탁연합 편집 2"})==L"반동탁연합 편집 3");
    CHECK(fork_name(L"조조 독주 시험",{L"조조 독주 시험"})==L"조조 독주 시험 2" && fork_name(L"2",{})==L"2 2" && fork_name(L"",{})==L" 2");
    const std::wstring longest=L"가나다라마바사아자차카타파하거너";   // 16
    CHECK(longest.size()==NameChars && fork_name(longest,{longest})==L"가나다라마바사아자차카타파하 2" && fork_name(longest,{}).size()<=NameChars);
    // local385 「제목이랑 파일이름 싱크」: which file names already fit the name, and the list number moving with a rename
    const std::wstring ext=L".s14scn";
    CHECK(file_fits_name(L"군웅할거 편집 1.s14scn",L"군웅할거 편집 1",ext) && file_fits_name(L"군웅할거 편집 1 (2).s14scn",L"군웅할거 편집 1",ext));
    CHECK(file_fits_name(L"Test.S14SCN",L"test",ext) && file_fits_name(L"a (12).s14scn",L"a",ext));
    CHECK(!file_fits_name(L"군웅할거 편집 1.s14scn",L"군웅할거 방금 수정",ext) && !file_fits_name(L"군웅할거 편집 12.s14scn",L"군웅할거 편집 1",ext));
    CHECK(!file_fits_name(L"a ().s14scn",L"a",ext) && !file_fits_name(L"a (x).s14scn",L"a",ext) && !file_fits_name(L"a.txt",L"a",ext) && !file_fits_name(L".s14scn",L"",ext));
    std::vector<std::pair<unsigned,std::wstring>> rows=parse_numbers(serialize_numbers({{105,L"관도대전 편집 1.s14scn"},{107,L"삼고초려 편집 1.s14scn"}}));
    CHECK(rename_number(rows,L"삼고초려 편집 1.s14scn",L"삼고초려 두번째편집.s14scn") && rows.size()==2 && rows[1].first==107 && rows[1].second==L"삼고초려 두번째편집.s14scn" && rows[0].second==L"관도대전 편집 1.s14scn");
    CHECK(!rename_number(rows,L"없음.s14scn",L"x.s14scn"));
    // the renamed file keeps 107 at the next scan; the other entries keep theirs
    const std::vector<unsigned> kept=assign_numbers({L"관도대전 편집 1.s14scn",L"삼고초려 두번째편집.s14scn",L"새 시나리오.s14scn"},rows);
    CHECK(kept.size()==3 && kept[0]==105 && kept[1]==107 && kept[2]==106);
}
// v9 (user 2026-12-04): force colour, diplomacy, colour slots, caps, gate cap, area build cap.
static void test_v9() {
    Fake f;build(f);World w=f.world();
    // force colour: 0..59, tail-joined, scenario data
    CHECK(op_valid({OpKind::ForceSet,1,ForceFieldColor,0}) && op_valid({OpKind::ForceSet,51,ForceFieldColor,59}) && !op_valid({OpKind::ForceSet,1,ForceFieldColor,60}));
    CHECK(!op_valid({OpKind::ForceSet,0,ForceFieldColor,3}) && !op_valid({OpKind::ForceSet,1,ForceFields,3}) && tail_joined(OpKind::ForceSet) && !keyed(OpKind::ForceSet));
    CHECK(apply_structure_op(w,{OpKind::ForceSet,2,ForceFieldColor,17}) && field<uint8_t>(force_at(w,2),off::ForceColor)==17 && read_force_field(w,2,ForceFieldColor)==17);
    // diplomacy: both sides; the alliance keeps bit 7 and raises 우호도 to 50
    CHECK(op_valid({OpKind::ForceDiplo,1,diplo_b(2,DiploFriend),200}) && !op_valid({OpKind::ForceDiplo,1,diplo_b(2,DiploFriend),201}));
    CHECK(op_valid({OpKind::ForceDiplo,1,diplo_b(2,DiploAlliance),48}) && !op_valid({OpKind::ForceDiplo,1,diplo_b(2,DiploAlliance),49}));
    CHECK(!op_valid({OpKind::ForceDiplo,1,diplo_b(1,DiploFriend),5}) && !op_valid({OpKind::ForceDiplo,1,diplo_b(0,DiploFriend),5}) && !op_valid({OpKind::ForceDiplo,1,diplo_b(2,2),5}));
    CHECK(apply_diplo(w,{OpKind::ForceDiplo,1,diplo_b(2,DiploFriend),20}));
    CHECK(read_diplo(w,1,2,DiploFriend)==20 && read_diplo(w,2,1,DiploFriend)==20);
    field<uint8_t>(force_at(w,2),off::ForceAllianceBase+1)=0x81;
    CHECK(apply_diplo(w,{OpKind::ForceDiplo,2,diplo_b(1,DiploAlliance),12}));
    CHECK(field<uint8_t>(force_at(w,2),off::ForceAllianceBase+1)==(0x80|12) && field<uint8_t>(force_at(w,1),off::ForceAllianceBase+2)==12);
    CHECK(read_diplo(w,1,2,DiploAlliance)==12 && read_diplo(w,1,2,DiploFriend)==AllianceFriendMin && read_diplo(w,2,1,DiploFriend)==AllianceFriendMin);
    CHECK(apply_diplo(w,{OpKind::ForceDiplo,1,diplo_b(2,DiploFriend),150}) && apply_diplo(w,{OpKind::ForceDiplo,1,diplo_b(2,DiploAlliance),0}));
    CHECK(read_diplo(w,2,1,DiploFriend)==150 && read_diplo(w,2,1,DiploAlliance)==0 && (field<uint8_t>(force_at(w,2),off::ForceAllianceBase+1)&0x80));
    EditSet t;t.put({OpKind::ForceDiplo,1,diplo_b(2,DiploFriend),10});t.put({OpKind::ForceDiplo,1,diplo_b(2,DiploFriend),30});t.put({OpKind::ForceDiplo,1,diplo_b(2,DiploAlliance),6});
    CHECK(t.ops.size()==2 && t.ops[0].c==30);   // + again on the same pair joins the tail only
    // colour slots and caps: keyed, load level (the DLL writes them after every load)
    CHECK(op_valid({OpKind::PaletteDef,0,0,0xFFFFFF}) && op_valid({OpKind::PaletteDef,59,0,0}) && !op_valid({OpKind::PaletteDef,60,0,0}) && !op_valid({OpKind::PaletteDef,1,0,0x1000000}));
    CHECK(keyed(OpKind::PaletteDef) && load_level({OpKind::PaletteDef,3,0,5}) && keyed(OpKind::CapDef) && load_level({OpKind::CapDef,1,CapGold,50000}));
    CHECK(op_valid({OpKind::CapDef,4,CapTroops,999999}) && !op_valid({OpKind::CapDef,4,CapTroops,1000000}) && op_valid({OpKind::CapDef,1,CapGold,9999999}));
    CHECK(op_valid({OpKind::CapDef,CapClassTribe,CapDurability,9999}) && !op_valid({OpKind::CapDef,2,CapDurability,10000}) && !op_valid({OpKind::CapDef,2,CapDurability,99}));
    CHECK(op_valid({OpKind::CapDef,CapClassGate,CapTroops,80000}) && !op_valid({OpKind::CapDef,CapClassGate,CapGold,80000}) && !op_valid({OpKind::CapDef,0,CapGold,80000}) && !op_valid({OpKind::CapDef,7,CapGold,80000}));
    CHECK(cap_original(1,CapGold)==50000 && cap_original(4,CapFood)==400000 && cap_original(1,CapTroops)==50000 && cap_original(2,CapTroops)==70000 && cap_original(4,CapTroops)==150000);
    CHECK(cap_original(3,CapDurability)==4000 && cap_original(CapClassTribe,CapTroops)==300000 && cap_original(CapClassGate,CapTroops)==50000 && cap_original(CapClassGate,CapGold)==0);
    for(unsigned c=1;c<=CapClasses;++c)for(unsigned k=0;k<CapFields;++k)if(cap_cell_on(c,k))CHECK(op_valid({OpKind::CapDef,c,k,cap_original(c,k)}));
    // gate cap: gates only, ≤ 9999; a current durability above it comes down
    CHECK(op_valid({OpKind::BaseFieldSet,52,BaseFieldGateCap,9999}) && !op_valid({OpKind::BaseFieldSet,52,BaseFieldGateCap,10000}) && !op_valid({OpKind::BaseFieldSet,52,BaseFieldGateCap,0}));
    CHECK(!op_valid({OpKind::BaseFieldSet,1,BaseFieldGateCap,3000}) && read_base_field(w,1,BaseFieldGateCap)==0 && read_base_field(w,52,BaseFieldGateCap)==5000);
    CHECK(apply_base_field(w,{OpKind::BaseFieldSet,52,BaseFieldGateCap,8000}) && field<uint16_t>(base_at(w,52),off::BaseDurabilityCap)==8000 && field<uint16_t>(building_at(w,52),off::BuildingDurability)==3000);
    CHECK(base_field_limit(w,52,BaseFieldDurability)==8000 && apply_base_field(w,{OpKind::BaseFieldSet,52,BaseFieldDurability,7000}));
    CHECK(apply_base_field(w,{OpKind::BaseFieldSet,52,BaseFieldGateCap,2500}) && read_base_field(w,52,BaseFieldDurability)==2500 && read_base_field(w,52,BaseFieldGateCap)==2500);
    CHECK(op_valid({OpKind::BaseFieldSet,1,BaseFieldGold,9999999}) && op_valid({OpKind::BaseFieldSet,52,BaseFieldTroops,999999}) && !op_valid({OpKind::BaseFieldSet,52,BaseFieldGold,5}));
    // area build cap: 0..27 at +0x6E, load level (common data), keyed
    CHECK(op_valid({OpKind::AreaFieldSet,1,AreaFieldBuildCap,27}) && !op_valid({OpKind::AreaFieldSet,1,AreaFieldBuildCap,28}) && load_level({OpKind::AreaFieldSet,1,AreaFieldBuildCap,5}));
    CHECK(apply_area_field(w,{OpKind::AreaFieldSet,1,AreaFieldBuildCap,9}) && field<uint8_t>(area_at(w,1),AreaBuildCap)==9 && read_area_field(w,1,AreaFieldBuildCap)==9);
    {   // local402: at most five land formations survive (the sortie screen has five slots); naval ones stay
        const uint32_t fit=formation_mask_fit(w,0xFFEu);unsigned land=0,all=0;
        for(unsigned k=1;k<=MaxFormation;++k)if(fit&(1u<<k)) {++all;const uint8_t *fo=formation_at(w,k);if(!fo || fo[FormationWater]!=2)++land;}
        CHECK((fit&~0xFFEu)==0 && land==FormationSortieSlots && all>=FormationSortieSlots && formation_mask_fit(w,fit)==fit && formation_mask_fit(w,0x3Eu)==0x3Eu);
    }
    {   // local404: the DLL-read probe kinds reach the DLL reader (local403 left 관직 out: 「missing」 in the log)
        auto seven=[](const World &,const Probe &)->uint32_t {return 7;};
        for(uint8_t k:{static_cast<uint8_t>(PrFormation),static_cast<uint8_t>(PrGeo),static_cast<uint8_t>(PrPerk),static_cast<uint8_t>(PrPalette),static_cast<uint8_t>(PrCap),static_cast<uint8_t>(PrPost),static_cast<uint8_t>(PrPostTrait),static_cast<uint8_t>(PrTreasureTrait)})
            CHECK(probe_value(w,Probe{k,1,1},seven)==7);
    }
    // ui1210-36 TreasureTrait: treasure a, b 0, trait c; keyed by the treasure, load level (a DLL table), not a treasure op (no rebuild-time write)
    CHECK(op_valid({OpKind::TreasureTrait,1,0,MaxTrait}) && !op_valid({OpKind::TreasureTrait,0,0,5}) && !op_valid({OpKind::TreasureTrait,MaxTreasure+1,0,5}) && !op_valid({OpKind::TreasureTrait,1,1,5}) && !op_valid({OpKind::TreasureTrait,1,0,MaxTrait+1}));
    CHECK(keyed(OpKind::TreasureTrait) && load_level({OpKind::TreasureTrait,3,0,7}) && !treasure_op(OpKind::TreasureTrait));
    {EditSet tt;tt.put({OpKind::TreasureTrait,3,0,7});tt.put({OpKind::TreasureTrait,3,0,9});CHECK(tt.ops.size()==1 && tt.ops[0].c==9);
     EditSet back;unsigned skipped=1;CHECK(parse(serialize(tt),back,&skipped) && skipped==0 && back.ops.size()==1 && back.ops[0].kind==OpKind::TreasureTrait && back.ops[0].a==3 && back.ops[0].c==9);}
    // v12 PostTrait: post a, b 0, trait c; keyed by the post, load level (a DLL table), no world bytes
    CHECK(op_valid({OpKind::PostTrait,1,0,MaxTrait}) && !op_valid({OpKind::PostTrait,0,0,5}) && !op_valid({OpKind::PostTrait,1,1,5}) && !op_valid({OpKind::PostTrait,1,0,MaxTrait+1}));
    CHECK(keyed(OpKind::PostTrait) && load_level({OpKind::PostTrait,3,0,7}) && op_valid({OpKind::PostTrait,3,0,0}));
    {EditSet pt;pt.put({OpKind::PostTrait,3,0,7});pt.put({OpKind::PostTrait,3,0,9});CHECK(pt.ops.size()==1 && pt.ops[0].c==9);
     EditSet back;unsigned skipped=1;CHECK(parse(serialize(pt),back,&skipped) && skipped==0 && back.ops.size()==1 && back.ops[0].kind==OpKind::PostTrait && back.ops[0].a==3 && back.ops[0].c==9);}
    // s66 refactor1214-41: where the extra (post / treasure) traits show. Without the deputy mod the first empty slots, with it slots 6-9 first.
    {const uint16_t s[9]={11,0,12,0,0,13,0,0,0},ex[3]={31,68,70};
     auto row=[&](unsigned limit,bool deputy,unsigned n) {std::vector<unsigned> r;
         for(unsigned k=0;k<limit;++k)r.push_back(s[k]?s[k]:extra_trait_at(s,limit,extra_first_slot(limit,deputy),ex,n,static_cast<int>(k)));return r;};
     CHECK((row(9,false,2)==std::vector<unsigned>{11,31,12,68,0,13,0,0,0}));
     CHECK((row(9,true,2)==std::vector<unsigned>{11,0,12,0,0,13,31,68,0}));
     CHECK((row(9,true,3)==std::vector<unsigned>{11,0,12,0,0,13,31,68,70}));
     CHECK((row(5,true,2)==std::vector<unsigned>{11,31,12,68,0}) && row(5,true,2)==row(5,false,2));
     const uint16_t full[9]={11,0,12,14,15,13,16,17,0};   // only one of 6-9 is free: the second extra still shows, in slots 1-5
     CHECK(extra_trait_at(full,9,extra_first_slot(9,true),ex,2,8)==31 && extra_trait_at(full,9,extra_first_slot(9,true),ex,2,1)==68);
     CHECK(extra_trait_at(s,9,5,ex,2,9)==0 && extra_trait_at(s,9,5,ex,0,6)==0 && extra_trait_at(s,9,5,ex,2,-1)==0);}
    // v12 PostSet: post a, field b (0 지휘병사 .. 4 정치 가산), value c; keyed, load level
    CHECK(op_valid({OpKind::PostSet,1,PostFieldTroops,PostTroopsMax}) && !op_valid({OpKind::PostSet,1,PostFieldTroops,PostTroopsMax+1}) && op_valid({OpKind::PostSet,1,4,PostStatMax}));
    CHECK(!op_valid({OpKind::PostSet,1,PostFields,1}) && !op_valid({OpKind::PostSet,1,1,PostStatMax+1}) && !op_valid({OpKind::PostSet,0,1,1}) && keyed(OpKind::PostSet) && load_level({OpKind::PostSet,2,0,5000}));
    // v12 상업·농업·병영 기준 (area +0x44/+0x46/+0x48, u16): common data like the build cap; 인구·치안 stay scenario data
    CHECK(load_level({OpKind::AreaFieldSet,1,AreaFieldCommerce,500}) && load_level({OpKind::AreaFieldSet,1,AreaFieldBarracks,1}) && !load_level({OpKind::AreaFieldSet,1,AreaFieldSecurity,50}));
    CHECK(op_valid({OpKind::AreaFieldSet,1,AreaFieldFarm,AreaBaseMax}) && !op_valid({OpKind::AreaFieldSet,1,AreaFieldFarm,AreaBaseMax+1}) && !op_valid({OpKind::AreaFieldSet,1,AreaFields,1}));
    CHECK(apply_area_field(w,{OpKind::AreaFieldSet,1,AreaFieldCommerce,1290}) && field<uint16_t>(area_at(w,1),AreaCommerce)==1290 && read_area_field(w,1,AreaFieldCommerce)==1290);
    CHECK(apply_area_field(w,{OpKind::AreaFieldSet,1,AreaFieldFarm,777}) && field<uint16_t>(area_at(w,1),AreaFarm)==777 && field<uint16_t>(area_at(w,1),AreaCommerce)==1290);
    EditSet st;st.put({OpKind::AreaFieldSet,2,AreaFieldBuildCap,4});st.put({OpKind::ForceSet,1,ForceFieldColor,8});
    CHECK(apply_structure(w,st).applied==1 && read_area_field(w,2,AreaFieldBuildCap)==0 && read_force_field(w,1,ForceFieldColor)==8);   // the build cap waits for the DLL
    // file words and probes
    EditSet s;s.put({OpKind::ForceSet,3,0,9});s.put({OpKind::ForceDiplo,3,diplo_b(4,1),7});s.put({OpKind::PaletteDef,9,0,0x12AB34});s.put({OpKind::CapDef,2,CapFood,123000});
    std::string text=serialize(s);EditSet back;unsigned skipped=9;
    CHECK(text.find("forceset 3 0 9")!=std::string::npos && text.find("diplo 3 260 7")!=std::string::npos && text.find("palette 9 0 1223476")!=std::string::npos && text.find("cap 2 1 123000")!=std::string::npos);
    CHECK(parse(text,back,&skipped) && skipped==0 && back.ops.size()==4 && back.ops[3].kind==OpKind::CapDef && back.ops[1].b==260);
    std::vector<Probe> ps=probes_of(s);CHECK(ps.size()==4);
    CHECK(probe_value(w,{PrForceField,0,1},nullptr)==8 && probe_value(w,{PrDiplo,DiploFriend,1|(2u<<8)},nullptr)==150 && probe_value(w,{PrPalette,0,9},nullptr)==ProbeMissing);
    EditSet x;x.put({OpKind::PaletteDef,9,0,5});x.put({OpKind::CapDef,2,CapFood,123000});x.put({OpKind::AreaFieldSet,1,AreaFieldBuildCap,3});x.put({OpKind::BaseFieldSet,52,BaseFieldGateCap,6000});x.put({OpKind::ForceSet,1,0,2});
    std::vector<Expect> fixed;fixed_expect(x,fixed);
    CHECK(fixed.size()==4);
    // free RGB text (「RGB값? 뭐그런걸로 입력해서」) and the colour slot it goes to
    uint32_t rgb=0;
    CHECK(parse_rgb(L"255,0,0",rgb) && rgb==0xFF0000 && parse_rgb(L" 12 34 56 ",rgb) && rgb==0x0C2238 && parse_rgb(L"255, 128, 0",rgb) && rgb==0xFF8000);
    CHECK(parse_rgb(L"#00ff7F",rgb) && rgb==0x00FF7F && parse_rgb(L"A0B0C0",rgb) && rgb==0xA0B0C0 && parse_rgb(L"123456",rgb) && rgb==0x123456);
    CHECK(!parse_rgb(L"256,0,0",rgb) && !parse_rgb(L"1,2",rgb) && !parse_rgb(L"1,2,3,4",rgb) && !parse_rgb(L"#12345",rgb) && !parse_rgb(L"",rgb) && !parse_rgb(L"1,,2",rgb) &&
          !parse_rgb(L"red",rgb) && !parse_rgb(L"#GG0000",rgb));
    for(unsigned k=1;k<=MaxForce;++k)field<uint8_t>(force_at(w,k),off::ForceColor)=static_cast<uint8_t>(k<=38?k-1:k<=50?k+7:0);   // 0..37, 46..57, force 51 on 0
    CHECK(pick_color_slot(w,5)==4);    // its own slot while no other record uses it
    CHECK(pick_color_slot(w,51)==58);  // shared: the first slot no record uses, the new-force slots 38..45 last
    CHECK(pick_color_slot(w,1)==58);   // a dead force's record on the same slot counts too
}
static void test_search() {
    using namespace ksearch;
    const std::wstring name=L"제갈량";
    auto sc=[&](const wchar_t *q){return score(prepare(q),name,0);};
    CHECK(sc(L"제갈량")>=0 && sc(L"제갈량")<10000);
    CHECK(sc(L"제갈")>=10000 && sc(L"제갈")<20000);
    CHECK(sc(L"제갈랴")>=10000 && sc(L"제갈랴")<20000);
    CHECK(sc(L"제갈ㄹ")>=10000 && sc(L"제갈ㄹ")<20000);
    CHECK(sc(L"ㅈㄱㄹ")>=20000 && sc(L"ㅈㄱㄹ")<30000);
    CHECK(sc(L"ㅈ갈ㄹ")>=20000 && sc(L"ㅈ갈ㄹ")<30000);
    CHECK(sc(L"갈량")>=30000 && sc(L"갈량")<40000);
    CHECK(sc(L"ㅈㄹ")>=40000 && sc(L"ㅈㄹ")<50000);
    CHECK(sc(L"제갈향")>=50000);
    CHECK(sc(L"wprkffid")>=0 && sc(L"wprkffid")<10000);
    CHECK(sc(L"wprkf")>=10000 && sc(L"wprkf")<20000);
    CHECK(sc(L"조조")<0);CHECK(sc(L"")==0);
    CHECK(score(prepare(L"#123"),name,123)==0 && score(prepare(L"#123"),name,12)<0 && score(prepare(L"123"),name,123)==0);
    CHECK(score(prepare(L"제갈"),L"제가령",0)>=10000);   // 갈 = 가 + the next syllable's ㄹ
    CHECK(keys_to_hangul(L"dkssud")==L"안녕");CHECK(keys_to_hangul(L"rhkrrk")==L"곽가");CHECK(keys_to_hangul(L"dkfr")==L"앍");
    CHECK(compose_jamo(L"ㄱㅏㅂㅅㅇㅣ")==L"값이");
    CHECK(sc(L"제 갈 량")<10000);
    // local475: the officer list search (plain_hit) matches the typed word only
    CHECK(!plain_hit(prepare(L"신야"),L"신위천관") && plain_hit(prepare(L"신야"),L"신야") && plain_hit(prepare(L"신 야"),L"신야성"));
    CHECK(!plain_hit(prepare(L"ㅈㄱㄹ"),L"제갈량") && !plain_hit(prepare(L"제량"),L"제갈량") && plain_hit(prepare(L"갈량"),L"제갈량"));
    CHECK(plain_hit(prepare(L"tlsdi"),L"신야") && !plain_hit(prepare(L"조조"),L"") && plain_find(prepare(L"갈량"),L"제갈량")==1);
}
// local379: a gate's own cells pick the gate (+0x1A base number), other cells the area's home city; an officer moved into a gate stands
// there; the player force (CWorldData +0x3A) and the deferred ops that would end it (decision D)
static void test_local379() {
    Fake f;build(f);World w=f.world();
    field<uint8_t>(area_at(w,1),off::AreaHomeBase)=1;field<uint8_t>(area_at(w,2),off::AreaHomeBase)=2;
    for(unsigned h:{7u,8u})field<uint16_t>(hex_at(w,h),off::HexFacility)=52;   // gate base 52 (table index 1) in area 1
    field<uint16_t>(hex_at(w,9),off::HexFacility)=200;                            // not a base number: the area's home
    CHECK(cell_base(w,7)==52 && cell_base(w,8)==52);CHECK(cell_base(w,9)==1);CHECK(cell_base(w,10)==1);CHECK(cell_base(w,300)==2);
    CHECK(cell_base(w,HexCount)==0);
    CHECK(apply_structure_op(w,{OpKind::PersonMove,13,1,52}));CHECK(field<uint16_t>(P(f,13),off::PersonLocation)==52);
    CHECK(field<uint16_t>(P(f,13),off::PersonHome)==52);
    CHECK(player_force(w)==0);CHECK(!spares_player(w,{OpKind::ForceDisband,0,0,0}));
    std::vector<uint8_t> wd(0x80,0);field<uint8_t>(wd.data(),off::WorldPlayerForce)=2;
    *reinterpret_cast<uint8_t **>(f.root.data()+off::WorldData)=wd.data();
    CHECK(player_force(w)==2);
    CHECK(ends_force({OpKind::ForceDisband,2,0,0})==2 && ends_force({OpKind::ForceAbsorb,2,1,0})==2 && ends_force({OpKind::NewForce,30,2,0})==0);
    CHECK(spares_player(w,{OpKind::ForceDisband,2,0,0}));CHECK(spares_player(w,{OpKind::ForceAbsorb,2,1,0}));
    CHECK(!spares_player(w,{OpKind::ForceAbsorb,1,2,0}));CHECK(!spares_player(w,{OpKind::ForceDisband,1,0,0}));CHECK(!spares_player(w,{OpKind::BaseOwner,2,1,0}));
}
// v11 군단 편제 (user 2026-12-04): new corps (cleared like 228670, next order, leader 도독, his base and its officers), leader change, base move
static void test_corps_v11() {
    Fake f;build(f);World w=f.world();
    field<uint8_t>(base_at(w,3),off::BaseCorps)=1;
    auto person=[&](unsigned id,unsigned slot,unsigned st,unsigned home){uint8_t *p=P(f,id);field<uint8_t>(p,off::PersonCorps)=static_cast<uint8_t>(slot);
        field<uint8_t>(p,off::PersonStatus)=static_cast<uint8_t>(st);field<uint16_t>(p,off::PersonHome)=static_cast<uint16_t>(home);field<uint16_t>(p,off::PersonLocation)=static_cast<uint16_t>(home);};
    person(15,1,StPlain,3);person(16,1,StPlain,3);
    CHECK(op_valid({OpKind::CorpsNew,1,15,3}) && !op_valid({OpKind::CorpsLeader,1,1,15}) && !op_valid({OpKind::CorpsBase,3,MaxCorpsPerForce+1}));
    CHECK(!corps_new_check(w,1,12,1));   // base 1 holds the ruler
    CHECK(!corps_new_check(w,1,15,1));   // base 1: the ruler lives there
    CHECK(!corps_new_check(w,2,15,3));   // another force's officer
    CHECK(corps_new_check(w,1,15,3));
    const unsigned slot=free_corps_slot(w);CHECK(slot==4);   // slots 1..3 are live
    field<uint16_t>(corps_at(w,slot),0x28)=0x1234;field<uint32_t>(corps_at(w,slot),0x24)=777;
    CHECK(apply_structure_op(w,{OpKind::CorpsNew,1,15,3}));
    uint8_t *c=corps_at(w,slot);
    CHECK(field<uint8_t>(c,off::CorpsForce)==1 && field<uint8_t>(c,off::CorpsOrder)==3 && field<uint16_t>(c,off::CorpsLeader)==15);
    CHECK(field<uint8_t>(c,0x17)==1 && field<uint8_t>(c,0x1B)==0xFF && field<uint32_t>(c,0x1C)==0x7FFFFFFFu && field<uint16_t>(c,0x28)==0xFFFF && field<uint32_t>(c,0x24)==0);
    CHECK(field<uint8_t>(base_at(w,3),off::BaseCorps)==slot && field<uint8_t>(P(f,15),off::PersonStatus)==StViceroy && field<uint8_t>(P(f,15),off::PersonCorps)==slot);
    CHECK(field<uint8_t>(P(f,16),off::PersonCorps)==slot && field<uint8_t>(P(f,16),off::PersonStatus)==StPlain);
    CHECK(field<uint16_t>(base_at(w,3),off::BaseGovernor)==15);   // the leader governs his base
    CHECK(base_force(w,3)==1 && corps_of_order(w,1,3)==slot && corps_count(w,1)==3 && next_corps_order(w,1)==4);
    CHECK(!apply_structure_op(w,{OpKind::CorpsLeader,1,3,14}));   // 14 serves in corps 2
    CHECK(apply_structure_op(w,{OpKind::CorpsLeader,1,3,16}));
    CHECK(field<uint16_t>(c,off::CorpsLeader)==16 && field<uint8_t>(P(f,16),off::PersonStatus)==StViceroy && field<uint8_t>(P(f,15),off::PersonStatus)==StPlain);
    CHECK(field<uint16_t>(base_at(w,3),off::BaseGovernor)==16);
    CHECK(apply_structure_op(w,{OpKind::CorpsLeader,1,2,14}));   // 14 lives at gate 52 too: he governs it, 11 becomes 일반
    CHECK(field<uint8_t>(P(f,11),off::PersonStatus)==StPlain && field<uint8_t>(P(f,14),off::PersonStatus)==StViceroy && field<uint16_t>(base_at(w,52),off::BaseGovernor)==14);
    CHECK(!apply_structure_op(w,{OpKind::CorpsBase,52,1}) && !apply_structure_op(w,{OpKind::CorpsBase,3,2}));   // a leader lives there
    field<uint8_t>(base_at(w,4),off::BaseCorps)=2;person(17,2,StPlain,4);
    CHECK(apply_structure_op(w,{OpKind::CorpsBase,4,3}));
    CHECK(field<uint8_t>(base_at(w,4),off::BaseCorps)==slot && field<uint8_t>(P(f,17),off::PersonCorps)==slot);
    CHECK(!apply_structure_op(w,{OpKind::CorpsBase,4,3}) && !apply_structure_op(w,{OpKind::CorpsBase,4,7}));   // already there / no such corps
    EditSet s;CHECK(s.put({OpKind::CorpsNew,1,15,3}) && s.put({OpKind::CorpsLeader,1,3,16}) && s.put({OpKind::CorpsBase,4,3}));
    EditSet back;CHECK(parse(serialize(s),back) && back.ops.size()==3 && back.ops[0].kind==OpKind::CorpsNew && back.ops[2].kind==OpKind::CorpsBase && back.ops[2].b==3);
    CHECK(structural_op(OpKind::CorpsNew) && !keyed(OpKind::CorpsBase) && !tail_joined(OpKind::CorpsLeader));
}
// v11 작위·관직·태수 (user 2026-12-04): force rank +0x47, post +0xE7, 【태수우선】 bit 0 of +0x160 only, governor choice
static void test_posts_v11() {
    Fake f;build(f);World w=f.world();
    CHECK(op_valid({OpKind::ForceSet,1,ForceFieldRank,1}) && op_valid({OpKind::ForceSet,1,ForceFieldRank,RankMax}) && !op_valid({OpKind::ForceSet,1,ForceFieldRank,0}));
    CHECK(!op_valid({OpKind::ForceSet,1,ForceFieldRank,RankMax+1}) && op_valid({OpKind::ForceSet,1,ForceFieldColor,7}));
    CHECK(apply_force_field(w,{OpKind::ForceSet,1,ForceFieldRank,5}) && field<uint8_t>(force_at(w,1),off::ForceRank)==5 && read_force_field(w,1,ForceFieldRank)==5);
    // post table: 2 = 관작 1 (황제), 60 = 관작 8, 73 없음 = 9, 74 = 체계 1
    for(unsigned k:{2u,60u,73u,74u})f.make(PostTable,k,0x60);
    field<uint8_t>(entry(w,PostTable,2),PostRankReq)=1;field<uint8_t>(entry(w,PostTable,60),PostRankReq)=8;field<uint8_t>(entry(w,PostTable,73),PostRankReq)=9;
    field<uint8_t>(entry(w,PostTable,74),PostRankReq)=1;field<uint8_t>(entry(w,PostTable,74),PostSystem)=1;
    CHECK(!post_offered(w,1,2) && post_offered(w,1,60) && post_offered(w,1,73) && !post_offered(w,1,74) && !post_offered(w,1,5));   // rank 5 대장군
    field<uint8_t>(force_at(w,1),off::ForceRank)=1;CHECK(post_offered(w,1,2));
    field<uint8_t>(force_at(w,1),off::ForceRank)=10;CHECK(!post_offered(w,1,2) && post_offered(w,1,74));   // 천공장군: another system
    // post and governor-first fields: serving officers below the ruler only; the bit field touches bit 0 only
    CHECK(person_field_allowed(w,12,FieldPost) && !person_field_allowed(w,10,FieldPost) && !person_field_allowed(w,30,FieldGovernorFirst));
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldPost,60}) && field<uint8_t>(P(f,13),off::PersonPost)==60);
    field<uint8_t>(P(f,13),PersonFlags)=0x82;
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldGovernorFirst,1}) && field<uint8_t>(P(f,13),PersonFlags)==0x83);
    CHECK(read_person_field(P(f,13),*person_field(FieldGovernorFirst))==1);
    CHECK(apply_person_field(w,{OpKind::PersonFieldSet,13,FieldGovernorFirst,0}) && field<uint8_t>(P(f,13),PersonFlags)==0x82);
    // governor choice: base 1 holds the ruler -> refused; base 3 with two officers
    CHECK(!governor_set_check(w,1,13));
    field<uint8_t>(base_at(w,3),off::BaseCorps)=1;
    auto person=[&](unsigned id,unsigned st){uint8_t *p=P(f,id);field<uint8_t>(p,off::PersonCorps)=1;field<uint8_t>(p,off::PersonStatus)=static_cast<uint8_t>(st);
        field<uint16_t>(p,off::PersonHome)=3;field<uint16_t>(p,off::PersonLocation)=3;field<uint8_t>(p,PersonFlags)=0;};
    person(15,StGovernor);person(16,StPlain);field<uint16_t>(base_at(w,3),off::BaseGovernor)=15;field<uint8_t>(P(f,15),PersonFlags)=1;
    CHECK(!governor_set_check(w,3,13));   // lives elsewhere
    CHECK(apply_structure_op(w,{OpKind::GovernorSet,3,16,0}));
    CHECK(field<uint16_t>(base_at(w,3),off::BaseGovernor)==16 && field<uint8_t>(P(f,16),off::PersonStatus)==StGovernor && (field<uint8_t>(P(f,16),PersonFlags)&1));
    CHECK(field<uint8_t>(P(f,15),off::PersonStatus)==StPlain && !(field<uint8_t>(P(f,15),PersonFlags)&1));
    CHECK(structural_op(OpKind::GovernorSet));
    EditSet s;CHECK(s.put({OpKind::GovernorSet,3,16,0}) && s.put({OpKind::ForceSet,1,ForceFieldRank,3}));
    EditSet back;CHECK(parse(serialize(s),back) && back.ops.size()==2 && back.ops[0].kind==OpKind::GovernorSet);
}
// local388: a new corps' leader may live elsewhere (he moves; the base he governed takes another officer); a city's gates by area
static void test_corps_move_v11() {
    Fake f;build(f);World w=f.world();
    field<uint8_t>(base_at(w,3),off::BaseCorps)=1;
    CHECK(corps_base_ok(w,1,3) && !corps_base_ok(w,1,1) && !corps_base_ok(w,1,52) && !corps_base_ok(w,2,3));   // 1 ruler, 52 corps leader
    CHECK(corps_new_check(w,1,12,3) && corps_new_check(w,1,13,3) && !corps_new_check(w,1,10,3) && !corps_new_check(w,1,21,3));
    field<uint16_t>(base_at(w,1),off::BaseGovernor)=12;
    CHECK(apply_structure_op(w,{OpKind::CorpsNew,1,12,3}));
    uint8_t *p=P(f,12);const unsigned slot=field<uint8_t>(p,off::PersonCorps);
    CHECK(slot && field<uint16_t>(p,off::PersonHome)==3 && field<uint16_t>(p,off::PersonLocation)==3 && field<uint8_t>(p,off::PersonStatus)==StViceroy);
    CHECK(field<uint8_t>(base_at(w,3),off::BaseCorps)==slot && field<uint16_t>(base_at(w,3),off::BaseGovernor)==12);
    CHECK(field<uint16_t>(base_at(w,1),off::BaseGovernor)==13 && field<uint8_t>(P(f,13),off::PersonStatus)==StGovernor);   // re-picked
    // gates of a city: the area of the gate's building cell
    field<uint8_t>(area_at(w,1),off::AreaHomeBase)=1;field<uint8_t>(area_at(w,2),off::AreaHomeBase)=2;
    field<uint16_t>(building_at(w,52),off::BuildingCell)=5;
    for(unsigned g=53;g<=MaxBase;++g)field<uint16_t>(building_at(w,g),off::BuildingCell)=200;
    const std::vector<unsigned> g1=city_gates(w,1),g2=city_gates(w,2);
    CHECK(g1.size()==1 && g1[0]==52 && g2.size()==MaxBase-52 && city_gates(w,52).empty());
}
// s68 (refactor1214-46, user 2026-12-16 「편집이 같은 시나리오라면 동일하게 적용되면 좋겠는데」): later edits of a scenario reach its saves
static void test_follow_scenario() {
    const unsigned cap=live_stat_cap();live_stat_cap()=StatCapBase;
    Fake f;build(f);World w=f.world();uint8_t *p=P(f,13);
    f.make(off::TraitTable,300,0x100);f.make(off::TraitTable,301,0x100);
    for(unsigned id=1;id<=3;++id)f.make(off::TreasureTable,id,0x80);
    field<uint8_t>(treasure_at(w,1),off::TreasureKind)=11;field<uint8_t>(treasure_at(w,1),0x46)=3;field<uint16_t>(treasure_at(w,1),off::TreasureOwner)=10;   // treasure 2 = an empty slot of the save
    const auto pf=[](unsigned person,unsigned id,uint32_t v){return Op{OpKind::PersonFieldSet,person,id,v};};
    // the save: made with 통솔 90 and 무력 80, 통솔 grew to 93 in the game; 개성 1 was edited, 개성 2 was changed by the game
    EditSet mark;mark.name=L"B";mark.base=2;mark.file=L"B.s14scn";
    for(const Op &o:{pf(13,FieldStat,88),pf(21,FieldStat,70),pf(13,FieldStat,90),pf(13,FieldStat+1,80),pf(13,FieldTrait,257),pf(13,FieldFormation,0x6),pf(13,FieldLoyalty,50)})CHECK(mark.put(o));
    CHECK(mark.put({OpKind::HexArea,5,1,2}) && mark.put({OpKind::FormationDef,1,0,60}) && mark.put({OpKind::FormationDef,2,0,61}) && mark.put({OpKind::BaseOwner,3,1,0}) && mark.put({OpKind::TraitDef,300,6,10}));
    field<uint8_t>(p,0xEC)=93;field<uint8_t>(p,0xED)=80;field<uint8_t>(p,0xEE)=66;field<uint16_t>(p,0x118)=257;field<uint32_t>(p,0x12C)=0x16;field<uint8_t>(p,off::PersonLoyalty)=77;   // formation 4 learned since
    field<uint16_t>(p,off::PersonLocation)=3;
    // the same list again: nothing is written
    {EditSet same=mark,copy=mark;const Followed r=follow_scenario(w,copy,same);CHECK(!r.any());CHECK(serialize(copy)==serialize(mark));CHECK(field<uint8_t>(p,0xEC)==93);}
    EditSet now;now.base=2;now.name=L"B";
    for(const Op &o:{pf(13,FieldStat,95),pf(13,FieldStat+1,80),pf(13,FieldStat+2,99),pf(13,FieldTrait,300),pf(13,FieldFormation,0xA),pf(13,FieldLoyalty,10),pf(13,FieldPost,60),pf(13,FieldYear+2,240),pf(13,FieldYear,199),pf(4000,FieldStat,50)})CHECK(now.put(o));
    CHECK(now.put({OpKind::HexArea,6,1,2}) && now.put({OpKind::FormationDef,1,0,75}) && now.put({OpKind::BaseOwner,3,2,0}) && now.put({OpKind::PersonMove,13,2,0}) && now.put({OpKind::PersonKill,12,0,0}));
    CHECK(now.put({OpKind::TraitDef,300,6,25}) && now.put({OpKind::TreasureSet,1,2,9}) && now.put({OpKind::TreasureSet,2,0,11}) && now.put({OpKind::TreasureOwner,1,0,21}) && now.put({OpKind::BaseFieldSet,1,BaseFieldTroops,1234}) && now.put({OpKind::PersonRelation,13,0,21}));
    const uint32_t troops=read_base_field(w,1,BaseFieldTroops);
    EditSet live=mark;const Followed r=follow_scenario(w,live,now);
    CHECK(field<uint8_t>(p,0xEC)==98);   // 93 + (95 - 90): the 3 points he grew stay
    CHECK(field<uint8_t>(p,0xED)==80 && field<uint8_t>(p,0xEE)==99);   // unchanged; first edit of 지력 = the value itself
    CHECK(field<uint16_t>(p,0x118)==300 && field<uint16_t>(p,off::PersonDeath)==240);
    CHECK(field<uint32_t>(p,0x12C)==0x1A);   // 0x6 -> 0xA: formation 2 out, 3 in, the learned 4 stays
    CHECK(field<uint8_t>(p,off::PersonLoyalty)==77 && field<uint8_t>(p,off::PersonPost)!=60 && field<uint16_t>(p,0xAA)!=199);   // 충성, 관직, 등장: the save's
    CHECK(field<uint16_t>(p,off::PersonLocation)==3 && field<uint8_t>(P(f,12),off::PersonStatus)!=StDead && read_base_field(w,1,BaseFieldTroops)==troops && field<uint16_t>(p,off::PersonLikes)!=21);
    CHECK(field<uint8_t>(treasure_at(w,1),0x46)==9 && field<uint16_t>(treasure_at(w,1),off::TreasureOwner)==10 && treasure_kind(treasure_at(w,2))==0);
    CHECK(field<int16_t>(trait_at(w,300),off::TraitEffect+2)==25);
    CHECK(r.officers.applied==5 && r.officers.refused==1 && r.things.applied==2 && r.things.refused==1 && r.common==3);   // common: 1 changed (two lists), 2 taken out
    // the list that the next save writes: the map, the places and everything left to the save are the save's own; the common data is the file's
    CHECK(live.find(OpKind::HexArea,5) && !live.find(OpKind::HexArea,6));
    {unsigned owner=0,kills=0,forms=0;for(const Op &o:live.ops) {owner+=o.kind==OpKind::BaseOwner && o.b==1;kills+=o.kind==OpKind::PersonKill || o.kind==OpKind::PersonMove || o.kind==OpKind::TreasureOwner;forms+=o.kind==OpKind::FormationDef;}CHECK(owner==1 && kills==0 && forms==1);}
    CHECK(live.find_keyed(OpKind::FormationDef,1,0) && live.find_keyed(OpKind::FormationDef,1,0)->c==75);
    // save and load again: the marker read back differs in nothing but what could not be written
    {EditSet back;CHECK(parse(serialize(live),back) && back.file==L"B.s14scn" && back.ops.size()==live.ops.size());const Followed again=follow_scenario(w,back,now);
     CHECK(!again.officers.applied && !again.things.applied && !again.common && again.officers.refused==1 && again.things.refused==1 && field<uint8_t>(p,0xEC)==98);}
    // the old save loaded twice without saving: the same world values give the same result
    field<uint8_t>(p,0xEC)=93;field<uint8_t>(p,0xEE)=66;{EditSet twice=mark;follow_scenario(w,twice,now);CHECK(field<uint8_t>(p,0xEC)==98 && field<uint8_t>(p,0xEE)==99);}
    // clamps: never under 1 or over the cap of now
    {const PersonField &s=*person_field(FieldStat);CHECK(followed_value(s,20,90,40)==1 && followed_value(s,118,90,100)==120 && followed_value(s,118,200,150)==118);live_stat_cap()=StatCapWide;CHECK(followed_value(s,150,100,190)==200 && followed_value(s,110,100,105)==115);}
    // a name is three rows: a longer name, then a shorter one, leaves nothing of the old name (only the rows that differ are written)
    {EditSet m,n;for(const Op &o:trait_name_ops(301,L"가나다라마"))CHECK(m.put(o) && apply_trait_name(w,o));for(const Op &o:trait_name_ops(301,L"가나바"))CHECK(n.put(o));
     const Followed t=follow_scenario(w,m,n);CHECK(t.things.applied==2 && !t.things.refused);const uint8_t *x=trait_at(w,301);
     CHECK(!memcmp(x+off::TraitName,L"가나바",8) && field<uint16_t>(trait_at(w,301),off::TraitName+8)==0);}
    // a renamed scenario: the markers of its saves name the new file; a fork, another original scenario and a slot-id marker do not
    {EditSet m;m.base=2;m.name=L"B";m.file=L"B.s14scn";CHECK(!marker_renamed(m,L"A.s14scn",L"B",true,2,L"C.s14scn") && !marker_renamed(m,L"B.s14scn",L"B",true,3,L"C.s14scn"));
     CHECK(marker_renamed(m,L"B.s14scn",L"B",false,2,L"C.s14scn") && m.file==L"C.s14scn" && m.name==L"B");
     EditSet o;o.base=2;o.name=L"B";CHECK(!marker_renamed(o,L"B.s14scn",L"B",false,2,L"C.s14scn") && !marker_renamed(o,L"B.s14scn",L"",true,2,L"C.s14scn"));
     CHECK(marker_renamed(o,L"B.s14scn",L"B",true,2,L"C.s14scn") && o.file==L"C.s14scn");
     EditSet v1;v1.base=2;v1.name=L"B";v1.legacy_slots=true;CHECK(!marker_renamed(v1,L"B.s14scn",L"B",true,2,L"C.s14scn"));}
    // a game without an edited scenario after one: the list is new, so no file name stays with it (edit::reset_current assigns an EditSet)
    CHECK(EditSet().file.empty());
    // markers: an old one has no file line; a name with a line break is never written
    {EditSet old;CHECK(parse("san14-scenario-edit 2\nname B\nbase 2\npersonfield 13 0 90\n",old) && old.file.empty() && serialize(old).find("\nfile ")==std::string::npos);old.file=L"a\nb";CHECK(serialize(old).find("\nfile ")==std::string::npos);}
    live_stat_cap()=cap;
}
int main() {
    test_follow_scenario();
    test_text();test_geometry();test_map();test_disband();test_absorb();test_corps_and_people();test_base_owner();test_scenario_file();test_fields_and_new_force();
    test_numbers();test_people_v5();test_definitions();test_transfer_and_brush();test_search();test_v6();test_geo();test_v8();test_v9();test_v10();test_corps_v11();test_posts_v11();test_corps_move_v11();test_local379();
    printf("{\"fixture\":\"scenario_editor\",\"checks\":%d,\"failures\":%d}\n",checks,failures);
    return failures?1:0;
}
