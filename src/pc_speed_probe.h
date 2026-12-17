#pragma once
// Why did the whole game get slower (s62d, user 2026-12-16 「특정세이브에서 렉이 엄청심하네」)? In four runs of 2026-12-16 the cost per call of
// untouched original functions stepped between two levels (time_update 10 -> 17 us, city frames 1.1 -> 1.9 us, small ones only x1.2)
// within one second and stepped back in the same process. The log could not tell a slower core, slower memory and a busy other program
// apart. This probe does, in one run: every 5 s, on its own thread, it times two fixed pieces of work that never change and reads who
// used the processors in between. Reads only (no game memory, no game call, no hook); it changes nothing.
//   pc_speed : army = ns for 1000 steps of register-only work (core clock, or a sibling thread on the same core),
//              value = 0.1 ns per step through 1 MB in random order, read once before (shared cache), hex = through 48 MB (memory)
//   pc_load  : army = other programs' share of all processors, value = the game's (both per mille), hex = bit 0 the game's window is in
//              front, bit 1 mains power
//   pc_top   : the three busiest other programs: army = process id, value = ms of CPU in the window, hex = first four letters of its name
//   pc_thread: the four busiest threads of the game: army = thread id, value = ms of CPU in the window, hex = context switches
// pc_load, pc_top and pc_thread every 15 s (the system's list of processes takes most of the time).
// Diagnostic builds only, [diagnostics] cost_profile=1 (started by stall_sampler::start).
#include <windows.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
namespace pc_speed_probe {
// --- the two fixed pieces of work -----------------------------------------------------------------------------------------------
constexpr unsigned kStep=64;   // one cache line per step
inline volatile uint64_t sink;
inline uint64_t register_work(unsigned steps) {   // every step waits for the one before: multiply and add, no memory
    uint64_t x=0x9E3779B97F4A7C15ull;
    for(unsigned i=0;i<steps;++i)x=x*6364136223846793005ull+i;
    return x;
}
// One closed ring through every line of the block, in an order the prefetchers cannot follow (Sattolo's shuffle: a single cycle).
inline void make_ring(uint8_t *block,unsigned lines) {
    uint32_t *const order=static_cast<uint32_t *>(VirtualAlloc(nullptr,lines*sizeof(uint32_t),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!order) {for(unsigned i=0;i<lines;++i)*reinterpret_cast<uint32_t *>(block+size_t(i)*kStep)=(i+1)%lines;return;}
    for(unsigned i=0;i<lines;++i)order[i]=i;
    uint64_t r=88172645463325252ull;
    for(unsigned i=lines-1;i>0;--i) {
        r^=r<<13;r^=r>>7;r^=r<<17;
        const unsigned j=static_cast<unsigned>(r%i);const uint32_t t=order[i];order[i]=order[j];order[j]=t;
    }
    for(unsigned i=0;i<lines;++i)*reinterpret_cast<uint32_t *>(block+size_t(i)*kStep)=order[i];
    VirtualFree(order,0,MEM_RELEASE);
}
inline unsigned walk(const uint8_t *block,unsigned at,unsigned steps) {
    for(unsigned i=0;i<steps;++i)at=*reinterpret_cast<const uint32_t *>(block+size_t(at)*kStep);
    return at;
}
// --- who used the processors: NtQuerySystemInformation(SystemProcessInformation), the documented head of each record plus the times ---
struct Thread {LARGE_INTEGER kernel,user,created;ULONG waited;void *start;HANDLE process,thread;LONG priority,base;ULONG switches,state,reason;};
struct Process {
    ULONG next,threads;LARGE_INTEGER private_set;ULONG hard_faults,thread_peak;ULONGLONG cycles;LARGE_INTEGER created,user,kernel;
    USHORT name_bytes,name_max;const wchar_t *name;LONG base;HANDLE id,parent;ULONG handles,session;ULONG_PTR key;
    SIZE_T peak_virtual,virtual_size;ULONG faults;SIZE_T sizes[9];LARGE_INTEGER io[6];
    Thread thread[1];
};
static_assert(sizeof(Thread)==80 && offsetof(Process,name_bytes)==56 && offsetof(Process,id)==80 && offsetof(Process,thread)==256,"x64 layout");
inline unsigned letters(const Process &p) {   // "sams" -> 0x73616D73: readable in the log's hex field
    unsigned v=0;
    for(unsigned i=0;i<4;++i) {
        const wchar_t c=p.name && i<p.name_bytes/sizeof(wchar_t)?p.name[i]:L' ';
        v=v<<8|(c>=0x20 && c<0x7F?static_cast<unsigned>(c):'?');
    }
    return v;
}
struct Seen {uint32_t id;uint64_t created,used;};
struct Use {uint32_t id;unsigned ms,extra;};
constexpr unsigned kProcesses=1024,kThreads=512,kTopProcesses=3,kTopThreads=4;
struct Book {
    Seen process[kProcesses],thread[kThreads];unsigned processes,threads;   // the reading before
    bool ready;
};
struct Report {uint64_t others,game;Use process[kTopProcesses],thread[kTopThreads];};   // others/game in 100 ns
inline uint64_t before(const Seen *list,unsigned count,uint32_t id,uint64_t created,uint64_t used) {   // new since then: count from 0
    for(unsigned i=0;i<count;++i)if(list[i].id==id && list[i].created==created)return list[i].used<=used?list[i].used:used;
    return 0;
}
template<unsigned N> inline void rank(Use (&top)[N],const Use &u) {
    if(!u.ms)return;
    for(unsigned i=0;i<N;++i)if(u.ms>top[i].ms) {for(unsigned j=N-1;j>i;--j)top[j]=top[j-1];top[i]=u;return;}
}
// Compares one snapshot with the book and leaves the snapshot in it. False on the first reading (nothing to compare with).
inline bool compare(Book &book,const uint8_t *data,uint32_t self,Report &out) {
    static Seen next_process[kProcesses],next_thread[kThreads];unsigned np=0,nt=0;
    out={};
    for(const uint8_t *at=data;;) {
        const Process &p=*reinterpret_cast<const Process *>(at);
        const uint32_t id=static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p.id));
        if(id) {   // 0 = idle
            const uint64_t used=static_cast<uint64_t>(p.kernel.QuadPart+p.user.QuadPart),created=static_cast<uint64_t>(p.created.QuadPart);
            const uint64_t d=used-before(book.process,book.processes,id,created,used);
            if(id==self) {
                out.game=d;
                for(ULONG i=0;i<p.threads;++i) {
                    const Thread &t=p.thread[i];
                    const uint32_t tid=static_cast<uint32_t>(reinterpret_cast<uintptr_t>(t.thread));
                    const uint64_t u=static_cast<uint64_t>(t.kernel.QuadPart+t.user.QuadPart),c=static_cast<uint64_t>(t.created.QuadPart);
                    rank(out.thread,{tid,static_cast<unsigned>((u-before(book.thread,book.threads,tid,c,u))/10000),t.switches});
                    if(nt<kThreads)next_thread[nt++]={tid,c,u};
                }
            } else {out.others+=d;rank(out.process,{id,static_cast<unsigned>(d/10000),letters(p)});}
            if(np<kProcesses)next_process[np++]={id,created,used};
        }
        if(!p.next)break;
        at+=p.next;
    }
    const bool first=!book.ready;
    memcpy(book.process,next_process,np*sizeof(Seen));book.processes=np;
    memcpy(book.thread,next_thread,nt*sizeof(Seen));book.threads=nt;book.ready=true;
    return !first;
}
// --- the thread -----------------------------------------------------------------------------------------------------------------
using Log=void (*)(const char *name,unsigned army,unsigned value,unsigned hex);
using Query=LONG (NTAPI *)(int,void *,ULONG,ULONG *);
constexpr unsigned kCacheBytes=1u<<20,kMemoryBytes=48u<<20,kCacheLines=kCacheBytes/kStep,kMemoryLines=kMemoryBytes/kStep,kWalk=4000,kWork=100000,kListEvery=3;
struct Probe {
    Log log;Query query;uint8_t *cache,*memory,*data;ULONG data_size;unsigned at_cache,at_memory,processors;double tick_ns;
    LONGLONG last;unsigned readings;Book book;
};
inline Probe probe;
inline LONGLONG now() {LARGE_INTEGER t;QueryPerformanceCounter(&t);return t.QuadPart;}
inline bool prepare(Log log) {
    Probe &p=probe;p.log=log;
    p.query=reinterpret_cast<Query>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQuerySystemInformation"));
    p.data_size=4u<<20;
    p.cache=static_cast<uint8_t *>(VirtualAlloc(nullptr,kCacheBytes,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    p.memory=static_cast<uint8_t *>(VirtualAlloc(nullptr,kMemoryBytes,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    p.data=static_cast<uint8_t *>(VirtualAlloc(nullptr,p.data_size,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!log || !p.query || !p.cache || !p.memory || !p.data)return false;
    make_ring(p.cache,kCacheLines);make_ring(p.memory,kMemoryLines);
    LARGE_INTEGER f;QueryPerformanceFrequency(&f);p.tick_ns=1e9/static_cast<double>(f.QuadPart);
    SYSTEM_INFO s={};GetSystemInfo(&s);p.processors=s.dwNumberOfProcessors?s.dwNumberOfProcessors:1;
    return true;
}
inline void reading() {
    Probe &p=probe;
    LONGLONG core=0,shared=0,memory=0;
    p.at_cache=walk(p.cache,p.at_cache,kCacheLines);   // brings the block into the cache
    for(unsigned i=0;i<4;++i) {   // the shortest of four: an interrupted round does not count
        LONGLONG a=now();sink=register_work(kWork);LONGLONG b=now();if(!i || b-a<core)core=b-a;
        a=now();p.at_cache=walk(p.cache,p.at_cache,kWalk);b=now();if(!i || b-a<shared)shared=b-a;
        a=now();p.at_memory=walk(p.memory,p.at_memory,kWalk);b=now();if(!i || b-a<memory)memory=b-a;
    }
    sink=p.at_cache+p.at_memory;
    const auto per=[&](LONGLONG t,double steps,double scale){return static_cast<unsigned>(static_cast<double>(t)*p.tick_ns*scale/steps+0.5);};
    p.log("pc_speed",per(core,kWork,1000.0),per(shared,kWalk,10.0),per(memory,kWalk,10.0));
    if(p.readings++%kListEvery)return;
    ULONG need=0;
    if(p.query(5,p.data,p.data_size,&need)<0)return;
    const LONGLONG t=now();const double window=static_cast<double>(t-p.last)*p.tick_ns/100.0*p.processors;p.last=t;   // 100 ns of all processors
    static Report r;
    if(!compare(p.book,p.data,GetCurrentProcessId(),r) || window<=0)return;
    DWORD front=0;GetWindowThreadProcessId(GetForegroundWindow(),&front);
    SYSTEM_POWER_STATUS power={};GetSystemPowerStatus(&power);
    p.log("pc_load",static_cast<unsigned>(static_cast<double>(r.others)*1000.0/window+0.5),static_cast<unsigned>(static_cast<double>(r.game)*1000.0/window+0.5),
          (front==GetCurrentProcessId()?1u:0u)|(power.ACLineStatus==1?2u:0u));
    for(const Use &u:r.process)if(u.ms>=50)p.log("pc_top",u.id,u.ms,u.extra);
    for(const Use &u:r.thread)if(u.ms>=50)p.log("pc_thread",u.id,u.ms,u.extra);
}
inline DWORD WINAPI run(void *) {
    if(!prepare(probe.log)) {if(probe.log)probe.log("pc_speed_probe",0,0,0);return 0;}
    probe.log("pc_speed_probe",1,probe.processors,0);
    for(;;) {reading();Sleep(5000);}
}
inline void start(Log log) {
    probe.log=log;
    if(HANDLE h=CreateThread(nullptr,0,run,nullptr,0,nullptr))CloseHandle(h);
}
}
