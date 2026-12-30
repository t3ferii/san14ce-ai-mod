// [personnel] local56 corps_domestic (user 2026-11-11), computer corps only: never the player's direct or delegated corps
// (2350F0 = corps of the player force), off = original.
//  ai_search2   "탐색교정을 삼갤 주딱으로 출처해주고 네가 제안한 방식대로": 출처 삼갤 주딱 SAN14_AISearch v1.1 (기능확장 v9).
//    The original corps tree runs its search subtree twice a turn (N838~N856: 1st pass officers with politics >= 60; 2nd pass
//    at the end of the corps turn, every waiting officer with an 81% roll, sent to own areas with nothing left to find).
//    The original mod rewrote the six condition constants by scanning all writable process memory (v1.0 about 4 GB, v1.1 about
//    1.9 GB) and, with the 5-minute limit patched out by another pack, rescanned every 5 s when the targets were not found.
//    Here the search command node (CCommandExecutionSearchNode 54AD0, already wrapped by personnel_search_command) refuses the
//    command while the phase variable 0xED5CAFE8 (보조값0287) is >= 1 for a computer corps. No memory scan, no thread.
//  officer_first "컴퓨터군단의 모병과 훈련 내정 우선순위를 높였으면": the recruit and training officer bundles (N2518 / N2570,
//    per city after 담당관후보선정 N2507) are gated by "player corps OR progress check(corps, 30)" (condition 116, A9960). When the
//    player holds under 30% of the cities that check passes a computer corps only on turns where
//    (corps index + world+0x454 + world+0x45C) % 3 <= min(level, 2), i.e. one turn in three at the lowest level. For a computer
//    corps the next two condition-116 checks after N2507 (exactly those two gates; the decorator links its subtrees inline) pass,
//    so the two officer bundles run every turn. Gold, troop and allowance rules of the bundles stay original.
#include "base_roster.h"
#include "personnel_parts.h"   // the pieces publish reports
#include "game_addresses.h"
#include "computer_tactics.h"
namespace corps_domestic {
static constexpr unsigned kPhaseVar=0xED5CAFE8u,kCorpsVar=0xD6A5EAAEu;
static Obj corps_of(Obj context,unsigned var) {
    Obj blackboard=context?fn<Obj(__fastcall *)(Obj)>(GA(GA_1137FF0))(context):nullptr,corps=nullptr;
    if(!blackboard || !fn<char(__fastcall *)(Obj,unsigned,Obj *,int)>(GA(GA_B28D20))(blackboard,var,&corps,0) || !valid(corps))return nullptr;
    return corps;
}
// Demo play (game +0x3A == 0) hands the player's corps to the computer too, although 2350F0 still names them.
static bool demo_play() {Obj root=world();Obj ctx=root?pointer(root,0x871E8):nullptr;return ctx && ctx[0x3A]==0;}
static bool computer(Obj corps) {return corps && !tribe_force_id(corps[0x10]) && (demo_play() || fn<int(__fastcall *)(Obj)>(GA(GA_2350F0))(corps)==0);}   // tribe_hands_off
static bool skip_second_search(Obj context) { COST_SCOPE("corps_domestic:skip_second_search");
    if(!mod_features.ai_search2 || !context)return false;
    Obj blackboard=fn<Obj(__fastcall *)(Obj)>(GA(GA_1137FF0))(context);int phase=0;
    if(!blackboard || !fn<char(__fastcall *)(Obj,unsigned,int *,int)>(GA(GA_B28BB0))(blackboard,kPhaseVar,&phase,0) || phase<1)return false;
    Obj corps=corps_of(context,kCorpsVar);
    if(!computer(corps))return false;
#ifndef NO_RUNTIME_LOG
    static volatile LONG lines;
    if(InterlockedIncrement(&lines)<=300)log_event("ai_search2_skipped",word(corps,0x10),static_cast<unsigned>(phase),0);
#endif
    return true;
}
// local150 ai_learn (user 2026-11-14 "남는 명령서를 컴퓨터 군단들이 전법 배우는데 썼으면 ... 원래 2차 탐색할 함수 호출경로에
// 컴퓨터군단 (플레이어, 플레이어위임군단 제외)이 전법배우는 경로를 넣는거지 ... 이미 10개를 배운 무장들도 ... 남은 전법은 계속 지우고
// 새로 배워서 경험치 올려야해"): where ai_search2 refuses the second search of a computer corps officer, that officer learns
// one tactic instead, through the original learning function the original AI learn node uses (CCommandExecutionLearnNode
// 54330 -> 1F18E0 args {officer, book, 0, 22E450(officer)}): it takes one book of the force's stock (+0x120[book index],
// book table world+0x79118, book +0x52 = tactic id), one 명령서 (cost 1A4B5CC) and adds the force's 주의 experience. The
// book is the best one by computer_tactics.h for his type that he does not know and one of his formations can use (the
// native learn-window grey-out rule). An officer with 10 tactics first drops his worst tactic when ctac::replace allows
// it (never a unique one; the free "rest" ones churn for the experience); the slot bytes (+0x130[10]) are shifted and
// restored if the original call refuses.
static bool learn_usable(Obj person,Obj tactic) {
    for(unsigned at=0x77428;at<0x774D0;at+=8) {
        Obj form=pointer(world(),at);if(!valid(form))continue;
        const unsigned f=fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F7A0))(form);
        if(f>20 || !(dword(tactic,0x6C)>>f&1))continue;
        if(form[0x7E]==2?fn<unsigned(__fastcall *)(Obj)>(GA(GA_43660))(person)==f:fn<int(__fastcall *)(Obj,unsigned)>(GA(GA_233CF0))(person,f)!=0)return true;
    }
    return false;
}
static Obj tactic_entry(unsigned t) {Obj e=t && t<=200?pointer(world(),0x774D0+t*8):nullptr;return valid(e)?e:nullptr;}
static void learn_instead(Obj officer) { COST_SCOPE("corps_domestic:learn_instead");
    if(!mod_features.ai_learn || !valid(officer))return;
    const unsigned pid=word(officer,0x10);
    if(pid-5101u<100u || pid-4101u<100u)return;   // the special officer ranges 22BD60 treats apart
    Obj source=fn<Obj(__fastcall *)(Obj)>(GA(GA_22E450))(officer);if(!valid(source))return;
    Obj orders=fn<Obj(__fastcall *)(Obj)>(GA(GA_230270))(source);
    const unsigned cost=(std::max)(1u,dword(image,GA(GA_1A4B5CC)));
    if(!valid(orders) || orders[0x14]<cost)return;
    const int war=fn<int(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_231770))(officer,1,0xFFF);
    const int intelligence=fn<int(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_231770))(officer,2,0xFFF);
    const bool martial=war>=intelligence;
    unsigned char before[10];memcpy(before,officer+0x130,10);
    unsigned used=0;bool known[201]={};
    for(unsigned i=0;i<10;++i) {const unsigned t=before[i];if(tactic_entry(t)) {++used;known[t]=true;}}
    // local153 (user 2026-11-14 "군주가 시정 칸을 확장하는 주의의 시정 레벨이 10레벨 최대면 전법은 10개 배운 무장은 더이상 습득하는거
    // 멈추고 덜배운 무장만 습득"): the learning's force experience (1F18E0 -> 259F80, force +0x164) only raises the force's level
    // (22D8E0, 10 = top); at 10 an officer with a full list no longer churns his spare tactics, one with free slots still learns.
    if(used>=10 && fn<int(__fastcall *)(Obj)>(GA(GA_22D8E0))(source)>=10)return;
    Obj best_book=nullptr;unsigned best=0,best_index=0;
    for(unsigned i=0;i<31;++i) {
        Obj book=pointer(world(),0x79118+i*8);if(!valid(book))continue;
        const unsigned index=fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F800))(book);
        if(index<1 || index>30 || !word(source,0x120+index*2))continue;
        const unsigned t=book[0x52];Obj tactic=tactic_entry(t);
        if(!tactic || known[t] || !learn_usable(officer,tactic) || !ctac::trade_fit(t,war,intelligence))continue;   // local362
        if(!best || ctac::rank(t,martial)<ctac::rank(best,martial)) {best=t;best_book=book;best_index=index;}
    }
    if(!best_book)return;
    unsigned dropped=0;
    if(used>=10) {
        unsigned worst_slot=10;
        for(unsigned i=0;i<10;++i) {
            const unsigned t=before[i];if(!tactic_entry(t) || ctac::naval(t) || ctac::unique(t))continue;   // local171: kept for good
            if(worst_slot==10 || ctac::rank(t,martial)>=ctac::rank(before[worst_slot],martial))worst_slot=i;
        }
        if(worst_slot==10 || !ctac::replace(before[worst_slot],best,martial))return;
        dropped=before[worst_slot];
        for(unsigned i=worst_slot;i<9;++i)officer[0x130+i]=officer[0x131+i];
        officer[0x139]=0;
    }
    const unsigned stock0=word(source,0x120+best_index*2),orders0=orders[0x14];
    Obj args[4]={officer,best_book,nullptr,source};
    const bool ok=fn<int(__fastcall *)(Obj *)>(GA(GA_1F18E0))(args)!=0;
    if(!ok)memcpy(officer+0x130,before,10);
    else {   // the original call takes the book and the order itself; make sure, as drag_learn_multi does
        if(word(source,0x120+best_index*2)>=stock0 && stock0)*reinterpret_cast<unsigned short *>(source+0x120+best_index*2)=static_cast<unsigned short>(stock0-1);
        if(orders[0x14]+cost>orders0)orders[0x14]=static_cast<unsigned char>(orders0>=cost?orders0-cost:0);
    }
