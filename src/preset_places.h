// te1222-31 (user 2026-12-22 「시나리오A 편집해서 프리셋저장한걸 시나리오 B가서 프리셋으로 적용하는건데 … 지형자료는 시나리오마다 똑같단말야 성배치도 같고 그래서
// 프리셋으로 옮길 수 있어야해」): a preset's places (cities, gates, ports, towns, areas and their land) go into the scenario on the screen, in the order a new
// game makes them: the new areas' values, the structure, the map ops with the terrain as they stand in the list, the values. Included by
// scenario_editor_model.h inside namespace sedit, last. The game's own lists and objects are the DLL's part (scenario_editor_preset_places.inl).
inline bool hard_place_op(OpKind k) {   // without it the ops behind it stand on nothing: its whole place is left out
    return k==OpKind::AreaCreate || k==OpKind::AreaKind || k==OpKind::BaseCreate || k==OpKind::BaseVoid || k==OpKind::BaseFound || k==OpKind::BaseStand || k==OpKind::AreaVoid || k==OpKind::AreaMove || k==OpKind::GateTurn;
}
// What plant_places does; the rest (definitions, officers' values, the drawing of the ground) goes the way it went before.
inline bool planted(const Op &o) {
    if(ground_draw_op(o.kind) || person_op(o.kind)!=false)return o.kind==OpKind::PersonMove || o.kind==OpKind::PersonCapture || o.kind==OpKind::PersonRevive || o.kind==OpKind::PersonHomeSet || o.kind==OpKind::PersonFree || o.kind==OpKind::PersonKill;
    return map_level(o.kind) || structural_op(o.kind) || o.kind==OpKind::GateFree || o.kind==OpKind::BaseFieldSet || o.kind==OpKind::AreaFieldSet || o.kind==OpKind::AreaNeutral || o.kind==OpKind::PlaceName || o.kind==OpKind::AreaLink || o.kind==OpKind::BaseLink || o.kind==OpKind::CityProvince || o.kind==OpKind::RiverRule;
}
template<class A,class B> inline Op renumbered(Op o,A area,B base) {
    const auto flagged=[&](uint32_t c){return static_cast<uint32_t>(area(c&~BaseStays))|(c&BaseStays);};
    switch(o.kind) {
    case OpKind::AreaCreate:o.a=area(o.a);o.c=area(o.c);break;
    case OpKind::BaseCreate:o.a=(o.a&~0xFFu)|base(o.a&0xFFu);o.c=area(o.c);break;
    case OpKind::HexArea:o.b=area(o.b);o.c=area(o.c);break;
    case OpKind::AreaBase:o.a=area(o.a);o.b=base(o.b);break;
    case OpKind::AreaMove:case OpKind::AreaKind:case OpKind::GateTurn:case OpKind::GateAngle:case OpKind::AreaFieldSet:case OpKind::AreaNeutral:o.a=area(o.a);break;
    case OpKind::AreaVoid:o.a=area(o.a);o.b=area(o.b);break;
    case OpKind::BaseStand:o.a=base(o.a);o.b=area(o.b);break;
    case OpKind::BaseFound:case OpKind::BaseVoid:o.a=base(o.a);o.b=base(o.b);o.c=flagged(o.c);break;
    case OpKind::PlaceName:o.a=place_is_base(o.a)?PlaceBase|base(place_id(o.a)):area(o.a);break;
    case OpKind::AreaLink:o=area_link_op(area(o.a&0xFFFFu),area(o.a>>16),o.c!=0);break;
    case OpKind::BaseLink:o=base_link_op(base(o.a&0xFFFFu),base(o.a>>16),o.c!=0);break;
    case OpKind::GateFree:case OpKind::BaseFieldSet:case OpKind::CityProvince:case OpKind::RiverRule:case OpKind::BaseOwner:case OpKind::GovernorSet:case OpKind::CorpsBase:o.a=base(o.a);break;
    case OpKind::PersonMove:case OpKind::PersonCapture:case OpKind::CorpsNew:o.c=base(o.c);break;
    case OpKind::PersonRevive:case OpKind::PersonHomeSet:case OpKind::NewForce:case OpKind::RulerMove:o.b=base(o.b);break;
    default:break;
    }
    return o;
}
// The numbers of the preset's new areas, gates and cities as they are free here (`now` = the edits of this scenario). A place this scenario already
// has from the same edit keeps the number it has here, so the same preset twice names the same places.
inline std::vector<Op> settle_numbers(const World &w,const std::vector<Op> &now,const std::vector<Op> &ops) {
    std::map<unsigned,unsigned> areas,bases;std::set<unsigned> used_area,used_base;
    for(const Op &o:now) {if(o.kind==OpKind::AreaCreate)used_area.insert(o.a);if(o.kind==OpKind::BaseCreate)used_base.insert(new_base(o));if(o.kind==OpKind::BaseFound)used_base.insert(o.a);}
    const auto area=[&](unsigned a){const auto i=areas.find(a);return i==areas.end()?a:i->second;};
    const auto base=[&](unsigned b){const auto i=bases.find(b);return i==bases.end()?b:i->second;};
    std::set<unsigned> same;
    for(const Op &o:ops)if(o.kind==OpKind::AreaCreate)for(const Op &e:now)if(e.kind==OpKind::AreaCreate && e.b==o.b && !same.count(e.a)) {areas[o.a]=e.a;same.insert(e.a);break;}
    for(const Op &o:ops)if(o.kind==OpKind::AreaCreate && !areas.count(o.a)) {
        unsigned n=o.a;if(used_area.count(n) || area_at(w,n))for(n=FirstFreeArea;n<=LastFreeArea && (used_area.count(n) || !area_slot(w,n) || area_at(w,n));++n);
        areas[o.a]=n;used_area.insert(n);   // past the last one: not valid, so the place is left out
    }
    std::set<unsigned> known;
    for(const Op &o:ops)if(o.kind==OpKind::BaseCreate)for(const Op &e:now)if(e.kind==OpKind::BaseCreate && e.c==area(o.c) && !known.count(new_base(e))) {bases[new_base(o)]=new_base(e);known.insert(new_base(e));break;}
    for(const Op &o:ops)if(is_new_city_op(o))for(const Op &e:now)if(is_new_city_op(e) && place_area(e)==area(place_area(o)) && !known.count(e.a)) {bases[o.a]=e.a;known.insert(e.a);break;}
    unsigned gate=FirstNewBase;
    for(const Op &o:ops)if(o.kind==OpKind::BaseCreate && !bases.count(new_base(o))) {while(used_base.count(gate))++gate;bases[new_base(o)]=gate;used_base.insert(gate);}
    unsigned city=LastCity;
    for(const Op &o:ops)if(is_new_city_op(o) && !bases.count(o.a)) {
        unsigned n=o.a;if(used_base.count(n) || base_at(w,n) || building_at(w,n)) {   // as free_city: a building of that number too
           while(city>MaxBase && (used_base.count(city) || base_at(w,city) || building_at(w,city)))--city;n=city>MaxBase?city:0xFFu;}
        bases[o.a]=n;used_base.insert(n);
    }
    std::vector<Op> out;for(const Op &o:ops)if(o.kind!=OpKind::BaseState)out.push_back(renumbered(o,area,base));
    return out;
}
// Which ops of the list make one place (or places that hang on one another by a number): 0 = none, else the same number for all of them.
struct PlaceGroups {
    std::vector<unsigned> root,of;
    unsigned find(unsigned x) {while(root[x]!=x)x=root[x]=root[root[x]];return x;}
    void join(unsigned x,unsigned y) {root[find(x)]=find(y);}
};
inline unsigned base_area_now(const World &w,unsigned b) {const unsigned c=base_at(w,b)?base_cell(w,b):HexCount;uint8_t *h=c<HexCount?hex_at(w,c):nullptr;return h?field<uint16_t>(h,off::HexArea):0u;}
inline PlaceGroups place_groups(const World &w,const std::vector<Op> &ops) {
    constexpr unsigned B=MaxArea+1,Size=B+256;PlaceGroups g;g.root.resize(Size);for(unsigned i=0;i<Size;++i)g.root[i]=i;
    std::vector<uint8_t> in(Size,0),voided(MaxArea+1,0),fresh(MaxArea+1,0);std::map<unsigned,unsigned> gone_of;   // force -> the base it loses
    const auto area=[](unsigned a){return a<=MaxArea?a:0u;};const auto base=[=](unsigned b){return B+(b&0xFFu);};
    const auto both=[&](unsigned x,unsigned y){in[x]=in[y]=1;g.join(x,y);};
    for(const Op &o:ops)switch(o.kind) {
    case OpKind::AreaCreate:in[area(o.a)]=fresh[area(o.a)]=1;break;
    case OpKind::AreaKind:case OpKind::AreaMove:case OpKind::GateTurn:in[area(o.a)]=1;break;
    case OpKind::AreaVoid:in[area(o.a)]=voided[area(o.a)]=1;break;
    case OpKind::BaseCreate:both(area(o.c),base(new_base(o)));break;
    case OpKind::BaseStand:both(area(o.b),base(o.a));break;
    case OpKind::BaseFound:both(area(place_area(o)),base(o.a));break;
    case OpKind::BaseVoid: {const unsigned a=place_area(o)?place_area(o):base_area_now(w,o.a);in[base(o.a)]=1;if(a)both(area(a),base(o.a));if(const unsigned f=base_force(w,o.a))gone_of[f]=o.a;break;}
    default:break;
    }
    in[0]=0;
    const auto id=[&](unsigned node){return node<Size && in[node]?g.find(node)+1:0u;};
    for(const Op &o:ops) {
        unsigned n=0;
        switch(o.kind) {
        case OpKind::AreaCreate:case OpKind::AreaKind:case OpKind::AreaMove:case OpKind::GateTurn:case OpKind::GateAngle:case OpKind::AreaVoid:case OpKind::AreaFieldSet:case OpKind::AreaNeutral:n=id(area(o.a));break;
        case OpKind::BaseCreate:n=id(base(new_base(o)));break;
        case OpKind::BaseStand:case OpKind::BaseFound:case OpKind::BaseVoid:case OpKind::GateFree:case OpKind::BaseFieldSet:case OpKind::CityProvince:case OpKind::RiverRule:n=id(base(o.a));break;
        case OpKind::PlaceName:n=place_is_base(o.a)?id(base(place_id(o.a))):id(area(o.a));break;
        // baseid-94: land that follows a city which goes or comes is that city's part; alone it gave the land of a city that stayed to the next one
        case OpKind::AreaBase:n=id(base(o.b));if(!n)n=id(area(o.a));if(!n && area_at(w,o.a))n=id(base(area_city(w,o.a)));break;
        case OpKind::HexArea: {uint8_t *h=hex_at(w,o.a);const unsigned at=h?field<uint16_t>(h,off::HexArea):0u;n=area(o.b) && fresh[area(o.b)]?id(area(o.b)):at<=MaxArea && voided[at]?id(at):0u;break;}
        case OpKind::AreaLink: {const unsigned x=area(o.a&0xFFFFu),y=area(o.a>>16);n=fresh[x] || voided[x]?id(x):fresh[y] || voided[y]?id(y):0u;break;}
        case OpKind::BaseLink:n=id(base(o.a&0xFFFFu));if(!n)n=id(base(o.a>>16));break;
        case OpKind::PersonMove:case OpKind::PersonCapture:n=o.c>MaxBase && o.c<=LastCity?id(base(o.c)):0u;break;
        case OpKind::PersonRevive:n=o.b>MaxBase && o.b<=LastCity?id(base(o.b)):0u;break;
        case OpKind::ForceExtinct:case OpKind::ForceDisband: {const auto i=gone_of.find(o.a);n=i==gone_of.end()?0u:id(base(i->second));break;}
        default:break;
        }
        g.of.push_back(n);
    }
    return g;
}
// The places of the list that stand here already by the very same steps (the same preset again). Their making ops go, what is said of them stays.
inline std::vector<Op> without_done_places(const World &w,const std::vector<Op> &now,const std::vector<Op> &ops) {
    const PlaceGroups g=place_groups(w,ops);std::set<unsigned> done;
    const auto step=[](Op o){if(o.kind==OpKind::BaseCreate) {o.a=0;o.b=0;}return o;};
    const auto same=[](const Op &x,const Op &y){return x.kind==y.kind && x.a==y.a && x.b==y.b && x.c==y.c;};
    const auto maps=[](OpKind k){return hard_place_op(k) && k!=OpKind::BaseVoid && k!=OpKind::BaseFound;};
    for(size_t i=0;i<ops.size();++i)if(maps(ops[i].kind) && !done.count(g.of[i])) {
        std::set<unsigned> land;std::vector<Op> mine,here;
        const auto of=[](const Op &o){return o.kind==OpKind::BaseCreate?o.c:o.kind==OpKind::BaseStand?o.b:o.a;};
        for(size_t k=0;k<ops.size();++k)if(g.of[k]==g.of[i] && maps(ops[k].kind)) {mine.push_back(step(ops[k]));land.insert(of(ops[k]));}
        for(const Op &o:now)if(maps(o.kind) && land.count(of(o)))here.push_back(step(o));
        bool all=here.size()>=mine.size();for(size_t k=0;all && k<mine.size();++k)all=same(here[here.size()-mine.size()+k],mine[k]);
        if(all)done.insert(g.of[i]);
    }
    // One value of the map or of a place: what this list says last of it is what the edits here said last.
    const auto told=[](OpKind k){return k==OpKind::Terrain || k==OpKind::HexArea || k==OpKind::AreaBase || k==OpKind::PlaceName || k==OpKind::AreaLink || k==OpKind::BaseLink || k==OpKind::GateAngle || k==OpKind::AreaFieldSet || k==OpKind::AreaNeutral ||
        k==OpKind::CityProvince || k==OpKind::RiverRule || k==OpKind::GateFree || k==OpKind::BaseFieldSet;};
    const auto key=[](const Op &o){return std::make_tuple(static_cast<int>(o.kind),o.a,keyed(o.kind) || o.kind==OpKind::BaseFieldSet?o.b:0u);};
    std::map<std::tuple<int,uint32_t,uint32_t>,Op> last_now,last_here;
    for(const Op &o:now)if(told(o.kind))last_now[key(o)]=o;
    for(const Op &o:ops)if(told(o.kind))last_here[key(o)]=o;
    const auto known=[&](const Op &o) {
        if(!told(o.kind))return false;
        const auto x=last_now.find(key(o));if(x==last_now.end())return false;
        const Op &y=last_here[key(o)];return x->second.b==y.b && (o.kind==OpKind::HexArea || x->second.c==y.c);
    };
    // Where an officer is put: the last word on him here and in the list is the same, and he is there.
    const auto person=[](OpKind k){return k==OpKind::PersonMove || k==OpKind::PersonRevive || k==OpKind::PersonCapture || k==OpKind::PersonHomeSet || k==OpKind::PersonFree || k==OpKind::PersonKill;};
    std::map<uint32_t,Op> put_now,put_here;
    for(const Op &o:now)if(person(o.kind))put_now[o.a]=o;
    for(const Op &o:ops)if(person(o.kind))put_here[o.a]=o;
    const auto stays=[&](const Op &o) {
        if(!person(o.kind))return false;
        const auto x=put_now.find(o.a);const Op &y=put_here[o.a];if(x==put_now.end() || !same(x->second,y))return false;
        const unsigned to=y.kind==OpKind::PersonMove?y.c:y.kind==OpKind::PersonRevive?y.b:0u;uint8_t *q=person_num(w,o.a);
        return to && q && field<uint16_t>(q,off::PersonHome)==to && field<uint16_t>(q,off::PersonLocation)==to;
    };
    std::vector<Op> out;
    for(size_t i=0;i<ops.size();++i)if(!known(ops[i]) && !stays(ops[i]) && !(done.count(g.of[i]) && (hard_place_op(ops[i].kind) || ops[i].kind==OpKind::ForceExtinct || ops[i].kind==OpKind::ForceDisband)))out.push_back(ops[i]);
    return out;
}
inline bool put_early(EditSet &s,const Op &o) {   // put_placed, a city that comes in front of the first 새 세력 too
    const auto at=std::find_if(s.ops.begin(),s.ops.end(),[](const Op &e){return e.kind==OpKind::NewForce;});
    if(o.kind!=OpKind::BaseFound || at==s.ops.end())return put_placed(s,o);
    if(!op_valid(o))return false;
    s.ops.insert(at,o);return true;
}
constexpr size_t PlantOk=static_cast<size_t>(-1);
struct Plant {size_t failed=PlantOk;unsigned why=DropPlace;std::vector<uint8_t> refused;std::vector<Op> more;bool to_gates=false;std::set<size_t> kept;};   // refused: by op of the list; more: the area ops the terrain brings along
inline bool makes_gate(const std::vector<Op> &ops,unsigned n) {for(const Op &o:ops)if(o.kind==OpKind::BaseCreate && new_base(o)==n)return true;return false;}
// The list on the world. `back`: cells whose terrain goes back to the scenario's own first. `load`: writes a common-data op (none = a trial run).
template<class Load> inline Plant plant_places(const World &w,EditSet &s,const std::vector<Op> &ops,const std::vector<unsigned> &back,const std::vector<uint8_t> &ground,const std::vector<uint16_t> &land,Load load,bool trial) {
    Plant r;r.refused.assign(ops.size(),0);
    // 새 세력 in this scenario's edits: a new game makes it after the rebuild, a city goes or comes before that. So these ops stand in front of it in
    // the list. That fails only where an op behind it names a city that goes for good, or where the city was the last one of its force.
    const auto first=std::find_if(s.ops.begin(),s.ops.end(),[](const Op &o){return o.kind==OpKind::NewForce;});
    const std::vector<Op> late(first,s.ops.end());
    for(size_t i=0;i<ops.size() && !late.empty();++i) {
        const Op &o=ops[i];if(o.kind==OpKind::ForceDisband) {r.failed=i;r.why=DropAfterForce;return r;}
        if(o.kind!=OpKind::BaseVoid && o.kind!=OpKind::BaseFound)continue;
        // a city that goes or comes behind the 새 세력 does not stand yet where this op is put
        if(std::any_of(late.begin(),late.end(),[&](const Op &e){return (e.kind==OpKind::BaseVoid || e.kind==OpKind::BaseFound) && (e.a==o.a || e.a==o.b);})) {r.failed=i;r.why=DropAfterForce;return r;}
        if(o.kind!=OpKind::BaseVoid)continue;
        bool back_again=false;for(size_t k=i+1;k<ops.size();++k)back_again=back_again || (ops[k].kind==OpKind::BaseFound && ops[k].a==o.a);
        if(back_again)continue;
        // map1224-39: whose a gate is and what lies in it mean nothing once the gate is gone for good (「관도대전 편집 23」: baseowner 55 0). A city's owner is more: a force stands on it.
        const auto moot=[&](const Op &e){return o.a>=FirstGate && !city_number(o.a) && e.a==o.a && (e.kind==OpKind::BaseOwner || e.kind==OpKind::BaseFieldSet);};
        if(std::any_of(late.begin(),late.end(),[&](const Op &e){return names_base(e,o.a) && !moot(e);})) {r.failed=i;r.why=DropAfterForce;return r;}
        if(!trial) {const size_t from=static_cast<size_t>(std::find_if(s.ops.begin(),s.ops.end(),[](const Op &e){return e.kind==OpKind::NewForce;})-s.ops.begin());s.ops.erase(std::remove_if(s.ops.begin()+static_cast<std::ptrdiff_t>(from),s.ops.end(),moot),s.ops.end());}
    }
    std::vector<uint8_t> told(HexCount,0);for(const std::vector<Op> *l:{&ops,static_cast<const std::vector<Op> *>(&s.ops)})for(const Op &o:*l)if(o.kind==OpKind::HexArea && o.a<HexCount)told[o.a]=1;
    std::vector<unsigned> cells;
    const auto new_gate=[&](unsigned b){return new_gate_number(b) && !new_city(b) && (makes_gate(ops,b) || makes_gate(s.ops,b));};
    const auto after=[&](unsigned h,unsigned was){uint8_t *x=hex_at(w,h);if(was && !field<uint16_t>(x,off::HexArea) && !told[h]) {told[h]=1;r.more.push_back(Op{OpKind::HexArea,h,was,was});}cells.push_back(h);};
    for(unsigned h:back)if(uint8_t *x=h<ground.size()?hex_at(w,h):nullptr) {
        uint8_t &t=field<uint8_t>(x,off::HexTerrain);if((t>=TerrainTown && t<=TerrainPort) || cell_occupied(w,h))continue;
        const unsigned was=field<uint16_t>(x,off::HexArea);t=ground[h];leave_area(w,h);after(h,was);
        if(!trial)s.remove(OpKind::Terrain,h);
    }
    for(size_t i=0;i<ops.size();++i)if(is_new_city_op(ops[i]))if(uint8_t *b=base_slot(w,ops[i].a),*bd=building_slot(w,ops[i].a);b && bd && !field<uint8_t>(bd,off::BuildingType))field<uint8_t>(b,BaseDead)=0;   // in use for the structure, as at a new game
    for(size_t i=0;i<ops.size();++i)if(ops[i].kind==OpKind::AreaCreate && area_prepare(w,ops[i],true)) {r.failed=i;return r;}
    // A city that goes and stands again elsewhere: whom the edits behind the 새 세력 put into it (its ruler too) comes along, as the new game puts them there.
    struct Along {unsigned who,base;uint16_t home,at;};std::vector<Along> along;std::set<unsigned> again;
    for(const Op &o:ops)if(o.kind==OpKind::BaseFound && base_at(w,o.a) && std::any_of(late.begin(),late.end(),[&](const Op &e){return names_base(e,o.a);}))again.insert(o.a);
    if(!again.empty())each_person(w,[&](unsigned n,uint8_t *q) {
        const unsigned home=field<uint16_t>(q,off::PersonHome),at=field<uint16_t>(q,off::PersonLocation);
        for(const unsigned b:{home,at})if(again.count(b) && std::any_of(late.begin(),late.end(),[&](const Op &e){return e.a==n && names_base(e,b);})) {along.push_back({n,b,static_cast<uint16_t>(home),static_cast<uint16_t>(at)});break;}
    });
    bool homes=false;std::map<size_t,Op> stands_at;   // by op of the list: a new gate, with the centre its area has here at that step
    for(size_t i=0;i<ops.size();++i) {
        const Op &o=ops[i];if(map_level(o.kind) || load_level(o) || ground_draw_op(o.kind))continue;
        if(o.kind==OpKind::GateFree || (o.kind==OpKind::BaseFieldSet && new_gate(o.a)))continue;   // read from the list when the gate stands
        Op at=o;
        if(o.kind==OpKind::PersonMove && new_gate(o.c)) {at.c=gate_home_city(w,ops,o.c);if(!at.c)at.c=gate_home_city(w,s.ops,o.c);r.to_gates=true;}
        if(o.kind==OpKind::PersonRevive && new_gate(o.b)) {at.b=gate_home_city(w,ops,o.b);if(!at.b)at.b=gate_home_city(w,s.ops,o.b);r.to_gates=true;}
        const bool ok=o.kind!=OpKind::NewForce && op_valid(o) && (o.kind!=OpKind::PersonFieldSet || person_field_allowed(w,o.a,o.b)) && apply_structure_op(w,at);
        if(ok)continue;
        if(hard_place_op(o.kind)) {r.failed=i;return r;}
        r.refused[i]=1;
    }
    for(size_t i=0;i<ops.size();++i) {
        const Op &o=ops[i];if(!map_level(o.kind))continue;
        bool ok=op_valid(o);
        if(ok && o.kind==OpKind::BaseCreate) {ok=area_kind_now(w,o.c)==TerrainGate;if(ok)field<uint16_t>(area_at(w,o.c),AreaDirection)=static_cast<uint16_t>(new_base_direction(o));if(ok) {Op at=o;at=base_create_op(new_base(o),new_base_wall(o),field<uint16_t>(area_at(w,o.c),off::AreaCenter),new_base_direction(o),o.c);stands_at[i]=at;}}   // the gate itself stands when all is done
        else if(ok && o.kind==OpKind::Terrain) {
            uint8_t *x=hex_at(w,o.a);const unsigned was=x?field<uint16_t>(x,off::HexArea):0u;ok=x && apply_map_op(w,o,true);if(ok)after(o.a,was);
        } else if(ok)ok=apply_map_op(w,o,false);
        homes=homes || o.kind==OpKind::AreaBase;
        if(ok)continue;
        if(hard_place_op(o.kind)) {r.failed=i;return r;}
        r.refused[i]=1;
    }
    for(size_t i=0;i<ops.size();++i)if(ops[i].kind==OpKind::AreaBase && !r.refused[i])if(const unsigned c=area_castle(w,ops[i].a);c && c!=ops[i].b) {   // te1222-52: a city stands there in the end (this list's or the edits' here): its own land stays its own
        r.kept.insert(i);if(area_city(w,ops[i].a)!=c)apply_map_op(w,Op{OpKind::AreaBase,ops[i].a,c,0},false);
    }
    for(unsigned h:cells)if(uint8_t *x=hex_at(w,h))if(!field<uint16_t>(x,off::HexArea) && !impassable_terrain(field<uint8_t>(x,off::HexTerrain))) {   // opened ground an older list says nothing of
        unsigned a=h<land.size() && area_at(w,land[h])?land[h]:nearest_area(w,h);
        for(const Op &o:s.ops)if(o.kind==OpKind::HexArea && o.a==h && area_at(w,o.b))a=o.b;
        const Op o{OpKind::HexArea,h,a,0};if(a && apply_map_op(w,o,false))r.more.push_back(o);
    }
    if(homes)settle_gates(w);
    if(trial)return r;
    for(const Along &x:along)if(uint8_t *q=person_num(w,x.who);q && base_at(w,x.base) && (field<uint8_t>(q,off::PersonStatus)==StFree || base_force(w,x.base)==person_force_of(w,q))) {field<uint16_t>(q,off::PersonHome)=x.home;field<uint16_t>(q,off::PersonLocation)=x.at;}
    for(const Op &o:late)if(o.kind==OpKind::BaseFieldSet && again.count(o.a) && op_valid(o))apply_structure_op(w,o);
    if(!again.empty())settle_world(w);
    for(size_t i=0;i<ops.size();++i) {
        const Op &o=ops[i];if(!load_level(o) || (o.kind==OpKind::PlaceName && place_is_base(o.a) && new_gate(place_id(o.a))) || (o.kind==OpKind::BaseFieldSet && new_gate(o.a)))continue;
        if(!op_valid(o) || !load(o))r.refused[i]=1;
    }
    std::set<unsigned> moved;   // the cities that went away, or took over from one, in the edits here and in this list as well
    const auto voids=[](const std::vector<Op> &l){return std::any_of(l.begin(),l.end(),[](const Op &o){return o.kind==OpKind::BaseVoid;});};
    if(voids(s.ops) && voids(ops))for(const std::vector<Op> *l:{&ops,static_cast<const std::vector<Op> *>(&s.ops)})for(const Op &o:*l)if(o.kind==OpKind::BaseVoid) {moved.insert(o.a);moved.insert(o.b);}
    for(const Op &o:ops)if(o.kind==OpKind::BaseCreate)s.ops.erase(std::remove_if(s.ops.begin(),s.ops.end(),[&](const Op &e){return e.kind==OpKind::BaseCreate && (new_base(e)==new_base(o) || e.c==o.c);}),s.ops.end());   // made again by this list
    for(size_t i=0;i<ops.size();++i)if(!r.refused[i] && !r.kept.count(i) && !ground_draw_op(ops[i].kind) && !put_early(s,stands_at.count(i)?stands_at[i]:ops[i]))r.refused[i]=1;
    for(size_t i=0;i<s.ops.size();)if(const Op e=s.ops[i];e.kind==OpKind::BaseCreate && (!area_at(w,e.c) || area_kind_now(w,e.c)!=TerrainGate)) {drop_gate_ops(s.ops,new_base(e),area_at(w,e.c)?area_city(w,e.c):0u);i=0;}else ++i;   // a gate of the edits here whose place is another one now
    for(const Op &o:r.more)s.put(o);
    for(unsigned a=1;a<=MaxArea && !moved.empty();++a)if(uint8_t *x=area_at(w,a)) {   // a new game does both lists' cities first, then the map: whose each town is in the end is said
        const unsigned b=field<uint8_t>(x,off::AreaInitBase);if(!moved.count(b) || !base_at(w,b) || base_area_now(w,b)==a)continue;
        const Op o{OpKind::AreaBase,a,b,0};s.put(o);
    }
    // te1222-52 (found by the mixed rows): land the preset does not name (a new area of the edits here) kept the city that goes on the map, while the list named its heir; its gate
    // could not stand again. It goes to the nearest city of that heir's owner, as plan_base_void gives the land of a city.
    for(unsigned a=1;a<=MaxArea;++a)if(uint8_t *x=area_slot(w,a)) {
        const unsigned b=field<uint8_t>(x,off::AreaInitBase);if(!b || !city_number(b))continue;
        unsigned heir=0;for(const Op &o:s.ops)if(o.kind==OpKind::AreaBase && o.a==a)heir=o.b;
        if(base_at(w,b)) {if(heir && heir!=b)s.put(Op{OpKind::AreaBase,a,b,0});continue;}   // the new game gives it to whom the map shows
        if(!heir || !base_at(w,heir)) {heir=b;for(const Op &o:ops)if(o.kind==OpKind::BaseVoid && o.a==heir)heir=o.b;}
        if(!base_at(w,heir))continue;
        for(const NearCity &n:near_cities(w,a,b))if(base_force(w,n.city)==base_force(w,heir)) {heir=n.city;break;}
        const Op o{OpKind::AreaBase,a,heir,0};if(apply_map_op(w,o,false))s.put(o);
    }
    if(!late.empty())for(const Op &o:ops)if(o.kind==OpKind::BaseFound && base_at(w,o.a))   // made in front of the 새 세력 it is its heir's of then; it is whose it is now
        if(std::any_of(late.begin(),late.end(),[&](const Op &e){return names_base(e,o.b) || names_base(e,o.a) || e.kind==OpKind::ForceDisband || e.kind==OpKind::ForceAbsorb || e.kind==OpKind::ForceExtinct;}))s.put(Op{OpKind::BaseOwner,o.a,base_force(w,o.a),0});
    return r;
}
// The list without the places that cannot stand here, tried on the world and put back by `restore`; what goes is told in `drops`.
template<class Restore> inline std::vector<Op> places_that_fit(const World &w,const EditSet &s,std::vector<Op> ops,const std::vector<unsigned> &back,const std::vector<uint8_t> &ground,const std::vector<uint16_t> &land,std::vector<Drop> &drops,Restore restore) {
    for(;;) {
        const PlaceGroups g=place_groups(w,ops);unsigned out=0;size_t bad=PlantOk;unsigned why=DropPlace;
        {EditSet t;t.ops=s.ops;const Plant p=plant_places(w,t,ops,back,ground,land,[](const Op &){return true;},true);bad=p.failed;why=p.why;restore();}
        if(bad==PlantOk)return ops;
        out=g.of[bad];std::vector<Op> left;
        for(size_t i=0;i<ops.size();++i)if(i==bad || (out && g.of[i]==out))drops.push_back(Drop{ops[i],why});else left.push_back(ops[i]);
        ops.swap(left);
    }
}
