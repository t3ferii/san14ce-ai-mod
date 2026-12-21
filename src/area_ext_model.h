// 지역 추가 (AreaCreate), 1단계 시험 (2026-12-17, docs/AREA_EXT.md 3·6절). Included by scenario_editor_model.h inside namespace sedit.
//   areacreate <new area> <centre cell | centre terrain << 16> <source area>
// The new area takes the centre cell out of the source area (the other cells follow as ordinary hexarea ops) and the source's home city.
// Values by where the original keeps them:
//   common data, not in a save (rewritten after every load): name +0x10, +0x34, centre +0x3A, development refs, facility cap +0x6E,
//     adjacency +0x56/+0x66 (compute_adjacency), the cells' area and the centre's terrain
//   in the scenario / save (written once, at a new game): +0x35 home, population, security, initial force +0x6A
constexpr unsigned FirstFreeArea=344,LastFreeArea=499;   // object 500 exists too, but the original's 500x500 cost cache (1B9D4F0 +0xC0) is indexed with the raw area number: 500 writes past it
constexpr unsigned AreaRefs=0x42;   // u16 x 4: 치안·상업·농업·병영 기준 (structs.md 3.6)
constexpr unsigned TerrainTown=15,TerrainCity=16,TerrainGate=17,TerrainPort=18;
inline bool centre_ground(unsigned terrain) {return terrain>=1 && terrain<=11;}   // land an army walks on: not a ford, river, steep ground or a town
inline Op area_create_op(unsigned area,unsigned centre,unsigned terrain,unsigned source) {return Op{OpKind::AreaCreate,area,centre|(terrain<<16),source};}
inline unsigned area_create_centre(const Op &o) {return o.b&0xFFFFu;}
inline unsigned area_create_terrain(const Op &o) {return o.b>>16;}
inline bool area_create_valid(const Op &o) {
    const unsigned t=area_create_terrain(o);
    return o.a>=FirstFreeArea && o.a<=LastFreeArea && area_create_centre(o)<HexCount && t>=TerrainTown && t<=TerrainPort && o.c>=1 && o.c<=MaxArea && o.c!=o.a;
}
inline const wchar_t *area_create_name(unsigned terrain) {return terrain==TerrainPort?L"새항":terrain==TerrainGate?L"새관":terrain==TerrainCity?L"새도시":L"새마을";}
// 0 = can be made; otherwise the reason (log value).
enum AreaCreateWhy:unsigned {AreaCreateOk=0,AreaCreateBadOp,AreaCreateNoObject,AreaCreateTaken,AreaCreateNoSource,AreaCreateCell};
// Ground the centre can stand on when the op's turn comes (the ops before it may have moved the cell to another area or painted it).
inline bool area_create_cell_ok(const World &w,const Op &o) {
    const unsigned c=area_create_centre(o);uint8_t *h=hex_at(w,c);if(!h || field<uint16_t>(h,off::HexFacility) || !centre_ground(field<uint8_t>(h,off::HexTerrain)))return false;
    uint8_t *from=area_at(w,field<uint16_t>(h,off::HexArea));
    return !from || from==area_slot(w,o.a) || field<uint16_t>(from,off::AreaCenter)!=c;
}
inline unsigned area_create_check(const World &w,const Op &o) {
    if(o.kind!=OpKind::AreaCreate || !area_create_valid(o))return AreaCreateBadOp;
    if(!area_slot(w,o.a))return AreaCreateNoObject;
    if(area_at(w,o.a))return AreaCreateTaken;
    uint8_t *src=area_at(w,o.c),*h=hex_at(w,area_create_centre(o));
    if(!src || !base_at(w,field<uint8_t>(src,off::AreaInitBase)))return AreaCreateNoSource;
    if(!h || field<uint16_t>(h,off::HexArea)!=o.c || !area_create_cell_ok(w,o))return AreaCreateCell;
    return AreaCreateOk;
}
// Original bytes to keep before area_create writes (common data only). +0x34 last: the area is dead again once it is back.
struct AreaBytes {unsigned at,width;};
inline const std::vector<AreaBytes> &area_create_bytes() {
    static const std::vector<AreaBytes> list={{off::AreaName,18},{off::AreaCenter,2},{AreaRefs,2},{AreaRefs+2,2},{AreaRefs+4,2},{AreaRefs+6,2},{AreaBuildCap,1},{off::AreaInitBase,1}};
    return list;
}
// A new game / load makes a new area in two steps (baseid-29): its values first, before every op (area_prepare: other ops write to it too), its
// centre cell when the op's turn comes among the map ops (area_place_cell), where it finds what the edits before it made of the map.
// `new_game`: also the values that the scenario file / save carries.
inline unsigned area_prepare_check(const World &w,const Op &o) {
    if(o.kind!=OpKind::AreaCreate || !area_create_valid(o))return AreaCreateBadOp;
    if(!area_slot(w,o.a))return AreaCreateNoObject;
    if(area_at(w,o.a))return AreaCreateTaken;
    uint8_t *src=area_at(w,o.c);
    return src && base_at(w,field<uint8_t>(src,off::AreaInitBase))?AreaCreateOk:AreaCreateNoSource;
}
inline unsigned area_prepare(const World &w,const Op &o,bool new_game) {
    if(const unsigned why=area_prepare_check(w,o))return why;
    uint8_t *a=area_slot(w,o.a),*src=area_at(w,o.c);
    const wchar_t *name=area_create_name(area_create_terrain(o));bool end=false;
    for(unsigned i=0;i<9;++i) {if(!name[end?0:i])end=true;field<uint16_t>(a,off::AreaName+i*2)=end?0:static_cast<uint16_t>(name[i]);}
    field<uint16_t>(a,off::AreaCenter)=static_cast<uint16_t>(area_create_centre(o));
    for(unsigned i=0;i<4;++i)field<uint16_t>(a,AreaRefs+i*2)=field<uint16_t>(src,AreaRefs+i*2);
    field<uint8_t>(a,AreaBuildCap)=field<uint8_t>(src,AreaBuildCap);
    field<uint8_t>(a,off::AreaInitBase)=field<uint8_t>(src,off::AreaInitBase);
    if(new_game) {
        field<uint8_t>(a,off::AreaHomeBase)=field<uint8_t>(src,off::AreaInitBase);
        field<uint16_t>(a,off::AreaPopulation)=field<uint16_t>(src,off::AreaPopulation);
        field<uint8_t>(a,off::AreaSecurity)=field<uint8_t>(src,off::AreaSecurity);
        field<uint8_t>(a,off::AreaInitialForce)=field<uint8_t>(src,off::AreaInitialForce);
    }
    field<uint16_t>(a,off::AreaTiles)=0;
    return AreaCreateOk;
}
// false: the cell cannot carry the centre; the area is given up (dead again).
inline bool area_place_cell(const World &w,const Op &o) {
    uint8_t *a=area_at(w,o.a),*h=hex_at(w,area_create_centre(o));
    if(!a || field<uint16_t>(a,off::AreaCenter)!=area_create_centre(o))return false;
    if(!area_create_cell_ok(w,o)) {field<uint8_t>(a,off::AreaInitBase)=0;return false;}
    if(uint8_t *from=area_at(w,field<uint16_t>(h,off::HexArea))) {uint16_t &n=field<uint16_t>(from,off::AreaTiles);if(n)--n;}
    field<uint8_t>(h,off::HexTerrain)=static_cast<uint8_t>(area_create_terrain(o));
    field<uint16_t>(h,off::HexArea)=static_cast<uint16_t>(o.a);
    ++field<uint16_t>(a,off::AreaTiles);
    return true;
}
// Both steps at once (the edit session; the caller may have looked with area_create_check first).
inline unsigned area_create(const World &w,const Op &o,bool new_game) {
    if(const unsigned why=area_create_check(w,o))return why;
    if(const unsigned why=area_prepare(w,o,new_game))return why;
    return area_place_cell(w,o)?AreaCreateOk:AreaCreateCell;
}
// The op's result is in the world already (the edit session).
inline bool area_created(const World &w,const Op &o) {
    uint8_t *a=area_at(w,o.a),*h=hex_at(w,area_create_centre(o));
    return a && h && field<uint16_t>(a,off::AreaCenter)==area_create_centre(o) && field<uint16_t>(h,off::HexArea)==o.a;
}
// After all map ops: cells of `area` that its centre cell does not reach (0 = one piece); the centre itself must be in the area.
inline unsigned area_loose_cells(const World &w,unsigned area) {
    uint8_t *a=area_at(w,area);if(!a)return HexCount;
    std::vector<uint8_t> mine(HexCount,0);unsigned total=0;
    for(unsigned h=0;h<HexCount;++h)if(uint8_t *x=hex_at(w,h))if(field<uint16_t>(x,off::HexArea)==area) {mine[h]=1;++total;}
    const unsigned centre=field<uint16_t>(a,off::AreaCenter);
    if(centre>=HexCount || !mine[centre])return total?total:1u;
    std::vector<unsigned> stack{centre};mine[centre]=0;unsigned reached=1;
    while(!stack.empty()) {
        const unsigned h=stack.back();stack.pop_back();unsigned n[6];const unsigned c=hex_neighbors(h,n);
        for(unsigned k=0;k<c;++k)if(mine[n[k]]) {mine[n[k]]=0;++reached;stack.push_back(n[k]);}
    }
    return total-reached;
}
