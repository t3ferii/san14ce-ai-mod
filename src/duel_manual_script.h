#pragma once
#include <cmath>
#include <cstdint>
// Manual-duel gate script ([extensions] duel_relay, local298-308 [diagnostics] duel_manual_test; docs/MANUAL_DUEL.md sections 3 and 7). Pure: no game memory, no Windows.
// The original duel block (376020 -> 3747A0, 0xC0 B = 48 ints): [0] outcome for the player, [1] ?, [2] 일격, [3] fate; per arg row
// (stride 0x16 from [4]) +0 win/loss/draw (0/1/2), +2 start HP, +3 final HP, +4 HP before round 1, +5..+9 HP after rounds 1-5,
// +0xB..+0xF damage dealt in rounds 1-5 (HP after round r = HP before - the OTHER row's damage of round r), +0x11..+0x15 round codes
// (0 normal, 1 회심, 2 막음, 3 반격; 37A820 picks state 0xE / 0xD / 0xB from them).
// The gate replays that block as `segments` blocks of five rounds each (the scene plays them back to back, a pause before each).
// Each block is a copy of the original with only the HP, damage and code columns rewritten, so the header (outcome, 일격, fate), win /
// loss and start HP stay the original's and the last block ends on the original final HP of both rows (no KO the original did not
// have: a row reaches 0 only when the original final HP is 0, and only in the very last round).
// force_targets: the settlement test. Inside an adjusted 3747A0 call (after its damage columns, 37BC70) both rows start from their
// start HP (the 무력 gap cancelled) and all damage lands in round 1, so the call's own round loop ends on the given final HP.
namespace duel_manual_script {
constexpr int kInts=0x30,kRow=0x16,kSegMax=6,kRounds=5;
constexpr int row_base(int row) {return 4+row*kRow;}
enum Kind:int {Normal=0,Crit=1,Block=2,Counter=3};
// Global round g (1-based): normal, 회심 by the leading row, 막음 by the other row, 반격 by the other row, normal. The last round
// of every block is normal, so both rows take damage in the final round and reach their final HP there.
constexpr int kind_of(int g) {return (g-1)%5==1?Crit:(g-1)%5==2?Block:(g-1)%5==3?Counter:Normal;}
// Damage weight row `taker` gets in round g (lead = the winner row, row 0 for a draw).
constexpr int weight(int g,int taker,int lead) {
    return kind_of(g)==Normal?1:kind_of(g)==Crit?(taker!=lead?2:0):kind_of(g)==Counter?(taker==lead?2:0):0;
}
// Code row `row` shows in round g.
constexpr int code_of(int g,int row,int lead) {
    return kind_of(g)==Crit?(row==lead?1:0):kind_of(g)==Block?(row!=lead?2:0):kind_of(g)==Counter?(row!=lead?3:0):0;
}
struct Plan {
    int block[kSegMax][kInts];
    int segments=0,lead=0,winner=-1;
    int start[2]={0,0},final_hp[2]={0,0};
    unsigned why=0;   // 0 ok, 1 win/loss/draw pair invalid, 2 일격, 3 HP out of range, 4 segment count
};
inline bool valid_pair(const int *b) {
    const int w0=b[row_base(0)],w1=b[row_base(1)];
    return (w0==0 && w1==1) || (w0==1 && w1==0) || (w0==2 && w1==2);
}
// Cumulative damage row `taker` has taken after global round g (floor of the share; exactly the total at the last round).
inline int taken(int g,int taker,int lead,int total,int rounds) {
    int all=0,upto=0;
    for(int r=1;r<=rounds;++r) {const int w=weight(r,taker,lead);all+=w;if(r<=g)upto+=w;}
    return all>0?static_cast<int>(static_cast<long long>(total)*upto/all):0;
}
inline Plan build(const int *orig,int segments) {
    Plan p{};
    for(auto &b:p.block)for(int &v:b)v=0;
    if(segments<1 || segments>kSegMax) {p.why=4;return p;}
    if(!valid_pair(orig)) {p.why=1;return p;}
    if(orig[2]!=0) {p.why=2;return p;}
    for(int row=0;row<2;++row) {
        const int s=orig[row_base(row)+2],f=orig[row_base(row)+3];
        if(s<1 || s>200 || f<0 || f>s) {p.why=3;return p;}
        p.start[row]=s;p.final_hp[row]=f;
    }
    const int w0=orig[row_base(0)],w1=orig[row_base(1)];
    p.winner=w0==0?0:w1==0?1:-1;
    p.lead=p.winner>=0?p.winner:0;
    p.segments=segments;
    const int rounds=segments*kRounds;
    for(int k=0;k<segments;++k) {
        int *b=p.block[k];
        for(int i=0;i<kInts;++i)b[i]=orig[i];
        for(int row=0;row<2;++row) {
            const int rb=row_base(row),other=row_base(1-row),total=p.start[row]-p.final_hp[row];
            auto hp_after=[&](int g) {return p.start[row]-taken(g,row,p.lead,total,rounds);};
            b[rb+4]=hp_after(k*kRounds);
            for(int r=1;r<=kRounds;++r) {
                const int g=k*kRounds+r;
                b[rb+4+r]=hp_after(g);
                b[other+0xA+r]=taken(g,row,p.lead,total,rounds)-taken(g-1,row,p.lead,total,rounds);   // dealt by the other row
                b[rb+0x10+r]=code_of(g,row,p.lead);
            }
            b[rb+3]=hp_after(k*kRounds+kRounds);
        }
    }
    return p;
}
// A row whose target is 0 takes its loss in round 2 (after the other row's in round 1), so a KO never cuts the other row's loss
// short, whichever order the round loop applies the two hits in.
inline void force_targets(int *block,const int target[2]) {
    for(int row=0;row<2;++row) {
        const int rb=row_base(row),other=row_base(1-row);
        block[rb+4]=block[rb+2];
        int loss=block[rb+2]-target[row];
        if(loss<0)loss=0;
        for(int r=1;r<=kRounds;++r)block[other+0xA+r]=0;
        block[other+0xA+(target[row]==0?2:1)]=loss;
    }
}

// ---- relay commands (local295 list; local305 flow) ----
// Commands are the rules engine's (duel_s11_rules.h): 0..3 stances (공격 / 방어 / 투지 / 일발 중시), 4 필살기, 5 기합, 6 견수, 7 급소,
// 8 무쌍, 9 교대, 10 퇴각 (local306, engine action 3 under Config::retreat; -1 = the engine's AI plays the side). kPlanCost = the
// engine's 투지 cost of each command (kCost of command_action; the fixture checks they agree).
// User 2026-12-11 (「일기토는 가위 바위 보구조」, 「6개 한번에 가자」, 「추천안대로 진행해」): the relay plays the engine's rps exchange
// (s11::Config::rps); 11..16 are its six actions (s11::Act: 빠른 공격, 강한 공격, 수비, 회피반격, 허초, 기 모으기), the stances 0..3 stay
// for the engine's own tests only.
constexpr int kPlanCommands=17;
// 2026-12-17 (user 「허초랑 기모으기를 하나로 합치고」): five actions of two cells (빠른 공격, 강한 공격, 수비, 반격, 기세); command 16 is unused.
constexpr int kCmdRetreat=10,kCmdAct0=11,kActs=5;
constexpr int kPlanCost[kPlanCommands]={0,0,0,0,100,100,100,200,300,0,100,0,0,0,0,0,0};
constexpr bool plan_stance(int c) {return c>=0 && c<=3;}
constexpr bool plan_act(int c) {return c>=kCmdAct0 && c<kCmdAct0+kActs;}
constexpr bool plan_special(int c) {return c>=4 && c<=8;}
constexpr bool plan_retreat(int c) {return c==kCmdRetreat;}
// The side's members now (count 1..3, the fighter, HP, the engine's 참가 상태 0 fighting / 1 fought and waiting / 2 not entered).
// local301 (user 「교대하는 무장을 선택할 수 있었으면」, 「교대후보 a안」): a 교대 brings in the member asked for when it can come, else
// the engine's pick (the waiting member with the most HP, earlier slot on ties); candidates = every waiting member who already fought
// (state 1, the San11 rule) with HP left, other than the fighter.
struct SwapView {int count=1,active=0,hp[3]={0,0,0},state[3]={0,2,2};};
inline int swap_pick(const SwapView &v,int want) {
    if(want>=0 && want<v.count && want!=v.active && v.state[want]==1 && v.hp[want]>0)return want;
    int pick=-1;
    for(int i=0;i<v.count;++i)if(i!=v.active && v.state[i]==1 && v.hp[i]>0 && (pick<0 || v.hp[i]>v.hp[pick]))pick=i;
    return pick;
}
inline int swap_candidates(const SwapView &v,int out[3]) {
    int n=0;
    for(int i=0;i<v.count && i<3;++i)if(i!=v.active && v.state[i]==1 && v.hp[i]>0)out[n++]=i;
    return n;
}
// local305 relay flow (user 2026-11-23 「대기화면은 일기토 처음 시작하고나서 나오고 난입할때나오고 교체버튼 누를때나오고 필살버튼 누를때
// 나오는거야. 5합씩 멈추는게 아니라 … 1합을 2초정도 진행하면서 천천히 진행되는데 플레이어가 실시간으로 태세를 바꾸는거지 필살버튼도
// 실시간으로 누르고 … 선택 안되면 그전 입력이 들어가고 … 교체는 1회로 제한하자」, confirmed 「1A 2C 3A」): the engine plays one 합 at
// a time. Between two 합 the pair rides on for kGapMs (the gap, camera kGapDist); a full hold (camera kHoldDist, 「확정」) comes only at
// the duel's start, for a 필살 or 교대 asked for, and right before a 합 with a join. The player's input: the stance kept (every 합
// until changed), a pending 필살 or 교대 (one 합), 자동 (the engine plays the side).
constexpr unsigned kGapMs=1250;   // local307 (user 「짧은 대기가 지금 2초인가? 1.25초로 해도 될거같아」; local305-306: 2000)
// local308 (user 「짧은대기 시간을 0.5초부터 0.25초 단위로 설치기에서 드롭다운 형식으로 최대 1.5초까지」): [extensions] duel_relay_gap
// (local308-309 [diagnostics] duel_manual_gap) 1..5 = 500 / 750 / 1000 / 1250 / 1500 ms; local309 (user 「0.5초도 엄청 긴느낌?? …
// 0.25초까지 줄여볼까」) 0 = 250 ms, the v16.7 default (user 「0.25초 박자 괜찮네 이대로 배포하자」); anything else is kGapMs (never 0)
// local312 (user 「중간에 넣은 짧은대기 빼고 스피디하게 진행하는거 테스트 해보고 싶어」): choice 6 = no gap (kGapNone): the next 합 plays
// at once as under 자동, a join still gets its hold (gap_none); gap_ms keeps kGapMs for it (unused then)
constexpr unsigned kGapNone=6;
inline unsigned gap_ms(unsigned choice) {return choice<=5?250u+250u*choice:kGapMs;}
inline bool gap_none(unsigned choice) {return choice==kGapNone;}
// local312 (user 「양측 난입무장 없으면 최대 15합 난입무장이 4명이면 최대 20합 5명이면 25합 6명이면 30합 … 4명부터 +5합 해서 6명일때도
// 최대 35합까지 갈 수 있게? 낮은 확률로」, confirmed with 3 fighters = 15, 15 %, rolled at the cap): the 합 cap by the scene's fighters
// (both sides' members at the start, joiners still to come included), and the extension (kRoundExt 합 at kRoundExtPct %) from 4.
constexpr int kRoundExt=5,kRoundExtPct=15;
inline int relay_round_cap(int fighters) {return fighters<=3?15:fighters>=6?30:15+5*(fighters-3);}
inline int relay_round_ext(int fighters) {return fighters>=4?kRoundExt:0;}
// local313 (user 「최대 두명까지만 물어봐야해 2헥스 이내에 무력 높은 순으로 물어보고 거절하면 그쪽은 이제 최대3명에서 최대2명으로 줄어드는거야」,
// 「확률은 설치기에서 조절할 수 있게하자」): each of a side's two strongest extras is asked once at step * 10 % ([extensions]
// duel_relay_join 0..10, default 5); a refusal leaves the place empty, nobody else is asked. xorshift32, the state never 0.
constexpr unsigned kJoinStepDefault=5,kJoinSteps=10;
inline std::uint32_t join_seed(std::uint64_t tick,unsigned serial) {const std::uint32_t s=static_cast<std::uint32_t>(tick^(tick>>32))^(serial*0x9E3779B9u)^0xA5A5A5A5u;return s?s:1u;}
inline std::uint32_t join_next(std::uint32_t &st) {if(!st)st=1u;st^=st<<13;st^=st>>17;st^=st<<5;return st;}
inline bool join_accepts(std::uint32_t &st,unsigned step) {return step>=kJoinSteps || (step>0 && join_next(st)%100u<step*10u);}
constexpr float kGapDist=1200.0f;
// local306 HoldRetreat: 퇴각 pressed (its hold offers 퇴각 picked and 「확정」).
enum HoldKind:int {HoldGap=0,HoldStart=1,HoldSpecial=2,HoldSwap=3,HoldJoin=4,HoldRetreat=5};
struct FlowInput {int act=2,pend=-1,who=-1;bool autoplay=false;};
// The engine command of the next 합 (who: the 교대 member, -1 none): 자동 -> -1 (the AI); a pending 필살 / 교대 / 퇴각; else the action
// kept (act 0..5; out of range -> 수비).
inline int flow_command(const FlowInput &in,int &who) {
    who=-1;
    if(in.autoplay)return -1;
    if(plan_special(in.pend) || plan_retreat(in.pend))return in.pend;
    if(in.pend==9){who=in.who;return 9;}
    return kCmdAct0+(in.act>=0 && in.act<kActs?in.act:2);
}
// A command is looked ahead for a join when the side is not the AI and asks for no 필살 or 퇴각 (a special 합 has no joins); a join
// hold's own 합 is not looked at again. The look-ahead is exact for a stance or a 교대: step() decides the AI's special roll and both
// joins before it reads either (the fixture checks it); the AI's command rolls first, so 자동 is never looked ahead.
inline bool flow_peeks(int cmd,bool join_hold) {return !join_hold && cmd>=0 && !plan_special(cmd) && !plan_retreat(cmd);}
// The 합 of a join hold (local626, user 「교대버튼 눌렀을때 조작감이 뭔가 좀 어색했는데 관우 난입턴이라 그랬나?」): an action or a 교대, chosen
// in the hold whatever the look-ahead ran with (step() reads neither before the joins). own = the player's side has the joiner: the
// engine drops a 교대 there (Config::drop_swap_on_join), so the action plays. Any other plan (필살 / 퇴각, that 교대) waits for the 합
// after this one.
constexpr bool join_plays(int pend,bool own) {return pend==9 && !own;}
inline int join_command(int pend,bool own,int act) {return join_plays(pend,own)?9:kCmdAct0+(act>=0 && act<kActs?act:2);}
// The hold at the next gap: the duel's start, else a 필살 / 교대 / 퇴각 asked for during the 합 (not while 자동 plays), else the ride.
inline int next_hold(bool first,int want,bool autoplay) {
    if(first)return HoldStart;
    return !autoplay && (want==HoldSpecial || want==HoldSwap || want==HoldRetreat)?want:HoldGap;
}
// local625 (user 「필살기나 교대 퇴각은 누르면 바로 반응하고 다음행동이 즉시 바뀌어야해」, 「퇴각 확정을 아무리 눌러도 다음행동에 퇴각이 올라가지
// 않아」): a press of 필살 / 교대 / 퇴각 puts it on the next 합 at once and never takes it off again (local305-624 a second press did, so
// repeated presses cancelled each other); an action card does. `choices` = what the press can mean now (필살 the engine allows, members
// to bring in, 1 for 퇴각): with two or more the next hold shows the list, the first one already picked; with one nothing stops.
struct Press {bool set,list;};
constexpr Press press_plan(int choices) {return {choices>0,choices>1};}
// The header's next 합 (duel_window_font MNow5 + plan - 1): 0 the action kept, 1 필살기, 2 급소, 3 교대, 4 퇴각, 5 자동.
constexpr int plan_view(int pend,bool autoplay) {return autoplay?5:pend==7?2:plan_special(pend)?1:pend==9?3:plan_retreat(pend)?4:0;}
// local625 (user 「승리모션 좋은데 카메라 줌아웃 조금만해서 덜답답하게」): the end scene's camera this much farther from the winner, back
// along its own view (depth: the winner along the view, 0 = leave the shot).
constexpr float kEndWide=1.3f;
constexpr float end_pull(float depth) {return depth>=150.0f && depth<=3000.0f?depth*(kEndWide-1.0f):0.0f;}
// Strip buttons. 필살: 0 off, 1 on (a 필살 the engine allows now), 2 pending. 교대: 0 no member, 1 on, 2 pending, 3 the side's
// 교대 used (local305 Config::swap_limit 1).
inline int special_button(bool any_legal,int pend) {return plan_special(pend)?2:any_legal?1:0;}
inline int swap_button(bool left,int cands,int pend) {return pend==9?2:!left?3:cands>0?1:0;}
// local306 (user 「교대 횟수 다쓰면 퇴각으로 변하기」, 「2A」): the 교대 place is 퇴각 while no 교대 can be made now (the side's 교대
// used, or no member to bring in) and none is pending; a 퇴각 pending keeps it. 0 the 교대 plate (swap_button), 1 퇴각 on, 2 퇴각
// pending (or its hold), 3 퇴각 off (투지 below its cost, San11's 100: 「4A」).
inline int retreat_button(int swap_state,bool legal,int pend) {
    if(plan_retreat(pend))return 2;
    if(swap_state==1 || swap_state==2)return 0;
    return legal?1:3;
}
// local306 status line under the strip: the critical's charge (San11 0x5072A0: a stance other than 일격 중시 needs 6 cycles without
// a critical, a stance change or a switch; 일격 중시 always rolls one) as 0-5 of 6, 6 = ready; the guard timers 0-15.
inline int crit_view(int stance,int charge) {return stance==3 || charge>=6?6:charge<0?0:charge;}
constexpr int kCritHidden=7;   // rps: the stances' critical charge is gone, the status line shows only the guard timers
inline int guard_view(int guard) {return guard<0?0:guard>15?15:guard;}
// The first pair's entry cut (local301, user 「진입 무력차 데미지는 첫무장 대결에 한해서 … 데미지 약하게」): 3747A0 starts the weaker of
// the two duelists at its HP minus the 무력 gap (231770(무장,1,0xFFF) each); the relay takes kEntryDen-th of the gap (rounded up),
// only for the two first duelists, and never ends the duel before it starts (at least 1 HP left).
constexpr int kEntryDen=3;
inline int entry_cut(int strong,int weak) {const int d=strong-weak;return d<=0?0:(d+kEntryDen-1)/kEntryDen;}
inline int entry_hp(int hp,int cut) {if(cut<=0 || hp<=1)return hp;const int v=hp-cut;return v<1?1:v;}
// San14 duel trait bonus (374440, local301): effect 0x1E value plus, for an effect 0x1F holder, its age step (60-64 3, 65-69 4, 70-79
// 6, 80-89 8, 90 on 10; under 60 none), in percent of the round damage base.
inline int age_step(int age) {return age>=90?10:age>=80?8:age>=70?6:age>=65?4:age>=60?3:0;}
inline int trait_power(int e1e,bool has1f,int age) {const int v=e1e+(has1f?age_step(age):0);return v<0?0:v>100?100:v;}
// Round codes of a 합 with a special (engine actions 0 필살기, 1 기합, 2 견수, 4 급소, 5 무쌍; -1 none). The engine gives a special that
// dealt damage 회심 (1) and a 합 nobody attacked 막음 on both sides (2). Presentation (user 2026-11-22 「3. 4 둘다 A」): 급소 that dealt
// damage plays as 반격 (3: 37A820 picks state 0xE, the code-3 side strikes) with 0 on the other side; 견수 shows 막음 on its own side
// only (the other side's swing is stopped). Contract kept: a side with 2 or 3 means the other side dealt 0 (one side acts per special).
// Action poses (user 2026-12-11 「지금은 공격중시 방어중시 투지중시 일격중시 넷다 모션이 똑같아서 조작감이 없거든」, local545 막기 seen in
// game; rps 2026-12-11): the person motion the original asks for on a duelist in a 합, replaced by the action that side played. Ids are
// the original's person motion ids (duel slot requests -> KIDSSystemResource 285cb0c3 pools, tools/motion duel-map); every replacement
// is an id the original duel never asks for, 60 frames like the id it replaces, kept on the same side (the lower id of a pair is side
// 0's). local545 confirmed 31 (막기) on the player's seat; the others are logged at each fire.
//   빠른 공격: attack 13 / 15 -> 단타 12 / 14
//   강한 공격: the original's own swing 13 / 15 (크게 휘두르기), nothing swapped
//   수비: 막기 31 / 33
//   반격: its 회피 avoided a 공격 -> 단타 12 / 14 (the strike back); else dodge 34 / 36
//   기세: 48 (손을 위로, 120 frames: the 합 shows its first second); hit while gathering -> the hit reaction 35 / 37
//   local615 game run (user 「동작이 지멋대로」, 「기모으기 눌러도 필살기 모션나가고」): a 합 is one request a seat and about 60 frames, the
//   next 합's stance request (9 / 11) cuts whatever is longer, and 21 has only the 3-entry pool (not every weapon). So 21 (150 frames)
//   and 26 (150) are out, and no action but 강한 공격 lets the original swing through.
// local616 game run (user 「무기에 따라서 정말 달라지는거같네 장비는 뭐 아무행동도 안해버리네 장팔사모 무기때문인가?」): the person motion
// sets are 25 lists (KIDSSystemResource 2082ad97; the model's set number 0..24 at model +0x40 -> +0x14: 관우 1, 장비 2, 조운 3, 조인 12,
// plain officers 23 in the local617 log). 12 sets hold only the 21 ids the original duel asks for; the ids it never asks for (단타 12 /
// 14, 막기 31 / 33, 회피 34 / 36, 48 ...) are in the other 13, so 장비 played nothing. Two tables since local618:
//   bound (user 「자료 고쳐서 묶고」: tools/motion/duelbind.py gives all 25 sets the nodes of kBindIds; the installer puts the
//   records in, native_duel_manual motion_bound() reads the index). local619 (user 「회피를 빠르게하고 반격이 일찍 나오면」, 「강한공격도
//   너무늦어서」, 「일부 무기는 강한휘두르기 준비할때 어디로 가서 안보이더라」, 「기모으기에 이 파란색 이펙트를 넘겨주고 기세 모션을 빼고
//   … 말만 타고 달리는게」): 16 / 17, 40, 44 / 45 are new nodes with retimed copies of the original clips
//     빠른 공격: attack 13 / 15 -> 단타 12 / 14
//     강한 공격: attack -> 16 / 17 (the set's own 길게 썰기 27 / 29, wind-up 20 frames, strike at 44)
//     수비: any request with no damage taken -> 막기 31 / 33
//     반격: after its 회피 avoided a 공격, or poking a 기세 -> 40 (회피반격 26 retimed: dodge 28, counter 50), the right-hand rider
//       41 (its dodge 36 then its strike 14, counter 49); else dodge 34 / 36
//     기세: 44 / 45 (손을 위로 48 with the gathering effects of 21 for the whole clip); hit (not a poke) -> 피격 39 / 43
//     교대 (act 5, no action): the riding stance 9 / 11; hit -> 39 / 43. A 강한 공격 cut on its wind-up -> 39 / 43
//   not bound (a game update put the index back, another mod's index) - only ids of all 25 sets (local617):
//     빠른 공격 the original's swing; 강한 공격 27 / 29; 수비, 회피 35 / 37; 반격 after its 회피 the swing; 기세 49, hit -> 39 / 43
constexpr int kPoseAttack0=13,kPoseAttack1=15,kPoseReact0=35,kPoseReact1=37,kPoseHeavyB0=16,kPoseHeavyB1=17,kPoseCounter=40,kPoseCounter1=41,kPoseFocus0=44,kPoseFocus1=45;
constexpr int kPoseHeavy0=27,kPoseHeavy1=29,kPoseHit0=39,kPoseHit1=43,kPoseFocusAll=49,kPoseStance0=9,kPoseStance1=11;
constexpr int kBindIds[]={12,14,31,33,34,36,16,17,40,41,44,45};   // tools/motion/duelbind.py WANT (duelbind --check compares)
constexpr unsigned kBindKtid=0x2082AD97u,kBindBank=30,kBindRecord=15157;   // the bound index entry: bank and record size (duelbind --check)
constexpr int kActIdle=5;   // s11::ActIdle: a 교대 합, no action
inline bool pose_known(int id) {return id==kPoseAttack0 || id==kPoseAttack1 || id==kPoseReact0 || id==kPoseReact1;}
inline int pose_side(int id) {return id==kPoseAttack1 || id==kPoseReact1?1:0;}
// foe: the other side's action (-1 unknown); cut: this side's 강한 공격 was cut by a strike on its wind-up.
// local620 (game run, bound): a 반격 that pokes a 기세 swings (40 / 41) and the 기세 keeps gathering; a hit 기세 / 교대 and a cut
// 강한 공격 take the hit as 피격 39 / 43 (35 is a dodge clip in 7 sets), not their own swing; the right-hand rider's 회피반격 is 41.
inline int act_pose(int act,int id,bool hurt,bool dodged=false,bool bound=true,int foe=-1,bool cut=false) {
    const bool attack=id==kPoseAttack0 || id==kPoseAttack1,react=id==kPoseReact0 || id==kPoseReact1;
    if(!attack && !react)return -1;
    const int side=pose_side(id);
    if(bound) {
        const int hit=side?kPoseHit1:kPoseHit0;
        if(act==5)return hurt?hit:side?kPoseStance1:kPoseStance0;
        if(act==4)return hurt && foe!=3?hit:side?kPoseFocus1:kPoseFocus0;
        if(act==1 && cut && hurt)return hit;
        if(hurt && react)return -1;
        if(act==0)return attack?(side?14:12):-1;
        if(act==1)return attack?(side?kPoseHeavyB1:kPoseHeavyB0):-1;
        if(act==2)return side?33:31;
        if(act==3)return dodged || foe==4?(side?kPoseCounter1:kPoseCounter):(side?36:34);
        return -1;
    }
    if(hurt && react)return -1;
    if(act==5)return hurt?(side?kPoseReact1:kPoseReact0):side?kPoseStance1:kPoseStance0;   // 교대: no action (hurt: attack here)
    if(act==0)return -1;
    if(act==1)return attack?(side?kPoseHeavy1:kPoseHeavy0):-1;
    if(act==2)return attack?(side?kPoseReact1:kPoseReact0):-1;
    if(act==3)return dodged?(react?(side?kPoseAttack1:kPoseAttack0):-1):attack?(side?kPoseReact1:kPoseReact0):-1;
    if(act==4)return hurt?(attack?(side?kPoseHit1:kPoseHit0):-1):kPoseFocusAll;
    return -1;
}
// Round stretch (local618, user 「모든 동작이 짧아진탓인지 소리는 들리는데 모션은 안보이고 … 너무 짧게 잡은거같아 동작을 좀 늘리거나」):
// the original 합 (state 0xB, 377350) runs its timer 0 -> 60 a second, hits once at 30 (flag +0x4BC) and ends at 60; no other timer
// mark. Both seats' requests start at frame 0 and its own swing 13 / 15 strikes at frame 28 of 60. The long clips strike far later
// (tools/motion, rotation speed of the clips, frames at 60 a second): 21 at 98 of 150, 26 dodges about 80 and counters at 108 of
// 150, 27 / 29 at 68 of 120; 48 / 49 raise the weapon by 40 and hold it to about 84. So a 합 with one of them is planned: both clips
// meet at the later contact frame (the earlier clip starts late; its rider keeps the riding stance 9 / 11, a 기세 its raised weapon,
// until then), the state timer waits at kPoseHoldPre until the hit is due and at kPoseHoldPost until the longer clip is through.
// A 합 of short clips only is not planned (the original's second).
struct PoseTime {int contact,hit,end,len;};   // contact: where it meets the other side's clip (-1: none); hit: where the scene's hit belongs; end: its last moving frame; len: the clip's frames (it starts over there; 0 = a loop that may run on)
inline PoseTime pose_time(int id) {
    switch(id) {
    case kPoseHeavyB0:case kPoseHeavyB1:return {44,44,62,96};   // local623: 96 frames in every weapon series (duelbind HEAVY_LEN)
    case kPoseCounter:return {28,50,74,92};
    case kPoseCounter1:return {14,49,70,82};
    case kPoseHeavy0:case kPoseHeavy1:return {68,68,86,80};
    case kPoseStance0:case kPoseStance1:return {-1,0,58,0};
    case kPoseFocus0:case kPoseFocus1:case kPoseFocusAll:return {-1,0,84,120};
    // 피격 39 / 43 recoils on its first frames (the bones turn fastest at 2..5 of 60): it starts when the strike lands (local621, user
    // 「강공 때리기도전에 피격모션이 재생돼」, 「강공에 맞는 피격모션이 묘하게 느려서」)
    case kPoseHit0:case kPoseHit1:return {2,2,40,60};
    case 31:case 33:return {20,20,36,60};
    case 34:case 36:return {14,14,58,60};
    default:return {28,28,58,60};   // the original's pair: swing 13 / 15 and the stopped side 35 / 37 start together
    }
}
inline bool pose_is_hit(int id) {return id==kPoseHit0 || id==kPoseHit1;}
// One play a clip (local621, user 「프레임이 남으면 행동을 반복해버려. 딱 한번만 재생되게」): the game starts a person clip over when it
// ends, so a 60-frame swing shows one and a half times in a 90-frame 합. The frames of the clips a duel scene shows (tools/motion,
// the shortest of the weapon series); 0 = not a clip to end (the riding stance 9 / 11 runs on, a fall 46 / 47 stays down, unknown ids).
// kPoseOnceLead frames before that the rider goes back to the riding stance.
constexpr int kPoseOnceLead=3;
inline int pose_len(int id) {
    switch(id) {
    case 12:case 13:case 14:case 15:case 31:case 33:case 34:case 35:case 36:case 37:case kPoseHit0:case kPoseHit1:return 60;
    case kPoseHeavyB0:case kPoseHeavyB1:return 96;   // local621 ended it at 55 (the short series): the long one lost its follow-through and effects
    case kPoseHeavy0:case kPoseHeavy1:return 80;
    case kPoseCounter:return 92;
    case kPoseCounter1:return 82;
    case kPoseFocus0:case kPoseFocus1:case 48:case kPoseFocusAll:return 120;
    // local624: the whole clip list of the 25 sets, the shortest series each (tools/motion/duelbind.py --check compares this table with
    // the game's clips). 19 (필살 of the left seat) was missing: its swing began again. 46 / 47 (the falls) and the end scene's stay 0.
    case 20:case 21:case 24:case 25:case 26:case 28:return 150;
    case 19:case 23:return 180;
    case 18:case 22:return 240;
    case 30:case 32:case 38:case 42:return 60;
    default:return 0;
    }
}
constexpr int kPosePlain=40,kPoseDelayMin=12,kPoseSlack=6,kPoseEndMin=90,kPoseEndCap=190,kPoseHit=30,kPoseEnd=60;
constexpr float kPoseHoldPre=20.0f,kPoseHoldPost=50.0f;
struct RoundPlan {bool on;int delay[2],hit,end;};
inline RoundPlan pose_plan(const int id[2]) {
    RoundPlan p{false,{0,0},kPoseHit,kPoseEnd};
    const PoseTime t[2]={pose_time(id[0]),pose_time(id[1])};
    const int meet=t[0].contact>t[1].contact?t[0].contact:t[1].contact;
    int delay[2]={0,0},hit=kPoseHit,through=0;
    for(int s=0;s<2;++s) {
        if((meet>kPosePlain || pose_is_hit(id[s])) && t[s].contact>=0 && meet-t[s].contact>=kPoseDelayMin)delay[s]=meet-t[s].contact;
        if(delay[s]+t[s].hit>hit)hit=delay[s]+t[s].hit;
        if(delay[s]+t[s].end>through)through=delay[s]+t[s].end;
    }
    int end=hit+(kPoseEnd-kPoseHit)>through?hit+(kPoseEnd-kPoseHit):through;
    if(end>kPoseEndCap)end=kPoseEndCap;
    if(!delay[0] && !delay[1] && meet<=kPosePlain && end<=kPoseEnd+kPoseSlack)return p;
    if(end<kPoseEndMin)end=kPoseEndMin;   // a planned 합 keeps the pace the user found right (local618 「조금 느려진게 적당히」)
    p.on=true;p.delay[0]=delay[0];p.delay[1]=delay[1];p.hit=hit<end-(kPoseEnd-kPoseHit)?hit:end-(kPoseEnd-kPoseHit);p.end=end;
    return p;
}
// What a rider whose clip starts late shows until then: a 기세 its raised weapon (it is hit while gathering), anyone else the riding stance.
inline int pose_meanwhile(int act,int id,bool bound) {return act==4?(bound?(pose_side(id)?kPoseFocus1:kPoseFocus0):kPoseFocusAll):pose_side(id)?kPoseStance1:kPoseStance0;}
// The state timer to keep after this tick: elapsed = the 합's own frames (the timer's steps added up), timer = +0x4B0 as the tick left
// it. It waits at a mark while running on from here would bring the hit (the end) before the plan's frame. Unplanned or outside the
// marks the timer is the original's; a hitch that jumps a mark is not pulled back over the hit.
inline float pose_timer(const RoundPlan &p,float elapsed,float timer) {
    if(!p.on)return timer;
    const float hit=static_cast<float>(kPoseHit),end=static_cast<float>(kPoseEnd);
    if(timer>=kPoseHoldPre && timer<hit && elapsed+(hit-timer)<static_cast<float>(p.hit))return kPoseHoldPre;
    if(timer>=kPoseHoldPost && timer<end && elapsed+(end-timer)<static_cast<float>(p.end))return kPoseHoldPost;
    return timer;
}
inline void special_codes(const int special[2],const int damage[2],int code[2]) {
    for(int s=0;s<2;++s) {
        const int o=1-s;
        if(special[s]==4 && damage[s]>0 && damage[o]==0){code[s]=3;code[o]=0;}
        else if(special[s]==2 && damage[o]==0){code[s]=2;code[o]=0;}
    }
}
// 무쌍 (engine action 5) as a combo of 회심 scenes (「4 A」): the receiver's HP before -> after the 합 in n hits (3 from 9 damage on,
// 2 from 4, else 1), even steps. out[0] = before, out[n] = after, every step strictly lower, every HP before the last at least 1 (0 on
// screen ends the duel). Returns n.
inline int musou_split(int before,int after,int out[4]) {
    out[0]=before;
    const int d=before-after;
    int n=d>=9?3:d>=4?2:1;
    for(;n>1;--n) {
        bool good=true;
        for(int i=1;i<n;++i) {
            out[i]=before-(d*i+n/2)/n;
            if(out[i]<1 || out[i]>=out[i-1] || out[i]<=after)good=false;
        }
        if(good)break;
    }
    out[n]=after;
    return n;
}
// 투지 gauge (user: 「투지 100 투지 200 이런거는 … 게임내부 값 … 빼자」, 「투지가 차오르면(UI로 표시해줘야겠지만)」): 15 cells in three
// groups of five (one group = 100, the cost unit of the 필살 commands): ■ held, ▣ held but promised to the 필살 picked or pending,
// □ empty (only while the yellow bars are off).
inline void morale_cells(int morale,int reserved,wchar_t *out,int cap) {
    if(!out || cap<1)return;
    int full=morale/20;if(full<0)full=0;if(full>15)full=15;
    int res=reserved/20;if(res<0)res=0;if(res>full)res=full;
    int w=0;
    for(int i=0;i<15 && w+1<cap;++i) {
        if(i && i%5==0 && w+1<cap)out[w++]=L' ';
        if(w+1>=cap)break;
        out[w++]=i<full-res?L'■':i<full?L'▣':L'□';
    }
    out[w]=0;
}
// ---- relay hold camera (local300) ----
// The stage camera's view frame follows the rotation q (x, y, z, w) it is given: Rot(q) z = forward, Rot(q) y = up (Rot(q) v = q v q*).
// local299 read four written rotations back in the same tick and every one gave exactly that (MANUAL_DUEL 10-8). The getter's rotation
// of the original camera is NOT its view (identity while the view looked 30 degrees down), so nothing is built on it: a wanted view is
// written as the absolute rotation of its frame. Frames are row-major 3 x 3 with the columns side = up x forward, up, forward.
inline bool cam_unit(float *v,int n) {
    float s=0.0f;for(int i=0;i<n;++i)s+=v[i]*v[i];
    s=std::sqrt(s);
    if(!(s>1e-6f) || s!=s)return false;
    for(int i=0;i<n;++i)v[i]/=s;
    return true;
}
inline bool cam_frame(const float fwd[3],const float up[3],float m[9]) {   // up made square to forward
    float f[3]={fwd[0],fwd[1],fwd[2]};
    if(!cam_unit(f,3))return false;
    const float d=up[0]*f[0]+up[1]*f[1]+up[2]*f[2];
    float u[3]={up[0]-f[0]*d,up[1]-f[1]*d,up[2]-f[2]*d};
    if(!cam_unit(u,3))return false;
    const float s[3]={u[1]*f[2]-u[2]*f[1],u[2]*f[0]-u[0]*f[2],u[0]*f[1]-u[1]*f[0]};
    for(int r=0;r<3;++r){m[r*3]=s[r];m[r*3+1]=u[r];m[r*3+2]=f[r];}
    return true;
}
inline void cam_quat_mat(const float q[4],float m[9]) {   // Rot(q) for a unit q
    const float x=q[0],y=q[1],z=q[2],w=q[3];
    m[0]=1.0f-2.0f*(y*y+z*z);m[1]=2.0f*(x*y-z*w);m[2]=2.0f*(x*z+y*w);
    m[3]=2.0f*(x*y+z*w);m[4]=1.0f-2.0f*(x*x+z*z);m[5]=2.0f*(y*z-x*w);
    m[6]=2.0f*(x*z-y*w);m[7]=2.0f*(y*z+x*w);m[8]=1.0f-2.0f*(x*x+y*y);
}
inline void cam_mat_quat(const float a[9],float q[4]) {   // the unit q with Rot(q) = a (a a rotation)
    const float t=a[0]+a[4]+a[8];
    if(t>0.0f) {
        const float s=std::sqrt(t+1.0f)*2.0f;
        q[3]=0.25f*s;q[0]=(a[7]-a[5])/s;q[1]=(a[2]-a[6])/s;q[2]=(a[3]-a[1])/s;
    } else if(a[0]>a[4] && a[0]>a[8]) {
        const float s=std::sqrt(1.0f+a[0]-a[4]-a[8])*2.0f;
        q[3]=(a[7]-a[5])/s;q[0]=0.25f*s;q[1]=(a[1]+a[3])/s;q[2]=(a[2]+a[6])/s;
    } else if(a[4]>a[8]) {
        const float s=std::sqrt(1.0f+a[4]-a[0]-a[8])*2.0f;
        q[3]=(a[2]-a[6])/s;q[0]=(a[1]+a[3])/s;q[1]=0.25f*s;q[2]=(a[5]+a[7])/s;
    } else {
        const float s=std::sqrt(1.0f+a[8]-a[0]-a[4])*2.0f;
        q[3]=(a[3]-a[1])/s;q[0]=(a[2]+a[6])/s;q[1]=(a[5]+a[7])/s;q[2]=0.25f*s;
    }
    cam_unit(q,4);
}
// The rotation to store for a wanted forward / up (false: degenerate).
inline bool cam_abs(const float fwd[3],const float up[3],float q[4]) {
    float m[9];
    if(!cam_frame(fwd,up,m))return false;
    cam_mat_quat(m,q);
    return q[0]==q[0] && q[1]==q[1] && q[2]==q[2] && q[3]==q[3];
}
// The hold camera's distance. local301 (user 「지금멀리하는 수치의 45%정도」): fixed kHoldDist, 45 % of local300's 7776 (= 1.8 x the
// original's 4320 at that scene's first hold; local299's scene measured 1572, so a multiple of the original swings by scene); local303
// (user 「대기거리 2500으로 바꾸자」): 2500. The
// original's eye-to-pair distance at the scene's first hold is still measured and logged; outside kOrigMin..kOrigMax it reads as no
// measure (fallback). The eye of the follow camera (original rotation kept) for the pair's middle c and the original's view forward f:
// c - f * distance.
constexpr float kHoldDist=2500.0f,kOrigMin=400.0f,kOrigMax=6000.0f;
inline float hold_distance(float measured,bool &fallback) {
    fallback=!(measured>=kOrigMin && measured<=kOrigMax);
    return kHoldDist;
}
// local305: the gap's ride is filmed from kGapDist (user 「1합하고 근거리에서 달리기 유지하면서」), every full hold from kHoldDist.
inline float flow_distance(int kind) {return kind==HoldGap?kGapDist:kHoldDist;}
inline void follow_eye(const float c[3],const float f[3],float dist,float eye[3]) {
    for(int i=0;i<3;++i)eye[i]=c[i]-f[i]*dist;
}
// ---- local447 relay combat camera and hit feel ([extensions] duel_relay_cam, MANUAL_DUEL 10-20) ----
// local447: one side tracking shot from the first hold to the duel end (local452: two shots, below). A rider that left the hold shot
// widens it once at the next round boundary (kCcWiden, at most kCcDistMax). Target and eye
// follow with a critically damped spring of kCcSmooth seconds; a middle that jumps more than kCcSnap in one frame (the original
// re-seat of state 9, a hold's start) is a match cut: the spring starts again at the new place with the same framing.
// local452 camera (user 2026-12-08 「일기토는 카메라가 합겨룰떄 원작만큼 가깝게」, 「언제는 왼쪽으로 가다가 언제는 오른쪽으로 가고 정신사나워
// 이걸 고정」, 「원래는 플레이어가 안쪽으로해서 오른쪽으로 달리던 화면이었는데」, 「삼국지11 구도 느낌은 별로 안좋다. 카메라 다시 내가 조절할 수
// 있게해줘」): one shot from the first hold to the duel end, kCcCam. Distance from the pair's middle, azimuth from behind the travel
// (0 behind, 90 the side, 180 in front), pitch down, aim height over the ground, punch zoom share, shake amplitude (big hits x
// kCcShakeBigMul), aim ahead along the travel (negative = behind; the preview's aim y). The game's FOV is never changed. Placeholders until the preview page's numbers (the original round camera sits 650-1250 from the pair).
// kCcTwoShots (off): the tried San11-like pair instead, kCcRound in the rounds and the 일격 strike, kCcHold in every hold, a hard cut
// between them (the user turned it down; kept for the preview's comparison).
struct CcView {float dist,azim_deg,pitch_deg,aim,punch,shake,ahead;};
// local452 user values (2026-12-08 「이렇게 한번 해보자」, the preview framed at a vertical FOV of kCcPreviewFovY degrees; the game's
// own FOV is read at the scene's start and the distance scaled by cc_fov_scale so the framing matches): distance 1025, azimuth 140
// (front side), pitch 32, aim height 140, aim 25 ahead, no punch, shake 9. Per formation in kForm (1:2 azimuth 135). local457 (user
// after local456 「조금더 가까이 가야할듯」): the distance x kCcCloser.
// local465 (user 16:56 「조금더 앞으로 당겨서 싸우는무장들 포커스 / 화면 흔들림 아예 빼고 / 내려다보는 느낌 조금 더 낮춰」): distance 640
// (x the measured FOV scale 1.381 = about 884 in the game, local457 was 1132), pitch 23 (was 32), aim at the body (120) on the pair's
// middle (ahead 0), shake 0. Hold and rounds use these same values.
constexpr float kCcCloser=640.0f/1025.0f;
constexpr CcView kCcCam{1025.0f*kCcCloser,140.0f,23.0f,120.0f,0.0f,0.0f,0.0f};
constexpr CcView kCcCam12{1025.0f*kCcCloser,135.0f,23.0f,120.0f,0.0f,0.0f,0.0f};
constexpr float kCcPreviewFovY=46.0f;
// distance factor for a game vertical FOV fovy (degrees): tan(preview / 2) / tan(game / 2); 1 outside 10..120 degrees, kept in 0.5..2
inline float cc_fov_scale(float fovy_deg) {
    if(!(fovy_deg>10.0f && fovy_deg<120.0f))return 1.0f;
    const float k=3.14159265f/360.0f,r=std::tan(kCcPreviewFovY*k)/std::tan(fovy_deg*k);
    return r<0.5f?0.5f:r>2.0f?2.0f:r;
}
constexpr bool kCcTwoShots=false;
// local457: no widening (kCcWidenOn); the pair moves when its smoothed step (about 6.7 frames of steps) is over kCcMoveMin; the flow
// moves state 9's re-seat back onto the ride when the middle jumps between kCcSnap and kCcFlowMax.
constexpr bool kCcWidenOn=false;
constexpr float kCcMoveMin=20.0f,kCcFlowMax=30000.0f;
// local465: the rounds ride the hold's circle on (native_duel_manual cc_flow); the pair's forward step counted at most this a tick.
constexpr bool kCcRoundCircle=true;
// local465: the travel axis glides over this (was kCcSmooth 0.3 s: on the circle the axis trailed the turn by about 15 degrees).
constexpr float kCcAxisSmooth=0.12f;
constexpr float kCcCircleStepMax=120.0f;
constexpr float kCcDistNMul=1.5f;   // a waiting rider on stage: the framing shot's distance at least this many times its own
constexpr CcView kCcRound{600.0f,100.0f,4.0f,170.0f,0.15f,14.0f,0.0f};
constexpr CcView kCcHold{2300.0f,55.0f,40.0f,150.0f,0.0f,0.0f,0.0f};
inline const CcView &cc_view(bool hold_shot) {return !kCcTwoShots?kCcCam:hold_shot?kCcHold:kCcRound;}
constexpr float kCcShakeBigMul=7.0f/3.0f;
// The side: always the player's duelist's (nearest the camera), taken at every cut from the player's seat across the travel (left =
// (-uz, ux), the side of cc_offset); a seat on the line keeps the side in use, kCcSide before any. The game's projection has the
// travel's screen x at +sin(azimuth) * side (local456 duel_cam_dir: side -1 counted 296 / 78 samples screen-left, side +1 243 / 34
// screen-right; local452-456 assumed the mirror), so side +1 runs the riders screen-right; the original seats the player at left
// -140 of the travel in every hold of that run (duel_manual_turn), which is side +1 already.
constexpr float kCcSide=1.0f,kCcSideMin=40.0f;
inline float cc_side_toward(float lateral,float cur) {return lateral>kCcSideMin?1.0f:lateral<-kCcSideMin?-1.0f:cur;}
// local466 round re-seat (native_duel_manual cc_flow): a seat's place, 37D930 target and facing. reseat_turn turns place and target about
// the original middle (mx, mz) by turn (a facing h moves along (sin h, cos h); a turn adds to h), moves them by (dx, dz) and turns the
// facing by hturn. seat_lateral: the place's side of the travel h about (mx, mz) in hold_begin's hs_l sense (< 0 = the player's
// original seat, the camera side). seat_mirror: place and target mirrored across the travel line.
struct ReSeat {float x,z,tx,tz,h;};
inline float rs_wrap(float a) {const float p=3.14159265f;while(a>p)a-=2.0f*p;while(a<-p)a+=2.0f*p;return a;}
inline void reseat_turn(ReSeat &r,float mx,float mz,float dx,float dz,float turn,float hturn) {
    const float c=std::cos(turn),s=std::sin(turn);
    const float rx=r.x-mx,rz=r.z-mz,tx=r.tx-mx,tz=r.tz-mz;
    r.x=mx+dx+rx*c+rz*s;r.z=mz+dz+rz*c-rx*s;r.tx=mx+dx+tx*c+tz*s;r.tz=mz+dz+tz*c-tx*s;r.h=rs_wrap(r.h+hturn);
}
inline float seat_lateral(float x,float z,float mx,float mz,float h) {return (x-mx)*std::cos(h)-(z-mz)*std::sin(h);}
inline void seat_mirror(ReSeat &r,float mx,float mz,float h) {
    const float hx=std::sin(h),hz=std::cos(h);
    float l=(r.x-mx)*hz-(r.z-mz)*hx;r.x-=2.0f*l*hz;r.z+=2.0f*l*hx;
    l=(r.tx-mx)*hz-(r.tz-mz)*hx;r.tx-=2.0f*l*hz;r.tz+=2.0f*l*hx;
}
// local452 relay riders (user 2026-12-08 「적무장들은 진행방향쪽으로 앞으로 가고 아군대기무장들은 진행반대방향으로 좀 내려가야지」, 「아군
// 대기무장이 그래도 싸우는 무장보다는 한명이 앞에 있어야지 적군 대기무장도 한명은 싸우는 무장보다 뒤에있어야되고」, 「각각 대기무장 1 2 별로 내가
// 각각 컨트롤할 수 있게해줘 싸우는 무장들 1:1로 … 1:2 , 1:3 , 2:1, 3:1, 2:2, 3:3 구도도 내가 직접 그릴 수 있게」): in the rounds and holds the
// fighters stay level as the original seats them; each waiting rider stands at its own spot from its own fighter, per formation
// (the riders on stage now: player side count : enemy side count, each with its fighter, 1..3): ahead along the travel (negative =
// behind) and out (away from the other fighter). kForm[player count - 1][enemy count - 1]: the player side's riders, the enemy side's
// riders in the order they stand on stage (n of a side = count - 1 used), and the camera of that formation. The user's preview values
// (2026-12-08 「이렇게 한번 해보자」); a slot the formation does not use is 0.
struct FormSpot {float ahead,out;};
struct Form {FormSpot p[2],e[2];CcView cam;};
constexpr FormSpot kNo{0.0f,0.0f};
constexpr Form kForm[3][3]={
    {{{kNo,kNo},{kNo,kNo},kCcCam} /*1:1*/,
     {{kNo,kNo},{{-600.0f,150.0f},kNo},kCcCam12} /*1:2*/,
     {{kNo,kNo},{{-475.0f,350.0f},{325.0f,400.0f}},kCcCam} /*1:3*/},
    {{{{-450.0f,300.0f},kNo},{kNo,kNo},kCcCam} /*2:1*/,
     {{{-475.0f,250.0f},kNo},{{300.0f,325.0f},kNo},kCcCam} /*2:2*/,
     {{{-575.0f,150.0f},kNo},{{350.0f,300.0f},{-550.0f,250.0f}},kCcCam} /*2:3*/},
    {{{{-675.0f,-325.0f},{-550.0f,200.0f}},{kNo,kNo},kCcCam} /*3:1*/,
     {{{-775.0f,-200.0f},{-550.0f,200.0f}},{{225.0f,400.0f},kNo},kCcCam} /*3:2*/,
     {{{-800.0f,-125.0f},{-400.0f,350.0f}},{{225.0f,500.0f},{-375.0f,300.0f}},kCcCam} /*3:3*/}};
inline unsigned form_clamp(unsigned n) {return n<1u?0u:n>3u?2u:n-1u;}
// The spot of a side's rider at place k (0 the first on stage, 1 the second) with the counts on stage (fighter included).
inline FormSpot form_spot(unsigned n_player,unsigned n_enemy,bool enemy,unsigned k) {
    const Form &f=kForm[form_clamp(n_player)][form_clamp(n_enemy)];
    const unsigned r=k>1u?1u:k;
    return enemy?f.e[r]:f.p[r];
}
inline const CcView &form_cam(unsigned n_player,unsigned n_enemy) {return kForm[form_clamp(n_player)][form_clamp(n_enemy)].cam;}
// local622 (user 「일기토 끝났을때 이긴팀 난입한 무장들 모두 보여야하는데 지금은 마지막 무장만 보이는거같아」): in the end scene the
// winner's waiting riders (those who came in) close in from their formation spots (450..800 behind) to its flanks: place 0 on one
// side, place 1 on the other, a little behind, in the winner's own heading (ahead along it, out to its (cos h, -sin h) side).
constexpr FormSpot kEndSpot[2]={{-150.0f,180.0f},{-150.0f,-180.0f}};
inline FormSpot end_spot(unsigned k) {return kEndSpot[k>1u?1u:k];}
// local622 (user 「교대버튼 누르면 카메라 줌을 조금만 땡겨서 아군 무장들이 다보이게끔」): while the 교대 list is up the shot is kCcSwapWide
// farther and aims back along the travel by half the farthest waiting rider of the player's side on stage (riders that have not come
// in stay out of the scene: only those who came in can be switched to). 0 with nobody waiting.
constexpr float kCcSwapWide=1.3f;
inline float cc_swap_back(unsigned n_player,unsigned n_enemy) {
    float back=0.0f;   // (not `far`: a Windows header macro)
    for(unsigned k=0;k+1u<(n_player>3u?3u:n_player);++k){const float a=form_spot(n_player,n_enemy,false,k).ahead;if(a<back)back=a;}
    return back*0.5f;
}
// local622 (user 「너무 사망과 포로가 많아지면 좀 그래」 → 「추천안대로」): the original rolls death and capture only for a loser at 0 HP
// (375340 / 376540: +0xF1 == 0), and a 5-round original duel mostly ends on points, while about 90 % of the relay duels end at 0.
// So a relay duel settles a loser that was not finished by a 필살 at 1 HP (the injury, the unit's 사기 and the record stay; no
// death, no capture roll). The winner must be above 1 (3747A0 picks the winner by end HP); at 1 the loser stays at 0.
inline bool spare_loser(int loser_hp,int winner_hp,bool special_finish) {return loser_hp==0 && winner_hp>1 && !special_finish;}
// local623 (user 「일격 자체 빈도를 줄일수는 없나? 연속일기토한 무장들이 너무 자주 일격에 당하는거같아 … 일격조건도 그대로 두는데 일격 빈도를
// 좀 조절하자」, 「일격에의한 사망, 포로 굴림을 원작에비해 1/10로 줄여줘 그래야 릴레이 일기토 의미가 사니까」): a duel shown as a scene keeps
// an 일격 the original rolled one time in kOneHitKeepOf (the original roll is a hash of the two 무력 and two world counters, so one
// pair gets the same answer again and again). The others go on as a duel without 일격 (a relay duel). The 일격 that stays is the
// original scene with its own death / capture rolls. h: any number that differs from duel to duel.
constexpr unsigned kOneHitKeepOf=10;
// local624 (user 「일기토에서 졌다고 28로 시작하는건 말도안돼.. 90이나 70 이정도 선에서 움직이도록해야 수싸움이있지. 원작 일기토 체력조건을
// 조금 완화해봐」, 「일기토 패배후 90 두번패배후 80 세번패배후 70」, 「패배횟수를 세이브에 남기면 안되고.. 원작에서 일기토 패배후 처리하는걸 우리
// 릴레이 일기토에 맞게 체력을 조정하는거야」): a relay duel starts at the duel HP +0xF1, 70 at least. The original leaves the HP a duel
// ended on in +0xF1 (a loser's is 0 or 1); after the relay's results it is at least 10 under the start instead, 70 at least. No record
// of its own: +0xF1 is the original's, saved by the original, and the 순 recovery 2E9820 gives it back as before.
constexpr int kStartHpMin=70,kDuelCost=10;
inline int start_hp(int f1) {return f1<kStartHpMin?kStartHpMin:f1>100?100:f1;}
inline int after_hp(int f1,int left) {   // f1: +0xF1 before the duel, left: what the original wrote
    const int floor=start_hp(start_hp(f1)-kDuelCost);
    return left>floor?start_hp(left):floor;
}
// 급소 plays the original 반격 scene (state 0xE), whose strike 27 / 29 is 80 or 120 frames by the weapon series. The even clip 16 / 17
// (96 frames) starts kPoseLateHeavy frames later, so it lands on the same frame 68.
constexpr float kPoseLateHeavy=24.0f;
inline bool onehit_keep(unsigned h) {
    h^=h>>16;h*=0x7FEB352Du;h^=h>>15;h*=0x846CA68Bu;h^=h>>16;
    return h%kOneHitKeepOf==0u;
}
constexpr float kCcSmooth=0.3f,kCcDistMax=4000.0f,kCcWiden=1.25f,kCcSnap=600.0f;
inline void cc_offset(float ux,float uz,float side,float azim,float pitch,float o[3]) {   // target -> eye, unit
    const float h=std::cos(pitch),b=-std::cos(azim),s=std::sin(azim)*side;
    o[0]=(b*ux+s*-uz)*h;o[1]=std::sin(pitch);o[2]=(b*uz+s*ux)*h;
}
// a heading at more than 90 degrees from the axis in use: the pair rides the other way (the camera cuts to keep the screen direction)
inline bool cc_reversed(float fx,float fz,float ux,float uz) {return fx*ux+fz*uz<0.0f;}
inline float cc_widen(float d) {const float w=d*kCcWiden;return w>kCcDistMax?kCcDistMax:w;}
// critically damped spring toward target (vel carries over between frames; dt in seconds)
inline float cc_damp(float cur,float target,float &vel,float smooth,float dt) {
    const float omega=2.0f/(smooth>0.0001f?smooth:0.0001f),x=omega*dt,e=1.0f/(1.0f+x+0.48f*x*x+0.235f*x*x*x);
    const float change=cur-target,temp=(vel+omega*change)*dt;
    vel=(vel-omega*temp)*e;
    return target+(change+temp)*e;
}
// local447 (no longer used by the camera since local452, which cuts on a reversal instead): the heading turned to agree with the axis.
inline void cc_axis(float &fx,float &fz,float ux,float uz) {if(fx*ux+fz*uz<0.0f){fx=-fx;fz=-fz;}}
// Hit feel: a hit-stop (ms of held scene timer and seats), a camera shake (amplitude in world units, seconds), a punch zoom for big hits
// (회심 / 반격·급소 / 필살 / 무쌍 / the final 합): the distance down the shot's punch share over kCcPunchIn s and back over kCcPunchOut s.
struct CcHit {float stop_ms,shake_amp,shake_s;bool punch;};
inline CcHit cc_hit(bool big,float shake=kCcCam.shake) {return big?CcHit{83.0f,shake*kCcShakeBigMul,0.25f,true}:CcHit{50.0f,shake,0.2f,false};}
constexpr float kCcPunchIn=0.08f,kCcPunchOut=0.2f;
inline float cc_ease(float s) {return s<=0.0f?0.0f:s>=1.0f?1.0f:s*s*(3.0f-2.0f*s);}
inline float cc_punch(float t,float share=kCcCam.punch) {   // distance factor t seconds after the hit (1 = none)
    if(!(t>=0.0f))return 1.0f;
    if(t<kCcPunchIn)return 1.0f-share*cc_ease(t/kCcPunchIn);
    if(t<kCcPunchIn+kCcPunchOut)return 1.0f-share*(1.0f-cc_ease((t-kCcPunchIn)/kCcPunchOut));
    return 1.0f;
}
inline void cc_shake(float t,float dur,float amp,float out[3]) {   // eye offset, decaying to 0 at dur
    out[0]=out[1]=out[2]=0.0f;
    if(!(t>=0.0f) || t>=dur || dur<=0.0f)return;
    float k=1.0f-t/dur;k*=k;
    out[0]=amp*k*std::sin(t*97.0f);out[1]=amp*k*0.7f*std::sin(t*131.0f+1.3f);out[2]=amp*k*std::sin(t*83.0f+2.1f);
}
// local467 round flow, one tick after the original's (native_duel_manual cc_flow; pure so the fixture replays whole duels).
// local466 recording (03:20, 200 records): the pair rode on, but (1) during a 합 both headings turned while the places kept their
// world offset, so the pair fell from side by side (lateral -140) to staggered (-92) and every re-seat snapped it back; (2) the circle
// (1400) brings the pair back over the original spot about every 9 s, and a re-seat closer than kCcSnap (600) was not taken for one:
// records 72 and 147 stood on the original places again (-139 / 140, -19), the eye cut 1434 / 376 across. Now a tick turns the places
// about the middle with the headings (the pair turns as one, hold_ride's place_pair), and a re-seat is also known by the original spot
// (learned at the first re-seat taken by its jump): both seats back within kFlowSpotTol of it.
constexpr float kFlowSpotTol=3.0f;
struct FlowState {
    bool ok=false,hd_ok=false,orig_ok=false,spot_ok=false;
    float mid_x=0,mid_z=0,vel_x=0,vel_z=0,last_ph=0,orig_h=0,phi=0,hd_last[2]={0,0},spot[2][2]={{0,0},{0,0}};
    unsigned moves=0,spot_moves=0,mirrors=0,rewrites=0,resets=0;
};
struct FlowOut {bool reseat=false,by_spot=false,hd_reset=false,mirrored=false,moved=false;float dx=0,dz=0,turn=0,hturn=0,hl=0,step=0;};
inline FlowOut flow_step(FlowState &f,ReSeat s[2],unsigned player,bool run,float cam_side,float circle_r,bool circle) {
    FlowOut o;
    player&=1u;
    float mx=(s[0].x+s[1].x)*0.5f,mz=(s[0].z+s[1].z)*0.5f;
    if(!run){f.hd_ok=false;f.phi=0.0f;if(f.ok){f.vel_x=mx-f.mid_x;f.vel_z=mz-f.mid_z;const float vl=std::sqrt(f.vel_x*f.vel_x+f.vel_z*f.vel_z);if(vl>kCcCircleStepMax)f.vel_x=f.vel_z=0.0f;}}
    if(f.ok && run) {
        float dx=f.mid_x-mx,dz=f.mid_z-mz;const float d2=dx*dx+dz*dz;
        const bool big=d2>kCcSnap*kCcSnap && d2<kCcFlowMax*kCcFlowMax;
        bool at_spot=f.spot_ok && d2>1.0f;
        for(unsigned k=0;k<2 && at_spot;++k)if(std::fabs(s[k].x-f.spot[k][0])>kFlowSpotTol || std::fabs(s[k].z-f.spot[k][1])>kFlowSpotTol)at_spot=false;
        if(big || at_spot) {
            if(!f.spot_ok){for(unsigned k=0;k<2;++k){f.spot[k][0]=s[k].x;f.spot[k][1]=s[k].z;}f.spot_ok=true;}
            dx+=f.vel_x;dz+=f.vel_z;   // the pair keeps riding through the re-seat tick (no stand-still)
            o.reseat=o.moved=true;o.by_spot=!big;o.dx=dx;o.dz=dz;
            const float raw_ph=s[player].h;
            o.hd_reset=std::fabs(rs_wrap(raw_ph-f.last_ph))>1e-4f;
            if(o.hd_reset){f.orig_h=raw_ph;f.orig_ok=true;}
            o.hturn=circle && o.hd_reset?rs_wrap(f.last_ph-raw_ph):0.0f;
            o.turn=circle && f.orig_ok?rs_wrap(f.last_ph-f.orig_h):0.0f;
            for(unsigned k=0;k<2;++k)reseat_turn(s[k],mx,mz,dx,dz,o.turn,o.hturn);
            mx+=dx;mz+=dz;
            o.hl=seat_lateral(s[player].x,s[player].z,mx,mz,s[player].h);
            o.mirrored=circle && o.hl>kCcSideMin;
            if(o.mirrored){++f.mirrors;const float hp=s[player].h;for(unsigned k=0;k<2;++k)seat_mirror(s[k],mx,mz,hp);}
            if(circle){f.phi=o.turn;f.hd_ok=true;for(unsigned k=0;k<2;++k)f.hd_last[k]=s[k].h;}
            ++f.moves;if(o.by_spot)++f.spot_moves;
        } else if(circle) {
            const float fx=std::sin(f.last_ph),fz=std::cos(f.last_ph);
            float step=(mx-f.mid_x)*fx+(mz-f.mid_z)*fz;
            if(step>kCcCircleStepMax)step=kCcCircleStepMax;
            if(step<-kCcCircleStepMax)step=-kCcCircleStepMax;
            o.step=step;
            f.vel_x=mx-f.mid_x;f.vel_z=mz-f.mid_z;
            {const float vl=std::sqrt(f.vel_x*f.vel_x+f.vel_z*f.vel_z);if(vl>kCcCircleStepMax){f.vel_x*=kCcCircleStepMax/vl;f.vel_z*=kCcCircleStepMax/vl;}}
            const float dth=-cam_side*step/circle_r;
            if(!f.hd_ok){f.phi=f.orig_ok?rs_wrap(s[player].h-f.orig_h):0.0f;for(unsigned k=0;k<2;++k)f.hd_last[k]=s[k].h;f.hd_ok=true;}
            f.phi=rs_wrap(f.phi+dth);
            for(unsigned k=0;k<2;++k) {
                // 37D930 never writes +0xF0 (decompile 1a4a447d). A rewrite by the round states: back near the original's frame (the
                // turn so far undone) = a reset, phi on top; a small change (an ease or a step) rides as it is.
                const float d=rs_wrap(s[k].h-f.hd_last[k]);
                const bool reset=d!=0.0f && std::fabs(rs_wrap(d+f.phi))<std::fabs(d);
                if(d!=0.0f)++f.rewrites;
                if(reset)++f.resets;
                const float h=s[k].h;
                reseat_turn(s[k],mx,mz,0.0f,0.0f,dth,0.0f);   // the pair turns as one about its middle
                s[k].h=rs_wrap(reset?h+f.phi:h+dth);
                f.hd_last[k]=s[k].h;
            }
            o.moved=dth!=0.0f;
        }
    }
    f.last_ph=s[player].h;f.mid_x=mx;f.mid_z=mz;f.ok=true;
    return o;
}
}
