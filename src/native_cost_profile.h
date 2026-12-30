#pragma once
// 2026-12-09 appear_probe (user: "부대깃발 표시하는것도 … 더 효율적으로", coordinator: 측정 빌드 → 그림판 재사용): while one
// army's original appearance step runs (diagnostic builds only), the texture hook, the layout load hook and the name lookup
// add their counts and times here (core header: every module may use it); native_appear_batch.inl logs one appear_step pair per army. Same thread (UI), no game access.
#define APPEAR_PROBE 1   // fixtures without this header skip the probe calls
namespace appear_probe {
struct Step {unsigned textures=0,targets=0,layouts=0,names=0;long long texture_ticks=0,layout_ticks=0,name_ticks=0;
    unsigned widths[8]={};unsigned width_count=0;};
#ifdef SPLIT_PACKAGE
// s52a (2026-12-15): in a feature package the step is the convenience module's (core.runtime appear_slot, bound by package_core.h):
// current reads that module's cell of the calling thread (looked up once per thread), so a moved hook's text stays the same.
// s54b (2026-12-15): the moved appearance frame (appear_batch's probe_step) also sets and clears it, so the convenience module's hooks
// add to the step it measures. Unbound = no step (nothing is written).
inline void **(__cdecl *package_appear_slot)();
inline thread_local Step **package_current_cell;
struct CurrentCell {
    static Step **cell() {
        Step **cell=package_current_cell;
        if(!cell) {
            if(!package_appear_slot)return nullptr;
            cell=package_current_cell=reinterpret_cast<Step **>(package_appear_slot());
        }
        return cell;
    }
    operator Step *() const {Step **c=cell();return c?*c:nullptr;}
    const CurrentCell &operator=(Step *s) const {if(Step **c=cell())*c=s;return *this;}
};
inline constexpr CurrentCell current{};
#else
inline thread_local Step *current=nullptr;   // per-dll: diagnosis; only the DLL with the steps counts
#endif
inline void texture(unsigned width,unsigned height,unsigned bind,long long ticks) {
    Step *s=current;if(!s)return;
    ++s->textures;s->texture_ticks+=ticks;
    if(bind&0x20) {++s->targets;if(s->width_count<8)s->widths[s->width_count++]=(width&0xFFFF)|(height<<16);}
}
inline void layout(long long ticks) {if(Step *s=current) {++s->layouts;s->layout_ticks+=ticks;}}
inline void name(long long ticks) {if(Step *s=current) {++s->names;s->name_ticks+=ticks;}}
}
// Local investigation only. No game calls, memory probes or per-call file I/O.
// Release builds do not define RUNTIME_COST_PROFILE and omit this entire writer.
#if defined(RUNTIME_COST_PROFILE) && defined(SPLIT_PACKAGE)
// s56a (2026-12-15): a feature package keeps no profile. Its keys, scopes and crumbs are the convenience module's (core.runtime cost,
// San14CostProfileV1, bound by package_core.h), so a moved hook keeps its row in function_cost / function_stall, its place in that
// module's scope stack and its ledger bucket. Unbound = nothing is recorded.
#include <windows.h>
#include <stdint.h>
#include "service_contracts.h"
namespace costprofile {
inline const San14CostProfileV1 *bridge;
enum CrumbDirection { Leave=0, Enter=1, Call=2 };
inline void crumb(const char *name,long direction,uintptr_t value=0) {if(bridge)bridge->crumb(name,direction,value);}
struct CallTraceView {operator bool() const {return bridge && bridge->call_trace && *bridge->call_trace;}};
inline constexpr CallTraceView call_trace_enabled{};
namespace ledger {
enum Kind : unsigned char {Mod=0,OrigPass=1,OrigExtra=2,Probe=3};
inline void set_logic_day(int day) {if(bridge)bridge->logic_day(day);}
}
struct Key {
    void *handle;
    explicit Key(const char *name,ledger::Kind kind=ledger::Mod):handle(bridge?bridge->key(name,kind):nullptr) {}
};
struct Scope {
    alignas(8) unsigned char frame[san14_cost_frame_size];bool active;
    explicit Scope(const Key &key):active(bridge && key.handle) {if(active)bridge->enter(key.handle,frame);}
    void retarget(const Key &key) {if(active && key.handle)bridge->retarget(frame,key.handle);}
    ~Scope() {if(active)bridge->leave(frame);}
    Scope(const Scope &)=delete;Scope &operator=(const Scope &)=delete;
};
}
#elif defined(RUNTIME_COST_PROFILE)
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
namespace costprofile {
constexpr unsigned maximum=1024;
inline SRWLOCK registry_lock=SRWLOCK_INIT;
inline const char *names[maximum];inline unsigned registered;
inline wchar_t file_path[MAX_PATH];inline LONGLONG frequency;
// Diagnostic builds compile the writer but start it only for [diagnostics] cost_profile=1 (2026-10-23);
// the RuntimeCosts build (NO_RUNTIME_LOG) always starts it. Release builds compile none of it.
inline bool on;
// Present clock of the render-stall sampler (face_timing, local203): QPC and thread of the latest Present entry, written by
// unified_overlay's frame_perf::begin in runtime-log builds.
inline volatile LONG64 present_qpc;inline volatile LONG present_thread;
enum CrumbDirection { Leave=0, Enter=1, Call=2 };
struct Crumb {uint64_t tick;DWORD thread;const char *name;LONG enter;uintptr_t value;volatile LONG repeat;};
struct CrumbRing {volatile LONG thread;volatile LONG index;Crumb entries[256];};
inline CrumbRing crumb_rings[64];
inline volatile LONG crumbs_enabled;
inline __declspec(thread) CrumbRing *thread_ring;
inline __declspec(thread) bool pair_pending;
inline void set_crumbs_enabled(bool value) {InterlockedExchange(&crumbs_enabled,value?1:0);}
inline CrumbRing *get_crumb_ring() {
    if(thread_ring)return thread_ring;
    LONG id=static_cast<LONG>(GetCurrentThreadId());
    for(unsigned i=0;i<63;++i) {
        LONG owner=InterlockedCompareExchange(&crumb_rings[i].thread,id,0);
        if(owner==0 || owner==id)return thread_ring=&crumb_rings[i];
    }
    return thread_ring=&crumb_rings[63];
}
inline bool same_crumb(const Crumb &e,const char *name,LONG direction,uintptr_t value,DWORD thread) {
    return e.thread==thread && e.enter==direction && e.value==value && e.name && name && !strcmp(e.name,name);
}
inline void crumb(const char *name,LONG direction,uintptr_t value=0) {
    if(!InterlockedCompareExchange(&crumbs_enabled,0,0))return;
    CrumbRing *ring=get_crumb_ring();DWORD thread=GetCurrentThreadId();
    LONG end=InterlockedCompareExchange(&ring->index,0,0);
    if(ring!=&crumb_rings[63] && end>0) {
        Crumb &last=ring->entries[static_cast<unsigned>(end)&255];
        if(pair_pending) {
            pair_pending=false;
            if(direction==Leave && same_crumb(last,name,Leave,value,thread)) {InterlockedIncrement(&last.repeat);return;}
        }
        if(same_crumb(last,name,direction,value,thread)) {InterlockedIncrement(&last.repeat);return;}
        if(direction==Enter && end>1) {
            Crumb &previous=ring->entries[static_cast<unsigned>(end-1)&255];
            if(same_crumb(previous,name,Enter,value,thread) && same_crumb(last,name,Leave,value,thread)) {
                InterlockedIncrement(&previous.repeat);pair_pending=true;return;
            }
        }
    }
    LONG sequence=InterlockedIncrement(&ring->index);
    Crumb &entry=ring->entries[static_cast<unsigned>(sequence)&255];
    entry.tick=GetTickCount64();entry.thread=thread;entry.name=name;entry.enter=direction;entry.value=value;entry.repeat=1;
}
// Shared cost ledger (user 2026-11-24 「모드의 모든 비용을 재야겠어 … 원작이 연결되면 원작까지 정확히 측정」 after the review that the
// per-DLL tables cannot separate mod time from original time). One per-thread scope stack for every DLL of the process (Combat
// scopes nest inside Convenience scopes and the other way round) lives in a named mapping Local\SAN14CostLedger_<pid>; the first
// DLL creates it, later DLLs use the creator's view (block->self). Every scope's self time (elapsed minus nested scopes) lands in
// exactly one bucket, totalled per key and per thread class (logic thread = the one that runs speed_frame, other = AI workers):
//   mod         Kind Mod (COST_SCOPE): the mod's own code, incl. unwrapped small original getters (stated residual).
//   orig_alone  Kind Probe (COST_PROBE: day stages, AI roots, the original day frame): original work no mod scope covers,
//               minus wait.
//   orig_pass   Kind OrigPass (COST_ORIG): the hooked original called through by a mod wrapper (would run without the mod).
//   orig_extra  Kind OrigExtra (COST_EXTRA) and everything original below it: original work the mod adds.
//   wait        Probe wall time not spent on this thread's CPU (QueryThreadCycleTime), capped at the probe's self time.
// Profiler overhead = calls x pair_ns (calibrated at start, header row). Written once per second by the first depth-0 exit
// after the second elapsed: AI_TacticsMod\data\performance\cost_ledger_<pid>.csv (tools/cost_ledger_report.py).
namespace ledger {
enum Kind : unsigned char {Mod=0,OrigPass=1,OrigExtra=2,Probe=3};
constexpr unsigned kKeys=1024,kThreads=256,kDepth=128,kName=64,kClasses=2;
enum Field {Calls,Total,ModMs,Alone,Pass,Extra,Wait,Max,kFields};
struct Frame {unsigned key;unsigned char kind;bool under_extra;LONG64 begin,children;ULONG64 cycles;};
struct Slot {volatile LONG thread;unsigned depth;Frame frames[kDepth];};
struct Block {
    Block *self;volatile LONG ready;volatile LONG lock;unsigned count;
    char names[kKeys][kName];unsigned char kinds[kKeys];
    volatile LONG64 agg[kClasses][kKeys][kFields];
    Slot slots[kThreads];
    volatile LONG logic_thread;volatile LONG day;volatile LONG64 last_flush;volatile LONG flushing;volatile LONG header_written;
    volatile LONG64 dropped;double pair_ns,cycles_per_ms;LONG64 frequency;wchar_t path[MAX_PATH];
};
inline Block *block;
inline __declspec(thread) Slot *mine;
inline Block *get() {
    if(block)return block;
    wchar_t name[64];swprintf_s(name,L"Local\\SAN14CostLedger_%lu",GetCurrentProcessId());
    HANDLE map=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,static_cast<DWORD>(sizeof(Block)),name);
    if(!map)return nullptr;
    const bool created=GetLastError()!=ERROR_ALREADY_EXISTS;
    Block *view=static_cast<Block *>(MapViewOfFile(map,FILE_MAP_ALL_ACCESS,0,0,sizeof(Block)));   // kept mapped for the process
    if(!view)return nullptr;
    if(created) {
        view->self=view;LARGE_INTEGER q;QueryPerformanceFrequency(&q);view->frequency=q.QuadPart;
        GetModuleFileNameW(nullptr,view->path,MAX_PATH);wchar_t *slash=wcsrchr(view->path,L'\\');
        if(slash)swprintf_s(slash+1,MAX_PATH-static_cast<size_t>(slash+1-view->path),
            L"AI_TacticsMod\\data\\performance\\cost_ledger_%lu.csv",GetCurrentProcessId());
        else view->path[0]=0;
        // cycles per millisecond of this CPU (busy 20 ms once, at the first DLL's start)
        ULONG64 c0=0,c1=0;LARGE_INTEGER a,b;QueryThreadCycleTime(GetCurrentThread(),&c0);QueryPerformanceCounter(&a);
        do {QueryPerformanceCounter(&b);} while((b.QuadPart-a.QuadPart)*50<view->frequency);
        QueryThreadCycleTime(GetCurrentThread(),&c1);
        view->cycles_per_ms=static_cast<double>(c1-c0)*view->frequency/(1000.0*static_cast<double>(b.QuadPart-a.QuadPart));
        InterlockedExchange(&view->ready,1);
    } else {
        for(unsigned i=0;i<2000 && !InterlockedCompareExchange(&view->ready,0,0);++i)Sleep(1);
        if(!InterlockedCompareExchange(&view->ready,0,0))return nullptr;
    }
    Block *shared=view->self?view->self:view;
    InterlockedCompareExchangePointer(reinterpret_cast<void *volatile *>(&block),shared,nullptr);
    return block;
}
inline void spin(Block *b) {while(InterlockedCompareExchange(&b->lock,1,0))YieldProcessor();}
inline unsigned register_key(const char *name,Kind kind) {
    Block *b=get();if(!b)return kKeys;
    spin(b);unsigned i=0;
    for(;i<b->count;++i)if(!strncmp(b->names[i],name,kName-1))break;
    if(i==b->count && b->count<kKeys) {strncpy_s(b->names[i],name,_TRUNCATE);b->kinds[i]=kind;++b->count;}
    InterlockedExchange(&b->lock,0);
    return i<kKeys?i:kKeys;
}
inline bool thread_alive(DWORD id) {
    const DWORD error=GetLastError();   // hooks pass LastError through (path_fast); keep it
    HANDLE h=OpenThread(SYNCHRONIZE,FALSE,id);bool alive=false;
    if(h) {alive=WaitForSingleObject(h,0)==WAIT_TIMEOUT;CloseHandle(h);}
    SetLastError(error);return alive;
}
inline Slot *slot_of_thread(Block *b) {
    const LONG id=static_cast<LONG>(GetCurrentThreadId());
    if(mine && mine->thread==id)return mine;
    for(unsigned i=0;i<kThreads;++i)if(b->slots[i].thread==id)return mine=&b->slots[i];
    for(unsigned i=0;i<kThreads;++i)if(!InterlockedCompareExchange(&b->slots[i].thread,id,0)) {b->slots[i].depth=0;return mine=&b->slots[i];}
    // full: reuse the slot of a thread that has ended (AI workers are short-lived)
    for(unsigned i=0;i<kThreads;++i) {Slot &s=b->slots[i];const LONG owner=s.thread;
        if(owner && !s.depth && !thread_alive(static_cast<DWORD>(owner)) && InterlockedCompareExchange(&s.thread,id,owner)==owner) {s.depth=0;return mine=&s;}}
    return nullptr;
}
inline void add_max(volatile LONG64 &field,LONG64 value) {
    LONG64 old=field;
    while(value>old) {const LONG64 seen=InterlockedCompareExchange64(&field,value,old);if(seen==old)break;old=seen;}
}
inline void flush(Block *b);
// local324: the innermost scopes running on a thread (outermost first, '>' between), for the stall sampler. Read without the
// owner's cooperation: the stack may change while it is read, so a row is a hint, not an exact record.
inline size_t scope_text(DWORD thread,char *out,size_t size) {
    Block *b=block;if(!b || !size)return 0;out[0]=0;size_t used=0;
    for(unsigned i=0;i<kThreads;++i) {
        if(static_cast<DWORD>(b->slots[i].thread)!=thread)continue;
        const unsigned depth=b->slots[i].depth<kDepth?b->slots[i].depth:kDepth;
        for(unsigned d=depth>6?depth-6:0;d<depth;++d) {
            const unsigned key=b->slots[i].frames[d].key;if(key>=b->count)continue;
            const int n=_snprintf_s(out+used,size-used,_TRUNCATE,"%s%.40s",used?">":"",b->names[key]);
            if(n<0)break;
            used+=static_cast<size_t>(n);
        }
        break;
    }
    return used;
}
// Returns the frame index + 1 (0 = not recorded).
inline unsigned enter(unsigned key) {
    Block *b=block;if(!b || key>=kKeys)return 0;
    Slot *s=slot_of_thread(b);if(!s) {InterlockedIncrement64(&b->dropped);return 0;}
    if(s->depth>=kDepth) {InterlockedIncrement64(&b->dropped);return 0;}
    Frame &f=s->frames[s->depth];f.key=key;f.kind=b->kinds[key];f.children=0;f.cycles=0;
    f.under_extra=s->depth && (s->frames[s->depth-1].under_extra || s->frames[s->depth-1].kind==OrigExtra);
    if(f.kind==Probe)QueryThreadCycleTime(GetCurrentThread(),&f.cycles);
    ++s->depth;
    LARGE_INTEGER q;QueryPerformanceCounter(&q);f.begin=q.QuadPart;
    return s->depth;
}
// Re-files the running frame under another key of the same kind once its outcome is known (path_fast found / no route).
inline void retarget(unsigned token,unsigned key) {
    Block *b=block;Slot *s=mine;if(!b || !s || !token || token>s->depth || key>=kKeys)return;
    s->frames[token-1].key=key;
}
inline void leave(unsigned token) {
    Block *b=block;if(!b || !token)return;
    LARGE_INTEGER q;QueryPerformanceCounter(&q);
    Slot *s=mine;if(!s || s->depth!=token)return;   // unbalanced (exception unwinding past a frame): drop
    Frame &f=s->frames[--s->depth];
    const LONG64 elapsed=q.QuadPart-f.begin,self=elapsed>f.children?elapsed-f.children:0;
    if(s->depth)s->frames[s->depth-1].children+=elapsed;
    const unsigned cls=static_cast<LONG>(GetCurrentThreadId())==b->logic_thread?0:1;
    volatile LONG64 *a=b->agg[cls][f.key];
    InterlockedIncrement64(&a[Calls]);InterlockedAdd64(&a[Total],elapsed);add_max(a[Max],elapsed);
    switch(f.kind) {
    case Mod: InterlockedAdd64(&a[ModMs],self);break;
    case OrigPass: InterlockedAdd64(&a[f.under_extra?Extra:Pass],self);break;
    case OrigExtra: InterlockedAdd64(&a[Extra],self);break;
    default: {
        if(f.under_extra) {InterlockedAdd64(&a[Extra],self);break;}
        ULONG64 c1=0;QueryThreadCycleTime(GetCurrentThread(),&c1);
        const double cpu=b->cycles_per_ms>0?(c1-f.cycles)/b->cycles_per_ms*b->frequency/1000.0:static_cast<double>(elapsed);
        LONG64 wait=elapsed>static_cast<LONG64>(cpu)?elapsed-static_cast<LONG64>(cpu):0;if(wait>self)wait=self;
        InterlockedAdd64(&a[Wait],wait);InterlockedAdd64(&a[Alone],self-wait);
    }
    }
    if(!s->depth && GetTickCount64()-static_cast<ULONG64>(b->last_flush)>=1000)flush(b);
}
inline void set_logic_day(int day) {
    Block *b=block;if(!b)return;
    InterlockedExchange(&b->logic_thread,static_cast<LONG>(GetCurrentThreadId()));InterlockedExchange(&b->day,day);
}
inline void flush(Block *b) {
    if(!b->path[0] || InterlockedCompareExchange(&b->flushing,1,0))return;
    const ULONG64 now=GetTickCount64();
    if(now-static_cast<ULONG64>(b->last_flush)<1000) {InterlockedExchange(&b->flushing,0);return;}
    const DWORD error=GetLastError();   // CreateFileW(OPEN_ALWAYS) sets ERROR_ALREADY_EXISTS; the hooked caller keeps its value
    InterlockedExchange64(&b->last_flush,static_cast<LONG64>(now));
    static char buffer[kKeys*kClasses*192+512];size_t used=0;
    if(!InterlockedCompareExchange(&b->header_written,1,0)) {
        int n=_snprintf_s(buffer,sizeof(buffer),_TRUNCATE,
            "# cost_ledger pair_ns=%.1f cycles_per_ms=%.0f\r\ntick,day,class,name,kind,calls,total_ms,mod_ms,orig_alone_ms,orig_pass_ms,orig_extra_ms,wait_ms,max_ms\r\n",
            b->pair_ns,b->cycles_per_ms);
        if(n>0)used=static_cast<size_t>(n);
    } else {   // a DLL calibrated after the header: the report takes the largest pair_ns of all '#' lines
        int n=_snprintf_s(buffer,sizeof(buffer),_TRUNCATE,"# pair_ns=%.1f\r\n",b->pair_ns);
        if(n>0)used=static_cast<size_t>(n);
    }
    const double ms=1000.0/static_cast<double>(b->frequency);
    const unsigned count=b->count;
    for(unsigned c=0;c<kClasses;++c)for(unsigned k=0;k<count;++k) {
        volatile LONG64 *a=b->agg[c][k];
        const LONG64 calls=InterlockedExchange64(&a[Calls],0);if(!calls)continue;
        LONG64 v[kFields];for(unsigned f=Total;f<kFields;++f)v[f]=InterlockedExchange64(&a[f],0);
        int n=_snprintf_s(buffer+used,sizeof(buffer)-used,_TRUNCATE,"%llu,%ld,%s,%s,%u,%lld,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\r\n",
            now,b->day,c?"ai":"logic",b->names[k],static_cast<unsigned>(b->kinds[k]),calls,v[Total]*ms,v[ModMs]*ms,v[Alone]*ms,v[Pass]*ms,
            v[Extra]*ms,v[Wait]*ms,v[Max]*ms);
        if(n<0)break;used+=static_cast<size_t>(n);
    }
    if(used) {
        HANDLE file=CreateFileW(b->path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file!=INVALID_HANDLE_VALUE) {DWORD written=0;WriteFile(file,buffer,static_cast<DWORD>(used),&written,nullptr);CloseHandle(file);}
    }
    SetLastError(error);
    InterlockedExchange(&b->flushing,0);
}
}
struct Key {
    unsigned slot,ledger_key;
    explicit Key(const char *name,ledger::Kind kind=ledger::Mod) {
        AcquireSRWLockExclusive(&registry_lock);
        for(slot=0;slot<registered;++slot)if(!strcmp(names[slot],name))break;
        if(slot==registered && registered<maximum)names[registered++]=name;
        ReleaseSRWLockExclusive(&registry_lock);
        ledger_key=frequency>0?ledger::register_key(name,kind):ledger::kKeys;
    }
};
struct Entry {uint64_t calls;LONGLONG total,self,maximum;};
struct Frame {LONGLONG children;};
// local159 long-frame record: self time of every scope inside the running depth-0 scope, per key, for this one invocation.
struct ThreadState {Entry values[maximum];Frame frames[128];unsigned depth;ULONGLONG window,sequence,writes;
    LONGLONG invocation[maximum];unsigned short touched[256];unsigned touched_count;};
