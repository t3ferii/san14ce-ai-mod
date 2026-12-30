// 국호·깃발 글자·군주·시정·정책 on a world (words and ranges: scenario_force_rules.h). Included by scenario_editor_model.h inside namespace sedit, after
// settle_duties. Original facts (build 1a4a447d): seats 22ECF0 / 2EFA70 / 26C340, succession 26E5E0, 국호 table world+0x78168.
constexpr unsigned KingdomTable=0x78168,KingdomName=0x10,KingdomReading=0x18,KingdomDesc=0x26,KingdomDescChars=50,KingdomNameBytes=KingdomDesc+(KingdomDescChars+1)*2-KingdomName;   // map1224-50: name, reading and description in one range
constexpr unsigned PolicyName=0x10,PolicyReading=0x1C,PolicyDesc=0x3C,PolicyEffectAt=0x98,PolicyRowAt=0xA0,PolicyCostAt=0xA2,PolicyEnd=0xA4;
constexpr unsigned PlanTable=0x85F20;   // 전법서 (BookTable, scenic_model.h; tactic +0x52), 방책: names at +0x10
constexpr unsigned PolicyEffectTable=0x80880,PolicyEffectName=0x10,PolicyEffectLevels=0x82,PolicyEffectCodes=0x98;
constexpr unsigned PrincipleTable=0x78CF8,PrincipleSeats=0x6B,CouncilExtraAt=0x70,CouncilWaitAt=0x62,ForceMarks=0x12,AdvisorWaitAt=0x16C,ForcePlanBits=0x1CB,ForcePlanWait=0x1D5,ForcePlanOpen=0x1DF,ForceKept=0x1E9,PlansByNumber=0xBCE0,PlanNext=0x48,PlanNexts=6,ForceDoctrine=0x164;
inline uint8_t *kingdom_at(const World &w,unsigned id) {return id && id<=MaxKingdom?entry(w,KingdomTable,id):nullptr;}
inline uint8_t *policy_at(const World &w,unsigned id) {return id && id<=MaxPolicy?entry(w,off::PolicyTable,id):nullptr;}
inline uint8_t *policy_effect_at(const World &w,unsigned id) {return id && id<=MaxPolicyEffect?entry(w,PolicyEffectTable,id):nullptr;}
inline std::wstring text_at(const uint8_t *o,unsigned at,unsigned most) {
    std::wstring s;for(unsigned i=0;o && i<most;++i) {uint16_t c;memcpy(&c,o+at+i*2,2);if(!c)break;s+=static_cast<wchar_t>(c);}return s;
}
inline void put_text(uint8_t *o,unsigned at,unsigned room,const std::wstring &s) {   // room = letters with the closing 0
    for(unsigned i=0;i<room;++i)field<uint16_t>(o,at+i*2)=i+1<room && i<s.size()?static_cast<uint16_t>(s[i]):uint16_t(0);
}
// map1224-30 (user 2026-12-24 「이 지역이점도 뭔가 확대전장이나 프리셋 시나리오에서 바꿔야하지 않나」): the name of a 주 and of a 지역이점. Common data like 국호.
// 주 (CStateData 241460): name +0x10 (5 u16 with the 0), reading +0x1A (7), the short name of the lists +0x28 (3; 365AA0). 지역이점: name +0x10, reading +0x1E.
constexpr unsigned StateReading=0x1A,StateShort=0x28,StateNameEnd=0x2E,GeoReading=0x1E;
inline std::wstring state_short(const std::wstring &s) {return s.size()<3?s:s.size()==4 && (s[3]==L'부' || s[3]==L'도')?std::wstring{s[0],s[2]}:s.substr(0,2);}   // 형주북부 -> 형북
inline bool put_state_name(const World &w,unsigned s,const std::wstring &n) {
    uint8_t *o=state_at(w,s);if(!o || n.empty())return false;
    put_text(o,StateName,5,n);put_text(o,StateReading,7,n);put_text(o,StateShort,3,state_short(n));return true;
}
inline bool put_geo_name(const World &w,unsigned id,const std::wstring &n) {
    uint8_t *g=geo_at(w,id);if(!g || n.empty())return false;
    put_text(g,GeoName,7,n);put_text(g,GeoReading,7,n);return true;
}
inline std::wstring kingdom_name(const World &w,unsigned id) {return text_at(kingdom_at(w,id),KingdomName,KingdomNameChars);}
inline std::wstring kingdom_desc(const World &w,unsigned id) {return text_at(kingdom_at(w,id),KingdomDesc,KingdomDescChars);}
inline bool apply_kingdom_name(const World &w,const Op &o) {
    uint8_t *k=kingdom_at(w,o.a);if(!k || !op_valid(o))return false;
    if(o.b==TextKingdomDesc) {put_text(k,KingdomDesc,KingdomDescChars+1,text_of(o.c));return true;}
    if(o.b!=TextKingdomName)return false;
    put_text(k,KingdomName,KingdomNameChars+1,text_of(o.c));put_text(k,KingdomReading,7,text_of(o.c));return true;
}
inline std::wstring policy_title(const World &w,unsigned id) {return text_at(policy_at(w,id),PolicyName,PolicyNameChars);}
inline std::wstring policy_desc(const World &w,unsigned id) {return text_at(policy_at(w,id),PolicyDesc,PolicyDescChars);}
inline std::wstring policy_effect_name(const World &w,unsigned id) {return text_at(policy_effect_at(w,id),PolicyEffectName,10);}
inline uint8_t *principle_at(const World &w,unsigned id) {return id && id<=MaxPrinciple?entry(w,PrincipleTable,id):nullptr;}
inline uint32_t read_principle(const World &w,unsigned id,unsigned f) {uint8_t *p=principle_at(w,id);return p && f<PrincipleFields?p[PrincipleSeats+f]:0u;}
inline bool apply_principle(const World &w,const Op &o) {
    uint8_t *p=principle_at(w,o.a);if(!p || o.kind!=OpKind::PrincipleDef || !op_valid(o))return false;
    p[PrincipleSeats+o.b]=static_cast<uint8_t>(o.c);return true;
}
inline uint32_t policy_field(uint8_t *p,unsigned f) {return f<PolicyEffects?p[PolicyEffectAt+f]:f==PolicyFieldRow?p[PolicyRowAt]:f==PolicyFieldCost?field<uint16_t>(p,PolicyCostAt):0u;}
inline uint32_t read_policy(const World &w,unsigned id,unsigned f) {uint8_t *p=policy_at(w,id);return p?policy_field(p,f):0u;}
inline bool apply_policy(const World &w,const Op &o) {
    uint8_t *p=policy_at(w,o.a);if(!p || o.kind!=OpKind::PolicyDef || !op_valid(o))return false;
    if(o.b<PolicyEffects) {   // the same effect twice would count twice (25A730)
        for(unsigned k=0;o.c && k<PolicyEffects;++k)if(k!=o.b && p[PolicyEffectAt+k]==o.c)p[PolicyEffectAt+k]=0;
        p[PolicyEffectAt+o.b]=static_cast<uint8_t>(o.c);
    } else if(o.b==PolicyFieldRow)p[PolicyRowAt]=static_cast<uint8_t>(o.c);
    else field<uint16_t>(p,PolicyCostAt)=static_cast<uint16_t>(o.c);
    return true;
}
inline bool apply_policy_text(const World &w,const Op &o) {
    uint8_t *p=policy_at(w,o.a);if(!p || !op_valid(o))return false;
    const std::wstring &s=text_of(o.c);
    if(o.b==TextPolicyName) {if(s.empty())return false;put_text(p,PolicyName,PolicyNameChars+1,s);put_text(p,PolicyReading,16,s);return true;}
    if(o.b!=TextPolicyDesc)return false;
    if(!s.empty())put_text(p,PolicyDesc,PolicyDescChars+1,s);   // empty = the sentence made from the effects
    return true;
}
// A place of the table the original left without a policy: its name is the filler 「정책」 and it has no effect.
inline bool spare_policy(const World &w,unsigned id) {
    uint8_t *p=policy_at(w,id);if(!p)return false;
    for(unsigned k=0;k<PolicyEffects;++k)if(p[PolicyEffectAt+k])return false;
    const std::wstring n=policy_title(w,id);return n.empty() || n==L"정책";
}
inline unsigned free_policy(const World &w,const std::vector<Op> &ops) {
    for(unsigned id=1;id<=MaxPolicy;++id) {
        if(!spare_policy(w,id))continue;
        bool named=false;for(const Op &o:ops)named=named || (o.a==id && (o.kind==OpKind::PolicyDef || o.kind==OpKind::PolicyTrait || (o.kind==OpKind::Text && (o.b==TextPolicyName || o.b==TextPolicyDesc))));
        if(!named)return id;
    }
    return 0;
}
// The sentence of a policy, from what it does. trait_word = its PolicyTrait value (0 none).
inline std::wstring policy_sentence(const World &w,unsigned id,uint32_t trait_word,const std::wstring &trait) {
    std::wstring s;uint8_t *p=policy_at(w,id);
    for(unsigned k=0;p && k<PolicyEffects;++k)if(const unsigned e=p[PolicyEffectAt+k]) {const std::wstring n=policy_effect_name(w,e);if(!n.empty())s+=(s.empty()?L"":L"，")+n;}
    if(policy_trait_number(trait_word))s+=(s.empty()?L"":L"，")+std::wstring(L"Lv")+std::to_wstring(policy_trait_level(trait_word))+L" 모두 "+trait;
    if(s.empty())s=L"효과 없음";
    return s.size()>PolicyDescChars?s.substr(0,PolicyDescChars):s;
}
// ---- forces
inline uint32_t force_more_of(uint8_t *o,unsigned f) {   // of a force record (or a copy of its first ForceKept bytes)
    if(f==ForceFieldKingdom)return field<uint8_t>(o,off::ForceKingdom);
    if(f==ForceFieldAdvisor)return field<uint16_t>(o,off::ForceAdvisor);
    if(f==ForceFieldDoctrine)return field<uint32_t>(o,ForceDoctrine);
    if(f==ForceFieldFortune)return field<uint8_t>(o,ForceMarks)>>3&1u;
    if(force_seat_field(f)) {const unsigned k=f-ForceFieldSeat;return field<uint16_t>(o,CouncilAt+k/CouncilSeats*CouncilStep+k%CouncilSeats*2);}
    if(force_opened_field(f))return o[CouncilExtraAt+(f-ForceFieldOpened)*CouncilStep];
    if(force_book_field(f))return field<uint16_t>(o,off::ForceBooks+(f-ForceFieldBook)*2);
    if(force_plan_field(f)) {const unsigned k=f-ForceFieldPlan-1;return o[ForcePlanBits+k/8]>>(k&7)&1u;}
    return 0;
}
inline uint32_t force_value_of(uint8_t *o,unsigned f) {return f==ForceFieldColor?field<uint8_t>(o,off::ForceColor):f==ForceFieldRank?field<uint8_t>(o,off::ForceRank):force_more_of(o,f);}
inline uint32_t read_force_more(const World &w,unsigned force,unsigned f) {uint8_t *o=force_at(w,force);return o?force_more_of(o,f):0u;}
inline unsigned force_principle(const World &w,unsigned force) {uint8_t *r=force_ruler(w,force);const unsigned p=r?field<uint8_t>(r,0x14C):0u;return p<=MaxPrinciple?p:0u;}
// The seats a row of the council has open (22ECF0): what the ruler's 주의 gives and the ones opened later.
inline unsigned council_room(const World &w,unsigned force,unsigned row) {
    uint8_t *o=force_at(w,force),*r=force_ruler(w,force);if(!o || !r || row>=CouncilRows)return 0;
    const unsigned way=field<uint8_t>(r,0x14C);uint8_t *e=way && way<7?entry(w,PrincipleTable,way):nullptr;
    if(!e)return 0;
    const unsigned more=o[CouncilExtraAt+row*CouncilStep];const uint32_t rule=council_rules[force][row];
    return rule?std::min(council_word_most(rule),council_word_open(rule)+more):std::min(CouncilSeats,more+e[PrincipleSeats+row]);
}
// How far the row may be widened (the open and the locked seats together), and its seats at the start.
inline unsigned council_limit(const World &w,unsigned force,unsigned row) {
    const unsigned way=force_principle(w,force);if(!way || row>=CouncilRows)return 0;
    const uint32_t rule=council_rules[force][row];
    return std::max(council_room(w,force,row),rule?council_word_most(rule):std::min(CouncilSeats,static_cast<unsigned>(read_principle(w,way,PrincipleFields/2+row))));
}
// What the hooks give the original in place of the 주의 (22D810's object at the readers of its seats): its bytes with the rows of this force.
inline bool council_view(uint8_t *principle,unsigned force) {
    bool any=false;
    for(unsigned r=0;r<CouncilRows && force<=MaxForce;++r)if(const uint32_t c=council_rules[force][r]) {
        any=true;principle[PrincipleSeats+r]=static_cast<uint8_t>(council_word_open(c));principle[PrincipleSeats+CouncilRows+r]=static_cast<uint8_t>(council_word_most(c));
    }
    return any;
}
// The force of a record: the table's own, or (the 시정 screen works on a copy) the one its ruler leads.
inline unsigned council_force(const World &w,uint8_t *o) {
    if(!o)return 0;
    for(unsigned f=1;f<=MaxForce;++f)if(force_at(w,f)==o)return f;
    const unsigned ruler=field<uint16_t>(o,off::ForceRuler);
    for(unsigned f=1;ruler && f<=MaxForce;++f)if(uint8_t *x=force_alive(w,f)?force_at(w,f):nullptr)if(field<uint16_t>(x,off::ForceRuler)==ruler)return f;
    return 0;
}
inline bool apply_council_rule(const Op &o) {if(!op_valid(o) || o.kind!=OpKind::CouncilRule)return false;council_rules[o.a][o.b]=o.c;return true;}
inline unsigned policy_row_of(const World &w,unsigned person) {   // 5 = he has no policy
    uint8_t *p=person_num(w,person),*e=p?policy_at(w,field<uint8_t>(p,0x14D)):nullptr;return e?e[PolicyRowAt]:CouncilRows;
}
inline uint16_t &council_seat(uint8_t *force,unsigned row,unsigned k) {return field<uint16_t>(force,CouncilAt+row*CouncilStep+k*2);}
inline uint16_t &council_wait(uint8_t *force,unsigned row,unsigned k) {return field<uint16_t>(force,CouncilWaitAt+row*CouncilStep+k*2);}
inline void close_council_row(uint8_t *o,unsigned r) {   // the original keeps a row without gaps; done with every op, so a list replays as it was made
    unsigned to=0;
    for(unsigned k=0;k<CouncilSeats;++k)if(const uint16_t who=council_seat(o,r,k)) {const uint16_t wait=council_wait(o,r,k);council_seat(o,r,k)=council_wait(o,r,k)=0;council_seat(o,r,to)=who;council_wait(o,r,to++)=wait;}
}
inline void leave_duties(const World &w,unsigned force,unsigned person) {   // 군사 and 시정
    uint8_t *o=force_at(w,force);if(!o || !person)return;
    if(field<uint16_t>(o,off::ForceAdvisor)==person) {field<uint16_t>(o,off::ForceAdvisor)=0;field<uint16_t>(o,AdvisorWaitAt)=0;}
    for(unsigned r=0;r<CouncilRows;++r){
        bool was=false;for(unsigned k=0;k<CouncilSeats;++k)if(council_seat(o,r,k)==person) {council_seat(o,r,k)=council_wait(o,r,k)=0;was=true;}
        if(was)close_council_row(o,r);
    }
}
// Every row as the original writes one (2EFA70): officers of this force whose policy is of the row, each once, not the 군사, no more than there are
// seats, without gaps. One officer out of place and the original refuses to change the whole row, so this runs after every edit that can put one there
// (a policy moved to another 분야, an officer's policy, a new ruler): after the definitions are in, never before.
inline unsigned settle_council(const World &w) {
    unsigned n=0;
    for(unsigned f=1;f<=MaxForce;++f)if(uint8_t *o=force_alive(w,f)?force_at(w,f):nullptr) {
        const unsigned adviser=field<uint16_t>(o,off::ForceAdvisor);
        const unsigned way=force_principle(w,f);
        for(unsigned r=0;r<CouncilRows;++r) {
            uint8_t &more=o[CouncilExtraAt+r*CouncilStep];const uint32_t rule=council_rules[f][r];
            const unsigned most=rule?council_word_most(rule)-council_word_open(rule):CouncilSeats-std::min(CouncilSeats,static_cast<unsigned>(read_principle(w,way,r)));
            if(more>most) {more=static_cast<uint8_t>(most);++n;}   // more than seven and the original reads past the row
            uint16_t who[CouncilSeats]={},wait[CouncilSeats]={};unsigned have=0;const unsigned room=council_room(w,f,r);
            for(unsigned k=0;k<CouncilSeats;++k) {
                const uint16_t p=council_seat(o,r,k);if(!p)continue;
                bool again=false;for(unsigned j=0;j<have;++j)again=again || who[j]==p;
                if(again || p==adviser || have>=room || person_force_of(w,person_num(w,p))!=f || policy_row_of(w,p)!=r)continue;
                who[have]=p;wait[have++]=council_wait(o,r,k);
            }
            for(unsigned k=0;k<CouncilSeats;++k)if(council_seat(o,r,k)!=who[k] || (council_seat(o,r,k) && council_wait(o,r,k)!=wait[k])) {council_seat(o,r,k)=who[k];council_wait(o,r,k)=wait[k];++n;}
        }
    }
    return n;
}
inline bool council_op(const Op &o) {   // the edits settle_council is for
    return o.kind==OpKind::PolicyDef || o.kind==OpKind::PrincipleDef || o.kind==OpKind::CouncilRule || o.kind==OpKind::RulerSet || (o.kind==OpKind::ForceSet && (force_person_field(o.b) || force_opened_field(o.b))) ||
        (o.kind==OpKind::PersonFieldSet && (o.b==FieldPolicy || o.b==FieldPrinciple));
}
inline bool has_council_ops(const std::vector<Op> &ops) {for(const Op &o:ops)if(council_op(o))return true;return false;}
// The 방책 a force may take next (+0x1DF), as the original leaves them (236F10, 2EF700): the first one, and every neighbour of one it has.
inline void open_plans(const World &w,uint8_t *f) {
    uint8_t open[10]={1};
    for(unsigned k=1;k<ForcePlanFields;++k)if(f[ForcePlanBits+(k-1)/8]>>((k-1)&7)&1)if(uint8_t *e=entry(w,PlanTable,k))for(unsigned j=0;j<PlanNexts;++j) {
        uint8_t *next=e[PlanNext+j] && e[PlanNext+j]<ForcePlanFields?entry(w,PlansByNumber,e[PlanNext+j]):nullptr;
        for(unsigned n=1;next && n<ForcePlanFields;++n)if(entry(w,PlanTable,n)==next) {open[(n-1)/8]=static_cast<uint8_t>(open[(n-1)/8]|1u<<((n-1)&7));break;}
    }
    memcpy(f+ForcePlanOpen,open,sizeof(open));
}
inline bool plan_op(const Op &o) {return o.kind==OpKind::ForceSet && force_plan_field(o.b);}
inline bool has_plan_ops(const std::vector<Op> &ops) {for(const Op &o:ops)if(plan_op(o))return true;return false;}
inline bool apply_force_more(const World &w,const Op &o) {
    uint8_t *f=force_at(w,o.a);if(!f)return false;
    if(o.b==ForceFieldKingdom) {field<uint8_t>(f,off::ForceKingdom)=static_cast<uint8_t>(o.c);return true;}
    if(o.b==ForceFieldDoctrine) {field<uint32_t>(f,ForceDoctrine)=o.c;return true;}
    if(o.b==ForceFieldFortune) {uint8_t &m=field<uint8_t>(f,ForceMarks);m=static_cast<uint8_t>((m&~8u)|(o.c<<3));return true;}   // bit 1 = the league against somebody, 4 = 쇠퇴: left alone
    if(force_opened_field(o.b)) {f[CouncilExtraAt+(o.b-ForceFieldOpened)*CouncilStep]=static_cast<uint8_t>(o.c);return true;}
    if(force_book_field(o.b)) {field<uint16_t>(f,off::ForceBooks+(o.b-ForceFieldBook)*2)=static_cast<uint16_t>(o.c);return true;}
    if(force_plan_field(o.b)) {const unsigned k=o.b-ForceFieldPlan-1;uint8_t &v=f[ForcePlanBits+k/8];v=static_cast<uint8_t>(o.c?v|1u<<(k&7):v&~(1u<<(k&7)));
        uint8_t &wait=f[ForcePlanWait+k/8];wait=static_cast<uint8_t>(wait&~(1u<<(k&7)));open_plans(w,f);return true;}   // a 방책 taken this turn does nothing until the next (22DB30); one given here works at once
    if(!force_person_field(o.b))return false;
    if(o.c) {
        uint8_t *p=person_num(w,o.c);if(!p || !force_alive(w,o.a) || person_force_of(w,p)!=o.a || field<uint8_t>(p,off::PersonStatus)==StRuler)return false;
        leave_duties(w,o.a,o.c);
    }
    if(o.b==ForceFieldAdvisor) {field<uint16_t>(f,off::ForceAdvisor)=static_cast<uint16_t>(o.c);field<uint16_t>(f,AdvisorWaitAt)=0;return true;}
    const unsigned k=o.b-ForceFieldSeat;council_seat(f,k/CouncilSeats,k%CouncilSeats)=static_cast<uint16_t>(o.c);council_wait(f,k/CouncilSeats,k%CouncilSeats)=0;   // at work from the start
    close_council_row(f,k/CouncilSeats);
    return true;
}
// ---- a new ruler (RulerSet force a, officer b). As the succession leaves it (28DF20, 26E5E0) without its story: he lives where the old one lived, leads the
// first corps and governs that town; the old ruler serves him. The council stays (the player may want it), only the new ruler leaves his seat; where the two
// follow another 주의 the seats opened later are gone (26E5E0) and settle_council sends home who has none.
inline bool ruler_set_check(const World &w,unsigned force,unsigned person) {
    uint8_t *p=force_alive(w,force)?person_num(w,person):nullptr;if(!p || !force_ruler(w,force))return false;
    const unsigned st=field<uint8_t>(p,off::PersonStatus);
    return (st==StGovernor || st==StPlain) && person_force_of(w,p)==force;
}
inline bool apply_ruler_set(const World &w,const Op &o) {
    if(!op_valid(o) || !ruler_set_check(w,o.a,o.b))return false;
    uint8_t *f=force_at(w,o.a),*was=force_ruler(w,o.a),*now=person_num(w,o.b);const unsigned old=person_number(was),seat=field<uint16_t>(was,off::PersonHome);
    const unsigned home=field<uint16_t>(now,off::PersonHome);
    if(home!=seat)repick_governor(w,home,o.b);
    leave_duties(w,o.a,o.b);
    field<uint16_t>(now,off::PersonHome)=static_cast<uint16_t>(seat);field<uint16_t>(now,off::PersonLocation)=static_cast<uint16_t>(seat);
    const uint8_t corps=field<uint8_t>(was,off::PersonCorps);field<uint8_t>(now,off::PersonCorps)=corps;
    field<uint8_t>(now,off::PersonStatus)=StRuler;field<uint8_t>(was,off::PersonStatus)=StPlain;
    std::swap(field<uint8_t>(now,off::PersonPost),field<uint8_t>(was,off::PersonPost));   // the ruler's post goes with the seat
    field<uint8_t>(now,off::PersonLoyalty)=field<uint8_t>(was,off::PersonLoyalty);field<uint8_t>(was,off::PersonLoyalty)=100;
    if(uint8_t *c=corps_at(w,corps))if(field<uint16_t>(c,off::CorpsLeader)==old)field<uint16_t>(c,off::CorpsLeader)=static_cast<uint16_t>(o.b);
    if(uint8_t *b=base_at(w,seat))field<uint16_t>(b,off::BaseGovernor)=static_cast<uint16_t>(o.b);
    field<uint16_t>(f,off::ForceRuler)=static_cast<uint16_t>(o.b);
    pass_treasures(w,old,o.b,true);
    if(field<uint8_t>(was,0x14C)!=field<uint8_t>(now,0x14C))for(unsigned r=0;r<CouncilRows;++r)f[CouncilExtraAt+r*CouncilStep]=0;
    return true;
}
// ---- policies that give a trait: the level each force has of each such policy (the ruler always, the 군사 and the council while they wait for nothing; 26C340)
template<class Fn> inline void each_at_work(const World &w,uint8_t *f,Fn fn) {
    const auto one=[&](unsigned who) {if(uint8_t *p=who?person_num(w,who):nullptr)fn(p);};
    one(field<uint16_t>(f,off::ForceRuler));
    if(!field<uint16_t>(f,AdvisorWaitAt))one(field<uint16_t>(f,off::ForceAdvisor));
    for(unsigned r=0;r<CouncilRows;++r)for(unsigned k=0;k<CouncilSeats;++k)if(!council_wait(f,r,k))one(council_seat(f,r,k));
}
// words = PolicyTrait values by policy. more(p) = the levels the original adds for merit (2ABF60(p, 3)). Returns the traits every officer of the force has, at most `most`.
template<class More> inline unsigned force_policy_traits(const World &w,unsigned force,const uint32_t *words,More more,uint16_t *out,unsigned most) {
    uint8_t *f=force_alive(w,force)?force_at(w,force):nullptr;if(!f)return 0;
    uint8_t level[MaxPolicy+1]={};unsigned n=0;
    each_at_work(w,f,[&](uint8_t *p) {
        const unsigned id=field<uint8_t>(p,0x14D);if(!id || id>MaxPolicy || !words[id])return;
        level[id]=static_cast<uint8_t>(std::min(10u,level[id]+std::min(10u,static_cast<unsigned>(field<uint8_t>(p,0x182))+more(p))));
    });
    for(unsigned id=1;id<=MaxPolicy && n<most;++id)if(level[id] && level[id]>=policy_trait_level(words[id]) && policy_trait_number(words[id])) {
        const uint16_t t=static_cast<uint16_t>(policy_trait_number(words[id]));bool has=false;for(unsigned k=0;k<n;++k)has=has || out[k]==t;
        if(!has)out[n++]=t;
    }
    return n;
}
