#pragma once
// 인사·내정·포상 (stage "personnel") runs in SAN14F_personnel.dll (refactor s62, 2026-12-16; docs/PACKAGE_RULES.md 1.12 and 1.15, contract
// core.stage in service_contracts.h). SAN14_Convenience.dll side, included by native_split_install.inl. The hub keeps the switches, the
// places of the steps, their journal rows, feature_off ids and step numbers, and the city tick hook itself (native_domestic_tick.inl); the
// package joins that tick, the map tick and the save list through Host.
// No package (its DLL missing or 0 in load_list.ini, or built for another ModFeatures): every switch of the bundle goes off before the
// guards run and the game's own code stays. New saves then get no .warehouse file.
// The split fixtures compile the moved text in their own unit and call it directly.
#include "personnel_parts.h"
#ifndef SPLIT_MODULE_FIXTURE
#include "package_rows.h"
#endif
namespace personnel_stage {
#ifdef SPLIT_MODULE_FIXTURE
static unsigned run(bool publish,unsigned parts) {return publish?personnel_stage_publish(parts):personnel_stage_prepare(parts);}
static bool there() {return true;}
static void switch_off_missing() {}
#else
static constexpr const char *kName="personnel";
static bool there() {return package_rows::stage(kName)!=nullptr;}
static bool off(ModFeatures &f) {
    bool ModFeatures::*const switches[]={&ModFeatures::recruit,&ModFeatures::recruit_ai,&ModFeatures::injury,&ModFeatures::injury_herbal,
        &ModFeatures::ai_policy_cap,&ModFeatures::awards,&ModFeatures::awards_ai,&ModFeatures::domestic,&ModFeatures::domestic_free,
        &ModFeatures::population,&ModFeatures::ai_search2,&ModFeatures::officer_first,&ModFeatures::ai_learn,&ModFeatures::governor_lead};
    bool any=false;
    for(bool ModFeatures::*const s:switches) {any=any || f.*s;f.*s=false;}
    return any;
}
// The failed steps. No stage, or one that refuses core.runtime (counts as missing): every asked step.
static unsigned run(bool publish,unsigned parts) {
    const unsigned steps=parts&personnel_parts::kAll;
    const San14CoreStageV1 *s=package_rows::stage(kName);
    if(!s)return steps;
    const unsigned failed=(publish?s->publish:s->prepare)(&package_rows::runtime,parts);
    if(failed!=san14_core_stage_refused)return failed;
    off(mod_features);package_rows::missing(kName,true);return steps;
}
// Once at prepare, after the packages' entries were taken and before the guards. The empty check finds a package that cannot run here (built
// for another ModFeatures): its core links must not be asked later, their failure would stop the whole module.
static void switch_off_missing() {
    if(there())run(false,personnel_parts::kGuard);
    else if(off(mod_features))package_rows::missing(kName,true);
}
#endif
static bool guards(unsigned parts) {return run(false,parts|personnel_parts::kGuard)==0;}
static bool prepare(unsigned parts) {return run(false,parts)==0;}
static bool publish(unsigned parts) {return run(true,parts)==0;}
static void restore(unsigned parts=personnel_parts::kAll) {if(there())run(true,parts|personnel_parts::kRestore);}
}
