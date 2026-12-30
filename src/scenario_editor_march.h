#pragma once
// te1222-39/40 (user 2026-12-23 「1차 인접선으로 진군로에 거점 넣는 우리 기능은 꼭 필요해. 안그러면 이상하게 진군하거든」): the bases beside the road
// (march_relay.h) for the attacking groups of the computer when SAN14_CombatAI.dll does not do it. The rules on who is a computer's army are
// those of the combat module (native_ai_core.inl computer_army): never the player's direct or delegated corps, the five tribes or a band.
#include "march_relay.h"
#include "scenario_editor_model.h"
namespace sedit {
constexpr unsigned TroopsKind=0x14,TroopsGoal=0x16,TroopsRoad=0x18,ArmyTroops=0x58,ArmyMen=0x16,ArmyLeader=0x12,ArmyGone=0x140;
// The original functions it asks: force of an army (22E690), are two forces enemies (2CC630), is it a castle's area (234020), the area an army left from (22BFE0), the cells of an army's own road to a cell, both ends in it (303EA0 -> 185710).
struct MarchAsk {
    unsigned (*force)(uint8_t *army);bool (*enemies)(unsigned a,unsigned b);bool (*castle)(uint8_t *area);unsigned (*origin)(const World &w,uint8_t *army);
    bool (*road)(uint8_t *army,unsigned to,std::vector<unsigned> &cells);
};
inline unsigned area_of_cell(const World &w,unsigned cell) {
    uint8_t *h=cell<HexCount?hex_at(w,cell):nullptr;const unsigned a=h?field<uint16_t>(h,off::HexArea):0u;
    return a && a<=march_relay::Areas && area_at(w,a)?a:0u;
}
inline unsigned area_of_base(const World &w,unsigned b) {uint8_t *o=b && base_at(w,b)?building_at(w,b):nullptr;return o?area_of_cell(w,field<uint16_t>(o,off::BuildingCell)):0u;}
struct MarchLand {
    const World &w;const MarchAsk &ask;unsigned own;
    unsigned next(unsigned a,unsigned i) const {
        uint8_t *o=area_at(w,a);return o && (field<uint8_t>(o,off::AreaAdjMask)>>i&1u)?field<uint16_t>(o,off::AreaAdjacent+i*2):0u;
    }
    bool castle(unsigned a) const {uint8_t *o=area_at(w,a);return o && ask.castle(o);}
    unsigned centre(unsigned a) const {uint8_t *o=area_at(w,a);return o?field<uint16_t>(o,off::AreaCenter):march_relay::NoHex;}
    int owner(unsigned a) const {const unsigned c=centre(a);uint8_t *h=c<HexCount?hex_at(w,c):nullptr;return h?field<uint8_t>(h,off::HexOwner):-1;}
    bool open(unsigned a) const {const int f=owner(a);return f>=0 && (!f || static_cast<unsigned>(f)==own || ask.enemies(own,static_cast<unsigned>(f)));}
    bool take(unsigned a) const {const int f=owner(a);return f>=0 && static_cast<unsigned>(f)!=own && (!f || ask.enemies(own,static_cast<unsigned>(f)));}
    // siegepath1224-7: what the choice of a road asks besides, as MissionLand of the combat module
    unsigned target=0;
    bool gate(unsigned a) const {return area_kind_now(w,a)==TerrainGate;}
    bool port(unsigned a) const {return area_kind_now(w,a)==TerrainPort;}
    bool mine(unsigned a) const {const int f=owner(a);return f>0 && static_cast<unsigned>(f)==own;}
    bool threat(unsigned a) const {
        const int f=owner(a);return f>0 && static_cast<unsigned>(f)!=target && f<46 && static_cast<unsigned>(f)!=own && (castle(a) || gate(a)) && ask.enemies(static_cast<unsigned>(f),own);
    }
    unsigned span(unsigned a,unsigned b) const {const unsigned x=centre(a),y=centre(b);return x<HexCount && y<HexCount?hex_distance(x,y):0u;}
    unsigned area(unsigned cell) const {return area_of_cell(w,cell);}
};
inline bool march_computer(const World &w,uint8_t *army,unsigned force) {
    if(field<uint8_t>(army,ArmyGone) || !force || force>=52 || (force>=46 && force<=50))return false;
    const unsigned leader=field<uint16_t>(army,ArmyLeader);if(leader>=4033 && leader<=4100 && force<=45)return false;   // a band follows its patron
    return field<uint8_t *>(w.root,off::WorldData) && force!=player_force(w);   // nobody's game (demo) = 0
}
// Once for a group and its goal: what the original took off its list is not put back. And the roads the groups took before (march_relay::share).
struct MarchState {march_relay::Seen seen[501];march_relay::Book roads;march_relay::Given given;};
inline int march_day(const World &w) {   // the calendar at world +871E8 +34: year u16, month, day
    const uint8_t *d=field<uint8_t *>(w.root,off::WorldData);if(!d)return 0;
    d+=0x34;return (static_cast<int>(d[0]|d[1]<<8)*12+d[2])*30+d[3];
}
inline unsigned march_relays(const World &w,uint8_t *troops,const MarchAsk &ask,MarchState &state,unsigned &group,unsigned &shortest,unsigned &next) {
    group=shortest=0;next=march_relay::NoHex;state.given={};
    if(!w.root || !troops)return 0;
    const unsigned kind=field<uint16_t>(troops,TroopsKind),goal=field<uint16_t>(troops,TroopsGoal);
    if(!march_relay::attack(kind))return 0;
    uint8_t *lead=nullptr;uint16_t men[10]={};unsigned count=0;
    for(unsigned i=1;i<=500;++i) {
        uint8_t *a=entry(w,off::ArmyTable,i);const unsigned id=a?field<uint16_t>(a,ArmyTroops):0u;
        if(!id || id>500 || entry(w,off::TroopsTable,id)!=troops || (count<10?men[count++]=field<uint16_t>(a,ArmyLeader):0u,field<uint16_t>(a,ArmyMen)<1000) || !march_computer(w,a,ask.force(a)))continue;
        if(!lead || field<uint16_t>(a,ArmyMen)>field<uint16_t>(lead,ArmyMen)) {lead=a;group=id;}
    }
    if(!lead || !goal || goal>LastCity || !base_at(w,goal))return 0;
    const unsigned own=ask.force(lead),holder=base_force(w,goal);
    if(!holder || !ask.enemies(own,holder))return 0;
    MarchLand land{w,ask,own};const unsigned to=area_of_base(w,goal);const int fort=land.owner(to);land.target=fort>0?static_cast<unsigned>(fort):0u;
    uint16_t road[march_relay::Slots];memcpy(road,troops+TroopsRoad,sizeof(road));unsigned added=0;
    const unsigned castle=field<uint16_t>(building_at(w,goal),off::BuildingCell),here=field<uint16_t>(lead,off::ArmyCell);
    const auto along=[&](unsigned cell) {   // the areas of the leading army's own road there, in order
        std::vector<unsigned> cells,areas;if(!ask.road(lead,cell,cells))return areas;
        for(const unsigned c:cells)if(const unsigned a=area_of_cell(w,c))if(std::find(areas.begin(),areas.end(),a)==areas.end())areas.push_back(a);
        return areas;
    };
    const auto reach=[&](unsigned c) {std::vector<unsigned> way;return c==here || ask.road(lead,c,way);};
    const int today=march_day(w);
    if(state.seen[group].fresh(w.root,today,goal,men,count)) {
        unsigned from=ask.origin(w,lead);if(!from)from=area_of_cell(w,here);
        if(from && to && from!=to) {
            const unsigned home=land.centre(from);const bool near_home=area_of_cell(w,here)==from || (here<HexCount && home<HexCount && hex_distance(here,home)<=march_relay::HomeHexes);
            state.given=march_relay::share(land,state.roads.at(w.root,today,from,to,own),road,near_home,reach,
                [&] {std::vector<unsigned short> r;for(const unsigned a:along(castle))if(a!=from && a!=to)r.push_back(static_cast<unsigned short>(a));return r;});
            added=march_relay::add(land,from,to,road,shortest);
        }
    }
    // the next base on the road to the next one of the list, or to the castle when the list is done (mission_route_waypoint), every time
    if(to) {
        const unsigned aim=march_relay::aim(land,road,to);
        unsigned h=aim<march_relay::NoHex?march_relay::ahead(land,along(aim),reach):march_relay::NoHex;
        if(h>=march_relay::NoHex && !(aim<march_relay::NoHex && reach(aim)))h=march_relay::ahead(land,along(castle),reach);
        if(h!=castle && area_of_cell(w,h)!=to && march_relay::first(road,h))next=h;
    }
    if(added || state.given.changed || next<march_relay::NoHex)memcpy(troops+TroopsRoad,road,sizeof(road));
    return added;
}
}
