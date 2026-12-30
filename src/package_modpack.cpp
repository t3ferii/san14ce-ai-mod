// SAN14F_modpack.dll: 콜라보 개성·전법 해금, 명승 연출 넘김 (native_modpack.inl) as a feature package (refactor s57, stage 5, fourth bundle, 2026-12-15; docs/PACKAGE_RULES.md 1.12, 2 and 4.6).
// The moved text is the one SAN14_Convenience.dll compiled before the move.
//  - The patches of native_modpack.inl have no table row: the convenience module prepared and published them inside
//    its own split_prepare and split_publish. It still does, through the core.stage entry below (src/modpack_stage.h on its side),
//    so the order of the Layout registrations and the log lines stay. Switches, peer decisions, guards and feature_off ids stay there.
//  - 능력치 상한 200 and 개성 9칸, a part of the scenario editor's switch, moved on to SAN14_ScenarioEditor.dll (scenario_editor_rows.cpp, edui1228-16).
//  - Layout registrations go through the convenience module's client (PACKAGE_RULES 1.8); the state shared with trait_hover and the
//    advisor briefing is the convenience module's (modpack_bridge.h).
//  - Without this DLL the switches count as off and the game's own code runs.
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
#include "native_layout_client.inl"
#include "modpack_bridge.h"
#include "module_pointers.inl"   // SplitPointer, the row type of modpack_pointers
#include "native_modpack.inl"
#include "modpack_parts.h"
namespace {
using namespace modpack_parts;
uint32_t modpack_prepare(uint32_t p) {return prepare_modpack((p&kCollab)!=0,(p&kScenery)!=0);}
uint32_t modpack_publish(uint32_t p) {
    services::collab_bootstrap=&SAN14ModpackCollabBootstrap;   // trait_hover's first tick, under its own switch and peer decision
#ifndef NO_RUNTIME_LOG
    // borrowed cells bound (63 = all), whether trait_hover's sweep cell now holds our function, the briefing's scenery topic right now
    void **const sweep=services::bridge_cell("collab.bootstrap");
    log_event("modpack_bridge",modpack_bridge_bound(),sweep && *sweep==reinterpret_cast<void *>(&SAN14ModpackCollabBootstrap)?1u:0u,
        scenery_collect_live?1u:0u);
#endif
    return publish_modpack((p&kCollab)!=0,(p&kScenery)!=0);
}
// Owners = the moved modules' ids (Host owner of their entries; tools/runtime_table.py counts them).
const San14CoreStageV1 stages[]={
    {sizeof(San14CoreStageV1),"modpack-v16","modpack",&package_core::stage<&modpack_prepare>,&package_core::stage<&modpack_publish>}};
bool __cdecl start(const San14HostApiV1 *host) {
    return package_core::start_stages(host,stages);
}
const San14FeatureDescV1 desc={sizeof(San14FeatureDescV1),san14_package_abi,"modpack",&start};
}
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {return abi==san14_package_abi?&desc:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
