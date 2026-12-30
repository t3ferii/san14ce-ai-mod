// te1222-31: 「이 시나리오에 적용」 of a preset with places. The planning and the order are preset_places.h; here are the game's lists, objects, gates and
// the one 되돌리기. Included by scenario_editor_dll.cpp in front of undo_last.
namespace preset_places {
static bool stood;   // the last apply left a step on the list of 되돌리기
struct Stand {std::vector<uint8_t> areas,bases;};   // what is in use, by number
static Stand stands(const sedit::World &w) {
    Stand s;s.areas.assign(sedit::MaxArea+1,0);s.bases.assign(sedit::LastCity+1,0);
    for(unsigned a=1;a<=sedit::MaxArea;++a)s.areas[a]=sedit::area_at(w,a)!=nullptr;
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))s.bases[b]=sedit::base_at(w,b)!=nullptr;
    return s;
}
static size_t whole_shot(const sedit::World &w,snap::Shot &s) {   // the gates are down; the number of pieces of the structure
    snap::take(w,s);const size_t structure=s.pieces.size();
    for(unsigned a=1;a<=sedit::MaxArea;++a)snap::add(s,sedit::area_slot(w,a),0x10,0x7A-0x10);
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b)) {
        uint8_t *o=sedit::base_slot(w,b);
        snap::add(s,o,0x2C,0x6A-0x2C);snap::add(s,o,sedit::off::BaseName,sedit::place_name_bytes(sedit::PlaceBase|b));snap::add(s,o,sedit::BaseAdjacent,sedit::BaseLinkMax);
        if(sedit::city_number(b)) {snap::add(s,o,sedit::base_field(sedit::BaseFieldSize).offset,1);snap::add(s,o,sedit::CityState,1);}
        snap::add(s,sedit::building_slot(w,b),8,0x18);
    }
    for(unsigned h=0;h<sedit::HexCount;++h)if(uint8_t *x=sedit::hex_at(w,h)) {snap::add(s,x,sedit::off::HexTerrain,1);snap::add(s,x,sedit::off::HexArea,2);snap::add(s,x,sedit::off::HexFacility,2);}
    return structure;
}
static void only_changed(snap::Shot &s,size_t from) {   // a map has 48,400 cells: 되돌리기 keeps the bytes that are others now. from: the pieces before it (the structure) stay
    snap::Shot out;out.owners.swap(s.owners);size_t at=0,i=0;
    for(const snap::Piece &p:s.pieces) {
        if(i++<from || memcmp(p.at,&s.bytes[at],p.len)) {out.pieces.push_back(p);out.bytes.insert(out.bytes.end(),s.bytes.begin()+static_cast<std::ptrdiff_t>(at),s.bytes.begin()+static_cast<std::ptrdiff_t>(at+p.len));}
        at+=p.len;
    }
    s=std::move(out);
}
static std::vector<unsigned> touched(const sedit::World &w,const std::vector<sedit::Op> &ops) {   // the areas whose place is made again on the map
    std::set<unsigned> s;
    for(const sedit::Op &o:ops)switch(o.kind) {
    case sedit::OpKind::AreaCreate:case sedit::OpKind::AreaKind:case sedit::OpKind::AreaMove:case sedit::OpKind::GateTurn:case sedit::OpKind::GateAngle:case sedit::OpKind::AreaVoid:s.insert(o.a);break;
    case sedit::OpKind::BaseStand:s.insert(o.b);break;
    case sedit::OpKind::BaseCreate:s.insert(o.c);break;
    case sedit::OpKind::BaseFound:case sedit::OpKind::BaseVoid:s.insert(sedit::place_area(o));s.insert(sedit::base_area_now(w,o.a));break;
    case sedit::OpKind::PlaceName:s.insert(sedit::place_is_base(o.a)?sedit::base_area_now(w,sedit::place_id(o.a)):o.a);break;
    default:break;
    }
    std::vector<unsigned> out;for(unsigned a:s)if(a>=1 && a<=sedit::MaxArea)out.push_back(a);
    return out;
}
// The game's own lists follow: what went out of use leaves them, what stands enters them. The new city numbers are said to the game in between.
static unsigned lists_out(const sedit::World &w,const Stand &was,const Stand &now) {
    for(unsigned a=1;a<=sedit::MaxArea;++a)if(was.areas[a] && !now.areas[a])area_call(w,sedit::area_slot(w,a),false);
    for(unsigned b=1;b<=sedit::LastCity;++b)if(was.bases[b] && !now.bases[b])base_lists(w,b,false);
    return base_ext_hooks::cities_now(w,edit::current.ops);
}
static bool lists_in(const sedit::World &w,const Stand &was,const Stand &now) {
    bool ok=true;
    for(unsigned a=1;a<=sedit::MaxArea;++a)if(!was.areas[a] && now.areas[a])ok=area_call(w,sedit::area_slot(w,a),true) && ok;
    for(unsigned b=1;b<=sedit::LastCity;++b)if(!was.bases[b] && now.bases[b])ok=base_lists(w,b,true) && ok;
    return ok;
}
static void redraw(const sedit::World &w,const std::vector<unsigned> &areas,const std::vector<unsigned> &cells) {
    for(unsigned h:cells)if(uint8_t *x=sedit::hex_at(w,h)) {const unsigned t=sedit::field<uint8_t>(x,sedit::off::HexTerrain);if(marks::sendable(h,t))marks::queue(h,t,cell_height(h));}
    refresh_owners();refresh_links();clear_cost_cache();marks::flush();
    for(unsigned a:areas)if(sedit::area_at(w,a)) {models::place(w,a);models::labels(w,a);}
    base_ext_hooks::mark_resettled(edit::current.ops);sync_corps_runtime(1);models::positions();lines_moved=true;end_stroke();
}
static void undo(const edit::Undo &u) {
    const sedit::World w=game_world();
    for(unsigned a:u.place_areas)place_off(w,a);
    if(u.gates)base_ext_hooks::gates_down(w);
    fixdefs::restore_links();
    const Stand now=stands(w);
    for(unsigned a=1;a<=sedit::MaxArea;++a)if(now.areas[a] && !u.stood_areas[a])area_call(w,sedit::area_slot(w,a),false);   // while they are what they were when they came in
    for(unsigned b=1;b<=sedit::LastCity;++b)if(now.bases[b] && !u.stood_bases[b])base_lists(w,b,false);
    snap::restore(w,*u.raw);sedit::walled_areas()=u.walled;edit::current.ops=u.all_ops;sedit::late_state()=u.late;
    base_ext_hooks::people_known();
    base_ext_hooks::cities_now(w,edit::current.ops);
    Stand was;was.areas=u.stood_areas;was.bases=u.stood_bases;lists_in(w,now,was);
    if(u.gates)gates_again(w);
    redraw(w,u.place_areas,u.move_cells);
}
// The list on the running map. Returns the ops that went in; the rest is in `drops`. `back`: cells that get the scenario's own terrain first.
static std::vector<sedit::Op> apply(std::vector<sedit::Op> ops,const std::vector<unsigned> &back,std::vector<sedit::Drop> &drops) {
    end_stroke();++edit::change_serial;
    const sedit::World w=game_world();
    edit::Undo u;u.places=true;u.all_ops=edit::current.ops;u.late=sedit::late_state();u.raw.reset(new snap::Shot);u.walled=sedit::walled_areas();
    u.gates=gate_ops(edit::current.ops) || gate_ops(ops);u.place_areas=touched(w,ops);
    for(unsigned a:u.place_areas)place_off(w,a);
    if(u.gates)base_ext_hooks::gates_down(w);
    fixdefs::restore_links();
    for(const sedit::Op &o:ops)if(sedit::is_new_city_op(o) && !sedit::new_city(o.a)) {   // without it the city's place is left out below
        unsigned like=sedit::base_slot(w,o.b)?o.b:0u;for(unsigned b=1;!like && b<sedit::FirstGate;++b)if(sedit::base_at(w,b))like=b;
        base_ext_hooks::new_city(w,o.a,like);
    }
    const Stand was=stands(w);u.stood_areas=was.areas;u.stood_bases=was.bases;
    const size_t structure=whole_shot(w,*u.raw);
    std::vector<uint8_t> ground(sedit::HexCount,0);std::vector<uint16_t> land(sedit::HexCount,0);
    for(unsigned h=0;h<sedit::HexCount;++h)if(uint8_t *x=sedit::hex_at(w,h)) {ground[h]=sedit::field<uint8_t>(x,sedit::off::HexTerrain);land[h]=sedit::field<uint16_t>(x,sedit::off::HexArea);}
    // common data: back to the original for any other game
    for(unsigned a=1;a<=sedit::MaxArea;++a)if(uint8_t *x=sedit::area_at(w,a)) {
        fixdefs::note(x,x+sedit::AreaDirection,2,fixdefs::AreaPlain,a);fixdefs::note(x,x+sedit::off::AreaCenter,2,fixdefs::AreaPlain,a);fixdefs::note(x,x+sedit::off::AreaInitBase,1,fixdefs::AreaPlain,a);
    }
    for(const sedit::Op &o:ops)if(o.kind==sedit::OpKind::AreaCreate)if(uint8_t *x=sedit::area_slot(w,o.a))if(!sedit::area_at(w,o.a))for(const sedit::AreaBytes &b:sedit::area_create_bytes())fixdefs::note(x,x+b.at,b.width,fixdefs::AreaPlain,o.a);
    ops=sedit::places_that_fit(w,edit::current,std::move(ops),back,origin::ground,origin::land,drops,[&]{snap::restore(w,*u.raw);sedit::walled_areas()=u.walled;});
    sedit::Plant p;unsigned why=0;
    if(!ops.empty() || !back.empty())p=sedit::plant_places(w,edit::current,ops,back,origin::ground,origin::land,[&](const sedit::Op &o){return fixdefs::write_op(w,o);},false);
    const Stand now=stands(w);
    if(p.failed!=sedit::PlantOk)why=0x100u|static_cast<unsigned>(ops[p.failed].kind);
    if(!why)if(const unsigned no=lists_out(w,was,now))why=0x200u|no;
    if(!why && !lists_in(w,was,now))why=0x300;
    if(!why && sedit::first_deferred(edit::current)<edit::current.ops.size())sedit::late_state().reset();   // the picture in front of the 새 세력 is of the map before this
    for(unsigned h=0;h<sedit::HexCount;++h)if(uint8_t *x=sedit::hex_at(w,h))if(sedit::field<uint8_t>(x,sedit::off::HexTerrain)!=ground[h] || sedit::field<uint16_t>(x,sedit::off::HexArea)!=land[h]) {u.move_cells.push_back(h);marks::note(h,ground[h]);}
    if(why) {
        undo(u);for(const sedit::Op &o:ops)drops.push_back(sedit::Drop{o,sedit::DropRefused});
        editor_log("scenario_editor_preset_places_failed",why,static_cast<unsigned>(ops.size()));return {};
    }
    {   // cells that keep their terrain and get another height
        std::vector<uint8_t> seen(sedit::HexCount,0);for(unsigned h:u.move_cells)seen[h]=1;
        for(const sedit::Op &o:ops)if(o.kind==sedit::OpKind::Terrain && o.a<sedit::HexCount && !seen[o.a]) {seen[o.a]=1;u.move_cells.push_back(o.a);marks::note(o.a,ground[o.a]);}
    }
    sedit::settle_choices(w,edit::current.ops);
    std::set<unsigned> grown;for(unsigned h:u.move_cells) {grown.insert(land[h]);grown.insert(sedit::field<uint16_t>(sedit::hex_at(w,h),sedit::off::HexArea));}
    for(unsigned a:u.place_areas)if(!grown.count(a))if(uint8_t *x=sedit::area_at(w,a))area_values(x,false);
    for(unsigned a:grown)if(a>=1 && a<=sedit::MaxArea)if(uint8_t *x=sedit::area_at(w,a))area_values(x,true);
    only_changed(*u.raw,structure);   // compared as they were kept, without the gates
    std::map<unsigned,unsigned> gate_area,gate_now;for(const sedit::Op &o:edit::current.ops)if(o.kind==sedit::OpKind::BaseCreate)gate_area[sedit::new_base(o)]=o.c;
    if(u.gates)gates_again(w);
    if(p.to_gates) {   // gates_again closes the gaps in the numbers: the officers go to the gate of the same area
        std::vector<sedit::Op> go;for(const sedit::Op &o:edit::current.ops)if(o.kind==sedit::OpKind::BaseCreate) {go.push_back(o);for(const auto &g:gate_area)if(g.second==o.c)gate_now[g.first]=sedit::new_base(o);}
        const auto same=[](unsigned a){return a;};const auto now_at=[&](unsigned b){const auto i=gate_now.find(b);return i==gate_now.end()?b:i->second;};
        for(const sedit::Op &o:ops)if(o.kind!=sedit::OpKind::BaseCreate)go.push_back(sedit::renumbered(o,same,now_at));
        if(sedit::people_to_gates(w,go))sedit::settle_world(w);
    }
    redraw(w,u.place_areas,u.move_cells);
    std::vector<sedit::Op> in;for(size_t i=0;i<ops.size();++i)if(p.refused[i])drops.push_back(sedit::Drop{ops[i],sedit::DropRefused});else in.push_back(ops[i]);
    editor_log("scenario_editor_preset_places",static_cast<unsigned>(in.size())|(static_cast<unsigned>(u.place_areas.size())<<20),static_cast<unsigned>(u.move_cells.size())|(static_cast<unsigned>(std::min<size_t>(drops.size(),0xFFFF))<<16));
    edit::undo.push_back(std::move(u));++edit::dirty;stood=true;
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    return in;
}
static void join_next() {   // what was done after the places (definitions, values, the drawing) is one 되돌리기 with them
    for(size_t i=edit::undo.size();i-->0;)if(edit::undo[i].places) {if(i+1<edit::undo.size())edit::undo[i+1].joined=true;return;}
}
}
