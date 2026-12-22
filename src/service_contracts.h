#pragma once
// Contracts between modules, offered through SAN14_Host.dll's service broker (host_api.h, 2026-12-12).
// One header for both sides: a record or a table is defined here once (it used to be written twice, scenario_editor_dll.cpp marks::Pending
// and native_terrain_edit.inl ExternalMark). Rules: C ABI only (each DLL has its own CRT: no std types, no exceptions across a call),
// every table starts with uint32_t size, fields are only appended; an incompatible change gets a new version number.
// AI-CONTRACT [ABI]: these records and tables cross DLLs built with their own static CRT. Change a field only by appending it (the size
// says who has it) or by a new version beside the old one; never reorder, resize or retype a field, and never let a C++ exception or a
// std type through: every entry a provider puts here catches everything itself and returns its "nothing" answer (false / 0 / no effect).
// Consumers: src/host_links.h through src/host_services.h (get/list/Ref). The old exports and the lookup by DLL name that went with them
// are gone since refactor stage 3 (s70, after public v18.4).
// Known exception, still found by DLL name (review M-7): Convenience's settings read takes "SAN14_ScenarioEditor.dll is loaded" as the
// editor's readiness (native_core.inl, read before the editor could register anything; a name check, no function is called).
// The editor's overlay order went to overlay.first below (refactor stage 4.7, 2026-12-14).
#include <stdint.h>

// ---- terrain.marks v2: provider SAN14_Convenience.dll (terrain engine), consumer the scenario editor. Game UI thread.
// v1 was the plain mark (no height). Each call does nothing while the terrain engine is off (the real-estate development feature off and no editor marks).
#define SAN14_SVC_TERRAIN_MARKS "terrain.marks"
static const uint32_t san14_terrain_marks_version=2;
struct San14TerrainMark {uint32_t hex;uint8_t next,original;int16_t height;};   // height: heightmap units -3000..3000, 0 = none
static_assert(sizeof(San14TerrainMark)==8,"terrain.marks record: u32 hex, u8 next, u8 original, i16 height");
struct San14TerrainMarksV2 {
    uint32_t size;
    void (__cdecl *mark)(unsigned hex,unsigned next,unsigned original);       // one cell, no height
    void (__cdecl *marks)(const San14TerrainMark *marks,unsigned count);      // one flush: one world check, one renderer batch
    void (__cdecl *sync)(unsigned new_world);                                 // the world check without the real-estate development feature's hooks
};
// Appended 2026-12-21 (te1221 round 1): the same table with two more entries at its end. The broker hands out a table whose size is at
// least sizeof(San14TerrainMarksV2), so a consumer keeps asking for San14TerrainMarksV2 and reads these only when size says they are there
// (san14_terrain_marks_more); an older provider stays usable without them.
struct San14TerrainMarksV2More {
    uint32_t size;
    void (__cdecl *mark)(unsigned hex,unsigned next,unsigned original);
    void (__cdecl *marks)(const San14TerrainMark *marks,unsigned count);
    void (__cdecl *sync)(unsigned new_world);
    void (__cdecl *marks_ex)(const San14TerrainMark *marks,const uint8_t *flags,unsigned count);   // marks() with one San14MarkFlags byte a mark
    float (__cdecl *ground)(unsigned hex);   // the drawn ground height at the cell's centre now (heightmap units); -1e30 = not known
};
inline const San14TerrainMarksV2More *san14_terrain_marks_more(const San14TerrainMarksV2 *t) {
    return t && t->size>=sizeof(San14TerrainMarksV2More)?reinterpret_cast<const San14TerrainMarksV2More *>(t):nullptr;
}
// marks_ex flags: the edge softness of the cell (the renderer's kernel radius) and the place pads (terrain_render pad_on).
// 16 / 32 (2026-12-21 te1221, user 「1헥스 내에서 울퉁불퉁한걸 평탄화 … 랜덤으로 준다거나 아예 flat하게」): inside the cell flat / bumpy.
// 64 (te1221 round 2, 판정만 / 그림만): next is the drawn terrain and differs from the cell's rule value on purpose; the world check keeps it.
enum San14MarkFlags : uint8_t {San14MarkEdgeNarrow=1,San14MarkEdgeWide=2,San14MarkEdgeMask=3,San14MarkPadForce=4,San14MarkPadOff=8,
    San14MarkInnerFlat=16,San14MarkInnerRough=32,San14MarkInnerMask=48,San14MarkLook=64};
