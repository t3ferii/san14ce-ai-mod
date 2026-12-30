#pragma once
// Cross-reference audit of a running world (baseid-96, user 2026-12-19 「모든기능 다 하나씩 원작 함수랑 비교해가면서 위험한것들 다해봐 그리고 내가 데모
// 돌렸을때 최소한의 데모플레이로 이상을 감지할 수 있으면 좋아」). Diagnostic builds only (NO_RUNTIME_LOG leaves it out).
// Who points at whom in the world the edits leave behind: the same rules run in three places - the fixture, the headless engine
// (San14Headless/engine/edit_bridge.cpp: the original's own rules on the original's own data, where every rule was first checked on the
// untouched scenarios) and the game, once per 순. It reads the world only. The older rules 0..12 stay in sedit::integrity.
#include "scenario_editor_model.h"
#include <algorithm>
#include <map>
#ifndef NO_RUNTIME_LOG
namespace sedit {
namespace audit {
enum Rule : unsigned {
    ServeBase=0,      // a serving officer's home base is his force's and of his corps
    Ruler,            // a live force: its ruler has status 1, serves it, and lives in a base of it
    OneRuler,         // a status 1 officer is the ruler of his force
    Corps,            // a live corps: a live force, a leader of status 1 / 2 who belongs to it, a base; one order once
    Viceroy,          // a status 2 officer leads his corps
    Governor,         // a status 3 officer governs a base; a governor serves there
    Free,             // 재야 and not appeared: no corps, no post
    FreePlace,        // 재야 stands in a base that is in use or an area
    Captive,          // a prisoner: held in a base of a live force that is not his own, or with a unit
    CaptiveFrom,      // +0x165 names a force of the game or none
    Advisor,          // 군사 serves the force
    Council,          // 시정 rows hold serving officers of the force, each once
    AreaOfficer,      // 지역 담당관 serves the force that holds the area's base
    CityOfficer,      // 모병·훈련 담당 serve the force of the city
    PostOnce,         // a post (not 73) has one holder in a force
    Friend,           // 우호도 and 동맹 are the same on both sides, for live forces
    DeadForce,        // a force without a ruler: no corps, no base, no building, no alliance
    AreaCenter,       // an area's centre cell lies in the area
    AreaCount,        // +0x76 = the cells that name the area
    AreaHome,         // an area's home base is in use
    AreaNext,         // a neighbour in +0x56 is in use and has the area as a neighbour too
    BaseNext,         // a neighbour in +0x58 is in use and has the base as a neighbour too
    Building,         // a building in use stands on the cell that names it
    BaseArea,         // a city's building stands in an area whose home base it is
    BaseRange,        // troops, gold, food, wounded, morale, durability within what the base can hold
    Person,           // abilities 1..150, loyalty up to 150, a family / sworn number names an officer
    Spouse,           // spouses name each other
    Holder,           // a treasure's holder lives
    Unit,             // a unit: a commander who serves a live force and stands with it, a cell on the map
    CellOwner,        // a cell's owner is a live force or none
    NoGovernor,       // a base where officers of its force are has a governor
    Dead,             // a dead officer: no base, no place, no corps, no post
    DeadFriend,       // likes, dislikes, spouse and sworn sibling of a living officer live (a parent may be dead)
    GateHome,         // a gate with an owner: its area's home city has the same owner
    Regalia,          // the seal and the bronze bird are with a ruler
    Rules
};
inline const char *name(unsigned r) {
    static const char *n[Rules]={"현역 무장의 소속 거점","세력 군주","군주 신분","군단","도독 신분","태수","재야 칸","재야 소재","포로 소재","포로 원소속","군사","시정 배치","지역 담당관","모병·훈련 담당",
        "관직 중복","외교 대칭","멸망 세력 잔재","지역 중심 칸","지역 칸 수","지역 본거 거점","인접 지역","인접 거점","건물 칸","성 자리","거점 값 범위","무장 값·가족","배우자 대칭","명품 소유자","부대","칸 주인","태수 없는 거점","사망 무장 칸","죽은 친애·혐오·배우자","관문 본거 세력","옥새·동작 소유"};
    return r<Rules?n[r]:"?";
}
// Who holds a base now. The original writes the corps of a base that falls for a city only (26E780); a gate, a town or a port keeps the old one and only its building
// changes hands. Found in the demo of 2026-12-19: two prisoners, the officers and the governors of three gates were said to be wrong and were not.
inline unsigned holder(const World &w,unsigned b) {
    if(city_number(b))return base_force(w,b);
    uint8_t *s=base_at(w,b)?building_at(w,b):nullptr;const unsigned f=s?field<uint8_t>(s,off::BuildingOwner):0u;return f<=MaxForce?f:0u;
}
struct Hit {unsigned rule,id,detail;};
struct Result {
    unsigned total[Rules]={},bad[Rules]={};
    std::vector<Hit> hits;                      // the first HitMax (or as many as asked for) of each rule
    unsigned all() const {unsigned n=0;for(unsigned r=0;r<Rules;++r)n+=bad[r];return n;}
};
constexpr unsigned HitMax=6;
constexpr unsigned BaseNextAt=0x58,BaseNextCount=10;
constexpr unsigned AllianceMonths=0x7F,LocationLast=0x425,UnitLast=500,UnitLeader=0x12,UnitTroops=0x16;
// What a base can hold (the edits' own limits; the game's caps are lower for a small city, 269760).
constexpr unsigned TroopsTop=999999,GoldTop=9999999,MoraleTop=150;
// What the untouched scenarios themselves have (all 48 checked in the headless engine, 2026-12-19): force 51 is the bandits' (a corps, no ruler); one
// pair of areas and one pair of bases are neighbours on one side only. The small maps (전기 제패 100..104, 150..154) leave most areas out but keep
// the lists of the whole map, and their treasures stay with officers who are dead: neighbours and holders are looked at on the whole map only.
// LastBase: the audit walks every number, new gates too (the demo of 2026-12-19: next_base steps over them, so each governor of a new gate
// was reported). BanditForce has officers and units but no ruler and no base: what it has is not checked as a force's.
constexpr unsigned LastBase=255,BanditForce=51,WholeMapAreas=300,TreasureSeal=12,TreasureBird=13;
inline bool one_way_area(unsigned a,unsigned b) {return a==341 && b==302;}
inline bool one_way_base(unsigned a,unsigned b) {return a==57 && b==49;}
inline void run(const World &w,Result &out,unsigned most=HitMax) {
    out=Result();
    const auto hit=[&](unsigned r,unsigned id,unsigned detail) {if(out.bad[r]++<most)out.hits.push_back(Hit{r,id,detail});};
    const auto check=[&](unsigned r,bool ok,unsigned id,unsigned detail) {++out.total[r];if(!ok)hit(r,id,detail);};
    const auto serves=[](unsigned st) {return st>=StRuler && st<=StPlain;};
    const auto status=[&](unsigned n) {uint8_t *p=person_num(w,n);return p?static_cast<unsigned>(field<uint8_t>(p,off::PersonStatus)):0u;};
    bool live[MaxForce+2]={};for(unsigned f=1;f<=MaxForce;++f)live[f]=force_alive(w,f);
    const auto alive=[&](unsigned f) {return f>=1 && f<=MaxForce && live[f];};
    std::vector<uint8_t> governs(MaxPersonNumber+1,0);
    unsigned corps_bases[MaxCorps+2]={},force_bases[MaxForce+2]={};
    std::vector<unsigned> owned;std::vector<uint8_t> lived(256,0);
    // 284560 never seats a hired officer (+0x15E bit 14) nor one of the tribes (2C9230): a city where only they are has no governor in the original either (유럽 삼국지, 2026-12-25)
    const auto seats=[&](unsigned n,uint8_t *p) {return !(field<uint16_t>(p,0x15E)&0x4000u) && !(n>=0x100F && n<=0x1068 && (n-0x100F)%20<10);};
    each_person(w,[&](unsigned n,uint8_t *p) {const unsigned h=field<uint16_t>(p,off::PersonHome),f=person_force_of(w,p);if(f && h && h<256 && f==holder(w,h) && seats(n,p) && field<uint16_t>(p,off::PersonLocation)==h)lived[h]=1;});
    for(unsigned b=1;b<=LastBase;++b)if(uint8_t *o=base_at(w,b)) {
        const unsigned s=field<uint8_t>(o,off::BaseCorps),g=field<uint16_t>(o,off::BaseGovernor);
        if(s<=MaxCorps && s)++corps_bases[s];
        const unsigned f=holder(w,b);if(f && f<=MaxForce)++force_bases[f];
        if(g && g<=MaxPersonNumber)governs[g]=1;
        if(f)owned.push_back(b);
        if(g) {uint8_t *p=person_num(w,g);const unsigned st=status(g);
            check(Governor,p && serves(st) && person_force_of(w,p)==f && field<uint16_t>(p,off::PersonHome)==b,b,g|(st<<16));}
    }
    for(unsigned b:owned)if(lived[b])check(NoGovernor,field<uint16_t>(base_at(w,b),off::BaseGovernor)!=0,b,holder(w,b));
    // officers
    std::vector<uint32_t> held_posts;
    each_person(w,[&](unsigned n,uint8_t *p) {
        const unsigned st=field<uint8_t>(p,off::PersonStatus),corps=field<uint8_t>(p,off::PersonCorps),f=corps_force(w,corps),post=field<uint8_t>(p,off::PersonPost),
                       home=field<uint16_t>(p,off::PersonHome),loc=field<uint16_t>(p,off::PersonLocation);
        if(serves(st)) {
            uint8_t *h=base_at(w,home);
            if(f!=BanditForce)check(ServeBase,h && alive(f) && (city_number(home)?field<uint8_t>(h,off::BaseCorps)==corps:holder(w,home)==f),n,home|(corps<<16)|((h?field<uint8_t>(h,off::BaseCorps):0xFFu)<<24));
            if(st==StRuler) {uint8_t *o=force_at(w,f);check(OneRuler,o && field<uint16_t>(o,off::ForceRuler)==n,n,f);}
            if(st==StViceroy) {uint8_t *c=corps_at(w,corps);check(Viceroy,c && field<uint16_t>(c,off::CorpsLeader)==n,n,corps);}
            if(st==StGovernor)check(Governor,governs[n]!=0,n,(1u<<24)|home);
            if(post && post!=FreePost && alive(f))held_posts.push_back((f<<24)|(post<<16)|n);
        } else if(st==StFree || st==StHidden || st==StUnfound) {
            check(Free,!corps && (post==FreePost || !post),n,corps|(post<<8)|(st<<16));
            if(st==StFree)check(FreePlace,base_at(w,loc) || (loc>=FirstAreaLocation && loc<=LocationLast) || (loc>=FirstUnitLocation && loc<FirstAreaLocation),n,loc|(home<<16));
        } else if(st==StCaptive) {
            uint8_t *h=base_at(w,home);const unsigned by=h?holder(w,home):0u,from=field<uint8_t>(p,PersonTakenFrom);
            const bool with_unit=loc>=FirstUnitLocation && loc<FirstAreaLocation;
            check(Captive,with_unit || (h && loc==home && alive(by) && by!=f),n,loc|(by<<16)|(f<<24));
            check(CaptiveFrom,from<=MaxForce,n,from);
        }
        if(st==StDead) {
            check(Dead,!home && !loc && !corps && (post==FreePost || !post),n,home || loc?home|(loc<<16):(1u<<31)|corps|(post<<8));   // 227D30 leaves post 0
        } else if(st) {
            for(unsigned k=0;k<RelSlots;++k)if(const unsigned other=k==RelFather || k==RelMother?0u:field<uint16_t>(p,relation_offset(k)))check(DeadFriend,status(other)!=StDead,n,other|(k<<16));
            unsigned why=0;
            for(unsigned k=0;k<5 && !why;++k) {const unsigned v=field<uint8_t>(p,0xECu+k);if(!v || v>200)why=1+k;}
            for(unsigned slot:{RelSpouse,RelSworn}) {const unsigned other=field<uint16_t>(p,relation_offset(slot));if(!why && other && !person_num(w,other))why=8+slot;}
            check(Person,!why,n,why);
            const unsigned mate=field<uint16_t>(p,off::PersonSpouse);
            if(uint8_t *q=mate?person_num(w,mate):nullptr)check(Spouse,field<uint16_t>(q,off::PersonSpouse)==n,n,mate|(static_cast<unsigned>(field<uint16_t>(q,off::PersonSpouse))<<16));
        }
    });
    std::sort(held_posts.begin(),held_posts.end());
    for(size_t i=0;i<held_posts.size();++i)check(PostOnce,!i || (held_posts[i]>>16)!=(held_posts[i-1]>>16),held_posts[i]&65535u,(held_posts[i]>>16)|((i?held_posts[i-1]&65535u:0u)<<16));
    // corps and forces
    for(unsigned s=1;s<=MaxCorps;++s)if(uint8_t *c=corps_at(w,s)) {
        const unsigned f=field<uint8_t>(c,off::CorpsForce),order=field<uint8_t>(c,off::CorpsOrder),lead=field<uint16_t>(c,off::CorpsLeader);if(!f || f==BanditForce)continue;
        uint8_t *p=person_num(w,lead);const unsigned st=status(lead);unsigned why=0;
        if(!alive(f))why=1;else if(!p || (st!=StRuler && st!=StViceroy) || field<uint8_t>(p,off::PersonCorps)!=s)why=2;else if(!corps_bases[s])why=3;
        else if(!order || corps_of_order(w,f,order)!=s)why=4;else if((order==1)!=(st==StRuler))why=5;
        check(Corps,!why,s,why|(f<<8)|(lead<<16));
    }
    for(unsigned f=1;f<=MaxForce;++f)if(uint8_t *o=force_at(w,f)) {
        if(!live[f]) {
            unsigned left=force_bases[f]?1u:0u;
            for(unsigned g=1;g<=MaxForce && !left;++g)if(g!=f && field<uint8_t>(o,off::ForceAllianceBase+g))left=2;
            for(unsigned s=1;s<=MaxCorps && !left;++s)if(corps_force(w,s)==f)left=3;
            check(DeadForce,!left,f,left);continue;
        }
        uint8_t *r=force_ruler(w,f);const unsigned home=r?field<uint16_t>(r,off::PersonHome):0u;
        check(Ruler,r && field<uint8_t>(r,off::PersonStatus)==StRuler && person_force_of(w,r)==f && base_at(w,home) && holder(w,home)==f,f,field<uint16_t>(o,off::ForceRuler)|(home<<16));
        if(const unsigned a=field<uint16_t>(o,off::ForceAdvisor)) {uint8_t *p=person_num(w,a);check(Advisor,p && person_force_of(w,p)==f,f,a|(status(a)<<16));}
        std::vector<unsigned> seated;
        for(unsigned row=0;row<CouncilRows;++row)for(unsigned k=0;k<CouncilSeats;++k)if(const unsigned a=field<uint16_t>(o,CouncilAt+row*CouncilStep+k*2)) {
            uint8_t *p=person_num(w,a);const bool twice=std::find(seated.begin(),seated.end(),a)!=seated.end();seated.push_back(a);
            check(Council,p && person_force_of(w,p)==f && !twice,f,a|(row<<16)|(k<<20)|(twice?1u<<24:0u));
        }
        for(unsigned g=f+1;g<=MaxForce;++g)if(uint8_t *q=live[g]?force_at(w,g):nullptr) {
            const unsigned fa=field<uint8_t>(o,off::ForceFriendBase+g),fb=field<uint8_t>(q,off::ForceFriendBase+f),aa=field<uint8_t>(o,off::ForceAllianceBase+g)&AllianceMonths,ab=field<uint8_t>(q,off::ForceAllianceBase+f)&AllianceMonths;
            check(Friend,fa==fb && aa==ab,f|(g<<8),fa|(fb<<8)|(aa<<16)|(ab<<24));
        }
    }
    // land
    std::vector<unsigned> cells(MaxArea+1,0);
    for(unsigned h=0;h<HexCount;++h)if(uint8_t *c=hex_at(w,h)) {
        const unsigned a=field<uint16_t>(c,off::HexArea),owner=field<uint8_t>(c,off::HexOwner);if(a<=MaxArea)++cells[a];
        check(CellOwner,!owner || alive(owner) || owner==BanditForce,h,owner);
    }
    unsigned used=0;for(unsigned id=1;id<=MaxArea;++id)used+=cells[id] && area_at(w,id);
    const bool whole=used>=WholeMapAreas;
    const auto has=[&](unsigned area,unsigned other) {uint8_t *a=area_at(w,area);if(a)for(unsigned i=0;i<8;++i)if(field<uint16_t>(a,off::AreaAdjacent+i*2)==other)return true;return false;};
    for(unsigned id=1;id<=MaxArea;++id)if(uint8_t *a=cells[id]?area_at(w,id):nullptr) {
        uint8_t *c=hex_at(w,field<uint16_t>(a,off::AreaCenter));
        check(AreaCenter,c && field<uint16_t>(c,off::HexArea)==id,id,field<uint16_t>(a,off::AreaCenter));
        check(AreaCount,field<uint16_t>(a,off::AreaTiles)==cells[id],id,field<uint16_t>(a,off::AreaTiles)|(cells[id]<<16));
        const unsigned home=field<uint8_t>(a,off::AreaHomeBase),on=c?field<uint16_t>(c,off::HexFacility):0u;
        // 26E780 / 26EEB0 (242340(area,0)): the region of a gate nobody holds belongs to no city
        const bool loose=!home && on>=FirstGate && on<=LastBase && !city_number(on) && base_at(w,on) && !holder(w,on);
        check(AreaHome,loose || base_at(w,home)!=nullptr,id,home);
        for(unsigned i=0;i<8;++i)if(const unsigned n=whole?field<uint16_t>(a,off::AreaAdjacent+i*2):0u)check(AreaNext,n<=MaxArea && cells[n] && area_at(w,n) && (has(n,id) || !has(n,0) || one_way_area(id,n)),id,n);   // baseid-99: a full list cannot take it back
        if(const unsigned who=field<uint16_t>(a,AreaOfficerAt)) {uint8_t *p=person_num(w,who);check(AreaOfficer,p && person_force_of(w,p) && person_force_of(w,p)==holder(w,home),id,who|(home<<16));}
    }
    for(unsigned b=1;b<=LastBase;++b)if(uint8_t *o=base_at(w,b)) {
        for(unsigned i=0;i<BaseNextCount;++i)if(const unsigned n=whole?o[BaseNextAt+i]:0u) {
            uint8_t *q=base_at(w,n);bool back=false;if(q)for(unsigned k=0;k<BaseNextCount;++k)back=back || q[BaseNextAt+k]==b || (k+1==BaseNextCount && q[BaseNextAt+k]);
            check(BaseNext,q && (back || one_way_base(b,n)),b,n|(q?0u:1u<<16));
        }
        uint8_t *bd=building_at(w,b),*c=bd?hex_at(w,field<uint16_t>(bd,off::BuildingCell)):nullptr;uint8_t *a=c?area_at(w,field<uint16_t>(c,off::HexArea)):nullptr;
        if(!city_number(b) && holder(w,b))check(GateHome,a && holder(w,field<uint8_t>(a,off::AreaHomeBase))==holder(w,b),b,(a?field<uint8_t>(a,off::AreaHomeBase):0u)|(holder(w,b)<<16));
        if(city_number(b)) {
            check(BaseArea,a && field<uint8_t>(a,off::AreaHomeBase)==b,b,c?field<uint16_t>(c,off::HexArea):65535u);
            for(unsigned at:{DraftOfficerAt,DrillOfficerAt})if(const unsigned who=field<uint16_t>(o,at)) {uint8_t *p=person_num(w,who);check(CityOfficer,p && person_force_of(w,p) && person_force_of(w,p)==holder(w,b),b,who|(at<<16));}
        }
        unsigned why=0;
        if(field<uint32_t>(o,off::BaseTroops)>TroopsTop)why=1;else if(city_number(b) && (field<uint32_t>(o,off::BaseGold)>GoldTop || field<uint32_t>(o,off::BaseFood)>GoldTop))why=2;
        else if(field<uint32_t>(o,off::BaseWounded)>TroopsTop)why=3;else if(field<uint8_t>(o,off::BaseMorale)>MoraleTop)why=4;
        check(BaseRange,!why,b,why);
    }
    for(unsigned id=1;id<=MaxBuilding;++id)if(uint8_t *bd=building_at(w,id)) {
        const unsigned at=field<uint16_t>(bd,off::BuildingCell),owner=field<uint8_t>(bd,off::BuildingOwner);if(!field<uint8_t>(bd,off::BuildingType))continue;
        uint8_t *c=hex_at(w,at);check(Building,c && field<uint16_t>(c,off::HexFacility)==id && (!owner || alive(owner)),id,at|(owner<<16));
    }
    for(unsigned t=1;whole && t<=MaxTreasure;++t)if(uint8_t *o=treasure_at(w,t))if(field<uint8_t>(o,off::TreasureState)==1) {
        const unsigned who=field<uint16_t>(o,off::TreasureOwner),st=status(who),kind=field<uint8_t>(o,off::TreasureKind);
        if(kind==TreasureSeal || kind==TreasureBird)check(Regalia,st==StRuler,t,who|(st<<16));
        check(Holder,who && st!=StDead,t,who|(st<<16));}   // a number without an officer is the original's own (1396, an officer of a DLC)
    for(unsigned id=1;id<=UnitLast;++id)if(uint8_t *u=entry(w,off::ArmyTable,id)) {
        const unsigned lead=field<uint16_t>(u,UnitLeader),cell=field<uint16_t>(u,off::ArmyCell);uint8_t *p=person_num(w,lead);
        check(Unit,p && cell<HexCount && (alive(person_force_of(w,p)) || person_force_of(w,p)==BanditForce) && field<uint16_t>(p,off::PersonLocation)==FirstUnitLocation-1+id,id,lead|(cell<<16));
    }
}
// One line of the world for a reader who looks for something odd over time: forces, officers by state, troops, gold, food, units.
struct Totals {unsigned forces=0,bases=0,serving=0,free=0,captive=0,hidden=0,dead=0,units=0;unsigned long long troops=0,gold=0,food=0;};
inline Totals totals(const World &w) {
    Totals t;
    for(unsigned f=1;f<=MaxForce;++f)t.forces+=force_alive(w,f);
    for(unsigned b=1;b<=LastBase;++b)if(uint8_t *o=base_at(w,b)) {t.bases+=holder(w,b)!=0;t.troops+=field<uint32_t>(o,off::BaseTroops);t.gold+=field<uint32_t>(o,off::BaseGold);t.food+=field<uint32_t>(o,off::BaseFood);}
    each_person(w,[&](unsigned,uint8_t *p) {const unsigned st=field<uint8_t>(p,off::PersonStatus);if(st>=StRuler && st<=StPlain)++t.serving;else if(st==StFree)++t.free;else if(st==StCaptive)++t.captive;else if(st==StDead)++t.dead;else if(st)++t.hidden;});
    for(unsigned id=1;id<=UnitLast;++id)if(uint8_t *u=entry(w,off::ArmyTable,id)) {++t.units;t.troops+=field<uint16_t>(u,UnitTroops);}
    return t;
}
// The audit of a running game (baseid-96): a look at the start and one every 순, so a demo of a few months is enough. What was wrong at the first look
// is the edits' own; what was not is new; what is still there after LateDays is more than a step of the original's turn on its way (a governor between
// two posts stands for a day or two in the original as well). Once a month the sums of the world and of every force, and a force that does nothing.
// say(event, a, b) writes a line; the numbers of each are read by tools/log_summary.py --audit.
enum Event : unsigned {EvHit=0,EvCount,EvMonth,EvPeople,EvGoods,EvFood,EvForce,EvForceGoods,EvIdle,Events};
inline const char *event_name(unsigned e) {
    static const char *n[Events]={"scenario_editor_audit_hit","scenario_editor_audit_count","scenario_editor_audit_month","scenario_editor_audit_people","scenario_editor_audit_goods",
        "scenario_editor_audit_food","scenario_editor_audit_force","scenario_editor_audit_force_goods","scenario_editor_audit_idle"};
    return e<Events?n[e]:"?";
}
enum Phase : unsigned {AtStart=0,New=1,Late=2};
struct Follow {
    static constexpr int LookDays=10,LateDays=30,IdleMonths=2;
    static constexpr unsigned HitsKept=64,LinesMost=24;   // lines of a rule and phase in one game
    struct Seen {int first=0,last=0;bool start=false,late=false;};
    struct Force {unsigned bases=0,units=0,serving=0,held=0;unsigned long long troops=0,gold=0;};
    std::map<uint64_t,Seen> seen;
    unsigned high[Rules]={},lines[Rules][3]={},idle[MaxForce+1]={};
    Force before[MaxForce+1];
    int last=-1,month=-1;
    void reset() {*this=Follow();}
    bool due(int day) const {return last<0 || day<last || day/LookDays!=last/LookDays;}
    template<class Say> void look(const World &w,int day,Say say) {
        if(last>=0 && day<last)reset();
        const bool first=last<0;
        Result r;run(w,r,HitsKept);
        for(const Hit &h:r.hits) {
            if(h.rule==GateHome && !first)continue;   // a gate can fall without its city: wrong only in what was edited
            Seen &s=seen[(static_cast<uint64_t>(h.rule)<<32)|h.id];
            const bool fresh=!s.last;
            if(fresh || (!s.start && day-s.last>LookDays+LookDays/2)) {s.first=day;s.late=false;}   // gone for a look: a new one again
            if(fresh)s.start=first;
            s.last=day;
            unsigned phase=3;
            if(fresh)phase=first?AtStart:New;
            else if(!s.start && !s.late && day-s.first>=LateDays) {phase=Late;s.late=true;}
            if(phase<3 && lines[h.rule][phase]++<LinesMost)say(EvHit,h.rule|(phase<<6)|((h.id&65535u)<<8),h.detail);
        }
        for(unsigned k=0;k<Rules;++k)if(r.bad[k]>high[k]) {high[k]=r.bad[k];say(EvCount,k|(first?0u:1u<<6)|(std::min(r.bad[k],65535u)<<8),r.total[k]);}
        last=day;
        if(first || day/30!=month) {month=day/30;sums(w,first,say);}
    }
    template<class Say> void sums(const World &w,bool first,Say say) {
        const auto cut=[](unsigned long long v) {return static_cast<unsigned>(std::min<unsigned long long>(v,0xFFFFFFFFull));};
        const Totals t=totals(w);
        say(EvMonth,t.forces|(t.bases<<8)|(t.units<<16),t.serving|(t.free<<16));
        say(EvPeople,t.captive|(t.dead<<16),t.hidden);
        say(EvGoods,cut(t.troops),cut(t.gold));say(EvFood,cut(t.food/100),0);
        Force now[MaxForce+1];
        for(unsigned b=1;b<=LastBase;++b)if(uint8_t *o=base_at(w,b))if(const unsigned f=holder(w,b))if(f<=MaxForce) {
            ++now[f].bases;now[f].troops+=field<uint32_t>(o,off::BaseTroops);now[f].gold+=field<uint32_t>(o,off::BaseGold);}
        each_person(w,[&](unsigned,uint8_t *p) {
            const unsigned st=field<uint8_t>(p,off::PersonStatus);
            if(st>=StRuler && st<=StPlain) {if(const unsigned f=person_force_of(w,p))if(f<=MaxForce)++now[f].serving;}
            else if(st==StCaptive) {if(const unsigned f=holder(w,field<uint16_t>(p,off::PersonHome)))if(f<=MaxForce)++now[f].held;}});
        for(unsigned id=1;id<=UnitLast;++id)if(uint8_t *u=entry(w,off::ArmyTable,id))if(uint8_t *p=person_num(w,field<uint16_t>(u,UnitLeader)))if(const unsigned f=person_force_of(w,p))if(f<=MaxForce) {
            ++now[f].units;now[f].troops+=field<uint16_t>(u,UnitTroops);}
        for(unsigned f=1;f<=MaxForce;++f) {
            const Force &n=now[f],&o=before[f];
            if(!n.bases && !n.units && !n.serving) {idle[f]=0;continue;}
            say(EvForce,f|(n.bases<<8)|(n.units<<16),n.serving|(n.held<<16));
            say(EvForceGoods,f|(std::min(cut(n.troops/100),(1u<<24)-1u)<<8),cut(n.gold));
            // neither a unit nor a change of troops and gold in a month: the force's turn does not run
            idle[f]=!first && n.bases && !n.units && n.troops==o.troops && n.gold==o.gold?idle[f]+1:0;
            if(idle[f]==IdleMonths)say(EvIdle,f|(idle[f]<<8),n.serving);
        }
        for(unsigned f=0;f<=MaxForce;++f)before[f]=now[f];
    }
};
}
}
#endif
