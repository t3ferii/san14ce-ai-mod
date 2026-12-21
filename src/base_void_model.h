// 성·원작 관문 비우기와 빈 번호로 새 성 세우기 (baseid-38, 2026-12-18, docs/BASE_EXT_CREATE.md 10-9절). Included by scenario_editor_model.h inside namespace sedit, before
// apply_structure_op. The map's part (areakind, areavoid, basestand) is in place_edit_model.h.
//   basevoid  <base 1..61, a new city 62..127> <city that takes over> <area that goes away too, 0 none>    structural: people, officers' corps, the base's values
//   basefound <city number 1..46, 62..127> <home city> <its area>                                       structural: owner, corps and first values of the new city
// A voided base is the original object with its own "not in use" byte +0x69 and no building (both kept by the scenario copy and the save), so
// the original's alive tests 2355E0 / 2359B0 leave it out. At a new game the structural ops run before the map ops, so the object is still in
// use when they do; the areakind / areavoid op of the same edit takes it out, basestand puts the number back.
constexpr unsigned FoundGold=3000,FoundFood=15000,FoundTroops=3000,FoundMorale=70,FoundDurability=2000;
inline bool tribe_city(unsigned b) {return b>=FirstTribeCity && b<=LastTribeCity;}
// baseid-46 (user 2026-12-18 「그리고 이민족 성도 제거할 수 있게해줘 … 이민족 성 제거하면 이민족 무장들 전부 사망처리하고」): a tribe's city goes with the tribe: its
// forceextinct stands right before the basevoid, both before the first NewForce, so the city has no owner when it goes.
// baseid-99: BaseStays in c of both (never from the panel, only from fit_ops): a preset moves a city on the map, and in this scenario the city and the one
// that takes over are of two forces, or it is its force's last one. The city then goes to its new place with its owner, officers and goods; the land
// its old place had goes to the other city as the edit says.
constexpr uint32_t BaseStays=1u<<16;
inline unsigned place_area(const Op &o) {return o.c&~BaseStays;}
inline Op base_void_op(unsigned base,unsigned heir,unsigned area) {return Op{OpKind::BaseVoid,base,heir,area};}
inline Op base_found_op(unsigned city,unsigned home,unsigned area) {return Op{OpKind::BaseFound,city,home,area};}
inline bool city_op(unsigned b) {return b>=1 && b<=LastCity && (b<FirstGate || b>MaxBase);}   // a number that can be a city's
inline bool base_void_valid(const Op &o) {return o.a>=1 && o.a<=LastCity && city_op(o.b) && o.b!=o.a && place_area(o)<=MaxArea;}
inline bool base_found_valid(const Op &o) {return city_can_found(o.a) && city_op(o.b) && o.b!=o.a && place_area(o)>=1 && place_area(o)<=MaxArea;}
inline unsigned cities_of(const World &w,unsigned force) {unsigned n=0;for(unsigned b=1;b<=LastCity;b=next_city(b))n+=base_at(w,b) && base_force(w,b)==force;return n;}
inline bool leader_home(const World &w,unsigned base,unsigned status) {
    bool is=false;each_person(w,[&](unsigned,uint8_t *p){is=is || (field<uint8_t>(p,off::PersonStatus)==status && field<uint16_t>(p,off::PersonHome)==base);});return is;
}
inline unsigned base_void_check(const World &w,const Op &o) {
    if(o.kind!=OpKind::BaseVoid)return PlaceBadOp;
    if(!base_void_valid(o) || !base_at(w,o.a) || !base_at(w,o.b))return PlaceNoHome;
    const unsigned f=base_force(w,o.a),to=base_force(w,o.b);
    if(f && city_number(o.a)) {if(cities_of(w,f)<2)return PlaceLastCity;if(to!=f)return PlaceNoHome;}
    if(leader_home(w,o.a,StViceroy))return PlaceLeader;
    if(leader_home(w,o.a,StRuler) && (to!=f || leader_home(w,o.b,StViceroy)))return PlaceLeader;
    return PlaceOk;
}
inline unsigned base_cell(const World &w,unsigned base) {uint8_t *b=building_at(w,base);return b?field<uint16_t>(b,off::BuildingCell):HexCount;}
inline unsigned nearest_city_of(const World &w,unsigned base,unsigned f) {
    const unsigned at=base_cell(w,base);unsigned best=0,dist=~0u;
    for(unsigned b=1;b<=LastCity;b=next_city(b))if(b!=base && base_at(w,b) && base_force(w,b)==f) {const unsigned c=base_cell(w,b),d=c<HexCount && at<HexCount?hex_distance(at,c):~0u-1;if(d<dist) {dist=d;best=b;}}
    return best;
}
inline bool apply_base_void(const World &w,const Op &o) {
    // baseid-99: a preset meets what the panel never sends (base_void_check): the city that takes over may be another force's, a corps leader may live here.
    if(o.kind!=OpKind::BaseVoid || !base_void_valid(o) || !base_at(w,o.a) || !base_at(w,o.b))return false;
    uint8_t *b=base_at(w,o.a);const unsigned f=base_force(w,o.a),to=base_force(w,o.b),gone=place_area(o);
    if(o.c&BaseStays) {
        each_person(w,[&](unsigned,uint8_t *p) {uint16_t &loc=field<uint16_t>(p,off::PersonLocation);if(gone && loc==FirstAreaLocation+gone)loc=static_cast<uint16_t>(o.a);});
        for(unsigned a=1;a<=MaxArea;++a)if(area_city(w,a)==o.a)field<uint8_t>(area_at(w,a),off::AreaInitialForce)=static_cast<uint8_t>(to);
        return true;
    }
    if(f && city_number(o.a) && cities_of(w,f)<2)return false;
    if(leader_home(w,o.a,StRuler)) {   // the court moves first, with the officers of the city it comes to
        const unsigned seat=to==f?o.b:nearest_city_of(w,o.a,f);if(!seat)return false;
        move_base_corps(w,seat,field<uint8_t>(force_ruler(w,f),off::PersonCorps));
        if(!apply_ruler_move(w,f,seat))return false;
    }
    field<uint16_t>(b,off::BaseGovernor)=0;
    each_person(w,[&](unsigned id,uint8_t *p) {
        uint16_t &home=field<uint16_t>(p,off::PersonHome),&loc=field<uint16_t>(p,off::PersonLocation);
        const bool here=loc==o.a || (gone && loc==FirstAreaLocation+gone);
        if(home!=o.a && !here)return;
        const unsigned st=field<uint8_t>(p,off::PersonStatus),mine=person_force_of(w,p);
        unsigned dest=o.b;
        if(mine && mine!=to)if(uint8_t *r=force_alive(w,mine)?force_ruler(w,mine):nullptr) {   // a gate whose city belongs to another force: to their ruler
            const unsigned at=field<uint16_t>(r,off::PersonHome);if(at!=o.a && base_at(w,at))dest=at;
        }
        if(home==o.a) {
            home=static_cast<uint16_t>(dest);
            if(mine && base_force(w,dest)==mine)field<uint8_t>(p,off::PersonCorps)=field<uint8_t>(base_at(w,dest),off::BaseCorps);
        }
        if(here)loc=static_cast<uint16_t>(dest);
        if(st==StGovernor && !governs_a_base(w,id))field<uint8_t>(p,off::PersonStatus)=StPlain;
    });
    for(unsigned a=1;a<=MaxArea;++a)if(area_city(w,a)==o.a)field<uint8_t>(area_at(w,a),off::AreaInitialForce)=static_cast<uint8_t>(to);
    field<uint8_t>(b,off::BaseCorps)=0;field<uint32_t>(b,off::BaseGold)=0;field<uint32_t>(b,off::BaseFood)=0;empty_base_values(b);
    if(uint8_t *bd=building_slot(w,o.a))field<uint8_t>(bd,off::BuildingOwner)=0;
    return true;
}
inline bool apply_base_found(const World &w,const Op &o) {
    if(o.kind!=OpKind::BaseFound || !base_found_valid(o))return false;
    uint8_t *b=new_city(o.a)?base_slot(w,o.a):base_at(w,o.a),*home=base_at(w,o.b),*bd=building_slot(w,o.a),*a=area_at(w,place_area(o));if(!b || !home || !bd || !a)return false;
    if(o.c&BaseStays) {field<uint8_t>(a,off::AreaInitialForce)=static_cast<uint8_t>(base_force(w,o.a));return true;}
    const unsigned f=base_force(w,o.b);
    field<uint16_t>(b,off::BaseGovernor)=0;field<uint8_t>(b,off::BaseCorps)=field<uint8_t>(home,off::BaseCorps);
    field<uint32_t>(b,off::BaseGold)=FoundGold;field<uint32_t>(b,off::BaseFood)=FoundFood;
    empty_base_values(b);if(f) {field<uint32_t>(b,off::BaseTroops)=FoundTroops;field<uint8_t>(b,off::BaseMorale)=FoundMorale;}
    field<uint8_t>(b,base_field(BaseFieldSize).offset)=1;field<uint16_t>(b,off::BaseDurabilityCap)=FoundDurability;
    field<uint8_t>(bd,off::BuildingOwner)=static_cast<uint8_t>(f);field<uint16_t>(bd,off::BuildingDurability)=FoundDurability;
    field<uint8_t>(a,off::AreaInitialForce)=static_cast<uint8_t>(f);
    return true;
}
// When the state in front of the newforce is not known (void_late_model.h), the kinds have to do:
// an op of the list that a base's void may not be put before: it names the base or its heir, or it ends a force or reshapes its corps. The ops from
// the first NewForce on wait for the 세력선택 screen, after the original rebuild, and a base must be out of use before that.
inline bool names_base(const Op &o,unsigned b) {
    switch(o.kind) {
    case OpKind::PersonMove:case OpKind::PersonCapture:case OpKind::CorpsNew:return o.c==b;
    case OpKind::PersonRevive:case OpKind::PersonHomeSet:case OpKind::NewForce:case OpKind::RulerMove:return o.b==b;
    case OpKind::BaseOwner:case OpKind::CorpsBase:case OpKind::GovernorSet:case OpKind::BaseFieldSet:return o.a==b;
    case OpKind::BaseVoid:case OpKind::BaseFound:return o.a==b || o.b==b;
    default:return false;
    }
}
inline bool void_too_late(const std::vector<Op> &ops,unsigned base,unsigned heir) {
    bool late=false;
    for(const Op &o:ops) {
        late=late || o.kind==OpKind::NewForce;
        if(late && (names_base(o,base) || names_base(o,heir) || o.kind==OpKind::ForceDisband || o.kind==OpKind::ForceAbsorb || o.kind==OpKind::ForceExtinct || o.kind==OpKind::CorpsMerge || o.kind==OpKind::CorpsLeader))return true;
    }
    return false;
}
// The tribe dies before the first NewForce: no later op may have taken one of its officers out of it.
inline bool tribe_too_late(const std::vector<Op> &ops,unsigned tribe) {
    bool late=false;
    for(const Op &o:ops) {
        late=late || o.kind==OpKind::NewForce;
        if(late && (o.kind==OpKind::NewForce || o.kind==OpKind::PersonMove || o.kind==OpKind::PersonFree || o.kind==OpKind::PersonRevive) && tribe_of_officer(o.a)==tribe)return true;
    }
    return false;
}
// The tribes this list ends, bit 0 = 46: their raids (2AAC40, 1FC530) are bandits' from then on (native_base_create.inl).
inline unsigned ended_tribes(const std::vector<Op> &ops) {unsigned m=0;for(const Op &o:ops)if(o.kind==OpKind::ForceExtinct && tribe_force_number(o.a))m|=1u<<(o.a-FirstTribeForce);return m;}
// Who takes over: a gate's home city; for a city the nearest city of the same force (a court never moves into a corps leader's seat), for an
// empty city the nearest city.
inline unsigned void_heir(const World &w,unsigned base,unsigned area,unsigned f) {   // f = whose city it is when it goes (0 a tribe's: the tribe goes first)
    if(!city_number(base))return area_city(w,area);
    const unsigned at=base_cell(w,base);const bool court=f && leader_home(w,base,StRuler);
    unsigned best=0,dist=~0u;
    for(unsigned b=1;b<=LastCity;b=next_city(b)) {
        if(b==base || !base_at(w,b) || (f?base_force(w,b)!=f:tribe_city(b)) || (court && leader_home(w,b,StViceroy)))continue;
        const unsigned c=base_cell(w,b);if(c>=HexCount || at>=HexCount)continue;
        const unsigned d=hex_distance(at,c);if(d<dist) {dist=d;best=b;}
    }
    return best;
}
// The void of `base` with the areas it hands over, before the map op that takes it off the map. 0 or PlaceWhy.
inline unsigned late_void(const World &w,const std::vector<Op> &now,PlaceKindPlan &p);   // void_late_model.h
inline unsigned plan_base_void(const World &w,const std::vector<Op> &now,unsigned area,bool area_goes,PlaceKindPlan &p) {
    const unsigned base=p.gone;unsigned &heir=p.heir;std::vector<Op> &ops=p.ops;
    const unsigned owner=base_force(w,base),tribe=tribe_city(base) && tribe_force_number(owner)?owner:0u,f=tribe?0u:owner;
    if(f && city_number(base) && cities_of(w,f)<2)return PlaceLastCity;
    heir=void_heir(w,base,area,f);if(!heir)return f && leader_home(w,base,StRuler)?PlaceLeader:PlaceNoHome;
    const Op op=base_void_op(base,heir,area_goes?area:0u);
    if(!tribe)if(const unsigned why=base_void_check(w,op))return why;
    if(tribe && tribe_too_late(now,tribe))return PlaceAfterForce;
    if(tribe)ops.push_back(Op{OpKind::ForceExtinct,tribe,0,0});
    ops.push_back(op);
    if(const unsigned why=late_void(w,now,p)) {ops.clear();return why;}   // baseid-129
    // baseid-114 (user 2026-12-19 「임성함락되니까 그 주변거점이 다넘어가네」: all land of 소패 and 하비 had gone to the one city that took over): each place goes to
    // the nearest city that is left of the same owner, the one that takes over when there is none. Its land has that owner from the start (apply_base_void).
    for(unsigned a=1;a<=MaxArea;++a)if(area_at(w,a) && area_city(w,a)==base && !(area_goes && a==area)) {
        unsigned to=heir;for(const NearCity &n:near_cities(w,a,base))if(base_force(w,n.city)==base_force(w,heir)) {to=n.city;break;}
        ops.push_back(area_home_op(a,to,false));
    }
    return PlaceOk;
}
// A void goes before the first NewForce; every area op that named the base names its heir, so a load (the base is out of use already) finds a city.
inline bool put_placed(EditSet &s,const Op &o) {
    if(o.kind==OpKind::AreaVoid) {   // what the list says of the area itself has nothing to stand on any more
        s.ops.erase(std::remove_if(s.ops.begin(),s.ops.end(),[&](const Op &e) {
            return (e.kind==OpKind::PlaceName && e.a==o.a) || (e.kind==OpKind::AreaLink && ((e.a&0xFFFFu)==o.a || e.a>>16==o.a)) || (e.kind==OpKind::AreaFieldSet && e.a==o.a && load_level(e));}),s.ops.end());
    }
    const bool tribe=o.kind==OpKind::ForceExtinct && tribe_force_number(o.a);
    if(o.kind!=OpKind::BaseVoid && !tribe)return s.put(o);
    if(!op_valid(o))return false;
    if(!tribe) {
    for(Op &e:s.ops)if(e.kind==OpKind::AreaBase && e.b==o.a)e.b=o.b;
    s.ops.erase(std::remove_if(s.ops.begin(),s.ops.end(),[&](const Op &e){return (e.kind==OpKind::PlaceName && e.a==(PlaceBase|o.a)) || (e.kind==OpKind::CityProvince && e.a==o.a);}),s.ops.end());
    }
    size_t at=0;while(at<s.ops.size() && s.ops[at].kind!=OpKind::NewForce)++at;
    s.ops.insert(s.ops.begin()+static_cast<long long>(at),o);
    return true;
}
inline bool has_voids(const std::vector<Op> &ops) {for(const Op &o:ops)if(o.kind==OpKind::BaseVoid || is_new_city_op(o))return true;return false;}   // or a city with a new number
// A load, before any op: an area still named after a base that is out of use belongs to the city that took over (the ops after it say the rest).
inline unsigned settle_homes(const World &w,const std::vector<Op> &ops) {
    unsigned n=0;
    for(unsigned a=1;a<=MaxArea;++a)if(uint8_t *ar=area_at(w,a)) {
        unsigned b=field<uint8_t>(ar,off::AreaInitBase);const unsigned was=b;
        for(unsigned i=0;i<LastCity && b && !base_at(w,b);++i) {unsigned next=0;for(const Op &o:ops)if(o.kind==OpKind::BaseVoid && o.a==b)next=o.b;b=next;}
        if(b && b!=was) {field<uint8_t>(ar,off::AreaInitBase)=static_cast<uint8_t>(b);++n;}
    }
    return n;
}
// ---- neighbours of the bases (+0x58 u8[10], common data): the original lists, then each void and each new city of the edits in their order.
constexpr unsigned BaseLinkMax=10;
inline bool links_bases(const std::vector<Op> &ops) {if(has_voids(ops))return true;for(const Op &o:ops)if(o.kind==OpKind::BaseCreate)return true;return false;}
// The gate (original or new) that stands on an area's centre, 0 = none.
inline unsigned area_gate(const World &w,unsigned area) {
    uint8_t *a=area_at(w,area);if(!a)return 0;
    const unsigned b=building_on(w,field<uint16_t>(a,off::AreaCenter));return b>=FirstGate && b<=LastNewGate?b:0;
}
struct BaseLinks {uint8_t to[BaseLinkMax]={};
    bool has(unsigned b) const {for(uint8_t x:to)if(x==b)return true;return false;}
    void add(unsigned b) {if(!b || has(b))return;for(uint8_t &x:to)if(!x) {x=static_cast<uint8_t>(b);return;}}
    void drop(unsigned b) {BaseLinks n;for(uint8_t x:to)if(x && x!=b)n.add(x);*this=n;}
};
inline std::vector<BaseLinks> compute_base_links(const World &w,const std::vector<Op> &ops) {
    std::vector<BaseLinks> l(LastCity+1);
    for(unsigned b=1;b<=LastCity;b=next_base(b))if(uint8_t *o=base_slot(w,b))memcpy(l[b].to,o+BaseAdjacent,BaseLinkMax);
    for(const Op &o:ops) {
        if(o.kind==OpKind::BaseVoid) {
            const BaseLinks old=l[o.a];l[o.a]=BaseLinks{};
            for(unsigned b=1;b<=LastCity;b=next_base(b))if(l[b].has(o.a)) {l[b].drop(o.a);if(b!=o.b) {l[b].add(o.b);l[o.b].add(b);}}
            for(uint8_t b:old.to)if(b && b!=o.b && land_base(b)) {l[o.b].add(b);l[b].add(o.b);}
        } else if(o.kind==OpKind::BaseFound) {
            l[o.a]=BaseLinks{};
            const auto join=[&](unsigned b){if(b!=o.a && land_base(b) && base_at(w,b)) {l[o.a].add(b);l[b].add(o.a);}};
            join(o.b);
            // baseid-61: whatever its whole land touches, as the original lists have it (진류: 호뢰관 too), not only what its castle's area touches
            for(unsigned id=1;id<=MaxArea;++id)if(id==place_area(o) || (area_at(w,id) && area_city(w,id)==o.a))
                if(uint8_t *a=area_at(w,id))for(unsigned i=0;i<8;++i) {const unsigned n=field<uint16_t>(a,off::AreaAdjacent+i*2);join(area_city(w,n));join(area_gate(w,n));}
        }
    }
    // baseid-61 (user 2026-12-18 「우리가 추가한 성 관문도 그런식으로 자연스럽게 공격목표로 설정해야할거같아」): the original offers the neighbours of a corps' bases
    // as targets (군단정보 16, 231050) and starts from the target's own neighbours (N2001), so a new gate stands in both lists. Its home city first, then
    // the cities and gates of the areas its own area touches; a gate with nothing but its home city there (a dead end) looks one area further.
    // The gates come last: a full list (10) keeps its cities.
    for(const Op &o:ops)if(o.kind==OpKind::BaseCreate) {
        const unsigned g=new_base(o);if(g>LastNewGate || !base_at(w,g))continue;
        l[g]=BaseLinks{};
        const unsigned home=area_city(w,o.c);unsigned others=0;
        const auto join=[&](unsigned b){if(!b || b==g || b>LastCity || l[g].has(b) || !base_at(w,b))return;l[g].add(b);l[b].add(g);if(b!=home)++others;};
        join(home);
        const auto around=[&](unsigned area,const auto &visit){if(uint8_t *a=area_at(w,area))for(unsigned i=0;i<8;++i)if(const unsigned n=field<uint16_t>(a,off::AreaAdjacent+i*2))visit(n);};
        const auto take=[&](unsigned n){if(n!=o.c) {join(area_city(w,n));join(area_gate(w,n));}};
        around(o.c,take);
        if(!others)around(o.c,[&](unsigned n){around(n,take);});
    }
    // baseid-99: a neighbour whose ten places were taken when the pair was made takes it once one is free, so no pair is known to one side only.
    // New gates too (2026-12-19): a dead-end gate takes a farther one, whose own turn comes later and starts its list afresh.
    for(unsigned b=1;b<=LastCity;++b)for(const uint8_t x:BaseLinks(l[b]).to)if(x && x<=LastCity)l[x].add(b);
    return l;
}
// The places the old distance table (61 x 61, 2CF820) does not know: a number that stands somewhere else than in the original.
// (city_resettled: base_create_model.h)
