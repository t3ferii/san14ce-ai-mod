#pragma once
// map1224-35·39 (user 2026-12-24 「이미 무장,세력이 편집된 영걸집결or일반 시나리오를 이 프리셋에 적용 시킬 수 있나요?」, 「그거 제안대로 만들어주고」): a force of another scenario takes a
// city here, with its officers. Who serves whom comes from one of two places: a scenario of ours says it itself (`roster` lines, written with every save
// from the world on the screen), an original or an imported one has it in the tables of its body. The ops are the ordinary ones of the editor.
// Included by scenario_editor_model.h; pure functions, the DLL runs the steps (scenario_editor_seat_page.inl).
namespace sedit {
struct SeatPerson {unsigned number=0,status=0,post=0,loyalty=0;};
struct SeatForce {unsigned ruler=0,color=0,rank=0,kingdom=0,city=0;std::wstring name;std::vector<SeatPerson> people;};   // people: the ruler too
using Roster=std::vector<SeatForce>;
inline std::string roster_line(const SeatForce &f) {
    std::string out;for(const unsigned v:{f.ruler,f.color,f.rank,f.kingdom,f.city})out+=std::to_string(v)+" ";
    for(size_t i=0;i<f.people.size();++i) {const SeatPerson &p=f.people[i];out+=(i?",":"")+std::to_string(p.number)+":"+std::to_string(p.status)+":"+std::to_string(p.post)+":"+std::to_string(p.loyalty);}
    return out+" "+escape_line(f.name);
}
inline bool read_roster_line(const std::string &line,SeatForce &out) {
    out=SeatForce{};const char *q=line.c_str();char *e=nullptr;unsigned head[5];
    for(unsigned &v:head) {if(*q<'0' || *q>'9')return false;v=static_cast<unsigned>(strtoul(q,&e,10));if(*e!=' ')return false;q=e+1;}
    out.ruler=head[0];out.color=head[1];out.rank=head[2];out.kingdom=head[3];out.city=head[4];
    std::set<unsigned> seen;bool led=false;
    for(;;) {
        unsigned v[4];for(unsigned i=0;i<4;++i) {if(*q<'0' || *q>'9')return false;v[i]=static_cast<unsigned>(strtoul(q,&e,10));q=e;if(i<3 && *q++!=':')return false;}
        if(!person_number_ok(v[0]) || !seen.insert(v[0]).second || v[1]<StRuler || v[1]>StPlain || v[2]>255 || v[3]>255)return false;
        led=led || (v[0]==out.ruler && v[1]==StRuler);out.people.push_back(SeatPerson{v[0],v[1],v[2],v[3]});
        if(*q==',') {++q;continue;}
        if(*q && *q!=' ')return false;
        break;
    }
    if(*q)out.name=unescape_line(q+1);
    return led && out.color<=255 && out.rank<=RankMax && out.kingdom<=MaxKingdom && out.city<=LastCity;
}
template<class Name> inline Roster roster_of(const World &w,Name name) {
    std::map<unsigned,SeatForce> all;
    for(unsigned f=1;f<=MaxForce;++f)if(force_alive(w,f) && !tribe_force_number(f))if(uint8_t *r=force_ruler(w,f)) {
        SeatForce &s=all[f];s.ruler=person_number(r);s.color=read_force_field(w,f,ForceFieldColor);s.rank=read_force_field(w,f,ForceFieldRank);s.kingdom=read_force_field(w,f,ForceFieldKingdom);
        s.city=field<uint16_t>(r,off::PersonHome);s.name=name(r);
    }
    each_person(w,[&](unsigned n,uint8_t *p) {
        const unsigned st=field<uint8_t>(p,off::PersonStatus);if(st<StRuler || st>StPlain)return;
        const auto f=all.find(person_force_of(w,p));if(f!=all.end())f->second.people.push_back(SeatPerson{n,st,field<uint8_t>(p,off::PersonPost),field<uint8_t>(p,off::PersonLoyalty)});
    });
    Roster out;for(auto &f:all)if(std::any_of(f.second.people.begin(),f.second.people.end(),[&](const SeatPerson &p){return p.number==f.second.ruler && p.status==StRuler;}))out.push_back(std::move(f.second));
    return out;
}
// ---- the body of a scenario file (San14Library/origlib/scenario.py): tables 1..4 from 0xE9A, one behind the other, then the officers (table 10) at a fixed place
namespace seat_body {
constexpr size_t Chain=0xE9A,PersonAt=0xAE14,PersonRow=316,PersonRows=1851;
constexpr unsigned Rows[4]={23,20,329,4};
inline uint32_t u16(const std::string &b,size_t at) {uint16_t v;memcpy(&v,b.data()+at,2);return v;}
inline uint32_t u8(const std::string &b,size_t at) {return static_cast<uint8_t>(b[at]);}
struct Place {size_t force=0,corps=0;unsigned forces=0,corpses=0;};
inline bool places(const std::string &b,Place &out) {
    if(b.size()<PersonAt+PersonRows*PersonRow || scenario_body::u32(b,PersonAt-8)!=10 || scenario_body::u32(b,PersonAt-4)!=PersonRows)return false;
    size_t at=Chain;
    for(unsigned t=1;t<=4;++t) {
        if(at+8>PersonAt || scenario_body::u32(b,at)!=t)return false;
        const uint32_t n=scenario_body::u32(b,at+4);at+=8;if(n>256 || at+static_cast<size_t>(n)*Rows[t-1]>PersonAt)return false;
        if(t==3) {out.force=at;out.forces=n;}else if(t==4) {out.corps=at;out.corpses=n;}
        at+=static_cast<size_t>(n)*Rows[t-1];
    }
    return true;
}
inline std::wstring words(const std::string &b,size_t at,unsigned most) {std::wstring s;for(unsigned i=0;i<most;++i) {const uint32_t c=u16(b,at+i*2);if(!c)break;s+=static_cast<wchar_t>(c);}return s;}
struct Field {unsigned id;size_t at;unsigned size;};   // size as person_field: 5 = s16 kept as value + 20
inline const std::vector<Field> &fields() {   // where the values of person_field lie in a row
    static const std::vector<Field> all=[] {
        std::vector<Field> f;
        for(unsigned i=0;i<5;++i) {f.push_back({FieldStat+i,0xA6u+i,1});f.push_back({66+i,0x108u+i*2,2});}
        for(unsigned i=0;i<TraitSlots;++i)f.push_back({FieldTrait+i,0xB0u+i*2,2});
        for(unsigned i=0;i<TacticSlots;++i)f.push_back({FieldTactic+i,0xC6u+i,1});
        for(unsigned i=0;i<3;++i)f.push_back({FieldYear+i,0xD9u+i*2,2});
        for(unsigned i=0;i<12;++i)f.push_back({50+i,0x114u+i*2,5});
        for(const Field &one:std::vector<Field>{{FieldAffinity,0xE7,1},{FieldFormation,0xC2,4},{FieldPrinciple,0x112,1},{FieldPolicy,0xD0,1},{FieldPolicyLevel,0x12C,1},{FieldFace,0x94,2},{63,0xD8,1},{FieldVoice,0xD1,1},{65,0xD2,1},{FieldClan,0xE0,2},{FieldCause,0xDF,1}})f.push_back(one);
        return f;
    }();
    return all;
}
inline uint32_t value(const std::string &b,size_t row,const Field &f) {
    const size_t at=row+f.at;
    return f.size==1?u8(b,at):f.size==4?scenario_body::u32(b,at):f.size==5?static_cast<uint32_t>(static_cast<int>(static_cast<int16_t>(u16(b,at)))+20):u16(b,at);
}
}
inline Roster roster_from_body(const std::string &b) {
    using namespace seat_body;Roster out;Place t;if(!places(b,t))return out;
    std::map<unsigned,SeatForce> all;
    for(unsigned f=1;f<t.forces && f<=MaxForce;++f)if(!tribe_force_number(f)) {
        const size_t at=t.force+f*329u;const unsigned ruler=u16(b,at);if(!person_number_ok(ruler))continue;
        SeatForce &s=all[f];s.ruler=ruler;s.rank=std::min<unsigned>(u8(b,at+0x36),RankMax);s.kingdom=u8(b,at+0x37)<=MaxKingdom?u8(b,at+0x37):0u;s.color=u8(b,at+0x38);
    }
    for(size_t k=0;k<PersonRows;++k) {
        const size_t at=PersonAt+k*PersonRow;const unsigned n=u16(b,at+0x96),st=u8(b,at+0xA1),corps=u8(b,at+0x9C);
        if(!person_number_ok(n) || st<StRuler || st>StPlain || corps>=t.corpses)continue;
        const auto f=all.find(u8(b,t.corps+corps*4u));if(f==all.end())continue;
        f->second.people.push_back(SeatPerson{n,st,u8(b,at+0xA2),u8(b,at+0xA3)});
        if(n==f->second.ruler) {f->second.name=words(b,at,7)+words(b,at+0x0E,7);f->second.city=u8(b,at+0x9D);}
    }
    for(auto &f:all)if(std::any_of(f.second.people.begin(),f.second.people.end(),[&](const SeatPerson &p){return p.number==f.second.ruler && p.status==StRuler;}))out.push_back(std::move(f.second));
    return out;
}
// ---- what the officers are in that scenario. A number is only a place: in an imported one the officer behind it may be another man, so what its maker changed
// of him in the body becomes ops too. mine / original = the two bodies, unpacked ("" = not needed). lost: values the editor does not take.
inline std::vector<Op> seat_data(const std::vector<Op> &ops,const std::string &mine,const std::string &original,const std::set<unsigned> &who,unsigned kingdom,unsigned &lost) {
    using namespace seat_body;std::vector<Op> people;std::set<uint32_t> traits,tactics,policies,faces;lost=0;
    const auto put=[&](const Op &o) {if(op_valid(o))people.push_back(o);else ++lost;};
    Place t;const bool bodies=mine.size()==original.size() && places(mine,t) && places(original,t);
    if(bodies)for(size_t k=0;k<PersonRows;++k) {
        const size_t at=PersonAt+k*PersonRow;const unsigned n=u16(mine,at+0x96);if(!n || !who.count(n))continue;
        for(const Field &f:fields())if(value(mine,at,f)!=value(original,at,f))put(Op{OpKind::PersonFieldSet,n,f.id,value(mine,at,f)});
        for(unsigned i=0;i<TraitSlots;++i)traits.insert(u16(mine,at+0xB0+i*2));
        for(unsigned i=0;i<TacticSlots;++i)tactics.insert(u8(mine,at+0xC6+i));
        policies.insert(u8(mine,at+0xD0));
        const struct {unsigned kind;size_t from;unsigned most;} names[3]={{TextSurname,0,7},{TextGiven,0x0E,7},{TextStyle,0x1C,3}};
        for(const auto &x:names) {const std::wstring s=words(mine,at+x.from,x.most);if(s!=words(original,at+x.from,x.most))put(Op{OpKind::Text,n,x.kind,intern_text(s)});}
        for(unsigned i=0;i<16;++i) {const uint32_t v=u16(mine,at+0xE8+i*2);if(v!=u16(original,at+0xE8+i*2))put(Op{OpKind::PersonRelation,n,i,v});}
    }
    const auto stranger=[&](uint32_t v){return new_person_number(v) && !who.count(v);};
    for(const Op &o:ops) {
        const unsigned n=officer_of(o);if(!n || !who.count(n) || preset_kind(o)!=PresetData)continue;
        if((o.kind==OpKind::PersonRelation && stranger(o.c)) || (o.kind==OpKind::PersonFieldSet && o.b==FieldClan && stranger(o.c)))continue;   // someone who does not come
        people.push_back(o);
    }
    for(const Op &o:people)if(o.kind==OpKind::PersonFieldSet) {
        if(o.b>=FieldTrait && o.b<FieldTrait+TraitSlots)traits.insert(o.c);else if(o.b>=FieldTactic && o.b<FieldTactic+TacticSlots)tactics.insert(o.c);
        else if(o.b==FieldPolicy)policies.insert(o.c);else if(o.b==FieldFace)faces.insert(o.c);
    }
    for(const Op &o:ops)if(o.kind==OpKind::PolicyTrait && policies.count(o.a))traits.insert(policy_trait_number(o.c));
    traits.erase(0);tactics.erase(0);policies.erase(0);
    for(const Op &o:ops)if(o.kind==OpKind::TacticDef && tactics.count(o.a) && (o.b==TacticFieldCutFace || o.b==TacticFieldLetter))faces.insert(o.c);   // map1224-62
    std::vector<Op> out;
    for(const Op &o:ops)switch(o.kind) {
    case OpKind::TraitDef:case OpKind::TraitName:case OpKind::TraitShow:if(traits.count(o.a))out.push_back(o);break;
    case OpKind::TacticDef:if(tactics.count(o.a))out.push_back(o);break;
    case OpKind::PolicyDef:case OpKind::PolicyTrait:if(policies.count(o.a))out.push_back(o);break;
    case OpKind::FaceBreath:if(faces.count(o.a))out.push_back(o);break;
    case OpKind::Text:
        if((o.b==TextTraitDesc && traits.count(o.a)) || ((o.b==TextTacticName || o.b==TextTacticDesc) && tactics.count(o.a)) || ((o.b==TextPolicyName || o.b==TextPolicyDesc) && policies.count(o.a)) ||
           ((o.b==TextKingdomName || o.b==TextKingdomDesc) && kingdom && o.a==kingdom))out.push_back(o);
        break;
    case OpKind::NumberTag:
        if((o.a==NumberPerson && who.count(o.b)) || (o.a==NumberTrait && traits.count(o.b)) || (o.a==NumberFace && faces.count(o.b)) || (o.a==NumberTactic && tactics.count(o.b)) || (o.a==NumberPolicy && policies.count(o.b)) || (o.a==NumberKingdom && kingdom && o.b==kingdom))out.push_back(o);
        break;
    default:break;
    }
    out.insert(out.end(),people.begin(),people.end());return out;
}
// ---- the steps
inline void year_fix_ops(uint8_t *p,unsigned n,unsigned start,std::vector<Op> &ops) {   // someone brought to life lives in the year the scenario begins
    if(!start || !p)return;
    if(field<uint16_t>(p,off::PersonDeath)<=start)ops.push_back(Op{OpKind::PersonFieldSet,n,FieldYear+2,std::min(start+30,YearMax)});
    if(field<uint16_t>(p,off::PersonAppear)>start)ops.push_back(Op{OpKind::PersonFieldSet,n,FieldYear,start});
}
enum ForceWhy:unsigned {ForceOk=0,ForceNoOne,ForceBusy,ForceBase};
// 「새 세력 만들기」: what comes before the independence call for officer n in base b (nothing = he holds it already).
inline unsigned new_force_prep(const World &w,unsigned n,unsigned b,unsigned start,std::vector<Op> &ops) {
    uint8_t *p=person_num(w,n);if(!p || !base_at(w,b))return ForceNoOne;
    const unsigned st=field<uint8_t>(p,off::PersonStatus);if(st==StRuler || st==StViceroy || st==StCaptive)return ForceBusy;
    if(new_force_allowed(w,n,b))return ForceOk;
    if(st==StGovernor || st==StPlain)ops.push_back(Op{OpKind::PersonFree,n,0,0});
    if(base_force(w,b)) {unsigned to=0;if(empty_base_check(w,b,to)!=EmptyOk)return ForceBase;ops.push_back(Op{OpKind::BaseOwner,b,0,0});}
    if(revivable(p))year_fix_ops(p,n,start,ops);
    ops.push_back(Op{OpKind::PersonRevive,n,b,0});return ForceOk;
}
// map1224-68: the slots 2AB710 can give a new force. It looks for the ones 331780 calls dead, and force_at gives nullptr for exactly those, so the table itself is read
// (with force_at the count was always 0 in the game and no force could be brought). 51 (bandits) and 46..50 (tribes) are never given.
inline unsigned free_forces(const World &w) {unsigned n=0;for(unsigned f=1;f<MaxForce;++f)n+=w.root && !tribe_force_number(f) && *reinterpret_cast<uint8_t **>(w.root+off::ForceTable+static_cast<size_t>(f)*8) && !force_alive(w,f);return n;}
enum SeatBlock:unsigned {SeatOk=0,SeatFull,SeatBase};   // what stops 「이 성에 세력 세우기」 before anything is done; the page and the engine's test ask the same one
inline unsigned seat_block(const World &w,unsigned here,unsigned base) {return here?SeatOk:!free_forces(w)?SeatFull:!new_force_base_ok(w,base)?SeatBase:SeatOk;}
inline unsigned force_led_by(const World &w,unsigned ruler) {for(const auto &r:force_rulers(w))if(r.second==ruler)return r.first;return 0;}
inline bool color_in_use(const World &w,unsigned color) {for(unsigned f=1;f<=MaxForce;++f)if(force_alive(w,f) && read_force_field(w,f,ForceFieldColor)==color)return true;return false;}
// The officers of `s` go to base b of force f, which stands. Who cannot come is told in `out`.
inline std::vector<Op> seat_people(const World &w,const SeatForce &s,unsigned f,unsigned b,unsigned start,std::vector<Drop> &out) {
    std::vector<Op> ops,after;
    for(const SeatPerson &x:s.people)if(x.number!=s.ruler) {
        const Op go{OpKind::PersonMove,x.number,f,b};uint8_t *p=person_num(w,x.number);if(!p) {out.push_back(Drop{go,DropNoOne});continue;}
        const unsigned st=field<uint8_t>(p,off::PersonStatus);
        if(st==StRuler || st==StViceroy || st==StCaptive) {out.push_back(Drop{go,st==StCaptive?DropCaptive:DropLeads});continue;}
        if(!((st==StGovernor || st==StPlain) && person_force_of(w,p)==f)) {
            if(revivable(p)) {year_fix_ops(p,x.number,start,ops);ops.push_back(Op{OpKind::PersonRevive,x.number,b,0});}
            ops.push_back(go);
        }
        after.push_back(Op{OpKind::PersonFieldSet,x.number,FieldLoyalty,x.loyalty});   // last: both belong to the force he serves then
        if(x.post && x.post!=FreePost)after.push_back(Op{OpKind::PersonFieldSet,x.number,FieldPost,x.post});
    }
    ops.insert(ops.end(),after.begin(),after.end());return ops;
}
inline void renumber_seat(SeatForce &s,const Numbers &n) {
    s.ruler=n.to(NumberPerson,s.ruler);s.kingdom=n.to(NumberKingdom,s.kingdom);for(SeatPerson &p:s.people)p.number=n.to(NumberPerson,p.number);
}
}
