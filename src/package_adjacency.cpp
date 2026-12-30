// SAN14F_adjacency.dll: the regional bonus of an army fills day by day, region by region (user 2026-12-26). Its hooks are the only two CALLs
// of the original's regional function and one at the start of a 순, so it runs with the 숙련 설정 hooks (SAN14_Convenience.dll) on, off or refused. With them on, their hook
// asks the cell adjacency_ramp.score. Without this DLL the cell is empty and the bonus is the original's (or 숙련 설정's).
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
#include "package_save.h"
#include "native_adjacency_ramp.inl"
namespace {
const services::FnCell<int (*)(int)> score_link{"adjacency_ramp.score"};
bool ramp_row() {
    const bool ok=adjacency_ramp::install();
    services::FnCell<int (*)(int)>{"adjacency_ramp.score"}=ok?&adjacency_ramp::score_cell:nullptr;
    int (*const linked)(int)=score_link;
    log_event("adjacency_ramp_link",linked?1u:0u);
    return ok;
}
const San14CoreSavePluginV1 charges=package_save::entry<&adjacency_ramp::sidecar_plugin>(110);
const San14CoreModuleV1 rows[]={{sizeof(San14CoreModuleV1),"adjacency-ramp","adjacency_ramp",&package_core::run<&ramp_row>}};
bool __cdecl start(const San14HostApiV1 *host) {
    // The save entry first (as package_merit.cpp): a refusal leaves no row of this package.
    package_save::ready=&package_core::ensure_bound;package_core::host_api=host;
    if(!host || host->size<offsetof(San14HostApiV1,ext_add)+sizeof(host->ext_add) || !host->ext_add)return false;
    if(host->ext_add(charges.owner,SAN14_EXT_CORE_SAVE_PLUGIN,san14_core_ext_version,&charges,sizeof(charges))<=0)return false;
    return package_core::start_rows(host,"adjacency",rows);
}
const San14FeatureDescV1 desc={sizeof(San14FeatureDescV1),san14_package_abi,"adjacency",&start};
}
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {return abi==san14_package_abi?&desc:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
