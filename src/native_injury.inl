#include "base_roster.h"
#include "game_addresses.h"
/* Existing AI/UI caller threads only. Manual dispatchers are not hooked. */
static bool injury_auto_district(Obj district) {
    if(!valid(district))return false;
    Obj root=world(),context=root?pointer(root,0x871E8):nullptr;
    return context && district!=fn<Obj(__fastcall *)(Obj)>(GA(GA_330B50))(context);
}
static bool injury_owned(Obj person,Obj force) {
    return valid(person) && person[0xE6]>=2 && person[0xE6]<=4 && personnel_force(person)==force;
}
// Herbalism government planning is a computer-force aid only. A player's
// delegated district shares the force-wide government slots, so planning
// there would overwrite the player's own personnel policy choices.
static bool injury_player_force(Obj force) {
    Obj root=world(),context=root?pointer(root,0x871E8):nullptr;
    if(!context || !valid(force))return false;
    Obj player=fn<Obj(__fastcall *)(Obj)>(GA(GA_330B90))(context);
    return valid(player) && player==force;
}
static bool injury_force_needs_herb(Obj force) {
    for(unsigned id=1;id<=6000;++id) {
        Obj p=table(0x158,id,6000);
        if(injury_owned(p,force) && !personnel::may_auto_work(p[0x161]))return true;
    }
    return false;
}
static unsigned injury_list_size(GameList &list) {
    unsigned n=0;for(Link *l=list_first(list);l;l=l->next)++n;return n;
}
// 2026-12-09 policy package (user 「우리 우선순위랑 본초학 그리고 시설개발까지 원패키지로 조절하는거 맞지? 본초학 시정때는
// 플레이어위임군단에도 적용된다거나 시정상한을 뚫고 적용된다거나하는 버그가 있었는데 그것도 잘살펴보고. / 그리고 시정 코스트 할인이랑 이런거
// 잘 적용해서 우선순위에따라 배치했으면 좋겠어 / 인사를 최우선순위에 두고 그다음 지원 그다음 전투 그다음 내정 모략 이야」; COMBAT_REDESIGN
// 10.23): one planner replaces the old 시설개발 cap (local475..476), the herb insertion (local264) and its 모략 eviction.
// The original 263520 empties the five rows and plans from scratch each time (rules_domestic 8.1a); the planner then rebuilds its
// output with the same bookkeeping:
// - budget = 232500(force,1) less the ruler's 232350 cost (the advisor is not charged, as in 263520); every officer costs
//   232350(officer,&same,0) = max(1, officer+0x182 + policy+0xA2), less 3 when his principle (+0x14C) is the ruler's;
// - row slots = 22ECF0(force,row); an officer's level = min(10, 2ABF60(officer,3) + officer+0x182) for every effect of his policy;
//   the ruler's and the advisor's levels count first.
// Order: the user's lists, rows by importance 인사 > 지원 > 전투 > 내정 > 모략, then the original's own picks in the same row order.
// - 인사: 선종외시 > 수군육성 (only with the original's naval flag) > 본초학 (one officer, only when an officer is wounded) > 정령철저
// - 지원: 문사무비 > 시설개발 (Lv7..9, never 10: 투석대) > 군제개혁;  전투: 삼군강화 > 어린 > 안행 > 봉시
// - 내정: 경세제민 > 호적정비;  모략: 상병벌모 > 화계연구 > 묵수연구
// A listed policy keeps taking officers while one of its effects is under 10 (시설개발: under 7 and never reaching 10); the
// candidate whose level fits the gap goes first, then an officer already in that row of the force (no 명령서 for him), then the
// original's own pick, then the best level, then the lower cost. The original's own picks follow under its rule (one effect: level + officer <= 10; several: any under 10).
// The naval flag is the original's (8.1a step 1, user 「장강은 원작조건해도 잘채우더라고」): the force holds a city in one of two
// province sets ({기주,청주,연주,사례}, {서주,회남,양주,형주북부,형주남부}) where another force at relation < 30 holds one too;
// then 선종외시/수군육성 fill effect 14 (함선) before anything else.
// Player force (direct and delegated corps share the force's rows) and tribes: untouched. With the mod command off
// ([groups] combat) or the combat DLL absent only the herb officer is placed first and the original picks follow.
static constexpr unsigned kPolicyRows[5]={4,1,0,3,2};   // 인사 > 지원 > 전투 > 내정 > 모략
struct PolicyTier {unsigned char row,policy;};
static constexpr PolicyTier kPolicyTiers[]={
    {4,50},{4,39},{4,41},{4,37},
    {1,47},{1,13},{1,10},
    {0,46},{0,1},{0,3},{0,2},
    {3,49},{3,28},
    {2,48},{2,19},{2,21},
};
static Obj policy_definition(Obj person) {
    if(!valid(person))return nullptr;
    const unsigned id=person[0x14D];Obj policy=table(0x78D50,id<0x79?id:0,0x78);
    return valid(policy)?policy:nullptr;
}
static unsigned policy_level_of(Obj person,unsigned effect) {
    Obj policy=policy_definition(person);
    if(!policy)return 0;
    bool has=false;for(unsigned i=0;i<8;++i)if(policy[0x98+i]==effect)has=true;
    if(!has)return 0;
    const int level=fn<int(__fastcall *)(Obj,int)>(GA(GA_2ABF60))(person,3)+person[0x182];
    return level<0?0u:level>10?10u:static_cast<unsigned>(level);
}
static bool policy_effect_only(Obj person,unsigned effect) {
    Obj policy=policy_definition(person);
    if(!policy)return false;
    bool has=false;
    for(unsigned i=0;i<8;++i) {const unsigned e=policy[0x98+i];if(e==effect)has=true;else if(e>=1 && e<=100)return false;}
    return has;
}
// indep1222-3: the combat module really has its hooks (or is still waiting for 통합패치's check); a loaded but refused one does not count.
static bool policy_cap_combat_loaded() {
#ifdef SPLIT_PACKAGE
    void **owner=services::bridge_cell("combat.owner");
    return owner && InterlockedCompareExchange(reinterpret_cast<volatile LONG *>(owner),0,0)!=2;   // combat_standin::kOurs
#else
    return false;
#endif
}
static bool (*policy_cap_combat)()=&policy_cap_combat_loaded;   // fixture seam
static unsigned policy_force_id(Obj force) {
    return valid(force)?(*reinterpret_cast<unsigned(__fastcall **)(Obj)>(pointer(force,0)+0x60))(force):0;
}
// 263520 step 1, in its order: per set, walking the cities, an own city marks the set; another force's city sets "hostile" to
// relation (own force byte +0x13+id) < 30 (grade < 2, thresholds 1/30); an unowned city leaves it; own and hostile = flag.
static bool policy_naval_flag_native(Obj force) {
    static constexpr unsigned char sets[2][5]={{3,4,7,9,0},{5,6,12,14,15}};
    const unsigned self=policy_force_id(force);
    if(!self)return false;
    for(const auto &set:sets) {
        bool own=false,hostile=false;
        for(unsigned id=1;id<=base_roster::last_city();++id)if(base_roster::city(id)) {
            Obj city=fn<Obj(__fastcall *)(Obj,unsigned)>(GA(GA_32E3B0))(world(),id);
            if(!valid(city))continue;
            bool member=false;for(unsigned char s:set)if(city[0xCE]==s)member=true;
            if(!member)continue;
            Obj owner=fn<Obj(__fastcall *)(Obj)>(GA(GA_22E3E0))(city);
            const unsigned other=policy_force_id(valid(owner)?owner:nullptr);
            if(other==self)own=true;
            else if(other)hostile=(other<0x34?force[0x13+other]:0u)<30u;
            if(own && hostile)return true;
        }
    }
    return false;
}
static bool (*policy_naval_flag)(Obj)=&policy_naval_flag_native;   // fixture seam
struct PolicyPlan {
    Obj force=nullptr,ruler=nullptr,advisor=nullptr;
    int budget=0,used=0;
    int orders=0;                // 명령서 left for officers new to their row (53B80 charges them; seated officers are free)
    bool orders_free=false;      // the daily herb path writes rows itself (2EFA70) and spends no 명령서
    unsigned slots[5]={},count[5]={};
    Obj rows[5][7]={};
    int level[101]={};
    std::vector<Obj> pool;       // eligible officers, each placed at most once
    std::vector<Obj> placed;
    GameList *base=nullptr;      // the original's output rows (its own picks)
};
static unsigned policy_officer_level(Obj p) {
    Obj policy=policy_definition(p);
    if(!policy)return 0;
    for(unsigned i=0;i<8;++i)if(policy[0x98+i]>=1 && policy[0x98+i]<=100)return policy_level_of(p,policy[0x98+i]);
    return 0;
}
static int policy_cost(Obj p) {
    if(!valid(p))return 0;
    unsigned same=0;
    return static_cast<int>(fn<unsigned(__fastcall *)(Obj,unsigned *,int)>(GA(GA_232350))(p,&same,0));
}
static void policy_count(PolicyPlan &plan,Obj p) {
    Obj policy=policy_definition(p);
    if(!policy)return;
    const int add=static_cast<int>(policy_officer_level(p));
    for(unsigned i=0;i<8;++i) {const unsigned e=policy[0x98+i];if(e>=1 && e<=100)plan.level[e]+=add;}
}
// strict: the original's rule for its own picks (one effect: no level past 10); otherwise any effect still under 10.
// 시설개발 (effect 13 alone) in both: only while under 7 and never reaching 10.
static bool policy_wanted(const PolicyPlan &plan,Obj p,bool strict) {
    Obj policy=policy_definition(p);
    if(!policy)return false;
    const int add=static_cast<int>(policy_officer_level(p));
    if(add<=0)return false;
    unsigned effects=0;bool open=false;
    for(unsigned i=0;i<8;++i) {const unsigned e=policy[0x98+i];if(e>=1 && e<=100) {++effects;if(plan.level[e]<10)open=true;}}
    if(policy_effect_only(p,13))return plan.level[13]<7 && plan.level[13]+add<10;
    if(effects==1 && strict) {for(unsigned i=0;i<8;++i){const unsigned e=policy[0x98+i];if(e>=1 && e<=100)return plan.level[e]+add<=10;}}
    return open;
}
static bool policy_placed(const PolicyPlan &plan,Obj p) {
    for(Obj q:plan.placed)if(q==p)return true;
    return false;
}
static bool policy_in_force_row(Obj force,Obj p,unsigned row) {
    for(unsigned i=0;i<7;++i)if(table(0x158,word(force,0x54+row*0x1E+i*2),6000)==p)return true;
    return false;
}
static bool policy_fits(const PolicyPlan &plan,Obj p,unsigned row) {
    if(!plan.orders_free && plan.orders<=0 && !policy_in_force_row(plan.force,p,row))return false;
    return plan.count[row]<plan.slots[row] && plan.count[row]<7 && plan.used+policy_cost(p)<=plan.budget;
}
static void policy_place(PolicyPlan &plan,Obj p,unsigned row) {
    if(!policy_in_force_row(plan.force,p,row))--plan.orders;
    plan.rows[row][plan.count[row]++]=p;plan.used+=policy_cost(p);plan.placed.push_back(p);policy_count(plan,p);
}
static int policy_gap(const PolicyPlan &plan,Obj p) {   // the most open effect of his policy
    Obj policy=policy_definition(p);int gap=0;
    if(policy)for(unsigned i=0;i<8;++i) {const unsigned e=policy[0x98+i];if(e>=1 && e<=100 && 10-plan.level[e]>gap)gap=10-plan.level[e];}
    return gap;
}
static bool policy_in_base(const PolicyPlan &plan,Obj p);
// better(a,b): a level within the gap beats one past it; then an officer already in the force's row (no 명령서), then one the
// original picked; then within the gap the higher level, past it the lower; then the lower cost, then the lower id.
static bool policy_better(const PolicyPlan &plan,Obj a,Obj b,unsigned row) {
    const int la=static_cast<int>(policy_officer_level(a)),lb=static_cast<int>(policy_officer_level(b)),gap=policy_gap(plan,a);
    const bool fa=la<=gap,fb=lb<=gap;
    if(fa!=fb)return fa;
    const bool ka=policy_in_force_row(plan.force,a,row),kb=policy_in_force_row(plan.force,b,row);
    if(ka!=kb)return ka;
    const bool ba=policy_in_base(plan,a),bb=policy_in_base(plan,b);
    if(ba!=bb)return ba;
    if(la!=lb)return fa?la>lb:la<lb;
    const int ca=policy_cost(a),cb=policy_cost(b);
    if(ca!=cb)return ca<cb;
    return word(a,0x10)<word(b,0x10);
}
static void policy_fill_tier(PolicyPlan &plan,unsigned row,unsigned id,unsigned most=7) {
    for(unsigned taken=0;taken<most;++taken) {
        Obj best=nullptr;
        for(Obj p:plan.pool) {
            if(p[0x14D]!=id || policy_placed(plan,p) || !policy_wanted(plan,p,false) || !policy_fits(plan,p,row))continue;
            if(!best || policy_better(plan,p,best,row))best=p;
        }
        if(!best)return;
        policy_place(plan,best,row);
    }
}
// ui1213-62 (user 「장강에 있으면 수군육성 Lv10 찍는거 뭔가 이상하네.. 군사 시정까지 계산을 안하는거같아. 수군육성 Lv10을 낮추면
// 본초학을 넣으면 안되는데」): 함선 (effect 14) is filled to 10 by 선종외시 and 수군육성 together, judged on effect 14 alone (the old
// fill took 선종외시 while any of its five effects was under 10, so low 선종외시 officers could use the 인사 slots before 수군육성).
// The ruler's and the advisor's levels are already counted, as 263520 does (it adds the chosen advisor's effects, then fills 0xE).
// Pick: a level within the 함선 gap beats one past it; then an officer already in the row; then the original's pick; then within
// the gap the higher level, past it the lower; then 선종외시 before 수군육성; then the lower cost, the lower id.
static void policy_fill_naval(PolicyPlan &plan,int target=10) {
    while(plan.level[14]<target) {
        const int gap=target-plan.level[14];
        Obj best=nullptr;int best_level=0;
        for(Obj p:plan.pool) {
            if((p[0x14D]!=50 && p[0x14D]!=39) || policy_placed(plan,p) || !policy_fits(plan,p,4))continue;
            const int level=static_cast<int>(policy_level_of(p,14));
            if(level<=0)continue;
            bool better=!best;
            if(!better) {
                const bool fa=level<=gap,fb=best_level<=gap;
                const bool ka=policy_in_force_row(plan.force,p,4),kb=policy_in_force_row(plan.force,best,4);
                const bool ba=policy_in_base(plan,p),bb=policy_in_base(plan,best);
                if(fa!=fb)better=fa;
                else if(ka!=kb)better=ka;
                else if(ba!=bb)better=ba;
                else if(level!=best_level)better=fa?level>best_level:level<best_level;
                else if(p[0x14D]!=best[0x14D])better=p[0x14D]==50;
                else if(policy_cost(p)!=policy_cost(best))better=policy_cost(p)<policy_cost(best);
                else better=word(p,0x10)<word(best,0x10);
            }
            if(better) {best=p;best_level=level;}
        }
        if(!best)return;
        policy_place(plan,best,4);
    }
}
// Without the priority lists (mod command off, or the daily herb path) the 본초학 officer would go first and the given 인사 row
// after it, so a full row or a short budget dropped its last officer, a 수군육성 one included. With the naval flag the given row's
// 함선 officers are kept before the 본초학 officer, which then takes only what is left.
static void policy_keep_naval(PolicyPlan &plan) {
    for(Link *l=list_first(plan.base[4]);l;l=l->next) {
        Obj p=l->value;Obj policy=policy_definition(p);
        if(!policy || policy[0xA0]!=4 || policy_placed(plan,p) || p==plan.ruler || p==plan.advisor)continue;
        if(policy_level_of(p,14)==0 || !policy_fits(plan,p,4))continue;
        policy_place(plan,p,4);
    }
}
static bool policy_in_base(const PolicyPlan &plan,Obj p) {
    for(unsigned r=0;r<5;++r)for(Link *l=list_first(plan.base[r]);l;l=l->next)if(l->value==p)return true;
    return false;
}
// 263520 step 2 candidates: owned (+0xE6 2..4), not busy (234AB0(p,0)==0), +0x15E bit 14 clear, a valid policy of row 0..4;
// never the ruler or the advisor. A new pick must also be healthy; the original's picks and the force's current officers stay
// eligible as the original left them.
static void policy_collect(PolicyPlan &plan) {
    for(unsigned id=1;id<=6000;++id) {
        Obj p=table(0x158,id,6000);
        if(!injury_owned(p,plan.force) || p==plan.ruler || p==plan.advisor)continue;
        Obj policy=policy_definition(p);
        if(!policy || p[0x14D]==0 || policy[0xA0]>4)continue;
        if(fn<int(__fastcall *)(Obj,int)>(GA(GA_234AB0))(p,0)!=0 || (word(p,0x15E)&0x4000))continue;
        if(!personnel::may_auto_work(p[0x161]) && !policy_in_base(plan,p) && !policy_in_force_row(plan.force,p,policy[0xA0]))continue;
        plan.pool.push_back(p);
    }
}
static void policy_plan_build(PolicyPlan &plan,Obj force,Obj advisor,GameList *rows,bool orders_free) {
    plan.force=force;plan.base=rows;plan.orders_free=orders_free;
    plan.ruler=table(0x158,word(force,0x10),6000);
    plan.advisor=valid(advisor)?advisor:table(0x158,word(force,0x52),6000);
    if(!valid(plan.advisor))plan.advisor=nullptr;
    plan.budget=fn<int(__fastcall *)(Obj,int)>(GA(GA_232500))(force,1);
    plan.used=policy_cost(plan.ruler);
    // 263520 adds an officer only while 명령서 > 0 (230270(force)+0x14); a new advisor costs one (53B80 / 51FF0). Planning past
    // it would let 53B80 revert rows 0..4 and mix old rows (an old uncapped 시설개발 included) with the new ones.
    {Obj corps=fn<Obj(__fastcall *)(Obj)>(GA(GA_230270))(force);plan.orders=valid(corps)?corps[0x14]:0;}
    if(valid(advisor) && word(force,0x52)!=word(advisor,0x10))--plan.orders;
    for(unsigned r=0;r<5;++r) {const int s=fn<int(__fastcall *)(Obj,unsigned)>(GA(GA_22ECF0))(force,r);plan.slots[r]=s<0?0u:s>7?7u:static_cast<unsigned>(s);}
    policy_count(plan,plan.ruler);
    if(plan.advisor && plan.advisor!=plan.ruler)policy_count(plan,plan.advisor);
    policy_collect(plan);
}
// ui1213-63 (user 「인사시정을 다 채우고도 Lv10이 모자라면 군사를 포함해서 다시 검토해봐야돼 … 1. best 인사시정만 LV10 2. 차악 군사시정까지
// 합쳐서 LV10검토 안되면 LV5까지」): 함선 target 10 with the original's 군사 and the 인사 row only; else 10 with another 군사; else the same
// two tries for 5; else as far as the original's 군사 and the 인사 row go. Another 군사 follows the original's own rule (263520 step 5):
// an eligible officer (the pool) with 지력 231770(p,2,0xFFE) >= 70 (DAT_141A4B570, 대도서관 8.1a), tried in its order (지력 high, id
// low); a new 군사 costs one 명령서 (51FF0), counted by policy_plan_build. Only on the 10-day node (53B80 applies it with 2F1780).
static constexpr int kPolicyAdvisorWits=70;
static Obj policy_fill_naval_advisor(PolicyPlan &plan,Obj force,Obj advisor,GameList *rows,bool orders_free) {
    std::vector<Obj> candidates;
    for(Obj p:plan.pool) {
        if(policy_level_of(p,14)==0)continue;
        if(fn<int(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_231770))(p,2,0xFFE)<kPolicyAdvisorWits)continue;
        candidates.push_back(p);
    }
    std::stable_sort(candidates.begin(),candidates.end(),[](Obj a,Obj b) {
        const int wa=fn<int(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_231770))(a,2,0xFFE),
                  wb=fn<int(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_231770))(b,2,0xFFE);
        return wa!=wb?wa>wb:word(a,0x10)<word(b,0x10);
    });
    const PolicyPlan start=plan;
    for(const int target:{10,5}) {
        PolicyPlan own=start;policy_fill_naval(own,target);
        if(own.level[14]>=target) {plan=own;return advisor;}
        for(Obj c:candidates) {
            PolicyPlan other;policy_plan_build(other,force,c,rows,orders_free);
            if(other.orders<0)continue;
            policy_fill_naval(other,target);
            if(other.level[14]>=target) {plan=other;return c;}
        }
    }
    plan=start;policy_fill_naval(plan);
    return advisor;
}
static bool policy_plan_run(Obj force,Obj advisor,GameList *rows,bool priorities,bool herb,bool orders_free=false,Obj *advisor_out=nullptr) {
    PolicyPlan plan;policy_plan_build(plan,force,advisor,rows,orders_free);
    Obj chosen=advisor;
    const bool naval_force=(priorities || herb) && policy_naval_flag(force),naval=priorities && naval_force;
    if(naval)chosen=policy_fill_naval_advisor(plan,force,advisor,rows,orders_free);   // 함선 before anything else
    else if(naval_force && herb)policy_keep_naval(plan);   // the 본초학 officer never pushes out a 함선 officer
    for(const PolicyTier &t:kPolicyTiers) {
        if(t.policy==41) {if(herb)policy_fill_tier(plan,4,41,1);continue;}
        if(!priorities || (t.policy==39 && !naval))continue;
        policy_fill_tier(plan,t.row,t.policy);
    }
    for(unsigned r:kPolicyRows)for(Link *l=list_first(rows[r]);l;l=l->next) {   // the original's own picks
        Obj p=l->value;Obj policy=policy_definition(p);
        if(!policy || policy[0xA0]!=r || policy_placed(plan,p) || p==plan.ruler || p==plan.advisor)continue;
        if(priorities && !policy_wanted(plan,p,true))continue;
        if(!policy_fits(plan,p,r))continue;
        policy_place(plan,p,r);
    }
    bool changed=false;
    for(unsigned r=0;r<5;++r) {
        unsigned i=0;bool same=true;
        for(Link *l=list_first(rows[r]);l;l=l->next,++i)if(i>=plan.count[r] || plan.rows[r][i]!=l->value)same=false;
        if(i!=plan.count[r])same=false;
        if(same)continue;
        changed=true;
        std::vector<Obj> old;for(Link *l=list_first(rows[r]);l;l=l->next)old.push_back(l->value);
        for(Obj p:old)personnel_remove(rows[r],p);
        for(unsigned k=0;k<plan.count[r];++k)list_add(rows[r],plan.rows[r][k]);
    }
    log_event("ai_policy_plan",word(force,0x10),static_cast<unsigned>(plan.used)|(static_cast<unsigned>(plan.budget)<<16),
        (naval?1u:0u)|(herb?2u:0u)|(priorities?4u:0u)|(changed?8u:0u)|(naval_force?16u:0u)|(static_cast<unsigned>(plan.level[13])<<8)|
        (static_cast<unsigned>(plan.level[14])<<16));
#ifndef NO_RUNTIME_LOG
    if(naval_force)log_event("ai_policy_naval",word(force,0x10),plan.advisor?word(plan.advisor,0x10):0u,
        static_cast<unsigned>(plan.level[14])|(chosen!=advisor?0x100u:0u));
#endif
    if(advisor_out)*advisor_out=chosen;
    return changed;
}
static bool policy_priorities_on() {return mod_features.ai_policy_cap && policy_cap_combat();}
static bool policy_herb_due(Obj force) {return enabled && mod_features.injury_herbal && injury_force_needs_herb(force);}
static Obj __fastcall injury_government_selection(Obj force,Obj layout,GameList *lists) { COST_SCOPE("injury_injury_government_selection");
    Obj advisor=fn<Obj(__fastcall *)(Obj,Obj,GameList *)>(GA(GA_263520))(force,layout,lists);
    if(!lists || !valid(force) || tribe_force_object(force) || injury_player_force(force))return advisor;   // tribe_hands_off; player
    const bool priorities=policy_priorities_on(),herb=policy_herb_due(force);
    Obj chosen=advisor;
    if(priorities || herb)policy_plan_run(force,advisor,lists,priorities,herb,false,&chosen);
    return chosen;
}
static unsigned __fastcall injury_rumor_actors(Obj district,GameList *actors,int sort) { COST_SCOPE("injury_injury_rumor_actors");
    unsigned result=fn<unsigned(__fastcall *)(Obj,GameList *,int)>(GA(GA_6DD230))(district,actors,sort);
    if(enabled && actors) {personnel_filter_wounded(*actors);result=injury_list_size(*actors);}
    return result;
}
static void injury_synchronize_city(Obj city) {
    COST_SCOPE("injury_synchronize_city");
    if(!valid(city))return;
    auto get_district=*reinterpret_cast<Obj(__fastcall **)(Obj)>(pointer(city,0)+0x80);
    Obj district=get_district(city);
    if(!injury_auto_district(district))return;
    Obj force=table(0xDF30,district[0x10],51);
    if(!valid(force) || tribe_force_object(force))return;   // tribe_hands_off
    // v12.8: removal of wounded assignments = protection; herb planning = injury_herbal.
    if(mod_features.injury) {
    for(unsigned off:{0xCAu,0xCCu}) {
        Obj p=table(0x158,word(city,off),6000);
        if(injury_owned(p,force) && personnel_district(p)==district && !personnel::may_auto_work(p[0x161])) {
            *reinterpret_cast<unsigned short *>(city+off)=0;
            log_event("wounded_military_assignment_removed",word(p,0x10),p[0x161],off);
        }
    }
    // Remove regional assignments through native bookkeeping, so an injured
    // officer's area vector cannot keep driving automatic development.
    for(unsigned id=1;id<=6000;++id) {
        Obj p=table(0x158,id,6000);
        if(!injury_owned(p,force) || personnel_district(p)!=district || personnel::may_auto_work(p[0x161]))continue;
        if(dword(p,0x1E8))fn<int(__fastcall *)(Obj,int,int)>(GA(GA_29DE10))(p,1,0);
        for(unsigned i=0;i<3;++i)if(word(force,0x196+i*2)==id) {
            *reinterpret_cast<unsigned short *>(force+0x196+i*2)=0;force[0x19C+i]=0;
        }
    }
    }
    // 2026-12-09 policy package: a wounded officer with no 본초학 level in the force's rows gets one 본초학 officer at once, first
    // within the budget and the slots, the current rows after it (the full priority plan stays with 263520, which pays 명령서);
    // never for the player force.
    if(!policy_herb_due(force) || injury_player_force(force))return;
    Obj ruler=table(0x158,word(force,0x10),6000),adv=table(0x158,word(force,0x52),6000);
    unsigned herb=policy_level_of(ruler,41)+(adv!=ruler?policy_level_of(adv,41):0u);
    GameList rows[5];
    for(unsigned r=0;r<5;++r) {
        list_init(rows[r],GA(GA_13466B0));
        for(unsigned i=0;i<7;++i) {
            Obj p=table(0x158,word(force,0x54+r*0x1E+i*2),6000);
            if(valid(p)) {list_add(rows[r],p);herb+=policy_level_of(p,41);}
        }
    }
    auto row_changed=[force](GameList &list,unsigned r) {   // against the row's valid officers in order (as built above)
        Obj now[7];unsigned n=0;
        for(unsigned i=0;i<7;++i) {Obj p=table(0x158,word(force,0x54+r*0x1E+i*2),6000);if(valid(p))now[n++]=p;}
        unsigned i=0;
        for(Link *l=list_first(list);l;l=l->next,++i)if(i>=n || now[i]!=l->value)return true;
        return i!=n;
    };
    if(!herb && policy_plan_run(force,valid(adv)?adv:nullptr,rows,false,true,true))
        for(unsigned r:{2u,3u,0u,1u,4u})   // the rows that give way (모략 first) before the 인사 row gains the officer (local264)
            if(row_changed(rows[r],r))fn<void(__fastcall *)(Obj,unsigned,GameList *,int)>(GA(GA_2EFA70))(force,r,&rows[r],0);
    for(unsigned r=0;r<5;++r)list_free(rows[r]);
}
static uint64_t __fastcall injury_departure_create(Obj node,Obj context,Obj subject) { COST_SCOPE("injury_departure_create");
    if(enabled) {
        Obj output=personnel_context_object(node,context,0x38);
        if(output)for(Link *l=list_first(*reinterpret_cast<GameList *>(output));l;l=l->next) {
            Obj p=valid(l->value)?table(0x158,word(l->value,0x12),6000):nullptr;
            if(valid(p) && !personnel::may_auto_work(p[0x161]) && !tribe_person(p))return 2;   // tribe_hands_off
        }
    }
    return fn<Execute>(GA(GA_365A0))(node,context,subject);
}
static uint64_t __fastcall injury_dual_destruction(Obj n,Obj c,Obj s) { COST_SCOPE("injury_dual_destruction");return personnel_healthy_command(n,c,s,GA(GA_53270),0x3C);}
static uint64_t __fastcall injury_estrange(Obj n,Obj c,Obj s) { COST_SCOPE("injury_estrange");return personnel_healthy_command(n,c,s,GA(GA_533F0),0x3C);}
static uint64_t __fastcall injury_hidden_poison(Obj n,Obj c,Obj s) { COST_SCOPE("injury_hidden_poison");return personnel_healthy_command(n,c,s,GA(GA_54110),0x3C);}

static uint64_t __fastcall injury_spy_away(Obj n,Obj c,Obj s) { COST_SCOPE("injury_spy_away");return personnel_healthy_command(n,c,s,GA(GA_54BC0),0x3C);}
