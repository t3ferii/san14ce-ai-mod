// 진형 바꿔 읽기 (ships1226-24..28, user 2026-12-26 「세력마다 무장마다 그 번호를 확장표로 대체해서 기존진형을 교체할 수 있따는거잖아」, 「누선을 그대로 쓰는거보다 그
// 편집기에서 주가 몽충 누선 이렇게 각단계별로 교체할 수 있었잖아. 그거에 맞춰야지」, 「전법은 그냥 누선 바꿨으면 누선 판정 따라가게하자」). The numbers and the decisions only.
// Included by scenario_editor_model.h inside namespace sedit, after scenario_ship_rules.h (docs/SCENARIO_EDITOR.md 「진형 바꿔 읽기」).
// A troop, a scenario and the original's table hold the original's numbers, always. A place (slot) is such a number: 1..10 and 14 on land, 11..13 (주가, 몽충, 누선) on
// the water. Who asks for the values, the reach, the name, the picture or the model of a troop's formation gets those of what stands in that place for the troop:
// what the trait of its leader puts there, else what its force puts there, else the original's own. Tactics, the steps of the soldiers and the ground look at the place.
// What may stand there: an original formation of the same kind, 15..18 the four new ships (scenario_ship_rules.h), 21..120 the formations the player makes (21..32 until local770; troops1227 「진형수에 제한이 있어?」).
//   forceform <force> <land place> <formation, 0 = the original's>   keyed, load level (the places on the water: forceship)
//   traitform <trait> <land place> <formation, 0 = none>             keyed, load level (the places on the water, all three at once: traitship)
//   formbase <21..120> 0 <original land formation, 0 = not there>    keyed, load level: whose picture, and whose values at first
//   formbase <21..120> 1 <부대 모양, 0 = the original's soldiers>      keyed, load level: the model (scenario_troop_rules.h)
//   formbase <21..120> 2 <그림, 0 = its base's>                       keyed, load level (edui1228-6): 1..14 the picture of that original, 15..18 of one of our ships, 100h + 부대 모양 the shape of that
//                                                                    model, 7000..7999 a picture of the player's (a number of scenario_people.h, NumberFace)
//   formation <15..18, 21..120> <stat> <value>, shipdef <same> 0 <사거리 - 1>, text <same> 15..17: as for an original one, into the table here instead of the game's rows
// 0 everywhere = the original answers, and nothing here is read.
// 진형 상성 (traits1227-2, user 2026-12-27 「A진형이 B진형에게 데미지 %증감 . 또는 고정데미지 감소. 고정데미지 추가 같이 (삼14 특성상 최솟값은 1임)」): what one formation does to another with an ordinary
// attack, by what really stands there. The troops of both sides fight in pairs, each side by itself, so a -> b and b -> a are two entries. No city, gate or building has a formation.
//   formmatch <attacker> <defender | kind << 8> <value>              keyed, load level; kind 0 = the share in percent (100 = the original's), 1 = soldiers more, 2 = soldiers less
// 앞·옆·뒤 (facing1228, user 2026-12-28 「진형상성이랑 합쳐서 쓰면 좋을거같은데」): the front of a formation where the scenario wants another than the original, which has none (facing_rules.h, edui1228-11).
//   formface <formation> <0 the side, 1 behind> <share in percent, 0 = 100>   keyed, load level
//   formface <formation> <2 + the cell 0..35> <1 + zone + 3 when it is attacked, 0 = as the original: within its reach>
inline bool op_valid(const Op &o);
// edui1228-23: which of the game's pictures 000_cmn_icon_jin_N stands for a formation of the original. Its own order is not that of the numbers (8AB5E0): 14 of them is the supply
// troop's, that of 사이 is the fifteenth and lies in another table than the rest.
constexpr unsigned form_icon_number(unsigned n) {return n==5?6u:n==6?7u:n==7?5u:n==14?15u:n>=1 && n<=13?n:0u;}
// edui1228-24: BED0 begins the outline of a turn only for another troop, cell or day than the last time. After an edit it is told the next day first and then the day it is.
template<class Begin> inline void begin_outline(unsigned long long &seen,unsigned long long edits,int day,Begin begin) {if(edits!=seen) {seen=edits;begin(day+1);}begin(day);}
constexpr unsigned FormPlaces=15,FirstOwnForm=21,OwnForms=100,LastForm=FirstOwnForm+OwnForms-1,FormStats=5,LandPlaces=11;
inline bool own_form(uint32_t n) {return n>=FirstOwnForm && n<=LastForm;}
inline bool our_form(uint32_t n) {return new_ship(n) || own_form(n);}
inline bool water_place(uint32_t n) {return n>=ShipFirst && n<ShipFirst+ShipStages;}
inline bool land_place(uint32_t n) {return (n>=1 && n<=10) || n==14;}
inline unsigned land_at(unsigned i) {return i<10?i+1u:i==10?14u:0u;}
inline bool form_fits(uint32_t place,uint32_t form) {return water_place(place)?ship_number(form):land_place(place) && (land_place(form) || own_form(form));}
struct FormDef {volatile uint8_t value[FormStats],reach,base,shape;volatile uint16_t mark;wchar_t brief[ShipShortChars+1],name[ShipNameChars+1],desc[ShipDescChars+1];};   // reach: one less than the cells; base: the picture's (own forms only, 0 = not there); shape: its model (own forms only, 0 = the original's soldiers)
constexpr unsigned FormBaseOf=0,FormBaseShape=1,FormBaseMark=2,FormBaseParts=3,MarkOfShape=0x100;   // the b of a formbase
constexpr unsigned WornMost=(LastTrait+1)*(LandPlaces+1);
constexpr unsigned MatchKinds=3,MatchShare=0,MatchMore=1,MatchLess=2,MatchPlain=100,MatchShareMost=400,MatchSoldiersMost=999,DamageMost=9999;
inline bool match_form(uint32_t n) {return land_place(n) || ship_number(n) || own_form(n);}
inline constexpr uint32_t match_b(uint32_t defender,uint32_t kind) {return defender|(kind<<8);}   // eight bits for the number: our formations go to 120 (edui1227-38)
inline constexpr uint32_t match_to(uint32_t b) {return b&0xFFu;}
inline constexpr uint32_t match_kind(uint32_t b) {return b>>8;}
inline constexpr uint32_t match_first(uint32_t kind) {return kind==MatchShare?MatchPlain:0u;}
inline constexpr uint32_t match_most(uint32_t kind) {return kind==MatchShare?MatchShareMost:MatchSoldiersMost;}
constexpr unsigned FrontSide=0,FrontRear=1,FrontCell=2,FrontParts=FrontCell+facing::CellsAround;
inline constexpr uint32_t front_most(uint32_t part) {return part<FrontCell?facing::ShareMost:facing::CellMost;}
struct FormRules {
    volatile uint8_t on;                                       // an edit about formations or ships is in the game
    volatile uint8_t common;                                   // formrules1228: 상성 and 앞·옆·뒤 below are what the start menu says for the scenarios of the original; `on` stays 0
    volatile uint8_t stage[MaxForce+1][ShipStages];            // what stands at 11 + stage for a force
    volatile uint8_t land[MaxForce+1][FormPlaces];
    volatile uint8_t trait[LastTrait+1];                       // every place on the water, for a troop led by an officer with the trait
    volatile uint8_t trait_land[LastTrait+1][FormPlaces];
    volatile uint8_t no_rapid[ShipLast+1];                     // 1 = cannot pass 격류
    volatile uint8_t reach[ShipLast+1];                        // of the originals on the water: 3 = attacks over three cells; else bit 0 of +A6h of the row says one or two
    FormDef defs[LastForm+1];
    volatile uint16_t match[LastForm+1][LastForm+1][MatchKinds];volatile uint32_t matches;   // 상성: [attacker][defender]; matches = the values that are not the original's
    volatile uint16_t face[LastForm+1][FrontParts];             // 앞·옆·뒤: 0 = as the original
    volatile uint32_t worn[2][WornMost];volatile uint32_t worn_n[2];volatile uint8_t worn_now;   // the traits above as a short list (trait | place << 16, 0 = the water | formation << 24), made anew beside the one that is read
};
inline void put_form_text(wchar_t *to,size_t size,const wchar_t *from) {size_t n=0;for(;n+1<size && from && from[n];++n)to[n]=from[n];for(;n<size;++n)to[n]=0;}
inline bool put_form_text(FormDef &d,unsigned kind,const wchar_t *s) {
    if(kind==TextShipName)put_form_text(d.name,ShipNameChars+1,s);else if(kind==TextShipShort)put_form_text(d.brief,ShipShortChars+1,s);else if(kind==TextShipDesc)put_form_text(d.desc,ShipDescChars+1,s);else return false;
    return true;
}
inline const wchar_t *form_text(const FormDef &d,unsigned kind) {return kind==TextShipName?d.name:kind==TextShipShort?d.brief:d.desc;}
inline const wchar_t *form_first_text(unsigned id,unsigned kind) {   // without a text of the player's
    if(new_ship(id)) {const NewShipRow &r=new_ship_row(id);return kind==TextShipName?r.name:kind==TextShipShort?r.brief:r.desc;}
    return kind==TextShipName?L"새 진형":kind==TextShipShort?L"새진":L"";
}
inline uint8_t new_ship_stat(unsigned id,unsigned k) {const NewShipRow &r=new_ship_row(id);const uint8_t v[FormStats]={r.move,r.attack,r.siege,r.breaking,r.defense};return v[k<FormStats?k:0];}
inline void form_defaults(FormDef &d,unsigned id) {   // as before every edit: the ships are there, an own one is not
    for(unsigned k=0;k<FormStats;++k)d.value[k]=new_ship(id)?new_ship_stat(id,k):uint8_t(1);
    d.reach=new_ship(id)?new_ship_row(id).reach:uint8_t(0);d.base=0;d.shape=0;d.mark=0;
    for(unsigned kind=TextShipName;kind<=TextShipDesc;++kind)put_form_text(d,kind,our_form(id)?form_first_text(id,kind):L"");
}
inline unsigned match_value(const FormRules &r,uint32_t a,uint32_t d,uint32_t kind) {return a<=LastForm && d<=LastForm && kind<MatchKinds?r.match[a][d][kind]:match_first(kind);}
inline void put_match(FormRules &r,uint32_t a,uint32_t d,uint32_t kind,uint32_t v) {
    if(a>LastForm || d>LastForm || kind>=MatchKinds)return;
    const bool was=r.match[a][d][kind]!=match_first(kind),is=v!=match_first(kind);r.match[a][d][kind]=static_cast<uint16_t>(v);r.matches=r.matches+(is?1u:0u)-(was?1u:0u);
}
inline unsigned front_value(const FormRules &r,uint32_t id,uint32_t part) {return id<=LastForm && part<FrontParts?r.face[id][part]:0u;}
inline unsigned front_base(const FormRules &r,uint32_t id) {   // the original formation whose sides and rear hold for what is not said, and whose table 「추천값」 takes: of the player's own the one it was made from, of a new ship by its reach
    return own_form(id)?r.defs[id].base:new_ship(id)?(r.defs[id].reach?13u:12u):id<=facing::Forms?id:0u;
}
inline const facing::Rule *front_rule(const FormRules &r,uint32_t id,int reach,facing::Own &own) {return facing::own_rule(own,front_base(r,id),reach,[&](int i){return front_value(r,id,FrontCell+static_cast<unsigned>(i));},front_value(r,id,FrontSide),front_value(r,id,FrontRear));}
inline int matched(const FormRules &r,uint32_t a,uint32_t d,int damage,int soldiers) {   // the original's answer is what is changed; nobody hit stays nobody hit, whoever is hit loses one at least
    if(damage<=0 || !a || !d || a>LastForm || d>LastForm || !r.matches)return damage;
    const int share=r.match[a][d][MatchShare],more=r.match[a][d][MatchMore],less=r.match[a][d][MatchLess];if(share==static_cast<int>(MatchPlain) && !more && !less)return damage;
    const int most=soldiers>0 && soldiers<static_cast<int>(DamageMost)?soldiers:static_cast<int>(DamageMost),v=static_cast<int>(static_cast<long long>(damage)*share/100)+more-less;
    return v<1?1:v>most?most:v;
}
inline bool form_there(const FormRules &r,unsigned id) {return !own_form(id) || r.defs[id].base!=0;}
inline void list_worn(FormRules &r) {   // the list the hooks walk: the other one is written, then they go over to it (AI threads read a word at a time)
    const unsigned to=r.worn_now?0u:1u;uint32_t n=0;
    for(uint32_t t=1;t<=LastTrait;++t) {
        if(r.trait[t])r.worn[to][n++]=t|(static_cast<uint32_t>(r.trait[t])<<24);
        for(uint32_t p=1;p<FormPlaces;++p)if(r.trait_land[t][p])r.worn[to][n++]=t|(p<<16)|(static_cast<uint32_t>(r.trait_land[t][p])<<24);
    }
    r.worn_n[to]=n;r.worn_now=static_cast<uint8_t>(to);
}
inline void reset_form_tables(FormRules &r) {   // everything but `on`
    for(auto &f:r.stage)for(auto &s:f)s=0;
    for(auto &f:r.land)for(auto &s:f)s=0;
    for(auto &t:r.trait)t=0;
    for(auto &t:r.trait_land)for(auto &s:t)s=0;
    for(unsigned n=0;n<=ShipLast;++n) {r.no_rapid[n]=!ship_number(n) || !ship_rapid_at_first(n);r.reach[n]=0;}
    for(unsigned id=0;id<=LastForm;++id)form_defaults(r.defs[id],id);
    for(auto &a:r.match)for(auto &d:a)for(uint32_t k=0;k<MatchKinds;++k)d[k]=static_cast<uint16_t>(match_first(k));
    for(auto &f:r.face)for(auto &c:f)c=0;
    r.matches=0;list_worn(r);
}
inline void reset_forms(FormRules &r) {r.on=r.common=0;reset_form_tables(r);}
inline FormRules &form_rules() {static FormRules r{};static const bool once=(reset_forms(r),true);(void)once;return r;}
inline bool trait_has_form(const FormRules &r,unsigned trait) {
    if(!trait || trait>LastTrait)return false;
    if(r.trait[trait])return true;
    for(unsigned p=1;p<FormPlaces;++p)if(r.trait_land[trait][p])return true;
    return false;
}
// ---- what stands in a place. `has` = the original's trait test on the leader (with the traits of posts, treasures and policies).
// Two such traits: on the water 거북선 goes first, then 안택선; on land a formation of the player's before an original one, the smaller number first.
constexpr uint8_t ShipOrder[ShipKinds]={16,17,15,18,13,12,11};
template<class Has> inline unsigned leader_form(const FormRules &r,unsigned place,Has has) {
    const bool water=water_place(place);const unsigned at=r.worn_now;const uint32_t n=r.worn_n[at];uint32_t found[LastForm/32+1]={};bool any=false;
    const auto is=[&](unsigned id) {return id<=LastForm && (found[id/32]>>(id%32)&1u);};
    for(uint32_t i=0;i<n && i<WornMost;++i) {
        const uint32_t e=r.worn[at][i],p=e>>16&0xFFu,id=e>>24;
        if((water?p!=0:p!=place) || id>LastForm || is(id) || !form_fits(place,id) || !form_there(r,id))continue;
        if(has(e&0xFFFFu)) {found[id/32]|=1u<<(id%32);any=true;}
    }
    if(!any)return 0;
    if(water) {for(unsigned k:ShipOrder)if(is(k))return k;return 0;}
    for(unsigned k=FirstOwnForm;k<=LastForm;++k)if(is(k))return k;
    for(unsigned k=1;k<FormPlaces;++k)if(is(k))return k;
    return 0;
}
inline unsigned leader_first(unsigned a,unsigned b) {   // which of the two leader_form answers, for a page that shows what will be. 0 = none
    if(!a || !b)return a?a:b;
    if(ship_number(a)) {for(unsigned k:ShipOrder)if(k==a || k==b)return k;return a;}
    return own_form(a)!=own_form(b)?(own_form(a)?a:b):a<b?a:b;
}
inline unsigned force_form(const FormRules &r,unsigned force,unsigned place) {   // never a number that does not belong there
    const unsigned n=!force || force>MaxForce?0u:water_place(place)?r.stage[force][place-ShipFirst]:land_place(place)?r.land[force][place]:0u;
    return n && form_fits(place,n) && form_there(r,n)?n:place;
}
template<class Has> inline unsigned form_in(const FormRules &r,unsigned force,unsigned place,Has has) {   // a number that is no place (a supply troop, 0) is its own answer
    if(!r.on || (!water_place(place) && !land_place(place)))return place;
    const unsigned n=leader_form(r,place,has);return n?n:force_form(r,force,place);
}
inline unsigned form_shape(const FormRules &r,unsigned id) {return r.on && own_form(id) && form_there(r,id) && troop_shape(r.defs[id].shape)?r.defs[id].shape:0u;}   // 0 = the original's soldiers
inline unsigned form_mark(const FormRules &r,unsigned id) {   // whose picture it has: the number of a formation (never one of the player's), 100h + 부대 모양, or a picture of the player's
    if(!r.on || !own_form(id) || !form_there(r,id))return id;
    return r.defs[id].mark?r.defs[id].mark:r.defs[id].base;
}
inline bool passes_rapids(const FormRules &r,unsigned ship) {return ship_number(ship) && !r.no_rapid[ship];}
// ---- the edits. `first(base, stat)` = the value an original formation has before every edit.
template<class First> inline bool put_form_op(FormRules &r,const Op &o,First first) {   // false = not one of the table's
    const auto def=[&]()->FormDef * {return our_form(o.a)?&r.defs[o.a]:nullptr;};
    switch(o.kind) {
    case OpKind::ForceShip:r.stage[o.a][o.b]=static_cast<uint8_t>(o.c);return true;
    case OpKind::ForceForm:r.land[o.a][o.b]=static_cast<uint8_t>(o.c);return true;
    case OpKind::TraitShip:r.trait[o.a]=static_cast<uint8_t>(o.c);return true;
    case OpKind::TraitForm:r.trait_land[o.a][o.b]=static_cast<uint8_t>(o.c);return true;
    case OpKind::FormBase: {FormDef &d=r.defs[o.a];if(o.b==FormBaseShape) {d.shape=static_cast<uint8_t>(o.c);return true;}if(o.b==FormBaseMark) {d.mark=static_cast<uint16_t>(o.c);return true;}if(!d.base && o.c)for(unsigned k=0;k<FormStats;++k)d.value[k]=static_cast<uint8_t>(first(o.c,k));d.base=static_cast<uint8_t>(o.c);return true;}
    case OpKind::FormFacing:r.face[o.a][o.b]=static_cast<uint16_t>(o.c);return true;
    case OpKind::FormMatch:put_match(r,o.a,match_to(o.b),match_kind(o.b),o.c);return true;
    case OpKind::FormationDef:if(FormDef *d=def()) {d->value[o.b]=static_cast<uint8_t>(o.c);return true;}return false;
    case OpKind::ShipDef:
        if(o.b==ShipFieldRapid) {r.no_rapid[o.a]=o.c?0:1;return true;}
        if(FormDef *d=def()) {d->reach=static_cast<uint8_t>(o.c);return true;}
        r.reach[o.a]=o.c==ShipReachMost?3:0;return true;   // one cell or two is the row's bit: scenario_ship_model.h
    case OpKind::Text:if(FormDef *d=def())if(o.b>=TextShipName && o.b<=TextShipDesc) {const std::wstring &s=text_of(o.c);put_form_text(*d,o.b,s.empty()?form_first_text(o.a,o.b):s.c_str());return true;}return false;
    default:return false;
    }
}
template<class First> inline void rebuild_forms(FormRules &r,const std::vector<Op> &ops,First first) {   // the tables from the edits alone, whatever was in them (되돌리기, a load): the bases first
    reset_form_tables(r);
    for(const Op &o:ops)if(o.kind==OpKind::FormBase && !o.b && op_valid(o))put_form_op(r,o,first);
    for(const Op &o:ops)if((o.kind!=OpKind::FormBase || o.b) && op_valid(o))put_form_op(r,o,first);
    list_worn(r);
}
