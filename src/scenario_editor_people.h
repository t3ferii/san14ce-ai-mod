#pragma once
// Scenario editor, te1223: new officers, officer names and the numbers of new officers and new traits. Included by scenario_editor_model.h
// only, after the officer ops. No game calls (seal_person is the DLL's).
namespace sedit {
// The original keeps 150 officers for the ones a player makes: numbers 3001..3150, always in the slots 1401..1550 of the officer table
// (number table world +0x158 points at them whether they are used or not). A scenario leaves them blank (all zero). At a new game the
// original empties them and puts the player's own ones in (206760: 2063B0, then 20BBC0 one by one); the DLL keeps ours out of that.
constexpr unsigned FirstNewPerson=3001,NewPersonSlot=1401,LastOldPerson=3150;   // the last one this game has room for: person_room.last_new
inline unsigned last_new_person() {return person_room.last_new;}
inline unsigned new_person_place(unsigned n) {return n<=LastOldPerson?NewPersonSlot+n-FirstNewPerson:MaxPerson+n-LastOldPerson;}
constexpr unsigned FirstNewTrait=256,LastNewTrait=LastTrait;   // 256..355 the free places of the original, 356.. ours (traits1227)
inline bool new_person_number(uint32_t n) {return n>=FirstNewPerson && n<=person_room.last_new;}
inline bool new_trait_number(uint32_t n) {return n>=FirstNewTrait && n<=LastNewTrait;}
inline uint8_t *new_person_slot(const World &w,unsigned n) {   // the object, in use or not
    uint8_t **at=new_person_number(n)?person_place(w,new_person_place(n)):nullptr;return at?*at:nullptr;
}
inline void (*seal_person)(uint8_t *)=nullptr;   // 22AE40 + 22ADD0: the two coded bytes +0x1EC / +0x1ED
// What 229060 sets, without the string +0x198 and the list +0x1D0 (they own memory; a blank slot has them empty).
inline void clear_extra_cells(unsigned n) {
    if(ExtraCell *c=extra_cells(n))std::fill(c,c+trait_room.cells,ExtraCell{0,0});
    if(ExtraCell *c=tactic_cells(n))std::fill(c,c+tactic_room.cells,ExtraCell{0,0});   // traits1227-9
}
inline void blank_person(uint8_t *p) {
    clear_extra_cells(field<uint16_t>(p,off::PersonNumber));   // traits1227
    memset(p+0x10,0,0x198-0x10);memset(p+0x1B8,0,0x1D0-0x1B8);
    field<uint8_t>(p,0xF1)=100;field<uint32_t>(p,0x14E)=0xFFFF;field<uint32_t>(p,0x1EC)=0x6478;
}
inline unsigned world_year(const World &w) {uint8_t *d=w.root?field<uint8_t *>(w.root,off::WorldData):nullptr;return d?field<uint16_t>(d,off::WorldNowYear):0u;}
// Who has not appeared yet is 미등장 (7) and appears in January of his year as the scenario's own officers do; otherwise he is 재야 in his town.
inline void settle_new_person(const World &w,uint8_t *p) {
    uint8_t &st=field<uint8_t>(p,off::PersonStatus);if(st!=StFree && st!=StHidden && st!=StUnfound)return;
    const unsigned now=world_year(w);st=now && field<uint16_t>(p,off::PersonAppear)>now?StHidden:StFree;
}
// The game writes 「%s%s」 (성, 명) for a name (230990), and its formatter stops at an empty %s (D4E90: B1970 gives 0 for no letters = failure):
// an empty 성 shows no name at all, an empty 명 is fine (자무카 is all 성). No officer of the game has an empty 성, so ours never has one either.
// ---- names. +0x34 (19 units) is the whole name shown in most places: 성 + 명 + 자 in every scenario record.
struct NamePart {unsigned at,units;};
inline NamePart name_part(unsigned kind) {return kind==TextSurname?NamePart{0x12,7}:kind==TextGiven?NamePart{0x20,7}:kind==TextStyle?NamePart{0x2E,3}:NamePart{0,0};}
constexpr unsigned PersonWholeName=0x34,PersonWholeUnits=19;
inline std::wstring wide_units(const uint8_t *o,unsigned units) {
    std::wstring s;for(unsigned i=0;i<units;++i) {uint16_t c;memcpy(&c,o+i*2,2);if(!c)break;s+=static_cast<wchar_t>(c);}return s;
}
inline void put_units(uint8_t *o,unsigned units,const std::wstring &s) {   // always ends in 0
    for(unsigned i=0;i<units;++i) {const uint16_t c=i+1<units && i<s.size()?static_cast<uint16_t>(s[i]):uint16_t(0);memcpy(o+i*2,&c,2);}
}
inline std::wstring person_text(uint8_t *p,unsigned kind) {const NamePart n=name_part(kind);return p && n.units?wide_units(p+n.at,n.units):std::wstring();}
inline void write_whole_name(uint8_t *p) {put_units(p+PersonWholeName,PersonWholeUnits,person_text(p,TextSurname)+person_text(p,TextGiven)+person_text(p,TextStyle));}
inline bool apply_person_text(const World &w,const Op &o) {
    const NamePart n=name_part(o.b);uint8_t *p=person_num(w,o.a);if(!op_valid(o) || !p || !n.units)return false;
    put_units(p+n.at,n.units,text_of(o.c));write_whole_name(p);return true;
}
// ---- making one: a = the number, c = the town he appears in. Usual values only; what the player chooses are ops of their own.
inline bool apply_person_new(const World &w,const Op &o) {
    if(!op_valid(o) || !base_at(w,o.c))return false;
    uint8_t *p=new_person_slot(w,o.a);if(!p || person_number(p))return false;
    const unsigned now=std::max<unsigned>(world_year(w),YearMin);
    blank_person(p);clear_extra_cells(o.a);
    field<uint16_t>(p,off::PersonNumber)=static_cast<uint16_t>(o.a);
    put_units(p+0x12,7,L"신");put_units(p+0x20,7,L"무장");write_whole_name(p);
    field<uint16_t>(p,off::PersonAppear)=static_cast<uint16_t>(now);
    field<uint16_t>(p,off::PersonBirth)=static_cast<uint16_t>(std::max(now,YearMin+20)-20);
    field<uint16_t>(p,off::PersonDeath)=static_cast<uint16_t>(std::min(now+40,350u));
    field<uint8_t>(p,0xB8)=1;field<uint16_t>(p,off::PersonClan)=static_cast<uint16_t>(o.a);   // a clan of his own
    field<uint8_t>(p,0xBE)=75;
    for(unsigned k=0;k<5;++k) {field<uint8_t>(p,0xEC+k)=50;field<uint8_t>(p,0xF2+k)=50;field<uint16_t>(p,0xF8+k*2)=100;}
    field<uint32_t>(p,0x12C)=0x7E;   // 어린 .. 장사: five land formations at most (formation_mask_fit)
    field<uint32_t>(p,0x12C)=formation_mask_fit(w,0x7E);
    field<uint8_t>(p,0x14C)=1;field<uint8_t>(p,0x14E)=1;field<uint8_t>(p,0x14F)=0;field<uint8_t>(p,0x150)=1;field<uint16_t>(p,0x182)=1;
    field<uint8_t>(p,off::PersonPost)=static_cast<uint8_t>(FreePost);
    field<uint16_t>(p,off::PersonHome)=static_cast<uint16_t>(o.c);field<uint16_t>(p,off::PersonLocation)=static_cast<uint16_t>(o.c);
    field<uint8_t>(p,off::PersonStatus)=StFree;settle_new_person(w,p);
    if(w.by_number)const_cast<uint8_t **>(w.by_number)[o.a]=p;
    else *reinterpret_cast<uint8_t **>(w.root+off::PersonNumbers+o.a*8)=p;   // an edit session: what 331FE0 fills at a load
    if(seal_person)seal_person(p);
    return true;
}
// A save from local704 holds the officers of that build with an empty 성: the name moves to the 성. Only the ones this scenario made.
inline unsigned fit_new_names(const World &w,const std::vector<Op> &ops) {
    unsigned n=0;
    for(const Op &o:ops)if(o.kind==OpKind::PersonNew)if(uint8_t *p=person_num(w,o.a)) {
        const std::wstring given=person_text(p,TextGiven);if(given.empty() || !person_text(p,TextSurname).empty())continue;
        put_units(p+0x12,7,given);put_units(p+0x20,7,L"");write_whole_name(p);++n;
    }
    return n;
}
// ---- numbers. Every officer or trait number an op names, one place for all kinds: f(NumberKind, value) may change it. officer_numbers of the
// fixture fails for an op kind that is not named here.
// map1224-47: also what a preset or a shared scenario can bring into places that hold something else here: an added face (7000..7999, the pictures of the
// game's own 「무장 CG 추가 툴」), a tactic, a policy or a 국호 in a place the original left empty.
enum NumberKind:unsigned {NumberTrait=1,NumberPerson=2,NumberFace=3,NumberTactic=4,NumberPolicy=5,NumberKingdom=6,NumberForm=7,NumberKinds=8};   // NumberForm (review1228): a formation of the player's, 21..120
constexpr unsigned FirstOwnFace=7000,LastOwnFace=7999;
inline bool own_face_number(uint32_t n) {return n>=FirstOwnFace && n<=LastOwnFace;}
inline bool picture_op(const Op &o) {   // its c is a picture of the player's: a face, the cut-in and the writing of a tactic, a formation's (edui1228-6). Every place that carries such a number asks here
    return own_face_number(o.c) && ((o.kind==OpKind::PersonFieldSet && o.b==FieldFace) || (o.kind==OpKind::TacticDef && (o.b==TacticFieldCutFace || o.b==TacticFieldLetter)) || (o.kind==OpKind::FormBase && o.b==FormBaseMark));
}
inline bool spare_tactic(unsigned id);
template<class F> inline bool each_number(Op &o,F f) {   // false = a kind nobody has classified
    const auto who=[&](uint32_t &v) {if(person_number_ok(v))f(NumberPerson,v);};
    const auto trait=[&](uint32_t &v) {if(v>=1 && v<=LastTrait)f(NumberTrait,v);};
    const auto tactic=[&](uint32_t &v) {if(made_tactic(v))f(NumberTactic,v);};
    const auto policy=[&](uint32_t &v) {if(new_policy_place(v))f(NumberPolicy,v);};   // review1228: one of the original with other values stays where it is, as a trait or a tactic of the original does
    const auto kingdom=[&](uint32_t &v) {if(v>=FirstOwnKingdom && v<=MaxKingdom)f(NumberKingdom,v);};
    const auto form=[&](uint32_t &v) {if(own_form(v))f(NumberForm,v);};
    switch(o.kind) {
    case OpKind::PersonMove:case OpKind::PersonFree:case OpKind::PersonKill:case OpKind::PersonCapture:case OpKind::PersonRevive:case OpKind::PersonHomeSet:
    case OpKind::NewForce:case OpKind::PersonNew:who(o.a);return true;
    case OpKind::PersonRelation:who(o.a);who(o.c);return true;
    case OpKind::PersonFieldSet:who(o.a);if(o.b>=FieldTrait && o.b<FieldTrait+TraitSlots)trait(o.c);else if(o.b==FieldClan && new_person_number(o.c))who(o.c);
        else if(picture_op(o))f(NumberFace,o.c);else if(o.b>=FieldTactic && o.b<FieldTactic+TacticSlots)tactic(o.c);else if(o.b==FieldPolicy)policy(o.c);
        return true;
    case OpKind::CorpsNew:case OpKind::GovernorSet:case OpKind::RulerSet:who(o.b);return true;
    case OpKind::ForceSet:if(force_person_field(o.b))who(o.c);else if(o.b==ForceFieldKingdom)kingdom(o.c);return true;
    case OpKind::FlagLetter: {uint32_t v=o.c>>16;if(v && v<FlagKingdom) {who(v);o.c=(o.c&0xFFFFu)|(v<<16);}else if(v>FlagKingdom) {v-=FlagKingdom;kingdom(v);o.c=(o.c&0xFFFFu)|((v+FlagKingdom)<<16);}return true;}
    case OpKind::PolicyTrait: {policy(o.a);uint32_t v=policy_trait_number(o.c);trait(v);o.c=policy_trait_word(v,policy_trait_level(o.c));return true;}
    case OpKind::CorpsLeader:case OpKind::TreasureOwner:who(o.c);return true;   // a hidden treasure's c is above every officer number
    case OpKind::TraitDef:case OpKind::TraitName:case OpKind::TraitShip:case OpKind::TraitShow:trait(o.a);return true;
    case OpKind::TraitForm:trait(o.a);form(o.c);return true;
    case OpKind::ForceForm:form(o.c);return true;
    case OpKind::FormBase:form(o.a);if(picture_op(o))f(NumberFace,o.c);return true;
    case OpKind::FormationDef:case OpKind::ShipDef:case OpKind::FormFacing:form(o.a);return true;
    case OpKind::FormMatch: {form(o.a);uint32_t v=match_to(o.b);form(v);o.b=match_b(v,match_kind(o.b));return true;}
    case OpKind::PostTrait:case OpKind::TreasureTrait:trait(o.c);return true;
    case OpKind::Text:if(o.b==TextTraitDesc)trait(o.a);else if(officer_text(o.b))who(o.a);else if(o.b==TextTacticName || o.b==TextTacticDesc)tactic(o.a);
        else if(o.b==TextKingdomName || o.b==TextKingdomDesc)kingdom(o.a);else if(o.b==TextPolicyName || o.b==TextPolicyDesc)policy(o.a);
        else if(o.b>=TextShipName && o.b<=TextShipDesc)form(o.a);
        return true;
    case OpKind::TacticDef:tactic(o.a);if(o.b==TacticFieldLook)tactic(o.c);else if(picture_op(o))f(NumberFace,o.c);return true;
    case OpKind::BaseFieldSet:if(o.b==BaseFieldTactic)tactic(o.c);return true;
    case OpKind::PolicyDef:policy(o.a);return true;
    case OpKind::NumberTag:if(o.a>=NumberTrait && o.a<NumberKinds)f(static_cast<NumberKind>(o.a),o.b);return true;
    case OpKind::FaceBreath:f(NumberFace,o.a);return true;
    case OpKind::NumberMap:   // both sides are numbers of their own
    case OpKind::Terrain:case OpKind::HexArea:case OpKind::AreaBase:case OpKind::ForceDisband:case OpKind::ForceAbsorb:case OpKind::CorpsMerge:case OpKind::BaseOwner:
    case OpKind::RulerMove:case OpKind::ForceExtinct:case OpKind::TreasureSet:case OpKind::TreasureName:
    case OpKind::GeoDef:case OpKind::PerkDef:case OpKind::AreaFieldSet:case OpKind::ForceDiplo:case OpKind::PaletteDef:case OpKind::PolicyLevel:case OpKind::PrincipleDef:case OpKind::CouncilRule:
    case OpKind::CapDef:case OpKind::CorpsBase:case OpKind::PostSet:case OpKind::AreaCreate:case OpKind::BaseCreate:case OpKind::BaseState:case OpKind::AreaMove:
    case OpKind::PlaceName:case OpKind::GateTurn:case OpKind::GateAngle:case OpKind::AreaKind:case OpKind::AreaLink:case OpKind::BaseLink:case OpKind::BaseVoid:case OpKind::BaseFound:
    case OpKind::BaseStand:case OpKind::AreaVoid:case OpKind::CityProvince:case OpKind::AreaNeutral:case OpKind::TerrainStyle:case OpKind::TerrainOption:
    case OpKind::TerrainLook:case OpKind::TerrainCopy:case OpKind::TerrainCell:case OpKind::TerrainCorner:case OpKind::TerrainFine:case OpKind::TerrainPaint:
    case OpKind::TerrainDab:case OpKind::GateFree:case OpKind::TribeDef:case OpKind::YearShown:case OpKind::Tidy:case OpKind::ScenicSet:case OpKind::ScenicFound:case OpKind::BookPlace:case OpKind::RiverRule:
    case OpKind::ForceShip:case OpKind::UnitShip:case OpKind::ForceReborn:return true;
    case OpKind::TacticHeld:if(o.a<ArmyHeld)who(o.a);tactic(o.c);return true;
    }
    return false;
}
// map1224-68: an op about an officer who is not in the world yet (waits), or one that ends, joins or takes from the force he leads: his seat would be given to nobody and he would come after.
inline bool op_waits(const World &w,const Op &op) {
    if(map_level(op.kind) || load_level(op) || early_op(op.kind))return false;
    const auto led=[&](unsigned f) {return f && f<=MaxForce && force_at(w,f) && waits(w,field<uint16_t>(force_at(w,f),off::ForceRuler));};
    switch(op.kind) {
    case OpKind::ForceAbsorb:if(led(op.b))return true;[[fallthrough]];
    case OpKind::ForceDisband:case OpKind::ForceExtinct:case OpKind::RulerMove:case OpKind::RulerSet:if(led(op.a))return true;break;
    case OpKind::BaseOwner:if(led(op.b))return true;[[fallthrough]];
    case OpKind::CorpsBase:if(led(base_force(w,op.a)))return true;break;
    case OpKind::CorpsMerge:if(led(corps_force(w,op.a)))return true;break;
    default:break;
    }
    Op o=op;bool yes=false;each_number(o,[&](NumberKind k,uint32_t &v) {yes=yes || (k==NumberPerson && waits(w,v));});return yes;
}
struct Numbers {std::map<uint32_t,uint32_t> trait,person,face,tactic,policy,kingdom,form;
    std::map<uint32_t,uint32_t> &of(unsigned k) {return k==NumberTrait?trait:k==NumberPerson?person:k==NumberFace?face:k==NumberTactic?tactic:k==NumberPolicy?policy:k==NumberForm?form:kingdom;}
    const std::map<uint32_t,uint32_t> &of(unsigned k) const {return const_cast<Numbers *>(this)->of(k);}
    bool empty() const {for(unsigned k=NumberTrait;k<NumberKinds;++k)if(!of(k).empty())return false;return true;}
    uint32_t to(unsigned k,uint32_t v) const {const auto i=of(k).find(v);return i==of(k).end()?v:i->second;}};
inline void renumber(std::vector<Op> &ops,const Numbers &n) {
    if(n.empty())return;
    for(Op &o:ops)each_number(o,[&](NumberKind k,uint32_t &v) {v=n.to(k,v);});
}
inline bool names_number(const Op &op,NumberKind kind,uint32_t number) {
    Op o=op;bool hit=false;each_number(o,[&](NumberKind k,uint32_t &v) {hit=hit || (k==kind && v==number);});return hit;
}
// The new traits and new officers a list of edits makes.
inline void made_numbers(const std::vector<Op> &ops,std::set<uint32_t> &traits,std::set<uint32_t> &people) {
    for(const Op &o:ops) {
        if((o.kind==OpKind::TraitDef || o.kind==OpKind::TraitName) && new_trait_number(o.a))traits.insert(o.a);
        else if(o.kind==OpKind::PersonNew)people.insert(o.a);
    }
}
inline Numbers kept_numbers(const std::vector<Op> &ops) {
    Numbers n;for(const Op &o:ops)if(o.kind==OpKind::NumberMap)n.of(o.a)[o.b]=o.c;return n;
}
inline void keep_numbers(EditSet &s,const Numbers &n) {
    for(unsigned k:{static_cast<unsigned>(NumberTrait),static_cast<unsigned>(NumberPerson),static_cast<unsigned>(NumberFace)})for(const auto &e:n.of(k))if(e.first!=e.second)s.put(Op{OpKind::NumberMap,k,e.first,e.second});
}
// ---- who a number is (map1224-47, user 2026-12-24 「동적 배치가 중요할거같아」, 「프리셋 기능도 꼬일 수 있으니까」). A number is only a place: two people make their
// own officer on 3150. NumberTag (a = the kind, b = the number in this list, c = the tag) says what stands on it. The tag is given once, when the list is
// first saved with the thing in it, and stays with it: an officer, trait, tactic, policy or 국호 gets a tag of its own, a picture the check of its bytes.
using Tags=std::map<uint32_t,uint32_t>;   // number -> tag
inline Tags tags_of(const std::vector<Op> &ops,unsigned kind) {Tags t;for(const Op &o:ops)if(o.kind==OpKind::NumberTag && o.a==kind)t[o.b]=o.c;return t;}
inline uint32_t tag_at(const Tags &t,uint32_t number) {const auto i=t.find(number);return i==t.end()?0u:i->second;}
inline uint32_t number_with(const Tags &t,uint32_t tag) {if(tag)for(const auto &e:t)if(e.second==tag)return e.first;return 0;}
// What a list makes itself, of one kind (a face = every added one it uses).
inline std::set<uint32_t> made_of(const std::vector<Op> &ops,unsigned kind) {
    std::set<uint32_t> out;
    for(const Op &o:ops)switch(kind) {
    case NumberTrait:if((o.kind==OpKind::TraitDef || o.kind==OpKind::TraitName) && new_trait_number(o.a))out.insert(o.a);break;
    case NumberPerson:if(o.kind==OpKind::PersonNew)out.insert(o.a);break;
    case NumberFace:if(picture_op(o))out.insert(o.c);else if(o.kind==OpKind::FaceBreath)out.insert(o.a);break;
    case NumberTactic:if(our_tactic_op(o) || (o.kind==OpKind::Text && o.b==TextTacticName && spare_tactic(o.a)))out.insert(o.a);break;
    case NumberPolicy:if(o.kind==OpKind::Text && o.b==TextPolicyName && new_policy_place(o.a))out.insert(o.a);break;
    case NumberKingdom:if(o.kind==OpKind::Text && o.b==TextKingdomName && o.a>=FirstOwnKingdom)out.insert(o.a);break;
    case NumberForm:if(o.kind==OpKind::FormBase && !o.b && own_form(o.a)) {if(o.c)out.insert(o.a);else out.erase(o.a);}break;
    default:break;
    }
    return out;
}
// edui1228-20: until local781 a formation that was taken away left its lines behind (a base of 0, its name, its values). Brought into another scenario they were edits
// of the one that has the number there, so they go when a list is read: whatever names a formation of the player's that the list does not make.
inline void forget_gone_forms(std::vector<Op> &ops) {
    const std::set<uint32_t> made=made_of(ops,NumberForm);
    ops.erase(std::remove_if(ops.begin(),ops.end(),[&](const Op &op) {Op o=op;bool gone=false;each_number(o,[&](NumberKind k,uint32_t &v) {gone=gone || (k==NumberForm && !made.count(v));});return gone;}),ops.end());
}
inline void number_range(unsigned kind,uint32_t &first,uint32_t &last) {
    switch(kind) {
    case NumberTrait:first=FirstNewTrait;last=MaxTrait;return;case NumberPerson:first=FirstNewPerson;last=person_room.last_new;return;
    case NumberFace:first=FirstOwnFace;last=LastOwnFace;return;case NumberTactic:first=1;last=MaxTactic;return;
    case NumberPolicy:first=1;last=MaxPolicy;return;case NumberForm:first=FirstOwnForm;last=LastForm;return;default:first=FirstOwnKingdom;last=MaxKingdom;return;
    }
}
// Gives every thing of the list its place here, one kind at a time:
//   1. a place this game gave it before (`known`) stays, unless somebody else holds it now;
//   2. home(kind, number) = the place where the very same thing stands here already (the maker opens his own scenario, a preset is applied twice);
//   3. its own number, when nobody else holds it (`taken`; `ours` = held by what these edits made in this game before);
//   4. the last free one. None free: `push` = it takes a held one all the same (never one of the list's own), else it keeps its number and is counted lost.
// Returns how many were lost, or with `push` how many places were taken from somebody. `without` = the lost ones.
template<class T,class U,class H> inline unsigned place_numbers_of(const std::vector<Op> &ops,Numbers &known,unsigned kind,T taken,U ours,H home,bool push,std::set<uint32_t> *without=nullptr) {
    const std::set<uint32_t> m=made_of(ops,kind);if(m.empty())return 0;
    std::map<uint32_t,uint32_t> &to=known.of(kind);std::set<uint32_t> used,settled;unsigned lost=0;uint32_t first=0,last=0;
    const auto range=[&](uint32_t v) {number_range(kind,first,last);if(kind==NumberTrait && extra_number(v)) {first=FirstExtraTrait;last=trait_room.last;}else if(kind==NumberTactic && our_tactic(v)) {first=FirstExtraTactic;last=tactic_room.last;}};   // traits1227: one of ours stays one of ours
    const auto roomless=[&](uint32_t v) {return (kind==NumberTrait && extra_number(v) && trait_room.last<FirstExtraTrait) || (kind==NumberTactic && our_tactic(v) && tactic_room.last<FirstExtraTactic);};   // no package: nothing of it is there, its number stays in the edits
    const auto held=[&](uint32_t at){return !ours(kind,at) && taken(kind,at);};
    const auto settle=[&](uint32_t v,uint32_t at) {used.insert(at);settled.insert(v);if(at!=v || to.count(v))to[v]=at;};
    for(uint32_t v:m)if(roomless(v))settle(v,to.count(v)?to[v]:v);
    for(uint32_t v:m)if(!settled.count(v)) {const auto k=to.find(v);if(k!=to.end() && !used.count(k->second) && !held(k->second))settle(v,k->second);}
    for(uint32_t v:m)if(!settled.count(v))if(const uint32_t h=home(kind,v))if(!used.count(h))settle(v,h);
    for(uint32_t v:m)if(!settled.count(v) && !to.count(v) && !used.count(v)) {range(v);if(v>=first && v<=last && !held(v))settle(v,v);}
    for(uint32_t v:m)if(!settled.count(v)) {
        range(v);
        uint32_t at=last;while(at>=first && (used.count(at) || m.count(at) || taken(kind,at)))--at;
        if(at<first) {at=last;while(at>=first && (used.count(at) || taken(kind,at)))--at;}
        if(at<first) {++lost;if(!push) {if(without)without->insert(v);continue;}at=used.count(v) || v>last?last:v;while(at>=first && used.count(at))--at;if(at<first)continue;}
        settle(v,at);
    }
    return lost;
}
template<class T,class U> inline unsigned find_places(const std::vector<Op> &ops,Numbers &known,T taken,U ours) {
    unsigned lost=0;for(unsigned kind:{static_cast<unsigned>(NumberTrait),static_cast<unsigned>(NumberPerson)})lost+=place_numbers_of(ops,known,kind,taken,ours,[](unsigned,uint32_t) {return 0u;},false);
    return lost;
}
inline bool trait_in_use(const World &w,uint32_t id) {
    uint8_t *t=trait_at(w,id);return t && (field<uint8_t>(t,off::TraitEffect) || field<uint8_t>(t,off::TraitEffect+4) || field<uint16_t>(t,off::TraitName));
}
inline bool new_person_in_use(const World &w,uint32_t n) {uint8_t *p=new_person_slot(w,n);return p && person_number(p)!=0;}
inline unsigned free_extra_trait() {for(unsigned id=FirstExtraTrait;id<=trait_room.last;++id)if(!extra_made(id) && !extra_in_use(id))return id;return 0;}
// The number of a trait to be made after `from` (0 = from nothing). After one of the original (or a copy of one) it is one of ours, which keeps what the game's code
// does for the number of the original; else a free place of the original first. The base goes with a number of ours.
inline unsigned free_new_trait(const World &w,unsigned from=0) {
    if(from && trait_base(from))if(const unsigned id=free_extra_trait())return id;
    for(unsigned id=MaxTrait;id>=FirstNewTrait;--id)if(trait_at(w,id) && !trait_in_use(w,id))return id;
    return free_extra_trait();
}
inline unsigned free_new_person(const World &w) {for(unsigned n=person_room.last_new;n>=FirstNewPerson;--n)if(new_person_slot(w,n) && !new_person_in_use(w,n))return n;return 0;}
// ---- traits1227: the cells of the officers (scenario_extra_traits.h)
// After a load: a save has the stored numbers alone, the edits say which slot held which of ours. It is given back where its base still stands (or stands in another
// slot, or the slot is empty as a number without a base leaves it). A slot the game has given another trait since keeps that one. Returns how many came back.
inline unsigned rebuild_extra_rows(const World &w,const std::vector<Op> &ops,unsigned limit,unsigned *lost=nullptr) {
    if(!trait_room.rows)return 0;
    constexpr uint32_t Unsaid=0xFFFFFFFFu;std::map<unsigned,TraitRow> said;unsigned back=0,gone=0;
    for(const Op &o:ops)if(o.kind==OpKind::PersonFieldSet && trait_field(o.b)) {
        const auto at=said.find(o.a);TraitRow &v=at==said.end()?said[o.a]:at->second;if(at==said.end())v.fill(Unsaid);
        v[o.b-FieldTrait]=o.c;   // the last word counts
    }
    for(auto &e:said) {
        TraitRow &v=e.second;if(std::none_of(v.begin(),v.end(),[](uint32_t t) {return extra_made(t);}))continue;
        uint8_t *p=person_num(w,e.first);if(!p)continue;
        const TraitRow raw=stored_trait_row(p);TraitRow to=raw;std::array<uint8_t,TraitSlots> used{};
        const auto place=[&](unsigned k,unsigned at) {to[at]=v[k];used[at]=1;v[k]=Unsaid;++back;};
        const auto stands=[&](uint32_t b) {return std::find(raw.begin(),raw.end(),b)!=raw.end();};
        for(unsigned k=0;k<TraitSlots;++k)if(raw[k] && raw[k]==v[k])used[k]=1;   // his own trait of the original
        for(unsigned k=0;k<TraitSlots;++k)if(extra_made(v[k]))if(const uint32_t b=stored_trait(v[k]);b && raw[k]==b && !used[k])place(k,k);
        for(unsigned k=0;k<TraitSlots;++k)if(extra_made(v[k]))if(const uint32_t b=stored_trait(v[k]);!raw[k] && !used[k] && (!b || stands(b)))place(k,k);
        for(unsigned k=0;k<TraitSlots;++k)if(extra_made(v[k])) {
            const uint32_t b=stored_trait(v[k]);unsigned at=TraitSlots;
            for(unsigned i=0;i<TraitSlots && at==TraitSlots;++i)if(!used[i] && b && raw[i]==b)at=i;
            for(unsigned i=0;i<TraitSlots && i<limit && at==TraitSlots;++i)if(!used[i] && !raw[i] && !b)at=i;
            if(at<TraitSlots)place(k,at);else ++gone;
        }
        if(to!=raw)put_trait_row(p,to);
    }
    if(lost)*lost=gone;
    return back;
}
// Written again the way they are stored now: a base was switched on or off, or is another one than when the save was made. Returns the officers changed.
inline unsigned refresh_extra_rows(const World &w) {
    if(!trait_room.rows)return 0;
    unsigned n=0;
    for(unsigned id=1;id<=MaxPersonNumber && id<trait_room.people;++id) {
        const ExtraCell *c=extra_cells(id);if(std::none_of(c,c+TraitSlots,[](const ExtraCell &x) {return x.extra!=0;}))continue;
        uint8_t *p=person_num(w,id);if(!p)continue;
        const TraitRow was=stored_trait_row(p);put_trait_row(p,trait_row(p));n+=was!=stored_trait_row(p);
    }
    return n;
}
// ---- traits1227-9: the tactics (scenario_extra_tactics.h). An officer's ten slots and a troop's three, in the table of the world.
template<class F> inline void each_tactic_holder(const World &w,F f) {   // f(who, the first of his slots, his cells, how many): who has a cell of ours at all
    if(!tactic_room.rows)return;
    const auto any=[](const ExtraCell *c,unsigned n) {for(unsigned k=0;k<n;++k)if(c[k].extra)return true;return false;};
    for(unsigned id=1;id<=MaxPersonNumber && id<tactic_room.people;++id)if(ExtraCell *c=tactic_cells(id);any(c,TacticSlots))if(uint8_t *p=person_num(w,id))f(id,p+PersonTactics,c,TacticSlots);
    for(unsigned id=1;id<=500 && id<tactic_room.armies && tactic_room.army_rows;++id) {
        ExtraCell *c=tactic_room.army_rows+static_cast<size_t>(id)*tactic_room.army_cells;if(!any(c,ArmyTacticSlots))continue;
        if(uint8_t *a=entry(w,off::ArmyTable,id))f(ArmyHeld+id,a+ArmyTactics,c,ArmyTacticSlots);
    }
}
// Written again the way they are stored now: a base was switched on or off or chosen anew, a tactic is made no more. Returns the slots changed.
inline unsigned refresh_extra_tactics(const World &w) {
    unsigned n=0;
    each_tactic_holder(w,[&](uint32_t,uint8_t *at,ExtraCell *c,unsigned slots) {
        for(unsigned k=0;k<slots;++k) {
            if(!c[k].extra)continue;
            if(c[k].base!=at[k] || !our_tactic_made(c[k].extra)) {c[k]=ExtraCell{0,0};continue;}   // the game has put another one there since; one that is gone leaves the tactic it was made after
            const unsigned raw=stored_tactic(c[k].extra);if(raw!=at[k]) {at[k]=static_cast<uint8_t>(raw);c[k].base=static_cast<uint16_t>(raw);++n;}
        }
    });
    return n;
}
// The lines of a save.
inline std::vector<Op> tactics_held(const World &w) {
    std::vector<Op> out;
    each_tactic_holder(w,[&](uint32_t who,uint8_t *at,ExtraCell *c,unsigned slots) {for(unsigned k=0;k<slots;++k)if(c[k].extra && c[k].base==at[k])out.push_back(Op{OpKind::TacticHeld,who,k|(static_cast<uint32_t>(at[k])<<8),c[k].extra});});
    return out;
}
inline uint8_t *held_slot(const World &w,const Op &o) {   // the byte a line speaks of
    uint8_t *x=o.a>ArmyHeld?entry(w,off::ArmyTable,o.a-ArmyHeld):person_num(w,o.a);return x?x+(o.a>ArmyHeld?ArmyTactics:PersonTactics)+(o.b&255u):nullptr;
}
// The same from the edits alone, where nothing kept the cells: a game that ran without the package.
inline std::vector<Op> tactics_said(const World &w,const std::vector<Op> &ops) {
    std::map<std::pair<uint32_t,uint32_t>,uint32_t> said;for(const Op &o:ops)if(o.kind==OpKind::PersonFieldSet && tactic_field(o.b))said[{o.a,o.b-FieldTactic}]=o.c;   // the last word counts
    std::vector<Op> out;
    for(const auto &e:said)if(our_tactic_made(e.second)) {const uint32_t base=stored_tactic(e.second);const Op o{OpKind::TacticHeld,e.first.first,e.first.second|(base<<8),e.second};if(const uint8_t *at=held_slot(w,o))if(*at==base)out.push_back(o);}
    return out;
}
// After a load: each line whose slot still says what it said is one of ours again. Returns how many; `lost` = the game has written another number there.
inline unsigned give_back_tactics(const World &w,const std::vector<Op> &held,unsigned *lost=nullptr) {
    unsigned n=0,gone=0;
    if(tactic_room.rows)for(const Op &o:held) {
        if(o.kind!=OpKind::TacticHeld || !op_valid(o))continue;
        uint8_t *at=held_slot(w,o);const unsigned k=o.b&255u;ExtraCell *c=o.a<ArmyHeld?tactic_cells(o.a):tactic_room.army_rows && o.a-ArmyHeld<tactic_room.armies?tactic_room.army_rows+static_cast<size_t>(o.a-ArmyHeld)*tactic_room.army_cells:nullptr;
        if(!at || !c || *at!=o.b>>8 || !our_tactic_made(o.c)) {++gone;continue;}
        c[k]=ExtraCell{static_cast<uint16_t>(*at),static_cast<uint16_t>(o.c)};++n;
    }
    if(lost)*lost=gone;
    return n;
}
inline std::vector<Op> take_held(std::vector<Op> &ops) {   // the lines out of a list: they are the save's, not edits
    std::vector<Op> held;for(const Op &o:ops)if(o.kind==OpKind::TacticHeld)held.push_back(o);
    if(!held.empty())ops.erase(std::remove_if(ops.begin(),ops.end(),[](const Op &o) {return o.kind==OpKind::TacticHeld;}),ops.end());
    return held;
}
inline unsigned free_extra_tactic() {for(unsigned id=FirstExtraTactic;id<=tactic_room.last;++id)if(!our_tactic_made(id) && !extra_tactic_in_use(id))return id;return 0;}
// ---- both together, for whoever hands on a list of edits
inline unsigned learn_extras(const std::vector<Op> &ops) {return learn_extra_traits(ops)+learn_extra_tactics(ops);}
inline unsigned admit_extras(const std::vector<Op> &ops) {return admit_extra_traits(ops)+admit_extra_tactics(ops);}
inline void hear_extras(const std::vector<Op> &ops) {hear_extra_traits(ops);hear_extra_tactics(ops);}
inline unsigned refresh_extras(const World &w) {return refresh_extra_rows(w)+refresh_extra_tactics(w);}
}
