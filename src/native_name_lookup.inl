// Optional, independently guarded replacement of the original name scan
// E09910 (see name_lookup.h). Runs on whichever game thread calls E09910;
// no worker or remote call. The entry is a full replacement: its first
// instruction (MOV [RSP+10],RBP, five bytes) becomes JMP rel32 -> FF25 relay.
// The relay changes no stack, so the original .pdata still unwinds offset 0.
#include "name_lookup.h"
#include <intrin.h>
#ifndef NO_RUNTIME_LOG
// local346 one-run measurement (U51, user 2026-11-30, no A/B runs): with [progress_native] profile=1 (dev group) every 64th
// call on a thread runs this kernel and the original E0BF80 (through a gate: its first instruction, then JMP entry+5) on the
// same arguments, in alternating order, and returns the original's answer. Per game day: name_lookup_shadow_day (samples,
// answers that differ, samples x 64 = calls), name_lookup_shadow_ns (original ns per call, kernel ns per call, original us in
// all = shadow overhead). TSC deltas, converted with the TSC/QPC ratio measured since install.
using NameFind=unsigned char *(__fastcall *)(unsigned char *,const char *);
static NameFind name_lookup_original;
static bool name_shadow_on;
static thread_local unsigned name_shadow_seq;
struct NameShadow {int day=-1;unsigned samples=0,differ=0;unsigned long long original=0,kernel=0;};
static NameShadow name_shadow;
static SRWLOCK name_shadow_lock=SRWLOCK_INIT;
static LARGE_INTEGER name_shadow_qpc0,name_shadow_frequency;
static unsigned long long name_shadow_tsc0;
static double name_shadow_ns_per_tick() {
    LARGE_INTEGER now;QueryPerformanceCounter(&now);const unsigned long long tsc=__rdtsc();
    const double ns=static_cast<double>(now.QuadPart-name_shadow_qpc0.QuadPart)*1e9/static_cast<double>(name_shadow_frequency.QuadPart);
    return tsc>name_shadow_tsc0?ns/static_cast<double>(tsc-name_shadow_tsc0):0.0;
}
static void name_shadow_log(const NameShadow &s) {
    if(!s.samples)return;
    const double scale=name_shadow_ns_per_tick();
    log_event("name_lookup_shadow_day",s.samples,s.differ,s.samples*64u);
    log_event("name_lookup_shadow_ns",static_cast<unsigned>(static_cast<double>(s.original)*scale/s.samples),
              static_cast<unsigned>(static_cast<double>(s.kernel)*scale/s.samples),static_cast<unsigned>(static_cast<double>(s.original)*scale/1000.0));
}
__declspec(noinline) static unsigned char *name_lookup_shadow(unsigned char *table,const char *key,bool kernel_first) {
    unsigned char *mine,*theirs;unsigned long long kernel,original;
    if(kernel_first) {
        const unsigned long long t0=__rdtsc();mine=name_lookup::find(table,key);
        const unsigned long long t1=__rdtsc();theirs=name_lookup_original(table,key);
        kernel=t1-t0;original=__rdtsc()-t1;
    } else {
        const unsigned long long t0=__rdtsc();theirs=name_lookup_original(table,key);
        const unsigned long long t1=__rdtsc();mine=name_lookup::find(table,key);
        original=t1-t0;kernel=__rdtsc()-t1;
    }
    const DWORD error=GetLastError();
    NameShadow done;
    AcquireSRWLockExclusive(&name_shadow_lock);
    const int day=static_cast<int>(log_day);
    if(day!=name_shadow.day) {done=name_shadow;name_shadow=NameShadow{};name_shadow.day=day;}
    ++name_shadow.samples;name_shadow.original+=original;name_shadow.kernel+=kernel;if(mine!=theirs)++name_shadow.differ;
    ReleaseSRWLockExclusive(&name_shadow_lock);
    if(done.day>=0)name_shadow_log(done);   // outside the lock
    SetLastError(error);
    return theirs;
}
#endif
static unsigned char *__fastcall name_lookup_entry(unsigned char *table,const char *key) { COST_SCOPE("perf_name_lookup_entry");
#if !defined(NO_RUNTIME_LOG) && defined(APPEAR_PROBE)
    if(appear_probe::current) {   // army appearance parts (native_cost_profile.h)
        LARGE_INTEGER p0,p1;QueryPerformanceCounter(&p0);
        unsigned char *found=name_lookup::find(table,key);
        QueryPerformanceCounter(&p1);appear_probe::name(p1.QuadPart-p0.QuadPart);return found;
    }
#endif
#ifndef NO_RUNTIME_LOG
    if(name_shadow_on) {
        const unsigned n=++name_shadow_seq;
        if((n&63)==7)return name_lookup_shadow(table,key,(n&64)!=0);
    }
#endif
    return name_lookup::find(table,key);
}
static bool name_lookup_guards_match() {
    using namespace name_lookup;
    return !ga::mcmp_at(image,entry_rva,entry_bytes,sizeof(entry_bytes)) &&
           !ga::mcmp_at(image,compare_rva,compare_bytes,sizeof(compare_bytes));
}
#ifndef NO_RUNTIME_LOG
// local5 diagnostic: which array failed and the first differing byte of the running image against this build's exact bytes.
// name_lookup_guard_detail(array 1 entry / 2 compare, first differing offset or 0xFFFF, rva).
static void name_lookup_guard_detail() {
    using namespace name_lookup;
    const struct {unsigned rva;const unsigned char *bytes;unsigned size;} arrays[]={{entry_rva,entry_bytes,sizeof(entry_bytes)},{compare_rva,compare_bytes,sizeof(compare_bytes)}};
    for(unsigned i=0;i<2;++i) {
        unsigned first=0xFFFF;
        for(unsigned k=0;k<arrays[i].size && first==0xFFFF;++k)if(ga::mcmp_at(image,arrays[i].rva+k,arrays[i].bytes+k,1))first=k;
        if(ga::mcmp_at(image,arrays[i].rva,arrays[i].bytes,arrays[i].size) || first!=0xFFFF)
            log_event("name_lookup_guard_detail",i+1,first,arrays[i].rva);
    }
}
#endif
static bool install_name_lookup() {
    // Switched by [performance] name_lookup (caller); the old [name_lookup] enabled duplicate is no longer read (2026-11-03).
    if(!name_lookup_guards_match()) {
        log_event("name_lookup_guard_rejected");
#ifndef NO_RUNTIME_LOG
        name_lookup_guard_detail();
#endif
        return false;
    }
    Obj relay=allocate_near(image+name_lookup::entry_rva);if(!relay)return false;
    absolute_jump(relay,reinterpret_cast<void *>(&name_lookup_entry));
#ifndef NO_RUNTIME_LOG
    // local346 gate to the original: MOV [RSP+10],RBP (no stack change, no relative operand), then JMP entry+5
    memcpy(relay+32,name_lookup::entry_bytes,5);absolute_jump(relay+37,image+name_lookup::entry_rva+5);
    name_lookup_original=reinterpret_cast<NameFind>(relay+32);
    name_shadow_on=diagnostic_logging && dev_group() && mod_setting(L"progress_native",L"profile",0,L"progress_native.ini")!=0 &&
                   QueryPerformanceFrequency(&name_shadow_frequency) && name_shadow_frequency.QuadPart>0;
    QueryPerformanceCounter(&name_shadow_qpc0);name_shadow_tsc0=__rdtsc();
#endif
    CodeLink link;DWORD old;
    if(!prepare_link(link,name_lookup::entry_rva,0xE9,relay) || !VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) ||
       !FlushInstructionCache(GetCurrentProcess(),relay,64)) {VirtualFree(relay,0,MEM_RELEASE);return false;}
    // A failed 16-byte swap leaves the original block; the relay is kept in
    // case another thread observed a published block during the attempt.
    if(!publish_link(link)) {log_event("name_lookup_publish_rejected");return false;}
#ifndef NO_RUNTIME_LOG
    log_event("name_lookup_hook_installed",name_shadow_on?1u:0u,0,0);
#endif
    return true;
}
