// Synchronous layout load 86C570 (name hash -> load job -> Sleep(0) spin until ready).
// [features] layout_keep (default on): a first load costs ~25 ms, a load while the
//   resource is still referenced ~2 ms, and the HUD/report layouts are released and
//   reloaded on every phase change. After a slow first synchronous load, the same
//   name is loaded once more, asynchronously, into a hidden base CUILayout that is
//   never destroyed, so the resource stays resident (at most kKeepMax names).
// [diagnostics] layout_wait=1: append waits >= 2 ms to data\diagnostics\layout_wait.csv.
// Same arguments, same caller thread; the original always runs. Evidence:
// REA_Analysis/stall_20261018/README.md. Call sites: 676767, 86CFA5, 86DEC9 (E8
// rel32) and 86E0C0 (whole thin wrapper replaced: its call crosses a 16-byte block).
// P4 (2026-11-05): every load through the three sites also reports (layout, name, async) to SAN14_Layout.dll
// (layout_client::note_load) so its built event can name the layout; no timing/keep work when only names are wanted.
#include "game_addresses.h"
#include <string>
#include "layout_keep_policy.h"
#include "pick_window.h"
namespace layout_wait {
// 86E0C0 forwards its 7th argument as an 8th, so 86C570 takes eight.
using Load=void(__fastcall *)(Obj,unsigned,unsigned,Obj,const char *,unsigned long long,int,unsigned long long);
static const unsigned kLoad=GA(GA_86E920),kWrapper=GA(GA_870470),kSites[3]={GA(GA_678E27),GA(GA_86F355),GA(GA_870279)};
// U35 (user 2026-11-10 "진행~전략턴 렉 전부 고쳐", "안전가드가 기존 모드를 늦추는지 검사"): CPU trace local26 put ~20% of
// full-session busy-bin CPU (including startup) in sync loads through the 870470 wrapper (676 callers), missed by 8.3. Its E8
// (87049C) is a 4th site under its own owner, which yields to R1 (IC memcmp's the wrapper body). A wrapper name is kept
// after its first slow sync load (local28). local27b still loaded the same HUD layouts twice in 20-32 ms.
static const unsigned kWrapSite=GA(GA_87049C);
static const unsigned char kWrapperBytes[0x33]={0x48,0x83,0xEC,0x48,0x48,0x8B,0x84,0x24,0x80,0x00,0x00,0x00,0x48,0x89,0x44,0x24,
    0x38,0x8B,0x44,0x24,0x78,0x89,0x44,0x24,0x30,0x48,0x8B,0x44,0x24,0x70,0x48,0xC7,0x44,0x24,0x28,0x00,0x00,0x00,0x00,0x48,
    0x89,0x44,0x24,0x20,0xE8,0x7F,0xE4,0xFF,0xFF,0xB8,0x01};
static LARGE_INTEGER frequency,origin;
static HANDLE file=INVALID_HANDLE_VALUE;
static SRWLOCK lock=SRWLOCK_INIT;
static bool keep_enabled;
static SRWLOCK keep_lock=SRWLOCK_INIT;
static std::vector<std::string> kept;          // names already held
static Obj make_holder() {
    // Same construction as the plain CUILayout container in 882540.
    Obj holder=fn<Obj(__fastcall *)(size_t)>(GA(GA_3F90E0))(0x178);
    if(!holder)return nullptr;
    fn<void(__fastcall *)(Obj)>(GA(GA_866FA0))(holder);
    *reinterpret_cast<Obj *>(holder)=image+GA(GA_1345530);
    fn<void(__fastcall *)(Obj)>(GA(GA_92D020))(holder+0x130);
    return holder;
}
static void keep(const char *name,unsigned a,unsigned b,unsigned long long extra,unsigned long long tail) {
    std::string key(name);
    AcquireSRWLockExclusive(&keep_lock);
    bool fresh=layout_keep_core::reserve(kept,key);
    ReleaseSRWLockExclusive(&keep_lock);
    if(!fresh)return;
    if(Obj holder=make_holder()) {
        fn<Load>(kLoad)(holder,a,b,nullptr,name,extra,1,tail);   // async: no parent, never shown
#ifndef NO_RUNTIME_LOG
        AcquireSRWLockShared(&keep_lock);const unsigned count=static_cast<unsigned>(kept.size());ReleaseSRWLockShared(&keep_lock);
        log_event("layout_keep_pin",count,0,0);
#endif
    } else {
        AcquireSRWLockExclusive(&keep_lock);layout_keep_core::cancel(kept,key);ReleaseSRWLockExclusive(&keep_lock);
        log_event("layout_keep_holder_failed");
    }
}
// s65 (refactor1214-38, user 「도시내정을 본성에 붙이고나서 … 아주약간의 지연같은게 발생하는 느낌이야」): the first 본성 menu of a run waited 100~130 ms for its panel's layouts and the first
// officer list 40 ms more; every later one read them from memory through the holders above. So they get their holders on the first map
// frame, asynchronously: the file reads run on the game's own load threads before the first click.
void preload_tick() {   // map states' busy slot (core.map_tick), UI thread
    static bool done;
    if(done || !keep_enabled)return;
    done=true;
    static const char *const names[]={pick_window::kPanelLayout,pick_window::kChipLayout,pick_window::kListLayout};
    for(const char *name:names)keep(name,0,0,0,0);   // the arguments 870470 gets for them: x, y 0 and no extra
    log_event("layout_keep_preload",static_cast<unsigned>(std::size(names)),0,0);
}
static Load next_load[4];   // Layout manager: next of each E8 site (original 86C570 unless another mod chained first); [3] = 87049C
static void timed_inner(Load next,Obj self,unsigned a,unsigned b,Obj parent,const char *name,unsigned long long extra,int async,unsigned long long tail);
static void timed_call(Load next,Obj self,unsigned a,unsigned b,Obj parent,const char *name,unsigned long long extra,int async,unsigned long long tail) { COST_SCOPE("layout_timed");
    layout_client::note_load(self,name,async);   // P4: layout->name for the Layout built event (the sync load builds inside the original)
#if !defined(NO_RUNTIME_LOG) && defined(APPEAR_PROBE)
    if(appear_probe::current) {   // army appearance parts (native_cost_profile.h): time this load, then the normal path
        LARGE_INTEGER p0,p1;QueryPerformanceCounter(&p0);
        struct Done {LARGE_INTEGER &p0,&p1;~Done() {QueryPerformanceCounter(&p1);appear_probe::layout(p1.QuadPart-p0.QuadPart);}} done{p0,p1};
        timed_inner(next,self,a,b,parent,name,extra,async,tail);return;
    }
#endif
    timed_inner(next,self,a,b,parent,name,extra,async,tail);
}
static void timed_inner(Load next,Obj self,unsigned a,unsigned b,Obj parent,const char *name,unsigned long long extra,int async,unsigned long long tail) {
    if(!keep_enabled && file==INVALID_HANDLE_VALUE) {COST_ORIG("layout_timed:original");next(self,a,b,parent,name,extra,async,tail);return;}   // names only: no timing
    LARGE_INTEGER begin,end;QueryPerformanceCounter(&begin);
    {COST_ORIG("layout_timed:original");next(self,a,b,parent,name,extra,async,tail);}   // the original layout load (86C570 or a chained mod)
    QueryPerformanceCounter(&end);
    const double ms=static_cast<double>(end.QuadPart-begin.QuadPart)*1000.0/static_cast<double>(frequency.QuadPart);
    if(layout_keep_core::wanted(keep_enabled,async,name,ms))keep(name,a,b,extra,tail);
    if(ms<2.0 || file==INVALID_HANDLE_VALUE)return;
    char line[256];
    const double at=static_cast<double>(begin.QuadPart-origin.QuadPart)/static_cast<double>(frequency.QuadPart);
    int n=_snprintf_s(line,sizeof(line),_TRUNCATE,"%.3f,%lu,%.1f,%d,%.120s\r\n",at,GetCurrentThreadId(),ms,async,name?name:"");
    if(n<=0)return;
    AcquireSRWLockExclusive(&lock);DWORD written;WriteFile(file,line,static_cast<DWORD>(n),&written,nullptr);ReleaseSRWLockExclusive(&lock);
}
template<unsigned I> static void __fastcall timed(Obj self,unsigned a,unsigned b,Obj parent,const char *name,unsigned long long extra,int async,unsigned long long tail) { COST_SCOPE("layout_timed_site");
    timed_call(next_pick(next_load[I],kLoad),self,a,b,parent,name,extra,async,tail);
}
// 8.3 (user 2026-11-05 Layout compatibility design): the 86E0C0 entry patch is gone (R1 FastMenu, IC and others keep
// fingerprints of that entry); the thin wrapper below is no longer installed, so loads that go through 86E0C0 are
// neither timed nor kept. layout_keep waits for the 86E320 observation point (P4).
[[maybe_unused]] static unsigned long long __fastcall wrapper(Obj self,unsigned a,unsigned b,Obj parent,const char *name,int async,unsigned long long tail) { COST_SCOPE("layout_wait::wrapper");
    timed_call(next_pick(next_load[0],kLoad),self,a,b,parent,name,0,async,tail);return 1;   // original 86E0C0: 86C570(...,name,0,async,tail); return 1
}
bool install() {
    wchar_t path[MAX_PATH];
    if(!GetModuleFileNameW(self_module,path,MAX_PATH))return false;
    wchar_t *slash=wcsrchr(path,L'\\');if(!slash)return false;*slash=0;
    wchar_t config[MAX_PATH];wcscpy_s(config,path);
    if(wcscat_s(config,L"\\AI_TacticsMod\\기능설정.ini"))return false;
    keep_enabled=mod_features.layout_keep;
    // 8.7: R1 FastMenu (PinSlowLayouts) already keeps slow layouts resident; yield the keep part, never the timing.
    if(keep_enabled && layout_client::yield_to_peer("layout_keep",kSites[0]))keep_enabled=false;
    const bool diagnostics=dev_group() && GetPrivateProfileIntW(L"diagnostics",L"layout_wait",0,config)!=0;
    const bool names=layout_client::names_wanted();   // P4: Layout events need the layout names from these three sites
    if(!keep_enabled && !diagnostics && !names)return true;
    // The CALL targets are judged by the Layout hook manager; only the 86E0C0 wrapper bytes stay recorded for the static check.
    QueryPerformanceFrequency(&frequency);QueryPerformanceCounter(&origin);
    if(diagnostics && !wcscat_s(path,L"\\AI_TacticsMod\\data\\diagnostics")) {
        CreateDirectoryW(path,nullptr);
        if(!wcscat_s(path,L"\\layout_wait.csv"))
            file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file!=INVALID_HANDLE_VALUE) {
            const char head[]="session_seconds,thread,wait_ms,async,layout\r\n";DWORD written;WriteFile(file,head,sizeof(head)-1,&written,nullptr);
        }
    }
    layout_client::Transaction tx;
    if(!layout_client::call(kSites[0],reinterpret_cast<void *>(&timed<0>),reinterpret_cast<void **>(&next_load[0])) ||
       !layout_client::call(kSites[1],reinterpret_cast<void *>(&timed<1>),reinterpret_cast<void **>(&next_load[1])) ||
       !layout_client::call(kSites[2],reinterpret_cast<void *>(&timed<2>),reinterpret_cast<void **>(&next_load[2]))) {
        log_event("layout_wait_register_rejected");return false;
    }
    tx.done=true;log_event("layout_wait_diagnostic_installed");
    // U35: the wrapper E8 has its own owner and transaction; a refusal or an R1 yield leaves the three sites above as they are.
    if(keep_enabled || diagnostics) {
        layout_client::Transaction wrap_tx;
        if(layout_client::call(kWrapSite,reinterpret_cast<void *>(&timed<3>),reinterpret_cast<void **>(&next_load[3])))wrap_tx.done=true;
        log_event("layout_keep_wrap_registered",wrap_tx.done?1u:0u,keep_enabled?1u:0u);
    }
    return true;
}
}
