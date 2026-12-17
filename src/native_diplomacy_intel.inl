// All native calls run on the existing diplomacy UI thread.
// s60a (2026-12-16): the body runs in SAN14F_info.dll (src/package_info.cpp); the convenience module compiles the tables and
// diplomacy_intel_guards_match only (its start-up and live checks). The fixtures compile what they compiled before.
// Evidence and state/ABI map: docs/DIPLOMACY_INTEL.md.
#include "game_addresses.h"
#include "diplomacy_intel.h"
#include "diplomacy_intel_profile.h"
#include <cstddef>
namespace diplomacy_intel {
// 2026-12-07: diplomacy_overinvest archived (development/retired/20261207_diplomacy_overinvest). Its guarded natives (rate 324BC0,
// AI response 806DA0, the amount screens and sliders, 231770 with the modpack window, 930D20 with the advisor window) are no longer
// called or hashed; the counterturn natives below are.
static bool guards_match() {
    if(ga::mcmp_at(image,final_tail,final_tail_bytes,sizeof(final_tail_bytes)))return false;
    for(const auto &g:guards) {
        unsigned long long h=0xcbf29ce484222325ull;
        for(unsigned i=0;i<g.size;++i)h=(h^image[g.rva+i])*0x100000001b3ull;
        if(h!=g.hash)return false;
    }
    for(const auto &s:slots)if(pointer(image,s.rva)!=image+s.original)return false;
    for(const auto &s:sites)if(image[s.rva]!=0xE8 || s.rva+5+*reinterpret_cast<int *>(image+s.rva+1)!=s.original)return false;
    return true;
}
#if defined(SPLIT_PACKAGE) || defined(DIPLOMACY_INTEL_FIXTURE)
using namespace diplomacy_intel_core;
using Resolve=int(__fastcall *)(Obj,Obj,Obj,int,Obj,int,int);
struct FinalArgs {Obj force=nullptr,person=nullptr,target=nullptr,object=nullptr;int kind=0;};
struct Pending {Obj state=nullptr;Round round;FinalArgs args;DWORD thread=0;
#ifndef NO_RUNTIME_LOG
    int last_phase=-1,last_amount=-1,last_start=-2147483647,last_display=-2147483647,last_score=-2147483647;
#endif
};
static Pending pending;
static CodeLink final_tail_link;
// Native 815EA0 has already consumed the resolver result at this point. RAX
// and flags are dead; RSI is the state. No call, stack change, or native local
// is introduced. Always retain the original container cleanup at 816806.
static void build_final_tail_gate(Obj at,Obj resume,Obj cleanup) {
    constexpr size_t deferred=offsetof(Pending,round)+offsetof(Round,deferred);
    static_assert(deferred<128,"short field displacement");
    const unsigned char code[]={0x48,0xB8,0,0,0,0,0,0,0,0,
        0x48,0x39,0x30,0x75,0x14,0x80,0x78,static_cast<unsigned char>(deferred),0,0x74,0x0E};
    memcpy(at,code,sizeof(code));Obj owner=reinterpret_cast<Obj>(&pending);memcpy(at+2,&owner,8);
    absolute_jump(at+21,cleanup);
    memcpy(at+35,final_tail_bytes,sizeof(final_tail_bytes));
    absolute_jump(at+40,resume);
}
static thread_local Obj final_scope;
static Obj view() {return pending.state?pointer(pending.state,0x4C0):nullptr;}
static Obj window() {Obj v=view();return v?pointer(v,0x188):nullptr;}
static int &number(Obj p,unsigned offset) {return *reinterpret_cast<int *>(p+offset);}
static int kind(Obj cmd) {
    return cmd?(*reinterpret_cast<int(__fastcall **)(Obj)>(pointer(cmd,0)+0x98))(cmd):0;
}
#ifndef NO_RUNTIME_LOG
// Native negotiation continuations run on a different thread from the input
// controls. Scope diagnostics to the original state/resolver call, not just the
// thread that entered the dialog. This does not schedule or move any game call.
static thread_local Obj trace_scope;
struct TraceScope {
    Obj previous;
    explicit TraceScope(Obj state):previous(trace_scope){trace_scope=state;}
    ~TraceScope(){trace_scope=previous;}
};
static bool trace_owner(){return pending.state && (pending.thread==GetCurrentThreadId() || trace_scope==pending.state || final_scope==pending.state);}
#endif
static int native_resolve(Obj force,Obj person,Obj target,int k,Obj object,int value,int special){
#ifndef NO_RUNTIME_LOG
    TraceScope scope(pending.state);
    if(trace_owner())log_event("diplomacy_resolve_enter",k,value,special);
#endif
    int result=fn<Resolve>(GA(GA_326ED0))(force,person,target,k,object,value,special);
#ifndef NO_RUNTIME_LOG
    if(trace_owner())log_event("diplomacy_resolve_return",k,value,result);
#endif
    return result;
}
static void trace_snapshot(Obj state){
#ifndef NO_RUNTIME_LOG
    if(state!=pending.state || !trace_owner() || pending.round.done)return;
    Obj v=pointer(state,0x4C0),w=v?pointer(v,0x188):nullptr;if(!w)return;
    int phase=number(state,0x4D8),amount=number(w,0x210),start=number(w,0x214),display=number(w,0x218),score=number(state,0x594);
    if(phase==pending.last_phase && amount==pending.last_amount && start==pending.last_start && display==pending.last_display && score==pending.last_score)return;
    pending.last_phase=phase;pending.last_amount=amount;pending.last_start=start;pending.last_display=display;pending.last_score=score;
    log_event("diplomacy_trace_input",phase,amount,number(w,0x20C));
    log_event("diplomacy_trace_scores",start,display,score);
    log_event("diplomacy_trace_spent",number(state,0x59C),pending.round.extra,kind(pointer(w,0x1D8)));
#else
    (void)state;
#endif
}
#ifndef NO_RUNTIME_LOG
static int __fastcall native_roll(int bound,int mode,int force,int person,int target,int threshold){ COST_SCOPE("native_roll");
    // Same six arguments, exactly one original draw, unchanged return value.
    int roll=fn<int(__fastcall *)(int,int,int,int,int,int)>(GA(GA_3FDAF0))(bound,mode,force,person,target,threshold);
    if(trace_owner()){
        log_event("diplomacy_rng_roll",roll,threshold,roll<threshold);
        log_event("diplomacy_rng_seed",force,person,target);
        log_event("diplomacy_rng_stage",number(pending.state,0x4D8),pending.round.extra,bound);
    }
    return roll;
}
#endif
static void show(Obj p,int on) {if(p)(*reinterpret_cast<void(__fastcall **)(Obj,int)>(pointer(p,0)+0xC8))(p,on);}
static void window_call(Obj w,unsigned slot,int arg) {
    (*reinterpret_cast<void(__fastcall **)(Obj,int)>(pointer(w,0)+slot))(w,arg);
}
static bool incoming(Obj w) {
    if(!w || w!=window())return false;
    const int k=kind(pointer(w,0x1D8));
    if(k!=4 && k!=5 && k!=8 && k!=9)return false;
    auto is_player=fn<int(__fastcall *)(Obj)>(GA(GA_235150));
    return !is_player(pointer(w,0x180)) && is_player(pointer(w,0x190));
}
static unsigned __fastcall enter(Obj state) { COST_SCOPE("enter");
    pending={};
    unsigned r=fn<unsigned(__fastcall *)(Obj)>(GA(GA_8133D0))(state);
    pending.state=state;pending.thread=GetCurrentThreadId();return r;
}
static void __fastcall leave(Obj state,Obj second,Obj third) { COST_SCOPE("leave");
    if(pending.state==state)pending={};
    fn<void(__fastcall *)(Obj,Obj,Obj)>(GA(GA_812D70))(state,second,third);
}
static int __fastcall resolve(Obj force,Obj person,Obj target,int k,Obj object,int value,int special) { COST_SCOPE("resolve");
    Obj w=window();
    if(final_scope==pending.state && w && pending.round.defer(mod_features.diplomacy_counterturn,incoming(w),number(w,0x220)!=0)) {
        pending.args={force,person,target,object,k};log_event("diplomacy_resolve_deferred",k,value,number(pending.state,0x594));return 0;
    }
    return native_resolve(force,person,target,k,object,probability(value),special);
}
// Native final stage sends this close event before its result is applied on the
// next frame. Suppress only that one event while returning the final player turn.
static void __fastcall event(Obj layout,int value) { COST_SCOPE("event");
    if(layout==view() && value==0x7FFFFFFD && final_scope==pending.state && pending.round.deferred)return;
    fn<void(__fastcall *)(Obj,int)>(GA(GA_807710))(layout,value);
}
static void restore_extra_ui(Obj state,bool initial) {
    if(state!=pending.state || !pending.round.extra || number(state,0x4D8)!=8)return;
    if(Obj actors=pointer(state,0x478))for(int slot:{3,4}) {
        int was_out=number(actors,0x1DC+slot*4);
        if((initial || was_out) && pointer(actors,0x178+slot*8)) {
            // Native face-in cancels the matching pending face-out animation.
            fn<void(__fastcall *)(Obj,int)>(GA(GA_83E4A0))(actors,slot);
            log_event("diplomacy_actor_rearm",slot,was_out,number(actors,0x1DC+slot*4));
        }
    }
    Obj v=view(),bar=v?pointer(v,0x198):nullptr;
    if(bar) {
        int mode=number(bar,0x188);
        if(initial || mode==1 || mode==2) {
            // Same resume entry as native 814380. 856500 deliberately skips
            // hidden modes 1/2; 856620 handles their full/fade-in restoration.
            fn<void(__fastcall *)(Obj)>(GA(GA_858910))(bar);
            if(initial || number(bar,0x188)!=mode)
                log_event("diplomacy_footer_rearm",mode,number(bar,0x188),number(bar,0x178));
        }
    }
}
static void __fastcall frame(Obj state,Obj second,Obj third,Obj fourth) { COST_SCOPE("frame");
#ifndef NO_RUNTIME_LOG
    TraceScope scope(state);
#endif
    trace_snapshot(state);
    fn<void(__fastcall *)(Obj,Obj,Obj,Obj)>(GA(GA_813940))(state,second,third,fourth);
    // Message completion can arrive after rearm; repair only the extra input
    // phase. A completed/ordinary negotiation must keep native exit behavior.
    restore_extra_ui(state,false);
}
static void rearm(Obj state) {
    Obj w=window(),v=view();
    pending.round.reopen();
    number(state,0x4D8)=8;number(state,0x4F8)=0;
    number(w,0x178)=-1;number(w,0x210)=0;number(w,0x214)=number(state,0x594);
    number(w,0x224)=0;
    // Same user-side setup as native phase 7 -> 8; resources have already been
    // debited by phase 11. No refund, duplicated debit, new AI move or save data.
    if(Obj button=pointer(w,0x1F8)) {
        // Native 814380 ORs this bit in both objects before phase 8.
        number(button,0x40)|=2;
        if(Obj child=pointer(button,0x180))number(child,0x40)|=2;
    }
    show(v,1);show(w,1);
    fn<void(__fastcall *)(Obj,int)>(GA(GA_826F70))(state,1);
    window_call(w,0x1C8,1);window_call(w,0x1D0,0);
    (*reinterpret_cast<void(__fastcall **)(Obj,float)>(pointer(w,0)+0x1D8))(w,-1.0f);
    restore_extra_ui(state,true);
    fn<void(__fastcall *)(Obj,int)>(GA(GA_843680))(pointer(state,0x478),1);
    log_event("diplomacy_counterturn",static_cast<unsigned>(number(state,0x594)));
}
static void finish_extra(Obj state) {
    FinalArgs a=pending.args;pending.round.finish();
    if(Obj w=window()){
        log_event("diplomacy_final_scores",number(state,0x594),number(w,0x218),number(w,0x214));
        log_event("diplomacy_final_spent",number(state,0x59C),number(w,0x210),number(w,0x20C));
    }
    const int result=native_resolve(a.force,a.person,a.target,a.kind,a.object,probability(number(state,0x594)),0);
    number(state,0x4F8)=result?1:0;number(state,0x4D8)=result?12:13;
    fn<void(__fastcall *)(Obj,int)>(GA(GA_826F70))(state,0);
    event(view(),0x7FFFFFFD);
    fn<void(__fastcall *)(Obj)>(GA(GA_809060))(state);
    fn<void(__fastcall *)(Obj,int)>(GA(GA_843680))(pointer(state,0x478),0);
    log_event("diplomacy_counterturn_done",result);
}
static void __fastcall final_phase(Obj state) { COST_SCOPE("final_phase");
    if(state!=pending.state || !incoming(window())) {fn<void(__fastcall *)(Obj)>(GA(GA_818600))(state);return;}
    if(pending.round.extra) {finish_extra(state);return;}
    Obj saved=final_scope;final_scope=state;
    fn<void(__fastcall *)(Obj)>(GA(GA_818600))(state);
    if(pending.round.deferred)rearm(state);
    final_scope=saved;
}
static void *replacements[]={reinterpret_cast<void *>(&frame),reinterpret_cast<void *>(&enter),reinterpret_cast<void *>(&leave),reinterpret_cast<void *>(&event)};
static CallLink links[sizeof(sites)/sizeof(sites[0])];
bool install() {
    if(!guards_match())return false;
    Obj relay=allocate_near(image+sites[0].rva);if(!relay)return false;
    void *targets[]={reinterpret_cast<void *>(&resolve),reinterpret_cast<void *>(&final_phase)
#ifndef NO_RUNTIME_LOG
        ,reinterpret_cast<void *>(&native_roll)
#endif
    };
    constexpr unsigned call_count=sizeof(sites)/sizeof(sites[0]);
    bool ok=true;
    for(unsigned i=0;i<call_count && ok;++i) {absolute_jump(relay+32*i,targets[i]);ok=call_prepare(links[i],sites[i].rva,relay+32*i);}
    build_final_tail_gate(relay+256,image+final_resume,image+final_cleanup);
    ok=ok && prepare_link(final_tail_link,final_tail,0xE9,relay+256);
    if(ok)ok=memcmp(final_tail_link.original+(final_tail-final_tail_link.block),final_tail_bytes,sizeof(final_tail_bytes))==0;
    DWORD old;
    if(!ok || !VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),relay,310)) {
        VirtualFree(relay,0,MEM_RELEASE);return false;
    }
    unsigned nc=0,np=0;
    if(!publish_link(final_tail_link)){VirtualFree(relay,0,MEM_RELEASE);log_event("diplomacy_intel_publish_rejected");return false;}
    for(;nc<call_count;++nc)if(!call_publish(links[nc]))break;
    constexpr unsigned slot_count=sizeof(slots)/sizeof(slots[0]);
    if(nc==call_count)for(;np<slot_count;++np)if(!patch_pointer(slots[np].rva,slots[np].original,replacements[np]))break;
    if(nc!=call_count || np!=slot_count) {
        while(np) {--np;restore_pointer(slots[np].rva,slots[np].original,replacements[np]);}
        while(nc)call_restore(links[--nc]);
        restore_link(final_tail_link);
        log_event("diplomacy_intel_publish_rejected");return false;
    }
    log_event("diplomacy_intel_installed",0,mod_features.diplomacy_counterturn);return true;
}
#endif
}
bool diplomacy_intel_guards_match() {return diplomacy_intel::guards_match();}
