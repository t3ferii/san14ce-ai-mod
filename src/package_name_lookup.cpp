// SAN14F_name_lookup.dll: [performance] name_lookup as a feature package (refactor stage 2, second pilot, 2026-12-15;
// docs/PACKAGE_RULES.md 1.6). The module text (native_name_lookup.inl) is the one SAN14_Convenience.dll compiled before the move; the
// convenience table keeps the row (name, place, switch) and runs this install through core.module, inside the row's journal scope, so
// the order and the log lines stay as they were. Its diagnostic measurement reads the convenience module's [diagnostics] switch, log
// day and army appearance step (core.runtime, s52a). Without this DLL (load_list.ini off) the row installs nothing, as with the switch
// off, and the game's own name scan runs.
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
#include "native_name_lookup.inl"
namespace {
const San14CoreModuleV1 rows[]={{sizeof(San14CoreModuleV1),"name-lookup","name_lookup",&package_core::run<&install_name_lookup>}};
bool __cdecl start(const San14HostApiV1 *host) {return package_core::start_rows(host,"name-lookup",rows);}
const San14FeatureDescV1 desc={sizeof(San14FeatureDescV1),san14_package_abi,"name-lookup",&start};
}
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {return abi==san14_package_abi?&desc:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
