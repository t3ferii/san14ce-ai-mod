// First-run capture core (local343, user 2026-11-27 "INT3 승인", "원작만 조사하는데 미포착함수가 있으면 안돼지").
// No game dependency: tests/ai_capture_fixture.cpp runs this file on the fixture's own image. The game side is in
// native_ai_trace.inl (namespace fn::cap, [diagnostics] ai_trace_capture=1, diagnostic builds only).
//   sites  one INT3 (0xCC) at the start of every function in the image's exception directory (.pdata primary entries)
//          plus caller-given extras (leaf functions without .pdata). Chained entries are never armed (local345): they
//          are pieces of a function whose primary entry already carries the INT3, and their start can be data, not an
//          instruction - in the game EXE 11 of them start at a switch jump table right after the function body (A3ECA4
//          in A3E840: the INT3 turned case 1's target A3E8F0 into A3E8CC, mid-instruction, crash in local344) and 22
//          more lie outside every function body. The byte under it is kept. The
//          first run raises EXCEPTION_BREAKPOINT; the vectored handler puts the byte back, records the hit once (day,
//          capture id, thread, caller, scope) and runs the instruction again. Nothing else in the game changes.
//   clone  PssCaptureSnapshot(PSS_CAPTURE_VA_CLONE): copy-on-write clone of the address space (turn start).
//   store  writer thread: every committed readable private page and EXE image page of a clone, 4 KiB each. A page
//          whose content hash equals the last stored copy for the same address is not written again; all-zero pages
//          are not stored. INT3 bytes are put back in the stored image pages (the clone sees the armed code).
// Files (one folder per run): store.bin = raw pages (page i at i*4096); cap_<id>_d<day>.idx = CapHeader + CapRun[];
// cap_<id>_d<day>.csv = every region of the clone (taken or not), for classifying a later lift fault address.
#pragma once
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <algorithm>
#include <string>
#include <vector>