#ifndef NO_RUNTIME_LOG
    static volatile LONG lines;
    // value = officer | learned tactic << 16 | ok << 24 | martial << 25 ; hex = dropped tactic | slots before << 8 | orders left << 16
    if(InterlockedIncrement(&lines)<=3000)
        log_event("ai_learn",pid|(best<<16)|((ok?1u:0u)<<24)|((martial?1u:0u)<<25),dropped|(used<<8)|(static_cast<unsigned>(orders[0x14])<<16),
            static_cast<unsigned>(word(source,0x120+best_index*2)));
#else
    (void)dropped;
#endif
}
// officer_first: armed by 담당관후보선정 for the corps under review; the next two condition-116 checks of that corps pass.
struct Armed {Obj world,corps;unsigned left;};
static thread_local Armed armed;
// Only a successful selection arms: a failed one ends the sequence before either gate is evaluated.
static void arm(Obj context,bool selected) {
    if(!mod_features.officer_first)return;
    Obj corps=selected?corps_of(context,kCorpsVar):nullptr;
    armed=computer(corps)?Armed{world(),corps,2}:Armed{};
}
// The dispatcher C36A0 passes four registers (A9960 reads rcx for the blackboard and r8 = {corps var, n}); all are forwarded.
using Progress=uint64_t(__fastcall *)(Obj,Obj,int *,uint64_t);
static uint64_t __fastcall progress_check(Obj a,Obj b,int *args,uint64_t d) { COST_SCOPE("corps_domestic:progress_check");
    uint64_t result=fn<Progress>(GA(GA_A9960))(a,b,args,d);
    if(!armed.left || !mod_features.officer_first)return result;   // compat1211-20: off in the mod window
    if(armed.world!=world() || !args || args[1]!=30) {armed=Armed{};return result;}
    Obj corps=corps_of(a,static_cast<unsigned>(args[0]));
    if(corps!=armed.corps) {armed=Armed{};return result;}
    --armed.left;
#ifndef NO_RUNTIME_LOG
    {static volatile LONG seen;if(InterlockedIncrement(&seen)<=300)log_event("officer_first_check",word(corps,0x10),armed.left,static_cast<unsigned>(result&0xFF));}
#endif
    if(result&0xFF)return result;
#ifndef NO_RUNTIME_LOG
    static volatile LONG lines;
    if(InterlockedIncrement(&lines)<=300)log_event("officer_first_pass",word(corps,0x10),armed.left,0);
#endif
    return 1;
}
// local362 ai_learn: the original learn node as well (CCommandExecutionLearnNode 54330, slot 134C288; it reads [node+0x38] officer and
// [node+0x3C] book through the blackboard like the search node, San14Library ai/node_kinds.md). A computer corps officer who fails
// a trade condition (ctac::trade_fit) is refused before the node takes the book or an order: the same 2 the node returns itself
// for too few orders. The player's direct and delegated corps keep the original.
// ui1210-9 (local506, user 2026-12-10 「우리 전법 배우는 로직이 플레이어 + 플레이어위임군단에도 적용되는것처럼 보임 … 하후은이 전략턴을 한번
// 돌더니 전법을 배워왔음」): no ai_learn line for him and learn_instead runs for computer corps only, so the original corps AI (a player's
// delegated corps runs it) is the likely learner. Every learn node of a player's corps is logged with its result (player_corps_learn:
// army = officer | tactic << 16, value = corps, hex = the node's result), outside NO_RUNTIME_LOG: rare, and it settles it.
static uint64_t __fastcall learn_command(Obj node,Obj context,Obj subject) { COST_SCOPE("corps_domestic:learn_command");
    if(node && context) {
        Obj officer=personnel_context_object(node,context,0x38),book=personnel_context_object(node,context,0x3C);
        Obj corps=valid(officer) && valid(book)?table(0xE0D0,officer[0xE0],51):nullptr;
        if(valid(corps) && !computer(corps)) {   // a player's corps (the delegated corps AI): the original node, logged
            const unsigned who=word(officer,0x10)|(static_cast<unsigned>(book[0x52])<<16);
            const uint64_t r=fn<Execute>(GA(GA_54330))(node,context,subject);
            static volatile LONG lines;
            if(InterlockedIncrement(&lines)<=300)log_event("player_corps_learn",who,word(corps,0x10),static_cast<unsigned>(r));
            return r;
        }
        if(mod_features.ai_learn && valid(corps)) {
            const unsigned t=book[0x52];
            const int war=fn<int(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_231770))(officer,1,0xFFF);
            const int intelligence=fn<int(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_231770))(officer,2,0xFFF);
            if(!ctac::trade_fit(t,war,intelligence)) {
#ifndef NO_RUNTIME_LOG
                static volatile LONG lines;   // army = officer | tactic << 16, value = 무력, hex = 지력
                if(InterlockedIncrement(&lines)<=300)log_event("ai_learn_refused",word(officer,0x10)|(t<<16),static_cast<unsigned>(war),static_cast<unsigned>(intelligence));
#endif
                return 2;
            }
        }
    }
    return fn<Execute>(GA(GA_54330))(node,context,subject);
}
// local362 governor_lead (user 2026-12-02 "내정에서 성 태수 있잖아 출진등으로 태수가 바뀔때가 있는데 매일매일 도시에서 태수우선을 통솔 높은
// 무장(도시안에 있는 무장)으로 설정했으면 좋겟어 태수는 탐색도 나가지말고" -> "태수 우선 옵션을 켜주면 알아서 처리 될텐데" -> "출진을 제외한
// 무장중에 통솔이 높은 무장을 골라야해 태수때문에 출진을 못하면 안돼"), computer forces only. local363 (user 2026-12-02 "원작 규칙을
// 어겨가면서까지 강제로 정하면 안돼.. 원작 규칙에서 자연스럽게 통솔이 높은 무장이 태수가 되도록 모드가 조정해야지" -> 수정안 A): the mod
// no longer calls the re-pick and no longer keeps a single holder; it only keeps the original switch.
// Original (San14Library cycle/data_1.md 284560, 255A10): a base's governor is the first of its officers at home (233BE0 == 0,
// 234AB0(,0) == 0, +0x15E bit 14 clear) by 255A10: lord (+0xE6 1), 도독 (2, the corps leader), 【태수우선】 (+0x160 bit 0, the
// 무장상세 switch: msggame_exce 41055 "【태수우선】을「유효」로 설정한 무장은 군주나 도독 다음으로 우선"), 관직, 임관 year, ...
// It is picked again (284560 -> 26E530) when the governor leads a sortie (2D4C80), when a friendly army enters a base
// (2A0CF0 -> 2727F0, both bases), on moves (2727F0), corps changes (2EB230) and employment (335780 -> 284520), not daily.
// No original writer of the bit was found (the 무장상세 handler), so the bit is written here as that switch leaves it.
// Here, once a game day on the map frame and never on an AI turn day (the force AI threads run then), per computer city (1..51):
// 【태수우선】 is on for the kGovernorFlags officers of the city (home +0xE2, 태수 or 일반, original candidate terms 234AB0 and
// bit 14 clear) with the highest 통솔 of at least kGovernorFloor, and off for the city's other force members. An officer away
// (a sortie) keeps it: the original candidate test skips him while away (so the governor never holds a sortie back) and finds
// him flagged when his army enters the city. Several holders are ordered by 관직 in the original, so the governor becomes the
// highest 관직 of them at the next original moment; with none at home the original order (관직) applies as before.
// The governor is refused the search command (personnel_search_command). The switch stays in the save (off leaves it as last set).
static constexpr unsigned kGovernorCities=base_roster::kSlots-1,kGovernorFlags=3;   // the arrays; base_roster::city says which numbers are cities
static constexpr int kGovernorFloor=50;
static int governor_day=-1;
static Obj governor_world=nullptr;
#ifndef NO_RUNTIME_LOG
static uint16_t governor_seen[kGovernorCities+1];   // the governor the last tick saw (governor_change log only)
#endif
static Obj governor_city(unsigned id) {Obj c=base_roster::city(id)?fn<Obj(__fastcall *)(Obj,unsigned)>(GA(GA_32E3B0))(world(),id):nullptr;return valid(c)?c:nullptr;}
static Obj governor_corps(Obj city) {
    Obj c=valid(city)?(*reinterpret_cast<Obj(__fastcall **)(Obj)>(pointer(city,0)+0x80))(city):nullptr;
    return valid(c)?c:nullptr;
}
// A force member (status 1..4: lord, 도독, 태수, 일반) of the city.
static bool governor_member(Obj p,unsigned city) {return word(p,0xE2)==city && p[0xE6]>=1 && p[0xE6]<=4;}
// 태수 or 일반 whom the original candidate test can take when at home (lord and 도독 come first anyway).
static bool governor_eligible(Obj p) {
    return p[0xE6]>=3 && !(word(p,0x15E)&0x4000) && fn<int(__fastcall *)(Obj,int)>(GA(GA_234AB0))(p,0)==0;
}
static void governor_tick() { COST_SCOPE("corps_domestic:governor_tick");
    if(!mod_features.governor_lead)return;
    Obj root=world();Obj save=root?pointer(root,0x871E8):nullptr;if(!save)return;
    if(*reinterpret_cast<short *>(save+0x34)<100)return;   // a world still being built (scenario load), as officer_rotation
    const int day=game_day();
    if(root==governor_world && day==governor_day)return;
#ifndef NO_RUNTIME_LOG
    if(root!=governor_world)memset(governor_seen,0,sizeof(governor_seen));
#endif
    governor_world=root;governor_day=day;
    if(day%10==0)return;   // the AI turn day: the force AI threads read governors then
    bool live[kGovernorCities+1]={};Obj pick[kGovernorCities+1][kGovernorFlags]={};int lead[kGovernorCities+1][kGovernorFlags]={};
    for(unsigned c=1;c<=kGovernorCities;++c) {Obj city=governor_city(c);live[c]=city && computer(governor_corps(city));}
    for(unsigned id=1;id<6000;++id) {
        Obj p=table(0x158,id,6000);if(!valid(p) || word(p,0x10)!=id)continue;
        const unsigned c=word(p,0xE2);if(!c || c>kGovernorCities || !live[c] || !governor_member(p,c) || !governor_eligible(p))continue;
        const int v=fn<int(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_231770))(p,0,0xFFD);
        if(v<kGovernorFloor)continue;
        // rank: 통솔, then a current holder (no flip-flop on ties), then the lower id (ids ascend)
        const bool held=(p[0x160]&1)!=0;
        unsigned at=kGovernorFlags;
        for(unsigned k=0;k<kGovernorFlags && at==kGovernorFlags;++k)
            if(!pick[c][k] || v>lead[c][k] || (v==lead[c][k] && held && !(pick[c][k][0x160]&1)))at=k;
        if(at==kGovernorFlags)continue;
        for(unsigned k=kGovernorFlags-1;k>at;--k) {pick[c][k]=pick[c][k-1];lead[c][k]=lead[c][k-1];}
        pick[c][at]=p;lead[c][at]=v;
    }
    bool changed[kGovernorCities+1]={};
    for(unsigned id=1;id<6000;++id) {   // 재야·포로 untouched
        Obj p=table(0x158,id,6000);if(!valid(p) || word(p,0x10)!=id)continue;
        const unsigned c=word(p,0xE2);if(!c || c>kGovernorCities || !live[c] || !governor_member(p,c))continue;
        bool want=false;for(unsigned k=0;k<kGovernorFlags;++k)want=want || pick[c][k]==p;
        if(want==((p[0x160]&1)!=0))continue;
        p[0x160]=static_cast<unsigned char>(want?(p[0x160]|1):(p[0x160]&~1u));changed[c]=true;
    }
