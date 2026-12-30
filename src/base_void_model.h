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
// edui1228-30: a force that falls with its last city does so in front of the first newforce, and its number is free from then on. The original gives a new force
// (2AB710) the free number whose own ruler (+0x11E) is the officer or his +0xB2, else the highest of 38..45: were it this one, every later op would name another force.
inline bool force_number_taken(const World &w,const std::vector<Op> &ops,unsigned force) {
    uint8_t *r=entry(w,off::ForceTable,force);if(!r)return true;
    const unsigned own=field<uint16_t>(r,0x11E);
    for(const Op &o:ops)if(o.kind==OpKind::NewForce) {
        uint8_t *p=person_num(w,o.a);if(!p || (force>=38 && force<=45) || own==o.a || own==field<uint16_t>(p,0xB2))return true;
    }
    return false;
}
inline bool put_first(EditSet &s,const Op &o) {   // in front of the first newforce
    if(!op_valid(o))return false;
    size_t at=0;while(at<s.ops.size() && s.ops[at].kind!=OpKind::NewForce)++at;
    s.ops.insert(s.ops.begin()+static_cast<long long>(at),o);return true;
}
// The void of `base` with the areas it hands over, before the map op that takes it off the map. 0 or PlaceWhy.
inline unsigned late_void(const World &w,const std::vector<Op> &now,PlaceKindPlan &p);   // void_late_model.h
inline unsigned plan_base_void(const World &w,const std::vector<Op> &now,unsigned area,bool area_goes,PlaceKindPlan &p) {
    const unsigned base=p.gone;unsigned &heir=p.heir;std::vector<Op> &ops=p.ops;
    const unsigned owner=base_force(w,base),tribe=tribe_city(base) && tribe_force_number(owner)?owner:0u;
    const bool last=owner && !tribe && city_number(base) && cities_of(w,owner)<2;if(last && !p.fall)return PlaceLastCity;
    if(last && force_number_taken(w,now,owner))return PlaceAfterForce;
    const unsigned ends=last?owner:tribe,f=ends?0u:owner;
    heir=void_heir(w,base,area,f);if(!heir)return f && leader_home(w,base,StRuler)?PlaceLeader:PlaceNoHome;
    const Op op=base_void_op(base,heir,area_goes?area:0u);
    if(!ends)if(const unsigned why=base_void_check(w,op))return why;
    if(tribe && tribe_too_late(now,tribe))return PlaceAfterForce;
    if(ends)ops.push_back(Op{tribe?OpKind::ForceExtinct:OpKind::ForceDisband,ends,0,0});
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
            return (e.kind==OpKind::PlaceName && e.a==o.a) || (e.kind==OpKind::AreaLink && ((e.a&0xFFFFu)==o.a || e.a>>16==o.a)) || (e.kind==OpKind::AreaNeutral && e.a==o.a) || (e.kind==OpKind::AreaFieldSet && e.a==o.a && load_level(e));}),s.ops.end());
        for(Op &e:s.ops)if(e.kind==OpKind::TreasureOwner && e.c==TreasureHidden+o.a)e.c=TreasureHidden+o.b;   // edui1228-30: what is hidden there goes with the ground
    }
    const bool tribe=o.kind==OpKind::ForceExtinct && tribe_force_number(o.a);
    if(o.kind!=OpKind::BaseVoid && !tribe)return s.put(o);
    if(!op_valid(o))return false;
    if(!tribe) {
    for(Op &e:s.ops)if(e.kind==OpKind::AreaBase && e.b==o.a)e.b=o.b;
    s.ops.erase(std::remove_if(s.ops.begin(),s.ops.end(),[&](const Op &e){return (e.kind==OpKind::PlaceName && e.a==(PlaceBase|o.a)) || ((e.kind==OpKind::CityProvince || e.kind==OpKind::RiverRule) && e.a==o.a) || pair_of_base(e,o.a);}),s.ops.end());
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
// siegepath1224-9 (user 2026-12-24 「둘 다 만들어」): the neighbours of the cities and gates by hand:   baselink <smaller base | larger base << 16> 0 <1 neighbours / 0 not>
// The game attacks only what is a neighbour, or the neighbour of one that is not an enemy's (C2C60), and counts its front by the same list. A gate takes a
// place in it as a city does. Both sides know the pair, or neither: the original's own lists are so.
inline Op base_link_op(unsigned x,unsigned y,bool on) {return Op{OpKind::BaseLink,std::min(x,y)|(std::max(x,y)<<16),0,on?1u:0u};}
inline bool base_link_valid(const Op &o) {const unsigned x=o.a&0xFFFFu,y=o.a>>16;return x>=1 && x<y && y<=LastCity && !o.b && o.c<=1;}
inline bool pairs_bases(const std::vector<Op> &ops) {for(const Op &o:ops)if(o.kind==OpKind::BaseLink)return true;return false;}
inline bool remakes_links(const std::vector<Op> &ops) {if(has_voids(ops))return true;for(const Op &o:ops)if(o.kind==OpKind::BaseCreate || (o.kind==OpKind::TribeDef && o.b==TribeSettled && o.c))return true;return false;}
inline bool links_bases(const std::vector<Op> &ops) {return remakes_links(ops) || pairs_bases(ops);}
// The gate (original or new) that stands on an area's centre, 0 = none.
inline unsigned area_gate(const World &w,unsigned area) {
    uint8_t *a=area_at(w,area);if(!a)return 0;
    const unsigned b=building_on(w,field<uint16_t>(a,off::AreaCenter));return b>=FirstGate && b<=LastNewGate?b:0;
}
struct BaseLinks {uint8_t to[BaseLinkMax]={};
    bool has(unsigned b) const {for(uint8_t x:to)if(x==b)return true;return false;}
    void add(unsigned b) {if(!b || has(b))return;for(uint8_t &x:to)if(!x) {x=static_cast<uint8_t>(b);return;}}
    bool full() const {for(uint8_t x:to)if(!x)return false;return true;}
    void drop(unsigned b) {BaseLinks n;for(uint8_t x:to)if(x && x!=b)n.add(x);*this=n;}
};
// The pairs of the edits over the lists: those parted first, so that a place they free can be taken. A pair one side has no room for is left out.
inline void link_pairs(const World &w,const std::vector<Op> &ops,std::vector<BaseLinks> &l) {
    for(const bool on:{false,true})for(const Op &o:ops)if(o.kind==OpKind::BaseLink && base_link_valid(o) && (o.c!=0)==on) {
        const unsigned x=o.a&0xFFFFu,y=o.a>>16;if(!base_at(w,x) || !base_at(w,y))continue;
        if(!on) {l[x].drop(y);l[y].drop(x);continue;}
        if((!l[x].has(y) && l[x].full()) || (!l[y].has(x) && l[y].full()))continue;
        l[x].add(y);l[y].add(x);
    }
}
inline std::vector<BaseLinks> compute_base_links(const World &w,const std::vector<Op> &ops) {
    std::vector<BaseLinks> l(LastCity+1);
    for(unsigned b=1;b<=LastCity;b=next_base(b))if(uint8_t *o=base_slot(w,b))memcpy(l[b].to,o+BaseAdjacent,BaseLinkMax);
    if(!remakes_links(ops)) {link_pairs(w,ops,l);return l;}   // the other lists stay as the original has them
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
    // map1223-61: a map preset takes every city off the map and sets it down elsewhere (BaseStays), so each list has also gathered the neighbours the
    // heirs stood in for. Between a city that moved and another one set down, only a pair whose lands touch stays.
    std::vector<uint8_t> stood(LastCity+1,0);bool moved=false;
    for(const Op &o:ops) {if(o.kind==OpKind::BaseVoid)stood[o.a]=0;else if(o.kind==OpKind::BaseFound) {stood[o.a]=(o.c&BaseStays)?2:1;moved=moved || stood[o.a]==2;}}
    if(moved) {
        std::vector<uint8_t> touch((LastCity+1)*(LastCity+1),0);
        for(unsigned id=1;id<=MaxArea;++id)if(uint8_t *a=area_at(w,id))if(const unsigned x=area_city(w,id);x && x<=LastCity)
            for(unsigned i=0;i<8;++i)if(const unsigned n=field<uint16_t>(a,off::AreaAdjacent+i*2))if(const unsigned y=area_city(w,n);y && y<=LastCity && y!=x)touch[x*(LastCity+1)+y]=touch[y*(LastCity+1)+x]=1;
        const auto judged=[&](unsigned x,unsigned y){return stood[x] && stood[y] && (stood[x]==2 || stood[y]==2);};
        for(unsigned x=1;x<=LastCity;++x)for(const uint8_t y:BaseLinks(l[x]).to)if(y && y<=LastCity && judged(x,y) && !touch[x*(LastCity+1)+y]) {l[x].drop(y);l[y].drop(x);}
        for(unsigned x=1;x<=LastCity;++x)for(unsigned y=x+1;y<=LastCity;++y)if(judged(x,y) && touch[x*(LastCity+1)+y]) {l[x].add(y);l[y].add(x);}
    }
    // map1224-16: a tribe set down elsewhere (이민족 세우기). Its sorties pick among the neighbours of its city (2607E0 -> 231050), so the list is made of what
    // its land touches there; the cities it left forget it.
    for(unsigned f=FirstTribeForce;f<=LastTribeForce;++f)if(tribe_settled(ops,f)) {
        const unsigned c=tribe_home_city(f);if(!base_at(w,c))continue;
        for(unsigned b=1;b<=LastCity;++b)l[b].drop(c);
        l[c]=BaseLinks{};
        const auto join=[&](unsigned b){if(b && b!=c && b<=LastCity && base_at(w,b)) {l[c].add(b);l[b].add(c);}};
        for(unsigned id=1;id<=MaxArea;++id)if(uint8_t *a=area_at(w,id))if(area_city(w,id)==c)
            for(unsigned i=0;i<8;++i)if(const unsigned n=field<uint16_t>(a,off::AreaAdjacent+i*2)) {join(area_city(w,n));join(area_gate(w,n));}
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
    link_pairs(w,ops,l);
    return l;
}
// te1222-32 (user 2026-12-22 「원작에는 성과 성을 잇는 어떤 표가 존재한다면서? … 우리 편집기가 계산해서 볼 수 있었으면 좋겠어」): that list as the game
// has it now, and how many areas away each area is by the lines of key 4 (0 = no way, the area itself 1).
inline BaseLinks base_links_now(const World &w,unsigned b) {BaseLinks l;if(uint8_t *o=base_at(w,b))memcpy(l.to,o+BaseAdjacent,BaseLinkMax);return l;}
inline std::vector<uint16_t> area_steps(const World &w,unsigned from) {
    std::vector<uint16_t> ways(MaxArea+1,0);if(!from || from>MaxArea || !area_at(w,from))return ways;
    std::vector<unsigned> next{from};ways[from]=1;
    for(size_t i=0;i<next.size();++i) {
        const Adjacency l=read_adjacency(w,next[i]);
        for(unsigned k=0;k<8;++k) {const unsigned n=l.slot[k];if(n && n<=MaxArea && !ways[n] && areas_linked(w,next[i],n)) {ways[n]=static_cast<uint16_t>(ways[next[i]]+1);next.push_back(n);}}
    }
    return ways;
}
// te1222-37 (user 2026-12-23 「진군로1 장안 -> 한중 루트 뭐 이렇게 해서 진군론 12345..」): the areas an attack goes through, by the rule of the original's own
// list of a sortie (BC4F0 -> 9DBF0: area to area along the lines, never through a city; troops +0x18) and of mission_route_corridor. Who owns an area is left
// out on purpose, so two cities of one force show their way too. A gate on the way is passed only by its owner (9DBF0), so of two ways as long the one without
// a gate is taken, then the shorter one in hexes. The original makes no such list when the goal is more than MarchMost areas away.
constexpr unsigned MarchMost=7;
struct MarchTree {std::vector<uint16_t> steps,prev;};   // steps: 1 the start, 2 next door, 0 no way
inline MarchTree march_tree(const World &w,unsigned from,bool through=false) {   // through: over cities as well
    MarchTree t{std::vector<uint16_t>(MaxArea+1,0),std::vector<uint16_t>(MaxArea+1,0)};if(!from || from>MaxArea || !area_at(w,from))return t;
    std::vector<uint32_t> cost(MaxArea+1,0);std::vector<unsigned> next{from};t.steps[from]=1;
    const auto centre=[&](unsigned a) {return static_cast<unsigned>(field<uint16_t>(area_at(w,a),off::AreaCenter));};
    for(size_t i=0;i<next.size();++i) {
        const unsigned a=next[i];if(a!=from && !through && area_castle(w,a))continue;
        const Adjacency l=read_adjacency(w,a);
        for(const uint16_t n:l.slot) {
            if(!n || n>MaxArea || n==from || !areas_linked(w,a,n) || (t.steps[n] && t.steps[n]!=t.steps[a]+1))continue;
            const unsigned x=centre(a),y=centre(n);
            const uint32_t c=cost[a]+(x<HexCount && y<HexCount?hex_distance(x,y):0u)+(area_castle(w,n)?1000000u:area_kind_now(w,n)==TerrainGate?10000u:0u);
            if(!t.steps[n]) {t.steps[n]=static_cast<uint16_t>(t.steps[a]+1);next.push_back(n);} else if(c>=cost[n])continue;
            cost[n]=c;t.prev[n]=static_cast<uint16_t>(a);
        }
    }
    return t;
}
struct MarchWay {std::vector<uint16_t> areas;unsigned city=0,gates=0,hexes=0;};   // both ends in it, empty = no way; city: there is only a way through this one; gates between the ends
inline MarchWay march_way(const World &w,const MarchTree &t,unsigned to) {
    MarchWay r;if(!to || to>MaxArea || !t.steps[to])return r;
    for(unsigned a=to;a;a=t.prev[a])r.areas.push_back(static_cast<uint16_t>(a));
    std::reverse(r.areas.begin(),r.areas.end());
    for(size_t i=1;i+1<r.areas.size();++i) {if(const unsigned c=area_castle(w,r.areas[i])) {if(!r.city)r.city=c;} else r.gates+=area_kind_now(w,r.areas[i])==TerrainGate;}
    return r;
}
// te1222-41 (user 2026-12-23 「이런 루트를 다 보여주길 바랬는데 왜 성-성에서 한개밖에 안나오지」): every way the original makes for the pair, not the shortest
// alone. One calculation for the picture, the combat module and this editor's own march (march_relay.h roads, siegepath1224-7): the areas of the shortest
// way (cities counted as open ground, 98F80) are its budget, so a way may be one area longer; three ports in it = no way; when the second area lies next to
// the start the first is left out. It starts from every neighbour; BC4F0 only from the area its walking road enters first (331780).
constexpr size_t MarchWaysMost=march_relay::RoadsMost;
static_assert(MarchMost==march_relay::RoadMost && MaxArea==march_relay::Areas);
struct MarchMap {   // the areas for march_relay.h, whoever owns them
    const World &w;
    unsigned next(unsigned a,unsigned i) const {const Adjacency l=read_adjacency(w,a);const unsigned n=l.slot[i];return n && n<=MaxArea && link_on(l,n)?n:0u;}   // roads() asks both sides
    bool castle(unsigned a) const {return area_castle(w,a)!=0;}
    bool gate(unsigned a) const {return area_kind_now(w,a)==TerrainGate;}
    bool port(unsigned a) const {return area_kind_now(w,a)==TerrainPort;}
    unsigned span(unsigned a,unsigned b) const {const unsigned x=field<uint16_t>(area_at(w,a),off::AreaCenter),y=field<uint16_t>(area_at(w,b),off::AreaCenter);return x<HexCount && y<HexCount?hex_distance(x,y):0u;}
};
inline std::vector<MarchWay> march_ways(const World &w,unsigned from,unsigned to) {   // the shortest first, then without a gate, then by hexes
    std::vector<MarchWay> out;if(!from || !to || from>MaxArea || to>MaxArea || !area_at(w,from) || !area_at(w,to))return out;
    for(march_relay::Road &r:march_relay::roads(MarchMap{w},from,to,[](unsigned) {return true;})) {MarchWay m;m.areas=std::move(r.areas);m.gates=r.gates;m.hexes=r.hexes;out.push_back(std::move(m));}
    return out;
}
// te1222-50 (user 2026-12-23 「거점 점령하라는 그 부대 출진이 있거든 … 이것도 시각화해서 보면 좋을거같은데」): where a sortie that takes places can go, whoever owns them.
// The original's (29BA0 over 410F0): at most SortieMost areas from the castle (B7420), never a castle (234020) or a gate (234590), nor the fixed pairs of C2AB0.
constexpr unsigned SortieMost=3;
inline bool never_sortie(const World &w,unsigned base,unsigned a) {   // C2AB0; numbers of the original's own bases
    if(base>MaxBase)return false;
    const unsigned home=field<uint8_t>(area_at(w,a),off::AreaInitBase);
    switch(base) {
    case 9:return a==53;case 31:return home==43 || home==45 || home==46;case 36:return a==211;case 37:return a==311 || a==315 || a==331;
    case 39:return a==315 || a==331;case 43:case 45:return a==229 || a==286;case 46:return home==31;case 59:return a==309;default:return false;
    }
}
inline bool place_to_take(const World &w,unsigned a) {return a && a<=MaxArea && area_at(w,a) && field<uint16_t>(area_at(w,a),off::AreaCenter)<HexCount && !area_castle(w,a) && area_kind_now(w,a)!=TerrainGate;}
inline unsigned stands_in(const World &w,unsigned b) {uint8_t *o=base_at(w,b)?building_at(w,b):nullptr,*h=o?hex_at(w,field<uint16_t>(o,off::BuildingCell)):nullptr;return h?field<uint16_t>(h,off::HexArea):0u;}   // the area a base stands in
struct TakePlace {unsigned area=0,steps=0,hexes=0;};   // steps: 1 = next door
inline void nearest_first(std::vector<TakePlace> &v) {std::sort(v.begin(),v.end(),[](const TakePlace &a,const TakePlace &b) {return a.steps!=b.steps?a.steps<b.steps:a.hexes!=b.hexes?a.hexes<b.hexes:a.area<b.area;});}
inline std::vector<TakePlace> sortie_places(const World &w,unsigned base) {
    std::vector<TakePlace> out;const unsigned from=stands_in(w,base);if(!from || !area_at(w,from))return out;
    const std::vector<uint16_t> steps=area_steps(w,from);const unsigned cell=field<uint16_t>(area_at(w,from),off::AreaCenter);
    for(unsigned a=1;a<=MaxArea;++a)if(a!=from && steps[a]>1 && steps[a]<=SortieMost+1 && place_to_take(w,a) && !never_sortie(w,base,a))
        out.push_back({a,steps[a]-1u,cell<HexCount?hex_distance(cell,field<uint16_t>(area_at(w,a),off::AreaCenter)):0u});
    nearest_first(out);return out;
}
// The mod's 공성 분견대 (detach_bases, native_campaign.inl) when an army leaves `base` for the city `goal`: the places on the goal's own list, the nearest to the castle first.
inline std::vector<TakePlace> detachment_places(const World &w,unsigned base,unsigned goal) {
    std::vector<TakePlace> out;if(!city_number(base) || !city_number(goal) || !base_at(w,goal))return out;
    const unsigned from=stands_in(w,base),to=stands_in(w,goal);if(!from || !to || !area_at(w,from) || !area_at(w,to))return out;
    const Adjacency l=read_adjacency(w,to);const unsigned cell=field<uint16_t>(area_at(w,from),off::AreaCenter);
    for(unsigned i=0;i<8;++i)if((l.mask>>i&1) && place_to_take(w,l.slot[i]))out.push_back({l.slot[i],1u,cell<HexCount?hex_distance(cell,field<uint16_t>(area_at(w,l.slot[i]),off::AreaCenter)):0u});
    nearest_first(out);return out;
}
// The places the old distance table (61 x 61, 2CF820) does not know: a number that stands somewhere else than in the original.
// (city_resettled: base_create_model.h)
