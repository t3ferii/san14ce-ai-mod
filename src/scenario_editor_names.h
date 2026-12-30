#pragma once
// Scenario editor display names and value units (v6, user 2026-12-03 「값을 사람이 알아볼 수 있게 자연어로」). No game calls.
// Generated once from the original message table msgdata_exce (San14Library origlib.msg.MsgTable): trait effect e = message 5709+e (0..126),
// trait condition c = 5836+c (0..41), treasure kind k = 2078+k, treasure effect e = 2105+e (an empty name = the original has none).
// Units: San14Library rules_combat_effects.md (trait effect units checked against the wiki %, tactic value meanings from 16CE40 / 2A9C90 and
// the getters 16E4C0..16E670). An effect whose unit the library has not confirmed shows its bare number.
#include "scenario_editor_model.h"
namespace sedit {
namespace names {
inline const wchar_t *pick(const wchar_t *const *table,unsigned count,unsigned i) {return i<count && table[i][0]?table[i]:nullptr;}
inline const wchar_t *trait_effect(unsigned e) {
    static const wchar_t *const t[127]={
        L"없음",L"개성「저돌」효과",L"개성「소심」효과",L"개성「공명」효과",L"기동 증가",L"공군 증감",L"공성 증감",L"방어 증감",L"파성 증감",L"상태이상연장 단축",L"혼란연장 단축",L"저지연장 단축",L"도발연장 단축",
        L"사기감소 증감",L"점령범위 필요병사수 감소",L"지역담당관 토지점령 증가",L"훈련담당관효과 증가",L"모병담당관효과 증가",L"등용·탐색일수 단축",L"모든능력 증감",L"군량소비 감소",L"상태이상 무효",L"혼란 무효",L"저지 무효",
        L"도발 무효",L"불피해 무효·화계 성공",L"받는 불피해 경감·화계 성공확률 증가",L"받는 함정피해 경감",L"건설속도 증가",L"단기접전 발생확률 특출",L"단기접전피해 증가",L"개성「확삭」효과",L"수송량 증가",L"지역담당관 개발 증가",
        L"지역담당관 치안 증가",L"지역담당관 인구 증감",L"지역담당관 금수입 증감",L"지역담당관 군량수입 증감",L"지역담당관 병사증가 증감",L"지역담당관 비용 증감",L"",L"",L"",L"소속도시 내구회복량 특출",L"소속도시 부상회복량 증가",
        L"소속도시 지역개발 증가",L"봉록 증감",L"병·부상확률 감소",L"동일 주의경험 획득",L"석병팔진 개방",L"제안 특출",L"ZOC 무효",L"",L"부상·전사 무효",L"포박 무효",L"포위 무효",L"개성「등갑」효과",L"포박확률 증가",
        L"",L"",L"",L"",L"턴 개시 시 부상병회복",L"등용·탐색 시 특출",L"외교 시 특출",L"계략 시 특출",L"소속도시 도적 무효",L"개성「점술」효과",L"소속도시 반격피해 증가",L"",L"소속도시 군량소비 감소",
        L"소속도시 고정 금수입",L"소속도시 고정 군량수입",L"",L"소속도시 치안상승 증가",L"능력경험 증가",L"주의경험 증가",L"지휘병사 증가",L"",L"사기 증감",L"턴 개시 시 사기 증감",L"함정 해제",L"부상·전사확률 증가",
        L"개성「친오」효과",L"개성「친선」효과",L"개성「친강」효과",L"개성「친월」효과",L"개성「친만」효과",L"",L"",L"",L"",L"",L"",L"수송기동 증가",L"턴 개시 시 대기마을 치안 감소",L"병참단절 상태이상 무효",
        L"개성「숙장」효과",L"상태이상전법 성공·기간 연장, 함정 해제",L"개성「봉추」효과",L"지역담당관 시 회유 저지",L"태수 시 충성 유지",L"개성「진화」효과",L"대 건물피해 증가",L"",L"",L"일정체력이상 단기접전 대행",
        L"태수 시 포로도망 저지",L"연계참가율 특출",L"격파 시 금 획득",L"격파 시 군량 획득",L"부상병 비율 증감",L"군사시설 공격피해 감소",L"교역우호 증가",L"교역 이동일수 단축",L"위보 무효",L"위보상태 기동 증가",L"위보 해제",
        L"위보 성공확률 증가",L"첩보비용 감소",L"정찰성공확률 증가",L"",L"공로획득량 증가",L"지역담당관 명승효과 상승",L"",L"지역담당관 전투에 의한 개발감소 방지",L"지역담당관 겸임에 의한 능력저하 무효"};
    return pick(t,127,e);
}
inline const wchar_t *trait_condition(unsigned c) {
    static const wchar_t *const t[42]={
        L"없음",L"부대",L"아군 인접효과",L"적 인접효과",L"병참단절",L"상태이상",L"혼란",L"저지",L"도발",L"아군 영향범위",L"적 영향범위",L"범위효과 대상",L"병기진형",L"수송부대",L"대하",L"숲, 밀림",L"저산, 산길 등",
        L"습지, 여울, 강, 숲 등",L"독늪",L"대하 이외",L"지정병사수 이하",L"아군남성 영향범위",L"적남성 영향범위",L"아군남성 인접효과",L"적남성 인접효과",L"퇴각중",L"포위상태",L"동세력 특정무장 출진",L"마을에 포진",
        L"공격 시",L"공격받을 시",L"영향범위 아군부대수",L"영향범위 적부대수",L"함정 영향범위",L"자신세력 내",L"대 거대세력",L"모든유닛",L"함선·병기 외",L"적 이민족 영향범위",L"아군 영향범위 격파",L"적 영향범위 격파",
        L"함선·병기 외 퇴각중"};
    return pick(t,42,c);
}
inline const wchar_t *treasure_kind(unsigned k) {
    static const wchar_t *const t[27]={
        L"무효",L"도검",L"병서",L"정서",L"경서",L"사서",L"논문",L"의서",L"기서",L"지도",L"보물",L"명마",L"옥새",L"동작",L"활",L"암기",L"도",L"특수",L"둔기",L"창",L"도끼",L"언월도",L"방천극",
        L"사모",L"극",L"장병도",L"시문"};
    return pick(t,27,k);
}
inline const wchar_t *treasure_effect(unsigned e) {
    static const wchar_t *const t[3]={
        L"무효",L"퇴각확실",L"수명연장"};
    return pick(t,3,e);
}
inline const wchar_t *ability(unsigned a) {static const wchar_t *const t[6]={L"없음",L"통솔",L"무력",L"지력",L"정치",L"매력"};return pick(t,6,a);}
// Formation ids (world +0x77428; 15 / 16 are empty slots, 17 / 18 / 20 are all 「수선」 in the original).
inline const wchar_t *formation(unsigned f) {
    static const wchar_t *const t[21]={L"없음",L"어린",L"봉시",L"안행",L"방원",L"학익",L"장사",L"추행",L"정란",L"충차",L"투석",L"주가",L"몽충",L"누선",L"사이",
        L"빈칸15",L"빈칸16",L"수선17",L"수선18",L"수송",L"수선20"};
    return pick(t,21,f);
}
// 주의 (officer +0x14C; the reference editor's doctrines list, 7..10 empty).
inline const wchar_t *principle(unsigned p) {static const wchar_t *const t[7]={L"없음",L"왕도",L"패도",L"아도",L"할거",L"명리",L"예교"};return pick(t,7,p);}
// Tactic effect kinds (+0x62/+0x63); 5..9 / 10..14 = ability slot 기동·공군·공성·방어·파성 (rules_combat_effects.md, asm order).
constexpr unsigned TacticKinds=24;
inline const wchar_t *tactic_kind(unsigned k) {
    static const wchar_t *const t[TacticKinds]={L"없음",L"피해",L"혼란",L"저지",L"도발",L"기동 상승",L"공군 상승",L"공성 상승",L"방어 상승",L"파성 상승",
        L"기동 저하",L"공군 저하",L"공성 저하",L"방어 저하",L"파성 저하",L"사기 상승",L"사기 저하",L"발화",L"시설 피해",L"상태 해제",L"치료",
        L"모든 능력 상승",L"모든 능력 저하",L"계략형 상태"};
    return pick(t,24,k);
}
// Centre of the range: the target unit (1..4, 10..14, 16, 17, 18, 22, 23) or the casting unit (5..9, 15, 19, 20, 21).
inline bool tactic_on_caster(unsigned k) {return (k>=5 && k<=9) || k==15 || k==19 || k==20 || k==21;}
inline std::wstring num(long long v) {return std::to_wstring(v);}
inline std::wstring signed_num(long long v) {return (v>0?L"+":L"")+std::to_wstring(v);}
inline std::wstring days4(long long v) {   // value / 4 = days (the gauge drops 4 a day)
    const long long whole=v/4,rest=(v<0?-v:v)%4;
    return rest==0?num(whole)+L"일":num(whole)+(rest==2?L".5일":L"일 남짓");
}
inline std::wstring tactic_range_text(unsigned kind,unsigned range) {
    if(!kind)return L"-";
    std::wstring centre=tactic_on_caster(kind)?L"시전 부대":L"대상 부대";
    return range?centre+L" 둘레 "+num(range)+L"칸":centre+L" 한 칸";
}
// 치1 / 치2 of an effect slot in words.
inline std::wstring tactic_power_text(unsigned kind,unsigned which,unsigned v) {
    if(!kind)return L"-";
    if(which==1) {
        if(kind==1 || kind==15 || kind==16 || kind==18)return L"위력 "+num(v);
        if((kind>=2 && kind<=4) || kind==23)return L"게이지 "+num(v)+L" (약 "+days4(v)+L")";
        if((kind>=5 && kind<=14) || kind==21 || kind==22)return L"기간 "+days4(v);
        if(kind==17)return L"불 세기 "+num(v);
        if(kind==20)return L"회복 계수 "+num(v);
        return num(v);
    }
    if((kind>=5 && kind<=14) || kind==21 || kind==22)return num(v)+L"단계 ("+num(static_cast<long long>(v)*5)+L"%)";
    return v?num(v):L"-";
}
inline const wchar_t *tactic_power_label(unsigned kind,unsigned which) {
    if(which==1) {
        if(kind==1 || kind==15 || kind==16 || kind==18)return L"위력";
        if((kind>=2 && kind<=4) || kind==23)return L"게이지";
        if((kind>=5 && kind<=14) || kind==21 || kind==22)return L"기간";
        if(kind==17)return L"불 세기";
        if(kind==20)return L"회복 계수";
        return L"치1";
    }
    return (kind>=5 && kind<=14) || kind==21 || kind==22?L"단계":L"치2";
}
// Trait effect value units.
enum Unit : uint8_t {UnitBare=0,UnitStep5,UnitPercent,UnitShorter,UnitMorale,UnitAmount,UnitSoldiers,UnitOnOff,UnitCells,UnitLess};
inline unsigned trait_effect_unit(unsigned e) {
    if((e>=4 && e<=8) || e==19)return UnitStep5;
    if(e>=9 && e<=12)return UnitShorter;
    if(e==13 || e==14)return UnitLess;
    if(e==20 || e==70 || e==46)return UnitLess;
    if(e==79 || e==80)return UnitMorale;
    if(e==71 || e==72 || e==48)return UnitAmount;
    if(e==77)return UnitSoldiers;
    if(e==15)return UnitCells;
    if(e==62 || e==18 || e==26 || e==29 || e==32 || e==33 || e==43 || e==44 || e==47 || e==57 || e==68 || e==75 || e==76 || e==82 || e==111)return UnitPercent;
    if((e>=21 && e<=25) || (e>=49 && e<=55) || e==66 || e==81 || e==96)return UnitOnOff;
    return UnitBare;
}
inline std::wstring trait_value_text(unsigned e,int v) {
    switch(trait_effect_unit(e)) {
    case UnitStep5:return signed_num(v)+L"단계 ("+signed_num(static_cast<long long>(v)*5)+L"%)";
    case UnitPercent:return signed_num(v)+L"%";
    case UnitShorter:return v>=0?num(v)+L"% 짧게":num(-v)+L"% 길게";
    case UnitLess:return v>=0?num(v)+L"% 적게":num(-v)+L"% 많게";
    case UnitMorale:return L"사기 "+signed_num(v);
    case UnitAmount:return signed_num(v);
    case UnitSoldiers:return L"병사 "+signed_num(v);
    case UnitOnOff:return v?L"켜짐":L"꺼짐";
    case UnitCells:return signed_num(v)+L"칸";
    default:return num(v);
    }
}
// Condition values that are counts or ids (others are the bare number the original compares).
inline std::wstring condition_value_text(unsigned c,int v) {
    if(c==20)return L"병사 "+num(v)+L" 이하";
    if(c==27)return L"무장 #"+num(v);
    if(c==31 || c==32)return L"부대 "+num(v);
    return num(v);
}
inline const wchar_t *merit_rank(unsigned r) {
    static constexpr const wchar_t *k[]={L"-",L"항장",L"가용",L"중견",L"숙련",L"노련",L"중진"};
    return r<7?k[r]:L"?";
}
// ---- 개성 문장과 조합 판정 (te1223-16..18, user 2026-12-23 「개성의 발동조건 발동효과 이런걸 아주 자연스럽게 효과마다 동적으로 변하게」,
// 「원작에 없는 개성효과도 만들 수 있되 코드상으로 조합이 불가능하거나 recon에서 효과가 제대로 안나오면 조합불가라고 알려줘」).
// Every rule below was read in the original and run in San14Library/recon (docs/SCENARIO_PEOPLE_PROPOSAL.md 「조합 판정 근거」):
//  * 2FF450 looks at condition 1 with the holder's unit. A state condition fills the list with the holder's unit, a range condition with the
//    units around it (the holder left out); 282B60 then keeps the units that pass condition 2. An empty condition 2 keeps nobody.
//  * 자기 부대 (+0xB4) −1 = the holder always counts the trait, no condition looked at; 0 = only through its condition; 12 with flag bit 2 = one day.
//  * Each effect has its own reader, and the reader decides whether condition and range mean anything (Reach).
//  * 39 / 40 are read by the rout code 25A880 alone, which changes morale by the values whatever the effect number; 30 by the damage code 179DE0.
struct TraitView {unsigned id,c1,c2,e1,e2;int cv1,cv2,self,v1,v2;bool lasting;unsigned ship;bool forms;};   // ship: ships1226, the ship an officer with it leads on water; forms: that or a formation of the land
// The new traits, 256..355: every new game and every load the original sets their 자기 부대 and 지속 itself (206860 -> 21A220, after the editor's
// hooks): −1 with no condition 1 (but for the kinds of 55DD30) and with 39 / 40, 12 + the flag with 30, else 0. Without effect 1 it leaves them off.
inline bool new_trait(unsigned id) {return settled_trait(id);}   // traits1227: also one of ours made from nothing; one made after a trait of the original is what that one is
inline TraitView settled(TraitView t) {
    if(!new_trait(t.id) || !t.e1)return t;
    const auto person=[](unsigned e) {   // 55DD30 = 0
        return e==0 || (e>=15 && e<=18) || e==33 || e==34 || (e>=43 && e<=45) || e==50 || (e>=63 && e<=66) || e==68 || e==74 || e==77 || e==100 || e==113 ||
            e==114 || e==119 || e==120 || e==122 || e==123 || e==125 || e==126;
    };
    t.self=t.c1==0?(!person(t.e1) || !person(t.e2)?-1:0):t.c1==39 || t.c1==40?-1:t.c1==30?12:0;
    t.lasting=t.c1==30;
    return t;
}
inline TraitView trait_view(uint8_t *t,unsigned id) {
    TraitView v{};v.id=id;v.ship=id<=LastTrait?form_rules().trait[id]:0u;v.forms=id<=LastTrait && trait_has_form(form_rules(),id);
    if(!t)return v;
    v.c1=static_cast<unsigned>(read_trait_field(t,0));v.cv1=read_trait_field(t,1);v.c2=static_cast<unsigned>(read_trait_field(t,2));v.cv2=read_trait_field(t,3);
    v.self=read_trait_field(t,4);v.e1=static_cast<unsigned>(read_trait_field(t,5));v.v1=read_trait_field(t,6);
    v.e2=static_cast<unsigned>(read_trait_field(t,7));v.v2=read_trait_field(t,8);
    v.lasting=(field<uint8_t>(t,off::TraitFlags)&4)!=0;
    return settled(v);
}
// ---- conditions
inline bool dead_condition(unsigned c) {return c==27 || c==29 || c==33 || c==35 || c>41;}   // no evaluator and no other reader
inline bool range_condition(unsigned c) {return c==2 || c==3 || c==9 || c==10 || (c>=21 && c<=24) || c==38;}
inline bool rout_condition(unsigned c) {return c==39 || c==40;}
// The condition value is a radius for 9 and 10 only (285A80 / 285AE0), and only in traits 256..355 (22DDF0). Every other range is fixed.
inline bool radius_from_value(unsigned id,unsigned c) {return id>=256 && (c==9 || c==10);}
inline bool condition_uses_value(unsigned id,unsigned c,unsigned slot=0) {return c==20 || (slot==0 && radius_from_value(id,c));}
inline unsigned trait_radius(unsigned id,unsigned c,int v) {return radius_from_value(id,c) && v>0?static_cast<unsigned>(v):(c==2 || c==3 || c==23 || c==24)?1u:3u;}
// Conditions that every ordinary unit meets: they put no 「…이면」 in the sentence. 37 leaves ships and engines out (a note behind the sentence).
inline bool open_condition(unsigned c) {return c==0 || c==1 || c==11 || c==36;}
inline bool ground_condition(unsigned c) {return c>=14 && c<=18;}
// The unit itself in words: 「퇴각 중」+ 이면 / 이고 / 인.
struct CondWords {std::wstring when,also,which;};
inline CondWords condition_words(unsigned c,int v,unsigned radius=3) {
    const auto be=[](const std::wstring &s) {return CondWords{s+L"이면",s+L"이고",s+L"인"};};
    const auto at=[](const std::wstring &s) {return CondWords{s+L"에 있으면",s+L"에 있고",s+L"에 있는"};};
    const auto near_by=[](const std::wstring &s) {return CondWords{s+L"가 있으면",s+L"가 있고",s+L"가 있는"};};
    const std::wstring around=radius==1?std::wstring(L"바로 옆에 "):L"둘레 "+num(radius)+L"칸 안에 ";
    switch(c) {
    case 4:return {L"병참이 끊기면",L"병참이 끊기고",L"병참이 끊긴"};
    case 5:return {L"상태이상에 걸리면",L"상태이상에 걸리고",L"상태이상에 걸린"};
    case 6:return {L"혼란에 빠지면",L"혼란에 빠지고",L"혼란에 빠진"};
    case 7:return {L"저지당하면",L"저지당하고",L"저지당한"};
    case 8:return {L"도발당하면",L"도발당하고",L"도발당한"};
    case 12:return be(L"병기 진형");
    case 13:return {L"수송 부대이면",L"수송 부대이고",L"수송 부대인"};
    case 14:return at(L"대하");
    case 15:return at(L"숲·밀림");
    case 16:return at(L"산지(저산~고산·산길)");
    case 17:return at(L"숲·습지·여울·강");
    case 18:return at(L"독늪");
    case 19:return at(L"대하가 아닌 곳");
    case 20:return be(L"병사가 "+num(v)+L"명 이하");
    case 25:case 41:return be(L"퇴각 중");
    case 26:return {L"포위되면",L"포위되고",L"포위된"};
    case 28:return at(L"마을 위");
    case 31:return be(L"둘레 3칸 안에 같은 세력 부대가 3개 이상");
    case 32:return be(L"둘레 3칸 안에 적 부대가 3개 이상");
    case 34:return at(L"자기 세력 땅");
    case 2:return near_by(L"바로 옆에 아군 부대");
    case 3:return near_by(L"바로 옆에 적 부대");
    case 9:return near_by(around+L"아군 부대");
    case 10:return near_by(around+L"적 부대");
    case 21:return near_by(L"무장이 여성이고 둘레 3칸 안에 남성 아군 부대");
    case 22:return near_by(L"무장이 여성이고 둘레 3칸 안에 남성 적 부대");
    case 23:return near_by(L"무장이 여성이고 바로 옆에 남성 아군 부대");
    case 24:return near_by(L"무장이 여성이고 바로 옆에 남성 적 부대");
    case 38:return near_by(L"둘레 3칸 안에 이민족 적 부대");
    default:break;
    }
    return {};
}
// Two state conditions that no unit can meet at once (recon: all 42 x 42 pairs over ten terrain classes, two formations and two unit kinds).
inline bool never_together(unsigned a,unsigned b) {
    if(a>b) {const unsigned t=a;a=b;b=t;}
    if(a==1)return b==13;
    if(a==12)return b==37 || b==41;                                 // engines
    if(a==13)return b==37 || b==41;                                 // transport
    if(a==14)return (b>=15 && b<=19) || b==28 || b==37 || b==41;    // the great river: ships
    if(ground_condition(a) && ground_condition(b))return a!=b && !(a==15 && b==17);
    return ground_condition(a) && b==28;
}
// Why the two conditions never let anyone through; null = they can. Not for 0, 30, 39 and 40 (their own rules below).
inline const wchar_t *condition_conflict(const TraitView &t) {
    if(dead_condition(t.c1) || dead_condition(t.c2))return L"원작이 이 조건을 읽지 않습니다.";
    if(t.c2==30 || rout_condition(t.c2))return L"이 조건은 「언제」 칸에서만 씁니다.";
    if((t.c1==20 && t.cv1<1) || (t.c2==20 && t.cv2<1))return L"병사 수를 1명 이상으로 정하세요.";
    if(t.c2==9 || t.c2==10) {   // the radius comes from condition 1 (22DDF0 looks at +0xA4), 0 for a state condition
        const unsigned c=t.c1;
        if(!(c==2 || c==3 || c==9 || c==10 || (c>=21 && c<=24) || c==31 || c==32))return L"「둘레」는 「언제」 칸에 넣어야 거리가 정해집니다.";
    }
    if(range_condition(t.c1)) {
        if(t.c1>=21 && t.c1<=24 && t.c2>=21 && t.c2<=24)return L"받는 무장이 남성이면서 여성일 수는 없습니다.";
        return nullptr;
    }
    if(t.c1==13 && t.c2==1)return L"「그리고」를 「모든 부대」로 두어야 수송 부대가 받습니다.";
    return never_together(t.c1,t.c2)?L"두 조건이 동시에 맞는 부대가 없습니다.":nullptr;
}
// ---- effects
enum class Reach : uint8_t {None,Army,Own,Zoc,Person,Mixed,Captive,Wound,Armor,Cure,Rout};
inline bool marker_effect(unsigned e) {return e>=88 && e<=93;}
inline Reach effect_reach(unsigned e) {
    switch(e) {
    case 4:case 5:case 6:case 7:case 8:case 9:case 10:case 11:case 12:case 13:case 19:case 20:case 28:case 62:case 80:case 82:case 94:case 95:case 97:
    case 99:case 103:case 116:case 118:return Reach::Army;            // unit sum 26BBE0
    case 21:case 22:case 23:case 24:case 55:case 102:return Reach::Own;   // 2C5B70: 자기 부대 −1 or the holder's own bit, never a neighbour
    case 51:return Reach::Zoc;                                        // 2B7BC0: the bit alone
    case 26:case 31:case 47:case 98:return Reach::Mixed;              // one half through 26BBE0, the other always the holder's
    case 53:return Reach::Wound;
    case 54:return Reach::Captive;                                    // 2801C0
    case 56:return Reach::Armor;                                      // needs 자기 부대 −1 (+0xB4 is compared)
    case 79:return Reach::Rout;
    case 117:return Reach::Cure;                                      // 2E3BC0: the received list alone
    case 0:case 40:case 41:case 42:case 52:case 58:case 59:case 60:case 61:case 69:case 73:case 78:case 104:case 105:case 121:return Reach::None;
    default:return e>126 || marker_effect(e)?Reach::None:Reach::Person;   // 2B5120 / 2C7810 / 2AD610: the holder's list, no condition
    }
}
// Effects whose value is only a switch (the data holds 1).
inline bool switch_effect(unsigned e) {
    return e==1 || e==2 || e==3 || (e>=21 && e<=25) || (e>=49 && e<=51) || (e>=53 && e<=56) || e==66 || e==81 || e==96 || e==100 || e==101 ||
        e==102 || e==106 || e==107 || e==115 || e==117 || e==125 || e==126 || (e>=83 && e<=93);
}
// 「자신부대와 태수인 거점」 in the original descriptions when the trait has no range.
inline bool base_effect(unsigned e) {return e==9 || e==10 || e==12 || e==21 || e==22 || e==24 || e==25 || e==26;}
// A friendly name for the pickers where the game's own is only 「개성「확삭」효과」 or missing.
inline std::wstring effect_label(unsigned e) {
    switch(e) {
    case 0:return L"없음";
    case 1:return L"저돌: 적 무시·퇴각 허가 금지";
    case 2:return L"소심: 공격·추격 명령 금지";
    case 3:return L"공명: 추격 불가·퇴각 금지";
    case 14:return L"점령에 필요한 병사 감소";
    case 25:return L"불 피해 무효·화계 반드시 성공";
    case 26:return L"불 피해 감소·화계 성공률";
    case 29:return L"단기접전이 자주 일어남";
    case 31:return L"나이가 많으면 강함·단기접전";
    case 43:return L"소속 거점 내구 회복량";
    case 47:return L"병·부상 확률";
    case 50:return L"제안에 자주 등장";
    case 51:return L"ZOC 무시";
    case 52:return L"독 면역 (「해독」 전용)";
    case 53:return L"부상·전사하지 않음";
    case 54:return L"포로가 되지 않음";
    case 55:return L"포위 효과 무시";
    case 56:return L"등갑: 피해 절반·불 피해 3배";
    case 63:return L"등용·탐색에 유리";
    case 64:return L"외교에 유리";
    case 65:return L"계략에 유리";
    case 67:return L"재해 없음·풍작 확률";
    case 82:return L"적 무장 부상·전사 확률";
    case 83:return L"오환족 미출현·호출";
    case 84:return L"선비족 미출현·호출";
    case 85:return L"강족 미출현·호출";
    case 86:return L"산월족 미출현·호출";
    case 87:return L"남만족 미출현·호출";
    case 88:case 89:case 90:case 91:case 92:case 93:{static const wchar_t *const tribe[6]={L"오환",L"선비",L"강",L"산월",L"남만",L"흉노"};return std::wstring(L"이민족 표식 「")+tribe[e-88]+L"」";}
    case 97:return L"나이가 많으면 모든 능력 증가";
    case 98:return L"상태이상 필중·함정 해제";
    case 99:return L"쓰는 상태이상 전법 성공률 감소";
    case 102:return L"이동하는 칸의 불을 끔";
    case 106:return L"단기접전 대행";
    case 112:return L"군사시설 피해 감소";
    case 124:return L"군사시설 파괴 시 금 획득";
    case 125:return L"담당 지역 개발 보호";
    case 126:return L"담당관 겸임 불이익 없음";
    default:break;
    }
    const wchar_t *n=trait_effect(e);
    return n?std::wstring(n):L"효과 "+num(e);
}
struct EffectWords {std::wstring full,brief;};   // 「공군이 3단계(15%) 오릅니다」 and 「공군 +3단계」
inline int effect_value(int v) {return v<-100?-100:v>2000?2000:v;}   // 22E070 cuts the stored value to this
// part: 0 = the half that follows the condition, 1 = the half that is always the holder's (Reach::Mixed only).
inline EffectWords effect_words(unsigned e,int raw,unsigned part=0) {
    const int v=effect_value(raw),a=v<0?-v:v;
    const auto say=[](const std::wstring &full,const std::wstring &brief) {return EffectWords{full,brief};};
    const auto amount=[&](const std::wstring &subject,const wchar_t *unit,const wchar_t *up,const wchar_t *down,const std::wstring &name) {
        return EffectWords{subject+L" "+num(a)+unit+L" "+(v>=0?up:down),name+L" "+(v>=0?L"+":L"−")+num(a)+unit};};
    const auto step=[&](const std::wstring &subject,const std::wstring &name) {   // −10..+10 after the unit's sum
        const int s=a>10?10:a;
        return EffectWords{subject+L" "+num(s)+L"단계("+num(s*5)+L"%) "+(v>=0?L"오릅니다":L"떨어집니다"),name+L" "+(v>=0?L"+":L"−")+num(s)+L"단계"};};
    const auto less=[&](const std::wstring &subject,const wchar_t *down,const wchar_t *up,const std::wstring &name) {   // a positive value takes away
        return EffectWords{subject+L" "+num(a)+L"% "+(v>=0?down:up),name+L" "+(v>=0?L"−":L"+")+num(a)+L"%"};};
    const auto lean=[&](const wchar_t *good,const wchar_t *bad,const std::wstring &name) {   // the original adds the number to a score: no unit
        return EffectWords{std::wstring(v>=0?good:bad)+L"(세기 "+num(a)+L")",name+L" "+(v>=0?L"+":L"−")+num(a)};};
    static const wchar_t *const rises=L"오릅니다",*const falls=L"떨어집니다",*const grows=L"늘어납니다",*const shrinks=L"줄어듭니다",*const higher=L"높아집니다",*const lower=L"낮아집니다";
    switch(e) {
    case 1:return say(L"부대 명령에서 적 접근 시 「무시」와 잦은 퇴각 「허가」를 고를 수 없습니다",L"적 무시·잦은 퇴각 불가");
    case 2:return say(L"부대 명령에서 적 접근 시 「공격」, 잦은 퇴각 「불가」, 추격 「허가」를 고를 수 없습니다",L"공격·추격 명령 불가");
    case 3:return say(L"부대 명령에서 추격 「불가」와 사후 명령 「퇴각」을 고를 수 없습니다",L"추격 불가·퇴각 명령 불가");
    case 4:return step(L"기동이",L"기동");
    case 5:return step(L"공군이",L"공군");
    case 6:return step(L"공성이",L"공성");
    case 7:return step(L"방어가",L"방어");
    case 8:return step(L"파성이",L"파성");
    case 19:return step(L"모든 능력이",L"모든 능력");
    case 9:return less(L"상태이상에 걸리는 기간이",L"짧아집니다",L"길어집니다",L"상태이상 기간");
    case 10:return less(L"혼란에 빠지는 기간이",L"짧아집니다",L"길어집니다",L"혼란 기간");
    case 11:return less(L"저지당하는 기간이",L"짧아집니다",L"길어집니다",L"저지 기간");
    case 12:return less(L"도발당하는 기간이",L"짧아집니다",L"길어집니다",L"도발 기간");
    case 13:return EffectWords{L"사기가 "+num(a)+(v>=0?L"% 덜 떨어집니다":L"% 더 떨어집니다"),std::wstring(L"사기 감소 ")+(v>=0?L"−":L"+")+num(a)+L"%"};
    case 14:return less(L"땅을 점령하는 데 필요한 병사가",shrinks,grows,L"점령 필요 병사");
    case 15:return amount(L"지역담당관이면 턴마다 점령하는 땅이",L"칸",grows,shrinks,L"담당 지역 점령");
    case 16:return amount(L"훈련담당관이면 훈련 효과가",L"%",grows,shrinks,L"훈련 담당 효과");
    case 17:return amount(L"모병담당관이면 모이는 병사가",L"%",grows,shrinks,L"모병 담당 효과");
    case 18:return less(L"등용·탐색에 걸리는 날이",shrinks,grows,L"등용·탐색 일수");
    case 20:return less(L"군량 소비가",shrinks,grows,L"군량 소비");
    case 21:return say(L"상태이상에 걸리지 않습니다",L"상태이상 무효");
    case 22:return say(L"혼란에 빠지지 않습니다",L"혼란 무효");
    case 23:return say(L"저지당하지 않습니다",L"저지 무효");
    case 24:return say(L"도발당하지 않습니다",L"도발 무효");
    case 25:return say(L"불 피해를 받지 않고 화계가 반드시 성공합니다",L"불 피해 무효·화계 필중");
    case 26:return part?less(L"받는 불 피해가",shrinks,grows,L"받는 불 피해"):amount(L"화계 성공률이",L"%",higher,lower,L"화계 성공률");
    case 27:return less(L"함정에서 받는 피해가",shrinks,grows,L"함정 피해");
    case 28:return lean(L"함정과 시설을 더 빨리 짓습니다",L"함정과 시설을 더 늦게 짓습니다",L"건설 속도");
    case 29:return lean(L"단기접전이 더 자주 일어납니다",L"단기접전이 덜 일어납니다",L"단기접전 발생");
    case 30:return amount(L"단기접전에서 주는 피해가",L"%",grows,shrinks,L"단기접전 피해");
    case 31:if(part==1)return say(L"나이가 많으면 단기접전에 강해집니다",L"노장이면 단기접전 우세");
        if(part==2)return say(L"단기접전에 강해집니다",L"단기접전 우세");
        [[fallthrough]];
    case 97:return v>0?EffectWords{L"나이가 많으면 모든 능력이 "+num(a>10?10:a)+L"단계("+num((a>10?10:a)*5)+L"%) 이상 오릅니다",L"노장이면 모든 능력 +"+num(a>10?10:a)+L"단계 이상"}:
        EffectWords{L"나이가 많아서 오르는 능력이 "+num(a>10?10:a)+L"단계 줄어듭니다",L"노장 능력 보너스 −"+num(a>10?10:a)+L"단계"};
    case 32:return amount(L"수송 부대를 이끌면 나르는 양이",L"%",grows,shrinks,L"수송량");
    case 33:return amount(L"지역담당관이면 개발이",L"%",L"더 오릅니다",L"덜 오릅니다",L"담당 지역 개발");
    case 34:return amount(L"지역담당관이면 치안이",L"%",L"더 오릅니다",L"덜 오릅니다",L"담당 지역 치안");
    case 35:return amount(L"지역담당관이면 인구가",L"%",L"더 늘어납니다",L"덜 늘어납니다",L"담당 지역 인구");
    case 36:return amount(L"지역담당관이면 금 수입이",L"%",grows,shrinks,L"담당 지역 금 수입");
    case 37:return amount(L"지역담당관이면 군량 수입이",L"%",grows,shrinks,L"담당 지역 군량 수입");
    case 38:return amount(L"지역담당관이면 늘어나는 병사가",L"%",grows,shrinks,L"담당 지역 병사 증가");
    case 39:return less(L"지역담당관이면 드는 비용이",shrinks,grows,L"담당 지역 비용");
    case 43:return amount(L"소속 거점의 내구 회복량이",L"%",grows,shrinks,L"거점 내구 회복");
    case 44:return amount(L"소속 도시의 부상병과 다친 무장 회복량이",L"%",grows,shrinks,L"도시 부상 회복");
    case 45:return amount(L"소속 도시에 속한 모든 지역의 개발이",L"%",L"더 오릅니다",L"덜 오릅니다",L"도시 전체 개발");
    case 46:return less(L"봉록이",shrinks,grows,L"봉록");
    case 47:return part?less(L"병에 걸릴 확률이",lower,higher,L"병 확률"):less(L"싸우다 다칠 확률이",lower,higher,L"부상 확률");
    case 48:return amount(L"군주와 주의가 같으면 턴마다 주의 경험이",L"",rises,falls,L"같은 주의면 주의 경험");
    case 49:return say(L"석병팔진을 지을 수 있습니다",L"석병팔진 건설 가능");
    case 50:return say(L"제안에 자주 나옵니다",L"제안에 자주 등장");
    case 51:return say(L"적의 ZOC를 무시하고 움직입니다",L"ZOC 무시");
    case 52:return say(L"독에 걸리지 않습니다",L"독 면역");
    case 53:return say(L"무장이 부상·전사하지 않습니다",L"부상·전사 없음");
    case 54:return say(L"무장이 포로가 되지 않습니다",L"포로 안 됨");
    case 55:return say(L"포위 효과를 받지 않습니다",L"포위 무효");
    case 56:return say(L"불 외의 피해는 절반만 받지만 불 피해는 3배로 받습니다",L"불 외 피해 절반·불 피해 3배");
    case 57:return amount(L"적 무장을 포로로 잡을 확률이",L"%",higher,lower,L"포로 확률");
    case 62:return amount(v>=0?L"턴을 시작할 때 부상병이":L"턴을 시작할 때 부상병 회복이",L"%",L"회복됩니다",shrinks,L"턴 시작 부상병 회복");
    case 63:return lean(L"등용과 탐색이 더 잘 됩니다",L"등용과 탐색이 덜 됩니다",L"등용·탐색");
    case 64:return lean(L"외교가 더 잘 됩니다",L"외교가 덜 됩니다",L"외교");
    case 65:return amount(L"계략을 쓸 때 지력이",L"%",rises,falls,L"계략 때 지력");
    case 66:return say(L"소속 도시에 도적이 나타나지 않습니다",L"소속 도시 도적 없음");
    case 67:return EffectWords{L"소속 도시에 재해가 없고 풍작이 잘 듭니다",L"소속 도시 재해 없음·풍작"};
    case 68:return amount(L"소속 도시가 공격받으면 반격 피해가",L"%",grows,shrinks,L"도시 반격 피해");
    case 70:return less(L"태수로 있는 거점의 군량 소비가",shrinks,grows,L"거점 군량 소비");
    case 71:return amount(L"소속 도시의 금 수입이",L"",grows,shrinks,L"도시 금 수입");
    case 72:return amount(L"소속 도시의 군량 수입이",L"",grows,shrinks,L"도시 군량 수입");
    case 74:return amount(L"소속 도시에 속한 모든 지역의 치안이",L"%",L"더 오릅니다",L"덜 오릅니다",L"도시 전체 치안");
    case 75:return amount(L"얻는 능력 경험이",L"%",grows,shrinks,L"능력 경험");
    case 76:return amount(L"얻는 주의 경험이",L"%",grows,shrinks,L"주의 경험");
    case 77:return amount(L"지휘할 수 있는 병사가",L"명",grows,shrinks,L"지휘 병사");
    case 79:return amount(L"사기가",L"",rises,falls,L"사기");
    case 80:return amount(L"턴을 시작할 때 사기가",L"",rises,falls,L"턴 시작 사기");
    case 81:return say(L"적 함정의 범위에 들어가면 함정을 해제합니다",L"함정 해제");
    case 82:return amount(L"적 무장을 다치게 하거나 전사시킬 확률이",L"%",higher,lower,L"적 부상·전사 확률");
    case 83:case 84:case 85:case 86:case 87:{
        static const wchar_t *const tribe[5]={L"오환족",L"선비족",L"강족",L"산월족",L"남만족"};
        return EffectWords{std::wstring(L"소속 도시에 ")+tribe[e-83]+L"이 나타나지 않고 계략 「매복지독」으로 "+tribe[e-83]+L"을 부릅니다",std::wstring(tribe[e-83])+L" 미출현·호출"};}
    case 94:return lean(L"수송 부대를 이끌면 기동이 오릅니다",L"수송 부대를 이끌면 기동이 떨어집니다",L"수송 기동");
    case 95:return amount(L"턴을 시작할 때 그 지역의 치안이",L"",L"떨어집니다",L"오릅니다",L"턴 시작 지역 치안 감소");
    case 96:return say(L"병참이 끊겨도 상태이상에 걸리지 않습니다",L"병참 끊겨도 상태이상 없음");
    case 98:if(part)return say(L"상태이상 전법이 반드시 성공하고 적 함정의 범위에 들어가면 함정을 해제합니다",L"상태이상 전법 필중·함정 해제");
        return EffectWords{L"적에게 거는 상태이상 기간이 "+num(a)+(v>=0?L"% 짧아집니다":L"% 길어집니다"),std::wstring(L"거는 상태이상 기간 ")+(v>=0?L"−":L"+")+num(a)+L"%"};
    case 99:return less(L"쓰는 상태이상 전법의 성공 확률이",lower,higher,L"상태이상 전법 성공률");
    case 100:return say(L"지역담당관이면 다른 세력이 그 지역을 회유하지 못합니다",L"담당 지역 회유 막음");
    case 101:return say(L"태수로 있는 거점의 무장은 충성이 저절로 떨어지지 않습니다",L"거점 무장 충성 유지");
    case 102:return say(L"지나가는 칸의 불을 끕니다",L"이동하며 불을 끔");
    case 103:return amount(L"건물에 주는 피해가",L"%",grows,shrinks,L"건물 피해");
    case 106:return say(L"체력이 충분하면 둘레 3칸 안 아군의 단기접전을 대신합니다",L"둘레 아군 단기접전 대행");
    case 107:return say(L"태수로 있는 거점의 포로가 도망가지 못합니다",L"거점 포로 도망 막음");
    case 108:return lean(L"연계에 더 자주 끼어듭니다",L"연계에 덜 끼어듭니다",L"연계 참가");
    case 109:return amount(L"적 부대를 격파할 때 얻는 금이",L"",grows,shrinks,L"격파하면 금");
    case 110:return amount(L"적 부대를 격파할 때 얻는 군량이",L"",grows,shrinks,L"격파하면 군량");
    case 111:return amount(L"교전에서 죽지 않고 부상병이 되는 비율이",L"%",grows,shrinks,L"부상병 비율");
    case 112:return less(L"군사시설에서 받는 피해가",shrinks,grows,L"군사시설 피해");
    case 113:return amount(L"교역으로 오르는 우호가",L"",grows,shrinks,L"교역 우호");
    case 114:return lean(L"교역에 걸리는 날이 줄어듭니다",L"교역에 걸리는 날이 늘어납니다",L"교역 단축");
    case 115:return say(L"「위보」에 걸리지 않습니다",L"「위보」 무효");
    case 116:{EffectWords w=step(L"「위보」에 걸려 있으면 기동이",L"「위보」 때 기동");return w;}
    case 117:return say(L"「위보」 상태가 풀립니다",L"「위보」 해제");
    case 118:return amount(L"「위보」 성공 확률이",L"%",higher,lower,L"「위보」 성공률");
    case 119:return less(L"첩보 비용이",shrinks,grows,L"첩보 비용");
    case 120:return amount(L"정찰 성공 확률이",L"%",higher,lower,L"정찰 성공률");
    case 122:return amount(L"얻는 공로가",L"%",grows,shrinks,L"공로");
    case 123:return lean(L"지역담당관이면 명승 효과가 오릅니다",L"지역담당관이면 명승 효과가 떨어집니다",L"담당 지역 명승");
    case 124:return amount(L"적의 군사시설을 부술 때 얻는 금이",L"",grows,shrinks,L"군사시설 파괴하면 금");
    case 125:return say(L"지역담당관이면 적 부대 때문에 개발이 떨어지지 않습니다",L"담당 지역 개발 보호");
    case 126:return say(L"지역담당관을 여럿 맡아도 능력이 떨어지지 않습니다",L"담당관 겸임 불이익 없음");
    default:break;
    }
    return {};
}
// ---- the verdict of one effect with this trait's conditions
enum class Fit : uint8_t {Empty,Works,Always,Never};   // Always = it works, but the condition / range of the trait does nothing for it
struct EffectFit {Fit fit;bool own,range,event;const wchar_t *why;};   // own: the holder (conditional unless Always), range: the units of condition 1
// Conditions 39 / 40 (25A880, the end of a unit): the value of BOTH effect boxes goes to morale whatever effect they name. 0 = nobody, 1 = the
// holder, 2 = the friends around (40 with condition 2 = 11, traits 27 and 170 only).
inline unsigned rout_morale(const TraitView &t,unsigned slot) {
    const int v=effect_value(slot?t.v2:t.v1);
    if(!rout_condition(t.c1) || !(slot?t.e2:t.e1) || !v || (new_trait(t.id) && !t.e1))return 0;
    if(t.c1==39 || v<0 || t.c2==1)return 1;
    return t.c2==11 && (trait_base(t.id)==27 || trait_base(t.id)==170)?2:0;
}
inline EffectFit effect_fit(const TraitView &t,unsigned slot) {
    const unsigned e=slot?t.e2:t.e1;const int v=effect_value(slot?t.v2:t.v1);
    if(!e)return {Fit::Empty,false,false,false,nullptr};
    const auto never=[](const wchar_t *why) {return EffectFit{Fit::Never,false,false,false,why};};
    const auto works=[](bool own,bool range,bool event=false) {return EffectFit{Fit::Works,own,range,event,nullptr};};
    const auto always=[](const wchar_t *why) {return EffectFit{Fit::Always,true,false,false,why};};
    const Reach r=effect_reach(e);
    if(new_trait(t.id) && !t.e1)return never(L"새 개성은 「효과」가 비어 있으면 켜지지 않습니다. 「효과」부터 채우세요.");
    if(e==52)return trait_base(t.id)==77?EffectFit{Fit::Works,true,false,false,nullptr}:never(L"원작이 개성 「해독」의 번호만 확인합니다.");
    if(marker_effect(e))return never(L"원작에 이 표식을 읽는 곳이 없습니다.");
    if(r==Reach::None)return never(L"원작에 이 효과를 읽는 곳이 없습니다.");
    if(switch_effect(e)?v<1:v==0)return never(switch_effect(e)?L"값을 1로 두어야 켜집니다.":L"수치가 0입니다.");
    if(rout_condition(t.c1)) {
        if(r!=Reach::Rout) {   // the effect itself is only there where it always is; its value moves morale
            TraitView h=t;h.c1=h.c2=0;
            const wchar_t *const why=L"효과 대신 값만큼 사기가 바뀝니다. 「사기 증감」을 고르세요.";
            return effect_fit(h,slot).fit==Fit::Works?always(why):never(why);
        }
        if(const unsigned m=rout_morale(t,slot))return works(m==1,m==2,true);
        if(t.c2==11)return never(L"둘레 아군의 사기는 「시상」·「대담」만 올립니다. 「그리고」를 「일반 부대」로 두세요.");
        return never(L"「그리고」를 「일반 부대」로 두어야 합니다.");
    }
    if(r==Reach::Rout)return never(L"「아군이 무너지면」이나 「적을 격파하면」 조건에서만 바뀝니다.");
    const bool range=range_condition(t.c1),self=t.self==-1,open=open_condition(t.c1) && open_condition(t.c2);
    const wchar_t *const clash=t.c1==30?nullptr:condition_conflict(t);
    const wchar_t *stop=nullptr;   // why the conditions let nobody through
    if(!t.c1)stop=new_trait(t.id)?L"「언제」가 비어 있습니다. 조건을 고르세요.":L"「언제」가 비어 있습니다. 조건을 고르거나 「늘 받음」을 누르세요.";
    else if(t.c1==30)stop=!t.lasting?L"「공격받으면」은 원작에서 1일 지속으로 만든 개성에서만 이어집니다.":t.self==12?nullptr:L"「공격받으면」은 「1일 지속」을 눌러야 이어집니다.";
    else if(clash)stop=clash;
    else if(!t.c2)stop=range?L"「받는 부대」가 비어 있습니다. 「일반 부대」를 고르세요.":L"「그리고」가 비어 있습니다. 「일반 부대」를 고르세요.";
    const wchar_t *const only_self=L"이 효과는 둘레 부대에 주지 못하고 늘 본인에게만 붙습니다.",*const no_condition=L"이 효과에는 조건이 걸리지 않아 늘 적용됩니다.";
    switch(r) {
    case Reach::Person:
        if((e==106 && t.c1==9) || (e==96 && t.c1==4) || open)return EffectFit{Fit::Works,true,false,false,nullptr};
        return always(range?only_self:no_condition);
    case Reach::Armor:
        if(!self)return never(new_trait(t.id)?L"「언제」를 「없음」으로 두어야 작동합니다.":L"「늘 받음」을 눌러야 작동합니다.");
        return open?works(true,false):always(range?only_self:no_condition);
    case Reach::Captive:
        if(self && t.c1==9)return works(true,true);
        if(self)return open?works(true,false):always(range?only_self:no_condition);
        if(t.c1!=9)return never(new_trait(t.id)?L"「언제」를 「없음」이나 「둘레 아군 부대에게」로 두어야 합니다.":L"「늘 받음」을 누르거나 「둘레 아군 부대에게」를 골라야 합니다.");
        return works(false,true);
    case Reach::Wound:
        if(t.c1==9)return works(false,true);
        if((range && t.c1!=38) || t.c1==31 || t.c1==32)return never(L"이 조건에서는 아무도 지키지 못합니다.");
        return open?works(true,false):always(t.c1==38?only_self:no_condition);
    case Reach::Cure:
        if(!range)return never(L"본인 부대는 풀지 못합니다. 「둘레 부대에게」 조건을 고르세요.");
        return stop?never(stop):works(false,true);
    case Reach::Zoc:
        if(range)return never(L"둘레 부대에는 줄 수 없습니다.");
        if(!t.c1)return never(L"늘 무시하게 하려면 「언제」는 「모든 부대」, 「그리고」는 「일반 부대」로 두세요.");
        return stop?never(stop):works(true,false,t.c1==30);
    case Reach::Own:
        if(self)return open?works(true,false):always(range?only_self:L"「늘 받음」이라 조건을 보지 않습니다.");
        if(range)return never(L"둘레 부대에는 줄 수 없습니다.");
        return stop?never(stop):works(true,false,t.c1==30);
    default:break;   // Army and the conditional half of Mixed
    }
    if(self) {
        if(range && !stop)return works(true,true);
        return open?works(true,false):always(range?stop:L"「늘 받음」이라 조건을 보지 않습니다.");
    }
    if(stop)return never(stop);
    return works(!range,range,t.c1==30);
}
// Traits the original handles by id with an empty effect slot (황건 79, 경관 82, 진압 83, 미명 89, 악명 90, 조정 100, 방자 101, 보좌 102,
// 자비 103, 난폭 104, 비계 131, 취차 137): their in-game text is never replaced.
inline bool id_coded_trait(unsigned number) {const unsigned id=trait_base(number);return id==79 || id==82 || id==83 || id==89 || id==90 || (id>=100 && id<=104) || id==131 || id==137;}
// 「…오릅니다」 → 「…오르고」 (「(세기 30)」 stays behind it).
inline std::wstring joined(const std::wstring &full) {
    static const wchar_t *const ends[][2]={{L"릅니다",L"르고"},{L"립니다",L"리고"},{L"집니다",L"지고"},{L"납니다",L"나고"},{L"듭니다",L"들고"},{L"습니다",L"고"},{L"합니다",L"하고"},
        {L"됩니다",L"되고"},{L"옵니다",L"오고"},{L"입니다",L"이고"},{L"킵니다",L"키고"},{L"끕니다",L"끄고"}};
    const size_t paren=full.rfind(L'('),stop=!full.empty() && full.back()==L')' && paren!=std::wstring::npos?paren:full.size();
    for(const auto &e:ends)if(stop>=wcslen(e[0]) && full.compare(stop-wcslen(e[0]),wcslen(e[0]),e[0])==0)return full.substr(0,stop-wcslen(e[0]))+e[1]+full.substr(stop);
    return full+L".";
}
// 「퇴각 중이고 병사가 3000명 이하이면」 of the state conditions of a trait whose condition 1 is not a range.
inline std::wstring when_words(const TraitView &t,bool brief=false,bool more=false) {   // more: another condition follows
    unsigned c1=t.c1==41?25:t.c1,c2=t.c2==41?25:t.c2;int v1=t.cv1;
    const auto quiet=[](unsigned c) {return open_condition(c) || c==37;};
    if(c1==c2) {if(c1==20 && t.cv2<v1)v1=t.cv2;c2=0;}
    if(c1==17 && c2==15)c1=15,c2=0;else if(c1==15 && c2==17)c2=0;   // 숲·밀림 is part of the wider condition
    if(ground_condition(c1) && c1!=14 && c2==19)c2=0;else if(ground_condition(c2) && c2!=14 && c1==19)c1=0;
    const auto words=[&](unsigned c,int v) {
        CondWords w=condition_words(c,v,c1==2 || c1==3 || c1==23 || c1==24?1u:3u);
        if(brief && c==16)w={L"산지에 있으면",L"산지에 있고",L""};
        if(brief && c==17)w={L"숲·습지·강에 있으면",L"숲·습지·강에 있고",L""};
        if(brief && c==31)w={L"둘레에 아군이 많으면",L"둘레에 아군이 많고",L""};
        if(brief && c==32)w={L"둘레에 적이 많으면",L"둘레에 적이 많고",L""};
        return w;
    };
    if(quiet(c1) && quiet(c2))return {};
    const CondWords last=quiet(c2)?words(c1,v1):words(c2,t.cv2);
    const std::wstring end=more?last.also:last.when;
    return quiet(c1) || quiet(c2)?end:words(c1,v1).also+L" "+end;
}
// Who the range condition reaches: 「둘레 3칸 안의 퇴각 중인 다른 아군 부대」, 「둘레 3칸 안의 다른 아군 부대 가운데 포위된 부대」.
inline std::wstring range_words(const TraitView &t,bool brief,bool with_own) {
    const unsigned radius=trait_radius(t.id,t.c1,t.cv1),c=t.c2;
    const std::wstring place=radius==1?std::wstring(L"바로 옆 "):L"둘레 "+num(radius)+(brief?L"칸 ":L"칸 안의 ");
    const bool other=!with_own && (t.c1==2 || t.c1==9 || t.c1==21 || t.c1==23);
    std::wstring who=other?L"다른 ":L"";
    switch(t.c1) {
    case 3:case 10:who+=L"적 부대";break;
    case 21:case 23:who+=L"남성 아군 부대";break;
    case 22:case 24:who+=L"남성 적 부대";break;
    case 38:who+=L"이민족 적 부대";break;
    default:who+=L"아군 부대";break;
    }
    if(open_condition(c) || c==37)return place+who;
    if(brief && (c==31 || c==32))return place+who+(c==31?L" 중 둘레에 아군이 많은 부대":L" 중 둘레에 적이 많은 부대");
    const std::wstring among=brief?L" 중 ":L" 가운데 ";
    if(c==13)return place+who+among+L"수송 부대";
    const CondWords w=condition_words(c,t.cv2,radius);
    if(range_condition(c) || c==31 || c==32)return place+who+among+w.which+L" 부대";   // it has a 「둘레」 of its own
    return place+w.which+L" "+who;
}
// 「공성이 4단계(20%) 오릅니다」 + 「파성이 4단계(20%) 오릅니다」 → 「공성과 파성이 4단계(20%) 오릅니다」.
inline bool ability_effect(unsigned e) {return e>=4 && e<=8;}
// Effects that open with a condition of their own (「나이가 많으면 …」): the trait's condition before them ends in 이고.
inline bool own_when(unsigned e) {return e==31 || e==94 || e==97 || e==116;}
struct TraitClause {std::wstring head,full,brief;};   // head + effects joined; the same head = one sentence
// The working part of a trait, one clause per effect half. With nothing that works the list is empty.
inline unsigned trait_clauses(const TraitView &t,bool brief,TraitClause (&out)[6]) {
    unsigned n=0;
    const auto add=[&](const std::wstring &head,const EffectWords &w) {if(n<6 && !w.full.empty())out[n++]={head,w.full,w.brief};};
    const EffectFit fits[2]={effect_fit(t,0),effect_fit(t,1)};
    bool conditional=false;
    std::wstring base_head;
    {   // 「자기 부대와 태수로 있는 거점은」 only where every working effect has it
        bool all=true,any=false;
        for(unsigned k=0;k<2;++k)if(fits[k].fit!=Fit::Empty) {any=true;all=all && fits[k].fit==Fit::Works && fits[k].own && base_effect(k?t.e2:t.e1);}
        if(any && all && t.self==-1 && open_condition(t.c1) && !brief)base_head=L"자기 부대와 태수로 있는 거점은 ";
    }
    if(rout_condition(t.c1))for(unsigned who=1;who<=2;++who) {
        int sum=0;for(unsigned k=0;k<2;++k)if(rout_morale(t,k)==who)sum+=effect_value(k?t.v2:t.v1);
        if(!sum)continue;
        std::wstring head=brief?(t.c1==39?L"둘레에서 아군이 무너지면 ":L"둘레에서 적을 격파하면 "):t.c1==39?L"둘레 3칸 안에서 아군 부대가 무너지면 ":L"둘레 3칸 안에서 아군이 적 부대를 격파하면 ";
        if(who==2)head+=brief?L"둘레의 다른 아군 ":L"그 둘레의 다른 아군 부대는 ";
        add(head,effect_words(79,sum));conditional=true;
    }
    bool told[2]={};   // the always half already said beside the other one
    for(unsigned k=0;k<2;++k) {
        const unsigned e=k?t.e2:t.e1;const int v=k?t.v2:t.v1;const EffectFit &f=fits[k];const Reach r=effect_reach(e);
        if(f.fit!=Fit::Works || rout_condition(t.c1))continue;
        std::wstring head;
        if(f.range) {
            if(t.c1>=21 && t.c1<=24)head=brief?L"여성이 이끌면 ":L"이 무장이 여성이면 ";
            TraitView shown=t;if(r==Reach::Captive || r==Reach::Wound)shown.c2=1;   // their readers do not look at condition 2
            head+=(f.own?L"자기 부대와 ":L"")+range_words(shown,brief,f.own)+(brief?L" ":L"는 ");
        } else if(f.event)head=own_when(e)?L"공격받은 지 하루 안이고 ":L"공격받으면 하루 동안 ";
        else if(r==Reach::Person || r==Reach::Captive || r==Reach::Wound || r==Reach::Armor || (t.self==-1 && r!=Reach::Zoc) || e==52)head=base_head;
        else {const std::wstring w=when_words(t,brief,own_when(e));if(!w.empty())head=w+L" ";}
        const bool plain=head.empty() || head==base_head;
        conditional=conditional || !plain;
        if(plain && e==98) {add(head,effect_words(e,v,1));told[k]=true;}
        const unsigned prev=k?t.e1:0;
        if(k && n && fits[0].fit==Fit::Works && ability_effect(e) && ability_effect(prev) && e!=prev && effect_value(t.v1)==effect_value(t.v2) && out[n-1].head==head && !brief) {
            static const wchar_t *const both[5]={L"기동과 ",L"공군과 ",L"공성과 ",L"방어와 ",L"파성과 "};
            out[n-1].full=both[prev-4]+effect_words(e,v).full;
        } else add(head,effect_words(e,v));
        if(plain && e==31) {add(head,effect_words(e,v,v>0?2u:1u));told[k]=true;}
    }
    for(unsigned k=0;k<2;++k) {
        const unsigned e=k?t.e2:t.e1;const int v=k?t.v2:t.v1;const EffectFit &f=fits[k];
        const bool mixed=effect_reach(e)==Reach::Mixed && f.fit!=Fit::Empty && v!=0 && !told[k];
        const bool apart=conditional || f.fit==Fit::Always || (mixed && f.fit==Fit::Never);
        const std::wstring head=apart?std::wstring(brief?L"늘 ":L"조건과 상관없이 늘 "):base_head;
        if(f.fit==Fit::Always)add(head,effect_words(e,v));
        if(mixed)add(head,effect_words(e,v,f.fit==Fit::Always && e==31 && v>0?2u:1u));
    }
    return n;
}
// 「(함선·병기·수송 부대 제외)」 where a condition of the working part leaves them out.
inline std::wstring left_out(const TraitView &t) {
    bool any=false;
    for(unsigned k=0;k<2;++k) {
        const EffectFit f=effect_fit(t,k);const Reach r=effect_reach(k?t.e2:t.e1);
        any=any || (f.fit==Fit::Works && !f.event && !(f.own && t.self==-1 && !f.range && r!=Reach::Zoc) && r!=Reach::Person && r!=Reach::Captive && r!=Reach::Wound && r!=Reach::Armor);
    }
    if(!any)return {};
    if(t.c1==37 || t.c2==37 || t.c1==41 || t.c2==41)return t.c1==14 || t.c2==14?std::wstring():std::wstring(L"함선·병기·수송 부대 제외");
    return {};
}
// The working part in plain sentences: the editor's text box and 「표에서 고치기」.
inline std::wstring trait_sentence(const TraitView &t) {
    if(!t.e1 && !t.e2 && t.forms && !id_coded_trait(t.id))return t.ship?L"이 개성의 무장이 대장인 부대는 물에서 정한 배를 탑니다. 능력을 바꾸는 효과는 없습니다.":L"이 개성의 무장이 대장인 부대는 정한 진형을 씁니다. 능력을 바꾸는 효과는 없습니다.";
    if(!t.e1 && !t.e2)
        return id_coded_trait(t.id)?std::wstring(L"원작이 이 개성의 번호를 보고 효과를 따로 줍니다. 그 효과는 이 편집기로 바꿀 수 없습니다."):std::wstring(L"아직 효과가 없습니다. 아래에서 효과를 고르세요.");
    TraitClause c[6];const unsigned n=trait_clauses(t,false,c);
    if(!n)return L"지금 조합으로는 아무 효과도 나지 않습니다.";
    std::wstring s;
    const std::wstring out=left_out(t);
    for(unsigned i=0;i<n;++i) {
        const bool first=i==0 || c[i].head!=c[i-1].head,last=i+1==n || c[i+1].head!=c[i].head;
        if(first)s+=(s.empty()?L"":L" ")+c[i].head;
        s+=last?c[i].full:joined(c[i].full)+L" ";
        if(last) {if(!out.empty() && c[i].head.compare(0,4,L"조건과 ")!=0)s+=L"("+out+L")";s+=L".";}
    }
    if(t.self==12 && t.lasting && t.c1!=30 && !range_condition(t.c1) && !open_condition(t.c1) && (effect_fit(t,0).fit==Fit::Works || effect_fit(t,1).fit==Fit::Works))s+=L" 한 번 걸리면 하루 동안 이어집니다.";
    if(id_coded_trait(t.id))s+=L" 원작이 이 번호로 따로 주는 효과도 있습니다.";
    return s;
}
// 「조합 불가」 with the reason, one line per effect; empty = everything set does what the boxes say.
inline std::wstring trait_problems(const TraitView &t) {
    if(new_trait(t.id) && !t.e1 && t.forms)return {};   // light_form_trait
    if(new_trait(t.id) && !t.e1)return L"효과가 없는 새 개성은 게임에서 없는 개성이 됩니다. 효과를 하나 고르세요.";   // 235C10
    std::wstring s;const EffectFit a=effect_fit(t,0),b=effect_fit(t,1);
    const auto bad=[](const EffectFit &f) {return f.fit==Fit::Never || f.fit==Fit::Always;};
    const auto line=[](const std::wstring &what,const EffectFit &f) {return L"조합 불가 · "+what+L": "+f.why;};
    if(bad(a) && bad(b) && a.why==b.why)return line(L"두 효과 모두",a);
    if(bad(a))s=line(effect_label(t.e1),a);
    if(bad(b))s+=(s.empty()?L"":L"\n")+line(effect_label(t.e2),b);
    return s;
}
// The in-game description: at most `limit` characters of whole phrases (the game draws it with its own font, so no 「…」).
inline std::wstring trait_brief(const TraitView &t,size_t limit=50) {
    TraitClause c[6];const unsigned n=trait_clauses(t,true,c);
    if(!n)return L"효과 없음";
    const auto build=[&](unsigned count,bool plain) {
        std::wstring s;
        for(unsigned i=0;i<count;++i) {
            const bool first=i==0 || c[i].head!=c[i-1].head;
            std::wstring head=c[i].head;
            if(plain && head.compare(0,3,L"둘레 ")==0)head=head.substr(3);
            s+=first?(s.empty()?L"":L". ")+head+c[i].brief:L", "+c[i].brief;
        }
        return s;
    };
    const std::wstring out=left_out(t).empty()?std::wstring():std::wstring(L"(함선, 병기 외)");
    for(unsigned count=n;count;--count) {
        const std::wstring s=build(count,false);
        if(s.size()+out.size()<=limit)return s+out;
        if(s.size()<=limit)return s;
        const std::wstring p=build(count,true);if(p.size()<=limit)return p;
    }
    // The condition itself is too long: say that there is one, and still who gets the effect.
    std::wstring head;
    if(!c[0].head.empty()) {
        TraitView any=t;any.c2=36;
        head=range_condition(t.c1)?L"조건이 맞는 "+range_words(any,true,false)+L" ":std::wstring(L"조건이 맞으면 ");
    }
    if(head.size()+c[0].brief.size()<=limit)return head+c[0].brief;
    return L"조건이 맞으면 "+c[0].brief.substr(0,limit>8?limit-8:0);
}
// ---- the pickers of the trait page. slot 0 = 「언제」 (condition 1), 1 = the row under it (condition 2).
inline std::wstring condition_label(unsigned c,unsigned slot,bool range) {
    switch(c) {
    case 0:return L"없음";
    case 1:return L"일반 부대 (수송 부대 제외)";
    case 11:return L"부대이면 모두";
    case 13:return slot && range?L"수송 부대만":L"수송 부대이면";
    case 36:return L"모든 부대";
    case 37:return L"함선·병기·수송 부대 제외";
    case 30:return L"공격받으면";
    case 39:return L"둘레에서 아군이 무너지면";
    case 40:return L"둘레에서 적을 격파하면";
    case 41:return slot && range?L"퇴각 중인 부대 (병기 제외)":L"퇴각 중이면 (병기 제외)";
    case 16:return slot && range?L"산지에 있는 부대":L"산지에 있으면";
    case 17:return slot && range?L"숲·습지·강에 있는 부대":L"숲·습지·강에 있으면";
    case 20:return slot && range?L"병사가 적은 부대":L"병사가 정한 수 이하이면";
    case 31:return slot && range?L"둘레에 아군이 많은 부대":L"둘레에 아군이 많으면";
    case 32:return slot && range?L"둘레에 적이 많은 부대":L"둘레에 적이 많으면";
    default:break;
    }
    if(range_condition(c)) {
        static const wchar_t *const who[]={L"옆 아군",L"옆 적",L"둘레 아군",L"둘레 적",L"둘레 남성 아군",L"둘레 남성 적",L"옆 남성 아군",L"옆 남성 적",L"둘레 이민족 적"};
        const unsigned i=c<=3?c-2:c<=10?c-7:c<=24?c-17:8;
        return std::wstring(who[i])+(slot==0?L" 부대에게":range?L"이 있는 부대":L"이 있으면");
    }
    const CondWords w=condition_words(c,0);
    if(!w.when.empty())return slot && range?w.which+L" 부대":w.when;
    const wchar_t *n=trait_condition(c);return n?std::wstring(n):L"조건 "+num(c);
}
// Can this kind in this field (0 / 2 condition, 5 / 7 effect) work beside what the other boxes hold? Boxes that are still empty and the 자기 부대
// buttons do not count against it: some setting of them is enough (the page then says which one to press).
inline bool kind_fits(TraitView t,unsigned f,unsigned k) {
    if(f==0)t.c1=k;else if(f==2)t.c2=k;else if(f==5) {t.e1=k;t.e2=0;t.v1=1;}else {t.e1=k;t.e2=0;t.v1=1;}   // an effect is judged alone
    if(f<4 && k==20)(f?t.cv2:t.cv1)=1000;
    if(t.c1 && !t.c2)t.c2=rout_condition(t.c1)?1:36;
    if(t.c2 && !t.c1)t.c1=36;
    if(!t.e1 && !t.e2)return t.c1==30?new_trait(t.id) || trait_base(t.id)==25:rout_condition(t.c1) || !condition_conflict(t);
    if(!t.e1) {t.e1=t.e2;t.e2=0;}
    t.v1=1;t.v2=1;
    for(int self:{-1,0,12}) {
        t.self=self;t.lasting=trait_base(t.id)==25;t=settled(t);bool good=true;
        for(unsigned n=0;n<2;++n) {const Fit r=effect_fit(t,n).fit;good=good && r!=Fit::Never && r!=Fit::Always;}
        if(good)return true;
    }
    return false;
}
// Kinds the pickers list: the named ones, 124 (it works but the game has no name for it) and what no reader takes but the original data hold.
inline bool listed_kind(bool condition,unsigned k) {return condition?trait_condition(k)!=nullptr:trait_effect(k)!=nullptr || k==52 || k==124 || marker_effect(k);}
// Next kind with a name (0 = none included), for the −/+ of the kind fields.
inline unsigned next_trait_kind(bool condition,unsigned cur,int dir) {
    const unsigned count=condition?42u:127u;
    unsigned k=cur<count?cur:0;
    for(unsigned i=0;i<count;++i) {
        k=dir>0?(k+1)%count:(k+count-1)%count;
        if(!k || (condition?trait_condition(k):trait_effect(k)) || (!condition && k==124))return k;
    }
    return cur;
}
// ---- v7 지역이점 (geo advantage, world +0x85990; San14Library data_formats_game.md 3.35). Effect kinds 1..13 from the 17 original
// descriptions (fixdata table 35): 1 이민족 외교 (value = force 46..50), 2 교역국 교역 (value 1..4), 3 거점 공격 피해 %, 4 내구 회복 %,
// 5 커맨드 일수 감소, 6 주의경험 %, 7 휘하 경험치 %, 8 외교감정 상승 (value = percent of the original amount, 150 = +50 %), 9 자동점령
// 범위 +n, 10 재야·포로 등용 성공률 %, 11 계략 비용 감소 %, 12 봉록 감소 %, 13 충성이 잘 떨어지지 않음.
constexpr unsigned GeoKinds=13;
inline const wchar_t *tribe_name(unsigned force) {static const wchar_t *const t[5]={L"오환",L"선비",L"강",L"산월",L"남만"};return force>=46 && force<=50?t[force-46]:nullptr;}
// A tribe whose 국호 the scenario writes anew (map1224-30: 저족 of 무도 stands on 강) is called by it. The DLL sets the finder; empty = the original name.
inline std::wstring (*tribe_own)(unsigned force)=nullptr;
inline std::wstring tribe_shown(unsigned force) {std::wstring s;if(tribe_own)s=tribe_own(force);if(s.empty())if(const wchar_t *n=tribe_name(force))s=n;return s;}
inline const wchar_t *trade_nation(unsigned v) {static const wchar_t *const t[5]={L"",L"천축국(인도)",L"귀상국(쿠샨)",L"안식국(파르티아)",L"대진국(로마)"};return v>=1 && v<=4?t[v]:nullptr;}
inline const wchar_t *geo_kind(unsigned k) {
    static const wchar_t *const t[GeoKinds+1]={L"없음",L"이민족과 외교",L"교역국과 교역",L"거점 공격 피해",L"내구 회복량",L"커맨드 일수 감소",L"주의경험 획득",
        L"휘하 경험치 획득",L"외교감정 상승",L"자동점령 범위",L"재야·포로 등용",L"계략 비용 감소",L"봉록 감소",L"충성 유지"};
    return k<=GeoKinds?t[k]:nullptr;
}
// Value range per kind: the original values stay inside (교오 46 .. 교만 50, 대진 4, 공장 20, 충지 150, 중평 5, 용간 50 ...).
inline void geo_value_range(unsigned k,int &lo,int &hi) {
    switch(k) {
    case 1:lo=46;hi=50;return;
    case 2:lo=1;hi=4;return;
    case 8:lo=100;hi=255;return;   // u8 field
    case 9:lo=0;hi=20;return;
    case 5:lo=0;hi=10;return;
    case 13:lo=0;hi=0;return;
    default:lo=0;hi=100;return;
    }
}
inline std::wstring geo_effect_text(unsigned k,int v) {
    switch(k) {
    case 1:{const std::wstring n=tribe_shown(static_cast<unsigned>(v));return !n.empty()?std::wstring(L"이민족 세력「")+n+L"」과 외교 가능":L"이민족 세력 #"+num(v)+L"과 외교 가능";}
    case 2:{const wchar_t *n=trade_nation(static_cast<unsigned>(v));return n?std::wstring(n)+L"과 교역 가능":L"교역국 #"+num(v)+L"과 교역 가능";}
    case 3:return L"자신세력 거점의 공격으로 주는 적병사 피해 "+num(v)+L"% 증가";
    case 4:return L"자신세력 거점의 내구 회복량 "+num(v)+L"% 증가";
    case 5:return L"탐색·등용·계략·외교·교역·이동·군정 일수 감소(값 "+num(v)+L", 멀수록 큼)";
    case 6:return L"주의경험 획득량 "+num(v)+L"% 증가";
    case 7:return L"휘하무장 경험치 획득량 "+num(v)+L"% 증가";
    case 8:return v>=100?L"외교감정 상승량 "+num(v-100)+L"% 증가":L"외교감정 상승량 "+num(100-v)+L"% 감소";
    case 9:return L"지역담당관 자동점령 범위 "+num(v)+L" 증가";
    case 10:return L"재야무장·포로 등용 성공률 "+num(v)+L"% 증가";
    case 11:return L"모든 계략 실행 비용 "+num(v)+L"% 감소";
    case 12:return L"휘하무장 봉록 "+num(v)+L"% 감소";
    case 13:return L"휘하무장의 충성이 잘 떨어지지 않음";
    default:return L"";
    }
}
// Short form for one list row (the 「다른 지역이점으로 바꾸기」 picker).
inline std::wstring geo_short(unsigned k,int v) {
    static const wchar_t *const nation[5]={L"",L"천축국",L"귀상국",L"안식국",L"대진국"};
    switch(k) {
    case 1:{const std::wstring n=tribe_shown(static_cast<unsigned>(v));return (n.empty()?std::wstring(L"이민족"):n)+L" 외교";}
    case 2:return std::wstring(v>=1 && v<=4?nation[v]:L"교역국")+L" 교역";
    case 3:return L"공격 피해 +"+num(v)+L"%";
    case 4:return L"내구 회복 +"+num(v)+L"%";
    case 5:return L"커맨드 일수 −"+num(v);
    case 6:return L"주의경험 +"+num(v)+L"%";
    case 7:return L"휘하 경험 +"+num(v)+L"%";
    case 8:return v>=100?L"외교감정 +"+num(v-100)+L"%":L"외교감정 −"+num(100-v)+L"%";
    case 9:return L"자동점령 +"+num(v);
    case 10:return L"등용 +"+num(v)+L"%";
    case 11:return L"계략 비용 −"+num(v)+L"%";
    case 12:return L"봉록 −"+num(v)+L"%";
    case 13:return L"충성 유지";
    default:return L"";
    }
}
inline std::wstring geo_short_pair(unsigned k1,int v1,unsigned k2,int v2) {
    std::wstring a=geo_short(k1,v1);const std::wstring b=geo_short(k2,v2);
    if(!b.empty())a=a.empty()?b:a+L", "+b;
    return a.empty()?std::wstring(L"효과 없음"):a;
}
// Description written into the advantage (+0x2C, 51 characters + terminator), from both effects.
inline std::wstring geo_description(unsigned k1,int v1,unsigned k2,int v2,size_t limit=51) {
    std::wstring s=geo_effect_text(k1,v1);
    const std::wstring b=geo_effect_text(k2,v2);
    if(!b.empty()) {
        if(s.empty())s=b;
        else if(s.size()+2+b.size()<=limit || limit>=200)s+=L", "+b;
        else if(s.size()+3<limit)s+=L", "+b.substr(0,limit-s.size()-2);   // the game's own font draws it: no 「…」
    }
    if(s.size()>limit)s=s.substr(0,limit);
    return s;
}
// Policy name from the runtime policy object (world +0x78D50, name u16 +0x10, the reference editor's memschema).
inline std::wstring policy_name(const World &w,unsigned id) {
    std::wstring out;if(!id || id>MaxPolicy)return L"없음";
    if(uint8_t *p=entry(w,off::PolicyTable,id))for(unsigned i=0;i<6;++i) {wchar_t ch=static_cast<wchar_t>(field<uint16_t>(p,0x10+i*2));if(!ch)break;out+=ch;}
    return out.empty()?L"정책 "+num(id):out;
}
}
}
