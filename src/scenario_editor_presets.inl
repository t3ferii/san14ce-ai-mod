// 프리셋·고친 곳·찾기 (baseid-86·87): three pages of the 자료 list. Included by scenario_editor_screen.inl, inside namespace panel.
//  프리셋   the edits made so far, by kind, as a file of their own; put on the scenario that is open, or on another original as a new entry
//  고친 곳  every value that differs from the original, what it was, back to it, go there
//  찾기     officers, cities, gates, ports and towns by name (Ctrl+F)
static const wchar_t *const preset_kind_names[sedit::PresetKinds]={L"지형",L"성·관문·거점·항구",L"무장·명품·개성",L"시나리오 특징"};   // te1222 the order of sedit::PresetKind
static unsigned change_kind(sedit::OpKind k,uint32_t a,uint32_t b) {return sedit::preset_kind(sedit::Op{k,a,b,0});}
static void count_kinds(const std::vector<sedit::Op> &ops,unsigned out[sedit::PresetKinds]) {   // the ground in cells, everything else in edits
    std::set<unsigned> cells;bool other=false;
    for(const sedit::Op &o:ops) {
        if(o.kind==sedit::OpKind::Terrain || sedit::ground_cell_op(o.kind))cells.insert(o.a);
        else if(sedit::ground_draw_op(o.kind))other=true;
        else ++out[sedit::preset_kind(o)];
    }
    out[sedit::PresetGround]+=cells.empty()?(other?1u:0u):static_cast<unsigned>(cells.size());
}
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
static const wchar_t *treasure_value_name(unsigned f) {static const wchar_t *const n[sedit::TreasureFields]={L"종류",L"능력",L"능력값",L"효과",L"가치",L"그림",L"양도"};return f<sedit::TreasureFields?n[f]:L"";}
static const wchar_t *map_change_name(sedit::OpKind k) {
    using K=sedit::OpKind;
    switch(k) {
    case K::AreaCreate:return L"새 지역";case K::BaseCreate:return L"새 관문";case K::BaseState:return L"관문 상태";case K::AreaMove:return L"중심 옮김";case K::GateTurn:case K::GateAngle:return L"관문 방향";
    case K::AreaKind:return L"거점 종류";case K::BaseVoid:return L"거점 지움";case K::BaseFound:case K::BaseStand:return L"새 성";case K::AreaVoid:return L"지역 지움";default:return L"거점";
    }
}
// ---- edui1228-13 (user 2026-12-28 「이름 수정은 자유로워야해」): the name a thing had before every edit. false = it had none (made in the editor), or it cannot be known here.
static bool made_here(sedit::OpKind k,uint32_t a) {for(const sedit::Op &o:edit::current.ops)if(o.kind==k && o.a==a)return true;return false;}
static const uint8_t *first_bytes(const uint8_t *at) {for(const fixdefs::Saved &s:fixdefs::saved)if(s.at==at)return s.bytes.data();return nullptr;}   // common data, kept before its first edit
static bool first_name(const sedit::World &w,const sedit::Op &o,std::wstring &was) {
    using namespace sedit;using K=OpKind;was.clear();
    const auto from=[&](const uint8_t *p,unsigned units) {if(p)was=wide_units(p,units);return !was.empty();};
    if(o.kind==K::PlaceName) {   // o.a = the area. A place that is another kind now takes the name of its area
        uint8_t *a=origin::ready?origin::part(origin::areas,o.a):nullptr;if(!a || made_here(K::AreaCreate,o.a))return false;
        const unsigned b=area_place_base(w,o.a);const auto i=origin::bases.find(b);
        if(b && origin::seat[o.a]==b && i!=origin::bases.end() && !i->second.empty() && from(i->second.data()+off::BaseName,BaseNameMax))return true;
        return from(a+off::AreaName,AreaNameMax);
    }
    if(o.kind==K::TraitName) {uint8_t *t=origin::ready?origin::part(origin::traits,o.a):nullptr;return from(t?t+off::TraitName:nullptr,off::TraitNameChars);}
    if(o.kind==K::TreasureName) {uint8_t *t=origin::ready?origin::part(origin::treasures,o.a):nullptr;return t && read_treasure_field(t,TreasureFieldKind) && from(t+off::TreasureName,off::TreasureNameChars);}
    if(o.kind!=K::Text)return false;
    if(officer_name_text(o.b)) {   // an empty 이름 or 자 is a name too
        uint8_t *p=origin::ready?origin::part(origin::people,o.a):nullptr;if(!p || made_here(K::PersonNew,o.a))return false;
        was=person_text(p,o.b);return o.b!=TextSurname || !was.empty();
    }
    switch(o.b) {
    case TextTacticName: {uint8_t *t=our_tactic(o.a)?nullptr:tactic_at(w,o.a);const uint8_t *s=t?first_bytes(t+off::TacticName):nullptr;return s && s[off::TacticFamily-off::TacticName] && from(s,off::TacticNameChars);}   // 계통 0 = a number the original left empty
    case TextKingdomName: {uint8_t *k=o.a<FirstOwnKingdom?kingdom_at(w,o.a):nullptr;   // an empty place is called 「국호」, and that is no name to go back to
        return from(k?first_bytes(k+KingdomName):nullptr,KingdomNameChars);}
    case TextPolicyName: {uint8_t *p=new_policy_place(o.a)?nullptr:policy_at(w,o.a);   // nor is what stands in an empty place of the policies
        return from(p?first_bytes(p+PolicyName):nullptr,PolicyNameChars);}
    case TextStateName:return o.a<=MaxGeo && fixdefs::state_seen[o.a] && from(fixdefs::state_was[o.a],StateNameChars);
    case TextScenicName:return o.a<=MaxScenic && !fixdefs::scenic_was[o.a].empty() && from(fixdefs::scenic_was[o.a].data()+ScenicNameAt,ScenicNameUnits);
    case TextGeoName: {const Op *look=edit::current.find_keyed(K::GeoDef,o.a,GeoFieldLook);const geo::Original *g=geo::original(w,look?look->c:o.a);if(g)was=wide_at(g->name,GeoNameChars);return !was.empty();}   // as write_geo_name: of the look it has
    case TextShipName:case TextShipShort:
        if(new_ship(o.a)) {const NewShipRow &r=new_ship_row(o.a);was=o.b==TextShipName?r.name:r.brief;return true;}
        if(water_place(o.a) || land_place(o.a)) {uint8_t *f=formation_at(w,o.a);const uint8_t *s=f?first_bytes(f+ShipRowFrom):nullptr;return from(s?s+(o.b==TextShipName?ShipRowName:ShipRowShort)-ShipRowFrom:nullptr,o.b==TextShipName?ShipNameChars:ShipShortChars);}
        return false;
    default:return false;   // a description: its page has the button for the original text
    }
}
static bool name_line(const sedit::World &w,const sedit::Op &o,Change &c,const std::wstring &now) {
    std::wstring was;c.back=first_name(w,o,was);const auto word=[](const std::wstring &s) {return s.empty()?std::wstring(L"없음"):s;};
    c.was=c.back?word(was):std::wstring();c.now=word(now);return !c.back || was!=now;
}
static bool change_of(const sedit::World &w,const sedit::Op &o,Change &c) {   // false = back at the original value already
    using K=sedit::OpKind;
    c.kind=o.kind;c.a=o.a;c.b=o.b;
    const bool has=origin::ready;
    if(sedit::ground_draw_op(o.kind)) {c.kind=K::Terrain;c.a=c.b=0;c.what=L"고친 지형";c.back=has;return true;}   // te1222: one row for the ground
    const auto words=[&](const std::wstring &was,const std::wstring &now) {c.was=was;c.now=now;};
    switch(o.kind) {
    case K::GateFree:c.b=0;c.what=base_name(w,o.a)+L" · 주인";c.now=L"주인 없음";return o.c!=0;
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
        const unsigned v0=sedit::stored_person_field(was,*f);words(field_word(w,*f,v0),field_word(w,*f,v));c.back=true;return v!=v0;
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
        c.what=base_name(w,o.a)+L" · "+sedit::base_field(o.b).label;
        const auto word=[&](long long x) {return o.b!=sedit::BaseFieldTactic?std::to_wstring(x):x?slot_name(w,sedit::FieldTactic,static_cast<unsigned>(x)):std::wstring(L"없음");};
        words(v0<0?std::wstring():word(v0),word(v));c.back=v0>=0;return v0!=v;
    }
    case K::AreaFieldSet: {
        const long long v0=has?origin::area_value(o.a,o.b):-1,v=sedit::read_area_field(w,o.a,o.b);
        const auto word=[&](long long x) {return o.b==sedit::AreaFieldEdge?std::wstring(x?L"예외":L"됨"):std::to_wstring(x);};
        c.what=area_label(w,o.a)+L" · "+area_value_name(o.b);words(v0<0?std::wstring():word(v0),word(v));c.back=v0>=0;return v0!=v;
    }
    case K::ForceSet: {
        uint8_t *was=has?origin::part(origin::force,o.a):nullptr;const unsigned f=o.b,v=sedit::read_force_field(w,o.a,f),v0=was?sedit::force_value_of(was,f):0u;
        const bool seat=sedit::force_seat_field(f),book=sedit::force_book_field(f),plan=sedit::force_plan_field(f);   // map1224-20, 21
        const std::wstring name=f==sedit::ForceFieldRank?L"작위":f==sedit::ForceFieldColor?L"색":f==sedit::ForceFieldKingdom?L"국호":f==sedit::ForceFieldAdvisor?L"군사":f==sedit::ForceFieldDoctrine?L"방책 경험":f==sedit::ForceFieldFortune?L"천시":
            sedit::force_opened_field(f)?L"넓힌 칸 "+std::wstring(council_names[f-sedit::ForceFieldOpened]):seat?L"시정 "+std::wstring(council_names[(f-sedit::ForceFieldSeat)/sedit::CouncilSeatCount]):book?L"전법서 "+book_name(w,f-sedit::ForceFieldBook):plan?L"방책 "+plan_name(w,f-sedit::ForceFieldPlan):std::wstring(L"값");
        c.what=force_name(w,o.a)+L" · "+name;
        const auto word=[&](unsigned x)->std::wstring {return f==sedit::ForceFieldRank?rank_title(w,x):f==sedit::ForceFieldColor?L"#"+std::to_wstring(x):f==sedit::ForceFieldKingdom?kingdom_word(w,x):
            f==sedit::ForceFieldAdvisor || seat?who_or_none(w,x):plan?std::wstring(x?L"획득":L"없음"):f==sedit::ForceFieldFortune?std::wstring(x?L"있음":L"없음"):std::to_wstring(x);};
        c.back=was && !seat;words(was?word(v0):std::wstring(),word(v));return !was || v!=v0;
    }
    case K::ForceDiplo:c.b&=0xFFu;c.what=force_name(w,o.a)+L" · 외교";c.now=force_name(w,o.b&0xFFu);return true;
    case K::RulerSet:c.b=0;c.what=force_name(w,o.a)+L" · 새 군주";c.now=person_name(w,o.b);return true;   // map1224-20..22
    case K::FlagLetter:c.b=0;c.what=force_name(w,o.a)+L" · 깃발 글자";c.now=flag_text(w,o.a);return own_letter(w,o.a)!=0;
    case K::PrincipleDef:c.what=L"주의 "+std::wstring(sedit::names::principle(o.a))+L" · "+council_names[o.b%sedit::CouncilRowCount]+(o.b<sedit::CouncilRowCount?L" 처음 칸":L" 한도");c.now=std::to_wstring(o.c);return true;   // map1224-24
    case K::CouncilRule:c.what=force_name(w,o.a)+L" · 시정 칸 "+council_names[o.b%sedit::CouncilRowCount];c.now=L"열린 칸 "+std::to_wstring(sedit::council_word_open(o.c))+L", 최대 "+std::to_wstring(sedit::council_word_most(o.c));return true;   // map1224-33
    case K::PolicyDef:c.what=L"정책 "+sedit::policy_title(w,o.a)+(o.b<sedit::PolicyEffects?L" · 효과 "+std::to_wstring(o.b+1):std::wstring(o.b==sedit::PolicyFieldRow?L" · 분야":L" · 비용"));
        c.now=o.b<sedit::PolicyEffects?o.c?effect_word(w,o.c):std::wstring(L"없음"):o.b==sedit::PolicyFieldRow && o.c<sedit::CouncilRowCount?std::wstring(council_names[o.c]):std::to_wstring(o.c);return true;
    case K::PolicyLevel:c.what=L"정책 효과 "+effect_word(w,o.a)+L" · Lv"+std::to_wstring(o.b+1);c.now=std::to_wstring(o.c);return true;
    case K::PolicyTrait:c.b=0;c.what=L"정책 "+sedit::policy_title(w,o.a)+L" · 주는 개성";c.now=o.c?slot_name(w,sedit::FieldTrait,sedit::policy_trait_number(o.c))+L" (Lv"+std::to_wstring(sedit::policy_trait_level(o.c))+L"부터)":std::wstring(L"없음");return true;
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
        c.a=c.b=0;c.what=L"고친 지형";c.back=has;uint8_t *h=sedit::hex_at(w,o.a);
        return !h || !has || o.a>=origin::ground.size() || origin::ground[o.a]!=sedit::field<uint8_t>(h,sedit::off::HexTerrain) || sedit::op_height(o);
    }
    case K::HexArea: {
        c.a=o.b;c.b=0;c.what=area_label(w,o.b)+L" · 넓힌 칸";uint8_t *h=sedit::hex_at(w,o.a);
        if(h && !sedit::field<uint16_t>(h,sedit::off::HexArea))return false;   // te1222-28: impassable now, the ground's row says it
        return !h || !has || o.a>=origin::land.size() || origin::land[o.a]!=sedit::field<uint16_t>(h,sedit::off::HexArea);
    }
    case K::PlaceName:c.b=0;if(o.a&sedit::PlaceBase)return false;c.what=area_label(w,o.a)+L" · 이름";return name_line(w,o,c,place_shown_name(w,o.a));
    case K::CityProvince: {
        const auto f=origin::state.find(o.a);const unsigned v=sedit::state_of(w,o.a),v0=has && f!=origin::state.end()?f->second:0u;
        c.what=base_name(w,o.a)+L" · 주";words(v0?sedit::state_name(w,v0):std::wstring(),sedit::state_name(w,v));c.back=v0!=0;return !v0 || v!=v0;
    }
    case K::BaseLink:c.what=base_name(w,o.a&0xFFFFu)+(o.c?L" · 이웃 더함":L" · 이웃 뺌");c.now=base_name(w,o.a>>16);return true;
    case K::AreaLink:c.what=area_label(w,o.a&0xFFFFu)+L" · 길";c.now=area_label(w,o.a>>16);return true;
    case K::TreasureSet: {
        uint8_t *t=sedit::treasure_at(w,o.a),*was=has?origin::part(origin::treasures,o.a):nullptr;if(!t)return false;
        c.what=treasure_label(w,o.a)+L" · "+treasure_value_name(o.b);if(o.b==sedit::TreasureFieldTemplate)return true;
        const uint32_t v=sedit::read_treasure_field(t,o.b),v0=was?sedit::read_treasure_field(was,o.b):0u;
        if(o.b==sedit::TreasureFieldGive)words(was?std::wstring(v0?L"가능":L"불가"):std::wstring(),v?L"가능":L"불가");
        if(o.b==2 || o.b==4)words(was?std::to_wstring(v0):std::wstring(),std::to_wstring(v));
        c.back=was && sedit::read_treasure_field(was,sedit::TreasureFieldKind);return !was || v!=v0;
    }
    case K::TreasureOwner: {
        uint8_t *t=sedit::treasure_at(w,o.a),*was=has?origin::part(origin::treasures,o.a):nullptr;if(!t)return false;
        c.b=0;c.what=treasure_label(w,o.a)+L" · 주인";words(was?treasure_where(w,was):std::wstring(),treasure_where(w,t));
        c.back=was && (sedit::field<uint8_t>(was,sedit::off::TreasureState)==1 || sedit::field<uint8_t>(was,sedit::off::TreasureState)==2);return c.was!=c.now;
    }
    case K::TreasureName:c.b=0;c.what=treasure_label(w,o.a)+L" · 이름";return name_line(w,o,c,sedit::treasure_name(w,o.a));
    case K::TreasureTrait:c.b=0;c.what=treasure_label(w,o.a)+L" · 개성";c.now=o.c?slot_name(w,sedit::FieldTrait,o.c):std::wstring(L"없음");return true;
    case K::TraitDef: {
        uint8_t *t=sedit::trait_at(w,o.a),*was=has?origin::part(origin::traits,o.a):nullptr;if(!t)return false;
        c.what=slot_name(w,sedit::FieldTrait,o.a)+L" · 개성 효과 "+std::to_wstring(o.b+1);
        if(o.b==sedit::TraitFieldColor) {c.what=slot_name(w,sedit::FieldTrait,o.a)+L" · 개성 색";const int32_t v=sedit::read_trait_field(t,o.b);words(L"",color_word(static_cast<unsigned>(v)));return true;}   // te1223: the game colours the new ones after our copy was taken
        if(o.b==sedit::TraitFieldFlags)c.what=slot_name(w,sedit::FieldTrait,o.a)+L" · 개성 발동 방식";
        if(!was)return true;
        const int32_t v=sedit::read_trait_field(t,o.b),v0=sedit::read_trait_field(was,o.b);words(std::to_wstring(v0),std::to_wstring(v));c.back=true;return v!=v0;
    }
    case K::TraitName:c.b=0;c.what=slot_name(w,sedit::FieldTrait,o.a)+L" · 개성 이름";return name_line(w,o,c,sedit::trait_name(w,o.a));
    case K::NumberMap:case K::NumberTag:case K::UnitShip:case K::ForceReborn:case K::TacticHeld:return false;   // te1223
    case K::FaceBreath:if(o.b)return false;c.what=L"새 얼굴 "+std::to_wstring(o.a)+L" · 숨쉬기";c.now=o.c?L"켬":L"없음";return true;   // breath1229: its points say nothing by themselves
    case K::Tidy:c.a=c.b=0;c.what=L"태수 빈칸·한쪽만 적힌 외교 같은 어긋난 값";c.now=L"바로잡음";return true;   // map1224-67
    case K::PersonNew:c.b=0;c.what=person_name(w,o.a)+L" · 새 무장";return true;
    case K::Text: {
        static const wchar_t *const kinds[sedit::TextKinds]={L"",L"개성 설명",L"전법 이름",L"전법 설명",L"열전",L"성",L"이름",L"자",L"국호",L"정책 이름",L"정책 설명",L"주 이름",L"지역이점 이름",L"국호 설명",L"명승지 이름",L"배 이름",L"짧은 이름",L"배 설명",L"수군육성 설명"};if(o.b>=sedit::TextKinds)return false;
        c.what=(sedit::ship_text(o.b)?ship_name(w,o.a):o.b==sedit::TextNavyDesc?force_name(w,o.a):o.b==sedit::TextTraitDesc?slot_name(w,sedit::FieldTrait,o.a):o.b==sedit::TextTacticName || o.b==sedit::TextTacticDesc?slot_name(w,sedit::FieldTactic,o.a):o.b==sedit::TextKingdomName || o.b==sedit::TextKingdomDesc?L"국호 #"+std::to_wstring(o.a):o.b==sedit::TextPolicyName || o.b==sedit::TextPolicyDesc?sedit::policy_title(w,o.a):o.b==sedit::TextScenicName?sedit::scenic_name(w,o.a):o.b==sedit::TextStateName || o.b==sedit::TextGeoName?sedit::state_name(w,o.b==sedit::TextGeoName?sedit::state_with(w,o.a):o.a):person_name(w,o.a))+L" · "+(o.b==sedit::TextShipName && !sedit::ship_number(o.a)?L"진형 이름":o.b==sedit::TextShipDesc && !sedit::ship_number(o.a)?L"진형 설명":kinds[o.b]);
        if(std::wstring first;first_name(w,o,first))return name_line(w,o,c,shown_text(o.b,o.a));   // edui1228-13
        std::wstring s=sedit::text_of(o.c);if(s.size()>16) {s.resize(16);s+=L"…";}c.now=s.empty()?std::wstring(L"원래대로"):s;return true;
    }
    case K::TacticDef:c.b=0;c.what=slot_name(w,sedit::FieldTactic,o.a)+L" · 전법";return true;
    case K::FormationDef:c.b=0;c.what=ship_name(w,o.a)+(sedit::ship_number(o.a)?L" · 배 능력":L" · 진형 능력");return form_here(w,o.a);
    case K::FormBase:if(o.b==sedit::FormBaseMark) {c.what=ship_name(w,o.a)+L" · 그림";c.now=o.c?mark_words(w,o.c):std::wstring();return o.c && form_here(w,o.a);}if(o.b) {c.what=ship_name(w,o.a)+L" · 부대 모양";c.now=o.c?std::wstring(sedit::troop_row(o.c).name):std::wstring();return o.c && form_here(w,o.a);}c.b=0;c.what=ship_name(w,o.a)+L" · 새 진형";c.now=o.c?ship_name(w,o.c)+L" 그림":std::wstring();return o.c!=0;
    case K::FormFacing:if(!form_here(w,o.a))return false;c.b=0;c.what=ship_name(w,o.a)+L" · 앞·옆·뒤";c.now=face_line(o.a);return true;   // facing1228: one line for the formation
    case K::FormMatch:if(!form_here(w,o.a) || !form_here(w,sedit::match_to(o.b)))return false;c.b=sedit::match_to(o.b);c.what=ship_name(w,o.a)+L" → "+ship_name(w,sedit::match_to(o.b))+L" · 상성";c.now=match_line(o.a,sedit::match_to(o.b));if(c.now.empty())c.now=L"원작대로";return true;   // traits1227-2: one line for the pair
    case K::ForceForm:c.what=force_name(w,o.a)+L" · 「"+ship_name(w,o.b)+L"」 대신";c.now=place_words(w,o.a,o.b);return true;
    case K::TraitForm:c.what=slot_name(w,sedit::FieldTrait,o.a)+L" · 「"+ship_name(w,o.b)+L"」 대신";c.now=o.c?ship_name(w,o.c):std::wstring(L"정하지 않음");return true;
    case K::ShipDef:if(!form_here(w,o.a))return false;c.what=ship_name(w,o.a)+(o.b==sedit::ShipFieldRapid?L" · 격류":L" · 사거리");c.now=o.b==sedit::ShipFieldRapid?std::wstring(o.c?L"통과":L"막힘"):std::to_wstring(o.c+1)+L"칸";return true;   // ships1226
    case K::ForceShip:c.what=force_name(w,o.a)+L" · 수군육성 "+stage_level(o.b)+L"의 배";c.now=stage_words(w,o.a,o.b);return true;
    case K::TraitShip:c.b=0;c.what=slot_name(w,sedit::FieldTrait,o.a)+L" · 이끄는 배";c.now=o.c?ship_name(w,o.c):std::wstring(L"정하지 않음");return true;
    case K::TraitShow:c.b=0;c.what=slot_name(w,sedit::FieldTrait,o.a)+L" · 출진 화면";c.now=sortie_word(o.c);return true;   // edui1227 8-4
    case K::GeoDef: {const geo::Original *g=geo::original(w,o.a);c.b=0;c.what=sedit::state_name(w,sedit::state_with(w,o.a))+L" · 지역이점";words(g?wide_at(g->name,sedit::GeoNameChars):std::wstring(),sedit::geo_name(w,o.a));return true;}
    case K::PerkDef:c.a=c.b=0;c.what=L"교역 특전";return true;
    case K::PaletteDef:c.b=0;c.what=L"세력 색 #"+std::to_wstring(o.a);return true;
    case K::CapDef:c.a=c.b=0;c.what=L"규모별 상한";return true;
    case K::TribeDef:c.what=L"이민족 "+force_name(w,o.a);if(o.b==sedit::TribeSettled) {c.what+=L" · 옮긴 자리";return true;}
        c.what+=L" · 규칙 "+std::to_wstring(o.b);c.now=std::to_wstring(o.c);return true;   // map1224-16
    case K::RiverRule:c.what=base_name(w,o.a)+L" · 조타";c.now=o.b==sedit::RiverHelped?std::wstring(L"이웃 성이 도움"):o.b==sedit::RiverClosed?std::wstring(L"이 성의 강에는 가지 않음"):L"조타 배를 내보내는 "+std::to_wstring(o.c)+L"번째 성";return true;   // audit1226-24
    case K::YearShown:c.a=c.b=0;c.what=L"연도 표시 더하기";c.now=std::to_wstring(o.c);return true;
    case K::ScenicSet: {   // map1224-85
        uint8_t *s=sedit::scenic_at(w,o.a),*was=has?origin::part(origin::scenic,o.a):nullptr;if(!s)return false;
        const auto word=[&](uint32_t v)->std::wstring {return o.b==sedit::ScenicFieldCell?scenic_land(w,v):o.b==sedit::ScenicFieldLook?std::wstring(sedit::scenic_look_name(v)):std::wstring(sedit::scenic_picture_name(v));};
        const uint32_t v=sedit::read_scenic(s,o.b),v0=was?sedit::read_scenic(was,o.b):0u;
        c.what=L"명승지 "+sedit::scenic_name(w,o.a)+(o.b==sedit::ScenicFieldCell?L" · 자리":o.b==sedit::ScenicFieldLook?L" · 모습":L" · 설명 그림");words(was?word(v0):std::wstring(),word(v));c.back=was!=nullptr;return !was || v!=v0;
    }
    case K::ScenicFound: {
        uint8_t *was=has?origin::part(origin::scenic,o.a):nullptr;const bool v=sedit::scenic_found(w,o.a),v0=was && (sedit::field<uint8_t>(was,sedit::ScenicState)&1u);c.b=0;
        c.what=L"명승지 "+sedit::scenic_name(w,o.a)+L" · 처음 상태";words(was?std::wstring(v0?L"이미 발견됨":L"숨어 있음"):std::wstring(),v?L"이미 발견됨":L"숨어 있음");c.back=was!=nullptr;return !was || v!=v0;
    }
    case K::BookPlace: {
        uint8_t *was=has?origin::part(origin::books,o.a):nullptr;const unsigned v=sedit::book_area(w,o.a,o.b),v0=was?sedit::field<uint16_t>(was,sedit::BookArea+o.b*2):0u;
        const auto word=[&](unsigned a) {return a?area_label(w,a):std::wstring(L"없음");};
        c.what=L"전법서 "+book_name(w,o.a)+L" · 숨긴 곳 "+std::to_wstring(o.b+1);words(was?word(v0):std::wstring(),word(v));c.back=was!=nullptr;return !was || v!=v0;
    }
    case K::PostTrait:case K::PostSet:c.b=0;c.what=table_name(w,sedit::PostTable,o.a,sedit::MaxPost)+(o.kind==K::PostTrait?L" · 관직 개성":L" · 관직 수치");return true;
    default:c.b=0;c.what=std::wstring(map_change_name(o.kind))+(sedit::area_at(w,o.a)?L" · "+area_label(w,o.a):std::wstring());return true;
    }
}
static uint64_t change_key(const Change &c) {return Hasher().add(u64(static_cast<unsigned>(c.kind))).add(u64(c.a)).add(u64(c.b)).h;}
static std::vector<Change> change_list;static uint64_t change_list_key;
static const std::vector<Change> &changes(const sedit::World &w) {
    const uint64_t key=Hasher().add(u64(edit::current.ops.size())).add(u64(edit::undo.size())).add(u64(edit::dirty)).add(u64(rev)).add(u64(reinterpret_cast<uintptr_t>(w.root))).h;
    if(key==change_list_key)return change_list;
    change_list_key=key;change_list.clear();std::map<uint64_t,size_t> at;std::set<unsigned> ground;
    for(const sedit::Op &o:edit::current.ops) {
        Change c{};if(!change_of(w,o,c))continue;
        if(o.kind==sedit::OpKind::Terrain || sedit::ground_cell_op(o.kind))ground.insert(o.a);
        const uint64_t k=change_key(c);const auto it=at.find(k);
        if(it==at.end()) {at[k]=change_list.size();change_list.push_back(std::move(c));}
        else if(o.kind==sedit::OpKind::HexArea)++change_list[it->second].count;
        else change_list[it->second]=std::move(c);
    }
    for(Change &c:change_list) {
        if(c.kind==sedit::OpKind::Terrain) {c.count=std::max(1u,static_cast<unsigned>(ground.size()));c.now=ground.empty()?std::wstring(L"바닥 무늬"):std::to_wstring(c.count)+L"칸";}
        else if(c.kind==sedit::OpKind::HexArea)c.now=std::to_wstring(c.count)+L"칸";
    }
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
    case K::PersonFieldSet:if(uint8_t *p=origin::part(origin::people,c.a))if(const sedit::PersonField *f=sedit::person_field(c.b))out.push_back(Op{K::PersonFieldSet,c.a,c.b,sedit::stored_person_field(p,*f)});return;
    case K::PersonRelation:if(uint8_t *p=origin::part(origin::people,c.a))out.push_back(Op{K::PersonRelation,c.a,c.b,sedit::field<uint16_t>(p,sedit::relation_offset(c.b))});return;
    case K::BaseOwner:out.push_back(Op{K::BaseOwner,c.a,origin::owner[c.a],0});return;
    case K::BaseFieldSet:out.push_back(Op{K::BaseFieldSet,c.a,c.b,c.b==sedit::BaseFieldGateCap && sedit::city_number(c.a)?0u:static_cast<uint32_t>(origin::base_value(c.a,c.b))});return;
    case K::AreaFieldSet:out.push_back(Op{K::AreaFieldSet,c.a,c.b,static_cast<uint32_t>(origin::area_value(c.a,c.b))});return;
    case K::ForceSet:if(uint8_t *f=origin::part(origin::force,c.a))out.push_back(Op{K::ForceSet,c.a,c.b,sedit::force_value_of(f,c.b)});return;
    case K::CityProvince: {const auto f=origin::state.find(c.a);if(f!=origin::state.end() && f->second)out.push_back(Op{K::CityProvince,c.a,0,f->second});return;}
    case K::AreaBase:if(uint8_t *a=origin::part(origin::areas,c.a))out.push_back(Op{K::AreaBase,c.a,sedit::field<uint8_t>(a,sedit::off::AreaHomeBase),0});return;
    case K::TreasureSet:if(uint8_t *t=origin::part(origin::treasures,c.a))out.push_back(Op{K::TreasureSet,c.a,c.b,sedit::read_treasure_field(t,c.b)});return;
    case K::TreasureOwner:if(uint8_t *t=origin::part(origin::treasures,c.a)) {
        if(sedit::field<uint8_t>(t,sedit::off::TreasureState)==1)out.push_back(sedit::treasure_give_op(c.a,sedit::field<uint16_t>(t,sedit::off::TreasureOwner)));
        else if(const unsigned loc=sedit::field<uint16_t>(t,sedit::off::TreasureLocation))out.push_back(sedit::treasure_hide_op(c.a,loc));
    }return;
    case K::TraitDef:if(uint8_t *t=origin::part(origin::traits,c.a)) {const int32_t v=sedit::read_trait_field(t,c.b);uint32_t u=0;memcpy(&u,&v,4);out.push_back(Op{K::TraitDef,c.a,c.b,u});}return;
    case K::ScenicSet:if(uint8_t *s=origin::part(origin::scenic,c.a))out.push_back(Op{K::ScenicSet,c.a,c.b,sedit::read_scenic(s,c.b)});return;   // map1224-85
    case K::ScenicFound:if(uint8_t *s=origin::part(origin::scenic,c.a))out.push_back(Op{K::ScenicFound,c.a,0,sedit::field<uint8_t>(s,sedit::ScenicState)&1u});return;
    case K::BookPlace:if(uint8_t *b=origin::part(origin::books,c.a))out.push_back(Op{K::BookPlace,c.a,c.b,sedit::field<uint16_t>(b,sedit::BookArea+c.b*2)});return;
    case K::TraitName:case K::TreasureName: {std::wstring s;if(first_name(w,Op{c.kind,c.a,0,0},s))for(const Op &o:c.kind==K::TraitName?sedit::trait_name_ops(c.a,s):sedit::treasure_name_ops(c.a,s))out.push_back(o);return;}   // edui1228-13
    case K::Text: {   // a ship, a 주, a 명승지 and a 지역이점 without a name of the player's show their own
        std::wstring s;if(!first_name(w,Op{K::Text,c.a,c.b,0},s))return;
        if(sedit::ship_text(c.b) || c.b==sedit::TextStateName || c.b==sedit::TextScenicName || c.b==sedit::TextGeoName)s.clear();
        out.push_back(Op{K::Text,c.a,c.b,sedit::intern_text(s)});return;
    }
    case K::Terrain:for(const Op &o:edit::current.ops)if(o.kind==K::Terrain && o.a<origin::ground.size())out.push_back(Op{K::Terrain,o.a,origin::ground[o.a],0});return;
    default:return;
    }
}
static unsigned places_back(const sedit::World &w,const std::vector<Change> &list) {   // edui1228-13: a bundle takes no name of a place; the area and the base on it, one step for all
    std::vector<sedit::Op> ops;std::vector<Piece> pieces;std::vector<unsigned> areas;
    const auto put=[&](uint32_t target,const std::wstring &name) {
        for(const sedit::Op &o:sedit::place_name_ops(target,name,sedit::place_name(w,target).size()))ops.push_back(o);
        pieces.push_back(Piece{sedit::place_owner(w,target)+sedit::place_name_at(target),sedit::place_name_bytes(target)});
    };
    for(const Change &c:list)if(std::wstring s;c.kind==sedit::OpKind::PlaceName && c.back && first_name(w,sedit::Op{c.kind,c.a,0,0},s)) {
        const std::wstring own=sedit::wide_units(origin::part(origin::areas,c.a)+sedit::off::AreaName,sedit::AreaNameMax);put(c.a,own.empty()?s:own);
        if(const unsigned b=area_place_base(w,c.a))put(sedit::PlaceBase|b,s);
        areas.push_back(c.a);
    }
    if(!live_keyed(ops,pieces))return 0;
    for(const unsigned a:areas)models::labels(w,a);
    return static_cast<unsigned>(areas.size());
}
static void change_back(const std::vector<Change> &list) {
    const sedit::World w=game_world();std::vector<sedit::Op> ops;unsigned none=0;
    bool ground=false,places=false;for(const Change &c:list) {if(c.kind==sedit::OpKind::PlaceName && c.back) {places=true;continue;}const size_t n=ops.size();back_ops(w,c,ops);if(c.kind==sedit::OpKind::Terrain && c.back)ground=true;else if(ops.size()==n)++none;}
    if(ops.empty() && !ground && !places) {session::say(L"이 편집은 여기서 원본으로 돌릴 수 없습니다. 「되돌리기」나 그 화면의 단추를 쓰세요.");return;}
    unsigned refused=0;unsigned done=ops.empty() && !ground?0u:live_bundle(ops,refused,nullptr,ground);change_list_key=0;
    if(places) {const bool more=done!=0;if(const unsigned n=places_back(w,list)) {done+=n;if(more) {edit::undo.back().joined=true;--edit::dirty;}}else ++refused;}
    if(std::any_of(ops.begin(),ops.end(),[](const sedit::Op &o) {return o.kind==sedit::OpKind::Text && sedit::officer_name_text(o.b);}))++people_epoch;
    // edui1227-35: 200, then the original's 60 left a 성장 여유 of 40. An ability that is as it was has no line, and its 여유 is the original's (one 되돌리기 brings the list and the bytes back)
    if(done)for(const Change &c:list)if(c.kind==sedit::OpKind::PersonFieldSet && c.b<sedit::FieldLoyalty) {
        uint8_t *was=origin::part(origin::people,c.a),*p=sedit::person_num(w,c.a);const sedit::PersonField *f=sedit::person_field(c.b);if(!was || !p || !f || sedit::stored_person_field(was,*f)!=sedit::read_person_field(p,*f))continue;
        p[0xF2+c.b]=was[0xF2+c.b];auto &now=edit::current.ops;now.erase(std::remove_if(now.begin(),now.end(),[&](const sedit::Op &o) {return o.kind==c.kind && o.a==c.a && o.b==c.b;}),now.end());
    }
    // the same of a wall that went down with its 최대 내구, where nothing else of the list touches the wall
    if(done)for(const Change &c:list)if(c.kind==sedit::OpKind::BaseFieldSet && c.b==sedit::BaseFieldGateCap) {
        auto &now=edit::current.ops;uint8_t *b=sedit::building_at(w,c.a);const long long wall=origin::base_value(c.a,sedit::BaseFieldDurability);
        const auto line=[&](const sedit::Op &o) {return o.kind==c.kind && o.a==c.a && o.b==c.b;};
        if(!b || wall<0 || origin::base_value(c.a,c.b)!=static_cast<long long>(sedit::read_base_field(w,c.a,c.b)) || std::any_of(now.begin(),now.end(),[&](const sedit::Op &o) {
            return o.kind==sedit::OpKind::NewForce || (!line(o) && o.a==c.a && ((o.kind==c.kind && (o.b==sedit::BaseFieldDurability || o.b==sedit::BaseFieldSize)) || sedit::places_op(o.kind,true)));}))continue;
        sedit::field<uint16_t>(b,sedit::off::BuildingDurability)=static_cast<uint16_t>(wall);now.erase(std::remove_if(now.begin(),now.end(),line),now.end());
    }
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
static void go_policy(unsigned id,unsigned effect) {set_tab(TabPolicy);m.policy_list=true;m.policy=id;m.policy_fx=effect;}
static void go_force_ships(const sedit::World &w,unsigned f) {set_tab(TabForce);if(sedit::force_alive(w,f)) {m.force_a=static_cast<int>(f);m.force_open=true;force_to(FmShips);}}
static void change_go(const sedit::World &w,const Change &c) {
    using K=sedit::OpKind;
    switch(c.kind) {
    case K::PersonMove:case K::PersonFieldSet:case K::PersonRelation:case K::NewForce:go_person(w,c.a);return;
    case K::PersonNew:go_person(w,c.a);return;   // te1223
    case K::Text:
        if(sedit::ship_text(c.b)) {set_tab(TabFormation);m.formation=c.a;}else if(c.b==sedit::TextNavyDesc) {go_force_ships(w,c.a);}   // ships1226
        else if(c.b==sedit::TextTraitDesc) {set_tab(TabTrait);m.trait=c.a;}else if(c.b==sedit::TextTacticName || c.b==sedit::TextTacticDesc) {set_tab(TabTactic);m.tactic=c.a;}
        else if(c.b==sedit::TextKingdomName || c.b==sedit::TextKingdomDesc) {set_tab(TabForce);m.force_mode=FmKingdoms;m.kingdom=c.a;}
        else if(c.b==sedit::TextPolicyName || c.b==sedit::TextPolicyDesc)go_policy(c.a,0);
        else if(c.b==sedit::TextScenicName)go_search(SkScenic,c.a);
        else if(c.b==sedit::TextStateName || c.b==sedit::TextGeoName) {set_tab(TabGeo);m.geo=c.b==sedit::TextGeoName?c.a:sedit::state_geo(w,c.a);}
        else {go_person(w,c.a);m.page=5;m.id_page=c.b==sedit::TextBio?1:0;}
        return;
    case K::GovernorSet:go_base(w,c.a);return;
    case K::BaseOwner:case K::BaseFieldSet:case K::RiverRule:go_base(w,c.a);return;
    case K::ForceSet:case K::ForceDiplo:case K::RulerMove:case K::ForceDisband:case K::ForceExtinct:case K::ForceAbsorb:case K::CorpsNew:case K::RulerSet:case K::FlagLetter:case K::CouncilRule:
        set_tab(TabForce);if(sedit::force_alive(w,c.a)) {m.force_a=static_cast<int>(c.a);m.force_open=true;reveal[LForce2]=static_cast<int>(c.a);}return;
    case K::PrincipleDef:set_tab(TabPolicy);m.policy_list=false;m.policy=m.policy_fx=0;m.way=c.a;return;
    case K::PolicyDef:case K::PolicyTrait:go_policy(c.a,0);return;
    case K::PolicyLevel:go_policy(0,c.a);return;
    case K::AreaLink:go_area(w,c.a&0xFFFFu);return;
    case K::BaseLink:go_area(w,base_area_of(w,c.a&0xFFFFu));m.near_page=m.near_edit=true;return;
    case K::TreasureSet:case K::TreasureOwner:case K::TreasureName:case K::TreasureTrait:set_tab(TabTreasure);m.treasure=c.a;return;
    case K::TraitDef:case K::TraitName:case K::TraitShip:case K::TraitForm:case K::TraitShow:set_tab(TabTrait);m.trait=c.a;return;
    case K::TacticDef:set_tab(TabTactic);m.tactic=c.a;return;
    case K::FormationDef:case K::ShipDef:case K::FormBase:set_tab(TabFormation);m.formation=c.a;return;
    case K::FormFacing:set_tab(TabFormation);m.formation=c.a;m.match_open=m.match_face=true;return;
    case K::FormMatch:set_tab(TabFormation);m.formation=c.a;m.match_open=true;m.match_takes=m.match_face=false;m.match_with=sedit::match_to(c.b);reveal[LShipPick]=reveal[LFormMatch]=static_cast<int>(m.match_with);return;
    case K::ForceShip:go_force_ships(w,c.a);return;
    case K::ForceForm:go_force_ships(w,c.a);if(m.force_mode==FmShips)force_to(FmForms);return;
    case K::GeoDef:set_tab(TabGeo);m.geo=c.a;return;
    case K::ScenicSet:case K::ScenicFound:go_search(SkScenic,c.a);return;   // map1224-85
    case K::BookPlace:go_search(SkBook,c.a);return;
    case K::CityProvince:set_tab(TabGeo);m.geo=sedit::state_geo(w,sedit::state_of(w,c.a));return;
    case K::PerkDef:set_tab(TabTrade);return;
    case K::PaletteDef:set_tab(TabForce);return;
    case K::TribeDef:set_tab(TabForce);m.force_mode=5;m.force_a=static_cast<int>(c.a);return;
    case K::CapDef: {const int back=m.back_tab;set_tab(TabBase);m.base_mode=2;m.back_tab=back;return;}
    case K::PostTrait:case K::PostSet:set_tab(TabPost);m.post_fx_post=c.a;return;
    case K::Terrain:for(const sedit::Op &o:edit::current.ops)if(o.kind==K::Terrain || sedit::ground_cell_op(o.kind)) {set_tab(TabTerrain);look_at(o.a);return;}return;
    case K::Tidy:return;
    default:go_area(w,c.a);return;
    }
}
// ---- the kinds, as buttons with their counts (프리셋: what to take; 고친 곳: what to show)
static void kind_counts(const sedit::World &w,unsigned out[sedit::PresetKinds]) {
    for(unsigned k=0;k<sedit::PresetKinds;++k)out[k]=0;
    for(const Change &c:changes(w))out[change_kind(c.kind,c.a,c.b)]+=c.count;
}
static double kind_buttons(double y,const unsigned *n,unsigned on,bool all,bool scene=true) {   // the height used; scene: the bundle of one scenario can be used here
    const auto put=[&](double x,double at,const std::wstring &t,unsigned arg,bool sel,bool can=true) {button(x,at,212,32,t,HKindPick,arg,can,sel,SPlain,gfx::FSmall);};
    const auto name=[&](unsigned k) {return std::wstring(preset_kind_names[k])+L" "+std::to_wstring(n[k]);};
    if(all) {
        put(24,y,L"모두",sedit::PresetKinds,on==0);
        for(unsigned k=0;k<sedit::PresetKinds;++k)put(24+((k+1)%2)*220.0,y+((k+1)/2)*36.0,name(k),k,on==k+1);
        return 108;
    }
    // te1222 (user 「다른 시나리오에도 적용할 수 있는 프리셋 없는 프리셋을 구분」)
    label(24,y,432,L"다른 시나리오에도 쓸 수 있는 것");
    for(unsigned k=0;k<3;++k)put(24+(k%2)*220.0,y+24+(k/2)*36.0,name(k),k,(on>>k&1u)!=0);
    label(24,y+98,432,L"같은 원작 시나리오에만 쓸 수 있는 것 (주인·병력·충성·외교)");
    {const Why why(L"이 프리셋을 만든 시나리오가 지금 시나리오와 다릅니다. 같은 원작 시나리오에서만 쓸 수 있습니다.");put(24,y+122,name(sedit::PresetScene),sedit::PresetScene,scene && (on>>sedit::PresetScene&1u)!=0,scene);}
    return 158;
}
static std::vector<uint64_t> change_drawn;   // the key of every row as it was drawn: a press finds its change by it, not by its place in a list that may have changed since (baseid-125)
static void body_changes(const sedit::World &w) {
    using namespace gfx;
    unsigned n[sedit::PresetKinds];kind_counts(w,n);double y=68;y+=kind_buttons(y,n,m.c_kind,true)+4;
    const std::vector<Change> &all=changes(w);std::vector<Row> rows;const Change *chosen=nullptr;
    change_drawn.clear();for(const Change &c:all)change_drawn.push_back(change_key(c));
    for(size_t i=0;i<all.size();++i) {
        const Change &c=all[i];if(m.c_kind && change_kind(c.kind,c.a,c.b)+1!=m.c_kind)continue;
        Row r;r.text=c.what;r.right=c.was.empty()?c.now:c.was+L" → "+c.now;r.value=static_cast<int>(i);r.order=static_cast<unsigned>(i);r.selected=change_key(c)==m.c_sel;rows.push_back(r);
        if(r.selected)chosen=&c;
    }
    search_box(LChanges,24,y,432);y+=34;filter_rows(LChanges,rows);
    list_box(LChanges,24,y,432,384,rows,all.empty()?L"아직 고친 것이 없습니다.":L"맞는 것이 없습니다.");y+=392;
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
struct PresetFile {std::wstring file,name,from;unsigned n[sedit::PresetKinds]={};int base=0;};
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
        PresetFile f;f.file=fd.cFileName;f.name=s.name;f.from=s.intro;f.base=s.base;count_kinds(s.edits.ops,f.n);
        preset_files.push_back(std::move(f));
    } while(FindNextFileW(h,&fd));
    FindClose(h);
    std::sort(preset_files.begin(),preset_files.end(),[](const PresetFile &a,const PresetFile &b){return a.name<b.name;});
}
static const PresetFile *preset_chosen() {for(const PresetFile &f:preset_files)if(f.file==m.p_file)return &f;return nullptr;}
static const std::vector<BaseName> &originals() {   // the scenarios of the game, read once
    if(base_names.empty())for(unsigned id=1;id<sedit::FirstNumber;++id) {
        std::string bytes;if(!read_original(static_cast<int>(id),bytes))continue;
        const std::wstring n=sedit::header_name(bytes);if(!n.empty())base_names.push_back(BaseName{id,sedit::header_year(bytes),n});
    }
    return base_names;
}
// The edits of the kinds that are on, without the ones that are back at the original value.
static std::vector<sedit::Op> preset_taken(const sedit::World &w,unsigned kinds) {
    std::vector<sedit::Op> ops=edit::current.ops,out;sedit::compact_gates(ops);
    for(const sedit::Op &o:sedit::preset_ops(ops,kinds)) {Change c{};if(o.kind==sedit::OpKind::PlaceName || o.kind==sedit::OpKind::FormBase || change_of(w,o,c) || (o.kind==sedit::OpKind::HexArea && sedit::hex_at(w,o.a) && !sedit::field<uint16_t>(sedit::hex_at(w,o.a),sedit::off::HexArea)))out.push_back(o);}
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
    bool body=false;{std::string own;sedit::Scenario from;body=!session::file.empty() && read_file(share_folder()+L"\\"+session::file,own) && library::parsed(own,from) && !from.body.empty();}
    // map1223-78: the picture around the map goes with the ground it was drawn for
    std::string text;sedit::Scenario here;
    if((m.p_kinds&(1u<<sedit::PresetGround)) && !session::file.empty() && read_file(share_folder()+L"\\"+session::file,text) && library::parsed(text,here)) {s.around=here.around;s.picture=here.picture;}
    people::complete(s,&edit::current.ops);unsigned pictures=0;   // map1224-47: a preset brings its officers and pictures too
    const std::wstring dir=preset_folder(),file=free_file(dir,s.name);
    if(write_file(dir+L"\\"+file,sedit::serialize_scenario(s)))share::write_art(dir+L"\\"+file,s,pictures);
    else {session::say(L"프리셋을 저장하지 못했습니다: "+file);return;}
    editor_log("scenario_editor_preset_saved",static_cast<unsigned>(s.edits.ops.size()),m.p_kinds);
    list_presets();m.p_file.clear();m.p_name.clear();session::say(L"프리셋 「"+s.name+L"」을 저장했습니다. 다른 시나리오를 편집할 때 이 목록에 보입니다."+(body?L" 옛 공유본에서 가져온 원래 배치는 담기지 않고, 편집기에서 고친 것만 담깁니다.":L""));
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
    case sedit::DropPlace:return L"이 시나리오에는 세울 자리가 없음";case sedit::DropNewForce:return L"새 세력은 새 시나리오로만 옮김";case sedit::DropAfterForce:return L"새 세력을 먼저 세운 시나리오라서 못 넣음";case sedit::DropLastCity:return L"하나뿐인 성이 없어져 세력이 해산됨";
    case sedit::DropMap:return L"지도 일부만 있는 시나리오";case sedit::DropScene:return L"다른 원작 시나리오의 것";
    case sedit::DropNoOne:return L"이 시나리오에 없는 무장";case sedit::DropLeads:return L"이 지도의 군주·도독이라 그대로 둠";case sedit::DropCaptive:return L"이 지도에서 포로라 그대로 둠";case sedit::DropFull:return L"빈 번호가 없어 새로 만들지 못함";default:return refusal_word(w,d.op);
    }
}
static void report_rows(const sedit::World &w,std::vector<Row> &rows,bool out) {
    const size_t n=out?report.out.size():report.in.size();std::map<std::wstring,size_t> at;std::vector<unsigned> count;std::set<unsigned> ground;
    for(size_t i=0;i<n;++i) {
        const sedit::Op &o=out?report.out[i].op:report.in[i];Change c{};change_of(w,o,c);const bool land=o.kind==sedit::OpKind::Terrain || sedit::ground_draw_op(o.kind),many=land || o.kind==sedit::OpKind::HexArea;
        if(land && ((o.kind!=sedit::OpKind::Terrain && !sedit::ground_cell_op(o.kind)) || !ground.insert(o.a).second) && !ground.empty())continue;   // te1222: a cell once
        std::wstring what=many?std::wstring(land?L"지형 칸":L"영역 칸"):c.what.empty()?std::wstring(map_change_name(o.kind)):c.what,right=out?drop_word(w,report.out[i]):many?std::wstring(L"적용"):c.now;
        const std::wstring key=what+L"\n"+right;const auto f=at.find(key);if(f!=at.end()) {++count[f->second];continue;}
        at.emplace(key,rows.size());count.push_back(1);Row r;r.text=what;r.right=right;r.value=r.order=static_cast<int>(rows.size());r.dim=out;rows.push_back(r);
    }
    for(size_t i=0;i<rows.size();++i)if(count[i]>1)rows[i].text+=L" "+std::to_wstring(count[i])+L"건";
}
static void preset_here() {
    sedit::Scenario s;std::vector<sedit::Op> whole;if(!preset_read(s,&whole))return;
    const sedit::World w=game_world();unsigned refused=0;std::vector<sedit::Op> not_done,ops;std::vector<sedit::Drop> drops;
    const bool same=s.base==session::base;
    report=Report{};report.name=s.name;
    for(const sedit::Op &o:s.edits.ops)if(o.kind==sedit::OpKind::NewForce)drops.push_back(sedit::Drop{o,sedit::DropNewForce});else if(!same && sedit::preset_kind(o)==sedit::PresetScene)drops.push_back(sedit::Drop{o,sedit::DropScene});else ops.push_back(o);
    std::vector<unsigned> back;for(const sedit::Op &o:sedit::ground_resets(ops,edit::current.ops,origin::ground))back.push_back(o.a);
    // te1222-31: the places as an edit makes them, in the order of a new game (preset_places.h)
    const bool places=!back.empty() || std::any_of(ops.begin(),ops.end(),[](const sedit::Op &o){return sedit::places_op(o.kind,true) || o.kind==sedit::OpKind::Terrain;});
    {   // map1224-47: new officers, traits, tactics, policies and 국호 of the preset find a place beside the ones that are here
        unsigned lost=0;sedit::Without none;const sedit::Numbers moved=sedit::merge_numbers(w,edit::current.ops,ops,[&](uint32_t k) {return sedit::kingdom_at(w,k) && !kingdom_named(w,k);},lost,&none);
        sedit::leave_out(ops,none,[&](const sedit::Op &o) {drops.push_back(sedit::Drop{o,sedit::DropFull});});sedit::leave_out(whole,none,[](const sedit::Op &) {});
        sedit::renumber(ops,moved);sedit::renumber(whole,moved);share::seat(ops);share::seat(whole);
        if(!moved.empty() || lost)editor_log("scenario_editor_preset_moved",static_cast<unsigned>(moved.person.size()|(moved.trait.size()<<16)),lost);
    }
    const size_t asked=ops.size();std::vector<sedit::Op> rest,plant;
    if(places) {whole=sedit::without_done_places(w,edit::current.ops,sedit::settle_numbers(w,edit::current.ops,whole));ops=sedit::without_done_places(w,edit::current.ops,sedit::settle_numbers(w,edit::current.ops,ops));}
    const bool known=places && ops.size()<asked;
    const std::vector<sedit::Drop> before=std::move(drops);ops=sedit::fit_ops(w,ops,s.rulers,drops,&whole);drops.insert(drops.begin(),before.begin(),before.end());   // review1228: it begins its own list, and what was left out above was never told
    for(const sedit::Op &o:ops)(places && sedit::planted(o)?plant:rest).push_back(o);
    preset_places::stood=false;if(!plant.empty() || !back.empty())report.in=preset_places::apply(plant,back,drops);
    const bool stands=preset_places::stood;unsigned done=static_cast<unsigned>(report.in.size());
    if(!rest.empty())done+=live_bundle(rest,refused,&not_done);
    if(stands)preset_places::join_next();
    change_list_key=0;report.in.insert(report.in.end(),rest.begin(),rest.end());report.out=std::move(drops);
    for(const sedit::Op &o:not_done) {
        report.out.push_back(sedit::Drop{o,sedit::DropRefused});
        for(size_t i=0;i<report.in.size();++i) {const sedit::Op &q=report.in[i];if(q.kind==o.kind && q.a==o.a && q.b==o.b && q.c==o.c) {report.in.erase(report.in.begin()+static_cast<std::ptrdiff_t>(i));break;}}
    }
    m.p_report=true;m.p_report_out=!report.out.empty();scroll[LReport]=0;
    std::wstring t=done?L"「"+s.name+L"」에서 "+std::to_wstring(done)+L"건을 적용했습니다. 「되돌리기」 한 번으로 모두 취소합니다.":known && report.out.empty()?L"「"+s.name+L"」의 편집은 이미 모두 적용되어 있습니다.":L"「"+s.name+L"」에서 적용한 것이 없습니다.";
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
    if(s.base!=static_cast<int>(base))s.edits.ops=sedit::preset_ops(s.edits.ops,sedit::PresetAnywhere);   // te1222: what one scenario alone has stays with it
    if(!(m.p_kinds&(1u<<sedit::PresetGround))) {s.around.clear();s.picture.clear();}   // map1223-78: without the ground it shows another land
    if(s.edits.ops.empty()) {session::say(L"고른 종류에 이 시나리오로 옮길 편집이 없습니다. 시나리오 특징은 같은 원작 시나리오에만 넣을 수 있습니다.");return;}
    if(!read_original(static_cast<int>(base),bytes)) {session::say(L"원래 시나리오 파일을 읽지 못했습니다.");return;}
    library::scan();const std::wstring dir=share_folder(),preset=s.name;
    s.name=sedit::auto_name(sedit::header_name(bytes),library::names());s.intro=sedit::header_intro(bytes);
    s.base=static_cast<int>(base);s.base_check=sedit::file_check(bytes);s.year=s.month=0;s.fact=-1;s.roster.clear();s.edits.base=s.base;s.edits.name=s.name;
    const std::wstring file=free_file(dir,s.name);
    if(!write_file(dir+L"\\"+file,sedit::serialize_scenario(s))) {session::say(L"저장하지 못했습니다: "+file);return;}
    {unsigned pictures=0;share::write_art(dir+L"\\"+file,s,pictures);}
    library::scan();const unsigned number=library::number_of(file);m.p_other=false;
    editor_log("scenario_editor_preset_scenario",base|(number<<16),static_cast<unsigned>(s.edits.ops.size()));
    session::say(number?L"「"+preset+L"」을 넣은 새 시나리오 「"+s.name+L"」을 만들었습니다. 새로시작의 시나리오 목록에 보입니다.":L"「"+s.name+L"」 파일은 만들었지만 목록 번호(105~149)가 모두 찼습니다.");
}
#include "scenario_editor_seat_page.inl"   // map1224-39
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
        para(24,676,432,90,m.p_report_out?L"뺀 것은 이 시나리오에서 아무것도 바꾸지 않았습니다. 성·관문·영역은 서로 이어져 있습니다. 그래서 한 곳을 세울 수 없으면 그곳에 딸린 편집을 함께 뺍니다.":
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
    y+=56;const bool scene=!f || f->base==session::base;y+=kind_buttons(y,n,m.p_kinds,false,scene)+6;
    if(f) {
        const unsigned gone=(!scene && (m.p_kinds>>sedit::PresetScene&1u)?n[sedit::PresetScene]:0u),live=sum-std::min(sum,gone);
        {const Why why(L"고른 종류에 이 시나리오로 옮길 것이 없습니다.");button(24,y,432,38,L"이 시나리오에 적용 ("+std::to_wstring(live)+L"건)",HAct,ActPresetHere,live!=0,false,SPrimary);}
        {const Why why(L"고른 종류에 옮길 것이 없습니다.");button(24,y+44,270,36,L"다른 시나리오로 만들기",HAct,ActPresetOther,sum!=0,false,SPlain,FSmall);}
        button(302,y+44,154,36,now<m.p_armed?L"정말 지우기":L"프리셋 지우기",HAct,ActPresetDelete,true,false,SDanger,FSmall);
    } else {
        text_box(24,y,432,36,TfPreset,0,m.p_name,L"프리셋 이름");
        {const Why why(L"고른 종류에 저장할 편집이 없습니다.");button(24,y+44,432,36,L"프리셋으로 저장 ("+std::to_wstring(sum)+L"건)",HAct,ActPresetSave,sum!=0,false,SPrimary);}
    }
    y+=90;fill(24,y,432,1,tone::GoldDim);y+=8;
    if(!f && new_ui) {const Why why(L"게임의 무장 함수에 연결하지 못해 새 무장을 만들 수 없습니다.");button(24,y,432,34,L"다른 시나리오의 무장만 골라 데려오기",HAct,ActGuests,people::officers_on);y+=42;}   // edui1227-34
    text(24,y,432,26,L"저장한 프리셋 "+std::to_wstring(preset_files.size())+L"개",FHead,tone::Title);y+=30;
    std::vector<Row> rows;
    for(size_t i=0;i<preset_files.size();++i) {
        const PresetFile &p=preset_files[i];unsigned all=0;for(unsigned k:p.n)all+=k;
        Row r;r.text=p.name;r.key=p.name+L" "+p.from;r.right=(p.from.empty()?std::wstring():p.from+L" · ")+std::to_wstring(all)+L"건";r.value=static_cast<int>(i);r.order=static_cast<unsigned>(i);r.selected=p.file==m.p_file;rows.push_back(r);
    }
    search_box(LPresets,24,y,432);y+=34;filter_rows(LPresets,rows);
    list_box(LPresets,24,y,432,770-y,rows,L"아직 저장한 프리셋이 없습니다. 위에서 종류를 고르고 저장하면 여기에 보입니다.");
}
// ---- 찾기 (edui1227: the box and its answers are in scenario_editor_recent.inl)
static void find_things(const sedit::World &w,std::vector<Row> &rows);static bool find_thing_go(const sedit::World &w,int value);
static void find_rows(const sedit::World &w,std::vector<Row> &rows) {
    constexpr int BaseMark=1<<16,AreaMark=2<<16;
    const auto add=[&](const std::wstring &name,const std::wstring &right,int value,unsigned number,uint32_t band) {if(name.empty())return;Row r;r.text=name;r.right=right;r.value=value;r.number=number;r.order=static_cast<unsigned>(value);r.band=band;rows.push_back(r);};
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(sedit::base_at(w,b) && base_area_of(w,b))add(base_name(w,b),(sedit::city_number(b)?L"성 · ":L"관문 · ")+force_or_none(w,sedit::base_force(w,b)),BaseMark|static_cast<int>(b),0,tone::KindCity);
    for(unsigned a=1;a<=sedit::MaxArea;++a)if(sedit::area_at(w,a) && !area_place_base(w,a)) {
        const unsigned k=sedit::area_kind_now(w,a);
        add(area_label(w,a),k==sedit::TerrainPort?L"항구":k==sedit::TerrainTown?L"마을":L"지역",AreaMark|static_cast<int>(a),0,town_kind(k)?tone::KindCity:tone::KindLand);
    }
    for(unsigned n=1;n<=sedit::MaxPersonNumber;++n)if(uint8_t *p=sedit::person_num(w,n))if(sedit::field<uint8_t>(p,sedit::off::PersonStatus))add(person_name_of(p),person_at(w,p,sedit::person_force_of(w,p)),static_cast<int>(n),n,tone::KindPerson);
    find_things(w,rows);filter_rows(LFind,rows);
}
static void find_go(unsigned index) {
    if(index>=row_values[LFind].size())return;
    const sedit::World w=game_world();const unsigned v=static_cast<unsigned>(row_values[LFind][index]),id=v&0xFFFFu;
    m.home=m.hits=false;
    if(find_thing_go(w,static_cast<int>(v)))return;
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
        if(lid==LFind) {   // an officer can be dragged onto the map as well
            if(static_cast<unsigned>(v)>>16) {find_go(i);return true;}
            m.drag_on=true;m.drag_shift=e.shift;m.drag_person=static_cast<unsigned>(v);m.drag_sel.clear();m.drag_from=(1u<<16)+i;return true;
        }
        if(lid==LChanges) {if(v<change_drawn.size())m.c_sel=change_drawn[v];return true;}
        if(lid==LPresets) {if(v<preset_files.size()) {m.p_file=m.p_file==preset_files[v].file?std::wstring():preset_files[v].file;m.p_armed=0;}return true;}
        if(lid==LPresetBase) {preset_other(static_cast<unsigned>(v));return true;}
        return false;
    }
    if(e.id!=HAct)return false;
    switch(e.arg) {
    case ActFind:find_open();return true;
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
