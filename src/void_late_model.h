// A city taken off the map after a new force was set up (baseid-129, user 2026-12-19 「성 지우기가 안돼 빈성도 … 있는성도 안돼고 방금만든성도 못지우네」).
// Included at the end of scenario_editor_model.h inside namespace sedit.
// A new game runs the ops before the first newforce before the original rebuild, and the rest at the 세력선택 screen. A base must be out of use before
// the rebuild, so its void always goes in front of the first newforce, and every later op meets a world without that base. Which of them still hold is
// not guessed from their kinds (that refused every city once a corps leader had been changed): the new list is run, on this very world, from the
// state in front of the first newforce, and compared with what the edit screen will show. An op that named the base names another city or goes; what
// still differs is said by ops at the end. Everything is put back before the answer is given; the edit screen then takes over the very world that
// run ended in, so that the number of a corps and the city of a gate's land are the game's too (a corpsmerge names its corps by number).
constexpr unsigned NoBaseGone=LastCity+1000;   // late_begin, late_made: the list as it is, no base taken away
struct LateShot {std::vector<std::pair<uint8_t *,unsigned>> pieces;std::vector<uint8_t> bytes,owners;};
struct LateState {   // the world in front of the first newforce of the list, and what each newforce did (the original call cannot run on trial)
    LateShot before;
    std::vector<std::vector<std::pair<uint8_t *,uint8_t>>> made;
};
inline std::shared_ptr<const LateState> &late_state() {static std::shared_ptr<const LateState> s;return s;}   // of the edit list in hand, null = not known
inline uint8_t *raw_entry(const World &w,unsigned table,unsigned id) {return w.root?*reinterpret_cast<uint8_t **>(w.root+table+static_cast<size_t>(id)*8):nullptr;}
// Every byte a structural op writes, objects out of use too (a newforce takes a dead force and a dead corps).
inline LateShot late_shot(const World &w) {
    LateShot s;
    const auto add=[&](uint8_t *o,unsigned at,unsigned n) {if(o) {s.pieces.push_back({o+at,n});s.bytes.insert(s.bytes.end(),o+at,o+at+n);}};
    for(unsigned f=1;f<=MaxForce;++f) {
        uint8_t *o=raw_entry(w,off::ForceTable,f);
        add(o,off::ForceRuler,off::ForceKingdom+1-off::ForceRuler);add(o,off::ForceAdvisor,2);add(o,CouncilAt,(CouncilRows-1)*CouncilStep+CouncilSeats*2);
        add(o,off::ForceAllianceBase,MaxForce+1);add(o,off::ForceBooks,31*2);
    }
    for(unsigned c=1;c<=MaxCorps;++c)add(corps_raw(w,c),off::CorpsForce,0x1B);
    for(unsigned b=1;b<=LastCity;++b) {
        uint8_t *o=base_slot(w,b);if(!o)o=base_at(w,b);if(!o)continue;
        add(o,off::BaseGovernor,3);add(o,off::BaseGold,off::BaseDurabilityCap+2-off::BaseGold);
        if(city_number(b)) {add(o,DraftOfficerAt,4);add(o,base_field(BaseFieldSize).offset,1);}
    }
    for(unsigned b=1;b<=MaxBuilding;++b)add(building_slot(w,b),off::BuildingOwner,3);
    for(unsigned t=1;t<=MaxTreasure;++t)add(raw_entry(w,off::TreasureTable,t),off::TreasureOwner,off::TreasurePicture-off::TreasureOwner);
    for(unsigned a=1;a<=MaxArea;++a) {uint8_t *o=area_slot(w,a);add(o,off::AreaInitBase,4);add(o,off::AreaInitialForce,1);}
    for(unsigned n=0;n<=person_room.last_slot;++n) {
        uint8_t **at=person_place(w,n),*p=at?*at:nullptr;
        add(p,off::PersonSpouse,off::PersonLoyalty+1-off::PersonSpouse);add(p,off::PersonAppear,6);add(p,PersonTakenFrom,4);add(p,PersonFlags,1);
    }
    s.owners.resize(HexCount);for(unsigned h=0;h<HexCount;++h) {uint8_t *x=hex_at(w,h);s.owners[h]=x?field<uint8_t>(x,off::HexOwner):0;}
    return s;
}
inline void late_restore(const World &w,const LateShot &s) {
    size_t at=0;for(const auto &p:s.pieces) {memcpy(p.first,&s.bytes[at],p.second);at+=p.second;}
    for(unsigned h=0;h<HexCount && h<s.owners.size();++h)if(uint8_t *x=hex_at(w,h))field<uint8_t>(x,off::HexOwner)=s.owners[h];
}
// The state in front of the first newforce, as a new game of the list has it there: the map ops have all run, and the land of a gate follows its owner
// only from then on.
inline void late_begin(const World &w,const LateShot &s,const std::vector<Op> &list,unsigned gone,unsigned heir) {
    std::vector<uint16_t> home(MaxArea+1,0);for(unsigned a=1;a<=MaxArea;++a)if(uint8_t *o=area_slot(w,a))home[a]=field<uint16_t>(o,off::AreaInitBase);
    std::vector<bool> gate(MaxArea+1,false);for(unsigned g=FirstGate;g<=MaxBase;++g) {const unsigned a=gate_area(w,g);if(a && a<=MaxArea)gate[a]=true;}
    late_restore(w,s);for(unsigned a=1;a<=MaxArea;++a)if(uint8_t *o=area_slot(w,a))if(!gate[a] || !field<uint8_t>(o,off::AreaInitBase))field<uint16_t>(o,off::AreaInitBase)=home[a];
    for(const Op &o:list)if(o.kind==OpKind::AreaBase && o.a<=MaxArea && gate[o.a])if(uint8_t *a=area_at(w,o.a))field<uint8_t>(a,off::AreaInitBase)=field<uint8_t>(a,off::AreaHomeBase)=static_cast<uint8_t>(o.b==gone?heir:o.b);
}
// What a call wrote. A corps record whole: the number may be another one in the next run (late_made).
inline std::vector<std::pair<uint8_t *,uint8_t>> late_diff(const World &w,const LateShot &before,const LateShot &after) {
    std::vector<std::pair<uint8_t *,uint8_t>> made;size_t at=0;std::vector<uint8_t *> corps;for(unsigned c=1;c<=MaxCorps;++c)if(uint8_t *o=corps_raw(w,c))corps.push_back(o+off::CorpsForce);
    for(const auto &p:after.pieces) {
        const bool whole=memcmp(&after.bytes[at],&before.bytes[at],p.second)!=0 && std::find(corps.begin(),corps.end(),p.first)!=corps.end();
        for(unsigned i=0;i<p.second;++i,++at)if(whole || after.bytes[at]!=before.bytes[at])made.push_back({p.first+i,after.bytes[at]});
    }
    return made;
}
// The city the edits chose for the land of a gate counts whenever it is of the gate's owner. With a newforce in the list the choice is written long before
// the owners of that moment are there, and settle_gates gives the land away meanwhile: said again after each change on the screen and after the replay.
inline unsigned settle_choices(const World &w,const std::vector<Op> &list) {
    if(std::none_of(list.begin(),list.end(),[](const Op &o){return o.kind==OpKind::NewForce;}))return 0;
    std::array<uint8_t,MaxArea+1> chosen{};unsigned n=0;for(const Op &o:list)if(o.kind==OpKind::AreaBase && o.a<=MaxArea)chosen[o.a]=static_cast<uint8_t>(o.b);
    for(unsigned g=FirstGate;g<=MaxBase;++g) {
        const unsigned f=base_force(w,g),a=f?gate_area(w,g):0u,to=a && a<=MaxArea?chosen[a]:0u;uint8_t *o=to?area_at(w,a):nullptr;
        if(!o || !base_at(w,to) || base_force(w,to)!=f || area_city(w,a)==to)continue;
        field<uint8_t>(o,off::AreaInitBase)=field<uint8_t>(o,off::AreaHomeBase)=static_cast<uint8_t>(to);field<uint8_t>(o,off::AreaInitialForce)=static_cast<uint8_t>(f);++n;
    }
    return n;
}
// Around the original call: `before` = late_shot just before it. The first newforce of a list starts the state. `first` = no newforce ran before this one.
inline void late_newforce(const World &w,LateShot before,bool first) {
    const LateShot after=late_shot(w);std::shared_ptr<LateState> s;
    if(after.pieces==before.pieces && (first || late_state())) {
        s.reset(first?new LateState:new LateState(*late_state()));
        s->made.push_back(late_diff(w,before,after));if(first)s->before=std::move(before);
    }
    late_state()=s;
}
// What the edit screen shows of who is where. A corps is its force * 16 + its order here, as the screen names it; its number is nobody's business.
struct LateView {
    struct Person {uint8_t status=0,loyalty=0,post=0;uint16_t corps=0,home=0,loc=0;};
    std::vector<Person> people=std::vector<Person>(MaxPersonNumber+1);
    std::array<uint16_t,LastCity+1> corps{};std::array<uint16_t,LastCity+1> governor{};
    std::array<uint16_t,(MaxForce+1)*16> leader{};std::array<uint16_t,MaxForce+1> ruler{};
};
inline unsigned late_corps(const World &w,unsigned c) {uint8_t *o=c?corps_at(w,c):nullptr;const unsigned f=o?field<uint8_t>(o,off::CorpsForce):0u;return f && f<=MaxForce?f*16+(field<uint8_t>(o,off::CorpsOrder)&15u):0u;}
inline LateView late_view(const World &w) {
    LateView v;
    each_person(w,[&](unsigned n,uint8_t *p) {
        const unsigned st=field<uint8_t>(p,off::PersonStatus);
        v.people[n]={static_cast<uint8_t>(st),field<uint8_t>(p,off::PersonLoyalty),field<uint8_t>(p,off::PersonPost),static_cast<uint16_t>((st>=StRuler && st<=StPlain) || st==StCaptive?late_corps(w,field<uint8_t>(p,off::PersonCorps)):0u),
                     field<uint16_t>(p,off::PersonHome),field<uint16_t>(p,off::PersonLocation)};
    });
    for(unsigned b=1;b<=LastCity;b=next_base(b))if(uint8_t *o=base_at(w,b)) {v.corps[b]=static_cast<uint16_t>(late_corps(w,field<uint8_t>(o,off::BaseCorps)));v.governor[b]=field<uint16_t>(o,off::BaseGovernor);}
    for(unsigned c=1;c<=MaxCorps;++c)if(const unsigned k=late_corps(w,c))v.leader[k]=field<uint16_t>(corps_at(w,c),off::CorpsLeader);
    for(unsigned f=1;f<=MaxForce;++f)if(uint8_t *o=force_at(w,f))v.ruler[f]=field<uint16_t>(o,off::ForceRuler);
    return v;
}
inline bool late_same(const LateView::Person &a,const LateView::Person &b) {   // the dead and the not yet born stand nowhere
    if(a.status!=b.status)return false;
    return !((a.status>=StRuler && a.status<=StPlain) || a.status==StFree || a.status==StCaptive) || (a.corps==b.corps && a.home==b.home && a.loc==b.loc);
}
inline unsigned late_differs(const LateView &a,const LateView &b,unsigned gone) {
    unsigned n=0;
    for(size_t i=0;i<a.people.size();++i)n+=!late_same(a.people[i],b.people[i]);
    for(unsigned i=1;i<=LastCity;++i)if(i!=gone)n+=a.corps[i]!=b.corps[i] || a.governor[i]!=b.governor[i];
    for(size_t i=0;i<a.leader.size();++i)n+=a.leader[i]!=b.leader[i];
    for(unsigned i=1;i<=MaxForce;++i)n+=a.ruler[i]!=b.ruler[i];
    return n;
}
inline bool late_op(OpKind k) {return (structural_op(k) && k!=OpKind::NewForce) || k==OpKind::PersonHomeSet;}
// What a newforce did, on a world without `gone`. The officers of the old force who stand in what it took go home, as the real call is followed by
// (rehome_after_new_force): on this world others may stand there. Whoever was sent to the city that is off the map went to his ruler instead.
// The corps takes the first number out of use, as the original does (2D9A50): a city gone may have set one free. born = the number the corps got when
// the list was run as it is, by that number the one it has in this run.
typedef std::array<uint8_t,256> LateSlots;
inline LateSlots late_slots() {LateSlots s{};for(unsigned i=0;i<s.size();++i)s[i]=static_cast<uint8_t>(i);return s;}
inline unsigned late_free(const World &w) {for(unsigned c=1;c<=45;++c)if(uint8_t *o=corps_raw(w,c))if(w.valid?!w.valid(o):!field<uint8_t>(o,off::CorpsForce))return c;return 0;}
inline void late_made(const World &w,const LateState &s,size_t which,unsigned seat,unsigned gone,LateSlots &born) {
    std::vector<unsigned> owner(LastCity+1,0u);for(unsigned b=1;b<=LastCity;b=next_base(b))owner[b]=base_force(w,b);
    std::vector<std::pair<uint8_t *,unsigned>> records;std::vector<uint8_t *> numbers;
    for(unsigned c=1;c<=MaxCorps;++c)if(uint8_t *o=corps_raw(w,c))records.push_back({o+off::CorpsForce,c});
    for(unsigned b=1;b<=LastCity;++b) {uint8_t *o=base_slot(w,b);if(!o)o=base_at(w,b);if(o)numbers.push_back(o+off::BaseCorps);}
    for(unsigned n=0;n<=person_room.last_slot;++n)if(uint8_t **at=person_place(w,n))if(uint8_t *p=*at)numbers.push_back(p+off::PersonCorps);
    std::sort(numbers.begin(),numbers.end());
    if(which<s.made.size()) {
        uint8_t *at=base_at(w,seat);unsigned got=0;for(const auto &b:s.made[which])if(at && b.first==at+off::BaseCorps)got=b.second;
        if(got && gone<=LastCity)if(const unsigned slot=late_free(w))born[got]=static_cast<uint8_t>(slot);
        for(const auto &b:s.made[which]) {
            uint8_t *to=b.first;uint8_t v=b.second;
            if(std::binary_search(numbers.begin(),numbers.end(),to))v=born[v];
            else for(const auto &c:records)if(to>=c.first && to<c.first+0x1B) {if(born[c.second]!=c.second)if(uint8_t *o=corps_raw(w,born[c.second]))to=o+off::CorpsForce+(to-c.first);break;}
            *to=v;
        }
    }
    each_person(w,[&](unsigned,uint8_t *p) {
        uint16_t &home=field<uint16_t>(p,off::PersonHome),&loc=field<uint16_t>(p,off::PersonLocation);
        if(home!=gone && loc!=gone)return;
        uint8_t *r=force_ruler(w,person_force_of(w,p));const unsigned at=r && r!=p?field<uint16_t>(r,off::PersonHome):0u;
        if(at && at!=gone) {if(home==gone)home=static_cast<uint16_t>(at);if(loc==gone)loc=static_cast<uint16_t>(at);}
    });
    if(gone<=LastCity) {rehome_after_new_force(w,owner,base_force(w,seat));settle_world(w);}
}
// The city an op is about, in the field that is a place people or a corps go to; null = the op is about the base itself.
inline uint32_t *late_place(Op &o) {
    switch(o.kind) {
    case OpKind::PersonMove:case OpKind::PersonCapture:case OpKind::CorpsNew:return &o.c;
    case OpKind::PersonRevive:case OpKind::PersonHomeSet:case OpKind::RulerMove:case OpKind::BaseFound:return &o.b;
    default:return nullptr;
    }
}
template<class F> inline unsigned late_near(const World &w,unsigned base,F fits) {   // the nearest city that fits, 0 = none
    const unsigned at=base_cell(w,base);unsigned best=0,dist=~0u;
    for(unsigned b=1;b<=LastCity;b=next_city(b))if(b!=base && base_at(w,b) && fits(b)) {const unsigned c=base_cell(w,b),d=c<HexCount && at<HexCount?hex_distance(at,c):~0u-1;if(d<dist) {dist=d;best=b;}}
    return best;
}
struct LatePlan {unsigned why=PlaceAfterForce,refused=0,differs=0,base_refused=0,base_differs=0,said=0;std::vector<Op> ops;std::shared_ptr<const LateState> state;std::shared_ptr<const LateShot> world;};
// `live` = the ops the edit screen runs now (a tribe's end, then the void of `gone` with `heir`); now = the list, with a newforce in it.
inline LatePlan plan_late_void(const World &w,const std::vector<Op> &now,const std::vector<Op> &live,unsigned gone,unsigned heir) {
    LatePlan r;const std::shared_ptr<const LateState> early=late_state();
    size_t split=0;while(split<now.size() && now[split].kind!=OpKind::NewForce)++split;
    const size_t forces=static_cast<size_t>(std::count_if(now.begin(),now.end(),[](const Op &o){return o.kind==OpKind::NewForce;}));
    uint8_t *slot=base_slot(w,gone);if(!early || !slot || split==now.size() || early->made.size()!=forces || live.empty())return r;
    std::vector<Op> late(now.begin()+static_cast<long long>(split),now.end());
    for(const Op &o:late)if(o.kind==OpKind::NewForce && o.b==gone) {r.why=PlaceForceSeat;return r;}
    const auto seat=[&](unsigned b){for(const Op &o:late)if(o.kind==OpKind::NewForce && o.b==b)return true;return false;};   // a court there would keep the new force out
    const auto founded=[&](unsigned b){for(const Op &o:late)if(o.kind==OpKind::BaseFound && o.a==b)return true;return false;};
    const LateShot here=late_shot(w);const LateView shown=late_view(w);
    bool ok=true;for(const Op &o:live)ok=ok && apply_structure_op(w,o);
    const LateView want=late_view(w);
    if(!ok) {late_restore(w,here);return r;}
    // how well the list as it is makes the world that is shown: what it misses already is not this change's doing
    size_t nf=0;late_begin(w,early->before,now,NoBaseGone,0);LateSlots as_is=late_slots();std::vector<uint8_t> got;   // got: the number of the corps each corpsnew made
    const auto leads=[&](const Op &o){uint8_t *p=o.kind==OpKind::CorpsNew?person_num(w,o.b):nullptr;return p?field<uint8_t>(p,off::PersonCorps):uint8_t(0);};
    for(const Op &o:late)if(o.kind==OpKind::NewForce){r.base_refused+=!new_force_allowed(w,o.a,o.b);late_made(w,*early,nf++,o.b,NoBaseGone,as_is);}else if(late_op(o.kind)) {const bool done=apply_structure_op(w,o);r.base_refused+=!done && o.kind==OpKind::BaseFound;if(o.kind==OpKind::CorpsNew)got.push_back(leads(o));}
    r.base_differs=late_differs(late_view(w),shown,0);
    // in front of the first newforce: the void, its people to a city that stands there already
    late_restore(w,here);late_begin(w,early->before,now,gone,heir);std::vector<Op> front(live.begin(),live.end()-1);Op out=live.back();
    for(Op &o:late)if(o.kind==OpKind::BaseFound && o.a==gone) {   // built after the newforce: built before it, then taken away
        unsigned home=heir;
        if(founded(home))home=late_near(w,gone,[&](unsigned b){return !founded(b);});
        Op f=o;f.b=home;front.push_back(f);ok=home && apply_structure_op(w,f);
    }
    const unsigned tribe=front.empty() || (front[0].kind!=OpKind::ForceExtinct && front[0].kind!=OpKind::ForceDisband)?0u:front[0].a;   // or a force that falls with its last city (edui1228-30)
    if(ok && tribe)ok=apply_structure_op(w,front[0]);
    if(ok) {
        const unsigned f=base_force(w,gone);
        if(founded(heir) || seat(heir) || (f && city_number(gone) && base_force(w,heir)!=f)) {
            const auto fits=[&](unsigned b){return !founded(b) && (f?base_force(w,b)==f:!tribe_city(b));};
            out.b=late_near(w,gone,[&](unsigned b){return fits(b) && !seat(b);});if(!out.b)out.b=late_near(w,gone,fits);
        }
        ok=out.b && apply_structure_op(w,out);
    }
    if(!ok) {late_restore(w,here);return r;}
    const uint8_t dead=field<uint8_t>(slot,BaseDead);
    std::shared_ptr<LateState> next(new LateState(*early));next->before=late_shot(w);field<uint8_t>(slot,BaseDead)=1;
    std::vector<Op> list;nf=0;LateSlots born=late_slots();size_t news=0;next->made.clear();
    for(const Op &was:late) {
        const auto waits_for=[&](unsigned b){for(const Op *n=&was+1;n!=late.data()+late.size();++n)if(n->kind==OpKind::BaseFound && n->a==b)return true;return false;};   // edui1228-30: a city the list builds further down stands nowhere yet
        Op o=was;uint32_t *place=late_place(o);
        if(o.kind==OpKind::CorpsMerge && o.a<born.size())o.a=born[o.a];
        if(o.kind==OpKind::NewForce) {if(!new_force_allowed(w,o.a,o.b))++r.refused;const LateShot then=late_shot(w);late_made(w,*early,nf++,o.b,gone,born);next->made.push_back(late_diff(w,then,late_shot(w)));list.push_back(o);continue;}
        if(o.kind==OpKind::BaseFound && o.a==gone)continue;
        if((o.kind==OpKind::BaseOwner || o.kind==OpKind::CorpsBase || o.kind==OpKind::GovernorSet || o.kind==OpKind::BaseFieldSet) && o.a==gone)continue;
        if(!late_op(o.kind)) {list.push_back(o);continue;}
        if(!place || *place!=gone) {const bool done=apply_structure_op(w,o);if(done && o.kind==OpKind::CorpsNew && news<got.size())born[got[news]]=leads(o);
            news+=o.kind==OpKind::CorpsNew;if(done)list.push_back(o);continue;}   // one with nothing left to do (the corps it ends went with the city) goes
       
        *place=heir;bool done=!waits_for(heir) && op_valid(o) && apply_structure_op(w,o);
        if(!done) {const unsigned f=o.kind==OpKind::PersonMove?o.b:o.kind==OpKind::CorpsNew || o.kind==OpKind::RulerMove?o.a:0u;
            if(f)if(uint8_t *ruler=force_ruler(w,f)) {*place=field<uint16_t>(ruler,off::PersonHome);done=!waits_for(*place) && op_valid(o) && apply_structure_op(w,o);}}
        if(!done && o.kind==OpKind::BaseFound) {   // the city that takes over may be this very one: another of the same owner lends its name
            const unsigned f=want.corps[o.a]/16u;
            for(const bool same:{true,false})if(!done)if((o.b=late_near(w,o.a,[&](unsigned b){return b!=gone && !waits_for(b) && (!same || base_force(w,b)==f);}))!=0)done=op_valid(o) && apply_structure_op(w,o);
            if(!done)++r.refused;
        }
        if(o.kind==OpKind::CorpsNew) {if(done && news<got.size())born[got[news]]=leads(o);++news;}
        if(done)list.push_back(o);   // what cannot be said here is said below, when it still shows
    }
    // what still shows otherwise: owners, corps, then people, then seats
    const auto say=[&](const Op &o){if(op_valid(o) && apply_structure_op(w,o)) {list.push_back(o);++r.said;return true;}return false;};
    for(unsigned round=0;round<3;++round) {
        LateView is=late_view(w);if(!late_differs(is,want,gone))break;
        for(unsigned b=1;b<=LastCity;b=next_base(b))if(b!=gone && base_at(w,b)) {
            const unsigned f=want.corps[b]/16u;
            if(base_force(w,b)!=f)say({OpKind::BaseOwner,b,f,0});
            if(f && late_corps(w,field<uint8_t>(base_at(w,b),off::BaseCorps))!=want.corps[b])say({OpKind::CorpsBase,b,want.corps[b]%16u,0});
        }
        // the court, then a corps that ended when the court came to its seat in front of the newforce
        for(unsigned f=1;f<=MaxForce;++f)if(const unsigned lord=want.ruler[f])if(uint8_t *p=person_num(w,lord))if(const unsigned to=want.people[lord].home)if(force_at(w,f) && field<uint16_t>(p,off::PersonHome)!=to)say({OpKind::RulerMove,f,to,0});
        for(unsigned c=16;c<want.leader.size();++c)if(c%16u>1 && want.leader[c] && !corps_of_order(w,c/16u,c%16u)) {
            const unsigned to=want.people[want.leader[c]].home;uint8_t *p=person_num(w,want.leader[c]);
            if(p && field<uint16_t>(p,off::PersonHome)!=to)say({OpKind::PersonMove,want.leader[c],c/16u,to});
            if(next_corps_order(w,c/16u)==c%16u)say({OpKind::CorpsNew,c/16u,want.leader[c],to});
        }
        for(unsigned c=16;c<want.leader.size();++c)if(c%16u>1 && want.leader[c] && late_view(w).leader[c]!=want.leader[c]) {
            const LateView::Person &p=want.people[want.leader[c]];say({OpKind::PersonMove,want.leader[c],c/16u,p.home});say({OpKind::CorpsLeader,c/16u,c%16u,want.leader[c]});}
        is=late_view(w);
        for(unsigned n=1;n<=MaxPersonNumber;++n) {
            const LateView::Person &to=want.people[n],&at=is.people[n];if(late_same(to,at))continue;
            const unsigned f=to.corps/16u;bool moved=false;
            if(to.status==StRuler)moved=say({OpKind::RulerMove,f,to.home,0});
            else if(to.status==StGovernor || to.status==StPlain)moved=say({OpKind::PersonMove,n,f,to.home});
            else if(to.status==StCaptive)moved=say({OpKind::PersonCapture,n,f,to.home});
            else if(to.status==StFree) {if(at.status!=StFree)moved=say({OpKind::PersonFree,n,0,0});
                if(uint8_t *p=person_num(w,n))if(to.home>=1 && to.home<=LastCity && (field<uint16_t>(p,off::PersonHome)!=to.home || field<uint16_t>(p,off::PersonLocation)!=to.loc))moved=say({OpKind::PersonRevive,n,to.home,0});}
            else if(to.status==StDead)say({OpKind::PersonKill,n,0,0});
            if(moved)if(uint8_t *p=person_num(w,n)) {
                if(field<uint8_t>(p,off::PersonLoyalty)!=to.loyalty)say({OpKind::PersonFieldSet,n,FieldLoyalty,to.loyalty});
                if(field<uint8_t>(p,off::PersonPost)!=to.post)say({OpKind::PersonFieldSet,n,FieldPost,to.post});
            }
        }
        for(unsigned b=1;b<=LastCity;b=next_base(b))if(b!=gone && want.governor[b])if(uint8_t *o=base_at(w,b))if(field<uint16_t>(o,off::BaseGovernor)!=want.governor[b])say({OpKind::GovernorSet,b,want.governor[b],0});
    }
    r.differs=late_differs(late_view(w),want,gone);r.world.reset(new LateShot(late_shot(w)));
    field<uint8_t>(slot,BaseDead)=dead;late_restore(w,here);
    if(r.differs>r.base_differs || r.refused>r.base_refused)return r;
    // the list: what named the base as the city of an area names the one that takes over on the screen
    EditSet s;s.ops.assign(now.begin(),now.begin()+static_cast<long long>(split));s.ops.insert(s.ops.end(),list.begin(),list.end());
    for(Op &o:s.ops)if(o.kind==OpKind::AreaBase && o.b==gone)o.b=heir;
    for(const Op &o:front)if(o.kind==OpKind::BaseFound) {size_t at=0;while(s.ops[at].kind!=OpKind::NewForce)++at;s.ops.insert(s.ops.begin()+static_cast<long long>(at),o);}else if(o.kind==OpKind::ForceDisband?!put_first(s,o):!put_placed(s,o))return r;
    if(!put_placed(s,out))return r;
    r.why=PlaceOk;r.ops=std::move(s.ops);r.state=next;return r;
}
// One op of a place plan, just run, goes into the list. The void of a list with a newforce brings the whole list (p.list) and the world it makes.
inline bool put_planned(const World &w,EditSet &s,const PlaceKindPlan &p,const Op &o) {
    if(p.list.empty() || (o.kind!=OpKind::BaseVoid && o.kind!=OpKind::ForceExtinct && o.kind!=OpKind::ForceDisband))return o.kind==OpKind::ForceDisband?put_first(s,o):put_placed(s,o);
    if(o.kind==OpKind::BaseVoid) {s.ops=p.list;late_state()=p.state;if(p.world)late_restore(w,*p.world);}
    return true;
}
inline unsigned late_void(const World &w,const std::vector<Op> &now,PlaceKindPlan &p) {   // p.gone, p.heir, p.ops -> p.list when a newforce is in the list
    if(std::none_of(now.begin(),now.end(),[](const Op &o){return o.kind==OpKind::NewForce;}))return PlaceOk;
    if(!late_state())return void_too_late(now,p.gone,p.heir)?PlaceAfterForce:PlaceOk;
    LatePlan r=plan_late_void(w,now,p.ops,p.gone,p.heir);if(r.why)return r.why;
    p.list=std::move(r.ops);p.state=std::move(r.state);p.world=std::move(r.world);return PlaceOk;
}
