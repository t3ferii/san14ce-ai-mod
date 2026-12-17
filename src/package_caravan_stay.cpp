// SAN14F_caravan_stay.dll: [game_flow] caravan_stay as a feature package (refactor stage 2, first pilot, 2026-12-14;
// docs/PACKAGE_RULES.md 1.6). The module text (native_caravan_stay.inl) is the one SAN14_Convenience.dll compiled before the move; the
// convenience table keeps the row (name, place, switch) and runs this install through core.module, inside the row's journal scope, so
// the order, the mod window's live switch and the log lines stay as they were. Without this DLL (load_list.ini off) the row installs
// nothing, as with the switch off.
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
#include "native_caravan_stay.inl"
namespace {
const San14CoreModuleV1 rows[]={{sizeof(San14CoreModuleV1),"caravan-stay","caravan_stay",&package_core::run<&caravan_stay::install>}};
bool __cdecl start(const San14HostApiV1 *host) {return package_core::start_rows(host,"caravan-stay",rows);}
const San14FeatureDescV1 desc={sizeof(San14FeatureDescV1),san14_package_abi,"caravan-stay",&start};
}
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {return abi==san14_package_abi?&desc:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
