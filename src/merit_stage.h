#pragma once
// 논공 확장 (stage "merit") runs in SAN14F_merit.dll (refactor s61b, 2026-12-16; docs/PACKAGE_RULES.md 1.12 and 1.14, contract core.stage in
// service_contracts.h). SAN14_Convenience.dll side, included by native_split_install.inl. The hub keeps the switch, the 통합패치 choice, the
// place of the steps in split_prepare and split_publish, the journal row and the feature_off ids; the save host is its own module.
// No package (its DLL missing or 0 in load_list.ini, or built for another ModFeatures): the switch goes off before the guards run and the
// game's own merit stays. New saves then get no .meritbond file; the friend slots the game itself saves stay.
// The split fixtures compile merit's text in their own unit and call it directly.
#include "merit_parts.h"
#ifndef SPLIT_MODULE_FIXTURE
#include "package_rows.h"
#endif
namespace merit_stage {
#ifdef SPLIT_MODULE_FIXTURE
static bool there() {return true;}
static unsigned run(bool publish,unsigned parts) {return publish?merit_stage_publish(parts):merit_stage_prepare(parts);}
static void switch_off_missing() {}
#else
static constexpr const char *kName="merit";
static bool there() {return package_rows::stage(kName)!=nullptr;}
static void off() {package_rows::missing(kName,true);mod_features.merit=false;}
// Once at prepare, after the packages' entries were taken and before the guards.
static void switch_off_missing() {if(mod_features.merit && !there())off();}
// The failed parts. No stage, or one that refuses core.runtime (counts as missing): every asked part.
static unsigned run(bool publish,unsigned parts) {
    const San14CoreStageV1 *s=package_rows::stage(kName);
    if(!s)return parts;
    const unsigned failed=(publish?s->publish:s->prepare)(&package_rows::runtime,parts);
    if(failed!=san14_core_stage_refused)return failed;
    off();return parts;
}
#endif
static bool guards() {return run(false,merit_parts::kGuards)==0;}
static bool prepare() {return run(false,merit_parts::kLinks)==0;}
static bool publish(bool ic_pending) {return run(true,merit_parts::kLinks|(ic_pending?merit_parts::kIcPending:0u))==0;}
static void publish_late() {if(there())run(true,merit_parts::kLate);}
static void restore() {if(there())run(true,merit_parts::kRestore);}
static void scroll_stop() {if(there())run(true,merit_parts::kScrollStop);}
}
