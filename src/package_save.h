#pragma once
// A moved module's save plugin as a core.save_plugin entry (refactor stage 4 frame, s56c, 2026-12-15; contract in service_contracts.h,
// taken by core_ext_save.h). The module keeps its save_host::SidecarPlugin text and its file format; package_save::entry wraps it:
//  - the job arrives as name and archive hash; the wrapper rebuilds the save_host::Job and the completed-job object that the moved texts
//    cast job.source to (its merit store is empty: only the merit plugin itself reads that).
//  - exceptions end here: a throwing snapshot or write reports false, a throwing restore resets the plugin (restore(nullptr)), as the
//    list did for a built-in row.
//  - the game can save or load before the row's install ran (its switch is off), so every call binds the package first (ready).
#include "save_host.h"
#include "merit_bond.h"
#include "service_contracts.h"
namespace package_save {
inline bool (*ready)();   // package_core::ensure_bound in a package (package_quick.cpp adds its links); nullptr = nothing to bind (fixtures)
inline bool bound() {return !ready || ready();}
struct Job {
    merit::SaveCoordinator::Completed completed;
    save_host::Job job;
    explicit Job(const San14SaveJobV1 &j) {
        completed.name.assign(j.name,j.name_length);memcpy(completed.binding.data(),j.binding,completed.binding.size());
        job.name=completed.name;job.binding=completed.binding;job.source=&completed;
    }
    Job(const Job &)=delete;Job &operator=(const Job &)=delete;
};
template<const save_host::SidecarPlugin *P> bool __cdecl active() {return bound() && (!P->active || P->active());}   // unbound = off
template<const save_host::SidecarPlugin *P> bool __cdecl snapshot() {
    if(!bound())return false;   // s61b: a snapshot may read the game (merit); the list calls it whether the plugin is active or not
    try {if(P->snapshot)P->snapshot();return true;} catch(...) {return false;}
}
template<const save_host::SidecarPlugin *P> bool __cdecl write(const San14SaveJobV1 *j,San14SaveWrittenV1 *out) {
    bound();
    save_host::Written w;bool ok=false;
    try {const Job job(*j);ok=P->write(job.job,w);} catch(...) {ok=false;}
    out->state=w.state;out->length=w.len;memcpy(out->hash,w.hash.data(),sizeof(out->hash));
    return ok;
}
template<const save_host::SidecarPlugin *P> void __cdecl begin_load() {
    bound();
    try {if(P->begin_load)P->begin_load();} catch(...) {}
}
template<const save_host::SidecarPlugin *P> bool __cdecl restore(const San14SaveJobV1 *j) {
    if(!bound())return false;
    try {
        if(!j)return P->restore(nullptr);
        const Job job(*j);return P->restore(&job.job);
    } catch(...) {try {P->restore(nullptr);} catch(...) {}return false;}
}
// position = the place the convenience module's registry gave the plugin (module_registry.json sidecars order) before the move.
template<const save_host::SidecarPlugin *P> San14CoreSavePluginV1 entry(uint32_t position) {
    return {sizeof(San14CoreSavePluginV1),P->name,position,P->ext,P->version,P->log_ok,P->log_fail,
            &active<P>,&snapshot<P>,&write<P>,&begin_load<P>,&restore<P>,P->keep?1u:0u};
}
}
