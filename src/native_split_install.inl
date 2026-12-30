// Split owners stay independent; legacy integrated fixtures/builds remain unchanged.
// owner: 0 shared, 1 CCZ dialog, 2 auto domestic, 3 advisor HUD, 4 terrain.
#include "host_links.h"   // combat.links (refactor stage 4.7)
#include "game_addresses.h"
#include "compat_report.h"   // user 2026-11-09: switched-off features also go to ai행동교정모드호환성.log
#include "compat_gallery.h"   // compat1210: gallery mod detection (files only)
#include "ic_gate.h"   // 2026-11-18: owners inside the integrated patch IC's check ranges publish after its check
#if defined(SPLIT_BASE) && !defined(SPLIT_COMBAT)
#include "native_layout_residue.inl"   // compat1211-13: screen records of features that did not install go back (memory only)
#endif
#include "host_services.h"   // 2026-12-12: SAN14_Host.dll service broker (terrain.marks v2 in split_publish)
#include "service_contracts.h"   // 리팩토링 1.5단계: core.* extension points and features.state v1
// Imported-code units (modpack, traits9). Production convenience builds carry them; the split fixtures do not (no imported COFF,
// no generated payload headers) except the address guard fixture, which defines SPLIT_FIXTURE_MODPACK to run their real guards
// against the unpacked EXE of each build (2026-11-05 local3, docs/HISTORY.md section 12).
#if defined(SPLIT_BASE) && (!defined(SPLIT_MODULE_FIXTURE) || defined(SPLIT_FIXTURE_MODPACK))
#define SPLIT_MODPACK 1
#endif
// SplitPointer owner enum, struct, table and owner gates are generated (development/module_registry.json "pointers" -> src/module_pointers.inl).
#include "module_pointers.inl"
#if !defined(SPLIT_COMBAT)
// Runtime COM slot, not an EXE RVA. Sole owner: SAN14_Convenience.
// Its original D3D11 implementation/bytes are validated when a device arrives.
static const struct SplitDeviceSlot {
    unsigned slot;
    bool (*guards)();
    void (*restore)();
} split_terrain_render_slot={terrain_render::CreateTexture2DSlot,&terrain_render_guards_match,&terrain_render::restore};
#include "advisor_briefing_stage.h"   // s63c: 군사의 열흘 보고 (SAN14F_advisor.dll)
namespace advisor_hud {
static void *next_frame,*next_leave;   // Layout manager chain (null: original)
static void __fastcall frame(Obj layout) {
    next_or<void(__fastcall *)(Obj)>(next_frame,GA(GA_896710))(layout);
#ifndef SPLIT_MODULE_FIXTURE
    if(!enabled || !mod_features.advisor_briefing) {unified_overlay::show(false);return;}
    Obj manager=fn<Obj(__fastcall *)()>(GA(GA_11040))();
    Obj modal=manager?fn<Obj(__fastcall *)(Obj)>(GA(GA_572480))(manager):nullptr;
    bool active=unified_overlay::eligible(world()!=nullptr,player_force()!=0,fn<unsigned(__fastcall *)(Obj)>(GA(GA_871600))(layout)!=0,modal!=nullptr);
    advisor_briefing_stage::hud(layout,active,modal!=nullptr);
    unified_overlay::show(false);
#endif
}
static void __fastcall leave(Obj layout,Obj context) {
#ifndef SPLIT_MODULE_FIXTURE
    briefing_overlay::publish_hidden();unified_overlay::show(false);unified_overlay::take_click();
#endif
    next_or<void(__fastcall *)(Obj,Obj)>(next_leave,GA(GA_87A690))(layout,context);
}
}
static_assert(terrain_render::CreateTexture2DSlot==5,"ID3D11Device::CreateTexture2D ABI");
#endif
#ifdef SPLIT_MODPACK
// Imported-code features, one unit each; this hub joins them (native_modpack.inl names none of the others).
#include "native_stats200.inl"
#include "native_modpack.inl"
#include "native_battle_deaths.inl"
#include "trait_hover_stage.h"   // s62c: the mouse-over tooltips run in SAN14F_tactics.dll
#include "native_traits9.inl"
#ifdef SPLIT_FIXTURE_MODPACK
#include "native_traits9_screens.inl"   // local236 개성 9칸 범위 B (owner traits9_screens, trait_hover 다음 활성화)
// The names the hub calls (src/modpack_stage.h has them for the module), over the two units compiled here.
static unsigned prepare_modpack(bool stats,bool growth,bool collab,bool scenery) {
    const unsigned a=prepare_stats200(stats,growth);
    return a|prepare_modpack(collab,scenery);
}
static unsigned publish_modpack(bool stats,bool growth,bool collab,bool scenery) {
    const unsigned a=publish_stats200(stats,growth);
    return a|publish_modpack(collab,scenery);
}
#else
// s57: the bodies of native_modpack.inl, native_traits9.inl and native_traits9_screens.inl run in SAN14F_modpack.dll and (edui1228-16) SAN14_ScenarioEditor.dll; only their guards are
// compiled above. prepare_modpack, publish_modpack, prepare_traits9 and publish_traits9 below call the package (core.stage).
#include "modpack_stage.h"
#endif
#endif
#ifndef SPLIT_COMBAT
#include "personnel_stage.h"   // s62b: 인사·내정·포상 (SAN14F_personnel.dll)
#include "merit_stage.h"   // s61b: 논공 확장 runs in SAN14F_merit.dll
#include "terrain_edit_stage.h"   // s63b: 부동산 개발 편집 화면 (SAN14F_advisor.dll)
#endif
#if !defined(SPLIT_COMBAT) && !defined(SPLIT_MODULE_FIXTURE)
// Terrain edit, user 2026-10-29: units sank into raised cells. BC2380 builds two CPU
// height collision objects with A07B70 at BC2467/BC247C and stores them in its owner
// (+B0/+B8; no static path). Redirect only those two CALLs to record the results.
namespace terrain_height_link {
static const unsigned kSites[2]={GA(GA_BC4BD7),GA(GA_BC4BEC)};
static constexpr unsigned char kCreateEntry[]={0x4C,0x8B,0xDC,0x56,0x41,0x56,0x41,0x57,0x48,0x81,0xEC,0x10,0x01,0x00,0x00};
static CallLink links[2];
static Obj relay;
using Create=Obj(__fastcall *)(Obj,Obj);
template<unsigned I> static Obj __fastcall create(Obj source,Obj allocator) { COST_SCOPE(I==0?"terrain_height_create_0":"terrain_height_create_1");
    Obj object=terrain_profile::invoke(terrain_profile::Id::HeightNative,fn<Create>(GA(GA_A0A350)),source,allocator);
    terrain_render::heightfield_created(I,object,image+GA(GA_14D5350));
    return object;
}
static bool guards() {
    if(ga::mcmp(image,GA_A0A350,0,kCreateEntry,sizeof(kCreateEntry)))return false;
    for(unsigned site:kSites)
        if(image[site]!=0xE8 || image+site+5+*reinterpret_cast<int *>(image+site+1)!=image+GA(GA_A0A350))return false;
    return true;
}
// split_activate, before any map load reaches BC2380.
static void install() {
    // B/C deliberately keep the edit UI and trees but do not capture collision-height objects.
    if(relay || !terrain_core_on() || (mod_features.terrain_diag_mode & 2u) || !guards())return;
    relay=allocate_near(image+kSites[0]);if(!relay)return;
    absolute_jump(relay,reinterpret_cast<void *>(&create<0>));absolute_jump(relay+32,reinterpret_cast<void *>(&create<1>));
    DWORD old=0;
    bool ok=VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) && FlushInstructionCache(GetCurrentProcess(),relay,4096) &&
        call_prepare(links[0],kSites[0],relay) && call_prepare(links[1],kSites[1],relay+32) &&
        call_publish(links[0]) && call_publish(links[1]);
    if(!ok){call_restore(links[1]);call_restore(links[0]);}
#ifndef NO_RUNTIME_LOG
    log_event("terrain_height_hook",ok?1:0,0,0);
#endif
}
static void restore() {call_restore(links[1]);call_restore(links[0]);}
}
#endif
// Owner record (user exception 2026-11-05): the shared Present hook (IDXGISwapChain vt[8], IDXGISwapChain1 vt[22])
// and the game-window subclass are owned by SAN14_Layout.dll, not by a split_pointers row or by this module.
// native_unified_overlay.inl only subscribes to them through the Layout API (LAYOUT_OWNS_PRESENT builds).
#include "game_addresses_gates.inl"
#define MODULE_POINTERS_ROWS   // the table (generated), after the namespaces its rows name
#include "module_pointers.inl"
#undef MODULE_POINTERS_ROWS
struct SplitInstallState {
    Obj relay;
    CodeLink core[6];unsigned count;
    bool prepared,published,attempted;
#ifdef SPLIT_COMBAT
    SortieCode sortie;
#else
    SaveHostCode save_host;   // s61a: every sidecar rides on it (the merit switch's own links are SAN14F_merit.dll's, merit_stage.h)
    CodeLink loyalty[2];
    ExpertCode expert;
    bool save_ready; // merit/warehouse sidecar has its own guard, independent of merit gameplay
    bool intercept_ready;
    CodeLink intercept; // 1EC890 entry -> district_intercept::dispatch (only without the combat module)
    bool safety_ready;
    CodeLink safety;    // C2F73 CALL AEE60 (condition 84) -> district_intercept::transport_safety
#endif
};
static SplitInstallState split_install;
#ifdef SPLIT_MODULE_FIXTURE
static unsigned split_fixture_fail_after;
static unsigned split_fixture_disabled;
#endif
static bool split_core_enabled(unsigned i);
#ifdef SPLIT_MODULE_FIXTURE
// Fixture only: fail_after(...) makes a publish step report failure after it really published. 2000+step = every place of that step,
// n = core link n-1, 0x40000000|slot = that pointer slot; 5000+n = the preparation of core link n.
static bool split_fixture_step_fails(unsigned step,unsigned detail) {
    const unsigned a=split_fixture_fail_after;
    return a==2000u+step || (step==1 && a==detail+1) || (step==2 && a==(0x40000000u|detail));
}
static bool split_fixture_prepare_fails(unsigned idx) {return split_fixture_fail_after==5000u+idx;}
#else
static bool split_fixture_step_fails(unsigned,unsigned) {return false;}
[[maybe_unused]] static bool split_fixture_prepare_fails(unsigned) {return false;}   // the combat module has no shared core links to prepare
#endif
// split_publish_step(step, ok, detail): 1 core link (detail = index), 2 pointer slot (detail = slot RVA), 3 merit, 4 recruit_ui,
// 5 recruit_alert, 6 recruit_ai, 7 injury, 8 awards, 9 loyalty, 10 expert, 11 modpack (detail = failed pieces), 12 traits9 (detail =
// failed parts), 13 unused (was modpack_activate), 14 district intercept entry, 15 district safety, 16 (see its call), 17 merit's own
// links (s53c: logged only when refused; the save host stays published). Step 3 is the save host since s61a.
static bool split_publish_step(unsigned step,bool ok,unsigned detail) {
    ok=ok && !split_fixture_step_fails(step,detail);
    log_event("split_publish_step",step,ok?1u:0u,detail);
    if(!ok)start_state::add("publish step=%u refused detail=%X",step,detail);   // indep1222-3: every step takes only its own switches out
    return ok;
}
// s53c (refactor1214-11): the merit switch's own links. A success writes no line (the step 3 line, the save host's since s61a, says it).
[[maybe_unused]] static bool split_merit_gameplay_step(bool ok) {
    if(ok && !split_fixture_step_fails(17,0))return true;
    return split_publish_step(17,false,0);
}
static bool split_pointer_enabled(const SplitPointer &p);
// 2026-11-05 local3 (user: a refused optional feature switches only itself off): feature_off(feature id, reason).
// Reasons: 1 imported code is fixed to the reference build, 2 prepare failed, 3 publish failed, 4 imported installer returned 0,
// 5 a module install returned false (module tables at start, 130-140 = hire, caravan_stay, stat_exp, dispatch_days, mediation_plus, drag_learn, encircle, damage_preview, route_display, auto_commands, building_destruction; compat1211-25: also a combat row the title-screen mod window could not
// install late, ids 120 eval node, 121 trade node).
// 40 siege_guard (combat module only, 2026-11-09): set from split_prepare/split_publish.
// 91 ambush (combat module only, 2026-11-11): condition-29 CALL C39F4, set from split_prepare/split_publish.
// (feature_guard_mismatch = original bytes/slots differ, feature gates = addr_unresolved.)
// The compat log is always on (release builds too); only an actual switch-off is recorded.
static void compat_feature_off(unsigned id,unsigned reason) {
    wchar_t what[32];
    if(swprintf_s(what,32,L"기능 %u",id)>=0)compat_report::add_off(what,reason);
    start_state::add("feature %u off why=%u",id,reason);
}
[[maybe_unused]] static void split_feature_off(bool &feature,unsigned id,unsigned reason) {
    if(feature) {feature=false;log_event("feature_off",id,reason);compat_feature_off(id,reason);}
}
#ifndef SPLIT_COMBAT
static void module_subscribe_all();   // generated (module_table_convenience.inl)
// Stable diagnostic feature IDs (no new settings): 1 battle_rules, 2 domestic,
// 3 domestic_free, 4 population, 5 reserved: unified removed (2026-11-03), 6 merit, 7 save sidecar, 8 recruit,
// 9 recruit_ai, 10 injury, 11 herbal, 12 awards, 13 loyalty, 14 stats200,
// 15 growth, 16 tooltip_collab, 17 scenery, 18 deaths, 19 traits9, 42 ai_search2, 43 officer_first (local56), 44 officer_rotation (local57), 20 (captive dialog, removed local10), 34 hover (internal flag of tooltip_collab;
// own source native_trait_hover.inl since 2026-11-06: reasons 1 guard, 5 install; owner "trait_hover" rows of the Layout registry).
static void split_disable(bool &feature,unsigned id) {
    if(feature) {feature=false;log_event("feature_guard_mismatch",id);compat_feature_off(id,6);}
}
#define MODULE_POINTERS_OWNERS   // owner gates of the SplitPointer rows (generated)
#include "module_pointers.inl"
#undef MODULE_POINTERS_OWNERS
#include "core_module.h"
#include "module_closure.inl"   // feature_off_closure: a child flag follows its parent (development/module_registry.json requires)
#if defined(SPLIT_BASE) && !defined(SPLIT_COMBAT) && !defined(SPLIT_MODULE_FIXTURE)
// features.state v1 (service_contracts.h, 리팩토링 1.5단계 2026-12-14): the live switches for feature packages, read from mod_features
// through the generated flag table (no copy, no lock: each switch is one bool written by Convenience's own decisions).
namespace features_state {
static int __cdecl state(const char *name) {
    if(!name)return -1;
    for(const auto &f:kFeatureFlags)if(!strcmp(f.name,name))return mod_features.*f.member?1:0;
    return -1;
}
static uint32_t __cdecl count() {return static_cast<uint32_t>(sizeof(kFeatureFlags)/sizeof(kFeatureFlags[0]));}
static const char *__cdecl name(uint32_t index) {return index<count()?kFeatureFlags[index].name:nullptr;}
static const San14FeaturesStateV1 table={sizeof(San14FeaturesStateV1),&state,&count,&name};
// split_publish; once per process (a refused provide is not retried: it means another provider already owns the name).
static void provide(const San14HostApiV1 *api) {
    static bool tried;
    if(tried || !host_services::available(api))return;
    tried=true;
    api->svc_provide("convenience",SAN14_SVC_FEATURES_STATE,san14_features_state_version,&table,sizeof(table));
}
}
#endif
static void split_terrain_render_guard() {
    if(terrain_core_on() && !split_terrain_render_slot.guards())split_disable(terrain_render::permitted,28);
#ifdef SAN14_WATER_DIAG_INCLUDED
    if(terrain_core_on() && water_diag::permitted && !water_diag_guards_match()) {
        split_disable(water_diag::permitted,30);water_diag::restore();
    }
#endif
}
#ifdef LAYOUT_ROUTED
// Same-function peers (design 8.2, user 2026-11-05 Layout compatibility design 8.7): decided here, before the original
// byte guards, so that a peer that already patched the same bytes shows up as "yielded" and not as a guard mismatch.
// Hooks that go through the manager carry the YIELD_IF_PEER flag themselves; this covers owners that apply their own
// patches (imported code, byte patches).
static void split_layout_yield() {
    static bool decided;   // guards run at prepare and again at publish: decide and log once
    if(decided)return;
    decided=true;
    auto &f=mod_features;
    if(f.stats200 && layout_client::yield_to_peer("stats200",modpack_bytes[0].rva)) {f.stats200=false;f.stats200_growth=false;}
    // refactor1214-61 (user 2026-12-17 「군사보고까지 해봐」): IP 4번 SceneSkip no longer switches 군사 보고 off (compat1212-24 did). Only its six
    // scene sites are shared; the briefing leaves them to it at start and goes on top of them later (scene_chain in its package).
    if(f.tooltip_collab) {
        trait_hover_yield=layout_client::yield_to_peer("trait_hover",GA(GA_809461));   // rva only labels the log line; a hover slot rva here would trip verify_modpack_static pointer-overlap scan
        modpack_yield_collab=layout_client::yield_to_peer("collab",GA(GA_13AA260));
        if(trait_hover_yield && modpack_yield_collab)f.tooltip_collab=false;
    }
    // compat1210g-13: scenery no longer yields to 4번 SettingsHelpScenic; Layout chains it after that module (chain rule scenery).
    if(f.battle_deaths && layout_client::yield_to_peer("battle_deaths",GA(GA_25B022)))f.battle_deaths=false;
    if(f.traits9 && layout_client::yield_to_peer("traits9",traits9_sites[T9_BASIC_INIT_TABLE].rva))f.traits9=false;
    // compat1210g-10/11/12 (user 2026-12-11 「선택」): same-feature rows whose [compat] key is 0 leave the feature to the gallery mod.
    if(f.battle_rules)range_rules::wedge_yield=layout_client::yield_to_peer("range_wedge",GA(GA_2C9080));
    if(f.population && layout_client::yield_to_peer("population",GA(GA_304D70)))f.population=false;
    if(f.auto_reward && layout_client::yield_to_peer("auto_reward",GA(GA_17B990)))f.auto_reward=false;
    if(f.auto_search && layout_client::yield_to_peer("auto_search",GA(GA_7161D0)))f.auto_search=false;
    // compat1212-16: [compat] merit_gacha 0 with 13번 MeritTraits on - our 논공 확장 leaves the shared merit entries to it.
    if(f.merit && layout_client::yield_to_peer("merit_gacha",GA(GA_2ABDE0)))split_feature_off(f.merit,6,9);
}
#endif
#if defined(SPLIT_BASE) && !defined(SPLIT_MODULE_FIXTURE) && !defined(SPLIT_COMBAT)
static void split_live_judge();   // compat1211-24: every live row's start guard, before the first publish (kSplitLiveRows below)
static void split_live_refuse(const char *name);   // indep1222-3: a shared slot the row needs was refused at start: no switching this run
#else
static void split_live_refuse(const char *) {}
#endif
// AI-CONTRACT [compatibility]: New hook sites need feature-specific original-byte guards and a unique split_disable diagnostic ID. A mismatch disables that feature; do not replace these checks with a whole-image CRC requirement.
static void split_feature_guards() {
    auto &f=mod_features;auto &s=split_install;
#if defined(SPLIT_BASE) && !defined(SPLIT_MODULE_FIXTURE) && !defined(SPLIT_COMBAT)
    split_live_judge();
#endif
    // 2026-12-04 standalone scenario editor: the terrain engine (address gates, trees/foam/render guards below) runs for the editor without
    // the convenience group; with the group off every other flag here is false, so its guards only switch things off.
    // audit1226-12: the same for the personnel part of 모드 전투 지휘 (ai_policy_cap = that group is on).
    if(!(f.convenience || f.scenario_editor || f.ai_policy_cap) || f.trace_original)return;
#ifdef LAYOUT_ROUTED
    split_layout_yield();
#endif
    split_address_gates(f);   // user 2026-11-05: unresolved address table ids switch their features off first
#if defined(SPLIT_BASE) && !defined(SPLIT_MODULE_FIXTURE) && !defined(SPLIT_COMBAT)
    {   // interop 2026-11-16: the season tiles join the terrain engine only when the season rules can run. Decided once: after the
        // rules install, the time-step CALL is ours and a second guard pass would read it as taken.
        static bool season_decided;
        if(!season_decided) {
            season_decided=true;season_tiles_runnable=f.season_tiles && season_rules::can_run();
            if(f.season_tiles && !season_tiles_runnable)log_event("season_tiles_engine_off",f.terrain_edit?1u:0u);
        }
    }
#endif
    // ResourceMap compatibility is independent of the terrain UI/height hooks.
    if(terrain_core_on() && terrain_trees::permitted && !terrain_trees_guards_match())split_disable(terrain_trees::permitted,29);
#ifdef SAN14_TERRAIN_FOAM_INCLUDED
    if(terrain_core_on() && terrain_foam::permitted && !terrain_foam_guards_match())split_disable(terrain_foam::permitted,31);
#endif
#ifdef SAN14_TERRAIN_ROCKS_INCLUDED
    if(terrain_core_on() && terrain_rocks::permitted && !terrain_rocks_guards_match())split_disable(terrain_rocks::permitted,31);
#endif
    if(f.battle_rules && (ga::mcmp(image,GA_16AEF4,0,kPairCallBytes,5) ||
        ga::mcmp(image,GA_2B2A90,0,kAdjacencyEntryBytes,5) || !expert_guards_match()))split_disable(f.battle_rules,1);
    if(services::domestic_tick.any() && ga::mcmp(image,GA_297070,0,kDomesticTickEntryBytes,5)) {   // domestic-tick service guard: all subscribers off
        for(unsigned i=0;i<services::domestic_tick.fail_count;++i)
            split_disable(*services::domestic_tick.fails[i].flag,services::domestic_tick.fails[i].id);
    }
    if(f.domestic_free && !personnel_stage::guards(personnel_parts::kCost|personnel_parts::kBudget))split_disable(f.domestic_free,3);
    if(f.population && !personnel_stage::guards(personnel_parts::kPopulation))split_disable(f.population,4);
    if(f.domestic && !personnel_stage::guards(personnel_parts::kDomesticSlots))split_disable(f.domestic,2);
    for(const auto &p:split_pointers)if(split_pointer_enabled(p) &&
#ifdef LAYOUT_ROUTED
        !p.next &&   // routed slots: ownership is judged by the Layout hook manager at publish
#endif
        slot_value(p.slot)!=image+p.original) {
        split_pointer_owner_fail(p.owner,f);   // the owner switches itself off (ui-dialogs: every user of the service)
    }
    if(const unsigned bad=terrain_edit_stage::guards(terrain_edit_stage::wanted())) {   // s63b: the screen's six slots, rows of that table before
        split_disable(f.terrain_edit,27);
        if(bad&terrain_edit_parts::kMenuBuild)split_disable(f.officer_quick,102);   // ui1213-2: the city menu rows ride the menu slot
    }
    if(s.save_ready && !merit_save_guards_match()) {
        split_disable(s.save_ready,7);split_disable(f.merit,6);split_disable(f.awards,12);
    }
    if(f.merit && !merit_stage::guards())split_disable(f.merit,6);
    if(f.recruit && !personnel_stage::guards(personnel_parts::kRecruitUi|personnel_parts::kRecruitAlert))split_disable(f.recruit,8);
    if(f.recruit_ai && !personnel_stage::guards(personnel_parts::kRecruitAi))split_disable(f.recruit_ai,9);
    if(f.injury && !personnel_stage::guards(personnel_parts::kInjuryAll))split_disable(f.injury,10);
    if((f.injury_herbal || f.ai_policy_cap) && !personnel_stage::guards(personnel_parts::kHerbal)) {split_disable(f.injury_herbal,11);split_disable(f.ai_policy_cap,11);}
    if(f.awards && !personnel_stage::guards(personnel_parts::kAwards))split_disable(f.awards,12);
    if(f.loyalty && !loyalty_guards_match())split_disable(f.loyalty,13);
    // split_disable code 21 reserved: strategy_batch removed (2026-10-25, screen corruption).
    if(f.area_index && !area_index_guards_match())split_disable(f.area_index,22); // area count entry, helpers and callers
    if(f.path_fast && !path_fast_guards_match())split_disable(f.path_fast,23); // 183A30, helpers, body clear site and buffer ownership
    if(f.diplomacy_counterturn && !diplomacy_intel_guards_match()) {
        split_disable(f.diplomacy_counterturn,25);
    }
    if(f.advisor_briefing && !advisor_briefing_stage::guards_match()){split_disable(f.advisor_briefing,26);split_disable(f.recruit,8);}   // 등용 조언 is its child
    if(f.terrain_edit && terrain_edit_stage::guards(terrain_edit_parts::kBytes))split_disable(f.terrain_edit,27);
    if(f.ccz_sprites
#ifdef SPLIT_MODULE_FIXTURE
       && !(split_fixture_disabled&16)
#endif
       && !ccz_sprites_guards_match())split_disable(f.ccz_sprites,32); // army display submit 1C6EC0
    split_terrain_render_guard();
#ifdef SPLIT_MODPACK
    // battle_deaths and the hover are own source (native_battle_deaths.inl, native_trait_hover.inl): their own guards (function hashes,
    // bytes, registry rows) decide, off = original game behaviour.
    if(f.tooltip_collab && !trait_hover_off && !trait_hover_guards_ok()) {trait_hover_off=true;log_event("feature_off",34,1);}
    if(f.battle_deaths && !battle_deaths_guards_ok())split_feature_off(f.battle_deaths,18,1);
    if(f.stats200 && !stats200_guards_match(true,false))split_disable(f.stats200,14);
    if(f.stats200_growth && !stats200_guards_match(false,true))split_disable(f.stats200_growth,15);
    if(f.tooltip_collab && !modpack_guards_match(true,false))split_disable(f.tooltip_collab,16);
    if(f.scenery_skip && !modpack_guards_match(false,true))split_disable(f.scenery_skip,17);
    if(f.traits9 && !traits9_guards_match())split_disable(f.traits9,19);
#endif
    feature_off_closure(f);   // domestic_free/direct follow domestic, awards_ai awards, stats200_growth stats200
}
#endif
// local17: a combat pointer row that its keys leave unpublished (N2076, attack_eval70/retreat_eval60 off) is not guarded either,
// so an off key never blocks the module on another mod's or a test image's slot value.
[[maybe_unused]] static bool split_pointer_guarded(const SplitPointer &p) {
#ifdef SPLIT_COMBAT
    if(p.original==GA(GA_922F0))return mod_features.attack_eval70 || mod_features.retreat_eval60;
    if(p.original==GA(GA_2DAB0))return mod_features.front_hire;
    if(p.original==GA(GA_54CE0))return mod_features.computer_trade;
    if(p.original==GA(GA_2AB90) || p.original==GA(GA_37210) || p.original==GA(GA_3A200))return mod_features.ai_build_control;
#else
    (void)p;
#endif
    return true;
}
#ifdef SPLIT_COMBAT
// indep1222-3: the places of this module that serve one switch of their own. A refused one takes only that switch out (feature_off 120,
// 121, 123..128); 모드 전투 지휘 goes on. False = a place the command itself stands on: the four corps nodes (departure, cut, city,
// retreat), the cut rule's CALL D3516, the build permission 27AAC0 (every mod build is checked there) and the plan CALLs.
static bool combat_foothold_refused,combat_minus_refused;   // 7EBA0 / 92080: slots without a switch of their own
static bool combat_person_refused;   // 8F810
// A refused place stays out for this run, whatever the mod window switches on later (also the switches that were off at start).
static void combat_strip_refused() {
    auto &f=mod_features;
    if(combat_person_refused)f.ai_max_aggression=false;
    if(combat_foothold_refused)f.attack_recheck_fix=f.no_tribe_target=f.attack_eval70=f.retreat_eval60=false;
    if(combat_minus_refused)f.attack_recheck_fix=false;
}
static bool combat_place_refused(unsigned original,unsigned reason) {
    auto &f=mod_features;
    if(original==GA(GA_8F810)) {combat_person_refused=true;split_feature_off(f.ai_max_aggression,123,reason);}
    else if(original==GA(GA_7EBA0)) {   // the strength node: the review scales, the tribe target rule, the recheck fix
        combat_foothold_refused=true;
        split_feature_off(f.attack_recheck_fix,124,reason);split_feature_off(f.no_tribe_target,125,reason);
        split_feature_off(f.attack_eval70,120,reason);split_feature_off(f.retreat_eval60,120,reason);
    }
    else if(original==GA(GA_92080)) {combat_minus_refused=true;split_feature_off(f.attack_recheck_fix,124,reason);}
    else if(original==GA(GA_922F0)) {split_feature_off(f.attack_eval70,120,reason);split_feature_off(f.retreat_eval60,120,reason);}
    else if(original==GA(GA_2DAB0))split_feature_off(f.front_hire,126,reason);
    else if(original==GA(GA_54CE0))split_feature_off(f.computer_trade,121,reason);
    else if(original==GA(GA_2AB90) || original==GA(GA_37210) || original==GA(GA_3A200))split_feature_off(f.ai_build_control,127,reason);
    else if(original==GA(GA_175950))split_feature_off(f.hit_response,128,reason);
    else return false;
    return true;
}
// compat1210c (local534: the combat module stayed off with the gallery mods and no line said why): the check that refused it goes to
// the compat log (ai행동교정모드호환성.log, also in release builds) with the module that owns the value found there, and to the combat
// log. kind 1 = AI node slot, 2..4 = entry/CALL bytes, 5 = all five sortie plan CALLs. value: the slot value or the E8/E9 target.
static bool split_guard_refused(unsigned kind,unsigned rva,const void *value,bool alone=false) {   // alone: only that place's switch goes
    wchar_t other[MAX_PATH]=L"-";HMODULE m=nullptr;
    if(value && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   static_cast<LPCWSTR>(value),&m) && m) {
        wchar_t path[MAX_PATH];const DWORD n=GetModuleFileNameW(m,path,MAX_PATH);
        if(n && n<MAX_PATH) {const wchar_t *base=wcsrchr(path,L'\\');wcscpy_s(other,base?base+1:path);}
    }
    static const wchar_t *const what[]={L"전투 AI 검사",L"전투 AI 노드 칸",L"전투 끊기 CALL",L"피해 입구",L"건설 허가 입구",L"출진 계획 CALL"};
    compat_report::add_text(what[kind<6?kind:0],rva,alone?L"원래 값이 아니어서 이 자리를 쓰는 기능만 끔":L"원래 값이 아니어서 전투 AI 모듈을 걸지 않음",other,false);
    const unsigned offset=m?static_cast<unsigned>(static_cast<const unsigned char *>(value)-reinterpret_cast<const unsigned char *>(m)):0u;
    log_event("combat_guard_failed",kind,rva,offset);
    start_state::add("combat place refused kind=%u rva=%X alone=%d",kind,rva,alone?1:0);
    return false;
}
// The E8/E9 target at a code site, else the site itself.
static const void *split_code_value(unsigned rva) {
    const unsigned char *site=image+rva;
    if(*site==0xE8 || *site==0xE9)return site+5+*reinterpret_cast<const int *>(site+1);
    return site;
}
#endif
static bool split_guards_match() {
#ifdef SPLIT_COMBAT
    combat_address_gates(mod_features);
    for(const auto &p:split_pointers)   // unresolved id: that slot is skipped
        if(p.slot && p.original && split_pointer_guarded(p) && split_pointer_enabled(p) && slot_value(p.slot)!=image+p.original) {
            const bool alone=combat_place_refused(p.original,1);
            split_guard_refused(1,p.slot,slot_value(p.slot),alone);
            if(!alone)return false;
        }
    if(ga::mcmp(image,GA_D3516,0,kCutCallBytes,5))return split_guard_refused(2,GA(GA_D3516),split_code_value(GA(GA_D3516)));
    if(mod_features.hit_response && ga::mcmp(image,GA_175950,0,kDamageEntryBytes,5)) {
        combat_place_refused(GA(GA_175950),1);split_guard_refused(3,GA(GA_175950),split_code_value(GA(GA_175950)),true);
    }
    if(ga::mcmp(image,GA_27AAC0,0,kBuildPermissionEntryBytes,5))return split_guard_refused(4,GA(GA_27AAC0),split_code_value(GA(GA_27AAC0)));
    if(!sortie_guards_match())return split_guard_refused(5,sortie_plan_sites[0],split_code_value(sortie_plan_sites[0]));
    return true;
#else
    split_feature_guards();return true; // an empty feature set is a successful no-op
#endif
}
static void split_services_reset() {
#ifndef SPLIT_COMBAT
    services::reset_all();
    merit_sidecars.clear();
#endif
}
static void split_rollback() { COST_SCOPE("split_rollback");
    InterlockedExchange(&enabled,0);
    split_services_reset();
#if !defined(SPLIT_COMBAT) && defined(LAYOUT_ROUTED)
    layout_client::cancel_all();   // registrations not yet published (or installed hooks: Layout unhook/bypass)
#endif
#ifndef SPLIT_COMBAT
    split_terrain_render_slot.restore();
#ifdef SAN14_TERRAIN_FOAM_INCLUDED
    terrain_foam::restore();
#endif
#ifdef SAN14_TERRAIN_ROCKS_INCLUDED
    terrain_rocks::restore();
#endif
#ifndef SPLIT_MODULE_FIXTURE
    terrain_height_link::restore();
#endif
#endif
    if(!split_install.attempted)return;
#ifdef SPLIT_COMBAT
    restore_sortie(split_install.sortie);
    route_hook::restore();
    siege_guard_hook::restore();
    ambush_hook::restore();
    tactic_rate_hook::restore();
    camp_gate_hook::restore();
    retake_tree_hook::restore();
    ranged_facility_hook::restore();
    facility_hit_hook::restore();
#else
    combat_standin::restore();
    terrain_edit::reset_ui_context();
    restore_link(split_install.safety);restore_link(split_install.intercept);
    restore_expert(split_install.expert);
    personnel_stage::restore();
    merit_stage::restore();restore_save_host(split_install.save_host);
    for(auto &l:split_install.loyalty)restore_link(l);
#endif
    for(const auto &p:split_pointers) {
#ifdef LAYOUT_ROUTED
        if(p.next)continue;
#endif
        if(p.slot && p.original)restore_pointer(p.slot,p.original,p.replacement);
    }
#ifndef SPLIT_COMBAT
    terrain_edit_stage::restore();
#endif
    for(unsigned i=split_install.count;i>0;--i)restore_link(split_install.core[i-1]);
    split_install.published=false;
    // Retain any gate that another native thread could have entered.
}
#if defined(SPLIT_MODULE_FIXTURE) && !defined(SPLIT_COMBAT)
// Fixture-only access to the registered runtime slot; absent from all releases.
extern "C" __declspec(dllexport) unsigned __cdecl SAN14TerrainRenderFixture(unsigned action,ID3D11Device *device) {
    if(action==0)return split_terrain_render_slot.slot;
    LONG saved_enabled=enabled;auto saved_features=mod_features;
    enabled=1;mod_features.convenience=mod_features.terrain_edit=true;
    unsigned result=0;
    if(action==1) {terrain_render::on_device(device);result=split_terrain_render_slot.guards() && terrain_render::permitted;}
    if(action==2) {
        split_terrain_render_guard();
        result=(!terrain_render::permitted?1u:0u)|(mod_features.terrain_edit?2u:0u)|(mod_features.convenience?4u:0u);
    }
    if(action==3) {split_rollback();result=1;}
    if(action==4 && device) {
        auto table=*reinterpret_cast<void ***>(device);
        terrain_render::fixture_mark_published(table);
        split_rollback();result=1;
    }
    enabled=saved_enabled;mod_features=saved_features;return result;
}
#endif
// Module boundary (2026-11-16, feature_deps D1/D4/D5/D10): the calls and switches one module uses of another are handed over by the
// package that holds both (s56d src/package_quick.cpp bind_links, s62b src/native_personnel_stage.inl personnel_bind_links).
#ifndef SPLIT_COMBAT
static void split_core_refused(unsigned idx,unsigned reason);
static unsigned split_core_part(unsigned idx);
#endif
#ifndef SPLIT_COMBAT
// audit1226-12: what 모드 전투 지휘 ([groups] combat) has in the personnel package: 시정 상한 (the 본초 CALL), 헛도는 2차 탐색 대신 전법서, 담당관 먼저.
// Asked for with the convenience group on or off; before, that group off took them out although the installer promises them with the command alone.
static void split_command_prepare(ModFeatures &m) {
    if((m.injury_herbal || m.ai_policy_cap) && !personnel_stage::prepare(personnel_parts::kHerbal)) {
        split_feature_off(m.injury_herbal,11,2);split_feature_off(m.ai_policy_cap,11,2);
    }
#ifndef SPLIT_MODULE_FIXTURE   // the mock game has no corps tree
    if(!personnel_stage::prepare(personnel_parts::kCorps))split_feature_off(m.officer_first,43,2);   // local56: the condition-116 CALL moved or no relay
#endif
}
#endif
static bool split_prepare() {
    compat_report::session();   // "=== 게임 실행 ===" once per process so the installer can tell "no refusals" from "never ran"
    if(split_install.prepared)return false;
    load_mod_features();
#if defined(SPLIT_BASE) && defined(LAYOUT_OWNS_PRESENT) && !defined(NO_RUNTIME_LOG)
    layout_client::connect_log();   // Layout decisions (installed/chained/yielded/refused/bypassed) use the common log_event writer
#endif
#ifdef SPLIT_MODULE_FIXTURE
    if(split_fixture_fail_after==1000)return false; // allocation/preparation failure
#ifndef SPLIT_COMBAT
    if(split_fixture_disabled&1)mod_features.ccz_sprites=false;
    if(split_fixture_disabled&2)mod_features.merit=false;
    if(split_fixture_disabled&4)mod_features.convenience=false;
    if(split_fixture_disabled&8)mod_features.advisor_briefing=mod_features.recruit=true; // fixture-only independent HUD owner case
    if(split_fixture_disabled&16)mod_features.ccz_sprites=true; // fixture-only shared dialog owner case
#endif
    if(split_fixture_disabled&64)mod_features.move_estimate=mod_features.ambush=mod_features.district_intercept_block=true;   // indep1222-3 owner cases
#ifdef SPLIT_COMBAT
    if(split_fixture_disabled&128)mod_features.ai_max_aggression=mod_features.attack_eval70=mod_features.retreat_eval60=mod_features.attack_recheck_fix=mod_features.no_tribe_target=true;
#endif
#endif
#ifndef SPLIT_COMBAT
    split_install.save_ready=mod_features.convenience && !mod_features.trace_original;
    module_subscribe_all();   // services see the final flag set through live predicates; subscribed before any guard or hook
#endif
#ifndef SPLIT_COMBAT
    personnel_stage::switch_off_missing();   // s62b: no SAN14F_personnel.dll
    merit_stage::switch_off_missing();   // s61b: no SAN14F_merit.dll
    advisor_briefing_stage::switch_off_missing();   // s63c: no SAN14F_advisor.dll
    terrain_edit_stage::switch_off_missing();   // s63b: no SAN14F_advisor.dll
#endif
#if defined(SPLIT_MODPACK) && !defined(SPLIT_FIXTURE_MODPACK)
    trait_hover_switch_off_missing();   // s62c: no SAN14F_tactics.dll
    modpack_stage::switch_off_missing();   // s57: their DLL is not there: as with its switches off, from the guards on
#endif
    if(!split_guards_match()) {split_services_reset();return false;}
    auto &s=split_install;
    s.relay=allocate_near(image+GA(GA_16AEF4),0x2000);if(!s.relay) {split_services_reset();return false;}
    Obj r=s.relay;bool ok;
#ifdef SPLIT_COMBAT
    absolute_jump(r,reinterpret_cast<void *>(&cut_player_predicate));
    absolute_jump(r+96,reinterpret_cast<void *>(&build_permission));
    memcpy(r+128,kBuildPermissionEntryBytes,5);absolute_jump(r+133,image+GA(GA_27AAC5));
    original_build_permission=reinterpret_cast<BuildPermission>(r+128);
    absolute_jump(r+1536,reinterpret_cast<void *>(&combat_apply_damage));
    memcpy(r+1568,kDamageEntryBytes,5);absolute_jump(r+1573,image+GA(GA_175955));
    original_damage=reinterpret_cast<ApplyDamage>(r+1568);
    s.count=3;
    ok=prepare_link(s.core[0],GA(GA_D3516),0xE8,r) &&
       prepare_link(s.core[2],GA(GA_27AAC0),0xE9,r+96) && prepare_sortie(s.sortie,r);
    if(ok && split_core_enabled(1) && !prepare_link(s.core[1],GA(GA_175950),0xE9,r+1536))combat_place_refused(GA(GA_175950),2);
    // local17 siege_guard: optional, its own relay page; a refused CALL switches only this feature off (id 40).
    if(ok) {unsigned why=siege_guard_hook::prepare();if(why) {mod_features.siege_guard=false;mod_features.wall_hold_chase=false;log_event("feature_off",40,why);}}
    // ambush (docs/AMBUSH.md): condition-29 CALL, its own relay page; a refused CALL switches only this feature off (id 91).
    if(ok) {unsigned why=ambush_hook::prepare();if(why) {mod_features.ambush=false;log_event("feature_off",91,why);}}
    // 2026-12-12 ai_tactic_rate: the CALL 330B90 in the tactic roll 16C830, its own relay page; refused = only this feature off (id 122).
    if(ok) {unsigned why=tactic_rate_hook::prepare();if(why) {mod_features.ai_tactic_rate=false;log_event("feature_off",122,why);}}
    // local340 / stage 1 ai_build_control: the two 61F10 CALLs of the camp reservation distance, its own relay page; refused = only
    // the original camp refusal off (id 96), the 투석대·함정 bans and the corps build refusal stay.
    if(ok) {unsigned why=camp_gate_hook::prepare();if(why) {camp_gate_hook::failed=true;log_event("feature_off",96,why);}}
    // local88 retake_adjacent: the two CALLs that run a group tree; refused = the retake units ride the original group tree as before (id 93).
    // local351: the military layer needs these CALLs too, so a refusal switches it off (its members keep the older mod writers).
    if(ok) {unsigned why=retake_tree_hook::prepare();if(why) {mod_features.military_layer=false;log_event("feature_off",93,why);}}
    // ranged_facility_kill (user 2026-11-13): the damage cap of 2A0750 for facilities hit from range (id 94).
    if(ok) {unsigned why=ranged_facility_hook::prepare();if(why) {mod_features.ranged_facility_kill=false;log_event("feature_off",94,why);}}
    // U39 route_hook: morale hold / neutral wall breach after the original route writes (id 41).
    if(ok) {unsigned why=route_hook::prepare();if(why) {mod_features.morale=false;mod_features.path_wall=false;mod_features.supply_relay=false;mod_features.wall_age_pick=false;mod_features.path_wall_siege=false;log_event("feature_off",41,why);}}
    // local108 facility_hit: the facility damage CALL 192FBB; refused = facility fire is not recorded for the hit response (id 95).
    if(ok) {unsigned why=facility_hit_hook::prepare();if(why)log_event("feature_off",95,why);}
#else
    // [groups] convenience=0: coordinate the combat module only, publish no own hook but the ones that belong to its command.
    const bool trace_only=mod_features.trace_original; // [diagnostics] ai_trace_original: no feature hook
    if(trace_only || !mod_features.convenience) {s.count=0;ok=true;
        if(!trace_only)split_command_prepare(mod_features);
#ifdef SPLIT_MODPACK
        // local400: the scenario editor alone (AI groups off) still brings 능력치 상한 200 with its growth (indep1222-8) and the 개성 9칸 (no tooltip).
        if(!trace_only && mod_features.scenario_editor) {
            auto &m=mod_features;
            if(m.stats200) {
                unsigned bad=prepare_modpack(true,m.stats200_growth,false,false);
                if(bad && m.stats200_growth) {split_feature_off(m.stats200_growth,15,2);bad=prepare_modpack(true,false,false,false);}   // the growth alone first
                if(bad)split_feature_off(m.stats200,14,2);
            }
            if(m.traits9 && !prepare_traits9())split_feature_off(m.traits9,19,2);
        }
#endif
    } else {
    absolute_jump(r,reinterpret_cast<void *>(&combat_pair_scores));
    absolute_jump(r+32,reinterpret_cast<void *>(&contextual_adjacency));
    memcpy(r+64,image+GA(GA_2B2A90),5);absolute_jump(r+69,image+GA(GA_2B2A95)); // the 5 displaced PUSHes of the running build (push r14); the guard above already matched them
    original_adjacency=reinterpret_cast<Adjacency>(r+64);
    absolute_jump(r+160,reinterpret_cast<void *>(&domestic_tick));
    memcpy(r+192,kDomesticTickEntryBytes,5);absolute_jump(r+197,image+GA(GA_297075));
    original_domestic_tick=reinterpret_cast<DomesticTick>(r+192);
    const unsigned char numeric[]={0x48,0x89,0xD0,0x90},text[]={0x90,0x90,0x90};
    s.count=6;
    // Core links, one by one (indep1222-3, user 2026-12-22 「각각 스위치가 독립적으로 작동하게」): a refused one takes only its switches out.
    ok=true;
    for(unsigned i=0;i<6;++i)if(split_core_enabled(i)) {
        static const unsigned site[]={GA(GA_16AEF4),GA(GA_2B2A90),GA(GA_297070)};
        const bool made=i<3?prepare_link(s.core[i],site[i],i==0?0xE8:0xE9,r+(i==0?0u:i==1?32u:160u)):personnel_stage::prepare(split_core_part(i));
        if(!made || split_fixture_prepare_fails(i))split_core_refused(i,2);
    }
    // 2026-11-05 local3 (user: a refused optional feature switches only itself off): optional features prepare one by one; a
    // failed one is switched off with feature_off(id, 2) and the others continue.
    if(ok) {
        auto &m=mod_features;
        if(s.save_ready && !prepare_save_host(s.save_host,r)) {
            s.save_ready=false;split_feature_off(m.merit,6,2);split_feature_off(m.awards,12,2);
            if(!personnel_stage::guards(personnel_parts::kAwards))split_feature_off(m.awards_ai,99,2);
        } else if(s.save_ready && m.merit && !merit_stage::prepare()) {
            // s53c: only merit's own links failed; the save host (every sidecar, awards' warehouse) stays prepared
            split_feature_off(m.merit,6,2);feature_off_closure(m);
        }
        if(m.recruit && !personnel_stage::prepare(personnel_parts::kRecruitAlert))split_feature_off(m.recruit,8,2);
        // indep1222-4: 부상 보호 and 본초 (with the policy cap, the same CALL) are asked apart, so one refused does not take the other out
        if(m.injury && !personnel_stage::prepare(personnel_parts::kInjuryAll))split_feature_off(m.injury,10,2);
        split_command_prepare(m);
        if(m.awards && !personnel_stage::prepare(personnel_parts::kAwards)) {split_feature_off(m.awards,12,2);split_feature_off(m.awards_ai,99,2);feature_off_closure(m);}
        // 2026-12-07 (awards_ai split from the warehouse): with only the computer distribution on, no warehouse hook is prepared;
        // the natives it calls (1F16B0 transfer and the rest of award_entries) must still be the known bytes, else it stays off.
        if(m.awards_ai && !m.awards && !personnel_stage::guards(personnel_parts::kAwards))split_feature_off(m.awards_ai,99,2);
        if(m.loyalty && !(prepare_bytes(s.loyalty[0],GA(GA_34CB96),numeric,4) && prepare_bytes(s.loyalty[1],GA(GA_35EF25),text,3)))
            split_feature_off(m.loyalty,13,2);
        if(m.battle_rules && !prepare_expert(s.expert))split_feature_off(m.battle_rules,1,2);   // core 0/1 are then skipped at publish
#ifdef SPLIT_MODPACK
        unsigned bad=prepare_modpack(m.stats200,m.stats200_growth,m.tooltip_collab,m.scenery_skip);
        if(bad&1) {split_feature_off(m.stats200_growth,15,2);}
        if(bad==3 && !(stats200_guards_match(m.stats200,m.stats200_growth) && modpack_guards_match(m.tooltip_collab,m.scenery_skip))) {   // guards changed since the guard pass
            split_feature_off(m.stats200,14,2);split_feature_off(m.tooltip_collab,16,2);split_feature_off(m.scenery_skip,17,2);
        }
        if(m.traits9 && !prepare_traits9())split_feature_off(m.traits9,19,2);
#endif
    }
    // Optional like the roster. Published only while the combat module does not own 1EC890 (it applies the policy).
    s.intercept_ready=ok && mod_features.district_intercept_block && district_intercept::prepare(s.intercept,r);
    s.safety_ready=ok && mod_features.district_intercept_block && district_intercept::prepare_safety(s.safety,r);
    }
#endif
    DWORD old=0;
    if(!ok || !VirtualProtect(r,8192,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),r,8192)) {
#ifdef SPLIT_BASE
        if(s.expert.relay)VirtualFree(s.expert.relay,0,MEM_RELEASE);
#endif
        VirtualFree(r,0,MEM_RELEASE);s={};split_services_reset();return false;
    }
    s.prepared=true;return true;
}
// Which prepared core link each switch owns (combat module: all three).
#ifndef SPLIT_COMBAT
static bool split_tick_refused;   // indep1222-3: the city tick link has no code this run, whoever still subscribes
#endif
static bool split_core_enabled(unsigned i) {
#ifdef SPLIT_COMBAT
    return i!=1 || mod_features.hit_response;   // 175950 only feeds the hit response; read by the wrapper too
#else
    const auto &f=mod_features;
    switch(i) {
    case 0:case 1:return f.battle_rules;                    // pair scope + adjacency
    case 2:return !split_tick_refused && services::domestic_tick.any();   // the domestic tick carries all of its subscribers (awards, injury, domestic)
    case 3:case 4:return f.domestic_free;                   // auto-domestic free cost bridge, budget branch
    default:return f.population;
    }
#endif
}
static bool split_pointer_enabled(const SplitPointer &p) {
    if(!p.slot || !p.original)return false;   // unresolved address table id (docs/PATCH_RESILIENCE.md): never patch image+0
#ifdef SPLIT_COMBAT
    // local17: N2076 (922F0) is wrapped only while attack_eval70 or retreat_eval60 is on; off = original slot.
    if(p.original==GA(GA_922F0))return mod_features.attack_eval70 || mod_features.retreat_eval60;
    // local167: the hire / trade nodes are wrapped only while their key is on; off = original slot.
    if(p.original==GA(GA_2DAB0))return mod_features.front_hire;
    if(p.original==GA(GA_54CE0))return mod_features.computer_trade;
    // stage 1 ai_build_control: the corps build decider nodes (2AB90 / 37210 / 3A200) are wrapped only while the switch is on.
    if(p.original==GA(GA_2AB90) || p.original==GA(GA_37210) || p.original==GA(GA_3A200))return mod_features.ai_build_control;
    if(p.original==GA(GA_7EBA0))return !combat_foothold_refused;
    if(p.original==GA(GA_92080))return !combat_foothold_refused && !combat_minus_refused;
    return true;
#else
    if(mod_features.trace_original)return false;
    // The trees slot belongs to the terrain engine, which may run for the scenario editor alone (2026-12-04): the engine's own gate
    // (group = convenience or the editor). Every other slot needs the convenience group.
    if(p.slot==terrain_trees::Slot)return terrain_core_group() && terrain_core_on() && terrain_trees::permitted;
    if(!mod_features.convenience)return false;
    return split_pointer_owner_enabled(p.owner);
#endif
}
// compat1211-24: journal rows of the core bundle steps (beyond the kModules rows): core links 0-5, then the feature steps below. The
// title-screen mod window takes a step out, puts it back, or installs it late (native_split_install.inl split_core_sync).
static const unsigned kSplitCoreRow=200;
enum : unsigned {kCoreRecruit=6,kCoreRecruitAi=7,kCoreAwards=8,kCoreLoyalty=9,kCoreDomesticSlots=10,
                 // compat1211-25: injury protection (12 slots + rumor link), the herbal / policy-cap government link, and the two slots
                 // corps_domestic wraps too (search command 134C580, officer candidates 1355B18)
                 kCoreInjury=11,kCoreHerbal=12,kCoreSearchSlot=13,kCoreCandidateSlot=14,
                 // compat1211-25: the merit switch's own links (the save host stays with save_ready), the expert links of
                 // battle_rules (core 0/1 are its pair scope + adjacency)
                 kCoreMerit=15,kCoreExpert=16,kCoreSteps=17};
