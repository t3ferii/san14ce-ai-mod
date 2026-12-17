// SAN14_Host.dll fixture (design 2026-12-12). Compiles the real Host sources into this executable (HOST_FIXTURE: no DllMain, no exports
// attribute) and checks the service broker: provide/get/conflict/versions, name and table validation, withdraw, extension points, the
// consumer helpers (host_services.h get/list/Ref), a full table, the log through a stand-in Layout API and the exported entry points.
// Never touches the game; no game image is needed (Host reads none).
#define HOST_FIXTURE
#include "../src/host_main.cpp"
#include "../src/host_services.h"
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
using namespace host;
static unsigned checks;
static void check(bool ok,const char *what) {
    ++checks;
    if(!ok) {printf("{\"status\":\"host_fixture_failed\",\"check\":%u,\"what\":\"%s\"}\n",checks,what);exit(1);}
}
struct Event {std::string owner,kind;uint32_t a,b;};
static std::vector<Event> events;
static void __cdecl capture(const char *owner,const char *event,uint32_t a,uint32_t b) {events.push_back({owner?owner:"",event?event:"",a,b});}
static San14LayoutApiV1 fake_layout;   // only size, version and log are set: Host uses nothing else of Layout
static unsigned count_events(const char *kind) {unsigned n=0;for(auto &e:events)if(e.kind==kind)++n;return n;}
static const Event *last_event(const char *kind) {const Event *r=nullptr;for(auto &e:events)if(e.kind==kind)r=&e;return r;}
static void fresh() {
    memset(services,0,sizeof(services));service_total=0;service_generation=0;events.clear();
    fake_layout.size=sizeof(fake_layout);fake_layout.version=san14_layout_abi;fake_layout.log=&capture;layout_api=&fake_layout;
}
int main() {
    // ===== entry points and the API table =====
    fresh();
    check(SAN14HostGetApi(san14_host_abi)==&api && SAN14HostGetApi(san14_host_abi+1)==nullptr,"GetApi answers only its own ABI");
    check(api.size==sizeof(San14HostApiV1) && api.version==san14_host_abi && host_services::available(&api),"the table is complete and size-gated");
    check(!SAN14HostInitialize(san14_host_abi+1) && initialize_state==0,"Initialize refuses another ABI and changes nothing");
    check(SAN14HostInitialize(san14_host_abi) && count_events("host_initialized")==1 && last_event("host_initialized")->b==1,"Initialize logs once through Layout");
    check(SAN14HostInitialize(san14_host_abi) && count_events("host_initialized")==1,"a second Initialize is harmless");
    // ===== service broker (moved from SAN14_Layout.dll's prototype unchanged; log names host_*) =====
    fresh();
    {
        struct T1 {uint32_t size;int (*f)();};struct T2 {uint32_t size;int (*f)();int (*g)();};
        static const T1 a={sizeof(T1),nullptr};static const T2 b={sizeof(T2),nullptr,nullptr};static const T1 bad={99,nullptr};
        uint32_t size=7;
        check(api.svc_get("x.svc",1,&size)==nullptr && size==0,"nothing provided: no table, size 0");
        const uint32_t g0=api.svc_generation();
        const int h=api.svc_provide("owner_a","x.svc",1,&a,sizeof(a));
        check(h>0 && api.svc_generation()!=g0,"provide returns a handle and changes the generation");
        check(api.svc_get("x.svc",1,&size)==&a && size==sizeof(T1),"get returns the provider's own table and its size");
        check(api.svc_get("x.svc",2,&size)==nullptr && api.svc_get("x.sv",1,nullptr)==nullptr,"version and name must match exactly");
        check(api.svc_provide("owner_b","x.svc",1,&a,sizeof(a))==SAN14_HOST_SVC_CONFLICT && count_events("host_service_conflict")==1,"a second provider of the same version is refused and logged");
        check(last_event("host_service_conflict")->owner=="owner_b" && last_event("host_service_conflict")->b==hash32("owner_a"),"the conflict names both owners");
        check(api.svc_provide("owner_b","x.svc",2,&b,sizeof(b))>0 && api.svc_get("x.svc",2,&size)==&b && size==sizeof(T2),"a new version sits beside the old one");
        check(api.svc_provide("o","y",1,&bad,sizeof(bad))==SAN14_HOST_SVC_INVALID,"a table whose first field is not its size is refused");
        check(api.svc_provide("o","",1,&a,sizeof(a))==SAN14_HOST_SVC_INVALID && api.svc_provide(nullptr,"y",1,&a,sizeof(a))==SAN14_HOST_SVC_INVALID &&
              api.svc_provide("o","y",0,&a,sizeof(a))==SAN14_HOST_SVC_INVALID && api.svc_provide("o","y",1,nullptr,4)==SAN14_HOST_SVC_INVALID,"invalid arguments");
        check(api.svc_provide("o","a_32_character_contract_name_xyz",1,&a,sizeof(a))==SAN14_HOST_SVC_INVALID,"a 32-character name is refused, never cut");
        check(api.svc_provide("o","a_31_character_contract_name_ok",1,&a,sizeof(a))>0,"31 characters are accepted");
        check(api.svc_provide("o","bad\x01name",1,&a,sizeof(a))==SAN14_HOST_SVC_INVALID && api.svc_provide("o","caf\xC3\xA9.svc",1,&a,sizeof(a))==SAN14_HOST_SVC_INVALID &&
              api.svc_provide("own\x7F","y2",1,&a,sizeof(a))==SAN14_HOST_SVC_INVALID && api.svc_get("caf\xC3\xA9.svc",1,nullptr)==nullptr,"a control or non-ASCII byte in a name or owner is refused");
        check(api.svc_provide("o","space ok.svc",1,&a,sizeof(a))>0 && count_events("host_service_unpinned")==0,"printable ASCII is accepted; a static table's DLL is pinned without a log line");
        check(api.svc_withdraw(h)==0 && api.svc_get("x.svc",1,nullptr)==nullptr && api.svc_withdraw(h)==-1 && api.svc_withdraw(0)==-1,"withdraw removes once");
        check(count_events("host_service_withdrawn")==1 && last_event("host_service_withdrawn")->owner=="owner_a","the withdrawal is logged under its owner");
        static const T1 e1={sizeof(T1),nullptr},e2={sizeof(T1),nullptr};const void *out[4]={};
        check(api.ext_list("p.menu",1,out,4)==0,"empty extension point");
        check(api.ext_add("first","p.menu",1,&e1,sizeof(e1))>0 && api.ext_add("second","p.menu",1,&e2,sizeof(e2))>0,"an extension point takes several entries");
        check(api.ext_list("p.menu",1,out,4)==2 && out[0]==&e1 && out[1]==&e2,"entries are listed in registration order");
        check(api.ext_list("p.menu",1,out,1)==2 && api.ext_list("p.menu",1,nullptr,0)==2,"the total comes back even when max is smaller");
        check(api.svc_get("p.menu",1,nullptr)==nullptr,"an extension entry is not a service");
        // the consumer helpers (host_services.h): a table too old for the consumer's fields is not handed out
        const San14HostApiV1 *self=&api;
        check(host_services::get<T2>(self,"x.svc",2)==&b && host_services::get<T2>(self,"y",1)==nullptr,"get<T> checks the size");
        static const T1 small={sizeof(T1),nullptr};api.svc_provide("o","z.svc",1,&small,sizeof(small));
        check(host_services::get<T2>(self,"z.svc",1)==nullptr,"a smaller (older) table is not used for newer fields");
        const T1 *listed[4]={};
        check(host_services::list(self,"p.menu",1,listed,4)==2 && listed[0]==&e1 && host_services::list(static_cast<const San14HostApiV1 *>(nullptr),"p.menu",1,listed,4)==0,"list<T> reads the point, nothing without Host");
        // s62d: the caller's array is the only limit (a 16-entry buffer inside list<T> dropped the 17th entry of core.module)
        static T1 many[20];static const T1 *got[24];unsigned over=9;
        for(unsigned i=0;i<20;++i) {many[i]={i==3?4u:static_cast<uint32_t>(sizeof(T1)),nullptr};api.ext_add("many","p.many",1,&many[i],many[i].size);}
        check(host_services::list(self,"p.many",1,got,24,&over)==19 && over==0 && got[2]==&many[2] && got[3]==&many[4] && got[18]==&many[19],
              "list<T> hands out more than 16 entries in order, without the one that is too small");
        check(host_services::list(self,"p.many",1,got,18,&over)==17 && over==2 && got[16]==&many[17],"list<T> tells how many entries did not fit");
        host_services::Ref<T1> ref("late.svc",1);
        check(ref.get(self)==nullptr,"the reference finds nothing before the provider");
        static const T1 late={sizeof(T1),nullptr};api.svc_provide("late","late.svc",1,&late,sizeof(late));
        check(ref.get(self)==&late,"a provider registered later is found (load order does not matter)");
        check(ref.get(nullptr)==nullptr,"no Host: the reference finds nothing");
        for(unsigned i=service_total;i<kMaxServices;++i)api.ext_add("fill","fill.p",1,&e1,sizeof(e1));
        check(api.ext_add("fill","fill.p",1,&e1,sizeof(e1))==SAN14_HOST_SVC_FULL && count_events("host_service_full")==1,"a full table refuses and logs");
        check(count_events("host_service")>=4 && count_events("host_extension")>=2 && last_event("host_service")->b==hash32("late.svc"),"every registration is logged with its name");
    }
    // ===== without Layout the broker still works and logs nothing =====
    fresh();layout_api=nullptr;
    {
        struct T1 {uint32_t size;};static const T1 a={sizeof(T1)};
        check(api.svc_provide("o","q.svc",1,&a,sizeof(a))>0 && api.svc_get("q.svc",1,nullptr)==&a && events.empty(),"no Layout: the broker works, the log is dropped");
    }
    printf("{\"status\":\"host_fixture_passed\",\"checks\":%u,\"gameplay_verified\":false}\n",checks);
    return 0;
}
