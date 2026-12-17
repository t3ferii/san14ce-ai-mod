#pragma once
// 부동산 개발 editing screen (stage "terrain_edit") runs in SAN14F_advisor.dll (refactor s63b, 2026-12-16; docs/PACKAGE_RULES.md 1.12 and
// 1.17, contract core.stage in service_contracts.h). SAN14_Convenience.dll side, included by native_split_install.inl. The hub keeps the
// switch, the places of the steps, the feature_off ids (27, and 102 for the 내정 단축 rows on the shared menu slot) and the step log; the
// terrain engine and the .terrain side file stay in this module (terrain-edit).
// No package (its DLL missing or 0 in load_list.ini, or built for another ModFeatures): terrain_edit goes off before the guards run and none
// of the six slots is wanted, the tree menu slot of officer_quick included (its rows live in the same DLL). Nothing is published, so nothing
// can fail and take the module down.
// The split fixtures compile the moved text in their own unit and call it directly.
#include "service_contracts.h"
#include "terrain_edit_bridge.h"
#ifndef SPLIT_MODULE_FIXTURE
#include "package_rows.h"
#endif
namespace terrain_edit_stage {
static bool refused;   // the package is there but cannot run here
#ifdef SPLIT_MODULE_FIXTURE
static bool fixture_missing;   // no SAN14F_advisor.dll
static bool there() {return !refused && !fixture_missing;}
static void missing() {}
static uint32_t call(bool publish,uint32_t parts) {return publish?terrain_screen_publish(parts):terrain_screen_prepare(parts);}
#else
static constexpr const char *kName="terrain_edit";
static bool there() {return !refused && package_rows::stage(kName)!=nullptr;}
static void missing() {package_rows::missing(kName,true);}
static uint32_t call(bool publish,uint32_t parts) {
    const San14CoreStageV1 *s=package_rows::stage(kName);
    return s?(publish?s->publish:s->prepare)(&package_rows::runtime,parts):san14_core_stage_refused;
}
#endif
// The failed parts. No stage, or one that refuses core.runtime (counts as missing from then on): every asked part.
static uint32_t run(bool publish,uint32_t parts) {
    const uint32_t asked=parts&terrain_edit_parts::kAll;
    if(!there())return asked;
    const uint32_t failed=call(publish,parts);
    if(failed!=san14_core_stage_refused)return failed;
    refused=true;mod_features.terrain_edit=false;missing();return asked;
}
// Once at prepare, after the packages' entries were taken and before the guards. The empty check finds a package that cannot run here.
static void switch_off_missing() {
    if(there())run(false,terrain_edit_parts::kGuard);
    if(there())return;
    if(mod_features.terrain_edit || mod_features.officer_quick)missing();
    mod_features.terrain_edit=false;
}
// The slots the switches want, as their split_pointers rows were judged (owner gates kPointerTerrain and kPointerMenuBuild).
static uint32_t wanted() {
    const auto &f=mod_features;
    if(f.trace_original || !f.convenience || !there())return 0;
    return (f.terrain_edit?terrain_edit_parts::kTerrainSlots:0u)|(f.terrain_edit || f.officer_quick?terrain_edit_parts::kMenuBuild:0u);
}
static uint32_t guards(uint32_t parts) {return parts?run(false,parts|terrain_edit_parts::kGuard):0u;}
static bool publish(uint32_t part) {return run(true,part)==0;}
static void restore() {if(there())run(true,terrain_edit_parts::kSlots|terrain_edit_parts::kRestore);}
}
