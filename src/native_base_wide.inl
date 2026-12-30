// The original's gate range 52..61 widened by the new gates, 2026-12-18 (docs/BASE_EXT_CREATE.md 6-6, 10-1). Included by native_base_create.inl
// inside namespace base_ext_hooks. The original writes its gate range into its code in about 370 places; the list is
// src/base_ext_sites.inl, made by tools/base_ext_sites.py.
//  Read Range          "slot -> gate object" reads a longer copy of the gate table: the world object is allocated a little larger and the
//                      copy stands at its end. Slots 11..50 hold gate 0 (what the original answers for a slot past 10) until new gates are made.
//                      In from the moment such a world exists, before the game stores its pointer; never with a world of the original size.
//  Class Slot Limit    the range checks let n more numbers through, n = the new gates this game has (user 2026-12-18: up to 40). Only while
//                      there are any: 62 is an ordinary building number and officer place 62 is troop 1 in every other game.
//  Clamp Count Near Fill Ai   min(number,3Dh) and the arrays with one entry per base number (62 of them): longer ones of ours. While any new
//                      base, gate or city, stands.
//  City CityRange Style  baseid-42 (user 2026-12-18 「66칸 나눠 쓰기로 진행해」): "number -> city" reads our own table of 256 cities behind the gate
//                      table (a number that is no city holds city 0, as the original answers), the loops over all cities walk it, the 3D shape
//                      by city number is ours too; Owner: an area may be under a new city (baseid-45, the map's colours). While a new city stands: every other game runs the original's bytes.
//  the compares        native_base_checks.inl: "is this number a city / a base / a troop", at the same times.
//  the small tables    native_base_side.inl: tables of 52 cells the corps screens write to by city number, with City.
//  22F4A0 +7           troop -> number: the troop whose officer place is a new base's number answers 0, so the three functions that take a
//                      free troop (2D4C80 2D53F0 2DAFC0) pass it over, and the place means the base. One troop less for each new base.
// Numbers (user 2026-12-18 「66칸 나눠 쓰기로 진행해」): 62..127 are shared, gates from 62 up without a gap (at most 40), cities from 127 down.
static const char *const BaseWideOwner="scenario_editor_base_wide",*const BaseWorldOwner="scenario_editor_base_world";
constexpr unsigned kNewGates=sedit::LastNewGate-sedit::FirstNewBase+1,kWorldSize=0x87288,kGateRows=11+kNewGates,kCityRows=256,kOfficerRoomAt=kWorldSize+(kGateRows+kCityRows)*8,kOfficerSlots=1851+850,kWorldMore=(kGateRows+kCityRows+kOfficerSlots)*8;   // base_ext_sites.py: NEW, TABLE, CITIES
enum WideKind : unsigned char {Read,Range,Class,Slot,Limit,Clamp,Count,Near,Fill,Ai,City,CityRange,Style,Owner};
enum WideGroup : unsigned char {Tables,Gates,Bases,Cities,WideGroups};
struct WideSite {unsigned id,at;WideKind kind;unsigned char len;const char *before,*after;};
static const WideSite wide_sites[]={
#include "base_ext_sites.inl"
};
constexpr unsigned kWideSites=sizeof(wide_sites)/sizeof(wide_sites[0]);
static int wide_handles[kWideSites],world_handles[2];
static bool wide_listed;                     // every place is registered (and taken back until it is needed)
static Obj grown_block,wide_world;           // the block the larger allocation gave; the world that carries the longer table
using AllocFn=Obj(__fastcall *)(size_t);using WorldMakeFn=Obj(__fastcall *)(Obj);
static void (*world_grown)();                // native_officer_room.inl: the longer block is there, its constructor has not run
static AllocFn next_world_alloc;static WorldMakeFn next_world_make;
static bool group_in[WideGroups];             // what is in the game's code now
#include "native_base_checks.inl"
#include "native_base_side.inl"
constexpr unsigned kAllSites=kWideSites+kCheckSites+kSideSites;   // one numbering: wide_sites, check_sites, side_sites
static WideGroup group_of(const WideSite &s) {return s.kind<=Range?Tables:s.kind<=Limit?Gates:s.kind<=Ai?Bases:Cities;}
static WideGroup group_of(const CheckSite &s) {return s.ask==AskCity || s.ask==AskReport?Cities:Bases;}
// The new bytes of a place for n gates; the list holds them for kNewGates (and 0 where our own table's distance goes).
static void wide_bytes(const WideSite &s,unsigned n,uint8_t *out) {
    memcpy(out,s.after,s.len);
    const auto was=[&](unsigned i){return static_cast<uint8_t>(s.before[i]);};
    switch(s.kind) {
    case Class:case Slot:case Limit:out[s.len-1]=static_cast<uint8_t>(was(s.len-1)+n);break;                  // cmp r,9 / 3Ch / 3Dh / 3Eh
    case Near:case Ai:case Style:if(s.len==7) {                                                              // lea r,[our table]
        const void *to=s.kind==Near?static_cast<const void *>(data->per_base):s.kind==Ai?static_cast<const void *>(data->work):data->style;
        const int rel=static_cast<int>(static_cast<const uint8_t *>(to)-(image+GA(s.id)+s.at+7));memcpy(out+3,&rel,4);
    }break;
    default:break;
    }
}
static bool wide_expected(unsigned &bad) {
    for(bad=0;bad<kWideSites;++bad) {const WideSite &s=wide_sites[bad];if(!GA(s.id) || memcmp(image+GA(s.id)+s.at,s.before,s.len))return false;}
    for(unsigned i=0;i<kCheckSites;++i,++bad) {const CheckSite &s=check_sites[i];if(!GA(s.id) || memcmp(image+GA(s.id)+s.at,s.bytes,s.len))return false;}
    for(unsigned i=0;i<kSideSites;++i,++bad)if(!side_expected(i))return false;
    return true;
}
static unsigned site_at(unsigned i) {   // RVA of a place by its number, 0 = none
    constexpr unsigned sides=kWideSites+kCheckSites;
    if(i<kWideSites)return GA(wide_sites[i].id)+wide_sites[i].at;
    if(i<sides)return GA(check_sites[i-kWideSites].id)+check_sites[i-kWideSites].at;
    return i<kAllSites?GA(side_sites[i-sides].id)+side_sites[i-sides].at:0;
}
// Puts one group in or takes it out. All or none: a place another mod changed takes the group back out; `bad` = that place (kWideSites + i: a compare, then the small tables).
static bool wide_switch(WideGroup g,bool on,unsigned &bad) {
    constexpr unsigned all=kAllSites,sides=kWideSites+kCheckSites;bad=all;
    const auto mine=[&](unsigned i){return (i<kWideSites?group_of(wide_sites[i]):i<sides?group_of(check_sites[i-kWideSites]):Cities)==g;};
    const auto handle=[&](unsigned i){return i<kWideSites?wide_handles[i]:i<sides?check_handles[i-kWideSites]:side_handles[i-sides];};
    for(unsigned i=0;i<all && bad==all;++i)if(mine(i)) {
        if(!on) {layout->unhook(handle(i));continue;}
        const int r=layout->rehook(handle(i));
        if(r!=LAYOUT_REHOOK_DONE && r!=LAYOUT_REHOOK_ACTIVE)bad=i;
    }
    group_in[g]=on && bad==all;
    if(bad==all)return true;
    for(unsigned i=0;i<bad;++i)if(mine(i))layout->unhook(handle(i));
    return false;
}
static Obj &wide_slot(unsigned slot) {return *reinterpret_cast<Obj *>(wide_world+kWorldSize+slot*8);}
static Obj &wide_city(unsigned n) {return *reinterpret_cast<Obj *>(wide_world+kWorldSize+(kGateRows+n)*8);}
static Obj __fastcall hook_world_alloc(size_t bytes) {
    const Obj p=next_world_alloc(bytes==kWorldSize?bytes+kWorldMore:bytes);
    grown_block=bytes==kWorldSize?p:nullptr;
    if(grown_block && world_grown)world_grown();
    return p;
}
static Obj __fastcall hook_world_make(Obj world) {   // the original's constructor filled its own table; the world pointer is still empty
    const Obj r=next_world_make(world);
    if(!world || world!=grown_block || !wide_listed)return r;
    wide_world=world;
    for(unsigned i=0;i<kGateRows;++i)wide_slot(i)=pointer(world,sedit::off::GateTable+(i<11?i:0)*8);
    for(unsigned i=0;i<kCityRows;++i)wide_city(i)=pointer(world,sedit::off::CityTable+(i<sedit::FirstGate?i:0)*8);
    unsigned bad=0;
    if(!wide_switch(Tables,true,bad))wide_world=nullptr;
    editor_log("scenario_editor_base_world",wide_world?1:0,bad);
    return r;
}
// A world with the longer table is the current one.
static bool wide_ready() {return wide_listed && wide_world && wide_world==pointer(image,GA(GA_2780F60));}
// The new bases that stand: gates 62..61+gates, and the cities, object by number.
struct Standing {Obj gate[kNewGates]={};unsigned gates=0;Obj city[128]={};unsigned cities=0;};
// baseid-43: an edit session keeps Bases and Cities in from its start to the end of its world, cities or none (our tables answer as the original's
// then). The worker thread that draws the map's marks counts a force's cities all the time (1A2650 -> 2C7DF0 -> 22C410): were the walks switched
// while it is in one, it would begin in one table and look for the end of the other.
static bool wide_hold;
static unsigned wide_gates;                  // gates the bytes of group Gates are for
// Brings the game's code and our tables to what stands. 0 = done; 1 = a place was changed by another mod; 2 = a troop with one of the numbers is
// on the map (a save made with fewer bases); 3 = the new bytes were not taken. After 1..3 the original's bytes are in.
static unsigned wide_set(const Standing &s) {
    unsigned why=s.gates>kNewGates?3u:0u,bad=0,at=0;
    const bool cities=s.cities || wide_hold,any=s.gates || cities;
    for(unsigned n=sedit::FirstNewBase;n<=sedit::LastCity && !why;++n)if(n<sedit::FirstNewBase+s.gates || s.city[n]) {
        const Obj troop=pointer(wide_world,sedit::off::ArmyTable+(n-sedit::MaxBase)*8);
        if(troop && reinterpret_cast<int(__fastcall *)(Obj)>(image+GA(GA_331780))(troop)) {why=2;at=n;}
    }
    // what goes out, before the tables behind it change
    if(group_in[Cities] && (!cities || why))wide_switch(Cities,false,bad);
    if(group_in[Gates] && (s.gates!=wide_gates || why)) {wide_switch(Gates,false,bad);wide_gates=0;}
    if(group_in[Bases] && (!any || why))wide_switch(Bases,false,bad);
    const unsigned gates=why?0:s.gates;
    for(unsigned k=0;k<kNewGates;++k)wide_slot(11+k)=k<gates?s.gate[k]:wide_slot(0);
    for(unsigned n=0;n<256;++n) {
        const bool city=!why && n<128 && s.city[n],gate=n>=sedit::FirstNewBase && n<sedit::FirstNewBase+gates;
        if(n>=sedit::FirstGate)wide_city(n)=city?s.city[n]:wide_city(0);
        data->city[n]=n<sedit::FirstGate || city?0:2;data->known[n]=n<=sedit::MaxBase || city || gate?0:2;data->troop[n]=n>sedit::MaxBase && (city || gate)?2:0;
    }
    MemoryBarrier();
    if(any && !why && !group_in[Bases]) {
        memcpy(data->per_base,image+GA(GA_2781210),62*2);memset(data->per_base+62,0,sizeof(data->per_base)-62*2);
        if(!wide_switch(Bases,true,bad))why=1;
    }
    if(cities && !why && !group_in[Cities] && !wide_switch(Cities,true,bad))why=1;
    if(s.gates && !why && !group_in[Gates]) {
        for(unsigned i=0;i<kWideSites && !why;++i)if(group_of(wide_sites[i])==Gates) {
            uint8_t now[32];wide_bytes(wide_sites[i],s.gates,now);
            if(layout->hook_patch(wide_handles[i],now,wide_sites[i].len))why=3;
        }
        if(!why && !wide_switch(Gates,true,bad))why=1;
        if(!why)wide_gates=s.gates;
    }
    if(why==1)at=site_at(bad);
    if(why)fail_note::add("editor.gates","set why=%u at=%X",why,at);
    if(why)editor_log("scenario_editor_base_wide_failed",why|(s.gates<<8)|(s.cities<<16),at);
    if(why==1 || why==3) {wide_hold=false;wide_set(Standing{});}   // nothing stays half done
    data->wide=why?0:s.gates;
    return why;
}
static void install_wide() {
    unsigned bad=0,ok=0;
    if(layout->size<offsetof(San14LayoutApiV1,hook_patch)+sizeof(void *) || !layout->hook_bytes || !layout->rehook || !layout->unhook || !layout->hook_patch)return;
    if(pointer(image,GA(GA_2780F60)) || !GA(GA_335910) || !GA(GA_3F90E0) || !GA(GA_31C800) || !GA(GA_2781210) || !wide_expected(bad)) {
        fail_note::add("editor.gates","wide bad=%u early=%u",bad,pointer(image,GA(GA_2780F60))?1u:0u);editor_log("scenario_editor_base_wide_rejected",bad,pointer(image,GA(GA_2780F60))?1:0);return;}
    for(unsigned i=0;i<kWideSites;++i) {
        const WideSite &s=wide_sites[i];
        uint8_t now[32];wide_bytes(s,kNewGates,now);
        const int h=wide_handles[i]=layout->hook_bytes(BaseWideOwner,GA(s.id)+s.at,reinterpret_cast<const uint8_t *>(s.before),now,s.len,0);
        ok+=h>0 && layout->unhook(h)==LAYOUT_UNHOOK_REMOVED;
    }
    ok+=install_checks()+install_sides();
    wide_listed=ok==kAllSites;
    world_handles[0]=layout->hook_call(BaseWorldOwner,GA(GA_335910)+0x1C,GA(GA_3F90E0),reinterpret_cast<void *>(&hook_world_alloc),reinterpret_cast<void **>(&next_world_alloc),LAYOUT_ALL_OR_NONE);
    world_handles[1]=layout->hook_call(BaseWorldOwner,GA(GA_335910)+0x2E,GA(GA_31C800),reinterpret_cast<void *>(&hook_world_make),reinterpret_cast<void **>(&next_world_make),LAYOUT_ALL_OR_NONE);
    editor_log("scenario_editor_base_wide",ok|(kAllSites<<16),(world_handles[0]>0?1u:0u)|(world_handles[1]>0?2u:0u));
}
