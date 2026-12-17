#pragma once
// Rows of the convenience module table that live in a feature package (refactor stage 2 pilots, 2026-12-14; docs/PACKAGE_RULES.md 1.6,
// contracts core.module / core.runtime in service_contracts.h). SAN14_Convenience.dll side.
//  - At prepare (MODULE_SUBSCRIBE_PACKAGES, with the core.* points) take() reads the core.module entries a package registered from its
//    start(). Nothing registered (every install without a package) = nothing is provided and nothing is logged.
//  - The generated table keeps the moved row (name, place, wanted gate); its install is package_rows::install(name). That runs the
//    package's install on this thread, inside the row's patch journal scope (split_install_row), so the order, the feature_order hash,
//    the journal and the mod window's live switch are as before the move.
//  - A row whose package is missing or switched off in load_list.ini installs nothing and returns true (the row's former install ignored
//    its result the same way): package_row_missing(name hash) is logged once per row and start.
//  - s57: take() also takes the core.stage entries (a moved feature that the convenience module prepares and publishes itself). stage(name)
//    finds one; a feature whose stage is missing is switched off by the convenience module (src/modpack_stage.h), logged the same way.
//  - s62d: entries that do not fit into kMax / kMaxStages are counted in refused and logged (package_rows_over: point 0 = core.module,
//    1 = core.stage, how many, the limit). tools/gen_module_table.py --check compares the moved rows with kMax before a build.
// The runtime table is filled by the convenience module (native_split_install.inl) before take(); a fixture fills its own.
#include <stdint.h>
#include <string.h>
#include "host_services.h"
#include "service_contracts.h"
namespace package_rows {
constexpr unsigned kMax=24;
inline const San14CoreModuleV1 *rows[kMax];
inline unsigned row_count,refused;
constexpr unsigned kMaxStages=8;
inline const San14CoreStageV1 *stages[kMaxStages];
inline unsigned stage_count;
inline bool provided;
inline San14CoreRuntimeV1 runtime;   // zero until the convenience module fills it (size set there)
inline void (*log)(const char *kind,unsigned a,unsigned b,unsigned c)=nullptr;   // the module's logger (nullptr = none)
inline bool name_ok(const char *name) {   // as Host's owner names: 1..31 printable ASCII characters
    if(!name)return false;
    unsigned n=0;
    for(;name[n];++n)if(n>=31 || static_cast<unsigned char>(name[n])<0x20 || static_cast<unsigned char>(name[n])>0x7E)return false;
    return n>0;
}
inline unsigned hash(const char *name) {
    unsigned h=2166136261u;
    for(;name && *name;++name)h=(h^static_cast<unsigned char>(*name))*16777619u;
    return h;
}
inline const San14CoreModuleV1 *find(const char *name) {
    for(unsigned i=0;i<row_count;++i)if(!strcmp(rows[i]->name,name))return rows[i];
    return nullptr;
}
inline const San14CoreStageV1 *stage(const char *name) {
    for(unsigned i=0;i<stage_count;++i)if(!strcmp(stages[i]->name,name))return stages[i];
    return nullptr;
}
// prepare: takes the entries (registration order; a second entry for a name is refused) and, when one was taken, offers core.runtime.
// Returns the number of rows taken (stage_count: the stages). a == nullptr (no broker) takes nothing.
inline unsigned take(const San14HostApiV1 *a) {
    row_count=refused=stage_count=0;
    if(!host_services::available(a))return 0;
    const San14CoreModuleV1 *e[kMax];
    unsigned over=0;
    const int n=host_services::list<San14CoreModuleV1>(a,SAN14_EXT_CORE_MODULE,san14_core_module_version,e,static_cast<int>(kMax),&over);
    if(over) {refused+=over;if(log)log("package_rows_over",0,over,kMax);}
    for(int i=0;i<n;++i) {
        if(!name_ok(e[i]->owner) || !name_ok(e[i]->name) || !e[i]->install || find(e[i]->name)) {++refused;continue;}
        rows[row_count++]=e[i];
    }
    const San14CoreStageV1 *s[kMaxStages];
    const int m=host_services::list<San14CoreStageV1>(a,SAN14_EXT_CORE_STAGE,san14_core_stage_version,s,static_cast<int>(kMaxStages),&over);
    if(over) {refused+=over;if(log)log("package_rows_over",1,over,kMaxStages);}
    for(int i=0;i<m;++i) {
        if(!name_ok(s[i]->owner) || !name_ok(s[i]->name) || !s[i]->prepare || !s[i]->publish || stage(s[i]->name)) {++refused;continue;}
        stages[stage_count++]=s[i];
    }
    if((row_count || stage_count) && !provided)
        provided=a->svc_provide("convenience",SAN14_SVC_CORE_RUNTIME,san14_core_runtime_version,&runtime,sizeof(runtime))>0;
    return row_count;
}
// Logged miss: once per row or stage name and start (hex 1 = a stage).
inline void missing(const char *name,bool is_stage=false) {
    static const char *missed[kMax+kMaxStages];static unsigned missed_count;
    for(unsigned i=0;i<missed_count;++i)if(missed[i]==name)return;
    if(missed_count<kMax+kMaxStages)missed[missed_count++]=name;
    if(log)log("package_row_missing",hash(name),is_stage?stage_count:row_count,is_stage?1u:0u);
}
// The moved row's install (generated table).
inline bool install(const char *name) {
    if(const San14CoreModuleV1 *e=find(name))return e->install(&runtime);
    missing(name);
    return true;
}
}
