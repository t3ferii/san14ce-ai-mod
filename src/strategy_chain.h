#pragma once
// strategy_chain (2026-12-09, perf1209-2): the pure part of the strategy-phase hand-over chain (native_progress.inl). It reads the
// original state manager (573040's object) and decides; it never writes game memory. tests/strategy_chain_fixture.cpp drives it with
// fake managers. Callers wrap every read in SEH.
//   manager +0x10 stack count, +0x20 stack array (bottom first), +0x30 queued command count, +0x40 command array {int kind; state at +8}
//           (124A0 queues kind 1 = pop, 434AF0 kind 0 = push), +0x48 the state whose update job runs now (573040 sets it per state)
//   state   +0x00 vtable, +0x50 update job still in flight (573040 resumes it without a new 5747F0 call), +0x68 held (no update)
#include <cstdint>
#include <cstring>
namespace strategy_chain_core {
enum : unsigned {kCount=0x10,kStates=0x20,kPending=0x30,kCommands=0x40,kCurrent=0x48,kJob=0x50,kHeld=0x68,kFade=0x6C};
enum : unsigned {kMaxExtra=2};
// 0 chain (step 1 pop of a COtherStrategyState sitting on CStrategyState, step 2 push of a COtherStrategyState onto CStrategyState);
// 1 no command; 2 unreadable stack; 3 another shape; 5 fault while reading (caller); 6 several commands; 7 a state's update job is still
// in flight; 8 the extra pass changed nothing (the busy query held the command)
enum Reason : unsigned {kChain=0,kNone=1,kStack=2,kShape=3,kFault=5,kSeveral=6,kInFlight=7,kNoProgress=8};
struct Ids {uintptr_t strategy_vt,other_vt;};   // CStrategyState, COtherStrategyState
struct Verdict {unsigned reason=kNone,step=0,size=0,pending=0;int kind=-1;const unsigned char *blocker=nullptr,*subject=nullptr,*top=nullptr;};
struct Shape {uint64_t size=0,pending=0;const unsigned char *top=nullptr;};
inline uint64_t u64(const unsigned char *p,unsigned offset) {uint64_t v;memcpy(&v,p+offset,8);return v;}
inline const unsigned char *ptr(const unsigned char *p,unsigned offset) {return reinterpret_cast<const unsigned char *>(static_cast<uintptr_t>(u64(p,offset)));}
inline uintptr_t vtable(const unsigned char *state) {return state?static_cast<uintptr_t>(u64(state,0)):0;}
inline Verdict judge(const unsigned char *manager,const Ids &ids) {
    Verdict v;
    const uint64_t pending=u64(manager,kPending);
    if(!pending)return v;
    v.pending=pending>0xFF?0xFFu:static_cast<unsigned>(pending);
    const uint64_t n=u64(manager,kCount);
    const unsigned char *states=ptr(manager,kStates),*commands=ptr(manager,kCommands);
    if(!n || n>64 || !states || !commands) {v.reason=kStack;return v;}
    v.size=static_cast<unsigned>(n);
    const unsigned char *top=ptr(states,static_cast<unsigned>((n-1)*8));
    if(!top) {v.reason=kStack;return v;}
    v.top=top;
    int kind;memcpy(&kind,commands,4);
    v.kind=kind;v.subject=ptr(commands,8);
    if(pending!=1) {v.reason=kSeveral;v.blocker=top;return v;}
    if(kind==1 && vtable(top)==ids.other_vt && n>=2 && vtable(ptr(states,static_cast<unsigned>((n-2)*8)))==ids.strategy_vt)v.step=1;
    else if(kind==0 && vtable(top)==ids.strategy_vt && vtable(v.subject)==ids.other_vt)v.step=2;
    else {v.reason=kShape;v.blocker=top;return v;}
    for(uint64_t i=0;i<n;++i) {
        const unsigned char *s=ptr(states,static_cast<unsigned>(i*8));
        if(!s) {v.reason=kStack;return v;}
        if(u64(s,kJob)) {v.reason=kInFlight;v.blocker=s;return v;}
    }
    v.reason=kChain;return v;
}
inline Shape shape(const unsigned char *manager) {
    Shape s;s.size=u64(manager,kCount);s.pending=u64(manager,kPending);
    const unsigned char *states=ptr(manager,kStates);
    if(s.size && s.size<=64 && states)s.top=ptr(states,static_cast<unsigned>((s.size-1)*8));
    return s;
}
inline bool progressed(const Shape &before,const Shape &after) {
    return before.size!=after.size || before.pending!=after.pending || before.top!=after.top;
}
// The state of one update job: the lambda (vtable 1400B80) holds at +8 the address of 573040's iterator into the stack array.
inline const unsigned char *job_state(const unsigned char *job) {
    if(!job)return nullptr;
    const unsigned char *iterator=ptr(job,8);
    if(!iterator)return nullptr;
    const unsigned char *element=ptr(iterator,0);
    return element?ptr(element,0):nullptr;
}
// During an extra pass only the state on top updates, and only when this pass applied the queued command (the count is 0 again).
// Every state below keeps its one update per real frame.
inline bool allow_update(const unsigned char *manager,const unsigned char *state) {
    if(!state || u64(manager,kPending))return false;
    const uint64_t n=u64(manager,kCount);
    const unsigned char *states=ptr(manager,kStates);
    if(!n || n>64 || !states)return false;
    return ptr(states,static_cast<unsigned>((n-1)*8))==state && ptr(manager,kCurrent)==state;
}
// One frame's chain after the original call. Ops: Verdict judge(), Shape shape(), void note(const Verdict &,unsigned extra), void pass().
// Result: steps landed | stop reason << 8 | first verdict's step << 16.
template<class Ops> inline unsigned run(Ops &ops) {
    unsigned landed=0,stop=kNone,first=0;
    for(unsigned extra=1;extra<=kMaxExtra;++extra) {
        const Verdict v=ops.judge();
        if(extra==1)first=v.step;
        ops.note(v,extra);
        if(v.reason!=kChain) {stop=v.reason;break;}
        const Shape before=ops.shape();
        ops.pass();
        if(!progressed(before,ops.shape())) {stop=kNoProgress;break;}
        ++landed;stop=kChain;
    }
    return landed|(stop<<8)|(first<<16);
}
// The extra pass: the flag names the manager for the update-job hook and is cleared on every way out (a stuck flag would hold the
// lower states' updates, input polling included).
template<class Flag,class Call> inline void guarded_pass(Flag &flag,unsigned char *manager,Call &call) {
    flag=manager;
    __try {call();}
    __finally {flag=nullptr;}
}
}