inline __declspec(thread) ThreadState state;
inline wchar_t stall_path[MAX_PATH];
inline void initialize(HMODULE module) {
    LARGE_INTEGER q;QueryPerformanceFrequency(&q);frequency=q.QuadPart;on=frequency>0;
    if(!GetModuleFileNameW(module,file_path,MAX_PATH)) {file_path[0]=0;return;}
    wchar_t *slash=wcsrchr(file_path,L'\\');if(!slash) {file_path[0]=0;return;}
    wcscpy_s(stall_path,file_path);
    swprintf_s(slash+1,MAX_PATH-static_cast<size_t>(slash+1-file_path),
#ifdef SPLIT_COMBAT
        L"AI_TacticsMod\\data\\performance\\function_cost_Combat_%lu.csv",
#else
        L"AI_TacticsMod\\data\\performance\\function_cost_Convenience_%lu.csv",
#endif
        GetCurrentProcessId());
    wchar_t *stall_slash=stall_path+(slash-file_path);
    swprintf_s(stall_slash+1,MAX_PATH-static_cast<size_t>(stall_slash+1-stall_path),
#ifdef SPLIT_COMBAT
        L"AI_TacticsMod\\data\\performance\\function_stall_Combat_%lu.csv",
#else
        L"AI_TacticsMod\\data\\performance\\function_stall_Convenience_%lu.csv",
#endif
        GetCurrentProcessId());
}
inline void note_child(unsigned slot,LONGLONG self) {
    if(slot>=maximum)return;
    if(!state.invocation[slot] && state.touched_count<256)state.touched[state.touched_count++]=static_cast<unsigned short>(slot);
    state.invocation[slot]+=self?self:1;
}
// A depth-0 scope of 50 ms or more (user 2026-11-14 순-boundary stutter): one line with the root, its time, its own time and the
// ten largest self times inside it (name=ms). Written at once (rare); the per-second CSV keeps the totals.
inline void long_root(unsigned slot,LONGLONG elapsed,LONGLONG self) {
    if(stall_path[0] && frequency>0 && elapsed*20>=frequency && slot<maximum) {
        char line[2048];size_t used=0;
        int n=_snprintf_s(line,sizeof(line),_TRUNCATE,"%llu,%lu,%s,%.3f,%.3f",GetTickCount64(),GetCurrentThreadId(),names[slot],
            1000.0*elapsed/frequency,1000.0*self/frequency);
        if(n>0)used=static_cast<size_t>(n);
        bool taken[256]={};
        for(unsigned k=0;k<10 && used<sizeof(line)-64;++k) {
            int best=-1;
            for(unsigned i=0;i<state.touched_count;++i)if(!taken[i] && (best<0 || state.invocation[state.touched[i]]>state.invocation[state.touched[best]]))best=static_cast<int>(i);
            if(best<0)break;
            taken[best]=true;const unsigned s=state.touched[best];
            n=_snprintf_s(line+used,sizeof(line)-used,_TRUNCATE,",%s=%.3f",names[s],1000.0*state.invocation[s]/frequency);
            if(n<0)break;used+=static_cast<size_t>(n);
        }
        if(used<sizeof(line)-2) {line[used++]='\r';line[used++]='\n';}
        HANDLE file=CreateFileW(stall_path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file!=INVALID_HANDLE_VALUE) {DWORD written=0;WriteFile(file,line,static_cast<DWORD>(used),&written,nullptr);CloseHandle(file);}
    }
    for(unsigned i=0;i<state.touched_count;++i)state.invocation[state.touched[i]]=0;
    state.touched_count=0;
}
inline void flush() {
    if(state.depth || !file_path[0] || frequency<=0)return;
    char buffer[maximum*256];size_t used=0;ULONGLONG now=GetTickCount64();
    unsigned count;AcquireSRWLockShared(&registry_lock);count=registered;ReleaseSRWLockShared(&registry_lock);
    for(unsigned i=0;i<count;++i) {const Entry &e=state.values[i];if(!e.calls)continue;
        int n=_snprintf_s(buffer+used,sizeof(buffer)-used,_TRUNCATE,
            "%llu,%lu,%llu,%s,%llu,%.6f,%.6f,%.6f,%llu\r\n",now,GetCurrentThreadId(),state.sequence,names[i],
            e.calls,1000.0*e.total/frequency,1000.0*e.self/frequency,1000.0*e.maximum/frequency,now-state.window);
        if(n<0)return;used+=static_cast<size_t>(n);
    }
    if(!used)return;
    HANDLE file=CreateFileW(file_path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return;
    DWORD written=0;BOOL ok=WriteFile(file,buffer,static_cast<DWORD>(used),&written,nullptr);CloseHandle(file);
    if(ok && written==used) {memset(state.values,0,sizeof(state.values));state.window=now;++state.sequence;++state.writes;}
}
struct Scope {
    unsigned slot,frame,token;LONGLONG begin;bool active;
    explicit Scope(const Key &key):slot(key.slot),frame(state.depth),token(0),begin(0),active(frequency>0 && slot<maximum && state.depth<128) {
        crumb(key.slot<maximum?names[key.slot]:"unknown",true);
        if(!active)return;
        if(!state.window)state.window=GetTickCount64();state.frames[state.depth++]={};
        token=ledger::enter(key.ledger_key);
        LARGE_INTEGER q;QueryPerformanceCounter(&q);begin=q.QuadPart;
    }
    void retarget(const Key &key) {if(active)ledger::retarget(token,key.ledger_key);}   // ledger only; the per-DLL table keeps the first key
    ~Scope() {
        crumb(slot<maximum?names[slot]:"unknown",false);
        if(!active)return;
        ledger::leave(token);
        LARGE_INTEGER q;QueryPerformanceCounter(&q);LONGLONG elapsed=q.QuadPart-begin;
        Entry &e=state.values[slot];++e.calls;e.total+=elapsed;
        const LONGLONG self=elapsed>state.frames[frame].children?elapsed-state.frames[frame].children:0;
        e.self+=self;
        if(elapsed>e.maximum)e.maximum=elapsed;
        --state.depth;if(state.depth) {state.frames[state.depth-1].children+=elapsed;note_child(slot,self);}
        else {long_root(slot,elapsed,self);if(GetTickCount64()-state.window>=1000)flush();}
    }
};
// Profiler overhead per scope pair (ledger + per-DLL table, crumbs off as in the measured run): 200000 empty nested scopes
// at start; the report multiplies calls by pair_ns. The calibration keys are skipped by the report.
inline void calibrate() {
    if(frequency<=0 || !ledger::get())return;
    static const Key outer("cost:calibration_outer"),inner("cost:calibration");
    LARGE_INTEGER a,b;
    // pair_ns is stored before the outer scope exits: that depth-0 exit is the first flush and writes the header (local321 wrote 0).
    {Scope o(outer);QueryPerformanceCounter(&a);for(unsigned i=0;i<200000;++i) {Scope s(inner);}QueryPerformanceCounter(&b);
     const double ns=1e9*static_cast<double>(b.QuadPart-a.QuadPart)/frequency/200000.0;
     if(ns>ledger::block->pair_ns)ledger::block->pair_ns=ns;}   // the slower DLL's figure
}
}
#endif
#ifdef RUNTIME_COST_PROFILE   // the macros: both sides
#define COST_JOIN_INNER(a,b) a##b
#define COST_JOIN(a,b) COST_JOIN_INNER(a,b)
#define COST_SCOPE_INDEX(name,n) static const costprofile::Key COST_JOIN(cost_key_,n)(name); costprofile::Scope COST_JOIN(cost_scope_,n)(COST_JOIN(cost_key_,n))
#define COST_SCOPE(name) COST_SCOPE_INDEX(name,__COUNTER__)
// Ledger kinds (2026-11-24): COST_ORIG = the hooked original called through by a mod wrapper, COST_EXTRA = an original call the
// mod adds, COST_PROBE = a profile-only wrapper around original work (day stages, AI roots, the original day frame).
#define COST_KIND_INDEX(name,kind,n) static const costprofile::Key COST_JOIN(cost_key_,n)(name,costprofile::ledger::kind); costprofile::Scope COST_JOIN(cost_scope_,n)(COST_JOIN(cost_key_,n))
#define COST_ORIG(name) COST_KIND_INDEX(name,OrigPass,__COUNTER__)
#define COST_EXTRA(name) COST_KIND_INDEX(name,OrigExtra,__COUNTER__)
#define COST_PROBE(name) COST_KIND_INDEX(name,Probe,__COUNTER__)
#define COST_LOGIC_DAY(day) costprofile::ledger::set_logic_day(day)
#ifndef NO_RUNTIME_LOG
#define COST_CRUMB(name,value) costprofile::crumb(name,costprofile::Enter,reinterpret_cast<uintptr_t>(value))
#else
#define COST_CRUMB(name,value) do {} while(0)
#endif
#else
#define COST_SCOPE(name) do {} while(0)
#define COST_ORIG(name) do {} while(0)
#define COST_EXTRA(name) do {} while(0)
#define COST_PROBE(name) do {} while(0)
#define COST_LOGIC_DAY(day) do {} while(0)
#define COST_CRUMB(name,value) do {} while(0)
#endif