// Appended 2026-12-21 (te1221 round 2, 원작 지형 가져오기·붙이기 / 지도 전체 다시 다듬기): the table once more with three entries at its end,
// read only when size says they are there (san14_terrain_marks_copy). source[i] = the cell whose original relief and ground pattern mark i
// takes (low 16 bits, 0xFFFF none) and the level it is raised by (high 16 bits, signed heightmap units). retouch() works every edited
// cell out again (heights, shores, place pads). original_ground(hex) = the original 5x5 mean height at the cell's centre.
struct San14TerrainMarksV2Copy {
    uint32_t size;
    void (__cdecl *mark)(unsigned hex,unsigned next,unsigned original);
    void (__cdecl *marks)(const San14TerrainMark *marks,unsigned count);
    void (__cdecl *sync)(unsigned new_world);
    void (__cdecl *marks_ex)(const San14TerrainMark *marks,const uint8_t *flags,unsigned count);
    float (__cdecl *ground)(unsigned hex);
    void (__cdecl *marks_copy)(const San14TerrainMark *marks,const uint8_t *flags,const uint32_t *source,unsigned count);
    void (__cdecl *retouch)();
    float (__cdecl *original_ground)(unsigned hex);
};
constexpr uint32_t San14CopyNone=65535u;   // "no copy source" (decimal: check_addresses rule (b) reads 0xFFFF as an RVA)
inline const San14TerrainMarksV2Copy *san14_terrain_marks_copy(const San14TerrainMarksV2 *t) {
    return t && t->size>=sizeof(San14TerrainMarksV2Copy)?reinterpret_cast<const San14TerrainMarksV2Copy *>(t):nullptr;
}

// ---- editor.session v1: provider the scenario editor, consumers in SAN14_Convenience.dll (advisor overlay, auto commands). Any thread.
#define SAN14_SVC_EDITOR_SESSION "editor.session"
static const uint32_t san14_editor_session_version=1;
struct San14EditorSessionV1 {
    uint32_t size;
    bool (__cdecl *active)();   // true while an edit panel stands (300 ms heartbeat)
};

// ---- title.menu v1: extension point of the title screen (SAN14_Convenience.dll native_ccz_title.inl). Original UI thread.
// The screen has one row for extensions today ("Scenario edit", node 39). The row belongs to the first entry (registration order) that
// has all three functions, looked up again when the broker changes; that entry's ready() then shows or hides the row, and its request()
// and idle() get the presses, so the row and its presses always go to the same entry. A second entry is not shown while the first one
// is registered, even when the first is not ready.
#define SAN14_EXT_TITLE_MENU "title.menu"
static const uint32_t san14_title_menu_version=1;
struct San14TitleEntryV1 {
    uint32_t size;
    bool (__cdecl *ready)();     // the row is shown only while true
    bool (__cdecl *request)();   // row pressed; true = the caller runs the original new game handler
    void (__cdecl *idle)();      // the title menu has been idle for 2 s (a pending request is dropped)
};

// ---- item.extra_trait v1: extension point of the treasure (myeongpum) board (native_awards.inl). kind 0 = post, 1 = treasure; 0 = no trait.
// The board shows the first nonzero answer.
#define SAN14_EXT_ITEM_TRAIT "item.extra_trait"
static const uint32_t san14_item_trait_version=1;
struct San14ItemTraitV1 {
    uint32_t size;
    unsigned (__cdecl *trait)(unsigned kind,unsigned id);
};

