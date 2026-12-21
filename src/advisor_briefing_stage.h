#pragma once
// 군사의 열흘 보고 (native_advisor_briefing.inl) runs in SAN14F_advisor.dll (refactor s63c, 2026-12-16; docs/PACKAGE_RULES.md 1.12 and 1.17).
// SAN14_Convenience.dll side, included by native_split_install.inl. The hub keeps the switch, the place of the start check, the feature_off id
// (26), the two HUD slots (advisor_hud) and the overlay; the hooks go in with the "advisor_briefing" row of the module table (core.module).
// core.stage "advisor_briefing" has one prepare bit, the start check; its prepare also hands over the table of advisor_report_bridge.h.
// No package (its DLL missing or 0 in load_list.ini, or built for another ModFeatures): as with the switch off, which takes the switches that
// hang on it along (native_core.inl load_mod_features: scenery_skip, terrain_edit, briefing16, ambush and its destruction_ticket). No HUD
// slot goes in.
#include "advisor_report_bridge.h"
#ifndef SPLIT_MODULE_FIXTURE
#include "package_rows.h"
#endif
namespace advisor_briefing_stage {
#ifdef SPLIT_MODULE_FIXTURE
static void switch_off_missing() {}
static bool guards_match() {return advisor_briefing_guards_match();}   // the fixtures compile the moved text in their own unit
#else
static constexpr const char *kName="advisor_briefing";
static bool refused;   // the package is there but cannot run here
static bool there() {return !refused && package_rows::stage(kName)!=nullptr;}
static void switch_off() {
    auto &f=mod_features;
    if(f.advisor_briefing)package_rows::missing(kName,true);
    f.advisor_briefing=f.briefing16=f.scenery_skip=f.terrain_edit=f.ambush=f.destruction_ticket=f.recruit=false;   // recruit: 등용 조언 (hireadv1218)
}
static uint32_t ask(uint32_t parts) {
    const San14CoreStageV1 *s=there()?package_rows::stage(kName):nullptr;
    const uint32_t failed=s?s->prepare(&package_rows::runtime,parts):san14_core_stage_refused;
    if(failed==san14_core_stage_refused) {refused=true;switch_off();}
    return failed;
}
// Once at prepare, after the packages' entries were taken and before the guards. The empty check finds a package that cannot run here.
static void switch_off_missing() {
    if(there())ask(0);
    else switch_off();
}
static bool guards_match() {return ask(1)==0;}
static const advisor_report_bridge::Report *report() {
    const advisor_report_bridge::Report *r=advisor_report_bridge::report;
    return r && r->size==sizeof(*r)?r:nullptr;
}
static void hud(unsigned char *layout,bool eligible,bool modal) {if(const auto *r=report())r->hud(layout,eligible,modal);}
static bool add_item(const wchar_t *text) {const auto *r=report();return r && r->add_item(text);}
static void publish_late() {if(const auto *r=report())r->publish_late();}
static bool settled() {const auto *r=report();return !r || r->settled();}
#endif
}
