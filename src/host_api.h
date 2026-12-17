#pragma once
// SAN14_Host.dll C ABI, version 1 (design 2026-12-12: our feature DLLs meet here through versioned contracts, src/service_contracts.h,
// instead of looking each other up by DLL name). Host hooks nothing and holds no game code; it logs through SAN14_Layout.dll's
// log(owner,event,a,b). Loaded by the loader right after Layout is ready and pinned, so a consumer's table pointer stays valid.
// Size-gated and append-only like San14LayoutApiV1: a consumer checks size before it reads a later field.
#include <stdint.h>
// AI-CONTRACT [ABI]: San14HostApiV1 is called from DLLs built with their own static CRT. Append fields only (size-gated), never reorder,
// retype or remove one; a broken change is a new abi number beside this one. Tables registered here follow service_contracts.h's rules.
static const uint32_t san14_host_abi=1;
// svc_provide / ext_add results below 1
enum : int {SAN14_HOST_SVC_INVALID=-1,SAN14_HOST_SVC_FULL=-3,SAN14_HOST_SVC_CONFLICT=-4};
struct San14HostApiV1 {
    uint32_t size;
    uint32_t version;
    //  A table is the provider's static data; its first field is uint32_t size (= the size argument), later fields are appended only, so a
    //  consumer checks the size it got before it reads a field. version = the contract's major version (an incompatible change gets a new
    //  version; both may be provided side by side). Names and owners: 1..31 printable ASCII characters (longer or other bytes = refused, never truncated).
    //  svc_provide / ext_add pin the DLL that holds the table (it can no longer be unloaded).
    //  svc_provide: one provider per name and version (a second one is refused with -4 and logged). Returns a handle > 0, -1 invalid
    //   argument, -3 table full, -4 conflict.
    //  svc_get: the provider's table for name/version (nullptr = none yet; the caller may ask again later: load order does not matter).
    //  ext_add / ext_list: an extension point owned by a backend (title menu rows, item traits): any number of entries, listed in
    //   registration order; ext_list fills up to max and returns the total.
    //  svc_withdraw: removes a service or an entry (its table must stay readable until the provider's in-flight calls ended).
    //  svc_generation: changes on every provide/add/withdraw (consumers that cache a table look again when it changed).
    //  Any thread.
    int (*svc_provide)(const char *owner,const char *name,uint32_t version,const void *table,uint32_t size);
    const void *(*svc_get)(const char *name,uint32_t version,uint32_t *size);
    int (*ext_add)(const char *owner,const char *point,uint32_t version,const void *table,uint32_t size);
    int (*ext_list)(const char *point,uint32_t version,const void **out,int max);
    int (*svc_withdraw)(int handle);
    uint32_t (*svc_generation)();
};
typedef const San14HostApiV1 *(__cdecl *GetHostApi)(uint32_t);
typedef bool (__cdecl *InitializeHost)(uint32_t);
