#pragma once
// Shared core of every native_adapter.cpp translation unit (2026-11-16 refactor, docs/REFACTOR_EQUIVALENCE.md section 4):
// settings, log, address helpers and the state every module reads. Namespace-scope definitions are `inline` (C++17), so a
// split build (SAN14_MULTI_TU) shares one copy of each across its translation units; the unity build is unchanged in meaning.
// SPLIT_PACKAGE (refactor stage 2, docs/PACKAGE_RULES.md 1.6): a feature package (SAN14F_<id>.dll) compiles this core too, but its
// switches, log and patch journal are the convenience module's (core.runtime, bound by package_core.h before each install), so a moved
// module's text stays the same: mod_features reads the convenience module's ModFeatures, log_event goes to its log, and
// patch_journal::note to its journal. No terrain engine and no settings_live in a package (the convenience module applies the window).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <initializer_list>
#include "game_addresses.h"
#include "fail_note.h"   // why something of ours failed, kept in the release build (report1220-13)
#include "start_state.h"   // how far the mod came up in this run, for a report (report1222-10)
#include "game_view.h"   // generated read-only views of officer/city/world fields (docs/GAME_VIEW.md)
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <initializer_list>
#include <intrin.h>
#include "native_profile.h"
#include "native_cost_profile.h"
#if defined(RUNTIME_COST_PROFILE) && !defined(NO_RUNTIME_LOG)
#include <new>
namespace costprofile {
#ifndef SPLIT_PACKAGE   // a package reads the convenience module's (native_cost_profile.h)
inline bool call_trace_enabled=false;
#endif
struct HotScope {
    alignas(Scope) unsigned char storage[sizeof(Scope)];
    Scope *scope;
    explicit HotScope(const Key *key):scope(key ? new(storage) Scope(*key) : nullptr) {}
    ~HotScope() {if(scope)scope->~Scope();}
};
}
#define COST_SCOPE_HOT_INDEX(name,n) costprofile::HotScope COST_JOIN(hot_scope_,n)(costprofile::call_trace_enabled ? []()->const costprofile::Key * {static const costprofile::Key key(name);return &key;}() : nullptr)
#define COST_SCOPE_HOT(name) COST_SCOPE_HOT_INDEX(name,__COUNTER__)
#define COST_CRUMB_HOT(name,value) do {if(costprofile::call_trace_enabled)COST_CRUMB(name,value);} while(0)
#else
#define COST_SCOPE_HOT(name) do {} while(0)
#define COST_CRUMB_HOT(name,value) do {} while(0)
#endif
#include <vector>
#include <queue>
#include <algorithm>
#if defined(SPLIT_BASE) || defined(SPLIT_COMBAT)
#include "split_module_api.h"
#endif
#ifdef SPLIT_BASE
inline const SplitCombatApi *split_combat_api;
#endif

/* All game callbacks run on the game's own AI thread, synchronously from its
 * existing nodes. The loader worker only installs validated code/vtable links;
 * it never enumerates units or issues orders. Expert regional settings share
 * native unit stat/preview paths; actual AI pairs retain their fixed rate. */
// AI-CONTRACT [ABI]: Obj is a borrowed native object, never an owning buffer. Every offset/RVA is build-specific. Preserve __fastcall signatures and validate caller + original bytes before changing bindings.
using Obj = unsigned char *;
using Execute = uint64_t(__fastcall *)(Obj, Obj, Obj);
inline Obj image;
inline HMODULE self_module;
#ifdef SPLIT_PACKAGE
// s56a (2026-12-15): the convenience module's flag (core.runtime enabled_flag, bound by package_core.h), read only. Unbound = 0. An object
// and not a macro: some moved modules have an `enabled` of their own.
inline const volatile LONG *package_enabled;
struct EnabledView {operator LONG() const {return package_enabled?*package_enabled:0;}};
inline constexpr EnabledView enabled{};
#else
inline volatile LONG enabled;
#endif
// 2026-11-20 의용병 무리: SAN14_CCZ.dll's bands->power (morale/kind factor on 2AAF30), set by native_ccz_bands.inl after the band
// links publish, read by the battle_rules 2AAF30 hook (native_adjacency.inl, another translation unit). Null = no bands = original.
inline float (__cdecl *volatile band_power_fn)(Obj army) = nullptr;
#ifndef NO_RUNTIME_LOG
inline SRWLOCK log_lock = SRWLOCK_INIT;
#endif
// Native path searches reuse a node buffer. A callback must not start another
// mod probe while an original search is still consuming that buffer.
inline __declspec(thread) unsigned native_search_depth;
// Settings (2026-10-22): every switch lives in AI_TacticsMod\기능설정.ini, managed by the installer
// (기타(개발용) tab for diagnostics). A key missing there falls back to its former file, then default.
// local99: the scenery skip is one topic of the advisor briefing now ("명승지 발견"); the briefing keeps this in step with
// its in-game setting and the scenery state hooks (native_modpack.inl) read it.
#ifndef SPLIT_PACKAGE   // s57: a package reads the convenience module's cell (modpack_bridge.h)
inline volatile LONG scenery_collect_live=1;
#endif
inline bool mod_ini_path(wchar_t *out,const wchar_t *file)
{
    if(!GetModuleFileNameW(self_module,out,MAX_PATH))return false;
    wchar_t *slash=wcsrchr(out,L'\\');if(!slash)return false;*slash=0;
    return !wcscat_s(out,MAX_PATH,L"\\AI_TacticsMod\\") && !wcscat_s(out,MAX_PATH,file);
}
// AI-CONTRACT [settings]: Maintain the unified INI lookup and legacy fallback. A new exposed key must be added to InstallerGui.cs and distribution/FeatureSelect.ps1 in the same patch; keep parent && child gating.
inline int mod_setting(const wchar_t *section,const wchar_t *key,int fallback,const wchar_t *legacy=nullptr)
{
    constexpr UINT kAbsent=0x7FFFFFF0u;wchar_t path[MAX_PATH];
    if(mod_ini_path(path,L"기능설정.ini")) {UINT v=GetPrivateProfileIntW(section,key,kAbsent,path);if(v!=kAbsent)return static_cast<int>(v);}
    if(legacy && mod_ini_path(path,legacy))return static_cast<int>(GetPrivateProfileIntW(section,key,static_cast<UINT>(fallback),path));
    return fallback;
}
// [groups] diagnostics: master of the 기타(개발용) tab; absent = 1 so older settings keep working.
inline bool dev_group() {return mod_setting(L"groups",L"diagnostics",1)!=0;}
#include "compat_ijok.h"   // s68: is sam14 이민족 모드 running (no_tribe_target_on, compat_ijok.inl); release builds too
#ifndef NO_RUNTIME_LOG
inline wchar_t log_path[MAX_PATH];
#include "log_append.h"
inline diagnostics::AppendFile log_append;
inline diagnostics::QueuedLog log_queue;   // compat1212-06: log lines leave the calling thread (render thread included)
inline volatile LONG reuse_log_handle=1;
#ifdef SPLIT_PACKAGE
// s52a (2026-12-15): [diagnostics] enabled is the convenience module's (core.runtime diagnostic_flag, bound by package_core.h); a
// package never reads the settings itself. Unbound = off, as before the binding.
inline const volatile LONG package_diagnostic_off=0;
inline const volatile LONG *package_diagnostic_logging;
#define diagnostic_logging (*(package_diagnostic_logging?package_diagnostic_logging:&package_diagnostic_off))
#else
inline volatile LONG diagnostic_logging;
[[maybe_unused]] inline void load_diagnostic_settings(const wchar_t *config) {
    InterlockedExchange(&diagnostic_logging,GetPrivateProfileIntW(L"diagnostics",L"enabled",0,config)!=0?1:0);
}
inline void initialize_log_settings() {
    InterlockedExchange(&diagnostic_logging,dev_group() && mod_setting(L"diagnostics",L"enabled",0,L"diagnostics.ini")!=0?1:0);
#ifdef RUNTIME_COST_PROFILE
    costprofile::set_crumbs_enabled(diagnostic_logging!=0);
    costprofile::call_trace_enabled=dev_group() && mod_setting(L"diagnostics",L"call_trace",0,L"diagnostics.ini")!=0;
#endif
    InterlockedExchange(&reuse_log_handle,mod_setting(L"diagnostics",L"reuse_handle",1,L"diagnostics.ini")!=0?1:0);
}
#endif   // SPLIT_PACKAGE
#else
inline constexpr LONG diagnostic_logging=0,reuse_log_handle=0;
inline void initialize_log_settings() {}
template<class... T> inline void runtime_log_discard(T...) {}
#endif
#ifndef SPLIT_PACKAGE   // the crash handler and its crumb rings are the convenience module's (s56a)
#include "native_crash_diagnostic.inl"
#else
// s62b: NativePhase of native_crash_diagnostic.inl on the convenience module's cell of the calling thread (core.runtime phase_slot, bound by
// package_core.h), so its crash record names the moved callbacks too.
inline const char **(__cdecl *package_phase_slot)();
struct NativePhase {
    const char **cell;const char *previous;
    explicit NativePhase(const char *name):cell(package_phase_slot?package_phase_slot():nullptr),previous(cell?*cell:nullptr) {if(cell)*cell=name;}
    ~NativePhase() {if(cell)*cell=previous;}
    NativePhase(const NativePhase &)=delete;NativePhase &operator=(const NativePhase &)=delete;
};
#endif
#ifdef INJURY_PROTECTION
static void injury_synchronize_city(Obj city);
static bool injury_auto_district(Obj district);
#endif

