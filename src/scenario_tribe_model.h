// 이민족 규칙과 표시 연도 (map1224-16, user 2026-12-24 「이민족 성은 일반성과 다르게 특별규칙으로 다룰 수 있어야해」, 「표시만 1592해주고 무장들
// 생년 졸년을 같이 옮김녀되잖아」, 「둘 다 만들기」). Included by scenario_editor_model.h inside namespace sedit, before op_valid.
//   tribedef  <tribe force 46..50> <TribeField> <value>     keyed, load level (a table of the DLL)
//   yearshift 0 0 <years added on the screen>               keyed, load level (a table of the DLL)
// The five tribes keep their numbers (forces 46..50, cities 47..51): a tribe is moved and renamed, never added. Who may take a tribe's city stays the
// original's rule (285DB0, the player only; user 「컴퓨터는 이민족 먹으면안돼 플레이어만」): nothing here touches it.
constexpr unsigned TribeForceFirst=46,TribeForceLast=50,TribeCityFirst=47;
inline bool tribe_force_id(unsigned f) {return f>=TribeForceFirst && f<=TribeForceLast;}
inline unsigned tribe_home_city(unsigned f) {return tribe_force_id(f)?f-TribeForceFirst+TribeCityFirst:0u;}
// Settled: the city stands where the editor put it, so its neighbours come from the land and its raids by the original's 주 stop.
enum TribeField:unsigned {TribeSettled=0,TribeTroops,TribeRate,TribeLeast,TribeMost,TribeChance,TribeReach,TribeFields};
struct TribeRange {const wchar_t *label;uint32_t lo,hi;};
inline const TribeRange &tribe_range(unsigned f) {
    static const TribeRange t[TribeFields]={{L"세움",0,1},{L"병력 상한",1000,999999},{L"회복 비율",0,100},{L"회복 최소",0,99999},{L"회복 최대",0,999999},{L"출진 확률",0,100},{L"반응 거리",1,30}};
    return t[f<TribeFields?f:0];
}
inline bool tribe_value_ok(unsigned force,unsigned f,uint32_t v) {return tribe_force_id(force) && f<TribeFields && v>=tribe_range(f).lo && v<=tribe_range(f).hi;}
// The original's own numbers (2026-12-24, 2BF6E0 / 2607E0 / 2C4D40, build 1a4a447d). By the difficulty of the game (초급 .. 최상급) 회복 비율 is 10, 20, 30, 40,
// 출진 확률 3..6 (one roll of 100 a 순 once the tribe has waited long enough), 반응 거리 5 and a roll of 0..5. Shown for a tribe nothing was chosen for.
inline const wchar_t *tribe_original_text(unsigned f) {
    static const wchar_t *const t[TribeFields]={L"",L"300,000",L"10~40",L"1,000",L"15,000",L"3~6",L"5~10"};
    return t[f<TribeFields?f:0];
}
inline uint32_t tribe_original(unsigned f) {static const uint32_t t[TribeFields]={0,300000,20,1000,15000,4,7};return t[f<TribeFields?f:0];}   // where − / + starts from
// 새 군단 자리 (report1226-2): 2D9A50 makes a corps only at 1..45 and answers 0 when they are full; 73F950 (군단신설) reads that 0 and the game ends.
// The original's check before it, 6BE7D0(wanted), counts the empty places 1..51: the same thing while the five tribes (46..50) and 51 stand, but a
// scenario without a tribe always leaves it some. alive(slot) = 331780 of the corps in that place.
constexpr unsigned NewCorpsFirst=1,NewCorpsLast=45;
template<class Alive> inline bool corps_room(unsigned wanted,const Alive &alive) {
    unsigned n=0;for(unsigned s=NewCorpsFirst;s<=NewCorpsLast && n<wanted;++s)if(!alive(s))++n;
    return n>=wanted;
}
struct TribeRule {
    uint32_t value[TribeFields]={};uint8_t has[TribeFields]={};
    bool on(unsigned f) const {return f<TribeFields && has[f]!=0;}
    uint32_t get(unsigned f) const {return on(f)?value[f]:tribe_original(f);}
    bool recovers() const {return on(TribeRate) || on(TribeLeast) || on(TribeMost);}
};
// Troops the tribe's city gets on the 1st of a month (2BE030; the engine 2026-12-24: 20,000 until the 3rd 순, 35,000 in the 4th). `original` = what 2BF6E0 answered (0 = none this time, stays none), least / most / rate not chosen = the original's.
// The original goes over every area the tribe holds and gives the whole share for each; `home` = this area is the one with its city: with a rule of its own
// only that one pays, so the number on the screen is what comes in.
inline uint32_t tribe_recovery(const TribeRule &r,uint32_t original,int now,int cap,bool home) {
    if(!r.recovers() || !original)return original;
    if(!home || cap<=now)return 0;
    const long long room=static_cast<long long>(cap)-now;
    long long v=r.on(TribeRate)?room*r.value[TribeRate]/100:static_cast<long long>(original);
    v=std::max<long long>(v,r.on(TribeLeast)?r.value[TribeLeast]:1000);
    v=std::min<long long>(v,r.on(TribeMost)?r.value[TribeMost]:15000);
    return static_cast<uint32_t>(std::max(0ll,std::min(v,room)));
}
// 260A1C: `if(chance <= roll(100)) return`, chance 3..6. The answer that lets the wanted chance through whatever the original's is.
inline int tribe_sortie_roll(const TribeRule &r,int roll) {return !r.on(TribeChance)?roll:roll>=0 && roll<static_cast<int>(r.value[TribeChance])?-1:100;}
// 2C5097: `if(distance <= base + roll(6))`, base 5.
inline int tribe_reach_roll(const TribeRule &r,int roll,int base) {return r.on(TribeReach)?static_cast<int>(r.value[TribeReach])-base:roll;}
// ---- 표시 연도. The game ends in the first 순 of 351 (the calendar of the original stops there), so a later scenario runs in years the game knows
// and the screen adds the difference. 임진왜란 292 + 1300, 삼국과 가야 291 + 100.
constexpr unsigned ShownAddMax=9000,GameYearLast=350;
inline bool shown_year_value(int v) {return v>=100 && v<=static_cast<int>(GameYearLast);}
inline int shown_year(int v,unsigned add) {return add && shown_year_value(v)?v+static_cast<int>(add):v;}
// The first conversion of a printf form is a whole number (%d, %3d, %04d); a year is the first argument of each of the forms it is asked for.
inline bool first_is_number(const wchar_t *f) {
    for(unsigned i=0;f && f[i] && i<64;++i)if(f[i]==L'%') {
        if(f[i+1]==L'%') {++i;continue;}
        do ++i;while(f[i]==L'0' || f[i]==L'-' || f[i]==L'+' || f[i]==L' ' || (f[i]>=L'1' && f[i]<=L'9'));
        return f[i]==L'd' || f[i]==L'i' || f[i]==L'u';
    }
    return false;
}
// The 72 sentences of msg.bin whose number slot 0 is a year (「<0>년」, every line of the Korean text read 2026-12-24).
inline bool year_sentence(unsigned id) {
    static const uint32_t list[]={10797,10988,11030,11366,11367,11388,11389,11390,12662,12851,12972,12974,12976,12978,13055,13056,13057,13058,13059,23845,30055,30074,30102,30205,
        30304,30338,30360,30403,30478,30510,30572,30708,30720,30785,30792,30918,31026,31088,31206,31243,31263,31281,31304,31343,31356,31375,31391,31404,31447,31890,31899,31933,
        31937,32011,32012,32014,32132,32177,32512,32785,32898,32954,32988,33554,34627,34628,34839,34840,34975,40029,70710,70766};
    return std::binary_search(std::begin(list),std::end(list),id);
}
// The save list knows a save by the name of its scenario only (the header holds its first letters). names = our scenarios with what they add; 0 when none has
// the name or two of that name disagree.
struct NamedAdd {std::wstring name;unsigned add=0;};
inline unsigned save_shown_add(const std::vector<NamedAdd> &names,const wchar_t *a,const wchar_t *b) {
    const auto text=[](const wchar_t *p,size_t most){std::wstring s;for(size_t i=0;p && i<most && p[i];++i)s+=p[i];return s;};
    const std::wstring t[2]={text(a,14),text(b,9)};bool found=false;unsigned add=0;
    for(const NamedAdd &n:names)for(const std::wstring &s:t) {
        if(s.empty() || (s!=n.name && !(s.size()>=8 && n.name.size()>s.size() && n.name.compare(0,s.size(),s)==0)))continue;
        if(found && add!=n.add)return 0;
        found=true;add=n.add;
    }
    return add;
}
