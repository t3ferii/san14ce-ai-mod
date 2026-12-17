// SAN14F_hire.dll: [game_flow] hire_editor, 「고용무장 편집기」 (hire1217, 2026-12-17; docs/PACKAGE_RULES.md 2). Two parts:
//  - the rules of 고용무장 candidates, their cap count and their leaving the force (native_hire.inl, eight CALL sites of its own);
//  - the title-screen window (native_hire_window.inl) and its trait list (native_hire_picker.inl, native_hire_search.inl). The row
//    「고용무장 편집기」 is made by the title module of SAN14_Convenience.dll, which finds this window's table in the bridge cell "hire.title".
// The convenience table keeps the row (name, place, switch) and runs this install through core.module. Without this DLL, or with the
// switch off: no row on the title screen, and the original rules.
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
#include "native_layout_client.inl"
#include "package_ui_links.h"
#include <imm.h>
#include <iterator>
#include "native_ui_callable.inl"
#include "native_hire.inl"
#include "native_hire_search.inl"
#include "native_hire_picker.inl"
#include "native_hire_window.inl"
namespace {
bool install() {
    if(!hire::install())return false;
    services::FnCell<const hire_title_bridge::Window *> title{"hire.title"};
    if(!title.cell())log_event("hire_title_unbound");   // an older convenience module: the rules run, no row
    title=&hire_window::bridge;
    return true;
}
const San14CoreModuleV1 rows[]={{sizeof(San14CoreModuleV1),"hire-editor","hire",&package_core::run<&install>}};
bool __cdecl start(const San14HostApiV1 *host) {return package_core::start_rows(host,"hire",rows);}
const San14FeatureDescV1 desc={sizeof(San14FeatureDescV1),san14_package_abi,"hire",&start};
}
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {return abi==san14_package_abi?&desc:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
