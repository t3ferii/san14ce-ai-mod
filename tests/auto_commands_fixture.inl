// [game_flow] auto-commands pure policy fixture (PW24a): reward decision table, threshold clamp and the
// once-per-game-day gate. Self-contained (no adapter state) so the unit-test shell can include it as-is.
#include <stdio.h>
#include <stdlib.h>
#include "../src/auto_commands_policy.h"
static void auto_commands_policy_tests() {
    using namespace auto_commands_policy;
    auto check=[](bool ok,const char *label) {if(!ok) {fprintf(stderr,"FAIL: %s\n",label);exit(1);}};
    // reward_decision: 3 nothing, 2 no ticket, 1 gold-short base, 0 issue.
    check(reward_decision(0,9999,9)==3,"auto_commands: no eligible officer does nothing");
    check(reward_decision(-2,9999,9)==3,"auto_commands: negative count does nothing");
    check(reward_decision(1,100,0)==2,"auto_commands: no command ticket stops the pass");
    check(reward_decision(3,9999,0)==2,"auto_commands: ticket check comes before the gold check");
    check(reward_decision(1,99,1)==1,"auto_commands: 99 gold cannot pay for one officer");
    check(reward_decision(1,100,1)==0,"auto_commands: 100 gold pays for one officer");
    check(reward_decision(3,299,5)==1,"auto_commands: 299 gold is short for three officers");
    check(reward_decision(3,300,5)==0,"auto_commands: 300 gold pays for three officers");
    // clamp_threshold.
    check(clamp_threshold(-5)==0 && clamp_threshold(0)==0,"auto_commands: threshold clamps to 0");
    check(clamp_threshold(55)==55,"auto_commands: threshold keeps 55");
    check(clamp_threshold(100)==100 && clamp_threshold(120)==100,"auto_commands: threshold clamps to 100");
    // date_changed: the same game day runs once; a new day runs again.
    int last=-1;
    check(!date_changed(-1,last) && last==-1,"auto_commands: a missing date never runs");
    check(date_changed(40,last) && last==40,"auto_commands: the first frame of a day runs");
    check(!date_changed(40,last) && last==40,"auto_commands: the same date twice runs once");
    check(date_changed(41,last) && last==41,"auto_commands: the next day runs again");
    // turn_changed: 탐색위임 searches once per 10-day turn (day 1/11/21 start a turn), not on every day of 진행.
    int turn=-1;
    check(turn_of(-1)==-1 && turn_of(0)==0 && turn_of(9)==0 && turn_of(10)==1 && turn_of(79110)==7911,"auto_search: day to turn");
    check(turn_changed(turn_of(79110),turn) && turn==7911,"auto_search: first day of a turn searches");
    check(!turn_changed(turn_of(79111),turn) && !turn_changed(turn_of(79119),turn),"auto_search: later days of the turn skip");
    check(turn_changed(turn_of(79120),turn) && turn==7912,"auto_search: the next turn searches again");
    check(turn_changed(-1,turn) && turn==7912,"auto_search: a missing date keeps searching");
    // 자동탐색 설정: 세이브 <-> 드롭다운 양방향 매핑과 이번 실행의 지급 상한.
    check(clamp_scope(-1)==0 && clamp_scope(0)==0,"auto_search: scope clamps to 0");
    check(clamp_scope(3)==3 && clamp_scope(9)==3,"auto_search: scope clamps to 3");
    check(basis_from_save(0)==2 && basis_from_save(1)==0 && basis_from_save(2)==1,
          "auto_search: officer basis is shown in the rotated dropdown order");
    check(basis_to_save(0)==1 && basis_to_save(1)==2 && basis_to_save(2)==0,"auto_search: officer basis saves back");
    check(basis_to_save(basis_from_save(0))==0 && basis_to_save(basis_from_save(1))==1 &&
          basis_to_save(basis_from_save(2))==2,"auto_search: officer basis round-trips");
    check(region_from_save(0)==0 && region_from_save(1)==0 && region_from_save(2)==1,"auto_search: region shows two save values as one");
    check(region_to_save(0)==1 && region_to_save(1)==2,"auto_search: region saves back");
    check(region_to_save(region_from_save(2))==2 && region_to_save(region_from_save(1))==1,"auto_search: region round-trips 1 and 2");
    check(region_to_save(region_from_save(0))==1,"auto_search: region save 0 collapses to 1 like the native save-back");
    const SearchWidgets shown=widgets_from_save(SearchSettings{9,1,2});
    check(shown.scope==3 && shown.basis==0 && shown.region==1,"auto_search: widget values come from the save block");
    const SearchSettings kept=save_from_widgets(SearchWidgets{2,2,7},SearchSettings{1,1,2});
    check(kept.scope==2 && kept.basis==0 && kept.region==2,"auto_search: an unknown region widget keeps the saved value");
    check(save_from_widgets(SearchWidgets{0,0,0},SearchSettings{0,0,0}).region==1,"auto_search: region widget 0 saves 1");
    check(save_from_widgets(SearchWidgets{0,1,1},SearchSettings{0,0,0}).region==2,"auto_search: region widget 1 saves 2");
    check(search_take(0,5)==0 && search_take(5,0)==0,"auto_search: no candidates or no tokens takes nobody");
    check(search_take(-3,5)==0 && search_take(5,-1)==0,"auto_search: negative counts take nobody");
    check(search_take(3,9)==3 && search_take(9,3)==3 && search_take(4,4)==4,"auto_search: takes min(count,tokens)");
    // 위임 설정 (2026-12-08): 의리 단계, 포상 기준(공통·의리별·태수), 탐색 제외(무장·소속 거점), 사이드카 v1/v2/v3.
    check(loyalty_stars(-20)==1 && loyalty_stars(-11)==1 && loyalty_stars(-10)==2 && loyalty_stars(-1)==2,"delegate: 의리 -20..-1 -> 1..2");
    check(loyalty_stars(0)==3 && loyalty_stars(9)==3 && loyalty_stars(10)==4 && loyalty_stars(19)==4 && loyalty_stars(20)==5,"delegate: 의리 0..20 -> 3..5");
    check(loyalty_stars(-99)==1 && loyalty_stars(99)==5,"delegate: 의리 out of range clamps");
    RewardRule rule;rule.common=70;rule.stars[0]=90;rule.stars[4]=50;rule.governor=85;
    check(reward_limit(1,false,rule)==90 && reward_limit(3,false,rule)==70 && reward_limit(5,false,rule)==50,"delegate: 의리별 기준, 입력 없음은 공통");
    check(reward_limit(5,true,rule)==85 && reward_limit(1,true,rule)==85,"delegate: 고른 성의 태수는 의리와 무관하게 태수 기준");
    check(reward_eligible(70,3,false,rule) && !reward_eligible(71,3,false,rule),"delegate: 공통 기준 이하만");
    check(reward_eligible(85,2,true,rule) && !reward_eligible(86,2,true,rule),"delegate: 태수 기준 이하만");
    RewardRule all;all.common=100;all.governor=100;
    check(!reward_eligible(100,1,false,all) && !reward_eligible(100,1,true,all) && reward_eligible(99,1,false,all),"delegate: 충성 100은 포상 안 함");
    // user 2026-12-25: 태수 기본 기준 99, 금은 태수 먼저.
    const RewardRule fresh;
    check(fresh.common==97 && fresh.governor==99,"delegate: 기본 기준 공통 97, 태수 99");
    check(reward_eligible(98,5,true,fresh) && reward_eligible(99,5,true,fresh) && !reward_eligible(98,1,false,fresh),"delegate: 기본값이면 98·99는 태수만 포상");
    const std::vector<RewardCandidate> mixed{{1,40},{2,99,true},{3,60},{4,98,true}};
    check(reward_pick(mixed,200,1)==std::vector<unsigned short>{4,2},"reward: 금이 모자라면 충성이 높아도 태수가 먼저");
    check(reward_pick(mixed,100,1)==std::vector<unsigned short>{4},"reward: 태수끼리는 충성이 낮은 쪽이 먼저");
    check(reward_pick(mixed,399,1)==std::vector<unsigned short>{4,2,1},"reward: 남은 금은 충성이 낮은 장수부터");
    check(reward_pick(mixed,1000,1).size()==4 && reward_pick(mixed,99,1).empty() && reward_pick(mixed,1000,0).empty(),"reward: 금이 넉넉하면 모두, 금이나 명령서가 없으면 없음");
    check(clamp_rule_value(kInputCommon)==kCommon && clamp_rule_value(kCommon)==kCommon && clamp_rule_value(120)==100 && clamp_rule_value(40)==40,
          "delegate: 숫자 입력기 「공통」(101)은 입력 없음");
    const std::vector<unsigned short> officers{5,9};const std::vector<unsigned char> bases{17};
    check(search_excluded(9,3,officers,bases) && search_excluded(7,17,officers,bases) && !search_excluded(7,3,officers,bases),"delegate: 제외 무장·소속 거점");
    check(!search_excluded(7,0,officers,bases) && !search_excluded(7,300,officers,bases),"delegate: 거점 없음·범위 밖은 제외 아님");
    std::vector<unsigned short> list{3};
    check(toggle_member(list,static_cast<unsigned short>(4)) && list.size()==2,"delegate: toggle adds");
    check(!toggle_member(list,static_cast<unsigned short>(3)) && list.size()==1 && list[0]==4,"delegate: toggle removes");
    unsigned char binding[32];for(int i=0;i<32;++i)binding[i]=static_cast<unsigned char>(i*7+1);
    SideState s;s.search=true;s.reward=true;s.rule=rule;s.bases={3,17};s.governors={52};s.officers={1,600,5999};
    const std::vector<unsigned char> bytes=side_encode(s,binding);
    check(bytes.size()==kSideHead+2+1+6,"delegate: v3 size");
    SideState back;
    check(side_decode(bytes.data(),bytes.size(),binding,back),"delegate: v3 decodes");
    check(back.search && back.reward && back.rule.common==70 && back.rule.stars[0]==90 && back.rule.stars[1]==kCommon && back.rule.stars[4]==50 &&
          back.rule.governor==85 && back.bases==s.bases && back.governors==s.governors && back.officers==s.officers,"delegate: v3 round-trips");
    std::vector<unsigned char> v1(kSideV1,0);v1[0]='A';v1[1]='C';v1[2]='M';v1[3]='D';v1[4]=1;for(int i=0;i<32;++i)v1[8+i]=binding[i];v1[40]=1;v1[42]=55;
    SideState old;
    check(side_decode(v1.data(),v1.size(),binding,old) && old.search && !old.reward && old.rule.common==55 && old.rule.stars[2]==kCommon &&
          old.bases.empty() && old.governors.empty() && old.officers.empty(),"delegate: v1 reads as 공통 기준, 제외 없음");
    std::vector<unsigned char> v2(kSideV2Head+1+2,0);v2[0]='A';v2[1]='C';v2[2]='M';v2[3]='D';v2[4]=2;for(int i=0;i<32;++i)v2[8+i]=binding[i];
    v2[41]=1;v2[42]=80;v2[45]=1;v2[46]=1;v2[kSideV2Head]=17;v2[kSideV2Head+1]=0x2C;v2[kSideV2Head+2]=1;
    check(side_decode(v2.data(),v2.size(),binding,old) && old.reward && old.rule.common==80 && old.bases==std::vector<unsigned char>{17} &&
          old.officers==std::vector<unsigned short>{300},"delegate: v2 도시 → 제외 거점, 무장 유지");
    std::vector<unsigned char> bad=bytes;bad[9]^=1;
    check(!side_decode(bad.data(),bad.size(),binding,old),"delegate: other save binding rejected");
    check(!side_decode(bytes.data(),bytes.size()-1,binding,old),"delegate: short v3 rejected");
    // audit1226: 99 for governors reaches a save whose limits nobody touched, once; a 97 chosen since then stays
    SideState plain;plain.rule.governor=97;std::vector<unsigned char> was=side_encode(plain,binding);
    check(was[4]==3 && was[51]==1 && side_decode(was.data(),was.size(),binding,old) && old.rule.governor==97,"delegate: a 97 saved by this version stays");
    was[51]=0;check(side_decode(was.data(),was.size(),binding,old) && old.rule.governor==99 && old.rule.common==97 && old.rule.stars[0]==kCommon,"delegate: an older save with every old default: governors 99");
    was[45]=90;check(side_decode(was.data(),was.size(),binding,old) && old.rule.governor==97 && old.rule.stars[2]==90,"delegate: an older save with a limit of its own stays as it is");
    was[45]=kCommon;was[42]=95;check(side_decode(was.data(),was.size(),binding,old) && old.rule.governor==97 && old.rule.common==95,"delegate: another common limit: stays");
    was[42]=97;was[48]=88;check(side_decode(was.data(),was.size(),binding,old) && old.rule.governor==88,"delegate: a governor limit of its own stays");
    v1[42]=97;check(side_decode(v1.data(),v1.size(),binding,old) && old.rule.governor==99 && old.rule.common==97,"delegate: v1 with the default");
    v2[42]=97;check(side_decode(v2.data(),v2.size(),binding,old) && old.rule.governor==99,"delegate: v2 with the default");
}