// ---- core.* v1 (2026-12-14, refactor stage 1.5): the subscription services of core_services.h, opened to feature packages (SAN14F_*.dll).
// The extension points belong to SAN14_Convenience.dll: its prepare takes every entry registered before it into the same list as its own
// modules (core_ext.h), so a package's work runs where a built-in module's would (call order = order, then registration order; the
// built-in modules come first among equal orders). Entries added after that prepare wait for the next start (the lists are read without
// a lock), and a withdrawn entry keeps running until then: a package switches its work off through active(). Every entry: owner 1..31
// printable ASCII characters (the svc_install hash and the logs name it), run/draw not null, active null = always. Threads as the
// service: map_tick game thread (map states' busy slot), domestic_tick game thread (GA 297070, pre before / post after the native
// tick), appear_prefetch game thread (army appearance batch), progress_flush AI thread (after the timed AI root), overlay render
// thread (Present) and window procedure (input).
#define SAN14_EXT_CORE_MAP_TICK "core.map_tick"
#define SAN14_EXT_CORE_DOMESTIC_TICK "core.domestic_tick"
#define SAN14_EXT_CORE_APPEAR_PREFETCH "core.appear_prefetch"
#define SAN14_EXT_CORE_PROGRESS_FLUSH "core.progress_flush"
#define SAN14_EXT_CORE_OVERLAY "core.overlay"
#define SAN14_EXT_CORE_SAVE_PLUGIN "core.save_plugin"
static const uint32_t san14_core_ext_version=1;
struct San14CoreTickV1 {         // core.map_tick, core.progress_flush
    uint32_t size;const char *owner;uint32_t order;
    bool (__cdecl *active)();
    void (__cdecl *run)();
};
struct San14CoreCityTickV1 {     // core.domestic_tick: city = the city object; post runs only for the entries whose pre ran (either may be null, not both)
    uint32_t size;const char *owner;uint32_t order;
    bool (__cdecl *active)();
    void (__cdecl *pre)(uint8_t *city);
    void (__cdecl *post)(uint8_t *city);
};
struct San14CoreStateV1 {        // core.appear_prefetch: state = the appearance batch state
    uint32_t size;const char *owner;uint32_t order;
    bool (__cdecl *active)();
    void (__cdecl *run)(uint8_t *state);
};
struct ID3D11Device;struct ID3D11DeviceContext;struct ID3D11Texture2D;struct D3D11_TEXTURE2D_DESC;
struct San14CoreOverlayV1 {      // core.overlay: order = draw order, gate_order = entry probe order (core_services.h kOverlay* / kGate*)
    uint32_t size;const char *owner;uint32_t order;
    uint32_t flags;              // 1 needs the device context, 2 binds the game window first (other bits ignored)
    uint32_t gate_order;
    bool (__cdecl *active)();
    bool (__cdecl *gate)();      // cheap "has something to draw"; null = never wakes the overlay by itself
    bool (__cdecl *needs)();     // per frame draw probe; null = always
    void (__cdecl *draw)(ID3D11Device *device,ID3D11DeviceContext *context,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC *desc,bool rgba);
    bool (__cdecl *input)(void *window,uint32_t message,uintptr_t wparam,intptr_t lparam);   // true = consumed; null = none
};

// core.save_plugin v1 (2026-12-15, s56c): one sidecar file kind per entry, <save>.<sha256>.<ext> in AI_TacticsMod\data\merit, next to the
// original .s14 (save_host.h). The convenience module's save host calls the entries in its one list (order = the position) on the game
// thread inside the native save and load: snapshot (save phase 1; false = this save's file is not written, manifest FAILED), write (save
// phase 3, after the .s14 is on disk; false = FAILED), begin_load, restore (nullptr = no matching save: back to the start state; true = a
// file was restored). owner = the plugin's name (the list's hash), ext 1..11 of [a-z0-9_] (the manifest label). active false = manifest
// OFF, not written. active, snapshot, begin_load may be null (always, none, none); log_ok / log_fail null = silent. The entry keeps the
// file's format and checks it against the job's hash itself. No exception leaves a call. Taken once at prepare (core_ext_save.h).
struct San14SaveJobV1 {
    uint32_t size;
    const char *name;uint32_t name_length;                 // the save's file name (not only up to a NUL)
    const uint8_t *binding;                                // 32 bytes: sha256 of the .s14
};
struct San14SaveWrittenV1 {uint32_t size;uint32_t state;uint32_t length;uint8_t hash[32];};   // state = save_host.h State
struct San14CoreSavePluginV1 {
    uint32_t size;const char *owner;uint32_t order;
    const wchar_t *ext;uint32_t version;
    const char *log_ok,*log_fail;
    bool (__cdecl *active)();
    bool (__cdecl *snapshot)();
    bool (__cdecl *write)(const San14SaveJobV1 *job,San14SaveWrittenV1 *out);
    void (__cdecl *begin_load)();
    bool (__cdecl *restore)(const San14SaveJobV1 *job);
};

