// 새 관문 (BaseCreate), 첫 시험 (2026-12-18, docs/BASE_EXT_CREATE.md 3·4·6절). Included by scenario_editor_model.h inside namespace sedit.
//   basecreate <base 62..101 | kind 6 << 8 | wall << 16> <centre cell | direction in degrees << 16> <its area 1..499>
//   basestate  <base | offset of the gate object << 8> <u32> 0  (only in a save's marker: the original save has no room for base 62; one line per a)
// The area is made first by AreaCreate with centre terrain 17. wall = the ring 1 cells (bit k = hex_neighbors order) that become gate ground too:
// the original puts every ring 1 cell of terrain 17 into the gate (332DB0). Direction = area +0x70 (u16), read by the gate model (1C9630).
constexpr unsigned FirstNewBase=62,LastNewBase=255,LastNewGate=101,KindGate=6;   // at most 40 new gates (user 2026-12-18 「그럼 관문 상한을 40개로 하자」); their numbers run on from 62 without a gap
constexpr unsigned AreaDirection=0x70,BaseNumber=0x4E,BaseDead=0x69,BaseAdjacent=0x58,GateBytes=0xC0;
constexpr unsigned StateFirst=0x2C,StateLast=0x68;   // u32 words over every field the original save keeps of a base (2391C0: +0x2E..+0x69); no pointer in them
constexpr unsigned CityBytes=0x168,CityStateLast=0xD8;   // a new city: +0xB8 and +0xC8..+0xDB too (238710); +0xA8 and +0xB0 are pointers, +0xBC..+0xC7 common data
constexpr unsigned NewGateDurability=5000,NewGateTroops=3000,NewGateMorale=70;
// Set by the DLL while a new game / load replays the map ops: makes the gate of a basecreate when its turn comes (baseid-29).
inline bool (*base_maker)(const World &,const Op &)=nullptr;
inline unsigned new_base(const Op &o) {return o.a&0xFFu;}
inline unsigned new_base_wall(const Op &o) {return o.a>>16;}
inline unsigned new_base_centre(const Op &o) {return o.b&0xFFFFu;}
inline unsigned new_base_direction(const Op &o) {return o.b>>16;}
inline Op base_create_op(unsigned n,unsigned wall,unsigned centre,unsigned direction,unsigned area) {return Op{OpKind::BaseCreate,n|(KindGate<<8)|(wall<<16),centre|(direction<<16),area};}
inline bool base_create_valid(const Op &o) {
    return new_base(o)>=FirstNewBase && new_base(o)<=LastNewGate && ((o.a>>8)&0xFFu)==KindGate && new_base_wall(o)<64 && new_base_centre(o)<HexCount && new_base_direction(o)<360 && o.c>=1 && o.c<=LastFreeArea;   // an original town's area too (a town made a gate)
}
inline unsigned base_state_at(const Op &o) {return o.a>>8;}
inline bool base_state_word(unsigned at) {return (at>=StateFirst && at<=StateLast) || at==0xB8 || (at>=0xC8 && at<=CityStateLast);}
inline bool base_state_valid(const Op &o) {return new_base(o)>=FirstNewBase && !(base_state_at(o)&3u) && base_state_word(base_state_at(o));}
inline uint8_t *building_slot(const World &w,unsigned n) {return w.root && n<=MaxBuilding?*reinterpret_cast<uint8_t **>(w.root+off::BuildingTable+static_cast<size_t>(n)*8):nullptr;}   // the object, in use or not
// baseid-38: a city or original gate by its number, in use or not (baseid-42: a new city too).
inline uint8_t *base_slot(const World &w,unsigned b) {
    if(new_city(b))return extra_city(b);
    if(!w.root || !b || b>MaxBase)return nullptr;
    return *reinterpret_cast<uint8_t **>(w.root+(b<FirstGate?off::CityTable+b*8u:off::GateTable+(b-(FirstGate-1))*8u));
}
// baseid-131: the camera that opens a new game (4466E0 -> 4215E0) flies between two cities and asks neither whether it stands: the town of the
// player's ruler (city 1 when there is none) and the city the scenario names by number (1 -> 3, 2 -> 15, 3 -> 13). 421030 reads the position of the
// model (+158h) and the row of the city in a table of 52 (32DCA0: null for a new city), so a city without a model or above 51 ends the game.
constexpr unsigned CityModel=0x158,ModelPlace=0x10,OpeningCities=0x34;
inline uint8_t *opening_model(const uint8_t *c) {return c?*reinterpret_cast<uint8_t *const *>(c+CityModel):nullptr;}
inline bool opening_shows(const World &w,const uint8_t *c) {
    if(!opening_model(c))return false;
    for(unsigned n=1;n<OpeningCities;++n)if(base_slot(w,n)==c)return true;
    return false;
}
// The city itself, or the standing original one nearest to it on the map (a new city); with no place to go by, the first that stands.
inline uint8_t *opening_city(const World &w,uint8_t *c) {
    if(opening_shows(w,c))return c;
    const float *at=opening_model(c)?reinterpret_cast<const float *>(opening_model(c)+ModelPlace):nullptr;
    uint8_t *best=nullptr;float least=0;
    for(unsigned n=1;n<OpeningCities;++n) {
        uint8_t *o=base_slot(w,n);if(!opening_model(o))continue;
        const float *p=reinterpret_cast<const float *>(opening_model(o)+ModelPlace);
        const float far_off=at?(p[0]-at[0])*(p[0]-at[0])+(p[2]-at[2])*(p[2]-at[2]):0.0f;
        if(!best || far_off<least) {best=o;least=far_off;}
    }
    return best;
}
// What 4215E0 gets. A city the edits took away is followed to the one that took its land over (heir[b], 0 = none), then to the nearest the
// camera has a place for (user 2026-12-19: the event stays, the camera goes to a city that stands).
struct OpeningPair {uint8_t *home,*scene;};
inline uint8_t *opening_place(const World &w,uint8_t *c,const uint8_t *heir) {
    if(!c)return nullptr;
    unsigned n=0;for(unsigned b=1;b<=LastCity;++b)if((b<OpeningCities || b>MaxBase) && base_slot(w,b)==c)n=b;
    for(unsigned step=0;n && step<=LastCity && !opening_model(c) && heir[n];++step) {n=heir[n];if(uint8_t *next=base_slot(w,n))c=next;else break;}
    return opening_model(c)?opening_city(w,c):nullptr;
}
inline OpeningPair opening_pair(const World &w,uint8_t *home,uint8_t *scene,const uint8_t *heir) {
    uint8_t *s=opening_place(w,scene,heir),*h=opening_place(w,home,heir);
    return {h?h:opening_city(w,nullptr),s};
}
inline void opening_heirs(const std::vector<Op> &ops,uint8_t (&heir)[LastCity+1]) {   // a city founded again under its number stands again
    for(uint8_t &h:heir)h=0;
    for(const Op &o:ops)if(o.a && o.a<=LastCity) {if(o.kind==OpKind::BaseVoid && o.b<=LastCity)heir[o.a]=static_cast<uint8_t>(o.b);else if(o.kind==OpKind::BaseFound)heir[o.a]=0;}
}
inline bool city_resettled(const std::vector<Op> &ops,unsigned b) {for(const Op &o:ops)if(o.kind==OpKind::BaseFound && o.a==b)return true;return false;}
// 0 = can be made; otherwise the reason (log value).
enum BaseCreateWhy:unsigned {BaseCreateOk=0,BaseCreateBadOp,BaseCreateNoArea,BaseCreateNoHome,BaseCreateTaken,BaseCreateCell,BaseCreateSave,BaseCreateNoHooks,BaseCreateGap};
// moved_to: where the edit set's last centre move (areamove of the gate's area) puts it; a save holds the building there (baseid-17).
// all: the whole edit list while it is replayed (baseid-41, user 2026-12-18 「소패를 관문으로 바꿨나? ... 모델링이 안보여」: 소패 (city 10) became a gate and
// the number 10 went to 임성 after it). The homes of the areas are the last ones from the start of a replay, so the gate's city may be a number
// that is out of use at this op and stands again at a later one.
inline unsigned base_create_check(const World &w,const Op &o,bool new_game,unsigned moved_to=HexCount,const std::vector<Op> *all=nullptr) {
    if(o.kind!=OpKind::BaseCreate || !base_create_valid(o))return BaseCreateBadOp;
    uint8_t *a=area_at(w,o.c),*h=hex_at(w,new_base_centre(o)),*b=building_slot(w,new_base(o));
    if(!a || !h || field<uint16_t>(a,off::AreaCenter)!=new_base_centre(o) || field<uint16_t>(h,off::HexArea)!=o.c || field<uint8_t>(h,off::HexTerrain)!=TerrainGate)return BaseCreateNoArea;
    const unsigned home=area_city(w,o.c);
    const bool later=all && city_resettled(*all,home) && base_slot(w,home) && building_slot(w,home);
    if(!city_number(home) || (!later && (!base_at(w,home) || !building_at(w,home))))return BaseCreateNoHome;
    if(!b)return BaseCreateTaken;
    // A save carries the building: it must be the gate this op made. At a new game the slot must be free (no original scenario uses 62..255).
    if(!new_game) {
        const unsigned cell=field<uint16_t>(b,off::BuildingCell);
        return field<uint8_t>(b,off::BuildingType)==2 && (moved_to<HexCount?cell==moved_to:cell==new_base_centre(o))?BaseCreateOk:BaseCreateSave;
    }
    if(field<uint8_t>(b,off::BuildingType))return BaseCreateTaken;
    unsigned n[6];const unsigned c=hex_neighbors(new_base_centre(o),n);
    if(new_base_wall(o)>>c)return BaseCreateCell;
    for(unsigned k=0;k<c;++k)if(new_base_wall(o)>>k&1u) {uint8_t *x=hex_at(w,n[k]);if(!x || field<uint16_t>(x,off::HexFacility) || !paintable_terrain(field<uint8_t>(x,off::HexTerrain)))return BaseCreateCell;}
    return BaseCreateOk;
}
// Fills `gate` (fresh from the original constructor) and the map around it. The caller checked, and registers it in the game's lists.
inline void base_create(const World &w,const Op &o,uint8_t *gate,bool new_game) {
    const unsigned n=new_base(o),centre=new_base_centre(o);
    uint8_t *a=area_at(w,o.c),*b=building_slot(w,n);const unsigned home=area_city(w,o.c);
    uint8_t *city=base_slot(w,home),*from=building_slot(w,home);
    field<uint8_t>(gate,off::GateNumber)=static_cast<uint8_t>(n-(FirstGate-1));
    const wchar_t *name=area_create_name(TerrainGate);
    for(unsigned i=0;i<3 && name[i];++i)field<uint16_t>(gate,off::BaseName+i*2)=field<uint16_t>(gate,0x1A+i*2)=static_cast<uint16_t>(name[i]);
    field<uint16_t>(gate,BaseNumber)=static_cast<uint16_t>(n);field<uint8_t>(gate,BaseDead)=0;
    field<uint8_t>(gate,BaseAdjacent)=static_cast<uint8_t>(home);
    field<uint16_t>(a,AreaDirection)=static_cast<uint16_t>(new_base_direction(o));
    unsigned near_cells[6];const unsigned c=hex_neighbors(centre,near_cells);
    for(unsigned k=0;k<c;++k)if(new_base_wall(o)>>k&1u)if(uint8_t *x=hex_at(w,near_cells[k]))field<uint8_t>(x,off::HexTerrain)=static_cast<uint8_t>(TerrainGate);
    if(!new_game)return;   // the rest comes with the save (building) and its marker (basestate)
    field<uint8_t>(gate,off::BaseCorps)=field<uint8_t>(city,off::BaseCorps);
    field<uint32_t>(gate,off::BaseTroops)=NewGateTroops;field<uint8_t>(gate,off::BaseMorale)=NewGateMorale;
    field<uint16_t>(gate,off::BaseDurabilityCap)=NewGateDurability;
    field<uint16_t>(b,off::BuildingCell)=static_cast<uint16_t>(centre);field<uint8_t>(b,off::BuildingOwner)=field<uint8_t>(from,off::BuildingOwner);
    field<uint16_t>(b,off::BuildingDurability)=NewGateDurability;field<uint8_t>(b,0x16)=field<uint8_t>(from,0x16);
    field<uint8_t>(b,off::BuildingType)=2;   // last: the building is alive now
}
inline bool base_created(const World &w,const Op &o) {   // the gate stands (a load: where the last centre move left it)
    uint8_t *b=building_at(w,new_base(o));
    return b && field<uint8_t>(b,off::BuildingType)==2 && field<uint16_t>(b,off::BuildingCell)<HexCount;
}
// What a save's marker keeps of the gate, and back.
inline void base_state_ops(unsigned n,const uint8_t *gate,std::vector<Op> &out,bool city=false) {
    for(unsigned at=StateFirst;at<=(city?CityStateLast:StateLast);at+=4)if(base_state_word(at)) {uint32_t v;memcpy(&v,gate+at,4);out.push_back(Op{OpKind::BaseState,n|(at<<8),v,0});}
}
inline unsigned base_state_apply(const std::vector<Op> &ops,unsigned n,uint8_t *gate,bool city=false) {
    unsigned c=0;
    for(const Op &o:ops)if(o.kind==OpKind::BaseState && new_base(o)==n && base_state_valid(o) && (city || base_state_at(o)<=StateLast)) {memcpy(gate+base_state_at(o),&o.b,4);++c;}
    field<uint16_t>(gate,BaseNumber)=static_cast<uint16_t>(n);
    return c;
}
// ---- baseid-42: a new city. What the common data (fixdata) says of an original city comes from the city it was founded under: the most gold, food and
// troops (+0xBC, +0xC0, +0xC4), +0x68 and the 주 (+0xCE). The caller gives a fresh object; it is out of use until basestand.
constexpr unsigned CityCapGold=0xBC,CityState68=0x68;
inline void new_city_common(uint8_t *c,unsigned n,const uint8_t *home) {
    field<uint8_t>(c,off::GateNumber)=static_cast<uint8_t>(n);field<uint16_t>(c,BaseNumber)=static_cast<uint16_t>(n);
    if(!home)return;
    memcpy(c+CityCapGold,home+CityCapGold,12);c[CityState68]=home[CityState68];c[0xCE]=home[0xCE];
}
inline bool is_new_city_op(const Op &o) {return o.kind==OpKind::BaseFound && o.a>MaxBase;}