namespace ai_capture {
enum : uint8_t {kKindPrimary=0,kKindChained=1,kKindExtra=2};
enum : uint8_t {kScopeWindow=1,kScopeAi=2,kScopeTurnThread=4,kScopeNoCaller=8};
struct Hit {uint32_t day,cap,tid,caller;uint8_t flags;};
struct Sites {
    uintptr_t base=0;
    uint32_t n=0;
    uint32_t *rva=nullptr;            // sorted, unique
    uint8_t *orig=nullptr,*kind=nullptr;
    volatile LONG *seen=nullptr;      // bitmap
    Hit *hit=nullptr;                 // per site, written once (first hit)
    volatile LONG *order=nullptr;     // hit order: site index + 1 (0 = slot claimed, record not published yet)
    volatile LONG hits=0;
    uint32_t primary=0,extra=0,skipped_chained=0,skipped_cc=0,skipped_filter=0,skipped_section=0;
};
static Sites g_sites;
static volatile LONG g_day,g_cap,g_restore_fail;
static uint8_t (*g_scope)()=nullptr;  // scope flags of the faulting thread (game glue); called inside the handler
static PVOID g_veh;

// ---- sites from the exception directory ------------------------------------------------------------------------
static const IMAGE_NT_HEADERS *nt_of(uintptr_t base) {
    return reinterpret_cast<const IMAGE_NT_HEADERS *>(base+reinterpret_cast<const IMAGE_DOS_HEADER *>(base)->e_lfanew);
}
static bool exec_rva(uintptr_t base,uint32_t rva) {
    const IMAGE_NT_HEADERS *nt=nt_of(base);const IMAGE_SECTION_HEADER *s=IMAGE_FIRST_SECTION(nt);
    for(unsigned k=0;k<nt->FileHeader.NumberOfSections;++k)
        if((s[k].Characteristics&IMAGE_SCN_MEM_EXECUTE) && rva>=s[k].VirtualAddress && rva<s[k].VirtualAddress+s[k].Misc.VirtualSize)return true;
    return false;
}
// filter(rva) false = leave this site out (the game glue: inside one of the trace's own 5-byte entry patches;
// the fixture: anything but its test functions)
static bool build(uintptr_t base,const uint32_t *extras,unsigned n_extras,bool (*filter)(uint32_t)) {
    Sites &s=g_sites;s.base=base;
    const IMAGE_NT_HEADERS *nt=nt_of(base);
    const IMAGE_DATA_DIRECTORY &d=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    const auto *rf=reinterpret_cast<const RUNTIME_FUNCTION *>(base+d.VirtualAddress);
    const unsigned count=d.VirtualAddress?d.Size/sizeof(RUNTIME_FUNCTION):0;
    std::vector<uint64_t> list;list.reserve(count+n_extras);   // rva<<8 | kind
    for(unsigned i=0;i<count;++i) {
        const uint32_t u=rf[i].UnwindData;
        const bool chained=(u&1) || ((*reinterpret_cast<const uint8_t *>(base+(u&~1u))>>3)&UNW_FLAG_CHAININFO);
        if(chained){++s.skipped_chained;continue;}   // may start at data (jump table), see the header
        list.push_back(static_cast<uint64_t>(rf[i].BeginAddress)<<8|kKindPrimary);
    }
    for(unsigned i=0;i<n_extras;++i)if(extras[i])list.push_back(static_cast<uint64_t>(extras[i])<<8|kKindExtra);
    std::sort(list.begin(),list.end());   // same rva: the lowest kind (primary) first
    std::vector<uint64_t> keep;keep.reserve(list.size());
    for(size_t i=0;i<list.size();++i) {
        const uint32_t rva=static_cast<uint32_t>(list[i]>>8);
        if(!keep.empty() && static_cast<uint32_t>(keep.back()>>8)==rva)continue;
        if(!exec_rva(base,rva)){++s.skipped_section;continue;}
        if(filter && !filter(rva)){++s.skipped_filter;continue;}
        if(*reinterpret_cast<const uint8_t *>(base+rva)==0xCC){++s.skipped_cc;continue;}
        keep.push_back(list[i]);
    }
    s.n=static_cast<uint32_t>(keep.size());
    if(!s.n)return false;
    s.rva=new uint32_t[s.n];s.orig=new uint8_t[s.n];s.kind=new uint8_t[s.n];
    s.seen=new LONG[(s.n+31)/32]();s.hit=new Hit[s.n]();s.order=new LONG[s.n]();
    for(uint32_t i=0;i<s.n;++i) {
        s.rva[i]=static_cast<uint32_t>(keep[i]>>8);s.kind[i]=static_cast<uint8_t>(keep[i]&0xFF);
        s.orig[i]=*reinterpret_cast<const uint8_t *>(base+s.rva[i]);
        if(s.kind[i]==kKindPrimary)++s.primary;else ++s.extra;
    }
    return true;
}
static int find(uint32_t rva) {
    const Sites &s=g_sites;const uint32_t *p=std::lower_bound(s.rva,s.rva+s.n,rva);
    return p!=s.rva+s.n && *p==rva?static_cast<int>(p-s.rva):-1;
}
inline bool seen(uint32_t i){return (g_sites.seen[i>>5]>>(i&31))&1;}

// ---- breakpoint handler ------------------------------------------------------------------------------------------
// No lock, no allocation, no game call. The byte goes back through WriteProcessMemory (also for a page that another
// writer turned read-only again; VirtualProtect + store as the fallback); when both fail the INT3 stays and runs again. Threads that
// raced on the same INT3 all arrive here and only restore.
static LONG CALLBACK handler(EXCEPTION_POINTERS *e) {
    if(e->ExceptionRecord->ExceptionCode!=EXCEPTION_BREAKPOINT)return EXCEPTION_CONTINUE_SEARCH;
    const Sites &s=g_sites;
    const uintptr_t a=reinterpret_cast<uintptr_t>(e->ExceptionRecord->ExceptionAddress);
    if(!s.n || a<s.base || a-s.base>=0xFFFFFFFFull)return EXCEPTION_CONTINUE_SEARCH;
    const int i=find(static_cast<uint32_t>(a-s.base));
    if(i<0)return EXCEPTION_CONTINUE_SEARCH;
    if(*reinterpret_cast<volatile uint8_t *>(a)==0xCC) {
        SIZE_T done=0;
        if(!WriteProcessMemory(GetCurrentProcess(),reinterpret_cast<void *>(a),&s.orig[i],1,&done) || done!=1) {
            DWORD old=0;   // fallback: make the page writable again ourselves
            if(VirtualProtect(reinterpret_cast<void *>(a),1,PAGE_EXECUTE_READWRITE,&old)){*reinterpret_cast<volatile uint8_t *>(a)=s.orig[i];FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void *>(a),1);}
            else if(InterlockedIncrement(&g_restore_fail)>100000)return EXCEPTION_CONTINUE_SEARCH;   // a crash with a dump, not an endless INT3 loop
        }
    }
    if(!InterlockedBitTestAndSet(&g_sites.seen[i>>5],i&31)) {
        Hit &h=g_sites.hit[i];
        h.day=static_cast<uint32_t>(g_day);h.cap=static_cast<uint32_t>(g_cap);h.tid=GetCurrentThreadId();
        const uint64_t ret=*reinterpret_cast<const uint64_t *>(e->ContextRecord->Rsp);   // function entry: the return address
        uint8_t flags=g_scope?g_scope():0;
        if(ret<s.base || ret-s.base>=0xFFFFFFFFull){h.caller=0;flags|=kScopeNoCaller;}
        else h.caller=static_cast<uint32_t>(ret-s.base);
        h.flags=flags;
        const LONG k=InterlockedIncrement(&g_sites.hits)-1;
        InterlockedExchange(&g_sites.order[k],i+1);   // publish after the record
    }
    e->ContextRecord->Rip=a;
    return EXCEPTION_CONTINUE_EXECUTION;
}
// Register the handler first, then write the INT3s. Executable sections stay writable afterwards (the handler's write
// takes the fast path); orig[i] is read before its INT3 goes in, so a hit right after the write finds it.
static unsigned arm() {
    Sites &s=g_sites;if(!s.n)return 0;
    if(!g_veh)g_veh=AddVectoredExceptionHandler(1,&handler);
    if(!g_veh)return 0;
    const IMAGE_NT_HEADERS *nt=nt_of(s.base);const IMAGE_SECTION_HEADER *sec=IMAGE_FIRST_SECTION(nt);
    for(unsigned k=0;k<nt->FileHeader.NumberOfSections;++k)
        if(sec[k].Characteristics&IMAGE_SCN_MEM_EXECUTE) {
            DWORD old=0;VirtualProtect(reinterpret_cast<void *>(s.base+sec[k].VirtualAddress),sec[k].Misc.VirtualSize,PAGE_EXECUTE_READWRITE,&old);
        }
    unsigned armed=0;
    for(uint32_t i=0;i<s.n;++i) {
        volatile uint8_t *p=reinterpret_cast<volatile uint8_t *>(s.base+s.rva[i]);
        if(*p!=s.orig[i])continue;   // changed since build (left out, its seen bit stays clear)
        *p=0xCC;++armed;
    }
    FlushInstructionCache(GetCurrentProcess(),nullptr,0);
    return armed;
}

