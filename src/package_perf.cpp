// SAN14F_perf.dll: the [performance] bundle as a feature package (refactor stage 5, first bundle, 2026-12-15; docs/PACKAGE_RULES.md
// 1.6, 2 and 4.6: path-fast, path-count, appear-batch, rank-fast). Modules move in one at a time; each moved text is the one
// SAN14_Convenience.dll compiled before the move, and the convenience table keeps its row (name, place, switch) and runs the install
// through core.module, inside the row's journal scope, so the order, the mod window's live switch and the log lines stay as they were.
// Without this DLL (load_list.ini off) a moved row installs nothing, as with its switch off, and the game's own code runs.
//  - s54a: rank_fast (officer move rank comparator, native_rank_fast.inl).
//  - s54b: appear_batch (army appearance frames, native_appear_batch.inl). Its face prefetch runs the convenience module's
//    appear-prefetch list and its diagnostic step is that module's (core.runtime appear_prefetch, appear_slot).
//  - s54d: path_fast (path search frame, native_path_fast.inl, with its children path_alt, sort_cache, path_city_ring, the turn reuse,
//    the ZOC walk and the route editor site) and path_count (diagnostic search count, native_path_count.inl). SAN14_Convenience.dll
//    keeps path_fast's start guards (its prepare and the mod window's live row). The route editor site reads the convenience module's
//    leg sink (route_display sets it there); path_count reads its force-AI span profile and registers its day flush on
//    core.progress_flush under the same owner and order as the convenience row it replaces (core.runtime leg_sink, progress_profile,
//    progress_scope; PACKAGE_RULES 1.7).
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
// s54d: path_fast's route editor site calls the convenience module's leg sink through this cell (move_days_core.inl leg_sink there).
namespace move_days {
using LegSink=void(*)(Obj result,Obj ctx,unsigned start,Obj goals);
struct LegSinkCell {operator LegSink() const {return services::package_leg_sink?*services::package_leg_sink:nullptr;}};
inline const LegSinkCell leg_sink{};
}
#include "native_rank_fast.inl"
#include "native_appear_batch.inl"
#include "native_path_fast.inl"
#include "native_path_count.inl"
namespace {
#ifndef NO_RUNTIME_LOG
// Was split_path_count_install (native_split_install.inl) in the convenience module; same text but the two convenience values.
bool path_count_install() {
    if(path_fast::active)log_event("path_count_skipped_path_fast");
    else path_count::install(services::progress_profile_on(),[]() {return services::progress_scope_on();});
    return true;
}
// The convenience module subscribed path_count's flush to its progress_flush list (owner path_count, order 10, always active).
void __cdecl path_count_flush() {path_count::flush();}
const San14CoreTickV1 path_count_tick={sizeof(San14CoreTickV1),"path_count",10,nullptr,&path_count_flush};
#endif
// Row owner = the moved module's id (Host owner of its core.module entry; tools/runtime_table.py counts one entry per moved module).
const San14CoreModuleV1 rows[]={{sizeof(San14CoreModuleV1),"appear-batch","appear_batch",&package_core::run<&appear_batch::install>},
                                {sizeof(San14CoreModuleV1),"rank-fast","rank_fast",&package_core::run<&rank_fast::install>},
                                {sizeof(San14CoreModuleV1),"path-fast","path_fast",&package_core::run<&path_fast::install>}
#ifndef NO_RUNTIME_LOG
                               ,{sizeof(San14CoreModuleV1),"path-count","path_count",&package_core::run<&path_count_install>}
#endif
                               };
bool __cdecl start(const San14HostApiV1 *host) {
#ifndef NO_RUNTIME_LOG
    // Before the convenience prepare (PACKAGE_RULES 1.5), so it lands where the convenience row was (the list's only entry today). First,
    // so a refusal leaves nothing registered; without the rows the entry only finds path_count inactive (its flush returns at once).
    if(!host || host->size<offsetof(San14HostApiV1,ext_add)+sizeof(host->ext_add) || !host->ext_add ||
       host->ext_add("path_count",SAN14_EXT_CORE_PROGRESS_FLUSH,san14_core_ext_version,&path_count_tick,sizeof(path_count_tick))<=0)return false;
#endif
    return package_core::start_rows(host,"perf",rows);
}
const San14FeatureDescV1 desc={sizeof(San14FeatureDescV1),san14_package_abi,"perf",&start};
}
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {return abi==san14_package_abi?&desc:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
