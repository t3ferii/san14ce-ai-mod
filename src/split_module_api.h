#pragma once
// One coordinator validates the original image before either module publishes.
// These calls manage hooks only; no worker calls a game function.
static const unsigned split_module_abi=1;
// AI-CONTRACT [ABI]: Field order, calling convention, sizeof checks and split_module_abi are a cross-DLL contract. Change both producer and consumer together; test bad-ABI and partial-publication rollback cases.
struct SplitCombatApi {
    unsigned size,abi;
    bool (__cdecl *prepare)(unsigned char *);
    bool (__cdecl *publish)();
    void (__cdecl *rollback)();
    void (__cdecl *activate)();
    void (__cdecl *departure_scope)(int);
};
using GetSplitCombatApi=const SplitCombatApi *(__cdecl *)(unsigned);
// compat1211-25 (user 2026-12-11, remaining bundles): combat.links live(), beside SplitCombatApi (its ABI unchanged).
// The title-screen mod window (convenience) applies a saved settings generation in the combat module at once, asks which live keys the
// combat module can switch, and reads back its switches and its hook check. features = the combat module's ModFeatures (features_size
// must match the caller's sizeof(ModFeatures)).
struct SplitCombatLive {
    unsigned size,features_size;
    unsigned (__cdecl *apply)(long generation);
    const void *(__cdecl *features)();
    bool (__cdecl *ready)(unsigned live_key);
    unsigned (__cdecl *verify)(unsigned *places);
    // compat1211-27: the convenience module hands over its trace's pointer cell (patch_journal::pointer_cell): a node slot the
    // diagnostic cost profile wrapped is read and written through the cell the wrapper calls next.
    void (__cdecl *set_cell)(unsigned char *(__cdecl *cell)(unsigned char *slot));
};
using GetSplitCombatLive=const SplitCombatLive *(__cdecl *)();
using InitializeSplitConvenience=bool (__cdecl *)(unsigned,const SplitCombatApi *);
#ifdef SPLIT_MODULE_FIXTURE
struct SplitFixtureApi {
    bool (__cdecl *prepare)(unsigned char *,const SplitCombatApi *);
    bool (__cdecl *publish)();void (__cdecl *rollback)();
    void (__cdecl *activate)();
    unsigned (__cdecl *scope)();
    unsigned long long (__cdecl *departure)();
    void (__cdecl *fail_after)(unsigned);
};
#endif