// ---- address-space clone (PssCaptureSnapshot, resolved at run time) ---------------------------------------------
typedef DWORD(WINAPI *PssCaptureFn)(HANDLE,DWORD,DWORD,void **);
typedef DWORD(WINAPI *PssQueryFn)(void *,int,void *,DWORD);
typedef DWORD(WINAPI *PssFreeFn)(HANDLE,void *);
struct Clone {void *snap=nullptr;HANDLE va=nullptr;};
static bool take_clone(Clone &c,DWORD *err) {
    static PssCaptureFn cap;static PssQueryFn query;static PssFreeFn freer;
    if(!cap) {
        HMODULE k=GetModuleHandleW(L"kernel32.dll");
        cap=reinterpret_cast<PssCaptureFn>(GetProcAddress(k,"PssCaptureSnapshot"));
        query=reinterpret_cast<PssQueryFn>(GetProcAddress(k,"PssQuerySnapshot"));
        freer=reinterpret_cast<PssFreeFn>(GetProcAddress(k,"PssFreeSnapshot"));
        if(!cap || !query || !freer){cap=nullptr;*err=ERROR_PROC_NOT_FOUND;return false;}
    }
    void *h=nullptr;
    DWORD r=cap(GetCurrentProcess(),1/*PSS_CAPTURE_VA_CLONE*/,0,&h);
    if(r!=ERROR_SUCCESS){*err=r;return false;}
    struct {HANDLE va;} info{};
    r=query(h,1/*PSS_QUERY_VA_CLONE_INFORMATION*/,&info,sizeof info);
    if(r!=ERROR_SUCCESS || !info.va){freer(GetCurrentProcess(),h);*err=r?r:ERROR_INVALID_HANDLE;return false;}
    c.snap=h;c.va=info.va;*err=0;return true;
}
static void free_clone(Clone &c) {
    if(!c.snap)return;
    auto freer=reinterpret_cast<PssFreeFn>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"PssFreeSnapshot"));
    if(freer)freer(GetCurrentProcess(),c.snap);
    c.snap=nullptr;c.va=nullptr;
}

