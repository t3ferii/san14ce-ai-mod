// SAN14_Host.dll (design 2026-12-12, development/modules/host): the service broker our feature DLLs share. Layout keeps hooks,
// windows and UI; Host keeps only the table of versioned contracts (src/service_contracts.h), so a feature asks for "terrain.marks" v2
// instead of GetModuleHandle("SAN14_...dll") + GetProcAddress. No hooks, no game code, no reads of the game image.
// Logs go through SAN14_Layout.dll's log(owner,event,a,b) (one log_event writer); before Layout is found they are dropped.
// The loader loads Host right after Layout is ready and calls SAN14HostInitialize; the DLL pins itself and never unloads.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "layout_api.h"
#include "host_api.h"
#ifdef HOST_FIXTURE
#define HOST_EXPORT
#else
#define HOST_EXPORT __declspec(dllexport)
#endif
namespace host {
static const San14LayoutApiV1 *volatile layout_api;   // set once by initialize (fixture: by the test)
static volatile LONG initialize_state;   // 0 not yet, 1 done
static unsigned hash32(const char *text) {   // same FNV-1a as Layout, so hashes in the log compare across modules
    unsigned h=2166136261u;
    for(;text && *text;++text)h=(h^static_cast<unsigned char>(*text))*16777619u;
    return h;
}
// Layout's log turns this into log_event(event,a,b,hash32(owner)).
static void note(const char *owner,const char *event,uint32_t a,uint32_t b) {
    const San14LayoutApiV1 *l=layout_api;
    if(l && l->log)l->log(owner,event,a,b);
}
static const San14LayoutApiV1 *find_layout() {
    HMODULE m=GetModuleHandleW(L"SAN14_Layout.dll");
    auto get_api=m?reinterpret_cast<GetLayoutApi>(GetProcAddress(m,"SAN14LayoutGetApi")):nullptr;
    const San14LayoutApiV1 *a=get_api?get_api(san14_layout_abi):nullptr;
    return a && a->version==san14_layout_abi && a->size>=offsetof(San14LayoutApiV1,log)+sizeof(void *)?a:nullptr;
}
}
#include "native_host_services.inl"
namespace host {
static const San14HostApiV1 api={sizeof(San14HostApiV1),san14_host_abi,
    api_svc_provide,api_svc_get,api_ext_add,api_ext_list,api_svc_withdraw,api_svc_generation};
static bool initialize(uint32_t version) {
    if(version!=san14_host_abi)return false;
    if(InterlockedCompareExchange(&initialize_state,1,0)!=0)return true;
    // Pin: providers' tables and consumers' cached pointers outlive every caller.
    HMODULE pinned=nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN|GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,reinterpret_cast<LPCWSTR>(&initialize),&pinned);
    if(!layout_api)layout_api=find_layout();
    note("host","host_initialized",san14_host_abi,layout_api?1u:0u);
    return true;
}
}
// The broker answers before initialize too (it is plain data); initialize only pins and connects the log.
extern "C" HOST_EXPORT const San14HostApiV1 *__cdecl SAN14HostGetApi(uint32_t version) {
    return version==san14_host_abi?&host::api:nullptr;
}
extern "C" HOST_EXPORT bool __cdecl SAN14HostInitialize(uint32_t version) {return host::initialize(version);}
#ifndef HOST_FIXTURE
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)DisableThreadLibraryCalls(module);
    return TRUE;
}
#endif
