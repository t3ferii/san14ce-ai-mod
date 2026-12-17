// SAN14F_modpack.dll: 능력치 상한 200, 100 이상 성장, 콜라보 개성·전법 해금, 명승 연출 넘김 (native_modpack.inl) and 개성 9칸 (native_traits9.inl,
// native_traits9_screens.inl) as a feature package (refactor s57, stage 5, fourth bundle, 2026-12-15; docs/PACKAGE_RULES.md 1.12, 2 and 4.6).
// The moved text is the one SAN14_Convenience.dll compiled before the move.
//  - The patches of native_modpack.inl and native_traits9.inl have no table row: the convenience module prepared and published them inside
//    its own split_prepare and split_publish. It still does, through the two core.stage entries below (src/modpack_stage.h on its side),
//    so the order of the Layout registrations and the log lines stay. Switches, peer decisions, guards and feature_off ids stay there.
//  - traits9_screens keeps its convenience table row (after trait_hover) and runs through core.module.
//  - Layout registrations go through the convenience module's client (PACKAGE_RULES 1.8); the state shared with trait_hover, the officer
//    filter and the advisor briefing is the convenience module's (modpack_bridge.h, person_list_tables.h).
//  - Without this DLL the switches count as off and the game's own code runs.
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
#include "native_layout_client.inl"
#include "modpack_bridge.h"
#include "module_pointers.inl"   // SplitPointer, the row type of modpack_pointers
#include "native_modpack.inl"
#include "native_traits9.inl"
#include "native_traits9_screens.inl"
#include "modpack_parts.h"
namespace {
using namespace modpack_parts;
uint32_t modpack_prepare(uint32_t p) {return prepare_modpack((p&kStats)!=0,(p&kGrowth)!=0,(p&kCollab)!=0,(p&kScenery)!=0);}
uint32_t modpack_publish(uint32_t p) {
    services::collab_bootstrap=&SAN14ModpackCollabBootstrap;   // trait_hover's first tick, under its own switch and peer decision
#ifndef NO_RUNTIME_LOG
    // borrowed cells bound (63 = all), whether trait_hover's sweep cell now holds our function, the briefing's scenery topic right now
    void **const sweep=services::bridge_cell("collab.bootstrap");
    log_event("modpack_bridge",modpack_bridge_bound(),sweep && *sweep==reinterpret_cast<void *>(&SAN14ModpackCollabBootstrap)?1u:0u,
        scenery_collect_live?1u:0u);
#endif
    return publish_modpack((p&kStats)!=0,(p&kGrowth)!=0,(p&kCollab)!=0,(p&kScenery)!=0);
}
uint32_t traits9_prepare(uint32_t) {return prepare_traits9()?0u:1u;}
uint32_t traits9_publish(uint32_t p) {return publish_traits9(p!=0);}
// Owners = the moved modules' ids (Host owner of their entries; tools/runtime_table.py counts them).
const San14CoreStageV1 stages[]={
    {sizeof(San14CoreStageV1),"modpack-v16","modpack",&package_core::stage<&modpack_prepare>,&package_core::stage<&modpack_publish>},
    {sizeof(San14CoreStageV1),"traits9-captive","traits9",&package_core::stage<&traits9_prepare>,&package_core::stage<&traits9_publish>}};
const San14CoreModuleV1 rows[]={{sizeof(San14CoreModuleV1),"traits9-captive","traits9_screens",&package_core::run<&traits9_screens_install>}};
bool __cdecl start(const San14HostApiV1 *host) {
    // Stages first: a refusal leaves no row, and a row without the stage never runs (the convenience module turns traits9 off).
    return package_core::start_stages(host,stages) && package_core::start_rows(host,"modpack",rows);
}
const San14FeatureDescV1 desc={sizeof(San14FeatureDescV1),san14_package_abi,"modpack",&start};
}
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {return abi==san14_package_abi?&desc:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