// ---- page store --------------------------------------------------------------------------------------------------
#pragma pack(push,1)
struct CapHeader {
    char magic[8];                 // "S14CAP1"
    uint32_t version,exe_stamp;    // 1
    uint64_t image_base,teb;       // game thread TEB = GS base (TLS reads in the lift)
    uint32_t day,thread,rng,cap;
    uint32_t tick,date,runs,pages; // runs = CapRun records after the header; pages = pages they list
    uint32_t new_pages,zero_pages,store_pages,flags;   // store_pages = store.bin pages after this capture
    uint64_t reserved[2];
};
struct CapRun {uint64_t addr;uint32_t count,first;};   // first = store page index of the first page; kZero = all-zero pages
#pragma pack(pop)
static_assert(sizeof(CapHeader)==96 && sizeof(CapRun)==16,"capture file layout");
static const uint32_t kZero=0xFFFFFFFFu;

static inline uint64_t rotl(uint64_t x,int r){return (x<<r)|(x>>(64-r));}
static uint64_t page_hash(const uint8_t *p,bool *zero) {   // xxh64-style lanes over one 4 KiB page
    const uint64_t P1=0x9E3779B185EBCA87ull,P2=0xC2B2AE3D27D4EB4Full,P3=0x165667B19E3779F9ull;
    const uint64_t *w=reinterpret_cast<const uint64_t *>(p);
    uint64_t v1=P1+P2,v2=P2,v3=0,v4=0-P1,any=0;
    for(unsigned i=0;i<512;i+=4) {
        any|=w[i]|w[i+1]|w[i+2]|w[i+3];
        v1=rotl(v1+w[i]*P2,31)*P1;v2=rotl(v2+w[i+1]*P2,31)*P1;v3=rotl(v3+w[i+2]*P2,31)*P1;v4=rotl(v4+w[i+3]*P2,31)*P1;
    }
    uint64_t h=rotl(v1,1)+rotl(v2,7)+rotl(v3,12)+rotl(v4,18);
    h^=h>>33;h*=P2;h^=h>>29;h*=P3;h^=h>>32;
    *zero=any==0;return h;
}
struct PageMap {   // page address -> (hash, store index); open addressing, VirtualAlloc'd (left out of the captures)
    struct Slot {uint64_t key,hash;uint32_t index,pad;};
    Slot *t=nullptr;size_t cap=0,used=0;
    static size_t slot_of(uint64_t key,size_t cap){return static_cast<size_t>(((key>>12)*0x9E3779B97F4A7C15ull)>>17)&(cap-1);}
    bool init(size_t c){t=static_cast<Slot *>(VirtualAlloc(nullptr,c*sizeof(Slot),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));cap=t?c:0;used=0;return t!=nullptr;}
    bool grow() {
        PageMap n;if(!n.init(cap*2))return false;
        for(size_t i=0;i<cap;++i)if(t[i].key){size_t j=slot_of(t[i].key,n.cap);while(n.t[j].key)j=(j+1)&(n.cap-1);n.t[j]=t[i];++n.used;}
        VirtualFree(t,0,MEM_RELEASE);*this=n;return true;
    }
    Slot *get(uint64_t key,bool *fresh) {   // nullptr = out of memory
        if((used+1)*10>cap*7 && !grow())return nullptr;
        size_t j=slot_of(key,cap);
        while(t[j].key && t[j].key!=key)j=(j+1)&(cap-1);
        *fresh=!t[j].key;if(*fresh){t[j].key=key;++used;}
        return &t[j];
    }
};
struct Stats {uint32_t regions,taken,pages,zero_pages,new_pages,reused,unreadable,runs;unsigned ms;};
enum Status {kWritten=1,kDiskLow=2,kStoreError=3,kNoMemory=4,kIdxError=5};
struct Store {
    wchar_t dir[MAX_PATH]={};
    HANDLE file=INVALID_HANDLE_VALUE;
    uint32_t pages=0;               // store.bin pages
    bool broken=false;              // a store write failed: every later capture fails (indices would be wrong)
    unsigned long long min_free=5ull<<30;
    PageMap map;
    uint8_t *in=nullptr,*out=nullptr;size_t out_n=0;
    static const size_t kIn=1u<<20,kOut=4u<<20;
    std::vector<CapRun> runs;
    std::vector<std::pair<uintptr_t,uintptr_t>> skip;   // [lo,hi) left out (the store's own buffers)
    bool open(const wchar_t *folder) {
        wcscpy_s(dir,folder);CreateDirectoryW(dir,nullptr);
        wchar_t p[MAX_PATH];if(swprintf_s(p,L"%s\\store.bin",dir)<0)return false;
        file=CreateFileW(p,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
        if(file==INVALID_HANDLE_VALUE)return false;
        in=static_cast<uint8_t *>(VirtualAlloc(nullptr,kIn,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
        out=static_cast<uint8_t *>(VirtualAlloc(nullptr,kOut,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
        if(!in || !out || !map.init(1u<<22))return false;
        runs.reserve(1u<<16);
        return true;
    }
    bool flush_out() {
        if(!out_n)return true;
        DWORD done=0;const bool ok=WriteFile(file,out,static_cast<DWORD>(out_n),&done,nullptr) && done==out_n;
        out_n=0;if(!ok)broken=true;return ok;
    }
    bool skipped(uintptr_t a)const {
        if(a>=reinterpret_cast<uintptr_t>(in) && a<reinterpret_cast<uintptr_t>(in)+kIn)return true;
        if(a>=reinterpret_cast<uintptr_t>(out) && a<reinterpret_cast<uintptr_t>(out)+kOut)return true;
        if(a>=reinterpret_cast<uintptr_t>(map.t) && a<reinterpret_cast<uintptr_t>(map.t)+map.cap*sizeof(PageMap::Slot))return true;
        for(auto &r:skip)if(a>=r.first && a<r.second)return true;
        return false;
    }
    static bool wanted(const MEMORY_BASIC_INFORMATION &m,uintptr_t image_base) {
        if(m.State!=MEM_COMMIT || !m.Protect || (m.Protect&(PAGE_GUARD|PAGE_NOACCESS|PAGE_NOCACHE|PAGE_WRITECOMBINE)))return false;
        return m.Type==MEM_PRIVATE || (m.Type==MEM_IMAGE && reinterpret_cast<uintptr_t>(m.AllocationBase)==image_base);
    }
    void add_page(uint64_t addr,uint32_t index) {
        if(!runs.empty()) {
            CapRun &r=runs.back();
            if(r.addr+static_cast<uint64_t>(r.count)*0x1000==addr && (index==kZero?r.first==kZero:(r.first!=kZero && r.first+r.count==index))){++r.count;return;}
        }
        runs.push_back(CapRun{addr,1,index});
    }
    bool disk_ok() {
        ULARGE_INTEGER f{};return !GetDiskFreeSpaceExW(dir,&f,nullptr,nullptr) || f.QuadPart>=min_free+kOut;
    }
    // One clone -> store pages + cap_<id>_d<day>.idx (+ .csv region list). head: magic/version/stamp/base/teb/day/
    // thread/rng/cap/tick/date filled by the caller. Sites (when given) put the INT3 bytes back in image pages.
    int write(HANDLE va,CapHeader head,uintptr_t image_base,const Sites *sites,Stats &st) {
        st=Stats{};const ULONGLONG t0=GetTickCount64();
        if(broken)return kStoreError;
        if(!disk_ok())return kDiskLow;
        runs.clear();
        int status=kWritten;
        std::string table;table.reserve(1u<<20);table+="base,size,state,protect,type,alloc_base,taken\n";
        SYSTEM_INFO si;GetSystemInfo(&si);
        for(uintptr_t p=reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);status==kWritten;) {
            MEMORY_BASIC_INFORMATION m;if(!VirtualQueryEx(va,reinterpret_cast<const void *>(p),&m,sizeof m))break;
            const uintptr_t start=reinterpret_cast<uintptr_t>(m.BaseAddress),next=start+m.RegionSize;
            const bool take=wanted(m,image_base);
            char row[128];
            sprintf_s(row,"%llX,%llX,%lX,%lX,%lX,%llX,%d\n",static_cast<unsigned long long>(start),static_cast<unsigned long long>(m.RegionSize),
                m.State,m.Protect,m.Type,static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(m.AllocationBase)),take?1:0);
            table+=row;++st.regions;
            if(take) {
                ++st.taken;
                for(uintptr_t at=start;at<next && status==kWritten;) {
                    const size_t n=static_cast<size_t>(next-at<kIn?next-at:kIn);
                    SIZE_T got=0;
                    const bool whole=ReadProcessMemory(va,reinterpret_cast<const void *>(at),in,n,&got) && got==n;
                    for(size_t off=0;off<n;off+=0x1000) {
                        const uintptr_t pa=at+off;
                        if(skipped(pa))continue;
                        if(!whole) {
                            SIZE_T g1=0;
                            if(!ReadProcessMemory(va,reinterpret_cast<const void *>(pa),in+off,0x1000,&g1) || g1!=0x1000){++st.unreadable;continue;}
                        }
                        uint8_t *pg=in+off;
                        if(sites && sites->n && pa>=sites->base && pa-sites->base<0xFFFFFFFFull) {   // put the original bytes back under INT3s
                            const uint32_t lo=static_cast<uint32_t>(pa-sites->base);
                            for(const uint32_t *q=std::lower_bound(sites->rva,sites->rva+sites->n,lo);q!=sites->rva+sites->n && *q<lo+0x1000;++q)
                                pg[*q-lo]=sites->orig[q-sites->rva];
                        }
                        bool zero=false;const uint64_t h=page_hash(pg,&zero);
                        ++st.pages;
                        if(zero){++st.zero_pages;add_page(pa,kZero);continue;}
                        bool fresh=false;PageMap::Slot *slot=map.get(pa,&fresh);
                        if(!slot){status=kNoMemory;break;}
                        if(!fresh && slot->hash==h){++st.reused;add_page(pa,slot->index);continue;}
                        if(out_n==kOut) {
                            if(!flush_out()){status=kStoreError;break;}
                            if(!disk_ok()){status=kDiskLow;break;}
                        }
                        memcpy(out+out_n,pg,0x1000);out_n+=0x1000;
                        slot->hash=h;slot->index=pages++;++st.new_pages;
                        add_page(pa,slot->index);
                    }
                    at+=n;
                }
            }
            if(next<=p)break;
            p=next;
        }
        if(!flush_out() && status==kWritten)status=kStoreError;   // indices handed out must be on disk before any idx names them
        st.runs=static_cast<uint32_t>(runs.size());st.ms=static_cast<unsigned>(GetTickCount64()-t0);
        if(status!=kWritten)return status;
        memcpy(head.magic,"S14CAP1",8);head.version=1;head.runs=st.runs;head.pages=st.pages;
        head.new_pages=st.new_pages;head.zero_pages=st.zero_pages;head.store_pages=pages;
        wchar_t p[MAX_PATH];
        if(swprintf_s(p,L"%s\\cap_%05u_d%u.idx",dir,head.cap,head.day)<0)return kIdxError;
        HANDLE h=CreateFileW(p,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(h==INVALID_HANDLE_VALUE)return kIdxError;
        DWORD done=0;
        bool ok=WriteFile(h,&head,sizeof head,&done,nullptr) && done==sizeof head;
        if(ok && !runs.empty())ok=WriteFile(h,runs.data(),static_cast<DWORD>(runs.size()*sizeof(CapRun)),&done,nullptr) && done==runs.size()*sizeof(CapRun);
        CloseHandle(h);
        if(!ok)return kIdxError;
        wcscpy_s(p+wcslen(p)-3,4,L"csv");
        h=CreateFileW(p,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(h!=INVALID_HANDLE_VALUE){WriteFile(h,table.data(),static_cast<DWORD>(table.size()),&done,nullptr);CloseHandle(h);}
        st.ms=static_cast<unsigned>(GetTickCount64()-t0);
        return kWritten;
    }
};
static const char *status_name(int s) {
    switch(s){case kWritten:return "written";case kDiskLow:return "disk_low";case kStoreError:return "store_error";
              case kNoMemory:return "no_memory";case kIdxError:return "idx_error";default:return "?";}
}
}  // namespace ai_capture