#ifdef TACTICS_FIXTURE
static void *fixture_function(unsigned rva);
template<class T> inline T fn(unsigned rva) { return reinterpret_cast<T>(fixture_function(rva)); }
#else
template<class T> inline T fn(unsigned rva) {
#if defined(RUNTIME_COST_PROFILE) && !defined(NO_RUNTIME_LOG)
    if(costprofile::call_trace_enabled)costprofile::crumb("game_function",costprofile::Call,rva);
#endif
    return rva ? reinterpret_cast<T>(image + rva) : nullptr;   // 0 = unresolved address table id (docs/PATCH_RESILIENCE.md): never call image+0
}
#endif
// Layout hook manager chains (design 8.0 G1): `next` is the function the manager hands a replacement; null (no manager:
// split fixtures, combat module) means the original game function.
template<class T> inline T next_or(void *next, unsigned rva) { return next ? reinterpret_cast<T>(next) : fn<T>(rva); }
// Same for a typed next pointer that the manager fills in (null in fixtures that call a replacement body directly).
template<class T> inline T next_pick(T next, unsigned rva) { return next ? next : fn<T>(rva); }
inline unsigned short word(Obj p, unsigned off) { return *reinterpret_cast<unsigned short *>(p + off); }
inline unsigned dword(Obj p, unsigned off) { return *reinterpret_cast<unsigned *>(p + off); }
inline Obj pointer(Obj p, unsigned off) { return *reinterpret_cast<Obj *>(p + off); }
inline Obj world() { return pointer(image, GA(GA_2780F60)); }
// User-facing feature switches (AI_TacticsMod\기능설정.ini). Read once before
// hooks publish; restart applies. Each key is read from its section first, then
// from the legacy [features] key of the same name, then the default.
// [groups] combat (loader only), convenience, performance gate their sections.
// Coupled code shares one key: battle_rules = combat pair scope + adjacency +
// expert attack/defense settings; tooltip_collab = imported tooltip code whose
// UI init also runs the collab first unlock. The domestic tick hook carries
// domestic, awards (AI distribution) and injury (herbal sync) and is published
// when any of them is on. Merit/warehouse save links stay published always.
// AI-CONTRACT [variants]: This shared core is compiled into every translation unit of both roots (SPLIT_BASE/SPLIT_COMBAT; src/tu_<root>_<unit>.cpp in SAN14_MULTI_TU builds). Follow native_split_install.inl to prove reachability and owner; a declaration or fixture alone does not establish runtime activation.
struct ModFeatures {
    bool convenience = true, performance = true;
    bool merit = true, awards = true, recruit = true, injury = true;          // [personnel]
    bool merit_friendship = true;                                            // [personnel] 2026-11-05: stage-3 mutual friendship on top of the native effect
    unsigned siege_guard_range = 2;                                          // [combat] 1..4 = siege guard intercept radius 6/8/10/12 (default 8, user 2026-11-15)
unsigned merit_troops_level = 4;                                       // [personnel] 1..4 = stage 1/2 troops 1500/2000/2500/3000 (default 3000)
    bool recruit_ai = true, awards_ai = true, injury_herbal = true;          // [personnel] v12.8 split
    bool domestic = true, population = true, region_officers = true;         // [domestic]
    unsigned population_rate = 4;                                           // [domestic] 1..4 (user 2026-11-03), 1 = original
    bool domestic_free = true, region_officer_traits = true;                 // [domestic] v12.8 split (dependent)
    bool region_officer_trait_text = true;   // [domestic] v18.1 (user 2026-12-10 pub1210-3): related-trait text beside the region officer, own switch again
    bool area_direct = false, officer_quick = false;   // [domestic] 내정 단축 (user 2026-12-13 ui1213-1/2): native_domestic_shortcut.inl
    bool ai_trace_seed = false;   // [diagnostics] local371: fixed RNG seeds for the replay record
    unsigned ai_trace_seed_value = 0;   // the key's number: 0 = off, 1 = built-in seed, any other number = that seed
    // [scenario_editor] enabled with SAN14_ScenarioEditor.dll loaded (2026-12-04 standalone editor): a terrain engine user, not under the
    // convenience group. Not read under ai_trace_original (no mod hook at all).
    bool scenario_editor = false;
    bool extra_traits = false;    // [scenario_editor] traits1227: traits 356..1355 (SAN14_ScenarioEditor.dll, scenario_editor_rows.cpp); the editor asks its service, not this flag
    bool extra_tactics = false;   // [scenario_editor] traits1227-6: tactics 256..1255 (the same); asked through its service too
    bool pack_seungrii = false;   // [scenario_editor] map1224-57: 승리이 님의 시나리오 묶음. No hook: the editor DLL reads the key at every scenario list; the flag is for the mod window
    bool scenario_editor_verify = false;   // [diagnostics] local377: scenario editor verify (SAN14_ScenarioEditor.dll reads the key itself; this flag only mirrors it for the module table)
    bool army_mod_label = false;   // [diagnostics] 2026-12-07: the mod journal beside the hovered army's flag (native_army_journal / native_army_label)
    bool ai_trace = false, trace_original = false, ai_trace_capture = false;                         // [diagnostics] native AI trace (v12.12)                                            // [domestic] v12.10: ruler's 1st corps too (dependent, default off)
    bool battle_rules = true;                                               // [battle_rules]
    bool loyalty = true;                                                    // [officer_ui]
    bool terrain_edit = false;                                              // [real_estate]
    // 0=foam+renderer, 1=no foam, 2=no renderer/height capture, 3=neither.
    // Diagnostic startup choice only; terrain editing UI/trees/save remain owned by terrain_edit.
    bool season_map = false;                                               // [diagnostics] 4계절 G1a ground bake
    bool season_weather = false, season_disaster = false, season_damage = false, season_news = false, season_fire = false, season_domestic = false, season_rain = false, season_cloud = false, season_tiles = false;   // [diagnostics] 4계절 rules (SAN14_ModPack.dll)
    unsigned season_probe = 0;                                              // [diagnostics] season G0 probe bits
    unsigned terrain_diag_mode = 0;                                         // [diagnostics]
    bool duel_relay = false;                                                // [extensions] relay duel test feature (local298-309 [diagnostics] duel_manual_test; v16.7 every build)
    unsigned duel_relay_gap = 0;                                            // [extensions] relay short gap 0..5 = 0.25 / 0.5 / 0.75 / 1.0 / 1.25 / 1.5 s, 6 none (local312; missing = 0.25 s, v16.7)
    unsigned duel_relay_join = 5;                                           // [extensions] relay join chance 0..10 = 0..100 % per asked extra (local313; missing = 50 %)
    bool duel_relay_cam = false;                                            // [extensions] local447 relay combat camera + hit feel (child of duel_relay; installer default 1)
    bool building_destruction_all = false;                                 // [stratagem], gameplay tab
    bool building_destruction_boost = false;                               // [stratagem] local92: a successful roll counts 1.5 times
    bool diplomacy_counterturn = false;       // [diplomacy], incoming computer negotiations
    bool damage_preview = true;                                            // [officer_ui], convenience only
    bool traits9 = true, tooltip_collab = true, stats200 = true, battle_deaths = true, scenery_skip = true; // [extensions]
    bool stats200_growth = true;                     // [extensions] v12.8 split
    bool speed_buttons = true, occupy_fast = true, fast_save = true;        // [game_flow]
    bool caravan_stay = false, fast_menu = false;                           // [game_flow] 2026-10-23
    bool hire_editor = false;                                              // [game_flow] 2026-12-17 고용무장 편집기 (SAN14F_hire.dll)
    bool advisor_briefing = false;                                         // [game_flow], one-cycle adviser inbox
    bool appear_batch = false, area_index = false, path_fast = false, face_keep = false, face_prefetch = false;    // [performance] 2026-10-25
    bool path_alt = false;    // [performance] 2026-12-08 path_core landmark bound in computer-force path searches (child of path_fast)
    bool sort_cache = false;  // [performance] 2026-12-08 one commander-leadership value per 24D230 unit sort (child of path_fast)
    bool path_city_ring = false;   // [performance] 2026-12-09 castle 7 cells refused at any distance, own castles too since hl1210-21 (child of path_fast)
    bool encircle_helper = false;   // [officer_ui] 2026-12-18 포위점령 도우미 (SAN14F_encircle.dll)
    bool group_board = false, board_routes = false;   // [officer_ui] 2026-12-24 부대 배치판, its automatic order and ways (SAN14F_info.dll)
    bool rank_fast = false;   // [performance] local382: officer-move rank comparator 97700 without its no-op relation blocks
    bool strategy_chain = false;   // [performance] 2026-12-09: a computer force's strategy hand-over in one frame (native_progress.inl)
    bool stat_exp = false, dispatch_days = false, mediation_plus = false, drag_learn = false, lord_change = false; // [officer_ui] 2026-10-23
    bool move_estimate = false;   // [officer_ui] 2026-12-10 hl1210-4·6: white boundary and sortie days counted as the daily move (CombatAI)
    bool route_display = false;   // [officer_ui] 2026-12-10 hl1210-12·13: own armies' hex routes, relay days, arrival labels (native_route_display.inl)
    bool officer_filter = false;   // [officer_ui] 2026-12-08: officer select list search panel from ScreenLayout data (native_officer_filter.inl)
    bool native_panel_test = false;   // [diagnostics] 2026-12-08: Ctrl+Shift+F11 test window from ScreenLayout data (native_officer_filter.inl panel_test)
    bool tactic_priority = false;                                           // [officer_ui] 2026-11-06
    bool distance = true, name_lookup = true, layout_keep = true; // [performance]
    bool ai_wall_block = true;                                              // [combat] (combat module)
    // [combat] ai_build_control (stage 1 of the 2026-11-30 combat redesign): the original 61F10 camp and the corps build sorties
    // (2AB90 stage 2, 37210/3A200) are refused for computer forces; 투석대 and traps are banned from every computer build.
    bool ai_build_control = false;
    // [combat] military_layer (local351, docs/COMBAT_REDESIGN.md 10): a computer combat group attacking a hostile city/gate is
    // driven by the mod layer instead of the original group tree D4E20 (march along the work list, fort judgment, assault).
    bool military_layer = false;
    // [combat] siege_detachments (local367, child of military_layer): a new layer siege group's castle sends one unit of 1,000 (sortie1228-2)
    // (lowest 통솔, 추행·봉시·장사) to an open base next to the target castle's region (siege_detach, detach_step).
    bool siege_detachments = false;
    // [combat] saturated_departures (local351): a computer city with 70,000+ soldiers sends all but 4,000 to the nearest hostile
    // city within 100 hexes (once per 30 days per city).
    bool saturated_departures = false;
    bool district_intercept_block = true;                                   // [combat], gameplay tab
    bool combat_cut = true, hit_response = true, obstacle = true, recall_veto = true; // [combat] v12.8 leaf gates
    bool sortie_formation = true, departures = true, group_advance = true, stationary_retreat = true, morale = true, support = true;
    // [combat] mission_v2 (2026-10-21, default off until verified): siege-ground construction only, no
    // build wait, mod field steering yields to a native order on the mission goal.
    bool mission_v2 = false;
    // [combat] ai_max_aggression (2026-10-21): behaviour-tree "AI setting stage" reads as 궁극(4)
    // and the corps progress check loses its stage-based turn skipping (see bt_condition).
    bool ai_max_aggression = false;
    // attack_recheck_fix (2026-10-22, under mission_v2): original tree-1 post-departure recheck bug (#10114/#10115).
    bool attack_recheck_fix = false;
    bool ccz_sprites = false, ccz_hide_model = true, ccz_depth = true, ccz_block = false, ccz_critical = false;     // [ccz] 2026-10-31 user: 조조전 병종 그림, gameplay tab
    bool ccz_far_keep = false;                                              // retired, retained as disabled code path
    // local17 (user 2026-11-10): the changes kept from local16, each behind its own key. Every key defaults to 0 so a
    // fresh install equals v15.7.1; the user enables them one by one. Computer-side rules never reach the player force.
    bool siege_stall_near = false;
    bool retake_adjacent = false;   // [combat] local80: the original area-occupy filter asks radius 2 for a lost first-ring region
    bool gate_intercept = false;    // [combat] user 2026-11-13: a 2,000-soldier 안행 unit stands behind an attacked computer gate
    bool garrison_recall = false;   // [combat] local148: an attacked castle with fewer soldiers than durability calls its own armies home
    bool tribe_terrain_path = false; // [combat] local149: 장사·사이 computer armies route through forest / mountains with a foe within 15 hexes
    bool computer_trade = false;    // [combat] local167: monthly 상순 trade to the least friendly tribe city, 통솔<50 특사/정치 officers
    bool front_hire = false;        // [combat] local167: frontline cities hire only 응원/악주/조타/모집 trait holders
    bool helm_intercept = false;    // [combat] local148: 조타 officers of six river castles sail out to paint the water around attackers of an own port
    bool ranged_facility_kill = false;   // [combat] user 2026-11-13: facilities hit from range can drop to 0 (2A0750 cap)
    bool siege_no_watchtower = false, ai_policy_cap = false;   // [combat] local54; local340: every computer build, no parent
    // 2026-12-07 switch consolidation (user 「하나로 묶어」): [combat] aggression = 컴퓨터 공격성 (ai_max_aggression, attack_eval70,
    // retreat_eval60, ranged_facility_kill, siege_guard; combat_cut and hit_response moved to always on), [combat] neutral_wall = 중립 방벽 돌파 (obstacle,
    // path_wall, wall_age_pick, path_wall_siege, wall_hold_chase). The member flags stay; the two keys set them.
    bool aggression = false, neutral_wall = false;
    bool attack_eval70 = false, retreat_eval60 = false;                     // [combat] attack review 70%, field retreat recheck 60%
    bool path_wall = false, siege_guard = false, supply_relay = false, no_tribe_target = false;                          // [combat] path_wall needs obstacle
    bool wall_age_pick = false, wall_hold_chase = false, path_wall_siege = false;   // [combat] user 2026-11-21 docs/NEUTRAL_WALL_AGE.md: age/count pick (needs path_wall), chase hold (needs obstacle); local316 the fifth army's 충차·투석 companions (needs path_wall)
    bool delegated_exclude = false;                                         // [combat] local18: player delegated corps leave the campaign rules
    bool ai_search2 = true, officer_first = true;                           // [personnel] local56 computer corps (native_corps_domestic.inl)
    bool ai_learn = true;                                                   // [personnel] local150 computer corps learn a tactic instead of the 2nd search
    bool ai_tactic_order = false;   // [combat] local150 computer departures carry tactics in the computer order
    bool tribe_full_sortie = false;   // [combat] s68: a tribe army sent against an intruder leaves with up to 20,000 (tribe_sortie_policy.h)
    bool ai_tactic_rate = false;    // [combat] 2026-12-12 child of ai_tactic_order: tactic roll P (16C830) equal for player and computer
    unsigned ai_tactic_rate_mode = 0;   // 1 = everyone at the computer rate, 2 = everyone at the player rate (key value, 0 = off)
    bool officer_rotation = false;                                          // [combat] 10.9 (was [personnel] local57): native_officer_rotation.inl, combat DLL
    bool governor_lead = false;   // [personnel] local362 computer cities: 【태수우선】 on the idle highest 통솔 daily, no search for governors (native_corps_domestic.inl)
    bool awards_horse = false, awards_v16 = false;                          // [personnel] under awards_ai
    bool merit_bond16 = false;                                              // [personnel] under merit
    bool briefing16 = false;                                                // [game_flow] under advisor_briefing
    bool expert_ingame = false;                                             // [battle_rules] under battle_rules
    bool adjacency_ramp = false;            // [battle_rules] adjramp1226: an army's regional bonus fills region by region (native_adjacency_ramp.inl); not under battle_rules
    unsigned adjacency_ramp_choice = 0;     // key value: 1 = 30 days, 2 = 20, 3 = 10, 4 = 40 (0 = off)
    bool drag_learn_multi = false;                                          // [officer_ui] under drag_learn
    bool auto_search = false, auto_reward = false;                          // [game_flow] main-screen toggles (local17, default off)
    bool hotseat = false;                                                   // [multiplay] hotseat: a second human faction (SAN14_Multiplay.dll, 2026-11-24)
    bool sprite_fallback = false;                                           // [ccz] under ccz_sprites
    bool ccz_bands = false;                                                 // [ccz] bands (2026-11-17 종군 중립군; band_dev_spawn retired local248)
    unsigned band_troops = 3;                                               // [ccz] 1..3 = idle band 300->3000 / 400->4000 / 500->5000 (user 2026-11-19)
    unsigned band_morale = 2;                                               // [ccz] 1..3 = band kill/rout morale x0.5 / x1 / x1.5 (user 2026-11-20)
    bool ambush = false;                                                    // [game_flow] under advisor_briefing (ambush tickets)
    bool destruction_ticket = false;                                        // [game_flow] under ambush: sure-success building destruction tickets
};
#ifdef SPLIT_PACKAGE
inline ModFeatures *package_features;   // the convenience module's (package_core.h); never null while a moved install or hook runs
#define mod_features (*package_features)
#else
inline ModFeatures mod_features;
#endif
// s53e (2026-12-15, refactor1214-11, switch independence): backends that serve switches of other modules ask the hub, not the other
// module's flag (feature_deps D1/D5). The sortie days walk (SAN14F_info.dll, native_sortie_days.inl; report1222-3) fills the screen's
// days for [officer_ui] move_estimate and the route panel for [officer_ui] route_display.
// Read live (both keys switch in the mod window), so no derived field rides in settings_live.
inline bool sortie_days_wanted() {return mod_features.move_estimate || mod_features.route_display;}
#if !defined(SPLIT_COMBAT) && !defined(SPLIT_PACKAGE)   // 2026-11-16: the terrain engine and the season rules are convenience-DLL units only (feature_deps D3)
// The terrain engine is a service (src/terrain_core.h): on while 부동산 개발 is on, or while the 4계절 disaster tiles are on AND the
// season rules can run (season_rules::can_run at the first feature guard pass, before any terrain hook; cleared again when the rules
// fail to install). Without the rules (SAN14_ModPack.dll absent, the time-step CALL taken by another season mod) the tiles have no
// painter, so the engine stays exactly as it was with 부동산 개발 off (interop 2026-11-16: off / DLL absent = original).
// 2026-12-04 (user 「맵에디터가 의존하는 … 부동산개발 … standalone으로 작동하게」): the scenario editor is a third user and needs no
// convenience group (its painted cells are drawn through this engine).
inline bool season_tiles_runnable;
#define SAN14_TERRAIN_CORE_USERS (mod_features.terrain_edit || (mod_features.season_tiles && season_tiles_runnable) || mod_features.scenario_editor)   // src/terrain_core.h
#define SAN14_TERRAIN_CORE_GROUP (mod_features.convenience || mod_features.scenario_editor)
#include "terrain_core.h"
// edui1228-17: abilities and their growth past 100 live in SAN14_ScenarioEditor.dll; what else shows a growth asks this, not the feature.
#define SAN14_ABILITY_PAST_100 (mod_features.stats200_growth)
#endif
inline bool feature_key(const wchar_t *config, const wchar_t *section, const wchar_t *key, bool fallback)
{
    const int legacy = static_cast<int>(GetPrivateProfileIntW(L"features", key, fallback ? 1 : 0, config));
    return GetPrivateProfileIntW(section, key, legacy, config) != 0;
}
// compat1211-13: settings_live.h reads the file into a second copy (the mod window changed it at the title screen).
// compat1211-25: [groups] convenience / ccz / combat load modules and gate their keys at the start, and the mod window says
// 「다음 실행」 for them. settings_live::begin arms the pins once; every later parse (the window's save) reads them as the start did,
// so a changed master no longer switches its keys in the running game. [groups] performance stays a live key.
inline bool group_pin_armed=false;
inline int group_pin_convenience=-1,group_pin_ccz=-1,group_pin_combat=-1;
inline int group_value(int &pin,const wchar_t *key,const wchar_t *config) {
    if(pin>=0)return pin;
    const int v=static_cast<int>(GetPrivateProfileIntW(L"groups",key,1,config));
    if(group_pin_armed)pin=v;
    return v;
}
inline void load_mod_features_into(ModFeatures &f)
{
    wchar_t config[MAX_PATH];
    if (!GetModuleFileNameW(self_module, config, MAX_PATH)) return;
    wchar_t *slash = wcsrchr(config, L'\\'); if (!slash) return; *slash = 0;
    if (wcscat_s(config, L"\\AI_TacticsMod\\기능설정.ini")) return;
    f.convenience = group_value(group_pin_convenience, L"convenience", config) != 0;
    // Analysis: ai_trace=1 observes native behaviour-tree nodes (chained over mod hooks);
    // ai_trace_original=1 additionally publishes no mod hook at all (pure original AI).
    f.ai_trace = dev_group() && GetPrivateProfileIntW(L"diagnostics", L"ai_trace", 0, config) != 0;
    f.army_mod_label = dev_group() && feature_key(config, L"diagnostics", L"army_mod_label", false);   // 2026-12-07
    f.trace_original = f.ai_trace && GetPrivateProfileIntW(L"diagnostics", L"ai_trace_original", 0, config) != 0;
    // ai_trace_capture=1 (local343, user 2026-11-27 "INT3 승인"): INT3 at every original function + turn memory clone (native_ai_trace.inl cap)
    f.ai_trace_capture = f.trace_original && GetPrivateProfileIntW(L"diagnostics", L"ai_trace_capture", 0, config) != 0;
    // ai_trace_seed (local371, user 2026-12-02 "게임 난수도 모드가 조절해봐"): 0 = off, 1 = built-in seed, any other number = that seed.
    f.ai_trace_seed_value = f.trace_original ? static_cast<unsigned>(GetPrivateProfileIntW(L"diagnostics", L"ai_trace_seed", 0, config)) : 0u;
    f.ai_trace_seed = f.ai_trace_seed_value != 0;
    f.scenario_editor_verify = dev_group() && feature_key(config, L"diagnostics", L"scenario_editor_verify", false);
    // The loader loads the editor before this module (module_loader.cpp). Its readiness (Layout hook states) is known only after the
    // loader's Layout publish, later than this read, so the loaded module stands for it: a failed editor initialize leaves the engine on
    // with no marks, which draws the original map (as 부동산 개발 with no edit).
    // Known exception to "editor <-> Convenience only through SAN14_Host.dll" (review M-7, service_contracts.h): only "is the DLL loaded",
    // read before the editor could register anything on the broker; no call goes through it.
    f.scenario_editor = !f.trace_original && GetPrivateProfileIntW(L"scenario_editor", L"enabled", 0, config) != 0 &&
        GetModuleHandleW(L"SAN14_ScenarioEditor.dll") != nullptr;
    f.extra_traits = f.scenario_editor;   // mapfix1230-11 (user 2026-12-30 「기능은 그냥 시나리오 편집기 스위치 하나로만 있어야해」): the editor's, its own key retired and not read
    f.extra_tactics = f.scenario_editor;   // the same
    f.pack_seungrii = f.scenario_editor && feature_key(config, L"scenario_editor", L"pack_seungrii", false);
    f.performance = GetPrivateProfileIntW(L"groups", L"performance", 1, config) != 0;
    const bool on = f.convenience, fast = f.performance;
    // 2026-12-07 (user 「무공 1·2단계 병력 은 그 설치키 스위치에서 선택하게」, 「인구증가배율도 1개키로 합쳐서 거기서 고르면」, 「난입확률도 그
    // 스위치에서바로」): one key holds both the switch and its choice; 0 = off, 1 = the former default (so an older 1 keeps it).
    //   [personnel] merit      0 off, 1..4 = stage 1/2 troops 3000 / 2500 / 2000 / 1500 (merit_troops_level 4..1)
    //   [domestic] population  0 off, 1..3 = x4 / x3 / x2 (population_rate 4..2)
    //   [extensions] duel_relay 0 off, 1 = join 50 %, 2..6 = join 0..40 %, 7..11 = join 60..100 % (duel_relay_gap fixed to none).
    //   compat1211-21: the installer list has no second 50 %, so 7 is its 「난입 60%」 (before: 7 read as 50 %, every label above 40 % was
    //   one step high); an older 12 reads as 100 %.
    const unsigned merit_choice = (std::min)(4u, GetPrivateProfileIntW(L"personnel", L"merit", 1, config));
    f.merit = on && merit_choice != 0;
    f.merit_friendship = false;   // 2026-12-07 retired (user 「논공에 군주친애 군주가족은 퇴역하자. 아무도 안써」); key not read
    f.merit_troops_level = merit_choice ? 5u - merit_choice : 4u;
    f.awards = on && feature_key(config, L"personnel", L"awards", true);
    f.injury = on && feature_key(config, L"personnel", L"injury", true);
    // v12.8: keys absent from older files inherit the switch they were split from.
    f.recruit_ai = on && feature_key(config, L"personnel", L"recruit_ai", feature_key(config, L"personnel", L"recruit", true));   // the computer's own switch: not the report's child
    // 2026-12-07 (user 「명품 자동배분은 코드를 나누자」): independent of the warehouse UI (personnel.awards); with the warehouse off it
    // keeps the warehouse bookkeeping for computer forces only (native_awards.inl award_managed_force).
    f.awards_ai = on && feature_key(config, L"personnel", L"awards_ai", true);
    f.injury_herbal = f.injury;   // 2026-12-07 (user 「그거 두개 합쳐서」): part of 부상 무장 보호 (key retired)
    // s65 (refactor1214-35/36, user 「모드 전투지휘 dll에 합치고 스위치 없애야함」): both run with the mod command [groups] combat; their own keys are retired, not read.
    // audit1226-12: with that switch alone (편의·게임성 off too), as the installer says.
    f.ai_search2 = group_value(group_pin_combat, L"combat", config) != 0;
    f.ai_learn = f.ai_search2;   // local150; 2026-12-07 folded into ai_search2 (key retired)
    f.officer_first = f.ai_search2;
    // 2026-12-06 combat unification stage 3 (COMBAT_REDESIGN 10.9): moved to the combat DLL as [combat] officer_rotation ([personnel] retired).
    f.officer_rotation = feature_key(config, L"combat", L"officer_rotation", false);
    f.governor_lead = on && feature_key(config, L"personnel", L"governor_lead", false);   // local362
    f.domestic = on && feature_key(config, L"domestic", L"domestic", true);
    const unsigned population_choice = (std::min)(3u, GetPrivateProfileIntW(L"domestic", L"population", 1, config));
    f.population = on && population_choice != 0;
    f.population_rate = population_choice ? 5u - population_choice : 4u;
    f.region_officers = on && feature_key(config, L"domestic", L"region_officers", true);
    f.domestic_free = f.domestic;   // 2026-12-07 folded into domestic (key retired)
    // v18.1 (user 2026-12-10 pub1210-3 「지역 내정 초상화와 옆에 관련 개성 뜨는 부분도 전처럼 따로 선택」): new key, because v18 wrote the
    // retired region_officer_traits as 0 into every settings file; a missing key keeps the text on like v18 did.
    f.region_officer_trait_text = f.region_officers && feature_key(config, L"domestic", L"region_officer_trait_text", true);
    f.region_officer_traits = f.region_officer_trait_text;
    f.officer_quick = on && feature_key(config, L"domestic", L"officer_quick", false);   // ui1213-2 모병·훈련담당 바로 임명·해임
    f.area_direct = f.officer_quick;   // march1227-1 (user 2026-12-27): folded into officer_quick, only the camera of 거점 → 지역내정 is left (key retired, not read)
    f.battle_rules = on && feature_key(config, L"battle_rules", L"battle_rules", true);
    f.adjacency_ramp = on && feature_key(config, L"battle_rules", L"adjacency_ramp", false);
    f.adjacency_ramp_choice = f.adjacency_ramp ? (std::min)(4u, GetPrivateProfileIntW(L"battle_rules", L"adjacency_ramp", 0, config)) : 0u;
    f.loyalty = on && feature_key(config, L"officer_ui", L"loyalty", true);
    const int terrain_diag = dev_group() ? mod_setting(L"diagnostics", L"terrain_diag_mode", 0) : 0;
    f.terrain_diag_mode = terrain_diag >= 0 && terrain_diag <= 3 ? static_cast<unsigned>(terrain_diag) : 0u;
    const int season_probe = dev_group() ? mod_setting(L"diagnostics", L"season_probe", 0) : 0;
    f.season_probe = season_probe > 0 && season_probe <= 15 ? static_cast<unsigned>(season_probe) : 0u;
    // [extensions] duel_multi (the multi-duel test feature, local274-288 / v16.6) was removed (user 2026-11-22 「다중일기토 삭제」): the
    // retired key is not read and every duel without a relay stays original. Manual-duel gate (user 2026-11-22 decisions 1-7,
    // docs/MANUAL_DUEL.md section 7; local298-309 the dev-group diagnostic-build key [diagnostics] duel_manual_test / duel_manual_gap,
    // v16.7 user 2026-11-23 「배포해」 → 「시험 기능으로 공개」: gameplay-tab test feature in every build; the retired dev keys are not
    // read): it alone installs the duel_multi module (extras, waiting bars, result hooks) for its relay scenes.
    const unsigned duel_choice = (std::min)(12u, GetPrivateProfileIntW(L"extensions", L"duel_relay", 0, config));
    f.duel_relay = on && duel_choice != 0;
    // local308 (user 「짧은대기 시간을 0.5초부터 0.25초 단위로 설치기에서 드롭다운 형식으로 최대 1.5초까지」), local309 0 = 0.25 s, the v16.7
    // default (user 「0.25초 박자 괜찮네 이대로 배포하자」): read only with the relay on
    // local312 (user 「중간에 넣은 짧은대기 빼고 스피디하게 진행하는거 테스트 해보고 싶어」): 6 = 「없음」, the next 합 at once
    f.duel_relay_gap = f.duel_relay ? 6u : 0u;   // 2026-12-07 (user 「릴레이 일기토 대기도 없애 그냥 없음기본으로」): none, key retired
    // local313 (user 「릴레이일기토 참여율에 확률을 뒀으면 좋겠어 … 최대 두명까지만 물어봐야해 … 확률은 설치기에서 조절할 수 있게하자」,
    // 「릴레이 일기토에종속기능으로 연결되어야해」): the two strongest same-force commanders within 2 hexes are each asked once at
    // value * 10 %; a refusal leaves that place empty. A child of duel_relay: read only with the relay on (2026-12-17 user 「난입 확률 기본값 100%로 배포해」: the list's default is 11 = 100 %).
    f.duel_relay_join = f.duel_relay ? (duel_choice == 1 ? 5u : duel_choice <= 6 ? duel_choice - 2u : (std::min)(10u, duel_choice - 1u)) : 0u;
    // local447 (user 2026-12-08 「1단계 바로 구현」, MANUAL_DUEL 10-20): one side tracking camera from the first hold to the duel end and
    // the hit feel (hit-stop, shake, punch zoom). Off = the relay's earlier cameras exactly.
    f.duel_relay_cam = f.duel_relay && feature_key(config, L"extensions", L"duel_relay_cam", false);
    // [groups] modpack was the master of the 「180(wprkfdid12-ux) 모드팩 호환」 tab (user 2026-11-13), its keys in [season] (a dev-tab
    // [diagnostics] key the fallback): season_map (ground bake) > season_weather (rules) > disaster / damage / news / domestic / cloud /
    // tiles. Retired 2026-12-04 (user 「멀티플레이 180 탭 퇴역시키고」, 「그 둘은 코드로 남겨서 나중에 업그레이드」): the tab and
    // SAN14_ModPack.dll leave the package and no [groups] modpack / [season] key is read; the season code stays for a later upgrade.
    f.season_map = f.season_weather = f.season_disaster = f.season_damage = f.season_news = f.season_domestic = f.season_cloud = f.season_tiles = false;
    f.season_fire = false;   // local133 (user 2026-11-14 "비표시 빼자, 홍수랑 결빙만", "결빙타일을 만들어서 대하를 바꾸면"): no weather fire rule (the game's own fire stays)
    f.season_rain = false;   // local133: no rain layer (the rain picture is off; the rules still keep their weather)
    f.building_destruction_all = on && feature_key(config, L"stratagem", L"building_destruction_all", false);
    f.building_destruction_boost = on && feature_key(config, L"stratagem", L"building_destruction_boost", true);   // local92
    f.diplomacy_counterturn = on && feature_key(config, L"diplomacy", L"diplomacy_counterturn", false);
    f.damage_preview = on && feature_key(config, L"officer_ui", L"damage_preview", true);
    // local400 (user 2026-12-06 「개성9칸은 퇴역시키고 아예 맵에디터랑 통합하자」, 「200스탯 상한도 퇴역하고 맵에디터에 통합해」): the 개성 9칸 and
    // 능력치 상한 200 keys are retired; both stand whenever the scenario editor is on (its own switch), also with every AI group off.
    f.traits9 = f.scenario_editor;
    f.tooltip_collab = on && feature_key(config, L"extensions", L"tooltip_collab", true);
    f.stats200 = f.scenario_editor;   // local400: the editor's (key retired)
    f.stats200_growth = f.stats200;   // indep1222-8: with every AI group off too. 2026-12-07 (user 「시나리오 에디터에 … 거기로 설명을 옮기고 여기선 퇴역」): part of the editor, key retired
    f.battle_deaths = on && feature_key(config, L"extensions", L"battle_deaths", true);
    f.speed_buttons = on && feature_key(config, L"game_flow", L"speed_buttons", true);
    f.occupy_fast = on && feature_key(config, L"game_flow", L"occupy_fast", true);
    f.fast_save = fast;   // 2026-12-09 게임 렉 제거 (see below): moved from the convenience group, [game_flow] fast_save retired
    f.caravan_stay = on && feature_key(config, L"game_flow", L"caravan_stay", false);
    f.hire_editor = on && feature_key(config, L"game_flow", L"hire_editor", false);
    f.auto_search = on && feature_key(config, L"game_flow", L"auto_search", false);
    f.auto_reward = on && feature_key(config, L"game_flow", L"auto_reward", false);
    f.hotseat = false;   // retired 2026-12-04 with the 멀티플레이 tab (SAN14_Multiplay.dll out of the package); key no longer read, code kept
    f.advisor_briefing = on && feature_key(config, L"game_flow", L"advisor_briefing", false);
    // hireadv1218-5 (user 2026-12-18 「등용보조를 등용조언으로 군사보고 밑에다가 종속키로」): the adviser speaks there, so it needs his report.
    f.recruit = f.advisor_briefing && feature_key(config, L"personnel", L"recruit", true);
    f.scenery_skip = f.advisor_briefing;   // local99: no own key; the briefing topic "명승지 발견" decides at run time
    f.terrain_edit = f.advisor_briefing && feature_key(config, L"real_estate", L"terrain_edit", false);
    // 2026-12-09 게임 렉 제거 (user 「스위치 다 퇴역시키고 렉제거 하나로 합치고 싶어」, 「성7칸도 렉제거에 넣는게 맞아 게임성이 아니라 원래
    // 규칙인데 우리모드가 그걸 잘못계산하고있어서 바로잡은거니까」): [groups] performance alone switches every acceleration. The child keys
    // ([performance] fast_menu / area_index / path_fast / path_alt / sort_cache / path_city_ring / appear_batch / rank_fast / face_keep /
    // face_prefetch / distance / name_lookup / layout_keep, [progress_native] geometry, [game_flow] fast_save) are retired and not read.
    // Off = the original for all of them. The flags stay apart because each module still owns its hooks and its own guard refusal.
    f.fast_menu = fast;        // 2026-10-23: map menu click wait (native_fast_menu.inl)
    f.area_index = fast;       // 2026-10-25: area cell lists (native_area_index.inl)
    f.path_fast = fast;        // 2026-10-25: path search frame (native_path_fast.inl)
    f.path_alt = fast;         // 2026-12-08: landmark bound, computer forces only
    f.sort_cache = fast;       // 2026-12-08: one leadership value per unit sort (slow1208 turn-start freeze)
    f.path_city_ring = fast;   // 2026-12-09: city 7 cells refused at any distance (18B410 distance clause); own cities too (hl1210-21)
    f.appear_batch = fast;     // 2026-10-25: 0-day army appearance batches
    f.rank_fast = fast;        // local382: officer move rank comparator (native_rank_fast.inl)
    f.face_keep = fast;        // 2026-10-25: army flag faces stay loaded
    f.face_prefetch = fast;    // 2026-10-25: faces requested ahead (runs inside appear_batch's frame)
    f.strategy_chain = fast;   // 2026-12-09 perf1209-2: strategy-phase hand-over between computer forces without the two waiting frames
    f.stat_exp = on && feature_key(config, L"officer_ui", L"stat_exp", false);
    f.dispatch_days = on && feature_key(config, L"officer_ui", L"dispatch_days", false);
    f.move_estimate = on && feature_key(config, L"officer_ui", L"move_estimate", false);
    f.encircle_helper = on && feature_key(config, L"officer_ui", L"encircle_helper", false);
    f.group_board = on && feature_key(config, L"officer_ui", L"group_board", false);
    f.board_routes = f.group_board && feature_key(config, L"officer_ui", L"board_routes", false);
    f.route_display = on && feature_key(config, L"officer_ui", L"route_display", false);
    f.mediation_plus = on && feature_key(config, L"officer_ui", L"mediation_plus", false);
    f.drag_learn = on && feature_key(config, L"officer_ui", L"drag_learn", false);
    f.lord_change = on && feature_key(config, L"officer_ui", L"lord_change", false);
    f.officer_filter = on && feature_key(config, L"officer_ui", L"officer_filter", false);
    f.native_panel_test = dev_group() && feature_key(config, L"diagnostics", L"native_panel_test", false);
    f.tactic_priority = on && feature_key(config, L"officer_ui", L"tactic_priority", false);
    const bool ccz = group_value(group_pin_ccz, L"ccz", config) != 0;
    f.ccz_sprites = on && ccz && feature_key(config, L"ccz", L"ccz_sprites", false);   // draw 조조전 unit sprites
    f.ccz_hide_model = f.ccz_sprites;
    f.ccz_depth = f.ccz_sprites;
    f.ccz_far_keep = false;
    f.ccz_block = on && ccz && feature_key(config, L"ccz", L"ccz_block", false);
    f.ccz_critical = on && ccz && feature_key(config, L"ccz", L"ccz_critical", false);
    f.distance = fast;      // 2026-12-09 게임 렉 제거 (keys retired, see above)
    f.name_lookup = fast;
    f.layout_keep = fast;
    // 2026-12-07 switch consolidation (user 「출진 편성 … 공성군 호위 요격과 그 거리 이것들 모드 전투 지휘 하나로 묶어 … 플레이어가 선택할 수 있는건
    // 사기 회복, 거점 수복, 공성 분견대, 관문 요격, 조타 요격, 장수 전선 배치, 전법 우선순위, 컴퓨터 교역, 이민족 성 공격 금지 그리고 하나로묶은
    // 중립방벽돌파 또 하나로 묶은 컴퓨터 공격성 … 나머지 다 모드지휘로 합쳐. 위임군단 방침지키기는 … 모드지휘로」; docs/COMBAT_REDESIGN.md 10.20):
    // the keys below are retired (not read); the always-on ones are on whenever the combat DLL is loaded ([groups] combat).
    // aggression / neutral_wall: code default off (the safe value, as attack_eval70 / path_wall were); the installer writes 1.
    f.aggression = feature_key(config, L"combat", L"aggression", false);
    f.neutral_wall = feature_key(config, L"combat", L"neutral_wall", false);
    f.ai_wall_block = true;
    // 2026-11-30 combat redesign stage 1 (user 「맞음, 구현 시작」): ai_build_control replaces ai_catapult_block, siege_no_catapult,
    // siege_no_trap and siege_no_build (retired, not read). Code default off; the installer default is on.
    // 2026-12-06 combat unification stage 1 (COMBAT_REDESIGN 10.9, user 「건설루트는 모드가 무조건 지휘」): always on, key retired.
    f.ai_build_control = true;
    // local351 (user 2026-12-01 「군사행동은 그냥 우리모드가 장악하고싶어」, 「포화출진때 성에 4000명 남겨야지」): code default off.
    // 2026-12-06 combat unification stage 4 (COMBAT_REDESIGN 10.9): the layer is the combat DLL's own commander, always on (key
    // retired). Its address gate (feature_off 93) still turns it off, and then the original tree commands.
    f.military_layer = true;
    // local367 (user 2026-12-02 「공성군세 출발하면 1000명 봉시/장사/추행진 … 3부대정도 나가서 공성목표 인접거점을 … 점령」): code default off.
    f.siege_detachments = feature_key(config, L"combat", L"siege_detachments", false);   // 10.9: no parent key (the layer is always on)
    f.saturated_departures = true;
    // s65 (refactor1214-34, user 「그거 설치기에 스위치 생겨야함 편의성탭으로」): a switch of its own again, under a new key because older files hold the retired
    // [combat] district_intercept_block as 0. A missing key keeps the limit on, as it was with the mod command. Read by both modules: the
    // departure gate 1EC890 (combat DLL, or this one without it) and the transport condition ask the switch on every use.
    f.district_intercept_block = f.convenience && feature_key(config, L"game_flow", L"district_policy", true);
    // 2026-12-07 (user 「플레이어 병참선 차단은 이미 전투지휘모드에 … 굳이 따로 나와 있어야하나」, 「피격대응은 … 모드지휘에 자동으로 합쳐진거지?」):
    // both are part of the mod command, always on - every computer army's cut try (the retake cutter too) and the hit records that
    // neutral_wall (hit_wanted, facility hits) relies on.
    f.combat_cut = true;
    f.hit_response = true;
    f.obstacle = f.neutral_wall;
    f.recall_veto = true;
    f.sortie_formation = true;
    // stage 1: the forty-day stationary retreat is always on (key retired, not read); the flag stays for address gate 83.
    f.stationary_retreat = true;
    f.morale = feature_key(config, L"combat", L"morale", true);
    f.mission_v2 = true;   // 10.9 stage 4: always on (key retired); its children are top-level combat keys
    f.ai_max_aggression = f.aggression;
    f.attack_recheck_fix = f.mission_v2;   // no own key: part of mission_v2 (installer catalog unchanged)
    // local17 keys (user 2026-11-10), all default 0.
    // local340 (user 2026-11-26 「망루 투석대 뭐 그거 건설 금지하면 확실히 아예 모든 건설에서 빠져야해」): the watchtower ban reaches
    // every computer build, the original's included (투석대 and traps: ai_build_control).
    f.siege_no_watchtower = false;   // local54; 2026-12-07 retired: 망루·투석대 are always banned (build_kind_banned)
    // local156/158 capped 지세연구 (effect 24) under siege_no_catapult; 투석대 is opened by effect 13, so the cap never kept it
    // closed. Stage 1 retires siege_no_catapult and keeps the cap off; stage 6 (ai_policy_siege) removes its code.
    f.ai_policy_cap = group_value(group_pin_combat, L"combat", config) != 0;   // 2026-12-09: effect 13 (시설개발) cap, no own key: part of the mod command (user 「새키 만들지 말고 전투 dll 모드군단지휘인가 거기에 그냥 합쳐」, COMBAT_REDESIGN 10.22)
    f.retake_adjacent = feature_key(config, L"combat", L"retake_adjacent", true);   // local84
    f.gate_intercept = feature_key(config, L"combat", L"gate_intercept", true);   // user 2026-11-13: 안행 2,000 behind an attacked gate
    f.garrison_recall = true;   // local148: soldiers above durability while attacked
    f.computer_trade = feature_key(config, L"combat", L"computer_trade", true);   // local167
    f.front_hire = true;   // local167
    f.helm_intercept = feature_key(config, L"combat", L"helm_intercept", true);   // local148: 조타 ships paint the water near an attacked port
    f.ranged_facility_kill = f.aggression;   // user 2026-11-13
    f.siege_stall_near = true;   // 10.9 stage 4: always on (key retired)
    f.attack_eval70 = f.aggression;
    f.retreat_eval60 = f.aggression;
    f.path_wall = f.neutral_wall;
    f.wall_age_pick = f.neutral_wall;     // docs/NEUTRAL_WALL_AGE.md 3절
    f.wall_hold_chase = f.neutral_wall;   // 4절
    f.path_wall_siege = f.neutral_wall;   // 5절 (local316, replaces wall_age_siege)
    // [combat] ship_repair_strike (local226) removed in v16.6 (user 2026-11-21 「그거 지우자」): retired, not read.
    f.siege_guard = f.aggression;
    f.siege_guard_range = 2;   // 2026-12-07: fixed at the user's value (key retired)
    f.supply_relay = true;
    f.no_tribe_target = feature_key(config, L"combat", L"no_tribe_target", true);
    f.tribe_full_sortie = feature_key(config, L"combat", L"tribe_full_sortie", false);   // s68 refactor1214-50 (off = the original number)
    f.tribe_terrain_path = true;   // local149
    f.ai_tactic_order = feature_key(config, L"combat", L"ai_tactic_order", true);   // local150
    // 2026-12-12 (user 「1안은 플레이어 전법발동률을 컴퓨터군단 수준으로 … 2안은 컴퓨터 군단 전법발동률을 난이도 무관하게 플레이어수준으로」):
    // a switch with a value list, 0 off, 1 / 2 the two plans; read only under the parent (native_tactic_rate.inl).
    f.ai_tactic_rate = f.ai_tactic_order && feature_key(config, L"combat", L"ai_tactic_rate", false);
    f.ai_tactic_rate_mode = f.ai_tactic_rate ? (std::min)(2u, GetPrivateProfileIntW(L"combat", L"ai_tactic_rate", 0, config)) : 0u;
    // local94 (user 2026-11-12 "이건 선택사항이 아니잖아 ... 항상 제외로 고정"): no longer an option. A delegated corps of
    // the player force never takes the computer sortie/campaign rules; the key is not read.
    f.delegated_exclude = true;
    f.awards_v16 = f.awards_ai;   // 2026-12-07 folded into awards_ai (key retired)
    f.awards_horse = f.awards_ai;   // 2026-12-07 folded into awards_ai (key retired)
    f.merit_bond16 = false;   // 2026-12-07 retired with merit_friendship; key not read
    f.briefing16 = f.advisor_briefing;   // 2026-12-07 folded into advisor_briefing (key retired)
    f.expert_ingame = f.battle_rules;   // 2026-12-07 folded into battle_rules (key retired)
    f.drag_learn_multi = f.drag_learn;   // 2026-12-07 folded into drag_learn (key retired)
    f.sprite_fallback = f.ccz_sprites && feature_key(config, L"ccz", L"sprite_fallback", false);
    // 2026-11-18 user: 의용병 무리 moved to the gameplay tab (convenience group); the [ccz] group no longer gates it. The key stays
    // [ccz] bands (saved settings keep working). Pictures follow 조조전 병종 그림: on = sprites, off = CCZ portrait on the flag.
    f.ccz_bands = on && feature_key(config, L"ccz", L"bands", false);   // docs/NEUTRAL_BANDITS.md (local248: band_dev_spawn retired)
    // 2026-12-07 (user 「의용병무리 병력 사기변화랑 1개 종속키에서 둘다 각각 선택하게」): [ccz] band_setting 1..9 = troops x morale.
    // 2026-12-09 (user 「300~ 500명 시작 선택하는게 아니라 랜덤하게」): troops are random per band in SAN14_CCZ.dll (band_troops still sent,
    // ignored there); the installer keeps writing 7/8/9 = morale weak/normal/strong (an existing value never changes). Default 8 = normal.
    {
        const unsigned band = (std::max)(1u, (std::min)(9u, GetPrivateProfileIntW(L"ccz", L"band_setting", 8, config)));
        f.band_troops = (band - 1) / 3 + 1;
        f.band_morale = (band - 1) % 3 + 1;
    }
    f.ambush = f.advisor_briefing && feature_key(config, L"game_flow", L"ambush", false);
    f.destruction_ticket = f.ambush;   // user 2026-11-13; 2026-12-07 (user 「군사제안도 종속 2개로 두지말고 1개로 합쳐」): part of the 군사 제안 switch, key retired
    // retired 2026-10-28 (mission_v2 conflict); keys no longer read
    f.departures = f.group_advance = f.support = false;
}
inline void load_mod_features() {load_mod_features_into(mod_features);}
inline int game_day();
#ifdef AWARD_WAREHOUSE
static void award_ai_city(Obj city);
static void award_synchronize();
#endif

