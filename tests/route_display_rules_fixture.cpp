// report1222-9 / report1222-12: what the idle map shows (src/route_display_rules.h).
#include "../src/route_display_rules.h"
#include <cstdio>
static int checks,failures;
static void ok(bool v,const char *what) {++checks;if(!v) {++failures;std::printf("FAIL %s\n",what);}}
int main() {
    using namespace route_display_rules;
    ok(!shown(true,false,7,0) && !shown(true,false,7,8),"an army in the field without the mouse on it: nothing");
    ok(shown(true,false,7,7) && bright(7,7),"under the mouse: its route, bright");
    ok(shown(true,true,7,0) && !bright(7,0),"ordered, still on its own base: its route without the mouse, grey");
    ok(shown(true,true,7,8) && !bright(7,8),"also while the mouse is on another army");
    ok(!shown(false,true,7,7) && !shown(false,false,7,7),"no route (standing, or next to its target): nothing");
    ok(!shown(true,true,0,0) && !bright(0,0),"id 0 is no army");
    if(!failures)std::printf("{\"status\":\"route_display_rules_fixture_passed\",\"checks\":%d}\n",checks);
    return failures?1:0;
}
