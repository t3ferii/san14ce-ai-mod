// SAN14F_advisor.dll: the [domestic] / advisor bundle as a feature package (refactor stage 5, second bundle, 2026-12-15;
// docs/PACKAGE_RULES.md 1.6 to 1.8, 2 and 4.6). Modules move in one at a time; each moved text is the one SAN14_Convenience.dll
// compiled before the move, and the convenience table keeps its row (name, place, switch) and runs the install through core.module,
// inside the row's journal scope, so the order, the mod window's live switch and the log lines stay as they were. Without this DLL
// (load_list.ini off) a moved row installs nothing, as with its switch off, and the game's own code runs.
//  - s55a: domestic_shortcut (내정 단축, native_domestic_shortcut.inl). The first moved module whose hooks go through SAN14_Layout.dll:
//    this package compiles native_layout_client.inl routed to the convenience module's client (core.runtime layout_api ... layout_rollback,
//    PACKAGE_RULES 1.8), so its eight registry rows (owner domestic_shortcut, layout_registry.h) join that module's handle list and the
//    row's journal as before. The city tree menu rows it hands the editing screen stay inside this DLL (domestic_shortcut_bridge.h).
//  - s63b: terrain-edit-ui (부동산 개발 편집 화면, native_terrain_edit_ui.inl). Its six vtable slots go in through core.stage "terrain_edit"
//    (native_terrain_edit_stage.inl) at the place split_publish had them. The terrain engine and the .terrain side file stay in the
//    convenience module; the two meet through the tables of terrain_edit_bridge.h.
//  - s63c: advisor-briefing (군사의 열흘 보고, native_advisor_briefing.inl). Its start check is core.stage "advisor_briefing", its install the
//    table row. The overlay that draws the report, its input and the two HUD slots stay in the convenience module: the report reaches them
//    through advisor_overlay_bridge.h (package_advisor_overlay.h has the old names) and is called back through advisor_report_bridge.h.
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
#include "native_layout_client.inl"
#include "native_ui_callable.inl"   // the game's std::function layout (picker callbacks); stateless, one copy per DLL
#include "package_advisor_overlay.h"
#include "advisor_report_bridge.h"
#include "host_links.h"   // editor.faces (audit1226-1)
#include "native_advisor_briefing.inl"
#include "native_domestic_shortcut.inl"
#include "native_terrain_edit_ui.inl"
#include "native_terrain_edit_stage.inl"
namespace {
// The report's table for the hub (advisor_briefing_stage.h there).
void __cdecl report_hud(uint8_t *layout,bool eligible,bool modal) {advisor_briefing::hud(layout,eligible,modal);}
bool __cdecl report_add_item(const wchar_t *text) {try {return advisor_briefing::add_item(text);} catch(...) {return false;}}
void __cdecl report_publish_late() {advisor_briefing::publish_late();}
bool __cdecl report_settled() {return advisor_briefing::settled();}
const advisor_report_bridge::Report report={sizeof(advisor_report_bridge::Report),&report_hud,&report_add_item,&report_publish_late,&report_settled};
// parts 1 = the start check, 0 = only whether the report can run here: the overlay's table has to fit this build's.
uint32_t briefing_prepare(uint32_t parts) {
    if(!briefing_overlay::bind())return san14_core_stage_refused;
    services::FnCell<const advisor_report_bridge::Report *>{"advisor_briefing.report"}=&report;faces_read::shared_path=&host_links::shared_face;
    return parts && !advisor_briefing_guards_match()?parts:0;
}
uint32_t briefing_publish(uint32_t parts) {return parts;}   // nothing to publish: the hooks go in with the row
// Row owner = the moved module's id (Host owner of its core.module entry; tools/runtime_table.py counts one entry per moved module).
const San14CoreModuleV1 rows[]={{sizeof(San14CoreModuleV1),"domestic-shortcut","domestic_shortcut",&package_core::run<&domestic_shortcut::install>},
                                {sizeof(San14CoreModuleV1),"advisor-briefing","advisor_briefing",&package_core::run<&advisor_briefing::install>}};
const San14CoreStageV1 stages[]={{sizeof(San14CoreStageV1),"advisor-briefing","advisor_briefing",&package_core::stage<&briefing_prepare>,
                                  &package_core::stage<&briefing_publish>},
                                 {sizeof(San14CoreStageV1),"terrain-edit-ui","terrain_edit",&package_core::stage<&terrain_screen_prepare>,
                                  &package_core::stage<&terrain_screen_publish>}};
bool __cdecl start(const San14HostApiV1 *host) {return package_core::start_rows(host,"advisor",rows) && package_core::start_stages(host,stages);}
const San14FeatureDescV1 desc={sizeof(San14FeatureDescV1),san14_package_abi,"advisor",&start};
}
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {return abi==san14_package_abi?&desc:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