#ifndef SPLIT_COMBAT
static_assert(personnel_parts::kInjuryRow==kSplitCoreRow+kCoreInjury && personnel_parts::kHerbalRow==kSplitCoreRow+kCoreHerbal &&
    personnel_parts::kSearchRow==kSplitCoreRow+kCoreSearchSlot && personnel_parts::kCandidateRow==kSplitCoreRow+kCoreCandidateSlot,"personnel journal rows");
static unsigned split_core_part(unsigned idx) {   // the personnel stage's part of a core step, 0 = this module's own step
    switch(idx) {
    case 3:return personnel_parts::kCost;
    case 4:return personnel_parts::kBudget;
    case 5:return personnel_parts::kPopulation;
    case kCoreDomesticSlots:return personnel_parts::kDomesticSlots;
    case kCoreRecruit:return personnel_parts::kRecruitUi|personnel_parts::kRecruitAlert;
    case kCoreRecruitAi:return personnel_parts::kRecruitAi;
    case kCoreInjury:return personnel_parts::kInjury;
    case kCoreHerbal:return personnel_parts::kHerbal;
    case kCoreSearchSlot:return personnel_parts::kSearchSlot;
    case kCoreCandidateSlot:return personnel_parts::kCandidateSlot;
    case kCoreAwards:return personnel_parts::kAwards;
    }
    return 0;
}
static bool split_core_publish(unsigned i) {const unsigned part=split_core_part(i);return part?personnel_stage::publish(part):publish_link(split_install.core[i]);}
// The two slots of balanced development, as their split_pointers rows were judged.
static bool split_domestic_slots_wanted() {return !mod_features.trace_original && mod_features.convenience && mod_features.domestic;}
#else
static bool split_core_publish(unsigned i) {return publish_link(split_install.core[i]);}
#endif
static bool split_corps_search,split_corps_candidate;   // corps_domestic wanted the shared slot at start (kept while it does)
// compat1211-25: a part went in from a 통합패치 late worker (IC check 1ED8F0/6C6810, FieldLeader3D 2AAF30) outside the journal row:
// that key stays as it is until the next launch.
static bool split_merit_late_used,split_expert_late_used;
static unsigned char split_core_state[kCoreSteps];   // 0 not installed, 1 on, 2 taken out, 3 failed (no switching this run)
static signed char split_core_verdict[kCoreSteps];   // start guard of each step on the untouched code (split_live_judge): 1 match, -1 refused
static void split_core_fail(unsigned idx) {patch_journal::drop(kSplitCoreRow+idx);split_core_state[idx]=3;}
#ifndef SPLIT_COMBAT
// indep1222-3 (user 2026-12-22 「각각 스위치가 독립적으로 작동하게」 「나머지 전체다 분리해줘」): a refused shared place takes out exactly the
// switches that ride it (feature_off reason 2 prepare, 3 publish) and what those switches already wrote; the module goes on.
static void split_core_refused(unsigned idx,unsigned reason) {
    auto &s=split_install;auto &f=mod_features;
    switch(idx) {
    case 0:case 1:   // pair scope + adjacency = 숙련 설정
        restore_link(s.core[1]);restore_link(s.core[0]);
        split_feature_off(f.battle_rules,1,reason);split_core_fail(0);split_core_fail(1);split_core_fail(kCoreExpert);
        break;
    case 2:   // the city tick: its subscribers
        split_tick_refused=true;restore_link(s.core[2]);
        for(unsigned i=0;i<services::domestic_tick.fail_count;++i)
            split_feature_off(*services::domestic_tick.fails[i].flag,services::domestic_tick.fails[i].id,reason);
        split_core_fail(2);
        break;
    case 3:case 4:   // cost + budget = 자동 내정 무료
        personnel_stage::restore(personnel_parts::kCost|personnel_parts::kBudget);
        split_feature_off(f.domestic_free,3,reason);split_core_fail(3);split_core_fail(4);
        break;
    default:
        personnel_stage::restore(personnel_parts::kPopulation);
        split_feature_off(f.population,4,reason);split_core_fail(5);
        break;
    }
    feature_off_closure(f);
}
// A slot of the pointer table: every slot of its owner goes back. mark = the Layout registrations before the owner's first row.
static void split_pointer_refused(unsigned char owner,unsigned mark) {
    auto &f=mod_features;
    for(const auto &p:split_pointers) {
        if(p.owner!=owner || !p.slot || !p.original)continue;
#ifdef LAYOUT_ROUTED
        if(p.next)continue;   // rollback_to below
#endif
        restore_pointer(p.slot,p.original,p.replacement);
    }
    layout_client::rollback_to(mark);
    switch(owner) {
    case kPointerTerrain:split_feature_off(terrain_trees::permitted,29,3);break;   // the trees slot alone; 부동산 개발 stays (user 2026-10-29)
    case kPointerHud:
        split_feature_off(f.advisor_briefing,26,3);split_feature_off(f.recruit,8,3);
        split_live_refuse("advisor_briefing");split_core_fail(kCoreRecruit);
        break;
    case kPointerCczDialog:
        for(unsigned i=0;i<services::ui_dialogs.fail_count;++i)
            split_feature_off(*services::ui_dialogs.fails[i].flag,services::ui_dialogs.fails[i].id,3);
        split_core_fail(kCoreRecruit);
        break;
    default:break;
    }
    feature_off_closure(f);
}
// A slot of the 부동산 개발 screen: the screen goes; the shared menu slot stays for 내정 단축 메뉴 unless it is the refused one.
static void split_terrain_refused(unsigned part) {
    terrain_edit_stage::restore();
    split_feature_off(mod_features.terrain_edit,27,3);
    if(part==terrain_edit_parts::kMenuBuild)split_feature_off(mod_features.officer_quick,102,3);
    feature_off_closure(mod_features);
}
// The two slots of 자동 내정, with the cost and budget links published before them (their switch is its child).
static void split_domestic_refused(unsigned mark) {
    personnel_stage::restore(personnel_parts::kDomesticSlots|personnel_parts::kCost|personnel_parts::kBudget);
    layout_client::rollback_to(mark);
    split_feature_off(mod_features.domestic,2,3);split_feature_off(mod_features.domestic_free,3,3);feature_off_closure(mod_features);
    split_core_fail(kCoreDomesticSlots);split_core_fail(3);split_core_fail(4);
}
#endif
#ifdef SPLIT_COMBAT
// compat1211-25 (user 2026-12-11 「남은 묶음도 진행해」): journal rows of the combat module's switch-gated hooks and node slots (this
// module's own patch_journal). The title-screen mod window installs one late, takes it out or puts it back (combat_live_sync).
// 2026-12-12 (user 「새기능 만들때 모드탭에서 바로적용으로 만들기로 했는데」): kCombatTacticRate = ai_tactic_rate's CALL 16CC08.
enum : unsigned {kCombatSiege=1,kCombatRanged=2,kCombatHit=3,kCombatEval=4,kCombatTrade=5,kCombatAmbush=6,kCombatTacticRate=7,kCombatRows=8};
static unsigned char combat_row_state[kCombatRows];   // 0 not installed, 1 on, 2 off, 3 failed
static unsigned combat_pointer_row(const SplitPointer &p) {
    if(p.original==GA(GA_922F0))return kCombatEval;    // N2076: attack_eval70 / retreat_eval60 (aggression)
    if(p.original==GA(GA_54CE0))return kCombatTrade;   // trade node: computer_trade
    return patch_journal::kRows;
}
#endif
#ifndef SPLIT_COMBAT
// At the module's publish, or after 통합패치's check when the combat module was refused then (native_adapter.cpp ic_late_publish).
static void split_intercept_publish() {
    auto &s=split_install;
    if(s.intercept_ready && !s.intercept.published && combat_standin::owned_by()==combat_standin::kOurs &&
       !split_publish_step(14,publish_link(s.intercept),0))s.intercept_ready=false;
}
#endif
#ifndef SPLIT_COMBAT
static void split_command_publish(ModFeatures &f) {
    if((f.injury_herbal || f.ai_policy_cap) && !split_publish_step(7,personnel_stage::publish(personnel_parts::kHerbal),1)) {
        personnel_stage::restore(personnel_parts::kHerbal);split_feature_off(f.injury_herbal,11,3);split_feature_off(f.ai_policy_cap,11,3);
        split_core_fail(kCoreHerbal);
    }
#ifndef SPLIT_MODULE_FIXTURE
    // local56: after injury (its links already wrap both nodes when it is on); 42 ai_search2, 43 officer_first, 97 ai_learn's
    // learn node slot, 98 governor_lead (local362).
    if(personnel_stage::there()) {   // indep1222-3: a refused piece takes only the switches that use it out
        const unsigned corps=personnel_stage::run(true,personnel_parts::kCorps);
        split_publish_step(16,corps==0,corps);
        if(corps&personnel_parts::kCorps) {
            split_feature_off(f.officer_first,43,3);
            if(split_core_state[kCoreCandidateSlot]!=1 && !f.injury)split_core_fail(kCoreCandidateSlot);
        }
        if(corps&personnel_parts::kCorpsSearch) {
            split_feature_off(f.ai_search2,42,3);split_feature_off(f.governor_lead,98,3);
            if(split_core_state[kCoreSearchSlot]!=1 && !f.injury)split_core_fail(kCoreSearchSlot);
        }
        if(corps&personnel_parts::kCorpsLearn)split_feature_off(f.ai_learn,97,3);
    }
    split_corps_search=f.ai_search2 || f.governor_lead;
    split_corps_candidate=f.officer_first;
#endif
}
#endif
static bool split_publish() { COST_SCOPE("split_publish");
#if defined(SPLIT_BASE) && defined(MERIT_CANDIDATE) && !defined(SPLIT_MODULE_FIXTURE)
    terrain_edit_service::provide(host_services::host());   // 2026-12-12: terrain.marks v2 on SAN14_Host.dll for the scenario editor (was 3 exports)
#endif
#if defined(SPLIT_BASE) && !defined(SPLIT_COMBAT) && !defined(SPLIT_MODULE_FIXTURE)
    features_state::provide(host_services::host());   // 리팩토링 1.5단계: features.state v1 for feature packages (nothing reads it yet)
    range_service::provide(host_services::host());   // ships1226-16: combat.reach v1 for the ships of the scenario editor
#endif
    auto &s=split_install;
    if(!s.prepared || s.attempted) {log_event("split_publish_skipped",s.prepared?1u:0u,s.attempted?1u:0u,0);return false;}   // compat1210c: no silent return
    if(!split_guards_match())return false;
    s.attempted=true;
    for(unsigned i=0;i<s.count;++i) {
        if(!split_core_enabled(i))continue;
        bool linked;
        {patch_journal::Scope scope(kSplitCoreRow+i);linked=split_core_publish(i);}
        linked=split_publish_step(1,linked,i);
#ifdef SPLIT_COMBAT
        if(!linked) {
            if(i==1) {restore_link(s.core[1]);combat_place_refused(GA(GA_175950),3);continue;}
            split_core_fail(i);split_rollback();return false;
        }
#else
        if(!linked)split_core_refused(i,3);
#endif
    }
#ifndef SPLIT_COMBAT
    unsigned owner_mark=0;int owner=-1;   // the rows of one owner stand together (tools/gen_module_table.py checks it)
#endif
    for(const auto &p:split_pointers) {
        if(!split_pointer_enabled(p))continue;
#ifndef SPLIT_COMBAT
        if(owner!=p.owner) {owner=p.owner;owner_mark=layout_client::current_mark();}
#endif
#ifdef SPLIT_COMBAT
        patch_journal::Scope scope(combat_pointer_row(p));   // compat1211-25: the eval / trade node rows
#else
        patch_journal::Scope scope(patch_journal::kRows);
#endif
#ifdef LAYOUT_ROUTED
        bool ok=p.next?layout_client::vt(p.slot,p.replacement,p.next)>0:patch_pointer(p.slot,p.original,p.replacement);
#else
        bool ok=patch_pointer(p.slot,p.original,p.replacement);
        if(ok && p.next)*p.next=image+p.original;   // fixtures: direct patch; keep the next pointer on the original
#endif
#ifndef SPLIT_COMBAT
        if(!split_publish_step(2,ok,p.slot))split_pointer_refused(p.owner,owner_mark);   // its owner's next rows are not enabled any more
#else
        if(split_publish_step(2,ok,p.slot))continue;
        if(!combat_place_refused(p.original,3)) {split_rollback();return false;}
        // its slot, and the slots of the same switch that went in before it, go back
        for(const auto &q:split_pointers)if(q.slot && q.original && (q.slot==p.slot || !split_pointer_enabled(q)))restore_pointer(q.slot,q.original,q.replacement);
        if(combat_pointer_row(p)<patch_journal::kRows)patch_journal::drop(combat_pointer_row(p));
#endif
    }
#ifndef SPLIT_COMBAT
    unsigned terrain_slots=0;   // s63b: the editing screen's slots (core.stage "terrain_edit") were split_pointers rows
    {
        const unsigned slots[6]={GA(GA_14503D8),GA(GA_1444140),GA(GA_1444148),GA(GA_1450DB0),GA(GA_1450DE8),GA(GA_143F950)};   // terrain_edit_parts order
        for(unsigned i=0;i<6;++i) {
            if(!(terrain_edit_stage::wanted()&(1u<<i)) || !slots[i])continue;   // asked again: a refused slot switches the screen off
            bool put;
            {patch_journal::Scope scope(patch_journal::kRows);put=terrain_edit_stage::publish(1u<<i);}
            if(!split_publish_step(2,put,slots[i])) {split_terrain_refused(1u<<i);terrain_slots=0;continue;}
            if((1u<<i)&terrain_edit_parts::kTerrainSlots)++terrain_slots;
        }
    }
    if(split_domestic_slots_wanted()) {   // s62b: the domestic pair (one core step) was two rows at the end of split_pointers
        const unsigned parts[2]={personnel_parts::kDomesticOfficer,personnel_parts::kDomesticSelection},slots[2]={GA(GA_1349E98),GA(GA_134F918)};
        const unsigned mark=layout_client::current_mark();
        for(unsigned i=0;i<2;++i) {
            bool put;
            {patch_journal::Scope scope(kSplitCoreRow+kCoreDomesticSlots);put=!slots[i] || personnel_stage::publish(parts[i]);}
            if(slots[i] && !split_publish_step(2,put,slots[i])) {split_domestic_refused(mark);break;}
        }
    }
#ifndef NO_RUNTIME_LOG
    for(const auto &p:split_pointers)if(p.owner==kPointerTerrain && pointer(image,p.slot)==reinterpret_cast<Obj>(p.replacement))++terrain_slots;   // the trees slot
    log_event("terrain_edit_installed",terrain_slots,0,mod_features.terrain_edit);
#endif
#endif
#ifdef SPLIT_COMBAT
    bool ok=publish_sortie(s.sortie);
    // compat1211-25: the switch-gated hooks publish into their journal rows (combat_live_sync takes them out / puts them back)
    if(ok) {patch_journal::Scope scope(kCombatSiege);
            if(!siege_guard_hook::publish()) {mod_features.siege_guard=false;mod_features.wall_hold_chase=false;log_event("feature_off",40,3);}}
    if(ok) {patch_journal::Scope scope(kCombatAmbush);if(!ambush_hook::publish()) {mod_features.ambush=false;log_event("feature_off",91,3);}}
    if(ok) {patch_journal::Scope scope(kCombatTacticRate);
            if(!tactic_rate_hook::publish()) {mod_features.ai_tactic_rate=false;log_event("feature_off",122,3);}}
    if(ok && !camp_gate_hook::publish()) {camp_gate_hook::failed=true;log_event("feature_off",96,3);}
    if(ok && !retake_tree_hook::publish()) {mod_features.military_layer=false;log_event("feature_off",93,3);}
    if(ok) {patch_journal::Scope scope(kCombatRanged);
            if(!ranged_facility_hook::publish()) {mod_features.ranged_facility_kill=false;log_event("feature_off",94,3);}}
    if(ok && !route_hook::publish()) {mod_features.morale=false;mod_features.path_wall=false;mod_features.supply_relay=false;mod_features.wall_age_pick=false;mod_features.path_wall_siege=false;log_event("feature_off",41,3);}
    if(ok) {patch_journal::Scope scope(kCombatHit);if(!facility_hit_hook::publish())log_event("feature_off",95,3);}
#else
    // 2026-11-05 local3 (user: a refused optional feature switches only itself off); the shared core links and pointers above do the
    // same since indep1222-3. Every optional feature below publishes on its own:
    // a failure takes that feature's written bytes and unpublished manager registrations back (restore_x +
    // layout_client::rollback_to), logs feature_off(id, 3) and the next feature continues.
    bool ok=true;
    if(mod_features.convenience && s.count!=0) {
        auto &f=mod_features;
        // The save host carries every sidecar (the warehouse too): always published, before the merit switch's own links (s61a).
        if(s.save_ready) {
            const unsigned mark=layout_client::current_mark();
            if(!split_publish_step(3,publish_save_host(s.save_host),0)) {
                split_core_fail(kCoreMerit);
                restore_save_host(s.save_host);layout_client::rollback_to(mark);s.save_ready=false;
                split_feature_off(f.merit,6,3);split_feature_off(f.awards,12,3);
                if(!personnel_stage::guards(personnel_parts::kAwards))split_feature_off(f.awards_ai,99,3);
                feature_off_closure(f);
            }
        }
        if(s.save_ready && f.merit) {
            const unsigned mark=layout_client::current_mark();
            const bool late=ic_gate::pending();bool merit_ok;
            {patch_journal::Scope scope(kSplitCoreRow+kCoreMerit);merit_ok=split_merit_gameplay_step(merit_stage::publish(late));}
            split_merit_late_used=merit_ok && late;
            if(!merit_ok) {
                // s53c (refactor1214-11, switch independence): merit's own links were refused. Take back only those and switch
                // merit alone off; the save host stays, so awards and the other sidecars keep saving.
                split_core_fail(kCoreMerit);
                merit_stage::restore();layout_client::rollback_to(mark);
                split_feature_off(f.merit,6,3);feature_off_closure(f);
                log_event("merit_save_host_kept",1,0,0);
            }
        }
        if(f.recruit) {
            unsigned mark=layout_client::current_mark();
            bool recruited;
            {patch_journal::Scope scope(kSplitCoreRow+kCoreRecruit);
             recruited=split_publish_step(4,personnel_stage::publish(personnel_parts::kRecruitUi),0) &&
                       split_publish_step(5,personnel_stage::publish(personnel_parts::kRecruitAlert),0);}
            if(!recruited) {
                personnel_stage::restore(personnel_parts::kRecruitUi|personnel_parts::kRecruitAlert);
                layout_client::rollback_to(mark);split_feature_off(f.recruit,8,3);
                split_core_fail(kCoreRecruit);
            }
        }
        if(f.recruit_ai) {   // v12.8: AI limit shares only pure judgment helpers
            bool limited;
            {patch_journal::Scope scope(kSplitCoreRow+kCoreRecruitAi);limited=split_publish_step(6,personnel_stage::publish(personnel_parts::kRecruitAi),0);}
            if(!limited) {personnel_stage::restore(personnel_parts::kRecruitAi);split_feature_off(f.recruit_ai,9,3);split_core_fail(kCoreRecruitAi);}
        }
        // the stage puts its parts into their own journal rows (compat1211-25); indep1222-4: two steps, each taken back alone
        if(f.injury && !split_publish_step(7,personnel_stage::publish(personnel_parts::kInjuryAll),0)) {
            personnel_stage::restore(personnel_parts::kInjuryAll);split_feature_off(f.injury,10,3);
            split_core_fail(kCoreInjury);split_core_fail(kCoreSearchSlot);split_core_fail(kCoreCandidateSlot);
        }
        split_command_publish(f);
        if(f.awards) {
            bool awarded;
            {patch_journal::Scope scope(kSplitCoreRow+kCoreAwards);awarded=split_publish_step(8,personnel_stage::publish(personnel_parts::kAwards),0);}
            if(!awarded) {
                personnel_stage::restore(personnel_parts::kAwards);split_feature_off(f.awards,12,3);split_feature_off(f.awards_ai,99,3);feature_off_closure(f);
                split_core_fail(kCoreAwards);
            }
        }
        if(f.loyalty) {
            bool shown;
            {patch_journal::Scope scope(kSplitCoreRow+kCoreLoyalty);shown=split_publish_step(9,publish_link(s.loyalty[0]) && publish_link(s.loyalty[1]),0);}
            if(!shown) {for(auto &l:s.loyalty)restore_link(l);split_feature_off(f.loyalty,13,3);split_core_fail(kCoreLoyalty);}
        }
        if(f.battle_rules) {
            unsigned mark=layout_client::current_mark();
            bool published;
            {patch_journal::Scope scope(kSplitCoreRow+kCoreExpert);published=split_publish_step(10,publish_expert(s.expert),0);}
            split_expert_late_used=s.expert.power_late;
            if(published)log_event("expert_links_installed",expert_call_count,static_cast<unsigned>(sizeof(expert_pointers)/sizeof(expert_pointers[0])),layout_client::current_mark()-mark);
            else {
                // battle_rules = pair scope + adjacency + expert UI: all of it goes, the other features stay.
                restore_expert(s.expert);layout_client::rollback_to(mark);
                restore_link(s.core[1]);restore_link(s.core[0]);split_feature_off(f.battle_rules,1,3);
                split_core_fail(0);split_core_fail(1);split_core_fail(kCoreExpert);
            }
        }
#ifdef SPLIT_MODPACK
        unsigned bad=publish_modpack(f.stats200,f.stats200_growth,f.tooltip_collab && !modpack_yield_collab,f.scenery_skip);
        split_publish_step(11,bad==0,bad);
        if(bad&1) {split_feature_off(f.stats200,14,3);split_feature_off(f.stats200_growth,15,3);}
        if(bad&2)split_feature_off(f.tooltip_collab,16,3);   // collab slots are the tooltip_collab key; trait_hover registers separately at activation (bit 8 below = wanted here, trait_hover_installed = done)
        if(bad&4)split_feature_off(f.scenery_skip,17,3);
        unsigned bad9=publish_traits9(f.traits9);
        split_publish_step(12,bad9==0,bad9);
        if(bad9&1)split_feature_off(f.traits9,19,3);
        log_event("modpack_installed",(f.stats200?1u:0u)|(f.stats200_growth?2u:0u)|(f.tooltip_collab?4u:0u)|(trait_hover_wanted()?8u:0u)|
            (f.scenery_skip?16u:0u)|(f.battle_deaths?32u:0u),(f.traits9?1u:0u),0);
#endif
    }
    else if(!mod_features.trace_original)split_command_publish(mod_features);
#ifdef SPLIT_MODPACK
    if(!(mod_features.convenience && s.count!=0) && !mod_features.trace_original && mod_features.scenario_editor) {   // local400: the editor alone (see split_prepare)
        auto &f=mod_features;
        const unsigned bad=publish_modpack(f.stats200,f.stats200_growth,false,false);
        if(bad&1) {split_feature_off(f.stats200,14,3);split_feature_off(f.stats200_growth,15,3);}
        const unsigned bad9=publish_traits9(f.traits9);
        if(bad9&1)split_feature_off(f.traits9,19,3);
        log_event("modpack_installed",(f.stats200?1u:0u)|(f.stats200_growth?2u:0u)|(1u<<6),(f.traits9?1u:0u),0);   // bit 6: editor-only path
    }
#endif
    split_intercept_publish();   // 1EC890: only once the combat module is known not to have it
    if(ok && s.safety_ready && !split_publish_step(15,publish_link(s.safety),0))s.safety_ready=false;
    district_intercept::diag_line(s.intercept.published?"0,0,entry_hook_published\r\n":"0,0,entry_hook_not_published\r\n");
#endif
    if(!ok) {split_rollback();return false;}
    for(unsigned i=0;i<kCoreSteps;++i)if(!split_core_state[i] && !patch_journal::size(kSplitCoreRow+i).empty())split_core_state[i]=1;
    s.published=true;return true;
}
#ifndef SPLIT_COMBAT
// Activation registry (docs/MODULARIZATION_PLAN.md W4-0): the former split_activate statements, one row each, generated from
// development/module_registry.json. The helpers below are the rows that were more than one call.
#if !defined(NO_RUNTIME_LOG) && !defined(SPLIT_MODULE_FIXTURE)
static bool split_terrain_profile_init() {
    // Focused terrain CPU candidate: use the existing log switch, not broad AI/CPU profiling.
    terrain_profile::initialize(terrain_core_on() && diagnostic_logging && dev_group(),
        +[](const char *kind,unsigned a,unsigned b,unsigned c){log_event(kind,a,b,c);});
    return true;
}
#endif
#ifndef NO_RUNTIME_LOG
static bool split_terrain_diag_log() {
    // Report the hooks actually published at activation, not just the requested A/B/C bits.
    unsigned terrain_foam_active=0;
#ifdef SAN14_TERRAIN_FOAM_INCLUDED
    terrain_foam_active=terrain_foam::active()?1u:0u;
#endif
    log_event("terrain_diag_mode",mod_features.terrain_diag_mode,terrain_foam_active,
        terrain_render::hooks_active()?1u:0u);
    return true;
}
#endif
#if defined(SPLIT_BASE) && !defined(SPLIT_MODULE_FIXTURE)
// Last, so the trace chains over every published mod hook of both modules.
static bool split_ai_trace_wanted() {
#ifdef RUNTIME_COST_PROFILE
    return costprofile::on || mod_features.ai_trace;
#else
    return mod_features.ai_trace;
#endif
}
static void split_ai_trace_install() {
    // 2026-11-10: Layout registrations are deferred until the loader's final publish.
    // Flush them before diagnostic wrappers snapshot the slots; otherwise cost_profile
    // takes the domestic slots first and Layout refuses our own wrapper as OtherOwn.
    // This is the last module row, so all feature registrations are complete. The
    // loader's later publish is idempotent. Keep the duplicate-owner guard intact.
    if(HMODULE layout=GetModuleHandleW(L"SAN14_Layout.dll")) {
        auto publish=reinterpret_cast<PublishLayout>(GetProcAddress(layout,"SAN14LayoutPublish"));
        if(!publish)return;   // do not trace over an unpublished manager
        publish();
    }
#ifdef RUNTIME_COST_PROFILE
    if(costprofile::on)ai_trace::install(false,true); // [diagnostics] cost_profile: per-node cost of the original tree
    else ai_trace::install(false,false);
#else
    ai_trace::install(false,false);
#endif
}
#endif
#if defined(SPLIT_BASE) && !defined(SPLIT_COMBAT) && !defined(SPLIT_MODULE_FIXTURE)
// 리팩토링 1.5단계 (2026-12-14): feature packages join the core_services.h lists through SAN14_Host.dll (core_ext.h). Logged only when a
// package registered something: svc_ext(entries taken, entries refused).
#include "core_ext.h"
// 2단계 시범 (2026-12-14, PACKAGE_RULES 1.6): a moved table row registers its install on core.module (package_rows.h); this module
// offers core.runtime (its image, ModFeatures, log writer, patch journal, address table) only when one was taken. Logged only then:
// package_rows(taken, refused).
#include "package_rows.h"
#include <memory>
#include "package_entry.h"   // s56a: relay entries for Layout whitelist slots (core.runtime layout_entry)
#include "advisor_overlay_bridge.h"   // s63c: core.runtime bridge_cell (the overlay sets it, the report reads it)
#include "recruit_advice_bridge.h"   // hireadv1218: core.runtime bridge_cell (SAN14F_personnel.dll)
#include "adjacency_ramp_bridge.h"   // adjramp1226: core.runtime bridge_cell (SAN14F_adjacency.dll sets it, the 2B2A90 hook reads it)
#include "hire_title_bridge.h"   // hire1217: core.runtime bridge_cell (SAN14F_hire.dll sets it, the title row reads it)
#include "advisor_ambush_bridge.h"   // s62c: core.runtime bridge_cell (ambush sets it, the briefing reads it)
#include "person_list_tables.h"   // s57: core.runtime bridge_cell (traits9 sets it, the officer filter reads it)
namespace package_runtime {
#ifndef NO_RUNTIME_LOG
static void __cdecl log(const char *kind,unsigned army,unsigned value,unsigned hex) {log_event(kind,army,value,hex);}
#endif
static void __cdecl journal_note(unsigned kind,uint8_t *at,const void *before,const void *after) {
    patch_journal::note(static_cast<patch_journal::Kind>(kind),at,before,after);
}
// s62b (personnel): the journal row and the crash record's phase of the calling thread, the combat module's departure scope
static int __cdecl journal_scope(int row) {return patch_journal::set_scope(row);}
static const char **__cdecl phase_slot() {return &native_phase;}
static void __cdecl departure_scope(int delta) {if(split_combat_api)split_combat_api->departure_scope(delta);}
static const unsigned *__cdecl ga_table(unsigned *count) {return ga::table(count);}
static unsigned char (*__cdecl original_view())(const unsigned char *) {return ga::original_view;}
static void __cdecl view_miss(const unsigned char *at) {if(at && !ga::view_miss)ga::view_miss=at;}
#ifndef NO_RUNTIME_LOG
static void **__cdecl appear_slot() {return reinterpret_cast<void **>(&appear_probe::current);}   // the calling thread's cell
#endif
static void __cdecl appear_prefetch(uint8_t *state) {services::run_appear_prefetch(state);}   // s54b (appear-batch)
#ifndef NO_RUNTIME_LOG
// s54d (path-count; was split_path_count_install's arguments): the force-AI span profile and the calling thread's timed AI root.
static bool __cdecl progress_profile() {return progress_native_active && progress_native_profile;}
static bool __cdecl progress_scope() {return progress_sample!=nullptr;}
#endif
// s55a (package Layout registration): this module's Layout client, so a package's handles join this module's list and the row's journal.
static const void *__cdecl layout_api() {return layout_client::get();}
static int __cdecl layout_remember(int handle) {return layout_client::remember(handle);}
static unsigned __cdecl layout_mark() {return layout_client::current_mark();}
static void __cdecl layout_rollback(unsigned mark) {layout_client::rollback_to(mark);}
// s55a: named cells this module's kept code reads and a moved module sets (service_contracts.h core.runtime bridge_cell).
static void **__cdecl bridge_cell(const char *name) {
    if(!name)return nullptr;
    // s63c (SAN14F_advisor.dll): the report reads the overlay's table and the integrated patch gate, and sets its own table.
    if(!strcmp(name,"advisor_overlay.table"))return (void **)&advisor_overlay_bridge::overlay;
    if(!strcmp(name,"advisor_briefing.report"))return (void **)&advisor_report_bridge::report;
    if(!strcmp(name,"ic_gate.late"))return reinterpret_cast<void **>(const_cast<LONG *>(&ic_gate::late));
    // s63b: the editing screen reads the engine's table and sets its own.
    if(!strcmp(name,"terrain_edit.engine"))return (void **)&terrain_edit_bridge::engine;
    if(!strcmp(name,"terrain_edit.screen"))return (void **)&terrain_edit_bridge::screen;
    // s57 (SAN14F_modpack.dll, src/modpack_bridge.h). The last two are data, not function pointers: the caller knows the type.
    if(!strcmp(name,"duel_grid.hide"))return reinterpret_cast<void **>(&services::duel_grid.hide);
    if(!strcmp(name,"duel_grid.close"))return reinterpret_cast<void **>(&services::duel_grid.close);
    if(!strcmp(name,"duel_grid.note"))return reinterpret_cast<void **>(&services::duel_grid.note);
    if(!strcmp(name,"collab.bootstrap"))return reinterpret_cast<void **>(&services::collab_bootstrap);
    if(!strcmp(name,"person_list_tables.traits9"))return reinterpret_cast<void **>(&person_list_tables::traits9());
    if(!strcmp(name,"diplomacy_intel.phase_link"))return reinterpret_cast<void **>(&services::diplomacy_phase_link);   // s60a (SAN14F_info.dll)
    // s62c (SAN14F_tactics.dll): the ambush module sets the first three, the tooltips read the two flags.
    if(!strcmp(name,"combat.owner"))return reinterpret_cast<void **>(const_cast<LONG *>(&combat_standin::owner));   // indep1222-3
    if(!strcmp(name,"ambush.table"))return reinterpret_cast<void **>(&ambush_standin::table);
    if(!strcmp(name,"ambush.march"))return reinterpret_cast<void **>(&ambush_standin::march);
    if(!strcmp(name,"advisor_bridge.ambush"))return (void **)&advisor_bridge::ambush;
    if(!strcmp(name,"building_destruction.ticket_use"))return reinterpret_cast<void **>(&building_destruction::ticket_use);
    if(!strcmp(name,"building_destruction.ticket_ready"))return reinterpret_cast<void **>(&building_destruction::ticket_ready);
    if(!strcmp(name,"trait_hover.yield"))return reinterpret_cast<void **>(&trait_hover_yield);
    if(!strcmp(name,"collab.yield"))return reinterpret_cast<void **>(&modpack_yield_collab);
    if(!strcmp(name,"recruit_advice.frame"))return reinterpret_cast<void **>(&recruit_advice_bridge::frame);   // hireadv1218 (SAN14F_personnel.dll): 등용 조언
    if(!strcmp(name,"advisor_overlay.companion"))return (void **)&recruit_advice_bridge::companion;
    if(!strcmp(name,"adjacency_ramp.score"))return reinterpret_cast<void **>(&adjacency_ramp_bridge::score);   // adjramp1226
    if(!strcmp(name,"hire.title"))return (void **)&hire_title_bridge::window;   // hire1217 (SAN14F_hire.dll)
    if(!strcmp(name,"scenery_collect_live"))return reinterpret_cast<void **>(const_cast<LONG *>(&scenery_collect_live));
    return nullptr;
}
// s56a (speed-buttons): a whitelist slot's entry in this module, and this module's cost profile.
static void *__cdecl layout_entry(unsigned slot,void *replacement) {
    const LayoutRow *row=layout_client::row_for(slot);
    return package_entry::take(slot,row && (row->flags&LAYOUT_NEED_WHITELIST),replacement);
}
#ifdef RUNTIME_COST_PROFILE
static_assert(sizeof(costprofile::Scope)<=san14_cost_frame_size && alignof(costprofile::Scope)<=8,"San14CostProfileV1 frame");
static void *__cdecl cost_key(const char *name,unsigned kind) {return new costprofile::Key(name,static_cast<costprofile::ledger::Kind>(kind));}
static void __cdecl cost_enter(void *key,void *frame) {new(frame) costprofile::Scope(*static_cast<const costprofile::Key *>(key));}
static void __cdecl cost_retarget(void *frame,void *key) {static_cast<costprofile::Scope *>(frame)->retarget(*static_cast<const costprofile::Key *>(key));}
static void __cdecl cost_leave(void *frame) {static_cast<costprofile::Scope *>(frame)->~Scope();}
static void __cdecl cost_logic_day(int day) {costprofile::ledger::set_logic_day(day);}
static void __cdecl cost_crumb(const char *name,long direction,uintptr_t value) {costprofile::crumb(name,direction,value);}
#ifndef NO_RUNTIME_LOG
static const bool *const cost_call_trace=&costprofile::call_trace_enabled;
#else
static const bool *const cost_call_trace=nullptr;
#endif
static const San14CostProfileV1 cost={sizeof(San14CostProfileV1),&cost_key,&cost_enter,&cost_retarget,&cost_leave,&cost_logic_day,&cost_crumb,cost_call_trace};
#endif
// s56d (auto-commands): the shared window parts the moved 위임 windows use (service_contracts.h San14UiLinksV1, package_ui_links.h).
struct PadCall {   // the number pad keeps a copyable std::function: done and drop run once for the package whatever it copies
    void (__cdecl *done)(void *,bool,int);void (__cdecl *drop)(void *);void *ctx;
    PadCall(void (__cdecl *a)(void *,bool,int),void (__cdecl *b)(void *),void *c):done(a),drop(b),ctx(c) {}
    ~PadCall() {if(drop)drop(ctx);}
    PadCall(const PadCall &)=delete;PadCall &operator=(const PadCall &)=delete;
};
static void __cdecl link_toast(const wchar_t *text) {briefing_overlay::toast(text);}
static void __cdecl link_toast_for(const wchar_t *text,unsigned ms) {briefing_overlay::toast_for(text,ms);}   // s62c
static bool __cdecl link_brief_item(const wchar_t *text) {return advisor_briefing_stage::add_item(text);}
static bool __cdecl link_number_pad(int x,int y,int initial,int minimum,int maximum,void (__cdecl *done)(void *,bool,int),void (__cdecl *drop)(void *),void *ctx) {
    const auto call=std::make_shared<PadCall>(done,drop,ctx);
    return unified_dialogs::number_pad_at(x,y,initial,minimum,maximum,[call](bool ok,int value) {if(call->done)call->done(call->ctx,ok,value);});
}
static void __cdecl link_field_publish(int slot,const int *rect,const wchar_t *text,const wchar_t *hint,bool focus,uint8_t *watch,uint8_t *owner) {
    if(slot>=0 && slot<::drawn_field::kSlots)::drawn_field::publish(slot,rect,text,hint,focus,watch,owner);
}
static void __cdecl link_field_clear(int slot) {if(slot>=0 && slot<::drawn_field::kSlots)::drawn_field::clear(slot);}
static void __cdecl link_delegate_panel(bool (*gate)(),bool (*input)(HWND,UINT,WPARAM,LPARAM)) {services::delegate_panel={gate,&::drawn_field::draw,input};}
static const San14UiLinksV1 ui_links={sizeof(San14UiLinksV1),&briefing_overlay::available,&link_toast,&briefing_overlay::hold_input,
    &briefing_overlay::hold_input_mode,&briefing_overlay::hold_keys,&briefing_overlay::hold_keys_by,&link_brief_item,&link_number_pad,
    &link_field_publish,&link_field_clear,&::drawn_field::active,&link_delegate_panel,&link_toast_for};
static void take(const San14HostApiV1 *api) {
    San14CoreRuntimeV1 &r=package_rows::runtime;
    r.ui_links=&ui_links;
    r.size=sizeof(r);r.image=image;r.features=&mod_features;r.features_size=sizeof(mod_features);
#ifndef NO_RUNTIME_LOG
    r.log=&log;package_rows::log=&log;
    r.diagnostic_flag=&diagnostic_logging;r.log_day_cell=&log_day;r.appear_slot=&appear_slot;   // s52a (name-lookup)
#endif
    r.journal_note=&journal_note;r.ga_table=&ga_table;r.original_view=&original_view;r.view_miss=&view_miss;
    r.appear_prefetch=&appear_prefetch;
    r.leg_sink=nullptr;   // retired by report1222-3 (the route display owns the route editor site)
#ifndef NO_RUNTIME_LOG
    r.progress_profile=&progress_profile;r.progress_scope=&progress_scope;   // s54d (path-count)
#endif
    r.layout_api=&layout_api;r.layout_remember=&layout_remember;r.layout_mark=&layout_mark;r.layout_rollback=&layout_rollback;   // s55a
    r.bridge_cell=&bridge_cell;
    r.enabled_flag=&enabled;r.original_byte=&patch_journal::original_byte;r.layout_entry=&layout_entry;   // s56a
    r.journal_scope=&journal_scope;r.phase_slot=&phase_slot;r.departure_scope=&departure_scope;   // s62b
#ifdef RUNTIME_COST_PROFILE
    r.cost=&cost;
#endif
    const unsigned taken=package_rows::take(api);
    if(taken || package_rows::refused)log_event("package_rows",taken,package_rows::refused,package_rows::provided?1u:0u);
}
}
#include "core_ext_save.h"   // s56c: core.save_plugin entries join merit_sidecars
#define MODULE_SUBSCRIBE_PACKAGES() do {const core_ext::Taken taken=core_ext::take_all(host_services::host()); \
    const core_ext_save::Taken saves=core_ext_save::take(host_services::host(),merit_sidecars); \
    const unsigned ext_taken=core_ext::taken(taken)+saves.taken,ext_refused=taken.refused+saves.refused; \
    if(ext_taken || ext_refused)log_event("svc_ext",ext_taken,ext_refused,0); \
    for(unsigned i=0;i<taken.overlay;++i)log_event("overlay_sub",core_ext::overlay_slot[i]->order,core_ext::overlay_slot[i]->gate_order,0); \
    package_runtime::take(host_services::host());} while(0)