// Decision labels for ai_trace: the convenience module reads them after each traced node call on the
// same AI thread (SAN14CombatTraceStep). Off until the trace asks for them.
inline volatile LONG mod_step_wanted;
inline __declspec(thread) char mod_step_text[160];
inline __declspec(thread) unsigned mod_step_length;
[[maybe_unused]] inline bool mod_step(const char *name) {
    if(!mod_step_wanted || !name)return true;
    size_t n=strlen(name);
    if(mod_step_length+n+2>=sizeof(mod_step_text))return true;
    if(mod_step_length)mod_step_text[mod_step_length++]=';';
    memcpy(mod_step_text+mod_step_length,name,n);mod_step_length+=static_cast<unsigned>(n);mod_step_text[mod_step_length]=0;
    return true;
}
#ifndef NO_RUNTIME_LOG
// User 2026-10-29: logger cost only; includes lock wait and IO, including perf_*.
namespace log_perf {
alignas(8) inline volatile LONG64 calls,total_us,max_us;
inline const LONGLONG frequency=[] {LARGE_INTEGER f={};QueryPerformanceFrequency(&f);return f.QuadPart?f.QuadPart:1;}();
struct Sample {
    LARGE_INTEGER start;
    Sample(){QueryPerformanceCounter(&start);}
    ~Sample(){
        LARGE_INTEGER end;QueryPerformanceCounter(&end);
        LONG64 us=(end.QuadPart-start.QuadPart)*1000000/frequency;
        InterlockedIncrement64(&calls);InterlockedAdd64(&total_us,us);
        LONG64 old=InterlockedCompareExchange64(&max_us,0,0);
        while(us>old){LONG64 seen=InterlockedCompareExchange64(&max_us,us,old);if(seen==old)break;old=seen;}
    }
};
}
#ifdef SPLIT_PACKAGE
// s52a (2026-12-15): the log day is the convenience module's (core.runtime log_day_cell), so a moved module's per-day buckets and
// game_day() see and write the same day as before the move. Unbound = this package's own cell.
inline volatile LONG package_own_log_day = -1;
inline volatile LONG *package_log_day = &package_own_log_day;
#define log_day (*package_log_day)
#else
inline volatile LONG log_day = -1;
#endif
#ifdef SPLIT_PACKAGE
// The convenience module's writer (core.runtime log; it checks [diagnostics] enabled and records mod_step itself). nullptr = not bound.
inline void (__cdecl *package_log)(const char *kind,unsigned army,unsigned value,unsigned hex);
inline void write_log_event(const char *kind, unsigned army = 0, unsigned value = 0, unsigned hex = 0) {if(package_log)package_log(kind,army,value,hex);}
#define log_event(...) do {if(package_log)write_log_event(__VA_ARGS__);}while(0)
#else
inline void write_log_event(const char *kind, unsigned army = 0, unsigned value = 0, unsigned hex = 0)
{
    log_perf::Sample perf_sample;
    if(strncmp(kind,"build_skip",10))mod_step(kind);
    AcquireSRWLockExclusive(&log_lock);
    {
        char line[256];
        SYSTEMTIME t; GetLocalTime(&t);
        // Last game day read by game_day() on an AI thread (ai_trace's calendar); no game call here,
        // since the loader worker also logs.
        int day = static_cast<int>(log_day);
        int n = sprintf_s(line, "%04u-%02u-%02u %02u:%02u:%02u day=%d thread=%lu %s army=%u value=%u hex=%u\r\n",
                          t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond,
                          day, GetCurrentThreadId(), kind, army, value, hex);
        if (n > 0) log_queue.push(log_path,line,static_cast<DWORD>(n),reuse_log_handle!=0);
    }
    ReleaseSRWLockExclusive(&log_lock);
    // The game's exit tears the effects down (foam_destroy, the log readers' orderly-exit mark) shortly before the process ends.
    if(!strcmp(kind,"foam_destroy") || !strncmp(kind,"exception",9))log_queue.flush();
}
// Skip formatting, locks, IO and log-only argument evaluation in normal play.
#define log_event(...) do {if(diagnostic_logging)write_log_event(__VA_ARGS__);}while(0)
#endif   // SPLIT_PACKAGE
#else
// No logger, log paths, locks, formatting or argument evaluation in release.
#define log_event(...) do {if constexpr(false)runtime_log_discard(__VA_ARGS__);}while(0)
#endif
// compat1210g-19 (user 2026-12-11 「이민족 모드 깔리면 우리 모드의 이민족공격금지는 자동으로 해제되어야해」, 「호환 훅코드는 게임켜서 상대코드를
// 감지하면 우리가 작동시키는거야」): while sam14 이민족 모드 runs and lets the computer attack the tribes (compat_ijok.h), [combat]
// no_tribe_target is off. The user's key is left as it is; without the running mod the ban stands. s68: asked live (that mod decides some
// seconds after the start), no longer kept from the first use.
inline bool no_tribe_target_on()
{
    if (!mod_features.no_tribe_target) return false;
    const compat_ijok::Seen seen = compat_ijok::see();
    if (!seen.loaded) return true;
    const unsigned mode = compat_ijok::mode_of(seen);
#ifndef NO_RUNTIME_LOG
    static volatile LONG logged;   // state + 1 | mode << 8: one line per change
    const LONG now = static_cast<LONG>((compat_ijok::state_of(seen) + 1u) | (mode << 8));
    if (InterlockedExchange(&logged, now) != now) log_event(mode ? "compat_ijok_tribe_release" : "compat_ijok_tribe_ban", mode, static_cast<unsigned>(seen.status), static_cast<unsigned>(seen.ai));
#endif
    return mode == 0;
}

