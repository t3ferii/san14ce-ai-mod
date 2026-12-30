// SAN14_Layout.dll P4 (user exception 2026-11-05, design docs/LAYOUT_DLL_COMPAT_DESIGN.md 4.4/4.5): layout lifetime
// events + runtime UI services + the one-build diagnostic probes (docs/LAYOUT_P4_DIAG.md).
//
// Observation points (neither is an entry patch of a function other mods fingerprint; no vtable slot is replaced):
//  * built: the E8 inside 86E320 (86E338, `lea rcx,[rbx+130h]; mov rdx,rbx; call 92B0A0`). 92B0A0 has no other caller, so
//    the call fires exactly when the layout vtable +0x140 (86E320, shared by 642 vtables) finished building the control table.
//    No reference DLL keeps the 86E320 body or this call window; IC only keeps vtable images (slot/value pairs) holding it.
//  * destroyed: entry of 865560 (~CUILayout body: every layout destructor ends in it, 200 E8 callers) through hook_block with a
//    6-byte trampoline (40 57 48 83 EC 30). No reference DLL keeps that function's body (256-bit window scan of 175 DLLs).
// The hooks are registered when somebody subscribes, an overlay waits for the Present hook (the built event drives its retry), or
// the diagnostic probes are compiled in. report1220-3 (v18.8 and before): a release build had no subscriber, so a first Present attempt before the game's swap
// chain existed was never repeated and every overlay stayed off; diagnostic builds hid it.
//
// Original ABI used here ((근거: 1a4a447d 이전 기록, docs/HISTORY.md), ghidra_full C + callers, see docs/LAYOUT_P4_DIAG.md for the evidence table):
//  3F6BC0(size) alloc | 864C50(obj) CUILayout ctor | 92AB70(obj+0x130) table ctor | vtable 1342530 then pane 13E4E80
//  86E0C0(obj,int x,int y,parent,name,0,async) load (86C570 sets obj+0x90 job, +0x98=job+0x20, +0x124/+0x128 = x/y, +0x12C=1)
//  92CEE0(table,node) control by node | 92E430(table,node,style,kind,1,0) control from an unbound node (table+8 [node] != 0)
//  92E0B0(table,node,obj,kind,1,0) attach | vt+0x1D8(button,text) | 85C9E0(label,text) | 8741D0(obj,on) visible | vt+0x78(obj,int x,int y)
//  1A3CB0(button,0x7FFFFFFE,&functor) click | 84B150(obj) label ctor + vt+0x138(label,x,y,w,h,parent,0) | vt[0](obj,1) destructor
#include "game_addresses.h"
namespace layout {
using Obj=Bytes *;
// ---- game function access (fixtures replace the functions; nothing here runs without the original UI thread) ----
#ifdef LAYOUT_FIXTURE
static void *(*game_resolver)(unsigned rva);
static bool fixture_probe;
#endif
static void *game_fn(unsigned rva) {
#ifdef LAYOUT_FIXTURE
    if(game_resolver)if(void *f=game_resolver(rva))return f;
#endif
    return image+rva;
}
template<class T> static T gf(unsigned rva) {return reinterpret_cast<T>(game_fn(rva));}
template<class F> static bool guarded(F &&body) {
    __try {body();return true;} __except(fail_note::fault("layout_ui",GetExceptionInformation())) {return false;}
}
static bool copy_safe(void *to,const void *from,size_t n) {
    __try {memcpy(to,from,n);return true;} __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
static unsigned rd32(const void *base,unsigned off) {unsigned v=0;copy_safe(&v,static_cast<const Bytes *>(base)+off,sizeof(v));return v;}
static Obj rdptr(const void *base,unsigned off) {Obj v=nullptr;copy_safe(&v,static_cast<const Bytes *>(base)+off,sizeof(v));return v;}
static bool game_object(const void *p) {   // a pointer whose vtable lies inside the game image
    if(!p || !image)return false;
    Obj vt=rdptr(p,0);
    return vt>=image && vt<image+image_size;
}
static void *vslot(Obj object,unsigned offset) {Obj vt=rdptr(object,0);return vt?rdptr(vt,offset):nullptr;}
static int to_int(float v) {return v!=v?0:static_cast<int>(v+(v>=0.0f?0.5f:-0.5f));}
static unsigned name_hash31(const char *text) {   // 86C570: h*=31; sum+=(signed char)c*h
    unsigned h=1,sum=0;
    for(;text && *text;++text) {h*=31u;sum+=static_cast<unsigned>(static_cast<int>(static_cast<signed char>(*text))*static_cast<int>(h));}
    return sum;
}
// Offset of the KTID inside the layout resource handle (*(obj+0x90)). UNVERIFIED until the P4 diagnostic build reports it
// (layout_p4_ktid_cand); ~0u = unknown, KTID filters then never match. Fixtures set it.
static unsigned ktid_offset=~0u;
static unsigned read_ktid(Obj layout) {
    if(ktid_offset==~0u)return 0;
    Obj handle=rdptr(layout,0x90);
    return handle?rd32(handle,ktid_offset):0;
}
// ---- tracking ----
struct Live {Obj obj;unsigned ktid,name_hash;char name[48];};
struct Pending {Obj obj;unsigned hash;char name[48];int async;};
struct LayoutSub {void *cb;void *ctx;unsigned ktid;char name[48];bool destroyed;};
enum CreatedKind : unsigned {CK_PANE=1,CK_BUTTON=2,CK_LABEL=3};
struct Created {void *obj;unsigned kind;void *owner;char feature[24];bool radio;bool icon;};   // feature = owner feature of a UI-ownership scope (ui_begin), empty for event-callback objects
// 2026-11-05 local3 (docs/HISTORY.md 9-10): the live table was a 512-entry linear array that filled during a normal session
// (12,736 builds, 1,395 matched destroys). It is now an open-addressing hash table (linear probing, backward-shift erase) keyed by
// the layout address; a power of two, bounded probing, never grows. Overflow is still counted and logged once (table_full).
static const unsigned kLiveMax=8192,kPendingMax=64,kSubMax=32,kCreatedMax=1024;   // created: 256 until report1220-11
static Live live[kLiveMax];
static unsigned live_count;
static unsigned live_hash(const void *object) {
    return static_cast<unsigned>((static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(object)>>4)*0x9E3779B97F4A7C15ull)>>40)&(kLiveMax-1);
}
static int live_find_locked(const void *object) {
    unsigned i=live_hash(object);
    for(unsigned n=0;n<kLiveMax;++n,i=(i+1)&(kLiveMax-1)) {
        if(live[i].obj==object)return static_cast<int>(i);
        if(!live[i].obj)return -1;
    }
    return -1;
}
static bool live_insert_locked(const Live &info) {
    int at=live_find_locked(info.obj);
    if(at>=0) {live[at]=info;return true;}
    if(live_count>=kLiveMax)return false;
    unsigned i=live_hash(info.obj);
    while(live[i].obj)i=(i+1)&(kLiveMax-1);
    live[i]=info;++live_count;return true;
}
static bool live_erase_locked(const void *object,Live *out) {
    int at=live_find_locked(object);
    if(at<0)return false;
    if(out)*out=live[at];
    unsigned hole=static_cast<unsigned>(at),j=hole;
    live[hole]=Live{};--live_count;
    for(;;) {   // backward shift: later entries of the probe run move into the hole unless their home slot lies after it
        j=(j+1)&(kLiveMax-1);
        if(!live[j].obj)break;
        unsigned home=live_hash(live[j].obj);
        bool after_hole=hole<=j?(hole<home && home<=j):(hole<home || home<=j);
        if(after_hole)continue;
        live[hole]=live[j];live[j]=Live{};hole=j;
    }
    return true;
}
static Pending pending[kPendingMax];
static unsigned pending_next;
static LayoutSub layout_subs[kSubMax];
static Created created[kCreatedMax];
static unsigned created_count;
static SRWLOCK ui_lock=SRWLOCK_INIT;
static thread_local int dispatch_depth;
static thread_local int scope_depth;          // ui_begin/ui_end: a published feature owns this thread's UI calls (tactic_priority UI ownership)
static thread_local char scope_owner[24];
static volatile LONG pending_count;
static volatile LONG nested_dropped,async_loads,async_built,sync_built,destroyed_events,table_full,other_thread_calls,ui_rejected;
static volatile LONG first_thread;
struct DepthGuard {DepthGuard() {++dispatch_depth;} ~DepthGuard() {--dispatch_depth;}};
static void reject(const char *what,unsigned reason) {
    fail_note::add("layout_ui_rejected","%s reason=%u owner=%s",what,reason,scope_depth>0?scope_owner:"-");
    if(InterlockedIncrement(&ui_rejected)<=32)emit("layout_ui_rejected",hash32(what),reason,0);   // bounded: normal use never gets here
}
static int find_created_locked(const void *object) {
    for(unsigned i=0;i<created_count;++i)if(created[i].obj==object)return static_cast<int>(i);
    return -1;
}
static bool is_ours(const void *object) {
    AcquireSRWLockShared(&ui_lock);
    bool ours=find_created_locked(object)>=0;
    ReleaseSRWLockShared(&ui_lock);
    return ours;
}
// ---- observation hooks (state shared with the manager in native_layout_core.inl) ----
static void *volatile next_built;
static void *destroy_trampoline;
static int built_handle,destroy_handle;
static volatile LONG observation_registered;
static volatile LONG subscriber_total;
static const uint32_t kBuiltSite=GA(GA_8706E8),kBuiltOriginal=GA(GA_92D550),kDestroyEntry=GA(GA_8678B0);
static const uint8_t kDestroyExpect[6]={0x40,0x57,0x48,0x83,0xEC,0x30};   // push rdi; sub rsp,30h (instruction boundary at 6)
static bool probe_enabled() {
#ifdef NO_RUNTIME_LOG
    return false;
#elif defined(LAYOUT_FIXTURE)
    return fixture_probe;
#else
    return true;
#endif
}
static bool observation_wanted() {
    // report1220-11: any hook of ours means UI can be made, and the ledger of it is emptied by the destroy hook. Without this a set of
    // switches with no overlay and no subscriber filled the ledger in the release build, and then every mod window was refused.
    return hook_total>0 || InterlockedCompareExchange(&subscriber_total,0,0)>0 || InterlockedCompareExchange(&overlay_count,0,0)>0 || probe_enabled();
}
static bool destroy_observed() {
    if(destroy_handle<=0 || static_cast<unsigned>(destroy_handle)>hook_total)return false;
    LONG state=InterlockedCompareExchange(&hooks[destroy_handle-1].state,0,0);
    return state==LAYOUT_STATE_INSTALLED || state==LAYOUT_STATE_CHAINED;
}
static void __fastcall built_hook(Obj table,Obj layout);
static void __fastcall destroy_hook(Obj self,unsigned long long a,unsigned long long b,unsigned long long c);
static Bytes *pool_alloc(unsigned bytes) {
    if(!pool) {pool=allocate_near(image,kPoolSize);pool_used=0;}
    bytes=(bytes+15u)&~15u;
    if(!pool || pool_used+bytes>kPoolSize)return nullptr;
    Bytes *at=pool+pool_used;pool_used+=bytes;return at;
}
// Registers the two observation hooks once (published: installed at once, otherwise by publish_hooks).
static void register_observation() {
    if(!image || InterlockedCompareExchange(&observation_registered,1,0)!=0)return;
    next_built=image+kBuiltOriginal;
    built_handle=add_hook("layout_events",kCall,kBuiltSite,kBuiltOriginal,reinterpret_cast<void *>(&built_hook),
        const_cast<void **>(&next_built),LAYOUT_CHAIN_OK,0,nullptr,nullptr,nullptr);
    if(image_size>kDestroyEntry+16 && !ga::mcmp_at(image,kDestroyEntry,kDestroyExpect,sizeof(kDestroyExpect))) {
        // trampoline = displaced instructions + absolute jump behind them (must be built before the entry is patched)
        if(Bytes *t=pool_alloc(32)) {
            memcpy(t,kDestroyExpect,sizeof(kDestroyExpect));
            t[6]=0xFF;t[7]=0x25;memset(t+8,0,4);
            *reinterpret_cast<void **>(t+12)=image+kDestroyEntry+sizeof(kDestroyExpect);
            FlushInstructionCache(GetCurrentProcess(),t,32);
            destroy_trampoline=t;
            destroy_handle=add_hook("layout_events_destroy",kBlock,kDestroyEntry,0,reinterpret_cast<void *>(&destroy_hook),
                nullptr,LAYOUT_REFUSE_IF_FOREIGN,sizeof(kDestroyExpect),kDestroyExpect,nullptr,nullptr);
        } else emit("layout_events_no_trampoline",kDestroyEntry,0,0);
    } else emit("layout_events_destroy_bytes",kDestroyEntry,0,0);
    emit("layout_events_registered",static_cast<unsigned>(built_handle),static_cast<unsigned>(destroy_handle),0);
}
static void observe_now() {if(InterlockedCompareExchange(&observation_registered,0,0)==0)register_observation();}
// ---- subscriptions ----
static int add_sub(bool destroyed,unsigned ktid,const char *name,void *cb,void *ctx) {
    if(!cb)return -1;
    if(name && strlen(name)>=sizeof(layout_subs[0].name))return -1;
    int result=-3;
    AcquireSRWLockExclusive(&ui_lock);
    for(unsigned i=0;i<kSubMax && result==-3;++i) {
        const LayoutSub &s=layout_subs[i];
        if(s.cb==cb && s.ctx==ctx && s.destroyed==destroyed && s.ktid==ktid && !strcmp(s.name,name?name:""))result=static_cast<int>(i+1);
    }
    for(unsigned i=0;i<kSubMax && result==-3;++i) {
        if(layout_subs[i].cb)continue;
        LayoutSub &s=layout_subs[i];
        memset(&s,0,sizeof(s));s.ctx=ctx;s.ktid=ktid;s.destroyed=destroyed;
        if(name)strcpy_s(s.name,name);
        MemoryBarrier();s.cb=cb;result=static_cast<int>(i+1);
        InterlockedIncrement(&subscriber_total);
    }
    ReleaseSRWLockExclusive(&ui_lock);
    if(result>0 && InterlockedCompareExchange(&observation_registered,0,0)==0)register_observation();
    return result;
}
static int api_on_layout_built(uint32_t ktid,const char *name,void (*cb)(void *,void *),void *ctx) {
    return add_sub(false,ktid,name,reinterpret_cast<void *>(cb),ctx);
}
static int api_on_layout_destroyed(uint32_t ktid,void (*cb)(void *,void *),void *ctx) {
    return add_sub(true,ktid,nullptr,reinterpret_cast<void *>(cb),ctx);
}
static int api_layout_unsubscribe(int handle) {
    if(handle<=0 || static_cast<unsigned>(handle)>kSubMax)return -1;
    int result=-1;
    AcquireSRWLockExclusive(&ui_lock);
    LayoutSub &s=layout_subs[handle-1];
    if(s.cb) {s.cb=nullptr;InterlockedDecrement(&subscriber_total);result=0;}
    ReleaseSRWLockExclusive(&ui_lock);
    return result;
}
static bool call_callback(void *cb,Obj layout,void *ctx) {
    return guarded([&] {reinterpret_cast<void (*)(void *,void *)>(cb)(layout,ctx);});
}
static void dispatch(bool destroyed,const Live &info) {
    LayoutSub todo[kSubMax];unsigned n=0;
    AcquireSRWLockShared(&ui_lock);
    for(unsigned i=0;i<kSubMax;++i) {
        const LayoutSub &s=layout_subs[i];
        if(!s.cb || s.destroyed!=destroyed)continue;
        if(s.ktid && s.ktid!=info.ktid)continue;
        if(s.name[0] && strcmp(s.name,info.name))continue;
        todo[n++]=s;
    }
    ReleaseSRWLockShared(&ui_lock);
    for(unsigned i=0;i<n;++i)
        if(!call_callback(todo[i].cb,info.obj,todo[i].ctx))emit("layout_event_callback_fault",destroyed?1u:0u,info.ktid,info.name_hash);
}
// ---- 86C570 name notes ----
static void api_note_layout_load(void *layout,const char *name,int async) {
    if(!layout || !name)return;
    if(async)InterlockedIncrement(&async_loads);
    AcquireSRWLockExclusive(&ui_lock);
    unsigned slot=pending_next%kPendingMax;
    for(unsigned i=0;i<kPendingMax;++i)if(pending[i].obj==layout)slot=i;
    if(slot==pending_next%kPendingMax)++pending_next;
    Pending &p=pending[slot];
    if(!p.obj)InterlockedIncrement(&pending_count);
    p.obj=static_cast<Obj>(layout);p.async=async;p.hash=name_hash31(name);
    strncpy_s(p.name,sizeof(p.name),name,_TRUNCATE);
    ReleaseSRWLockExclusive(&ui_lock);
}
// ---- diagnostics (diagnostic builds only; fixtures switch them on explicitly) ----
#ifndef NO_RUNTIME_LOG
struct Screen {unsigned vtable;const char *tag;unsigned id;};
static const Screen kScreens[]={{GA(GA_1476E58),"speed",1},{GA(GA_146E078),"lord_footer",2},{GA(GA_141EF18),"expert",3},{GA(GA_13E7D08),"ccz_title",4}};
struct NameDump {unsigned hash;unsigned d[16];bool used;};
static NameDump name_dumps[48];
static unsigned res_seq,screen_seen[5],ktid_match_logs,ktid_stat_logs,same_total,diff_total,same_eq[16],diff_eq[16];
static const struct {const char *name;unsigned ktid;} kKnownKtid[]={{"cmn_footer_re_cn",0xD8913AB2u}};
static void probe_resource(Obj layout,const Live &info) {
    Obj handle=rdptr(layout,0x90);
    if(!handle)return;
    unsigned head[16]={},body[16]={};
    copy_safe(head,handle,sizeof(head));
    Obj inner=rdptr(handle,0x20);
    if(inner)copy_safe(body,inner,sizeof(body));
    unsigned seq=++res_seq;
    if(seq<=12) {
        emit("layout_p4_res_head",seq,info.name_hash,static_cast<unsigned>(reinterpret_cast<uintptr_t>(handle)));
        for(unsigned g=0;g<8;++g)emit("layout_p4_res_raw",(seq<<8)|g,head[g*2],head[g*2+1]);
        if(inner)for(unsigned g=0;g<8;++g)emit("layout_p4_res_inner",(seq<<8)|g,body[g*2],body[g*2+1]);
    }
    if(!info.name[0])return;
    for(unsigned i=0;i<16 && ktid_match_logs<64;++i) {   // against the name hash and the known name->KTID pairs (64 lines at most)
        if(info.name_hash && head[i]==info.name_hash) {++ktid_match_logs;emit("layout_p4_ktid_match",i*4,1,seq);}
        if(info.name_hash && body[i]==info.name_hash) {++ktid_match_logs;emit("layout_p4_ktid_match",i*4,4,seq);}
        for(const auto &k:kKnownKtid)if(!strcmp(k.name,info.name)) {
            if(head[i]==k.ktid) {++ktid_match_logs;emit("layout_p4_ktid_match",i*4,2,seq);}
            if(body[i]==k.ktid) {++ktid_match_logs;emit("layout_p4_ktid_match",i*4,3,seq);}
        }
    }
    // equal for the same name, different across names => KTID offset candidates (bounded: 40 stat lines)
    NameDump *same=nullptr,*other=nullptr;
    for(auto &d:name_dumps) {if(d.used && d.hash==info.name_hash)same=&d;else if(d.used)other=&d;}
    if(same) {
        ++same_total;for(unsigned i=0;i<16;++i)if(same->d[i]==head[i])++same_eq[i];
        if(other) {++diff_total;for(unsigned i=0;i<16;++i)if(other->d[i]==head[i])++diff_eq[i];}
        if(ktid_stat_logs<40) {
            ++ktid_stat_logs;
            unsigned same_mask=0,diff_zero=0;
            for(unsigned i=0;i<16;++i) {if(same_eq[i]==same_total)same_mask|=1u<<i;if(diff_eq[i]==0)diff_zero|=1u<<i;}
            emit("layout_p4_ktid_cand",same_mask&(diff_total?diff_zero:0u),same_total,diff_total);   // bit i = dword offset i*4
        }
        memcpy(same->d,head,sizeof(head));
    } else for(auto &d:name_dumps)if(!d.used) {d.used=true;d.hash=info.name_hash;memcpy(d.d,head,sizeof(head));break;}
}
static void probe_track_screen(Obj layout,unsigned id);   // timing sampler, defined with the other local3 diagnostics below
static void probe_screen(Obj layout,unsigned thread) {
    Obj vt=rdptr(layout,0);
    for(const Screen &s:kScreens) {
        if(vt!=image+s.vtable)continue;
        if(screen_seen[s.id]>=2)return;
        ++screen_seen[s.id];
        probe_track_screen(layout,s.id);
        Obj table=layout+0x130;
        unsigned count=rd32(table,0x10);
        emit("layout_p4_screen",s.id,count,thread);
        emit("layout_p4_layout_xy",s.id,rd32(layout,0x124),rd32(layout,0x128));
        for(unsigned node=0;node<count && node<64;++node) {
            Obj control=nullptr;
            if(!guarded([&] {control=gf<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(table,static_cast<int>(node));}) || !control)continue;
            unsigned key=(s.id<<16)|node;
            emit("layout_p4_node",key,static_cast<unsigned>(reinterpret_cast<uintptr_t>(control)),static_cast<unsigned>(reinterpret_cast<uintptr_t>(control)>>32));
            emit("layout_p4_node_xy",key,rd32(control,0x20),rd32(control,0x24));   // ints: setPosition 874600 stores +0x20/+0x24
            emit("layout_p4_node_wh",key,rd32(control,0x28),rd32(control,0x2C));
        }
        return;
    }
}
// 2026-11-05 local3 (triage 10-4): destroys of layouts the live table does not know. count + the vtable RVA of the object (the first
// 24 and every 512th); the vtable shows which layout classes escape the build observation.
static volatile LONG destroy_unmatched;
static void note_destroy_unmatched(Obj layout) {
    LONG n=InterlockedIncrement(&destroy_unmatched);
    if(n>24 && n%512)return;
    Obj vt=rdptr(layout,0);
    unsigned rva=vt>=image && vt<image+image_size?static_cast<unsigned>(vt-image):0u;
    emit("layout_p4_destroy_unmatched",static_cast<unsigned>(n),rva,live_count);
}
// 2026-11-05 local3 (UI_RESOURCE_LIFECYCLE 8, runtime part): the extra RDB nodes of a feature that is not installed can only be
// hidden once their controls exist; at the build observation (86E338) none exist yet. This sampler (diagnostic builds) finds WHEN:
// per frame (Present callback thread, memory reads only, no game call) it counts the nodes of every tracked screen whose scene
// element is still unbound (table[1][node] != 0) and logs layout_p4_node_timing(screen, frames since build, unbound<<16|count)
// whenever the count changes (at most 12 lines per layout object).
struct ScreenTrack {Obj obj;unsigned id,built_frame,last_unbound,logged;};
static ScreenTrack screen_track[8];
static volatile LONG screen_frames,timing_subscribed;
static unsigned count_unbound(Obj layout,unsigned *count) {
    Obj table=layout+0x130;
    unsigned n=rd32(table,0x10);
    Obj nodes=rdptr(table,8);
    *count=n;
    if(!nodes || n>256)return 0xFFFFu;
    unsigned unbound=0;
    for(unsigned node=0;node<n;++node)if(rdptr(nodes,node*8))++unbound;
    return unbound;
}
static void __cdecl timing_overlay(void *,void *) {
    LONG frame=InterlockedIncrement(&screen_frames);
    ScreenTrack todo[8];unsigned n=0;
    AcquireSRWLockShared(&ui_lock);
    for(const ScreenTrack &t:screen_track)if(t.obj && t.logged<12)todo[n++]=t;
    ReleaseSRWLockShared(&ui_lock);
    for(unsigned i=0;i<n;++i) {
        unsigned count=0,unbound=count_unbound(todo[i].obj,&count);
        if(unbound==todo[i].last_unbound)continue;
        emit("layout_p4_node_timing",todo[i].id,static_cast<unsigned>(frame)-todo[i].built_frame,(unbound<<16)|count);
        AcquireSRWLockExclusive(&ui_lock);
        for(ScreenTrack &t:screen_track)if(t.obj==todo[i].obj) {t.last_unbound=unbound;++t.logged;}
        ReleaseSRWLockExclusive(&ui_lock);
    }
}
static void probe_track_screen(Obj layout,unsigned id) {
    unsigned count=0,unbound=count_unbound(layout,&count);
    AcquireSRWLockExclusive(&ui_lock);
    ScreenTrack *slot=nullptr;
    for(ScreenTrack &t:screen_track)if(t.obj==layout) {slot=&t;break;}
    if(!slot)for(ScreenTrack &t:screen_track)if(!t.obj) {slot=&t;break;}
    if(slot)*slot={layout,id,static_cast<unsigned>(screen_frames),unbound,0};
    ReleaseSRWLockExclusive(&ui_lock);
    emit("layout_p4_node_timing",id,0,(unbound<<16)|count);   // state at the build observation
    if(slot && InterlockedCompareExchange(&timing_subscribed,1,0)==0)api_overlay_subscribe(&timing_overlay,nullptr);
}
static void probe_forget_screen(Obj layout) {
    AcquireSRWLockExclusive(&ui_lock);
    for(ScreenTrack &t:screen_track)if(t.obj==layout)t={};
    ReleaseSRWLockExclusive(&ui_lock);
}
#endif
// ---- stats ----
static volatile LONG64 built_calls,built_orig_ns,built_hook_ns,built_orig_max,built_hook_max,destroy_calls,destroy_ns,destroy_max;
static LARGE_INTEGER qpc_frequency;
[[maybe_unused]] static unsigned long long to_ns(LONGLONG ticks) {
    if(!qpc_frequency.QuadPart)QueryPerformanceFrequency(&qpc_frequency);
    return static_cast<unsigned long long>(ticks)*1000000000ull/static_cast<unsigned long long>(qpc_frequency.QuadPart);
}
[[maybe_unused]] static void raise_max(volatile LONG64 *slot,LONG64 value) {
    for(LONG64 seen=*slot;value>seen;seen=*slot)if(InterlockedCompareExchange64(slot,value,seen)==seen)break;
}
// ---- built / destroyed ----
static bool track_live(const Live &info) {
    AcquireSRWLockExclusive(&ui_lock);
    bool stored=live_insert_locked(info);
    ReleaseSRWLockExclusive(&ui_lock);
    if(!stored && InterlockedIncrement(&table_full)==1)emit("layout_events_table_full",kLiveMax,0,0);
    return stored;
}
static void on_built(Obj layout) {
    if(!layout)return;
    present_retry_tick();   // review F-06: bounded re-arm of a transient Present probe failure
    unsigned thread=GetCurrentThreadId();
    if(InterlockedCompareExchange(&first_thread,static_cast<LONG>(thread),0)!=0 && first_thread!=static_cast<LONG>(thread))
        InterlockedIncrement(&other_thread_calls);
    if(dispatch_depth>0 || is_ours(layout)) {   // reentrancy: events raised by our own callbacks/created panes are dropped
        InterlockedIncrement(&nested_dropped);return;
    }
    Live info={};
    info.obj=layout;
    int async=0;
    AcquireSRWLockExclusive(&ui_lock);
    for(unsigned i=0;i<kPendingMax;++i)if(pending[i].obj==layout) {
        info.name_hash=pending[i].hash;strcpy_s(info.name,pending[i].name);async=pending[i].async;pending[i].obj=nullptr;InterlockedDecrement(&pending_count);break;
    }
    if(!info.name[0]) {
        int at=live_find_locked(layout);
        if(at>=0) {info.name_hash=live[at].name_hash;strcpy_s(info.name,live[at].name);}
    }
    ReleaseSRWLockExclusive(&ui_lock);
    info.ktid=read_ktid(layout);
    if(async)InterlockedIncrement(&async_built);else InterlockedIncrement(&sync_built);
    if(destroy_observed())track_live(info);
    DepthGuard guard;
#ifndef NO_RUNTIME_LOG
    if(probe_enabled()) {
        probe_resource(layout,info);
        probe_screen(layout,thread);
    }
#endif
    dispatch(false,info);
}
// Review CR-02 (2026-11-15): layout builds also arrive from a second thread (layout_p4_state other_thread in the thousands per run),
// so created_count / live_count are read only under ui_lock - no unlocked "empty" shortcut.
static void purge_created_for(const void *owner) {   // the owner's table frees the controls made inside it
    AcquireSRWLockExclusive(&ui_lock);
    for(unsigned i=created_count;i>0;--i)
        if(created[i-1].owner==owner && created[i-1].kind!=CK_PANE) {created[i-1]=created[created_count-1];--created_count;}
    // 2026-12-08 officer_filter: a pane attached with svc_attach (930640) is freed by its parent's table, so its own entry goes when the
    // pane itself is destroyed; before, every attached pane stayed in the 256-entry ledger and a later attach found the ledger full.
    for(unsigned i=created_count;i>0;--i)
        if(created[i-1].obj==owner) {created[i-1]=created[created_count-1];--created_count;}
    ReleaseSRWLockExclusive(&ui_lock);
}
static void on_destroyed(Obj layout) {
    if(!layout)return;
    purge_created_for(layout);
    if(InterlockedCompareExchange(&pending_count,0,0)>0) {   // a load note for an object that is dying unbuilt (failed async load) must not name a later object
        AcquireSRWLockExclusive(&ui_lock);
        for(unsigned i=0;i<kPendingMax;++i)if(pending[i].obj==layout) {pending[i].obj=nullptr;InterlockedDecrement(&pending_count);}
        ReleaseSRWLockExclusive(&ui_lock);
    }
    Live info={};bool found=false;
    AcquireSRWLockExclusive(&ui_lock);
    found=live_erase_locked(layout,&info);
    ReleaseSRWLockExclusive(&ui_lock);
#ifndef NO_RUNTIME_LOG
    if(probe_enabled()) {
        probe_forget_screen(layout);
        if(!found)note_destroy_unmatched(layout);
    }
#endif
    if(!found)return;
    InterlockedIncrement(&destroyed_events);
    DepthGuard guard;
    dispatch(true,info);
}
static void __fastcall built_hook(Obj table,Obj layout) {
    COST_SCOPE("layout_built_hook");
#ifdef NO_RUNTIME_LOG
    reinterpret_cast<void (__fastcall *)(Obj,Obj)>(next_built)(table,layout);   // original 92B0A0 (or the next mod in the chain)
    on_built(layout);
#else
    LARGE_INTEGER t0={},t1={},t2={};
    QueryPerformanceCounter(&t0);
    reinterpret_cast<void (__fastcall *)(Obj,Obj)>(next_built)(table,layout);
    QueryPerformanceCounter(&t1);
    on_built(layout);
    QueryPerformanceCounter(&t2);
    if(probe_enabled()) {   // 86E320 hook cost: original 92B0A0 vs our work (recording + probes + callbacks), per call
        LONG64 orig=static_cast<LONG64>(to_ns(t1.QuadPart-t0.QuadPart)),ours=static_cast<LONG64>(to_ns(t2.QuadPart-t1.QuadPart));
        LONG64 n=InterlockedIncrement64(&built_calls);
        InterlockedAdd64(&built_orig_ns,orig);InterlockedAdd64(&built_hook_ns,ours);
        raise_max(&built_orig_max,orig);raise_max(&built_hook_max,ours);
        if(n%64==0) {
            emit("layout_p4_built_cost",static_cast<unsigned>(n),static_cast<unsigned>(built_hook_ns/n),static_cast<unsigned>(built_hook_max));
            emit("layout_p4_orig_cost",static_cast<unsigned>(n),static_cast<unsigned>(built_orig_ns/n),static_cast<unsigned>(built_orig_max));
            emit("layout_p4_counts",static_cast<unsigned>(sync_built),static_cast<unsigned>(async_loads),static_cast<unsigned>(async_built));
            emit("layout_p4_state",static_cast<unsigned>(destroyed_events),static_cast<unsigned>(nested_dropped),
                static_cast<unsigned>(live_count)|(static_cast<unsigned>(other_thread_calls)<<16));
        }
    }
#endif
}
static void __fastcall destroy_hook(Obj self,unsigned long long a,unsigned long long b,unsigned long long c) {
    COST_SCOPE("layout_destroy_hook");
#ifndef NO_RUNTIME_LOG
    LARGE_INTEGER t0={},t1={};
    if(probe_enabled())QueryPerformanceCounter(&t0);
#endif
    on_destroyed(self);
#ifndef NO_RUNTIME_LOG
    if(probe_enabled()) {
        QueryPerformanceCounter(&t1);
        LONG64 ours=static_cast<LONG64>(to_ns(t1.QuadPart-t0.QuadPart));
        LONG64 n=InterlockedIncrement64(&destroy_calls);
        InterlockedAdd64(&destroy_ns,ours);raise_max(&destroy_max,ours);
        if(n%1024==0)emit("layout_p4_destroy_cost",static_cast<unsigned>(n),static_cast<unsigned>(destroy_ns/n),static_cast<unsigned>(destroy_max));
    }
#endif
    reinterpret_cast<void (__fastcall *)(Obj,unsigned long long,unsigned long long,unsigned long long)>(destroy_trampoline)(self,a,b,c);
}
// ---- runtime UI services (only inside an event callback = game UI thread) ----
static bool in_event() {return dispatch_depth>0 || scope_depth>0;}
static void track(void *object,unsigned kind,void *owner) {
    bool full=false;
    AcquireSRWLockExclusive(&ui_lock);
    if(created_count<kCreatedMax) {
        Created &c=created[created_count++];
        c.obj=object;c.kind=kind;c.owner=owner;c.radio=c.icon=false;
        strcpy_s(c.feature,scope_depth>0?scope_owner:"");
    } else full=true;
    ReleaseSRWLockExclusive(&ui_lock);
    static volatile LONG said;
    if(full && InterlockedIncrement(&said)<=8)emit_fail("layout_ui_ledger_full",kCreatedMax,kind,hash32(scope_depth>0?scope_owner:""));
}
static unsigned kind_of(const void *object,void **owner=nullptr) {
    AcquireSRWLockShared(&ui_lock);
    int i=find_created_locked(object);
    unsigned kind=i>=0?created[i].kind:0;
    if(i>=0 && owner)*owner=created[i].owner;
    ReleaseSRWLockShared(&ui_lock);
    return kind;
}
static void raw_destroy(Obj object) {   // scalar deleting destructor, as native code does for layouts it owns
    guarded([&] {reinterpret_cast<void (__fastcall *)(Obj,int)>(vslot(object,0))(object,1);});
}
static void *svc_load_sublayout(void *parent,const char *name,float x,float y) {
    if(!in_event()) {reject("load_sublayout",1);return nullptr;}
    if(!name || !*name || !image)return nullptr;
    Obj pane=nullptr;bool ok=false;
    unsigned long long loaded=0;   // 86E0C0 return value (diagnostic: layout_ui_load_detail)
    bool clean=guarded([&] {
        pane=gf<Obj(__fastcall *)(size_t)>(GA(GA_3F90E0))(0x178);
        if(!pane)return;
        memset(pane,0,0x178);
        gf<Obj(__fastcall *)(Obj)>(GA(GA_866FA0))(pane);
        *reinterpret_cast<Obj *>(pane)=image+GA(GA_1345530);
        gf<Obj(__fastcall *)(Obj)>(GA(GA_92D020))(pane+0x130);
        *reinterpret_cast<Obj *>(pane)=image+GA(GA_13E7F10);
        loaded=gf<unsigned long long(__fastcall *)(Obj,int,int,Obj,const char *,int,unsigned long long)>(GA(GA_870470))(
            pane,to_int(x),to_int(y),static_cast<Obj>(parent),name,0,0);
        // local439 (user 2026-12-08 「위임 설정버튼 눌러도 반응없고 … 설정 버튼 누르니까 게임이 튕겨」): a finished synchronous load clears
        // +0x12C again (vt+0x140 = 8704F0 sets it to 0 once ready; San14Library ui_native 2.3 item 4, the duel gauge saw the same in
        // local284). Loaded = the resource (+0x98) and either +0x12C still set or the node table filled (92D550: table +0x10 > 0).
        ok=rdptr(pane,0x98)!=nullptr && (rd32(pane,0x12C)==1 || rd32(pane+0x130,0x10)>0);
    });
    if(!clean) {emit_fail("layout_ui_fault",1,hash32(name),0);return nullptr;}   // partially built object is leaked on purpose
    if(!pane)return nullptr;
    if(!ok) {
        // triage 10-3: why the load check failed (return value of 86E0C0, dword at +0x12C, bit0 = +0x98 set, bit1 = +0x90 set).
        emit("layout_ui_load_detail",static_cast<unsigned>(loaded),rd32(pane,0x12C),(rdptr(pane,0x98)?1u:0u)|(rdptr(pane,0x90)?2u:0u));
        // 870470 has already registered the pane with its parent (vt+0xD8; UI_ADD_GUIDE G2): destroying it here left the parent a freed
        // child and the next main-screen update crashed in 875752 (local438). Keep it hidden and tracked; ui_release removes it with the
        // original sequence at the owner's leave.
        guarded([&] {gf<void(__fastcall *)(Obj,int)>(GA(GA_876580))(pane,0);});
        track(pane,CK_PANE,parent);
        emit_fail("layout_ui_load_failed",hash32(name),0,0);return nullptr;
    }
    track(pane,CK_PANE,parent);
    return pane;
}
static int svc_attach(void *parent,int node,void *child) {
    if(!in_event()) {reject("attach",1);return -1;}
    if(!parent || !child || node<0 || !game_object(parent) || kind_of(child)!=CK_PANE)return -1;
    Obj table=static_cast<Obj>(parent)+0x130;
    if(node>=static_cast<int>(rd32(table,0x10)))return -1;
    bool ok=false;
    if(!guarded([&] {
        gf<void(__fastcall *)(Obj,int,Obj,int,int,int)>(GA(GA_930640))(table,node,static_cast<Obj>(child),8,1,0);
        ok=gf<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(table,node)==child;
    }))return -1;
    if(ok) {
        AcquireSRWLockExclusive(&ui_lock);
        int i=find_created_locked(child);
        if(i>=0)created[i].owner=parent;
        ReleaseSRWLockExclusive(&ui_lock);
    }
    return ok?0:-1;
}
static void *svc_clone_control(void *layout,int node,int style,int kind) {
    if(!in_event()) {reject("clone_control",1);return nullptr;}
    if(!layout || node<0 || !game_object(layout))return nullptr;
    Obj table=static_cast<Obj>(layout)+0x130;
    Obj nodes=rdptr(table,8);
    // 92E430 only builds a control from a node whose scene element is still unbound (it clears table[1][node] afterwards).
    if(node>=static_cast<int>(rd32(table,0x10)) || !nodes || !rdptr(nodes,static_cast<unsigned>(node)*8)) {
        emit("layout_ui_clone_unavailable",static_cast<unsigned>(node),nodes?1u:0u,0);return nullptr;
    }
    Obj control=nullptr;
    if(!guarded([&] {control=gf<Obj(__fastcall *)(Obj,int,int,int,int,int)>(GA(GA_9309C0))(table,node,style,kind,1,0);})) {
        emit_fail("layout_ui_fault",2,static_cast<unsigned>(node),0);return nullptr;
    }
    if(control) {
        track(control,CK_BUTTON,layout);
        if(kind==1) {AcquireSRWLockExclusive(&ui_lock);int i=find_created_locked(control);if(i>=0)created[i].radio=true;ReleaseSRWLockExclusive(&ui_lock);}
    }
    return control;
}
// 887300 at 88747C..88758D (망원경) and 8876F5 (its golden rim). 9309C0 builds the same class (84D9D0, kind 2) but only with a skin of the style
// table, none of which carries an icon; the skin of this row (84CE80) is made by its owner alone. The button owns the skin, the layout the button.
static void *svc_ui_icon_toggle(void *layout,int node,int icon) {
    if(!in_event() || scope_depth<=0) {reject("ui_icon_toggle",1);return nullptr;}
    if(!layout || node<0 || icon<0 || !image || !game_object(layout))return nullptr;
    Obj table=static_cast<Obj>(layout)+0x130,nodes=rdptr(table,8);
    if(node>=static_cast<int>(rd32(table,0x10)) || !nodes || !rdptr(nodes,static_cast<unsigned>(node)*8)) {
        emit("layout_ui_icon_unavailable",static_cast<unsigned>(node),nodes?1u:0u,0);return nullptr;
    }
    Obj button=nullptr;bool ok=false;
    const bool clean=guarded([&] {
        Obj skin=gf<Obj(__fastcall *)(size_t)>(GA(GA_3F90E0))(0x10);if(!skin)return;
        skin=gf<Obj(__fastcall *)(Obj)>(GA(GA_84CE80))(skin);
        button=gf<Obj(__fastcall *)(size_t)>(GA(GA_3F90E0))(0x1A0);if(!button)return;
        button=gf<Obj(__fastcall *)(Obj)>(GA(GA_84D9D0))(button);
        reinterpret_cast<void(__fastcall *)(Obj,int,int,Obj,Obj,unsigned long long,unsigned long long)>(vslot(button,0x1A0))(button,0,0,static_cast<Obj>(layout),skin,0,0);
        reinterpret_cast<void(__fastcall *)(Obj,int)>(vslot(button,0x200))(button,icon);
        gf<void(__fastcall *)(Obj,int,Obj,int,int,int)>(GA(GA_930640))(table,node,button,4,1,0);
        ok=gf<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(table,node)==button;
    });
    if(!clean || !button || !ok) {emit_fail("layout_ui_fault",8,static_cast<unsigned>(node),(clean?1u:0u)|(button?2u:0u));return nullptr;}   // left as it is: half a button is never freed
    track(button,CK_BUTTON,layout);
    AcquireSRWLockExclusive(&ui_lock);const int i=find_created_locked(button);if(i>=0)created[i].icon=true;ReleaseSRWLockExclusive(&ui_lock);
    return button;
}
static int svc_ui_icon_mark(void *button,int on) {
    if(!in_event() || scope_depth<=0 || !button)return -1;
    AcquireSRWLockShared(&ui_lock);
    const int i=find_created_locked(button);const bool ours=i>=0 && created[i].icon && !strcmp(created[i].feature,scope_owner);
    ReleaseSRWLockShared(&ui_lock);
    Obj skin=ours?rdptr(static_cast<Obj>(button),0x188):nullptr;if(!skin)return -1;
    return guarded([&] {gf<void(__fastcall *)(Obj,Obj,int)>(GA(GA_85D290))(skin,static_cast<Obj>(button),on?1:0);})?0:-1;
}
static void *svc_create_label(void *parent,int node) {
    if(!in_event()) {reject("create_label",1);return nullptr;}
    if(!parent || node<0 || !game_object(parent))return nullptr;
    Obj table=static_cast<Obj>(parent)+0x130;
    Obj nodes=rdptr(table,8);
    Obj node_ptr=node<static_cast<int>(rd32(table,0x10)) && nodes?rdptr(nodes,static_cast<unsigned>(node)*8):nullptr;
    if(!node_ptr) {emit("layout_ui_label_unavailable",static_cast<unsigned>(node),0,0);return nullptr;}
    Obj label=nullptr;bool ok=false;
    bool clean=guarded([&] {
        // same sequence as the native 1A0A40 label loop: 3F6BC0(0x188), 84B150, geometry from the node, vt+0x138, 92E0B0 (kind 0xC)
        label=gf<Obj(__fastcall *)(size_t)>(GA(GA_3F90E0))(0x188);
        if(!label)return;
        label=gf<Obj(__fastcall *)(Obj)>(GA(GA_84D4B0))(label);
        if(!label)return;
        unsigned long long position=gf<unsigned long long(__fastcall *)(Obj)>(GA(GA_92F1B0))(node_ptr);
        unsigned long long size=gf<unsigned long long(__fastcall *)(Obj)>(GA(GA_92F4F0))(node_ptr);
        reinterpret_cast<void(__fastcall *)(Obj,int,int,int,int,Obj,int)>(vslot(label,0x138))(
            label,static_cast<int>(position&0xFFFFFFFFu),static_cast<int>(size>>32),static_cast<int>(size&0xFFFFFFFFu),
            static_cast<int>(size>>32),static_cast<Obj>(parent),0);
        gf<void(__fastcall *)(Obj,int,Obj,int,int,int)>(GA(GA_930640))(table,node,label,0xC,1,0);
        ok=gf<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(table,node)==label;
    });
    if(!clean) {emit_fail("layout_ui_fault",3,static_cast<unsigned>(node),0);return nullptr;}
    if(!label)return nullptr;
    if(!ok) {raw_destroy(label);return nullptr;}   // never attached: no table owns it
    track(label,CK_LABEL,parent);
    return label;
}
static int svc_set_text(void *control,const wchar_t *text) {
    if(!in_event()) {reject("set_text",1);return -1;}
    if(!control || !text)return -1;
    unsigned kind=kind_of(control);
    if(kind!=CK_BUTTON && kind!=CK_LABEL)return -1;   // only controls we made
    bool ok=guarded([&] {
        if(kind==CK_BUTTON)reinterpret_cast<void(__fastcall *)(Obj,const wchar_t *)>(vslot(static_cast<Obj>(control),0x1D8))(static_cast<Obj>(control),text);
        else gf<void(__fastcall *)(Obj,const wchar_t *)>(GA(GA_85ED10))(static_cast<Obj>(control),text);
    });
    return ok?0:-1;
}
static int svc_set_visible(void *control,int on) {
    if(!in_event()) {reject("set_visible",1);return -1;}
    if(!control || !game_object(control))return -1;
    return guarded([&] {gf<void(__fastcall *)(Obj,int)>(GA(GA_876580))(static_cast<Obj>(control),on?1:0);})?0:-1;
}
static int svc_set_position(void *control,int x,int y) {
    if(!in_event()) {reject("set_position",1);return -1;}
    if(!control || !game_object(control))return -1;
    return guarded([&] {reinterpret_cast<void(__fastcall *)(Obj,int,int)>(vslot(static_cast<Obj>(control),0x78))(static_cast<Obj>(control),x,y);})?0:-1;
}
static int svc_get_position(void *control,int *x,int *y) {
    if(!control || !x || !y || !game_object(control))return -1;
    *x=static_cast<int>(rd32(control,0x20));*y=static_cast<int>(rd32(control,0x24));return 0;
}
// std::function-style callable as the game lays it out (vtable: copy, move, call, type, delete, get; storage 0x38 bytes)
struct ClickCallable {void **vtable;void (*callback)(void *,void *);void *ctx;};
static void *__fastcall click_copy(ClickCallable *self,ClickCallable *where) {COST_SCOPE("layout_click_copy");if(where)*where=*self;return where;}
static void __fastcall click_call(ClickCallable *self,Obj *arg) {COST_SCOPE("layout_click_call");self->callback(arg?*arg:nullptr,self->ctx);}
static void *__fastcall click_type(ClickCallable *) {COST_SCOPE("layout_click_type");return nullptr;}
static void __fastcall click_delete(ClickCallable *self,bool heap) {COST_SCOPE("layout_click_delete");if(heap)gf<void(__fastcall *)(void *)>(GA(GA_3F9170))(self);}
static void *__fastcall click_get(ClickCallable *self) {COST_SCOPE("layout_click_get");return &self->callback;}
static void *click_vtable[6]={reinterpret_cast<void *>(&click_copy),reinterpret_cast<void *>(&click_copy),reinterpret_cast<void *>(&click_call),
    reinterpret_cast<void *>(&click_type),reinterpret_cast<void *>(&click_delete),reinterpret_cast<void *>(&click_get)};
static int svc_bind_click(void *control,void (*cb)(void *,void *),void *ctx) {
    if(!in_event()) {reject("bind_click",1);return -1;}
    if(!control || !cb || kind_of(control)!=CK_BUTTON)return -1;
    alignas(16) unsigned char local[0x40]={};
    auto *callable=reinterpret_cast<ClickCallable *>(local);
    callable->vtable=click_vtable;callable->callback=cb;callable->ctx=ctx;
    *reinterpret_cast<void **>(local+0x38)=local;
    Obj button=static_cast<Obj>(control);
    return guarded([&] {
        *reinterpret_cast<unsigned *>(button+0x84)=1;   // 92E430 already stored the node id at +0x80
        gf<void(__fastcall *)(Obj,int,void *)>(GA(GA_1A4FB0))(button,0x7FFFFFFE,local);   // copies, then destroys local
    })?0:-1;
}
static void ctl_forget(void *pane);   // local288 ui_pane_scale control bases (below)
static int svc_destroy(void *object) {
    if(!object)return LAYOUT_DESTROY_REJECTED;
    void *owner=nullptr;
    unsigned kind=kind_of(object,&owner);
    if(!kind)return LAYOUT_DESTROY_REJECTED;                       // not created by us: never touch it
    if(!in_event()) {reject("destroy",1);return LAYOUT_DESTROY_REJECTED;}
    if(kind==CK_PANE) {
        // children (controls in its table) first, newest first; the pane's own destructor frees them, then the pane goes
        AcquireSRWLockExclusive(&ui_lock);
        for(unsigned i=created_count;i>0;--i)
            if(created[i-1].owner==object) {created[i-1]=created[created_count-1];--created_count;}
        int self=find_created_locked(object);
        if(self>=0) {created[self]=created[created_count-1];--created_count;}
        ReleaseSRWLockExclusive(&ui_lock);
        ctl_forget(object);
        raw_destroy(static_cast<Obj>(object));
        return LAYOUT_DESTROY_DONE;
    }
    // controls registered in an owner's table are freed with that table: hide now, forget when the owner dies
    guarded([&] {gf<void(__fastcall *)(Obj,int)>(GA(GA_876580))(static_cast<Obj>(object),0);});
    return LAYOUT_DESTROY_DEFERRED;
}
// ---- UI ownership for published features (user 2026-11-07: the Layout DLL owns every UI entry point of a mod feature) ----
// The feature module keeps behaviour only (what a click does, labels, data). It brackets its UI calls with ui_begin(owner)/ui_end():
// ui_begin succeeds only while the owner's registry hooks are installed/chained, so an unchecked, refused or unpublished feature
// never gets a UI object and the original screen stays intact. Everything created inside a scope is tagged with the owner;
// ui_release(owner,next) removes it with the original destroy sequence (vt+0x40, vt+0x28, scalar deleting destructor).
static int svc_ui_begin(const char *owner) {
    if(!owner || !*owner || !image || strlen(owner)>=sizeof(scope_owner))return 0;
    present_retry_tick();   // second driver of the Present retry, for a game where another mod holds the built event's call site
    if(scope_depth>0) {if(strcmp(owner,scope_owner))return 0;++scope_depth;return 1;}   // nested scope of the same owner
    const int state=api_hook_owner_state(owner);
    if(state!=LAYOUT_STATE_INSTALLED && state!=LAYOUT_STATE_CHAINED) {fail_note::add("layout_hook_missing","owner=%s state=%d",owner,state);reject("ui_begin",static_cast<unsigned>(state));return 0;}
    strcpy_s(scope_owner,owner);scope_depth=1;return 1;
}
static void svc_ui_end() {if(scope_depth>0 && --scope_depth==0)scope_owner[0]=0;}
static void *svc_ui_create_window(void *parent,int x,int y,int w,int h,const void *desc,int count) {
    if(!in_event() || scope_depth<=0 || !desc || count<=0 || count>=256 || !image)return nullptr;
    if(parent && !game_object(parent))return nullptr;
    Obj pane=nullptr;bool ok=false;
    bool clean=guarded([&] {
        // same assembly as the original sub-panes (6F3DC0): allocate 0x178, 866FA0, vt 1345530 -> table ctor -> final vt, then 870410.
        pane=gf<Obj(__fastcall *)(size_t)>(GA(GA_3F90E0))(0x178);
        if(!pane)return;
        memset(pane,0,0x178);
        gf<Obj(__fastcall *)(Obj)>(GA(GA_866FA0))(pane);
        *reinterpret_cast<Obj *>(pane)=image+GA(GA_1345530);
        gf<Obj(__fastcall *)(Obj)>(GA(GA_92D020))(pane+0x130);
        *reinterpret_cast<Obj *>(pane)=image+GA(GA_13E7F10);
        gf<unsigned long long(__fastcall *)(Obj,int,int,int,int,Obj,const void *,int)>(GA(GA_870410))(pane,x,y,w,h,static_cast<Obj>(parent),desc,count);
        ok=rd32(pane+0x130,0x10)==static_cast<unsigned>(count);
    });
    if(!clean) {emit_fail("layout_ui_fault",4,static_cast<unsigned>(count),0);return nullptr;}   // partially built pane is leaked on purpose
    if(!pane)return nullptr;
    if(!ok) {emit_fail("layout_ui_window_failed",static_cast<unsigned>(count),rd32(pane+0x130,0x10),0);return nullptr;}
    track(pane,CK_PANE,parent);
    return pane;
}
// vt+0x38 = 869210: registers the layout with the UI manager's layer lists (92D3B0/92D330 on its table, 869120). Every original
// construction (7DDD00 enter, 6F3DC0) calls it once the controls exist; without it the pane is neither drawn nor updated.
static int svc_ui_activate(void *pane) {
    if(!in_event() || scope_depth<=0 || kind_of(pane)!=CK_PANE)return -1;
    return guarded([&] {reinterpret_cast<void(__fastcall *)(Obj)>(vslot(static_cast<Obj>(pane),0x38))(static_cast<Obj>(pane));})?0:-1;
}
static void *svc_ui_node(void *layout,int node) {   // read-only lookup, allowed without a scope (idle-frame checks)
    if(!layout || node<0 || !game_object(layout))return nullptr;
    Obj table=static_cast<Obj>(layout)+0x130;
    if(node>=static_cast<int>(rd32(table,0x10)))return nullptr;
    Obj control=nullptr;
    if(!guarded([&] {control=gf<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(table,node);}))return nullptr;
    return control;
}
static int svc_ui_set_node_text(void *layout,int node,const wchar_t *text) {
    if(!in_event() || !layout || !text || node<0 || !game_object(layout))return -1;
    Obj table=static_cast<Obj>(layout)+0x130;
    if(node>=static_cast<int>(rd32(table,0x10)))return -1;
    return guarded([&] {gf<void(__fastcall *)(Obj,int,const wchar_t *,int)>(GA(GA_9332B0))(table,node,text,1);})?0:-1;
}
static int svc_ui_set_node_visible(void *layout,int node,int on) {
    if(!in_event() || !layout || node<0 || !game_object(layout))return -1;
    Obj table=static_cast<Obj>(layout)+0x130;
    if(node>=static_cast<int>(rd32(table,0x10)))return -1;
    return guarded([&] {gf<void(__fastcall *)(Obj,unsigned,int)>(GA(GA_931DA0))(table,static_cast<unsigned>(node),on?1:0);})?0:-1;
}
static int svc_ui_select(void *radio,int on) {
    if(!in_event() || !radio)return -1;
    bool is_radio=false;
    AcquireSRWLockShared(&ui_lock);
    int i=find_created_locked(radio);
    if(i>=0)is_radio=created[i].radio;
    ReleaseSRWLockShared(&ui_lock);
    if(!is_radio)return -1;   // 85AD20 writes +0x198, only radios (kind 1) have that field
    return guarded([&] {gf<void(__fastcall *)(Obj,int)>(GA(GA_85D050))(static_cast<Obj>(radio),on?1:0);})?0:-1;
}
// Visibility/alpha of `own` follow `source` (86F250 needs both low bits; native_ccz_title.inl sync).
static int svc_ui_sync_visibility(void *own,void *source) {
    if(!in_event() || !own || !source || !game_object(own) || !game_object(source))return -1;
    return guarded([&] {
        Obj o=static_cast<Obj>(own),s=static_cast<Obj>(source);
        const unsigned before=rd32(o,0x40),after=(before&~0xBu)|(rd32(s,0x40)&0xBu);
        if(before!=after) {
            *reinterpret_cast<unsigned *>(o+0x40)=after;
            gf<void(__fastcall *)(Obj,int)>(GA(GA_875720))(o,1);
        }
        if(rd32(o,0x30)!=rd32(s,0x30))gf<void(__fastcall *)(Obj,int)>(GA(GA_875800))(o,static_cast<int>(rd32(s,0x30)));
    })?0:-1;
}
// Disabled look of a control made by a scope (user 2026-11-07, tactic priority: the remember toggle is not usable without an officer).
// Original mechanism (0086.c 860830 = CCmnButton / CCmnRadioButton vtable slot 2, the per-frame update; 0085.c 85CE40/85CF70 set the same bit on
// composite widgets): a widget is enabled while input flag +0x40 bit 4 is set. The button update 860830 reads it every frame; with the bit
// clear it calls vt+0x1C0(button, 4 / 5 / 6) = the disabled states (disable / disable+focus / disable+selected), i.e. the original greyed
// look, and the mouse press handler 873260 (requires the bit) does nothing. So only that bit is changed: no own dimming, no own skin.
static int svc_ui_enable(void *control,int on) {
    if(!in_event() || scope_depth<=0 || !control || !game_object(control))return -1;
    Obj o=static_cast<Obj>(control);
    AcquireSRWLockExclusive(&ui_lock);
    const int i=find_created_locked(control);
    const bool ours=i>=0 && created[i].kind==CK_BUTTON;
    ReleaseSRWLockExclusive(&ui_lock);
    if(!ours)return -1;
    const bool done=guarded([&] {
        unsigned *flags=reinterpret_cast<unsigned *>(o+0x40);
        *flags=on?(*flags|4u):(*flags&~4u);
    });
    emit("layout_ui_enable",on?1u:0u,done?1u:0u,rd32(o,0x40));
    return done?0:-1;
}
// Mouse-over balloon for the owner (same CSimpleBalloonLayout assembly and show sequence as native_trait_hover.inl make_tip/show_impl:
// 3F6BC0(0x180), 864C50, 92AB70, vt 139C540, 89C320, vt+0xC8, 8A18C0(0xFF), vt+0x70(6); show = 8A2140 text, vt+0x38 once, 8A5D60 with the
// offset block, vt+0xC8(1)). One balloon per process, owned by the scope owner, destroyed by svc_ui_release.
struct TipState {Obj tip;bool registered,failed;wchar_t text[1024];char owner[24];};
static TipState tip_state;
static void tip_hide() {
    if(tip_state.tip)guarded([&] {reinterpret_cast<void(__fastcall *)(Obj,int)>(vslot(tip_state.tip,0xC8))(tip_state.tip,0);});
    tip_state.text[0]=0;
}
static bool tip_make() {
    if(tip_state.tip)return true;
    if(tip_state.failed)return false;
    Obj tip=nullptr;bool ok=false;
    const bool clean=guarded([&] {
        tip=gf<Obj(__fastcall *)(size_t)>(GA(GA_3F90E0))(0x180);
        if(!tip)return;
        gf<Obj(__fastcall *)(Obj)>(GA(GA_866FA0))(tip);
        gf<void(__fastcall *)(Obj)>(GA(GA_92D020))(tip+0x130);
        *reinterpret_cast<Obj *>(tip)=image+GA(GA_139F580);
        *reinterpret_cast<Obj *>(tip+0x178)=nullptr;
        tip_state.tip=tip;
        gf<void(__fastcall *)(Obj,Obj)>(GA(GA_89E550))(tip,nullptr);
        reinterpret_cast<void(__fastcall *)(Obj,int)>(vslot(tip,0xC8))(tip,0);
        if(rdptr(tip,0x138)) {
            tip[0x40]|=8;
            gf<void(__fastcall *)(Obj,int)>(GA(GA_8A3AC0))(tip,0xFF);
            reinterpret_cast<void(__fastcall *)(Obj,int)>(vslot(tip,0x70))(tip,6);
            ok=true;
        }
    });
    emit("layout_ui_tip_built",clean&&ok?1u:0u,tip?1u:0u,0);
    if(!clean || !ok) {tip_state.failed=true;return false;}
    tip_state.registered=false;
    return true;
}
static int svc_ui_tooltip(const wchar_t *text) {
    if(!in_event() || scope_depth<=0 || !image)return -1;
    if(!text || !*text) {tip_hide();return 0;}
    if(!tip_make())return -1;
    strcpy_s(tip_state.owner,scope_owner);
    Obj tip=tip_state.tip;
    const bool changed=wcsncmp(tip_state.text,text,1023)!=0;
    const bool ok=guarded([&] {
        if(changed) {
            gf<void(__fastcall *)(Obj,const wchar_t *)>(GA(GA_8A4380))(tip,text);
            wcsncpy_s(tip_state.text,text,_TRUNCATE);
        }
        if(!tip_state.registered) {reinterpret_cast<void(__fastcall *)(Obj)>(vslot(tip,0x38))(tip);tip_state.registered=true;}
        alignas(16) unsigned char m[0x40]={};
        *reinterpret_cast<Obj *>(m+0x10)=tip;
        *reinterpret_cast<int *>(m+0x38)=20;*reinterpret_cast<int *>(m+0x3C)=20;
        gf<void(__fastcall *)(void *)>(GA(GA_8A7F60))(m);
        reinterpret_cast<void(__fastcall *)(Obj,int)>(vslot(tip,0xC8))(tip,1);
    });
    return ok?0:-1;
}
// ui_release: the balloon goes first, with the same destroy sequence as trait_hover release_impl (hide, vt+0x40, vt+0x28(obj,next), vt[0](obj,1)).
static void tip_release(const char *owner,void *next) {
    if(!tip_state.tip || strcmp(tip_state.owner,owner))return;
    Obj tip=tip_state.tip;
    guarded([&] {
        reinterpret_cast<void(__fastcall *)(Obj,int)>(vslot(tip,0xC8))(tip,0);
        if(tip_state.registered)reinterpret_cast<void(__fastcall *)(Obj)>(vslot(tip,0x40))(tip);
        reinterpret_cast<void(__fastcall *)(Obj,Obj)>(vslot(tip,0x28))(tip,static_cast<Obj>(next));
        reinterpret_cast<void(__fastcall *)(Obj,int)>(vslot(tip,0))(tip,1);
    });
    emit("layout_ui_tip_released",0,0,0);
    memset(&tip_state,0,sizeof(tip_state));
}
// Original teardown of a layout owned by its creator (7DC200 leave, 933BA0): vt+0x40 (unregister from the UI manager, 86BBD0),
// vt+0x28(obj,next) (table controls, own detach from the parent through parent vt+0xE0, 87A690) then vt[0](obj,1) (428DE0, frees 0x178).
// `next` is the second argument of the screen's leave. Returns the number of panes released.
// Row cells (ui_cells, below): the text nodes made inside each owner's buttons; forgotten with the owner's controls.
struct CellSet {void *control;char feature[24];unsigned count;Obj node[12];};
static CellSet cell_sets[64];
static void cells_forget_locked(const char *owner) {for(CellSet &c:cell_sets)if(c.control && !strcmp(c.feature,owner))c=CellSet{};}
static int svc_ui_release(const char *owner,void *next) {
    if(!owner || !in_event() || scope_depth<=0 || strcmp(owner,scope_owner))return -1;
    tip_release(owner,next);
    void *panes[32];unsigned n=0;
    AcquireSRWLockExclusive(&ui_lock);
    for(unsigned i=created_count;i>0 && n<32;--i)
        if(created[i-1].kind==CK_PANE && !strcmp(created[i-1].feature,owner))panes[n++]=created[i-1].obj;
    // forget everything the owner made inside scopes (panes, their controls, the footer button of the screen that is about to be destroyed)
    for(unsigned i=created_count;i>0;--i)
        if(!strcmp(created[i-1].feature,owner)) {created[i-1]=created[created_count-1];--created_count;}
    cells_forget_locked(owner);   // row cells (ui_cells) die with their buttons
    ReleaseSRWLockExclusive(&ui_lock);
    int done=0;
    for(unsigned k=n;k>0;--k) {   // newest first
        Obj p=static_cast<Obj>(panes[k-1]);
        ctl_forget(p);
        if(guarded([&] {
            reinterpret_cast<void(__fastcall *)(Obj)>(vslot(p,0x40))(p);
            reinterpret_cast<void(__fastcall *)(Obj,Obj)>(vslot(p,0x28))(p,static_cast<Obj>(next));
            reinterpret_cast<void(__fastcall *)(Obj,int)>(vslot(p,0))(p,1);
        }))++done;
        else emit_fail("layout_ui_fault",5,0,0);
    }
    if(n)emit("layout_ui_released",n,static_cast<unsigned>(done),hash32(owner));
    return done;
}
// local283 multi-duel bar (layout_api.h ui_duel_gauge). Same assembly as the talk page init 80B220 (allocate 0x1D8, ctor 804B90 = vtable
// 1463548 and the round-pip node ids, 809110(gauge, cell A, cell B)); 809110 loads its layout through 870470 with x = y = 0 and no parent.
// The load check is +0x98 set plus the gauge's node count (right group up to node 0x37). local284: not +0x12C == 1 (svc_load_sublayout's
// check): 86E920 sets it to 1 and then calls vt+0x140, and the local283 play saw +0x12C 0 with all 60 nodes and +0x98 present
// (layout_ui_gauge_failed 0 / 60 / 1); 80B220 never reads it. The layout_ui_gauge log carries it. Then
// vt+0x78(x, y) = 876AD0 -> vt+0x80 position, vt+0xC8(0) hidden (the caller follows the original gauge with ui_sync_visibility) and
// vt+0x38 = 869210 (UI manager layers). Tagged with the scope owner like ui_create_window panes.
static void *svc_ui_duel_gauge(void *cell_a,void *cell_b,int x,int y) {
    if(!in_event() || scope_depth<=0 || !cell_a || !cell_b || !image)return nullptr;
    Obj gauge=nullptr;bool ok=false;
    const bool clean=guarded([&] {
        gauge=gf<Obj(__fastcall *)(size_t)>(GA(GA_3F90E0))(0x1D8);
        if(!gauge)return;
        memset(gauge,0,0x1D8);
        gf<Obj(__fastcall *)(Obj)>(GA(GA_804B90))(gauge);
        gf<void(__fastcall *)(Obj,void *,void *)>(GA(GA_809110))(gauge,cell_a,cell_b);
        ok=rdptr(gauge,0x98)!=nullptr && rd32(gauge+0x130,0x10)>=0x38;
    });
    if(!clean) {emit_fail("layout_ui_fault",6,0,0);return nullptr;}   // partially built gauge is leaked on purpose
    if(!gauge)return nullptr;
    if(!ok) {
        emit_fail("layout_ui_gauge_failed",rd32(gauge,0x12C),rd32(gauge+0x130,0x10),rdptr(gauge,0x98)?1u:0u);
        raw_destroy(gauge);return nullptr;
    }
    const bool shown=guarded([&] {
        reinterpret_cast<void(__fastcall *)(Obj,int,int)>(vslot(gauge,0x78))(gauge,x,y);
        reinterpret_cast<void(__fastcall *)(Obj,int)>(vslot(gauge,0xC8))(gauge,0);
        reinterpret_cast<void(__fastcall *)(Obj)>(vslot(gauge,0x38))(gauge);
    });
    if(!shown) {emit_fail("layout_ui_fault",7,0,0);return nullptr;}   // registration state unknown: leaked rather than freed while listed
    track(gauge,CK_PANE,nullptr);
    emit("layout_ui_gauge",static_cast<unsigned>(x)|(static_cast<unsigned>(y)<<16),rd32(gauge+0x130,0x10)|(rd32(gauge,0x12C)<<16),hash32(scope_owner));
    return gauge;
}
// local285 multi-duel half bars (layout_api.h ui_pane_scale). A layout pane has no original scale setter: position (+0x20, vt+0x78 ->
// 8769B0), size (+0x28) and alpha (+0x30) are integers. 8769B0 applies a position only through vt+0xE8 = 877220 when the scene root
// pane +0xA0 is set (870700 = vt+0xC0 sets it lazily: AD4540 cast of *(+0x98)+0x10); 877220 writes the translation (row 3, +0x30 /
// +0x34 / +0x38) of the root's local matrix behind +0xE8 and sets +0x104 bit 0x10.
// local286: local285 wrote the scale diagonal of that matrix with bit 0x10 only. The root shrank, but the node update ACA4F0 moves the
// children by translation only on 0x10, so they stayed at full size. Now the scale goes where the original scale setters put it
// (85E9B0 / 843DC0 on the control's node, which vt+0x108 resolves to this root): node +0xF4 / +0xF8 = scale, +0x104 &= ~4, |= 0x20000.
// ACA4F0 first calls ACA370, which rebuilds the local matrix behind +0xE8 from +0x90 and +0xF4 / +0xF8 (keeping the translation)
// while bit 4 is clear; 0x20000 makes the children recompute their world matrices and their accumulated scale +0xFC = parent +0xFC *
// own +0xF4. The pane shrinks toward the root's origin (its top-left corner).
// local287: the local286 play wrote 0.6 but the root's matrix stayed 1.0 for 240 frames: the copies were hidden (they follow the
// original gauge, hidden through the intro and the charge) and a hidden pane's nodes are not updated, so the bar gave up one second
// before the rounds. Now every call runs the node update itself, vt+0x180(node, 0, 0) (ACA4F0, parents first: the call 92F050 makes
// before it reads a position), on the root and on one direct child (a control whose node, vt+0x108, has the root at +0xD0), so the
// scale is applied and checked whether the pane is shown or not. Result 1 written this call, 2 applied (that child's +0xFC = scale *
// its +0xF4, or with no such child the root's rebuilt local m[0] = scale), 6 written but not applied after the update, -1 refused (no
// root yet, no matrix, not ours). layout_ui_scale (when a pane's result changes, up to 64 per process): army result (1, 2, 3 no
// root, 4 no matrix, 6) | scale * 1000 << 8 | child seen << 24, value root +0xF4 * 1000 before | root local m[0] * 1000 after the
// update << 16, hex the child's +0xFC * 1000 after its update | translation x << 16 (whole units).
struct ScaleSeen {void *pane;unsigned why;};
static ScaleSeen scale_seen[4];   // the last result of the last few panes (only the game thread calls in here: in_event)
static unsigned scale_logs,scale_next;
static bool scale_changed(void *pane,unsigned why) {
    for(ScaleSeen &e:scale_seen)if(e.pane==pane) {const bool changed=e.why!=why;e.why=why;return changed;}
    scale_seen[scale_next++&3]={pane,why};
    return true;
}
static bool own_pane(void *pane) {   // a pane the open scope's owner made
    if(!pane || !game_object(pane))return false;
    AcquireSRWLockShared(&ui_lock);
    const int i=find_created_locked(pane);
    const bool ours=i>=0 && created[i].kind==CK_PANE && !strcmp(created[i].feature,scope_owner);
    ReleaseSRWLockShared(&ui_lock);
    return ours;
}
static float rdflt(const void *base,unsigned off) {float v=0;copy_safe(&v,static_cast<const Bytes *>(base)+off,sizeof(v));return v;}
// local287: a control's scene node is vt+0x108 (00F3E0 = +0xA0 for layout elements, the getter 85E9B0 / 843DC0 call); the control
// itself has its integer position / size at +0x20 / +0x28, not the node fields. Call inside guarded().
static Obj node_of(Obj control) {
    if(!game_object(control))return nullptr;
    void *get=vslot(control,0x108);
    Obj node=get?reinterpret_cast<Obj(__fastcall *)(Obj)>(get)(control):nullptr;
    return game_object(node)?node:nullptr;
}
static void node_update(Obj node) {   // vt+0x180(node, 0, 0) = ACA4F0: parents first, then ACA370 and the world matrix
    void *update=vslot(node,0x180);
    if(update)reinterpret_cast<int(__fastcall *)(Obj,long long,char)>(update)(node,0,0);
}
// local288: controls are layout elements of their own (each loads its own scene, root +0xA0: 86E590 / 871B70). 877220 places a
// control's root from the sum of the integer positions +0x20 up the element chain (+8) plus the 92EDB0 alignment term, never from the
// pane's matrix, and 930640 anchored each one at the build (control vt+0x80 with the pane-relative offset of its table node, whose
// table+8 entry it then clears). So the pane root's scale left the faces, the 닫기 button and the emblem at full size at their
// full-size offsets (local287 play: 만총's face at 768 + its unscaled x, off screen). Every call now also scales each control of the
// pane's table whose parent element (+8) is the pane: its root the 85E9B0 way (+0xF4 / +0xF8 = scale, +0x104 &= ~4, |= 0x20000), its
// size +0x28 = base * scale (85E9B0 multiplies it; here from the base so repeated calls do not shrink it again) and its position =
// base * scale through vt+0x78 (876AD0 -> vt+0x80 = 8769B0: writes +0x20, repositions the control's own child elements through
// 879630 and re-runs 877220, whose alignment term uses the new own scale: scale first, then position). The pane shrinks toward its
// top-left corner (local287 log: root translation x -960 at pane x 0), so pane offset * scale keeps each control on its bar. Base =
// +0x20 / +0x28 the first time the control is seen (side table, forgotten with the pane), so scale 1 puts everything back. 8269A0 (the
// gauge refresh) does not re-anchor controls (it calls no position setter).
struct CtlBase {void *pane;Obj control;int x,y,w,h;};
static CtlBase ctl_base[64];
static unsigned ctl_count,ctl_logs;
static void ctl_forget(void *pane) {   // the pane is destroyed or released (only the game thread: in_event)
    for(unsigned i=ctl_count;i>0;--i)if(ctl_base[i-1].pane==pane)ctl_base[i-1]=ctl_base[--ctl_count];
}
static CtlBase *ctl_find(void *pane,Obj control) {   // call inside guarded()
    for(unsigned i=0;i<ctl_count;++i)if(ctl_base[i].pane==pane && ctl_base[i].control==control)return &ctl_base[i];
    if(ctl_count>=64) {   // panes freed without a release: drop the bases of panes no longer tracked
        AcquireSRWLockShared(&ui_lock);
        for(unsigned i=ctl_count;i>0;--i)if(find_created_locked(ctl_base[i-1].pane)<0)ctl_base[i-1]=ctl_base[--ctl_count];
        ReleaseSRWLockShared(&ui_lock);
        if(ctl_count>=64)return nullptr;
    }
    CtlBase &b=ctl_base[ctl_count++];
    const int *pos=reinterpret_cast<const int *>(control+0x20),*size=reinterpret_cast<const int *>(control+0x28);
    b={pane,control,pos[0],pos[1],size[0],size[1]};
    return &b;
}
// local288 face check (a face control: table kind 0xB / 0xD, class 84D140, itself a pane with its own table): it draws the portrait on
// the node at +0x178 of its own scene, +0x180 while +0x194 / +0x198 / +0x19C is set (85AF40 hands it to 931E20 / 932DD0). After the
// update that node's accumulated scale +0xFC is
// expected to be the root's scale times its own +0xF4. 0 follows, 1 under the root but not scaled (the caller hides the faces), 2
// cannot tell (no node there or not under the root: left shown). `seen` = that node's +0xFC.
static unsigned face_follows(Obj control,Obj root,float scale,float &seen) {   // call inside guarded()
    Obj img=rdptr(control,rd32(control,0x194) || rd32(control,0x198) || rd32(control,0x19C)?0x180u:0x178u);
    if(!game_object(img))return 2;
    bool under=false;
    Obj p=rdptr(img,0xD0);
    for(int depth=0;p && depth<16 && !under;++depth){under=p==root;p=rdptr(p,0xD0);}
    if(!under)return 2;
    node_update(img);
    seen=rdflt(img,0xFC);
    const float want=scale*rdflt(img,0xF4),d=seen-want;
    return d<2e-3f && d>-2e-3f?0u:1u;
}
struct CtlSeen {unsigned id,kind,flags;int bx,by;unsigned long long xy;};
static int svc_ui_pane_scale(void *pane,float scale) {
    if(!in_event() || scope_depth<=0 || !image || !(scale>0.05f && scale<=4.0f) || !own_pane(pane))return -1;
    Obj p=static_cast<Obj>(pane);
    unsigned why=3;bool child=false,written=false;float before[2]={},after[2]={};
    unsigned controls=0,ctl_off=0,ctl_unplaced=0,ctl_noroot=0,ctl_writes=0,faces=0,face_bad=0,face_unknown=0,seen_n=0;
    CtlSeen seen[32]={};
    auto near_value=[](float a,float b){const float d=a-b;return d<1e-3f && d>-1e-3f;};
    const bool clean=guarded([&] {
        Obj root=rdptr(p,0xA0);
        if(!root)return;
        why=4;
        const float *m=reinterpret_cast<const float *>(rdptr(root,0xE8));
        if(!m)return;
        float *own=reinterpret_cast<float *>(root+0xF4);
        before[0]=own[0];before[1]=m[12];
        if(!near_value(own[0],scale) || !near_value(own[1],scale)) {
            own[0]=scale;own[1]=scale;
            unsigned *flags=reinterpret_cast<unsigned *>(root+0x104);
            *flags=(*flags&~4u)|(1u<<17);   // 0x20000: scale changed
            written=true;
        }
        node_update(root);
        why=6;
        Obj table=p+0x130,desc=rdptr(table,0);
        const unsigned count=rd32(table,0x10);
        for(unsigned id=0;id<count && id<256;++id) {
            Obj c=gf<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(table,static_cast<int>(id));
            if(!game_object(c))continue;
            Obj r=node_of(c);
            if(r && !child && rdptr(r,0xD0)==root) {   // a node of the pane's own scene (not seen in local287: controls have their own)
                child=true;node_update(r);after[1]=rdflt(r,0xFC);
            }
            if(rdptr(c,8)!=p)continue;   // a control whose parent element is the pane
            ++controls;
            const unsigned kind=desc?rd32(desc,id*0x30)&0xFFu:255u;
            const bool face=kind==0xB || kind==0xD;
            CtlBase *b=r?ctl_find(pane,c):nullptr;
            if(!b) {++ctl_noroot;if(face){++faces;++face_bad;}continue;}
            bool w=false;
            float *cs=reinterpret_cast<float *>(r+0xF4);
            if(!near_value(cs[0],scale) || !near_value(cs[1],scale)) {
                cs[0]=scale;cs[1]=scale;
                unsigned *flags=reinterpret_cast<unsigned *>(r+0x104);
                *flags=(*flags&~4u)|(1u<<17);
                w=true;
            }
            int *size=reinterpret_cast<int *>(c+0x28);
            const int tw=to_int(static_cast<float>(b->w)*scale),th=to_int(static_cast<float>(b->h)*scale);
            const int tx=to_int(static_cast<float>(b->x)*scale),ty=to_int(static_cast<float>(b->y)*scale);
            if(size[0]!=tw || size[1]!=th) {size[0]=tw;size[1]=th;w=true;}
            const int *pos=reinterpret_cast<const int *>(c+0x20);
            if(w || pos[0]!=tx || pos[1]!=ty) {
                void *move=vslot(c,0x78);
                if(move)reinterpret_cast<void(__fastcall *)(Obj,int,int)>(move)(c,tx,ty);
                w=true;
            }
            node_update(r);
            const float *cm=reinterpret_cast<const float *>(rdptr(r,0xE8));
            const bool scaled=cm && near_value(cm[0],scale),placed=pos[0]==tx && pos[1]==ty;
            if(!scaled)++ctl_off;
            if(!placed)++ctl_unplaced;
            if(w) {++ctl_writes;written=true;}
            unsigned flags=(scaled?1u:0u)|(placed?2u:0u)|(w?32u:0u);
            if(face) {   // a face that is not scaled, not placed or whose portrait does not follow = result 8 (the caller hides faces)
                ++faces;flags|=4u;
                float img=0.0f;
                const unsigned f=face_follows(c,r,scale,img);
                if(f==0)flags|=8u;else if(f==2){++face_unknown;flags|=16u;}
                if(!scaled || !placed || f==1)++face_bad;
            }
            if(seen_n<32)seen[seen_n++]={id,kind,flags,b->x,b->y,gf<unsigned long long(__fastcall *)(Obj)>(GA(GA_92F050))(r)};
        }
        after[0]=m[0];
        // Other controls (buttons, emblems: the duel bar hides them) are best effort: their state is logged and never holds the result.
        if(near_value(m[0],scale))why=face_bad?8u:2u;
        if(written)why=1;   // a write every call = the game resets it (the caller gives up)
    });
    if(!clean) {emit_fail("layout_ui_fault",8,0,0);return -1;}
    if(scale_changed(pane,why) && scale_logs<64) {
        ++scale_logs;
        auto milli=[](float f){return static_cast<unsigned>(static_cast<int>(f*1000.0f))&0xFFFFu;};
        auto whole=[](float f){return static_cast<unsigned>(static_cast<int>(f))&0xFFFFu;};
        emit("layout_ui_scale",why|(milli(scale)<<8)|(child?1u<<24:0u),milli(before[0])|(milli(after[0])<<16),
             milli(after[1])|(whole(before[1])<<16));
        emit("layout_ui_scale_sum",controls|(ctl_off<<8)|(faces<<16)|(face_bad<<20)|(face_unknown<<24),
             ctl_writes|(ctl_unplaced<<8)|(ctl_noroot<<16),why);
        for(unsigned i=0;i<seen_n && ctl_logs<192;++i,++ctl_logs)
            emit("layout_ui_scale_ctl",seen[i].id|(seen[i].kind<<8)|(seen[i].flags<<16),
                 (static_cast<unsigned>(seen[i].bx)&0xFFFFu)|(static_cast<unsigned>(seen[i].by)<<16),
                 (static_cast<unsigned>(seen[i].xy)&0xFFFFu)|((static_cast<unsigned>(seen[i].xy>>32)&0xFFFFu)<<16));
    }
    return why==1 || why==2 || why==6 || why==8?static_cast<int>(why):-1;
}
// local286 multi-duel half bars (layout_api.h ui_node_rects): the screen rectangle of every id of a pane the scope owner made, out[id
// * 5 ..] = x, y (top-left), w, h, link. local288 (local287 play: 46 of the 60 ids have no control, so reading every id through its
// control left them without a rectangle): an id with a control (92F390; anchored by 930640, which cleared its table+8 node) is read
// from the control's integers: x / y = the sum of +0x20 up the element chain (+8), what 877220 places the control's root at before the
// alignment term, w / h = +0x28; link = -3 - its table kind (desc +0, 0xB / 0xD = a face). Any other id is read from its table node
// table+8[id] (kinds 0-3): x / y from the original position getter 92F050 (world translation minus the alignment share of the size,
// +960 / 540 - ...; it updates the world matrix through vt+0x180 first), w / h = size +0xF0 / +0xF2 * accumulated scale +0xFC / +0x100
// (own scale +0xF4 / +0xF8 while +0xFC is still 0), link = the id whose node is its parent (+0xD0), -1 = the scene root or none.
// link -2 = neither. Returns the number of ids filled (min(count, max)), -1 refused.
static int svc_ui_node_rects(void *pane,int *out,int max) {
    if(!in_event() || scope_depth<=0 || !out || max<=0 || !image || !own_pane(pane))return -1;
    Obj table=static_cast<Obj>(pane)+0x130;
    const unsigned count=rd32(table,0x10);
    const int n=static_cast<int>(count)<max?static_cast<int>(count):max;
    if(n<=0 || n>256)return -1;
    Obj node[256]={},ctl[256]={};
    unsigned kind[256]={};
    const bool clean=guarded([&] {
        Obj nodes=rdptr(table,8),desc=rdptr(table,0);
        for(int id=0;id<n;++id) {
            Obj c=gf<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(table,id);
            if(game_object(c)) {ctl[id]=c;kind[id]=desc?rd32(desc,static_cast<unsigned>(id)*0x30)&0xFFu:255u;continue;}
            Obj nd=nodes?rdptr(nodes,static_cast<unsigned>(id)*8):nullptr;
            if(game_object(nd))node[id]=nd;
        }
        for(int id=0;id<n;++id) {
            int *r=out+id*5;
            r[0]=r[1]=r[2]=r[3]=0;r[4]=-2;
            if(Obj c=ctl[id]) {
                int x=0,y=0;
                Obj e=c;
                for(int depth=0;e && depth<30;++depth){x+=static_cast<int>(rd32(e,0x20));y+=static_cast<int>(rd32(e,0x24));e=rdptr(e,8);}
                r[0]=x;r[1]=y;r[2]=static_cast<int>(rd32(c,0x28));r[3]=static_cast<int>(rd32(c,0x2C));
                r[4]=-3-static_cast<int>(kind[id]);
                continue;
            }
            Obj nd=node[id];
            if(!nd)continue;
            const unsigned long long xy=gf<unsigned long long(__fastcall *)(Obj)>(GA(GA_92F050))(nd);
            r[0]=static_cast<int>(static_cast<unsigned>(xy));r[1]=static_cast<int>(static_cast<unsigned>(xy>>32));
            float sx=rdflt(nd,0xFC),sy=rdflt(nd,0x100);
            if(!(sx>1e-3f))sx=rdflt(nd,0xF4);
            if(!(sy>1e-3f))sy=rdflt(nd,0xF8);
            r[2]=static_cast<int>(static_cast<float>(*reinterpret_cast<const short *>(nd+0xF0))*sx);
            r[3]=static_cast<int>(static_cast<float>(*reinterpret_cast<const short *>(nd+0xF2))*sy);
            r[4]=-1;
            Obj parent=rdptr(nd,0xD0);
            for(int j=0;parent && j<n;++j)if(node[j]==parent){r[4]=j;break;}
        }
    });
    if(!clean) {emit_fail("layout_ui_fault",9,count,0);return -1;}
    return n;
}
static void *api_load_sublayout(void *parent,const char *name,float x,float y) {return svc_load_sublayout(parent,name,x,y);}
static int api_attach(void *parent,int node,void *child) {return svc_attach(parent,node,child);}
static void *api_clone_control(void *layout,int node,int style,int kind) {return svc_clone_control(layout,node,style,kind);}
static void *api_create_label(void *parent,int node) {return svc_create_label(parent,node);}
static int api_set_text(void *control,const wchar_t *text) {return svc_set_text(control,text);}
static int api_set_visible(void *control,int on) {return svc_set_visible(control,on);}
static int api_bind_click(void *control,void (*cb)(void *,void *),void *ctx) {return svc_bind_click(control,cb,ctx);}
static int api_destroy(void *object) {return svc_destroy(object);}
static int api_set_position(void *control,int x,int y) {return svc_set_position(control,x,y);}
static int api_get_position(void *control,int *x,int *y) {return svc_get_position(control,x,y);}
static int api_ui_begin(const char *owner) {return svc_ui_begin(owner);}
static void api_ui_end() {svc_ui_end();}
static void *api_ui_create_window(void *parent,int x,int y,int w,int h,const void *desc,int count) {return svc_ui_create_window(parent,x,y,w,h,desc,count);}
static int api_ui_activate(void *pane) {return svc_ui_activate(pane);}
static void *api_ui_node(void *layout,int node) {return svc_ui_node(layout,node);}
static int api_ui_set_node_text(void *layout,int node,const wchar_t *text) {return svc_ui_set_node_text(layout,node,text);}
static int api_ui_set_node_visible(void *layout,int node,int on) {return svc_ui_set_node_visible(layout,node,on);}
static int api_ui_select(void *radio,int on) {return svc_ui_select(radio,on);}
static int api_ui_sync_visibility(void *own,void *source) {return svc_ui_sync_visibility(own,source);}
static int api_ui_release(const char *owner,void *next) {return svc_ui_release(owner,next);}
static int api_ui_enable(void *control,int on) {return svc_ui_enable(control,on);}
// Stale hover (local504): the learn popup and the 명품 board kept earlier clicked bars lit after the mouse had moved on (hover bit 0x80
// with no leave). Each frame the owner hands its buttons here; those lit but not under the mouse get the original leave 873230 (vt+0x48).
// ui1210-40 (local519, user 2026-12-10 「마우스오버했을때 나오는 노란색 하이라이트? 그거 잠깐 깜빡였다 사라져」): "under the mouse" is the
// input manager's +0x170. Its frame update 874320 hit-tests the controls and hands the hit to 875FF0, which stores it at +0x170 (leave on
// the old one, enter on the new one, only when it changes); the same update then zeroes +0x178, which 877060 sets only for a click
// (86D640 returns +0x178). local504 compared with 86D640, so the lit bar under a resting mouse was left every frame: one flash.
static int svc_ui_hover_reset(void *const *controls,int n) {
    if(!in_event() || scope_depth<=0 || !controls || n<=0)return -1;
    Obj input=gf<Obj(__fastcall *)()>(GA(GA_10F20))();
    if(!input || rd32(input,0x18C)!=0)return 0;   // input locked (86D640 answers "none" then too): nothing is known
    Obj hovered=*reinterpret_cast<Obj *>(input+0x170);   // ui1210-40: the hovered control (875FF0), not the clicked one (+0x178)
    int cleared=0;
    for(int k=0;k<n;++k) {
        void *control=controls[k];
        if(!control || control==hovered || !game_object(control))continue;
        AcquireSRWLockExclusive(&ui_lock);
        const int i=find_created_locked(control);
        const bool ours=i>=0 && created[i].kind==CK_BUTTON;
        ReleaseSRWLockExclusive(&ui_lock);
        Obj o=static_cast<Obj>(control);
        if(!ours || (rd32(o,0x40)&0x180u)!=0x80u)continue;
        if(guarded([&] {reinterpret_cast<void(__fastcall *)(Obj)>(vslot(o,0x48))(o);}))++cleared;
    }
    if(cleared)emit("layout_ui_hover_reset",static_cast<unsigned>(cleared),static_cast<unsigned>(n),hovered?1u:0u);
    return cleared;
}
static int api_ui_hover_reset(void *const *controls,int n) {return svc_ui_hover_reset(controls,n);}
// Row cells (local504, layout_api.h ui_cells): texts made the way the original list row 6C5390 makes its column texts, inside our buttons.
static int cell_set_locked(const void *control) {
    for(unsigned i=0;i<64;++i)if(cell_sets[i].control==control && !strcmp(cell_sets[i].feature,scope_owner))return static_cast<int>(i);
    return -1;
}
static bool own_button_locked(const void *control) {
    const int i=find_created_locked(control);
    return i>=0 && created[i].kind==CK_BUTTON && !strcmp(created[i].feature,scope_owner);
}
static int svc_ui_cells(void *control,const int *spec,int n) {
    if(!in_event() || scope_depth<=0 || !control || !spec || n<=0 || n>12 || !game_object(control) || !image)return -1;
    AcquireSRWLockExclusive(&ui_lock);
    int slot=-1;
    if(own_button_locked(control) && cell_set_locked(control)<0)
        for(unsigned i=0;i<64 && slot<0;++i)if(!cell_sets[i].control)slot=static_cast<int>(i);
    if(slot>=0){cell_sets[slot]=CellSet{};cell_sets[slot].control=control;strncpy_s(cell_sets[slot].feature,scope_owner,_TRUNCATE);}
    ReleaseSRWLockExclusive(&ui_lock);
    if(slot<0)return -1;
    Obj o=static_cast<Obj>(control);Obj made[12]={};int count=0;
    unsigned room=0;
    const bool clean=guarded([&] {
        Obj scene=rdptr(o,0x98);if(!scene)return;   // 871CD0 needs the layout's scene
        // ui1210-7: 871CD0 -> AD3900 makes a node only while the scene's node list (*(scene+0x10)+0x18, vt 16899D8) has room
        // (vt+0x18 count < vt+0x20 capacity); a button's scene keeps 2 spare places, so the 3rd cell came back null and AC8D90 read
        // null+0x104 (local504 log: count 2 of 3/8, every row; the 명품 board fell back to the original window). Every original
        // caller of 871CD0 (28B9B0, 43E2F0, 5B50B0, 6C5390, ...) first calls vt+0x60(list, 0x1E) right after loading its layout:
        // AE98C0 adds that many free cells and raises the capacity by it (additive; a fixed list, +0x90 bit 0, ignores it).
        Obj root=rdptr(scene,0x10);if(!root)return;
        Obj nodes=root+0x18;
        using Count=unsigned long long(__fastcall *)(Obj);
        const unsigned used=static_cast<unsigned>(reinterpret_cast<Count>(vslot(nodes,0x18))(nodes));
        const unsigned before=static_cast<unsigned>(reinterpret_cast<Count>(vslot(nodes,0x20))(nodes)&0xFFFF);   // AE98C0 keeps it as a short (+0x80)
        unsigned cap=before;
        if(cap<used+static_cast<unsigned>(n)) {
            reinterpret_cast<void(__fastcall *)(Obj,unsigned long long)>(vslot(nodes,0x60))(nodes,0x1E);
            cap=static_cast<unsigned>(reinterpret_cast<Count>(vslot(nodes,0x20))(nodes)&0xFFFF);
        }
        room=cap>used?cap-used:0;
        static volatile LONG once=0;
        if(!InterlockedExchange(&once,1))emit("layout_ui_cells_room",used,before,cap);
        for(int k=0;k<n;++k) {
            if(static_cast<unsigned>(k)>=room)break;   // no place left: AD3900 would return null and 871CD0 would fault
            const int *s=spec+k*6;
            Obj node=gf<Obj(__fastcall *)(Obj,int,int,unsigned short,unsigned short,const wchar_t *)>(GA(GA_871CD0))(
                o,s[0],s[1],static_cast<unsigned short>(s[2]),static_cast<unsigned short>(s[3]),nullptr);
            if(!node)break;
            Obj format=reinterpret_cast<Obj(__fastcall *)(Obj,int)>(vslot(node,0x80))(node,0);
            if(format){*reinterpret_cast<int *>(format+0x2C)=2;format[0x5D]=2;}
            gf<void(__fastcall *)(Obj,int)>(GA(GA_9337E0))(node,s[4]);
            gf<void(__fastcall *)(Obj,int)>(GA(GA_933590))(node,s[5]);
            made[count++]=node;
        }
    });
    AcquireSRWLockExclusive(&ui_lock);
    if(cell_sets[slot].control==control){cell_sets[slot].count=static_cast<unsigned>(count);memcpy(cell_sets[slot].node,made,sizeof(made));}
    ReleaseSRWLockExclusive(&ui_lock);
    if(!clean || count!=n)emit("layout_ui_cells_failed",static_cast<unsigned>(count),static_cast<unsigned>(n),(clean?1u:0u)|(room<<8));
    return clean && count==n?n:-1;
}
static int svc_ui_cell_text(void *control,int index,const wchar_t *text,int colour) {
    if(!in_event() || scope_depth<=0 || !control || index<0 || !image)return -1;
    AcquireSRWLockShared(&ui_lock);
    const int i=own_button_locked(control)?cell_set_locked(control):-1;
    Obj node=i>=0 && static_cast<unsigned>(index)<cell_sets[i].count?cell_sets[i].node[index]:nullptr;
    ReleaseSRWLockShared(&ui_lock);
    if(!node)return -1;
    return guarded([&] {
        gf<void(__fastcall *)(Obj,const wchar_t *)>(GA(GA_9333C0))(node,text?text:L"");
        if(colour>=0)gf<void(__fastcall *)(Obj,int)>(GA(GA_931710))(node,colour);
    })?0:-1;
}
static int svc_ui_forget(void *pane) {   // v18.3.3: see layout_api.h ui_forget
    // pane null (v18.3.5): every entry of the scope owner (the game makes a new list window at every open, so the last pane is
    // not reachable by its window; only one list is open at a time)
    if(!in_event() || scope_depth<=0)return -1;
    int n=0;void *gone[64];unsigned g=0;
    AcquireSRWLockExclusive(&ui_lock);
    for(unsigned i=created_count;i>0;--i)
        if((!pane || created[i-1].obj==pane || created[i-1].owner==pane) && !strcmp(created[i-1].feature,scope_owner)) {
            if(created[i-1].kind==CK_PANE && g<64)gone[g++]=created[i-1].obj;
            for(CellSet &c:cell_sets)if(c.control==created[i-1].obj)c=CellSet{};
            created[i-1]=created[created_count-1];--created_count;++n;
        }
    ReleaseSRWLockExclusive(&ui_lock);
    if(pane)ctl_forget(pane);
    for(unsigned k=0;k<g;++k)ctl_forget(gone[k]);
    return n;
}
static int svc_ui_node_image(void *pane,int node,int kind,int art) {
    if(!in_event() || scope_depth<=0 || !pane || node<0 || !image)return -1;
    AcquireSRWLockShared(&ui_lock);
    const int i=find_created_locked(pane);
    const bool ours=i>=0 && created[i].kind==CK_PANE && !strcmp(created[i].feature,scope_owner);
    ReleaseSRWLockShared(&ui_lock);
    if(!ours)return -1;
    Obj p=static_cast<Obj>(pane);
    if(static_cast<unsigned>(node)>=rd32(p+0x130,0x10))return -1;
    return guarded([&] {
        // Fifth argument 1 (local510; 0 in local509 drew empty grey boxes): 932DD0 loads the art into the texture the node's own part uses
        // (vt+0x70 material -> its texture id). Two picture nodes of one pane therefore need parts with different textures (the 명품 board:
        // dummy_pad for the item, dummy_face for the portrait); nodes on the same texture show the last art (local508).
        gf<void(__fastcall *)(Obj,int,int,int,Obj,int,int,int)>(GA(GA_932D40))(p+0x130,node,kind,art,p,1,0,1);
    })?0:-1;
}
static int api_ui_cells(void *control,const int *spec,int n) {return svc_ui_cells(control,spec,n);}
static int api_ui_cell_text(void *control,int index,const wchar_t *text,int colour) {return svc_ui_cell_text(control,index,text,colour);}
static void *api_ui_icon_toggle(void *layout,int node,int icon) {return svc_ui_icon_toggle(layout,node,icon);}
static int api_ui_icon_mark(void *button,int on) {return svc_ui_icon_mark(button,on);}
static int api_ui_node_image(void *pane,int node,int kind,int art) {return svc_ui_node_image(pane,node,kind,art);}
static int api_ui_forget(void *pane) {return svc_ui_forget(pane);}
static int api_ui_tooltip(const wchar_t *text) {return svc_ui_tooltip(text);}
static void *api_ui_duel_gauge(void *cell_a,void *cell_b,int x,int y) {return svc_ui_duel_gauge(cell_a,cell_b,x,y);}
static int api_ui_pane_scale(void *pane,float scale) {return svc_ui_pane_scale(pane,scale);}
static int api_ui_node_rects(void *pane,int *out,int max) {return svc_ui_node_rects(pane,out,max);}
}
