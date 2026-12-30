// indep1222-3: 군사 제안 without the combat module. Pure decisions of src/ambush_shared.h (native_ambush.inl install / march_usable).
#include "../src/ambush_shared.h"
#include <cstdio>
static int checks,failures;
static void ok(bool v,const char *what) {++checks;if(!v) {++failures;std::printf("FAIL %s\n",what);}}
static AmbushTable own={sizeof(AmbushTable),kAmbushVersion,0,{},{}},combat={sizeof(AmbushTable),kAmbushVersion,0,{},{}},old_combat={sizeof(AmbushTable),kAmbushVersion-1,0,{},{}};
int main() {
    using namespace ambush_standin;
    bool (*const in)()=[] {return true;};bool (*const out)()=[] {return false;};
    ok(pick(&combat,&own)==&combat,"the combat module's table when it hands one over");
    ok(pick(nullptr,&own)==&own && pick(&old_combat,&own)==&own,"no combat table, or one of another version: the module's own table");
    ok(effects_in(&combat,&combat,nullptr),"combat hooks in: the march is offered");
    ok(effects_in(&own,nullptr,in),"combat off or refused, stand-in in: offered");
    ok(!effects_in(&own,nullptr,out) && !effects_in(&own,nullptr,nullptr),"neither in: not offered");
    ok(!effects_in(&combat,nullptr,out),"loaded, its late publish refused (its table still written): not offered without the stand-in");
    ok(effects_in(&combat,nullptr,in),"the same with the stand-in reading that table: offered");
    ok(!effects_in(&own,&combat,out),"the combat module reads another table than the one written: not offered");
    ok(!effects_in(nullptr,nullptr,in) && !effects_in(nullptr,&combat,nullptr),"nothing installed: not offered");
    // audit1226-30: a save read with the switch off, switched on later
    AmbushLate late;unsigned reads=0;unsigned char got=0;const unsigned char file[3]={2,1,7};const auto read=[&](const unsigned char *b) {++reads;got=b[2];};
    ok(!late.take(true,read) && !reads,"nothing was held: nothing is read");
    late.hold(file,3);ok(!late.take(false,read) && !late.take(false,read) && !reads,"switched off: held, not read");
    ok(late.take(true,read) && reads==1 && got==7,"switched on: the record of the save is read");
    ok(!late.take(true,read) && reads==1,"once only: what happened since is not overwritten");
    late.hold(file,3);late.drop();ok(!late.take(true,read) && reads==1,"another game was loaded: the old record is gone");
    if(!failures)std::printf("{\"status\":\"ambush_link_fixture_passed\",\"checks\":%d}\n",checks);
    return failures?1:0;
}