#ifndef NO_RUNTIME_LOG
    // governor_flags (holders changed): army = city | force << 8 | holders << 16, value = holder 1 | holder 2 << 16,
    // hex = holder 3 | governor << 16. governor_change (the original re-picked since the last tick): army = city | force << 8,
    // value = governor before, hex = governor now | (now a holder) << 16.
    static volatile LONG lines;
    for(unsigned c=1;c<=kGovernorCities;++c) {
        if(!live[c])continue;
        Obj city=governor_city(c);if(!city)continue;
        Obj corps=governor_corps(city);
        const unsigned force=corps?corps[0x10]:0u,governor=word(city,0x2E);
        auto id_of=[](Obj p)->unsigned {return p?word(p,0x10):0u;};
        if(changed[c] && InterlockedIncrement(&lines)<=3000) {
            unsigned holders=0;for(unsigned k=0;k<kGovernorFlags;++k)holders+=pick[c][k]?1u:0u;
            log_event("governor_flags",c|(force<<8)|(holders<<16),id_of(pick[c][0])|(id_of(pick[c][1])<<16),id_of(pick[c][2])|(governor<<16));
        }
        if(governor_seen[c] && governor_seen[c]!=governor && InterlockedIncrement(&lines)<=3000) {
            Obj g=governor && governor<6000?table(0x158,governor,6000):nullptr;
            log_event("governor_change",c|(force<<8),governor_seen[c],governor|((valid(g) && (g[0x160]&1))?1u<<16:0u));
        }
        governor_seen[c]=static_cast<uint16_t>(governor);
    }
