// 프리셋·고친 곳·찾기 (baseid-86·87): three pages of the 자료 list. Included by scenario_editor_screen.inl, inside namespace panel.
//  프리셋   the edits made so far, by kind, as a file of their own; put on the scenario that is open, or on another original as a new entry
//  고친 곳  every value that differs from the original, what it was, back to it, go there
//  찾기     officers, cities, gates, ports and towns by name (Ctrl+F)
static const wchar_t *const preset_kind_names[sedit::PresetKinds]={L"무장",L"세력·거점 값",L"지형",L"영역·새 거점",L"개성·명품 등"};
// ---- one edited thing (several ops on the same value are one)
struct Change {sedit::OpKind kind;uint32_t a,b;std::wstring what,was,now;unsigned count=1;bool back=false;};
static std::wstring field_word(const sedit::World &w,const sedit::PersonField &f,unsigned v) {
    if(f.id>=sedit::FieldTrait && f.id<sedit::FieldTactic+sedit::TacticSlots) {const std::wstring n=slot_name(w,f.id,v);return n.empty()?L"없음":n;}
    if(f.id==sedit::FieldPost)return v==sedit::FreePost?std::wstring(L"없음"):table_name(w,sedit::PostTable,v,sedit::MaxPost);
    if(f.id==45)return v?L"켬":L"끔";
    if(f.id==sedit::FieldFormation) {unsigned n=0;for(unsigned k=v;k;k&=k-1)++n;return std::to_wstring(n)+L"가지";}
    if(f.size==5)return height_text(static_cast<int>(v)-20);
    if(f.size==6)return std::to_wstring(static_cast<int>(v)-static_cast<int>(sedit::MeritBias));
    return std::to_wstring(v);
}
static std::wstring who_or_none(const sedit::World &w,unsigned n) {return n?person_name(w,n):std::wstring(L"없음");}
static std::wstring force_or_none(const sedit::World &w,unsigned f) {return f?force_name(w,f):std::wstring(L"공백");}
static std::wstring person_at(const sedit::World &w,uint8_t *p,unsigned force) {
    const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus),b=place_of(w,p);
    const std::wstring s=st!=sedit::StDead && b?base_name(w,b)+L" ":std::wstring();
    const unsigned from=st==sedit::StCaptive?shown_force(w,p):0u;if(from)return s+force_name(w,from)+L" 포로";
    return s+((st>=1 && st<=4) && force?force_name(w,force):std::wstring(status_word(st)));
}
static const wchar_t *area_value_name(unsigned f) {static const wchar_t *const n[sedit::AreaFields]={L"인구",L"치안",L"시설 칸",L"금 산출",L"군량 산출",L"병사 산출",L"포위점령"};return f<sedit::AreaFields?n[f]:L"";}
static const wchar_t *treasure_value_name(unsigned f) {static const wchar_t *const n[sedit::TreasureFields]={L"종류",L"능력",L"능력값",L"효과",L"가치",L"그림"};return f<sedit::TreasureFields?n[f]:L"";}
static const wchar_t *map_change_name(sedit::OpKind k) {
    using K=sedit::OpKind;
    switch(k) {
    case K::AreaCreate:return L"새 지역";case K::BaseCreate:return L"새 관문";case K::BaseState:return L"관문 상태";case K::AreaMove:return L"중심 옮김";case K::GateTurn:case K::GateAngle:return L"관문 방향";
    case K::AreaKind:return L"거점 종류";case K::BaseVoid:return L"거점 지움";case K::BaseFound:case K::BaseStand:return L"새 성";case K::AreaVoid:return L"지역 지움";default:return L"거점";
    }
}
static bool change_of(const sedit::World &w,const sedit::Op &o,Change &c) {   // false = back at the original value already
    using K=sedit::OpKind;
    c.kind=o.kind;c.a=o.a;c.b=o.b;
    const bool has=origin::ready;
    const auto words=[&](const std::wstring &was,const std::wstring &now) {c.was=was;c.now=now;};
    switch(o.kind) {
    case K::PersonMove:case K::PersonFree:case K::PersonKill:case K::PersonCapture:case K::PersonRevive:case K::PersonHomeSet: {
        c.kind=K::PersonMove;c.b=0;uint8_t *p=sedit::person_num(w,o.a),*was=has?origin::part(origin::people,o.a):nullptr;if(!p)return false;
        c.what=person_name(w,o.a)+L" · 있는 곳";const unsigned force=sedit::person_force_of(w,p);
        if(!was) {words(L"",person_at(w,p,force));return true;}
        words(person_at(w,was,origin::force_of[o.a]),person_at(w,p,force));
        const unsigned st=sedit::field<uint8_t>(was,sedit::off::PersonStatus);c.back=place_of(w,was) && st>=sedit::StGovernor && st<=sedit::StFree;
        return c.was!=c.now;
    }
    case K::PersonFieldSet: {
        uint8_t *p=sedit::person_num(w,o.a),*was=has?origin::part(origin::people,o.a):nullptr;const sedit::PersonField *f=sedit::person_field(o.b);if(!p || !f)return false;
        c.what=person_name(w,o.a)+L" · "+f->label;const unsigned v=sedit::read_person_field(p,*f);
        if(!was) {words(L"",field_word(w,*f,v));return true;}
        const unsigned v0=sedit::read_person_field(was,*f);words(field_word(w,*f,v0),field_word(w,*f,v));c.back=true;return v!=v0;
    }
    case K::PersonRelation: {
        uint8_t *p=sedit::person_num(w,o.a),*was=has?origin::part(origin::people,o.a):nullptr;if(!p)return false;
        static const wchar_t *const family[4]={L"부친",L"모친",L"배우자",L"의형제"};
        c.what=person_name(w,o.a)+L" · "+(o.b<8?L"친애":o.b<16?L"혐오":family[(o.b-16)&3]);
        const unsigned at=sedit::relation_offset(o.b),v=sedit::field<uint16_t>(p,at),v0=was?sedit::field<uint16_t>(was,at):0u;
        words(was?who_or_none(w,v0):std::wstring(),who_or_none(w,v));c.back=was!=nullptr;return !was || v!=v0;
    }
    case K::GovernorSet:c.b=0;c.what=base_name(w,o.a)+L" · 태수";c.now=who_or_none(w,o.b);return true;   // a = the base
    case K::BaseOwner: {
        const auto i=origin::owner.find(o.a);const unsigned now=sedit::base_force(w,o.a);c.b=0;
        c.what=base_name(w,o.a)+L" · 주인";words(i==origin::owner.end()?std::wstring():force_or_none(w,i->second),force_or_none(w,now));
        c.back=i!=origin::owner.end();return !c.back || i->second!=now;
    }
    case K::BaseFieldSet: {
        const long long v0=has?origin::base_value(o.a,o.b):-1,v=sedit::read_base_field(w,o.a,o.b);
        c.what=base_name(w,o.a)+L" · "+sedit::base_field(o.b).label;words(v0<0?std::wstring():std::to_wstring(v0),std::to_wstring(v));c.back=v0>=0;return v0!=v;
    }
    case K::AreaFieldSet: {
        const long long v0=has?origin::area_value(o.a,o.b):-1,v=sedit::read_area_field(w,o.a,o.b);
        const auto word=[&](long long x) {return o.b==sedit::AreaFieldEdge?std::wstring(x?L"예외":L"됨"):std::to_wstring(x);};
        c.what=area_label(w,o.a)+L" · "+area_value_name(o.b);words(v0<0?std::wstring():word(v0),word(v));c.back=v0>=0;return v0!=v;
    }
    case K::ForceSet: {
        const auto i=origin::force.find(o.a);const unsigned v=sedit::read_force_field(w,o.a,o.b);const bool rank=o.b==sedit::ForceFieldRank;
        c.what=force_name(w,o.a)+(rank?L" · 작위":L" · 색");const unsigned v0=i==origin::force.end()?0u:rank?i->second.second:i->second.first;
        const auto word=[&](unsigned x){return rank?rank_title(w,x):L"#"+std::to_wstring(x);};
        c.back=i!=origin::force.end();words(c.back?word(v0):std::wstring(),word(v));return !c.back || v!=v0;
    }
    case K::ForceDiplo:c.b&=0xFFu;c.what=force_name(w,o.a)+L" · 외교";c.now=force_name(w,o.b&0xFFu);return true;
    case K::RulerMove:c.b=0;c.what=force_name(w,o.a)+L" · 군주 자리";return true;
    case K::ForceDisband:c.b=0;c.what=L"세력 "+std::to_wstring(o.a)+L" · 해산";return true;
    case K::ForceExtinct:c.b=0;c.what=L"세력 "+std::to_wstring(o.a)+L" · 멸망";return true;
    case K::ForceAbsorb:c.b=0;c.what=L"세력 "+std::to_wstring(o.a)+L" · 흡수";return true;
    case K::NewForce:c.b=0;c.what=person_name(w,o.a)+L" · 새 세력";c.now=base_name(w,o.b);return true;
    case K::CorpsMerge:case K::CorpsNew:case K::CorpsLeader:case K::CorpsBase:c.a=c.b=0;c.kind=K::CorpsNew;c.what=L"군단 편제";return true;
    case K::AreaBase: {
        uint8_t *was=has?origin::part(origin::areas,o.a):nullptr,*a=sedit::area_at(w,o.a);if(!a)return false;
        c.b=0;const unsigned v=sedit::field<uint8_t>(a,sedit::off::AreaHomeBase),v0=was?sedit::field<uint8_t>(was,sedit::off::AreaHomeBase):0u;
        c.what=area_label(w,o.a)+L" · 소속 성";words(v0?base_name(w,v0):std::wstring(),v?base_name(w,v):std::wstring());c.back=v0!=0;return !was || v!=v0;
    }
    case K::Terrain: {
        c.a=c.b=0;c.what=L"칠한 지형";c.back=has;uint8_t *h=sedit::hex_at(w,o.a);
        return !h || !has || o.a>=origin::ground.size() || origin::ground[o.a]!=sedit::field<uint8_t>(h,sedit::off::HexTerrain) || sedit::op_height(o);
    }
    case K::HexArea: {
        c.a=o.b;c.b=0;c.what=area_label(w,o.b)+L" · 넓힌 칸";uint8_t *h=sedit::hex_at(w,o.a);
        return !h || !has || o.a>=origin::land.size() || origin::land[o.a]!=sedit::field<uint16_t>(h,sedit::off::HexArea);
    }
    case K::PlaceName:c.b=0;if(o.a&sedit::PlaceBase)return false;c.what=area_label(w,o.a)+L" · 이름";return true;
    case K::CityProvince: {
        const auto f=origin::state.find(o.a);const unsigned v=sedit::state_of(w,o.a),v0=has && f!=origin::state.end()?f->second:0u;
        c.what=base_name(w,o.a)+L" · 주";words(v0?sedit::state_name(w,v0):std::wstring(),sedit::state_name(w,v));c.back=v0!=0;return !v0 || v!=v0;
    }
    case K::AreaLink:c.what=area_label(w,o.a&0xFFFFu)+L" · 길";c.now=area_label(w,o.a>>16);return true;
    case K::TreasureSet: {
        uint8_t *t=sedit::treasure_at(w,o.a),*was=has?origin::part(origin::treasures,o.a):nullptr;if(!t)return false;
        c.what=treasure_label(w,o.a)+L" · "+treasure_value_name(o.b);if(o.b==sedit::TreasureFieldTemplate)return true;
        const uint32_t v=sedit::read_treasure_field(t,o.b),v0=was?sedit::read_treasure_field(was,o.b):0u;
        if(o.b==2 || o.b==4)words(was?std::to_wstring(v0):std::wstring(),std::to_wstring(v));
        c.back=was && sedit::read_treasure_field(was,sedit::TreasureFieldKind);return !was || v!=v0;
    }
    case K::TreasureOwner: {
        uint8_t *t=sedit::treasure_at(w,o.a),*was=has?origin::part(origin::treasures,o.a):nullptr;if(!t)return false;
        c.b=0;c.what=treasure_label(w,o.a)+L" · 주인";words(was?treasure_where(w,was):std::wstring(),treasure_where(w,t));
        c.back=was && (sedit::field<uint8_t>(was,sedit::off::TreasureState)==1 || sedit::field<uint8_t>(was,sedit::off::TreasureState)==2);return c.was!=c.now;
    }
    case K::TreasureName:c.b=0;c.what=treasure_label(w,o.a)+L" · 이름";return true;
    case K::TreasureTrait:c.b=0;c.what=treasure_label(w,o.a)+L" · 개성";c.now=o.c?slot_name(w,sedit::FieldTrait,o.c):std::wstring(L"없음");return true;
    case K::TraitDef: {
        uint8_t *t=sedit::trait_at(w,o.a),*was=has?origin::part(origin::traits,o.a):nullptr;if(!t)return false;
        c.what=slot_name(w,sedit::FieldTrait,o.a)+L" · 개성 효과 "+std::to_wstring(o.b+1);
        if(!was)return true;
        const int32_t v=sedit::read_trait_field(t,o.b),v0=sedit::read_trait_field(was,o.b);words(std::to_wstring(v0),std::to_wstring(v));c.back=true;return v!=v0;
    }
    case K::TraitName:c.b=0;c.what=slot_name(w,sedit::FieldTrait,o.a)+L" · 개성 이름";return true;
    case K::TacticDef:c.b=0;c.what=slot_name(w,sedit::FieldTactic,o.a)+L" · 전법";return true;
    case K::FormationDef:c.b=0;c.what=L"진형 "+std::to_wstring(o.a);return true;
    case K::GeoDef: {const geo::Original *g=geo::original(w,o.a);c.b=0;c.what=sedit::state_name(w,sedit::state_with(w,o.a))+L" · 지역이점";words(g?wide_at(g->name,sedit::GeoNameChars):std::wstring(),sedit::geo_name(w,o.a));return true;}
    case K::PerkDef:c.a=c.b=0;c.what=L"교역 특전";return true;
    case K::PaletteDef:c.b=0;c.what=L"세력 색 #"+std::to_wstring(o.a);return true;
    case K::CapDef:c.a=c.b=0;c.what=L"규모별 상한";return true;
    case K::PostTrait:case K::PostSet:c.b=0;c.what=table_name(w,sedit::PostTable,o.a,sedit::MaxPost)+(o.kind==K::PostTrait?L" · 관직 개성":L" · 관직 수치");return true;
    default:c.b=0;c.what=std::wstring(map_change_name(o.kind))+(sedit::area_at(w,o.a)?L" · "+area_label(w,o.a):std::wstring());return true;
    }
}
static uint64_t change_key(const Change &c) {return Hasher().add(u64(static_cast<unsigned>(c.kind))).add(u64(c.a)).add(u64(c.b)).h;}
static std::vector<Change> change_list;static uint64_t change_list_key;
static const std::vector<Change> &changes(const sedit::World &w) {
    const uint64_t key=Hasher().add(u64(edit::current.ops.size())).add(u64(edit::undo.size())).add(u64(edit::dirty)).add(u64(rev)).add(u64(reinterpret_cast<uintptr_t>(w.root))).h;
    if(key==change_list_key)return change_list;
    change_list_key=key;change_list.clear();std::map<uint64_t,size_t> at;
    for(const sedit::Op &o:edit::current.ops) {
        Change c{};if(!change_of(w,o,c))continue;
        const uint64_t k=change_key(c);const auto it=at.find(k);
        if(it==at.end()) {at[k]=change_list.size();change_list.push_back(std::move(c));}
        else if(o.kind==sedit::OpKind::Terrain || o.kind==sedit::OpKind::HexArea)++change_list[it->second].count;
        else change_list[it->second]=std::move(c);
    }
    for(Change &c:change_list)if(c.kind==sedit::OpKind::Terrain || c.kind==sedit::OpKind::HexArea)c.now=std::to_wstring(c.count)+L"칸";
    return change_list;
}
static void back_ops(const sedit::World &w,const Change &c,std::vector<sedit::Op> &out) {   // what puts the original value there
    using K=sedit::OpKind;using sedit::Op;
    if(!c.back)return;
    switch(c.kind) {
    case K::PersonMove: {
        uint8_t *was=origin::part(origin::people,c.a),*p=sedit::person_num(w,c.a);if(!was || !p)return;
        const unsigned st=sedit::field<uint8_t>(was,sedit::off::PersonStatus),b=place_of(w,was),now=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(!b)return;
        if(st==sedit::StFree) {
            if(now!=sedit::StFree && !sedit::revivable(p))out.push_back(Op{K::PersonFree,c.a,0,0});
            out.push_back(Op{K::PersonRevive,c.a,b,0});return;
        }
        if(!sedit::base_force(w,b) || sedit::base_force(w,b)!=origin::force_of[c.a])return;   // his city is another force's now
        if(sedit::revivable(p))out.push_back(Op{K::PersonRevive,c.a,b,0});
        out.push_back(Op{K::PersonMove,c.a,sedit::base_force(w,b),b});
        for(unsigned f:{static_cast<unsigned>(sedit::FieldLoyalty),static_cast<unsigned>(sedit::FieldPost)})if(const sedit::PersonField *pf=sedit::person_field(f))out.push_back(Op{K::PersonFieldSet,c.a,f,sedit::read_person_field(was,*pf)});
        return;
    }
    case K::PersonFieldSet:if(uint8_t *p=origin::part(origin::people,c.a))if(const sedit::PersonField *f=sedit::person_field(c.b))out.push_back(Op{K::PersonFieldSet,c.a,c.b,sedit::read_person_field(p,*f)});return;
    case K::PersonRelation:if(uint8_t *p=origin::part(origin::people,c.a))out.push_back(Op{K::PersonRelation,c.a,c.b,sedit::field<uint16_t>(p,sedit::relation_offset(c.b))});return;
    case K::BaseOwner:out.push_back(Op{K::BaseOwner,c.a,origin::owner[c.a],0});return;
    case K::BaseFieldSet:out.push_back(Op{K::BaseFieldSet,c.a,c.b,static_cast<uint32_t>(origin::base_value(c.a,c.b))});return;
    case K::AreaFieldSet:out.push_back(Op{K::AreaFieldSet,c.a,c.b,static_cast<uint32_t>(origin::area_value(c.a,c.b))});return;
    case K::ForceSet: {const auto &f=origin::force[c.a];out.push_back(Op{K::ForceSet,c.a,c.b,c.b==sedit::ForceFieldRank?f.second:f.first});return;}
    case K::CityProvince: {const auto f=origin::state.find(c.a);if(f!=origin::state.end() && f->second)out.push_back(Op{K::CityProvince,c.a,0,f->second});return;}
    case K::AreaBase:if(uint8_t *a=origin::part(origin::areas,c.a))out.push_back(Op{K::AreaBase,c.a,sedit::field<uint8_t>(a,sedit::off::AreaHomeBase),0});return;
    case K::TreasureSet:if(uint8_t *t=origin::part(origin::treasures,c.a))out.push_back(Op{K::TreasureSet,c.a,c.b,sedit::read_treasure_field(t,c.b)});return;
    case K::TreasureOwner:if(uint8_t *t=origin::part(origin::treasures,c.a)) {
        if(sedit::field<uint8_t>(t,sedit::off::TreasureState)==1)out.push_back(sedit::treasure_give_op(c.a,sedit::field<uint16_t>(t,sedit::off::TreasureOwner)));
        else if(const unsigned loc=sedit::field<uint16_t>(t,sedit::off::TreasureLocation))out.push_back(sedit::treasure_hide_op(c.a,loc));
    }return;
    case K::TraitDef:if(uint8_t *t=origin::part(origin::traits,c.a)) {const int32_t v=sedit::read_trait_field(t,c.b);uint32_t u=0;memcpy(&u,&v,4);out.push_back(Op{K::TraitDef,c.a,c.b,u});}return;
    case K::Terrain:for(const Op &o:edit::current.ops)if(o.kind==K::Terrain && o.a<origin::ground.size())out.push_back(Op{K::Terrain,o.a,origin::ground[o.a],0});return;
    default:return;
    }
}
static void change_back(const std::vector<Change> &list) {
    const sedit::World w=game_world();std::vector<sedit::Op> ops;unsigned none=0;
    for(const Change &c:list) {const size_t n=ops.size();back_ops(w,c,ops);if(ops.size()==n)++none;}
    if(ops.empty()) {session::say(L"이 편집은 여기서 원본으로 돌릴 수 없습니다. 「되돌리기」나 그 화면의 단추를 쓰세요.");return;}
    unsigned refused=0;const unsigned done=live_bundle(ops,refused);change_list_key=0;
    session::say(done?L"원본 값으로 돌렸습니다"+(none+refused?L" (못 돌린 것 "+std::to_wstring(none+refused)+L"건)":std::wstring())+L". 「되돌리기」 한 번으로 취소합니다.":std::wstring(L"원본 값으로 돌릴 수 없습니다."));
}
// ---- go there
static void go_base(const sedit::World &w,unsigned b) {if(!b)return;set_tab(TabBase);choose_base(b);look_at(area_centre(w,base_area_of(w,b)));}
static void go_person(const sedit::World &w,unsigned n) {
    uint8_t *p=sedit::person_num(w,n);if(!p)return;
    const unsigned b=place_of(w,p);if(b)go_base(w,b);else {set_tab(TabBase);m.people_all=true;}
    open_person(n);
}
static void go_area(const sedit::World &w,unsigned a) {if(!sedit::area_at(w,a))return;set_tab(TabArea);choose_area(a);look_at(area_centre(w,a));}
static void change_go(const sedit::World &w,const Change &c) {
    using K=sedit::OpKind;
    switch(c.kind) {
    case K::PersonMove:case K::PersonFieldSet:case K::PersonRelation:case K::NewForce:go_person(w,c.a);return;
    case K::GovernorSet:go_base(w,c.a);return;
    case K::BaseOwner:case K::BaseFieldSet:go_base(w,c.a);return;
    case K::ForceSet:case K::ForceDiplo:case K::RulerMove:case K::ForceDisband:case K::ForceExtinct:case K::ForceAbsorb:case K::CorpsNew:
        set_tab(TabForce);if(sedit::force_alive(w,c.a)) {m.force_a=static_cast<int>(c.a);reveal[LForce2]=static_cast<int>(c.a);}return;
    case K::AreaLink:go_area(w,c.a&0xFFFFu);return;
    case K::TreasureSet:case K::TreasureOwner:case K::TreasureName:case K::TreasureTrait:set_tab(TabTreasure);m.treasure=c.a;return;
    case K::TraitDef:case K::TraitName:set_tab(TabTrait);m.trait=c.a;return;
    case K::TacticDef:set_tab(TabTactic);m.tactic=c.a;return;
    case K::FormationDef:set_tab(TabFormation);m.formation=c.a;return;
    case K::GeoDef:set_tab(TabGeo);m.geo=c.a;return;
    case K::CityProvince:set_tab(TabGeo);m.geo=sedit::state_geo(w,sedit::state_of(w,c.a));return;
    case K::PerkDef:set_tab(TabTrade);return;
    case K::PaletteDef:set_tab(TabForce);return;
    case K::CapDef: {const int back=m.back_tab;set_tab(TabBase);m.base_mode=2;m.back_tab=back;return;}
    case K::PostTrait:case K::PostSet:set_tab(TabPost);m.post_fx_post=c.a;return;
    case K::Terrain:for(const sedit::Op &o:edit::current.ops)if(o.kind==K::Terrain) {set_tab(TabTerrain);look_at(o.a);return;}return;
    default:go_area(w,c.a);return;
    }
}
// ---- the kinds, as buttons with their counts (프리셋: what to take; 고친 곳: what to show)
static void kind_counts(const sedit::World &w,unsigned out[sedit::PresetKinds]) {
    for(unsigned k=0;k<sedit::PresetKinds;++k)out[k]=0;
    const bool built=sedit::builds_places(edit::current.ops);for(const Change &c:changes(w))out[sedit::preset_kind(c.kind,built)]+=c.count;
}
static double kind_buttons(double y,const unsigned *n,unsigned on,bool all) {   // the height used
    unsigned at=0;const auto put=[&](const std::wstring &t,unsigned arg,bool sel) {button(24+(at%3)*146.0,y+(at/3)*36.0,140,32,t,HKindPick,arg,true,sel,SPlain,gfx::FSmall);++at;};
    if(all)put(L"모두",sedit::PresetKinds,on==0);
    for(unsigned k=0;k<sedit::PresetKinds;++k)put(std::wstring(preset_kind_names[k])+L" "+std::to_wstring(n[k]),k,all?on==k+1:(on>>k&1u)!=0);
    return 72;
}
static std::vector<uint64_t> change_drawn;   // the key of every row as it was drawn: a press finds its change by it, not by its place in a list that may have changed since (baseid-125)
static void body_changes(const sedit::World &w) {
    using namespace gfx;
    unsigned n[sedit::PresetKinds];kind_counts(w,n);double y=68;y+=kind_buttons(y,n,m.c_kind,true)+4;
    const std::vector<Change> &all=changes(w);std::vector<Row> rows;const Change *chosen=nullptr;const bool built=sedit::builds_places(edit::current.ops);
    change_drawn.clear();for(const Change &c:all)change_drawn.push_back(change_key(c));
    for(size_t i=0;i<all.size();++i) {
        const Change &c=all[i];if(m.c_kind && sedit::preset_kind(c.kind,built)+1!=m.c_kind)continue;
        Row r;r.text=c.what;r.right=c.was.empty()?c.now:c.was+L" → "+c.now;r.value=static_cast<int>(i);r.order=static_cast<unsigned>(i);r.selected=change_key(c)==m.c_sel;rows.push_back(r);
        if(r.selected)chosen=&c;
    }
    search_box(LChanges,24,y,432);y+=34;filter_rows(LChanges,rows);
    list_box(LChanges,24,y,432,420,rows,all.empty()?L"아직 고친 것이 없습니다.":L"맞는 것이 없습니다.");y+=428;
    if(chosen) {
        text(24,y,432,26,chosen->what,FHead,tone::Title);
        text(24,y+27,432,22,chosen->was.empty()?chosen->now:L"원본 "+chosen->was+L"   →   지금 "+chosen->now,FSmall,tone::Text);
    } else para(24,y,432,48,L"줄을 누르면 원본 값과 지금 값이 보입니다. 원본과 같아진 값은 나오지 않습니다.",FSmall,tone::Muted);
    y+=54;
    {const Why why(chosen?L"이 편집은 여기서 원본으로 돌릴 수 없습니다. 「되돌리기」나 그 화면의 단추를 쓰세요.":L"목록에서 고친 곳을 먼저 고르세요.");button(24,y,212,36,L"원본 값으로",HAct,ActChangeBack,chosen && chosen->back,false,SPrimary);}{const Why why(L"목록에서 고친 곳을 먼저 고르세요.");button(244,y,212,36,L"그곳으로 가기",HAct,ActChangeGo,chosen!=nullptr,false,SPlain,FSmall);}
    y+=42;
    size_t can=0;for(const Row &r:rows)if(all[static_cast<size_t>(r.value)].back)++can;
    {const Why why(L"목록에 원본 값으로 돌릴 수 있는 것이 없습니다.");button(24,y,432,34,L"목록의 "+std::to_wstring(can)+L"건을 모두 원본 값으로",HAct,ActChangeRedo,can!=0,false,SPlain,FSmall);}
}
// ---- 프리셋 files: <game>\AI_TacticsMod\시나리오\프리셋 (the list of scenarios reads only the folder above it)
struct PresetFile {std::wstring file,name,from;unsigned n[sedit::PresetKinds]={};};
static std::vector<PresetFile> preset_files;static bool preset_listed;
struct BaseName {unsigned id,year;std::wstring name;};
static std::vector<BaseName> base_names;
static std::wstring preset_folder() {const std::wstring d=share_folder()+L"\\프리셋";CreateDirectoryW(d.c_str(),nullptr);return d;}
static void list_presets() {
    preset_listed=true;preset_files.clear();const std::wstring dir=preset_folder();WIN32_FIND_DATAW fd{};
    HANDLE h=FindFirstFileW((dir+L"\\*"+ShareExtension).c_str(),&fd);if(h==INVALID_HANDLE_VALUE)return;
    do {
        if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)continue;
        std::string text;sedit::Scenario s;if(!read_file(dir+L"\\"+fd.cFileName,text) || !sedit::parse_scenario(text,s))continue;
        PresetFile f;f.file=fd.cFileName;f.name=s.name;f.from=s.intro;const bool built=sedit::builds_places(s.edits.ops);for(const sedit::Op &o:s.edits.ops)++f.n[sedit::preset_kind(o.kind,built)];
        preset_files.push_back(std::move(f));
    } while(FindNextFileW(h,&fd));
    FindClose(h);
    std::sort(preset_files.begin(),preset_files.end(),[](const PresetFile &a,const PresetFile &b){return a.name<b.name;});
}
static const PresetFile *preset_chosen() {for(const PresetFile &f:preset_files)if(f.file==m.p_file)return &f;return nullptr;}
static const std::vector<BaseName> &originals() {   // the scenarios of the game, read once
    if(base_names.empty())for(unsigned id=1;id<sedit::FirstNumber;++id) {
        std::string bytes;if(blocked_base(static_cast<int>(id)) || !read_original(static_cast<int>(id),bytes))continue;
        const std::wstring n=sedit::header_name(bytes);if(!n.empty())base_names.push_back(BaseName{id,sedit::header_year(bytes),n});
    }
    return base_names;
}
// The edits of the kinds that are on, without the ones that are back at the original value.
static std::vector<sedit::Op> preset_taken(const sedit::World &w,unsigned kinds) {
    std::vector<sedit::Op> ops=edit::current.ops,out;sedit::compact_gates(ops);
    for(const sedit::Op &o:sedit::preset_ops(ops,kinds)) {Change c{};if(o.kind==sedit::OpKind::PlaceName || change_of(w,o,c))out.push_back(o);}
    return out;
}
static std::vector<std::pair<unsigned,unsigned>> preset_rulers(const sedit::World &w) {   // as the scenario had them, then the forces made since
    std::vector<std::pair<unsigned,unsigned>> out=origin::rulers;
    for(const auto &r:sedit::force_rulers(w)) {bool there=false;for(const auto &o:out)there=there || o.first==r.first;if(!there)out.push_back(r);}
    return out;
}
static void preset_save() {
    const sedit::World w=game_world();sedit::Scenario s;s.edits.ops=preset_taken(w,m.p_kinds);
    if(s.edits.ops.empty()) {session::say(L"고른 종류에 가져갈 편집이 없습니다.");return;}
    const std::wstring title=session::title.empty()?base_title:session::title;
    s.name=trimmed(m.p_name);if(s.name.empty())s.name=(title+L" 편집").substr(0,sedit::NameChars);
    s.intro=title;s.base=session::base;s.rulers=preset_rulers(w);s.edits.base=s.base;s.edits.name=s.name;
    const std::wstring dir=preset_folder(),file=free_file(dir,s.name);
    if(!write_file(dir+L"\\"+file,sedit::serialize_scenario(s))) {session::say(L"프리셋을 저장하지 못했습니다: "+file);return;}
    editor_log("scenario_editor_preset_saved",static_cast<unsigned>(s.edits.ops.size()),m.p_kinds);
    list_presets();m.p_file.clear();m.p_name.clear();session::say(L"프리셋 「"+s.name+L"」을 저장했습니다. 다른 시나리오를 편집할 때 이 목록에 보입니다.");
}
static bool preset_read(sedit::Scenario &s,std::vector<sedit::Op> *whole=nullptr) {
    std::string text;
    if(!m.p_file.empty() && read_file(preset_folder()+L"\\"+m.p_file,text) && sedit::parse_scenario(text,s)) {if(whole)*whole=s.edits.ops;s.edits.ops=sedit::preset_ops(s.edits.ops,m.p_kinds);return true;}
    session::say(L"프리셋 파일을 읽지 못했습니다.");preset_listed=false;return false;
}
// baseid-94: what went in and what was left out, with the reason (user 2026-12-19 「프리셋 적용했더니 도겸군 지역이 원소군에 있고 뭐지..?」)
struct Report {std::wstring name;std::vector<sedit::Op> in;std::vector<sedit::Drop> out;};
static Report report;static bool fit_note;   // fit_note: from hook_new_game to the first frame of the editor (the page's model is made new between)
static const wchar_t *refusal_word(const sedit::World &w,const sedit::Op &o) {
    using K=sedit::OpKind;
    switch(o.kind) {
    case K::PersonMove:case K::PersonFree:case K::PersonKill:case K::PersonCapture:case K::PersonRevive:case K::PersonHomeSet: {
        uint8_t *p=sedit::person_num(w,o.a);const unsigned st=p?sedit::field<uint8_t>(p,sedit::off::PersonStatus):0u;
        return st==sedit::StRuler?L"군주는 그대로 둠":st==sedit::StViceroy?L"도독은 그대로 둠":st==sedit::StDead?L"이미 사망함":st==sedit::StHidden || st==sedit::StUnfound?L"아직 등장 전":
            o.kind==K::PersonCapture?L"같은 세력의 성":o.kind==K::PersonRevive && st>=sedit::StGovernor && st<=sedit::StPlain?L"이미 벼슬 중":L"적용할 수 없음";
    }
    case K::BaseOwner:return L"군주가 사는 성이거나 마지막 성";
    case K::Terrain:return L"칠할 수 없는 칸";
    default:return L"적용할 수 없음";
    }
}
static std::wstring drop_word(const sedit::World &w,const sedit::Drop &d) {
    switch(d.why) {
    case sedit::DropForce:return L"그 군주의 세력이 없음";case sedit::DropBase:return L"그 성·관문이 없음";case sedit::DropCorps:return L"군단은 옮기지 않음";
    case sedit::DropPlace:return L"새 시나리오로만 옮김";case sedit::DropLastCity:return L"하나뿐인 성이 없어져 세력이 해산됨";
    case sedit::DropMap:return L"지도 일부만 있는 시나리오";default:return refusal_word(w,d.op);
    }
}
static void report_rows(const sedit::World &w,std::vector<Row> &rows,bool out) {
    const size_t n=out?report.out.size():report.in.size();std::map<std::wstring,size_t> at;std::vector<unsigned> count;
    for(size_t i=0;i<n;++i) {
        const sedit::Op &o=out?report.out[i].op:report.in[i];Change c{};change_of(w,o,c);const bool many=o.kind==sedit::OpKind::Terrain || o.kind==sedit::OpKind::HexArea;
        std::wstring what=many?std::wstring(o.kind==sedit::OpKind::Terrain?L"지형 칸":L"영역 칸"):c.what.empty()?std::wstring(map_change_name(o.kind)):c.what,right=out?drop_word(w,report.out[i]):many?std::wstring(L"적용"):c.now;
        const std::wstring key=what+L"\n"+right;const auto f=at.find(key);if(f!=at.end()) {++count[f->second];continue;}
        at.emplace(key,rows.size());count.push_back(1);Row r;r.text=what;r.right=right;r.value=r.order=static_cast<int>(rows.size());r.dim=out;rows.push_back(r);
    }
    for(size_t i=0;i<rows.size();++i)if(count[i]>1)rows[i].text+=L" "+std::to_wstring(count[i])+L"건";
}
static void preset_here() {
    sedit::Scenario s;std::vector<sedit::Op> whole;if(!preset_read(s,&whole))return;
    const sedit::World w=game_world();unsigned refused=0;
    const bool built=sedit::builds_places(whole);std::vector<sedit::Op> rest,not_done;std::vector<sedit::Drop> drops;
    for(const sedit::Op &o:s.edits.ops)if(sedit::preset_kind(o.kind,built)!=sedit::PresetPlaces)rest.push_back(o);
    report=Report{};report.name=s.name;report.in=sedit::fit_ops(w,rest,s.rulers,drops,&whole);report.out=std::move(drops);
    for(const sedit::Op &o:s.edits.ops)if(sedit::preset_kind(o.kind,built)==sedit::PresetPlaces)report.out.push_back(sedit::Drop{o,sedit::DropPlace});
    const unsigned done=report.in.empty()?0u:live_bundle(report.in,refused,&not_done);change_list_key=0;
    for(const sedit::Op &o:not_done) {
        report.out.push_back(sedit::Drop{o,sedit::DropRefused});
        for(size_t i=0;i<report.in.size();++i) {const sedit::Op &q=report.in[i];if(q.kind==o.kind && q.a==o.a && q.b==o.b && q.c==o.c) {report.in.erase(report.in.begin()+static_cast<std::ptrdiff_t>(i));break;}}
    }
    m.p_report=true;m.p_report_out=!report.out.empty();scroll[LReport]=0;
    std::wstring t=done?L"「"+s.name+L"」에서 "+std::to_wstring(done)+L"건을 적용했습니다. 「되돌리기」 한 번으로 모두 취소합니다.":L"「"+s.name+L"」에서 적용한 것이 없습니다.";
    if(!report.out.empty())t+=L" "+std::to_wstring(report.out.size())+L"건은 뺐습니다. 까닭은 왼쪽 목록에 있습니다.";
    session::say(t);
}
// 「다른 시나리오로 만들기」: the ops find their place when the new scenario is made for the first time (hook_new_game), and the editor then says what was left out.
static void note_fit(const sedit::World &w,const std::wstring &name,const std::vector<sedit::Op> &ops,const std::vector<sedit::Drop> &drops) {
    (void)w;report=Report{name,ops,drops};fit_note=true;
}
static void note_fit_shown() {   // the first frame of the editor
    if(!fit_note)return;
    fit_note=false;if(report.out.empty())return;
    set_tab(TabPreset);m.p_report=m.p_report_out=true;scroll[LReport]=0;
    session::say(L"프리셋에서 "+std::to_wstring(report.in.size())+L"건을 적용하고 "+std::to_wstring(report.out.size())+L"건을 뺐습니다. 까닭은 왼쪽 목록에 있습니다.");
}
static void preset_other(unsigned base) {
    sedit::Scenario s;std::string bytes;if(!preset_read(s))return;
    if(s.edits.ops.empty()) {session::say(L"고른 종류에 편집이 없습니다.");return;}
    if(blocked_base(static_cast<int>(base)) || !read_original(static_cast<int>(base),bytes)) {session::say(L"원래 시나리오 파일을 읽지 못했습니다.");return;}
    library::scan();const std::wstring dir=share_folder(),preset=s.name;
    s.name=sedit::auto_name(sedit::header_name(bytes),library::names());s.intro=sedit::header_intro(bytes);
    s.base=static_cast<int>(base);s.base_check=sedit::file_check(bytes);s.year=0;s.fact=-1;s.edits.base=s.base;s.edits.name=s.name;
    const std::wstring file=free_file(dir,s.name);
    if(!write_file(dir+L"\\"+file,sedit::serialize_scenario(s))) {session::say(L"저장하지 못했습니다: "+file);return;}
    library::scan();const unsigned number=library::number_of(file);m.p_other=false;
    editor_log("scenario_editor_preset_scenario",base|(number<<16),static_cast<unsigned>(s.edits.ops.size()));
    session::say(number?L"「"+preset+L"」을 넣은 새 시나리오 「"+s.name+L"」을 만들었습니다. 새로시작의 시나리오 목록에 보입니다.":L"「"+s.name+L"」 파일은 만들었지만 목록 번호(105~149)가 모두 찼습니다.");
}
static void preset_delete(ULONGLONG now) {
    const PresetFile *f=preset_chosen();if(!f)return;
    if(now>m.p_armed) {m.p_armed=now+4000;return;}
    m.p_armed=0;const std::wstring dir=preset_folder(),trash=dir+L"\\삭제됨",name=f->name;CreateDirectoryW(trash.c_str(),nullptr);
    if(!MoveFileExW((dir+L"\\"+f->file).c_str(),(trash+L"\\"+free_file(trash,name)).c_str(),0)) {session::say(L"파일을 옮기지 못했습니다.");return;}
    m.p_file.clear();list_presets();session::say(L"프리셋 「"+name+L"」을 지웠습니다 (파일은 시나리오\\프리셋\\삭제됨 폴더로 옮겼습니다).");
}
static void body_preset(const sedit::World &w,ULONGLONG now) {
    using namespace gfx;
    if(!preset_listed)list_presets();
    const PresetFile *f=preset_chosen();
    if(m.p_report) {   // baseid-94
        text(24,68,340,28,L"「"+report.name+L"」 적용 결과",FHead,tone::Title);button(376,68,80,28,L"뒤로",HAct,ActReportClose,true,false,SPlain,FSmall);
        button(24,102,212,36,L"적용한 것 "+std::to_wstring(report.in.size())+L"건",HAct,ActReportIn,true,!m.p_report_out);
        button(244,102,212,36,L"뺀 것 "+std::to_wstring(report.out.size())+L"건",HAct,ActReportOut,true,m.p_report_out);
        std::vector<Row> rows;report_rows(w,rows,m.p_report_out);
        search_box(LReport,24,146,432);filter_rows(LReport,rows);list_box(LReport,24,180,432,488,rows,m.p_report_out?L"뺀 것이 없습니다.":L"적용한 것이 없습니다.");
        para(24,676,432,90,m.p_report_out?L"뺀 것은 이 시나리오에서 아무것도 바꾸지 않았습니다. 무장은 있던 곳에 그대로 있습니다. 영역과 새 거점은 「다른 시나리오로 만들기」로만 옮깁니다. 성·관문·영역은 서로 이어져 있어서 일부만 옮기면 땅의 주인이 어긋나기 때문입니다.":
            L"한 번에 적용했습니다. 마음에 들지 않으면 「되돌리기」를 한 번 누르세요.",FSmall,tone::Muted);
        return;
    }
    if(f && m.p_other) {
        text(24,68,340,30,L"「"+f->name+L"」을 넣을 시나리오",FHead,tone::Title);button(376,68,80,30,L"뒤로",HAct,ActPresetBack);
        para(24,104,432,44,L"고른 원작 시나리오로 새 시나리오를 만듭니다. 원작과 이미 만든 시나리오는 바뀌지 않습니다.",FSmall,tone::Muted);
        std::vector<Row> rows;for(const BaseName &b:originals()) {Row r;r.text=b.name;r.right=std::to_wstring(b.year)+L"년";r.value=static_cast<int>(b.id);r.number=r.order=b.id;rows.push_back(r);}
        search_box(LPresetBase,24,152,432);filter_rows(LPresetBase,rows);list_box(LPresetBase,24,186,432,580,rows,L"맞는 시나리오가 없습니다.");return;
    }
    unsigned n[sedit::PresetKinds];if(f) {for(unsigned k=0;k<sedit::PresetKinds;++k)n[k]=f->n[k];} else kind_counts(w,n);
    unsigned sum=0;for(unsigned k=0;k<sedit::PresetKinds;++k)if(m.p_kinds>>k&1u)sum+=n[k];
    double y=68;
    if(f) {
        text(24,y,340,28,f->name,FHead,tone::Title);button(376,y,80,28,L"목록",HAct,ActPresetBack,true,false,SPlain,FSmall);
        text(24,y+28,432,22,f->from.empty()?std::wstring():L"「"+f->from+L"」에서 만든 프리셋",FSmall,tone::Muted);
    } else {
        text(24,y,432,28,L"지금 편집을 프리셋으로",FHead,tone::Title);
        text(24,y+28,432,22,L"가져갈 종류를 고르고 저장하세요.",FSmall,tone::Muted);
    }
    y+=56;y+=kind_buttons(y,n,m.p_kinds,false)+6;
    if(f) {
        const unsigned live=sum-((m.p_kinds>>sedit::PresetPlaces&1u)?n[sedit::PresetPlaces]:0u);   // 성·영역 only with a new scenario
        {const Why why(L"고른 종류에 이 시나리오로 옮길 것이 없습니다. 성·영역은 「다른 시나리오로 만들기」로만 옮깁니다.");button(24,y,432,38,L"이 시나리오에 적용 ("+std::to_wstring(live)+L"건)",HAct,ActPresetHere,live!=0,false,SPrimary);}
        {const Why why(L"고른 종류에 옮길 것이 없습니다.");button(24,y+44,270,36,L"다른 시나리오로 만들기",HAct,ActPresetOther,sum!=0,false,SPlain,FSmall);}
        button(302,y+44,154,36,now<m.p_armed?L"정말 지우기":L"프리셋 지우기",HAct,ActPresetDelete,true,false,SDanger,FSmall);
    } else {
        text_box(24,y,432,36,TfPreset,0,m.p_name,L"프리셋 이름");
        {const Why why(L"고른 종류에 저장할 편집이 없습니다.");button(24,y+44,432,36,L"프리셋으로 저장 ("+std::to_wstring(sum)+L"건)",HAct,ActPresetSave,sum!=0,false,SPrimary);}
    }
    y+=90;fill(24,y,432,1,tone::GoldDim);y+=8;
    text(24,y,432,26,L"저장한 프리셋 "+std::to_wstring(preset_files.size())+L"개",FHead,tone::Title);y+=30;
    std::vector<Row> rows;
    for(size_t i=0;i<preset_files.size();++i) {
        const PresetFile &p=preset_files[i];unsigned all=0;for(unsigned k:p.n)all+=k;
        Row r;r.text=p.name;r.key=p.name+L" "+p.from;r.right=(p.from.empty()?std::wstring():p.from+L" · ")+std::to_wstring(all)+L"건";r.value=static_cast<int>(i);r.order=static_cast<unsigned>(i);r.selected=p.file==m.p_file;rows.push_back(r);
    }
    search_box(LPresets,24,y,432);y+=34;filter_rows(LPresets,rows);
    list_box(LPresets,24,y,432,770-y,rows,L"아직 저장한 프리셋이 없습니다. 위에서 종류를 고르고 저장하면 여기에 보입니다.");
}
// ---- 찾기
static void body_find(const sedit::World &w) {
    using namespace gfx;
    constexpr int BaseMark=1<<16,AreaMark=2<<16;
    text(24,66,432,24,L"이름을 쓰고 Enter를 누르거나 줄을 누르면 그곳으로 갑니다.",FSmall,tone::Muted);
    search_box(LFind,24,94,432);
    std::vector<Row> rows;
    if(query_of(LFind).empty()) {list_box(LFind,24,130,432,636,rows,L"무장, 성, 관문, 항구, 마을을 이름으로 찾습니다. 초성만 써도 됩니다. Ctrl+F를 눌러도 이 화면이 열립니다.");return;}
    const auto add=[&](const std::wstring &name,const std::wstring &right,int value,unsigned number) {if(name.empty())return;Row r;r.text=name;r.right=right;r.value=value;r.number=number;r.order=static_cast<unsigned>(value);rows.push_back(r);};
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(sedit::base_at(w,b) && base_area_of(w,b))add(base_name(w,b),(sedit::city_number(b)?L"성 · ":L"관문 · ")+force_or_none(w,sedit::base_force(w,b)),BaseMark|static_cast<int>(b),0);
    for(unsigned a=1;a<=sedit::MaxArea;++a)if(sedit::area_at(w,a) && !area_place_base(w,a)) {
        const unsigned k=sedit::area_kind_now(w,a);
        add(area_label(w,a),k==sedit::TerrainPort?L"항구":k==sedit::TerrainTown?L"마을":L"지역",AreaMark|static_cast<int>(a),0);
    }
    for(unsigned n=1;n<=sedit::MaxPersonNumber;++n)if(uint8_t *p=sedit::person_num(w,n))if(sedit::field<uint8_t>(p,sedit::off::PersonStatus))add(person_name_of(p),person_at(w,p,sedit::person_force_of(w,p)),static_cast<int>(n),n);
    filter_rows(LFind,rows);list_box(LFind,24,130,432,636,rows,L"맞는 이름이 없습니다.");
}
static void find_go(unsigned index) {
    if(index>=row_values[LFind].size())return;
    const sedit::World w=game_world();const unsigned v=static_cast<unsigned>(row_values[LFind][index]),id=v&0xFFFFu;
    if(v>>16==1)go_base(w,id);else if(v>>16==2)go_area(w,id);else go_person(w,id);
}
// ---- presses (screen_press); true = done here
static const Change *change_chosen(const sedit::World &w) {for(const Change &c:changes(w))if(change_key(c)==m.c_sel)return &c;return nullptr;}
static bool preset_press(const Event &e,ULONGLONG now) {
    const sedit::World w=game_world();
    if(e.id==HKindPick) {
        if(m.tab==TabChanges) {m.c_kind=e.arg==sedit::PresetKinds?0u:e.arg+1;scroll[LChanges]=0;}
        else if(e.arg<sedit::PresetKinds)m.p_kinds^=1u<<e.arg;
        return true;
    }
    if(e.id==HRow) {
        const unsigned lid=e.arg>>16,i=e.arg&65535u;if(lid>=ListCount || i>=row_values[lid].size())return false;
        const size_t v=static_cast<size_t>(row_values[lid][i]);
        if(lid==LFind) {find_go(i);return true;}
        if(lid==LChanges) {if(v<change_drawn.size())m.c_sel=change_drawn[v];return true;}
        if(lid==LPresets) {if(v<preset_files.size()) {m.p_file=m.p_file==preset_files[v].file?std::wstring():preset_files[v].file;m.p_armed=0;}return true;}
        if(lid==LPresetBase) {preset_other(static_cast<unsigned>(v));return true;}
        return false;
    }
    if(e.id!=HAct)return false;
    switch(e.arg) {
    case ActFind:if(m.tab==TabFind && ui_mode()==ModeData)set_tab(m.back_tab);else set_tab(TabFind);return true;
    case ActPresetSave:preset_save();return true;
    case ActPresetHere:preset_here();return true;
    case ActReportClose:m.p_report=false;return true;
    case ActReportIn:case ActReportOut:m.p_report_out=e.arg==ActReportOut;scroll[LReport]=0;return true;
    case ActPresetOther:m.p_other=true;scroll[LPresetBase]=0;return true;
    case ActPresetBack:if(m.p_other)m.p_other=false;else m.p_file.clear();return true;
    case ActPresetDelete:preset_delete(now);return true;
    case ActChangeBack:if(const Change *c=change_chosen(w))change_back(std::vector<Change>(1,*c));return true;
    case ActChangeGo:if(const Change *c=change_chosen(w)) {const Change to=*c;change_go(w,to);}return true;
    case ActChangeRedo: {
        std::vector<Change> list;const std::vector<Change> &all=changes(w);
        for(int v:row_values[LChanges])if(static_cast<size_t>(v)<change_drawn.size())for(const Change &c:all)if(c.back && change_key(c)==change_drawn[static_cast<size_t>(v)]) {list.push_back(c);break;}
        if(!list.empty())change_back(list);
        return true;
    }
    default:return false;
    }
}
