// SAN14F_merit.dll: 논공 확장 (무공 병력, 논공 화면 잠금, 열전 스크롤; native_merit.inl, native_merit_scroll.inl, native_merit_links.inl,
// native_merit_save.inl) as a feature package (refactor stage 5, sixth bundle, s61b, 2026-12-16; docs/PACKAGE_RULES.md 1.12, 1.14, 2, 4.6).
// The moved text is the one SAN14_Convenience.dll compiled before the move.
//  - The links have no table row: the convenience module asks for them inside its own split_prepare and split_publish through the
//    core.stage entry below (src/merit_stage.h on its side, part bits in merit_parts.h), inside the journal row of the merit switch, so the
//    order, the mod window's live switch and the log lines stay. Its stubs stand on a page of its own (they were on the shared relay page).
//  - Three Layout rows go through the convenience module's client (PACKAGE_RULES 1.8). Row GA_1416690 needs the whitelist (yuga waits for
//    SAN14_Convenience.dll behind that slot), so the slot holds a relay entry of that module (1.9); merit_profile takes two arguments.
//  - The bonds' save file (.meritbond) is a core.save_plugin entry at the position its built-in row had (30), with or without the switch.
//  - Without this DLL the switch counts as off and the game's own code runs.
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
#include "native_layout_client.inl"
#include "native_merit.inl"
#include "native_merit_save.inl"
#include "native_merit_links.inl"
#include "package_save.h"
namespace {
const San14CoreSavePluginV1 bonds=package_save::entry<&merit_sidecar_plugin>(30);
// Owner = the moved module's id (Host owner of its entries; tools/runtime_table.py counts them).
const San14CoreStageV1 stages[]={{sizeof(San14CoreStageV1),"merit","merit",&package_core::stage<&merit_stage_prepare>,&package_core::stage<&merit_stage_publish>}};
bool __cdecl start(const San14HostApiV1 *host) {
    // The save plugin first (as package_quick.cpp): a refusal leaves no stage, and without one the plugin only keeps its own state.
    package_save::ready=&package_core::ensure_bound;
    package_core::host_api=host;
    if(!host || host->size<offsetof(San14HostApiV1,ext_add)+sizeof(host->ext_add) || !host->ext_add)return false;
    if(host->ext_add(bonds.owner,SAN14_EXT_CORE_SAVE_PLUGIN,san14_core_ext_version,&bonds,sizeof(bonds))<=0)return false;
    return package_core::start_stages(host,stages);
}
const San14FeatureDescV1 desc={sizeof(San14FeatureDescV1),san14_package_abi,"merit",&start};
}
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {return abi==san14_package_abi?&desc:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
