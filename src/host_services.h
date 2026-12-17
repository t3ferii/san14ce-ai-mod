#pragma once
// Consumer helpers for SAN14_Host.dll's service broker (host_api.h). Shared by every module that takes or offers a contract from
// src/service_contracts.h. host() finds the broker; get/list/Ref take its API pointer so a fixture can pass its own.
// HOST_SERVICES_TEST (tests/host_consumers_fixture.cpp only): host() comes from test(), so a fixture can run every consumer with or
// without a broker. Never defined in a shipped build.
#include <windows.h>
#include <stddef.h>
#include <atomic>
#include "host_api.h"
namespace host_services {
#ifdef HOST_SERVICES_TEST
struct TestSeam {
    const San14HostApiV1 *host=nullptr;   // what host() returns
};
inline TestSeam &test() {static TestSeam s;return s;}
inline void set_host_for_test(const San14HostApiV1 *a) {test().host=a;}
#endif
inline bool available(const San14HostApiV1 *a) {
    return a && a->size>=offsetof(San14HostApiV1,svc_generation)+sizeof(void *) && a->svc_get && a->ext_list && a->svc_generation;
}
// SAN14_Host.dll's API (the broker is the one module still looked up by name: the loader starts it right after Layout and it is pinned).
// Without Host (Layout not ready, or an install without it) the lookup is tried again at most every 2 s (hot paths ask every frame), and
// every consumer behaves as if no provider were there.
inline const San14HostApiV1 *host() {
#ifdef HOST_SERVICES_TEST
    return test().host;
#else
    static std::atomic<const San14HostApiV1 *> found{nullptr};
    static std::atomic<unsigned long long> next_try{0};
    if(const San14HostApiV1 *a=found.load(std::memory_order_acquire))return a;
    const unsigned long long now=GetTickCount64();
    if(now<next_try.load(std::memory_order_relaxed))return nullptr;
    next_try.store(now+2000,std::memory_order_relaxed);
    HMODULE m=GetModuleHandleW(L"SAN14_Host.dll");
    auto get_api=m?reinterpret_cast<GetHostApi>(GetProcAddress(m,"SAN14HostGetApi")):nullptr;
    const San14HostApiV1 *a=get_api?get_api(san14_host_abi):nullptr;
    if(!a || a->version!=san14_host_abi || !available(a))return nullptr;
    found.store(a,std::memory_order_release);
    return a;
#endif
}
// The provider's table, nullptr when none (yet) or when it is older than the fields this consumer reads.
template<class T> inline const T *get(const San14HostApiV1 *a,const char *name,uint32_t version) {
    if(!available(a))return nullptr;
    uint32_t size=0;const void *t=a->svc_get(name,version,&size);
    return t && size>=sizeof(T)?static_cast<const T *>(t):nullptr;
}
// The first entries of an extension point (registration order) that are new enough for this consumer. Returns how many were written.
// The caller's array is the only limit: the broker writes into it and the entries that stay are moved to its front (s62d: a 16-entry
// buffer in here cut the 17th and 18th core.module row, whatever max the caller gave). over, when given, gets how many entries did not
// fit into max; a consumer logs it.
template<class T> inline int list(const San14HostApiV1 *a,const char *point,uint32_t version,const T **out,int max,unsigned *over=nullptr) {
    if(over)*over=0;
    if(!available(a) || max<=0)return 0;
    const void **raw=reinterpret_cast<const void **>(out);
    const int total=a->ext_list(point,version,raw,max),have=total<max?total:max;
    if(over && total>max)*over=static_cast<unsigned>(total-max);
    int n=0;
    for(int i=0;i<have;++i) {
        const void *const e=raw[i];
        if(e && *static_cast<const uint32_t *>(e)>=sizeof(T))out[n++]=static_cast<const T *>(e);
    }
    return n;
}
// A looked-up table kept until the broker's generation changes, so a missing provider is asked for again once something registered
// (load order does not matter). Any thread (editor.session is read from Present and the window procedure at once): the table and the
// generation it belongs to are read and written together under a small lock, and a lookup is kept only if the generation did not move
// while it ran, so a slow thread can never leave an old table under a newer generation (review M-1). A kept pair may be older than the
// broker; the next call then looks again.
template<class T> struct Ref {
    const char *name;uint32_t version;
    SRWLOCK lock=SRWLOCK_INIT;
    const T *table=nullptr;
    uint32_t seen=0xFFFFFFFFu;
    Ref(const char *n,uint32_t v):name(n),version(v) {}
    const T *get(const San14HostApiV1 *a) {
        if(!available(a))return nullptr;
        const uint32_t g=a->svc_generation();
        AcquireSRWLockShared(&lock);
        const bool fresh=seen==g;const T *kept=table;
        ReleaseSRWLockShared(&lock);
        if(fresh)return kept;
        const T *t=host_services::get<T>(a,name,version);
        if(a->svc_generation()==g) {AcquireSRWLockExclusive(&lock);table=t;seen=g;ReleaseSRWLockExclusive(&lock);}
        return t;
    }
};
}
