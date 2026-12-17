// duel_manual_script.h fixture ([diagnostics] duel_manual_test, docs/MANUAL_DUEL.md section 7). Pure: no game image, no game memory.
// Mock checks of the scripted blocks and of the settlement-test columns, not in-game verification.
#include "../src/duel_manual_script.h"
#include "../src/duel_s11_rules.h"
#include <cstdio>
#include <cwchar>
#include <initializer_list>
static int checks=0,failures=0;
static void ok(bool v,const char *what) {++checks;if(!v){++failures;std::printf("FAIL %s\n",what);}}
using namespace duel_manual_script;
// An original-shaped block: header, rows with W/L/D, start / final HP, a 무력 gap in row +4 and some filler in the unknown fields.
static void make_orig(int *b,int w0,int w1,int s0,int f0,int s1,int f1,int fate) {
    for(int i=0;i<kInts;++i)b[i]=1000+i;
    b[0]=w0;b[1]=7;b[2]=0;b[3]=fate;
    const int w[2]={w0,w1},s[2]={s0,s1},f[2]={f0,f1};
    for(int row=0;row<2;++row) {
        const int rb=row_base(row);
        b[rb]=w[row];b[rb+2]=s[row];b[rb+3]=f[row];b[rb+4]=s[row]-3;
        for(int r=1;r<=5;++r){b[rb+4+r]=s[row]-3*r;b[rb+0xA+r]=9;b[rb+0x10+r]=r&3;}
    }
}
// 3747A0's round loop as the decompile reads it: HP after round r = HP before - the other row's damage of round r, a KO stops.
// both_first = both hits of a round land before the KO check; otherwise row 0 first, then row 1 (the order the forcing must survive).
static void play_loop(const int *b,int out_final[2],bool both_first,bool row1_first) {
    int hp[2]={b[row_base(0)+4],b[row_base(1)+4]};
    for(int r=1;r<=kRounds;++r) {
        const int d0=b[row_base(1)+0xA+r],d1=b[row_base(0)+0xA+r];   // damage taken by row 0 / row 1
        if(both_first) {hp[0]-=d0;hp[1]-=d1;}
        else {
            const int order[2]={row1_first?1:0,row1_first?0:1};
            bool ko=false;
            for(int i:order){hp[i]-=(i==0?d0:d1);if(hp[i]<=0){hp[i]=0;ko=true;break;}}
            if(ko)break;
        }
        if(hp[0]<0)hp[0]=0;
        if(hp[1]<0)hp[1]=0;
        if(hp[0]==0 || hp[1]==0)break;
    }
    out_final[0]=hp[0];out_final[1]=hp[1];
}
static void check_plan(const int *orig,int segments,const char *name) {
    char what[160];
    const Plan p=build(orig,segments);
    std::snprintf(what,sizeof what,"%s: plan built",name);ok(p.why==0 && p.segments==segments,what);
    if(p.why)return;
    const int rounds=segments*kRounds;
    bool header=true,cont=true,mono=true,early_ko=false,blocks_zero=true,damage_ok=true,codes_ok=true,hp_ok=true,small=true;
    for(int row=0;row<2;++row) {
        const int rb=row_base(row),other=row_base(1-row);
        int prev=orig[rb+2];
        for(int k=0;k<segments;++k) {
            const int *b=p.block[k];
            for(int i:{0,1,2,3})if(b[i]!=orig[i])header=false;
            if(b[rb]!=orig[rb] || b[rb+2]!=orig[rb+2] || b[rb+1]!=orig[rb+1] || b[rb+0xA]!=orig[rb+0xA] || b[rb+0x10]!=orig[rb+0x10])header=false;
            if(b[rb+4]!=prev)cont=false;
            for(int r=1;r<=kRounds;++r) {
                const int g=k*kRounds+r,before=b[rb+4+r-1],after=b[rb+4+r],dealt=b[other+0xA+r];
                if(after>before)mono=false;
                if(before-after!=dealt)damage_ok=false;
                if(dealt<0)damage_ok=false;
                if(segments>=4 && dealt>12)small=false;   // San11-sized hits over 20+ rounds (at most 100 HP spread, crit / counter double)
                if(after<=0 && g<rounds)early_ko=true;
                if(kind_of(g)==Block && dealt!=0)blocks_zero=false;
                const int c=b[rb+0x10+r];
                if(c<0 || c>3)codes_ok=false;
                if(kind_of(g)==Normal && c!=0)codes_ok=false;
            }
            if(b[rb+3]!=b[rb+4+kRounds])hp_ok=false;
            prev=b[rb+4+kRounds];
        }
        if(p.block[segments-1][rb+3]!=orig[rb+3])hp_ok=false;
    }
    std::snprintf(what,sizeof what,"%s: header, W/L, start HP and unknown fields stay original",name);ok(header,what);
    std::snprintf(what,sizeof what,"%s: each block starts where the last one ended",name);ok(cont,what);
    std::snprintf(what,sizeof what,"%s: HP never rises",name);ok(mono,what);
    std::snprintf(what,sizeof what,"%s: HP after a round = before - the other row's damage",name);ok(damage_ok,what);
    std::snprintf(what,sizeof what,"%s: no KO before the last round",name);ok(!early_ko,what);
    std::snprintf(what,sizeof what,"%s: blocked rounds deal nothing",name);ok(blocks_zero,what);
    std::snprintf(what,sizeof what,"%s: codes 0..3, normal rounds 0",name);ok(codes_ok,what);
    std::snprintf(what,sizeof what,"%s: block end HP = row +3, last = original final HP",name);ok(hp_ok,what);
    std::snprintf(what,sizeof what,"%s: per-round damage stays small",name);ok(small,what);
    // The round states 37A820 would pick: some 회심 (0xD), some 반격 (0xE), some plain (0xB) over the whole script.
    int st[3]={0,0,0};
    for(int k=0;k<segments;++k)for(int r=1;r<=kRounds;++r) {
        const int a=p.block[k][row_base(0)+0x10+r],b=p.block[k][row_base(1)+0x10+r];
        st[(a==3 || b==3)?2:(a==1 || b==1)?1:0]++;
    }
    std::snprintf(what,sizeof what,"%s: plain, 회심 and 반격 rounds all appear",name);ok(st[0]>0 && st[1]>0 && st[2]>0,what);
    // Settlement columns: the forced original block reaches the original final HP under every hit order.
    int forced[0x30];
    for(int i=0;i<kInts;++i)forced[i]=orig[i];
    const int target[2]={orig[row_base(0)+3],orig[row_base(1)+3]};
    force_targets(forced,target);
    bool reach=true;
    for(int mode=0;mode<3;++mode) {
        int fin[2];play_loop(forced,fin,mode==0,mode==2);
        if(fin[0]!=target[0] || fin[1]!=target[1])reach=false;
    }
    std::snprintf(what,sizeof what,"%s: forced columns end on the target HP (any hit order)",name);ok(reach,what);
    ok(forced[row_base(0)+4]==orig[row_base(0)+2] && forced[row_base(1)+4]==orig[row_base(1)+2],"forced: 무력 gap cancelled (row +4 = start HP)");
}
// local305 relay flow: the command of the next 합 from the player's input, the look-ahead and the join hold's command, the next hold,
// the strip buttons, the 투지 gating against the engine's own legality, special round codes and the 무쌍 hit split.
static void check_plan_list() {
    namespace s11=duel_s11;
    bool cost_ok=true;
    for(int c=0;c<kPlanCommands;++c) {
        const int a=s11::command_action(c);
        if(kPlanCost[c]!=(a>=0?s11::kCost[a]:0))cost_ok=false;
        if((plan_special(c) || plan_retreat(c))!=(a>=0))cost_ok=false;
    }
    ok(cost_ok && kPlanCommands==17 && plan_act(kCmdAct0) && plan_act(kCmdAct0+4) && !plan_act(kCmdAct0+5) && kCmdAct0==s11::CmdAct0 && plan_retreat(kCmdRetreat) && kCmdRetreat==s11::CmdRetreat && s11::command_action(kCmdRetreat)==3,
       "plan: costs = the engine's kCost by command_action, specials and 퇴각 (local306, action 3) = commands with an action");
    {
        int who=7;
        FlowInput in;in.act=1;
        ok(flow_command(in,who)==kCmdAct0+1 && who==-1,"flow: no pending command -> the action kept");
        in.pend=7;ok(flow_command(in,who)==7 && who==-1,"flow: a pending 필살 goes first");
        in.pend=9;in.who=2;ok(flow_command(in,who)==9 && who==2,"flow: a pending 교대 with its member");
        in.autoplay=true;ok(flow_command(in,who)==-1 && who==-1,"flow: 자동 -> the engine's AI, nothing pending is sent");
        FlowInput bad;bad.act=7;ok(flow_command(bad,who)==kCmdAct0+2,"flow: an action out of range -> 수비");
        ok(flow_peeks(kCmdAct0,false) && flow_peeks(kCmdAct0+5,false) && flow_peeks(9,false),"flow: an action or a 교대 is looked ahead");
        ok(!flow_peeks(4,false) && !flow_peeks(8,false) && !flow_peeks(-1,false) && !flow_peeks(1,true),
           "flow: a 필살, 자동 and a join hold's own 합 are not");
        ok(join_command(-1,false,3)==kCmdAct0+3 && join_command(9,false,1)==9 && join_command(9,true,1)==kCmdAct0+1 && join_command(4,false,0)==kCmdAct0 && join_command(-1,true,6)==kCmdAct0+2,
           "local626: a join hold's 합 plays the action or the 교대 chosen in it; on the joiner's side, or with a 필살 / 퇴각 waiting, the action");
        ok(next_hold(true,HoldSwap,true)==HoldStart && next_hold(false,HoldSpecial,false)==HoldSpecial && next_hold(false,HoldSwap,false)==HoldSwap,
           "flow: the start hold first, then a 필살 / 교대 asked for");
        ok(next_hold(false,0,false)==HoldGap && next_hold(false,HoldSpecial,true)==HoldGap && next_hold(false,HoldJoin,false)==HoldGap,
           "flow: else the gap ride (also while 자동 plays)");
        ok(flow_distance(HoldGap)==1200.0f && flow_distance(HoldStart)==2500.0f && flow_distance(HoldJoin)==2500.0f && kGapMs==1250u,
           "flow: the gap rides 2 s filmed from 1200, every full hold from 2500");
        ok(gap_ms(1)==500u && gap_ms(2)==750u && gap_ms(3)==1000u && gap_ms(4)==1250u && gap_ms(5)==1500u && gap_ms(0)==250u && gap_ms(6)==kGapMs,
           "flow (local308 / local309): the installer's short gap 0..5 = 0.25-1.5 s in 0.25 s steps, anything else 1.25 s");
        ok(gap_none(6) && !gap_none(0) && !gap_none(5) && !gap_none(7) && kGapNone==6u,"flow (local312): choice 6 = no gap");
        ok(relay_round_cap(2)==15 && relay_round_cap(3)==15 && relay_round_cap(4)==20 && relay_round_cap(5)==25 && relay_round_cap(6)==30 &&
           relay_round_ext(2)==0 && relay_round_ext(3)==0 && relay_round_ext(4)==5 && relay_round_ext(6)==5 && kRoundExtPct==15,
           "cap (local312): 15 for 2-3 fighters, +5 a fighter from 4 to 30 at 6, one +5 extension from 4 at 15 %");
        {   // local313: the join ask, duel_relay_join 0..10 = 0..100 % per asked extra
            std::uint32_t st=join_seed(0,0);
            bool never=true,always=true;
            for(int i=0;i<1000;++i){never=never && !join_accepts(st,0);always=always && join_accepts(st,10) && join_accepts(st,12);}
            ok(never && always && join_seed(0,0)!=0u && kJoinStepDefault==5u,"join (local313): step 0 never joins, 10 and above always, the seed is never 0");
            int counts[11]={};
            for(unsigned step=1;step<10;++step){std::uint32_t s2=join_seed(12345u+step,step);for(int i=0;i<20000;++i)if(join_accepts(s2,step))++counts[step];}
            bool near=true;
            for(unsigned step=1;step<10;++step){const int want=static_cast<int>(step)*2000;near=near && counts[step]>want-400 && counts[step]<want+400;}
            ok(near,"join (local313): steps 1-9 accept about step * 10 % (20000 asks each, within 2 %)");
            std::uint32_t a=join_seed(777,3),b=join_seed(777,3),z=0;
            bool same=true;
            for(int i=0;i<64;++i)same=same && join_accepts(a,5)==join_accepts(b,5);
            join_next(z);
            ok(same && z!=0u && join_seed(777,3)!=join_seed(777,4),"join (local313): one seed, one answer sequence; a zero state recovers");
        }
        ok(special_button(false,-1)==0 && special_button(true,-1)==1 && special_button(true,5)==2 && special_button(false,8)==2 && special_button(true,9)==1,
           "strip: 필살 off / on / pending");
        ok(swap_button(true,0,-1)==0 && swap_button(true,1,-1)==1 && swap_button(true,1,9)==2 && swap_button(false,2,-1)==3 && swap_button(false,0,9)==2,
           "strip: 교대 no member / on / pending / used");
        // local306 (「2A」): the 교대 place turns into 퇴각 once no 교대 can be made now, and a 퇴각 pending keeps it
        ok(retreat_button(1,true,-1)==0 && retreat_button(2,true,-1)==0 && retreat_button(0,true,-1)==1 && retreat_button(3,true,-1)==1 &&
           retreat_button(3,false,-1)==3 && retreat_button(0,false,5)==3 && retreat_button(1,true,kCmdRetreat)==2 && retreat_button(3,false,kCmdRetreat)==2,
           "strip: 퇴각 on the 교대 place (교대 possible / pending: none; used or no member: on, short of 투지: off; pending)");
        in.autoplay=false;in.pend=kCmdRetreat;in.who=1;
        ok(flow_command(in,who)==kCmdRetreat && who==-1 && !flow_peeks(kCmdRetreat,false),"flow: a pending 퇴각 goes first and is not looked ahead");
        ok(next_hold(false,HoldRetreat,false)==HoldRetreat && next_hold(false,HoldRetreat,true)==HoldGap && flow_distance(HoldRetreat)==2500.0f,
           "flow: 퇴각 pressed during a 합 opens its full hold (not while 자동 plays)");
        ok(crit_view(0,0)==0 && crit_view(0,5)==5 && crit_view(0,6)==6 && crit_view(1,9)==6 && crit_view(2,-1)==0 && crit_view(3,0)==6 &&
           guard_view(0)==0 && guard_view(7)==7 && guard_view(20)==15 && guard_view(-2)==0,
           "status: charge 0-5 of 6, ready from 6 or in 일격 중시; guard timers 0-15");
    }
    {   // gating as the strip does it: a 필살 is offered when the engine's legal() allows it now, and then never fails in step()
        bool gate_ok=true,none_failed=true;
        for(int morale=0;morale<=300;morale+=10)for(int c=4;c<=8;++c) {
            s11::Duel d{};d.side[0].morale=morale;
            if(s11::legal(d,0,s11::command_action(c))!=(kPlanCost[c]<=morale))gate_ok=false;
        }
        for(unsigned seed=1;seed<=200;++seed) {
            s11::Duel d{};
            for(int s=0;s<2;++s){d.side[s].count=1;d.side[s].f[0].id=s+1;d.side[s].f[0].str=70+10*s;d.side[s].f[0].hp=100;}
            d.side[0].morale=static_cast<int>(seed*7%301);
            s11::start(d,seed);
            for(int k=0;k<30 && !d.finished;++k) {
                int c=d.side[0].stance;
                for(int x=8;x>=4;--x)if(s11::legal(d,0,s11::command_action(x))){c=x;break;}
                const int cmd[2]={c,s11::CmdAi};
                if(s11::step(d,cmd).side[0].special_failed)none_failed=false;
            }
        }
        ok(gate_ok,"gate: a 필살 is offered exactly when its cost fits the 투지");
        ok(none_failed,"gate: a 필살 the strip offers never fails in the engine (200 seeds, 30 합)");
    }
    {   // the look-ahead (local305): a copy stepped with one stance / 교대 brings in the same joiners with the same cuts as the real 합
        // stepped with another stance (the stance chosen in the join hold) or with the 교대 itself, for the scene's config. The AI side's
        // own roll comes first, so a copy played by the AI may differ (counted, not checked: why 자동 is never looked ahead).
        // local306: the scene's config has retreat on — the computer's retreat (its special roll, before the stance phase) must come out
        // the same in the copy and the real 합.
        bool same=true;int joins=0,looks=0,ai_differs=0,ai_retreats=0;
        for(unsigned seed=1;seed<=400;++seed) {
            s11::Duel d{};
            d.side[0].count=d.side[1].count=3;
            for(int i=0;i<3;++i){d.side[0].f[i].str=62+12*i;d.side[1].f[i].str=88-9*i;}
            if(seed>200)for(int i=0;i<3;++i){d.side[0].f[i].str=84+4*i;d.side[1].f[i].str=58+5*i;}   // local306: a weaker computer side, so it retreats
            d.cfg.drop_swap_on_join=true;d.cfg.join_cut_den=kEntryDen;d.cfg.swap_limit=1;d.cfg.dmg_num=d.cfg.dmg_den=1;d.cfg.retreat=true;
            d.cfg.rps=true;   // rps 2026-12-11: the scene plays actions
            s11::start(d,seed);
            for(int k=0;k<30 && !d.finished;++k) {
                const int a=static_cast<int>((seed+k)%6),b=static_cast<int>((seed*3+k)%6);
                const int look=k%3==1?s11::CmdSwap:kCmdAct0+a;
                s11::Duel probe=d;
                if(look==s11::CmdSwap)probe.swap_pick[0]=2;
                const int cp[2]={look,s11::CmdAi};
                const s11::RoundResult pr=s11::step(probe,cp);
                s11::Duel alt=d;
                const int ca[2]={s11::CmdAi,s11::CmdAi};
                const s11::RoundResult ar=s11::step(alt,ca);
                if(ar.side[0].join_in!=pr.side[0].join_in || ar.side[1].join_in!=pr.side[1].join_in)++ai_differs;
                const int real=join_command((seed+k)%2?9:-1,false,b);   // local626: the hold may change between an action and a 교대
                if(real==s11::CmdSwap)d.swap_pick[0]=2;
                const int cr[2]={real,s11::CmdAi};
                const s11::RoundResult rr=s11::step(d,cr);
                ++looks;
                for(int s=0;s<2;++s)if(rr.side[s].join_in!=pr.side[s].join_in || rr.side[s].join_cut!=pr.side[s].join_cut)same=false;
                if((rr.side[1].special==3)!=(pr.side[1].special==3) || (pr.side[1].special==3 && (!rr.finished || rr.winner!=pr.winner)))same=false;
                if(rr.side[1].special==3)++ai_retreats;
                if(rr.side[0].join_in>=0 || rr.side[1].join_in>=0)++joins;
            }
        }
        std::printf("{\"look_ahead\":{\"looks\":%d,\"joins\":%d,\"ai_side_differs\":%d,\"ai_retreats\":%d}}\n",looks,joins,ai_differs,ai_retreats);
        ok(same && joins>=20 && ai_retreats>0,"look-ahead (retreat on, rps, the scene's config): an action / 교대 copy brings in the same joiners with the same cuts, "
           "and the same computer retreat, as the real 합 (400 seeds)");
    }
    {
        // bound table (local619: retimed copies; 「창을 들어서 막던 동작」, 「회피를 빠르게하고 반격이 일찍」, 「기세 모션을 빼고 … 말만 타고 달리는게」)
        ok(act_pose(0,13,false)==12 && act_pose(0,15,true)==14 && act_pose(0,35,false)==-1 && act_pose(0,37,true)==-1,
           "action poses (bound): 빠른 공격 the single strike on its own side");
        ok(act_pose(1,13,false)==16 && act_pose(1,15,true)==17 && act_pose(1,35,false)==-1,
           "action poses (bound): 강한 공격 the set's own long slash retimed (16 / 17)");
        ok(act_pose(2,13,false)==31 && act_pose(2,15,false)==33 && act_pose(2,35,false)==31 && act_pose(2,37,false)==33 && act_pose(2,35,true)==-1,
           "action poses (bound): 수비 raises the weapon to block (31 / 33); taking damage on the stopped side keeps the original");
        ok(act_pose(3,13,false)==34 && act_pose(3,15,true)==36 && act_pose(3,13,false,true)==40 && act_pose(3,35,false,true)==40 && act_pose(3,15,false,true)==41 &&
           act_pose(3,13,false,false,true,4)==40 && act_pose(3,15,false,false,true,4)==41 && act_pose(3,15,false,false,true,0)==36,
           "action poses (bound): 반격 dodges (34 / 36); after a dodge or poking a 기세 it plays 회피반격 (40, the right-hand rider 41)");
        ok(act_pose(4,35,false)==44 && act_pose(4,13,false)==44 && act_pose(4,15,false)==45 && act_pose(4,13,true)==39 && act_pose(4,15,true)==43 && act_pose(4,35,true)==39 &&
           act_pose(4,13,true,false,true,3)==44 && act_pose(4,37,true,false,true,3)==45 && act_pose(1,13,true,false,true,0,true)==39 && act_pose(1,15,true,false,true,0,false)==17 &&
           act_pose(6,13,false)==-1 && act_pose(0,39,false)==-1,
           "action poses (bound): 기세 rides on with the gathering effect (44 / 45), hit while gathering it takes the hit; every other id keeps the original motion");
        ok(s11::rps_gain(s11::ActIdle,s11::ActQuick)==0 && s11::rps_gain(s11::ActIdle,s11::ActFocus)==0 && s11::rps_deal(s11::ActIdle,s11::ActQuick)==0 &&
           s11::rps_deal(s11::ActQuick,s11::ActIdle)==s11::kRpsQuick && s11::rps_deal(s11::ActHeavy,s11::ActIdle)==s11::kRpsHeavy,
           "교대 합 (ActIdle): no 투지, deals nothing, and the other side's strikes land on open cells");
        ok(act_pose(5,13,false)==9 && act_pose(5,15,false)==11 && act_pose(5,37,false)==11 && act_pose(5,13,true)==39 && act_pose(5,15,true)==43 && act_pose(5,35,true)==39 &&
           act_pose(5,13,false,false,false)==9 && act_pose(5,15,true,false,false)==37 && kActIdle==s11::ActIdle,
           "action poses: a 교대 합 (no action) rides on, and takes a hit as a hit (bound or not)");
        {   // every id the bound table gives is in the bind list (tools/motion/duelbind.py WANT) or in all 25 sets
            static const int kAll[]={9,11,13,15,27,29,35,37,39,43,49};
            bool in_all=true;
            for(int a=0;a<6;++a)for(int id:{13,15,35,37})for(int h=0;h<2;++h)for(int dg=0;dg<2;++dg) {
                const int to=act_pose(a,id,h!=0,dg!=0);
                bool in=to<0;
                for(int k:kAll)in=in || to==k;
                for(int k:kBindIds)in=in || to==k;
                in_all=in_all && in;
            }
            ok(in_all,"action poses (bound): every replacement is a bound motion or one all 25 sets have");
        }
        // not bound (local617): only ids of all 25 sets
        ok(act_pose(0,13,false,false,false)==-1 && act_pose(0,15,true,false,false)==-1 && act_pose(0,35,false,false,false)==-1,
           "action poses (not bound): 빠른 공격 keeps the original swing");
        ok(act_pose(2,13,false,false,false)==35 && act_pose(2,15,false,false,false)==37 && act_pose(2,13,true,false,false)==35 && act_pose(2,35,false,false,false)==-1 &&
           act_pose(2,37,true,false,false)==-1,
           "action poses (not bound): 수비 plays the original's stopped-side motion on its own side");
        ok(act_pose(3,13,false,false,false)==35 && act_pose(3,15,true,false,false)==37 && act_pose(3,13,false,true,false)==-1 && act_pose(3,37,false,true,false)==15 &&
           act_pose(3,35,false,true,false)==13,
           "action poses (not bound): 반격 dodges, and swings back only after a dodge");
        ok(act_pose(1,13,false,false,false)==kPoseHeavy0 && act_pose(1,15,true,false,false)==kPoseHeavy1 && act_pose(1,35,false,false,false)==-1 &&
           act_pose(4,35,false,false,false)==kPoseFocusAll && act_pose(4,13,false,false,false)==kPoseFocusAll && act_pose(4,35,true,false,false)==-1 &&
           act_pose(4,13,true,false,false)==kPoseHit0 && act_pose(4,15,true,false,false)==kPoseHit1 && act_pose(6,13,false,false,false)==-1,
           "action poses (not bound): 강한 공격 the long slash, 기세 raises the weapon and takes a hit as a hit");
        {   // only ids every weapon set has (duel-map: 25 tables; 12 / 14 / 31 / 33 / 34 / 36 / 48 are in 13 of them: local616, 장비)
            static const int kAll[]={9,11,13,15,27,29,35,37,39,43,49};
            bool all=true;
            for(int a=0;a<5;++a)for(int id:{13,15,35,37})for(int h=0;h<2;++h)for(int dg=0;dg<2;++dg) {
                const int to=act_pose(a,id,h!=0,dg!=0,false);
                bool in=to<0;
                for(int k:kAll)in=in || to==k;
                all=all && in;
                const int wait=pose_meanwhile(a,id,false);
                bool win=false;
                for(int k:kAll)win=win || wait==k;
                all=all && win;
            }
            ok(all,"action poses (not bound): every replacement and every waiting pose is a motion all 25 weapon sets have");
        }
        {   // round stretch (local618, user 「소리는 들리는데 모션은 안보이고 … 동작을 좀 늘리거나」)
            const int quick[2]={12,14},guard[2]={12,33},dodge[2]={34,14},orig[2]={13,37};
            ok(!pose_plan(quick).on && !pose_plan(guard).on && !pose_plan(dodge).on && !pose_plan(orig).on,
               "round stretch: a 합 of short clips is the original's second");
            const int heavy[2]={16,14};
            const RoundPlan h=pose_plan(heavy);
            ok(h.on && h.delay[0]==0 && h.delay[1]==16 && h.hit==44 && h.end==kPoseEndMin,
               "round stretch: the retimed long slash strikes at 44, the single strike starts 16 late to land with it, the 합 keeps the planned pace");
            const int heavy_guard[2]={33,17};
            const RoundPlan hg=pose_plan(heavy_guard);
            ok(hg.on && hg.delay[0]==24 && hg.delay[1]==0 && hg.hit==44,"round stretch: the block is up when the long slash lands");
            const int counter[2]={40,14};
            const RoundPlan c=pose_plan(counter);
            ok(c.on && c.delay[0]==0 && c.delay[1]==0 && c.hit==50 && c.end==kPoseEndMin,
               "round stretch: the retimed 회피반격 dodges the strike at 28 and the hit lands on its counter at 50");
            const int focus[2]={44,12},focus_all[2]={49,13};
            const RoundPlan f=pose_plan(focus),fa=pose_plan(focus_all);
            ok(f.on && f.end==kPoseEndMin && fa.on && fa.delay[0]==0 && fa.delay[1]==0 && fa.hit==30 && fa.end==kPoseEndMin,
               "round stretch: 기세 is not delayed and the raised hand gets its time");
            const int focus_hit[2]={39,16};
            const RoundPlan fh=pose_plan(focus_hit);
            const int quick_hit[2]={12,43},cut_heavy[2]={39,14};
            const RoundPlan qh=pose_plan(quick_hit),ch=pose_plan(cut_heavy);
            ok(fh.on && fh.delay[0]==42 && fh.delay[1]==0 && fh.hit==44 && qh.on && qh.delay[0]==0 && qh.delay[1]==26 && qh.hit==30 && qh.end==kPoseEndMin &&
               ch.on && ch.delay[0]==26 && ch.delay[1]==0,
               "round stretch (local621): 피격 39 / 43 starts when the strike lands (2 frames before the contact), after a single strike too");
            // one play a clip (local621): every clip a 합 can show has its length, the riding stance and a fall have none
            bool lens=true;
            for(int id:{12,13,14,15,16,17,27,29,31,33,34,35,36,37,39,40,41,43,44,45,49})lens=lens && pose_len(id)>kPoseOnceLead && pose_len(id)==pose_time(id).len;
            ok(lens && pose_len(9)==0 && pose_len(11)==0 && pose_len(46)==0 && pose_len(47)==0 && pose_len(0)==0 && pose_len(23)==180 && pose_len(16)==96 && pose_len(17)==96 &&
               pose_len(12)==60 && pose_len(40)==92 && pose_len(41)==82,
               "one play: the clips of a 합 end after their frames (a 60-frame swing in a 90-frame 합 plays once); the stance runs on, a fall stays");
            ok(fh.on && pose_meanwhile(4,13,true)==44 && pose_meanwhile(4,15,true)==45 && pose_meanwhile(4,15,false)==49 && pose_meanwhile(0,13,true)==9 &&
               pose_meanwhile(2,37,true)==11,
               "round stretch: a 기세 hit by the long slash keeps gathering until the hit; other riders keep the riding stance");
            const int both[2]={27,29};
            const RoundPlan b=pose_plan(both);
            ok(b.on && b.end<=kPoseEndCap && b.hit==68 && b.hit<=b.end-30,"round stretch: the unbound long slash 27 / 29 strikes at 68");
            // the state timer: runs to 20, waits there until 10 frames before the hit, runs to 50, waits until 10 before the end
            float timer=0.0f,elapsed=0.0f;
            int hit_at=-1,end_at=-1,frames=0;
            for(;frames<400 && end_at<0;++frames) {
                timer+=1.0f;elapsed+=1.0f;                 // the scene tick
                if(hit_at<0 && timer>=30.0f)hit_at=frames+1;
                if(timer>=60.0f){end_at=frames+1;break;}
                timer=pose_timer(h,elapsed,timer);
            }
            ok(hit_at==h.hit && end_at==h.end && h.end==90,"round stretch: the scene's hit lands at the plan's hit frame and the 합 ends at its end frame");
            RoundPlan off{false,{0,0},30,60};
            ok(pose_timer(off,5.0f,25.0f)==25.0f && pose_timer(h,10.0f,35.0f)==35.0f && pose_timer(h,10.0f,19.0f)==19.0f && pose_timer(h,200.0f,20.0f)==20.0f && pose_timer(h,21.0f,21.0f)==20.0f &&
               pose_timer(h,50.0f,61.0f)==61.0f,
               "round stretch: an unplanned 합, a timer between the marks, past the end or past the plan keeps the original timer");
        }
    }
    {
        int sp[2]={4,-1},dm[2]={30,0},code[2]={1,0};special_codes(sp,dm,code);
        ok(code[0]==3 && code[1]==0,"codes: 급소 that hit = 반격 on its side");
        int sp2[2]={-1,2},dm2[2]={0,0},code2[2]={2,2};special_codes(sp2,dm2,code2);
        ok(code2[0]==0 && code2[1]==2,"codes: 견수 = 막음 on its own side only");
        int sp3[2]={4,-1},dm3[2]={0,0},code3[2]={2,2};special_codes(sp3,dm3,code3);
        ok(code3[0]==2 && code3[1]==2,"codes: 급소 without damage keeps the engine's codes");
        int sp4[2]={5,-1},dm4[2]={40,0},code4[2]={1,0};special_codes(sp4,dm4,code4);
        ok(code4[0]==1 && code4[1]==0,"codes: 무쌍 / 필살기 keep 회심");
        int sp5[2]={1,-1},dm5[2]={0,0},code5[2]={2,2};special_codes(sp5,dm5,code5);
        ok(code5[0]==2 && code5[1]==2,"codes: 기합 keeps 막음 on both sides");
    }
    bool split_ok=true,n_ok=true;
    for(int before=1;before<=100;++before)for(int after=0;after<=before;++after) {
        int seq[4];const int n=musou_split(before,after,seq);
        const int d=before-after;
        if(n<1 || n>3 || seq[0]!=before || seq[n]!=after){split_ok=false;continue;}
        for(int i=1;i<=n;++i)if(seq[i]>=seq[i-1] && d>0)split_ok=false;
        for(int i=1;i<n;++i)if(seq[i]<1 || seq[i]<=after)split_ok=false;
        if(d>=9 && n!=3)n_ok=false;
        if(d<4 && n!=1)n_ok=false;
    }
    ok(split_ok,"무쌍: steps strictly lower, intermediate HP >= 1, ends on the engine HP");
    ok(n_ok,"무쌍: 3 hits from 9 damage, 1 below 4");
    wchar_t cells[32];
    morale_cells(160,100,cells,32);
    ok(std::wcscmp(cells,L"■■■▣▣ ▣▣▣□□ □□□□□")==0,"gauge: 160 with 100 promised");
    morale_cells(300,0,cells,32);
    ok(std::wcscmp(cells,L"■■■■■ ■■■■■ ■■■■■")==0,"gauge: full");
    morale_cells(0,0,cells,32);
    ok(std::wcscmp(cells,L"□□□□□ □□□□□ □□□□□")==0,"gauge: empty");
}
// local300 relay camera: the absolute rotation of a wanted forward / up. The four rotations local299 wrote and the forward / up the
// camera block showed for each in the same tick (duel_manual_qraw / qraw2, 4 decimals): the rotation built from that forward / up is
// the one that was written, and Rot(q) z / Rot(q) y give back the forward / up.
static void check_camera() {
    static const float kSeen[4][10]={
        {-0.0897f,0.7855f,0.1174f,0.6008f,0.9229f,0.2923f,-0.2504f,-0.2821f,0.9563f,0.0765f},
        {0.0897f,-0.7855f,-0.1174f,0.6008f,-0.9651f,0.0765f,-0.2504f,0.0f,0.9563f,0.2923f},
        {-0.0897f,0.739f,-0.2911f,0.6008f,0.9403f,-0.3223f,-0.1085f,0.217f,0.8143f,-0.5382f},
        {0.0897f,-0.739f,0.2911f,0.6008f,-0.8358f,-0.5382f,-0.1085f,-0.4825f,0.8143f,-0.3223f}};
    bool same=true,back=true;
    for(const float *r:kSeen) {
        float q[4],m[9];
        if(!cam_abs(r+4,r+7,q)){same=back=false;continue;}
        const float d=std::fabs(q[0]*r[0]+q[1]*r[1]+q[2]*r[2]+q[3]*r[3]);
        if(!(d>0.9995f))same=false;
        float w[4]={r[0],r[1],r[2],r[3]};cam_unit(w,4);cam_quat_mat(w,m);
        const float df=m[2]*r[4]+m[5]*r[5]+m[8]*r[6],du=m[1]*r[7]+m[4]*r[8]+m[7]*r[9];
        if(!(df>0.9995f && du>0.999f))back=false;
    }
    ok(same,"camera: the rotation built from a seen forward / up is the one written (local299 samples)");
    ok(back,"camera: Rot(q) z / Rot(q) y are the forward / up the block showed");
    {   // a side-camera view: forward down 13 degrees, a level up made square
        float f[3]={0.6f,-0.22f,-0.77f};cam_unit(f,3);
        const float up[3]={0.0f,1.0f,0.0f};
        float q[4],m[9];
        const bool built=cam_abs(f,up,q);
        cam_quat_mat(q,m);
        const float df=m[2]*f[0]+m[5]*f[1]+m[8]*f[2];
        float u[3]={up[0]-f[0]*f[1],up[1]-f[1]*f[1],up[2]-f[2]*f[1]};cam_unit(u,3);
        const float du=m[1]*u[0]+m[4]*u[1]+m[7]*u[2],level=m[3];   // side x up: the screen right stays level (its y is m[3])
        ok(built && df>0.99999f && du>0.99999f && std::fabs(level)<1e-4f,"camera: wanted forward and level up come back exactly");
    }
    float q[4];
    const float zero[3]={0.0f,0.0f,0.0f},up[3]={0.0f,1.0f,0.0f},down[3]={0.0f,-1.0f,0.0f};
    ok(!cam_abs(zero,up,q) && !cam_abs(down,up,q),"camera: no rotation for a zero forward or one along the up");
    bool fb=false;
    ok(hold_distance(1572.0f,fb)==2500.0f && !fb && hold_distance(4320.0f,fb)==2500.0f && !fb,"hold distance: fixed 2500 whatever the original's (local303)");
    ok(hold_distance(0.0f,fb)==2500.0f && fb,"hold distance: no measure -> fallback flag, same distance");
    ok(hold_distance(9000.0f,fb)==2500.0f && fb,"hold distance: a measure out of range -> fallback flag");
    const float c[3]={100.0f,50.0f,-20.0f},f[3]={0.0f,-0.5f,0.8660254f};
    float e[3];follow_eye(c,f,2000.0f,e);
    ok(std::fabs(e[0]-100.0f)<0.01f && std::fabs(e[1]-1050.0f)<0.01f && std::fabs(e[2]+1752.05f)<0.05f,"follow eye: back along the view");
}
// local447 relay combat camera math (MANUAL_DUEL 10-20): distance by headcount, one widening step capped, the spring settles without
// overshoot, the travel axis never flips the side, the punch envelope and the shake fade out.
static void check_combat_cam() {
    ok(!kCcTwoShots && &cc_view(true)==&kCcCam && &cc_view(false)==&kCcCam && kCcDistNMul>1.0f,"combat cam: one shot (the two-shot pair off)");
    ok(cc_side_toward(300.0f,-1.0f)==1.0f && cc_side_toward(-300.0f,1.0f)==-1.0f && cc_side_toward(10.0f,-1.0f)==-1.0f,"combat cam: the side toward the player's seat, kept on the line");
    {   // local452: the offset with kCcSide puts the travel screen-right (left-handed view: right of the view = (F.z, -F.x)) at any heading
        bool right=true,behind=true;
        for(int k=0;k<8;++k) {
            const float a=k*0.785398f,ux=std::sin(a),uz=std::cos(a);float o[3];
            cc_offset(ux,uz,kCcSide,kCcCam.azim_deg*3.14159265f/180.0f,kCcCam.pitch_deg*3.14159265f/180.0f,o);
            const float Fx=-o[0],Fz=-o[2];
            if(!(Fz*ux-Fx*uz<0.0f))right=false;   // local457: the game's screen right is the mirror of (F.z, -F.x) (local456 duel_cam_dir)
            if(!((o[0]*ux+o[2]*uz<0.0f)==(kCcCam.azim_deg<90.0f)))behind=false;
            if(std::fabs(o[0]*o[0]+o[1]*o[1]+o[2]*o[2]-1.0f)>1e-4f)right=false;
        }
        ok(right && behind,"combat cam: kCcSide (+1) runs the riders screen-right in the game's projection; azimuth under 90 is behind the travel");
        ok(cc_reversed(-1.0f,0.0f,1.0f,0.0f) && !cc_reversed(0.6f,0.8f,1.0f,0.0f),"combat cam: a heading past 90 degrees is a reversal (cut)");
        ok(cc_hit(false).shake_amp==kCcCam.shake && kCcCam.shake==0.0f && cc_hit(true,9.0f).shake_amp>9.0f && cc_hit(true,0.0f).shake_amp==0.0f && cc_punch(0.08f,0.0f)==1.0f,"combat cam: shake / punch from the shot in use");
        {   // local452 formation table (the user's preview values): every count pair resolves, counts outside 1..3 clamp
            bool okf=true;
            for(unsigned a=0;a<=4;++a)for(unsigned b=0;b<=4;++b)for(unsigned r=0;r<3;++r)for(int e=0;e<2;++e) {
                const FormSpot f=form_spot(a,b,e!=0,r);
                if(f.ahead!=f.ahead || f.out!=f.out)okf=false;
                if(form_cam(a,b).dist<=0.0f)okf=false;
            }
            // local622: the end scene's spots, the 교대 list shot, the spared loser
            ok(end_spot(0).out>0.0f && end_spot(1).out<0.0f && end_spot(0).ahead<0.0f && end_spot(7).out==end_spot(1).out &&
               std::fabs(end_spot(0).out)>=150.0f && std::fabs(end_spot(0).ahead)<=200.0f,
               "end scene: the winner's waiting riders stand on its two flanks, a little behind, near enough for the winner's shot");
            ok(cc_swap_back(1,1)==0.0f && cc_swap_back(1,3)==0.0f && cc_swap_back(2,1)==-225.0f && cc_swap_back(3,1)==-337.5f && cc_swap_back(3,3)==-400.0f &&
               kCcSwapWide>1.0f && kCcSwapWide<=1.5f,
               "교대 list shot: a little farther, the aim half-way back to the player's farthest waiting rider; nobody waiting = the hold shot");
            ok(spare_loser(0,40,false) && !spare_loser(0,40,true) && !spare_loser(0,1,false) && !spare_loser(3,40,false) && spare_loser(0,2,false),
               "settlement: a loser at 0 HP not finished by a 필살 settles at 1 HP (no death / capture roll); the winner must stay above it");
            {   // local623: one 일격 in kOneHitKeepOf stays (the others go on as a relay duel); the strong blow plays to its end
                unsigned kept=0;
                for(unsigned h=0;h<20000u;++h)kept+=onehit_keep(h*2654435761u+977u)?1u:0u;
                ok(kOneHitKeepOf==10u && kept>1700u && kept<2300u,"relay: one 일격 in ten stays (onehit_keep)");
                ok(!press_plan(0).set && press_plan(1).set && !press_plan(1).list && press_plan(2).set && press_plan(2).list,
                   "local625: a press sets the next 합 at once; only a real choice opens the list");
                ok(plan_view(-1,false)==0 && plan_view(4,false)==1 && plan_view(7,false)==2 && plan_view(9,false)==3 && plan_view(kCmdRetreat,false)==4 && plan_view(4,true)==5,
                   "local625: the header names what plays next");
                ok(end_pull(1000.0f)>299.0f && end_pull(1000.0f)<301.0f && end_pull(50.0f)==0.0f && end_pull(5000.0f)==0.0f,"local625: the end shot's pull-back");
                ok(start_hp(0)==70 && start_hp(28)==70 && start_hp(85)==85 && start_hp(100)==100 && start_hp(-5)==70 && start_hp(300)==100,
                   "relay: every member starts at its duel HP, 70 at least");
                ok(after_hp(100,0)==90 && after_hp(90,1)==80 && after_hp(80,0)==70 && after_hp(70,0)==70 && after_hp(1,0)==70 && after_hp(100,97)==97 && after_hp(100,40)==90,
                   "relay: a lost duel costs 10 of the start HP: 90, 80, 70, then 70");
                ok(pose_len(19)==180 && pose_len(18)==240 && pose_len(22)==240 && pose_len(20)==150 && pose_len(24)==150 && pose_len(28)==150,
                   "relay: the left seat's 필살 swing (19) ends after one play as the right one's (23)");
                ok(pose_time(kPoseHeavyB0).hit+static_cast<int>(kPoseLateHeavy)==pose_time(kPoseHeavy0).hit,"relay: the late strike of a 급소 scene lands on the original's frame");
                const PoseTime hv=pose_time(kPoseHeavyB0);
                const int ids[2]={kPoseHeavyB0,kPoseHit1};
                const RoundPlan pp=pose_plan(ids);
                ok(hv.len==96 && hv.hit==44 && pose_len(kPoseHeavyB0)-kPoseOnceLead>=hv.end+25 && pp.on && pp.end>=90 && pp.delay[0]==0 &&
                   pp.delay[1]==hv.contact-pose_time(kPoseHit1).contact,
                   "relay: the strong blow's clip is 96 frames in every series and is not cut before its follow-through");
            }
            const FormSpot e12=form_spot(1,2,true,0),p31=form_spot(3,1,false,0),e33=form_spot(3,3,true,1);
            ok(okf && e12.ahead==-600.0f && e12.out==150.0f && p31.ahead==-675.0f && p31.out==-325.0f && e33.ahead==-375.0f && e33.out==300.0f
               && form_spot(9,9,true,1).ahead==e33.ahead && form_cam(1,2).azim_deg==135.0f && form_cam(3,3).azim_deg==140.0f
               && std::fabs(form_cam(2,2).dist-640.0f)<0.01f && kCcSide==1.0f && !kCcWidenOn && form_cam(2,2).ahead==0.0f && form_cam(2,2).punch==0.0f && form_cam(2,2).pitch_deg==23.0f && form_cam(2,2).aim==120.0f && form_cam(1,2).shake==0.0f && kCcRoundCircle,
               "relay riders: the user's formation table and camera (1:2 azimuth 135), clamped counts");
            ok(std::fabs(cc_fov_scale(46.0f)-1.0f)<1e-4f && cc_fov_scale(60.0f)<1.0f && cc_fov_scale(30.0f)>1.0f && cc_fov_scale(0.0f)==1.0f,
               "combat cam: distance scaled by the game's vertical FOV against the preview's 46 degrees");
        }
    }
    {   // local466: the local465 log's 합 re-seats (0xA places + heading, then 0xB places only) keep the player at -140 (right of travel)
        const float H0=0.3f,turns[6]={-153.0f,157.0f,107.0f,58.0f,-54.0f,-103.0f};
        const float old_lat[3]={125.0f,128.0f,43.0f};
        bool keep=true,old_ok=true,no_mirror=true;
        for(int i=0;i<6;++i) {
            const float t=turns[i]*3.14159265f/180.0f,cur=rs_wrap(H0+t);
            const auto orig=[&](float lat){   // the original layout: lateral lat (hs_l sense) about (0, 0), heading H0
                return ReSeat{lat*std::cos(H0),-lat*std::sin(H0),lat*std::cos(H0),-lat*std::sin(H0),H0};};
            // 0xA: heading reset -> places and heading turn by cur - H0
            ReSeat a=orig(-140.0f);reseat_turn(a,0.0f,0.0f,500.0f,-300.0f,rs_wrap(cur-H0),rs_wrap(cur-H0));
            if(std::fabs(seat_lateral(a.x,a.z,500.0f,-300.0f,a.h)+140.0f)>0.5f)keep=false;
            // 0xB: places only (heading kept at ours) -> places turn by cur - orig_h, heading 0
            ReSeat b=orig(-140.0f);b.h=a.h;reseat_turn(b,0.0f,0.0f,500.0f,-300.0f,rs_wrap(b.h-H0),0.0f);
            const float lb=seat_lateral(b.x,b.z,500.0f,-300.0f,b.h);
            if(std::fabs(lb+140.0f)>0.5f)keep=false;
            if(lb>kCcSideMin)no_mirror=false;
            // local465's rule at 0xB (no turn of the places): lateral -140 cos(turn)
            ReSeat c=orig(-140.0f);c.h=a.h;reseat_turn(c,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f);
            const float lc=seat_lateral(c.x,c.z,0.0f,0.0f,c.h);
            if(i<3 && std::fabs(lc-old_lat[i])>4.0f)old_ok=false;
        }
        ReSeat m{100.0f,0.0f,100.0f,0.0f,0.0f};   // facing +z, place on +x: lateral +100 -> mirrored -100
        seat_mirror(m,0.0f,0.0f,0.0f);
        ok(keep && no_mirror && old_ok && std::fabs(seat_lateral(m.x,m.z,0.0f,0.0f,0.0f)+100.0f)<0.01f,
           "relay rounds: re-seats turn the original layout, the player stays at -140 (local465 log turns; the old rule gave 125 / 128 / 43)");
    }
    {   // local467: a whole relay duel replayed like the local466 recording (03:20): a 4.4 s hold on the circle, then 16 합 of 66 ticks,
        // each re-seated by the original twice (0xA places + heading on the original spot, 0xB places only), the riders moving 20 a tick
        // along their headings (37D930, 1200 / s) between. Every tick (60 / s): a duelist moves at most 45 (250 in 0.1 s), turns at most 2 degrees (10 in 0.1 s), the player
        // stays side by side at lateral -140 (camera side); the circle brings the pair back over the original spot (re-seats known by
        // the spot) and none of them puts the pair back there.
        const float pi=3.14159265f,R=1400.0f,v=20.0f,H0=0.0f,sz=-19.0f;
        const ReSeat spot[2]={{-140.0f,sz,-140.0f,sz,H0},{140.0f,sz,140.0f,sz,H0}};   // player side 0 (hs_l -140), enemy side 1
        ReSeat w[2]={spot[0],spot[1]};
        FlowState f;
        float px=0,pz=0,ph=0;bool have=false;unsigned bad_step=0,bad_turn=0,bad_lat=0,back_home=0,samples=0;float max_step=0,max_turn=0;
        float ph_hold=H0,cx=0.0f,cz=sz;
        const auto sample=[&](bool round_on) {
            const float mx=(w[0].x+w[1].x)*0.5f,mz=(w[0].z+w[1].z)*0.5f;
            const float lat=seat_lateral(w[0].x,w[0].z,mx,mz,w[0].h);
            if(have) {
                const float d=std::sqrt((w[0].x-px)*(w[0].x-px)+(w[0].z-pz)*(w[0].z-pz)),t=std::fabs(rs_wrap(w[0].h-ph))*180.0f/pi;
                if(d>max_step)max_step=d;
                if(t>max_turn)max_turn=t;
                if(d>45.0f)++bad_step;
                if(t>2.0f)++bad_turn;
            }
            if(round_on && std::fabs(lat+140.0f)>10.0f)++bad_lat;
            if(round_on && std::fabs(w[0].x-spot[0].x)<1.0f && std::fabs(w[0].z-spot[0].z)<1.0f)++back_home;
            px=w[0].x;pz=w[0].z;ph=w[0].h;have=true;++samples;
        };
        unsigned tick=0;
        for(;tick<264;++tick) {   // the hold: hold_ride (the pair as one on the circle, centre on the camera side)
            ph_hold=rs_wrap(ph_hold-v/R);cx+=std::sin(ph_hold)*v;cz+=std::cos(ph_hold)*v;
            for(int k=0;k<2;++k){const float lat=k?140.0f:-140.0f;w[k].x=cx+lat*std::cos(ph_hold);w[k].z=cz-lat*std::sin(ph_hold);w[k].tx=w[k].x;w[k].tz=w[k].z;w[k].h=ph_hold;}
            flow_step(f,w,0u,false,1.0f,R,true);
            sample(false);
        }
        for(int r=0;r<16;++r)for(int k=0;k<66;++k,++tick) {
            if(k==0){w[0]=spot[0];w[1]=spot[1];}                                            // 0xA: places and heading
            else if(k==1)for(int q=0;q<2;++q){w[q].x=spot[q].x;w[q].z=spot[q].z;w[q].tx=spot[q].tx;w[q].tz=spot[q].tz;}   // 0xB: places only
            else for(int q=0;q<2;++q){w[q].x+=std::sin(w[q].h)*v;w[q].z+=std::cos(w[q].h)*v;}   // 37D930 action 0x0C
            flow_step(f,w,0u,true,1.0f,R,true);
            sample(true);
        }
        ok(samples>1000 && !bad_step && !bad_turn && !bad_lat && !back_home && f.spot_moves>0 && f.mirrors==0 && max_step<=40.0f,
           "relay rounds: a replayed duel rides on at every 합 (no jump, no turn snap, player side by side at -140, never back on the spot)");
        if(bad_step || bad_turn || bad_lat || back_home || !f.spot_moves)
            std::printf("{\"flow_replay\":{\"bad_step\":%u,\"bad_turn\":%u,\"bad_lat\":%u,\"back_home\":%u,\"spot_moves\":%u,\"moves\":%u,\"max_step\":%.1f,\"max_turn\":%.1f}}\n",
                        bad_step,bad_turn,bad_lat,back_home,f.spot_moves,f.moves,max_step,max_turn);
    }
    ok(std::fabs(cc_widen(1800.0f)-2250.0f)<0.01f && cc_widen(3800.0f)==4000.0f,"combat cam: widen 1.25x, at most 4000");
    float cc_v=0.0f,cc_x=0.0f,cc_peak=0.0f;bool cc_mono=true;
    for(int i=0;i<120;++i){const float prev=cc_x;cc_x=cc_damp(cc_x,100.0f,cc_v,0.3f,1.0f/60.0f);if(cc_x<prev-1e-4f)cc_mono=false;if(cc_x>cc_peak)cc_peak=cc_x;}
    ok(cc_mono && cc_peak<=100.001f && std::fabs(cc_x-100.0f)<0.5f,"combat cam: critically damped, no overshoot, settled in 2 s");
    float cc_v2=0.0f,cc_y=0.0f;
    for(int i=0;i<18;++i)cc_y=cc_damp(cc_y,100.0f,cc_v2,0.3f,1.0f/60.0f);   // 0.3 s
    ok(cc_y>40.0f && cc_y<90.0f,"combat cam: about 0.3 s lag");
    float fx=-1.0f,fz=0.0f;cc_axis(fx,fz,1.0f,0.0f);
    ok(fx==1.0f && fz==0.0f,"combat cam: a reversed heading keeps the axis (no side swing)");
    fx=0.0f;fz=1.0f;cc_axis(fx,fz,1.0f,0.0f);
    ok(fx==0.0f && fz==1.0f,"combat cam: a turned heading is kept as it is");
    ok(cc_punch(-1.0f,0.15f)==1.0f && cc_punch(0.0f,0.15f)==1.0f && std::fabs(cc_punch(0.08f,0.15f)-0.85f)<0.001f && cc_punch(0.3f,0.15f)==1.0f,"combat cam: punch -15 % at 0.08 s, back by 0.28 s");
    float sh[3];cc_shake(0.25f,0.2f,10.0f,sh);
    const bool gone=sh[0]==0.0f && sh[1]==0.0f && sh[2]==0.0f;
    cc_shake(0.01f,0.2f,10.0f,sh);
    ok(gone && std::fabs(sh[0])<=10.0f && std::fabs(sh[1])<=7.0f && (sh[0]!=0.0f || sh[2]!=0.0f),"combat cam: shake within its amplitude, gone after its time");
    const CcHit small=cc_hit(false,9.0f),big=cc_hit(true,9.0f);
    ok(!small.punch && big.punch && small.stop_ms>=40.0f && big.stop_ms<=90.0f && big.shake_amp>small.shake_amp,"combat cam: big hits stop longer, shake harder, punch");
}
// local301: the 교대 member pick (A: waiting members who fought), the entry 무력 gap cut (first pair, a third of the gap), the duel
// traits' power (단기 + 확삭 by age) and the engine's side of them.
static void check_local301() {
    namespace s11=duel_s11;
    SwapView v;v.count=3;v.active=0;v.hp[0]=50;v.hp[1]=30;v.hp[2]=60;v.state[0]=0;v.state[1]=1;v.state[2]=1;
    ok(swap_pick(v,1)==1 && swap_pick(v,-1)==2 && swap_pick(v,0)==2,"pick: the wanted member, else the most HP");
    v.state[2]=2;
    ok(swap_pick(v,2)==1,"pick: a member not entered yet is never picked (A)");
    int out[3]={-1,-1,-1};
    ok(swap_candidates(v,out)==1 && out[0]==1,"pick: candidates = waiting members who fought");
    SwapView after=v;after.state[0]=1;after.state[1]=0;after.active=1;
    ok(swap_candidates(after,out)==1 && out[0]==0,"pick: after a 교대 the one who left waits");
    v.hp[1]=0;
    ok(swap_candidates(v,out)==0,"pick: no HP, no candidate");
    bool same=true;   // the engine's swap_target / manual_swap_target agree with the window's swap_pick on every small case
    for(int st=0;st<27;++st)for(int hp=0;hp<8;++hp)for(int want=-1;want<3;++want) {
        s11::Duel d{};
        SwapView w;w.count=3;w.active=0;
        for(int i=0;i<3;++i) {
            const int s3=i==0?0:(st/(i==1?1:3))%3;
            d.side[0].f[i].state=w.state[i]=i==0?0:s3;
            d.side[0].f[i].hp=w.hp[i]=(hp>>i)&1?40+i:0;
        }
        d.side[0].count=3;d.side[0].active=0;
        if(s11::swap_target(d,0,want)!=swap_pick(w,want) || s11::manual_swap_target(d,0)!=swap_pick(w,-1))same=false;
    }
    ok(same,"pick: engine swap_target = window swap_pick (all small cases)");
    int picked=0,engine=0,trials=0;bool cleared=true;
    for(unsigned seed=1;seed<=60;++seed)for(int want=-1;want<=1;want+=2) {
        s11::Duel d{};
        for(int s=0;s<2;++s){d.side[s].count=1;d.side[s].f[0].id=s+1;d.side[s].f[0].str=75;d.side[s].f[0].hp=90;}
        d.side[0].count=3;d.side[0].f[0].state=0;   // start() keeps the states when exactly one slot fights
        for(int i=1;i<3;++i){d.side[0].f[i].id=10+i;d.side[0].f[i].str=70;d.side[0].f[i].state=1;}
        d.side[0].f[1].hp=30;d.side[0].f[2].hp=60;
        s11::start(d,seed);
        d.side[0].morale=d.side[1].morale=0;
        d.swap_pick[0]=want;
        const int cmd[2]={s11::CmdSwap,s11::CmdAi};
        const s11::RoundResult r=s11::step(d,cmd);
        if(d.swap_pick[0]!=-1)cleared=false;
        if(r.side[0].join_in>=0 || r.side[0].swap_in<0)continue;
        ++trials;
        if(want==1 && d.side[0].active==1)++picked;
        if(want<0 && d.side[0].active==2)++engine;
    }
    ok(trials>20 && picked+engine==trials && cleared,"pick: step brings in the asked member, the engine's pick without one");
    ok(entry_cut(97,81)==6 && entry_cut(100,99)==1 && entry_cut(81,97)==0 && entry_cut(50,50)==0,"entry: a third of the 무력 gap, rounded up");
    ok(entry_hp(100,6)==94 && entry_hp(5,10)==1 && entry_hp(1,3)==1 && entry_hp(80,0)==80,"entry: HP cut, never below 1");
    ok(age_step(59)==0 && age_step(60)==3 && age_step(64)==3 && age_step(65)==4 && age_step(70)==6 && age_step(79)==6 && age_step(80)==8 &&
       age_step(90)==10,"traits: 확삭 age steps (rules_combat 9.5)");
    ok(trait_power(10,false,90)==10 && trait_power(10,true,72)==16 && trait_power(0,true,59)==0 && trait_power(95,true,95)==100 &&
       trait_power(-5,false,0)==0,"traits: 단기 + 확삭 power, 0..100");
    s11::Duel d{};
    d.side[0].f[0].power=20;
    ok(s11::boosted(d,0,10)==12 && s11::boosted(d,0,0)==0 && s11::boosted(d,1,10)==10,"traits: a regular hit grows by the power");
}
int main() {
    int b[kInts];
    make_orig(b,0,1,100,72,100,0,2);check_plan(b,4,"row 0 wins by KO");
    make_orig(b,1,0,64,0,90,81,1);check_plan(b,4,"row 1 wins by KO");
    make_orig(b,0,1,80,55,95,30,0);check_plan(b,4,"row 0 wins on HP (no KO)");
    make_orig(b,2,2,70,40,70,40,0);check_plan(b,4,"draw");
    make_orig(b,0,1,100,100,3,0,0);check_plan(b,4,"lopsided: winner untouched, tiny loser");
    make_orig(b,0,1,100,72,100,0,2);check_plan(b,1,"single block");
    make_orig(b,0,1,100,72,100,0,2);check_plan(b,6,"six blocks (30 rounds)");
    {   // no KO the original did not have: a judged loser keeps HP above 0 in every block
        make_orig(b,1,0,90,5,60,20,0);
        const Plan p=build(b,4);
        bool alive=true;
        for(int k=0;k<4;++k)for(int r=0;r<=kRounds;++r)if(p.block[k][row_base(0)+4+r]<=0)alive=false;
        ok(p.why==0 && alive,"judged loss: the loser never reaches 0");
    }
    make_orig(b,0,1,100,72,100,0,2);b[2]=1;ok(build(b,4).why==2,"일격 refused");
    make_orig(b,0,0,100,72,100,0,2);ok(build(b,4).why==1,"two winners refused");
    make_orig(b,0,1,100,120,100,0,2);ok(build(b,4).why==3,"final above start refused");
    make_orig(b,0,1,100,72,100,0,2);ok(build(b,0).why==4 && build(b,7).why==4,"segment count range");
    check_plan_list();
    check_camera();
    check_combat_cam();
    check_local301();
    std::printf("{\"status\":\"%s\",\"checks\":%d,\"failures\":%d}\n",failures?"duel_manual_fixture_failed":"duel_manual_fixture_passed",checks,failures);
    return failures?1:0;
}
