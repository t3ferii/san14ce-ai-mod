// 이름 바꾸기·중심 옮기기 (baseid-17·18, 2026-12-18, docs/BASE_EXT_CREATE.md 9절). Included by scenario_editor_model.h inside
// namespace sedit, after area_ext_model.h.
//   placename <area | base << 16 marker> <pair 0..3> <two UTF-16 units, lo | hi << 16>
//   areamove  <area> <new centre cell> <terrain the cells it leaves take>
// Names are common data (fixdata tables 1·2·6, not in the scenario or the save): written again after every load of an edited game, the
// originals put back for any other game (fixdefs). The runtime keeps the name and its reading side by side; the Korean reading is the
// name itself, so both are written:
//   area +0x10 name u16[5], +0x1A reading u16[5]      (original names are at most 3 characters)
//   base +0x12 name u16[4], +0x1A reading u16[10]     (original names are at most 3 characters)
// map1223-28 (「성 관문 거점 항구 이름이 3글자밖에 안된다고 들었는데 … 글자 확장 방법을 테스트해야할거야」): the game hands a name on as its start address and
// reads to the terminator. The reading is only a sort key of the lists (343D20 for 344D30, 343DF0, 346000 …: pairs {1, +0x1A} that 254560 compares),
// so a longer name shows whole but sorts by its later characters. It runs on from the name field into the reading beside
// it (area 10 units, base 14). Eight characters: the shortest copy the game makes (save header 31CFE0) keeps nine units. A name of up to 4 / 3
// characters is written as before, name and reading. Pairs 2 and 3 exist only for a name of 5 or more; the second pair ends the name.
// A centre move is a map op replayed in list order (new game before the rebuild 331FE0, a load through the save marker): the centre cell
// +0x3A (common data, fixdefs), the terrain of the cells it leaves and takes, and for a city / gate the building cell +0x10 (the rebuild
// 333450 stamps the building id on the centre and its six neighbours from it; the session stamps them itself for the preview).
constexpr uint32_t PlaceBase=1u<<16;
constexpr unsigned PlaceReading=0x1A,AreaNameUnits=5,AreaReadingUnits=5,BaseNameUnits=4,BaseReadingUnits=10,AreaNameMax=8,BaseNameMax=8;
inline bool place_is_base(uint32_t target) {return (target&PlaceBase)!=0;}
inline unsigned place_id(uint32_t target) {return target&0xFFFFu;}
inline bool place_name_valid(const Op &o) {
    if(o.b>3 || (o.a>>16)>1)return false;
    const unsigned id=place_id(o.a);
    return place_is_base(o.a)?id>=1 && id<=LastNewBase:id>=1 && id<=MaxArea;   // a new gate (62..) too: fixdefs writes it after base_create
}
inline uint8_t *place_owner(const World &w,uint32_t target) {return place_is_base(target)?base_at(w,place_id(target)):area_at(w,place_id(target));}
inline unsigned place_name_at(uint32_t target) {return place_is_base(target)?off::BaseName:off::AreaName;}
inline unsigned place_name_max(uint32_t target) {return place_is_base(target)?BaseNameMax:AreaNameMax;}
// Bytes a name write may change (name and reading), for fixdefs and 되돌리기.
inline unsigned place_name_bytes(uint32_t target) {return place_is_base(target)?PlaceReading+BaseReadingUnits*2-off::BaseName:PlaceReading+AreaReadingUnits*2-off::AreaName;}
inline std::wstring place_name(const World &w,uint32_t target) {
    std::wstring out;uint8_t *p=place_owner(w,target);if(!p)return out;
    for(unsigned i=0;i<place_name_max(target);++i) {const wchar_t c=static_cast<wchar_t>(field<uint16_t>(p,place_name_at(target)+i*2));if(!c)break;out+=c;}
    return out;
}
// was: characters of the name it replaces, so pairs 2 and 3 of a longer one are emptied in the same edit list.
inline std::vector<Op> place_name_ops(uint32_t target,const std::wstring &name,size_t was=0) {
    const unsigned max=place_name_max(target);
    auto unit=[&](unsigned i)->uint32_t {return i<max && i<name.size()?static_cast<uint16_t>(name[i]):0u;};
    std::vector<Op> out;
    for(unsigned b=0;b<(std::max(name.size(),was)>4?4u:2u);++b)out.push_back(Op{OpKind::PlaceName,target,b,unit(b*2)|(unit(b*2+1)<<16)});
    return out;
}
inline bool apply_place_name(const World &w,const Op &o) {
    if(o.kind!=OpKind::PlaceName || !place_name_valid(o))return false;
    uint8_t *p=place_owner(w,o.a);if(!p)return false;
    const bool base=place_is_base(o.a);
    const unsigned at=place_name_at(o.a),units=base?BaseNameUnits:AreaNameUnits,reading=base?BaseReadingUnits:AreaReadingUnits,all=place_name_bytes(o.a)/2;
    const auto unit=[&](unsigned i){return static_cast<uint16_t>(i?o.c>>16:o.c&0xFFFFu);};
    if(o.b>=2) {   // characters 5..8 run on into the reading; an empty pair leaves the shorter name as the second pair wrote it
        if(!o.c)return true;
        for(unsigned u=o.b*2;u<all;++u)field<uint16_t>(p,at+u*2)=u<o.b*2+2?unit(u-o.b*2):0;
        return true;
    }
    for(unsigned i=0;i<2;++i) {
        const unsigned u=o.b*2+i;
        field<uint16_t>(p,at+u*2)=unit(i);
        field<uint16_t>(p,PlaceReading+u*2)=unit(i);
    }
    if(o.b==1) {   // the second pair ends the name: the rest of both fields is the terminator
        for(unsigned u=4;u<units;++u)field<uint16_t>(p,at+u*2)=0;
        for(unsigned u=4;u<reading;++u)field<uint16_t>(p,PlaceReading+u*2)=0;
        if(unit(1) && units<=4)for(unsigned u=0;u<reading;++u)field<uint16_t>(p,PlaceReading+u*2)=0;   // four characters fill a base's name field
    }
    return true;
}
// ---- centre move
inline Op area_move_op(unsigned area,unsigned cell,unsigned fill) {return Op{OpKind::AreaMove,area,cell,fill};}
inline bool area_move_valid(const Op &o) {return o.a>=1 && o.a<=MaxArea && o.b<HexCount && centre_ground(o.c);}
inline bool water_terrain(unsigned t) {return t==12 || t==13 || t==14 || t==21 || t==24;}   // 여울 강 대하 급류 격류
// Ring 1 cell in direction k (0 up, then clockwise; the hex_neighbors table), HexCount off the map. Fixed directions, so a shape keeps its
// bits wherever its centre goes (hex_neighbors drops cells off the map and shifts the later ones).
inline unsigned hex_step(unsigned hex,unsigned k) {
    if(hex>=HexCount || k>5)return HexCount;
    const int x=static_cast<int>(hex%MapSide),y=static_cast<int>(hex/MapSide);
    static const int even[6][2]={{0,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0}},odd[6][2]={{0,-1},{1,-1},{1,0},{0,1},{-1,0},{-1,-1}};
    const int (*d)[2]=(x&1)?odd:even;
    const int nx=x+d[k][0],ny=y+d[k][1];
    if(nx<0 || ny<0 || nx>=static_cast<int>(MapSide) || ny>=static_cast<int>(MapSide))return HexCount;
    return static_cast<unsigned>(ny*static_cast<int>(MapSide)+nx);
}
enum AreaMoveWhy:unsigned {MoveOk=0,MoveBadOp,MoveNoArea,MoveNoCentre,MoveSame,MoveOutside,MoveGround,MoveTaken,MoveWater,MoveNoBuilding};
struct AreaMovePlan {
    unsigned why=MoveBadOp,kind=0,from_centre=HexCount,building=0;
    std::vector<unsigned> from,to;               // cells of the town / city / gate / port: before and after (same order)
    std::vector<unsigned> stamp_from,stamp_to;   // cells that carry the building id: a city its seven, a gate its centre and walls (terrain 17)
};
inline bool in_cells(const std::vector<unsigned> &v,unsigned h) {for(unsigned x:v)if(x==h)return true;return false;}
// The city / gate building that stands on `cell`: the cell's stamp when the rebuild has run (edit session), otherwise (new game / load,
// before 333450 stamps) the building whose cell it is. Bases 1..61 and new gates 62..255 (base number = building number).
inline unsigned building_on(const World &w,unsigned cell) {
    uint8_t *h=hex_at(w,cell);if(!h)return 0;
    const unsigned f=field<uint16_t>(h,off::HexFacility);
    if(f && f<=LastNewBase)if(uint8_t *b=building_at(w,f))if(field<uint16_t>(b,off::BuildingCell)==cell)return f;
    for(unsigned id=1;id<=LastNewBase;++id)if(uint8_t *b=building_at(w,id))if(field<uint8_t>(b,off::BuildingType) && field<uint16_t>(b,off::BuildingCell)==cell)return id;
    return 0;
}
// `live` (edit session): also the cells' facility ids and armies, which a new game / load has not stamped yet when the op is replayed.
inline AreaMovePlan area_move_plan(const World &w,const Op &o,bool live) {
    AreaMovePlan p;
    if(o.kind!=OpKind::AreaMove || !area_move_valid(o))return p;
    uint8_t *a=area_at(w,o.a);if(!a) {p.why=MoveNoArea;return p;}
    const unsigned c0=field<uint16_t>(a,off::AreaCenter);uint8_t *h0=hex_at(w,c0);
    if(!h0 || field<uint16_t>(h0,off::HexArea)!=o.a) {p.why=MoveNoCentre;return p;}
    const unsigned kind=field<uint8_t>(h0,off::HexTerrain);
    if(kind<TerrainTown || kind>TerrainPort) {p.why=MoveNoCentre;return p;}
    if(o.b==c0) {p.why=MoveSame;return p;}
    p.kind=kind;p.from_centre=c0;
    auto in_area=[&](unsigned h){uint8_t *x=hex_at(w,h);return x && field<uint16_t>(x,off::HexArea)==o.a;};
    auto terrain=[&](unsigned h)->unsigned {uint8_t *x=hex_at(w,h);return x?field<uint8_t>(x,off::HexTerrain):0u;};
    unsigned shape=0;
    if(kind==TerrainCity || kind==TerrainGate)
        for(unsigned k=0;k<6;++k) {const unsigned n=hex_step(c0,k);if(n<HexCount && in_area(n) && terrain(n)==kind)shape|=1u<<k;}
    p.from.push_back(c0);p.to.push_back(o.b);
    for(unsigned k=0;k<6;++k)if(shape>>k&1u) {
        const unsigned n=hex_step(o.b,k);if(n>=HexCount) {p.why=MoveOutside;return p;}
        p.from.push_back(hex_step(c0,k));p.to.push_back(n);
    }
    if(kind==TerrainCity || kind==TerrainGate) {
        // Edit session: the building on the old centre (its stamp). New game: the building table (the scenario's cell, then each replayed
        // move's). Load: the save already holds the building where the last move left it (a new gate too: base_create_check takes that
        // cell), so a replayed move finds none and moves only the ground and the centre; the rebuild stamps the cells.
        p.building=building_on(w,c0);
        if(!p.building && live && kind==TerrainCity) {p.why=MoveNoBuilding;return p;}   // a gate made in this session has only its ground yet
        for(unsigned k=0;k<6;++k) {const unsigned n=hex_step(o.b,k);if(n>=HexCount || !in_area(n)) {p.why=MoveOutside;return p;}}
        if(p.building) {
            // baseid-28 (「관문은 옮기면 경로계산이랑 아예 안되는듯? … 원래위치느 뚫려있고」): the original gives a gate only its terrain 17
            // cells (332DB0; a new gate showed cells 3 = walls 3). A gate cell that is not the centre is shut (2C8AB0: building cell !=
            // cell), so the two open cells beside a moved gate carrying its id walled the centre in.
            p.stamp_from.push_back(c0);
            for(unsigned k=0;k<6;++k) {const unsigned f=hex_step(c0,k);if(f<HexCount)p.stamp_from.push_back(f);}
            if(kind==TerrainGate)p.stamp_to=p.to;
            else {p.stamp_to.push_back(o.b);for(unsigned k=0;k<6;++k)p.stamp_to.push_back(hex_step(o.b,k));}
        }
    }
    for(unsigned h:p.to) {
        if(!in_area(h)) {p.why=MoveOutside;return p;}
        if(in_cells(p.from,h))continue;
        if(!centre_ground(terrain(h))) {p.why=MoveGround;return p;}
    }
    if(live) {
        std::vector<unsigned> check=p.to;for(unsigned h:p.stamp_to)if(!in_cells(check,h))check.push_back(h);
        for(unsigned h:check) {
            uint8_t *x=hex_at(w,h);const unsigned f=x?field<uint16_t>(x,off::HexFacility):0u;
            if(f && f!=p.building) {p.why=MoveTaken;return p;}
            if(!in_cells(p.from,h) && !in_cells(p.stamp_from,h) && cell_occupied(w,h) && !f) {p.why=MoveTaken;return p;}
        }
    }
    if(kind==TerrainPort) {   // ships come in from the water of the port's own area
        bool water=false;
        for(unsigned k=0;k<6;++k) {const unsigned n=hex_step(o.b,k);if(n<HexCount && in_area(n) && water_terrain(terrain(n)))water=true;}
        if(!water) {p.why=MoveWater;return p;}
    }
    p.why=MoveOk;
    return p;
}
// The terrain the cells a move leaves take: the first cell it takes that is not its own yet (its ground goes where the place was).
inline unsigned area_move_fill(const World &w,unsigned area,unsigned cell) {
    Op o=area_move_op(area,cell,1);
    const AreaMovePlan p=area_move_plan(w,o,false);
    if(p.why!=MoveOk && p.why!=MoveGround)return 0;
    for(unsigned h:p.to)if(!in_cells(p.from,h)) {uint8_t *x=hex_at(w,h);const unsigned t=x?field<uint8_t>(x,off::HexTerrain):0u;return centre_ground(t)?t:0u;}
    return 0;
}
inline bool apply_area_move(const World &w,const Op &o,bool live) {
    const AreaMovePlan p=area_move_plan(w,o,live);
    if(p.why!=MoveOk)return false;
    for(unsigned h:p.from)if(!in_cells(p.to,h))field<uint8_t>(hex_at(w,h),off::HexTerrain)=static_cast<uint8_t>(o.c);
    for(unsigned h:p.to)field<uint8_t>(hex_at(w,h),off::HexTerrain)=static_cast<uint8_t>(p.kind);
    if(p.building) {
        for(unsigned h:p.stamp_from)if(!in_cells(p.stamp_to,h))if(uint8_t *x=hex_at(w,h))if(field<uint16_t>(x,off::HexFacility)==p.building)field<uint16_t>(x,off::HexFacility)=0;
        for(unsigned h:p.stamp_to)field<uint16_t>(hex_at(w,h),off::HexFacility)=static_cast<uint16_t>(p.building);
        if(uint8_t *b=building_at(w,p.building))field<uint16_t>(b,off::BuildingCell)=static_cast<uint16_t>(o.b);
    }
    field<uint16_t>(area_at(w,o.a),off::AreaCenter)=static_cast<uint16_t>(o.b);
    return true;
}
// Every cell a move may change, for 되돌리기 and the terrain marks.
inline std::vector<unsigned> area_move_cells(const AreaMovePlan &p) {
    std::vector<unsigned> out;
    for(const std::vector<unsigned> *v:{&p.from,&p.to,&p.stamp_from,&p.stamp_to})for(unsigned h:*v)if(!in_cells(out,h))out.push_back(h);
    return out;
}
// ---- baseid-23 관문 돌리기 (user 2026-12-18 「그리고 관문 회전하는 기능도 있어야지 옮기기만 해서는 의미없지」).
//   gateturn  <area> <sixths clockwise 1..5 | angle << 8> <ground for the wall cells it leaves>   always appended, like areamove
//   gateangle <area> <angle 0..359> 0                                                          the model only; a later one replaces it
// The walls are the gate's ring cells of terrain 17 in its own area (the original puts every such cell into the gate, 332DB0). The angle is
// area +0x70 in degrees (common data, read by the gate model 1C9630 when it binds). The ten original gates: a clockwise sixth (k -> k+1)
// takes 60 degrees off; three sixths keep a two- or four-wall gate's cells and turn its model round (무관 60, 양평관 240). The op keeps the
// angle it ends with, so a replay ends where the session did whatever a gateangle set before it.
constexpr unsigned GateAngleLimit=360;
inline unsigned gate_turn_steps(const Op &o) {return o.b&0xFFu;}
inline unsigned gate_turn_angle(const Op &o) {return o.b>>8;}
inline Op gate_turn_op(unsigned area,unsigned steps,unsigned angle,unsigned fill) {return Op{OpKind::GateTurn,area,steps|(angle<<8),fill};}
inline Op gate_angle_op(unsigned area,unsigned angle) {return Op{OpKind::GateAngle,area,angle,0};}
inline bool gate_turn_valid(const Op &o) {
    return o.a>=1 && o.a<=MaxArea && gate_turn_steps(o)>=1 && gate_turn_steps(o)<=5 && gate_turn_angle(o)<GateAngleLimit && centre_ground(o.c);
}
inline bool gate_angle_valid(const Op &o) {return o.a>=1 && o.a<=MaxArea && o.b<GateAngleLimit && !o.c;}
inline unsigned turn_walls(unsigned walls,unsigned steps) {steps%=6;return ((walls<<steps)|(walls>>(6-steps)))&0x3Fu;}
inline unsigned turned_angle(unsigned angle,unsigned steps) {return (angle%360u+360u-(60u*steps)%360u)%360u;}
inline unsigned gate_angle(const World &w,unsigned area) {uint8_t *a=area_at(w,area);return a?field<uint16_t>(a,AreaDirection)%360u:0u;}
inline bool gate_centre(const World &w,unsigned area) {
    uint8_t *a=area_at(w,area);if(!a)return false;
    uint8_t *h=hex_at(w,field<uint16_t>(a,off::AreaCenter));
    return h && field<uint16_t>(h,off::HexArea)==area && field<uint8_t>(h,off::HexTerrain)==TerrainGate;
}
struct GateTurnPlan {unsigned why=MoveBadOp,centre=HexCount,walls=0,to=0;std::vector<unsigned> leave,take;};
inline GateTurnPlan gate_turn_plan(const World &w,unsigned area,unsigned steps,bool live) {
    GateTurnPlan p;
    if(steps<1 || steps>5)return p;
    uint8_t *a=area_at(w,area);if(!a) {p.why=MoveNoArea;return p;}
    if(!gate_centre(w,area)) {p.why=MoveNoCentre;return p;}
    const unsigned c=field<uint16_t>(a,off::AreaCenter);p.centre=c;
    auto in_area=[&](unsigned h){uint8_t *x=hex_at(w,h);return x && field<uint16_t>(x,off::HexArea)==area;};
    auto terrain=[&](unsigned h)->unsigned {uint8_t *x=hex_at(w,h);return x?field<uint8_t>(x,off::HexTerrain):0u;};
    for(unsigned k=0;k<6;++k) {const unsigned n=hex_step(c,k);if(n<HexCount && in_area(n) && terrain(n)==TerrainGate)p.walls|=1u<<k;}
    p.to=turn_walls(p.walls,steps);
    const unsigned stamp=field<uint16_t>(hex_at(w,c),off::HexFacility);   // the edit session: the gate's centre and walls carry its building id
    for(unsigned k=0;k<6;++k) {
        const unsigned n=hex_step(c,k);
        const bool was=(p.walls>>k&1u)!=0,will=(p.to>>k&1u)!=0;
        if(was && !will)p.leave.push_back(n);
        if(!will || was)continue;
        if(n>=HexCount || !in_area(n)) {p.why=MoveOutside;return p;}
        if(!centre_ground(terrain(n))) {p.why=MoveGround;return p;}
        if(live) {const unsigned f=field<uint16_t>(hex_at(w,n),off::HexFacility);if((f && f!=stamp) || (!f && cell_occupied(w,n))) {p.why=MoveTaken;return p;}}
        p.take.push_back(n);
    }
    p.why=MoveOk;
    return p;
}
// The ground the wall cells a turn leaves take: the first cell it walls that was ground (1 when no cell changes).
inline unsigned gate_turn_fill(const World &w,unsigned area,unsigned steps) {
    const GateTurnPlan p=gate_turn_plan(w,area,steps,false);
    if(p.why!=MoveOk)return 0;
    for(unsigned n:p.take) {const unsigned t=field<uint8_t>(hex_at(w,n),off::HexTerrain);if(centre_ground(t))return t;}
    return 1;
}
inline bool apply_gate_turn(const World &w,const Op &o,bool live) {
    if(o.kind!=OpKind::GateTurn || !gate_turn_valid(o))return false;
    const GateTurnPlan p=gate_turn_plan(w,o.a,gate_turn_steps(o),live);
    if(p.why!=MoveOk)return false;
    const uint16_t stamp=field<uint16_t>(hex_at(w,p.centre),off::HexFacility);   // baseid-28: the walls carry the gate's id, the open cells none
    for(unsigned n:p.leave) {uint8_t *x=hex_at(w,n);field<uint8_t>(x,off::HexTerrain)=static_cast<uint8_t>(o.c);if(stamp && field<uint16_t>(x,off::HexFacility)==stamp)field<uint16_t>(x,off::HexFacility)=0;}
    for(unsigned n:p.take) {uint8_t *x=hex_at(w,n);field<uint8_t>(x,off::HexTerrain)=static_cast<uint8_t>(TerrainGate);if(stamp)field<uint16_t>(x,off::HexFacility)=stamp;}
    field<uint16_t>(area_at(w,o.a),AreaDirection)=static_cast<uint16_t>(gate_turn_angle(o));
    return true;
}
inline bool apply_gate_angle(const World &w,const Op &o) {
    if(o.kind!=OpKind::GateAngle || !gate_angle_valid(o) || !gate_centre(w,o.a))return false;
    field<uint16_t>(area_at(w,o.a),AreaDirection)=static_cast<uint16_t>(o.b);
    return true;
}
// ---- baseid-29 거점 추가·종류 바꾸기 (user 2026-12-18 「그럼 관문 상한을 40개로 하자. 넉넉하게 제안대로 나머진 가」).
//   areakind <area> <terrain 15 town / 16 city / 17 gate / 18 port | walls << 8> <ground for the wall cells a gate leaves>   always appended, like areamove
// walls = the ring cells in direction k (hex_step) that become gate ground (terrain 17). The gate itself (number, building, object) is the
// basecreate op behind it; without that op the ground is a gate's and no base stands on it (the edit session shows it so). A city (baseid-38) has
// all six ring cells and needs a basestand behind it. A city or an original gate that stood there goes out of use (void_building). The kind of a place IS the terrain of its centre (the original asks 234020 / 234590).
constexpr unsigned NewGateMax=LastNewGate-FirstNewBase+1;
inline Op area_kind_op(unsigned area,unsigned kind,unsigned walls,unsigned fill) {return Op{OpKind::AreaKind,area,kind|(walls<<8),fill};}
inline unsigned area_kind_terrain(const Op &o) {return o.b&0xFFu;}
inline unsigned area_kind_walls(const Op &o) {return o.b>>8;}
inline bool area_kind_valid(const Op &o) {
    const unsigned k=area_kind_terrain(o);
    return o.a>=1 && o.a<=LastFreeArea && k>=TerrainTown && k<=TerrainPort && area_kind_walls(o)<64 && (k==TerrainGate || area_kind_walls(o)==(k==TerrainCity?63u:0u)) && centre_ground(o.c);
}
// The terrain of the area's centre when it is a town / city / gate / port of its own, otherwise 0.
inline unsigned area_kind_now(const World &w,unsigned area) {
    uint8_t *a=area_at(w,area);if(!a)return 0;
    uint8_t *h=hex_at(w,field<uint16_t>(a,off::AreaCenter));
    const unsigned t=h && field<uint16_t>(h,off::HexArea)==area?field<uint8_t>(h,off::HexTerrain):0u;
    return t>=TerrainTown && t<=TerrainPort?t:0u;
}
inline unsigned ring_walls(const World &w,unsigned area,unsigned centre,unsigned kind=TerrainGate) {
    unsigned m=0;
    for(unsigned k=0;k<6;++k)if(uint8_t *x=hex_at(w,hex_step(centre,k)))if(field<uint16_t>(x,off::HexArea)==area && field<uint8_t>(x,off::HexTerrain)==kind)m|=1u<<k;
    return m;
}
// ---- baseid-38: a city or original gate by its number, in use or not; out of use = +0x69 set and no building (the cell of the building stays).
inline void void_building(const World &w,unsigned b) {
    uint8_t *o=base_slot(w,b),*bd=building_slot(w,b);if(!o || !bd)return;
    const unsigned c=field<uint16_t>(bd,off::BuildingCell);
    for(unsigned k=0;k<7;++k)if(uint8_t *x=hex_at(w,k<6?hex_step(c,k):c))if(field<uint16_t>(x,off::HexFacility)==b)field<uint16_t>(x,off::HexFacility)=0;
    field<uint8_t>(bd,off::BuildingType)=0;field<uint8_t>(bd,off::BuildingOwner)=0;field<uint8_t>(o,BaseDead)=1;
}
// The cells of a place that goes lose the number of a base that is out of use (a load: the building is gone already, a cell may still say it).
inline void clear_dead_stamps(const World &w,unsigned c) {
    for(unsigned k=0;k<7;++k)if(uint8_t *x=hex_at(w,k<6?hex_step(c,k):c)) {const unsigned f=field<uint16_t>(x,off::HexFacility);if(f && (f<FirstNewBase || new_city(f)) && !building_at(w,f))field<uint16_t>(x,off::HexFacility)=0;}
}
inline bool city_can_found(unsigned n) {return (n>=1 && n<FirstTribeCity) || (n>=FirstNewBase && n<=LastCity);}
//   basestand <city number 1..46, 62..127> <area> 0        the number stands on the area's centre (its ground is a city's already)
inline Op base_stand_op(unsigned n,unsigned area) {return Op{OpKind::BaseStand,n,area,0};}
inline bool base_stand_valid(const Op &o) {return city_can_found(o.a) && o.b>=1 && o.b<=LastFreeArea && !o.c;}
inline unsigned base_force(const World &w,unsigned base);
inline bool apply_base_stand(const World &w,const Op &o) {
    if(o.kind!=OpKind::BaseStand || !base_stand_valid(o) || area_kind_now(w,o.b)!=TerrainCity)return false;
    uint8_t *b=base_slot(w,o.a),*bd=building_slot(w,o.a);if(!b || !bd)return false;
    if(field<uint8_t>(bd,off::BuildingType))return field<uint8_t>(b,BaseDead)==0;   // a load: the save has the city, where a later move left it
    const unsigned c=field<uint16_t>(area_at(w,o.b),off::AreaCenter);
    field<uint8_t>(b,BaseDead)=0;field<uint16_t>(bd,off::BuildingCell)=static_cast<uint16_t>(c);field<uint8_t>(bd,off::BuildingType)=1;
    field<uint8_t>(bd,off::BuildingOwner)=static_cast<uint8_t>(corps_force(w,field<uint8_t>(b,off::BaseCorps)));
    for(unsigned k=0;k<7;++k)if(uint8_t *x=hex_at(w,k<6?hex_step(c,k):c))field<uint16_t>(x,off::HexFacility)=static_cast<uint16_t>(o.a);
    return true;
}
//   areavoid <area> <area that takes its cells> <ground for its centre and walls>      the hexarea ops of its cells follow
inline bool area_void_valid(const Op &o) {return o.a>=1 && o.a<=LastFreeArea && o.b>=1 && o.b<=LastFreeArea && o.a!=o.b && centre_ground(o.c);}
inline bool apply_area_void(const World &w,const Op &o) {
    if(o.kind!=OpKind::AreaVoid || !area_void_valid(o) || !area_at(w,o.b))return false;
    uint8_t *a=area_at(w,o.a);const unsigned kind=area_kind_now(w,o.a);if(!a || !kind)return false;
    const unsigned c=field<uint16_t>(a,off::AreaCenter),b=building_on(w,c),ring=kind==TerrainCity || kind==TerrainGate?ring_walls(w,o.a,c,kind):0u;
    if(b && land_base(b))void_building(w,b);
    clear_dead_stamps(w,c);
    for(unsigned k=0;k<6;++k)if(ring>>k&1u)field<uint8_t>(hex_at(w,hex_step(c,k)),off::HexTerrain)=static_cast<uint8_t>(o.c);
    field<uint8_t>(hex_at(w,c),off::HexTerrain)=static_cast<uint8_t>(o.c);
    // edui1228-30: who stands in the area itself (재야) stands in the one that takes its cells; with a city, basevoid has moved them already
    each_person(w,[&](unsigned,uint8_t *p) {uint16_t &loc=field<uint16_t>(p,off::PersonLocation);if(loc==FirstAreaLocation+o.a)loc=static_cast<uint16_t>(FirstAreaLocation+o.b);});
    for(unsigned t=1;t<=MaxTreasure;++t)if(uint8_t *x=entry(w,off::TreasureTable,t))if(field<uint8_t>(x,off::TreasureState)==2 && field<uint16_t>(x,off::TreasureLocation)==o.a)field<uint16_t>(x,off::TreasureLocation)=static_cast<uint16_t>(o.b);   // hidden there: 13 of 40 places of 반동탁연합 kept their ground for it
    field<uint16_t>(a,off::AreaTiles)=0;field<uint8_t>(a,off::AreaInitBase)=0;   // counts as no area (235470)
    return true;
}
enum PlaceWhy:unsigned {PlaceOk=0,PlaceBadOp,PlaceNoArea,PlaceOriginal,PlaceSame,PlaceGround,PlaceTaken,PlaceWater,PlaceWall,PlaceNoHome,PlaceAreasFull,PlaceGatesFull,PlaceSplit,PlaceCentre,PlaceNotNew,PlaceTreasure,
    PlaceNoTribe,PlaceLastCity,PlaceLeader,PlaceAfterForce,PlaceCitiesFull,PlaceRing,PlaceCityFirst,PlaceForceSeat,PlaceTribeLand};   // baseid-38