#endif
#if defined(SPLIT_BASE) && !defined(SPLIT_MODULE_FIXTURE)   // as its caller, the advisor_briefing row
static int split_layout_unhook(int);static int split_layout_rehook(int);
// 등용 조언 goes with the report also when the report's own row is refused after the core steps are in (hireadv1218-20): its hooks are taken
// out through their journal row as the mod window does it.
[[maybe_unused]] static void split_recruit_follows() {
    if(!mod_features.recruit || mod_features.advisor_briefing)return;
    split_disable(mod_features.recruit,8);
    unsigned char &st=split_core_state[kCoreRecruit];bool ok=true;
    if(st==1) {
        ok=patch_journal::replay(kSplitCoreRow+kCoreRecruit,false,&split_layout_unhook,&split_layout_rehook).ok;
        if(ok)st=2;
    }
    log_event("recruit_follows_report",st,ok?1u:0u,0);
}
#endif
#include "module_table_convenience.inl"
// 2026-11-18 (ic_gate.h): rows whose patch sites lie inside the integrated patch IC's start-up check ranges
// (path_fast/path_count 184D60, 1857B5; ccz_bands four entries). With IC installed they run from the late worker,
// in table order (path_count reads path_fast::active).
static bool split_ic_late_row(const char *name) {
    // compat1210: duel_multi's 44DF40 lies in IC 6번 진행 배속's start check (IC table 0xa3150 #0, 44DEE0+0x9C4).
    // compat1210c: ai_trace (also [diagnostics] cost_profile) swaps the 13 AI node slots that the combat publish guards; with IC the
    // combat publish waits for the IC check, so the trace must come after it (local534: combat_installed 0 under cost_profile=1).
    // refactor1214-61: face_timing (cost_profile measurement) wraps CALLs inside ranges IC compares at start; after that check nobody
    // compares them, so a measured run with 통합패치 needs no ini change any more.
    return !strcmp(name,"path_fast") || !strcmp(name,"path_count") || !strcmp(name,"ccz_bands") || !strcmp(name,"duel_multi") ||
           !strcmp(name,"ai_trace") || !strcmp(name,"face_timing");
}
// compat1210: rows that must install after a detected R1 module wrote its own hook on a shared site (they wait inside install()).
static bool split_foreign_late_row(const char *name) {
    return !strcmp(name,"duel_multi") && compat_gallery::fps120_on();
}
static bool split_late_rows;   // split_run_modules deferred at least one row (it ran, so the module is published)
static bool split_row_deferred[sizeof(kModules)/sizeof(kModules[0])];
// compat1211-21: 0 never installed, 1 hooked, 2 taken out by the mod window (patch_journal replay), 3 install failed (never again)
static unsigned char split_row_state[sizeof(kModules)/sizeof(kModules[0])];
// One row's install inside its journal scope (patch_journal.h): the writes it makes can be replayed off / on later.
static bool split_install_row(unsigned row) {
    const auto &m=kModules[row];
    bool ok;
    {patch_journal::Scope scope(row);ok=m.install();}
    split_row_state[row]=ok?1:3;
    if(!ok) {start_state::add("feature %s refused",m.name);patch_journal::drop(row);m.refused();}
    return ok;
}
[[maybe_unused]] static DWORD WINAPI split_foreign_late_worker(LPVOID);
// Runs every wanted row in table order; a row whose install returns false takes its own refusal path (feature_off / split_disable).
static void split_run_modules() {
#ifndef NO_RUNTIME_LOG
    unsigned table_hash=kModuleHashSeed,run_hash=table_hash,ran=0;
    for(const auto &m:kModules)table_hash=module_name_hash(m.name,table_hash);
#else
    const unsigned table_hash=0,run_hash=0,ran=0;   // the log call below is discarded in release builds
#endif
    for(const auto &m:kModules) {
        if(!m.wanted())continue;
        const unsigned row=static_cast<unsigned>(&m-kModules);
        if(ic_gate::pending() && split_ic_late_row(m.name)) {split_late_rows=true;split_row_deferred[row]=true;log_event("ic_gate_row_deferred",row,0,0);continue;}
        if(split_foreign_late_row(m.name)) {split_late_rows=true;split_row_deferred[row]=true;log_event("compat_row_deferred",row,0,0);continue;}
#ifndef NO_RUNTIME_LOG
        ++ran;run_hash=module_name_hash(m.name,run_hash);
#endif
        split_install_row(row);
    }
    // feature_order: hash of the compiled table, rows | ran<<16, hash of the rows that ran (compare with tests/module_registry_fixture.cpp).
    log_event("feature_order",table_hash,static_cast<unsigned>(sizeof(kModules)/sizeof(kModules[0]))|(ran<<16),run_hash);
#if !defined(SPLIT_MODULE_FIXTURE)
    // IC on: the IC late worker runs the deferred rows after the IC check. IC off: compat rows get their own worker.
    if(split_late_rows && !ic_gate::pending()) {
        HANDLE t=CreateThread(nullptr,0,&split_foreign_late_worker,nullptr,0,nullptr);
        if(t)CloseHandle(t);
        else log_event("compat_late_worker_failed",GetLastError(),0,0);
    }
#endif
}
// The rows split_run_modules left to the IC late worker (native_adapter.cpp).
[[maybe_unused]] static void split_run_late_modules() {
    if(!split_late_rows)return;
    split_late_rows=false;
    for(const auto &m:kModules) {
        const unsigned row=static_cast<unsigned>(&m-kModules);
        if(!split_row_deferred[row] || !m.wanted())continue;
        split_row_deferred[row]=false;
        const bool ok=split_install_row(row);
        log_event("ic_gate_row_late",row,ok?1u:0u,0);
    }
#if defined(SPLIT_BASE) && !defined(SPLIT_MODULE_FIXTURE) && !defined(SPLIT_COMBAT)
    layout_residue::start();   // a late row may have been refused: scan again (each record is restored at most once)
    settings_live::narrow();
#endif
}
[[maybe_unused]] static DWORD WINAPI split_foreign_late_worker(LPVOID) {split_run_late_modules();return 0;}
#if defined(SPLIT_BASE) && !defined(SPLIT_MODULE_FIXTURE) && !defined(SPLIT_COMBAT)
// compat1211-21 (user 2026-12-11 「기존코드를 고쳐서라도 실시간으로 훅을 걸고 끄는 방법을 찾아줘」, docs/SETTINGS_LIVE.md 2-2): the rows whose
// hooks the title-screen mod window takes out and puts back in the running game. A row qualifies when every game-code write of its
// install goes through the journaled writers (native_patch_core.inl, Layout registrations), nothing publishes later from another
// thread, it hosts no service of other rows, and switching it at the title leaves no state behind (tests/verify_settings_live.py
// checks the hook map). A row that was off at start installs here the first time (address gates + its original-byte guard first);
// after that, off / on replay its journal. guard: the start check of split_feature_guards that is not inside the row's install.
// host: the row that hosts a service this row subscribes to (map_tick lives in fast_menu, installed at start only when a subscriber
// or fast_menu was on): without it the row waits for the next launch.
// guard: the row's start check outside its install (split_feature_guards), judged once before the first publish for every row,
//   whatever its switch (split_live_judge): a late install uses that verdict, because by then this module's and other modules' hooks
//   sit in the checked code (local548: speed_buttons was refused by duel_multi's CALL). nullptr = none.
// host: the row that hosts a service this row subscribes to (map_tick lives in fast_menu, installed at start only when a subscriber
//   or fast_menu was on): without it the row waits for the next launch. A host that is itself a live row is switched on first.
// group (compat1211-24): rows one key switches together ([groups] performance = every lag-removal row); a key's row may name it.
// before: run before a late install (the Present overlay a row draws in; idempotent). after: run after every sync that left the row
//   matching its switches (ccz_combat hands its two switches to SAN14_CCZ.dll again; ambush brings building_destruction along, whose
//   CALL carries the destruction ticket).
// bridge: no game write by design (ambush hands callbacks to the briefing and sortie bridges, which read its switch): installed once,
//   afterwards only the switch moves. settled: false after the install = a worker thread still writes later (a peer mod's wait), so
//   the row cannot be taken out until the next launch.
// any_key: the install writes the same hooks whichever of its keys is on (ccz_combat: one CALL, SAN14_CCZ.dll reads both switches).
// keep: installed when wanted, never taken out (fast_menu: the map_tick host of route_display / lord_change; its skip reads the switch).
struct SplitLiveRow {const char *name;bool (*guard)();const char *host;const char *group;void (*before)();void (*after)();bool bridge;
                     bool (*settled)();bool any_key;bool keep;};