// ---- features.state v1 (2026-12-14, refactor stage 1.5): provider SAN14_Convenience.dll (split_publish), consumers feature packages. Any thread.
// The running value of a [features] switch after Convenience's own decisions (yields, prepare and publish failures, the requires closure),
// so a package never reads its own copy of mod_features (docs/PACKAGE_RULES.md 1.1). name = the ModFeatures member (src/module_flags.h).
#define SAN14_SVC_FEATURES_STATE "features.state"
static const uint32_t san14_features_state_version=1;
struct San14FeaturesStateV1 {
    uint32_t size;
    int (__cdecl *state)(const char *name);          // 1 on, 0 off, -1 no such switch (or name nullptr)
    uint32_t (__cdecl *count)();                     // number of switches
    const char *(__cdecl *name)(uint32_t index);     // the index-th switch, nullptr past the end
};

// ---- combat.links v1 (2026-12-14, refactor stage 4.7): provider SAN14_CombatAI.dll (offered once, when the loader asks for its split
// API, before SAN14_Convenience.dll starts), consumers in SAN14_Convenience.dll through host_links.h combat_fn. The functions the combat
// module gives to the convenience module, in one table: ai-trace, ambush, army-label, the season rules of
// terrain-edit, route-display, wall-age-save and the mod window's live link. The function of each entry is named beside
// it (static in the combat module; exports until public v18.4). A field is null when the combat build has no such
// function (trace_step outside diagnostic builds, season_mobility and route_panel without SORTIE_FORMATION): the consumer then acts
// as without that function. The record types are the shared headers' (ambush_shared.h, wall_age_shared.h,
// move_days_core.inl, split_module_api.h).
#define SAN14_SVC_COMBAT_LINKS "combat.links"
static const uint32_t san14_combat_links_version=1;
struct AmbushTable;struct WallAgeTable;struct SplitCombatLive;
namespace move_days {struct RoutePanel;}   // move_days_core.inl
struct San14CombatLinksV1 {
    uint32_t size;
    unsigned (__cdecl *trace_step)(char *out,unsigned size);                                             // SAN14CombatTraceStep
    AmbushTable *(__cdecl *ambush)(unsigned version);                                                    // SAN14CombatAmbush
    unsigned (__cdecl *describe_army)(unsigned version,unsigned army,wchar_t *out,unsigned capacity);    // SAN14CombatDescribeArmy
    bool (__cdecl *season_mobility)(unsigned version,int (__cdecl *source)(int cell));                   // SAN14CombatSeasonMobility
    unsigned (__cdecl *route_panel)(unsigned version,unsigned known,move_days::RoutePanel *out);         // SAN14CombatRoutePanel
    WallAgeTable *(__cdecl *wall_age)(unsigned version);                                                 // SAN14CombatWallAge
    const SplitCombatLive *(__cdecl *live)();                                                            // SAN14CombatLive
};

// ---- overlay.first v1 (2026-12-14, refactor stage 4.7): provider SAN14_Convenience.dll (terrain_edit_service, at split_publish),
// consumer the scenario editor (host_links.h overlay_first, its first panel frame). Game UI thread. Layout calls overlay subscribers in
// subscription order and Convenience subscribes its unified overlay lazily (advisor, CCZ, or the terrain renderer's first mark). install()
// subscribes it now when it is not subscribed yet and does nothing afterwards, so a caller that subscribes after it draws on top of the
// terrain.
#define SAN14_SVC_OVERLAY_FIRST "overlay.first"
static const uint32_t san14_overlay_first_version=1;
struct San14OverlayFirstV1 {
    uint32_t size;
    void (__cdecl *install)();
};

// ---- base.roster v1 (2026-12-18, baseid-10): provider the scenario editor, consumers every feature that asks whether a
// base number is a city or a gate (base_roster.h). Any thread; the arrays stand for the whole process and change with the game in memory.
#define SAN14_SVC_BASE_ROSTER "base.roster"
static const uint32_t san14_base_roster_version=1;
struct San14BaseRosterV1 {
    uint32_t size;
    const volatile unsigned char *kind;   // by number 0..255: 5 city, 6 gate, 0 neither
    const volatile uint32_t *last;        // the highest number in use, 61 without new bases
};