inline unsigned area_kind_check(const World &w,const Op &o,bool live) {
    if(o.kind!=OpKind::AreaKind || !area_kind_valid(o))return PlaceBadOp;
    uint8_t *a=area_at(w,o.a);const unsigned from=area_kind_now(w,o.a),to=area_kind_terrain(o);
    if(!a || !from)return PlaceNoArea;
    const unsigned c=field<uint16_t>(a,off::AreaCenter),b=building_on(w,c);
    const bool own=(from==TerrainCity || from==TerrainGate) && b && land_base(b);   // the place that goes: its ring is free ground
    bool water=false;
    for(unsigned k=0;k<6;++k) {
        const unsigned n=hex_step(c,k);uint8_t *x=hex_at(w,n);
        const bool mine=x && field<uint16_t>(x,off::HexArea)==o.a;const unsigned t=x?field<uint8_t>(x,off::HexTerrain):0u;
        if(mine && water_terrain(t))water=true;
        if(!(area_kind_walls(o)>>k&1u))continue;
        if(!mine || (t!=TerrainGate && !centre_ground(t) && !(t==from && from==TerrainCity)))return to==TerrainCity?PlaceRing:PlaceWall;
        const unsigned f=field<uint16_t>(x,off::HexFacility);
        if(live && ((f && f!=b) || (!f && cell_occupied(w,n)) || (own && f!=b && t==from)))return PlaceTaken;
    }
    return to==TerrainPort && !water?PlaceWater:PlaceOk;
}
inline bool apply_area_kind(const World &w,const Op &o) {
    if(area_kind_check(w,o,false))return false;
    const unsigned c=field<uint16_t>(area_at(w,o.a),off::AreaCenter),from=area_kind_now(w,o.a),old=from==TerrainGate || from==TerrainCity?ring_walls(w,o.a,c,from):0u,walls=area_kind_walls(o);
    if(from==TerrainCity || from==TerrainGate)if(const unsigned b=building_on(w,c))if(land_base(b))void_building(w,b);   // baseid-38; a load finds it out of use already (and a resettled number on its new place)
    clear_dead_stamps(w,c);
    for(unsigned k=0;k<6;++k)if((old|walls)>>k&1u)field<uint8_t>(hex_at(w,hex_step(c,k)),off::HexTerrain)=static_cast<uint8_t>(walls>>k&1u?area_kind_terrain(o):o.c);
    field<uint8_t>(hex_at(w,c),off::HexTerrain)=static_cast<uint8_t>(area_kind_terrain(o));
    return true;
}
// Two walls in one line through `centre`, as 호관 and most original gates have them: the line whose far ends are closed by ground nobody walks
// on (hills, water), otherwise the first one that fits. `mine`: the cell belongs to the gate's area. The angle goes with the line (original ten
// gates, docs 6-1: walls 0·3 = 90, 1·4 = 30, 2·5 = 150 degrees). 0 = no line fits.
// `own`: the base that stands here now and goes; its cells are free ground.
template<class Mine> inline unsigned gate_walls_for(const World &w,unsigned centre,unsigned &angle,Mine mine,unsigned own=0) {
    static const unsigned angles[3]={90,30,150};
    unsigned best=0,score=0;
    for(unsigned k=0;k<3;++k) {
        unsigned s=1;bool ok=true;
        for(unsigned d:{k,k+3}) {
            const unsigned n=hex_step(centre,d);uint8_t *x=hex_at(w,n);
            const bool ours=own && x && field<uint16_t>(x,off::HexFacility)==own;
            if(!x || !mine(n) || (!ours && (!centre_ground(field<uint8_t>(x,off::HexTerrain)) || cell_occupied(w,n)))) {ok=false;break;}
            uint8_t *f=hex_at(w,hex_step(n,d));
            if(!f || !centre_ground(field<uint8_t>(f,off::HexTerrain)))++s;
        }
        if(ok && s>score) {score=s;best=(1u<<k)|(1u<<(k+3));angle=angles[k];}
    }
    return best;
}
// Ground around a centre for the cells a place leaves: the first walkable ring cell's, then (a city has the whole ring) the second ring's, plain
// when there is none.
inline unsigned ring_ground(const World &w,unsigned centre) {
    for(unsigned k=0;k<6;++k)if(uint8_t *x=hex_at(w,hex_step(centre,k)))if(centre_ground(field<uint8_t>(x,off::HexTerrain)))return field<uint8_t>(x,off::HexTerrain);
    for(unsigned h:hex_disc(centre,2))if(uint8_t *x=hex_at(w,h))if(centre_ground(field<uint8_t>(x,off::HexTerrain)))return field<uint8_t>(x,off::HexTerrain);
    return 1;
}
// Numbers are shared by whatever the edits make (user 2026-12-18 「동적으로 남은 슬롯에서 … 서로 자리를 잡을 수 있어야해」): the first free one.
inline unsigned free_new_area(const World &w,const std::vector<Op> &ops) {
    for(unsigned a=FirstFreeArea;a<=LastFreeArea;++a) {
        if(!area_slot(w,a) || area_at(w,a))continue;
        bool used=false;for(const Op &o:ops)if(o.kind==OpKind::AreaCreate && o.a==a)used=true;
        if(!used)return a;
    }
    return 0;
}
inline bool city_founded(const std::vector<Op> &ops,unsigned n) {for(const Op &o:ops)if(o.kind==OpKind::BaseFound && o.a==n)return true;return false;}
inline unsigned free_new_gate(const std::vector<Op> &ops) {
    for(unsigned n=FirstNewBase;n<=LastNewGate;++n) {
        if(city_founded(ops,n))return 0;   // baseid-42: the new cities come down from 127 to here
        bool used=false;for(const Op &o:ops)if(o.kind==OpKind::BaseCreate && new_base(o)==n)used=true;
        if(!used)return n;
    }
    return 0;
}
inline unsigned gate_number_of(const std::vector<Op> &ops,unsigned area) {for(const Op &o:ops)if(o.kind==OpKind::BaseCreate && o.c==area)return new_base(o);return 0;}
// The gate of `area` is gone: its basecreate and what was written for its number. Officers once put there (none is there now, the DLL asks
// first): the op keeps the rest of what it did (force, alive again) at the ruler's base / the gate's home city.
inline void drop_gate_ops(std::vector<Op> &ops,unsigned n,unsigned home) {
    for(Op &o:ops) {if(o.kind==OpKind::PersonMove && o.c==n)o.c=0;else if(o.kind==OpKind::PersonRevive && o.b==n)o.b=home;}
    ops.erase(std::remove_if(ops.begin(),ops.end(),[n](const Op &o){
        return ((o.kind==OpKind::BaseCreate || o.kind==OpKind::BaseState) && new_base(o)==n) || (o.kind==OpKind::PlaceName && o.a==(PlaceBase|n)) || ((o.kind==OpKind::BaseFieldSet || o.kind==OpKind::RiverRule) && o.a==n) || pair_of_base(o,n);}),ops.end());
}
// A saved scenario numbers its gates 62, 63, ... without a gap (the original checks one range). Within a session a number may be free.
inline unsigned compact_gates(std::vector<Op> &ops) {
    std::vector<unsigned> used;for(const Op &o:ops)if(o.kind==OpKind::BaseCreate)used.push_back(new_base(o));
    std::sort(used.begin(),used.end());used.erase(std::unique(used.begin(),used.end()),used.end());
    auto to=[&](unsigned n)->unsigned {for(size_t i=0;i<used.size();++i)if(used[i]==n)return FirstNewBase+static_cast<unsigned>(i);return 0;};
    const auto gate_at=[&](unsigned n){return n>=FirstNewBase && !city_founded(ops,n);};   // a new city keeps its number
    unsigned moved=0;std::vector<Op> out;
    for(Op o:ops) {
        const bool gate=o.kind==OpKind::BaseCreate || (o.kind==OpKind::BaseState && gate_at(new_base(o))),name=o.kind==OpKind::PlaceName && place_is_base(o.a) && gate_at(place_id(o.a)),value=(o.kind==OpKind::BaseFieldSet || o.kind==OpKind::GateFree) && gate_at(o.a);
        if(gate || name || value) {
            const unsigned n=gate?new_base(o):place_id(o.a),next=to(n);
            if(!next)continue;
            moved+=gate && next!=n;o.a=gate?(o.a&~0xFFu)|next:value?next:PlaceBase|next;
        }
        if(o.kind==OpKind::PersonMove && gate_at(o.c))o.c=to(o.c);   // baseid-35
        else if(o.kind==OpKind::PersonRevive && gate_at(o.b)) {o.b=to(o.b);if(!o.b)continue;}
        else if(o.kind==OpKind::BaseLink) {   // siegepath1224-9
            const auto now=[&](unsigned n){return gate_at(n)?to(n):n;};const unsigned x=now(o.a&0xFFFFu),y=now(o.a>>16);
            if(!x || !y)continue;
            o=base_link_op(x,y,o.c!=0);
        }
        out.push_back(o);
    }
    ops.swap(out);
    return moved;
}
// Cells of `area` that reach `from` through each other, `without` left out.
inline std::vector<uint8_t> area_flood(const World &w,unsigned area,unsigned from,const std::vector<uint8_t> &without) {
    std::vector<uint8_t> seen(HexCount,0);std::vector<unsigned> todo;
    auto in=[&](unsigned x){uint8_t *c=hex_at(w,x);return c && field<uint16_t>(c,off::HexArea)==area;};
    if(from<HexCount && in(from) && !without[from]) {seen[from]=1;todo.push_back(from);}
    while(!todo.empty()) {const unsigned x=todo.back();todo.pop_back();unsigned n[6];const unsigned c=hex_neighbors(x,n);for(unsigned k=0;k<c;++k)if(!seen[n[k]] && !without[n[k]] && in(n[k])) {seen[n[k]]=1;todo.push_back(n[k]);}}
    return seen;
}
// The cells of `area` that only the cells `take` joined to its centre.
inline std::vector<unsigned> area_cut(const World &w,unsigned area,unsigned anchor,const std::vector<uint8_t> &take) {
    const std::vector<uint8_t> whole=area_flood(w,area,anchor,std::vector<uint8_t>(HexCount,0)),left=area_flood(w,area,anchor,take);
    std::vector<unsigned> cut;for(unsigned x=0;x<HexCount;++x)if(whole[x] && !take[x] && !left[x])cut.push_back(x);
    return cut;
}
// The cell can go to another area: not its area's centre, no town or wall ground, no building on it.
inline bool cell_may_leave(const World &w,unsigned x) {
    uint8_t *c=hex_at(w,x);
    return c && !area_center_cell(w,x) && paintable_terrain(field<uint8_t>(c,off::HexTerrain)) && !field<uint16_t>(c,off::HexFacility);
}
// ---- baseid-114 소속 성 (user 2026-12-19 「성 주변에 지역인접선이 1차로 연결된 지역은 되도록 그성이랑 가깝게 구성해야하는데..」): the cities around an area, by the
// lines of the area map (지역 인접선), a tie by hexes between the centres. A way does not go on through a city, so a city behind another one is not near.
// In the original's own data 275 of the 292 places belong to such a nearest city (194 of them to the one next door), 62 of them have two at the same distance.
struct NearCity {unsigned city=0,steps=0,hexes=0;};
inline Adjacency read_adjacency(const World &w,unsigned area);
inline bool link_on(const Adjacency &l,unsigned other);
inline std::vector<unsigned> linked_areas(const World &w,unsigned area) {
    std::vector<unsigned> out;const Adjacency l=read_adjacency(w,area);
    for(const uint16_t n:l.slot)if(n && n<=MaxArea && n!=area && area_at(w,n) && link_on(l,n) && std::find(out.begin(),out.end(),n)==out.end())out.push_back(n);
    return out;
}
inline unsigned area_castle(const World &w,unsigned area) {   // the city that stands on the area's centre, 0 = none
    uint8_t *a=area_at(w,area);if(!a || area_kind_now(w,area)!=TerrainCity)return 0;
    const unsigned b=building_on(w,field<uint16_t>(a,off::AreaCenter));return city_number(b) && base_at(w,b)?b:0u;
}
// From the areas in `start` (one step), `cell` = where the hexes count from, `self` = the area that asks, `skip` = a city that is about to go.
inline std::vector<NearCity> near_cities_from(const World &w,const std::vector<unsigned> &start,unsigned cell,unsigned self,unsigned skip=0) {
    std::vector<NearCity> out;std::vector<uint8_t> seen(MaxArea+1,0);if(self<=MaxArea)seen[self]=1;
    std::vector<std::pair<unsigned,unsigned>> todo;
    const auto visit=[&](unsigned a,unsigned steps){if(a && a<=MaxArea && !seen[a] && area_at(w,a)) {seen[a]=1;todo.push_back({a,steps});}};
    for(unsigned a:start)visit(a,1);
    for(size_t i=0;i<todo.size();++i) {
        const unsigned a=todo[i].first,steps=todo[i].second,b=area_castle(w,a);
        if(b && b!=skip) {
            const unsigned c=field<uint16_t>(area_at(w,a),off::AreaCenter);
            if(b<FirstTribeCity || b>LastTribeCity)out.push_back({b,steps,c<HexCount && cell<HexCount?hex_distance(cell,c):~0u});
            continue;
        }
        for(unsigned n:linked_areas(w,a))visit(n,steps+1);
    }
    std::sort(out.begin(),out.end(),[](const NearCity &x,const NearCity &y){return x.steps!=y.steps?x.steps<y.steps:x.hexes!=y.hexes?x.hexes<y.hexes:x.city<y.city;});
    return out;
}
inline std::vector<NearCity> near_cities(const World &w,unsigned area,unsigned skip=0) {
    uint8_t *a=area_at(w,area);return a?near_cities_from(w,linked_areas(w,area),field<uint16_t>(a,off::AreaCenter),area,skip):std::vector<NearCity>{};
}
inline bool nearest_city(const std::vector<NearCity> &near_by,unsigned city) {for(const NearCity &n:near_by)if(n.city==city)return n.steps==near_by[0].steps;return false;}
// The home an edit gives an area on its own: `home` while no city is nearer, else the nearest city of the same owner (the land never changes hands by itself).
inline unsigned home_by_distance(const World &w,const std::vector<NearCity> &near_by,unsigned home) {
    if(near_by.empty() || nearest_city(near_by,home))return home;
    for(const NearCity &n:near_by)if(n.steps==near_by[0].steps && base_force(w,n.city)==base_force(w,home))return n.city;
    return home;
}
// `areabase` c = 1: the player named this city himself (2026-12-19). 0 = the editor did, and an older file; the check list asks about those only.
inline Op area_home_op(unsigned area,unsigned city,bool chosen) {return Op{OpKind::AreaBase,area,city,chosen?1u:0u};}
inline bool home_chosen(const std::vector<Op> &ops,unsigned area) {bool is=false;for(const Op &o:ops)if(o.kind==OpKind::AreaBase && o.a==area)is=o.c!=0;return is;}
// A new place on `cell`: the cells within `radius` that belong to the same area, that may change hands and that reach the cell through each
// other. Cells of the old area that only those cells joined to its centre go along, so both areas stay in one piece; when more would go along
// than were asked for, the ring gets smaller, and at last the place is refused. Ops in order: areacreate, the cells, its home city
// (areabase), for a gate areakind with the walls and basecreate.
// baseid-30: a port whose ring has no water of the same area takes the water cells beside it from the areas they belong to (`others`).
struct PlaceAddPlan {unsigned why=PlaceBadOp,cell=HexCount,area=0,source=0,home=0,gate=0,walls=0,angle=0;std::vector<unsigned> cells,others;std::vector<Op> ops;};
inline PlaceAddPlan plan_place_at(const World &w,const std::vector<Op> &now,unsigned cell,unsigned kind,unsigned radius,unsigned home) {
    PlaceAddPlan p;p.cell=cell;uint8_t *h=hex_at(w,cell);
    if(!h || (kind!=TerrainTown && kind!=TerrainGate && kind!=TerrainPort) || !radius)return p;
    p.source=field<uint16_t>(h,off::HexArea);uint8_t *src=area_at(w,p.source);
    if(!src) {p.why=PlaceNoArea;return p;}
    const unsigned anchor=field<uint16_t>(src,off::AreaCenter);
    if(anchor==cell) {p.why=PlaceCentre;return p;}
    if(!centre_ground(field<uint8_t>(h,off::HexTerrain))) {p.why=PlaceGround;return p;}
    if(cell_occupied(w,cell)) {p.why=PlaceTaken;return p;}
    p.home=home?home:field<uint8_t>(src,off::AreaHomeBase);
    if(!city_number(p.home) || !base_at(w,p.home)) {p.why=PlaceNoHome;return p;}
    p.area=free_new_area(w,now);if(!p.area) {p.why=PlaceAreasFull;return p;}
    if(kind==TerrainGate) {p.gate=free_new_gate(now);if(!p.gate) {p.why=PlaceGatesFull;return p;}}
    auto area_of=[&](unsigned x)->unsigned {uint8_t *c=hex_at(w,x);return c?field<uint16_t>(c,off::HexArea):0u;};
    p.why=PlaceSplit;
    for(unsigned r=radius;r && p.why==PlaceSplit;--r) {
        std::vector<uint8_t> disc(HexCount,0),take(HexCount,0);
        for(unsigned x:hex_disc(cell,r))if(area_of(x)==p.source && cell_may_leave(w,x))disc[x]=1;
        std::vector<unsigned> cells{cell};take[cell]=1;
        for(size_t i=0;i<cells.size();++i) {unsigned n[6];const unsigned c=hex_neighbors(cells[i],n);for(unsigned k=0;k<c;++k)if(disc[n[k]] && !take[n[k]]) {take[n[k]]=1;cells.push_back(n[k]);}}
        const std::vector<unsigned> cut=area_cut(w,p.source,anchor,take);
        bool ok=cut.size()<=cells.size();for(unsigned x:cut)ok=ok && cell_may_leave(w,x);
        if(!ok)continue;
        for(unsigned x:cut)cells.push_back(x);
        p.cells=cells;p.why=PlaceOk;
    }
    if(p.why)return p;
    auto mine=[&](unsigned x){return in_cells(p.cells,x);};
    if(kind==TerrainGate) {p.walls=gate_walls_for(w,cell,p.angle,mine);if(!p.walls) {p.why=PlaceWall;return p;}}
    if(kind==TerrainPort) {
        bool water=false;
        auto wet=[&](unsigned n){return n<HexCount && water_terrain(field<uint8_t>(hex_at(w,n),off::HexTerrain));};
        for(unsigned k=0;k<6;++k) {const unsigned n=hex_step(cell,k);water=water || (wet(n) && mine(n));}
        for(unsigned k=0;k<6 && !water;++k) {   // the first area whose water can go: all it has beside the port, each cell only when nothing large is cut off
            const unsigned s=wet(hex_step(cell,k))?area_of(hex_step(cell,k)):0u;uint8_t *from=area_at(w,s);
            if(!from || s==p.source)continue;
            std::vector<uint8_t> take(HexCount,0);
            for(unsigned j=0;j<6;++j) {
                const unsigned n=hex_step(cell,j);
                if(!wet(n) || area_of(n)!=s || take[n] || !cell_may_leave(w,n) || cell_occupied(w,n))continue;
                std::vector<uint8_t> more=take;more[n]=1;
                const std::vector<unsigned> cut=area_cut(w,s,field<uint16_t>(from,off::AreaCenter),more);
                bool ok=cut.size()<=6;for(unsigned x:cut)ok=ok && cell_may_leave(w,x);
                if(!ok)continue;
                for(unsigned x:cut)more[x]=1;
                for(unsigned x=0;x<HexCount;++x)if(more[x] && !take[x])p.cells.push_back(x);
                take.swap(more);water=true;
            }
            if(water)p.others.push_back(s);
        }
        if(!water) {p.why=PlaceWater;return p;}
    }
    p.ops.push_back(area_create_op(p.area,cell,kind,p.source));
    for(size_t i=1;i<p.cells.size();++i) {   // c = the cell's area before every edit (adjacency), as the brush keeps it
        unsigned was=area_of(p.cells[i]);for(const Op &o:now)if(o.kind==OpKind::HexArea && o.a==p.cells[i] && o.c)was=o.c;
        p.ops.push_back(Op{OpKind::HexArea,p.cells[i],p.area,was});
    }
    if(!home) {   // baseid-114: the areas its cells will touch say which city is next door
        std::vector<unsigned> beside;
        for(unsigned x:p.cells) {unsigned n[6];const unsigned c=hex_neighbors(x,n);
            for(unsigned k=0;k<c;++k) {const unsigned s=area_of(n[k]);if(s && !mine(n[k]) && std::find(beside.begin(),beside.end(),s)==beside.end())beside.push_back(s);}}
        p.home=home_by_distance(w,near_cities_from(w,beside,cell,0),p.home);
    }
    p.ops.push_back(area_home_op(p.area,p.home,home!=0));
    if(kind==TerrainGate) {
        p.ops.push_back(area_kind_op(p.area,TerrainGate,p.walls,field<uint8_t>(h,off::HexTerrain)));
        p.ops.push_back(base_create_op(p.gate,0,cell,p.angle,p.area));
    }
    return p;
}
// baseid-30 (user 2026-12-18 「그냥 항구는 누르면 자동으로 주변 타일 보고 적당히 바다랑 해서 만들어주면 안되나?」): a port goes to the nearest shore within
// PortReach cells of the pressed one, land or water (the nearest first, then the one with the most water beside it).
constexpr unsigned PortReach=4;
inline PlaceAddPlan plan_place_add(const World &w,const std::vector<Op> &now,unsigned cell,unsigned kind,unsigned radius,unsigned home) {
    if(kind!=TerrainPort)return plan_place_at(w,now,cell,kind,radius,home);
    struct Shore {unsigned ring,dry,cell;};
    std::vector<Shore> shores;std::vector<unsigned> rings;const std::vector<unsigned> near_cells=hex_disc(cell,PortReach,&rings);
    for(size_t i=0;i<near_cells.size();++i) {
        uint8_t *h=hex_at(w,near_cells[i]);if(!h || !centre_ground(field<uint8_t>(h,off::HexTerrain)))continue;
        unsigned wet=0;for(unsigned k=0;k<6;++k)if(uint8_t *x=hex_at(w,hex_step(near_cells[i],k)))wet+=water_terrain(field<uint8_t>(x,off::HexTerrain));
        if(wet)shores.push_back({rings[i],6-wet,near_cells[i]});
    }
    std::sort(shores.begin(),shores.end(),[](const Shore &x,const Shore &y){return x.ring!=y.ring?x.ring<y.ring:x.dry!=y.dry?x.dry<y.dry:x.cell<y.cell;});
    PlaceAddPlan first;first.why=hex_at(w,cell)?PlaceWater:PlaceBadOp;first.cell=cell;bool any=false;
    for(const Shore &s:shores) {
        PlaceAddPlan p=plan_place_at(w,now,s.cell,kind,radius,home);
        if(!p.why || p.why==PlaceAreasFull)return p;
        if(!any) {any=true;first=p;}
    }
    return first;
}
// ---- baseid-32 지우기: a place the edits made goes away, with every op that made or changed it. What it leaves is the map the other ops alone
// would make: each cell goes to the area the last op on it names (the area it came from), the ground its centre and walls stood on comes back.
// `original` = the cells' terrain before the edits (0xFF unknown).
inline bool place_is_new(const std::vector<Op> &now,unsigned area) {for(const Op &o:now)if(o.kind==OpKind::AreaCreate && o.a==area)return true;return false;}
// The area that holds the ground of `area` now: itself, or the one the edits gave its cells to when they removed it.
inline unsigned void_heir(const std::vector<Op> &now,unsigned area) {
    for(unsigned i=0;i<MaxArea;++i) {unsigned to=0;for(const Op &o:now)if(o.kind==OpKind::AreaVoid && o.a==area)to=o.b;if(!to)break;area=to;}
    return area;
}
struct PlaceRemovePlan {unsigned why=PlaceBadOp,gate=0,source=0;std::vector<unsigned> cells,areas;std::vector<Op> put,ops;};   // put: hexarea / terrain values, areas: the ones that get cells
inline PlaceRemovePlan plan_place_remove(const World &w,const std::vector<Op> &now,unsigned area,const uint8_t *original) {
    PlaceRemovePlan p;uint8_t *a=area_at(w,area);
    if(!a) {p.why=PlaceNoArea;return p;}
    const Op *born=nullptr;for(const Op &o:now)if(o.kind==OpKind::AreaCreate && o.a==area)born=&o;
    if(!born) {p.why=PlaceNotNew;return p;}
    for(const Op &o:now)if(o.kind==OpKind::TreasureOwner && o.c==TreasureHidden+area) {p.why=PlaceTreasure;return p;}
    for(const Op &o:now)if((o.kind==OpKind::BaseStand && o.b==area) || (o.kind==OpKind::AreaVoid && o.b==area)) {p.why=PlaceCityFirst;return p;}   // baseid-38
    p.source=born->c;p.gate=gate_number_of(now,area);
    for(unsigned i=0;i<MaxArea && !area_at(w,p.source);++i) {const unsigned s=p.source;for(const Op &o:now)if(o.kind==OpKind::AreaCreate && o.a==s)p.source=o.c;if(p.source==s)break;}
    const unsigned origin=p.source;p.source=void_heir(now,origin);   // the list keeps the area it came out of, the cells go to the one that holds its ground
    if(p.source==area || !area_at(w,p.source)) {p.why=PlaceNoArea;return p;}
    std::vector<uint8_t> touched(HexCount,0);std::vector<uint16_t> came(HexCount,0);
    auto touch=[&](unsigned c){for(unsigned h:hex_disc(c,1))touched[h]=1;};
    touch(field<uint16_t>(a,off::AreaCenter));touch(area_create_centre(*born));
    for(const Op &o:now) {
        if(o.kind==OpKind::AreaMove && o.a==area)touch(o.b);
        if(o.kind==OpKind::HexArea && o.b==area)came[o.a]=static_cast<uint16_t>(o.c);
    }
    p.ops=now;if(p.gate)drop_gate_ops(p.ops,p.gate,area_city(w,area));
    p.ops.erase(std::remove_if(p.ops.begin(),p.ops.end(),[&](const Op &o){
        switch(o.kind) {
        case OpKind::AreaCreate:case OpKind::AreaBase:case OpKind::AreaKind:case OpKind::AreaMove:case OpKind::GateTurn:case OpKind::GateAngle:case OpKind::AreaFieldSet:case OpKind::PlaceName:return o.a==area;
        case OpKind::HexArea:return o.b==area;
        case OpKind::AreaLink:return (o.a&0xFFFFu)==area || (o.a>>16)==area;
        default:return false;
        }}),p.ops.end());
    for(Op &o:p.ops)if((o.kind==OpKind::AreaCreate || o.kind==OpKind::HexArea) && o.c==area)o.c=origin;
    std::vector<uint16_t> to(HexCount,0);std::vector<uint8_t> ground(HexCount,0);
    for(const Op &o:p.ops) {
        if(o.kind==OpKind::HexArea)to[o.a]=static_cast<uint16_t>(o.b);
        else if(o.kind==OpKind::Terrain)ground[o.a]=static_cast<uint8_t>(o.b);
    }
    const unsigned plain=ring_ground(w,field<uint16_t>(a,off::AreaCenter));
    for(unsigned h=0;h<HexCount;++h) {
        uint8_t *x=hex_at(w,h);if(!x || field<uint16_t>(x,off::HexArea)!=area)continue;
        unsigned was=0;for(const Op &o:now)if(o.kind==OpKind::HexArea && o.a==h && o.c) {was=o.c;break;}
        if(!was || was==area)was=origin;
        unsigned next=to[h]?void_heir(now,to[h]):0u;if(!next || !area_at(w,next))next=void_heir(now,came[h]);
        if(!next || next==area || !area_at(w,next))next=p.source;
        if((to[h]?to[h]:was)!=next)p.ops.push_back(Op{OpKind::HexArea,h,next,was});   // the area it came from was removed meanwhile: a new game needs the cell told (2026-12-19)
        p.cells.push_back(h);p.put.push_back(Op{OpKind::HexArea,h,next,0});
        if(!in_cells(p.areas,next))p.areas.push_back(next);
        const unsigned t=field<uint8_t>(x,off::HexTerrain);
        if(!touched[h])continue;
        unsigned g=ground[h]?ground[h]:original && original[h]!=0xFF?original[h]:paintable_terrain(t)?t:plain;
        if(!paintable_terrain(g))g=plain;
        if(g!=t)p.put.push_back(Op{OpKind::Terrain,h,g,0});
    }
    p.why=PlaceOk;
    return p;
}
inline void apply_place_remove(const World &w,const PlaceRemovePlan &p,unsigned area) {
    for(const Op &o:p.put) {
        uint8_t *x=hex_at(w,o.a);
        if(o.kind==OpKind::Terrain)field<uint8_t>(x,off::HexTerrain)=static_cast<uint8_t>(o.b);
        else {field<uint16_t>(x,off::HexArea)=static_cast<uint16_t>(o.b);++field<uint16_t>(area_at(w,o.b),off::AreaTiles);}
    }
    uint8_t *a=area_slot(w,area);field<uint16_t>(a,off::AreaTiles)=0;field<uint8_t>(a,off::AreaInitBase)=0;   // the area counts as none again
}
// The number a new city takes: an original one that is out of use (the edits took its city off the map), otherwise (baseid-42) the first free one
// from 127 down to the highest new gate. A new number that went out of use is taken again.
inline unsigned free_city(const World &w,const std::vector<Op> &ops) {
    for(unsigned b=1;b<FirstTribeCity;++b)if(base_slot(w,b) && !base_at(w,b))return b;
    unsigned gates=MaxBase;for(const Op &o:ops)if(o.kind==OpKind::BaseCreate)gates=std::max(gates,new_base(o));
    for(unsigned b=LastCity;b>gates;--b)if(building_slot(w,b) && !(new_city(b) && base_at(w,b)) && !building_at(w,b))return b;
    return 0;
}
struct LateState;struct LateShot;   // void_late_model.h
// An area's place made another kind. `drop` = the new gate whose ops go away (gate -> town / port). baseid-38: `gone` = the city / original gate that
// goes out of use and `heir`, the city that takes over; `city` = the number the new city takes; `into` = the area that takes the cells (지우기).
struct PlaceKindPlan {bool fall=false;   // edui1228-30: the last city of a force may go, the force falls with it
    unsigned why=PlaceBadOp,from=0,drop=0,gate=0,angle=0,gone=0,heir=0,city=0,into=0;std::vector<unsigned> cells;std::vector<Op> ops;
    std::vector<Op> list;std::shared_ptr<const LateState> state;std::shared_ptr<const LateShot> world;};   // baseid-129: the whole list with the void in it, when a newforce is in the list