namespace unified_overlay {void install();}
static void split_live_overlay() {unified_overlay::install();}   // rows drawing in the Present overlay (idempotent)
static bool split_live_diplomacy_guard() {return diplomacy_intel_guards_match();}
static bool split_live_area_guard() {return area_index_guards_match();}
static bool split_live_path_guard() {return path_fast_guards_match();}
namespace ccz_combat {void reconfigure();}
static void split_live_ccz_combat() {ccz_combat::reconfigure();}
static bool split_live_bands_settled() {return !compat_gallery::field3d_on();}
// compat1212-09: the briefing HUD pointers (kPointerHud) go in at start only with the switch on and stay outside the row's journal, so
// the row switches only when it started on (judged before the first publish): off -> on after an off start = next launch.
static bool split_live_briefing_guard() {return mod_features.advisor_briefing && advisor_briefing_stage::guards_match();}
static bool split_live_briefing_settled() {return advisor_briefing_stage::settled();}
static bool split_live_sync(const char *name);
static void split_live_ticket() {split_live_sync("building_destruction");}
#ifdef SPLIT_MODPACK
static bool split_live_deaths_guard() {return battle_deaths_guards_ok();}
static bool split_live_deaths_settled() {return !InterlockedCompareExchange(&battle_deaths::waiting,0,0);}
#endif
static const SplitLiveRow kSplitLiveRows[]={
    {"speed_buttons",nullptr,nullptr,nullptr,nullptr,nullptr,false,nullptr},
    {"occupy_fast",nullptr,nullptr,nullptr,nullptr,nullptr,false,nullptr},
    {"caravan_stay",nullptr,nullptr,nullptr,nullptr,nullptr,false,nullptr},
    {"adjacency_ramp",nullptr,nullptr,nullptr,nullptr,nullptr,false,nullptr},   // adjramp1226: its save file is read again at each load
    {"hire",nullptr,nullptr,nullptr,nullptr,nullptr,false,nullptr},   // the title row itself comes or goes when the title screen is built again
    {"stat_exp",nullptr,nullptr,nullptr,nullptr,nullptr,false,nullptr},
    {"dispatch_days",nullptr,nullptr,nullptr,nullptr,nullptr,false,nullptr},
    {"route_display",nullptr,"fast_menu",nullptr,&split_live_overlay,nullptr,false,nullptr,true},   // also officer_ui.move_estimate (the days hook)
    {"encircle",nullptr,"fast_menu",nullptr,&split_live_overlay,nullptr,false,nullptr},
    {"group_board",nullptr,"fast_menu",nullptr,&split_live_overlay,nullptr,false,nullptr},
    {"lord_change",nullptr,"fast_menu",nullptr,nullptr,nullptr,false,nullptr},
    {"officer_filter",nullptr,nullptr,nullptr,nullptr,nullptr,false,nullptr},
    {"region_officers",nullptr,nullptr,nullptr,nullptr,nullptr,false,nullptr},
    {"damage_preview",nullptr,nullptr,nullptr,nullptr,nullptr,false,nullptr},
    {"diplomacy_intel",&split_live_diplomacy_guard,nullptr,nullptr,nullptr,nullptr,false,nullptr},
    {"building_destruction",nullptr,nullptr,nullptr,nullptr,nullptr,false,nullptr},
    // compat1211-24 (user 2026-12-11 「아직 다음 실행부터 적용되는 것 -> 이것들도 내생각엔 분명 시작메뉴에서 고칠 수 있을거같은데」 -> 「진행」)
    {"duel_multi",nullptr,nullptr,nullptr,&split_live_overlay,nullptr,false,nullptr},
    {"mediation_plus",nullptr,nullptr,nullptr,nullptr,nullptr,false,nullptr},
    {"drag_learn",nullptr,nullptr,nullptr,nullptr,nullptr,false,nullptr},
    {"tactic_priority",nullptr,nullptr,nullptr,nullptr,nullptr,false,nullptr},
    {"auto_commands",nullptr,nullptr,nullptr,nullptr,nullptr,false,nullptr},
    // compat1212-09 (user 2026-12-12 「군사 열흘보고랑 모드 전투 지휘만 바꾸면 되겠는데」): 군사의 열흘 보고 (its overlay draws in Present).
    // Its children follow the parent rule: 군사 제안 (ambush, a bridge reading its switch) goes off with it; 지형 변경 is next-launch and
    // keeps its start value (its entry button lives in the briefing window, which is gone while the row is out).
    {"advisor_briefing",&split_live_briefing_guard,nullptr,nullptr,&split_live_overlay,nullptr,false,&split_live_briefing_settled},
    {"ambush",nullptr,"tactic_priority",nullptr,nullptr,&split_live_ticket,true,nullptr},
    {"ccz_bands",nullptr,nullptr,nullptr,&split_live_overlay,nullptr,false,&split_live_bands_settled},
    {"ccz_combat",nullptr,nullptr,nullptr,nullptr,&split_live_ccz_combat,false,nullptr,true},
#ifdef SPLIT_MODPACK
    {"battle_deaths",&split_live_deaths_guard,nullptr,nullptr,nullptr,nullptr,false,&split_live_deaths_settled},
#endif
    {"fast_menu",nullptr,nullptr,"performance",nullptr,nullptr,false,nullptr,false,true},
    {"area_index",&split_live_area_guard,nullptr,"performance",nullptr,nullptr,false,nullptr},
    {"path_fast",&split_live_path_guard,nullptr,"performance",nullptr,nullptr,false,nullptr},
    {"appear_batch",nullptr,nullptr,"performance",nullptr,nullptr,false,nullptr},
    {"rank_fast",nullptr,nullptr,"performance",nullptr,nullptr,false,nullptr},
    {"face_keep",nullptr,nullptr,"performance",nullptr,nullptr,false,nullptr},
    {"strategy_chain",nullptr,nullptr,"performance",nullptr,nullptr,false,nullptr},
};
static const unsigned kSplitLiveCount=static_cast<unsigned>(sizeof(kSplitLiveRows)/sizeof(kSplitLiveRows[0]));
static ModFeatures split_live_with[kSplitLiveCount];   // switches when the row installed: a key of a shared row that was off then has no hooks
static signed char split_live_verdict[kSplitLiveCount];   // start guard: 0 not judged yet, 1 match, -1 refused
static int split_live_index(const char *name) {
    for(unsigned i=0;i<kSplitLiveCount;++i)if(!strcmp(kSplitLiveRows[i].name,name))return static_cast<int>(i);
    return -1;
}
static void split_live_refuse(const char *name) {const int i=split_live_index(name);if(i>=0)split_live_verdict[i]=-1;}
static int split_module_row(const char *name) {
    for(const auto &m:kModules)if(!strcmp(m.name,name))return static_cast<int>(&m-kModules);
    return -1;
}
static bool split_core_guards_match(unsigned idx);
// Before the first publish (split_feature_guards): every row's start guard on the untouched game code, its switch on or off.
static void split_live_judge() {
    static bool judged;
    if(judged)return;
    judged=true;
    unsigned refused=0;
    for(unsigned i=0;i<kSplitLiveCount;++i) {
        const bool ok=!kSplitLiveRows[i].guard || kSplitLiveRows[i].guard();
        split_live_verdict[i]=ok?1:-1;
        if(!ok)refused|=1u<<(i&31);
    }
    unsigned core=0;
    for(unsigned i=0;i<kCoreSteps;++i) {split_core_verdict[i]=split_core_guards_match(i)?1:-1;if(split_core_verdict[i]<0)core|=1u<<i;}
    log_event("settings_live_judge",kSplitLiveCount,refused,core);
}
// compat1212-01: a hook an earlier take-out left STUCK answers INACTIVE (-2) on the next try, yet it is still in its slot - not "off"
// (local552: the second try turned core step 10 to state 2 while 1349E98 / 134F918 stayed hooked).
static int split_layout_unhook(int handle) {
    const San14LayoutApiV1 *api=layout_client::get();
    if(!api)return -1;
    const int r=api->unhook(handle);
    if(r==LAYOUT_UNHOOK_INACTIVE && api->hook_state && api->hook_state(handle)==LAYOUT_STATE_STUCK)return LAYOUT_UNHOOK_STUCK;
    return r;
}
static int split_layout_rehook(int handle) {auto rehook=layout_client::rehook_api();return rehook?rehook(handle):-1;}
// ---- compat1211-24 core bundle (split_publish steps, journal rows kSplitCoreRow+step) ----
// Live: recruit, recruit_ai, awards, awards_ai, loyalty, domestic (+domestic_free), population, injury (compat1211-25: the two slots
// corps_domestic shares have their own rows), merit (its own links; the save part stays), battle_rules (core 0/1 + the expert links).
static_assert(sizeof(kModules)/sizeof(kModules[0])<kSplitCoreRow && kSplitCoreRow+kCoreSteps<=patch_journal::kRows,"core journal rows");
static bool split_core_guards_match(unsigned idx) {   // the guards split_feature_guards applies to that step
    if(const unsigned part=split_core_part(idx))return personnel_stage::guards(part);
    switch(idx) {
    case 0:return !ga::mcmp(image,GA_16AEF4,0,kPairCallBytes,5);
    case 1:return !ga::mcmp(image,GA_2B2A90,0,kAdjacencyEntryBytes,5);
    case 2:return !ga::mcmp(image,GA_297070,0,kDomesticTickEntryBytes,5);
    case kCoreLoyalty:return loyalty_guards_match();
    case kCoreMerit:return merit_stage::guards();
    case kCoreExpert:return expert_guards_match();
    }
    return false;
}
static bool split_core_want(unsigned idx) {
    const auto &f=mod_features;
    if(idx<6)return split_core_enabled(idx);   // a core link stays while any switch riding it is on (2 = every domestic tick subscriber)
    switch(idx) {
    case kCoreRecruit:return f.recruit;
    case kCoreRecruitAi:return f.recruit_ai;
    case kCoreAwards:return f.awards;   // needs save_ready: split_core_ready holds the key without it
    case kCoreLoyalty:return f.loyalty;
    case kCoreDomesticSlots:return f.domestic;
    case kCoreInjury:return f.injury;
    case kCoreHerbal:return f.injury_herbal || f.ai_policy_cap;
    case kCoreSearchSlot:return f.injury || split_corps_search;
    case kCoreCandidateSlot:return f.injury || split_corps_candidate;
    case kCoreMerit:return f.merit;
    case kCoreExpert:return f.battle_rules;
    }
    return false;
}
// A step that was off at start: its guard again on the code as it is now (this DLL's own hooks read as the bytes they replaced), its
// prepare as split_prepare does it, its publish inside its journal row. A refusal takes back whatever it wrote.
static bool split_core_late(unsigned idx) {
    auto &s=split_install;Obj r=s.relay;
    const unsigned row=kSplitCoreRow+idx;
    ga::original_view=&patch_journal::original_byte;ga::view_miss=nullptr;
    bool ok=split_core_guards_match(idx);
    const unsigned char numeric[]={0x48,0x89,0xD0,0x90},text[]={0x90,0x90,0x90};
    const unsigned part=split_core_part(idx);   // s62b: a step of the personnel stage (its stubs on its own page)
    if(ok && part) {
        // population: the [compat] choice; a peer that keeps it keeps it (as split_feature_guards does at start). awards ride the save host.
        ok=(idx!=5 || !layout_client::yield_to_peer("population",GA(GA_304D70))) && (idx!=kCoreAwards || s.save_ready) && personnel_stage::prepare(part);
    } else if(ok)switch(idx) {   // the core link stubs were written at start for every link
    case 0:ok=prepare_link(s.core[0],GA(GA_16AEF4),0xE8,r);break;
    case 1:ok=prepare_link(s.core[1],GA(GA_2B2A90),0xE9,r+32);break;
    case 2:ok=prepare_link(s.core[2],GA(GA_297070),0xE9,r+160);break;
    case kCoreLoyalty:ok=prepare_bytes(s.loyalty[0],GA(GA_34CB96),numeric,4) && prepare_bytes(s.loyalty[1],GA(GA_35EF25),text,3);break;
    case kCoreMerit:ok=s.save_ready && merit_stage::prepare();break;   // its own stub page; the save host went in at start with save_ready
    case kCoreExpert:   // its own relay page (prepare_expert allocates it and makes it execute-read)
        range_rules::wedge_yield=layout_client::yield_to_peer("range_wedge",GA(GA_2C9080));
        ok=!s.expert.relay && prepare_expert(s.expert);
        break;
    default:break;
    }
    ga::original_view=nullptr;
    if(ok) {
        patch_journal::Scope scope(row);
        if(part)ok=personnel_stage::publish(part);
        else switch(idx) {
        case 0:case 1:case 2:ok=publish_link(s.core[idx]);break;
        case kCoreMerit:ok=merit_stage::publish(false);break;
        case kCoreExpert:
            ok=publish_expert(s.expert) && !s.expert.power_late;
            if(ok)log_event("expert_links_installed",expert_call_count,static_cast<unsigned>(sizeof(expert_pointers)/sizeof(expert_pointers[0])),1);
            break;
        case kCoreLoyalty:ok=publish_link(s.loyalty[0]) && publish_link(s.loyalty[1]);break;
        default:ok=false;break;
        }
    }
    log_event("settings_live_core_late",idx,ok?1u:0u,ga::view_miss?static_cast<unsigned>(ga::view_miss-image):0u);
    if(ok && !patch_journal::size(row).empty())return true;
    patch_journal::replay(row,false,&split_layout_unhook,&split_layout_rehook);patch_journal::drop(row);
    return false;
}
// Every core step follows its switches: taken out first (feature steps before the links they ride), then put in / installed (links first).
// true = every step of the named key matches now (another key's failed step does not hold this one back).
struct SplitCoreLive;
static bool split_core_sync(const SplitCoreLive &c);
static bool split_core_sync_steps(bool step_ok[kCoreSteps]) {
    for(unsigned i=0;i<kCoreSteps;++i)step_ok[i]=true;
    if(!InterlockedCompareExchange(&enabled,0,0) || !split_install.published) {for(unsigned i=0;i<kCoreSteps;++i)step_ok[i]=false;return false;}
    bool all=true;
    for(unsigned pass=0;pass<2;++pass)
        for(unsigned k=0;k<kCoreSteps;++k) {
            const unsigned idx=pass==0?kCoreSteps-1-k:k;
            const bool want=split_core_want(idx);
            unsigned char &st=split_core_state[idx];
            if(want==(st==1) || want!=(pass==1))continue;
            const unsigned row=kSplitCoreRow+idx;
            bool ok=false;unsigned why=0;
            if(st==3)why=6;
            else if(patch_journal::spoiled[row])why=6;
            else if(st==0) {
                if(split_core_verdict[idx]<0)why=2;
                else if(split_core_late(idx)) {st=1;ok=true;}
                else {st=3;why=3;}
            } else {
                const patch_journal::Replay rp=patch_journal::replay(row,want,&split_layout_unhook,&split_layout_rehook);
                ok=rp.ok;
                if(ok)st=want?1:2;else why=want?4:5;
                if(ok && idx==kCoreMerit && !want)merit_stage::scroll_stop();   // the biography wheel hook goes with the merit window hooks
            }
            const patch_journal::Size z=patch_journal::size(row);
            // army = step | state<<8 | why<<12 (2 start guard, 3 late install refused, 4 put back failed, 5 take out failed, 6 failed step)
            log_event("settings_live_core",idx|(static_cast<unsigned>(st)<<8)|(why<<12),z.code|(z.rel<<8)|(z.pointer<<16),z.layout);
            if(why)compat_report::add_text(L"모드 창 바로 적용",kSplitCoreRow+idx,
                why==2?L"시작 원본 검사에서 거부된 기능이라 다음 실행":why==3?L"늦은 설치 거부(로그 settings_live_core), 다음 실행":L"훅을 다시 쓰지 못해 그대로 둠",
                L"공용 묶음",false);
            if(!ok) {all=false;step_ok[idx]=false;}
        }
    return all;
}
struct SplitCoreLive {const char *name;unsigned char steps[6];unsigned char count;};
static bool split_core_sync(const SplitCoreLive &c) {
    bool step_ok[kCoreSteps];
    split_core_sync_steps(step_ok);
    for(unsigned k=0;k<c.count;++k)if(!step_ok[c.steps[k]])return false;
    return true;
}
static const SplitCoreLive kCoreLiveRows[]={
    {"recruit",{kCoreRecruit},1},{"recruit_ai",{kCoreRecruitAi},1},{"awards",{kCoreAwards,2},2},{"awards_ai",{2,kCoreAwards},2},
    {"loyalty",{kCoreLoyalty},1},{"domestic",{2,3,4,kCoreDomesticSlots},4},{"population",{5},1},
    {"injury",{kCoreInjury,kCoreHerbal,kCoreSearchSlot,kCoreCandidateSlot,2},5},
    {"merit",{kCoreMerit},1},{"battle_rules",{0,1,kCoreExpert},3},   // compat1211-25
};
static const SplitCoreLive *split_core_row(const char *name) {
    for(const auto &c:kCoreLiveRows)if(!strcmp(c.name,name))return &c;
    return nullptr;
}
// Ready: the module published with its relay page, and every step of the key can still switch (awards_ai needs the warehouse guards).
static bool split_core_ready(const SplitCoreLive &c) {
    const auto &s=split_install;
    if(!InterlockedCompareExchange(&enabled,0,0) || !s.published || !s.relay || !s.count || !layout_client::rehook_api())return false;
    if(!strcmp(c.name,"awards") && !s.save_ready)return false;   // the warehouse rides the save host
    // compat1211-25: merit needs the save host (its bonds are a sidecar); neither switches while (or after) a 통합패치 late worker held one of its parts.
    if(!strcmp(c.name,"merit") && (!merit_stage::there() || !s.save_ready || split_merit_late_used || ic_gate::pending()))return false;
    if(!strcmp(c.name,"battle_rules") && (split_expert_late_used || compat_gallery::field3d_on()))return false;
    for(unsigned k=0;k<c.count;++k) {
        const unsigned idx=c.steps[k];
        if(patch_journal::spoiled[kSplitCoreRow+idx] || split_core_verdict[idx]<0)return false;
        if(split_core_state[idx]==3 && !(idx==kCoreAwards && !strcmp(c.name,"awards_ai")))return false;
    }
    return true;
}
static bool split_live_row_ready(unsigned i,bool ModFeatures::*field,int depth);
// A host row: installed (state 1), or a live row that can switch on first.
static bool split_live_host_ready(const char *host,int depth) {
    const int h=split_module_row(host);
    if(h<0)return false;
    if(split_row_state[h]==1)return true;
    const int hi=split_live_index(host);
    return hi>=0 && depth<3 && split_live_row_ready(static_cast<unsigned>(hi),nullptr,depth+1);
}
static bool split_live_row_ready(unsigned i,bool ModFeatures::*field,int depth) {
    const int row=split_module_row(kSplitLiveRows[i].name);
    if(row<0 || patch_journal::spoiled[row] || split_row_state[row]==3 || !layout_client::rehook_api())return false;
    if(split_row_state[row]==0 && split_live_verdict[i]<0)return false;
    if(const char *host=kSplitLiveRows[i].host)if(!split_live_host_ready(host,depth))return false;
    return !field || split_row_state[row]==0 || kSplitLiveRows[i].bridge || kSplitLiveRows[i].any_key || split_live_with[i].*field;
}
// settings_live::row_ready: may this key of the row (or of every row of the group) change now?
// compat1211-25: the combat module's live keys (row "combat", and its condition-29 CALL for "ambush"). Its apply runs first
// (settings_live::pre_apply), so its answer is final; this module follows it. No combat module (groups.combat = 0) = next launch.
static const SplitCombatLive *split_combat_live;
static const ModFeatures *split_combat_features() {
    const SplitCombatLive *l=split_combat_live;
    return l?static_cast<const ModFeatures *>(l->features()):nullptr;
}
static void split_combat_pre_apply(LONG generation) {if(const SplitCombatLive *l=split_combat_live)l->apply(generation);}
static bool split_combat_ready(bool ModFeatures::*field) {
    const SplitCombatLive *l=split_combat_live;
    if(!l || !field)return false;
    for(unsigned i=0;i<settings_live::kLiveCount;++i)if(settings_live::kLive[i].field==field)return l->ready(i);
    return false;
}
// After the switches: every "combat" key (and its riding values) as the combat module has it now.
static bool split_combat_mirror() {
    const ModFeatures *cf=split_combat_features();
    if(!cf)return false;
    for(unsigned i=0;i<settings_live::kLiveCount;++i) {
        const settings_live::Key &k=settings_live::kLive[i];
        if(!k.row || strcmp(k.row,"combat"))continue;
        if(cf->*k.field!=mod_features.*k.field) {log_event("settings_live_combat_mirror",i,cf->*k.field?1u:0u,0);settings_live::put(k,cf->*k.field);}
        if(k.also)k.also(mod_features,*cf);
    }
    return true;
}
// compat1211-27: node slots the diagnostic cost profile wrapped lead to the trace's next cell (patch_journal::cell), in both modules.
static unsigned char *__cdecl split_trace_cell(unsigned char *slot) {return ai_trace::chain_cell(slot);}
static void split_trace_hold(bool out) {ai_trace::hold(out);}   // compat1212-01: settings_live::step_aside
static void split_combat_disconnect() {settings_live::pre_apply=nullptr;split_combat_live=nullptr;}   // its late publish was refused
static void split_combat_connect() {
    if(combat_standin::owned_by()==combat_standin::kOurs)return;   // loaded but refused: its keys change nothing in this run
    const auto combat_link=host_links::combat_fn(&San14CombatLinksV1::live);   // combat.links (stage 4.7)
    const SplitCombatLive *l=combat_link.fn?combat_link.fn():nullptr;
    const bool ok=l && l->size==sizeof(SplitCombatLive) && l->features_size==sizeof(ModFeatures) && l->apply && l->features && l->ready && l->verify &&
        l->set_cell;
    if(ok) {split_combat_live=l;settings_live::pre_apply=&split_combat_pre_apply;l->set_cell(&split_trace_cell);}
    log_event("settings_live_combat_link",ok?1u:0u,combat_link.loaded?1u:0u,combat_link.fn?1u:0u);
}
static bool split_live_ready(const char *name,bool ModFeatures::*field) {
    if(!strcmp(name,"combat"))return split_combat_ready(field);
    if(!strcmp(name,"editor_reads"))return true;   // map1224-57: nothing to install, the scenario editor reads the key itself
    if(const SplitCoreLive *c=split_core_row(name))return split_core_ready(*c);
    bool any=false;
    for(unsigned i=0;i<kSplitLiveCount;++i) {
        const SplitLiveRow &r=kSplitLiveRows[i];
        if(strcmp(r.name,name) && !(r.group && !strcmp(r.group,name)))continue;
        any=true;
        if(!split_live_row_ready(i,r.group && !strcmp(r.group,name)?nullptr:field,0))return false;
    }
    // compat1211-25: ambush also moves the combat module's condition-29 CALL (when that module is loaded)
    if(any && !strcmp(name,"ambush")) {   // compat1212-09: 군사 제안 lives in the briefing; it moves only while its parent row is in or can switch
        const int b=split_module_row("advisor_briefing"),bi=split_live_index("advisor_briefing");
        if(!(b>=0 && split_row_state[b]==1) && !(bi>=0 && split_live_row_ready(static_cast<unsigned>(bi),nullptr,0)))return false;
    }
    return any && (strcmp(name,"ambush") || !split_combat_live || split_combat_ready(field));
}
// One row: its hooks follow its wanted() after the new switches; true = they match now.
static bool split_live_sync_row(unsigned i,int depth) {
    const SplitLiveRow &lr=kSplitLiveRows[i];
    const int row=split_module_row(lr.name);
    if(row<0)return false;
    const auto &m=kModules[row];
    unsigned char &s=split_row_state[row];
    const bool want=m.wanted();
    const int host=lr.host && depth<3?split_live_index(lr.host):-1;
    if(want && host>=0 && !split_live_sync_row(static_cast<unsigned>(host),depth+1))return false;   // the host first (ambush: tactic_priority)
    struct HostAfter {int h,d;bool w;~HostAfter() {if(h>=0 && !w)split_live_sync_row(static_cast<unsigned>(h),d+1);}} host_after{host,depth,want};
    if(want==(s==1) || (!want && lr.keep)) {   // a host goes off after its dependant, when its own wanted() is false then
        if(lr.after)lr.after();
        return true;
    }
    bool ok=false;unsigned why=0;
    if(s==3)why=6;
    else if(want && s==0) {
        split_address_gates(mod_features);   // the address gates of the start ran only for keys that were on then
        if(!m.wanted())why=1;
        else if(split_live_verdict[i]<0)why=2;
        else {
            if(lr.before)lr.before();
            ga::original_view=&patch_journal::original_byte;   // install guards read through this module's own earlier hooks
            ga::view_miss=nullptr;
            const bool done=split_install_row(static_cast<unsigned>(row));
            ga::original_view=nullptr;
            // the first changed byte a guard saw (0 = no guard of ga::mcmp form refused): which hook was in the way
            log_event("settings_live_late",static_cast<unsigned>(row),done?1u:0u,ga::view_miss?static_cast<unsigned>(ga::view_miss-image):0u);
            if(!done)why=3;
            else if(!lr.bridge && !lr.keep && patch_journal::size(static_cast<unsigned>(row)).empty()) {s=3;why=3;}   // most installs return true even when refused
            else if(lr.settled && !lr.settled()) {s=3;why=7;ok=true;}   // on now, but a worker writes later: no switching this run
            else {ok=true;split_live_with[i]=mod_features;if(lr.bridge)s=1;}
        }
    } else if(lr.bridge) {
        ok=true;s=want?1:2;   // the bridges read the switch
    } else {
        const patch_journal::Replay r=patch_journal::replay(static_cast<unsigned>(row),want,&split_layout_unhook,&split_layout_rehook);
        ok=r.ok;
        if(ok)s=want?1:2;else why=want?4:5;
    }
    if(ok && lr.after)lr.after();
    const patch_journal::Size z=patch_journal::size(static_cast<unsigned>(row));
    // army = row | state<<8 | why<<12 (1 address gate, 2 start guard, 3 install refused, 4 put back failed, 5 take out failed, 6 failed
    // row, 7 a worker still writes); value = 16-byte swaps | rel32<<8 | pointers<<16; hex = Layout handles
    log_event("settings_live_row",static_cast<unsigned>(row)|(static_cast<unsigned>(s)<<8)|(why<<12),z.code|(z.rel<<8)|(z.pointer<<16),z.layout);
    if(why && why!=7)compat_report::add_text(L"모드 창 바로 적용",static_cast<unsigned>(row),
        why==2?L"시작 원본 검사에서 거부된 기능이라 다음 실행":why==3?L"늦은 설치 거부(로그 settings_live_row), 다음 실행":
        why==1?L"주소 검사에서 꺼짐":L"훅을 다시 쓰지 못해 그대로 둠",[&]{static wchar_t w[48];MultiByteToWideChar(CP_UTF8,0,lr.name,-1,w,48);return w;}(),false);
    return ok;
}
// settings_live::row_sync: the row, or every row of the group.
static bool split_live_sync(const char *name) {
    if(!strcmp(name,"combat"))return split_combat_mirror();
    if(!strcmp(name,"editor_reads"))return true;
    struct Standin {~Standin() {combat_standin::sync();}} standin;   // indep1222-3: a switch that went on may need its calls
    if(const SplitCoreLive *c=split_core_row(name))return split_core_sync(*c);
    bool all=true,any=false;
    for(unsigned i=0;i<kSplitLiveCount;++i) {
        const SplitLiveRow &r=kSplitLiveRows[i];
        if(strcmp(r.name,name) && !(r.group && !strcmp(r.group,name)))continue;
        any=true;
        if(!split_live_sync_row(i,0))all=false;
    }
    return any && all;
}
static int split_layout_state(int handle) {const San14LayoutApiV1 *api=layout_client::get();return api && api->hook_state?api->hook_state(handle):-1;}
// compat1211-25: every live row and core step read back against its state (1 = our bytes, 2 = the game's bytes). Logged per row that
// differs (settings_live_verify army = journal row | state<<8, value = differing places | places<<16, hex = first RVA or Layout handle)
// and once in all (settings_live_check army = rows, value = places, hex = differing places); the mod window shows the total.
static unsigned split_live_verify_all(unsigned *places_out) {
    unsigned places=0,bad=0,rows=0;
    auto one=[&](unsigned row,unsigned char st) {
        if(st!=1 && st!=2)return;
        const patch_journal::Check c=patch_journal::verify(row,st==1,&split_layout_state);
        places+=c.places;++rows;
        if(!c.bad)return;
        bad+=c.bad;
        log_event("settings_live_verify",row|(static_cast<unsigned>(st)<<8),c.bad|(c.places<<16),
                  c.first?static_cast<unsigned>(c.first-image):static_cast<unsigned>(c.first_handle));
    };
    for(unsigned i=0;i<kSplitLiveCount;++i) {
        const int row=split_module_row(kSplitLiveRows[i].name);
        if(row>=0)one(static_cast<unsigned>(row),split_row_state[row]);
    }
    for(unsigned i=0;i<kCoreSteps;++i)one(kSplitCoreRow+i,split_core_state[i]);
    if(const SplitCombatLive *l=split_combat_live) {unsigned p=0;bad+=l->verify(&p);places+=p;}   // compat1211-25: the combat rows
    log_event("settings_live_check",rows,places,bad);
    if(places_out)*places_out=places;
    return bad;
}
static void split_live_connect() {
    patch_journal::pointer_cell=&split_trace_cell;   // compat1211-27: before any check or replay of a wrapped node slot
    settings_live::step_aside=&split_trace_hold;     // compat1212-01: the trace's wrappers out of the node slots while switches move
    split_live_judge();   // normally done in split_feature_guards already
    for(unsigned i=0;i<kSplitLiveCount;++i) {
        const int row=split_module_row(kSplitLiveRows[i].name);
        if(row<0) {log_event("settings_live_row_missing",i,0,0);continue;}
        split_live_with[i]=mod_features;
        const patch_journal::Size z=patch_journal::size(static_cast<unsigned>(row));
        auto &s=split_row_state[row];
        if(s==1 && z.empty() && !kSplitLiveRows[i].bridge && !kSplitLiveRows[i].keep)s=3;   // "installed" with no write left: refused inside, never switched (keep: fast_menu yielded to a peer)
        if(s==1 && kSplitLiveRows[i].settled && !kSplitLiveRows[i].settled())s=3;   // a worker writes later
        log_event("settings_live_row_start",static_cast<unsigned>(row)|(static_cast<unsigned>(s)<<8),z.code|(z.rel<<8)|(z.pointer<<16),z.layout);
    }
    split_combat_connect();
    settings_live::row_ready=&split_live_ready;
    settings_live::row_sync=&split_live_sync;
    settings_live::verify_all=&split_live_verify_all;
    split_live_verify_all(nullptr);   // the start state, read back once
}
#endif
// compat1210c: waits for 통합패치 11번 FieldLeader3D to inject FieldLeader3D_PoC.dll (its one-time code check is done by then), then
// publishes the held 2AAF30 entry. Without that DLL 10 min after the first map frame (services::first_map_ms; 3D failed), or 60 min
// after start when no map frame was ever seen, it publishes anyway.
static bool split_expert_power_timed_out(ULONGLONG start) {
    const ULONGLONG now=GetTickCount64();
    const LONG64 map=services::first_map_ms;
    if(map)return now-static_cast<ULONGLONG>(map)>=10ull*60ull*1000ull;
    return now-start>=60ull*60ull*1000ull;
}
static DWORD WINAPI split_expert_power_worker(LPVOID) {
    const ULONGLONG start=GetTickCount64();
    bool loaded=false;
    while(!(loaded=GetModuleHandleW(L"FieldLeader3D_PoC.dll")!=nullptr) && !split_expert_power_timed_out(start))Sleep(1000);
    const unsigned seconds=static_cast<unsigned>((GetTickCount64()-start)/1000);
    if(!split_install.published || !mod_features.battle_rules) {log_event("expert_power_late_dropped",seconds,0,0);return 0;}
    const bool ok=publish_expert_power_late(split_install.expert);
    log_event(ok?"expert_power_late":"expert_power_late_rejected",GA(GA_2AAF30),loaded?1u:2u,seconds);   // value 2 = time limit
    return 0;
}
[[maybe_unused]] static void split_expert_power_start() {
    if(!split_install.expert.power_late)return;
    HANDLE t=CreateThread(nullptr,0,&split_expert_power_worker,nullptr,0,nullptr);
    if(t)CloseHandle(t);
    log_event("expert_power_wait_field3d",t?1u:0u,0,0);   // 0 = no thread: 2AAF30 stays original (3D first)
}
// compat1210c: merit entries held back while the IC start check was pending (publish_merit_late, native_merit_links.inl, through the stage).
[[maybe_unused]] static void split_merit_publish_late() {
    auto &s=split_install;
    if(!s.published || !s.save_ready || !mod_features.merit)return;
    merit_stage::publish_late();
}
#endif
#ifdef SPLIT_COMBAT   // also in the split fixture (its LiveOn export runs combat_live_sync)
// ---- compat1211-25 the combat module's live keys (settings_live rows "combat" and "ambush") ----
// morale, retake/gate/helm intercepts, tribe ban, tactic order, siege detachments, officer rotation: their hooks are always installed
// (route_hook: supply_relay, retake_tree: military_layer); the switches are read on use, route_hook's latches follow (relatch).
// aggression / neutral_wall / computer_trade / ambush also move the gated hooks and node slots of the journal rows above.
static signed char combat_row_verdict[kCombatRows];   // the guard on code this module had not written (combat_live_connect)
static bool combat_gate_morale,combat_gate_trade;      // the address gate refuses the key (judged with the key on)
static bool combat_row_want(unsigned r) {
    const auto &f=mod_features;
    switch(r) {
    case kCombatSiege:return f.siege_guard || f.wall_hold_chase;
    case kCombatRanged:return f.ranged_facility_kill;
    case kCombatHit:return f.obstacle && f.hit_response;
    case kCombatEval:return f.attack_eval70 || f.retreat_eval60;
    case kCombatTrade:return f.computer_trade;
    case kCombatAmbush:return f.ambush;
    case kCombatTacticRate:return f.ai_tactic_rate;
    }
    return false;
}
// The start guards of each hook / slot (its prepare's call_targets / site bytes, split_guards_match's slot check), on code as it is.
static bool combat_row_guards_match(unsigned r) {
    switch(r) {
    case kCombatSiege: {
        const unsigned sites[3]={GA(GA_2732CA),GA(GA_276296),GA(GA_27402F)},targets[3]={GA(GA_273AC0),GA(GA_273AC0),GA(GA_2B76B0)};
        for(unsigned i=0;i<3;++i)if(!sites[i] || !targets[i] || !siege_guard_hook::call_targets(sites[i],targets[i]))return false;
        return true;
    }
    case kCombatRanged: {
        const unsigned site=GA(GA_2A09A4);
        return site && !memcmp(image+site,ranged_facility_hook::kSite,sizeof(ranged_facility_hook::kSite));
    }
    case kCombatHit:return GA(GA_192FBB) && route_hook::call_targets(GA(GA_192FBB),GA(GA_179DE0));
    case kCombatAmbush:return ambush_hook::call_targets(GA(GA_C39F4),GA(GA_AEB40));
    case kCombatTacticRate:return tactic_rate_hook::site_matches();
    case kCombatEval:case kCombatTrade: {
        bool any=false;
        for(const auto &p:split_pointers)if(combat_pointer_row(p)==r) {
            any=true;
            if(!p.slot || !p.original || slot_value(p.slot)!=image+p.original)return false;
        }
        return any;
    }
    }
    return false;
}
#ifdef LAYOUT_ROUTED
static int combat_layout_unhook(int handle) {const San14LayoutApiV1 *api=layout_client::get();return api?api->unhook(handle):-1;}
static int combat_layout_rehook(int handle) {auto rehook=layout_client::rehook_api();return rehook?rehook(handle):-1;}
static int combat_layout_state(int handle) {const San14LayoutApiV1 *api=layout_client::get();return api && api->hook_state?api->hook_state(handle):-1;}
#else   // this module writes its hooks itself: no Layout handle lands in its rows
static int combat_layout_unhook(int) {return -1;}
static int combat_layout_rehook(int) {return -1;}
static int combat_layout_state(int) {return -1;}
#endif
// A row that was off at start: its guard again, then its prepare (only the hook's own relay page; never on a published hook) and its
// publish inside the row. A refusal takes back whatever it wrote.
static bool combat_row_late(unsigned r) {
    bool ok=combat_row_guards_match(r);
    if(ok) {
        patch_journal::Scope scope(r);
        switch(r) {
        case kCombatSiege:ok=siege_guard_hook::prepare()==0 && siege_guard_hook::publish();break;
        case kCombatRanged:ok=ranged_facility_hook::prepare()==0 && ranged_facility_hook::publish();break;
        case kCombatHit:ok=facility_hit_hook::prepare()==0 && facility_hit_hook::publish();break;
        case kCombatAmbush:ok=ambush_hook::prepare()==0 && ambush_hook::publish();break;
        case kCombatTacticRate:ok=tactic_rate_hook::prepare()==0 && tactic_rate_hook::publish();break;
        case kCombatEval:case kCombatTrade:
            for(const auto &p:split_pointers)if(ok && combat_pointer_row(p)==r) {
#ifdef LAYOUT_ROUTED
                ok=p.next?layout_client::vt(p.slot,p.replacement,p.next)>0:patch_pointer(p.slot,p.original,p.replacement);
#else
                ok=patch_pointer(p.slot,p.original,p.replacement);
                if(ok && p.next)*p.next=image+p.original;   // as split_publish: the wrapper calls the original through next
#endif
            }
            break;
        default:ok=false;break;
        }
    }
    log_event("settings_live_combat_late",r,ok?1u:0u,0);
    if(ok && !patch_journal::size(r).empty())return true;
    patch_journal::replay(r,false,&combat_layout_unhook,&combat_layout_rehook);patch_journal::drop(r);
    return false;
}
// A row that cannot go in: its own switches go off, as split_prepare / split_publish do at start (the facility-hit row only logs there,
// so it does here). The key that moved it stays as it is; the rest of that key keeps working.
static void combat_row_drop(unsigned r) {
    auto &f=mod_features;
    switch(r) {
    case kCombatSiege:split_feature_off(f.siege_guard,40,5);split_feature_off(f.wall_hold_chase,40,5);break;
    case kCombatRanged:split_feature_off(f.ranged_facility_kill,94,5);break;
    case kCombatEval:split_feature_off(f.attack_eval70,120,5);split_feature_off(f.retreat_eval60,120,5);break;
    case kCombatTrade:split_feature_off(f.computer_trade,121,5);break;
    case kCombatAmbush:split_feature_off(f.ambush,91,5);break;
    case kCombatTacticRate:split_feature_off(f.ai_tactic_rate,122,5);break;
    default:break;
    }
}
static bool combat_row_moves(bool ModFeatures::*field,unsigned r) {
    if(field==&ModFeatures::aggression)return r==kCombatSiege || r==kCombatRanged || r==kCombatEval;
    if(field==&ModFeatures::neutral_wall)return r==kCombatSiege || r==kCombatHit;
    if(field==&ModFeatures::computer_trade)return r==kCombatTrade;
    if(field==&ModFeatures::ambush)return r==kCombatAmbush;
    if(field==&ModFeatures::ai_tactic_rate)return r==kCombatTacticRate;
    return false;
}
// settings_live::row_ready in this module. Rows of the convenience module keep the start-on rule here (as before compat1211-25).
static bool combat_live_ready(const char *row,bool ModFeatures::*field) {
    if(!row || !field)return false;
    if(strcmp(row,"combat") && strcmp(row,"ambush"))return settings_live::start.*field;
    if(!InterlockedCompareExchange(&enabled,0,0) || !split_install.published)return false;
    if(settings_live::start_parse.*field && !(settings_live::start.*field))return false;   // refused at start (address gate, hook)
    if((field==&ModFeatures::morale && combat_gate_morale) || (field==&ModFeatures::computer_trade && combat_gate_trade))return false;
    if(field==&ModFeatures::no_tribe_target && combat_foothold_refused)return false;
    // the always-installed hooks these keys ride must be in (a refused route_hook / retake_tree would leave their old paths)
    if((field==&ModFeatures::morale || field==&ModFeatures::neutral_wall) && !route_hook::ready)return false;
    if((field==&ModFeatures::retake_adjacent || field==&ModFeatures::gate_intercept || field==&ModFeatures::helm_intercept ||
        field==&ModFeatures::neutral_wall) && !retake_tree_hook::ready)return false;
    for(unsigned r=1;r<kCombatRows;++r) {
        if(!combat_row_moves(field,r))continue;
        const unsigned char st=combat_row_state[r];
        if(patch_journal::spoiled[r] || st==3 || (st==0 && combat_row_verdict[r]<0))return false;
    }
    return true;
}
// settings_live::row_sync: every row follows its switches (taken out first, then put in / installed), then route_hook's latches.
// false only when a row could not be taken out (its hook would stay without its switch): settings_live then puts the changed keys back.
// A row that cannot go in drops its own switches (combat_row_drop) and holds nothing else.
static bool combat_live_sync(const char *row) {
    if(!row || (strcmp(row,"combat") && strcmp(row,"ambush")))return true;   // a convenience row: nothing of this module moves
    if(!InterlockedCompareExchange(&enabled,0,0) || !split_install.published)return false;
    combat_strip_refused();
    bool all=true;
    for(unsigned pass=0;pass<2;++pass)
        for(unsigned k=1;k<kCombatRows;++k) {
            const unsigned r=pass==0?kCombatRows-k:k;
            const bool want=combat_row_want(r);
            unsigned char &st=combat_row_state[r];
            if(want==(st==1) || want!=(pass==1))continue;
            bool ok=false;unsigned why=0;
            if(st==3 || patch_journal::spoiled[r])why=6;
            else if(st==0) {
                if(combat_row_verdict[r]<0)why=2;
                else if(combat_row_late(r)) {st=1;ok=true;}
                else {st=3;why=3;}
            } else {
                ok=patch_journal::replay(r,want,&combat_layout_unhook,&combat_layout_rehook).ok;
                if(ok)st=want?1:2;else why=want?4:5;
            }
            const patch_journal::Size z=patch_journal::size(r);
            // army = row | state<<8 | why<<12 (2 start guard, 3 late install refused, 4 put back failed, 5 take out failed, 6 failed row)
            log_event("settings_live_combat",r|(static_cast<unsigned>(st)<<8)|(why<<12),z.code|(z.rel<<8)|(z.pointer<<16),z.layout);
            if(why)compat_report::add_text(L"모드 창 바로 적용",r,
                why==2?L"시작 원본 검사에서 거부된 훅이라 다음 실행":why==3?L"늦은 설치 거부(로그 settings_live_combat), 다음 실행":L"훅을 다시 쓰지 못해 그대로 둠",
                L"전투 AI",false);
            if(ok)continue;
            if(want) {if(why==4)st=3;combat_row_drop(r);}   // could not go in: only its own switches go off
            else all=false;
        }
    route_hook::relatch();
    return all;
}
// The read-back of every combat row (patch_journal::verify), as split_live_verify_all does in the convenience module.
static unsigned combat_live_verify_rows(unsigned *places_out) {
    unsigned places=0,bad=0,rows=0;
    for(unsigned r=1;r<kCombatRows;++r) {
        const unsigned char st=combat_row_state[r];
        if(st!=1 && st!=2)continue;
        const patch_journal::Check c=patch_journal::verify(r,st==1,&combat_layout_state);
        places+=c.places;++rows;
        if(!c.bad)continue;
        bad+=c.bad;
        log_event("settings_live_verify",r|(static_cast<unsigned>(st)<<8)|(1u<<15),c.bad|(c.places<<16),
                  c.first?static_cast<unsigned>(c.first-image):static_cast<unsigned>(c.first_handle));   // army bit 15 = combat module
    }
    log_event("settings_live_check_combat",rows,places,bad);
    if(places_out)*places_out=places;
    return bad;
}
static void combat_live_connect() {
    unsigned refused=0;
    for(unsigned r=1;r<kCombatRows;++r) {
        const patch_journal::Size z=patch_journal::size(r);
        if(!combat_row_state[r] && !z.empty())combat_row_state[r]=1;
        combat_row_verdict[r]=combat_row_state[r]==1 || combat_row_guards_match(r)?1:-1;
        if(combat_row_verdict[r]<0)refused|=1u<<r;
        log_event("settings_live_combat_start",r|(static_cast<unsigned>(combat_row_state[r])<<8),z.code|(z.rel<<8)|(z.pointer<<16),z.layout);
    }
    {ModFeatures probe=mod_features;probe.morale=probe.computer_trade=true;combat_address_gates(probe);
     combat_gate_morale=!probe.morale;combat_gate_trade=!probe.computer_trade;}
    settings_live::row_ready=&combat_live_ready;
    settings_live::row_sync=&combat_live_sync;
    settings_live::verify_all=&combat_live_verify_rows;
    log_event("settings_live_combat_judge",kCombatRows-1,refused,(combat_gate_morale?1u:0u)|(combat_gate_trade?2u:0u));
    combat_live_verify_rows(nullptr);
}
// SAN14CombatLive (native_adapter.cpp): the convenience module's mod window calls these.
static unsigned __cdecl combat_live_apply(long generation) {
    return InterlockedCompareExchange(&settings_live::started,0,0)?settings_live::apply(generation):0u;
}
static const void *__cdecl combat_live_features() {return &mod_features;}
// combat.links march_relays (te1222-40): the hook that calls mission_route_waypoint stands (one split transaction). A trace of the original
// AI answers true as well: nobody may add to its lists then.
static bool __cdecl SAN14CombatMarchRelays() {
    return mod_features.trace_original || (InterlockedCompareExchange(&enabled,0,0) && split_install.published && mod_features.mission_v2);
}
static bool __cdecl combat_live_key_ready(unsigned i) {
    return InterlockedCompareExchange(&settings_live::started,0,0) && i<settings_live::kLiveCount &&
           combat_live_ready(settings_live::kLive[i].row,settings_live::kLive[i].field);
}
static unsigned __cdecl combat_live_verify(unsigned *places) {return combat_live_verify_rows(places);}
static void __cdecl combat_live_set_cell(unsigned char *(__cdecl *cell)(unsigned char *)) {patch_journal::pointer_cell=cell;}   // compat1211-27
#endif
static void split_activate() { COST_SCOPE("split_activate");
    if(!split_install.published)return;
    InterlockedExchange(&enabled,1);
#ifdef SPLIT_COMBAT
    // Native interception/cancellation runs unchanged; no target-retreat patch.
    log_event("combat_module_hooks_installed");
    {   // local5 audit log: which combat switches are still on after the guards and address gates (bit order below), two words
        // bit 11 was ai_catapult_block until the 2026-11-30 stage 1; it is ai_build_control since.
        const auto &c=mod_features;
        const bool bits[]={c.sortie_formation,c.departures,c.group_advance,c.stationary_retreat,c.morale,c.support,c.mission_v2,false /* bit 7: builder_ruler_fill, archived 2026-12-07 */,
            c.ai_max_aggression,c.attack_recheck_fix,c.ai_wall_block,c.ai_build_control,c.district_intercept_block,c.combat_cut,c.hit_response,
            c.obstacle,c.recall_veto,c.delegated_exclude,c.military_layer,c.saturated_departures};   // bits 18-19: local351
        unsigned mask=0;for(unsigned i=0;i<sizeof(bits)/sizeof(bits[0]);++i)if(bits[i])mask|=1u<<i;
        log_event("combat_features_enabled",mask,static_cast<unsigned>(sizeof(bits)/sizeof(bits[0])),0);
    }
#if !defined(SPLIT_MODULE_FIXTURE)
    combat_live_connect();        // compat1211-25: rows "combat" / "ambush" of this module (journal rows, route_hook latches)
    settings_live::begin(true);   // compat1211-13: live keys follow the title-screen mod window from here on (generation watcher)
#endif
#else
#if defined(SPLIT_BASE) && !defined(SPLIT_MODULE_FIXTURE)
    if(mod_features.trace_original) {ai_trace::install(true,false); return;} // original AI, observed only
#endif
    split_run_modules();
    log_event("other_module_hooks_installed");
#if defined(SPLIT_BASE) && !defined(SPLIT_MODULE_FIXTURE) && !defined(SPLIT_COMBAT)
    layout_residue::start();   // compat1211-13: screen records of a feature that did not install point back to the previous entry
    split_live_connect();          // compat1211-21: rows the mod window hooks / unhooks at run time
    settings_live::begin(false);   // compat1211-20: the mod window (this DLL) applies live keys inside its save
#endif
#if !defined(SPLIT_MODULE_FIXTURE)
    split_expert_power_start();   // compat1210c: 2AAF30 after FieldLeader3D (held by publish_expert)
#endif
#endif
}
