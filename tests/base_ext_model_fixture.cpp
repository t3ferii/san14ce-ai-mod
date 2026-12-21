// Checks src/base_ext_model.h (base number extension rules). Build: tools/build_base_ext_fixture.ps1 (MSVC) or
// g++ -std=c++17 -Wall -Wextra -Werror -Isrc tests/base_ext_model_fixture.cpp. Prints one JSON line, exit 0 when every check passes.
#include "../src/base_ext_model.h"
#include <cstdio>
using namespace base_ext;
static int fails=0,checks=0;
#define CHECK(x) do{++checks;if(!(x)){++fails;std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,#x);}}while(0)

int main() {
    Table t;
    // Off: the original split only.
    CHECK(t.of(1)==City && t.of(0x33)==City && t.of(0x34)==Gate && t.of(0x3D)==Gate && t.of(0x3E)==None && t.of(0)==None);
    CHECK(!t.add(62,City));                                  // cannot add while off
    CHECK(location_cap(t)==0x425);
    CHECK(decode_location(t,0x426).kind==None);              // nothing past the areas while off
    CHECK(clamp_area_owner(t,70)==0x33 && clamp_home(t,70)==0x3D);   // 242340's original clamps
    CHECK(home_kind(t,0x34).kind==Gate && home_kind(t,0x34).id==1 && home_kind(t,70).kind==City && home_kind(t,70).id==0);
    CHECK(lookup(t,70).how==Lookup::Original);
    // On.
    t.begin();
    CHECK(t.count(City)==51 && t.count(Gate)==10);
    CHECK(t.add(62,City) && t.add(63,Gate) && t.add(255,City));
    CHECK(!t.add(62,Gate) && !t.add(61,City) && !t.add(256,City) && !t.add(64,Troop));
    CHECK(t.is_ext(62) && !t.is_ext(61) && !t.is_ext(64) && t.last_used()==255);
    // Building split (233FF0 / 234570 / 2DAE00).
    CHECK(building_is_city(t,62) && building_is_gate(t,63) && !building_is_city(t,63));
    CHECK(!building_free_for_facility(t,62) && building_free_for_facility(t,64) && !building_free_for_facility(t,0) && !building_free_for_facility(t,0xBB9));
    // Table slots: gate n -> n-0x33.
    CHECK(city_slot(t,62)==62 && gate_slot(t,63)==63-0x33 && gate_slot(t,0x34)==1 && city_slot(t,63)==-1);
    CHECK(city_index_or0(t,62)==62 && city_index_or0(t,63)==0 && city_index_or0(t,0x34)==0 && city_index_or0(t,5)==5);
    CHECK(gate_index_or0(t,63-0x33)==63-0x33 && gate_index_or0(t,1)==1 && gate_index_or0(t,62-0x33)==0 && gate_index_or0(t,0)==0);
    // 32E3B0.
    CHECK(lookup(t,0).how==Lookup::CityZero);
    CHECK(lookup(t,62).how==Lookup::CitySlot && lookup(t,62).slot==62);
    CHECK(lookup(t,63).how==Lookup::GateSlot && lookup(t,63).slot==63-0x33);
    CHECK(lookup(t,20).how==Lookup::Original && lookup(t,64).how==Lookup::Original);
    // 22BF70.
    CHECK(home_kind(t,62).kind==City && home_kind(t,62).id==62);
    CHECK(home_kind(t,63).kind==Gate && home_kind(t,63).id==63-0x33);
    CHECK(home_kind(t,64).kind==City && home_kind(t,64).id==0);
    // +0xE4.
    CHECK(location_of_base(t,5)==5 && location_of_base(t,0x3D)==0x3D && location_of_base(t,62)==0x426 && location_of_base(t,255)==0x4E7 && location_of_base(t,64)==0);
    CHECK(decode_location(t,0x426).kind==City && decode_location(t,0x426).id==62);
    CHECK(decode_location(t,0x427).kind==Gate && decode_location(t,0x427).id==63);
    CHECK(decode_location(t,0x428).kind==None);              // 64 is not a base
    CHECK(decode_location(t,0x3E).kind==Troop && decode_location(t,0x3E).id==1 && decode_location(t,0x231).id==500);
    CHECK(decode_location(t,0x232).kind==Area && decode_location(t,0x232).id==1 && decode_location(t,0x425).id==500);
    CHECK(decode_location(t,0x35).kind==Gate && decode_location(t,0x35).id==0x35);
    CHECK(location_cap(t)==0x4E7);
    // 242340.
    CHECK(clamp_area_owner(t,62)==62 && clamp_area_owner(t,63)==0x33 && clamp_area_owner(t,-4)==0 && clamp_area_owner(t,7)==7);
    CHECK(clamp_home(t,63)==63 && clamp_home(t,64)==0x3D);
    CHECK(area_owner_is_city(t,62) && !area_owner_is_city(t,63) && area_owner_is_city(t,0x33) && area_owner_is_city(t,0));
    // 2AEC00 / 32D90.
    CHECK(distance_table_ok(1,61) && !distance_table_ok(1,62) && !distance_table_ok(0,5) && !distance_table_ok(62,62));
    CHECK(work_row_ok(61) && !work_row_ok(62));
    // Facilities in claimed slots move to the first free slot that is no base and not taken.
    {
        static bool taken[kBuildingSlots]{};
        taken[64]=true;taken[66]=true;
        const unsigned from[3]={62,66,63};
        unsigned to[3]{};
        CHECK(relocate_facilities(t,from,3,taken,to)==2);
        CHECK(to[0]==65 && to[1]==66 && to[2]==67);
    }
    // Record round trip and checks.
    {
        Record r{};
        r.no=62;r.kind=City;r.state=9;r.style=3;r.center=0xBD0F;r.adjacent[0]=18;r.adjacent[1]=63;
        r.max_gold=50000;r.max_food=100000;r.max_troops=150000;r.owner=7;r.gold=1200;r.food=34000;r.troops=21000;
        const char16_t nm[]=u"신성";for(int i=0;nm[i];++i)r.name[i]=nm[i];
        uint8_t buf[kRecordBytes]{};write_record(r,buf);
        Record b{};read_record(buf,b);
        CHECK(b.no==62 && b.kind==City && b.state==9 && b.style==3 && b.center==0xBD0F && b.adjacent[1]==63);
        CHECK(b.max_troops==150000 && b.owner==7 && b.food==34000 && b.name[0]==u'신' && b.name[1]==u'성' && b.name[2]==0);
        CHECK(check_record(r)==RecordError::Ok);
        Record g=r;g.kind=Gate;CHECK(check_record(g)==RecordError::GateValues);
        g.max_gold=g.max_food=g.gold=g.food=0;CHECK(check_record(g)==RecordError::Ok);
        Record bad=r;bad.no=61;CHECK(check_record(bad)==RecordError::Number);
        bad=r;bad.center=48400;CHECK(check_record(bad)==RecordError::Centre);
        bad=r;bad.owner=52;CHECK(check_record(bad)==RecordError::Owner);
    }
    // Block sizes for the grown allocation.
    CHECK(block_bytes(kCitySlots,kCityStride)==0x40+256u*0x168 && block_bytes(kGateSlots,kGateStride)==0x40+0xCDu*0xC0);
    // Separate extension blocks: pointer -> number.
    {
        const std::uintptr_t orig=0x10000008,ext=0x20000008;
        CHECK(number_of_city(orig,ext,orig+5*kCityStride)==5);
        CHECK(number_of_city(orig,ext,ext)==62 && number_of_city(orig,ext,ext+(kExtCount-1)*kCityStride)==255);
        CHECK(number_of_city(orig,0,orig+51*kCityStride)==51);                       // extension off: original formula
        CHECK(index_in_block(ext,kCityStride,kExtCount,ext+kExtCount*kCityStride)==-1);  // one past the end
        CHECK(index_in_block(ext,kCityStride,kExtCount,ext+4)==-1);                      // not an object start
        CHECK(gate_slot_of(orig,ext,orig+3*kGateStride)==3 && gate_slot_of(orig,ext,ext+kGateStride)==kExtGateSlotFirst+1);
        CHECK(kExtGateSlotFirst+kGateOffset==kFirstExt && kExtGateSlotFirst+kExtCount==kGateSlots);
        CHECK(number_of_city(ext,orig,orig)==62);                                   // extension block below the original still gives 62
        CHECK(number_of_city(ext,orig,ext+7*kCityStride)==7);
    }
    // Alive checks (235B60, 2355E0, 2359B0) and the fields for a new extension base.
    {
        CHECK(building_alive(1,100,1) && !building_alive(0,100,1) && !building_alive(1,kNoCell,1) && !building_alive(1,100,0));
        CHECK(!base_alive(0,true,0) && !base_alive(62,true,1) && !base_alive(62,false,0) && base_alive(62,true,0));
        AliveFields f{};
        CHECK(ext_alive_fields(62,false,500,f) && f.building==62 && f.flag69==0 && f.kind==1 && f.pos==500);
        CHECK(ext_alive_fields(255,true,1,f) && f.kind==2);
        CHECK(!ext_alive_fields(61,false,1,f) && !ext_alive_fields(256,false,1,f) && !ext_alive_fields(62,false,kNoCell,f));
        CHECK(base_alive(62,building_alive(f.building,f.pos,f.kind),f.flag69));
    }
    t.reset();
    CHECK(!t.on && t.of(62)==None && t.of(5)==City);
    std::printf("{\"fixture\":\"base_ext_model\",\"checks\":%d,\"fails\":%d}\n",checks,fails);
    return fails?1:0;
}
