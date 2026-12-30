#pragma once
// 능력치 상한 200 · 성장 (stage "stats200"), 콜라보 기록 칸 · 명승 연출 넘김 (stage "modpack") and 개성 9칸 (stage "traits9") run in SAN14F_modpack.dll ("modpack") and SAN14_ScenarioEditor.dll (the other two, since edui1228-16) (refactor
// s57, 2026-12-15; docs/PACKAGE_RULES.md 1.12, contract core.stage in service_contracts.h). SAN14_Convenience.dll side, included by
// native_split_install.inl after the guard parts of native_stats200.inl, native_modpack.inl and native_traits9.inl. The hub keeps the switches, the peer
// decisions, the guards and the feature_off ids; the four functions below have the names and results of the ones that moved.
// edui1228-16 (2026-12-28): 능력치 200 has a stage of its own, so that it can live in another DLL than the other two. Both are asked in the old order.
// No package (its DLL missing or 0 in load_list.ini, or built for another ModFeatures): the switches go off before the guards run, so every
// later step, the traits9_screens row included, sees them off and the game's own code stays. tooltip_collab stays on: the trait hover is
// the convenience module's, only the collab record slots and their unlock sweep are gone. The trait slots past the fifth and abilities
// above 100 then read as the game reads them.
#include "package_rows.h"
#include "modpack_parts.h"
namespace modpack_stage {
static constexpr const char *kStats200="stats200",*kModpack="modpack",*kTraits9="traits9";
static void off(const char *name) {
    auto &f=mod_features;
    package_rows::missing(name,true);
    if(name==kStats200)f.stats200=f.stats200_growth=false;else if(name==kModpack)f.scenery_skip=false;else f.traits9=false;
}
// Once at prepare, after the packages' entries were taken and before the guards.
static void switch_off_missing() {
    const auto &f=mod_features;
    if((f.stats200 || f.stats200_growth) && !package_rows::stage(kStats200))off(kStats200);
    if((f.tooltip_collab || f.scenery_skip) && !package_rows::stage(kModpack))off(kModpack);
    if(f.traits9 && !package_rows::stage(kTraits9))off(kTraits9);
}
// The failed parts; nothing failed when there is no stage (its switches are off). A stage that refuses core.runtime counts as missing.
static unsigned run(const char *name,bool publish,unsigned parts) {
    const San14CoreStageV1 *s=package_rows::stage(name);
    if(!s)return 0;
    const unsigned failed=(publish?s->publish:s->prepare)(&package_rows::runtime,parts);
    if(failed!=san14_core_stage_refused)return failed;
    off(name);return 0;
}
}
static unsigned prepare_modpack(bool stats,bool growth,bool collab,bool scenery) {
    const unsigned parts=modpack_parts::pack(stats,growth,collab,scenery);   // 3 = the guards of one of them no longer match (the caller asks them again)
    const unsigned a=modpack_stage::run(modpack_stage::kStats200,false,parts&modpack_parts::kStatsStage);
    return a|modpack_stage::run(modpack_stage::kModpack,false,parts&modpack_parts::kModpackStage);
}
static unsigned publish_modpack(bool stats,bool growth,bool collab,bool scenery) {
    const unsigned parts=modpack_parts::pack(stats,growth,collab,scenery);
    const unsigned a=modpack_stage::run(modpack_stage::kStats200,true,parts&modpack_parts::kStatsStage);
    return a|modpack_stage::run(modpack_stage::kModpack,true,parts&modpack_parts::kModpackStage);
}
static bool prepare_traits9() {return modpack_stage::run(modpack_stage::kTraits9,false,1)==0;}
static unsigned publish_traits9(bool slots) {return modpack_stage::run(modpack_stage::kTraits9,true,slots?1u:0u);}
