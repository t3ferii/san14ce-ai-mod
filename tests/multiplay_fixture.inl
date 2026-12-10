// 2P hotseat pure policy fixture (docs/MULTIPLAYER_DESIGN.md stage 1): guest/active state machine and the 2P button cycle.
// Self-contained (no adapter state) so the unit-test shell can include it as-is.
#include <stdio.h>
#include <stdlib.h>
#include "../src/multiplay_policy.h"
static void multiplay_policy_tests() {
    using namespace multiplay_policy;
    auto check=[](bool ok,const char *label) {if(!ok) {fprintf(stderr,"FAIL: %s\n",label);exit(1);}};
    State s;
    check(s.guest==0 && s.active==0,"multiplay: fresh state has no guest and the host in front");
    state_created(s,5);check(s.active==0,"multiplay: without a guest every state keeps the host");
    set_guest(s,7);check(s.guest==7 && s.active==0,"multiplay: picking a guest does not switch the view");
    state_created(s,1);check(s.active==0,"multiplay: the host's own state keeps the host");
    state_created(s,7);check(s.active==7,"multiplay: the guest's state puts the guest in front");
    state_created(s,12);check(s.active==0,"multiplay: the next (computer) state returns to the host");
    state_created(s,7);strategy_ended(s);check(s.active==0,"multiplay: strategy end returns to the host");
    state_created(s,7);set_guest(s,0);check(s.guest==0 && s.active==0,"multiplay: clearing the guest mid-turn returns to the host");
    set_guest(s,0x34);check(s.guest==0,"multiplay: a faction outside the table is rejected");
    set_guest(s,9);state_created(s,9);set_guest(s,9);check(s.active==9,"multiplay: re-picking the same guest keeps its turn");
    check(is_player(s,1,1) && is_player(s,1,9) && !is_player(s,1,2) && !is_player(s,1,0),"multiplay: host and guest are players, nobody else");
    State none;check(is_player(none,1,1) && !is_player(none,1,9),"multiplay: without a guest only the host is a player");
    const unsigned alive[]={2,5,9};
    check(next_guest(0,alive,3)==2,"multiplay: cycle starts at the first candidate");
    check(next_guest(2,alive,3)==5 && next_guest(5,alive,3)==9,"multiplay: cycle walks upward");
    check(next_guest(9,alive,3)==0,"multiplay: cycle wraps to none after the last");
    check(next_guest(3,alive,3)==5,"multiplay: a vanished current faction continues above it");
    check(next_guest(0,alive,0)==0,"multiplay: no candidates stays none");
    check(guest_candidate(2,1,true) && !guest_candidate(1,1,true) && !guest_candidate(46,1,true) && !guest_candidate(2,1,false) && !guest_candidate(0,1,true),
          "multiplay: candidates are living non-host non-tribe factions");
}
