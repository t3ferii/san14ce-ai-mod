// SAN14F_tactics.dll: 전법 묶음 (전법 우선순위와 출진 화면 단추, 개성·전법 툴팁, 전법 끌어 배우기, 매복기동·파괴공작 제안) as a feature package
// (refactor stage 5, eighth bundle, s62c, 2026-12-16; docs/PACKAGE_RULES.md 1.6 to 1.12, 1.16, 2, 4.6). The moved text is the one
// SAN14_Convenience.dll compiled before the move, and the convenience table keeps its rows (name, place, switch) and runs the installs
// through core.module, inside the row's journal scope, so the order, the mod window's live switch and the log lines stay as they were.
// Modules: drag_learn, trait-hover, tactic-priority, ambush. They call each other here; nothing of that goes through Host.
//  - trait_hover: the hub asks its start check through core.stage "trait_hover" (src/trait_hover_stage.h on its side). The duel markers and
//    the collab sweep are shared with SAN14F_modpack.dll through the convenience module's cells (modpack_bridge.h), the two peer decisions
//    are that module's flags.
//  - ambush: its table for the briefing and the two ticket functions of building_destruction go into the convenience module's cells. The
//    combat module's shared table comes through Host's combat.links.
//  - The save files .tactics and .ambush are core.save_plugin entries at the positions their built-in rows had (20, 60).
//  - Without this DLL the four rows install nothing, as with their switches off, and the game's own code runs.
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
#include "native_layout_client.inl"
#include "package_ui_links.h"
#include "package_save.h"
#include "modpack_bridge.h"
namespace building_destruction {
inline services::FnCell<bool (*)(Obj person,Obj region)> ticket_use{"building_destruction.ticket_use"};
inline services::FnCell<bool (*)(Obj person,Obj region)> ticket_ready{"building_destruction.ticket_ready"};
}
namespace {
struct HubFlag {   // a bool of the convenience module, read at each use (unbound = false)
    const char *name;
    operator bool() const {void **c=services::bridge_cell(name);return c && *reinterpret_cast<const bool *>(c);}
};
const HubFlag trait_hover_yield{"trait_hover.yield"},modpack_yield_collab{"collab.yield"};
}
#include "native_drag_learn.inl"
#include "native_trait_hover.inl"
#include "native_tactic_memory_save.inl"
#include "native_tactic_priority.inl"
#include "native_ambush.inl"
namespace {
bool drag_row() {drag_learn::install();return true;}   // the convenience row ignored its result the same way
uint32_t hover_prepare(uint32_t parts) {return parts && !trait_hover_guards_ok()?parts:0;}
uint32_t hover_publish(uint32_t parts) {return parts;}   // nothing to publish: the hooks go in with the row
const San14CoreSavePluginV1 saves[]={package_save::entry<&tactic_memory_sidecar_plugin>(20),package_save::entry<&ambush::sidecar_plugin>(60)};
// Row owner = the moved module's id (Host owner of its core.module entry; tools/runtime_table.py counts one entry per moved module).
const San14CoreModuleV1 rows[]={{sizeof(San14CoreModuleV1),"drag_learn","drag_learn",&package_core::run<&drag_row>},
                                {sizeof(San14CoreModuleV1),"tactic-priority","tactic_priority",&package_core::run<&tactic_priority::install>},
                                {sizeof(San14CoreModuleV1),"trait-hover","trait_hover",&package_core::run<&trait_hover_install>},
                                {sizeof(San14CoreModuleV1),"ambush","ambush",&package_core::run<&ambush::install>}};
const San14CoreStageV1 stages[]={{sizeof(San14CoreStageV1),"trait-hover","trait_hover",&package_core::stage<&hover_prepare>,&package_core::stage<&hover_publish>}};
bool __cdecl start(const San14HostApiV1 *host) {
    // The save entries first (as package_merit.cpp): a refusal leaves no row of this package.
    package_save::ready=&package_core::ensure_bound;
    package_core::host_api=host;
    if(!host || host->size<offsetof(San14HostApiV1,ext_add)+sizeof(host->ext_add) || !host->ext_add)return false;
    for(const San14CoreSavePluginV1 &s:saves)if(host->ext_add(s.owner,SAN14_EXT_CORE_SAVE_PLUGIN,san14_core_ext_version,&s,sizeof(s))<=0)return false;
    return package_core::start_stages(host,stages) && package_core::start_rows(host,"tactics",rows);
}
const San14FeatureDescV1 desc={sizeof(San14FeatureDescV1),san14_package_abi,"tactics",&start};
}
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {return abi==san14_package_abi?&desc:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