#endif
}
// personnel_search_command: a computer city's governor stays home.
static bool governor_home(Obj officer) {
    if(!mod_features.governor_lead || !valid(officer))return false;
    const unsigned c=word(officer,0xE2);
    Obj city=governor_city(c);
    if(!city || word(city,0x2E)!=word(officer,0x10) || !computer(governor_corps(city)))return false;
#ifndef NO_RUNTIME_LOG
    static volatile LONG lines;
    if(InterlockedIncrement(&lines)<=300)log_event("governor_search_refused",word(officer,0x10),c,0);
#endif
    return true;
}
static CallLink call;
static Obj relay;
static bool ready,search_slot,candidate_slot,learn_slot;
static bool wanted() {return mod_features.ai_search2 || mod_features.officer_first || mod_features.governor_lead;}
// 0 = prepared (or off), 1 = the CALL no longer targets condition 116, 2 = prepare failed.
static unsigned prepare() { COST_SCOPE("corps_domestic:prepare");
    call=CallLink{};ready=false;
    if(!mod_features.officer_first)return 0;
    const unsigned site=GA(GA_C4383),target=GA(GA_A9960);
    int delta=0;
    if(!image || !site || !target || image[site]!=0xE8)return 1;
    memcpy(&delta,image+site+1,4);
    if(image+site+5+delta!=image+target)return 1;
    if(!relay)relay=allocate_near(image+site,0x1000);
    if(!relay)return 2;
    DWORD old=0;
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READWRITE,&old))return 2;
    absolute_jump(relay,reinterpret_cast<void *>(&progress_check));
    bool ok=call_prepare(call,site,relay);
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),relay,32))ok=false;
    if(!ok)return 2;
    ready=true;
    return 0;
}
static void restore() { COST_SCOPE("corps_domestic:restore");
    call_restore(call);ready=false;
    if(search_slot)restore_pointer(GA(GA_134C580),GA(GA_54AD0),reinterpret_cast<void *>(&personnel_search_command));
    if(candidate_slot)restore_pointer(GA(GA_1355B18),GA(GA_7F4F0),reinterpret_cast<void *>(&personnel_officer_candidates));
    if(learn_slot)restore_pointer(GA(GA_134C288),GA(GA_54330),reinterpret_cast<void *>(&learn_command));
    search_slot=candidate_slot=learn_slot=false;
}
// With injury protection on, its links already wrap both nodes with the same functions; without it, only the needed slot.
// compat1211-25: the two slots injury shares go into the journal rows the caller names (patch_journal::kRows = none).
// indep1222-3: returns the pieces that were refused (personnel_parts kCorps, kCorpsSearch, kCorpsLearn), each taken back alone. Before, one
// refused place of the computer rules also took 태수 (governor_lead), a switch of its own, out.
static unsigned publish(unsigned search_row=patch_journal::kRows,unsigned candidate_row=patch_journal::kRows) { COST_SCOPE("corps_domestic:publish");
    if(!wanted())return 0;
    unsigned failed=0;
    const bool wrapped=personnel_links::injury_on();   // injury publishes both slots itself while on (native_injury_links.inl)
    if(mod_features.officer_first) {
        int delta=0;
        memcpy(&delta,image+call.site+1,4);
        bool ok=ready && image[call.site]==0xE8 && delta==call.original && call_publish(call);
        if(ok && !wrapped) {
            patch_journal::Scope scope(candidate_row);
            ok=candidate_slot=patch_pointer(GA(GA_1355B18),GA(GA_7F4F0),reinterpret_cast<void *>(&personnel_officer_candidates));
        }
        if(!ok) {call_restore(call);ready=false;failed|=personnel_parts::kCorps;}
    }
    // local362: governor_lead refuses the governor's search through the same wrapper
    if((mod_features.ai_search2 || mod_features.governor_lead) && !wrapped) {
        patch_journal::Scope scope(search_row);
        search_slot=patch_pointer(GA(GA_134C580),GA(GA_54AD0),reinterpret_cast<void *>(&personnel_search_command));
        if(!search_slot)failed|=personnel_parts::kCorpsSearch;
    }
    // local362: the original learn node slot (no other module writes it)
    if(mod_features.ai_learn) {
        learn_slot=patch_pointer(GA(GA_134C288),GA(GA_54330),reinterpret_cast<void *>(&learn_command));
        if(!learn_slot)failed|=personnel_parts::kCorpsLearn;
    }
#ifndef NO_RUNTIME_LOG
    log_event("corps_domestic_installed",failed?0u:1u,(mod_features.ai_search2?1u:0u)|(mod_features.ai_learn?2u:0u)|(mod_features.governor_lead?4u:0u)|failed<<8,mod_features.officer_first);
#endif
    return failed;
}
}
