#pragma once
// Feature package DLL ABI, version 1 (refactor stage 2, 2026-12-14; docs/PACKAGE_RULES.md). A package is SAN14F_<id>.dll beside the loader,
// named in AI_TacticsMod\load_list.ini (installer-generated, src/load_list.h). It exports exactly one function, SAN14FeatureDescribe,
// and meets the other DLLs only through SAN14_Host.dll contracts (src/service_contracts.h) and Layout registration.
// Load order (src/module_loader.cpp): Layout -> Host -> editor -> CombatAI/Convenience loaded -> packages in list order -> Convenience
// start -> Layout publish. So a package's start runs before Convenience prepares: core.* entries it adds to Host are taken into the
// shared lists (src/core_ext.h), and its Layout registrations are published in the same batch as everyone else's.
// AI-CONTRACT [ABI]: called across DLLs built with their own static CRT. Append fields only (size-gated), never reorder, retype or
// remove one; a broken change is a new abi number. Strings are the package's static data.
#include <stdint.h>
struct San14HostApiV1;
static const uint32_t san14_package_abi=1;
struct San14FeatureDescV1 {
    uint32_t size;          // sizeof(San14FeatureDescV1) the package was built with (the loader needs at least through start)
    uint32_t abi;           // san14_package_abi
    const char *id;         // module id (development/modules/<id>), 1..31 printable ASCII; also the package's Host owner name
    // Called once on the loader thread, before Convenience starts. host = Host's API or nullptr (Host missing or failed): a package
    // that needs Host returns false. Returns false = nothing registered (the package stays loaded but idle; the loader logs it).
    bool (__cdecl *start)(const San14HostApiV1 *host);
};
typedef const San14FeatureDescV1 *(__cdecl *DescribeFeature)(uint32_t abi);   // export name: SAN14FeatureDescribe
