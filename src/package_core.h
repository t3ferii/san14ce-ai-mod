#pragma once
// Runtime binding of a feature package (refactor stage 2, docs/PACKAGE_RULES.md 1.6). SPLIT_PACKAGE translation units only, after
// native_core.inl: a moved module row keeps its text, and this header makes the state it reads the convenience module's.
//  - core.runtime (service_contracts.h) arrives with every install call of the row (package_rows.h in the convenience module). The first
//    usable table binds image, the ModFeatures the switches live in, the log writer and the patch journal; an unknown game build also
//    adopts the convenience module's resolved address table (ga::adopt takes nothing on a known build).
//  - Each install runs with the convenience module's ga::original_view of the calling thread (the mod window's late install reads the
//    game's own bytes under our earlier hooks), and a byte its guards found changed goes back as the convenience module's view_miss.
//  - s52a (2026-12-15): a table that carries them also binds the [diagnostics] enabled cell, the log day and the army appearance step
//    (native_core.inl, native_cost_profile.h); an older table leaves them unbound (diagnostics off, own day, no step).
//  - s54b (2026-12-15): a table that carries it also binds the appear-prefetch runner (services::run_appear_prefetch below); an older
//    table leaves it unbound (the moved appearance frame requests no faces ahead, as with face_prefetch off).
//  - s54d (2026-12-15): a table that carries them also binds the route editor's leg sink cell and the force-AI span profile
//    (services::package_leg_sink, progress_profile_on, progress_scope_on below); an older table leaves them unbound (no sink, no spans).
//  - s55a (2026-12-15): a table that carries them also binds the convenience module's Layout client (package_layout below, read by
//    native_layout_client.inl in a package) and its named bridge cells (services::package_bridge_cell); an older table leaves them unbound
//    (a moved module registers no Layout hook, as with Layout missing, and sets no bridge cell).
//  - s56a (2026-12-15): a table that carries them also binds the module-wide `enabled` flag, the original-byte view, the relay entries for
//    Layout whitelist slots and the cost profile (native_core.inl, patch_journal.h, package_layout::entry below, native_cost_profile.h); an
//    older table leaves them unbound (the moved hooks pass through, no whitelist slot, no cost rows).
//  - s56c / s56d (2026-12-15): ensure_bound binds outside an install (save plugins), and a table that carries ui_links binds the shared window
//    parts (package_ui_links.h); an older table leaves them unbound (no toast, no number pad, no drawn field).
//  - s57 (2026-12-15): stage<> runs a moved feature's prepare or publish for core.stage with the same binding and view as run<>;
//    start_stages registers the entries.
//  - s60a (2026-12-16): ensure_bound may run on two threads at once (a map tick on the UI thread and an overlay probe on the Present thread of a
//    package whose rows are all off): every writer stores the same values and image goes last, behind a release fence.
//  - s62b (2026-12-16): a table that carries them also binds the journal row setter (patch_journal::Scope in a package), the crash record's
//    phase cell (NativePhase, native_core.inl) and the combat module's departure scope; an older table leaves them unbound (a stage's writes
//    stay in the row the convenience module opened, the record keeps the caller's phase, no departure scope).
//  - A table of another build (size, ModFeatures layout) is refused: the row installs nothing (logged when the table has a log).
#ifndef SPLIT_PACKAGE
#error "package_core.h belongs to SPLIT_PACKAGE translation units"
#endif
#include <stddef.h>
#include <atomic>
#include "host_api.h"
#include "package_api.h"
#include "service_contracts.h"
// s54b: the appear-prefetch list (core_services.h) is the convenience module's; a package keeps no list, only the runner it was handed.
namespace services {
inline void (__cdecl *package_appear_prefetch)(uint8_t *state);
inline void run_appear_prefetch(uint8_t *state) {if(package_appear_prefetch)package_appear_prefetch(state);}
// s54d: cells of the convenience module that path-fast and path-count read (service_contracts.h core.runtime).
inline void (__cdecl **package_leg_sink)(uint8_t *result,uint8_t *ctx,unsigned start,uint8_t *goals);
inline bool (__cdecl *package_progress_profile)();
inline bool (__cdecl *package_progress_scope)();
[[maybe_unused]] inline bool progress_profile_on() {return package_progress_profile && package_progress_profile();}
[[maybe_unused]] inline bool progress_scope_on() {return package_progress_scope && package_progress_scope();}
// s62b: the combat module's departure scope as the convenience module calls it (personnel's departure node); unbound = not called.
inline void (__cdecl *package_departure_scope)(int delta);
[[maybe_unused]] inline void departure_scope(int delta) {if(package_departure_scope)package_departure_scope(delta);}
// s55a: a named function pointer cell of the convenience module (core.runtime bridge_cell); nullptr = unbound or unknown name.
inline void **(__cdecl *package_bridge_cell)(const char *name);
[[maybe_unused]] inline void **bridge_cell(const char *name) {return package_bridge_cell?package_bridge_cell(name):nullptr;}
// A function pointer cell of that kind under its old name: assigning sets the convenience module's cell, reading reads it (unbound = null).
template<class F> struct FnCell {
    const char *name;
    F *cell() const {return (F *)bridge_cell(name);}   // a C cast: F may be a pointer to const data
    FnCell &operator=(F f) {if(F *c=cell())*c=f;return *this;}
    operator F() const {F *c=cell();return c?*c:nullptr;}
};
}
// s55a: the convenience module's Layout client (core.runtime layout_api ... layout_rollback); native_layout_client.inl forwards to it.
namespace package_layout {
inline const void *(__cdecl *api)();
inline int (__cdecl *remember)(int handle);
inline unsigned (__cdecl *mark)();
inline void (__cdecl *rollback)(unsigned mark);
inline void *(__cdecl *entry)(unsigned slot,void *replacement);   // s56a: whitelist slots
}
// s56d: the convenience module's shared window parts (core.runtime ui_links); package_ui_links.h gives them their old names.
namespace package_ui {inline const San14UiLinksV1 *links;}
namespace package_core {
inline bool usable(const San14CoreRuntimeV1 *r) {
    return r && r->size>=offsetof(San14CoreRuntimeV1,diagnostic_flag) && r->image && r->features && r->features_size==sizeof(ModFeatures) &&
           r->journal_note && r->ga_table && r->original_view && r->view_miss;
}
// Bound once (the table and its pointers stay the same while the game runs); later installs (the mod window) find it bound.
inline void bind(const San14CoreRuntimeV1 *r) {
    if(image==r->image && package_features==r->features)return;
    package_features=static_cast<ModFeatures *>(r->features);
#ifndef NO_RUNTIME_LOG
    package_log=r->log;
#endif
    patch_journal::forward_note=r->journal_note;
    if(r->size>=offsetof(San14CoreRuntimeV1,appear_prefetch)) {
#ifndef NO_RUNTIME_LOG
        package_diagnostic_logging=r->diagnostic_flag;
        if(r->log_day_cell)package_log_day=r->log_day_cell;
        appear_probe::package_appear_slot=r->appear_slot;
#endif
    }
    if(r->size>=offsetof(San14CoreRuntimeV1,leg_sink))services::package_appear_prefetch=r->appear_prefetch;
    if(r->size>=offsetof(San14CoreRuntimeV1,layout_api)) {
        services::package_leg_sink=r->leg_sink;
        services::package_progress_profile=r->progress_profile;services::package_progress_scope=r->progress_scope;
    }
    if(r->size>=offsetof(San14CoreRuntimeV1,enabled_flag) && r->layout_api && r->layout_remember && r->layout_mark && r->layout_rollback) {
        package_layout::api=r->layout_api;package_layout::remember=r->layout_remember;
        package_layout::mark=r->layout_mark;package_layout::rollback=r->layout_rollback;
    }
    if(r->size>=offsetof(San14CoreRuntimeV1,enabled_flag))services::package_bridge_cell=r->bridge_cell;
    if(r->size>=offsetof(San14CoreRuntimeV1,ui_links)) {
        package_enabled=r->enabled_flag;patch_journal::forward_original=r->original_byte;package_layout::entry=r->layout_entry;
#ifdef RUNTIME_COST_PROFILE
        if(r->cost && r->cost->size>=sizeof(San14CostProfileV1))costprofile::bridge=r->cost;
#endif
    }
    if(r->size>=sizeof(San14CoreRuntimeV1)) {
        patch_journal::forward_scope=r->journal_scope;package_phase_slot=r->phase_slot;services::package_departure_scope=r->departure_scope;
    }
    if(r->size>=offsetof(San14CoreRuntimeV1,journal_scope) && r->ui_links && r->ui_links->size>=sizeof(San14UiLinksV1))package_ui::links=r->ui_links;
    unsigned count=0;const unsigned *vals=r->ga_table(&count);
    ga::adopt(vals,count);
    std::atomic_thread_fence(std::memory_order_release);
    image=r->image;
}
// s56c: binds before the row's install ran (the save plugin: the game may save or load while the row's switch is off). core.runtime is on
// Host from the convenience module's prepare on; false = not there yet, or another build's.
inline const San14HostApiV1 *host_api;
inline bool ensure_bound() {
    if(image) {std::atomic_thread_fence(std::memory_order_acquire);return true;}
    if(!host_api || !host_api->svc_get)return false;
    uint32_t size=0;
    const auto *r=static_cast<const San14CoreRuntimeV1 *>(host_api->svc_get(SAN14_SVC_CORE_RUNTIME,san14_core_runtime_version,&size));
    if(!usable(r))return false;
    bind(r);return true;
}
// A call into moved code with the runtime bound and the caller's original-byte view; refused when the table is not usable.
template<class T,class F> T call(const San14CoreRuntimeV1 *r,T refused,F moved) {
    if(!usable(r)) {
        if(r && r->size>=offsetof(San14CoreRuntimeV1,log)+sizeof(r->log) && r->log)
            r->log("package_runtime_rejected",r->size,r->features_size,static_cast<unsigned>(sizeof(ModFeatures)));
        return refused;
    }
    bind(r);
    unsigned char (*const saved)(const unsigned char *)=ga::original_view;
    ga::original_view=r->original_view();ga::view_miss=nullptr;
    const T result=moved();
    if(ga::view_miss)r->view_miss(ga::view_miss);
    ga::original_view=saved;ga::view_miss=nullptr;
    return result;
}
// The row's install (core.module install): Install is the moved module's own install().
template<bool (*Install)()> bool __cdecl run(const San14CoreRuntimeV1 *r) {return call(r,false,[]{return Install();});}
// A stage (core.stage prepare / publish): Stage takes the wanted part bits and returns the failed ones.
template<uint32_t (*Stage)(uint32_t)> uint32_t __cdecl stage(const San14CoreRuntimeV1 *r,uint32_t parts) {
    return call(r,san14_core_stage_refused,[parts]{return Stage(parts);});
}
// A package's start: adds its rows to core.module, each under its row's owner (the moved module's id, s54c: a bundle package such as
// SAN14F_perf carries several modules; the pilots' rows name the package id, which is their module id), else the package id. No Host or
// a refused entry = false (nothing runs; the convenience row logs package_row_missing).
template<unsigned N> bool start_rows(const San14HostApiV1 *host,const char *owner,const San14CoreModuleV1 (&rows)[N]) {
    if(!host || host->size<offsetof(San14HostApiV1,ext_add)+sizeof(host->ext_add) || !host->ext_add)return false;
    host_api=host;
    bool all=true;
    for(const San14CoreModuleV1 &row:rows)
        all=host->ext_add(row.owner?row.owner:owner,SAN14_EXT_CORE_MODULE,san14_core_module_version,&row,sizeof(row))>0 && all;
    return all;
}
// s57: the package's core.stage entries, each under its moved module's id.
template<unsigned N> bool start_stages(const San14HostApiV1 *host,const San14CoreStageV1 (&stages)[N]) {
    if(!host || host->size<offsetof(San14HostApiV1,ext_add)+sizeof(host->ext_add) || !host->ext_add)return false;
    bool all=true;
    for(const San14CoreStageV1 &s:stages)all=host->ext_add(s.owner,SAN14_EXT_CORE_STAGE,san14_core_stage_version,&s,sizeof(s))>0 && all;
    return all;
}
}
