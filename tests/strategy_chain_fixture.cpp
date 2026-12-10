// strategy_chain (2026-12-09, perf1209-2): the hand-over chain's decisions on fake state managers. Mock check only: whether the original
// 573040 accepts a second call in the same frame is not provable here (report it as 「모의 검사로 확인 불가」).
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include "../src/strategy_chain.h"
using namespace strategy_chain_core;
static unsigned checks;
static void check(bool value,const char *what) {if(!value) {fprintf(stderr,"strategy_chain check %u failed: %s\n",checks+1,what);exit(1);}++checks;}
static void put(unsigned char *p,unsigned offset,uint64_t v) {memcpy(p+offset,&v,8);}
static void put(unsigned char *p,unsigned offset,const void *v) {put(p,offset,static_cast<uint64_t>(reinterpret_cast<uintptr_t>(v)));}
static const uintptr_t kStrategyVt=0x1413DA3B8,kOtherVt=0x1413DA440,kRootVt=0x141400A90,kMotorVt=0x141400A18,kGameVt=0x1413D9950,kUserVt=0x1413DA4C8;
struct State {alignas(8) unsigned char bytes[0x80]={};int updates=0;bool submitted=false;
    explicit State(uintptr_t vt=0) {put(bytes,0,static_cast<uint64_t>(vt));}
    uintptr_t vt() const {return vtable(bytes);}};