// game-day service (W4-6): the calendar day, read on the calling game thread; it also feeds the log's day= column.
inline int game_day() {
    Obj context = pointer(world(),0x871E8);
    int day = fn<int(__fastcall *)(Obj)>(GA(GA_32DD00))(context+0x34);
#ifndef NO_RUNTIME_LOG
    InterlockedExchange(&log_day, day);
#endif
    return day;
}
inline bool valid(Obj obj)
{
    return obj != nullptr && fn<int(__fastcall *)(Obj)>(GA(GA_331780))(obj) != 0;
}
inline Obj table(unsigned offset, unsigned id, unsigned maximum)
{
    Obj root = world();
    return root && id <= maximum ? pointer(root, offset + id * 8) : nullptr;
}
inline unsigned army_force(Obj army)
{
    return fn<unsigned(__fastcall *)(Obj)>(GA(GA_22E690))(army);
}
inline unsigned player_force()
{
    Obj root = world();
    if (!root) return 0;
    Obj game_context = pointer(root, 0x871E8);
    if (!game_context) return 0;
    Obj force = fn<Obj(__fastcall *)(Obj)>(GA(GA_330B90))(game_context);
    if (!valid(force)) return 0;
    auto get_id = *reinterpret_cast<unsigned(__fastcall **)(Obj)>(pointer(force, 0) + 0x60);
    unsigned id = get_id(force);
    return id > 0 && id < 52 ? id : 0;
}
// tribe_hands_off (user 2026-11-22 "이민족 요격명령도 원작으로 두자. 그냥 이민족 세력에는 모드가 아예 개입하지마"): the five tribes
// 산월·강·오환·남만·선비 are forces 46..50 (force vtable +0x60, rules_tribes §1; 51 = bandits stays as before). Every computer
// rule (army orders, per-force ticks, domestic tick, injury protection, herb / policy planning) leaves them to the original.
inline bool tribe_force_id(unsigned id) { return id >= 46 && id <= 50; }
inline bool tribe_force_object(Obj force)
{
    // Identity against the force table slots 46..50 (world+0xDF30), as the other force-id loops here do.
    if (!valid(force)) return false;
    for (unsigned id = 46; id <= 50; ++id)
        if (table(0xDF30, id, 51) == force) return true;
    return false;
}
inline bool tribe_person(Obj person)
{
    return valid(person) && tribe_force_object(fn<Obj(__fastcall *)(Obj)>(GA(GA_22E450))(person));
}
inline bool observer_mode()
{
    // Demo/spectator has an explicit zero controlling-force field. A failed
    // player lookup alone must not turn an unknown context into an all-AI game.
    Obj root = world();
    Obj context = root ? pointer(root, 0x871E8) : nullptr;
    return context != nullptr && context[0x3A] == 0;
}

