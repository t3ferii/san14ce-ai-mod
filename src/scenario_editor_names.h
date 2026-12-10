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
// ---- v7 trait sentences (user 2026-12-03 「원작에서 쓰는 개성 효과를 해석해서 자연어로 잘 표현할 수 없나?」). Sources: San14Library
// rules_combat_effects.md E6 (condition evaluator 27FCB0: slots 27, 29, 30, 33, 35, 39, 40 and 42+ are NULL, so those conditions never
// hold; range radius 3, the condition value for traits 256..355; effect units checked against the wiki) and the original descriptions
// (fixdata table 22 desc: 「자신부대를 제외한 특정범위 내 자신세력부대의 공군상승(함선，병기 외)」 = condition 9 + 37). Units the library
// has not confirmed keep the bare value 「(값 n)」.
inline bool dead_condition(unsigned c) {return c==27 || c==29 || c==30 || c==33 || c==35 || c==39 || c==40 || c>41;}
inline bool range_condition(unsigned c) {return c==2 || c==3 || c==9 || c==10 || c==21 || c==22 || c==23 || c==24 || c==38 || c==39 || c==40;}
inline bool radius_condition(unsigned c) {return c==9 || c==10 || c==21 || c==22 || c==38 || c==39 || c==40;}
inline bool radius_from_value(unsigned id,unsigned c) {return id>=256 && id<=355 && radius_condition(c);}
inline bool condition_uses_value(unsigned id,unsigned c) {return c==20 || c==27 || radius_from_value(id,c);}
inline unsigned trait_radius(unsigned id,unsigned c,int v) {return radius_from_value(id,c) && v>0?static_cast<unsigned>(v):3u;}
// Effects whose value is only a switch (the data holds 1).
inline bool switch_effect(unsigned e) {
    return (e>=21 && e<=25) || e==49 || e==50 || e==51 || e==53 || e==54 || e==55 || e==56 || e==66 || e==81 || e==96 || e==100 || e==101 ||
        e==102 || e==106 || e==107 || e==115 || e==117 || e==125 || e==126 || (e>=83 && e<=93);
}
// Effects on the receiving unit itself (the sentence names the unit before them).
inline bool unit_effect(unsigned e) {
    return (e>=4 && e<=14) || e==19 || e==20 || (e>=21 && e<=28) || e==51 || e==52 || e==55 || e==56 || e==62 || e==79 || e==80 || e==81 ||
        e==94 || e==96 || e==97 || e==98 || e==102 || e==115 || e==116 || e==117;
}
inline std::wstring step_text(int v) {return (v>=0?L"+":L"")+num(v)+L"단계("+(v>=0?L"+":L"")+num(static_cast<long long>(v)*5)+L"%)";}
inline std::wstring less_more(int v,const wchar_t *less,const wchar_t *more) {return v>=0?num(v)+L"% "+less:num(-v)+L"% "+more;}
inline std::wstring effect_phrase(unsigned e,int v) {
    const wchar_t *n=trait_effect(e);
    const std::wstring name=n?std::wstring(n):L"효과 "+num(e)+L"(이름 없음)";
    switch(e) {
    case 4:return L"기동 "+step_text(v);
    case 5:return L"공군 "+step_text(v);
    case 6:return L"공성 "+step_text(v);
    case 7:return L"방어 "+step_text(v);
    case 8:return L"파성 "+step_text(v);
    case 19:return L"모든 능력 "+step_text(v);
    case 9:return L"상태이상 기간 "+less_more(v,L"짧게",L"길게");
    case 10:return L"혼란 기간 "+less_more(v,L"짧게",L"길게");
    case 11:return L"저지 기간 "+less_more(v,L"짧게",L"길게");
    case 12:return L"도발 기간 "+less_more(v,L"짧게",L"길게");
    case 13:return L"사기 감소 "+less_more(v,L"적게",L"많게");
    case 14:return L"점령 범위를 넓히는 데 드는 병사 "+less_more(v,L"적게",L"많게");
    case 15:return L"지역담당관일 때 토지 점령 "+signed_num(v)+L"칸, 포로 시 몸값 증가";
    case 18:return L"등용·탐색 일수 "+less_more(v,L"짧게",L"길게");
    case 20:return L"군량 소비 "+less_more(v,L"적게",L"많게");
    case 21:return L"상태이상에 걸리지 않음";
    case 22:return L"혼란에 걸리지 않음";
    case 23:return L"저지에 걸리지 않음";
    case 24:return L"도발에 걸리지 않음";
    case 25:return L"불 피해를 받지 않고 화계가 반드시 성공";
    case 26:return L"받는 불 피해 감소·화계 성공률 상승 "+num(v)+L"%";
    case 27:return L"함정 피해 "+less_more(v,L"적게",L"많게");
    case 29:return L"단기접전이 일어날 확률 "+signed_num(v)+L"%";
    case 32:return L"수송량 "+signed_num(v)+L"%";
    case 33:return L"지역담당관일 때 개발 "+signed_num(v)+L"%";
    case 43:return L"소속 거점 내구 회복 "+signed_num(v)+L"%";
    case 44:return L"부상병·부상 무장 회복 "+signed_num(v)+L"%";
    case 46:return L"봉록 "+less_more(v,L"적게",L"많게");
    case 47:return L"병·부상 확률 "+less_more(v,L"낮게",L"높게");
    case 48:return L"군주와 주의가 같으면 매 턴 주의 경험 "+signed_num(v);
    case 49:return L"석병팔진을 지을 수 있음";
    case 50:return L"제안에 자주 나옴";
    case 51:return L"ZOC를 무시";
    case 52:return L"독에 걸리지 않음";
    case 53:return L"부상·전사하지 않음";
    case 54:return L"포로가 되지 않음";
    case 55:return L"포위 효과를 받지 않음";
    case 56:return L"불 외의 피해 절반, 불 피해 3배";
    case 57:return L"적 무장을 포로로 잡을 확률 "+signed_num(v)+L"%";
    case 62:return L"턴 시작 때 부상병 "+num(v)+L"% 회복";
    case 66:return L"소속 도시에 도적이 나타나지 않음";
    case 68:return L"도시가 공격받을 때 반격 피해 "+signed_num(v)+L"%";
    case 70:return L"태수인 거점 병사의 군량 소비 "+less_more(v,L"적게",L"많게");
    case 71:return L"소속 도시 수입 때 금 "+signed_num(v);
    case 72:return L"소속 도시 수입 때 군량 "+signed_num(v);
    case 75:return L"얻는 경험 "+signed_num(v)+L"%";
    case 76:return L"주의 경험 "+signed_num(v)+L"%";
    case 77:return L"지휘 병사 "+signed_num(v);
    case 79:return L"사기 "+signed_num(v);
    case 80:return L"턴 시작 때 사기 "+signed_num(v);
    case 81:return L"함정 범위 안이면 함정을 해제";
    case 82:return L"적 무장을 부상·전사시킬 확률 "+signed_num(v)+L"%";
    case 96:return L"병참이 끊겨도 상태이상에 걸리지 않음";
    case 98:return std::wstring(L"상태이상 전법이 반드시 성공하고 그 기간 ")+less_more(v,L"짧게",L"길게")+L", 범위 안 함정 해제";
    case 100:return L"지역담당관일 때 다른 세력의 지역 회유를 막음";
    case 101:return L"태수인 거점 무장의 충성이 저절로 줄지 않음";
    case 102:return L"이동할 곳의 불을 끔";
    case 103:return L"건물에 주는 피해 "+signed_num(v)+L"%";
    case 106:return L"체력이 있으면 단기접전을 대신함";
    case 107:return L"태수인 거점의 포로가 도망가지 않음";
    case 109:return L"적 부대를 격파하면 금 "+signed_num(v);
    case 110:return L"적 부대를 격파하면 군량 "+signed_num(v);
    case 111:return v>=0?L"부상병 비율 "+signed_num(v)+L"% (사망병 감소)":L"부상병 비율 "+num(v)+L"% (사망병 증가)";
    case 112:return L"군사시설 공격으로 받는 피해 "+less_more(v,L"적게",L"많게");
    case 115:return L"「위보」에 걸리지 않음";
    case 117:return L"「위보」 상태를 풂";
    case 125:return L"지역담당관일 때 적 부대 때문에 개발이 줄지 않음";
    case 126:return L"지역담당관을 여럿 맡아도 능력이 떨어지지 않음";
    // Units the library has not confirmed: the plain meaning from the original description, then the stored value.
    case 1:return L"명령 설정에서 적 접근 시 「무시」, 자주 퇴각 「허가」를 고를 수 없음";
    case 2:return L"명령 설정에서 적 접근 시 「공격」, 자주 퇴각 「불가」, 추격 「허가」를 고를 수 없음";
    case 3:return L"명령 설정에서 추격 「불가」, 사후 명령 「퇴각」을 고를 수 없음";
    case 16:return L"훈련담당관일 때 사기가 더 잘 오름(값 "+num(v)+L")";
    case 17:return L"모병담당관일 때 병사가 더 잘 모임(값 "+num(v)+L")";
    case 28:return L"함정·시설을 더 빨리 지음(값 "+num(v)+L")";
    case 30:return L"단기접전에 강함(값 "+num(v)+L")";
    case 31:return L"일정 나이 이상이면 모든 능력이 오르고 단기접전에 강함(값 "+num(v)+L")";
    case 34:return L"지역담당관일 때 치안이 더 잘 오름(값 "+num(v)+L")";
    case 35:return L"지역담당관일 때 인구가 더 잘 늚(값 "+num(v)+L")";
    case 36:return L"지역담당관일 때 금 수입이 더 잘 오름(값 "+num(v)+L")";
    case 37:return L"지역담당관일 때 군량 수입이 더 잘 오름(값 "+num(v)+L")";
    case 38:return L"지역담당관일 때 병사가 더 잘 늚(값 "+num(v)+L")";
    case 39:return L"지역담당관일 때 드는 비용이 줆(값 "+num(v)+L")";
    case 45:return L"소속 도시의 모든 지역 개발이 더 잘 오름(값 "+num(v)+L")";
    case 63:return L"등용·탐색에 유리(값 "+num(v)+L")";
    case 64:return L"외교에 유리(값 "+num(v)+L")";
    case 65:return L"계략에 유리(값 "+num(v)+L")";
    case 67:return L"소속 도시에 재해가 없고 풍작 확률이 오름(값 "+num(v)+L")";
    case 74:return L"소속 도시의 모든 지역 치안이 더 잘 오름(값 "+num(v)+L")";
    case 83:case 84:case 85:case 86:case 87:{
        static const wchar_t *const tribe[5]={L"오환족",L"선비족",L"강족",L"산월족",L"남만족"};
        return std::wstring(L"소속 도시에 ")+tribe[e-83]+L"이 나타나지 않고, 계략 「매복지독」으로 "+tribe[e-83]+L"을 부름";}
    case 88:case 89:case 90:case 91:case 92:case 93:{
        static const wchar_t *const tribe[6]={L"오환",L"선비",L"강",L"산월",L"남만",L"흉노"};
        return std::wstring(L"「")+tribe[e-88]+L"」 이민족 표식";}
    case 94:return L"수송 부대를 이끌 때 기동 증가(값 "+num(v)+L")";
    case 95:return L"턴 시작 때 그 지역 치안 감소(값 "+num(v)+L")";
    case 97:return L"모든 능력 증가(값 "+num(v)+L")";
    case 99:return L"상태이상 전법 성공 확률이 낮아짐(값 "+num(v)+L")";
    case 108:return L"연계에 끼기 쉬움(값 "+num(v)+L")";
    case 113:return L"교역할 때 우호도가 더 오름(값 "+num(v)+L")";
    case 114:return L"교역 일수 단축(값 "+num(v)+L")";
    case 116:return L"「위보」 상태일 때 기동 증가(값 "+num(v)+L")";
    case 118:return L"「위보」 성공 확률 증가(값 "+num(v)+L")";
    case 119:return L"첩보 비용 감소(값 "+num(v)+L")";
    case 120:return L"정찰 성공 확률 증가(값 "+num(v)+L")";
    case 122:return L"공로를 더 많이 얻음(값 "+num(v)+L")";
    case 123:return L"지역담당관일 때 명승 효과가 오름(값 "+num(v)+L")";
    default:break;
    }
    if(switch_effect(e))return v?name:name+L" (값 0: 꺼짐)";
    return name+L" (값 "+num(v)+L")";
}
// Condition of the unit itself (slot 1 of a non-range trait, or either slot as the receiving unit's condition).
inline std::wstring when_phrase(unsigned c,int v) {
    switch(c) {
    case 0:case 1:case 11:case 36:case 37:return L"";
    case 4:return L"병참이 끊겼을 때";
    case 5:return L"상태이상일 때";
    case 6:return L"혼란일 때";
    case 7:return L"저지 상태일 때";
    case 8:return L"도발 상태일 때";
    case 12:return L"병기 진형일 때";
    case 13:return L"수송 부대일 때";
    case 14:return L"대하에 있을 때";
    case 15:return L"숲·밀림에 있을 때";
    case 16:return L"저산·중산·고산·산길에 있을 때";
    case 17:return L"숲·밀림·습지·여울·강에 있을 때";
    case 18:return L"독늪에 있을 때";
    case 19:return L"대하가 아닌 곳에 있을 때";
    case 20:return L"병사가 "+num(v)+L" 이하일 때";
    case 25:case 41:return L"퇴각 중일 때";
    case 26:return L"포위되었을 때(둘레 1칸에 적 부대 2개 이상)";
    case 27:return L"같은 세력 무장 #"+num(v)+L"이 출진했을 때";
    case 28:return L"마을 위에 있을 때";
    case 29:return L"공격할 때";
    case 30:return L"공격받을 때";
    case 31:return L"둘레 3칸에 아군 부대가 3개 이상일 때";
    case 32:return L"둘레 3칸에 적 부대가 3개 이상일 때";
    case 33:return L"함정 범위 안에 있을 때";
    case 34:return L"자기 세력 땅에 있을 때";
    case 35:return L"거대 세력을 상대할 때";
    default:break;
    }
    const wchar_t *n=trait_condition(c);
    return n?std::wstring(L"「")+n+L"」일 때":L"조건 "+num(c)+L"일 때";
}
// Receivers of a range condition. The range is the other cells around the holder (centre excluded, 2ABEC0 in rules_combat_effects
// E6), so the holder's own unit never receives a range effect. Trait +0xB4 is not used here: the library has it only as a gate
// (−1 = always, otherwise checked with a person mask, 2C5B70).
inline std::wstring range_subject(unsigned c,unsigned radius) {
    const std::wstring around=L"둘레 "+num(radius)+L"칸 안 ";
    switch(c) {
    case 2:return L"이웃한 아군 부대";
    case 3:return L"이웃한 적 부대";
    case 9:return L"자기 부대를 뺀 "+around+L"아군 부대";
    case 10:return around+L"적 부대";
    case 21:return L"자기 부대를 뺀 "+around+L"남성 무장 아군 부대";
    case 22:return around+L"남성 무장 적 부대";
    case 23:return L"이웃한 남성 무장 아군 부대";
    case 24:return L"이웃한 남성 무장 적 부대";
    case 38:return around+L"이민족 적 부대";
    default:return L"";
    }
}
// Event conditions 39/40: the event, then the receivers from slot 2 (11 「범위효과 대상」 = the units in range, otherwise the holder's unit).
inline std::wstring event_clause(unsigned c,unsigned radius) {
    return L"둘레 "+num(radius)+(c==39?L"칸 안 아군 부대가 무너지면 ":L"칸 안 적 부대를 격파하면 ");
}
inline bool marker_effect(unsigned e) {return e>=88 && e<=93;}
struct TraitView {unsigned id,c1,c2,e1,e2;int cv1,cv2,self,v1,v2;};
inline TraitView trait_view(uint8_t *t,unsigned id) {
    TraitView v{};v.id=id;
    if(!t)return v;
    v.c1=static_cast<unsigned>(read_trait_field(t,0));v.cv1=read_trait_field(t,1);v.c2=static_cast<unsigned>(read_trait_field(t,2));v.cv2=read_trait_field(t,3);
    v.self=read_trait_field(t,4);v.e1=static_cast<unsigned>(read_trait_field(t,5));v.v1=read_trait_field(t,6);
    v.e2=static_cast<unsigned>(read_trait_field(t,7));v.v2=read_trait_field(t,8);
    return v;
}
// Effects the original descriptions give to 「자신부대와 태수인 거점」 when the trait has no range (통찰·규율·침착·단려·경솔·격분·화신·화공;
// 저지 23 / 11 stay unit-only, 과감·우유).
inline bool base_effect(unsigned e) {return e==9 || e==10 || e==12 || e==21 || e==22 || e==24 || e==25 || e==26;}
// Traits the original handles by id with an empty effect slot (황건 79, 경관 82, 진압 83, 미명 89, 악명 90, 조정 100, 방자 101, 보좌 102,
// 자비 103, 난폭 104, 비계 131, 취차 137): their in-game text is never replaced.
inline bool id_coded_trait(unsigned id) {return id==79 || id==82 || id==83 || id==89 || id==90 || (id>=100 && id<=104) || id==131 || id==137;}
// The editor's sentence (long) or the in-game description (short: at most `limit` characters, cut after the last whole phrase).
inline std::wstring trait_sentence(const TraitView &t,bool short_form=false,size_t limit=50) {
    if(!t.e1 && !t.e2)
        return short_form?std::wstring(L"효과 없음"):std::wstring(L"효과 칸이 비어 있습니다. 원작이 이 개성을 번호로 따로 처리하면(황건·조정 등) 그 효과는 이 편집기로 바꿀 수 없습니다.");
    std::wstring effects,markers;
    bool unit=false,bases=true;
    for(unsigned k=0;k<2;++k) {
        const unsigned e=k?t.e2:t.e1;const int v=k?t.v2:t.v1;if(!e)continue;
        if(marker_effect(e)) {markers+=(markers.empty()?L"":L", ")+effect_phrase(e,v);continue;}
        if(!effects.empty())effects+=L", ";
        effects+=effect_phrase(e,v);unit=unit || unit_effect(e) || base_effect(e);bases=bases && base_effect(e);
    }
    if(effects.empty())effects=markers,markers.clear(),bases=false;
    const bool ships=t.c1==37 || t.c2==37 || t.c1==41;
    std::wstring s;
    if(t.c1==39 || t.c1==40) {
        const unsigned radius=trait_radius(t.id,t.c1,t.cv1);
        s=event_clause(t.c1,radius)+(t.c2==11?L"자기 부대를 뺀 그 범위 아군 부대: ":L"자기 부대: ")+effects;
    } else if(range_condition(t.c1)) {
        s=range_subject(t.c1,trait_radius(t.id,t.c1,t.cv1));
        const std::wstring receiver=when_phrase(t.c2,t.cv2);
        if(!receiver.empty())s+=L"("+receiver+L")";
        s+=L": "+effects;
    } else {
        std::wstring when=when_phrase(t.c1,t.cv1);
        const std::wstring second=when_phrase(t.c2,t.cv2);
        if(!second.empty() && second!=when)when+=(when.empty()?L"":L", ")+second;
        if(!when.empty())s=when+L" ";
        s+=!unit?effects:(bases && when.empty()?L"자기 부대와 태수인 거점: ":L"자기 부대: ")+effects;
    }
    if(ships)s+=L"(함선·병기 외)";
    if(short_form) {   // the game draws this text with its own font, so no 「…」: shorter words first, then cut after the last 「, 」 that fits
        auto erase_all=[&s](const std::wstring &from,const std::wstring &to) {for(size_t p=s.find(from);p!=std::wstring::npos;p=s.find(from,p+to.size()))s.replace(p,from.size(),to);};
        if(s.size()>limit)   // 「+6단계(+30%)」 → 「+6단계」
            for(size_t p=s.find(L"단계(");p!=std::wstring::npos;p=s.find(L"단계(",p+2)) {const size_t q=s.find(L')',p);if(q==std::wstring::npos)break;s.erase(p+2,q-p-1);}
        if(s.size()>limit) {erase_all(L"자기 부대를 뺀 둘레 ",L"");erase_all(L"칸 안 아군 부대",L"칸 안 아군(자신 제외)");erase_all(L"칸 안 남성 무장 아군 부대",L"칸 안 남성 아군(자신 제외)");}
        if(s.size()>limit) {
            erase_all(L"둘레 ",L"");erase_all(L"대하가 아닌 곳에 있을 때",L"대하 외 지형에서");erase_all(L"에 있을 때",L"에서");
            erase_all(L"에 걸리지 않음",L" 무효");erase_all(L"전법이 반드시",L"전법 반드시");
        }
        if(s.size()>limit)   // 「(값 30)」
            for(size_t p=s.find(L"(값 ");p!=std::wstring::npos;p=s.find(L"(값 ",p)) {const size_t q=s.find(L')',p);if(q==std::wstring::npos)break;s.erase(p,q-p+1);}
        if(s.size()>limit)erase_all(L"자기 부대: ",L"");
        if(s.size()>limit) {
            const size_t comma=s.rfind(L", ",limit-1);
            s=comma!=std::wstring::npos && comma>limit/2?s.substr(0,comma):s.substr(0,limit);
        }
        return s;
    }
    s+=L".";
    if(!markers.empty())s+=L" "+markers+L"이 붙습니다(원작 쓰임새 미확인).";
    if(id_coded_trait(t.id))s+=L" 원작이 이 개성 번호로 따로 주는 효과도 있습니다.";
    for(unsigned k=0;k<2;++k) {
        const unsigned c=k?t.c2:t.c1;
        if(c && dead_condition(c)) {const wchar_t *n=trait_condition(c);s+=std::wstring(L" 원작 판정표에 「")+(n?n:L"?")+L"」 조건 칸이 비어 있어, 원작에서도 발동하지 않는 것으로 보입니다.";}
    }
    return s;
}
// Next kind with a game name (0 = none included), for the −/+ of the kind fields.
inline unsigned next_trait_kind(bool condition,unsigned cur,int dir) {
    const unsigned count=condition?42u:127u;
    unsigned k=cur<count?cur:0;
    for(unsigned i=0;i<count;++i) {
        k=dir>0?(k+1)%count:(k+count-1)%count;
        if(!k || (condition?trait_condition(k):trait_effect(k)))return k;
    }
    return cur;
}
// ---- v7 지역이점 (geo advantage, world +0x85990; San14Library data_formats_game.md 3.35). Effect kinds 1..13 from the 17 original
// descriptions (fixdata table 35): 1 이민족 외교 (value = force 46..50), 2 교역국 교역 (value 1..4), 3 거점 공격 피해 %, 4 내구 회복 %,
// 5 커맨드 일수 감소, 6 주의경험 %, 7 휘하 경험치 %, 8 외교감정 상승 (value = percent of the original amount, 150 = +50 %), 9 자동점령
// 범위 +n, 10 재야·포로 등용 성공률 %, 11 계략 비용 감소 %, 12 봉록 감소 %, 13 충성이 잘 떨어지지 않음.
constexpr unsigned GeoKinds=13;
inline const wchar_t *tribe_name(unsigned force) {static const wchar_t *const t[5]={L"오환",L"선비",L"강",L"산월",L"남만"};return force>=46 && force<=50?t[force-46]:nullptr;}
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
    case 1:{const wchar_t *n=tribe_name(static_cast<unsigned>(v));return n?std::wstring(L"이민족 세력「")+n+L"」과 외교 가능":L"이민족 세력 #"+num(v)+L"과 외교 가능";}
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
    case 1:{const wchar_t *n=tribe_name(static_cast<unsigned>(v));return std::wstring(n?n:L"이민족")+L" 외교";}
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
