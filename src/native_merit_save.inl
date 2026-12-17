#include "game_addresses.h"
/* The merit bonds' own save file (<name>.<sha256>.meritbond) as one sidecar plugin of the save host (native_save_host.inl). Snapshot and
 * restore run on the game thread; refactor s61a (2026-12-16): both were written into the host before and are this plugin's now, with the
 * same file bytes, the same rules and the same log lines. */
#include "merit_bond.h"
#include "save_host.h"   // sidecar writer, paths and the plugin type
#include "sidecar_cache.h"
static SidecarCache merit_sidecar_cache;
// <name>.<sha256>.meritbond next to the other sidecars (save_host::path); merit's own file only.
static bool merit_sidecar_path(const merit::SaveCoordinator::Completed &job,
                                    wchar_t *out,size_t capacity,bool make_directory) {
    return save_host::path(self_module,save_host::Job{job.name,job.binding},L"meritbond",out,capacity,make_directory);
}
static bool merit_write_sidecar(const merit::SaveCoordinator::Completed &job,save_host::Written *report=nullptr) {
    COST_SCOPE("merit_write_sidecar");
    save_host::Written local;
    return save_host::store(self_module,save_host::Job{job.name,job.binding},L"meritbond",job.store.encode(job.binding),
        merit_sidecar_cache,report?*report:local);
}
static bool merit_read_sidecar(const merit::SaveCoordinator::Completed &job,
                                   merit::Store &out) {
    COST_SCOPE("merit_read_sidecar");
    wchar_t path[MAX_PATH];if(!merit_sidecar_path(job,path,MAX_PATH,false))return false;
    std::vector<uint8_t> cached;
    if(merit_sidecar_cache.get(path,cached))return out.decode(cached.data(),cached.size(),job.binding);
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER length={};DWORD read=0;bool result=false;
    try {
        if(GetFileSizeEx(file,&length) && length.QuadPart>=52 && length.QuadPart<=static_cast<LONGLONG>(merit::Store::MaxEncodedSize)) {
            std::vector<uint8_t> bytes(static_cast<size_t>(length.QuadPart));
            if(ReadFile(file,bytes.data(),static_cast<DWORD>(bytes.size()),&read,nullptr) && read==bytes.size())
                result=out.decode(bytes.data(),bytes.size(),job.binding);
            if(result)merit_sidecar_cache.remember(path,bytes);
        }
    } catch(...) {CloseHandle(file);throw;}
    CloseHandle(file);return result;
}
static merit::Store merit_save_snapshot;   // the bonds at save phase 1; written at phase 3
static void merit_bonds_snapshot() {
    AcquireSRWLockExclusive(&merit_lock);
    try {merit_check_world();merit_bonds.prune(merit_context,nullptr,merit_remove_native_slot);merit_save_snapshot=merit_bonds;}
    catch(...) {ReleaseSRWLockExclusive(&merit_lock);throw;}
    ReleaseSRWLockExclusive(&merit_lock);
}
static const merit::SaveCoordinator::Completed &merit_completed(const save_host::Job &job) {return *static_cast<const merit::SaveCoordinator::Completed *>(job.source);}
static bool merit_bonds_write(const save_host::Job &job,save_host::Written &out) {
    merit::SaveCoordinator::Completed completed={job.name,job.binding,merit_save_snapshot};
    return merit_write_sidecar(completed,&out);
}
// A successful native load always replaces the bonds (nullptr = no usable sidecar job), even if the file is absent or corrupt or the world
// uses the same address. Returns whether the file was accepted.
static bool merit_bonds_restore(const save_host::Job *job) {
    merit::Store replacement;bool restored=false;
    try {if(job)restored=merit_read_sidecar(merit_completed(*job),replacement);} catch(...) {replacement.clear();restored=false;}
    AcquireSRWLockExclusive(&merit_lock);
    try {
        replacement.prune(merit_context,nullptr,merit_remove_native_slot);merit_bonds=std::move(replacement);merit_world=world();
        // Off: keep saved records unchanged for a later re-enable, add no friends.
        if(mod_features.merit)merit_bonds.each([](const merit::Bond &bond){merit_use_native_slot(bond.officer,bond.ruler);});
    } catch(...) {ReleaseSRWLockExclusive(&merit_lock);throw;}
    ReleaseSRWLockExclusive(&merit_lock);
    log_event(restored?"merit_load_restored":"merit_load_no_matching_sidecar");
    return restored;
}
static const save_host::SidecarPlugin merit_sidecar_plugin={"merit",L"meritbond",1,"merit_save_written","merit_save_write_failed",nullptr,
    &merit_bonds_snapshot,&merit_bonds_write,[]() {merit_sidecar_cache.clear();},&merit_bonds_restore};
