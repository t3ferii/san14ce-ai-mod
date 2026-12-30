// Mock check of the scenario editor model (src/scenario_editor_model.h) on a fake world. Not an in-game check.
#include "../src/scenario_editor_model.h"
#include "../src/scenario_editor_march.h"
#include "../src/scenario_editor_audit.h"
#include "../src/scenario_start_model.h"
#include "../src/area_shape_model.h"
#include "../src/scenario_editor_search.h"
#include "../src/scenario_editor_names.h"
#include "../src/editor_save_mark.h"
#include <chrono>
#include <unordered_set>
#include <stdio.h>
#include <stdlib.h>
#include <array>
#include <filesystem>
#include <fstream>
#include <iterator>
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
    CHECK(field<uint8_t>(P(f,10),off::PersonStatus)==StPlain);CHECK(field<uint8_t>(P(f,11),off::PersonStatus)==StGovernor);CHECK(field<uint8_t>(P(f,12),off::PersonStatus)==StGovernor);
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
    CHECK(corps_force(w,2)==0);CHECK(field<uint8_t>(base_at(w,52),off::BaseCorps)==1);CHECK(field<uint8_t>(P(f,11),off::PersonStatus)==StGovernor);CHECK(field<uint8_t>(P(f,11),off::PersonCorps)==1);
    CHECK(field<uint8_t>(P(f,21),off::PersonCorps)==1);CHECK(field<uint16_t>(P(f,21),off::PersonHome)==52);CHECK(field<uint16_t>(P(f,21),off::PersonLocation)==52);
    CHECK(field<uint8_t>(P(f,12),off::PersonStatus)==StFree);CHECK(field<uint16_t>(base_at(w,1),off::BaseGovernor)==10);   // baseid-95: the ruler lives there
    CHECK(field<uint8_t>(P(f,30),off::PersonStatus)==StDead);CHECK(field<uint8_t>(P(f,10),off::PersonStatus)==StRuler);
    CHECK(field<uint8_t>(P(f,13),off::PersonCorps)==3);CHECK(field<uint16_t>(P(f,13),off::PersonHome)==2);
    CHECK(person_force(w,13)==2);CHECK(person_force(w,30)==0);
}
// v2 base owner op + live owner preview
static void test_base_owner() {
    Fake f;build(f);World w=f.world();
    field<uint8_t>(area_at(w,1),off::AreaHomeBase)=1;field<uint8_t>(area_at(w,2),off::AreaHomeBase)=2;field<uint8_t>(area_at(w,3),off::AreaHomeBase)=1;
    field<uint16_t>(hex_at(w,5),off::HexArea)=3;field<uint16_t>(building_at(w,52),off::BuildingCell)=5;   // the gate stands on area 3, land of city 1
    EditSet s;CHECK(s.put({OpKind::BaseOwner,52,2,0}));CHECK(s.put({OpKind::BaseOwner,1,2,0}));CHECK(s.put({OpKind::BaseOwner,2,1,0}));
    CHECK(!s.put({OpKind::BaseOwner,128,1,0}));CHECK(!s.put({OpKind::BaseOwner,1,52,0}));
    Counts c=apply_structure(w,s);
    CHECK(c.applied==1 && c.refused==2);   // 52 moves; 1 is force 1's ruler home; 2 is force 2's last base
    CHECK(base_force(w,52)==2);CHECK(field<uint8_t>(base_at(w,52),off::BaseCorps)==3);CHECK(field<uint16_t>(base_at(w,52),off::BaseGovernor)==0);
    CHECK(field<uint8_t>(building_at(w,52),off::BuildingOwner)==2);CHECK(field<uint16_t>(building_at(w,52),off::BuildingDurability)==5000);
    for(unsigned id:{11u,14u}) {CHECK(field<uint16_t>(P(f,id),off::PersonHome)==1);CHECK(field<uint16_t>(P(f,id),off::PersonLocation)==1);CHECK(person_force(w,id)==1);}
    CHECK(field<uint8_t>(P(f,11),off::PersonStatus)==StPlain && field<uint8_t>(P(f,11),off::PersonCorps)==1 && !corps_force(w,2));   // baseid-95: the corps lost its last base (2EB230)
    CHECK(field<uint8_t>(area_at(w,3),off::AreaInitialForce)==2 && field<uint8_t>(area_at(w,3),off::AreaHomeBase)==2 && field<uint8_t>(area_at(w,3),off::AreaInitBase)==2);   // baseid-95: the new owner's city (26EEB0)
    CHECK(base_force(w,1)==1 && base_force(w,2)==2);
    CHECK(apply_base_owner(w,52,0));CHECK(base_force(w,52)==0);CHECK(field<uint8_t>(base_at(w,52),off::BaseMorale)==0);
    CHECK(field<uint8_t>(building_at(w,52),off::BuildingOwner)==0);CHECK(field<uint16_t>(building_at(w,52),off::BuildingDurability)==5000);   // v6: durability stays
    CHECK(apply_base_owner(w,52,0));   // already no owner
    CHECK(!apply_base_owner(w,52,9));  // force 9 has no ruler
    unsigned changed=recompute_owners(w);
    CHECK(changed==HexCount);   // area 1 cells -> 1, area 2 cells -> 2, the area 3 cell -> 2 (its city's)
    CHECK(field<uint8_t>(hex_at(w,0),off::HexOwner)==1);CHECK(field<uint8_t>(hex_at(w,200),off::HexOwner)==2);CHECK(field<uint8_t>(hex_at(w,5),off::HexOwner)==2);
    CHECK(recompute_owners(w)==0);
    {   // 2026-12-21 무소속: area 3 (the one cell 5, plain) starts with no owner while its home city stays; a city's own area follows its base
        field<uint16_t>(area_at(w,3),off::AreaCenter)=5;
        const std::vector<Op> ops={{OpKind::AreaNeutral,3,0,1}};
        CHECK(op_valid(ops[0]) && keyed(OpKind::AreaNeutral) && !load_level(ops[0]) && !structural_op(OpKind::AreaNeutral));
        CHECK(!op_valid({OpKind::AreaNeutral,3,0,2}) && !op_valid({OpKind::AreaNeutral,3,1,1}) && !op_valid({OpKind::AreaNeutral,0,0,1}) && !op_valid({OpKind::AreaNeutral,MaxArea+1,0,1}));
        CHECK(recompute_owners(w,&ops)==1 && field<uint8_t>(hex_at(w,5),off::HexOwner)==0 && field<uint8_t>(hex_at(w,0),off::HexOwner)==1 && field<uint8_t>(area_at(w,3),off::AreaHomeBase)==2);
        CHECK(apply_structure_op(w,{OpKind::AreaNeutral,3,0,0}) && field<uint8_t>(hex_at(w,5),off::HexOwner)==2);
        CHECK(apply_structure_op(w,ops[0]) && field<uint8_t>(hex_at(w,5),off::HexOwner)==0);
        field<uint8_t>(hex_at(w,5),off::HexTerrain)=static_cast<uint8_t>(TerrainCity);
        CHECK(!apply_structure_op(w,ops[0]) && recompute_owners(w,&ops)==1 && field<uint8_t>(hex_at(w,5),off::HexOwner)==2);
        field<uint8_t>(hex_at(w,5),off::HexTerrain)=1;
        {   // te1222-52 (found by the mixed rows): a gate made a town and then 무소속 is no refusal at the new game, though the gate still stands when the list begins
            uint8_t &t=field<uint8_t>(hex_at(w,field<uint16_t>(area_at(w,3),off::AreaCenter)),off::HexTerrain);const uint8_t was=t;t=TerrainGate;
            EditSet e;e.put(ops[0]);CHECK(apply_structure(w,e).refused==1);CHECK(e.put({OpKind::AreaKind,3,TerrainTown,8}));std::vector<Op> left;CHECK(!apply_structure(w,e,static_cast<size_t>(-1),&left).refused && left.empty());t=was;
        }
        EditSet n,back;unsigned skipped=9;CHECK(n.put(ops[0]) && n.put({OpKind::AreaNeutral,3,0,0}) && n.ops.size()==1 && n.ops[0].c==0);
        CHECK(serialize(n).find("areaneutral 3 0 0")!=std::string::npos && parse(serialize(n),back,&skipped) && !skipped && back.ops.size()==1 && back.ops[0].kind==OpKind::AreaNeutral);
    }
    {   // te1221 round 1: drawing ops (style, option) are keyed and change nothing in the world; 통행불가 22 may be painted, the cell joins
        // the area of its neighbours (area 1 around cell 0) through a HexArea op from no area
        const Op style{OpKind::TerrainStyle,7,0,2u|4u},option{OpKind::TerrainOption,TerrainOptionPadsOff,0,1};
        CHECK(op_valid(style) && op_valid(option) && keyed(OpKind::TerrainStyle) && keyed(OpKind::TerrainOption) && !load_level(style) && !map_level(OpKind::TerrainStyle));
        CHECK(!op_valid({OpKind::TerrainStyle,7,0,0}) && !op_valid({OpKind::TerrainStyle,7,0,3}) && !op_valid({OpKind::TerrainStyle,7,0,48}) && !op_valid({OpKind::TerrainStyle,7,0,64}) && !op_valid({OpKind::TerrainStyle,HexCount,0,1}));
        CHECK(op_valid({OpKind::TerrainStyle,7,0,16}) && op_valid({OpKind::TerrainStyle,7,0,32|2}));   // 칸 안 평평 / 울퉁불퉁
        // te1221 round 2: 판정만 / 그림만 (TerrainLook) and 원작 지형 붙이기 (TerrainCopy), keyed, drawing only
        CHECK(op_valid({OpKind::TerrainLook,7,0,8}) && op_valid({OpKind::TerrainLook,7,0,22}) && !op_valid({OpKind::TerrainLook,7,0,16}) && !op_valid({OpKind::TerrainLook,7,0,0}));
        CHECK(op_valid({OpKind::TerrainCopy,7,0,9u|(0xFF38u<<16)}) && !op_valid({OpKind::TerrainCopy,7,0,7}) && !op_valid({OpKind::TerrainCopy,7,0,HexCount}));
        CHECK(keyed(OpKind::TerrainLook) && keyed(OpKind::TerrainCopy) && !map_level(OpKind::TerrainCopy) && op_word(OpKind::TerrainLook)==std::string("terrainlook"));
        CHECK(hex_translate(5*MapSide+10,5*MapSide+10,40*MapSide+33)==40*MapSide+33 && hex_translate(0,5,4)==HexCount);
        {unsigned n[6];const unsigned around=hex_neighbors(5*MapSide+10,n);bool same=around==6;   // a translated group keeps its neighbours, odd step or even
         for(unsigned k=0;k<around;++k)same=same && hex_distance(hex_translate(n[k],5*MapSide+10,9*MapSide+13),9*MapSide+13)==1;CHECK(same);}
        CHECK(!op_valid({OpKind::TerrainOption,2,0,1}) && !op_valid({OpKind::TerrainOption,TerrainOptionPadsOff,0,2}));
        CHECK(apply_structure_op(w,style) && apply_structure_op(w,option));
        EditSet n,back;unsigned skipped=9;CHECK(n.put(style) && n.put({OpKind::TerrainStyle,7,0,1}) && n.put(option) && n.ops.size()==2 && n.ops[0].c==1);
        CHECK(serialize(n).find("terrainstyle 7 0 1")!=std::string::npos && serialize(n).find("terrainoption 1 0 1")!=std::string::npos);
        CHECK(parse(serialize(n),back,&skipped) && !skipped && back.ops.size()==2 && back.ops[1].kind==OpKind::TerrainOption);
        uint8_t *cell=hex_at(w,1);const unsigned old_area=field<uint16_t>(cell,off::HexArea);
        field<uint8_t>(cell,off::HexTerrain)=22;field<uint16_t>(cell,off::HexArea)=0;
        CHECK(repaintable_terrain(22) && !paintable_terrain(22) && impassable_terrain(22) && impassable_terrain(19) && !impassable_terrain(1));
        CHECK(!apply_map_op(w,{OpKind::HexArea,1,old_area,0},true) && !field<uint16_t>(cell,off::HexArea));   // still 통행불가: no area
        CHECK(apply_map_op(w,{OpKind::HexArea,1,old_area,0},false) && !field<uint16_t>(cell,off::HexArea));   // te1222-28: replayed, kept for later
        CHECK(apply_map_op(w,{OpKind::Terrain,1,1,0},false) && field<uint8_t>(cell,off::HexTerrain)==1);
        const unsigned joined_area=nearest_area(w,1);CHECK(joined_area && area_at(w,joined_area));
        CHECK(apply_map_op(w,{OpKind::HexArea,1,joined_area,0},false) && field<uint16_t>(cell,off::HexArea)==joined_area);
        CHECK(!apply_map_op(w,{OpKind::Terrain,1,22,0},false));   // 22 is never painted
        field<uint16_t>(cell,off::HexArea)=static_cast<uint16_t>(old_area);
    }
    // click order is replay order: base 52 to force 2, then force 2 disbanded -> base 52 has no owner (a pass order would refuse the move)
    Fake g;build(g);World v=g.world();
    EditSet t;CHECK(t.put({OpKind::BaseOwner,52,2,0}));CHECK(t.put({OpKind::ForceDisband,2,0,0}));
    Counts d=apply_structure(v,t);CHECK(d.applied==2 && d.refused==0);CHECK(base_force(v,52)==0);CHECK(!force_alive(v,2));
}
// te1222-28·29: impassable ground has no area, both ways round in the list, and opens and closes the borders of the areas
static void test_walls() {
    const auto world=[](Fake &f) {   // rows 0..9: area 1 | a column of walls | area 3; the lists of the areas are empty
        const World w=f.world();
        for(unsigned h=0;h<HexCount;++h)if(uint8_t *x=hex_at(w,h)) {
            const unsigned col=h%MapSide,row=h/MapSide;const bool in=row<10 && col<20;
            field<uint8_t>(x,off::HexTerrain)=static_cast<uint8_t>(!in || col==10?19:1);field<uint16_t>(x,off::HexArea)=static_cast<uint16_t>(!in || col==10?0:col<10?1:3);field<uint16_t>(x,off::HexFacility)=0;
        }
        for(unsigned a:{1u,3u}) {uint8_t *x=area_at(w,a);for(unsigned i=0;i<8;++i)field<uint16_t>(x,off::AreaAdjacent+i*2)=0;field<uint16_t>(x,off::AreaCenter)=static_cast<uint16_t>(a==1?0:19);field<uint16_t>(x,off::AreaTiles)=a==1?100:90;}
        return w;
    };
    const auto linked=[](const World &w,const EditSet &s) {std::vector<Adjacency> out;std::vector<uint8_t> changed;compute_adjacency(w,s,out,changed);bool a=false;for(unsigned i=0;i<8;++i)a=a || out[1].slot[i]==3;return changed[1]?a?2:1:0;};
    const unsigned pass=5*MapSide+10,land=5*MapSide+9;
    {   // open the wall: the areas become neighbours; close it again
        Fake f;build(f);const World w=world(f);EditSet s;
        for(const Op &o:{Op{OpKind::Terrain,pass,1,0},Op{OpKind::HexArea,pass,1,0}})CHECK(apply_map_op(w,o,true) && s.put(o));
        CHECK(field<uint16_t>(hex_at(w,pass),off::HexArea)==1 && field<uint16_t>(area_at(w,1),off::AreaTiles)==101 && linked(w,s)==2);
        field<uint8_t>(hex_at(w,pass),off::HexOwner)=2;CHECK(apply_map_op(w,{OpKind::Terrain,pass,20,0},true) && s.put({OpKind::Terrain,pass,20,0}));
        CHECK(!field<uint16_t>(hex_at(w,pass),off::HexArea) && !field<uint8_t>(hex_at(w,pass),off::HexOwner) && field<uint16_t>(area_at(w,1),off::AreaTiles)==100 && linked(w,s)==0);
    }
    {   // the scenario's own pass closed: the link goes. The ops in either order, and an older file without the area op
        for(unsigned way=0;way<3;++way) {
            Fake f;build(f);const World w=world(f);uint8_t *x=hex_at(w,pass);field<uint8_t>(x,off::HexTerrain)=1;field<uint16_t>(x,off::HexArea)=1;field<uint16_t>(area_at(w,1),off::AreaTiles)=101;
            field<uint16_t>(area_at(w,1),off::AreaAdjacent)=3;field<uint16_t>(area_at(w,3),off::AreaAdjacent)=1;
            std::fill(walled_areas().begin(),walled_areas().end(),static_cast<uint16_t>(0));
            EditSet s;const Op wall{OpKind::Terrain,pass,21,0},kept{OpKind::HexArea,pass,1,1};
            if(way==1)s.put(kept);
            s.put(wall);if(way==0)s.put(kept);
            const Counts c=apply_map(w,s,false);CHECK(!c.refused && !field<uint16_t>(x,off::HexArea) && field<uint16_t>(area_at(w,1),off::AreaTiles)==100);
            std::vector<Adjacency> out;std::vector<uint8_t> changed;CHECK(compute_adjacency(w,s,out,changed)==2 && !out[1].slot[0] && !out[3].slot[0]);
            std::vector<Expect> e;fixed_expect(s,e);for(const Expect &q:e)CHECK(probe_value(w,q.p,nullptr)==q.v);
            CHECK(without_followers(s.ops).size()==1 && moves_cells(s));
        }
    }
    {   // 격류 can be sailed: it keeps its area; an area's centre never leaves it
        Fake f;build(f);const World w=world(f);
        CHECK(apply_map_op(w,{OpKind::Terrain,land,24,0},true) && field<uint16_t>(hex_at(w,land),off::HexArea)==1);
        CHECK(apply_map_op(w,{OpKind::Terrain,0,19,0},false) && field<uint16_t>(hex_at(w,0),off::HexArea)==1);
    }
    {   // a preset's drawn cell on the original terrain takes this scenario's own terrain away first
        const std::vector<uint8_t> first(HexCount,14);
        const std::vector<Op> preset={{OpKind::TerrainCell,7,0,1},{OpKind::TerrainPaint,8,0,1},{OpKind::Terrain,8,3,0},{OpKind::TerrainCorner,9,0,500}},here={{OpKind::Terrain,7,1,0},{OpKind::Terrain,8,1,0},{OpKind::Terrain,9,1,0}};
        const std::vector<Op> back=ground_resets(preset,here,first);CHECK(back.size()==1 && back[0].kind==OpKind::Terrain && back[0].a==7 && back[0].b==14);
    }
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
    {   // map1223-73: the land around a preset's map goes through a save as it is; a broken one is left out and counted
        const std::string whole="500 375 b100000ca87499";std::vector<uint8_t> cells;
        CHECK(decode_around(whole,cells) && cells.size()==187500 && cells[0]==1 && cells[99999]==1 && cells[100000]==2 && cells[100001]==0 && cells[187499]==0);
        CHECK(!decode_around("500 375 b187499",cells) && !decode_around("500 375 b187501",cells) && !decode_around("500 374 b187500",cells) && !decode_around("500 375 q187500",cells) && !decode_around("500 375 b0a187500",cells) && !decode_around("500 375 b99999999999999999999",cells) && !decode_around("",cells));
        Scenario a,b;a.name=L"둘레";a.base=3;a.around=whole;unsigned lost=9;CHECK(parse_scenario(serialize_scenario(a),b,&lost) && !lost && b.around==whole);
        CHECK(parse_scenario("san14-scenario 2\nname x\nbase 1\naround 500 375 b5\n",b,&lost) && lost==1 && b.around.empty());
        CHECK(serialize_scenario(Scenario{}).find("around")==std::string::npos);
        a.picture="/9j/4AAQSkZJRg== iVBORw0KGgo=";CHECK(parse_scenario(serialize_scenario(a),b,&lost) && !lost && b.picture==a.picture && b.around==whole);   // map1223-82
        CHECK(parse_scenario("san14-scenario 2\nname x\nbase 1\npicture /9j/4AAQSkZJRgABAQ==\n",b,&lost) && lost==1 && b.picture.empty());
        CHECK(!picture_line("/9j/4AAQSkZJRg== iVBORw0K Ggo=") && !picture_line("/9j/4AAQ<kZJRg== iVBORw0KGgo=") && serialize_scenario(Scenario{}).find("picture")==std::string::npos);
    }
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
    {   // dlc1224: a DLC scenario as a base - read plain, header changed, written back under the same stream
        std::string zero(4,'\0');dlc_stream(zero,1);CHECK(zero=="\x6b\xcf\xd2\x30");
        std::string plain(0x300,'\0');plain[0]=0x66;memcpy(&plain[4],"SN14SCEXVER0001",15);plain[HeaderNumberAt]=10;plain[HeaderCategoryAt]=1;
        for(unsigned i=HeaderSize+1;i<plain.size();++i)plain[i]=static_cast<char>(i*7);
        put_header_text(plain,HeaderNameAt,NameChars,L"이릉 전투");
        std::string file=plain;dlc_stream(file,1198840);
        CHECK(!scenario_header_ok(file) && header_name(file).empty() && !patch_scenario_header(file,105,L"x",L"y"));   // as it lies on disk
        dlc_stream(file,1198840);CHECK(file==plain && header_name(file)==L"이릉 전투");
        CHECK(patch_scenario_header(file,105,L"내 이릉",L"소개"));
        dlc_stream(file,1198840);CHECK(!scenario_header_ok(file));   // the copy
        dlc_stream(file,1198840);CHECK(header_number(file)==105 && header_name(file)==L"내 이릉" && file.substr(HeaderSize+1)==plain.substr(HeaderSize+1));
        std::string wrong=plain;dlc_stream(wrong,1198840);dlc_stream(wrong,1198841);CHECK(!scenario_header_ok(wrong));
    }
    // v6 year / fact (header bytes; the body is compressed)
    h[HeaderYearAt]=static_cast<char>(194);h[HeaderYearAt+1]=0;h[HeaderFactAt]=1;
    CHECK(header_year(h)==194 && header_fact(h)==1);
    CHECK(patch_scenario_header(h,105,L"n",L"i",200,0));CHECK(header_year(h)==200 && header_fact(h)==0);
    CHECK(patch_scenario_header(h,105,L"n",L"i"));CHECK(header_year(h)==200 && header_fact(h)==0);   // 0 / -1 keep them
    h[HeaderMonthAt]=1;CHECK(header_month(h)==1 && patch_scenario_header(h,105,L"n",L"i",0,-1,nullptr,0,8) && header_month(h)==8 && patch_scenario_header(h,105,L"n",L"i") && header_month(h)==8);
    {Scenario m;m.name=L"m";m.base=3;m.month=8;m.body="0123456789abcdef 0123456789abcdef 1:ff";Scenario r;CHECK(parse_scenario(serialize_scenario(m),r) && r.month==8 && r.body==m.body);
     m.month=13;m.body="x";unsigned wrong_lines=0;CHECK(parse_scenario(serialize_scenario(m)+"body x\nmonth 0\n",r,&wrong_lines) && !r.month && r.body.empty() && wrong_lines);}
    Scenario y;y.name=L"y";y.base=3;y.year=210;y.fact=0;Scenario yb;
    CHECK(parse_scenario(serialize_scenario(y),yb) && yb.year==210 && yb.fact==0);
    s.year=0;s.fact=-1;CHECK(serialize_scenario(s).find("\nyear ")==std::string::npos);
    CHECK(parse_scenario("san14-scenario 2\nname x\nbase 1\nyear 900\nfact 5\n",yb) && yb.year==0 && yb.fact==-1);
    // numbers
    std::vector<std::wstring> files={L"a.s14scn",L"b.s14scn",L"c.s14scn"};
    std::vector<unsigned> n=assign_numbers(files,{{107,L"b.s14scn"},{105,L"x.s14scn"},{200,L"c.s14scn"}});
    CHECK(n.size()==3 && n[0]==105 && n[1]==107 && n[2]==106);
    std::vector<std::wstring> many;for(unsigned i=0;i<90;++i)many.push_back(std::to_wstring(i));
    n=assign_numbers(many,{});CHECK(n[0]==FirstNumber && n[44]==149 && n[45]==155 && n[88]==LastNumber && n[89]==0);   // map1224-58: 150..154 are the original's
    CHECK(!list_number(104) && !list_number(150) && !list_number(154) && list_number(155) && list_number(198) && !list_number(199) && !list_number_extra(149) && list_number_extra(155));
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
    CHECK(!op_valid({OpKind::PersonFieldSet,13,FieldInner+1,41}));CHECK(person_field(FieldInner+11) && std::wcscmp(person_field(FieldInner+11)->label,L"건설")==0 && !person_field(FieldEnd+1));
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
    uint8_t *p=person_slot(w,1500);field<uint16_t>(p,off::PersonNumber)=4101;
    *reinterpret_cast<uint8_t **>(f.root.data()+off::PersonNumbers+4101*8)=p;
    field<uint16_t>(force_at(w,46),off::ForceRuler)=4101;
    uint8_t *c=corps_at(w,4);field<uint8_t>(c,off::CorpsForce)=46;field<uint8_t>(c,off::CorpsOrder)=1;field<uint16_t>(c,off::CorpsLeader)=4101;
    uint8_t *b=base_at(w,47);field<uint8_t>(b,off::BaseCorps)=4;field<uint16_t>(b,off::BaseGovernor)=4101;
    field<uint8_t>(building_at(w,47),off::BuildingOwner)=46;
    field<uint8_t>(p,off::PersonCorps)=4;field<uint8_t>(p,off::PersonStatus)=StRuler;field<uint16_t>(p,off::PersonHome)=47;field<uint16_t>(p,off::PersonLocation)=47;
    uint8_t *q=person_num(w,41);field<uint8_t>(q,off::PersonCorps)=4;field<uint8_t>(q,off::PersonStatus)=StPlain;field<uint16_t>(q,off::PersonHome)=47;field<uint16_t>(q,off::PersonLocation)=47;
}
static void test_numbers() {
    Fake f;build(f);tribe(f);World w=f.world();
    CHECK(person_num(w,4101)==person_slot(w,1500));CHECK(person_num(w,1500)==nullptr);   // the +0x158 entry 1500 holds number 4101
    CHECK(force_ruler(w,46)==person_slot(w,1500));CHECK(person_force(w,4101)==46);
    std::vector<uint8_t *> index;CHECK(build_number_index(w,index)==MaxPerson);   // slot 0 has number 0
    World x=w;x.by_number=index.data();
    memset(f.root.data()+off::PersonNumbers,0,(MaxPersonNumber+1)*8);   // before the rebuild the table is not valid
    CHECK(person_num(w,4101)==nullptr);CHECK(person_num(x,4101)==person_slot(w,1500));CHECK(person_num(x,13)==person_slot(w,13));
    EditSet s;unsigned skipped=9;
    CHECK(parse("san14-scenario-edit 1\nname x\npersonkill 1500 0 0\npersonfield 13 0 90\nterrain 5 8 0\n",s,&skipped) && skipped==0 && s.legacy_slots);
    CHECK(convert_legacy(x,s)==1);CHECK(s.ops[0].a==4101 && s.ops[1].a==13 && !s.legacy_slots);CHECK(convert_legacy(x,s)==0);
    CHECK(serialize(s).rfind("san14-scenario-edit 2\n",0)==0);
    Scenario sc;CHECK(parse_scenario("san14-scenario 1\nname y\nbase 2\npersonkill 1500 0 0\n",sc) && sc.edits.legacy_slots);
    sc.edits.legacy_slots=false;CHECK(serialize_scenario(sc).rfind("san14-scenario 2\n",0)==0);
    Op big{OpKind::PersonKill,4101,0,0};CHECK(op_valid(big));Op over{OpKind::PersonKill,6001,0,0};CHECK(!op_valid(over));
}
static void test_people_v5() {
    Fake f;build(f);tribe(f);World w=f.world();
    EditSet s;
    CHECK(s.put({OpKind::PersonRelation,13,0,21}));CHECK(s.put({OpKind::PersonRelation,13,9,4101}));CHECK(s.put({OpKind::PersonRelation,13,0,14}));
    CHECK(s.ops.size()==2 && s.ops[0].c==14);   // keyed: same officer and slot replaces in place
    CHECK(!s.put({OpKind::PersonRelation,13,0,13}));CHECK(!s.put({OpKind::PersonRelation,13,RelSlots,14}));
    Counts c=apply_structure(w,s);CHECK(c.applied==2 && c.refused==0);
    CHECK(field<uint16_t>(P(f,13),off::PersonLikes)==14);CHECK(field<uint16_t>(P(f,13),off::PersonHates+2)==4101);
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
    {   // map1224-80: he comes back without the dead he knew, but keeps the living and those the same list brings back after him
        Fake fresh;build(fresh);tribe(fresh);const World v=fresh.world();uint8_t *one=P(fresh,40),*two=P(fresh,41),*three=P(fresh,42);
        for(uint8_t *x:{one,two,three})field<uint8_t>(x,off::PersonStatus)=StDead;
        for(unsigned k=0;k<16;++k)field<uint16_t>(one,relation_offset(k))=0;
        const unsigned ids[3]={42,41,13};for(unsigned k=0;k<3;++k)field<uint16_t>(one,relation_offset(k))=static_cast<uint16_t>(ids[k]);
        field<uint16_t>(one,relation_offset(8))=42;field<uint16_t>(one,off::PersonSpouse)=42;
        EditSet s2;CHECK(s2.put({OpKind::PersonRevive,40,2,0}) && s2.put({OpKind::PersonRevive,41,2,0}));CHECK(apply_structure(v,s2).applied==2);
        CHECK(field<uint16_t>(one,relation_offset(0))==41 && field<uint16_t>(one,relation_offset(1))==13 && !field<uint16_t>(one,relation_offset(2)));
        CHECK(!field<uint16_t>(one,relation_offset(8)) && !field<uint16_t>(one,off::PersonSpouse));
        for(const unsigned now:{0u,14u}) {   // the living one names him again, unless there is another by now
            field<uint8_t>(one,off::PersonStatus)=StDead;field<uint16_t>(one,off::PersonSpouse)=13;field<uint16_t>(P(fresh,13),off::PersonSpouse)=static_cast<uint16_t>(now);
            CHECK(apply_structure(v,s2).applied==2);CHECK(field<uint16_t>(P(fresh,13),off::PersonSpouse)==(now?now:40u) && field<uint16_t>(one,off::PersonSpouse)==(now?0u:13u));
        }
    }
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
    CHECK(field<uint8_t>(P(f,4101),off::PersonStatus)==StDead && field<uint8_t>(P(f,41),off::PersonStatus)==StFree);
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
    CHECK(has(30,BondSpouse));CHECK(!has(4101,BondHates));CHECK(!has(13,BondSibling));   // baseid-95: 4101 died with his force above, and nobody's list keeps him (2979B0)
    std::vector<BondRow> fb=bonds_of(w,10);bool child=false;for(const BondRow &r:fb)if(r.number==13 && r.kind==BondChild)child=true;CHECK(child);
}
static void test_definitions() {
    Fake f;build(f);World w=f.world();
    for(unsigned id=1;id<=MaxTrait;++id)f.make(off::TraitTable,id,0xE8);
    for(unsigned id=1;id<=MaxTactic;++id)f.make(off::TacticTable,id,0x90);
    EditSet s;
    CHECK(s.put({OpKind::TraitDef,5,1,static_cast<uint32_t>(-3000)}));CHECK(s.put({OpKind::TraitDef,5,2,21}));CHECK(s.put({OpKind::TraitDef,5,7,40}));
    CHECK(s.put({OpKind::TraitDef,5,8,static_cast<uint32_t>(-15)}));CHECK(s.put({OpKind::TraitDef,5,TraitFieldSelf,static_cast<uint32_t>(-1)}));
    CHECK(!s.put({OpKind::TraitDef,5,0,256}));CHECK(!s.put({OpKind::TraitDef,5,TraitFieldSelf,3}));CHECK(!s.put({OpKind::TraitDef,LastTrait+1,0,1}));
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
    unsigned counts[LastCity+1];count_base_hexes(w,counts);CHECK(counts[1]==100 && counts[2]==HexCount-100);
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
    // treasures. map1224-84: the game calls only a held one alive (235AD0), so the fake does too
    static std::vector<uint8_t *> goods;goods.clear();
    for(unsigned id=1;id<=MaxTreasure;++id)goods.push_back(f.make(off::TreasureTable,id,0x80));
    w.valid=[](uint8_t *o)->bool {for(uint8_t *g:goods)if(g==o)return field<uint8_t>(o,off::TreasureState)==1;return true;};
    uint8_t *horse=treasure_at(w,1),*seal=treasure_at(w,123),*spare=treasure_at(w,201);
    field<uint8_t>(horse,off::TreasureKind)=11;field<uint8_t>(horse,off::TreasureState)=1;field<uint16_t>(horse,off::TreasureOwner)=10;field<uint8_t>(horse,off::TreasurePicture)=7;field<uint8_t>(horse,0x4F)=1;
    field<uint8_t>(seal,off::TreasureKind)=SealTreasure;field<uint8_t>(seal,off::TreasureState)=1;
    CHECK(free_treasure_slot(w)==201);
    CHECK(!op_valid({OpKind::TreasureSet,201,TreasureFieldKind,SealTreasure}));CHECK(!op_valid({OpKind::TreasureSet,201,TreasureFieldKind,0}));
    CHECK(!treasure_movable(w,201));   // an empty spare slot has no kind yet
    CHECK(apply_treasure_set(w,{OpKind::TreasureSet,201,TreasureFieldKind,11}));CHECK(apply_treasure_set(w,{OpKind::TreasureSet,201,TreasureFieldTemplate,1}));
    CHECK(field<uint8_t>(spare,off::TreasurePicture)==7 && field<uint8_t>(spare,0x4F)==1);
    // map1224-81 양도: one bit of +0x4F; the same-kind button leaves an original treasure's own bit
    CHECK(op_valid({OpKind::TreasureSet,201,TreasureFieldGive,0}) && !op_valid({OpKind::TreasureSet,201,TreasureFieldGive,2}) && !op_valid({OpKind::TreasureSet,201,TreasureFields,0}));
    field<uint8_t>(spare,0x4F)=0x89;CHECK(apply_treasure_set(w,{OpKind::TreasureSet,201,TreasureFieldGive,0}) && field<uint8_t>(spare,0x4F)==0x88 && !read_treasure_field(spare,TreasureFieldGive));
    CHECK(apply_treasure_set(w,{OpKind::TreasureSet,201,TreasureFieldGive,1}) && field<uint8_t>(spare,0x4F)==0x89 && read_treasure_field(spare,TreasureFieldGive)==1);field<uint8_t>(spare,0x4F)=1;
    CHECK(apply_treasure_set(w,{OpKind::TreasureSet,1,TreasureFieldGive,0}) && apply_treasure_set(w,{OpKind::TreasureSet,1,TreasureFieldTemplate,201}) && !read_treasure_field(horse,TreasureFieldGive));field<uint8_t>(horse,0x4F)=1;
    CHECK(!apply_treasure_set(w,{OpKind::TreasureSet,123,TreasureFieldGive,1}));
    for(const Op &o:treasure_name_ops(201,L"한혈보마이름"))CHECK(apply_treasure_name(w,o));
    CHECK(treasure_name(w,201)==L"한혈보마이름");CHECK(field<uint16_t>(spare,off::TreasureNameCopy)==L'한' && field<uint16_t>(spare,off::TreasureNameCopy+12)==0);
    // local378: the ops the panel sends (owner in c); local377 put the owner in b and op_valid refused every 주기 / 빼앗기
    CHECK(op_valid(treasure_give_op(201,21)) && treasure_give_op(201,21).c==21 && treasure_give_op(201,21).b==0);
    CHECK(op_valid(treasure_hide_op(1,2)) && treasure_hide_op(1,2).c==TreasureHidden+2);
    CHECK(!op_valid(Op{OpKind::TreasureOwner,201,21,0}));   // the local377 shape stays refused
    for(unsigned st=0;st<=6;++st) {   // map1224-84: what the original itself hands over (325F80), and the two it never does
        uint8_t *x=treasure_at(w,5);const bool can=st>=1 && st<=5;field<uint8_t>(x,off::TreasureKind)=1;field<uint8_t>(x,off::TreasureState)=static_cast<uint8_t>(st);field<uint16_t>(x,off::TreasureOwner)=static_cast<uint16_t>(st==1?10:0);
        CHECK(treasure_movable(w,5)==can && apply_treasure_owner(w,treasure_give_op(5,21))==can && (field<uint8_t>(x,off::TreasureState)==1)==can && (field<uint16_t>(x,off::TreasureOwner)==21)==can);
    }
    memset(treasure_at(w,5),0,0x80);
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
    CHECK(op_valid({OpKind::FormationDef,5,1,45}));CHECK(op_valid({OpKind::FormationDef,5,1,FormationCap}));CHECK(!op_valid({OpKind::FormationDef,5,1,FormationCap+1}));CHECK(op_valid({OpKind::FormationDef,20,0,10}));CHECK(op_valid({OpKind::FormationDef,21,0,10}));CHECK(op_valid({OpKind::FormationDef,32,0,10}));CHECK(!op_valid({OpKind::FormationDef,LastForm+1,0,10}));CHECK(!op_valid({OpKind::FormationDef,5,4,0}));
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
    {   // map1224-50 the month it starts in: written only over the original's own
        std::vector<uint8_t> m(0x80,0);field<uint8_t>(m.data(),off::WorldStartMonth)=1;field<uint8_t>(m.data(),off::WorldNowMonth)=1;
        CHECK(patch_world_data(m.data(),L"",0,194,7,1)==4 && m[off::WorldStartMonth]==7 && m[off::WorldNowMonth]==7 && patch_world_data(m.data(),L"",0,194,9,1)==0 && patch_world_data(m.data(),L"",0,194,13,7)==0);
    }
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
    CHECK(!op_valid({OpKind::ForceSet,0,ForceFieldColor,3}) && !op_valid({OpKind::ForceSet,1,5,3}) && tail_joined(OpKind::ForceSet) && !keyed(OpKind::ForceSet));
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
    CHECK(read_base_field(w,52,BaseFieldGateCap)==5000);
    {   // map1224-50: a city's own cap stands in the table the cap hook answers from, 0 = the size's again; the city's bytes stay
        memset(city_caps(),0,(LastCity+1)*sizeof(uint16_t));const Op cap{OpKind::BaseFieldSet,1,BaseFieldGateCap,7300},none{OpKind::BaseFieldSet,1,BaseFieldGateCap,0};
        uint8_t *city=base_at(w,1);const uint32_t before=read_base_field(w,1,BaseFieldGateCap);const uint16_t raw=field<uint16_t>(city,off::BaseDurabilityCap);
        CHECK(before==city_cap_of(city) && op_valid(cap) && op_valid(none) && !op_valid({OpKind::BaseFieldSet,1,BaseFieldGateCap,10000}));
        CHECK(apply_base_field(w,cap) && city_caps()[1]==7300 && read_base_field(w,1,BaseFieldGateCap)==7300 && base_field_limit(w,1,BaseFieldDurability)==7300 && field<uint16_t>(city,off::BaseDurabilityCap)==raw);
        CHECK(apply_base_field(w,none) && !city_caps()[1] && read_base_field(w,1,BaseFieldGateCap)==before);
        // edui1227: the walls can be built up to what the page calls the largest, whatever size the city has now (+0x46 keeps the number of the size it began with)
        const uint32_t size_was=read_base_field(w,1,BaseFieldSize);
        for(unsigned size=1;size<=CitySizeMax;++size) {
            CHECK(apply_base_field(w,{OpKind::BaseFieldSet,1,BaseFieldSize,size}));const uint32_t largest=read_base_field(w,1,BaseFieldGateCap);
            CHECK(largest==cap_original(size,CapDurability) && base_field_limit(w,1,BaseFieldDurability)==largest && apply_base_field(w,{OpKind::BaseFieldSet,1,BaseFieldDurability,largest}) && read_base_field(w,1,BaseFieldDurability)==largest);
        }
        field<uint8_t>(base_at(w,1),base_field(BaseFieldSize).offset)=static_cast<uint8_t>(size_was);
        // 거점 전법: a city and a gate, a tactic of the scenario's own is renumbered with it
        for(const unsigned b:{1u,52u}) {const Op hit{OpKind::BaseFieldSet,b,BaseFieldTactic,17};CHECK(op_valid(hit) && apply_base_field(w,hit) && field<uint8_t>(base_at(w,b),0x48)==17 && read_base_field(w,b,BaseFieldTactic)==17);}
        for(unsigned any=0;any<=MaxTactic;++any)CHECK(op_valid({OpKind::BaseFieldSet,1,BaseFieldTactic,any}));   // map1224-55: any tactic
        CHECK(!op_valid({OpKind::BaseFieldSet,1,BaseFieldTactic,MaxTactic+1}) && preset_kind({OpKind::BaseFieldSet,1,BaseFieldTactic,17})==PresetPlaces);
        Numbers n;n.tactic[190]=195;std::vector<Op> ops{{OpKind::BaseFieldSet,1,BaseFieldTactic,190},{OpKind::BaseFieldSet,1,BaseFieldGold,190}};renumber(ops,n);CHECK(ops[0].c==195 && ops[1].c==190);
    }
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
    CHECK(op_valid({OpKind::PostSet,1,PostFieldTroops,PostTroopsMax}) && !op_valid({OpKind::PostSet,1,PostFieldTroops,PostTroopsMax+1}) && !op_valid({OpKind::PostSet,1,PostFieldTroops,0}) && op_valid({OpKind::PostSet,1,1,0}) && op_valid({OpKind::PostSet,1,4,PostStatMax}));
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
    // map1225-27: the scenario's places were laid out anew after the save. What hangs on the ground stays the save's, everything else follows; again and again
    {EditSet old=live,made=now;const auto name=[](unsigned area,const wchar_t *t){return place_name_ops(area,t)[0];};
     for(EditSet *s:{&old,&made})CHECK(s->put({OpKind::AreaMove,2,s==&old?7u:9u,1}) && s->put(name(2,s==&old?L"가":L"나")) && s->put({OpKind::CityProvince,1,0,s==&old?3u:4u}) && s->put({OpKind::GeoDef,3,0,s==&old?1u:2u}) &&
        s->put({OpKind::Text,3,TextStateName,intern_text(s==&old?L"옛주":L"새주")}) && s->put({OpKind::Text,300,TextTraitDesc,intern_text(s==&old?L"옛 글":L"새 글")}));
     CHECK(!same_ground(old.ops,made.ops) && same_ground(old.ops,old.ops));
     for(unsigned turn=0;turn<2;++turn) {
        const Followed g=follow_scenario(w,old,made);CHECK(!g.ground && (g.common!=0)==(turn==0));
        CHECK(old.find_keyed(OpKind::CityProvince,1,0)->c==3 && old.find_keyed(OpKind::GeoDef,3,0)->c==1 && text_of(old.find_keyed(OpKind::Text,3,TextStateName)->c)==L"옛주");
        CHECK(text_of(old.find_keyed(OpKind::Text,300,TextTraitDesc)->c)==L"새 글" && old.find_keyed(OpKind::FormationDef,1,0)->c==75);
        unsigned moves=0;for(const Op &o:old.ops)moves+=o.kind==OpKind::AreaMove?o.b:0u;CHECK(moves==7);
     }
     EditSet same=made;for(Op &o:same.ops)if(o.kind==OpKind::CityProvince)o.c=5;   // the places are the same: these follow too
     const Followed g=follow_scenario(w,same,made);CHECK(g.ground && g.common==2 && same.find_keyed(OpKind::CityProvince,1,0)->c==4);}
    // imjin1226-36: the scenario was drawn anew on another map and force 35 is somebody else there; 3092 is no longer in it. The save keeps its own forces and what it says of him
    {EditSet old=live,made=now;const uint32_t gone=3092;
     for(EditSet *s:{&old,&made})CHECK(s->put({OpKind::AreaMove,2,s==&old?7u:9u,1}) && s->put({OpKind::Text,48,TextKingdomName,intern_text(s==&old?L"왜":L"북위")}) && s->put({OpKind::FlagLetter,35,0,static_cast<uint32_t>(s==&old?L'왜':L'위')|13u<<16}) && s->put({OpKind::PaletteDef,40,0,s==&old?21u:22u})
        && s->put({OpKind::ForceShip,35,2,s==&old?18u:15u}) && s->put({OpKind::ForceForm,35,1,s==&old?3u:2u}) && s->put({OpKind::Text,35,TextNavyDesc,intern_text(s==&old?L"왜선":L"위선")}) && s->put({OpKind::TraitShip,300,0,s==&old?16u:17u}));
     old.ops.push_back({OpKind::PersonNew,gone,0,2});CHECK(old.put({OpKind::Text,gone,TextBio,intern_text(L"왜왕")}));CHECK(old.put({OpKind::Text,13,TextBio,intern_text(L"지운 글")}));
     for(unsigned turn=0;turn<2;++turn) {
        const Followed g=follow_scenario(w,old,made);CHECK(!g.ground);
        CHECK(text_of(old.find_keyed(OpKind::Text,48,TextKingdomName)->c)==L"왜" && old.find_keyed(OpKind::FlagLetter,35,0)->c==(static_cast<uint32_t>(L'왜')|13u<<16) && old.find_keyed(OpKind::PaletteDef,40,0)->c==21);
        CHECK(old.find_keyed(OpKind::ForceShip,35,2)->c==18 && old.find_keyed(OpKind::ForceForm,35,1)->c==3 && text_of(old.find_keyed(OpKind::Text,35,TextNavyDesc)->c)==L"왜선" && old.find_keyed(OpKind::TraitShip,300,0)->c==17);   // what a trait puts there is told by the trait: it follows
        const Op *bio=old.find_keyed(OpKind::Text,gone,TextBio);CHECK(bio && text_of(bio->c)==L"왜왕");
        CHECK(!old.find_keyed(OpKind::Text,13,TextBio));   // an original officer whose text the scenario gave up gets the original one back, as before
     }}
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
// 지역 추가 (area_ext_model.h): the original alive test of an area (235470: number != 0 and +0x34 in 1..51) on the area objects only.
// The list with an index beside it: a world is asked "is this one in use" for every cell and area, and walking the list each time was most of the time of the whole fixture (edui1228-34).
struct Objects {
    void clear() {list.clear();index.clear();}
    void push_back(uint8_t *o) {list.push_back(o);index.insert(o);}
    bool has(uint8_t *o) const {return index.count(o)!=0;}
    size_t size() const {return list.size();}
    std::vector<uint8_t *>::const_iterator begin() const {return list.begin();}
    std::vector<uint8_t *>::const_iterator end() const {return list.end();}
private:
    std::vector<uint8_t *> list;std::unordered_set<uint8_t *> index;
};
static Objects area_objects,base_objects,building_objects;
static bool alive_like_original(uint8_t *o) {
    if(area_objects.has(o)) {const unsigned b=field<uint8_t>(o,off::AreaInitBase);return b>=1 && b<=51;}
    if(base_objects.has(o))return !field<uint8_t>(o,BaseDead);   // 2355E0 / 2359B0
    if(building_objects.has(o))return field<uint8_t>(o,off::BuildingType)!=0;
    return true;
}
static void test_area_create() {
    Fake f;build(f);area_objects.clear();
    for(unsigned a=1;a<=3;++a)area_objects.push_back(area_slot(f.world(),a));
    for(unsigned a:{344u,345u,500u})area_objects.push_back(f.make(off::AreaTable,a,0x100));
    World w=f.world();w.valid=&alive_like_original;
    // area 2 = every cell but 1 (town 5000) and a 7-cell area 3 far away; area 1 = the first row part
    for(unsigned a=1;a<=3;++a) {field<uint8_t>(area_slot(w,a),off::AreaInitBase)=2;field<uint8_t>(area_slot(w,a),off::AreaHomeBase)=2;field<uint8_t>(area_slot(w,a),off::AreaAdjMask)=0xFF;}
    uint8_t *src=area_at(w,2),*fresh=area_slot(w,344);
    field<uint16_t>(src,off::AreaCenter)=5000;field<uint16_t>(src,off::AreaPopulation)=20000;field<uint8_t>(src,off::AreaSecurity)=70;
    field<uint16_t>(src,AreaCommerce)=390;field<uint8_t>(src,AreaBuildCap)=19;field<uint8_t>(fresh,off::AreaAdjMask)=0xFF;
    field<uint16_t>(src,off::AreaAdjacent)=1;field<uint16_t>(area_at(w,1),off::AreaAdjacent)=2;
    CHECK(!area_at(w,344) && area_slot(w,344)==fresh);
    const unsigned centre=220*100+100;
    EditSet s;CHECK(s.put(area_create_op(344,centre,TerrainTown,2)));
    unsigned n[6];hex_neighbors(centre,n);
    for(unsigned k=0;k<6;++k)CHECK(s.put({OpKind::HexArea,n[k],344,2}));
    // text: the line survives a save marker and a scenario file; numbers 343 and 500, a plain terrain and the area itself are refused
    {EditSet back;unsigned skipped=9;CHECK(parse(serialize(s),back,&skipped) && !skipped && back.ops.size()==7 && back.ops[0].kind==OpKind::AreaCreate && back.ops[0].b==(centre|(15u<<16)));}
    CHECK(!op_valid(area_create_op(343,centre,15,2)) && !op_valid(area_create_op(500,centre,15,2)) && op_valid(area_create_op(499,centre,18,2)));
    CHECK(!op_valid(area_create_op(344,centre,4,2)) && !op_valid(area_create_op(344,centre,19,2)) && !op_valid(area_create_op(344,centre,15,344)));
    CHECK(map_level(OpKind::AreaCreate) && moves_cells(s) && !load_level(s.ops[0]));
    // without the create step nothing of the new area is applied (a failed create leaves the original map)
    {Counts c=apply_map(w,s,false);CHECK(c.applied==0 && c.refused==7);}
    CHECK(area_create_check(w,area_create_op(344,5000,15,2))==AreaCreateCell);   // the source's own centre
    CHECK(area_create_check(w,area_create_op(344,50,15,2))==AreaCreateCell);      // a cell of another area
    field<uint8_t>(hex_at(w,centre),off::HexTerrain)=14;CHECK(area_create_check(w,s.ops[0])==AreaCreateCell);field<uint8_t>(hex_at(w,centre),off::HexTerrain)=1;
    CHECK(area_create_check(w,area_create_op(344,centre,15,345))==AreaCreateNoSource && area_create_check(w,area_create_op(346,centre,15,2))==AreaCreateNoObject);
    const std::vector<uint8_t> before(fresh,fresh+0x98);
    CHECK(area_create(w,s.ops[0],true)==AreaCreateOk && area_create_check(w,s.ops[0])==AreaCreateTaken);
    Counts c=apply_map(w,s,false);CHECK(c.applied==7 && c.refused==0);
    CHECK(area_at(w,344)==fresh && area_name(w,344)==L"새마을" && field<uint16_t>(fresh,off::AreaCenter)==centre);
    CHECK(field<uint8_t>(fresh,off::AreaInitBase)==2 && field<uint8_t>(fresh,off::AreaHomeBase)==2 && field<uint8_t>(fresh,off::AreaInitialForce)==2);
    CHECK(field<uint16_t>(fresh,off::AreaPopulation)==20000 && field<uint8_t>(fresh,off::AreaSecurity)==70 && field<uint16_t>(fresh,AreaCommerce)==390 && field<uint8_t>(fresh,AreaBuildCap)==19);
    CHECK(field<uint8_t>(hex_at(w,centre),off::HexTerrain)==15 && field<uint16_t>(fresh,off::AreaTiles)==7 && field<uint16_t>(src,off::AreaTiles)==static_cast<uint16_t>(HexCount-107));
    CHECK(area_loose_cells(w,344)==0 && area_loose_cells(w,2)==0);
    field<uint16_t>(hex_at(w,30000),off::HexArea)=344;CHECK(area_loose_cells(w,344)==1);field<uint16_t>(hex_at(w,30000),off::HexArea)=2;
    // adjacency: a ring inside area 2 touches only area 2, in both lists; the kept neighbour keeps its slot
    {std::vector<Adjacency> adj;std::vector<uint8_t> changed;unsigned dropped=9;CHECK(compute_adjacency(w,s,adj,changed,&dropped)==2 && !dropped);
     CHECK(adj[344].slot[0]==2 && !adj[344].slot[1] && adj[2].slot[0]==1 && adj[2].slot[1]==344 && !changed[1]);}
    // a load: the original map again, the common data back (as fixdefs::restore does), the values of the save stay
    for(unsigned k=0;k<6;++k)field<uint16_t>(hex_at(w,n[k]),off::HexArea)=2;
    field<uint16_t>(hex_at(w,centre),off::HexArea)=2;field<uint8_t>(hex_at(w,centre),off::HexTerrain)=1;field<uint16_t>(src,off::AreaTiles)=static_cast<uint16_t>(HexCount-100);
    for(const AreaBytes &b:area_create_bytes())memcpy(fresh+b.at,before.data()+b.at,b.width);
    CHECK(!area_at(w,344));
    field<uint16_t>(fresh,off::AreaPopulation)=12345;field<uint8_t>(fresh,off::AreaSecurity)=33;field<uint8_t>(fresh,off::AreaHomeBase)=5;
    CHECK(area_create(w,s.ops[0],false)==AreaCreateOk);
    CHECK(field<uint16_t>(fresh,off::AreaPopulation)==12345 && field<uint8_t>(fresh,off::AreaSecurity)==33 && field<uint8_t>(fresh,off::AreaHomeBase)==5 && field<uint8_t>(fresh,off::AreaInitBase)==2);
    // a port in the next free number; the home city follows the source
    CHECK(area_create(w,area_create_op(345,220*60+60,TerrainPort,2),true)==AreaCreateOk && field<uint8_t>(hex_at(w,220*60+60),off::HexTerrain)==18 && area_name(w,345)==L"새항");
}
// 거점 추가 (local builds only, base_create_model.h): op text, checks, what a new game writes and what a load leaves to the save.
static void test_base_create() {
    Fake f;build(f);World w=f.world();
    const unsigned centre=220*100+100;unsigned n[6];hex_neighbors(centre,n);
    uint8_t *a=f.make(off::AreaTable,344,0x100),*b=building_at(w,62),*city=base_at(w,2);std::vector<uint8_t> gate(0xC0,0);
    const Op o=base_create_op(62,0x9,centre,120,344);
    EditSet s;CHECK(s.put(o));
    EditSet mark=s;base_state_ops(62,gate.data(),mark.ops);CHECK(mark.ops.size()==17);
    {EditSet back;unsigned skipped=9;CHECK(parse(serialize(mark),back,&skipped) && !skipped && back.ops.size()==17 && back.ops[0].a==o.a && back.ops[0].b==o.b && back.ops[0].c==344 && base_state_at(back.ops[16])==StateLast);}
    {EditSet beside;CHECK(!editor_mark::needs_editor(serialize(beside)));beside.ops.push_back(o);CHECK(editor_mark::needs_editor(serialize(beside)));}   // audit1226-13: the save asks for the editor
    CHECK(op_valid(o) && map_level(o.kind) && !op_valid(base_create_op(61,0,centre,0,344)) && !op_valid(base_create_op(62,64,centre,0,344)) && !op_valid(base_create_op(62,0,centre,360,344)) && op_valid(base_create_op(101,0,centre,0,2)) && !op_valid(base_create_op(102,0,centre,0,344)) && !op_valid(base_create_op(62,0,centre,0,500)));
    CHECK(!op_valid({OpKind::BaseCreate,62|(5u<<8),centre,344}));   // a city comes later
    CHECK(!op_valid({OpKind::BaseState,62|(0x2A<<8),0,0}) && !op_valid({OpKind::BaseState,62|(0x6C<<8),0,0}) && !op_valid({OpKind::BaseState,61|(0x2C<<8),0,0}) && op_valid({OpKind::BaseState,255|(0x68<<8),0,0}));
    CHECK(base_create_check(w,o,true)==BaseCreateNoArea);
    field<uint16_t>(a,off::AreaCenter)=centre;field<uint16_t>(hex_at(w,centre),off::HexArea)=344;field<uint8_t>(hex_at(w,centre),off::HexTerrain)=17;
    CHECK(base_create_check(w,o,true)==BaseCreateNoHome);field<uint8_t>(a,off::AreaHomeBase)=52;CHECK(base_create_check(w,o,true)==BaseCreateNoHome);   // a gate is no home
    field<uint8_t>(a,off::AreaHomeBase)=2;CHECK(base_create_check(w,o,true)==BaseCreateOk && base_create_check(w,o,false)==BaseCreateSave);
    field<uint8_t>(b,off::BuildingType)=9;CHECK(base_create_check(w,o,true)==BaseCreateTaken);field<uint8_t>(b,off::BuildingType)=0;
    field<uint8_t>(hex_at(w,n[0]),off::HexTerrain)=15;CHECK(base_create_check(w,o,true)==BaseCreateCell);field<uint8_t>(hex_at(w,n[0]),off::HexTerrain)=1;
    CHECK(!base_created(w,o));field<uint8_t>(building_at(w,2),off::BuildingOwner)=2;
    base_create(w,o,gate.data(),true);uint8_t *g=gate.data();
    CHECK(g[off::GateNumber]==11 && field<uint16_t>(g,BaseNumber)==62 && g[BaseAdjacent]==2 && g[off::BaseCorps]==field<uint8_t>(city,off::BaseCorps) && g[off::BaseCorps]==3 && field<uint16_t>(g,off::BaseName)==L'새');
    CHECK(field<uint16_t>(g,off::BaseGovernor)==0 && field<uint32_t>(g,off::BaseTroops)==NewGateTroops && field<uint16_t>(a,AreaDirection)==120);
    CHECK(field<uint8_t>(b,off::BuildingType)==2 && field<uint16_t>(b,off::BuildingCell)==centre && field<uint8_t>(b,off::BuildingOwner)==2 && base_created(w,o));
    for(unsigned k=0;k<6;++k)CHECK(field<uint8_t>(hex_at(w,n[k]),off::HexTerrain)==(k==0 || k==3?17:1));
    Counts c=apply_map(w,s,false);CHECK(c.applied==1 && !c.refused);
    {const Op wall{OpKind::HexArea,n[0],344,field<uint16_t>(hex_at(w,n[0]),off::HexArea)},other{OpKind::HexArea,n[0],2,344};CHECK(apply_map_op(w,wall,false) && field<uint16_t>(hex_at(w,n[0]),off::HexArea)==344 && !apply_map_op(w,other,false));}   // the wall cells go to the gate's area
    // a load: the building comes from the save (maybe taken by another force since), the gate's own values from the marker
    field<uint8_t>(b,off::BuildingOwner)=1;field<uint32_t>(g,off::BaseTroops)=777;g[off::BaseCorps]=1;mark=s;base_state_ops(62,g,mark.ops);
    std::vector<uint8_t> again(0xC0,0);CHECK(base_create_check(w,o,false)==BaseCreateOk);base_create(w,o,again.data(),false);
    CHECK(field<uint32_t>(again.data(),off::BaseTroops)==0 && base_state_apply(mark.ops,62,again.data())==16 && !memcmp(again.data(),g,0xC0) && field<uint8_t>(b,off::BuildingOwner)==1);
    // baseid-17: a moved new gate - the save holds the building where the edit set's last areamove put it
    field<uint16_t>(b,off::BuildingCell)=static_cast<uint16_t>(centre+2);
    CHECK(base_create_check(w,o,false)==BaseCreateSave && base_create_check(w,o,false,centre+2)==BaseCreateOk && base_created(w,o));
    field<uint16_t>(b,off::BuildingCell)=static_cast<uint16_t>(centre);CHECK(base_create_check(w,o,false,centre+2)==BaseCreateSave);
}
// 거점 추가·종류 바꾸기 (local builds only, place_edit_model.h, baseid-29): the plans, the session and the replay of a new game end the same.
static void place_world(Fake &f,World &w) {
    build(f);
    for(unsigned a:{1u,2u,3u})area_objects.push_back(area_slot(f.world(),a));
    for(unsigned a=344;a<=500;++a)area_objects.push_back(f.make(off::AreaTable,a,0x100));
    w=f.world();w.valid=&alive_like_original;
    for(unsigned a=1;a<=3;++a) {field<uint8_t>(area_slot(w,a),off::AreaInitBase)=2;field<uint8_t>(area_slot(w,a),off::AreaHomeBase)=2;}
    field<uint16_t>(area_at(w,2),off::AreaCenter)=5000;field<uint8_t>(hex_at(w,5000),off::HexTerrain)=15;
    field<uint8_t>(hex_at(w,220*50+50),off::HexTerrain)=13;   // a river cell
    for(unsigned b=62;b<=101;++b)field<uint8_t>(building_at(w,b),off::BuildingType)=0;
}
static bool gate_made(const World &w,const Op &o) {   // what the DLL's maker does to the map
    if(base_create_check(w,o,true))return false;
    static std::vector<uint8_t> gate(0xC0);base_create(w,o,gate.data(),true);return true;
}
struct AreaObjects {Objects before=area_objects,bases=base_objects,buildings=building_objects;~AreaObjects(){area_objects=before;base_objects=bases;building_objects=buildings;}};   // the area list of a world that ends with the block
// a session's edit on a fake map, as the DLL does it
static void do_ops(const World &w,EditSet &e,const std::vector<Op> &ops) {
    for(const Op &o:ops) {
        if(o.kind==OpKind::AreaCreate)CHECK(area_create(w,o,true)==AreaCreateOk);
        else if(o.kind!=OpKind::BaseCreate)CHECK(apply_map_op(w,o,false));
        CHECK(op_valid(o) && e.put(o));
    }
}
// the same map as a new game makes of the list
static unsigned replay_differs(const World &w,const EditSet &e) {
    AreaObjects keep;area_objects.clear();Fake *g=new Fake;World x;place_world(*g,x);
    for(unsigned a=1;a<=3;++a)field<uint8_t>(area_slot(x,a),off::AreaHomeBase)=0;   // a new game's original areas have only +0x34 until the rebuild (local644: 63 was refused)
    for(const Op &o:e.ops)if(o.kind==OpKind::AreaCreate)CHECK(area_prepare(x,o,true)==AreaCreateOk);
    base_maker=&gate_made;const Counts c=apply_map(x,e,false);base_maker=nullptr;CHECK(!c.refused);
    unsigned wrong=0;for(unsigned h=0;h<HexCount;++h)wrong+=field<uint8_t>(hex_at(w,h),off::HexTerrain)!=field<uint8_t>(hex_at(x,h),off::HexTerrain) || field<uint16_t>(hex_at(w,h),off::HexArea)!=field<uint16_t>(hex_at(x,h),off::HexArea);
    for(uint8_t *o:keep.before)area_objects.push_back(o);
    for(unsigned a=1;a<=MaxArea;++a) {wrong+=(area_at(w,a)!=nullptr)!=(area_at(x,a)!=nullptr);if(area_at(w,a) && area_at(x,a))wrong+=field<uint16_t>(area_at(w,a),off::AreaCenter)!=field<uint16_t>(area_at(x,a),off::AreaCenter);}
    delete g;return wrong;
}
// baseid-30: the river is another area: pressed on the water or on the land, the port stands on the shore and takes water of that area.
static void test_place_shore() {
    AreaObjects keep;area_objects.clear();Fake f;World w;place_world(f,w);const unsigned col=100;
    auto river=[&](const World &m){for(unsigned y=60;y<90;++y)for(unsigned x=col;x<col+3;++x) {uint8_t *h=hex_at(m,y*220+x);field<uint8_t>(h,off::HexTerrain)=13;field<uint16_t>(h,off::HexArea)=3;}
        field<uint16_t>(area_at(m,3),off::AreaCenter)=static_cast<uint16_t>(70*220+col+1);};
    river(w);std::vector<Op> none;
    for(unsigned cell:{75*220+col-3,75*220+col-1,75*220+col,75*220+col+1}) {
        const PlaceAddPlan p=plan_place_add(w,none,cell,TerrainPort,1,0);
        CHECK(!p.why && centre_ground(field<uint8_t>(hex_at(w,p.cell),off::HexTerrain)) && p.source!=3 && p.others.size()==1 && p.others[0]==3);
        bool near_enough=false;for(unsigned h:hex_disc(cell,PortReach))near_enough=near_enough || h==p.cell;CHECK(near_enough);
        bool wet=false,both=true;for(unsigned k=0;k<6;++k)if(in_cells(p.cells,hex_step(p.cell,k)))wet=wet || water_terrain(field<uint8_t>(hex_at(w,hex_step(p.cell,k)),off::HexTerrain));
        for(const Op &o:p.ops)if(o.kind==OpKind::HexArea)both=both && o.c==field<uint16_t>(hex_at(w,o.a),off::HexArea);
        CHECK(wet && both);
    }
    CHECK(plan_place_add(w,none,75*220+col-6,TerrainPort,1,0).why==PlaceWater);
    EditSet e;const PlaceAddPlan p=plan_place_add(w,e.ops,75*220+col+1,TerrainPort,2,0);
    do_ops(w,e,p.ops);CHECK(area_kind_now(w,p.area)==TerrainPort && !area_loose_cells(w,p.area) && !area_loose_cells(w,3) && !area_loose_cells(w,p.source));
}
// baseid-32: whatever is taken away again leaves the map the rest of the list makes by itself.
static void test_place_remove() {
    AreaObjects keep;area_objects.clear();Fake f;World w;place_world(f,w);EditSet e;std::vector<uint8_t> first(HexCount);
    for(unsigned h=0;h<HexCount;++h)first[h]=field<uint8_t>(hex_at(w,h),off::HexTerrain);
    const unsigned town=220*100+100,gate=220*110+60;
    CHECK(apply_map_op(w,{OpKind::Terrain,town+1,5,0},true) && e.put({OpKind::Terrain,town+1,5,0}));
    do_ops(w,e,plan_place_add(w,e.ops,town,TerrainTown,2,0).ops);
    do_ops(w,e,plan_place_add(w,e.ops,gate,TerrainGate,2,1).ops);
    do_ops(w,e,{area_move_op(344,town+1,area_move_fill(w,344,town+1))});
    do_ops(w,e,plan_place_add(w,e.ops,town,TerrainTown,1,0).ops);   // 346, out of 344
    do_ops(w,e,{gate_turn_op(345,1,30,gate_turn_fill(w,345,1))});
    for(const Op &o:place_name_ops(PlaceBase|62,L"갑"))e.put(o);
    e.put(area_link_op(344,345,true));e.put({OpKind::BaseFieldSet,62,BaseFieldTroops,100});
    CHECK(!replay_differs(w,e));
    CHECK(plan_place_remove(w,e.ops,2,first.data()).why==PlaceNotNew && plan_place_remove(w,e.ops,400,first.data()).why==PlaceNoArea);
    {std::vector<Op> t=e.ops;t.push_back({OpKind::TreasureOwner,1,0,TreasureHidden+344});CHECK(plan_place_remove(w,t,344,first.data()).why==PlaceTreasure);}
    for(unsigned area:{344u,345u,346u}) {   // 344 first: 346 came out of it
        const PlaceRemovePlan p=plan_place_remove(w,e.ops,area,first.data());
        CHECK(!p.why && p.gate==(area==345?62u:0u) && p.source!=area);
        apply_place_remove(w,p,area);e.ops=p.ops;
        CHECK(!area_at(w,area) && !replay_differs(w,e));
        for(const Op &o:e.ops)CHECK(op_valid(o) && !(o.kind==OpKind::AreaLink));
    }
    CHECK(e.ops.size()==1 && e.ops[0].kind==OpKind::Terrain);
}
// baseid-35: an original town made a gate stands at the new game, and the officers put into a new gate are in it there as in the session.
static std::vector<uint8_t> people_gates[2];
static uint8_t *people_gate(unsigned n) {return n>=62 && n<=63 && !people_gates[n-62].empty()?people_gates[n-62].data():nullptr;}
static bool people_maker(const World &w,const Op &o) {
    if(base_create_check(w,o,true))return false;
    std::vector<uint8_t> &g=people_gates[new_base(o)-62];g.assign(0xC0,0);base_create(w,o,g.data(),true);
    const unsigned city=area_city(w,o.c);field<uint8_t>(g.data(),off::BaseCorps)=field<uint8_t>(base_at(w,city),off::BaseCorps);return true;
}
static void test_gate_people() {
    AreaObjects keep;area_objects.clear();Fake f;World w;place_world(f,w);EditSet e;extra_base=&people_gate;for(auto &g:people_gates)g.clear();
    const PlaceKindPlan town=plan_place_kind(w,e.ops,2,TerrainGate);CHECK(!town.why && town.gate==62);do_ops(w,e,town.ops);
    for(const Op &o:e.ops)if(o.kind==OpKind::BaseCreate)CHECK(people_maker(w,o));
    field<uint16_t>(hex_at(w,5000),off::HexFacility)=62;   // gate_stamps
    CHECK(base_force(w,62)==2 && cell_base(w,5000)==62);
    auto act=[&](const Op &o){CHECK(op_valid(o) && apply_structure_op(w,o) && e.put(o));};
    act({OpKind::PersonMove,21,2,62});act({OpKind::PersonRevive,40,62,0});act({OpKind::PersonMove,40,2,62});act({OpKind::PersonRevive,41,62,0});
    act({OpKind::PersonRevive,42,62,0});act({OpKind::PersonRevive,42,2,0});   // put there, then to the city
    CHECK(!op_valid({OpKind::PersonMove,21,2,128}) && op_valid({OpKind::BaseOwner,62,1,0}) && !apply_structure_op(w,{OpKind::BaseOwner,62,1,0}) && !op_valid({OpKind::BaseOwner,128,1,0}));
    CHECK(gate_people(w,62)==3 && !replay_differs(w,e));
    {   // the new game: the structural ops run before the gate stands
        AreaObjects inner;area_objects.clear();Fake g;World x;place_world(g,x);const std::vector<uint8_t> session=people_gates[0];people_gates[0].clear();
        for(unsigned a=1;a<=3;++a)field<uint8_t>(area_slot(x,a),off::AreaHomeBase)=0;
        const Counts s=apply_structure(x,e);CHECK(!s.refused && field<uint16_t>(person_num(x,21),off::PersonLocation)==2);
        base_maker=&people_maker;const Counts m=apply_map(x,e,false);base_maker=nullptr;CHECK(!m.refused && base_at(x,62));
        CHECK(people_to_gates(x,e.ops)==3);settle_world(x);
        const unsigned seat=field<uint16_t>(base_at(w,62),off::BaseGovernor);CHECK((seat==21 || seat==40) && field<uint16_t>(base_at(x,62),off::BaseGovernor)==seat && field<uint8_t>(person_num(x,seat),off::PersonStatus)==StGovernor);
        for(unsigned n:{21u,40u,41u,42u,20u})for(unsigned at:{off::PersonHome,off::PersonLocation})CHECK(field<uint16_t>(person_num(x,n),at)==field<uint16_t>(person_num(w,n),at));
        for(unsigned n:{21u,40u,41u,42u})CHECK(field<uint8_t>(person_num(x,n),off::PersonStatus)==field<uint8_t>(person_num(w,n),off::PersonStatus) && field<uint8_t>(person_num(x,n),off::PersonCorps)==field<uint8_t>(person_num(w,n),off::PersonCorps));
        people_gates[0]=session;
    }
    {   // te1222 (user 「관문도 빈세력으로 만들기」): the same new game with the gate left to nobody - its officers stand there as 재야, its ground has no owner
        const Op free{OpKind::GateFree,62,0,1};CHECK(op_valid(free) && keyed(OpKind::GateFree) && preset_kind(free)==PresetPlaces && !op_valid({OpKind::GateFree,52,0,1}));
        EditSet set=e;CHECK(set.put(free) && gate_free(set.ops,62) && !gate_free(e.ops,62) && !gate_free(set.ops,63));
        CHECK(gate_free({{OpKind::BaseOwner,52,0,0}},52) && !gate_free({{OpKind::BaseOwner,52,0,0},{OpKind::BaseOwner,52,1,0}},52));
        Scenario s,back;s.name=L"관문";s.base=3;s.edits=set;CHECK(parse_scenario(serialize_scenario(s),back) && back.edits.ops.size()==set.ops.size() && gate_free(back.edits.ops,62));
        std::vector<Op> t=set.ops;for(Op &o:t)if(o.kind==OpKind::BaseCreate)o.a=(o.a&~0xFFu)|63;else if(o.kind==OpKind::GateFree)o.a=63;
        compact_gates(t);CHECK(gate_free(t,62) && !gate_free(t,63));   // it keeps the gate it was written for
        AreaObjects inner;area_objects.clear();Fake g;World x;place_world(g,x);const std::vector<uint8_t> session=people_gates[0];people_gates[0].clear();
        CHECK(!apply_structure(x,set).refused);base_maker=&people_maker;apply_map(x,set,false);base_maker=nullptr;CHECK(base_at(x,62));
        field<uint8_t>(people_gates[0].data(),off::BaseCorps)=0;field<uint8_t>(building_at(x,62),off::BuildingOwner)=0;   // gate_owner
        CHECK(people_to_gates(x,set.ops)==3);settle_world(x);CHECK(!field<uint16_t>(base_at(x,62),off::BaseGovernor));
        for(unsigned n:{21u,40u,41u})CHECK(field<uint8_t>(person_num(x,n),off::PersonStatus)==StFree && !field<uint8_t>(person_num(x,n),off::PersonCorps) && field<uint16_t>(person_num(x,n),off::PersonLocation)==62);
        recompute_owners(x,&set.ops);const unsigned land=gate_area(x,62);CHECK(land);unsigned held=0,others=0;
        for(unsigned h=0;h<HexCount;++h)if(uint8_t *c=hex_at(x,h))(field<uint16_t>(c,off::HexArea)==land?held:others)+=field<uint8_t>(c,off::HexOwner)!=0;
        CHECK(!held && others);
        // and back to its city: the session (x) and a new game of the longer list agree, the officers stay 재야 in both
        const std::vector<Op> stay=gate_stayers(x,set.ops,62);CHECK(stay.size()==5);   // two came in as officers
        EditSet again=e;for(const Op &o:stay) {CHECK(op_valid(o) && again.put(o));}
        field<uint8_t>(people_gates[0].data(),off::BaseCorps)=field<uint8_t>(base_at(x,2),off::BaseCorps);CHECK(base_force(x,62)==2 && !settle_gate_people(x,62));
        {   AreaObjects deep;area_objects.clear();Fake k;World y;place_world(k,y);people_gates[0].clear();
            CHECK(!apply_structure(y,again).refused);base_maker=&people_maker;apply_map(y,again,false);base_maker=nullptr;CHECK(base_force(y,62)==2 && people_to_gates(y,again.ops)==3);
            for(unsigned n:{21u,40u,41u})for(const Fake *q:{&g,&k}) {const World at=const_cast<Fake *>(q)->world();CHECK(field<uint8_t>(person_num(at,n),off::PersonStatus)==StFree && field<uint16_t>(person_num(at,n),off::PersonHome)==62 && !field<uint8_t>(person_num(at,n),off::PersonCorps));}
        }
        recompute_owners(x,&e.ops);people_gates[0]=session;
    }
    {   // numbers: the gate is 63 with another before it, then that one goes
        std::vector<Op> t=e.ops;for(Op &o:t) {if(o.kind==OpKind::BaseCreate)o.a=(o.a&~0xFFu)|63;else if(o.kind==OpKind::PersonMove)o.c=63;else if(o.kind==OpKind::PersonRevive && o.b==62)o.b=63;}
        CHECK(compact_gates(t)==1 && t.size()==e.ops.size());for(size_t i=0;i<t.size();++i)CHECK(t[i].a==e.ops[i].a && t[i].b==e.ops[i].b && t[i].c==e.ops[i].c);
        drop_gate_ops(t,62,2);unsigned left=0;for(const Op &o:t) {CHECK(op_valid(o));left+=(o.kind==OpKind::PersonMove && o.c) || (o.kind==OpKind::PersonRevive && o.b!=2) || o.kind==OpKind::BaseCreate;}CHECK(!left && t.size()==e.ops.size()-1);
    }
    uint8_t *g=people_gates[0].data();field<uint8_t>(g,off::BaseCorps)=1;   // the city went to force 1
    CHECK(settle_gate_people(w,62)==2 && field<uint16_t>(person_num(w,21),off::PersonLocation)==2 && field<uint16_t>(person_num(w,40),off::PersonHome)==2);
    CHECK(gate_people(w,62)==1 && field<uint8_t>(person_num(w,41),off::PersonStatus)==StFree && !settle_gate_people(w,62));
    CHECK(apply_structure_op(w,{OpKind::PersonMove,14,1,62}));field<uint8_t>(g,off::BaseCorps)=0;   // and to nobody
    CHECK(settle_gate_people(w,62)==1 && field<uint8_t>(person_num(w,14),off::PersonStatus)==StFree && field<uint16_t>(person_num(w,14),off::PersonLocation)==62);
    extra_base=nullptr;
}
// baseid-38: a city or an original gate goes out of use, its number stands again somewhere else; a new game and a load end on the same map.
// Areas 1 2 3 = columns 0.. 70.. 140.. with cities 1 2 3, area 4 = gate 52 of city 1, area 5 = a town of city 2, area 6 = a town of city 3.
static const unsigned kVoidCentre[7]={0,50*220+30,50*220+100,50*220+180,80*220+64,100*220+75,100*220+190};
static void void_world(Fake &f,World &w) {
    build(f);w=f.world();for(unsigned a:{4u,5u,6u})f.make(off::AreaTable,a,0x100);
    for(unsigned a=1;a<=6;++a)area_objects.push_back(area_slot(w,a));
    for(unsigned a=344;a<=500;++a)area_objects.push_back(f.make(off::AreaTable,a,0x100));
    for(unsigned b=1;b<=MaxBase;++b)base_objects.push_back(base_slot(w,b));
    for(unsigned b=1;b<=101;++b) {building_objects.push_back(building_slot(w,b));field<uint8_t>(building_slot(w,b),off::BuildingType)=0;field<uint16_t>(building_slot(w,b),off::BuildingCell)=0xFFFF;}
    w.valid=&alive_like_original;
    static const uint8_t home[7]={0,1,2,3,1,2,3};
    for(unsigned a=1;a<=6;++a) {field<uint8_t>(area_slot(w,a),off::AreaInitBase)=home[a];field<uint16_t>(area_slot(w,a),off::AreaCenter)=static_cast<uint16_t>(kVoidCentre[a]);field<uint16_t>(area_slot(w,a),off::AreaTiles)=0;}
    for(unsigned h=0;h<HexCount;++h) {const unsigned x=h%220,y=h/220,a=y>=70 && y<90 && x>=60 && x<70?4u:y>=90 && x>=70 && x<80?5u:y>=90 && x>=180 && x<200?6u:x<70?1u:x<140?2u:3u;
        field<uint16_t>(hex_at(w,h),off::HexArea)=static_cast<uint16_t>(a);++field<uint16_t>(area_slot(w,a),off::AreaTiles);}
    for(unsigned b:{1u,2u,3u,52u}) {const unsigned c=kVoidCentre[b==52?4:b];uint8_t *bd=building_slot(w,b);field<uint8_t>(bd,off::BuildingType)=b==52?2:1;field<uint16_t>(bd,off::BuildingCell)=static_cast<uint16_t>(c);
        for(unsigned k=0;k<7;++k)if(b!=52 || k==0 || k==3 || k==6) {uint8_t *x=hex_at(w,k<6?hex_step(c,k):c);field<uint8_t>(x,off::HexTerrain)=b==52?17:16;field<uint16_t>(x,off::HexFacility)=static_cast<uint16_t>(b);}}
    for(unsigned a:{5u,6u})field<uint8_t>(hex_at(w,kVoidCentre[a]),off::HexTerrain)=15;
    field<uint8_t>(base_at(w,3),off::BaseCorps)=3;field<uint8_t>(building_at(w,3),off::BuildingOwner)=2;   // force 2: cities 2 and 3
    base_slot(w,1)[BaseAdjacent]=2;base_slot(w,1)[BaseAdjacent+1]=52;base_slot(w,52)[BaseAdjacent]=1;base_slot(w,2)[BaseAdjacent]=1;base_slot(w,2)[BaseAdjacent+1]=3;base_slot(w,3)[BaseAdjacent]=2;
}
static void void_ops(const World &w,EditSet &e,const std::vector<Op> &ops) {for(const Op &o:ops)CHECK(op_valid(o) && (structural_op(o.kind)?apply_structure_op(w,o):map_level(o.kind)?apply_map_op(w,o,true):apply_place_name(w,o)) && put_placed(e,o));}
static unsigned same_world(const World &w,const World &x) {
    unsigned wrong=0;
    for(unsigned h=0;h<HexCount;++h)wrong+=field<uint8_t>(hex_at(w,h),off::HexTerrain)!=field<uint8_t>(hex_at(x,h),off::HexTerrain) || field<uint16_t>(hex_at(w,h),off::HexArea)!=field<uint16_t>(hex_at(x,h),off::HexArea);
    for(unsigned a=1;a<=6;++a) {wrong+=1000*((area_at(w,a)!=nullptr)!=(area_at(x,a)!=nullptr) || area_city(w,a)!=area_city(x,a));if(area_at(w,a) && area_at(x,a))wrong+=1000*(field<uint16_t>(area_at(w,a),off::AreaTiles)!=field<uint16_t>(area_at(x,a),off::AreaTiles));}
    for(unsigned b=1;b<=MaxBase;++b)wrong+=100000*(memcmp(base_slot(w,b)+0x2C,base_slot(x,b)+0x2C,0x90)!=0 || memcmp(building_slot(w,b),building_slot(x,b),0x20)!=0);
    for(unsigned n=1;n<=MaxPerson;++n)wrong+=1000000*(memcmp(person_slot(w,n),person_slot(x,n),0x100)!=0);
    return wrong;
}
// baseid-41: a city becomes a gate, its number stands again elsewhere and takes the gate's area back (소패 / 임성). At the gate's turn in a
// replay that number is out of use; the gate must be made all the same.
static const EditSet *void_making;static bool void_new;static unsigned void_gates,void_why;
static bool void_maker(const World &w,const Op &o) {
    void_why=base_create_check(w,o,void_new,HexCount,&void_making->ops);if(void_why)return false;
    static std::vector<uint8_t> gate;gate.assign(0xC0,0);base_create(w,o,gate.data(),void_new);++void_gates;return true;
}
static void test_gate_of_resettled_city() {
    AreaObjects keep;area_objects.clear();base_objects.clear();building_objects.clear();Fake f;World w;void_world(f,w);EditSet e;
    void_making=&e;void_new=true;void_gates=0;base_maker=&void_maker;
    const auto act=[&](const PlaceKindPlan &p){CHECK(!p.why);void_ops(w,e,p.ops);};
    act(plan_place_kind(w,e.ops,2,TerrainTown));act(plan_place_kind(w,e.ops,2,TerrainGate));CHECK(void_gates==1);
    act(plan_place_kind(w,e.ops,5,TerrainCity));CHECK(base_at(w,2));
    act(plan_place_kind(w,e.ops,3,TerrainTown));   // city 3 goes: 2 takes over, the gate's area with it
    CHECK(!base_at(w,3) && area_city(w,2)==2 && building_on(w,kVoidCentre[2])==62);
    EditSet back;CHECK(parse(serialize(e),back));void_making=&back;
    {AreaObjects more;Fake g;World x;void_world(g,x);const Counts s=apply_structure(x,back),m=apply_map(x,back,false);
     CHECK(!s.refused && !m.refused && void_gates==2 && !void_why && building_on(x,kVoidCentre[2])==62 && area_city(x,2)==2 && base_at(x,2) && field<uint8_t>(building_at(x,2),off::BuildingOwner)==2);}   // finish() gives the gate this owner (gate_owner)
    void_new=false;
    {AreaObjects more;Fake g;World x;void_world(g,x);   // a load
     for(unsigned b=1;b<=MaxBase;++b)memcpy(base_slot(x,b)+0x2C,base_slot(w,b)+0x2C,0x90);
     for(unsigned b=1;b<=101;++b)memcpy(building_slot(x,b),building_slot(w,b),0x20);
     for(unsigned a=1;a<=6;++a)field<uint8_t>(area_slot(x,a),off::AreaHomeBase)=field<uint8_t>(area_slot(w,a),off::AreaHomeBase);
     settle_homes(x,back.ops);const Counts m=apply_map(x,back,false);CHECK(!m.refused && void_gates==3 && !void_why);}
    // a home that never stands again is still refused
    field<uint8_t>(base_slot(w,2),BaseDead)=1;std::vector<Op> none;const Op *gate=nullptr;for(const Op &o:e.ops)if(o.kind==OpKind::BaseCreate)gate=&o;
    CHECK(gate && base_create_check(w,*gate,true,HexCount,&none)==BaseCreateNoHome && base_create_check(w,*gate,true)==BaseCreateNoHome);
    base_maker=nullptr;void_making=nullptr;
}
// baseid-114·115 (the demo of 2026-12-19: 임성 held the whole land of 소패 and 하비): a city that goes leaves each place to the nearest city of its owner, a city that
// is built takes the places next door that no other city is next door to, and where several are the player is asked. baseid-116: names.
static std::vector<unsigned> march_road;static unsigned march_shut;   // te1222-44: the road the army walks, and a cell it finds none to
static void link_areas(const World &w,std::initializer_list<std::pair<unsigned,unsigned>> pairs) {
    for(unsigned a=1;a<=6;++a) {for(unsigned k=0;k<8;++k)field<uint16_t>(area_slot(w,a),off::AreaAdjacent+2*k)=0;field<uint8_t>(area_slot(w,a),off::AreaAdjMask)=0xFF;}
    const auto put=[&](unsigned a,unsigned b){for(unsigned k=0;k<8;++k) {uint16_t &s=field<uint16_t>(area_slot(w,a),off::AreaAdjacent+2*k);if(!s) {s=static_cast<uint16_t>(b);return;}}};
    for(const auto &p:pairs) {put(p.first,p.second);put(p.second,p.first);}
}
static unsigned doubts(const World &w,const EditSet &e) {unsigned m=0;for(const HomeDoubt &d:home_doubts(w,e.ops))m|=1u<<d.area;return m;}
static void test_homes() {
    AreaObjects keep;area_objects.clear();base_objects.clear();building_objects.clear();Fake f;World w;void_world(f,w);EditSet e;
    link_areas(w,{{1,2},{2,3},{4,1},{4,2},{5,2},{5,3},{6,3}});
    {const std::vector<NearCity> n=near_cities(w,5);CHECK(n.size()==2 && n[0].steps==1 && n[1].steps==1 && nearest_city(n,2) && nearest_city(n,3) && !nearest_city(n,1));}
    {const std::vector<NearCity> n=near_cities(w,6);CHECK(n.size()==1 && n[0].city==3);}   // city 2 lies behind city 3
    {const std::vector<NearCity> n=near_cities(w,6,3);CHECK(n.size()==1 && n[0].city==2 && n[0].steps==2);}   // 3 is about to go: 2 stops the way to 1
    CHECK(!doubts(w,e));   // the original's own land is never asked about
    // the nearest of the same owner: city 1 is nearer to area 6 than city 2, and belongs to another force
    link_areas(w,{{1,2},{2,3},{4,1},{5,2},{6,1},{6,3}});
    {const PlaceKindPlan p=plan_place_kind(w,e.ops,3,TerrainTown);CHECK(!p.why);unsigned n=0;for(const Op &o:p.ops)if(o.kind==OpKind::AreaBase) {++n;CHECK(o.b==2 && !o.c);}CHECK(n==2);}
    link_areas(w,{{1,2},{2,3},{4,1},{4,2},{5,2},{5,3},{6,3}});
    void_ops(w,e,plan_place_kind(w,e.ops,3,TerrainTown).ops);CHECK(area_city(w,3)==2 && area_city(w,6)==2 && !doubts(w,e));   // one city next door, or the only one
    // the city stands again on area 6: area 3 has two cities next door now, it stays and is asked about
    void_ops(w,e,plan_place_kind(w,e.ops,6,TerrainCity).ops);CHECK(area_city(w,6)==3 && area_city(w,3)==2 && doubts(w,e)==1u<<3);
    {const std::vector<HomeDoubt> d=home_doubts(w,e.ops);CHECK(d.size()==1 && d[0].home==2 && d[0].near_by.size()==2);}
    {EditSet t=e;CHECK(t.put(area_home_op(3,2,true)) && !doubts(w,t) && home_chosen(t.ops,3));   // named by the player: his word stays, in the file too
     EditSet back;CHECK(parse(serialize(t),back) && home_chosen(back.ops,3) && !home_chosen(back.ops,6));}
    // without a line between 2 and 3 the new city is the only one next door: area 3 comes along by itself
    {EditSet t=e;while(!t.ops.empty())t.ops.pop_back();AreaObjects more;Fake g;World x;void_world(g,x);
     link_areas(x,{{1,2},{4,1},{4,2},{5,2},{5,3},{6,3}});
     void_ops(x,t,plan_place_kind(x,t.ops,3,TerrainTown).ops);CHECK(area_city(x,3)==2);
     {EditSet named=t;CHECK(named.put(area_home_op(3,2,true)));for(const Op &o:plan_place_kind(x,named.ops,6,TerrainCity).ops)CHECK(o.kind!=OpKind::AreaBase || o.a==6);}   // named by the player
     void_ops(x,t,plan_place_kind(x,t.ops,6,TerrainCity).ops);CHECK(area_city(x,3)==3 && area_city(x,5)==2 && !doubts(x,t));
     EditSet back;CHECK(parse(serialize(t),back));
     AreaObjects last;Fake h;World y;void_world(h,y);link_areas(y,{{1,2},{4,1},{4,2},{5,2},{5,3},{6,3}});
     const Counts c=apply_structure(y,back),m=apply_map(y,back,false);CHECK(!c.refused && !m.refused && area_city(y,3)==3 && area_city(y,6)==3);}
    // an older file: the whole land of two cities on one (areabase c = 0), a place far from its city
    {AreaObjects more;Fake g;World x;void_world(g,x);link_areas(x,{{1,2},{2,3},{4,1},{5,2},{6,3}});EditSet t;
     for(unsigned a:{4u,5u}) {const Op o{OpKind::AreaBase,a,3,0};CHECK(apply_map_op(x,o,true) && t.put(o));}
     CHECK(doubts(x,t)==(1u<<4|1u<<5));}
    // names
    const auto name=[&](unsigned a,const wchar_t *n){for(const Op &o:place_name_ops(a,n)) {CHECK(apply_place_name(w,o));}};
    CHECK(numbered_name(L"새관",3,{})==L"새관1" && numbered_name(L"새관",3,{L"새관1",L"새관2"})==L"새관3" && numbered_name(L"새마을",4,{L"새마을1"})==L"새마을2" && numbered_name(L"낙양",3,{},2)==L"낙양2" && numbered_name(L"양평관",3,{},2)==L"양평2");
    {std::vector<std::wstring> used;std::wstring last;for(unsigned i=0;i<60;++i) {last=numbered_name(L"새관",3,used);CHECK(last.size()==3 && std::find(used.begin(),used.end(),last)==used.end() && made_up_name(last));used.push_back(last);}CHECK(used[9]==L"관10" && last==L"관60");}
    CHECK(made_up_name(L"새관") && made_up_name(L"새마을") && made_up_name(L"새마을3") && made_up_name(L"마을12") && made_up_name(L"성10") && !made_up_name(L"낙성") && !made_up_name(L"동관") && !made_up_name(L"관도") && !made_up_name(L""));
    name(4,L"동관");name(5,L"새마을");name(6,L"새마을");name(3,L"진류");
    CHECK(name_clashes(w,{}).empty());   // nobody edited a name
    {EditSet t;for(unsigned a:{5u,6u})for(const Op &o:place_name_ops(a,L"새마을"))t.put(o);
     for(const Op &o:e.ops)if(o.kind==OpKind::BaseStand)CHECK(o.b==6);
     const std::vector<NameClash> c=name_clashes(w,t.ops);const std::wstring six=shown_name(w,6);CHECK(six!=L"새마을" && c.empty());   // area 6 carries a city: its name counts
     name(3,L"새마을");for(const Op &o:place_name_ops(3,L"새마을"))t.put(o);
     CHECK(name_clashes(w,t.ops).size()==2);const std::vector<NewName> n=clash_names(w,t.ops);CHECK(n.size()==2 && n[0].name==L"새마을1" && n[1].name==L"새마을2" && n[0].area==3 && n[1].area==5);}
    {name(3,L"익양");name(5,L"익양");EditSet t;CHECK(name_clashes(w,t.ops).empty());for(const Op &o:place_name_ops(5,L"익양"))t.put(o);   // the original's own place keeps its name
     const std::vector<NewName> n=clash_names(w,t.ops);CHECK(n.size()==1 && n[0].area==5 && n[0].name==L"익양2");}
}
// baseid-42: the town 5 becomes a city while every original number is in use: 127, the next one 126; owner, officers, areas, values, 되돌리기's replay.
// baseid-61: a new gate stands in the neighbour lists of the cities and gates around it, and they in its own (the original's attack targets come from there).
static void test_gate_links() {
    AreaObjects keep;area_objects.clear();base_objects.clear();building_objects.clear();Fake f;World w;void_world(f,w);
    for(auto &g:people_gates)g.clear();
    extra_base=&people_gate;
    const auto gate=[&](unsigned n,unsigned area,unsigned cell) {people_gates[n-62].assign(GateBytes,0);uint8_t *b=building_slot(w,n);field<uint8_t>(b,off::BuildingType)=2;field<uint16_t>(b,off::BuildingCell)=static_cast<uint16_t>(cell);
        field<uint16_t>(area_slot(w,area),off::AreaCenter)=static_cast<uint16_t>(cell);field<uint16_t>(hex_at(w,cell),off::HexFacility)=static_cast<uint16_t>(n);};
    const auto touch=[&](unsigned a,std::initializer_list<unsigned> to){for(unsigned k=0;k<8;++k)field<uint16_t>(area_slot(w,a),off::AreaAdjacent+2*k)=0;unsigned i=0;for(unsigned x:to)field<uint16_t>(area_slot(w,a),off::AreaAdjacent+2*i++)=static_cast<uint16_t>(x);};
    // area 5 (of city 2) holds gate 62: it touches area 3 (city 3) and area 4 (city 1, gate 52)
    gate(62,5,220*100+75);touch(5,{2,3,4});touch(2,{1,3,5});
    const std::vector<Op> one={base_create_op(62,0,220*100+75,0,5)};
    CHECK(!has_voids(one) && links_bases(one) && !links_bases({}));
    {const std::vector<BaseLinks> l=compute_base_links(w,one);
     CHECK(l[62].to[0]==2 && l[62].has(3) && l[62].has(1) && l[62].has(52) && !l[62].to[4]);
     CHECK(l[2].has(62) && l[3].has(62) && l[1].has(62) && l[52].has(62) && l[2].to[0]==1 && l[2].to[1]==3);}   // the original neighbours keep their places
    // a dead end inside its own city's land: one area further
    touch(5,{2});
    {const std::vector<BaseLinks> l=compute_base_links(w,one);CHECK(l[62].to[0]==2 && l[62].has(1) && l[62].has(3) && !l[62].has(52) && l[1].has(62));}
    touch(2,{5});
    {const std::vector<BaseLinks> l=compute_base_links(w,one);CHECK(l[62].to[0]==2 && !l[62].to[1] && l[2].has(62) && !l[1].has(62));}
    // siegepath1224-9: a pair made by hand with a new gate and undone: the gate's own bytes still hold it (nothing puts them back), the lists do not take it over
    {uint8_t *g=base_at(w,62)+BaseAdjacent,held[BaseLinkMax];memcpy(held,g,BaseLinkMax);std::vector<Op> tied=one;tied.push_back(base_link_op(1,62,true));
     const std::vector<BaseLinks> plain=compute_base_links(w,one),on=compute_base_links(w,tied);CHECK(!plain[62].has(1) && on[62].has(1) && on[1].has(62));
     memcpy(g,on[62].to,BaseLinkMax);const std::vector<BaseLinks> off=compute_base_links(w,one);bool same=true;for(unsigned b=1;b<=LastCity;++b)same=same && !memcmp(off[b].to,plain[b].to,BaseLinkMax);CHECK(same);memcpy(g,held,BaseLinkMax);}
    // two new gates side by side know each other (동관, 함곡관)
    gate(63,6,220*100+190);touch(5,{6});touch(6,{5});
    {const std::vector<BaseLinks> l=compute_base_links(w,{one[0],base_create_op(63,0,220*100+190,0,6)});CHECK(l[62].has(63) && l[63].has(62) && l[62].has(3) && l[63].has(2));}
    // a dead-end gate takes gate 63 one area further; 63, whose own area does not see 62, knows it all the same (2026-12-19)
    touch(5,{2});touch(2,{5,6});touch(6,{2});
    {const std::vector<BaseLinks> l=compute_base_links(w,{one[0],base_create_op(63,0,220*100+190,0,6)});CHECK(l[62].has(63) && l[63].has(62) && l[63].to[0]==3 && l[63].has(2));}
    touch(5,{6});touch(2,{5});touch(6,{5});
    {   // te1222-37 the way of an attack: 1, 2, 3 are cities, 4 a gate, 5 and 6 towns
        using V=std::vector<uint16_t>;const auto way=[&](unsigned a,unsigned b,bool over=false){return march_way(w,march_tree(w,a,over),b);};
        uint8_t lines[7][0x11];for(unsigned a=1;a<=6;++a)memcpy(lines[a],area_slot(w,a)+off::AreaAdjacent,0x11);
        const uint8_t kinds[7]={0,16,16,16,17,15,15};uint8_t was[7];for(unsigned a=1;a<=6;++a) {uint8_t &t=field<uint8_t>(hex_at(w,field<uint16_t>(area_slot(w,a),off::AreaCenter)),off::HexTerrain);was[a]=t;t=kinds[a];}
        CHECK(area_castle(w,1)==1 && area_castle(w,2)==2 && area_castle(w,3)==3 && area_kind_now(w,4)==TerrainGate);
        link_areas(w,{{1,2},{2,3},{1,5},{5,6},{6,3}});   // over city 2 it is shorter: the way goes round it
        CHECK(way(1,3).areas==V({1,5,6,3}) && !way(1,3).city && !way(1,3).gates && way(3,1).areas==V({3,6,5,1}) && way(1,2).areas==V({1,2}));   // whoever owns them (city 1: force 1, 2 and 3: force 2)
        link_areas(w,{{1,2},{2,3}});
        CHECK(way(1,3).areas.empty() && way(1,3,true).areas==V({1,2,3}) && way(1,3,true).city==2);
        link_areas(w,{{1,4},{4,3},{1,5},{5,3},{5,6},{6,3}});
        CHECK(way(1,3).areas==V({1,5,3}));   // as long as the one through the gate
        const auto ways=[&](unsigned a,unsigned b){std::vector<V> r;for(const MarchWay &x:march_ways(w,a,b))r.push_back(x.areas);return r;};
        // te1222-41 every way of the pair: the shortest (without the gate first), then those one area longer
        CHECK(ways(1,3)==std::vector<V>({{1,5,3},{1,4,3},{1,5,6,3}}) && march_ways(w,1,3)[1].gates==1 && ways(3,1)==std::vector<V>({{3,5,1},{3,4,1}}));   // back: 5 lies next to 3, so 3-6-5-1 is 3-5-1
        link_areas(w,{{1,5},{5,6},{6,3},{1,6}});CHECK(ways(1,3)==std::vector<V>({{1,6,3}}));   // 6 lies next to 1: round over 5 is no way of its own
        link_areas(w,{{1,2},{2,3},{1,5},{5,6},{6,3}});CHECK(ways(1,3)==std::vector<V>({{1,5,6,3}}) && ways(1,2)==std::vector<V>({{1,2}}));   // never over city 2
        link_areas(w,{{1,2},{2,3},{1,4},{4,5},{5,6},{6,3}});CHECK(ways(1,3).empty());   // two areas more than over the city: the original gives up first
        link_areas(w,{{1,4},{4,5},{5,6},{6,3}});CHECK(ways(1,3)==std::vector<V>({{1,4,5,6,3}}));
        for(unsigned a:{4u,5u,6u})field<uint8_t>(hex_at(w,field<uint16_t>(area_slot(w,a),off::AreaCenter)),off::HexTerrain)=TerrainPort;
        CHECK(ways(1,3).empty());for(unsigned a:{4u,5u,6u})field<uint8_t>(hex_at(w,field<uint16_t>(area_slot(w,a),off::AreaCenter)),off::HexTerrain)=kinds[a];   // three ports
        CHECK(ways(0,3).empty() && ways(1,1).empty());
        link_areas(w,{{1,4},{4,3},{1,5},{5,6},{6,3}});CHECK(way(1,3).areas==V({1,4,3}) && way(1,3).gates==1);
        {   // te1222-50 the places a sortie can take: three areas at most, no castle, no gate, over both; the mod's detachments: next door to the goal
            const auto places=[&](const std::vector<TakePlace> &v) {V r;for(const TakePlace &t:v)r.push_back(static_cast<uint16_t>(t.area));return r;};
            link_areas(w,{{1,4},{4,5},{5,6},{6,3}});CHECK(places(sortie_places(w,1))==V({5,6}) && sortie_places(w,1)[0].steps==2 && sortie_places(w,1)[1].steps==3);
            CHECK(places(detachment_places(w,1,3))==V({6}) && detachment_places(w,1,1).size()==0 && places(sortie_places(w,3))==V({6,5}));
            link_areas(w,{{1,2},{2,4},{4,5},{5,6}});CHECK(places(sortie_places(w,1))==V({5}) && detachment_places(w,1,3).empty());
        }
        link_areas(w,{{1,5},{5,3}});CHECK(way(1,3).areas==V({1,5,3}));
        for(unsigned k=0;k<8;++k)if(field<uint16_t>(area_slot(w,3),off::AreaAdjacent+2*k)==5)field<uint16_t>(area_slot(w,3),off::AreaAdjacent+2*k)=0;   // the line is cut
        CHECK(way(1,3).areas.empty() && way(1,3,true).areas.empty() && way(0,3).areas.empty() && ways(1,3).empty());
        {   // te1222-39 the bases beside the road of an attack: force 1 from city 1 to city 3 of force 2
            link_areas(w,{{1,5},{5,6},{6,3},{5,4},{4,3},{1,2},{2,3}});
            uint8_t held[7];const uint8_t now[7]={0,1,2,2,2,0,2};
            for(unsigned a=1;a<=6;++a) {uint8_t &o=field<uint8_t>(hex_at(w,field<uint16_t>(area_slot(w,a),off::AreaCenter)),off::HexOwner);held[a]=o;o=now[a];}
            uint8_t *&data=field<uint8_t *>(w.root,off::WorldData);uint8_t *const kept=data;uint8_t mine[0x400]={};data=mine;
            const auto player=[&](unsigned who){field<uint8_t>(mine,off::WorldPlayerForce)=static_cast<uint8_t>(who);};player(2);
            uint8_t *g=f.make(off::TroopsTable,7,0x80),*small=f.make(off::ArmyTable,30),*big=f.make(off::ArmyTable,31),*other=f.make(off::ArmyTable,32);
            for(uint8_t *a:{small,big,other}) {field<uint16_t>(a,ArmyTroops)=a==other?8:7;field<uint16_t>(a,ArmyMen)=a==small?2000:9000;field<uint16_t>(a,off::ArmyCell)=field<uint16_t>(area_slot(w,1),off::AreaCenter);a[0x1F]=1;}
            f.make(off::TroopsTable,8,0x80);
            field<uint16_t>(small,ArmyLeader)=11;field<uint16_t>(big,ArmyLeader)=10;
            MarchAsk ask={[](uint8_t *a){return static_cast<unsigned>(a[0x1F]);},[](unsigned a,unsigned b){return a!=b;},
                [](uint8_t *a){return field<uint8_t>(a,off::AreaInitBase)<=3 && a[0xF0]==1;},[](const World &,uint8_t *){return 0u;},
                [](uint8_t *,unsigned to,std::vector<unsigned> &cells){cells=march_road;return !march_road.empty() && to!=march_shut;}};
            for(unsigned a:{1u,2u,3u})area_slot(w,a)[0xF0]=1;   // castles
            const auto centre=[&](unsigned a){return field<uint16_t>(area_slot(w,a),off::AreaCenter);};
            uint16_t *road=reinterpret_cast<uint16_t *>(g+TroopsRoad);
            MarchState state;unsigned group=0,shortest=0,next=0;march_road.clear();march_shut=0;
            const auto run=[&](unsigned kind,unsigned goal,unsigned first=48400u){for(unsigned i=0;i<10;++i)road[i]=48400;road[0]=static_cast<uint16_t>(first);field<uint16_t>(g,TroopsKind)=static_cast<uint16_t>(kind);field<uint16_t>(g,TroopsGoal)=static_cast<uint16_t>(goal);return march_relays(w,g,ask,state,group,shortest,next);};
            CHECK(run(8,3,40000)==3 && group==7 && shortest==3 && road[0]==40000 && road[1]==centre(5) && road[2]==centre(4) && road[3]==centre(6) && road[4]==48400);   // the original's own stays first; no castle
            CHECK(run(8,3)==0 && road[0]==48400);   // once for a goal
            state=MarchState{};CHECK(run(3,3)==0 && run(12,3)==0 && run(10,1)==0 && run(10,0)==0);   // not such an attack, an own castle, no goal
            player(1);CHECK(run(9,3)==0 && road[0]==48400);player(0);CHECK(run(9,3)==3);   // the player's corps never; a demo has no player
            state=MarchState{};player(2);data=nullptr;CHECK(run(9,3)==0);data=mine;
            for(uint8_t v:{uint8_t(46),uint8_t(50),uint8_t(0),uint8_t(52)}) {small[0x1F]=big[0x1F]=v;CHECK(run(9,3)==0);}   // the tribes
            small[0x1F]=big[0x1F]=1;for(uint8_t *a:{small,big})field<uint16_t>(a,ArmyLeader)=4033;CHECK(run(9,3)==0);   // a band
            for(uint8_t *a:{small,big}) {field<uint16_t>(a,ArmyLeader)=10;field<uint16_t>(a,ArmyMen)=999;}
            CHECK(run(9,3)==0);field<uint16_t>(big,ArmyMen)=1000;CHECK(run(22,3)==3);
            state=MarchState{};field<uint8_t>(hex_at(w,centre(5)),off::HexOwner)=1;CHECK(run(8,3)==2 && road[0]==centre(4) && road[1]==centre(6));   // an own one is walked, not listed
            state=MarchState{};link_areas(w,{{1,2},{2,3}});CHECK(run(8,3)==0 && shortest==255);   // only over a castle
            {   // te1222-44 the next hostile area on the leading army's own road goes to the head, every time, as the combat module does it
                link_areas(w,{{1,5},{5,6},{6,3}});field<uint8_t>(hex_at(w,centre(5)),off::HexOwner)=2;state=MarchState{};
                march_road={centre(1),centre(5),centre(6),centre(3)};
                CHECK(run(8,3,centre(6))==1 && next==march_relay::NoHex && road[0]==centre(6) && road[1]==centre(5));   // listed already: stays where it is
                CHECK(run(8,3,40000)==0 && next==centre(5) && road[0]==centre(5) && road[1]==40000 && road[2]==48400);   // not once for a goal
                march_shut=centre(5);CHECK(run(8,3)==0 && next==centre(6) && road[0]==centre(6));march_shut=0;   // no road to it: the one after
                field<uint8_t>(hex_at(w,centre(5)),off::HexOwner)=field<uint8_t>(hex_at(w,centre(6)),off::HexOwner)=1;CHECK(run(8,3)==0 && next==march_relay::NoHex && road[0]==48400);   // all its own: the castle is never listed
                field<uint8_t>(hex_at(w,centre(6)),off::HexOwner)=2;player(1);CHECK(run(8,3)==0 && road[0]==48400);player(2);march_road.clear();
            }
            {   // siegepath1224-7/8: the next group of the same castle takes another road; one that is on its way keeps its own
                link_areas(w,{{1,5},{5,3},{1,6},{6,3}});state=MarchState{};march_road.clear();
                for(unsigned a:{5u,6u})field<uint8_t>(hex_at(w,centre(a)),off::HexOwner)=2;
                const auto group_of=[&](unsigned leader){field<uint16_t>(big,ArmyLeader)=static_cast<uint16_t>(leader);field<uint16_t>(small,ArmyLeader)=static_cast<uint16_t>(leader+1);};
                march_road={centre(1),centre(5),centre(3)};
                group_of(20);run(8,3,centre(5));CHECK(state.given.pick && !state.given.changed && road[0]==centre(5));   // the first: what the original drew
                run(8,3,centre(5));CHECK(!state.given.ways);   // the same group again: nothing
                group_of(30);run(8,3,centre(5));CHECK(state.given.changed && !state.given.common && road[0]==centre(6) && road[1]==centre(5));   // the number of the group used again, the same goal: the other road, what lies beside it after
                field<uint16_t>(big,off::ArmyCell)=field<uint16_t>(small,off::ArmyCell)=static_cast<uint16_t>(centre(3));
                CHECK(hex_distance(centre(1),centre(3))>march_relay::HomeHexes);
                {ask.origin=[](const World &,uint8_t *){return 1u;};march_road={centre(6),centre(3)};group_of(40);run(8,3,centre(6));CHECK(!state.given.changed && road[0]==centre(6));}   // far from home (a save loaded): left as it is
                field<uint16_t>(big,off::ArmyCell)=field<uint16_t>(small,off::ArmyCell)=static_cast<uint16_t>(centre(1));march_road.clear();ask.origin=[](const World &,uint8_t *){return 0u;};
            }
            for(unsigned a:{1u,2u,3u})area_slot(w,a)[0xF0]=0;
            data=kept;for(unsigned i:{30u,31u,32u})*reinterpret_cast<uint8_t **>(w.root+off::ArmyTable+i*8)=nullptr;
            for(unsigned a=1;a<=6;++a)field<uint8_t>(hex_at(w,field<uint16_t>(area_slot(w,a),off::AreaCenter)),off::HexOwner)=held[a];
        }
        for(unsigned a=1;a<=6;++a)field<uint8_t>(hex_at(w,field<uint16_t>(area_slot(w,a),off::AreaCenter)),off::HexTerrain)=was[a];
        for(unsigned a=1;a<=6;++a)memcpy(area_slot(w,a)+off::AreaAdjacent,lines[a],0x11);
    }
    {   // siegepath1224-7 the roads round 양평 as the original map has them (areas 1..13, 27, 53..55 by their own numbers): 북평 7 -> 양평 1
        struct Map {
            std::map<unsigned,std::vector<unsigned>> l={{1,{4,5,3}},{2,{8,4,3,53}},{3,{1,4,2}},{4,{6,5,1,3,2}},{5,{6,4,1}},{6,{5,9,4}},{7,{9,13,11}},{8,{2,13,11,27}},{9,{13,7,6}},{11,{7,13,8}},{13,{9,7,8,11}},{27,{8}},{53,{2}}};
            std::set<unsigned> own={7,8,9,11,13};unsigned wall=0,foe=0;
            unsigned next(unsigned a,unsigned i) const {const auto x=l.find(a);return x!=l.end() && i<x->second.size()?x->second[i]:0u;}
            bool castle(unsigned a) const {return a==1 || a==7;}bool gate(unsigned a) const {return a==wall;}bool port(unsigned a) const {return a==2 || a==8 || a==27 || a==53;}
            bool open(unsigned) const {return true;}bool mine(unsigned a) const {return own.count(a)!=0;}bool take(unsigned a) const {return !mine(a);}bool threat(unsigned a) const {return a==foe;}
            unsigned centre(unsigned a) const {return a*10;}unsigned area(unsigned c) const {return c/10;}unsigned span(unsigned,unsigned) const {return 1;}
        } g;
        using namespace march_relay;const auto any=[](unsigned){return true;};
        const std::vector<Road> all=roads(g,7,1,any);CHECK(all.size()==9 && all[0].areas.size()==5);
        for(const Road &r:all) {unsigned ports=0;for(unsigned short a:r.areas)ports+=g.port(a);CHECK(ports<3 && r.areas.front()==7 && r.areas.back()==1 && r.areas.size()<=6);}
        Book book;unsigned short list[Slots];const auto fill_list=[&](std::initializer_list<unsigned> a){std::fill(list,list+Slots,static_cast<unsigned short>(NoHex));unsigned n=0;for(unsigned x:a)list[n++]=static_cast<unsigned short>(g.centre(x));};
        const auto walk=[]{return std::vector<unsigned short>{13,8,2,4};};unsigned shut=0;const auto reach=[&](unsigned c){return c!=shut;};int root=0;
        const auto send=[&](bool home=true){return share(g,book.at(&root,10,7,1,1),list,home,reach,walk);};
        fill_list({13,8,4,1});Given v=send();CHECK(!v.changed && v.pick && list[0]==130 && list[1]==80);
        CHECK(book.pairs.size()==1 && book.pairs[0].roads.back()==(std::vector<unsigned short>{13,8,2,4}));   // the whole road, 답씨항 too, which the original leaves out
        std::set<unsigned> land;for(unsigned k2=0;k2<6;++k2) {   // by land over 창려 (6) and by sea over 답씨항 (2) in turn
            fill_list({13,8,4,1});v=send();const bool over_land=list[0]==60;CHECK(v.changed && over_land==(k2%2==0) && (over_land || list[0]==20));if(over_land)land.insert(list[1]);
        }
        CHECK(land==(std::set<unsigned>{40,50}) && book.pairs[0].roads.size()==Kept);   // 평곽 and 요양 both
        fill_list({13,8,4,1});v=send(false);CHECK(!v.changed && list[0]==130);   // on its way already
        book=Book{};fill_list({13,8,4,1});send();shut=60;fill_list({13,8,4,1});v=send();CHECK(v.changed && list[0]!=60);shut=0;   // walled off: the next best
        {   // everything walled off: each first base is looked for once, whatever the number of roads
            book=Book{};fill_list({13,8,4,1});send();std::map<unsigned,unsigned> looked;fill_list({13,8,4,1});
            const Given none=share(g,book.at(&root,10,7,1,1),list,true,[&](unsigned c){++looked[c];return false;},walk);
            CHECK(!none.changed && none.ways==9 && !looked.empty() && looked.size()<none.ways);for(const auto &x:looked)CHECK(x.second==1);
        }
        book=Book{};fill_list({13,8,4,1});send();g.wall=6;fill_list({13,8,4,1});v=send();CHECK(list[0]!=60);g.wall=0;   // a gate of others
        g.foe=9;for(const unsigned a:{6u,13u})CHECK(g.next(a,0)!=0);fill_list({13,8,4,1});book=Book{};send();fill_list({13,8,4,1});v=send();CHECK(list[0]!=60);g.foe=0;   // beside the castle of a third force
        book=Book{};fill_list({});v=send();CHECK(!v.changed && book.pairs[0].roads.back().size()==4);   // no list at all: its walking road is written down
        CHECK(book.at(&root,20,7,1,1).roads.size()==1 && book.at(&root,20,7,1,2).roads.empty());   // another owner of the castle
        book.at(&root,20,7,1,2).roads.push_back({5});CHECK(book.at(&root,9,7,1,2).roads.empty() && book.at(&root,9,8,1,2).roads.empty());   // a day gone back: a save was loaded
        Seen seen;const unsigned short a1[2]={11,12},a2[2]={12,13},a3[2]={20,21};
        CHECK(seen.fresh(&root,10,3,a1,2) && !seen.fresh(&root,20,3,a1,2) && !seen.fresh(&root,30,3,a2,2) && seen.fresh(&root,40,3,a3,2) && seen.fresh(&root,40,4,a3,2) && seen.fresh(&root,70,4,a3,2) && seen.fresh(&root,60,4,a3,2));
        fill_list({13,7,4,1});CHECK(aim(g,list,1)==40);fill_list({13,1});CHECK(aim(g,list,1)==NoHex);
        // 북해 -> 양평: over 황 and two ports, which the original does not find (it starts from 임치 alone)
        g.l[52]={55,56};g.l[55]={53,52};g.l[53]={2,55,54};g.l[54]={53,56,27};g.l[56]={52,54};g.l[27]={8,54};
        const std::vector<Road> sea=roads(g,52,1,any);CHECK(!sea.empty() && std::any_of(sea.begin(),sea.end(),[](const Road &r){return r.areas==std::vector<unsigned short>{52,55,53,2,4,1};}));
    }
    {   // te1222-32: how many areas away, by the lines both sides know; and the list as it stands in the object
        touch(5,{2,6});for(unsigned a:{2u,5u,6u})field<uint8_t>(area_slot(w,a),off::AreaAdjMask)=0xFF;
        const std::vector<uint16_t> way=area_steps(w,2);CHECK(way[2]==1 && way[5]==2 && way[6]==3 && !way[3] && area_steps(w,0)[2]==0);
        field<uint16_t>(area_slot(w,6),off::AreaAdjacent)=0;CHECK(!area_steps(w,2)[6]);field<uint16_t>(area_slot(w,6),off::AreaAdjacent)=5;
        CHECK(base_links_now(w,2).to[0]==base_slot(w,2)[BaseAdjacent]);touch(5,{6});}
    // a full list of a city keeps its cities; a gate that does not stand is in no list
    for(unsigned i=0;i<BaseLinkMax;++i)base_slot(w,3)[BaseAdjacent+i]=static_cast<uint8_t>(20+i);
    {const std::vector<BaseLinks> l=compute_base_links(w,one);CHECK(!l[3].has(62) && l[3].has(29) && l[62].has(3));}
    people_gates[0].clear();
    {const std::vector<BaseLinks> l=compute_base_links(w,one);CHECK(!l[2].has(62) && !l[62].to[0]);}
    extra_base=nullptr;for(auto &g:people_gates)g.clear();
}
static std::vector<uint8_t> new_cities[128];
static uint8_t *test_new_city(unsigned b) {return b<128 && !new_cities[b].empty()?new_cities[b].data():nullptr;}
static void found_city(const World &w,unsigned n,unsigned home) {new_cities[n].assign(CityBytes,0);new_city_common(new_cities[n].data(),n,base_slot(w,home));}
static void test_new_cities() {
    AreaObjects keep;area_objects.clear();base_objects.clear();building_objects.clear();Fake f;World w;void_world(f,w);EditSet e;
    for(unsigned b=102;b<=LastCity;++b) {f.make(off::BuildingTable,b,0x100);field<uint16_t>(building_slot(w,b),off::BuildingCell)=0xFFFF;building_objects.push_back(building_slot(w,b));}
    CHECK(!city_number(127) && !land_base(127) && next_base(MaxBase)==LastCity+1 && free_city(w,e.ops)==127);
    extra_city=&test_new_city;
    field<uint32_t>(base_slot(w,3),CityCapGold)=777;base_slot(w,3)[0xCE]=9;
    const auto act=[&](unsigned area){const PlaceKindPlan p=plan_place_kind(w,e.ops,area,TerrainCity);CHECK(!p.why);found_city(w,p.city,p.heir);field<uint8_t>(test_new_city(p.city),BaseDead)=1;CHECK(!base_at(w,p.city) && base_slot(w,p.city));void_ops(w,e,p.ops);return p.city;};
    CHECK(act(6)==127 && base_at(w,127) && city_number(127) && next_base(MaxBase)==127 && next_city(51)==127 && area_city(w,6)==127 && building_on(w,kVoidCentre[6])==127);
    uint8_t *c=base_at(w,127);
    CHECK(field<uint32_t>(c,CityCapGold)==777 && c[0xCE]==9 && field<uint16_t>(c,BaseNumber)==127 && base_force(w,127)==2 && field<uint8_t>(building_at(w,127),off::BuildingOwner)==2 && cities_of(w,2)==3);
    CHECK(base_field_on(127,BaseFieldSize) && base_field_on(127,BaseFieldGateCap) && apply_structure_op(w,{OpKind::BaseFieldSet,127,BaseFieldSize,3}) && read_base_field(w,127,BaseFieldSize)==3);
    // gates stop where the cities begin, and a city never takes a gate's number
    CHECK(free_city(w,e.ops)==126 && free_new_gate(e.ops)==62);
    {std::vector<Op> t;for(unsigned n=62;n<=100;++n)t.push_back(base_create_op(n,0,100,0,344));t.push_back(Op{OpKind::BaseFound,101,1,5});CHECK(!free_new_gate(t));t.pop_back();CHECK(free_new_gate(t)==101);}
    {std::vector<Op> t={base_create_op(64,0,100,0,344),Op{OpKind::BaseFieldSet,127,BaseFieldSize,2},Op{OpKind::PersonMove,5,1,127}};t.push_back(Op{OpKind::BaseFound,127,1,5});CHECK(compact_gates(t)==1 && new_base(t[0])==62 && t[1].a==127 && t[2].c==127);}
    // an officer moves in, the city changes hands with him going home; the neighbour lists know the number
    void_ops(w,e,{{OpKind::PersonMove,21,2,127}});CHECK(field<uint16_t>(person_num(w,21),off::PersonHome)==127 && field<uint16_t>(person_num(w,21),off::PersonLocation)==127);
    CHECK(has_voids(e.ops));{const std::vector<BaseLinks> l=compute_base_links(w,e.ops);CHECK(l[127].has(3) && l[3].has(127));}
    CHECK(e.put({OpKind::BaseFieldSet,127,BaseFieldSize,3}));void_ops(w,e,{{OpKind::BaseOwner,127,1,0}});CHECK(base_force(w,127)==1 && field<uint16_t>(person_num(w,21),off::PersonHome)!=127);
    void_ops(w,e,{{OpKind::PersonMove,14,1,127}});
    // the file; a new game: the number is in use from the start, the building comes with the map
    EditSet back;unsigned skipped=9;CHECK(parse(serialize(e),back,&skipped) && !skipped && back.ops.size()==e.ops.size());
    const std::vector<uint8_t> session=new_cities[127];
    {   AreaObjects more;Fake g;World x;void_world(g,x);for(unsigned b=102;b<=LastCity;++b) {g.make(off::BuildingTable,b,0x100);field<uint16_t>(building_slot(x,b),off::BuildingCell)=0xFFFF;building_objects.push_back(building_slot(x,b));}
        field<uint32_t>(base_slot(x,3),CityCapGold)=777;base_slot(x,3)[0xCE]=9;found_city(x,127,3);
        const Counts s=apply_structure(x,back),m=apply_map(x,back,false);CHECK(!s.refused && !m.refused);CHECK(!same_world(w,x) && new_cities[127]==session && !memcmp(building_slot(x,127),building_slot(w,127),0x20));}
    new_cities[127]=session;
    // the city's state words come back over a fresh object
    {std::vector<Op> words;new_cities[127][0xD2]=7;base_state_ops(127,test_new_city(127),words,true);for(const Op &o:words)CHECK(op_valid(o));std::vector<uint8_t> kept=new_cities[127];found_city(w,127,3);CHECK(base_state_apply(words,127,test_new_city(127),true)==words.size() && new_cities[127]==kept);}
    // and it can go again: a town, its number the next one free
    const PlaceKindPlan p=plan_place_kind(w,e.ops,6,TerrainTown);CHECK(!p.why && p.gone==127 && p.heir==1);void_ops(w,e,p.ops);
    CHECK(!base_at(w,127) && !building_at(w,127) && area_city(w,6)==1 && field<uint16_t>(person_num(w,14),off::PersonHome)==1 && free_city(w,e.ops)==127);
    extra_city=nullptr;for(auto &x:new_cities)x.clear();
}
// baseid-44 성 추가: a new place with a city on it, then 지우기 of it; a new game makes the same map of the list each time
static void test_city_added() {
    AreaObjects keep;area_objects.clear();base_objects.clear();building_objects.clear();Fake f;World w;
    const auto world=[](Fake &g,World &x){
        void_world(g,x);for(unsigned b=102;b<=LastCity;++b) {g.make(off::BuildingTable,b,0x100);field<uint16_t>(building_slot(x,b),off::BuildingCell)=0xFFFF;building_objects.push_back(building_slot(x,b));}};
    world(f,w);extra_city=&test_new_city;EditSet e;
    const auto replay=[&](unsigned city){
        EditSet back;unsigned skipped=9;CHECK(parse(serialize(e),back,&skipped) && !skipped && back.ops.size()==e.ops.size());
        const std::vector<uint8_t> session=new_cities[127];const bool stands=area_at(w,344)!=nullptr;CHECK(stands==(city!=0));   // before the object lists are the other world's
        AreaObjects more;area_objects.clear();base_objects.clear();building_objects.clear();Fake g;World x;world(g,x);
        for(const Op &o:back.ops)if(o.kind==OpKind::AreaCreate)CHECK(area_prepare(x,o,true)==AreaCreateOk);
        found_city(x,127,3);const Counts s=apply_structure(x,back),m=apply_map(x,back,false);
        CHECK(!s.refused);CHECK(!m.refused);CHECK(!same_world(w,x));CHECK(stands==(area_at(x,344)!=nullptr));
        if(city) {CHECK(area_city(x,344)==127 && building_on(x,220*40+170)==127 && base_at(x,127) && !memcmp(building_slot(x,127),building_slot(w,127),0x20));}
        else CHECK(!base_at(x,127) && !building_at(x,127));
        new_cities[127]=session;
    };
    const unsigned cell=220*40+170;const PlaceAddPlan t=plan_place_add(w,e.ops,cell,TerrainTown,2,3);CHECK(!t.why && t.area==344 && t.home==3);
    for(const Op &o:t.ops)if(o.kind==OpKind::AreaCreate)CHECK(area_create(w,o,true)==AreaCreateOk && e.put(o));else void_ops(w,e,{o});
    const PlaceKindPlan p=plan_place_kind(w,e.ops,344,TerrainCity);CHECK(!p.why && p.city==127 && p.heir==3 && !p.gone);
    found_city(w,127,3);field<uint8_t>(test_new_city(127),BaseDead)=1;void_ops(w,e,p.ops);
    CHECK(base_at(w,127) && area_city(w,344)==127 && building_on(w,cell)==127 && base_force(w,127)==2 && area_kind_now(w,344)==TerrainCity && cities_of(w,2)==3);
    for(unsigned k=0;k<6;++k)CHECK(field<uint8_t>(hex_at(w,hex_step(cell,k)),off::HexTerrain)==TerrainCity && field<uint16_t>(hex_at(w,hex_step(cell,k)),off::HexArea)==344);
    replay(127);
    void_ops(w,e,{{OpKind::PersonMove,21,2,127}});
    const PlaceKindPlan q=plan_area_void(w,e.ops,344);CHECK(!q.why && q.gone==127 && q.heir==3 && q.into==3);void_ops(w,e,q.ops);
    CHECK(!base_at(w,127) && !area_at(w,344) && field<uint16_t>(person_num(w,21),off::PersonHome)==3 && field<uint16_t>(hex_at(w,cell),off::HexArea)==3);
    replay(0);
    extra_city=nullptr;for(auto &x:new_cities)x.clear();
}
// baseid-46: a tribe's city goes with the tribe (its officers die), before the first new force; a new game makes the same map of the list.
static void tribe_world(Fake &f,World &w) {
    void_world(f,w);const unsigned c=kVoidCentre[6];uint8_t *bd=building_slot(w,47);   // the town 6 is the tribe's
    field<uint8_t>(bd,off::BuildingType)=1;field<uint16_t>(bd,off::BuildingCell)=static_cast<uint16_t>(c);field<uint8_t>(area_slot(w,6),off::AreaInitBase)=47;field<uint8_t>(area_slot(w,6),off::AreaHomeBase)=47;
    for(unsigned k=0;k<7;++k) {uint8_t *x=hex_at(w,k<6?hex_step(c,k):c);field<uint8_t>(x,off::HexTerrain)=16;field<uint16_t>(x,off::HexFacility)=47;}
    tribe(f);
}
// map1224-16·18: the rules of one tribe, the shown years, the tribe set down on other land
static void test_tribe_rules() {
    CHECK(op_valid({OpKind::TribeDef,46,TribeTroops,30000}) && op_valid({OpKind::TribeDef,50,TribeRate,0}) && !op_valid({OpKind::TribeDef,45,TribeTroops,30000}) && !op_valid({OpKind::TribeDef,51,TribeTroops,30000}));
    CHECK(!op_valid({OpKind::TribeDef,46,TribeTroops,999}) && !op_valid({OpKind::TribeDef,46,TribeRate,101}) && !op_valid({OpKind::TribeDef,46,TribeFields,1}) && !op_valid({OpKind::TribeDef,46,TribeReach,31}));
    CHECK(op_valid({OpKind::YearShown,0,0,1300}) && !op_valid({OpKind::YearShown,0,0,ShownAddMax+1}) && !op_valid({OpKind::YearShown,1,0,1300}));
    CHECK(keyed(OpKind::TribeDef) && keyed(OpKind::YearShown) && load_level({OpKind::TribeDef,46,1,30000}) && load_level({OpKind::YearShown,0,0,1300}));
    EditSet e;CHECK(e.put({OpKind::TribeDef,46,TribeTroops,30000}) && e.put({OpKind::TribeDef,47,TribeTroops,50000}) && e.put({OpKind::TribeDef,46,TribeTroops,20000}) && e.put({OpKind::YearShown,0,0,1300}) && e.ops.size()==3);
    EditSet back;unsigned skipped=9;CHECK(parse(serialize(e),back,&skipped) && !skipped && back.ops.size()==3 && back.ops[0].c==20000 && shown_add_of(back.ops)==1300 && !tribe_settled(back.ops,46));
    TribeRule none,r;
    CHECK(tribe_recovery(none,12345,100,300000,false)==12345 && tribe_recovery(none,0,100,300000,true)==0);   // nothing chosen = the original's answer, for every area
    r.value[TribeRate]=5;r.has[TribeRate]=1;r.value[TribeLeast]=200;r.has[TribeLeast]=1;r.value[TribeMost]=1500;r.has[TribeMost]=1;
    CHECK(tribe_recovery(r,9000,10000,30000,true)==1000 && tribe_recovery(r,9000,10000,30000,false)==0 && tribe_recovery(r,0,10000,30000,true)==0);
    CHECK(tribe_recovery(r,9000,0,30000,true)==1500 && tribe_recovery(r,9000,29000,30000,true)==200 && tribe_recovery(r,9000,29900,30000,true)==100);   // most, least, never over the cap
    CHECK(tribe_recovery(r,9000,30000,30000,true)==0 && tribe_recovery(r,9000,31000,30000,true)==0);
    {TribeRule c;c.value[TribeRate]=0;c.has[TribeRate]=1;c.value[TribeLeast]=0;c.has[TribeLeast]=1;CHECK(tribe_recovery(c,9000,0,30000,true)==0);}
    for(int chance=3;chance<=6;++chance)for(int roll=0;roll<100;++roll) {   // the original's test after the hook: goes when chance > roll
        TribeRule c;CHECK(tribe_sortie_roll(c,roll)==roll);
        for(uint32_t want:{0u,1u,10u,50u,100u}) {c.value[TribeChance]=want;c.has[TribeChance]=1;CHECK((chance>tribe_sortie_roll(c,roll))==(roll<static_cast<int>(want)));}
    }
    {TribeRule c;CHECK(tribe_reach_roll(c,3,5)==3);c.has[TribeReach]=1;for(uint32_t v:{1u,5u,12u,30u}) {c.value[TribeReach]=v;CHECK(5+tribe_reach_roll(c,2,5)==static_cast<int>(v));}}
    {   // report1226-2: the check before 군단신설 (6BE7D0 counts 1..51) against the places a new corps can take (2D9A50: 1..45)
        const auto original=[](unsigned wanted,const std::vector<char> &live) {unsigned n=0;for(unsigned s=1;s<0x34;++s)if(!live[s] && ++n>=wanted)return true;return false;};
        for(unsigned tribes=0;tribes<32;++tribes)for(unsigned used=0;used<=45;++used)for(unsigned wanted=1;wanted<=2;++wanted) {
            std::vector<char> live(52,0);live[51]=1;for(unsigned s=1;s<=used;++s)live[s]=1;for(unsigned t=0;t<5;++t)live[46+t]=(tribes>>t)&1;
            const bool room=corps_room(wanted,[&](unsigned s){return live[s]!=0;}),was=original(wanted,live);
            CHECK(room==(45-used>=wanted) && (!room || was));if(tribes==31)CHECK(room==was);   // all five tribes stand: the original's own answer
            if(tribes==3 && used==45)CHECK(was && !room);   // the europe scenario (바이킹 and 훈족 only), every place taken: the reported end of the game
        }
    }
    CHECK(shown_year(292,1300)==1592 && shown_year(292,0)==292 && shown_year(99,1300)==99 && shown_year(351,1300)==351 && shown_year(350,9000)==9350);
    CHECK(first_is_number(L"%d년") && first_is_number(L"%3d년 %d월") && first_is_number(L"100%% %04d") && !first_is_number(L"%s %d") && !first_is_number(L"년") && !first_is_number(nullptr));
    CHECK(year_sentence(10797) && year_sentence(70766) && !year_sentence(10798) && !year_sentence(0));
    const std::vector<NamedAdd> names={{L"임진왜란",1300},{L"삼국과 가야",100},{L"같은 이름",1},{L"같은 이름",2},{L"여덟글자넘는이름입니다",7}};
    CHECK(save_shown_add(names,L"임진왜란",L"")==1300 && save_shown_add(names,L"",L"삼국과 가야")==100 && save_shown_add(names,L"관도대전",L"관도대전")==0 && save_shown_add(names,L"같은 이름",L"")==0 && save_shown_add(names,L"임진",L"")==0);
    CHECK(save_shown_add(names,nullptr,L"여덟글자넘는이름")==7);
    // the years of an officer: shown and typed with the difference, kept as the game's own
    const PersonField *birth=person_field(FieldYear+1),*stat=person_field(FieldStat);
    CHECK(birth && stat && person_field_bias(*birth)==0);shown_add_now()=1300;CHECK(person_field_bias(*birth)==-1300 && person_field_bias(*stat)==0);shown_add_now()=0;
}
static void test_tribe_settle() {
    AreaObjects keep;area_objects.clear();base_objects.clear();building_objects.clear();Fake f;World w;tribe_world(f,w);EditSet e;
    const unsigned old=kVoidCentre[6];unsigned done=0,refused=0;
    CHECK(plan_tribe_settle(w,{},45,old,2).why==PlaceNoTribe && plan_tribe_settle(w,{},47,old,2).why==PlaceNoTribe && plan_tribe_settle(w,{},46,old+1,2).why==PlaceSame && plan_tribe_settle(w,{},46,HexCount,2).why==PlaceBadOp);
    CHECK(plan_tribe_settle(w,{},46,kVoidCentre[2],2).why==PlaceCentre);
    for(unsigned cell=0;cell<HexCount && done<40;cell+=(done?1777u:7u))for(unsigned radius=1;radius<=3;++radius) {
        const TribeSettlePlan p=plan_tribe_settle(w,e.ops,46,cell,radius);if(p.why) {++refused;continue;}
        if(!done) {   // inside another tribe's land nobody is next door to fight
            uint8_t *l=area_at(w,p.source);const uint8_t home=field<uint8_t>(l,off::AreaInitBase);field<uint8_t>(l,off::AreaInitBase)=48;
            const bool there=base_at(w,48)!=nullptr;CHECK((plan_tribe_settle(w,e.ops,46,cell,radius).why==PlaceTribeLand)==there);
            field<uint8_t>(l,off::AreaInitBase)=home;printf("another tribe there: %d\n",there?1:0);
            // map1224-20: a tribe that had a 국호 loses it with the move (its flag then shows the new ruler), one without gets no such op
            uint8_t *t=force_at(w,46);if(!t)t=f.make(off::ForceTable,46,0x268);const uint8_t name=field<uint8_t>(t,off::ForceKingdom);
            field<uint8_t>(t,off::ForceKingdom)=41;const TribeSettlePlan q=plan_tribe_settle(w,e.ops,46,cell,radius);
            CHECK(!q.why && q.ops.size()>1 && q.ops.back().kind==OpKind::ForceSet && q.ops.back().a==46 && q.ops.back().b==ForceFieldKingdom && !q.ops.back().c);
            field<uint8_t>(t,off::ForceKingdom)=0;const TribeSettlePlan r=plan_tribe_settle(w,e.ops,46,cell,radius);bool any=false;for(const Op &o:r.ops)any=any || o.kind==OpKind::ForceSet;CHECK(!r.why && !any);
            field<uint8_t>(t,off::ForceKingdom)=name;
        }
        AreaObjects more;Fake g;World x;tribe_world(g,x);EditSet n;
        for(const Op &o:p.ops) {CHECK(load_level(o) || apply_map_op(x,o,false));CHECK(n.put(o));}
        const unsigned a=p.area;CHECK(a==6 && p.city==47 && p.into && p.into!=a);
        CHECK(field<uint16_t>(building_at(x,47),off::BuildingCell)==cell && field<uint16_t>(area_at(x,a),off::AreaCenter)==cell && force_alive(x,46) && base_force(x,47)==46);
        for(unsigned k=0;k<7;++k) {const unsigned h=k<6?hex_step(cell,k):cell;CHECK(field<uint8_t>(hex_at(x,h),off::HexTerrain)==16 && field<uint16_t>(hex_at(x,h),off::HexArea)==a);}
        CHECK(field<uint8_t>(hex_at(x,old),off::HexTerrain)!=16 && field<uint16_t>(hex_at(x,old),off::HexArea)==p.into);
        unsigned left=0;for(unsigned h=0;h<HexCount;++h)if(field<uint16_t>(hex_at(x,h),off::HexArea)==a) {++left;CHECK(hex_distance(h,cell)<=60);}
        CHECK(left>=7);
        const unsigned s=p.source;CHECK(area_cut(x,s,field<uint16_t>(area_at(x,s),off::AreaCenter),std::vector<uint8_t>(HexCount,0)).empty());   // the giver is still in one piece
        CHECK(tribe_settled(n.ops,46) && !tribe_settled(n.ops,47));
        // the file makes the same map in a new game
        EditSet back;unsigned skipped=9;CHECK(parse(serialize(n),back,&skipped) && !skipped);
        {AreaObjects again;Fake h;World y;tribe_world(h,y);CHECK(!apply_structure(y,back).refused && !apply_map(y,back,false).refused);
         for(unsigned c=0;c<HexCount;++c)CHECK(field<uint8_t>(hex_at(y,c),off::HexTerrain)==field<uint8_t>(hex_at(x,c),off::HexTerrain) && field<uint16_t>(hex_at(y,c),off::HexArea)==field<uint16_t>(hex_at(x,c),off::HexArea));
         CHECK(field<uint16_t>(building_at(y,47),off::BuildingCell)==cell && field<uint16_t>(area_at(y,a),off::AreaCenter)==cell);}
        ++done;
    }
    printf("tribe settled: %u places, %u refused\n",done,refused);CHECK(done>=5);
}
static void test_tribe_void() {
    AreaObjects keep;area_objects.clear();base_objects.clear();building_objects.clear();Fake f;World w;tribe_world(f,w);EditSet e;
    CHECK(tribe_of_officer(4001)==46 && tribe_of_officer(4006)==46 && tribe_of_officer(4007)==47 && tribe_of_officer(4030)==50 && !tribe_of_officer(4031) && tribe_of_officer(4101)==46 && tribe_of_officer(4120)==46 && tribe_of_officer(4121)==47 && tribe_of_officer(4200)==50 && !tribe_of_officer(4201) && !tribe_of_officer(4000));
    {std::vector<Op> t={{OpKind::NewForce,30,1,1}};CHECK(!plan_area_void(w,t,6).why);t.push_back({OpKind::PersonMove,4105,1,1});CHECK(plan_area_void(w,t,6).why==PlaceAfterForce);}
    {std::vector<Op> t={{OpKind::NewForce,30,3,1}};CHECK(plan_area_void(w,t,6).why==PlaceAfterForce);}   // the heir is named later (both: no late_state here, the kinds decide; with it test_void_after_force)
    const PlaceKindPlan town=plan_place_kind(w,e.ops,6,TerrainTown);CHECK(!town.why && town.gone==47 && town.heir==3 && town.ops[0].kind==OpKind::ForceExtinct && town.ops[1].kind==OpKind::BaseVoid);
    const PlaceKindPlan p=plan_area_void(w,e.ops,6);
    CHECK(!p.why && p.gone==47 && p.heir==3 && p.into==3 && p.ops[0].kind==OpKind::ForceExtinct && p.ops[0].a==46 && p.ops[1].kind==OpKind::BaseVoid && p.ops[1].a==47);
    // a list that has a new force already: the tribe and its city go in front of it, in this order
    {EditSet t;CHECK(t.put({OpKind::TraitDef,1,0,0}) || true);t.ops.clear();t.put({OpKind::NewForce,30,1,1});for(unsigned i=0;i<2;++i)CHECK(put_placed(t,p.ops[i]));CHECK(t.ops.size()==3 && t.ops[0].kind==OpKind::ForceExtinct && t.ops[1].kind==OpKind::BaseVoid && t.ops[2].kind==OpKind::NewForce && ended_tribes(t.ops)==1);}
    void_ops(w,e,p.ops);
    CHECK(!base_at(w,47) && !building_at(w,47) && !area_at(w,6) && !force_alive(w,46) && field<uint16_t>(hex_at(w,kVoidCentre[6]),off::HexArea)==3 && field<uint8_t>(hex_at(w,kVoidCentre[6]),off::HexTerrain)!=16);
    CHECK(field<uint8_t>(person_num(w,4101),off::PersonStatus)==StDead && field<uint8_t>(person_num(w,41),off::PersonStatus)==StFree && field<uint16_t>(person_num(w,41),off::PersonLocation)==3);   // 41 is no tribesman
    CHECK(field<uint8_t>(person_num(w,21),off::PersonStatus)!=StDead && free_city(w,e.ops)!=47 && ended_tribes(e.ops)==1);
    EditSet back;unsigned skipped=9;CHECK(parse(serialize(e),back,&skipped) && !skipped && back.ops.size()==e.ops.size());
    {   AreaObjects more;Fake g;World x;tribe_world(g,x);
        const Counts s=apply_structure(x,back),m=apply_map(x,back,false);CHECK(!s.refused && !m.refused && !same_world(w,x));}
    // the tribe was ended before (「이민족 없애기」): its empty city goes alone
    {   AreaObjects more;Fake g;World x;tribe_world(g,x);CHECK(apply_structure_op(x,{OpKind::ForceExtinct,46,0,0}));
        const PlaceKindPlan q=plan_area_void(x,{},6);CHECK(!q.why && q.heir==3 && q.ops[0].kind==OpKind::BaseVoid);}
    // another force holds the city: an ordinary city, the tribe is not touched
    {   AreaObjects more;Fake g;World x;tribe_world(g,x);field<uint8_t>(base_at(x,47),off::BaseCorps)=3;
        for(unsigned n:{4101u,41u}) {field<uint16_t>(person_num(x,n),off::PersonHome)=2;field<uint16_t>(person_num(x,n),off::PersonLocation)=2;}
        const PlaceKindPlan q=plan_area_void(x,{},6);CHECK(!q.why && q.heir==3 && q.ops[0].kind==OpKind::BaseVoid);}
}
// edui1228-30 (user 2026-12-28 「원작에 있는 거점도 지워야 편집기 의미가있짢아」): every place of the original goes: a town, a port in the water, a force's last city with the force.
// The new game of the written list makes the same map, and who stood in the place stands in the land that took it.
static void test_original_places() {
    const auto hide=[](Fake &f,const World &at) {for(unsigned id:{7u,8u})if(!entry(at,off::TreasureTable,id))f.make(off::TreasureTable,id,0x80);uint8_t *t=entry(at,off::TreasureTable,7);field<uint8_t>(t,off::TreasureState)=2;field<uint16_t>(t,off::TreasureOwner)=0;field<uint16_t>(t,off::TreasureLocation)=5;t=entry(at,off::TreasureTable,8);field<uint8_t>(t,off::TreasureState)=2;field<uint8_t>(t,off::TreasureKind)=1;};   // one of the original's in area 5, one more somewhere
    const auto game=[&](const World &w,const EditSet &e) {
        EditSet back;unsigned skipped=9;CHECK(parse(serialize(e),back,&skipped) && !skipped && back.ops.size()==e.ops.size());
        AreaObjects more;Fake g;World x;void_world(g,x);field<uint8_t>(hex_at(x,kVoidCentre[6]),off::HexTerrain)=TerrainPort;for(unsigned h:hex_disc(kVoidCentre[6],2))if(h!=kVoidCentre[6])field<uint8_t>(hex_at(x,h),off::HexTerrain)=13;
        field<uint8_t>(person_num(x,41),off::PersonStatus)=StFree;field<uint16_t>(person_num(x,41),off::PersonLocation)=FirstAreaLocation+5;
        hide(g,x);const Counts s=apply_structure(x,back),m=apply_map(x,back,false);CHECK(!s.refused && !m.refused);
        for(unsigned t:{7u,8u})CHECK(field<uint16_t>(entry(w,off::TreasureTable,t),off::TreasureLocation)==field<uint16_t>(entry(x,off::TreasureTable,t),off::TreasureLocation));
        for(const World &at:{w,x})each_person(at,[&](unsigned,uint8_t *q) {uint16_t &loc=field<uint16_t>(q,off::PersonLocation);if(loc>FirstAreaLocation && loc<=FirstAreaLocation+3u)loc=static_cast<uint16_t>(loc-FirstAreaLocation);});   // in a city's land or in the city: the same place here
        const unsigned wrong=same_world(w,x);if(wrong)printf("original places: %u wrong\n",wrong);
        if(wrong)for(unsigned n=1;n<=MaxPerson;++n)for(unsigned i=0;i<0x100;++i)if(person_slot(w,n)[i]!=person_slot(x,n)[i])printf("   officer %u +%X: %u/%u\n",n,i,person_slot(w,n)[i],person_slot(x,n)[i]);CHECK(!wrong);
    };
    const auto start=[&](Fake &f,World &w) {area_objects.clear();base_objects.clear();building_objects.clear();void_world(f,w);field<uint8_t>(hex_at(w,kVoidCentre[6]),off::HexTerrain)=TerrainPort;for(unsigned h:hex_disc(kVoidCentre[6],2))if(h!=kVoidCentre[6])field<uint8_t>(hex_at(w,h),off::HexTerrain)=13;
        field<uint8_t>(person_num(w,41),off::PersonStatus)=StFree;field<uint16_t>(person_num(w,41),off::PersonLocation)=FirstAreaLocation+5;hide(f,w);};
    {   AreaObjects keep;Fake f;World w;start(f,w);EditSet e;
        for(const Op &o:{Op{OpKind::AreaNeutral,5,0,1},Op{OpKind::PlaceName,5,0,0xAC00}})if(op_valid(o))e.put(o);
        const Op mine=treasure_hide_op(8,5);CHECK(apply_structure_op(w,mine) && e.put(mine));
        void_ops(w,e,{area_home_op(5,1,false)});   // another city's, then away
        PlaceKindPlan p=plan_area_void(w,e.ops,5);CHECK(!p.why && !p.gone && !p.drop && p.into && p.ops[0].kind==OpKind::AreaVoid);void_ops(w,e,p.ops);
        CHECK(!area_at(w,5) && !place_is_new(e.ops,5) && field<uint16_t>(person_num(w,41),off::PersonLocation)==FirstAreaLocation+p.into);
        for(unsigned t:{7u,8u})CHECK(field<uint16_t>(entry(w,off::TreasureTable,t),off::TreasureLocation)==p.into);
        for(const Op &o:e.ops)CHECK(!(o.kind==OpKind::TreasureOwner && o.c==TreasureHidden+5u) && o.kind!=OpKind::AreaNeutral && o.kind!=OpKind::PlaceName);
        CHECK(plan_area_void(w,e.ops,5).why==PlaceNoArea);   // not twice
        p=plan_area_void(w,e.ops,6);CHECK(!p.why && p.into==3 && centre_ground(p.ops[0].c));void_ops(w,e,p.ops);CHECK(!area_at(w,6) && field<uint8_t>(hex_at(w,kVoidCentre[6]),off::HexTerrain)!=TerrainPort);
        for(unsigned h=0;h<HexCount;++h) {const unsigned a=field<uint16_t>(hex_at(w,h),off::HexArea);CHECK(a!=5 && a!=6);}
        game(w,e);
    }
    {   AreaObjects keep;Fake f;World w;start(f,w);EditSet e;CHECK(cities_of(w,1)==1 && plan_area_void(w,e.ops,1).why==PlaceLastCity);   // force 1 has city 1 only
        const PlaceKindPlan p=plan_area_void(w,e.ops,1,true);CHECK(!p.why && p.gone==1 && p.ops[0].kind==OpKind::ForceDisband && p.ops[0].a==1 && p.ops[1].kind==OpKind::BaseVoid);
        std::vector<unsigned> men;each_person(w,[&](unsigned n,uint8_t *q){const unsigned st=field<uint8_t>(q,off::PersonStatus);if(person_force_of(w,q)==1 && st>=StRuler && st<=StPlain)men.push_back(n);});CHECK(men.size()>1);
        void_ops(w,e,p.ops);CHECK(!force_alive(w,1) && force_alive(w,2) && !base_at(w,1) && !area_at(w,1));
        for(unsigned n:men)CHECK(field<uint8_t>(person_num(w,n),off::PersonStatus)==StFree && field<uint16_t>(person_num(w,n),off::PersonHome)!=1 && base_at(w,field<uint16_t>(person_num(w,n),off::PersonHome)));   // his gate, or the heir
        // every other place too, until nothing is left that could take the land
        for(unsigned a:{5u,6u,4u,2u})if(area_at(w,a)) {const PlaceKindPlan q=plan_area_void(w,e.ops,a,true);if(q.why)printf("area %u stays: %u\n",a,q.why);CHECK(!q.why);if(!q.why)void_ops(w,e,q.ops);}
        CHECK(plan_area_void(w,e.ops,3,true).why);   // the last city of the map stays
        game(w,e);
    }
    {   // a force that falls with its city in front of a new force: right before the void, also when an officer who waits stands in front of both
        EditSet s;for(const Op &o:{Op{OpKind::NewForce,30,2,1}})s.ops.push_back(o);CHECK(put_first(s,{OpKind::ForceDisband,1,0,0}) && put_placed(s,base_void_op(1,2,1)));
        CHECK(s.ops.size()==3 && s.ops[0].kind==OpKind::ForceDisband && s.ops[1].kind==OpKind::BaseVoid && s.ops[2].kind==OpKind::NewForce);
        AreaObjects keep;Fake f;World w;start(f,w);Split k=split_of(w,s);k.officer=0;CHECK(!k.later(s.ops[0],0) && !k.later(s.ops[1],1) && k.later(s.ops[2],2));
        // its number would be the new force's: 38..45, or the officer's own
        field<uint16_t>(force_at(w,1),0x11E)=30;CHECK(force_number_taken(w,s.ops,1) && plan_area_void(w,{{OpKind::NewForce,30,2,1}},1,true).why==PlaceAfterForce);
        field<uint16_t>(force_at(w,1),0x11E)=9999;CHECK(!force_number_taken(w,s.ops,1) && force_number_taken(w,s.ops,38) && force_number_taken(w,s.ops,45) && !force_number_taken(w,{},38));
    }
}
// 2026-12-19: a new town out of area 4 is taken away after area 4 itself was removed: its cells go to the area that took the ground of 4, and the
// list says so (a new game left them in the area that is no more).
static void test_remove_after_void() {
    AreaObjects keep;area_objects.clear();base_objects.clear();building_objects.clear();Fake f;World w;void_world(f,w);EditSet e;std::vector<uint8_t> first(HexCount);
    for(unsigned h=0;h<HexCount;++h)first[h]=field<uint8_t>(hex_at(w,h),off::HexTerrain);
    void_ops(w,e,{{OpKind::CorpsMerge,2,0,0}});unsigned c=0;for(unsigned h=0;h<HexCount && !c;++h)if(field<uint16_t>(hex_at(w,h),off::HexArea)==4 && !plan_place_add(w,e.ops,h,TerrainTown,1,1).why)c=h;CHECK(c);
    do_ops(w,e,plan_place_add(w,e.ops,c,TerrainTown,1,1).ops);CHECK(area_at(w,344) && field<uint16_t>(hex_at(w,c),off::HexArea)==344);
    void_ops(w,e,plan_area_void(w,e.ops,4).ops);CHECK(!area_at(w,4) && void_heir(e.ops,4)==1 && void_heir(e.ops,1)==1);
    const PlaceRemovePlan p=plan_place_remove(w,e.ops,344,first.data());CHECK(!p.why && p.source==1 && !p.cells.empty());
    apply_place_remove(w,p,344);e.ops=p.ops;
    unsigned listed=0;for(const Op &o:e.ops)if(o.kind==OpKind::HexArea && in_cells(p.cells,o.a)) {++listed;CHECK(o.b==1 && o.c==4 && op_valid(o));}
    CHECK(listed==p.cells.size());for(unsigned h:p.cells)CHECK(field<uint16_t>(hex_at(w,h),off::HexArea)==1);
    AreaObjects more;Fake g;World x;void_world(g,x);const Counts s=apply_structure(x,e),m=apply_map(x,e,false);CHECK(!s.refused && !m.refused && !same_world(w,x));
}
// ---- baseid-129 (user 2026-12-19 「성 지우기가 안돼 빈성도 … 있는성도 안돼고 방금만든성도 못지우네」): cities go after a new force was set up too.
// The original independence call as far as the editor's model sees it: force and corps of the new one, the city with its officers, its gates.
static unsigned model_new_force(const World &w,unsigned person,unsigned base) {
    if(!new_force_allowed(w,person,base))return 0;
    unsigned f=0,c=0;for(unsigned i=MaxForce;i;--i)if(uint8_t *o=raw_entry(w,off::ForceTable,i))if(!field<uint16_t>(o,off::ForceRuler)) {f=i;if(i<=38)break;}
    for(unsigned i=1;i<=MaxCorps && !c;++i)if(corps_raw(w,i) && !field<uint8_t>(corps_raw(w,i),off::CorpsForce))c=i;
    if(!f || !c)return 0;
    std::vector<unsigned> before(LastCity+1,0u);for(unsigned i=1;i<=LastCity;i=next_base(i))before[i]=base_force(w,i);
    uint8_t *p=person_num(w,person),*k=corps_raw(w,c);if(field<uint8_t>(p,off::PersonStatus)==StGovernor)clear_governor_of(w,person);
    field<uint16_t>(raw_entry(w,off::ForceTable,f),off::ForceRuler)=static_cast<uint16_t>(person);
    field<uint8_t>(k,off::CorpsForce)=static_cast<uint8_t>(f);field<uint8_t>(k,off::CorpsOrder)=1;field<uint16_t>(k,off::CorpsLeader)=static_cast<uint16_t>(person);
    field<uint8_t>(p,off::PersonStatus)=StRuler;field<uint8_t>(p,off::PersonCorps)=static_cast<uint8_t>(c);field<uint16_t>(p,off::PersonHome)=field<uint16_t>(p,off::PersonLocation)=static_cast<uint16_t>(base);
    field<uint8_t>(base_at(w,base),off::BaseCorps)=static_cast<uint8_t>(c);field<uint16_t>(base_at(w,base),off::BaseGovernor)=static_cast<uint16_t>(person);field<uint8_t>(building_at(w,base),off::BuildingOwner)=static_cast<uint8_t>(f);
    rehome_after_new_force(w,before,f);settle_world(w);return f;
}
static bool live_op(const World &w,EditSet &e,const Op &o) {   // as the edit screen does it
    if(o.kind!=OpKind::NewForce) {const bool done=apply_structure_op(w,o) && e.put(o);settle_choices(w,e.ops);return done;}
    LateShot before=late_shot(w);const bool first=first_deferred(e)==e.ops.size();if(!model_new_force(w,o.a,o.b))return false;
    late_newforce(w,std::move(before),first);return e.put(o);
}
static bool live_plan(const World &w,EditSet &e,const PlaceKindPlan &p) {
    bool ok=true;for(const Op &o:p.ops)ok=ok && (structural_op(o.kind)?apply_structure_op(w,o):map_level(o.kind)?apply_map_op(w,o,true):apply_place_name(w,o)) && put_planned(w,e,p,o);settle_choices(w,e.ops);return ok;
}
static unsigned late_refused;
// A saved file read again: the new game runs the front part and the map, the 세력선택 screen the rest (deferred::replay).
static void play(const World &x,const EditSet &back) {
    const Counts s=apply_structure(x,back,first_deferred(back)),m=apply_map(x,back,false);late_refused=s.refused+m.refused;late_state().reset();bool first=true;
    for(size_t i=first_deferred(back);i<back.ops.size();++i) {const Op &o=back.ops[i];if(map_level(o.kind) || load_level(o))continue;
        if(o.kind==OpKind::NewForce) {LateShot b=late_shot(x);if(!model_new_force(x,o.a,o.b)) {++late_refused;continue;}late_newforce(x,std::move(b),first);first=false;}
        else if(!apply_structure_op(x,o))++late_refused;}
    settle_choices(x,back.ops);
}
static Objects corps_objects;   // a corps without a force is out of use, as 331780 says
static bool late_alive(uint8_t *o) {if(corps_objects.has(o))return field<uint8_t>(o,off::CorpsForce)!=0;return alive_like_original(o);}
static void late_world(Fake &f,World &w) {   // void_world with more cities: 4, 5 (force 2's corps 4), 6, 7 without an owner; officers for all of them
    void_world(f,w);
    const auto city=[&](unsigned b,unsigned corps,unsigned c) {f.make(off::AreaTable,300+b,0x100);area_objects.push_back(area_slot(w,300+b));   // an original area: its number is never free
        uint8_t *bd=building_slot(w,b);field<uint8_t>(bd,off::BuildingType)=1;field<uint16_t>(bd,off::BuildingCell)=static_cast<uint16_t>(c);
        field<uint8_t>(bd,off::BuildingOwner)=static_cast<uint8_t>(corps_force(w,corps));field<uint8_t>(base_slot(w,b),off::BaseCorps)=static_cast<uint8_t>(corps);
        uint8_t *a=area_slot(w,300+b);field<uint8_t>(a,off::AreaInitBase)=field<uint8_t>(a,off::AreaHomeBase)=static_cast<uint8_t>(b);field<uint16_t>(a,off::AreaCenter)=static_cast<uint16_t>(c);
        for(unsigned h:hex_disc(c,4)) {uint16_t &of=field<uint16_t>(hex_at(w,h),off::HexArea);--field<uint16_t>(area_slot(w,of),off::AreaTiles);of=static_cast<uint16_t>(300+b);++field<uint16_t>(a,off::AreaTiles);}
        for(unsigned k=0;k<7;++k) {uint8_t *x=hex_at(w,k<6?hex_step(c,k):c);field<uint8_t>(x,off::HexTerrain)=16;field<uint16_t>(x,off::HexFacility)=static_cast<uint16_t>(b);}};
    corps_objects.clear();for(unsigned i=1;i<=MaxCorps;++i)corps_objects.push_back(corps_raw(w,i));w.valid=&late_alive;
    for(unsigned b=102;b<=LastCity;++b) {f.make(off::BuildingTable,b,0x100);field<uint16_t>(building_slot(w,b),off::BuildingCell)=0xFFFF;building_objects.push_back(building_slot(w,b));}
    for(auto &x:new_cities)x.clear();extra_city=&test_new_city;for(unsigned i=1;i<=MaxForce;++i)if(uint8_t *o=raw_entry(w,off::ForceTable,i))field<uint16_t>(o,0x11E)=static_cast<uint16_t>(9000+i);   // whose number it is by the game's table (2AB710)
    uint8_t *c4=corps_raw(w,4);field<uint8_t>(c4,off::CorpsForce)=2;field<uint8_t>(c4,off::CorpsOrder)=2;field<uint16_t>(c4,off::CorpsLeader)=24;
    city(4,3,220*20+20);city(5,4,220*20+100);city(6,0,220*20+180);city(7,0,220*50+20);city(8,1,220*76+100);city(9,3,220*50+200);
    unsigned id=100;const auto man=[&](unsigned n,unsigned corps,unsigned st,unsigned at) {uint8_t *p=person_num(w,n);field<uint8_t>(p,off::PersonCorps)=static_cast<uint8_t>(corps);field<uint8_t>(p,off::PersonStatus)=static_cast<uint8_t>(st);
        field<uint16_t>(p,off::PersonHome)=field<uint16_t>(p,off::PersonLocation)=static_cast<uint16_t>(at);field<uint8_t>(p,off::PersonLoyalty)=90;field<uint8_t>(p,off::PersonPost)=static_cast<uint8_t>(FreePost);};
    man(24,4,StViceroy,5);for(unsigned b:{1u,2u,3u,4u,5u,8u,9u})for(unsigned k=0;k<3;++k)man(id++,field<uint8_t>(base_at(w,b),off::BaseCorps),StPlain,b);
    for(unsigned b:{6u,7u})man(id++,0,StFree,b);
    field<uint16_t>(person_num(w,13),off::PersonLocation)=1;   // no armies: an officer put somewhere by the list would leave his
    settle_world(w);
}
struct LateHold {AreaObjects keep;Objects corps=corps_objects;std::shared_ptr<const LateState> late=late_state();std::vector<uint8_t> cities[128];uint8_t *(*extra)(unsigned)=extra_city;
    LateHold() {for(unsigned i=0;i<128;++i)cities[i]=new_cities[i];area_objects.clear();base_objects.clear();building_objects.clear();}
    ~LateHold() {corps_objects=corps;for(unsigned i=0;i<128;++i)new_cities[i]=cities[i];extra_city=extra;late_state()=late;}
};
// What a player sees of a world: who is where, whose is what, and the map. Taken before another world is made (the tests' object lists are one set).
struct LateSeen {LateView who;std::vector<unsigned> number;std::vector<uint16_t> land;std::vector<uint8_t> ground;std::vector<unsigned> city;std::vector<bool> stands;};
static LateSeen late_seen(const World &w) {
    LateSeen s;s.who=late_view(w);for(unsigned c=1;c<=MaxCorps;++c)s.number.push_back(late_corps(w,c));for(unsigned h=0;h<HexCount;++h) {s.land.push_back(field<uint16_t>(hex_at(w,h),off::HexArea));s.ground.push_back(field<uint8_t>(hex_at(w,h),off::HexTerrain));}
    for(unsigned a=0;a<=MaxArea;++a)s.city.push_back(a?area_city(w,a):0u);for(unsigned b=0;b<=LastCity;++b)s.stands.push_back(b && base_at(w,b));return s;
}
static void test_fall_after_force();
static bool late_why;    // print why a city stays (LATE_WHY)
static bool late_tell;   // print what differs (LATE_SEED)
static unsigned late_wrong(const LateSeen &s,const LateSeen &x) {
    unsigned n=late_differs(s.who,x.who,0);const LateView &a=s.who,&b=x.who;
    for(size_t c=0;c<s.number.size();++c)if(s.number[c]!=x.number[c]) {++n;if(late_tell)printf("   corps number %zu: %u/%u\n",c+1,s.number[c],x.number[c]);}
    for(unsigned h=0;h<HexCount;++h)if(s.land[h]!=x.land[h] || s.ground[h]!=x.ground[h]) {++n;if(late_tell)printf("   cell %u: area %u/%u terrain %u/%u\n",h,s.land[h],x.land[h],s.ground[h],x.ground[h]);}
    const auto lord=[](const LateSeen &z,unsigned b){return b && b<=LastCity?z.who.corps[b]/16u:0u;};bool gate_land[MaxArea+1]={};gate_land[4]=true;   // area 4 = the land of gate 52: any city of the gate's owner will do (which one is nearest depends on when it was asked, edui1228-30)
    for(unsigned i=1;i<=MaxArea;++i)if(s.city[i]!=x.city[i] && !(gate_land[i] && lord(s,s.city[i]) && lord(s,s.city[i])==lord(x,x.city[i]))) {++n;if(late_tell)printf("   area %u: city %u/%u\n",i,s.city[i],x.city[i]);}
    for(unsigned i=1;i<=LastCity;++i)if(s.stands[i]!=x.stands[i]) {++n;if(late_tell)printf("   base %u stands %d/%d\n",i,(int)s.stands[i],(int)x.stands[i]);}
    if(!late_tell)return n;
    for(size_t i=0;i<a.people.size();++i)if(!late_same(a.people[i],b.people[i]))printf("   officer %zu: screen st %u corps %u home %u loc %u, game st %u corps %u home %u loc %u\n",i,a.people[i].status,a.people[i].corps,a.people[i].home,a.people[i].loc,b.people[i].status,b.people[i].corps,b.people[i].home,b.people[i].loc);
    for(unsigned i=1;i<=LastCity;++i)if(a.corps[i]!=b.corps[i] || a.governor[i]!=b.governor[i])printf("   base %u: screen corps %u gov %u, game corps %u gov %u\n",i,a.corps[i],a.governor[i],b.corps[i],b.governor[i]);
    for(size_t i=0;i<a.leader.size();++i)if(a.leader[i]!=b.leader[i])printf("   corps %zu of force %zu: screen leader %u, game leader %u\n",i%16,i/16,a.leader[i],b.leader[i]);
    return n;
}
static void new_games(const World &x,const EditSet &s) {for(const Op &o:s.ops)if(o.kind==OpKind::AreaCreate)CHECK(area_prepare(x,o,true)==AreaCreateOk);for(const Op &o:s.ops)if(o.kind==OpKind::BaseFound && o.a>MaxBase && !test_new_city(o.a))found_city(x,o.a,base_slot(x,o.b)?o.b:1u);}   // the numbers the edits name stand from the start (base_ext_hooks::begin)
static unsigned late_replay(const World &w,const EditSet &e) {   // save, read, new game: 0 = the world the edit screen shows
    EditSet back;unsigned skipped=9;if(!parse(serialize(e),back,&skipped) || skipped || back.ops.size()!=e.ops.size())return 9999;
    if(late_tell)for(size_t i=0;i<e.ops.size();++i)if(structural_op(e.ops[i].kind) || map_level(e.ops[i].kind) && e.ops[i].kind!=OpKind::HexArea)printf("   %s %u %u %u\n",op_word(e.ops[i].kind),e.ops[i].a,e.ops[i].b,e.ops[i].c);
    const LateSeen want=late_seen(w);LateHold hold;Fake g;World x;late_world(g,x);new_games(x,back);play(x,back);return late_wrong(want,late_seen(x))+1000*late_refused;
}
// edui1228-30: a force falls with its last city while the list has a new force already: the save, read by a new game, makes the world the screen shows; the new force and what was done to it stay
static void test_fall_after_force() {
    for(const bool built:{false,true}) {
        LateHold hold;Fake f;World w;late_world(f,w);EditSet e;late_state().reset();
        CHECK(live_op(w,e,Op{OpKind::NewForce,109,4,0}));const unsigned nf=base_force(w,4);CHECK(nf && nf!=1 && nf!=2);
        for(const Op &o:{Op{OpKind::BaseOwner,9,nf,0},Op{OpKind::PersonMove,110,nf,9},Op{OpKind::PersonMove,101,nf,4},Op{OpKind::BaseFieldSet,6,BaseFieldGold,500}})CHECK(live_op(w,e,o));
        CHECK(!late_replay(w,e));
        const auto area_of=[&](unsigned b){for(unsigned a=1;a<=MaxArea;++a)if(area_at(w,a) && building_on(w,field<uint16_t>(area_at(w,a),off::AreaCenter))==b)return a;return 0u;};
        if(built) {const PlaceKindPlan p=plan_place_kind(w,e.ops,6,TerrainCity);CHECK(!p.why);if(!p.why) {if(p.city>MaxBase) {if(!test_new_city(p.city))found_city(w,p.city,p.heir);field<uint8_t>(test_new_city(p.city),BaseDead)=1;}CHECK(live_plan(w,e,p) && !late_replay(w,e));}}
        while(cities_of(w,1)>1) {unsigned b=0;for(unsigned c=1;c<=LastCity;c=next_city(c))if(base_at(w,c) && base_force(w,c)==1 && !leader_home(w,c,StRuler))b=c;const PlaceKindPlan p=plan_area_void(w,e.ops,area_of(b));CHECK(!p.why);if(p.why || !live_plan(w,e,p))break;CHECK(!late_replay(w,e));}
        unsigned last=0;for(unsigned c=1;c<=LastCity;c=next_city(c))if(base_at(w,c) && base_force(w,c)==1)last=c;
        const LateShot raw=late_shot(w);const EditSet was=e;const auto state=late_state();CHECK(plan_area_void(w,e.ops,area_of(last)).why==PlaceLastCity);
        const PlaceKindPlan p=plan_area_void(w,e.ops,area_of(last),true);if(p.why)printf("the last city %u stays: %u\n",last,p.why);CHECK(!p.why && late_shot(w).bytes==raw.bytes);
        CHECK(live_plan(w,e,p) && !force_alive(w,1) && force_alive(w,nf) && force_alive(w,2) && !base_at(w,last) && base_force(w,4)==nf && base_force(w,9)==nf);
        size_t end=e.ops.size(),first=first_deferred(e);for(size_t i=0;i<e.ops.size();++i)if(e.ops[i].kind==OpKind::ForceDisband)end=i;
        CHECK(end+1<first && e.ops[end+1].kind==OpKind::BaseVoid && e.ops[end+1].a==last);
        const unsigned n=late_replay(w,e);if(n)printf("fall after a new force: %u differ\n",n);CHECK(!n);(void)was;(void)state;
        // an officer who waits in front of it: the two still go before the map does; a 멸망 of another force does not
        LateHold hold2;Fake g;World x;late_world(g,x);Split k=split_of(x,e);CHECK(k.ends.size()==1 && k.ends[0]==end);k.officer=0;CHECK(!k.later(e.ops[end],end) && !k.later(e.ops[end+1],end+1));
        EditSet other;other.ops={{OpKind::ForceDisband,2,0,0},base_void_op(1,8,1)};CHECK(split_of(x,other).ends.empty());
    }
}
static void test_void_after_force() {
    LateHold hold;Fake f;World w;late_world(f,w);EditSet e;late_state().reset();
    // the player's file: a corps, then a force of his own, a city and officers for it, its corps and the corps' leader
    for(const Op &o:{Op{OpKind::PersonMove,104,2,4},Op{OpKind::NewForce,109,4,0}})CHECK(live_op(w,e,o));
    const unsigned nf=base_force(w,4);CHECK(nf && force_alive(w,nf) && late_state() && late_state()->made.size()==1);
    for(const Op &o:{Op{OpKind::BaseOwner,9,nf,0},Op{OpKind::PersonMove,110,nf,9},Op{OpKind::PersonMove,118,nf,9},Op{OpKind::CorpsNew,nf,118,9},Op{OpKind::CorpsLeader,nf,2,110},Op{OpKind::BaseFieldSet,6,BaseFieldGold,500}}) {const bool done=live_op(w,e,o);if(!done)printf("not done: %s %u %u %u\n",op_word(o.kind),o.a,o.b,o.c);CHECK(done);}
    CHECK(!late_replay(w,e));
    const auto area_of=[&](unsigned b){for(unsigned a=1;a<=MaxArea;++a)if(area_at(w,a) && building_on(w,field<uint16_t>(area_at(w,a),off::AreaCenter))==b)return a;return 0u;};
    const auto gone=[&](unsigned b) {
        const LateShot raw=late_shot(w);const EditSet was=e;const auto state=late_state();const PlaceKindPlan p=plan_area_void(w,e.ops,area_of(b));if(p.why)printf("city %u stays: %u\n",b,p.why);CHECK(!p.why);
        CHECK(late_shot(w).bytes==raw.bytes && late_shot(w).owners==raw.owners && base_at(w,b));   // planning leaves the world alone
        CHECK(live_plan(w,e,p) && !base_at(w,b));
        const size_t split=first_deferred(e);bool front=false;for(size_t i=0;i<split;++i)front=front || (e.ops[i].kind==OpKind::BaseVoid && e.ops[i].a==b);CHECK(front);
        CHECK(!late_replay(w,e));(void)was;(void)state;
    };
    gone(6);gone(3);   // no owner; a city with officers
    gone(8);           // another force's
    // a city set up after the new force goes again
    const auto build_city=[&](unsigned area) {const PlaceKindPlan p=plan_place_kind(w,e.ops,area,TerrainCity);if(p.why)printf("no city on %u: %u\n",area,p.why);CHECK(!p.why);if(p.why)return 0u;
        if(p.city>MaxBase) {found_city(w,p.city,p.heir);field<uint8_t>(test_new_city(p.city),BaseDead)=1;}CHECK(live_plan(w,e,p) && base_at(w,p.city) && !late_replay(w,e));return p.city;};
    gone(build_city(6));   // the number of a city that went, and a number of its own
    const unsigned own=build_city(5);CHECK(own!=0);gone(own);
    // baseid-130: a new place where a city stood goes too, without 되돌리기
    const auto place=[&](unsigned c) {const PlaceAddPlan p=plan_place_add(w,e.ops,c,TerrainTown,2,2);if(p.why)printf("no place at %u: %u\n",c,p.why);CHECK(!p.why);if(p.why)return 0u;
        for(const Op &o:p.ops)CHECK((o.kind==OpKind::AreaCreate?area_create(w,o,true)==AreaCreateOk:apply_map_op(w,o,false)) && e.put(o));return p.area;};
    const unsigned fresh=place(220*120+120);CHECK(fresh && !late_replay(w,e));
    {const unsigned n=build_city(fresh);CHECK(n!=0);PlaceKindPlan p=plan_place_kind(w,e.ops,fresh,TerrainTown);CHECK(!p.why && live_plan(w,e,p) && !late_replay(w,e));
     std::vector<uint8_t> first(HexCount,0xFF);CHECK(plan_place_remove(w,e.ops,fresh,first.data()).why==PlaceCityFirst);
     p=plan_area_void(w,e.ops,fresh);if(p.why)printf("place %u stays: %u\n",fresh,p.why);CHECK(!p.why && !p.gone && p.into);CHECK(live_plan(w,e,p));CHECK(!area_at(w,fresh));CHECK(!late_replay(w,e));
     CHECK(plan_area_void(w,e.ops,2).why);}
    // the seat of the new force stays, and says why
    CHECK(plan_area_void(w,e.ops,area_of(4)).why!=PlaceOk);
    // a file read again goes on where it was: the state is made by the replay
    {EditSet back;CHECK(parse(serialize(e),back));LateHold more;Fake g;World x;late_world(g,x);new_games(x,back);play(x,back);CHECK(late_state());
     const PlaceKindPlan p=plan_area_void(x,back.ops,300+7);CHECK(!p.why && live_plan(x,back,p) && !base_at(x,7) && !late_replay(x,back));}
}
// Any order of edits makes the world the screen shows: a random list of every who-and-where edit, new forces and cities taken away among them.
#ifndef LATE_RUNS
#define LATE_RUNS 120
#endif
static void test_any_order() {
    unsigned fall_no[64]={},falls=0,towns=0,voids=0,built=0,places=0,stray=0,late=0,refusals[64]={},wrong=0,done=0;
    unsigned from=1,to=LATE_RUNS;const unsigned more[2]={377,410};   // edui1228-30: lists that named a city built further down
#ifdef LATE_ONLY
    late_why=getenv("LATE_WHY")!=nullptr;
    if(const char *s=getenv("LATE_SEED")) {from=to=static_cast<unsigned>(atoi(s));late_tell=true;}else if(const char *n=getenv("LATE_TO"))to=static_cast<unsigned>(atoi(n));if(const char *n=getenv("LATE_FROM"))from=static_cast<unsigned>(atoi(n));
#endif
    for(unsigned run=from;run<=to+(from==1?2u:0u);++run) {
        const unsigned seed=run>to?more[run-to-1]:run;LateHold hold;Fake f;World w;late_world(f,w);EditSet e;late_state().reset();unsigned r=seed*2654435761u;
        const auto pick=[&](unsigned n){r^=r<<13;r^=r>>17;r^=r<<5;return r%n;};
        const auto force=[&]{unsigned v[MaxForce+1],n=0;for(unsigned i=1;i<=MaxForce;++i)if(force_alive(w,i))v[n++]=i;return n?v[pick(n)]:1u;};
        const auto who=[&]{return pick(6)?100+pick(23):pick(2)?10+pick(5):20+pick(5);};const auto where=[&]{return pick(8)?1+pick(9):52u;};
        std::string last;
        for(unsigned step=0;step<22;++step) {
            Op o{OpKind::PersonMove,who(),force(),where()};
            switch(pick(19)) {
            case 0:case 1:o={OpKind::NewForce,0,0,0};for(unsigned t=0;t<40 && !o.b;++t) {const unsigned n=who(),b=where();if(city_number(b) && new_force_allowed(w,n,b)) {o.a=n;o.b=b;}}break;
            case 2:o={OpKind::BaseOwner,where(),pick(4)?force():0u,0};break;
            case 3:o={OpKind::CorpsNew,force(),who(),where()};break;
            case 4:o={OpKind::CorpsLeader,force(),2,who()};break;
            case 5:o={OpKind::CorpsMerge,1+pick(8),0,0};break;
            case 6:o={OpKind::PersonCapture,who(),pick(2)?force():0u,where()};break;
            case 7:o={OpKind::PersonFree,who(),0,0};break;
            case 8:o={OpKind::ForceAbsorb,force(),force(),0};break;
            case 9:o={OpKind::GovernorSet,where(),who(),0};break;
            case 10:{unsigned b=pick(3)?1+pick(9):127-pick(3),a=0;for(unsigned x=1;x<=MaxArea && !a;++x)if(area_at(w,x) && building_on(w,field<uint16_t>(area_at(w,x),off::AreaCenter))==b)a=x;if(!a)continue;
                const PlaceKindPlan p=plan_area_void(w,e.ops,a,(e.ops.size()&1)==0 || pick(4)!=0);if(p.why && p.fall)++fall_no[p.why];falls+=!p.why && std::any_of(p.ops.begin(),p.ops.end(),[](const Op &z){return z.kind==OpKind::ForceDisband;});++refusals[p.why];if(late_why && p.why==PlaceAfterForce) {const std::shared_ptr<const LateState> s=late_state();PlaceKindPlan q;q.gone=b;q.heir=void_heir(w,b,a,base_force(w,b));const LatePlan l=plan_late_void(w,e.ops,{base_void_op(b,q.heir,a)},b,q.heir);printf("   seed %u city %u (heir %u) stays: refused %u/%u, differs %u/%u, state %d, ops now:\n",seed,b,q.heir,l.refused,l.base_refused,l.differs,l.base_differs,s?(int)s->made.size():-1);for(const Op &z:e.ops)if(structural_op(z.kind))printf("      %s %u %u %u\n",op_word(z.kind),z.a,z.b,z.c);}if(p.why)continue;CHECK(live_plan(w,e,p));++voids;late+=!p.list.empty();last="void "+std::to_string(b);continue;}
            case 11:o={OpKind::RulerMove,force(),where(),0};break;
            case 12:o={OpKind::PersonKill,who(),0,0};break;
            case 13:if(!pick(4)) {const unsigned a=pick(2)?5u:6u;const PlaceKindPlan p=plan_area_void(w,e.ops,a,pick(2)!=0);if(p.why || p.gate || p.drop)continue;CHECK(live_plan(w,e,p));++towns;last="original place gone";continue;}   // edui1228-30
                {const unsigned a=pick(2)?5u:6u,kind=pick(3)?TerrainCity:TerrainTown;const PlaceKindPlan p=plan_place_kind(w,e.ops,a,kind);if(p.why || p.drop || p.gate)continue;
                if(p.city>MaxBase && !test_new_city(p.city))found_city(w,p.city,p.heir);if(p.city>MaxBase)field<uint8_t>(test_new_city(p.city),BaseDead)=1;
                CHECK(live_plan(w,e,p));++built;last=kind==TerrainCity?"city built":"city made a town";continue;}
            case 14:case 15: {   // a new place, a city or a town on one, and away with one
                std::vector<unsigned> own;for(const Op &z:e.ops)if(z.kind==OpKind::AreaCreate && area_at(w,z.a))own.push_back(z.a);
                const unsigned what=pick(4);
                if(own.empty() || !what) {
                    const PlaceAddPlan p=plan_place_add(w,e.ops,220*(40+pick(90))+20+pick(180),TerrainTown,2,2);if(p.why)continue;
                    for(const Op &z:p.ops)CHECK((z.kind==OpKind::AreaCreate?area_create(w,z,true)==AreaCreateOk:apply_map_op(w,z,false)) && e.put(z));last="place made";
                } else {
                    const unsigned a=own[pick(static_cast<unsigned>(own.size()))];const bool city=area_kind_now(w,a)==TerrainCity;
                    const PlaceKindPlan p=what==1?plan_area_void(w,e.ops,a):plan_place_kind(w,e.ops,a,city?TerrainTown:TerrainCity);if(p.why || p.gate)continue;
                    if(p.city>MaxBase && !test_new_city(p.city))found_city(w,p.city,p.heir);if(p.city>MaxBase)field<uint8_t>(test_new_city(p.city),BaseDead)=1;
                    CHECK(live_plan(w,e,p));++places;last=what==1?"place gone":"place changed";
                }
                continue;}
            default:break;
            }
            if(op_valid(o) && live_op(w,e,o))last=op_word(o.kind);
            {unsigned lost=0;each_person(w,[&](unsigned n,uint8_t *p){const unsigned st=field<uint8_t>(p,off::PersonStatus);if(st>=StRuler && st<=StPlain && !person_force_of(w,p)) {++lost;if(late_tell)printf("   officer %u st %u serves corps %u, out of use, after %s %u %u %u\n",n,st,field<uint8_t>(p,off::PersonCorps),op_word(o.kind),o.a,o.b,o.c);}});for(unsigned b=1;b<=LastCity;b=next_base(b))if(base_at(w,b) && field<uint8_t>(base_at(w,b),off::BaseCorps) && !base_force(w,b)) {++lost;if(late_tell)printf("   base %u in corps %u, out of use, after %s %u %u %u\n",b,field<uint8_t>(base_at(w,b),off::BaseCorps),op_word(o.kind),o.a,o.b,o.c);}
            if(lost) {++stray;break;}}
        }
        ++done;if(const unsigned n=late_replay(w,e)) {++wrong;if(wrong<=12)printf("order seed %u: %u differ, %zu ops, last %s\n",seed,n,e.ops.size(),last.c_str());}
    }
    printf("any order: %u lists, %u voids (%u behind a new force), %u built, %u places changed, %u wrong; refused: after force %u, seat %u, last city %u, leader %u, no home %u, split %u\n",done,voids,late,built,places,wrong,refusals[PlaceAfterForce],refusals[PlaceForceSeat],refusals[PlaceLastCity],refusals[PlaceLeader],refusals[PlaceNoHome],refusals[PlaceSplit]);
    for(unsigned i=0;i<64;++i)if(fall_no[i])printf("   with fall refused %u: %u\n",i,fall_no[i]);
    printf("original towns gone %u, forces gone with their last city %u\n",towns,falls);CHECK(from>1 || (towns && falls));
    printf("lists with an officer in no force: %u\n",stray);CHECK(!wrong && !stray);
}
static void test_base_void() {
    AreaObjects keep;area_objects.clear();base_objects.clear();building_objects.clear();Fake f;World w;void_world(f,w);EditSet e;
    for(const Op &o:{base_void_op(1,2,0),base_void_op(52,1,4),base_found_op(46,2,5),base_stand_op(1,5),Op{OpKind::AreaVoid,4,1,2},area_kind_op(5,16,63,1)}) {
        CHECK(op_valid(o));EditSet t,back;CHECK(t.put(o) && parse(serialize(t),back) && back.ops.size()==1 && back.ops[0].kind==o.kind && back.ops[0].a==o.a && back.ops[0].b==o.b && back.ops[0].c==o.c);}
    CHECK(op_valid(base_void_op(47,2,0)) && op_valid(base_void_op(62,2,0)) && !op_valid(base_void_op(128,2,0)) && !op_valid(base_found_op(52,2,5)) && op_valid(base_found_op(127,2,5)) && !op_valid(base_void_op(2,2,0)) && !op_valid(base_found_op(47,2,5)) && !op_valid(base_stand_op(52,5)) && !op_valid({OpKind::AreaVoid,4,4,2}) && !op_valid(area_kind_op(5,16,9,1)));
    // refusals: the last city of force 1, a corps leader in the gate, no free number, tribe city
    CHECK(plan_place_kind(w,e.ops,1,TerrainTown).why==PlaceLastCity && plan_area_void(w,e.ops,1).why==PlaceLastCity);
    CHECK(plan_area_void(w,e.ops,4).why==PlaceLeader);
    {std::vector<Op> t={base_create_op(101,0,100,0,344)};CHECK(plan_place_kind(w,t,5,TerrainCity).why==PlaceCitiesFull);}
    CHECK( plan_place_kind(w,e.ops,1,TerrainCity).why==PlaceSame);
    {std::vector<Op> t={{OpKind::NewForce,30,3,1}};CHECK(plan_place_kind(w,t,2,TerrainTown).why==PlaceAfterForce);}
    {std::vector<Op> t={{OpKind::NewForce,30,1,1}};CHECK(!plan_place_kind(w,t,2,TerrainTown).why);}
    // city 2, the court of force 2: a town now; the ruler and his officers live in city 3, the town's area and the other one follow
    PlaceKindPlan p=plan_place_kind(w,e.ops,2,TerrainTown);CHECK(!p.why && p.gone==2 && p.heir==3 && p.ops.back().kind==OpKind::AreaKind);
    void_ops(w,e,p.ops);
    CHECK(!base_at(w,2) && !building_at(w,2) && area_kind_now(w,2)==15 && !ring_walls(w,2,kVoidCentre[2],16) && area_city(w,2)==3 && area_city(w,5)==3);
    for(unsigned n:{20u,21u})CHECK(field<uint16_t>(person_num(w,n),off::PersonHome)==3 && field<uint16_t>(person_num(w,n),off::PersonLocation)==3 && field<uint8_t>(person_num(w,n),off::PersonCorps)==3);
    CHECK(field<uint8_t>(person_num(w,20),off::PersonStatus)==StRuler && field<uint16_t>(base_at(w,3),off::BaseGovernor)==20 && !field<uint16_t>(hex_at(w,kVoidCentre[2]),off::HexFacility));
    {const std::vector<BaseLinks> l=compute_base_links(w,e.ops);CHECK(!l[2].to[0] && l[3].has(1) && l[1].has(3) && l[1].has(52) && !l[1].has(2) && !l[3].has(2));}
    // gate 52 is taken off the map once its leader is a plain officer: its people go to city 1, its cells too, its ground is open
    void_ops(w,e,{{OpKind::CorpsMerge,2,0,0}});CHECK(field<uint8_t>(person_num(w,11),off::PersonStatus)!=StViceroy && field<uint8_t>(base_at(w,52),off::BaseCorps)==1);
    p=plan_area_void(w,e.ops,4);CHECK(!p.why && p.gone==52 && p.heir==1 && p.into==1 && p.cells.size()==200);
    void_ops(w,e,p.ops);CHECK(!base_at(w,52) && !area_at(w,4) && !field<uint16_t>(area_slot(w,4),off::AreaTiles) && field<uint8_t>(hex_at(w,kVoidCentre[4]),off::HexTerrain)==1 && !area_loose_cells(w,1));
    {std::vector<Adjacency> a;std::vector<uint8_t> c;unsigned lost=0;write_adjacency(w,1,Adjacency{{2,4,0,0,0,0,0,0},0xFC});compute_links(w,e,a,c,&lost);CHECK(link_slot(a[1],4)<0 && link_slot(a[1],2)>=0);write_adjacency(w,1,Adjacency{});}
    for(unsigned n:{11u,14u})CHECK(field<uint16_t>(person_num(w,n),off::PersonHome)==1 && field<uint8_t>(person_num(w,n),off::PersonCorps)==1);
    // the town 5 becomes a city: number 2 stands there, of force 2, at the smallest size; then its centre moves
    p=plan_place_kind(w,e.ops,5,TerrainCity);CHECK(!p.why && p.city==2 && p.heir==3);void_ops(w,e,p.ops);
    CHECK(base_at(w,2) && base_force(w,2)==2 && building_on(w,kVoidCentre[5])==2 && area_city(w,5)==2 && area_city(w,2)==3 && ring_walls(w,5,kVoidCentre[5],16)==63 && field<uint8_t>(base_at(w,2),base_field(BaseFieldSize).offset)==1 && field<uint32_t>(base_at(w,2),off::BaseTroops)==FoundTroops);
    CHECK(free_city(w,e.ops)==101 && city_resettled(e.ops,2) && !city_resettled(e.ops,1));
    {const std::vector<BaseLinks> l=compute_base_links(w,e.ops);CHECK(l[2].has(3) && l[3].has(2) && l[1].has(3) && !l[1].has(2));}
    {const unsigned to=hex_step(kVoidCentre[5],2);void_ops(w,e,{area_move_op(5,to,area_move_fill(w,5,to))});CHECK(building_on(w,to)==2);}
    void_ops(w,e,{{OpKind::PersonMove,21,2,2}});CHECK(field<uint16_t>(person_num(w,21),off::PersonHome)==2);
    // the file, then a new game (all structural ops, then the map) and a load (common data fresh, the save's bases, buildings and officers)
    EditSet back;unsigned skipped=9;CHECK(parse(serialize(e),back,&skipped) && !skipped && back.ops.size()==e.ops.size());
    {   AreaObjects more;Fake g;World x;void_world(g,x);
        const Counts s=apply_structure(x,back),m=apply_map(x,back,false);CHECK(!s.refused && !m.refused);const unsigned d=same_world(w,x);if(d)printf("base void new game differs %u\n",d);CHECK(!d);}
    {   AreaObjects more;Fake g;World x;void_world(g,x);
        for(unsigned b=1;b<=MaxBase;++b) {memcpy(base_slot(x,b)+0x2C,base_slot(w,b)+0x2C,0x90);memcpy(building_slot(x,b),building_slot(w,b),0x20);}
        for(unsigned n=1;n<=MaxPerson;++n)memcpy(person_num(x,n),person_num(w,n),0x100);
        for(unsigned a=1;a<=6;++a)field<uint8_t>(area_slot(x,a),off::AreaHomeBase)=field<uint8_t>(area_slot(w,a),off::AreaHomeBase);
        settle_homes(x,back.ops);const Counts m=apply_map(x,back,false);CHECK(!m.refused);const unsigned d=same_world(w,x);if(d)printf("base void load differs %u\n",d);CHECK(!d);}
    // map1223-61: a long run of one kind is one packed line, in the marker and in the scenario file; a short one stays plain; a cut line gives nothing
    {   EditSet s;OpPlaces seen;for(unsigned h=0;h<PackFrom+500;++h)CHECK(s.put_read({OpKind::Terrain,HexCount-1-h,1+h%14,0},seen));
        for(unsigned h=0;h<PackFrom-1;++h)CHECK(s.put_read({OpKind::HexArea,h,1+h*7%343,h%344},seen));
        for(unsigned h=0;h<PackFrom;++h)CHECK(s.put_read({OpKind::TerrainCell,h,0,terrain_shape::cell_word(static_cast<float>(h*13%9000),h*31%HexCount,false)},seen));
        const std::string text=serialize(s);size_t packs=0,plain=0;for(size_t at=text.find("\npack ");at!=std::string::npos;at=text.find("\npack ",at+1))++packs;for(size_t at=text.find("\nhexarea ");at!=std::string::npos;at=text.find("\nhexarea ",at+1))++plain;
        const auto same=[&](const std::vector<Op> &b){if(b.size()!=s.ops.size())return false;for(size_t i=0;i<b.size();++i)if(b[i].kind!=s.ops[i].kind || b[i].a!=s.ops[i].a || b[i].b!=s.ops[i].b || b[i].c!=s.ops[i].c)return false;return true;};
        EditSet packed;unsigned lost=9;CHECK(packs==2 && plain==PackFrom-1 && parse(text,packed,&lost) && !lost && same(packed.ops));
        Scenario from,to;from.base=4;from.edits=s;lost=9;CHECK(parse_scenario(serialize_scenario(from),to,&lost) && !lost && same(to.edits.ops));
        std::vector<Op> run;const size_t at=text.find("\npack ")+6,end=text.find('\n',at);const std::string line=text.substr(at,end-at);
        CHECK(unpack_ops(line,run) && run.size()==PackFrom+500 && !unpack_ops(line.substr(0,line.size()-9),run) && run.empty() && !unpack_ops("terrain 3",run) && !unpack_ops("nothing 3 AAAA",run));}
    // ships1226-19: reading a file gives the list put() gives op by op, whatever the kinds, repeated targets and sealed ops between them
    {   unsigned both=0,pushed=0,replaced=0,sealed=0,refused=0,wrong=0;for(int k=1;k<=OpKindLast;++k)if(map_level(static_cast<OpKind>(k)) && keyed(static_cast<OpKind>(k)))++both;
        CHECK(!both);uint32_t r=20261226;const auto roll=[&](uint32_t n) {r=r*1664525u+1013904223u;return (r>>8)%n;};
        for(unsigned round=0;round<400;++round) {EditSet a,b;OpPlaces at;const unsigned few=1+roll(round%2?6:60);
            for(unsigned n=0;n<600;++n) {const OpKind k=static_cast<OpKind>(1+roll(static_cast<uint32_t>(OpKindLast)));if(frozen_op(k) && roll(8))continue;
                const Op o{k,roll(few+1),roll(4),roll(12)};if(op_valid(o) && a.joins_tail(o))continue;const size_t was=a.ops.size();const bool x=a.put(o),y=b.put_read(o,at);
                if(x!=y)++wrong;if(!x)++refused;else if(frozen_op(k))++sealed;else if(a.ops.size()==was)++replaced;else ++pushed;}
            if(a.ops.size()!=b.ops.size())++wrong;else for(size_t i=0;i<a.ops.size();++i)if(a.ops[i].kind!=b.ops[i].kind || a.ops[i].a!=b.ops[i].a || a.ops[i].b!=b.ops[i].b || a.ops[i].c!=b.ops[i].c) {++wrong;break;}}
        printf("put_read: pushed %u, replaced %u, sealed %u, refused %u, wrong %u\n",pushed,replaced,sealed,refused,wrong);CHECK(!wrong && pushed>1000 && replaced>1000 && sealed>100 && refused>1000);}
    // edui1227-35: two values of one field side by side in a file stay two; typed ones are one
    {   EditSet typed,from_file;OpPlaces places;const Op first_value{OpKind::PersonFieldSet,10,2,200},second_value{OpKind::PersonFieldSet,10,2,55};CHECK(typed.put(first_value) && typed.put(second_value) && typed.ops.size()==1);CHECK(from_file.put_read(first_value,places) && from_file.put_read(second_value,places) && from_file.ops.size()==2);
        EditSet reread;unsigned unknown=0;CHECK(parse(serialize(from_file),reread,&unknown) && !unknown && reread.ops.size()==2 && reread.ops[0].c==200 && reread.ops[1].c==55);}
    // map1223-61: the lines of a new city are read before the city is made
    {   const auto made=extra_city;extra_city=nullptr;EditSet s;unsigned lost=9;CHECK(!city_number(127) && op_valid({OpKind::CityProvince,127,0,9}) && !op_valid({OpKind::CityProvince,52,0,9}) && !op_valid({OpKind::CityProvince,47,0,9}));
        CHECK(parse(std::string(FileHeader)+"\nbase 4\ncityprovince 127 0 9\npersoncapture 20 0 126\n",s,&lost) && !lost && s.ops.size()==2);extra_city=made;}
    // map1223-61: a map preset lifts every city and sets it down again: only cities whose lands touch know each other, whatever the heirs gathered
    {   AreaObjects more;Fake g;World x;void_world(g,x);for(unsigned a=1;a<=6;++a)write_adjacency(x,a,Adjacency{});
        write_adjacency(x,1,Adjacency{{2,0,0,0,0,0,0,0},0});write_adjacency(x,2,Adjacency{{1,3,0,0,0,0,0,0},0});write_adjacency(x,3,Adjacency{{2,0,0,0,0,0,0,0},0});
        const std::vector<Op> all={{OpKind::BaseVoid,1,2,BaseStays},{OpKind::BaseVoid,2,3,BaseStays},{OpKind::BaseVoid,3,1,BaseStays},{OpKind::BaseFound,1,3,1|BaseStays},{OpKind::BaseFound,2,1,2|BaseStays},{OpKind::BaseFound,3,1,3|BaseStays}};
        const std::vector<BaseLinks> l=compute_base_links(x,all);CHECK(l[1].has(2) && l[2].has(1) && l[2].has(3) && l[3].has(2) && !l[1].has(3) && !l[3].has(1));}
    // an empty city may always go; and the city that stands again may go again
    p=plan_place_kind(w,e.ops,5,TerrainGate);CHECK(!p.why && p.gone==2 && p.gate==62);
}
// baseid-33: joined and parted pairs stand in both lists, on top of what the cells make; eight are the most.
static void test_area_links() {
    AreaObjects keep;area_objects.clear();Fake f;World w;place_world(f,w);EditSet e;
    {   // siegepath1224-9 the neighbours of the bases by hand: both lists or neither, the other lists untouched, ten at most, a gate as a city
        CHECK(op_valid(base_link_op(3,1,true)) && base_link_op(3,1,true).a==(1u|3u<<16) && !op_valid({OpKind::BaseLink,3u|1u<<16,0,1}) && !op_valid({OpKind::BaseLink,2u|2u<<16,0,1}) && !op_valid({OpKind::BaseLink,1u|2u<<16,0,2}) && !op_valid({OpKind::BaseLink,1u|128u<<16,0,1}));
        CHECK(load_level(base_link_op(1,2,true)) && keyed(OpKind::BaseLink) && !map_level(OpKind::BaseLink) && links_bases({base_link_op(1,2,true)}) && !remakes_links({base_link_op(1,2,true)}));
        EditSet s,back;unsigned skipped=9;CHECK(s.put(base_link_op(1,3,true)) && s.put(base_link_op(3,1,false)) && s.ops.size()==1 && !s.ops[0].c);
        CHECK(serialize(s).find("baselink")!=std::string::npos && parse(serialize(s),back,&skipped) && !skipped && back.ops.size()==1 && back.ops[0].kind==OpKind::BaseLink && back.ops[0].a==s.ops[0].a);
        uint8_t held[3][BaseLinkMax];for(unsigned b=1;b<=3;++b)memcpy(held[b-1],base_at(w,b)+BaseAdjacent,BaseLinkMax);
        const auto lists=[&](std::initializer_list<uint8_t> x,std::initializer_list<uint8_t> y,std::initializer_list<uint8_t> z){unsigned b=0;for(const auto &l:{x,y,z}) {uint8_t *to=base_at(w,++b)+BaseAdjacent;memset(to,0,BaseLinkMax);std::copy(l.begin(),l.end(),to);}};
        lists({2},{1,3},{});   // 2 knows 3, 3 does not know 2: such a list of the original stays as it is
        {const std::vector<BaseLinks> l=compute_base_links(w,{base_link_op(1,3,true)});CHECK(l[1].has(2) && l[1].has(3) && l[3].has(1) && l[2].has(3) && !l[3].has(2));}
        {const std::vector<BaseLinks> l=compute_base_links(w,{base_link_op(1,2,false)});CHECK(!l[1].to[0] && !l[2].has(1) && l[2].to[0]==3);}
        lists({2,41,42,43,44,45,46,47,48,49},{1},{});
        {const std::vector<BaseLinks> l=compute_base_links(w,{base_link_op(1,3,true)});CHECK(!l[1].has(3) && !l[3].has(1));}   // ten already: on neither side
        {const std::vector<BaseLinks> l=compute_base_links(w,{base_link_op(1,3,true),base_link_op(1,2,false)});CHECK(l[1].has(3) && l[3].has(1) && !l[1].has(2) && !l[2].has(1));}   // the one taken out makes room
        lists({2},{1},{});if(base_at(w,52)) {const std::vector<BaseLinks> l=compute_base_links(w,{base_link_op(52,3,true)});CHECK(l[52].has(3) && l[3].has(52));}
        for(unsigned b=1;b<=3;++b)memcpy(base_at(w,b)+BaseAdjacent,held[b-1],BaseLinkMax);
        {EditSet v;CHECK(v.put(base_link_op(2,3,true)) && v.put(base_link_op(1,3,true)) && put_placed(v,{OpKind::BaseVoid,2,1,2}));unsigned left=0;for(const Op &o:v.ops)left+=o.kind==OpKind::BaseLink;CHECK(left==1);}   // the pairs of a base that goes, go
        {   // new gates are numbered without a gap when saved; a gate undone takes its pairs along
            std::vector<Op> t={base_create_op(64,0,100,0,344),base_link_op(64,3,true),base_link_op(63,3,true),base_link_op(1,3,false)};
            CHECK(compact_gates(t)==1 && t.size()==3 && t[1].kind==OpKind::BaseLink && t[1].a==(3u|62u<<16) && t[2].a==(1u|3u<<16));
            drop_gate_ops(t,62,2);CHECK(t.size()==1 && t[0].a==(1u|3u<<16));
        }
        CHECK(renumbered(base_link_op(3,62,true),[](unsigned a){return a;},[](unsigned b){return b==62?2u:b;}).a==(2u|3u<<16));
    }
    CHECK(op_valid(area_link_op(3,1,true)) && area_link_op(3,1,true).a==(1u|3u<<16) && !op_valid({OpKind::AreaLink,3u|1u<<16,0,1}) && !op_valid({OpKind::AreaLink,1u|2u<<16,0,2}) && !op_valid({OpKind::AreaLink,2u|2u<<16,0,1}));
    CHECK(load_level(area_link_op(1,2,true)) && keyed(OpKind::AreaLink) && !map_level(OpKind::AreaLink));
    auto links=[&]{std::vector<Adjacency> a;std::vector<uint8_t> c;unsigned lost=0;compute_links(w,e,a,c,&lost);for(unsigned i=1;i<=MaxArea;++i)if(c[i])write_adjacency(w,i,a[i]);return lost;};
    for(unsigned a:{1u,2u,3u})write_adjacency(w,a,Adjacency{});
    write_adjacency(w,1,Adjacency{{2,0,0,0,0,0,0,0},0xFE});write_adjacency(w,2,Adjacency{{1,0,0,0,0,0,0,0},0xFF});   // one side off, as one original pair is
    CHECK(!areas_linked(w,1,2) && !areas_linked(w,1,3));
    e.put(area_link_op(1,2,true));e.put(area_link_op(3,1,true));CHECK(!links() && areas_linked(w,1,2) && areas_linked(w,3,1) && read_adjacency(w,1).slot[0]==2 && read_adjacency(w,1).slot[1]==3);
    e.put(area_link_op(1,2,false));CHECK(e.ops.size()==2 && !links() && !areas_linked(w,1,2) && !read_adjacency(w,1).slot[0] && !read_adjacency(w,2).slot[0] && areas_linked(w,1,3));
    EditSet back;unsigned skipped=9;CHECK(parse(serialize(e),back,&skipped) && !skipped && back.ops.size()==2 && back.ops[0].a==e.ops[0].a && !back.ops[0].c);
    write_adjacency(w,2,Adjacency{{10,11,12,13,14,15,16,17},0xFF});CHECK(link_full(w,1,2)==2 && link_full(w,2,3)==2 && !link_full(w,1,3));
    e.ops={area_link_op(2,3,true)};CHECK(links()==1 && !areas_linked(w,2,3) && link_slot(read_adjacency(w,3),2)<0);   // all or nothing
}
static void test_place_add() {
    area_objects.clear();Fake f;World w;place_world(f,w);EditSet e;
    const unsigned town=220*100+100,gate=220*110+60,port=220*50+51;
    auto doit=[&](const std::vector<Op> &ops) {   // as live_place_ops does it in the session
        for(const Op &o:ops) {
            if(o.kind==OpKind::AreaCreate)CHECK(area_create(w,o,true)==AreaCreateOk);
            else if(o.kind!=OpKind::BaseCreate)CHECK(apply_map_op(w,o,false));
            CHECK(op_valid(o) && e.put(o));
        }
    };
    // a village of radius 2: 19 cells, numbers 344.., the home city of the source or the chosen one
    PlaceAddPlan p=plan_place_add(w,e.ops,town,TerrainTown,2,0);
    CHECK(!p.why && p.area==344 && p.source==2 && p.home==2 && p.cells.size()==19 && p.ops.size()==20 && p.ops[0].kind==OpKind::AreaCreate && p.ops.back().kind==OpKind::AreaBase);
    doit(p.ops);CHECK(area_kind_now(w,344)==15 && area_loose_cells(w,344)==0 && area_loose_cells(w,2)==0 && field<uint16_t>(area_at(w,344),off::AreaTiles)==19);
    CHECK(plan_place_add(w,e.ops,town,TerrainTown,2,0).why==PlaceCentre && plan_place_add(w,e.ops,town+1,TerrainGate,1,52).why==PlaceNoHome);
    // a gate: two walls in one line inside its area, the next free numbers, the original angle of that line
    p=plan_place_add(w,e.ops,gate,TerrainGate,1,1);
    CHECK(!p.why && p.area==345 && p.gate==62 && p.home==1 && p.walls==0x9 && p.angle==90 && p.ops.back().kind==OpKind::BaseCreate);
    doit(p.ops);CHECK(gate_centre(w,345) && ring_walls(w,345,gate)==0x9 && field<uint8_t>(area_at(w,345),off::AreaHomeBase)==1 && gate_number_of(e.ops,345)==62);
    // a gate made in the session moves and turns (its ground; the gate stands at the new game)
    {const Op mv=area_move_op(345,gate+1,1);CHECK(area_move_plan(w,mv,true).why==MoveOutside);}
    {const unsigned t=gate_turn_fill(w,345,1);const Op turn=gate_turn_op(345,1,30,t);CHECK(apply_map_op(w,turn,true) && e.put(turn) && ring_walls(w,345,gate)==0x12);}
    // a port needs water within four cells
    CHECK(plan_place_add(w,e.ops,220*70+70,TerrainPort,2,0).why==PlaceWater);
    p=plan_place_add(w,e.ops,port,TerrainPort,2,0);CHECK(!p.why && p.area==346);doit(p.ops);CHECK(area_kind_now(w,346)==18);
    // kinds: village -> port refused without water, port -> village -> port, village -> gate (63), the gate 345 -> village frees 62
    CHECK(plan_place_kind(w,e.ops,344,TerrainPort).why==PlaceWater && plan_place_kind(w,e.ops,344,TerrainTown).why==PlaceSame);
    for(unsigned kind:{TerrainTown,TerrainPort}) {PlaceKindPlan k=plan_place_kind(w,e.ops,346,kind);CHECK(!k.why && !k.gate && !k.drop);doit(k.ops);CHECK(area_kind_now(w,346)==kind);}
    {PlaceKindPlan k=plan_place_kind(w,e.ops,344,TerrainGate);CHECK(!k.why && k.gate==63 && !k.drop);doit(k.ops);CHECK(gate_centre(w,344) && ring_walls(w,344,town)==0x9);}
    for(const Op &o:place_name_ops(PlaceBase|62,L"갑"))e.put(o);
    for(const Op &o:place_name_ops(PlaceBase|63,L"을"))e.put(o);
    {PlaceKindPlan k=plan_place_kind(w,e.ops,345,TerrainTown);CHECK(!k.why && k.drop==62);drop_gate_ops(e.ops,62,2);doit(k.ops);CHECK(area_kind_now(w,345)==15 && !ring_walls(w,345,gate) && !gate_number_of(e.ops,345));}
    CHECK(free_new_gate(e.ops)==62);
    // an original village becomes a gate too; a city, an original gate and an ordinary area without a centre place do not change
    {PlaceKindPlan k=plan_place_kind(w,e.ops,2,TerrainGate);CHECK(!k.why && k.gate==62);}
    field<uint8_t>(hex_at(w,5000),off::HexTerrain)=17;CHECK(plan_place_kind(w,e.ops,2,TerrainTown).why==PlaceOriginal);
    field<uint8_t>(hex_at(w,5000),off::HexTerrain)=16;CHECK(plan_place_kind(w,e.ops,2,TerrainTown).why==PlaceOriginal);field<uint8_t>(hex_at(w,5000),off::HexTerrain)=15;
    // the saved file: numbers without a gap, the name goes along; text and back; a new game replays it to the same map
    EditSet file=e;CHECK(compact_gates(file.ops)==1 && gate_number_of(file.ops,344)==62 && file.find_keyed(OpKind::PlaceName,PlaceBase|62,0)->c==L'을' && !file.find_keyed(OpKind::PlaceName,PlaceBase|63,0) && !compact_gates(file.ops));
    EditSet back;unsigned skipped=9;CHECK(parse(serialize(file),back,&skipped) && !skipped && back.ops.size()==file.ops.size());
    {AreaObjects keep;area_objects.clear();Fake g;World x;place_world(g,x);
     for(const Op &o:back.ops)if(o.kind==OpKind::AreaCreate)CHECK(area_prepare(x,o,true)==AreaCreateOk);
     base_maker=&gate_made;const Counts c=apply_map(x,back,false);base_maker=nullptr;
     unsigned wrong=0;for(unsigned h=0;h<HexCount;++h)wrong+=field<uint8_t>(hex_at(w,h),off::HexTerrain)!=field<uint8_t>(hex_at(x,h),off::HexTerrain) || field<uint16_t>(hex_at(w,h),off::HexArea)!=field<uint16_t>(hex_at(x,h),off::HexArea);
     CHECK(!c.refused && !wrong);
     for(unsigned a=344;a<=346;++a)CHECK(field<uint16_t>(area_at(w,a),off::AreaCenter)==field<uint16_t>(area_at(x,a),off::AreaCenter) && field<uint16_t>(area_at(w,a),off::AreaTiles)==field<uint16_t>(area_at(x,a),off::AreaTiles) && field<uint8_t>(area_at(w,a),off::AreaHomeBase)==field<uint8_t>(area_at(x,a),off::AreaHomeBase));
     CHECK(building_on(x,town)==62);}
    // both areas stay in one piece: a place across a strip one cell wide takes the far end along or is refused
    {AreaObjects keep;area_objects.clear();Fake g;World x;place_world(g,x);std::vector<Op> none;
     for(unsigned h=0;h<HexCount;++h)if(field<uint16_t>(hex_at(x,h),off::HexArea)==2)field<uint16_t>(hex_at(x,h),off::HexArea)=1;
     for(unsigned i=0;i<20;++i)field<uint16_t>(hex_at(x,5000+i*220),off::HexArea)=2;   // a column; the centre is its end
     PlaceAddPlan q=plan_place_add(x,none,5000+17*220,TerrainTown,1,0);CHECK(!q.why && q.cells.size()==4);
     CHECK(plan_place_add(x,none,5000+6*220,TerrainTown,3,0).why==PlaceSplit);}
    CHECK(!op_valid(area_kind_op(344,16,0,1)) && !op_valid(area_kind_op(344,15,1,1)) && !op_valid(area_kind_op(344,17,64,1)) && !op_valid(area_kind_op(344,15,0,15)) && !op_valid(area_kind_op(500,15,0,1)));
    {std::vector<Op> all;for(unsigned n=62;n<=101;++n)all.push_back(base_create_op(n,0,n,0,344));CHECK(!free_new_gate(all) && plan_place_add(w,all,220*120+120,TerrainGate,1,0).why==PlaceGatesFull);}
}
// 이름 바꾸기·중심 옮기기 (local builds only, place_edit_model.h, baseid-17·18).
static unsigned terrain_of(const World &w,unsigned h) {return field<uint8_t>(hex_at(w,h),off::HexTerrain);}
static void put_place(const World &w,unsigned area,unsigned centre,unsigned kind,unsigned shape,unsigned building,unsigned type,bool stamp) {
    field<uint16_t>(area_at(w,area),off::AreaCenter)=static_cast<uint16_t>(centre);field<uint8_t>(hex_at(w,centre),off::HexTerrain)=static_cast<uint8_t>(kind);
    for(unsigned k=0;k<6;++k)if(shape>>k&1u)field<uint8_t>(hex_at(w,hex_step(centre,k)),off::HexTerrain)=static_cast<uint8_t>(kind);
    if(!building)return;
    field<uint16_t>(building_at(w,building),off::BuildingCell)=static_cast<uint16_t>(centre);field<uint8_t>(building_at(w,building),off::BuildingType)=static_cast<uint8_t>(type);
    if(stamp) {field<uint16_t>(hex_at(w,centre),off::HexFacility)=static_cast<uint16_t>(building);for(unsigned k=0;k<6;++k)if(kind!=TerrainGate || (shape>>k&1u))field<uint16_t>(hex_at(w,hex_step(centre,k)),off::HexFacility)=static_cast<uint16_t>(building);}   // a gate: centre and walls (332DB0)
}
static void test_place_edit() {
    Fake f;build(f);World w=f.world();
    // names: up to 4 / 3 characters in the name field with a reading of the same; a longer one runs on into the reading
    uint8_t *ar=area_at(w,2),*city=base_at(w,1);
    for(unsigned i=0;i<5;++i) {field<uint16_t>(ar,off::AreaName+i*2)=L'x';field<uint16_t>(ar,PlaceReading+i*2)=L'y';}
    for(unsigned i=0;i<10;++i)field<uint16_t>(city,PlaceReading+i*2)=L'y';
    EditSet s;for(const Op &o:place_name_ops(2,L"새이름다섯"))CHECK(s.put(o));
    for(const Op &o:place_name_ops(PlaceBase|1,L"한단성시"))CHECK(s.put(o));
    CHECK(s.ops.size()==6 && keyed(OpKind::PlaceName) && load_level(s.ops[0]) && !map_level(OpKind::PlaceName));
    {EditSet back;unsigned skipped=9;CHECK(parse(serialize(s),back,&skipped) && !skipped && back.ops.size()==6 && back.ops[4].a==(PlaceBase|1) && back.ops[1].c==s.ops[1].c);}
    for(const Op &o:s.ops)CHECK(apply_place_name(w,o));
    CHECK(place_name(w,2)==L"새이름다섯" && std::wstring(reinterpret_cast<const wchar_t *>(ar+off::AreaName))==L"새이름다섯" && field<uint16_t>(ar,PlaceReading+8)==0);   // map1223-28: the fifth character runs on
    CHECK(place_name(w,PlaceBase|1)==L"한단성시" && field<uint16_t>(city,PlaceReading)==0 && field<uint16_t>(city,PlaceReading+18)==0);   // four characters: the terminator is the reading's first unit
    // map1223-28: every length 1..8 on an area and a base, as the game reads it (start address to the terminator), nothing written past the two fields; back to
    // a short one through the pairs that empty the long one, live and from the file; 9 characters are cut to 8.
    for(uint32_t t:{2u,PlaceBase|1u}) {
        uint8_t *o=t==2u?ar:city;const unsigned at=place_name_at(t),all=place_name_bytes(t);const std::wstring full=L"론세스바예스고개길";
        const std::vector<uint8_t> before(o+at-2,o+at),after(o+at+all,o+at+all+2);EditSet file;size_t was=place_name(w,t).size();
        for(size_t n:{size_t(1),size_t(3),size_t(4),size_t(5),size_t(6),size_t(7),size_t(8),size_t(9),size_t(2),size_t(8),size_t(3)}) {
            const std::wstring want=full.substr(0,(std::min)(n,size_t(8)));
            for(const Op &p:place_name_ops(t,full.substr(0,n),was)) {CHECK(op_valid(p) && file.put(p) && apply_place_name(w,p));}
            CHECK(place_name(w,t)==want && std::wstring(reinterpret_cast<const wchar_t *>(o+at))==want);was=want.size();
            for(unsigned u=0;u<all;++u)o[at+u]=0xEE;   // the file alone writes the same name
            EditSet back;CHECK(parse(serialize(file),back));for(const Op &p:back.ops)CHECK(apply_place_name(w,p));
            CHECK(std::wstring(reinterpret_cast<const wchar_t *>(o+at))==want);
            if(n<=3)CHECK(std::wstring(reinterpret_cast<const wchar_t *>(o+PlaceReading))==want);   // a short name still has its reading
            CHECK(std::equal(before.begin(),before.end(),o+at-2) && std::equal(after.begin(),after.end(),o+at+all));
        }
    }
    CHECK(place_name_bytes(2)==20 && place_name_bytes(PlaceBase|1)==28);
    CHECK(op_valid({OpKind::PlaceName,PlaceBase|62,0,0}) && !op_valid({OpKind::PlaceName,PlaceBase|256,0,0}) && !op_valid({OpKind::PlaceName,501,0,0}) && op_valid({OpKind::PlaceName,2,3,0}) && !op_valid({OpKind::PlaceName,2,4,0}) && !op_valid({OpKind::PlaceName,0x20002,0,0}) && op_valid({OpKind::PlaceName,PlaceBase|61,1,0}));
    {EditSet one;for(const Op &o:place_name_ops(2,L"갑"))one.put(o);for(const Op &o:place_name_ops(2,L"을병"))one.put(o);CHECK(one.ops.size()==2 && one.ops[0].c==(L'을'|(static_cast<uint32_t>(L'병')<<16)));}   // keyed: a rename replaces
    // ---- village: within its area only, onto walkable ground; the old centre takes the ground of the cell it went to
    put_place(w,2,5000,TerrainTown,0,0,0,false);field<uint8_t>(hex_at(w,5002),off::HexTerrain)=5;
    CHECK(area_move_fill(w,2,5002)==5);
    const Op mv=area_move_op(2,5002,5);
    CHECK(op_valid(mv) && map_level(mv.kind) && !op_valid(area_move_op(2,5002,15)) && !op_valid(area_move_op(2,HexCount,1)) && !op_valid(area_move_op(501,5002,1)));
    CHECK(area_move_plan(w,area_move_op(2,50,1),true).why==MoveOutside && area_move_plan(w,area_move_op(2,5000,1),true).why==MoveSame);
    CHECK(area_move_plan(w,area_move_op(3,5002,1),true).why==MoveNoCentre && area_move_plan(w,area_move_op(9,5002,1),true).why==MoveNoArea);
    field<uint8_t>(hex_at(w,5004),off::HexTerrain)=19;CHECK(area_move_plan(w,area_move_op(2,5004,1),true).why==MoveGround && area_move_fill(w,2,5004)==0);
    field<uint16_t>(hex_at(w,5006),off::HexFacility)=300;CHECK(area_move_plan(w,area_move_op(2,5006,1),true).why==MoveTaken && area_move_plan(w,area_move_op(2,5006,1),false).why==MoveOk);
    {std::vector<uint8_t> army(0x100,0);field<uint16_t>(army.data(),off::ArmyCell)=5008;uint8_t *slot=army.data();
     memcpy(f.root.data()+off::ArmyTable+8,&slot,8);CHECK(area_move_plan(w,area_move_op(2,5008,1),true).why==MoveTaken);memset(f.root.data()+off::ArmyTable+8,0,8);}
    // a session: paint, move, paint the old centre, move back, paint again; the replay on a fresh map ends the same
    EditSet e;
    auto live=[&](const Op &o){CHECK(apply_map_op(w,o,true));CHECK(e.put(o));};
    {Fake g;build(g);World x=g.world();put_place(x,2,5000,TerrainTown,0,0,0,false);
     put_place(w,2,5000,TerrainTown,0,0,0,false);field<uint8_t>(hex_at(w,5002),off::HexTerrain)=1;
     live({OpKind::Terrain,5002,5,0});
     live(area_move_op(2,5002,area_move_fill(w,2,5002)));
     CHECK(terrain_of(w,5002)==15 && terrain_of(w,5000)==5 && field<uint16_t>(area_at(w,2),off::AreaCenter)==5002);
     CHECK(!apply_map_op(w,{OpKind::Terrain,5002,1,0},true));   // the new centre is town ground now
     live({OpKind::Terrain,5000,8,0});
     live(area_move_op(2,5000,area_move_fill(w,2,5000)));
     live({OpKind::Terrain,5002,9,0});
     CHECK(e.ops.size()==5 && e.ops[0].kind==OpKind::Terrain && e.ops[0].b==5 && e.ops[4].b==9 && e.find(OpKind::Terrain,5002)==&e.ops[4]);
     live({OpKind::Terrain,5002,10,0});CHECK(e.ops.size()==5 && e.ops[4].b==10 && e.ops[0].b==5);   // after the last move: replaced in place
     CHECK(terrain_of(w,5000)==15 && terrain_of(w,5002)==10);
     {EditSet back;unsigned skipped=9;CHECK(parse(serialize(e),back,&skipped) && !skipped && back.ops.size()==5 && back.ops[1].kind==OpKind::AreaMove && back.ops[1].c==5);}
     Counts c=apply_map(x,e,false);CHECK(c.applied==5 && !c.refused);
     CHECK(terrain_of(x,5000)==15 && terrain_of(x,5002)==10 && field<uint16_t>(area_at(x,2),off::AreaCenter)==5000);
     CHECK(e.remove(OpKind::Terrain,5002) && e.ops.size()==4 && e.ops[0].b==5);}   // 되돌리기 takes the latest
    // ---- city: the seven cells move together; the building cell follows; the session stamps the building id
    put_place(w,2,20000,TerrainCity,0x3F,1,1,true);
    const unsigned to=20001;
    CHECK(area_move_plan(w,area_move_op(2,220+50,1),true).why==MoveOutside);   // a ring cell in area 1
    const Op cm=area_move_op(2,to,area_move_fill(w,2,to));
    {const AreaMovePlan p=area_move_plan(w,cm,true);CHECK(p.why==MoveOk && p.kind==TerrainCity && p.building==1 && p.from.size()==7 && p.to.size()==7 && p.stamp_to.size()==7 && cm.c==1);}
    CHECK(apply_map_op(w,cm,true));
    CHECK(field<uint16_t>(building_at(w,1),off::BuildingCell)==to && field<uint16_t>(area_at(w,2),off::AreaCenter)==to);
    for(unsigned k=0;k<6;++k) {const unsigned n=hex_step(to,k);CHECK(terrain_of(w,n)==16 && field<uint16_t>(hex_at(w,n),off::HexFacility)==1);}
    {unsigned left=0;for(unsigned k=0;k<6;++k) {const unsigned n=hex_step(20000,k);if(n==to || field<uint16_t>(hex_at(w,n),off::HexFacility))continue;CHECK(terrain_of(w,n)==1);++left;}CHECK(left==3);}
    {Fake g;build(g);World x=g.world();put_place(x,2,20000,TerrainCity,0x3F,1,1,false);   // a new game: no stamps before the rebuild
     CHECK(apply_map_op(x,cm,false) && field<uint16_t>(building_at(x,1),off::BuildingCell)==to && terrain_of(x,hex_step(to,2))==16);}
    {Fake g;build(g);World x=g.world();put_place(x,2,20000,TerrainCity,0x3F,1,1,false);   // a load: the save's building stands on the new cell
     field<uint16_t>(building_at(x,1),off::BuildingCell)=static_cast<uint16_t>(to);
     CHECK(area_move_plan(x,cm,true).why==MoveNoBuilding && apply_map_op(x,cm,false) && field<uint16_t>(area_at(x,2),off::AreaCenter)==to && terrain_of(x,hex_step(to,2))==16 && terrain_of(x,hex_step(20000,4))==1);}
    {Fake g;build(g);World x=g.world();put_place(x,2,20000,TerrainGate,0x9,62,2,true);   // a new gate moves too (base_create_check takes the moved cell at a load)
     CHECK(apply_map_op(x,area_move_op(2,20004,1),true) && field<uint16_t>(building_at(x,62),off::BuildingCell)==20004 && terrain_of(x,hex_step(20004,3))==17);}
    // two moves, then a load: the save's building stands where the second put it, so the first replays without one
    {Fake g;build(g);World x=g.world();put_place(x,2,20000,TerrainCity,0x3F,1,1,false);
     EditSet two;CHECK(two.put(area_move_op(2,20001,1)) && two.put(area_move_op(2,20002,1)) && two.ops.size()==2);
     Counts c=apply_map(x,two,false);CHECK(c.applied==2 && field<uint16_t>(building_at(x,1),off::BuildingCell)==20002);   // a new game
     Fake l;build(l);World y=l.world();put_place(y,2,20000,TerrainCity,0x3F,1,1,false);field<uint16_t>(building_at(y,1),off::BuildingCell)=20002;
     c=apply_map(y,two,false);CHECK(c.applied==2 && !c.refused && field<uint16_t>(area_at(y,2),off::AreaCenter)==20002);
     for(unsigned h=19500;h<20500;++h)CHECK(terrain_of(x,h)==terrain_of(y,h));}
    // ---- gate turn (baseid-23): walls by sixths; a sixth clockwise takes 60 degrees off. The ten original gates, angle mod 180:
    // {0,3} 90 (호관), {0,1,3,4} 60 (무관; 양평관 240), {0,2,3,5} 120 (검각), {1,2,4,5} 180 (백수관)
    CHECK(turn_walls(0x9,1)==0x12 && turn_walls(0x9,3)==0x9 && turn_walls(0x20,1)==0x1 && turn_walls(0x1B,1)==0x36 && turn_walls(0x1B,2)==0x2D);
    CHECK(turned_angle(60,1)%180==180%180 && turned_angle(60,2)%180==120 && turned_angle(90,3)==270 && turned_angle(30,5)==90 && turned_angle(0,1)==300);
    {Fake g;build(g);World x=g.world();put_place(x,2,30000,TerrainGate,0x9,52,2,true);field<uint16_t>(area_at(x,2),AreaDirection)=90;
     field<uint8_t>(hex_at(x,hex_step(30000,1)),off::HexTerrain)=5;   // the cell a clockwise sixth walls: its ground goes where the walls were
     CHECK(gate_centre(x,2) && !gate_centre(x,1) && gate_turn_fill(x,2,1)==5);
     const Op t=gate_turn_op(2,1,turned_angle(90,1),5);
     CHECK(op_valid(t) && map_level(t.kind) && frozen_op(t.kind) && map_level(OpKind::GateAngle) && !frozen_op(OpKind::GateAngle));
     CHECK(gate_turn_plan(x,1,1,true).why==MoveNoCentre && gate_turn_plan(x,2,0,true).why==MoveBadOp);
     const unsigned k2=hex_step(30000,2);
     field<uint16_t>(hex_at(x,k2),off::HexFacility)=300;CHECK(gate_turn_plan(x,2,2,true).why==MoveTaken && gate_turn_plan(x,2,2,false).why==MoveOk);field<uint16_t>(hex_at(x,k2),off::HexFacility)=0;
     field<uint8_t>(hex_at(x,k2),off::HexTerrain)=19;CHECK(gate_turn_plan(x,2,2,true).why==MoveGround);field<uint8_t>(hex_at(x,k2),off::HexTerrain)=1;
     field<uint16_t>(hex_at(x,k2),off::HexArea)=1;CHECK(gate_turn_plan(x,2,2,true).why==MoveOutside);field<uint16_t>(hex_at(x,k2),off::HexArea)=2;
     EditSet ge;
     CHECK(apply_map_op(x,t,true) && ge.put(t) && gate_angle(x,2)==30);
     for(unsigned k=0;k<6;++k)CHECK(terrain_of(x,hex_step(30000,k))==(k==1 || k==4?17u:k==0 || k==3?5u:1u));
     for(unsigned k=0;k<6;++k)CHECK(field<uint16_t>(hex_at(x,hex_step(30000,k)),off::HexFacility)==(k==1 || k==4?52u:0u));   // baseid-28: the walls carry the id, the open cells none
     CHECK(apply_map_op(x,gate_angle_op(2,45),true) && ge.put(gate_angle_op(2,45)) && gate_angle(x,2)==45);
     CHECK(apply_map_op(x,gate_angle_op(2,50),true) && ge.put(gate_angle_op(2,50)) && ge.ops.size()==2 && ge.ops[1].b==50);   // replaces the one after the last turn
     const Op t2=gate_turn_op(2,5,turned_angle(50,5),gate_turn_fill(x,2,5));
     CHECK(t2.c==5 && apply_map_op(x,t2,true) && ge.put(t2) && ge.ops.size()==3 && gate_angle(x,2)==110);
     CHECK(apply_map_op(x,gate_angle_op(2,10),true) && ge.put(gate_angle_op(2,10)) && ge.ops.size()==4 && ge.ops[1].b==50);   // after a turn: appended
     {EditSet back;unsigned skipped=9;CHECK(parse(serialize(ge),back,&skipped) && !skipped && back.ops.size()==4 && back.ops[2].kind==OpKind::GateTurn && back.ops[2].b==t2.b);}
     Fake r;build(r);World y=r.world();put_place(y,2,30000,TerrainGate,0x9,52,2,false);field<uint16_t>(area_at(y,2),AreaDirection)=90;
     field<uint8_t>(hex_at(y,hex_step(30000,1)),off::HexTerrain)=5;
     Counts c=apply_map(y,ge,false);CHECK(c.applied==4 && !c.refused && gate_angle(y,2)==10);
     for(unsigned k=0;k<6;++k)CHECK(terrain_of(y,hex_step(30000,k))==terrain_of(x,hex_step(30000,k)));
     CHECK(!op_valid(gate_turn_op(2,0,0,1)) && !op_valid(gate_turn_op(2,6,0,1)) && !op_valid(gate_turn_op(2,1,360,1)) && !op_valid(gate_turn_op(2,1,0,17)));
     CHECK(!op_valid(gate_angle_op(2,360)) && !op_valid(Op{OpKind::GateAngle,2,10,1}) && !apply_map_op(y,gate_angle_op(1,10),false));}
    // ---- gate: the walls keep their directions; the cells it leaves take the ground
    put_place(w,2,30000,TerrainGate,0x9,52,2,true);
    const Op gm=area_move_op(2,30004,area_move_fill(w,2,30004));
    CHECK(apply_map_op(w,gm,true) && field<uint16_t>(building_at(w,52),off::BuildingCell)==30004);
    for(unsigned k=0;k<6;++k) {CHECK(terrain_of(w,hex_step(30004,k))==(k==0 || k==3?17u:1u));CHECK(terrain_of(w,hex_step(30000,k))==1);CHECK(!field<uint16_t>(hex_at(w,hex_step(30000,k)),off::HexFacility));}
    CHECK(terrain_of(w,30004)==17 && terrain_of(w,30000)==1);
    for(unsigned k=0;k<6;++k)CHECK(field<uint16_t>(hex_at(w,hex_step(30004,k)),off::HexFacility)==(k==0 || k==3?52u:0u));   // baseid-28: the open cells beside a moved gate stay open
    CHECK(field<uint16_t>(hex_at(w,30004),off::HexFacility)==52 && !field<uint16_t>(hex_at(w,30000),off::HexFacility));
    // ---- port: only next to the water of its own area
    put_place(w,2,40000,TerrainPort,0,0,0,false);
    CHECK(area_move_plan(w,area_move_op(2,40002,1),true).why==MoveWater);
    field<uint8_t>(hex_at(w,hex_step(40002,1)),off::HexTerrain)=14;
    CHECK(area_move_plan(w,area_move_op(2,40002,1),true).why==MoveOk && apply_map_op(w,area_move_op(2,40002,1),true) && terrain_of(w,40002)==18 && terrain_of(w,40000)==1);
    // fixed directions: a ring cell off the map is HexCount, never another cell
    CHECK(hex_step(0,0)==HexCount && hex_step(0,1)==1 && hex_step(219,1)==HexCount && hex_step(HexCount,0)==HexCount);
}
// baseid-40: the start without the setup screens
static void test_direct_start() {
    start_model::Flow f;
    f.list_begin();CHECK(!f.ready() && f.list_end() && !f.list_end());   // ready inside the list handler: once, after it returned
    f.list_begin();CHECK(!f.list_end() && f.ready());                    // the item screen stood between: at once
    f.list_begin();f.ready();f.list_begin();CHECK(!f.list_end());        // a new list forgets the last one
    const auto at=[](const uint8_t *s,unsigned o){int v;memcpy(&v,s+o,4);return v;};
    uint8_t s[start_model::SettingsSize]{};
    start_model::scenario_settings(s,1,0,1,0);for(uint8_t b:s)CHECK(!b);
    start_model::scenario_settings(s,0,2,0x3F,0);CHECK(at(s,0x34)==1 && at(s,0x24)==2 && s[0x71]==1);
    uint8_t q[start_model::SettingsSize]{};start_model::scenario_settings(q,1,0,1,0x40000);CHECK(at(q,0x34)==1 && !at(q,0x24) && !q[0x71]);
}
// 영역 넓히기·떼어내기, 막다른 관문 (area_shape_model.h, baseid-63·64).
static void test_area_shape() {
    area_objects.clear();Fake f;build(f);const World w=f.world();
    for(unsigned a=1;a<=3;++a) {field<uint8_t>(area_slot(w,a),off::AreaInitBase)=2;field<uint16_t>(area_slot(w,a),off::AreaCenter)=0xFFFF;}
    // three bands of rows: area 1 above row 40, area 2 rows 40..49, area 3 below
    const auto at=[](unsigned col,unsigned row){return row*MapSide+col;};
    for(unsigned h=0;h<HexCount;++h)field<uint16_t>(hex_at(w,h),off::HexArea)=static_cast<uint16_t>(h/MapSide<40?1:h/MapSide<50?2:3);
    const unsigned mid=at(60,45);field<uint16_t>(area_slot(w,2),off::AreaCenter)=static_cast<uint16_t>(mid);field<uint8_t>(hex_at(w,mid),off::HexTerrain)=TerrainGate;
    for(unsigned a:{1u,3u}) {const unsigned c=at(60,a==1?20:70);field<uint16_t>(area_slot(w,a),off::AreaCenter)=static_cast<uint16_t>(c);field<uint8_t>(hex_at(w,c),off::HexTerrain)=TerrainTown;}
    // a line has no gaps and ends where it should
    for(const auto &p:{std::make_pair(at(3,3),at(90,41)),std::make_pair(at(200,200),at(7,150)),std::make_pair(mid,mid)}) {
        const std::vector<unsigned> l=hex_line(p.first,p.second);CHECK(l.front()==p.first && l.back()==p.second && l.size()==hex_distance(p.first,p.second)+1);
        for(size_t i=1;i<l.size();++i)CHECK(hex_distance(l[i-1],l[i])==1);
    }
    CHECK(hex_line(HexCount,0).empty());
    // growing: only land that joins on; one cell of radius 0 beyond the border, nothing two rows away
    CHECK(plan_area_grow(w,2,at(60,39),0).size()==1);CHECK(plan_area_grow(w,2,at(60,30),0).empty());CHECK(plan_area_grow(w,2,mid,0).empty());
    {const std::vector<Op> g=plan_area_grow(w,2,at(60,38),2);CHECK(!g.empty());
     for(const Op &o:g) {CHECK(o.kind==OpKind::HexArea && o.b==2 && touches_area(w,o.a,2));field<uint16_t>(hex_at(w,o.a),off::HexArea)=2;}   // applied in order: each one joins on
     for(const Op &o:g)field<uint16_t>(hex_at(w,o.a),off::HexArea)=1;}
    field<uint16_t>(hex_at(w,at(60,39)),off::HexFacility)=100;CHECK(plan_area_grow(w,2,at(60,39),0).empty());field<uint16_t>(hex_at(w,at(60,39)),off::HexFacility)=0;   // a building's cell stays
    CHECK(plan_area_grow(w,9,at(60,39),0).empty());
    // cutting: each cell to the neighbour it has most sides with; the centre and the inside without a neighbour stay
    {const std::vector<Op> c=plan_area_cut(w,2,at(60,40),0);CHECK(c.size()==1 && c[0].b==1);}
    {const std::vector<Op> c=plan_area_cut(w,2,at(60,49),1);CHECK(c.size()>=3);for(const Op &o:c)CHECK(o.b==3);}
    CHECK(plan_area_cut(w,2,mid,0).empty());CHECK(plan_area_cut(w,2,at(80,45),1).empty());
    // a gate that leads to two areas is a road, to one (cliffs, closed ground or water on the other side) it is not
    CHECK(gate_leads_to(w,2)==(std::vector<unsigned>{1,3}));CHECK(dead_gates(w).empty());
    for(unsigned terrain:{20u,22u,13u}) {
        for(unsigned col=0;col<MapSide;++col)for(unsigned row:{49u,50u})field<uint8_t>(hex_at(w,at(col,row)),off::HexTerrain)=static_cast<uint8_t>(terrain);
        const std::vector<DeadGate> d=dead_gates(w);CHECK(d.size()==1 && d[0].area==2 && d[0].leads==1);
    }
    for(unsigned col=0;col<MapSide;++col)for(unsigned row:{49u,50u})field<uint8_t>(hex_at(w,at(col,row)),off::HexTerrain)=1;
    CHECK(dead_gates(w).empty());
}
// The neighbour lists after edits (baseid-71: one walk over the map instead of one per edited cell): on random maps, two areas that touched at
// the start are neighbours afterwards exactly when they still touch, and two that touch only now are too while there is room.
static void test_adjacency_random() {
    unsigned seed=20261218;const auto rnd=[&](unsigned n){seed=seed*1664525u+1013904223u;return (seed>>8)%n;};
    for(unsigned round=0;round<6;++round) {
        area_objects.clear();Fake f;build(f);for(unsigned a=4;a<=24;++a)f.make(off::AreaTable,a,0x100);const World w=f.world();
        unsigned centre[25];for(unsigned a=1;a<=24;++a) {centre[a]=(20+((a-1)/6)*9+rnd(5))*MapSide+20+((a-1)%6)*9+rnd(5);field<uint8_t>(area_slot(w,a),off::AreaInitBase)=2;field<uint16_t>(area_slot(w,a),off::AreaCenter)=static_cast<uint16_t>(centre[a]);}
        for(unsigned h=0;h<HexCount;++h) {unsigned best=0,reach=8;for(unsigned a=1;a<=24;++a)if(const unsigned d=hex_distance(h,centre[a]);d<reach) {reach=d;best=a;}field<uint16_t>(hex_at(w,h),off::HexArea)=static_cast<uint16_t>(best);}
        const auto touching=[&]{std::vector<uint8_t> t(25*25,0);for(unsigned h=0;h<HexCount;++h)if(const unsigned a=cell_area(w,h)) {unsigned n[6];const unsigned c=hex_neighbors(h,n);for(unsigned k=0;k<c;++k)if(const unsigned b=cell_area(w,n[k]);b!=a)t[a*25+b]=1;}return t;};
        const std::vector<uint8_t> before=touching();
        std::vector<Adjacency> l(25);for(unsigned a=1;a<=24;++a) {l[a]=Adjacency{};for(unsigned b=1;b<=24;++b)if(before[a*25+b])link_set(l[a],b,true);write_adjacency(w,a,l[a]);}
        EditSet s;
        for(unsigned i=0;i<400;++i) {const unsigned h=centre[1+rnd(24)]+rnd(7)*MapSide+rnd(7)-3*MapSide-3,to=1+rnd(24),was=cell_area(w,h);
            if(!was || was==to || !area_cell_free(w,h) || s.find(OpKind::HexArea,h))continue;s.put({OpKind::HexArea,h,to,was});field<uint16_t>(hex_at(w,h),off::HexArea)=static_cast<uint16_t>(to);}
        const std::vector<uint8_t> after=touching();std::vector<Adjacency> out;std::vector<uint8_t> changed;unsigned dropped=0;
        compute_adjacency(w,s,out,changed,&dropped);unsigned wrong=0,extra=0;
        for(unsigned a=1;a<=24;++a) {const Adjacency now=changed[a]?out[a]:l[a];
            for(unsigned b=1;b<=24;++b)if(a!=b) {const bool is=link_on(now,b),was=link_on(l[a],b);if(was)wrong+=is!=(after[a*25+b]!=0);else if(!after[a*25+b])wrong+=is;else extra+=!is;}}
        CHECK(s.ops.size()>100);CHECK(wrong==0);CHECK(extra<=dropped*2+0u || !dropped);
        if(!dropped)for(unsigned a=1;a<=24;++a) {unsigned n=0;for(unsigned b=1;b<=24;++b)n+=after[a*25+b];if(n<=8 && changed[a])for(unsigned b=1;b<=24;++b)if(after[a*25+b] && !before[a*25+b])CHECK(link_on(out[a],b));}
    }
}
// baseid-84: the sums of a city's areas; baseid-89·90: an officer sent to another force's city; baseid-86: edits taken to another scenario
static void test_sums_and_capture() {
    {const std::vector<uint32_t> s=share_total({10,20,30},120,9999);CHECK(s.size()==3 && s[0]+s[1]+s[2]==120 && s[0]<s[1] && s[1]<s[2]);}
    {const std::vector<uint32_t> s=share_total({0,0},7,9999);CHECK(s.size()==2 && s[0]+s[1]==7);}
    {const std::vector<uint32_t> s=share_total({90,10},1000,100);CHECK(s[0]<=100 && s[1]<=100);}
    Fake f;build(f);const World w=f.world();uint8_t *p=P(f,13),*q=P(f,12);
    field<uint8_t>(p,off::PersonPost)=5;field<uint8_t>(q,off::PersonPost)=6;
    CHECK(op_valid({OpKind::PersonCapture,13,0,2}) && op_valid({OpKind::PersonCapture,13,1,2}) && !op_valid({OpKind::PersonCapture,13,MaxForce+1,2}) && !op_valid({OpKind::PersonCapture,13,0,0}));
    CHECK(apply_structure_op(w,{OpKind::PersonCapture,13,0,2}));
    CHECK(field<uint8_t>(p,off::PersonStatus)==StCaptive && field<uint16_t>(p,off::PersonLocation)==2 && field<uint8_t>(p,off::PersonPost)==FreePost && field<uint8_t>(p,PersonTakenFrom)==1);
    CHECK(!apply_structure_op(w,{OpKind::PersonCapture,13,0,2}));                   // a prisoner already
    CHECK(!apply_structure_op(w,{OpKind::PersonCapture,12,0,1}));                   // his own force's city
    CHECK(apply_structure_op(w,{OpKind::PersonMove,13,2,2}) && field<uint8_t>(p,off::PersonStatus)==StPlain && person_force_of(w,p)==2 && !field<uint8_t>(p,PersonTakenFrom));
    CHECK(apply_structure_op(w,{OpKind::PersonMove,12,1,1}) && field<uint8_t>(q,off::PersonPost)==6);      // inside his force he keeps the post
    CHECK(apply_structure_op(w,{OpKind::PersonMove,12,2,2}) && field<uint8_t>(q,off::PersonPost)==FreePost);
    // baseid-91: of a force chosen: 재야, a prisoner again, the holder's own officer; never the holder's own force, a ruler or a dead one
    CHECK(apply_structure_op(w,{OpKind::PersonFree,13,0,0}) && !apply_structure_op(w,{OpKind::PersonCapture,13,0,2}) && !apply_structure_op(w,{OpKind::PersonCapture,13,2,2}));
    CHECK(apply_structure_op(w,{OpKind::PersonCapture,13,1,2}) && field<uint8_t>(p,off::PersonStatus)==StCaptive && corps_force(w,field<uint8_t>(p,off::PersonCorps))==1 && !person_force_of(w,p) && field<uint8_t>(p,off::PersonLoyalty)==90);
    CHECK(!apply_structure_op(w,{OpKind::PersonCapture,13,2,2}) && field<uint8_t>(p,off::PersonStatus)==StCaptive);
    CHECK(!settle_captives(w) && field<uint8_t>(p,off::PersonStatus)==StCaptive);
    CHECK(person_force_of(w,q)==2 && apply_structure_op(w,{OpKind::PersonCapture,12,1,2}) && corps_force(w,field<uint8_t>(q,off::PersonCorps))==1);
    CHECK(!apply_structure_op(w,{OpKind::PersonCapture,10,2,2}) && !apply_structure_op(w,{OpKind::PersonCapture,13,MaxForce,2}));
    {std::vector<Drop> drops;const std::vector<Op> o=fit_ops(w,{{OpKind::PersonCapture,13,9,2},{OpKind::PersonCapture,12,8,2}},{{9,10}},drops);CHECK(o.size()==1 && o[0].b==1 && drops.size()==1 && drops[0].why==DropForce);}
    EditSet s,back;s.put({OpKind::PersonCapture,13,0,2});unsigned skipped=9;CHECK(parse(serialize(s),back,&skipped) && !skipped && back.ops.size()==1 && back.ops[0].kind==OpKind::PersonCapture);
}
#ifndef NO_RUNTIME_LOG
// baseid-96: the audit's lines over a game: what the edits left, what is new, what stays, and a force that does nothing
static void test_follow() {
    Fake f;build(f);const World w=f.world();uint8_t *p=P(f,13),*q=P(f,14);
    audit::Follow a;std::vector<std::array<unsigned,3>> lines;
    const auto say=[&](unsigned e,unsigned x,unsigned y) {lines.push_back({e,x,y});};
    const auto hit=[&](unsigned rule,unsigned phase,unsigned id) {for(const auto &l:lines)if(l[0]==audit::EvHit && l[1]==(rule|(phase<<6)|(id<<8)))return true;return false;};
    const auto count=[&](unsigned e) {unsigned n=0;for(const auto &l:lines)n+=l[0]==e;return n;};
    field<uint16_t>(p,off::PersonSpouse)=12;                                         // one side only: the edit's own
    CHECK(a.due(70000));a.look(w,70000,say);
    CHECK(hit(audit::Spouse,audit::AtStart,13) && count(audit::EvMonth)==1 && count(audit::EvForce)==2 && !count(audit::EvIdle) && !a.due(70000) && !a.due(70009) && a.due(70010));
    lines.clear();const uint8_t post=field<uint8_t>(q,off::PersonStatus);field<uint8_t>(q,off::PersonStatus)=StGovernor;   // a governor of no base
    a.look(w,70010,say);CHECK(hit(audit::Governor,audit::New,14) && !hit(audit::Spouse,audit::New,13) && !count(audit::EvMonth));
    lines.clear();a.look(w,70020,say);a.look(w,70030,say);CHECK(!count(audit::EvHit));
    a.look(w,70040,say);CHECK(hit(audit::Governor,audit::Late,14) && !hit(audit::Spouse,audit::Late,13) && count(audit::EvHit)==1);
    lines.clear();field<uint8_t>(q,off::PersonStatus)=post;for(int d=70050;d<=70060;d+=10)a.look(w,d,say);   // put right, and wrong once more
    field<uint8_t>(q,off::PersonStatus)=StGovernor;for(int d=70070;d<=70090;d+=10)a.look(w,d,say);CHECK(!count(audit::EvHit));
    a.look(w,70100,say);CHECK(hit(audit::Governor,audit::Late,14) && count(audit::EvIdle)==2);               // both forces stood still for two months
    lines.clear();a.look(w,69000,say);CHECK(hit(audit::Spouse,audit::AtStart,13) && hit(audit::Governor,audit::AtStart,14));   // an earlier day: another game
    lines.clear();for(int d=69030;d<=69090;d+=30)a.look(w,d,say);CHECK(count(audit::EvIdle)==2);
    field<uint32_t>(base_at(w,2),off::BaseGold)+=5;lines.clear();a.look(w,69120,say);CHECK(!a.idle[2] && a.idle[1]);
    {   // a gate that falls keeps its corps, only its building changes hands (demo of 2026-12-19: 2 prisoners, 31 officers and 11 governors said to be wrong)
        Fake g;build(g);const World v=g.world();audit::Follow b;uint8_t *held=P(g,14);
        b.look(v,70000,say);field<uint8_t>(building_at(v,52),off::BuildingOwner)=2;CHECK(base_force(v,52)==1 && audit::holder(v,52)==2 && audit::holder(v,1)==1 && !audit::holder(v,53));
        field<uint8_t>(held,off::PersonStatus)=StCaptive;lines.clear();b.look(v,70010,say);
        CHECK(!hit(audit::Captive,audit::New,14) && !hit(audit::GateHome,audit::New,52) && hit(audit::ServeBase,audit::New,11));   // his own force does not hold him; the one who stayed is out of place
        field<uint8_t>(building_at(v,52),off::BuildingOwner)=1;lines.clear();b.look(v,70020,say);CHECK(hit(audit::Captive,audit::New,14));}
}
#endif
// te1222-52 (found by presets laid over edited scenarios): whose the land is after a preset's cities.
static void test_preset_land() {
    const auto plant=[](const World &w,EditSet &s,const std::vector<Op> &ops) {
        std::vector<uint8_t> ground(HexCount,0);std::vector<uint16_t> land(HexCount,0);
        for(unsigned h=0;h<HexCount;++h)if(uint8_t *x=hex_at(w,h)) {ground[h]=field<uint8_t>(x,off::HexTerrain);land[h]=field<uint16_t>(x,off::HexArea);}
        return plant_places(w,s,ops,{},ground,land,[](const Op &){return true;},false);
    };
    AreaObjects keep;
    {area_objects.clear();base_objects.clear();building_objects.clear();Fake g;World w;void_world(g,w);EditSet s;   // the preset makes city 2 a town and does not name area 5, a town of city 2 here
     std::vector<Op> ops=plan_place_kind(w,{},2,TerrainTown).ops;ops.erase(std::remove_if(ops.begin(),ops.end(),[](const Op &o){return o.kind==OpKind::AreaBase && o.a==5;}),ops.end());
     CHECK(!ops.empty() && area_city(w,5)==2);const Plant p=plant(w,s,ops);const Op *o=s.find(OpKind::AreaBase,5);
     CHECK(p.failed==PlantOk && !base_at(w,2) && area_city(w,5)==3 && o && o->b==3);}
    {area_objects.clear();base_objects.clear();building_objects.clear();Fake g;World w;void_world(g,w);EditSet s;   // an older place list says the area of a city that stands is another city's
     const Plant p=plant(w,s,{{OpKind::AreaBase,2,1,0},{OpKind::AreaBase,5,1,0}});
     CHECK(area_castle(w,2)==2 && p.failed==PlantOk && p.kept.size()==1 && !p.refused[0] && area_city(w,2)==2 && !s.find(OpKind::AreaBase,2) && area_city(w,5)==1 && s.find(OpKind::AreaBase,5));}
}
static void test_preset() {
    Fake f;build(f);const World w=f.world();
    // made where force 7 is officer 20's and force 9 is officer 10's, 30 is nobody's ruler here
    Scenario s;s.name=L"프리셋";s.base=3;s.rulers={{7,20},{9,10},{5,30}};
    const std::vector<Op> made={{OpKind::PersonFieldSet,13,1,99},{OpKind::PersonMove,13,9,2},{OpKind::BaseOwner,1,7,0},{OpKind::PersonMove,14,9,1},{OpKind::BaseOwner,2,5,0},{OpKind::ForceSet,7,ForceFieldColor,3},{OpKind::ForceDiplo,7,9|(1u<<8),40},
        {OpKind::CorpsMerge,2,0,0},{OpKind::Terrain,500,5,0},{OpKind::TraitDef,3,1,9}};
    for(const Op &o:made)CHECK(s.edits.put(o));
    Scenario back;CHECK(parse_scenario(serialize_scenario(s),back));CHECK(back.rulers==s.rulers && back.edits.ops.size()==s.edits.ops.size());
    CHECK(preset_ops(back.edits.ops,1u<<PresetData).size()==2 && preset_ops(back.edits.ops,1u<<PresetGround).size()==1 && preset_ops(back.edits.ops,1u<<PresetScene).size()==7 && preset_ops(back.edits.ops,15u).size()==made.size());
    std::vector<Drop> drops;const std::vector<Op> ops=fit_ops(w,back.edits.ops,back.rulers,drops);CHECK(drops.size()==2 && drops[0].why==DropForce && drops[1].why==DropCorps);   // the owner who rules nothing here, the corps number
    const auto find=[&](OpKind k,unsigned a)->const Op *{for(const Op &o:ops)if(o.kind==k && o.a==a)return &o;return nullptr;};
    const Op *a=find(OpKind::PersonMove,13),*b=find(OpKind::PersonMove,14),*c=find(OpKind::BaseOwner,1);
    CHECK(a && a->b==2 && a->c==2);                                                  // base 2 is held by force 2 here
    CHECK(b && b->b==2);                                                             // base 1 has just been given to officer 20's force
    CHECK(c && c->b==2 && find(OpKind::ForceSet,2) && find(OpKind::ForceDiplo,2) && (find(OpKind::ForceDiplo,2)->b&0xFFu)==1 && !find(OpKind::CorpsMerge,2));
    field<uint8_t>(base_at(w,2),off::BaseCorps)=0;                                   // an empty city here: he stays there as 재야
    const std::vector<Op> empty=fit_ops(w,{{OpKind::PersonMove,13,9,2}},{},drops);CHECK(drops.empty() && empty.size()==2 && empty[0].kind==OpKind::PersonFree && empty[1].kind==OpKind::PersonRevive && empty[1].b==2);
    // baseid-94: a city that is not here takes nobody, and the land of made or ended cities goes with them or not at all
    {const std::vector<Op> whole={base_found_op(46,1,2),{OpKind::AreaBase,2,46,0},{OpKind::PersonMove,13,1,46},{OpKind::PersonCapture,14,0,46},{OpKind::BaseFieldSet,46,BaseFieldGold,5},{OpKind::PersonFieldSet,13,1,90},{OpKind::AreaBase,3,2,0}};
     CHECK(builds_places(whole) && preset_ops(whole,1u<<PresetPlaces).size()==3 && preset_ops(whole,1u<<PresetData).size()==1 && preset_ops(whole,1u<<PresetScene).size()==3);
     const std::vector<Op> part=preset_ops(whole,15u&~(1u<<PresetPlaces)),left=fit_ops(w,part,{{1,10}},drops,&whole);
     CHECK(left.size()==1 && left[0].kind==OpKind::PersonFieldSet && drops.size()==3 && drops[0].why==DropBase && drops[0].op.a==13 && drops[2].op.kind==OpKind::BaseFieldSet);
     {const std::vector<Op> all=fit_ops(w,whole,{{1,10}},drops);CHECK(all.size()==whole.size() && drops.empty() && all[2].kind==OpKind::PersonMove && all[2].b==1);}   // with the city itself they all go
     CHECK(!builds_places({{OpKind::AreaBase,3,2,0}}) && preset_kind({OpKind::AreaBase,3,2,0})==PresetPlaces);
     CHECK(makes_base({base_create_op(101,0,100,0,344)},101) && !makes_base({base_create_op(101,0,100,0,344)},102));}
    // baseid-99: a city taken off and set up again moves with all it has where the one that takes over is another force's (or it is the only one); gone for good, its force ends first
    {Fake g;build(g);const World v=g.world();const std::vector<Op> there={{OpKind::BaseVoid,2,1,2},{OpKind::BaseFound,2,1,2}};
     const std::vector<Op> moved=fit_ops(v,there,{{1,10}},drops);
     CHECK(drops.empty() && moved.size()==2 && moved[0].c==(2|BaseStays) && moved[1].c==(2|BaseStays) && place_area(moved[0])==2 && op_valid(moved[0]) && op_valid(moved[1]));
     const std::vector<Op> twice=fit_ops(v,moved,{{1,10}},drops);CHECK(twice.size()==2 && twice[0].c==moved[0].c && twice[1].c==moved[1].c);                 // fitted once more: the same
     const std::vector<Op> gone=fit_ops(v,{{OpKind::BaseVoid,2,1,2}},{{1,10}},drops);
     CHECK(gone.size()==2 && gone[0].kind==OpKind::ForceDisband && gone[0].a==2 && gone[1].c==2 && drops.size()==1 && drops[0].why==DropLastCity);
     const std::vector<Op> other=fit_ops(v,{{OpKind::BaseVoid,2,1,2},{OpKind::NewForce,13,1,0},{OpKind::BaseFound,2,1,2}},{{1,10}},drops);CHECK(other.size()==4 && other[0].kind==OpKind::ForceDisband);   // set up after a new force: two steps of the game
     Scenario s2,b2;s2.base=3;for(const Op &o:moved)CHECK(s2.edits.put(o));CHECK(parse_scenario(serialize_scenario(s2),b2) && b2.edits.ops.size()==2 && b2.edits.ops[0].c==moved[0].c);}
    // ... and one post is one officer's in a force
    {Fake g;build(g);const World v=g.world();const auto post=[&](unsigned n)->uint8_t & {return field<uint8_t>(person_num(v,n),off::PersonPost);};
     post(14)=5;post(21)=5;CHECK(apply_person_field(v,{OpKind::PersonFieldSet,13,FieldPost,5}) && post(13)==5 && post(14)==FreePost && post(21)==5);}
    CHECK(serialize_scenario(Scenario{}).find("ruler")==std::string::npos);          // an ordinary file has no such line
    // te1222-34: the end of a tribe goes with the places, the end of another force with the scenario
    CHECK(preset_kind({OpKind::ForceExtinct,46,0,0})==PresetPlaces && preset_kind({OpKind::ForceExtinct,2,0,0})==PresetScene && preset_kind({OpKind::BaseVoid,47,1,2})==PresetPlaces && preset_kind({OpKind::Terrain,100,3,0})==PresetGround);
    {   // te1222-31: a number this scenario has given to another place already is changed everywhere in the preset; the same place keeps its number
        const std::vector<Op> now={base_create_op(62,0,100,0,344),base_found_op(127,1,2)},mine={base_create_op(62,0,200,0,345),{OpKind::GateFree,62,0,1},base_found_op(127,1,3),{OpKind::AreaBase,3,127,0},{OpKind::BaseFieldSet,127,BaseFieldGold,5}};
        *reinterpret_cast<uint8_t **>(f.root.data()+off::BuildingTable+126*8)=nullptr;   // no building of that number: free, as in the game
        const std::vector<Op> out=settle_numbers(w,now,mine);
        CHECK(out.size()==5 && new_base(out[0])==63 && out[1].a==63 && out[2].a==126 && out[3].b==126 && out[4].a==126 && out[2].b==1 && out[3].a==3);
        const std::vector<Op> same=settle_numbers(w,now,now);CHECK(same.size()==2 && new_base(same[0])==62 && same[1].a==127);
        {   // 126 is a building of the game: the next free number, as free_city gives
         uint8_t *&slot=*reinterpret_cast<uint8_t **>(f.root.data()+off::BuildingTable+126*8);uint8_t *&next=*reinterpret_cast<uint8_t **>(f.root.data()+off::BuildingTable+125*8);uint8_t *const was=next;
         slot=was;next=nullptr;CHECK(building_at(w,126) && settle_numbers(w,now,mine)[2].a==125);slot=nullptr;next=was;}
        CHECK(without_done_places(w,{{OpKind::Terrain,100,3,0}},{{OpKind::Terrain,100,3,0},{OpKind::Terrain,101,3,0}}).size()==1);
        const PlaceGroups g=place_groups(w,mine);CHECK(g.of[0] && g.of[0]==g.of[1] && g.of[2] && g.of[2]==g.of[3] && g.of[3]==g.of[4] && g.of[0]!=g.of[2]);}
}
// baseid-95: what an edit leaves behind, put right the way the game does it.
static void test_settle() {
    {   // map1224-68: the officers of another time come after the scenario is read: their seats stand till then, those of a number nobody has do not
        Fake f;build(f);World w=f.world();settle_world(w);unsigned b=0;for(unsigned i=1;i<=45 && !b;++i)if(base_force(w,i)==1)b=i;CHECK(b && !person_num(w,2010) && !person_num(w,2022) && !person_num(w,2500));
        uint16_t &adviser=field<uint16_t>(force_at(w,1),off::ForceAdvisor),&seat=field<uint16_t>(base_at(w,b),off::BaseGovernor);adviser=2022;seat=2010;settle_world(w);CHECK(adviser==2022 && seat==2010);
        adviser=2500;seat=2500;settle_world(w);CHECK(!adviser && seat!=2500);
        field<uint16_t>(force_at(w,1),off::ForceRuler)=2010;   // led by one who waits: what ends or splits his force waits with him, and so does everything behind it, but for a place that goes
        EditSet late;late.ops={{OpKind::PersonFieldSet,13,0,70},{OpKind::ForceDisband,1,0,0},{OpKind::PersonFieldSet,13,0,77},{OpKind::BaseVoid,3,0,0},{OpKind::TreasureOwner,5,0,2022}};
        Split k=split_of(w,late);CHECK(k.force==late.ops.size() && k.officer==1 && !k.later(late.ops[0],0) && k.later(late.ops[1],1) && k.later(late.ops[2],2) && !k.later(late.ops[3],3) && !k.later(late.ops[4],4));
        CHECK(op_waits(w,{OpKind::BaseOwner,b,2,0}) && op_waits(w,{OpKind::ForceAbsorb,2,1,0}) && op_waits(w,{OpKind::PersonFieldSet,2010,0,77}) && op_waits(w,{OpKind::GovernorSet,b,2022,0}) && !op_waits(w,{OpKind::PersonFieldSet,2500,0,77}) && !op_waits(w,{OpKind::ForceDisband,2,0,0}));
    }
    {   // the city of a 도독 taken away: his corps has no base and ends, he is a plain officer of the first corps
        Fake f;build(f);World w=f.world();CHECK(apply_structure_op(w,{OpKind::BaseOwner,52,2,0}));settle_world(w);
        CHECK(!corps_force(w,2) && field<uint8_t>(P(f,11),off::PersonStatus)!=StViceroy && field<uint8_t>(P(f,11),off::PersonCorps)==1 && field<uint16_t>(P(f,11),off::PersonHome)==1);
        CHECK(!settle_world(w).corps && !settle_world(w).seats);}   // nothing left to do
    {   // a 도독 who left: the officer whose post leads the most troops, then 통솔
        Fake f;build(f);World w=f.world();field<uint8_t>(P(f,14),0xEC)=40;field<uint8_t>(P(f,11),off::PersonCorps)=1;field<uint16_t>(P(f,11),off::PersonHome)=field<uint16_t>(P(f,11),off::PersonLocation)=1;
        settle_world(w);CHECK(field<uint16_t>(corps_at(w,2),off::CorpsLeader)==14 && field<uint8_t>(P(f,14),off::PersonStatus)==StViceroy && field<uint16_t>(base_at(w,52),off::BaseGovernor)==14 && field<uint8_t>(P(f,11),off::PersonStatus)!=StViceroy);}
    {   // an empty 태수 seat: the ruler who lives there first, then the longest in service, loyalty, 통솔
        Fake f;build(f);World w=f.world();field<uint16_t>(base_at(w,1),off::BaseGovernor)=0;settle_world(w);CHECK(field<uint16_t>(base_at(w,1),off::BaseGovernor)==10);}
    {   Fake f;build(f);World w=f.world();   // who is out on the march takes no seat
        field<uint16_t>(base_at(w,52),off::BaseGovernor)=0;field<uint16_t>(P(f,11),off::PersonLocation)=700;settle_seats(w);CHECK(field<uint16_t>(base_at(w,52),off::BaseGovernor)==14);}
    {   // spouses name each other, whichever side an op writes
        Fake f;build(f);World w=f.world();const auto mate=[&](unsigned n){return field<uint16_t>(P(f,n),off::PersonSpouse);};
        CHECK(apply_relation(w,{OpKind::PersonRelation,10,RelSpouse,20}) && mate(10)==20 && mate(20)==10);
        CHECK(apply_relation(w,{OpKind::PersonRelation,13,RelSpouse,20}) && mate(13)==20 && mate(20)==13 && !mate(10));
        CHECK(apply_relation(w,{OpKind::PersonRelation,20,RelSpouse,0}) && !mate(13) && !mate(20));}
    {   // the dead are in nobody's list; the sworn brothers left keep the eldest as their head, one alone is none
        Fake f;build(f);World w=f.world();for(unsigned n:{21u,13u,14u})field<uint16_t>(P(f,n),off::PersonSworn)=21;
        field<uint16_t>(P(f,13),off::PersonBirth)=170;field<uint16_t>(P(f,14),off::PersonBirth)=160;field<uint16_t>(P(f,12),off::PersonSpouse)=21;
        for(unsigned k=0;k<3;++k)field<uint16_t>(P(f,10),off::PersonLikes+k*2)=static_cast<uint16_t>(k==1?21:12+k);
        CHECK(apply_structure_op(w,{OpKind::PersonKill,21,0,0}));
        CHECK(field<uint16_t>(P(f,10),off::PersonLikes)==12 && field<uint16_t>(P(f,10),off::PersonLikes+2)==14 && !field<uint16_t>(P(f,10),off::PersonLikes+4) && !field<uint16_t>(P(f,12),off::PersonSpouse));
        CHECK(field<uint16_t>(P(f,13),off::PersonSworn)==14 && field<uint16_t>(P(f,14),off::PersonSworn)==14);
        CHECK(apply_structure_op(w,{OpKind::PersonKill,13,0,0}) && !field<uint16_t>(P(f,14),off::PersonSworn));}
    {   // baseid-105 필요 도시 수 in the share of the original map: 2 of 2 -> 4 of 4, 2 of 3 -> 3 of 4 and 2 of 2, 1 of 1 -> 2 of 2; no city left or none added: as it was
        CHECK(geo_fit_need(2,2,4)==4 && geo_fit_need(2,2,5)==5 && geo_fit_need(2,3,4)==3 && geo_fit_need(2,3,2)==2 && geo_fit_need(2,3,1)==1 && geo_fit_need(1,1,2)==2 && geo_fit_need(2,2,1)==1);
        CHECK(geo_fit_need(2,2,0)==2 && geo_fit_need(2,0,3)==2 && geo_fit_need(2,3,3)==2 && geo_fit_need(3,4,40)==GeoNeedMax);
        Fake f;build(f);World w=f.world();for(unsigned g=1;g<=MaxGeo;++g)f.make(GeoTable,g,0x100);for(unsigned s=0;s<=MaxState;++s)field<uint8_t>(f.make(StateTable,s,0x40),StateGeo)=static_cast<uint8_t>(s<=MaxGeo?s:0);
        for(unsigned b=1;b<FirstGate;++b)field<uint8_t>(base_slot(w,b),CityState)=static_cast<uint8_t>(b<=2?3:b<=5?1:b<=46?16:21);
        std::vector<GeoFit> g=geo_fit(w,{});CHECK(g[3].was==2 && g[3].now==2 && g[1].was==3 && g[16].now==41);
        g=geo_fit(w,{base_found_op(127,1,2),base_found_op(126,127,2),base_found_op(125,4,2)});CHECK(g[3].was==2 && g[3].now==4 && g[1].now==4);   // in the land of a new city too
        g=geo_fit(w,{{OpKind::BaseVoid,2,1,2},{OpKind::BaseFound,2,4,2}});CHECK(g[3].now==1 && g[1].now==4);                                    // a city moved into another 주
        g=geo_fit(w,{{OpKind::BaseVoid,47,4,2},base_found_op(127,48,2)});CHECK(g[1].now==3 && g[16].now==41);                                 // the tribes' 주 hold none
        CHECK(geo_need_chosen({{OpKind::GeoDef,3,GeoFieldNeed,2}},3) && !geo_need_chosen({{OpKind::GeoDef,3,GeoFieldLook,2}},3));
        // baseid-104, 121 the 주 of a city: one line a city, common data, not a tribe's, not a gate; the two 주 ask for what they hold now; a city made anew asks again
        CHECK(op_valid({OpKind::CityProvince,2,0,1}) && !op_valid({OpKind::CityProvince,FirstTribeCity,0,1}) && !op_valid({OpKind::CityProvince,52,0,1}) && !op_valid({OpKind::CityProvince,2,0,0}) && !op_valid({OpKind::CityProvince,2,0,MaxState+1}) && !op_valid({OpKind::CityProvince,2,1,1}));
        CHECK(keyed(OpKind::CityProvince) && load_level({OpKind::CityProvince,2,0,1}));
        g=geo_fit(w,{{OpKind::CityProvince,2,0,1}});CHECK(g[3].was==2 && g[3].now==1 && g[1].was==3 && g[1].now==4);
        CHECK(state_of(w,2)==3 && state_geo(w,3)==3 && state_with(w,3)==3 && state_cities(w,3)==std::vector<unsigned>({1,2}) && !state_of(w,52));
        EditSet s,back;unsigned skipped=9;CHECK(s.put({OpKind::CityProvince,2,0,1}) && s.put({OpKind::CityProvince,2,0,16}) && s.put({OpKind::CityProvince,3,0,16}) && s.ops.size()==2 && s.ops[0].c==16);
        CHECK(serialize(s).find("cityprovince 2 0 16")!=std::string::npos && parse(serialize(s),back,&skipped) && !skipped && back.ops.size()==2 && back.ops[0].kind==OpKind::CityProvince);
        CHECK(put_placed(s,{OpKind::BaseVoid,2,1,2}) && !s.find(OpKind::CityProvince,2) && s.find(OpKind::CityProvince,3));}
    {   // baseid-98 포위점령 예외: bit 0x40 of area +0x38 and no other bit
        Fake f;build(f);World w=f.world();uint8_t &flags=field<uint8_t>(area_at(w,1),0x38);flags=0x95;
        CHECK(op_valid({OpKind::AreaFieldSet,1,AreaFieldEdge,1}) && !op_valid({OpKind::AreaFieldSet,1,AreaFieldEdge,2}) && load_level({OpKind::AreaFieldSet,1,AreaFieldEdge,1}) && !read_area_field(w,1,AreaFieldEdge));
        CHECK(apply_area_field(w,{OpKind::AreaFieldSet,1,AreaFieldEdge,1}) && flags==0xD5 && read_area_field(w,1,AreaFieldEdge)==1);
        CHECK(apply_area_field(w,{OpKind::AreaFieldSet,1,AreaFieldEdge,0}) && flags==0x95 && !read_area_field(w,1,AreaFieldEdge));
        EditSet s,back;unsigned skipped=9;CHECK(s.put({OpKind::AreaFieldSet,1,AreaFieldEdge,1}) && s.put({OpKind::AreaFieldSet,1,AreaFieldPopulation,5}) && parse(serialize(s),back,&skipped) && !skipped && back.ops.size()==2);}
}
#include "scenario_editor_trait_text_checks.inl"
#include "scenario_editor_people_checks.inl"
#include "scenario_editor_extra_checks.inl"   // traits1227
#ifdef GUEST_ONLY
int main() {setvbuf(stdout,nullptr,_IONBF,0);test_scenario_guests();printf("%d checks, %d failures\n",checks,failures);return failures?1:0;}
#define main guest_other_main
#endif
#ifdef SEAT_ONLY
int main() {test_scenario_seat();printf("%d checks, %d failures\n",checks,failures);return failures?1:0;}
#define main other_main
#endif
#include "scenario_editor_force_checks.inl"
#include "scenario_editor_scenic_checks.inl"   // map1224-85
#include "scenario_editor_ship_checks.inl"   // ships1226
#include "scenario_editor_extreme_checks.inl"   // traits1227-6
#include "scenario_editor_tactic_checks.inl"   // traits1227-9
#ifdef FOLLOW_FILES
// docs/PUBLISH.md 1-4: the served file of a battle and the one that is to be served, as a save and its scenario: what hangs on the ground stays the save's, the rest is the new file's
static int follow_files(int count,char **file) {
    for(int i=1;i+1<count;i+=2) {
        Fake f;build(f);World w=f.world();EditSet s[2];
        for(unsigned k=0;k<2;++k) {
            FILE *h=nullptr;fopen_s(&h,file[i+k],"rb");CHECK(h!=nullptr);if(!h)return 1;std::string t;char part[4096];size_t n;while((n=fread(part,1,sizeof(part),h))!=0)t.append(part,n);fclose(h);
            unsigned skipped=0;Scenario one;CHECK(parse_scenario(t,one,&skipped) && !skipped);s[k]=one.edits;
        }
        using Row=std::tuple<unsigned,uint32_t,uint32_t,uint32_t>;const auto rows=[](const EditSet &e,bool ground) {std::vector<Row> v;for(const Op &o:e.ops)if(load_level(o) && ground_bound(o)==ground)v.push_back(Row(static_cast<unsigned>(o.kind),o.a,o.b,o.c));std::sort(v.begin(),v.end());return v;};
        EditSet live=s[0];const Followed r=follow_scenario(w,live,s[1]),again=follow_scenario(w,live,s[1]);
        CHECK(rows(live,true)==rows(s[r.ground?1:0],true));CHECK(rows(live,false)==rows(s[1],false));CHECK(!again.common && !again.no_place && live.ops.size()>1000);
        printf("%s: ground %s, %zu lines of the ground, %zu others, %u changed\n",file[i+1],r.ground?"the same":"new",rows(live,true).size(),rows(live,false).size(),r.common);
    }
    printf("%d checks, %d failures\n",checks,failures);return failures?1:0;
}
int main(int count,char **file) {return follow_files(count,file);}
#define main other_main
#endif
int main(int count,char **word) {setvbuf(stdout,nullptr,_IONBF,0);(void)count;(void)word;
#ifdef EXTRA_ONLY
    test_tactic_numbers();test_tactic_slots();test_tactic_moves();test_tactic_guests();test_extra_traits();test_extra_words();test_extra_moves();test_extra_follow();test_extreme_numbers();test_extreme_rows();test_extreme_files();test_extreme_match();printf("%d checks, %d failures\n",checks,failures);return failures?1:0;
#endif
#ifdef TRAIT_ONLY
    test_trait_order();test_readable_traits();test_given_traits_in_order();test_follow_ordered_traits();test_follow_scenario();test_newcomers();printf("%d checks, %d failures\n",checks,failures);return failures?1:0;
#endif
#ifdef SHIP_ONLY
    test_ships();test_form_numbers();test_river_rule();test_trait_show();printf("%d checks, %d failures\n",checks,failures);return failures?1:0;
#endif
#ifdef SCENIC_ONLY
    test_scenic();printf("%d checks, %d failures\n",checks,failures);return failures?1:0;
#endif
#ifdef PEOPLE_ONLY
    test_people_te1223();printf("%d checks, %d failures\n",checks,failures);return failures?1:0;
#endif
#ifdef LATE_ONLY
    test_original_places();test_fall_after_force();test_void_after_force();test_any_order();printf("%d checks, %d failures\n",checks,failures);return failures?1:0;
#else
    // edui1228-34: every test by name. No argument = all of them; "share <k> <n>" = every n-th from k, so n processes together run each test once ("times" prints the seconds of each).
    static const struct {const char *name;void(*run)();} All[]={
    {"test_ships",test_ships},{"test_form_numbers",test_form_numbers},{"test_river_rule",test_river_rule},{"test_trait_show",test_trait_show},{"test_face_breath",test_face_breath},{"test_scenic",test_scenic},
    {"test_trait_text",test_trait_text},{"test_people_te1223",test_people_te1223},{"test_extra_traits",test_extra_traits},{"test_extra_words",test_extra_words},
    {"test_extra_moves",test_extra_moves},{"test_extra_follow",test_extra_follow},{"test_tactic_numbers",test_tactic_numbers},{"test_tactic_slots",test_tactic_slots},
    {"test_tactic_moves",test_tactic_moves},{"test_tactic_guests",test_tactic_guests},{"test_extreme_numbers",test_extreme_numbers},{"test_extreme_rows",test_extreme_rows},
    {"test_extreme_files",test_extreme_files},{"test_extreme_match",test_extreme_match},{"test_area_shape",test_area_shape},{"test_adjacency_random",test_adjacency_random},
    {"test_sums_and_capture",test_sums_and_capture},
#ifndef NO_RUNTIME_LOG
    {"test_follow",test_follow},   // the audit is in diagnostic builds only
#endif
    {"test_preset",test_preset},{"test_preset_land",test_preset_land},{"test_direct_start",test_direct_start},{"test_settle",test_settle},{"test_area_create",test_area_create},
    {"test_base_create",test_base_create},{"test_place_add",test_place_add},
    {"test_place_shore",test_place_shore},{"test_place_remove",test_place_remove},{"test_area_links",test_area_links},{"test_gate_people",test_gate_people},
    {"test_void_after_force",test_void_after_force},{"test_any_order",test_any_order},{"test_tribe_void",test_tribe_void},{"test_original_places",test_original_places},
    {"test_fall_after_force",test_fall_after_force},{"test_remove_after_void",test_remove_after_void},{"test_gate_links",test_gate_links},{"test_homes",test_homes},
    {"test_new_cities",test_new_cities},{"test_city_added",test_city_added},{"test_gate_of_resettled_city",test_gate_of_resettled_city},{"test_base_void",test_base_void},
    {"test_place_edit",test_place_edit},{"test_follow_scenario",test_follow_scenario},{"test_text",test_text},
    {"test_geometry",test_geometry},{"test_map",test_map},{"test_disband",test_disband},{"test_absorb",test_absorb},{"test_corps_and_people",test_corps_and_people},
    {"test_base_owner",test_base_owner},{"test_walls",test_walls},{"test_scenario_file",test_scenario_file},{"test_fields_and_new_force",test_fields_and_new_force},
    {"test_tribe_rules",test_tribe_rules},{"test_tribe_settle",test_tribe_settle},{"test_numbers",test_numbers},{"test_people_v5",test_people_v5},{"test_definitions",test_definitions},
    {"test_transfer_and_brush",test_transfer_and_brush},{"test_search",test_search},{"test_v6",test_v6},{"test_geo",test_geo},{"test_v8",test_v8},{"test_v9",test_v9},
    {"test_force_edits",test_force_edits},{"test_v10",test_v10},{"test_corps_v11",test_corps_v11},{"test_posts_v11",test_posts_v11},{"test_corps_move_v11",test_corps_move_v11},
    {"test_local379",test_local379},
    };
    unsigned share=0,of=1;bool times=false;
    for(int i=1;i<count;++i){if(!strcmp(word[i],"times"))times=true;else if(!strcmp(word[i],"share")&&i+2<count){share=atoi(word[++i]);of=atoi(word[++i]);}else{printf("unknown word %s\n",word[i]);return 2;}}
    if(!of || share>=of){printf("no such share\n");return 2;}
    unsigned ran=0;for(unsigned i=0;i<std::size(All);++i)if(i%of==share){const auto t=std::chrono::steady_clock::now();const int before=checks;All[i].run();++ran;if(times)printf("%7lld ms %9d checks %s\n",static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-t).count()),checks-before,All[i].name);}
    printf("{\"fixture\":\"scenario_editor\",\"tests\":%u,\"of\":%zu,\"checks\":%d,\"failures\":%d}\n",ran,std::size(All),checks,failures);
    return failures?1:0;
#endif
}
