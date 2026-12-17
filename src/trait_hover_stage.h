#pragma once
// The mouse-over tooltips (trait_hover, native_trait_hover.inl) run in SAN14F_tactics.dll (refactor s62c, 2026-12-16; docs/PACKAGE_RULES.md
// 1.12 and 1.16). SAN14_Convenience.dll side, included by native_split_install.inl. The hub keeps the peer decision, the start check's
// place and the feature_off id; the hooks go in with the "trait_hover" row of the module table (core.module). core.stage "trait_hover" has
// one prepare bit, the start check.
// No package (its DLL missing or 0 in load_list.ini, or built for another ModFeatures): only the tooltips and the collab unlock sweep
// their first tick runs are gone; tooltip_collab stays on for the collab record slots (SAN14F_modpack.dll).
// Internal flags (no settings, no ini keys). trait_hover_off: a guard/prepare/install failure switches only this feature off.
// trait_hover_yield: a same-function peer (R1 ModPack TraitHover) owns the tooltips (native_split_install.inl split_layout_yield).
static bool trait_hover_off,trait_hover_yield;
// The same decision for the collab record slots (stage modpack, SAN14F_modpack.dll): set = a peer owns them, no unlock sweep here either.
static bool modpack_yield_collab;
static bool trait_hover_wanted() {return mod_features.tooltip_collab && !trait_hover_off && !trait_hover_yield;}
#ifdef SPLIT_FIXTURE_MODPACK
#include "native_trait_hover.inl"   // the fixtures compile the moved text in their own unit
static void trait_hover_switch_off_missing() {}
#else
#include "package_rows.h"
static void trait_hover_missing() {trait_hover_off=true;package_rows::missing("trait_hover",true);}
// Once at prepare, after the packages' entries were taken and before the guards.
static void trait_hover_switch_off_missing() {
    if(mod_features.tooltip_collab && !trait_hover_off && !package_rows::stage("trait_hover"))trait_hover_missing();
}
static bool trait_hover_guards_ok() {
    const San14CoreStageV1 *s=package_rows::stage("trait_hover");
    const unsigned failed=s?s->prepare(&package_rows::runtime,1):san14_core_stage_refused;
    if(failed==san14_core_stage_refused)trait_hover_missing();
    return failed==0;
}
#endif
