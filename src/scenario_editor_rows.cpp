// Second unit of SAN14_ScenarioEditor.dll: the features of the editor's switch whose rows SAN14_Convenience.dll runs in its own order (core.module), as it did when they were
// packages of their own (edui1228-5, 16, user 2026-12-28). Compiled like a feature package (SPLIT_PACKAGE), so native_core.inl never meets scenario_editor_dll.cpp. The two units share
// inline things: every one of them is the same byte for byte (STANDALONE.md 5-1), and the address table is one, resolved by whichever asks first.
//  - traits 356..1355 beside the original's 356 and tactics 256..1255 beside its 200 (user 2026-12-27; SAN14F_extra_traits.dll until local781), two rows that do not need each other. The
//    editor makes them and gives them to officers through the service traits.extra; with their switch off it has the original's 100 free numbers and a scenario's officers get the original
//    trait theirs was made after.
//  - 능력치 상한 200 and the growth past 100 (stage "stats200"), 개성 9칸 (stage "traits9" and the row traits9_screens), SAN14F_modpack.dll until local781. They have no table row of their
//    own but the screens': the convenience module prepares and publishes them inside its split_prepare and split_publish (modpack_stage.h) and keeps the guards and the switches.
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
#include "native_layout_client.inl"
#include "native_extra_traits.inl"
#include "native_extra_tactics.inl"
#include "scenario_editor_rows.h"
#include "modpack_bridge.h"
#include "module_pointers.inl"   // SplitPointer
#include "native_stats200.inl"
#include "native_traits9.inl"
#include "native_traits9_screens.inl"
#include "modpack_parts.h"
#include "native_ui_callable.inl"
#include "native_form_window.inl"   // the 「진형 규칙」 window
#define TITLE_EDITOR_ONLY
#include "native_ccz_title.inl"   // the start menu line, installed only by editor_rows_run_alone
#include <vector>
namespace {
bool provide() {
    static bool done;const San14HostApiV1 *host=package_core::host_api;
    if(!done && extra_traits::memory() && host_services::available(host) && host->svc_provide) {
        const San14ExtraTraitsV1 *t=extra_traits::service();
        done=host->svc_provide("extra_traits",SAN14_SVC_EXTRA_TRAITS,san14_extra_traits_version,t,t->size)>0;
    }
    return done;
}
bool provide_tactics() {
    static bool done;const San14HostApiV1 *host=package_core::host_api;
    if(!done && extra_tactics::memory() && host_services::available(host) && host->svc_provide) {
        const San14ExtraTacticsV1 *t=extra_tactics::service();
        done=host->svc_provide("extra_traits",SAN14_SVC_EXTRA_TACTICS,san14_extra_tactics_version,t,t->size)>0;
    }
    return done;
}
// The table first: a consumer that finds it asks ready(), and a refused hook or a full Host leaves nothing behind.
bool traits_row() {return extra_traits::memory() && provide() && extra_traits::install();}
bool tactics_row() {return extra_tactics::memory() && provide_tactics() && extra_tactics::install();}
uint32_t stats200_prepare(uint32_t p) {return prepare_stats200((p&modpack_parts::kStats)!=0,(p&modpack_parts::kGrowth)!=0);}
uint32_t stats200_publish(uint32_t p) {return publish_stats200((p&modpack_parts::kStats)!=0,(p&modpack_parts::kGrowth)!=0);}
uint32_t traits9_prepare(uint32_t) {return prepare_traits9()?0u:1u;}
uint32_t traits9_publish(uint32_t p) {return publish_traits9(p!=0);}
const bool *hover_yield() {return reinterpret_cast<const bool *>(services::bridge_cell("trait_hover.yield"));}   // another mod's tooltips have the duel slots
bool screens_install() {traits9_screens::hover_yield=&hover_yield;return traits9_screens_install();}   // indep1222-8
const San14CoreStageV1 stages[]={{sizeof(San14CoreStageV1),"stats200","stats200",&package_core::stage<&stats200_prepare>,&package_core::stage<&stats200_publish>},
    {sizeof(San14CoreStageV1),"traits9-captive","traits9",&package_core::stage<&traits9_prepare>,&package_core::stage<&traits9_publish>}};
const San14CoreModuleV1 screen_rows[]={{sizeof(San14CoreModuleV1),"traits9-captive","traits9_screens",&package_core::run<&screens_install>}};
const San14CoreModuleV1 rows[]={{sizeof(San14CoreModuleV1),"extra-traits","extra_traits",&package_core::run<&traits_row>},
    {sizeof(San14CoreModuleV1),"extra-traits","extra_tactics",&package_core::run<&tactics_row>}};
}
// 편의 DLL이 없을 때 (edui1228-16, STANDALONE.md 3): the loader found no SAN14_Convenience.dll file, or no start function in it, so nobody takes the entries above. This runs the same
// entries through the same functions in the order of that module's editor-alone branch (split_prepare, split_publish, then the table rows), with a core.runtime of our own. The loader never
// asks when the convenience module started and failed: some of its hooks may stand then.
namespace alone_rows {
ModFeatures own;                                   // only the editor's six switches: a moved row never sees a module that is not there as on
volatile LONG on;                                  // core.runtime enabled_flag; unbound or 0 = the moved hooks pass through
std::vector<int> handles;                          // the loader's thread only
person_list_tables::Published lists;               // read by the officer filter of the convenience module, which is not there
void *grid[3],*collab;bool yield;                  // no tooltips: the duel cells stay empty and nobody has their slots, so 개성 9칸 takes them itself
const San14LayoutApiV1 *layout() {InitOnceExecuteOnce(&layout_client::once,&layout_client::find_api,nullptr,nullptr);return layout_client::found;}
const void *__cdecl layout_api() {return layout();}
int __cdecl remember(int h) {if(h>0)handles.push_back(h);return h;}
unsigned __cdecl mark() {return static_cast<unsigned>(handles.size());}
void __cdecl rollback(unsigned m) {const San14LayoutApiV1 *a=layout();for(;handles.size()>m;handles.pop_back())if(a)a->unhook(handles.back());}
void **__cdecl cell(const char *name) {
    if(!strcmp(name,"duel_grid.hide"))return &grid[0];
    if(!strcmp(name,"duel_grid.close"))return &grid[1];
    if(!strcmp(name,"duel_grid.note"))return &grid[2];
    if(!strcmp(name,"collab.bootstrap"))return &collab;
    if(!strcmp(name,"trait_hover.yield"))return reinterpret_cast<void **>(&yield);
    if(!strcmp(name,"person_list_tables.traits9"))return reinterpret_cast<void **>(&lists);
    return nullptr;
}
void __cdecl note(unsigned,uint8_t *,const void *,const void *) {}   // no mod window here: nothing is taken out and put back later
const unsigned *__cdecl table(unsigned *count) {return ga::table(count);}
unsigned char (*__cdecl view())(const unsigned char *) {return nullptr;}
void __cdecl miss(const unsigned char *) {}
unsigned char __cdecl original(const unsigned char *at) {return *at;}
#ifndef NO_RUNTIME_LOG
void __cdecl log(const char *kind,unsigned a,unsigned b,unsigned) {if(const San14LayoutApiV1 *l=layout())if(l->log)l->log("scenario_editor",kind,a,b);}
#endif
San14CoreRuntimeV1 runtime;
bool ran;
unsigned prepare(unsigned stage,unsigned parts) {return stages[stage].prepare(&runtime,parts);}
unsigned publish(unsigned stage,unsigned parts) {return stages[stage].publish(&runtime,parts);}
}
bool editor_rows_alone() {return alone_rows::ran;}
unsigned editor_rows_run_alone() {
    using namespace alone_rows;using namespace modpack_parts;
    if(ran || !layout())return 0;
    ran=true;
    ModFeatures all{};load_mod_features_into(all);
    if(!all.scenario_editor)return 0;
    own.scenario_editor=true;own.stats200=all.stats200;own.stats200_growth=all.stats200_growth;own.traits9=all.traits9;own.extra_traits=all.extra_traits;own.extra_tactics=all.extra_tactics;
    San14CoreRuntimeV1 &r=runtime;
    r.size=sizeof(r);r.image=reinterpret_cast<uint8_t *>(GetModuleHandleW(nullptr));r.features=&own;r.features_size=sizeof(own);
#ifndef NO_RUNTIME_LOG
    r.log=&log;
#endif
    r.journal_note=&note;r.ga_table=&table;r.original_view=&view;r.view_miss=&miss;
    r.layout_api=&layout_api;r.layout_remember=&remember;r.layout_mark=&mark;r.layout_rollback=&rollback;r.bridge_cell=&cell;
    r.enabled_flag=&on;r.original_byte=&original;
    package_core::bind(&r);   // the peer question below goes through the Layout client, before any entry has bound it
    // Another mod with the same feature keeps it, as split_layout_yield decides there.
    if(own.stats200 && layout_client::yield_to_peer("stats200",modpack_bytes[0].rva))own.stats200=own.stats200_growth=false;
    if(own.traits9 && layout_client::yield_to_peer("traits9",traits9_sites[T9_BASIC_INIT_TABLE].rva))own.traits9=false;
    // The convenience module's editor-alone branch: the growth goes first when the two do not fit together, then the cap.
    if(own.stats200 && own.stats200_growth && prepare(0,kStats|kGrowth))own.stats200_growth=false;
    if(own.stats200 && !own.stats200_growth && prepare(0,kStats))own.stats200=false;
    if(own.traits9 && prepare(1,1))own.traits9=false;
    if(own.stats200 && publish(0,kStats|(own.stats200_growth?kGrowth:0u)))own.stats200=own.stats200_growth=false;
    if(publish(1,own.traits9?1u:0u))own.traits9=false;
    // Its table rows, in the table's order.
    if(own.extra_traits && !rows[0].install(&r))own.extra_traits=false;
    if(own.extra_tactics && !rows[1].install(&r))own.extra_tactics=false;
    const bool screens=own.traits9 && screen_rows[0].install(&r);
    const bool title=!all.trace_original && ccz_title::install();
    InterlockedExchange(&on,1);
    return 1u|(title?128u:0u)|(own.stats200?2u:0u)|(own.stats200_growth?4u:0u)|(own.traits9?8u:0u)|(screens?16u:0u)|(own.extra_traits?32u:0u)|(own.extra_tactics?64u:0u);
}
// Once, from SAN14EditorInitialize: the convenience module takes the rows when it prepares, after every package started.
bool editor_rows_start(const San14HostApiV1 *host,HMODULE module) {
    self_module=module;
    if(host_services::available(host) && host->svc_provide)host->svc_provide("scenario_editor",SAN14_SVC_TITLE_FORMS,san14_title_forms_version,&form_window::service,sizeof(form_window::service));
    // Stages first: a refusal leaves no row, and a row without the stage never runs (the convenience module turns traits9 off).
    const bool abilities=package_core::start_stages(host,stages) && package_core::start_rows(host,"traits9-captive",screen_rows);
    return package_core::start_rows(host,"extra_traits",rows) && abilities;
}