// ---- core.module v1 + core.runtime v1 (2026-12-14, refactor stage 2 pilots; docs/PACKAGE_RULES.md 1.6).
// core.module (extension point, Host owner = the package id): a feature package that moved a row of the convenience module table out
// of SAN14_Convenience.dll registers that row's install here from its start(). The generated table keeps the row (name, place, wanted
// gate) and its install calls the registered entry (package_rows.h), so the install order, the feature_order hash, the patch journal
// scope of the row and the mod window's live switch stay where they were. name = the table row name; install gets core.runtime and
// returns what the row's install returned (false = refused). Called on the convenience module's install thread, inside its row scope.
// Taken once at prepare (with the core.* points); later entries wait for the next start. One entry per name: the first one counts.
#define SAN14_EXT_CORE_MODULE "core.module"
static const uint32_t san14_core_module_version=1;
struct San14CoreRuntimeV1;
struct San14CoreModuleV1 {
    uint32_t size;const char *owner;
    const char *name;                                         // the convenience table row (development/module_registry.json "name")
    bool (__cdecl *install)(const San14CoreRuntimeV1 *runtime);
};
// core.stage v1 (2026-12-15, refactor s57; docs/PACKAGE_RULES.md 1.12; extension point, Host owner = the moved module's id): a moved
// feature without a table row of its own, whose patches the convenience module prepares before anything is written (prepare) and registers
// in the middle of its own publish (publish). The convenience module keeps the feature's switches, peer decisions and start guards and
// calls the entry exactly where it called the feature's functions before the move, so the order of the registrations and log lines stays.
// parts = the feature's part bits that are wanted, the result = the part bits that failed, in the feature's own meaning (src/modpack_stage.h
// names them); san14_core_stage_refused = the package cannot run with this core.runtime and did nothing. Called on the convenience module's
// install thread. Taken at prepare together with core.module; one entry per name, the first one counts. A stage that is missing has its
// switches turned off before the guards run (the game's own code stays), logged once as package_row_missing.
#define SAN14_EXT_CORE_STAGE "core.stage"
static const uint32_t san14_core_stage_version=1;
static const uint32_t san14_core_stage_refused=0xFFFFFFFFu;
struct San14CoreStageV1 {
    uint32_t size;const char *owner;
    const char *name;
    uint32_t (__cdecl *prepare)(const San14CoreRuntimeV1 *runtime,uint32_t parts);
    uint32_t (__cdecl *publish)(const San14CoreRuntimeV1 *runtime,uint32_t parts);
};
// core.runtime (service, provider SAN14_Convenience.dll, offered at prepare only when a core.module or core.stage entry was taken): the convenience
// module's shared state a moved row works with, so the package keeps no copy (PACKAGE_RULES 1.1). Read on any thread; the pointers stay
// valid while the game runs.
//  features: the convenience module's running ModFeatures (live: the mod window flips it in place), features_size its sizeof; a package
//    built with another size must not use it. log: the convenience module's log writer (kind, army, value, hex), nullptr in builds
//    without a runtime log. journal_note: patch_journal::note of the convenience module (the row scope is on the calling thread).
//    ga_table: the convenience module's resolved address table (ga::table), adopted by a package on an unknown game build.
//    original_view: the convenience module's ga::original_view of the calling thread (set while the mod window installs late).
//    view_miss: hands the first byte a package's guard found changed during such an install to the convenience module's ga::view_miss
//    (kept if one is already there), so the mod window's refusal line names it as before the move.
//  Appended 2026-12-15 (s52a, name-lookup; a table whose size stops before them leaves them unbound, and the package keeps its own):
//  diagnostic_flag: the convenience module's [diagnostics] enabled cell (nullptr without a runtime log). log_day_cell: its log day
//    (game_day() writes it, the log's day= column and the per-day diagnostic buckets read it). appear_slot: the calling thread's
//    appear_probe::current cell of the convenience module (native_cost_profile.h; nullptr without a runtime log), so a moved hook adds
//    its counts to the army appearance step the convenience module measures.
//  Appended 2026-12-15 (s54b, appear-batch; every build): appear_prefetch runs the convenience module's appear-prefetch list
//    (core_services.h services::run_appear_prefetch: face_keep and the Host entries) with the army appearance state, so the moved
//    frame hook calls the same subscribers in the same order. A table whose size stops before it leaves it unbound (no prefetch).
//  Appended 2026-12-15 (s54d, path-fast and path-count; a table whose size stops before them leaves them unbound):
//  leg_sink: the convenience module's move_days::leg_sink cell (every build). route_display sets it there while its switch is on; the
//    moved path_fast site in the route editor reads it at every call, as it did in the same DLL. Unbound = no sink (the site forwards).
//  progress_profile: true when the convenience module's force-AI span profile is on (native_progress.inl progress_native_active and
//    progress_native_profile). progress_scope: true while the calling thread is inside one of its timed AI roots (its progress_sample).
//    Both nullptr without a runtime log; path_count reads them at install and at every search, as before the move.
//  Appended 2026-12-15 (s55a, package Layout registration; a table whose size stops before them leaves them unbound, and a moved module
//  then registers no Layout hook: its row installs nothing, as with Layout missing):
//  layout_api: the convenience module's layout_client::get() (SAN14_Layout.dll's San14LayoutApiV1, nullptr without Layout), asked at each
//    call so a package resolves Layout when the convenience module does. layout_remember / layout_mark / layout_rollback: that module's
//    layout_client::remember, current_mark and rollback_to. A package hands every Layout handle it registers to layout_remember, so the
//    handle is in the convenience module's list (Transaction, cancel_all at split_rollback) and in the patch journal of the row being
//    installed on the calling thread (the mod window's live off / on), as if the row's own text had registered it there.
//  bridge_cell: the address of a named function pointer cell (s57: or of the data a name stands for) of the convenience module that its kept code reads and a moved module sets
//    (nullptr for an unknown name). Names: s63c, SAN14F_advisor.dll: "advisor_overlay.table" (advisor_overlay_bridge.h Overlay, read by the
//    package), "advisor_briefing.report" (advisor_report_bridge.h Report, set by it), "ic_gate.late" (data, ic_gate.h). s63b: "terrain_edit.engine"
//    and "terrain_edit.screen" (terrain_edit_bridge.h tables). s62c, SAN14F_tactics.dll: "advisor_bridge.ambush" (advisor_ambush_bridge.h, read by the briefing),
//    "building_destruction.ticket_use" and ".ticket_ready" (read by building_destruction), and two flags the package only reads,
//    "trait_hover.yield" and "collab.yield" (bool, trait_hover_stage.h).
//  Appended 2026-12-15 (s56a, speed-buttons; a table whose size stops before them leaves them unbound):
//  enabled_flag: the convenience module's `enabled` (1 from split_activate, 0 after a rollback). Unbound = 0 (the moved hooks pass
//    through). original_byte: patch_journal::original_byte of the convenience module (the game's byte under that module's own hooks,
//    the moved ones included). Unbound = the byte as it is.
//  layout_entry: a fixed function of the convenience module that calls `replacement`, for a Layout row that needs the whitelist
//    (package_entry.h); nullptr when the row is not one or none is left. Unbound = the registration fails.
//  cost: the convenience module's cost profile (native_cost_profile.h), so a moved module's COST_* probes land in the same per-DLL
//    table, long-frame record, crumbs and shared ledger as before the move. nullptr in builds without the profile.
struct San14CostProfileV1 {
    uint32_t size;
    void *(__cdecl *key)(const char *name,unsigned kind);      // ledger::Kind; the name stays referenced; same name = same row
    void (__cdecl *enter)(void *key,void *frame);              // frame: san14_cost_frame_size bytes on the calling thread's stack
    void (__cdecl *retarget)(void *frame,void *key);
    void (__cdecl *leave)(void *frame);
    void (__cdecl *logic_day)(int day);
    void (__cdecl *crumb)(const char *name,long direction,uintptr_t value);
    const bool *call_trace;
};
static const uint32_t san14_cost_frame_size=64;
//  Appended 2026-12-15 (s56d, auto-commands; a table whose size stops before it leaves it unbound):
//  ui_links: the convenience module's shared window parts that the moved 위임 windows use. Text is NUL terminated UTF-16, copied before
//    the call returns. briefing_*: the advisor overlay (toast, input holds). brief_item: one line of the military report card (false =
//    not added). number_pad_at: the mod's number pad; done runs once on the game's UI thread (ok = decided), drop runs once when the pad
//    no longer needs ctx (also when it did not open). field_*: the code-drawn search field (drawn_field.h); slot 1 is the pick
//    window's, rect = x, y, width, height. delegate_panel: the 위임 windows' own gate and window-procedure input for the overlay row
//    "delegate_panel"; the search field's drawing stays the convenience module's.
struct San14UiLinksV1 {
    uint32_t size;
    bool (__cdecl *briefing_available)();
    void (__cdecl *briefing_toast)(const wchar_t *text);
    void (__cdecl *briefing_hold_input)(bool on);
    void (__cdecl *briefing_hold_input_mode)(int mode);
    void (__cdecl *briefing_hold_keys)(bool on);
    void (__cdecl *briefing_hold_keys_by)(int owner,bool on);
    bool (__cdecl *brief_item)(const wchar_t *text);
    bool (__cdecl *number_pad_at)(int x,int y,int initial,int minimum,int maximum,void (__cdecl *done)(void *ctx,bool ok,int value),
                                  void (__cdecl *drop)(void *ctx),void *ctx);
    void (__cdecl *field_publish)(int slot,const int *rect,const wchar_t *text,const wchar_t *hint,bool focus,uint8_t *watch,uint8_t *owner);
    void (__cdecl *field_clear)(int slot);
    bool (__cdecl *field_active)();
    void (__cdecl *delegate_panel)(bool (*gate)(),bool (*input)(HWND__ *window,unsigned message,uintptr_t wparam,intptr_t lparam));
    void (__cdecl *briefing_toast_for)(const wchar_t *text,unsigned ms);   // s62c (ambush): how long it stays, 0 = the usual time
};
//  Appended 2026-12-16 (s62b, the personnel stage; a table whose size stops before it leaves it unbound):
//  journal_scope: sets the calling thread's journal row in the convenience module (patch_journal::Scope; -1 = none) and returns the former
//    one, so one stage call can put its writes into several rows. Unbound = every write stays in the row the caller opened.
//  phase_slot: the calling thread's native_phase cell of the convenience module's crash record (native_crash_diagnostic.inl NativePhase), so a
//    moved callback names itself there as before. Unbound = the record keeps the caller's phase.
//  departure_scope: SplitCombatApi::departure_scope of the combat module as the convenience module holds it (+1 / -1 around the original
//    departure node on the calling AI thread); does nothing without that module. Unbound = not called.
#define SAN14_SVC_CORE_RUNTIME "core.runtime"
static const uint32_t san14_core_runtime_version=1;
struct San14CoreRuntimeV1 {
    uint32_t size;
    uint8_t *image;
    void *features;uint32_t features_size;
    void (__cdecl *log)(const char *kind,unsigned army,unsigned value,unsigned hex);
    void (__cdecl *journal_note)(unsigned kind,uint8_t *at,const void *before,const void *after);
    const unsigned *(__cdecl *ga_table)(unsigned *count);
    unsigned char (*(__cdecl *original_view)())(const unsigned char *);
    void (__cdecl *view_miss)(const unsigned char *at);
    const volatile long *diagnostic_flag;
    volatile long *log_day_cell;
    void **(__cdecl *appear_slot)();
    void (__cdecl *appear_prefetch)(uint8_t *state);
    void (__cdecl **leg_sink)(uint8_t *result,uint8_t *ctx,unsigned start,uint8_t *goals);
    bool (__cdecl *progress_profile)();
    bool (__cdecl *progress_scope)();
    const void *(__cdecl *layout_api)();
    int (__cdecl *layout_remember)(int handle);
    unsigned (__cdecl *layout_mark)();
    void (__cdecl *layout_rollback)(unsigned mark);
    void **(__cdecl *bridge_cell)(const char *name);
    const volatile long *enabled_flag;
    unsigned char (__cdecl *original_byte)(const unsigned char *at);
    void *(__cdecl *layout_entry)(unsigned slot,void *replacement);
    const San14CostProfileV1 *cost;
    const San14UiLinksV1 *ui_links;
    int (__cdecl *journal_scope)(int row);
    const char **(__cdecl *phase_slot)();
    void (__cdecl *departure_scope)(int delta);
};
