// SAN14F_personnel.dll: 인사·내정·포상 (등용 화면·알림, 컴퓨터 등용, 부상 보호, 약초·시정 칸, 자동 내정과 명령서 비용, 인구 배율, 명품 창고와 자동
// 포상, 컴퓨터 군단 내정) as a feature package (refactor stage 5, seventh bundle, s62b, 2026-12-16; docs/PACKAGE_RULES.md 1.12, 1.15, 2, 4.6).
// The moved text is the one SAN14_Convenience.dll compiled before the move. Modules: personnel, injury, corps-domestic, domestic, awards,
// recruitment.
//  - No table row: the convenience module asks for each step inside its own start guards, split_prepare, split_publish and the mod window's
//    switch through the core.stage entry below (src/personnel_stage.h on its side, part bits in personnel_parts.h, the steps in
//    native_personnel_stage.inl), so the order, the journal rows, the live switches and the log lines stay. The stubs stand on a page of
//    this module's own, at the offsets they had on the shared relay page.
//  - The city tick hook (GA 297070) is the convenience module's (native_domestic_tick.inl). awards, injury and domestic join its list as
//    core.domestic_tick entries, governor_lead the map tick as a core.map_tick entry, at the orders their built-in rows had.
//  - The warehouse's save file (.warehouse) is a core.save_plugin entry at the position its built-in row had (40).
//  - The links between the bundle's own files (personnel_links) are set here, before any prepare.
//  - Without this DLL the bundle's switches count as off and the game's own code runs.
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
#include "native_layout_client.inl"
#include "package_ui_links.h"   // the trade board's wheel hold
#include "package_save.h"
#include "personnel_policy.h"
static bool personnel_healthy_actor(Obj node,Obj context,unsigned field);
static Obj personnel_context_object(Obj node,Obj context,unsigned field);
#include "native_domestic.inl"
#include "native_population.inl"
#include "native_personnel.inl"
#include "native_personnel_batch.inl"
#include "native_recruit_ai.inl"
#include "native_injury.inl"
#include "native_ui_common.inl"
#include "native_recruit_ui.inl"
#include "native_awards.inl"
#include "native_awards_save.inl"
#include "native_recruit_links.inl"
#include "native_injury_links.inl"
#include "native_corps_domestic.inl"
#include "native_awards_links.inl"
#include "native_personnel_stage.inl"
namespace {
// The lists' calls: bound first (the game can save or tick before the first stage call), then as the built-in rows had them.
template<bool (*Probe)()> bool __cdecl bound() {return package_core::ensure_bound() && Probe();}
bool governor_on() {return mod_features.governor_lead;}
bool awards_on() {return mod_features.awards;}
bool injury_on() {return mod_features.injury || mod_features.injury_herbal;}
bool domestic_on() {return mod_features.domestic;}
void __cdecl governor_tick() {if(package_core::ensure_bound())corps_domestic::governor_tick();}
void __cdecl awards_city(uint8_t *city) {if(mod_features.awards_ai)award_ai_city(city);else award_synchronize();}
void __cdecl injury_city(uint8_t *city) {injury_synchronize_city(city);}
void __cdecl domestic_city(uint8_t *city) {synchronize_domestic(city);}
const San14CoreTickV1 governor={sizeof(San14CoreTickV1),"governor_lead",20,&bound<&governor_on>,&governor_tick};
const San14CoreCityTickV1 cities[]={{sizeof(San14CoreCityTickV1),"awards",10,&bound<&awards_on>,&awards_city,nullptr},
                                    {sizeof(San14CoreCityTickV1),"injury",20,&bound<&injury_on>,&injury_city,nullptr},
                                    {sizeof(San14CoreCityTickV1),"domestic",30,&bound<&domestic_on>,&domestic_city,&domestic_city}};
const San14CoreSavePluginV1 warehouse=package_save::entry<&award_sidecar_plugin>(40);
// Owner = a moved module's id (Host owner of its entries; tools/runtime_table.py counts them).
const San14CoreStageV1 stages[]={{sizeof(San14CoreStageV1),"personnel","personnel",&package_core::stage<&personnel_stage_prepare>,
                                  &package_core::stage<&personnel_stage_publish>}};
bool __cdecl start(const San14HostApiV1 *host) {
    // The list entries first (as package_info.cpp): a refusal leaves no stage, and without one every switch they read is off.
    package_save::ready=&package_core::ensure_bound;
    package_core::host_api=host;
    if(!host || host->size<offsetof(San14HostApiV1,ext_add)+sizeof(host->ext_add) || !host->ext_add)return false;
    if(host->ext_add(governor.owner,SAN14_EXT_CORE_MAP_TICK,san14_core_ext_version,&governor,sizeof(governor))<=0)return false;
    for(const San14CoreCityTickV1 &c:cities)if(host->ext_add(c.owner,SAN14_EXT_CORE_DOMESTIC_TICK,san14_core_ext_version,&c,sizeof(c))<=0)return false;
    if(host->ext_add(warehouse.owner,SAN14_EXT_CORE_SAVE_PLUGIN,san14_core_ext_version,&warehouse,sizeof(warehouse))<=0)return false;
    return package_core::start_stages(host,stages);
}
const San14FeatureDescV1 desc={sizeof(San14FeatureDescV1),san14_package_abi,"personnel",&start};
}
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {return abi==san14_package_abi?&desc:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