inline unsigned plan_base_void(const World &w,const std::vector<Op> &now,unsigned area,bool area_goes,PlaceKindPlan &p);   // of p.gone: p.heir, p.ops (base_void_model.h)
inline PlaceKindPlan plan_place_kind(const World &w,const std::vector<Op> &now,unsigned area,unsigned kind) {
    PlaceKindPlan p;uint8_t *a=area_at(w,area);p.from=area_kind_now(w,area);
    if(!a || !p.from) {p.why=PlaceNoArea;return p;}
    if(p.from==kind) {p.why=PlaceSame;return p;}
    const unsigned c=field<uint16_t>(a,off::AreaCenter);p.drop=gate_number_of(now,area);
    if(p.from==TerrainCity || (p.from==TerrainGate && !p.drop)) {
        p.gone=building_on(w,c);if(!land_base(p.gone)) {p.why=PlaceOriginal;return p;}
        p.why=plan_base_void(w,now,area,false,p);if(p.why)return p;
    }
    unsigned walls=0;
    if(kind==TerrainCity) {
        p.heir=p.heir?p.heir:area_city(w,area);if(!base_at(w,p.heir)) {p.why=PlaceNoHome;return p;}
        p.city=free_city(w,now);if(!p.city) {p.why=PlaceCitiesFull;return p;}
        walls=63;
    }
    if(kind==TerrainGate) {
        const unsigned home=p.gone?p.heir:field<uint8_t>(a,off::AreaHomeBase);
        if(!city_number(home) || !base_at(w,home)) {p.why=PlaceNoHome;return p;}
        p.gate=free_new_gate(now);if(!p.gate) {p.why=PlaceGatesFull;return p;}
        walls=gate_walls_for(w,c,p.angle,[&](unsigned x){uint8_t *m=hex_at(w,x);return m && field<uint16_t>(m,off::HexArea)==area;},p.gone);
        if(!walls) {p.why=PlaceWall;return p;}
    }
    const Op op=area_kind_op(area,kind,walls,ring_ground(w,c));
    p.why=area_kind_check(w,op,true);if(p.why)return p;
    p.cells.push_back(c);for(unsigned k=0;k<6;++k) {const unsigned n=hex_step(c,k);if(n<HexCount)p.cells.push_back(n);}
    p.ops.push_back(op);
    if(p.gate)p.ops.push_back(base_create_op(p.gate,0,c,p.angle,area));
    if(p.city) {
        p.ops.push_back(base_stand_op(p.city,area));p.ops.push_back(Op{OpKind::BaseFound,p.city,p.heir,area});p.ops.push_back(Op{OpKind::AreaBase,area,p.city,0});
        for(const Op &o:place_name_ops(PlaceBase|p.city,place_name(w,area).substr(0,BaseNameMax)))p.ops.push_back(o);
        // baseid-114: the places next door come along when no other city is next door to them and their city has the same owner; the rest is the player's
        // choice (home_doubts, area_shape_model.h)
        const unsigned owner=base_force(w,p.heir);
        for(unsigned x:linked_areas(w,area)) {
            const unsigned was=area_city(w,x),gate=building_on(w,field<uint16_t>(area_at(w,x),off::AreaCenter));
            if(area_castle(w,x) || !city_number(was) || (was>=FirstTribeCity && was<=LastTribeCity) || base_force(w,was)!=owner || home_chosen(now,x))continue;
            if(gate>=FirstGate && gate<=LastNewBase && base_at(w,gate) && base_force(w,gate) && base_force(w,gate)!=owner)continue;   // another force's gate stands there
            const std::vector<NearCity> near_by=near_cities(w,x,p.gone);
            if(near_by.empty() || near_by[0].steps>1)p.ops.push_back(area_home_op(x,p.city,false));
        }
    }
    return p;
}
// baseid-38 지우기 of a city or an original gate: the base goes out of use, its ground opens, and its cells go to the neighbour area with the longest
// border (of the same city when there is one, so a gate's ground stays on its city's side). The area counts as none.
// baseid-130: a town, port or new gate of the edits too, when a city stood there once or the ground of a city came to it (PlaceCityFirst: the list
// cannot be told as if the place had never been). It had to be undone back to before the city, and 새 세력 empties 되돌리기.
// edui1228-30 (user 2026-12-28 「원작에 있는 거점도 지워야 편집기 의미가있짢아」): the towns and ports of the original go the same way; `fall` = a force's last city too.
inline PlaceKindPlan plan_area_void(const World &w,const std::vector<Op> &now,unsigned area,bool fall=false) {
    PlaceKindPlan p;p.fall=fall;uint8_t *a=area_at(w,area);p.from=area_kind_now(w,area);
    if(!a || !p.from) {p.why=PlaceNoArea;return p;}
    const unsigned c=field<uint16_t>(a,off::AreaCenter);p.gone=building_on(w,c);
    const bool castle=land_base(p.gone) && !gate_number_of(now,area);
    if(!castle) {p.gone=0;p.drop=gate_number_of(now,area);p.heir=area_city(w,area);}
    p.why=castle?plan_base_void(w,now,area,true,p):PlaceOk;
    if(p.why)return p;
    const unsigned home=p.gone && city_number(p.gone)?p.gone:p.heir;
    std::vector<unsigned> sides(MaxArea+1,0);
    for(unsigned h=0;h<HexCount;++h)if(uint8_t *x=hex_at(w,h))if(field<uint16_t>(x,off::HexArea)==area) {
        p.cells.push_back(h);unsigned n[6];const unsigned k=hex_neighbors(h,n);
        for(unsigned i=0;i<k;++i) {const unsigned s=field<uint16_t>(hex_at(w,n[i]),off::HexArea);if(s && s!=area && s<=MaxArea && area_at(w,s))++sides[s];}
    }
    for(const bool same:{true,false})for(unsigned s=1;s<=MaxArea && (!p.into || same);++s)
        if(sides[s] && (!same || area_city(w,s)==home) && (!p.into || sides[s]>sides[p.into]))p.into=s;
    if(!p.into) {p.why=PlaceSplit;return p;}
    p.ops.push_back(Op{OpKind::AreaVoid,area,p.into,ring_ground(w,c)});
    for(unsigned h:p.cells) {   // c = the cell's area before every edit, as the brush keeps it
        unsigned was=area;for(const Op &o:now)if(o.kind==OpKind::HexArea && o.a==h && o.c)was=o.c;
        p.ops.push_back(Op{OpKind::HexArea,h,p.into,was});
    }
    return p;
}
// ---- baseid-33 지역 인접선 (user 2026-12-18 「지역인접선 (4번키를 누르면 나오는)도 설정할 수 있었으면해. 인접한 지역끼리 선으로 연결하는 기능인데 이게
// 중요하거든」):   arealink <smaller area | larger area << 16> 0 <1 joined / 0 not>      keyed, common data (fixdefs), after compute_adjacency.
// Both areas' lists change (the game draws a line from the list of the area whose centre cell is the smaller number, 1888F0).
inline Op area_link_op(unsigned x,unsigned y,bool on) {return Op{OpKind::AreaLink,std::min(x,y)|(std::max(x,y)<<16),0,on?1u:0u};}
inline bool area_link_valid(const Op &o) {const unsigned x=o.a&0xFFFFu,y=o.a>>16;return x>=1 && x<y && y<=MaxArea && !o.b && o.c<=1;}
inline int link_slot(const Adjacency &l,unsigned other) {for(int i=0;i<8;++i)if(l.slot[i]==other)return i;return -1;}
inline bool link_on(const Adjacency &l,unsigned other) {const int i=link_slot(l,other);return i>=0 && (l.mask>>i&1u);}
inline bool link_set(Adjacency &l,unsigned other,bool on) {
    int i=link_slot(l,other);
    if(!on) {for(;i>=0;i=link_slot(l,other)) {l.slot[i]=0;l.mask=static_cast<uint8_t>(l.mask|(1u<<i));}return true;}   // an empty slot keeps its bit, as a lost neighbour's does
    if(i<0)i=link_slot(l,0);
    if(i<0)return false;   // eight neighbours already
    l.slot[i]=static_cast<uint16_t>(other);l.mask=static_cast<uint8_t>(l.mask|(1u<<i));return true;
}
inline Adjacency read_adjacency(const World &w,unsigned area) {
    Adjacency l{};uint8_t *a=area_at(w,area);if(!a)return l;
    for(unsigned i=0;i<8;++i)l.slot[i]=field<uint16_t>(a,off::AreaAdjacent+i*2);
    l.mask=field<uint8_t>(a,off::AreaAdjMask);return l;
}
inline bool areas_linked(const World &w,unsigned x,unsigned y) {return area_at(w,x) && area_at(w,y) && link_on(read_adjacency(w,x),y) && link_on(read_adjacency(w,y),x);}
// The area of the two whose eight places are taken (0 = they can be joined).
inline unsigned link_full(const World &w,unsigned x,unsigned y) {
    Adjacency p=read_adjacency(w,x),q=read_adjacency(w,y);
    return !link_set(p,y,true)?x:!link_set(q,x,true)?y:0u;
}