// A fake manager with the original's layout and a simulated 573040 pass (apply the one queued command unless busy, then update bottom
// to top and stop after an update queued a command), routing every update through allow_update while the extra-pass flag is set.
struct Fake {
    alignas(8) unsigned char manager[0x60]={};State *stack[8]={};alignas(8) unsigned char commands[16]={};
    unsigned n=0,held=0;bool busy=false;State *next=nullptr;
    void queue(int kind,State *subject) {memcpy(commands,&kind,4);put(commands,8,subject?subject->bytes:nullptr);put(manager,kPending,uint64_t(1));}
    void push(State *s) {stack[n++]=s;}
};
static unsigned char *volatile flag;
static Fake *live;
// stack[] holds State*; the manager's array must hold the state byte pointers, so keep a parallel array.
static unsigned char *slots[8];
static void publish(Fake &f) {for(unsigned i=0;i<f.n;++i)slots[i]=f.stack[i]->bytes;put(f.manager,kCount,static_cast<uint64_t>(f.n));put(f.manager,kStates,slots);put(f.manager,kCommands,f.commands);}
static void simulated_pass() {
    Fake &f=*live;publish(f);
    if(u64(f.manager,kPending) && !f.busy) {
        int kind;memcpy(&kind,f.commands,4);
        State *subject=f.next && ptr(f.commands,8)==f.next->bytes?f.next:nullptr;
        if(kind==1 && f.n)--f.n;else if(kind==0 && subject)f.stack[f.n++]=subject;
        put(f.manager,kPending,uint64_t(0));publish(f);
    }
    for(unsigned i=0;i<f.n;++i) {
        State *s=f.stack[i];put(f.manager,kCurrent,s->bytes);
        // the update job: 5747F0 behind the hook
        alignas(8) unsigned char job[16]={};unsigned char *element=reinterpret_cast<unsigned char *>(&slots[i]);
        unsigned char **iterator=&element;put(job,8,iterator);
        check(job_state(job)==s->bytes,"job_state decodes the lambda");
        if(flag && !allow_update(flag,job_state(job))) {++f.held;continue;}
        ++s->updates;
        if(s->vt()==kStrategyVt && i==f.n-1 && f.next && !f.next->submitted) {f.queue(0,f.next);break;}   // CStrategyState on top: next force
        if(s->vt()==kOtherVt && i==f.n-1 && s==f.next && !s->submitted)s->submitted=true;          // the new force submits its AI job
    }
    put(f.manager,kCurrent,uint64_t(0));
}
struct Ops {
    Fake &f;unsigned passes=0;
    Ids ids() const {return {kStrategyVt,kOtherVt};}
    Verdict judge() {publish(f);return strategy_chain_core::judge(f.manager,ids());}
    Shape shape() {publish(f);return strategy_chain_core::shape(f.manager);}
    void note(const Verdict &,unsigned) {}
    void pass() {++passes;live=&f;auto call=[] {simulated_pass();};guarded_pass(flag,f.manager,call);}
};
static void verify_flag_cleared_on_exception(Fake &f) {
    bool caught=false;
    auto raise=[] {RaiseException(0xE0C4A1A1,0,0,nullptr);};
    __try {guarded_pass(flag,f.manager,raise);}
    __except(GetExceptionCode()==0xE0C4A1A1?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH) {caught=true;}
    check(caught && flag==nullptr,"flag cleared when the pass raises");
}
int main() {
    State root(kRootVt),motor(kMotorVt),game(kGameVt),strategy(kStrategyVt),a(kOtherVt),b(kOtherVt),user(kUserVt);
    const Ids ids{kStrategyVt,kOtherVt};
    {   // shapes
        Fake f;f.push(&root);f.push(&motor);f.push(&game);f.push(&strategy);f.push(&a);publish(f);
        check(judge(f.manager,ids).reason==kNone,"no command");
        f.queue(1,nullptr);Verdict v=judge(f.manager,ids);
        check(v.reason==kChain && v.step==1 && v.size==5,"pop of COtherStrategyState on CStrategyState");
        put(f.manager,kPending,uint64_t(2));check(judge(f.manager,ids).reason==kSeveral,"several commands");
        put(f.manager,kPending,uint64_t(1));
        put(game.bytes,kJob,uint64_t(0x1234));v=judge(f.manager,ids);
        check(v.reason==kInFlight && v.blocker==game.bytes,"update job in flight");put(game.bytes,kJob,uint64_t(0));
        Fake g;g.push(&root);g.push(&strategy);g.push(&game);g.push(&a);publish(g);g.queue(1,nullptr);
        check(judge(g.manager,ids).reason==kShape,"pop onto a state other than CStrategyState");
        Fake h;h.push(&root);h.push(&strategy);publish(h);h.queue(0,&b);
        v=judge(h.manager,ids);check(v.reason==kChain && v.step==2 && v.subject==b.bytes,"push of COtherStrategyState");
        h.queue(0,&user);check(judge(h.manager,ids).reason==kShape,"push of the player's strategy state");
        h.queue(1,nullptr);check(judge(h.manager,ids).reason==kShape,"pop of CStrategyState");
        Fake e;publish(e);e.queue(1,nullptr);check(judge(e.manager,ids).reason==kStack,"empty stack");
        put(e.manager,kCount,uint64_t(65));check(judge(e.manager,ids).reason==kStack,"stack too large");
    }
    {   // allow_update
        Fake f;f.push(&root);f.push(&strategy);publish(f);
        put(f.manager,kCurrent,strategy.bytes);check(allow_update(f.manager,strategy.bytes),"top state after the command applied");
        put(f.manager,kCurrent,root.bytes);check(!allow_update(f.manager,root.bytes),"state below the top");
        put(f.manager,kCurrent,root.bytes);check(!allow_update(f.manager,strategy.bytes),"current state differs");
        put(f.manager,kCurrent,strategy.bytes);put(f.manager,kPending,uint64_t(1));check(!allow_update(f.manager,strategy.bytes),"command still queued");
        check(!allow_update(f.manager,nullptr),"no state");
    }
    {   // a whole hand-over: pop A, CStrategyState pushes B, B submits, all in one frame
        Fake f;f.push(&root);f.push(&motor);f.push(&game);f.push(&strategy);f.push(&a);f.next=&b;f.queue(1,nullptr);
        Ops ops{f};const unsigned r=run(ops);
        check((r&0xFF)==2 && ((r>>8)&0xFF)==kChain && (r>>16)==1,"two steps landed");
        check(ops.passes==2 && f.n==5 && f.stack[4]==&b && b.submitted,"B on top and its AI job out");
        check(root.updates==0 && motor.updates==0 && game.updates==0,"lower states held in the extra passes");
        check(strategy.updates==1 && b.updates==1 && f.held==7,"only the state on top updated");
        check(flag==nullptr && u64(f.manager,kPending)==0,"flag cleared, nothing queued");
        check(judge(f.manager,ids).reason==kNone,"next frame: nothing to chain");
    }
    {   // busy: the pass applies nothing and updates nothing, the chain stops
        a.updates=0;b.submitted=false;b.updates=0;strategy.updates=0;
        Fake f;f.push(&root);f.push(&motor);f.push(&game);f.push(&strategy);f.push(&a);f.next=&b;f.queue(1,nullptr);f.busy=true;
        Ops ops{f};const unsigned r=run(ops);
        check((r&0xFF)==0 && ((r>>8)&0xFF)==kNoProgress && ops.passes==1,"no progress ends the chain after one pass");
        check(root.updates==0 && strategy.updates==0 && a.updates==0 && f.held==5,"a held command runs no update");
        check(f.n==5 && u64(f.manager,kPending)==1 && flag==nullptr,"command left for the next frame");
    }
    {   // in flight: no extra pass at all
        Fake f;f.push(&root);f.push(&strategy);f.push(&a);f.queue(1,nullptr);put(root.bytes,kJob,uint64_t(1));
        Ops ops{f};const unsigned r=run(ops);
        check(ops.passes==0 && ((r>>8)&0xFF)==kInFlight && (r>>16)==1,"job in flight refuses the chain");
        put(root.bytes,kJob,uint64_t(0));
    }
    {   // shape refusal keeps the first step at 0 (not logged per frame)
        Fake f;f.push(&root);f.push(&game);f.queue(1,nullptr);Ops ops{f};const unsigned r=run(ops);
        check(ops.passes==0 && (r>>16)==0 && ((r>>8)&0xFF)==kShape,"another shape");
    }
    {Fake f;verify_flag_cleared_on_exception(f);}
    printf("{\"status\":\"strategy_chain_fixture_passed\",\"checks\":%u,\"gameplay_verified\":false}\n",checks);
    return 0;
}