struct Link { Obj value; Link *next; };
struct GameList { Obj vtable; unsigned *handle; };
inline void manager_lock()
{
    if (dword(image, GA(GA_27D4100))) EnterCriticalSection(reinterpret_cast<CRITICAL_SECTION *>(image + GA(GA_27D4108)));
}
inline void manager_unlock()
{
    if (dword(image, GA(GA_27D4100))) LeaveCriticalSection(reinterpret_cast<CRITICAL_SECTION *>(image + GA(GA_27D4108)));
}
inline void list_init(GameList &list, unsigned vtable = GA(GA_1346670))
{
    list.vtable = image + vtable; list.handle = nullptr;
    fn<void(__fastcall *)(GameList *)>(GA(GA_1AC60))(&list);
}
inline void list_free(GameList &list) { fn<void(__fastcall *)(GameList *)>(GA(GA_1BFFF0))(&list); }
inline bool list_add(GameList &list, Obj obj)
{
    if (!list.handle) return false;
    manager_lock();
    Obj entry = fn<Obj(__fastcall *)(Obj, unsigned, unsigned char)>(GA(GA_18D50))(image + GA(GA_27D4130), *list.handle, 1);
    if (entry) *reinterpret_cast<Obj *>(entry) = obj;
    manager_unlock();
    return entry != nullptr;
}
inline Link *list_first(GameList &list)
{
    if (!list.handle || !pointer(image, GA(GA_27D4138)) || *list.handle >= dword(image, GA(GA_27D4170))) return nullptr;
    Obj heads = pointer(image, GA(GA_27D4140));
    return heads ? *reinterpret_cast<Link **>(heads + *list.handle * 8) : nullptr;
}

#include "native_patch_core.inl"   // stateless patch helpers shared by every unit (2026-11-16 refactor)
#ifndef SPLIT_PACKAGE
#include "settings_live.h"   // compat1211-13: mod window changes reach the running game (needs ModFeatures and log_event above)
#endif
