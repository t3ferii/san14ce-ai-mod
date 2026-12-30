// W4-2..4-6 proof (docs/MODULARIZATION_PLAN.md): the services keep the historical call orders whatever order the modules register in.
// The expected sequences are frozen from main 7b343e3 (hard-coded calls before W4):
//   map-tick        fast_menu busy slot: lord_change::map_tick, corps_domestic::governor_tick (local362), army_label::map_tick (2026-12-07), route_display::map_tick (2026-12-10), panel_test::map_tick (2026-12-08 native_panel_test)
//   domestic-tick   native_domestic.inl domestic_tick: pre awards, injury, domestic (officer_rotation moved to the combat DLL, 10.9); post domestic
//   overlay draw    native_unified_overlay.inl draw_locked: terrain_render, ccz_sprites, ccz_preview, then briefing_overlay
//   overlay gate    draw(): briefing_overlay::needs_draw, terrain_render::needs_present, ccz_sprites::needs_present, ccz_preview::needs_draw
// The (service, owner, order, gate order) rows come from the generated registry table, so a changed constant fails here.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <algorithm>
using Obj=unsigned char *;
#include "../src/core_module.h"
#include "../src/core_services.h"
#include "../src/core_ext.h"   // 리팩토링 1.5단계: package entries through SAN14_Host.dll (core.* extension points)
#define MODULE_TABLE_NAMES_ONLY
#include "../src/module_table_convenience.inl"
static unsigned checks;
static void check(bool value,const std::string &label) {++checks;if(!value){fprintf(stderr,"FAIL: %s\n",label.c_str());exit(1);}}
static std::vector<std::string> calls;
template<unsigned I> static void note() {calls.push_back(std::to_string(I));}
template<unsigned I> static void note_city(Obj) {calls.push_back(std::to_string(I));}
template<unsigned I> static void note_state(Obj) {calls.push_back(std::to_string(I));}
static bool yes() {return true;}
// Registers the rows of one service in the given permutation and returns the resulting owners in call order.
template<class S,class Make> static std::vector<std::string> registered(const char *service,S &list,std::vector<unsigned> permutation,Make make) {
    std::vector<const ModuleSubscription *> rows;
    for(const auto &s:kSubscriptions)if(!strcmp(s.service,service))rows.push_back(&s);
    list.clear();
    for(unsigned index:permutation)check(make(list,*rows[index]),"capacity");
    std::vector<std::string> out;
    for(unsigned i=0;i<list.count;++i)out.push_back(list.rows[i].owner);
    return out;
}
static unsigned rows_of(const char *service) {unsigned n=0;for(const auto &s:kSubscriptions)if(!strcmp(s.service,service))++n;return n;}
template<class S,class Make> static void all_permutations(const char *service,S &list,const std::vector<std::string> &expected,Make make,const char *what) {
    const unsigned n=rows_of(service);
    check(n==expected.size(),std::string(what)+": subscriber count");
    std::vector<unsigned> permutation(n);for(unsigned i=0;i<n;++i)permutation[i]=i;
    unsigned cases=0;
    do {
        check(registered(service,list,permutation,make)==expected,std::string(what)+": order for permutation "+std::to_string(cases));
        ++cases;
    } while(std::next_permutation(permutation.begin(),permutation.end()));
}
int main() {
    // map-tick
    all_permutations("map_tick",services::map_tick,{"lord_change","panel_test","layout_preload"},[](auto &l,const ModuleSubscription &s){return l.add(s.owner,&note<1>,yes,s.order);},"map-tick order");
    // appear-prefetch (W6-F): face_keep is the only subscriber; the former appear_batch::update called face_keep::prefetch directly
    all_permutations("appear_prefetch",services::appear_prefetch,{"face_keep"},[](auto &l,const ModuleSubscription &s){return l.add(s.owner,&note_state<1>,yes,s.order);},"appear-prefetch order");
    {
        static unsigned prefetched;static bool on;
        services::appear_prefetch.clear();
        check(services::appear_prefetch.add("face_keep",[](Obj){++prefetched;},[]{return on;},10),"appear-prefetch add");
        services::run_appear_prefetch(nullptr);check(prefetched==0,"appear-prefetch inactive predicate: no call");
        on=true;services::run_appear_prefetch(nullptr);check(prefetched==1,"appear-prefetch live predicate: one call per frame");
        services::reset_all();check(services::appear_prefetch.count==0,"reset_all clears appear-prefetch");
    }
    // domestic-tick: pre order awards, injury, domestic
    all_permutations("domestic_tick",services::domestic_tick,{"awards","injury","domestic"},
        [](auto &l,const ModuleSubscription &s){return l.add(s.owner,services::DomesticTick{&note_city<1>,nullptr},yes,s.order);},"domestic-tick order");
    // overlay draw order
    all_permutations("overlay",services::overlay,{"terrain_render","ccz_sprites","ccz_preview","advisor_briefing","advisor_companion","delegate_panel"},
        [](auto &l,const ModuleSubscription &s){return l.add(s.owner,services::OverlaySub{0,s.gate_order,nullptr,nullptr,nullptr,nullptr},yes,s.order);},"overlay draw order");
    // overlay entry gate order (probe order of the old short-circuit chain), independent of the registration order
    {
        std::vector<std::pair<unsigned,std::string>> gate;
        for(const auto &s:kSubscriptions)if(!strcmp(s.service,"overlay"))gate.push_back({s.gate_order,s.owner});
        std::sort(gate.begin(),gate.end());
        std::vector<std::string> owners;for(auto &g:gate)owners.push_back(g.second);
        check(owners==std::vector<std::string>({"advisor_briefing","advisor_companion","terrain_render","ccz_sprites","ccz_preview","delegate_panel"}),"overlay gate order");
    }
    // ui-dialogs: the CCZ editor, then the recruit windows' advice (hireadv1218)
    all_permutations("ui_dialogs",services::ui_dialogs,{"ccz_sprites","advisor_companion"},[](auto &l,const ModuleSubscription &s){return l.add(s.owner,nullptr,yes,s.order);},"ui-dialogs users");
    // equal orders keep registration order; any() follows the live predicate; overflow is refused
    {
        services::Subscribers<services::MapTick,2> list;
        static bool on=false;
        check(list.add("a",&note<1>,[]{return on;},5) && list.add("b",&note<2>,[]{return on;},5),"two entries fit");
        check(!list.add("c",&note<3>,nullptr,1),"capacity refused");
        check(std::string(list.rows[0].owner)=="a" && std::string(list.rows[1].owner)=="b","equal order keeps registration order");
        check(!list.any(),"inactive predicate");on=true;check(list.any(),"active predicate");
        list.clear();check(list.count==0 && !list.any(),"clear");
    }
    // the hash printed by svc_install matches the owner order
    unsigned expected_hash=kModuleHashSeed;
    for(const char *owner:{"terrain_render","ccz_sprites","ccz_preview","advisor_briefing","advisor_companion","delegate_panel"})expected_hash=module_name_hash(owner,expected_hash);
    std::vector<unsigned> identity={0,1,2,3,4,5};
    registered("overlay",services::overlay,identity,[](auto &l,const ModuleSubscription &s){return l.add(s.owner,services::OverlaySub{0,s.gate_order,nullptr,nullptr,nullptr,nullptr},yes,s.order);});
    check(services::overlay.order_hash()==expected_hash,"overlay svc_install hash");
    // core.* extension points (core_ext.h, 리팩토링 1.5단계 2026-12-14): entries that feature packages register on SAN14_Host.dll join the
    // same lists at prepare, by order, after the built-in rows of an equal order; nothing registered = the lists and hashes as before.
    {
        static std::vector<std::pair<std::string,const void *>> host_rows;
        static San14HostApiV1 api={sizeof(San14HostApiV1),san14_host_abi,nullptr,
            [](const char *,uint32_t,uint32_t *)->const void *{return nullptr;},nullptr,
            [](const char *point,uint32_t version,const void **out,int max)->int {
                int n=0;
                for(auto &r:host_rows)if(r.first==point && version==san14_core_ext_version) {if(n<max)out[n]=r.second;++n;}
                return n;
            },
            nullptr,[]()->uint32_t{return 1;}};
        auto built_in=[](const char *service,auto &list,auto make) {
            std::vector<unsigned> order;for(unsigned i=0;i<rows_of(service);++i)order.push_back(i);
            registered(service,list,order,make);
        };
        auto owners=[](const auto &list) {std::vector<std::string> o;for(unsigned i=0;i<list.count;++i)o.push_back(list.rows[i].owner);return o;};
        auto fill=[&] {
            services::reset_all();
            built_in("map_tick",services::map_tick,[](auto &l,const ModuleSubscription &s){return l.add(s.owner,&note<1>,yes,s.order);});
            built_in("domestic_tick",services::domestic_tick,[](auto &l,const ModuleSubscription &s){return l.add(s.owner,services::DomesticTick{&note_city<1>,nullptr},yes,s.order);});
            built_in("appear_prefetch",services::appear_prefetch,[](auto &l,const ModuleSubscription &s){return l.add(s.owner,&note_state<1>,yes,s.order);});
            built_in("progress_flush",services::progress_flush,[](auto &l,const ModuleSubscription &s){return l.add(s.owner,&note<1>,yes,s.order);});
            built_in("overlay",services::overlay,[](auto &l,const ModuleSubscription &s){return l.add(s.owner,services::OverlaySub{0,s.gate_order,nullptr,nullptr,nullptr,nullptr},yes,s.order);});
        };
        auto hashes=[] {
            return std::vector<unsigned>{services::map_tick.order_hash(),services::domestic_tick.order_hash(),services::appear_prefetch.order_hash(),
                                         services::progress_flush.order_hash(),services::overlay.order_hash(),services::map_tick.count,services::overlay.count};
        };
        fill();const std::vector<unsigned> before=hashes();
        core_ext::Taken t=core_ext::take_all(nullptr);
        check(core_ext::taken(t)==0 && t.refused==0 && hashes()==before,"core.*: no broker = lists unchanged");
        t=core_ext::take_all(&api);
        check(core_ext::taken(t)==0 && t.refused==0 && hashes()==before,"core.*: broker without entries = lists unchanged");
        // map_tick: first (order 0), tie with the second built-in row (after it), last
        const std::vector<std::string> base=owners(services::map_tick);
        const unsigned tie=services::map_tick.rows[1].order;
        static std::vector<std::string> ran;
        static bool package_on=true;
        static San14CoreTickV1 first={sizeof(San14CoreTickV1),"pkg_first",0,nullptr,[]{ran.push_back("pkg_first");}};
        static San14CoreTickV1 tied={sizeof(San14CoreTickV1),"pkg_tie",0,[]{return package_on;},[]{ran.push_back("pkg_tie");}};
        static San14CoreTickV1 last={sizeof(San14CoreTickV1),"pkg_last",100000,nullptr,[]{ran.push_back("pkg_last");}};
        tied.order=tie;
        static San14CoreTickV1 old_size={sizeof(San14CoreTickV1)-sizeof(void *),"pkg_old",1,nullptr,[]{}};
        static San14CoreTickV1 no_run={sizeof(San14CoreTickV1),"pkg_norun",1,nullptr,nullptr};
        static San14CoreTickV1 empty_owner={sizeof(San14CoreTickV1),"",1,nullptr,[]{}};
        static San14CoreTickV1 long_owner={sizeof(San14CoreTickV1),"pkg_0123456789012345678901234567",1,nullptr,[]{}};   // 32 characters
        static San14CoreTickV1 wide_owner={sizeof(San14CoreTickV1),"pkg_\xEC\x9D\xB4",1,nullptr,[]{}};
        host_rows={{SAN14_EXT_CORE_MAP_TICK,&last},{SAN14_EXT_CORE_MAP_TICK,&old_size},{SAN14_EXT_CORE_MAP_TICK,&tied},
                   {SAN14_EXT_CORE_MAP_TICK,&no_run},{SAN14_EXT_CORE_MAP_TICK,&empty_owner},{SAN14_EXT_CORE_MAP_TICK,&long_owner},
                   {SAN14_EXT_CORE_MAP_TICK,&wide_owner},{SAN14_EXT_CORE_MAP_TICK,&first}};
        fill();t=core_ext::take_all(&api);
        check(t.map_tick==3 && t.refused==4,"core.map_tick: 3 taken, 4 refused (no run, empty/long/non-ASCII owner), the short table skipped");
        std::vector<std::string> want=base;
        want.insert(want.begin(),"pkg_first");
        {unsigned pos=1;while(pos<want.size() && want[pos]!=base[1])++pos;want.insert(want.begin()+pos+1,"pkg_tie");}
        want.push_back("pkg_last");
        check(owners(services::map_tick)==want,"core.map_tick: order, then built-in rows before package rows of an equal order");
        calls.clear();ran.clear();services::run_map_tick();
        check(ran==std::vector<std::string>({"pkg_first","pkg_tie","pkg_last"}) && calls.size()==base.size(),"core.map_tick: run_map_tick calls every row once");
        package_on=false;ran.clear();services::run_map_tick();
        check(ran==std::vector<std::string>({"pkg_first","pkg_last"}),"core.map_tick: active() switches a package row off");
        package_on=true;
        // capacity: map_tick holds 12 rows (groupmove1224: seven in use with group_board)
        static San14CoreTickV1 many[12];
        static const char *const names[12]={"m0","m1","m2","m3","m4","m5","m6","m7","m8","m9","m10","m11"};
        host_rows.clear();
        for(unsigned i=0;i<12;++i) {many[i]={sizeof(San14CoreTickV1),names[i],50,nullptr,[]{}};host_rows.push_back({SAN14_EXT_CORE_MAP_TICK,&many[i]});}
        fill();t=core_ext::take_all(&api);
        check(services::map_tick.count==12 && t.map_tick==12-base.size() && t.refused==base.size(),"core.map_tick: a full list refuses the rest");
        // domestic_tick, appear_prefetch, progress_flush
        static unsigned pre_calls,post_calls,prefetches,flushes;
        static San14CoreCityTickV1 city={sizeof(San14CoreCityTickV1),"pkg_city",25,nullptr,[](uint8_t *){++pre_calls;},[](uint8_t *){++post_calls;}};
        static San14CoreCityTickV1 city_none={sizeof(San14CoreCityTickV1),"pkg_none",25,nullptr,nullptr,nullptr};
        static San14CoreStateV1 state={sizeof(San14CoreStateV1),"pkg_state",5,nullptr,[](uint8_t *){++prefetches;}};
        static San14CoreTickV1 flush={sizeof(San14CoreTickV1),"pkg_flush",20,nullptr,[]{++flushes;}};
        static San14CoreTickV1 path_count={sizeof(San14CoreTickV1),"path_count",10,nullptr,[]{++flushes;}};   // s54d: as package_perf.cpp registers it
        host_rows={{SAN14_EXT_CORE_DOMESTIC_TICK,&city},{SAN14_EXT_CORE_DOMESTIC_TICK,&city_none},{SAN14_EXT_CORE_APPEAR_PREFETCH,&state},
                   {SAN14_EXT_CORE_PROGRESS_FLUSH,&flush},{SAN14_EXT_CORE_PROGRESS_FLUSH,&path_count}};
        fill();check(services::progress_flush.count==0,"core.progress_flush: no built-in row since path_count moved to SAN14F_perf (s54d)");
        t=core_ext::take_all(&api);
        check(t.domestic_tick==1 && t.appear_prefetch==1 && t.progress_flush==2 && t.refused==1,"core.domestic_tick/appear_prefetch/progress_flush taken; no pre and no post refused");
        check(owners(services::domestic_tick)==std::vector<std::string>({"awards","injury","pkg_city","domestic"}),"core.domestic_tick: order 25 between injury (20) and domestic (30)");
        check(services::domestic_tick.rows[2].fn.pre && services::domestic_tick.rows[2].fn.post,"core.domestic_tick: pre and post kept");
        services::domestic_tick.rows[2].fn.pre(nullptr);services::domestic_tick.rows[2].fn.post(nullptr);check(pre_calls==1 && post_calls==1,"core.domestic_tick: calls reach the package");
        check(owners(services::appear_prefetch)==std::vector<std::string>({"pkg_state","face_keep"}),"core.appear_prefetch: order 5 before face_keep (10)");
        services::run_appear_prefetch(nullptr);check(prefetches==1,"core.appear_prefetch: run");
        check(owners(services::progress_flush)==std::vector<std::string>({"path_count","pkg_flush"}),"core.progress_flush: order 20 after path_count (10)");
        services::run_progress_flush();check(flushes==2,"core.progress_flush: run");
        host_rows={{SAN14_EXT_CORE_PROGRESS_FLUSH,&path_count}};fill();core_ext::take_all(&api);
        check(services::progress_flush.count==1 && services::progress_flush.order_hash()==module_name_hash("path_count",kModuleHashSeed),
              "core.progress_flush: SAN14F_perf's entry alone gives the svc_install hash the convenience row gave before the move");
        // s62b: SAN14F_personnel.dll's city tick entries alone (the convenience module has no built-in row of this list any more) run in the old
        // order with the old svc_install hash, whatever order they register in; domestic keeps its part after the original's city routine.
        {
            static San14CoreCityTickV1 ct[3]={{sizeof(San14CoreCityTickV1),"domestic",30,nullptr,[](uint8_t *){calls.push_back("domestic");},[](uint8_t *){calls.push_back("domestic post");}},
                                              {sizeof(San14CoreCityTickV1),"awards",10,nullptr,[](uint8_t *){calls.push_back("awards");},nullptr},
                                              {sizeof(San14CoreCityTickV1),"injury",20,nullptr,[](uint8_t *){calls.push_back("injury");},nullptr}};
            fill();const unsigned old_hash=services::domestic_tick.order_hash();
            services::domestic_tick.clear();host_rows.clear();for(auto &x:ct)host_rows.push_back({SAN14_EXT_CORE_DOMESTIC_TICK,&x});
            t=core_ext::take_all(&api);
            check(t.domestic_tick==3 && t.refused==0 && services::domestic_tick.order_hash()==old_hash,"domestic-tick svc_install hash as before the personnel package");
            calls.clear();
            for(unsigned i=0;i<services::domestic_tick.count;++i)if(services::domestic_tick.rows[i].fn.pre)services::domestic_tick.rows[i].fn.pre(nullptr);
            for(unsigned i=0;i<services::domestic_tick.count;++i)if(services::domestic_tick.rows[i].fn.post)services::domestic_tick.rows[i].fn.post(nullptr);
            check(calls==std::vector<std::string>({"awards","injury","domestic","domestic post"}),"domestic-tick: the personnel package's three entries in the old order");
        }
        // s60a: SAN14F_info.dll's army_label and route_display entries (s62b: and SAN14F_personnel.dll's governor_lead) land where the convenience rows were: the lists' hashes (svc_install) are the
        // ones of the eight overlay rows and the five map-tick rows before the move.
        {
            static San14CoreTickV1 tk[3]={{sizeof(San14CoreTickV1),"army_label",30,nullptr,[]{}},{sizeof(San14CoreTickV1),"route_display",35,nullptr,[]{}},
                                          {sizeof(San14CoreTickV1),"governor_lead",20,nullptr,[]{}}};
            static auto draw=[](ID3D11Device *,ID3D11DeviceContext *,ID3D11Texture2D *,const D3D11_TEXTURE2D_DESC *,bool){};
            // s64: and SAN14F_duel.dll's duel_digits (the relay duel's numbers), so all eight rows of the time before the packages are here.
            static San14CoreOverlayV1 io[3]={{sizeof(San14CoreOverlayV1),"army_label",45,1,60,nullptr,nullptr,nullptr,draw,nullptr},
                                             {sizeof(San14CoreOverlayV1),"duel_digits",35,1,50,nullptr,nullptr,nullptr,draw,nullptr},
                                             {sizeof(San14CoreOverlayV1),"route_display",15,1,25,nullptr,nullptr,nullptr,draw,nullptr}};
            host_rows.clear();for(auto &x:tk)host_rows.push_back({SAN14_EXT_CORE_MAP_TICK,&x});for(auto &x:io)host_rows.push_back({SAN14_EXT_CORE_OVERLAY,&x});
            fill();t=core_ext::take_all(&api);
            check(t.map_tick==3 && t.overlay==3 && t.refused==0,"the info package's four list entries, the personnel package's one and the duel package's one are taken");
            unsigned h=kModuleHashSeed;for(const char *o:{"terrain_render","route_display","ccz_sprites","ccz_preview","duel_digits","advisor_briefing","advisor_companion","army_label","delegate_panel"})h=module_name_hash(o,h);
            check(services::overlay.order_hash()==h,"overlay svc_install hash as before the info package");
            h=kModuleHashSeed;for(const char *o:{"lord_change","governor_lead","army_label","route_display","panel_test","layout_preload"})h=module_name_hash(o,h);   // s65: +layout_preload
            check(services::map_tick.order_hash()==h,"map-tick svc_install hash as before the info package");
            check(services::overlay.rows[1].fn.gate_order==services::kGateRoute && services::overlay.rows[7].fn.gate_order==services::kGateArmyLabel &&
                  services::overlay.rows[1].order==services::kOverlayRoute && services::overlay.rows[7].order==services::kOverlayArmyLabel &&
                  services::overlay.rows[1].fn.flags==services::kOverlayContext,"the info package's overlay orders are the convenience module's constants");
            check(services::overlay.rows[4].fn.gate_order==services::kGateDuel && services::overlay.rows[4].order==services::kOverlayDuel &&
                  services::overlay.rows[4].fn.flags==services::kOverlayContext,"the duel package's overlay orders are the convenience module's constants");
        }
        // overlay: 6 built-in rows + 5 thunk slots (groupmove1224: group_board); the thunks pass the description by pointer and the window procedure's arguments through
        static const void *seen_desc;static unsigned seen_message;static uintptr_t seen_w;static intptr_t seen_l;static void *seen_window;
        static San14CoreOverlayV1 ov[6];
        static const char *const ov_names[6]={"ov0","ov1","ov2","ov3","ov4","ov5"};
        host_rows.clear();
        for(unsigned i=0;i<6;++i) {
            ov[i]={sizeof(San14CoreOverlayV1),ov_names[i],100+i,0xFFu,200+i,nullptr,nullptr,nullptr,
                   [](ID3D11Device *,ID3D11DeviceContext *,ID3D11Texture2D *,const D3D11_TEXTURE2D_DESC *desc,bool){seen_desc=desc;},
                   [](void *w,uint32_t m,uintptr_t wp,intptr_t lp){seen_window=w;seen_message=m;seen_w=wp;seen_l=lp;return true;}};
            host_rows.push_back({SAN14_EXT_CORE_OVERLAY,&ov[i]});
        }
        ov[1].input=nullptr;
        static San14CoreOverlayV1 ov_nodraw={sizeof(San14CoreOverlayV1),"ov_nodraw",1,0,1,nullptr,nullptr,nullptr,nullptr,nullptr};
        host_rows.insert(host_rows.begin(),{SAN14_EXT_CORE_OVERLAY,&ov_nodraw});
        fill();t=core_ext::take_all(&api);
        check(t.overlay==5 && t.refused==2 && services::overlay.count==11,"core.overlay: 5 slots taken after the 6 built-in rows; no draw and the sixth refused");
        const services::OverlaySub &row=services::overlay.rows[6].fn;
        check(std::string(services::overlay.rows[6].owner)=="ov0" && row.flags==(services::kOverlayContext|services::kOverlayWindow) && row.gate_order==200,"core.overlay: flags masked, gate order kept");
        int marker=0;const D3D11_TEXTURE2D_DESC &desc=*reinterpret_cast<const D3D11_TEXTURE2D_DESC *>(&marker);
        row.draw(nullptr,nullptr,nullptr,desc,true);check(seen_desc==&marker,"core.overlay: the draw thunk passes the description's address");
        check(row.input && row.input(reinterpret_cast<HWND>(&marker),0x201,7,-3) && seen_window==&marker && seen_message==0x201 && seen_w==7 && seen_l==-3,"core.overlay: the input thunk passes the window procedure through");
        check(!services::overlay.rows[7].fn.input,"core.overlay: no input = no input row");
        host_rows.clear();services::reset_all();
    }
    printf("{\"status\":\"core_services_fixture_passed\",\"checks\":%u,\"overlay_hash\":\"%08x\",\"gameplay_verified\":false}\n",checks,expected_hash);
    return 0;
}
