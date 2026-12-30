#pragma once
// core.save_plugin (refactor stage 4 frame, s56c, 2026-12-15; contract in service_contracts.h): at prepare the convenience module takes
// every save plugin a feature package registered on SAN14_Host.dll into its one sidecar list (save_host.h Plugins, native_save_host.inl),
// at the position the entry names. The list, the atomic writer's rules, the manifest, the log lines (index = place in the list) and the
// svc_install 5 hash are the ones of a built-in row with the same name and position. Nothing registered = the list as it was.
// A list row has no context argument, so each taken entry gets one of kSlots fixed thunks (as core_ext.h does for overlay rows). An entry
// reports a failed snapshot by its return value; the thunk turns it into the exception that snapshot_all already isolates (manifest state
// FAILED), so no exception crosses the DLL border.
// A package that is not there has no row: its manifest entry is missing (not OFF), its files on disk stay as they are, and a later load
// with the package says "absent, new" for saves written meanwhile.
#include "save_host.h"
#include "host_services.h"
#include "service_contracts.h"
namespace core_ext_save {
constexpr unsigned kSlots=8;
inline const San14CoreSavePluginV1 *slot[kSlots];
inline save_host::SidecarPlugin row[kSlots];
struct Taken {unsigned taken,refused;};
inline bool entry_ok(const San14CoreSavePluginV1 &e) {
    if(!e.owner || !e.ext || !e.write || !e.restore)return false;
    unsigned n=0;
    for(;e.owner[n];++n)if(n>=31 || static_cast<unsigned char>(e.owner[n])<0x20 || static_cast<unsigned char>(e.owner[n])>0x7E)return false;
    unsigned x=0;
    for(;e.ext[x];++x)if(x>=11 || !((e.ext[x]>=L'a' && e.ext[x]<=L'z') || (e.ext[x]>=L'0' && e.ext[x]<=L'9') || e.ext[x]==L'_'))return false;
    return n>0 && x>0;
}
inline San14SaveJobV1 job_of(const save_host::Job &job) {
    return {sizeof(San14SaveJobV1),job.name.c_str(),static_cast<uint32_t>(job.name.size()),job.binding.data()};
}
template<unsigned I> bool active() {return slot[I]->active();}
template<unsigned I> void snapshot() {if(!slot[I]->snapshot())throw 1;}
template<unsigned I> bool write(const save_host::Job &job,save_host::Written &out) {
    const San14SaveJobV1 j=job_of(job);
    San14SaveWrittenV1 w={sizeof(San14SaveWrittenV1),out.state,out.len,{}};
    const bool ok=slot[I]->write(&j,&w);
    out.state=static_cast<uint8_t>(w.state);out.len=w.length;memcpy(out.hash.data(),w.hash,out.hash.size());
    return ok;
}
template<unsigned I> void begin_load() {slot[I]->begin_load();}
template<unsigned I> bool restore(const save_host::Job *job) {
    if(!job)return slot[I]->restore(nullptr);
    const San14SaveJobV1 j=job_of(*job);
    return slot[I]->restore(&j);
}
struct Thunks {bool (*active)();void (*snapshot)();bool (*write)(const save_host::Job &,save_host::Written &);void (*begin_load)();bool (*restore)(const save_host::Job *);};
template<unsigned I> constexpr Thunks thunks() {return {&active<I>,&snapshot<I>,&write<I>,&begin_load<I>,&restore<I>};}
inline constexpr Thunks kThunks[kSlots]={thunks<0>(),thunks<1>(),thunks<2>(),thunks<3>(),thunks<4>(),thunks<5>(),thunks<6>(),thunks<7>()};
// Called once per prepare, after the built-in rows joined the list (the list was cleared by split_services_reset before that).
template<unsigned N> inline Taken take(const San14HostApiV1 *a,save_host::Plugins<N> &plugins) {
    Taken t={};
    const San14CoreSavePluginV1 *entries[16];
    unsigned used=0;
    unsigned over=0;
    const int n=host_services::list<San14CoreSavePluginV1>(a,SAN14_EXT_CORE_SAVE_PLUGIN,san14_core_ext_version,entries,16,&over);
    t.refused+=over;
    for(int i=0;i<n;++i) {
        const San14CoreSavePluginV1 &e=*entries[i];
        if(used>=kSlots || !entry_ok(e)) {++t.refused;continue;}
        const Thunks &k=kThunks[used];
        slot[used]=&e;
        row[used]={e.owner,e.ext,e.version,e.log_ok,e.log_fail,e.active?k.active:nullptr,e.snapshot?k.snapshot:nullptr,k.write,
                   e.begin_load?k.begin_load:nullptr,k.restore,e.keep!=0};
        if(plugins.add(&row[used],e.order)) {++used;++t.taken;} else ++t.refused;
    }
    return t;
}
}
