// Service broker of SAN14_Host.dll (2026-12-12; host_api.h). Moved out of Layout so Layout stays the hook owner. Feature DLLs meet here
// through versioned contracts (src/service_contracts.h) instead of looking each other up by DLL name, so the load order of the modules
// stops mattering and a contract can change version without breaking an older consumer. No game code; any thread.
// The table is append-only (kMaxServices rows, a withdrawn row is not reused) like the hook table: enough while the modules are pinned.
// Reusing rows comes with reloadable packages (a handle then needs a serial so a stale handle cannot withdraw a newer row).
namespace host {
static const unsigned kMaxServices=128,kServiceName=32;
enum ServiceKind : uint8_t {kServiceNone=0,kServiceOne=1,kServiceExtension=2};
struct Service {char name[kServiceName],owner[kServiceName];uint32_t version,size;const void *table;ServiceKind kind;bool live;};
static Service services[kMaxServices];
static unsigned service_total;
static SRWLOCK service_lock=SRWLOCK_INIT;
static volatile LONG service_generation;
// 1..31 printable ASCII characters (host_api.h); a longer name is refused instead of cut (a cut name could match another contract or
// owner), and a byte outside ' '..'~' is refused (a UTF-8 or control byte would make two spellings of one contract).
static bool service_name_ok(const char *s) {
    if(!s)return false;
    const size_t n=strnlen(s,kServiceName);
    if(n==0 || n>=kServiceName)return false;
    for(size_t i=0;i<n;++i)if(static_cast<unsigned char>(s[i])<0x20 || static_cast<unsigned char>(s[i])>0x7E)return false;
    return true;
}
// The provider's DLL is pinned when its table is registered: consumers keep the table pointer, and a module the loader (or a later
// package manager) unloads would leave them a dangling one. Best effort: a table outside any module (a fixture's stack) is kept unpinned
// and logged (host_service_unpinned).
static void pin_provider(const char *owner,const void *table,const char *name) {
    HMODULE m=nullptr;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,static_cast<LPCWSTR>(table),&m))
        note(owner,"host_service_unpinned",0,hash32(name));
}
static bool service_same(const Service &e,ServiceKind kind,const char *name,uint32_t version) {
    return e.live && e.kind==kind && e.version==version && !strcmp(e.name,name);
}
static int service_add(ServiceKind kind,const char *owner,const char *name,uint32_t version,const void *table,uint32_t size) {
    if(!service_name_ok(owner) || !service_name_ok(name) || !version || !table || size<sizeof(uint32_t))return SAN14_HOST_SVC_INVALID;
    if(*static_cast<const uint32_t *>(table)!=size)return SAN14_HOST_SVC_INVALID;   // first field = size: the consumer's only size check
    AcquireSRWLockExclusive(&service_lock);
    if(kind==kServiceOne)for(unsigned i=0;i<service_total;++i)if(service_same(services[i],kServiceOne,name,version)) {
        ReleaseSRWLockExclusive(&service_lock);
        note(owner,"host_service_conflict",version,hash32(services[i].owner));
        return SAN14_HOST_SVC_CONFLICT;
    }
    if(service_total>=kMaxServices) {ReleaseSRWLockExclusive(&service_lock);note(owner,"host_service_full",version,hash32(name));return SAN14_HOST_SVC_FULL;}
    Service &e=services[service_total];
    strcpy_s(e.name,name);strcpy_s(e.owner,owner);
    e.version=version;e.size=size;e.table=table;e.kind=kind;e.live=true;
    const int handle=static_cast<int>(++service_total);
    InterlockedIncrement(&service_generation);
    ReleaseSRWLockExclusive(&service_lock);
    pin_provider(owner,table,name);   // outside the lock (GetModuleHandleExW takes the loader lock)
    note(owner,kind==kServiceOne?"host_service":"host_extension",version,hash32(name));
    return handle;
}
static int api_svc_provide(const char *owner,const char *name,uint32_t version,const void *table,uint32_t size) {
    return service_add(kServiceOne,owner,name,version,table,size);
}
static int api_ext_add(const char *owner,const char *point,uint32_t version,const void *table,uint32_t size) {
    return service_add(kServiceExtension,owner,point,version,table,size);
}
static const void *api_svc_get(const char *name,uint32_t version,uint32_t *size) {
    if(size)*size=0;
    if(!service_name_ok(name))return nullptr;
    const void *found=nullptr;
    AcquireSRWLockShared(&service_lock);
    for(unsigned i=0;i<service_total;++i)if(service_same(services[i],kServiceOne,name,version)) {
        found=services[i].table;if(size)*size=services[i].size;break;
    }
    ReleaseSRWLockShared(&service_lock);
    return found;
}
static int api_ext_list(const char *point,uint32_t version,const void **out,int max) {
    if(!service_name_ok(point) || max<0 || (max && !out))return -1;
    int total=0;
    AcquireSRWLockShared(&service_lock);
    for(unsigned i=0;i<service_total;++i)if(service_same(services[i],kServiceExtension,point,version)) {
        if(total<max)out[total]=services[i].table;
        ++total;
    }
    ReleaseSRWLockShared(&service_lock);
    return total;
}
static int api_svc_withdraw(int handle) {
    if(handle<=0)return -1;
    AcquireSRWLockExclusive(&service_lock);
    const unsigned i=static_cast<unsigned>(handle-1);
    if(i>=service_total || !services[i].live) {ReleaseSRWLockExclusive(&service_lock);return -1;}
    services[i].live=false;
    InterlockedIncrement(&service_generation);
    char owner[kServiceName];strcpy_s(owner,services[i].owner);
    const uint32_t name=hash32(services[i].name),version=services[i].version;
    ReleaseSRWLockExclusive(&service_lock);
    note(owner,"host_service_withdrawn",version,name);
    return 0;
}
// A plain acquire read (consumers ask on hot paths): the writers change it with InterlockedIncrement under the lock (review M-1).
static uint32_t api_svc_generation() {return static_cast<uint32_t>(ReadAcquire(&service_generation));}
}
