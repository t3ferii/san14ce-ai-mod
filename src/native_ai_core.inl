#pragma once
// Combat AI core (docs/MODULARIZATION_PLAN.md W6-D): the helpers and per-army state that the campaign AI, sortie and the behaviour-tree
// nodes share, moved verbatim out of native_adapter.cpp. Compiled by the combat root only (module_unity_combat.inl slot ai_support).
#include "tactics_policy.h"
#include "obstacle_policy.h"
#include "sortie_policy.h"
#include "intercept_policy.h"
#include "campaign_policy.h"
#include "siege_guard_policy.h"   // military_layer_policy: own spacing and the site cap (local355)
static SRWLOCK policy_lock = SRWLOCK_INIT;
// local360 (user 2026-12-01 「명령은 매순 (10일마다) 밖에 못내리는데 이건 게임규칙이라서 모드로 지휘해도 지켜야해」 -> 수정안 「진행해」):
// the AI turn day = game day % 10 == 0 (the 1st, 11th and 21st; local356 log: every group tree run fell on those days). A mod order
// writer writes an army's order only on that day; within the 순 the original's own daily processing (arrival standby, build start,
// retreat, 「적 접근 시」 engagement) is left alone.
static bool ai_turn_today() { return game_day() % 10 == 0; }
// Diagnostic: a mod write held over to the next turn, once per army (or troops for kind 8), kind and 순. value = kind | day in the
// 순 << 8. kind 1 a lost supply relay, 2 a supply relay for a target changed within the 순, 3 a hit correction, 4 a breach rewrite,
// 5 a breach end (wall fell / released / no stand), 6 a morale hold end, 7 a chase clear, 8 an original route write within the 순.
#ifndef NO_RUNTIME_LOG
struct TurnWait { int sun = -1; unsigned kinds = 0; };
static TurnWait turn_waits[501];
#endif
static void order_wait_turn(unsigned id, unsigned kind, unsigned hex) {
#ifndef NO_RUNTIME_LOG
    if (!id || id > 500) return;
    TurnWait &w = turn_waits[id];
    const int day = game_day(), sun = day / 10;
    if (w.sun != sun) { w.sun = sun; w.kinds = 0; }
    if (w.kinds & (1u << kind)) return;
    w.kinds |= 1u << kind;
    log_event("order_wait_turn", id, kind | (static_cast<unsigned>(day % 10) << 8), hex);
#else
    (void)id; (void)kind; (void)hex;
#endif
}
static __declspec(thread) int in_cut;
// local367: the army the original cut node plans for (cut_node sets it around 1F380), for the layer member victim rule below.
static __declspec(thread) Obj cut_actor;
static __declspec(thread) int in_policy;
#ifdef SORTIE_FORMATION
static bool sortie_controlled(Obj army);
#endif
static unsigned army_id(Obj army)
{ COST_SCOPE("ai_core:army_id");
    /* 22DA10 computes (army - root->Army[0]) / 512. Army+10 is
     * a state field, shared by many active units, never their identity. */
    unsigned id = fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F4A0))(army);
    return id > 0 && id <= 500 && table(0x7E838, id, 500) == army ? id : 0;
}
// [diagnostics] army_mod_label (user 2026-12-07 「부대 깃발 우측에다가 이 부대가 뭐때문에 출진했고 무슨기능으로 움직이는지 로그처럼」,
// 「이동명령도 모드인지 원작인지 중계점도 어떻게 찍었고 벌점 상점으로 인한 그런거 다나오지?」): a small per-army journal the convenience
// DLL shows beside the flag of the army under the mouse (native_army_journal.inl SAN14CombatDescribeArmy, combat.links). It keeps the
// departure reason, the last kJournalLines mod decisions with their scores, and a snapshot of the order the mod wrote last (action,
// target, the five relays +0x2C), so the label can tell a mod order from one the original wrote afterwards. Memory only (a load
// starts over: "불러오기 전 출진"). Written on the AI / main threads under its own lock, read by the UI thread; no game write.
namespace army_journal {
static constexpr unsigned kLines = 6, kText = 96;
struct Entry {
    Obj root = nullptr, army = nullptr; unsigned short commander = 0;
    wchar_t origin[kText] = {}; int origin_day = -1;
    wchar_t line[kLines][kText] = {}; int line_day[kLines] = {}; unsigned head = 0, count = 0;
    // the order right after the mod's last write: family / site of order_layer, action +0x37, kind +0x38, target +0x3A, relays +0x2C
    unsigned char family = 0, site = 0, act = 0, kind = 0; unsigned short target = 0, relay[5] = {}; int write_day = -1;
};
static Entry entries[501];
static SRWLOCK lock = SRWLOCK_INIT;
static bool on() { return mod_features.army_mod_label; }
// The entry of this army object (a new unit in the slot, another commander or another world starts it over). Lock held.
static Entry *slot(Obj army, unsigned id) {
    if (!id || id > 500 || !valid(army)) return nullptr;
    Entry &e = entries[id];
    if (e.root != world() || e.army != army || e.commander != word(army, 0x12)) {
        e = Entry{};
        e.root = world(); e.army = army; e.commander = static_cast<unsigned short>(word(army, 0x12));
    }
    return &e;
}
static void vnote(Obj army, const wchar_t *format, va_list args) {
    const unsigned id = army_id(army);
    AcquireSRWLockExclusive(&lock);
    if (Entry *e = slot(army, id)) {
        const unsigned at = e->head % kLines;
        _vsnwprintf_s(e->line[at], kText, _TRUNCATE, format, args);
        e->line_day[at] = game_day(); ++e->head; if (e->count < kLines) ++e->count;
    }
    ReleaseSRWLockExclusive(&lock);
}
// One decision line for this army (day is added by the label).
static void note(Obj army, const wchar_t *format, ...) {
    if (!on() || !valid(army)) return;
    va_list args; va_start(args, format); vnote(army, format, args); va_end(args);
}
// The departure reason, set around a departure by the code that orders it (Reason) and recorded by sortie_dispatch.
static __declspec(thread) const wchar_t *reason;
static __declspec(thread) wchar_t reason_text[kText];
struct Reason {
    const wchar_t *prev;
    explicit Reason(const wchar_t *text) : prev(reason) { reason = text; }
    ~Reason() { reason = prev; }
    Reason(const Reason &) = delete; Reason &operator=(const Reason &) = delete;
};
// A formatted reason (thread buffer; the innermost formatted one wins).
static const wchar_t *format_reason(const wchar_t *format, ...) {
    va_list args; va_start(args, format); _vsnwprintf_s(reason_text, kText, _TRUNCATE, format, args); va_end(args);
    return reason_text;
}
static void origin(Obj army, const wchar_t *text) {
    if (!on() || !valid(army)) return;
    const unsigned id = army_id(army);
    AcquireSRWLockExclusive(&lock);
    if (Entry *e = slot(army, id)) {
        // a fresh departure in a reused slot: the journal starts over (slot() keeps it only for the same object and commander)
        e->head = e->count = 0; e->family = 0; e->write_day = -1;
        wcsncpy_s(e->origin, text ? text : L"원작 출진", _TRUNCATE); e->origin_day = game_day();
    }
    ReleaseSRWLockExclusive(&lock);
}
// order_layer::allow passed a write for this army: its order is read after the write (flush), on this thread.
static __declspec(thread) Obj pending_army[8];
static __declspec(thread) unsigned char pending_family[8], pending_site[8];
static __declspec(thread) unsigned pending_n;
static __declspec(thread) bool claiming;   // order_layer::claim asks before writing: no snapshot
static void flush() {
    for (unsigned i = 0; i < pending_n; ++i) {
        Obj a = pending_army[i];
        if (!valid(a)) continue;
        const unsigned id = army_id(a);
        AcquireSRWLockExclusive(&lock);
        if (Entry *e = slot(a, id)) {
            e->family = pending_family[i]; e->site = pending_site[i]; e->write_day = game_day();
            e->act = a[0x37]; e->kind = a[0x38]; e->target = static_cast<unsigned short>(word(a, 0x3A));
            for (unsigned r = 0; r < 5; ++r) e->relay[r] = static_cast<unsigned short>(word(a, 0x2C + r * 2));
        }
        ReleaseSRWLockExclusive(&lock);
    }
    pending_n = 0;
}
static void written(Obj army, unsigned family, unsigned site) {
    if (!on() || claiming || !valid(army)) return;
    for (unsigned i = 0; i < pending_n; ++i)
        if (pending_army[i] == army) { pending_family[i] = static_cast<unsigned char>(family); pending_site[i] = static_cast<unsigned char>(site); return; }
    if (pending_n == 8) flush();
    pending_army[pending_n] = army; pending_family[pending_n] = static_cast<unsigned char>(family);
    pending_site[pending_n] = static_cast<unsigned char>(site); ++pending_n;
}
}   // namespace army_journal
// local360 order layer (order_layer_policy, siege_guard_policy.h): which mod order family owns each army on this AI turn. A family's
// entry sets a Scope (the innermost one counts); every mod write site asks allow() with its own family, used only when no scope is
// set (order_unscoped, once per site and 순). Group trees run on per-force threads and the daily slot on the main thread; one cell per
// army, swapped with Interlocked, so a lost race costs one check at most.
namespace order_layer {
using namespace order_layer_policy;
static volatile LONG cells[501];   // family | (순 + 1) << 8; another 순 = nobody
static int cells_day = -1;         // a load back to an earlier day clears the table
static __declspec(thread) unsigned scope, outer;   // outer = the family of the enclosing scope (its own fallback, e.g. a return)
struct Scope {
    unsigned prev, prev_outer;
    explicit Scope(unsigned family) : prev(scope), prev_outer(outer) { outer = scope; scope = family; }
    ~Scope() { scope = prev; outer = prev_outer; if (!scope) army_journal::flush(); }   // army_mod_label: the order after the writes
    Scope(const Scope &) = delete;
    Scope &operator=(const Scope &) = delete;
};
static unsigned sun_key(int day) { return (static_cast<unsigned>(day / 10) + 1u) & 0xFFFFFFu; }
// Clears the table: a load back to an earlier day, and each native fixture case (the cases share army ids and days). Not inlined:
// the native fixture's /O2 main kept the table bounds in r14/r15 across its calls and one of them did not preserve them (the loop
// ran past .data, 2026-12-02).
static __declspec(noinline) void reset() { for (volatile LONG &c : cells) InterlockedExchange(&c, 0); }
static unsigned owner(unsigned id, int day) {
    if (day < cells_day) reset();
    cells_day = day;
    const unsigned v = static_cast<unsigned>(cells[id]);
    return (v >> 8) == sun_key(day) ? v & 0xFFu : static_cast<unsigned>(kNone);
}
#ifndef NO_RUNTIME_LOG
// order_conflict: army, value = family | owner << 8 | took over << 16, hex = site (once per army, verdict and 순; 20,000 lines at most)
static void note_conflict(unsigned id, unsigned family, unsigned own, bool took, unsigned site, int day) {
    static unsigned last[501]; static volatile LONG lines;
    const unsigned key = family | own << 4 | (took ? 1u : 0u) << 8 | (site & 0x3Fu) << 9 | sun_key(day) << 15;
    if (last[id] == key || lines >= 20000) return;
    last[id] = key; InterlockedIncrement(&lines);
    log_event("order_conflict", id, family | own << 8 | (took ? 1u : 0u) << 16, site);
}
// order_unscoped: a write site reached outside every family entry; army, value = site | the site's family << 8, hex = day (once per
// site and 순)
static void note_unscoped(unsigned id, unsigned family, unsigned site, int day) {
    static unsigned seen[64];
    if (site >= 64 || seen[site] == sun_key(day)) return;
    seen[site] = sun_key(day);
    log_event("order_unscoped", id, site | family << 8, static_cast<unsigned>(day));
}
#endif
// One write (or a family's decision) for an army: false = another family owns it this turn and outranks this one; skip.
static bool allow(Obj army, unsigned site_family, unsigned site) {
    const unsigned id = valid(army) ? army_id(army) : 0;
    if (!id) return true;
    army_journal::flush();   // army_mod_label: the earlier writes of this thread are done
    const int day = game_day();
    const unsigned family = scope ? scope : site_family, own = owner(id, day), v = verdict(own, family);
#ifndef NO_RUNTIME_LOG
    if (!scope) note_unscoped(id, family, site, day);
#endif
    if (v == kTake) InterlockedExchange(&cells[id], static_cast<LONG>(family | sun_key(day) << 8));
#ifndef NO_RUNTIME_LOG
    // a family taking over from the step it was called by (retake -> return, helm -> return) is that step's own decision: no line
    if (v == kDeny || (v == kTake && own != kNone && own != outer)) note_conflict(id, family, own, v == kTake, site, day);
#else
    (void)site;
#endif
    if (v != kDeny) army_journal::written(army, family, site);
    return v != kDeny;
}
// A family's decision for an army before it writes (the layer's free members, a 조타 ship, a retake unit): the same verdict.
static bool claim(Obj army, unsigned family, unsigned site) {
    Scope s(family); army_journal::claiming = true; const bool ok = allow(army, family, site); army_journal::claiming = false; return ok;
}
// local361: a cancel a rule asks for (a banned build kind, a wall build, an unqualified neutral-wall order) or a cancel of the mod's
// own wall order whose record ended rides on any family but a return, as a route correction and restore_cut do, and claims nothing.
// As work (local360) it was refused under a regional/campaign/helm/layer owner: the original tree runs twice a day and writes
// ungated, so a banned order written after the claim stayed for the 순.
static bool allow_cancel(Obj army, unsigned site) { Scope s(kCorrection); return allow(army, kCorrection, site); }
// layer_fallback: the army goes back to nobody for this turn (the original tree and the older writers take it).
static void release(Obj army, unsigned family) {
    const unsigned id = valid(army) ? army_id(army) : 0;
    if (id && owner(id, game_day()) == family) InterlockedExchange(&cells[id], 0);
}
}   // namespace order_layer
static bool belongs_to_troops(Obj army, Obj troops)
{ COST_SCOPE("ai_core:belongs_to_troops");
    /* Resolve the native Troops ID stored in Army+58 to its object.
     * Troops+10 is also a state field, so compare object identity. */
    return troops != nullptr && table(0x7F8D8, word(army, 0x58), 500) == troops;
}
static bool computer_army(Obj army)
{ COST_SCOPE("ai_core:computer_army");
    if (!valid(army) || army[0x140]) return false;
    unsigned player = player_force();
    unsigned force = army_force(army);
    // 2026-11-17 종군 중립군: a band army (generic-pool commander 4033..4100) answers its patron force through 22E690 and takes
    // only the band's own follow orders. Original bandits/tribes with such commanders answer 46..51 and are unchanged.
    const unsigned commander = word(army, 0x12);
    if (commander >= 4033 && commander <= 4100 && force <= 45) return false;
    if (tribe_force_id(force)) return false;   // tribe_hands_off: tribe armies keep the original orders
    return force > 0 && force < 52 && force != player && (player != 0 || observer_mode());
}
// user 2026-11-10: a rule written for computer corps never reaches the player force - neither its direct
// armies nor its delegated corps (both carry the player's force id). Every rule added after v15.7.1 asks these.
[[maybe_unused]] static bool computer_side_force(unsigned force)
{ COST_SCOPE("ai_core:computer_side_force");
    unsigned player = player_force();
    return force > 0 && force < 52 && !tribe_force_id(force) && force != player && (player != 0 || observer_mode());
}
static bool computer_side_army(Obj army) { return computer_army(army); }
// U39 route_hook (native_route_hook.inl) publishes these while its CALLs are live; the older per-army morale and
// neutral wall code steps aside. route_hook_owns(army) = the army holds at a band or breaches a wall right now.
static bool route_hook_morale, route_hook_breach;
static bool route_hook_hit;   // local108: the hit response (obstacle reason 2) is a route_hook breach entry
namespace route_hook { static bool assign_fifth(Obj a, unsigned wall_hex, unsigned home); static bool wall_has_stand(Obj a, unsigned wall_hex); }   // local55 (local316: home = the companions' city), native_route_hook.inl
// docs/NEUTRAL_WALL_AGE.md (native_route_hook.inl): the age/count pick of path 3, the chase hold and (local316 path_wall_siege)
// the fifth army's 충차·투석 companions.
struct Progress;
namespace route_hook {
static unsigned age_pick_fifth(Obj a, unsigned origin_hex, bool origin_clear);
static unsigned holds_wall(Obj a);
static bool assign_siege(Obj a, unsigned wall_id, bool fresh);
static bool siege_holding(Obj a);
static unsigned siege_wall_hex(unsigned wall_id);
struct Companion {unsigned army, wall, hex, home;};   // a fifth army's request: its wall, that wall's hex, its home city
static std::vector<Companion> take_companions(unsigned own);
static unsigned companion_stand(unsigned own, unsigned wall_id);
static unsigned companions_on(unsigned wall_id);
static unsigned siege_chain(Obj a, unsigned anchor_hex, unsigned skip);
static bool siege_morale(Obj a, Progress &p);
}
static bool (*route_hook_owns)(Obj army);

static bool campaign_controlled(Obj army) { COST_SCOPE("ai_core:campaign_controlled");
    if(computer_army(army))return true;
#ifdef SORTIE_FORMATION
    return sortie_controlled(army);
#else
    return false;
#endif
}
/* This wrapper is installed at the one CALL inside D06D0. Restricting its
 * candidate list before the native predicate prevents choosing an AI victim
 * and avoids calling the predicate twice after it temporarily changes owners. */
#include "ambush_hook.h"   // native_ambush_combat.inl defines these later in this unit
namespace military_layer { static bool member(Obj army); }
static int distance(unsigned a, unsigned b);
static int __fastcall cut_player_predicate(unsigned owner, GameList *tiles, GameList *enemies, Obj *target)
{ COST_SCOPE("cut_player_predicate");
    auto original = fn<int(__fastcall *)(unsigned, GameList *, GameList *, Obj *)>(GA(GA_C1D10));
    if (!in_cut) return original(owner, tiles, enemies, target);
    unsigned player = player_force();
    if (player && owner == player) return 0;
    // local367 (user 「병참단절 6칸이내로 할 수 있으면 병참단절 먼저 하는게 낫지않나?」): a military_layer member may also cut a hostile
    // computer army within kCutRange of itself (military_layer_policy::cut_victim); everybody else keeps the player-only rule (local45).
    const bool layer_cutter = mod_features.military_layer && valid(cut_actor) && military_layer::member(cut_actor);
    if (!player && !layer_cutter) return 0;
    const unsigned here = layer_cutter ? word(cut_actor, 0x2A) : 48400u;
    GameList filtered; list_init(filtered, GA(GA_13453D0));
    bool have = false;
    for (Link *item = list_first(*enemies); item; item = item->next) {
        // local66: a hidden (ambush) army is not a cut victim either.
        Obj e = item->value;
        if (!valid(e) || ambush_hook::active(e)) continue;
        const unsigned at = word(e, 0x2A);
        const int range = layer_cutter && here < 48400 && at < 48400 ? distance(here, at) : -1;
        if (military_layer_policy::cut_victim(player && army_force(e) == player, layer_cutter, range)) {
            have = list_add(filtered, e) || have;
        }
    }
    int result = have ? original(owner, tiles, &filtered, target) : 0;
    list_free(filtered);
    return result;
}

static bool campaign_castle_locked(Obj army);
// Fixture entry for the D1760 victim filter; live cuts come from the original cut node (cut_node).
[[maybe_unused]] static bool try_cut(Obj army)
{ COST_SCOPE("ai_core:try_cut");
    if (!mod_features.combat_cut || !computer_army(army) || campaign_castle_locked(army)) return false;
    unsigned player = player_force();
    if (!player) return false; // No player logistics target exists in demo.
    bool have_enemy = false;
    unsigned own = army_force(army);
    if (!fn<int(__fastcall *)(unsigned, unsigned)>(GA(GA_2CC630))(player, own)) return false;
    for (unsigned i = 1; i <= 500; ++i) {
        Obj enemy = table(0x7E838, i, 500);
        if (valid(enemy) && army_force(enemy) == player) { have_enemy = true; break; }
    }
    if (!have_enemy) return false;
    GameList route; list_init(route);
    Obj target = nullptr;
    ++in_cut;
    int success = fn<int(__fastcall *)(Obj, GameList *, Obj *)>(GA(GA_D1760))(army, &route, &target);
    --in_cut;
    list_free(route);
    if (!success || !valid(target) || army_force(target) != player) return false;
    *reinterpret_cast<unsigned *>(army + 0x1F0) |= 8;
    *reinterpret_cast<unsigned *>(army + 0x1F4) = fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F4A0))(target);
    log_event("cut_player", army_id(army), army_id(target), word(army, 0x2A));
    return true;
}

struct Progress {
    ObstacleHistory obstacle;
    Obj army, root;
    unsigned short commander, previous_center, previous_hex, construction_hex;
    unsigned char force, previous_owner, facility;
    bool credit;
    unsigned short city, region_target, staging_hex;
    unsigned char region_owner;
    bool campaign, built_once, finished_build, did_demolition, finished_demolition;
    int return_deadline_day;
    unsigned short build_center, destroy_id, destroy_hex, cut_commander;
    unsigned char destroy_type, destroy_owner;
    unsigned char destroy_reason;
    unsigned short destroy_goal;
    int destroy_progress;
    // local17 path_wall (memory only): the waypoint wall and the demolition lock held until the building falls.
    unsigned short path_wall_hex, path_wall_goal;
    int path_wall_day, path_wall_checked;
    unsigned short path_wall_lock_id, path_wall_lock_hex;
    int path_wall_lock_day;
    bool path_wall_done;
    unsigned cycle_mask;
    bool build_chain;
    int observed_day, progress_day, destroy_day, cut_day;
    unsigned short cut_target;
    unsigned short cut_route[5], cut_goal;
    unsigned char cut_action, cut_kind;
    unsigned short motion_hex, recovery_hex;
    int motion_day, region_blocked_day;
    bool returning;
    bool forced_return;
    unsigned short guard_beneficiary, guard_goal, guard_hex;
    unsigned short combat_target, combat_commander;
    int combat_day;
    unsigned short combat_city,companion_target,companion_commander,companion_parent,home_defense_city;
    int build_audit_day;
    unsigned build_audit_mask;
    int build_retry_day;
    bool morale_recovering, morale_saved, morale_building;
    bool urgent_morale;   // 2026-12-07: the urgent morale step holds the army until 95 % of its maximum morale
    unsigned short retake_cut_foe; int retake_cut_day;   // 2026-12-07: the foe whose supply line the retake unit is cutting, and when it started
    bool morale_build_credit,morale_build_chain;
    unsigned short morale_build_center;
    unsigned morale_build_cycle;
    unsigned char morale_order[0x34];
    unsigned morale_flags;
    unsigned short morale_band, morale_hex, morale_group_mode, morale_group_goal, siege_city;
    unsigned short guard_region, guard_city, defensive_hex;
    bool guard_requested;
    int guard_day;
    int fire_policy_turn;
    bool fire_avoid;
    unsigned short siege_capture_city, siege_capture_hex;
    unsigned short operation_leader,operation_city;
    int operation_retry_day;
    bool regional_worker;
    // local85 retake_adjacent: a retake unit keeps the base it was sent to and walks around hostile armies.
    bool retake;
    int retake_day;
    // local355: the base the retake unit was sent for (retake_unit_heading); its tour moves region_target off that base.
    unsigned short retake_base;
    // gamecheck1227-9: the last goal of the order as written (a chain ends beyond region_target), and whether the unit has had anything to turn since it left
    unsigned short retake_goal; bool retake_worked;
    // local367 [combat] siege_detachments: the siege target castle a detachment (a retake unit) takes adjacent bases for; 0 = none.
    unsigned short detach_city;
    // gate_intercept (user 2026-11-13): a 안행 unit that stands behind an attacked gate of its force; mod steered only.
    bool intercept;
    unsigned short intercept_gate;
    int intercept_seen_day;
    // helm_intercept (local148, user 2026-11-14): a 조타 officer's ship that paints the water around hostile armies near an
    // own port; rides the intercept plumbing (intercept = true, intercept_gate = 0) and is steered by helm_step.
    bool helm;
    unsigned short helm_area;
    int helm_pick_day;
    // local167 (user 2026-11-15 "퇴각하는상황이 될때 지연 퇴각 ... 2턴동안 적타일 뒤집다가 퇴각"): set when helm_step first finds a
    // reason to go home; until helm_delay_until the ship paints hostile tiles around it, then it goes home.
    bool helm_delay;
    int helm_delay_until;
    unsigned helm_delay_left;   // hostile hexes of the port region when the delay (or its last extension) began
    unsigned char helm_ring;    // local169: castle id when sent out by the river ring (대하·격류 near the castle), else 0
    unsigned char helm_stuck;   // local169: days in a row with no reachable hex to paint
    bool helm_routed;           // local269: the ship's current order came from helm_route (own water way, native route read back)
    unsigned short helm_seen_hex;   // local269: the ship's hex at its last helm_turn line (per-turn trace)
    int helm_seen_day;
    unsigned short helm_noway[4];   // local273: regions left in this 순 because none of their picks had a water way
    int helm_noway_period;          // the 순 (day / 10) helm_noway belongs to
    // path_wall_siege (local316, docs/NEUTRAL_WALL_AGE.md 5절): a 충차·투석 companion the mod sent with a fifth army at its neutral
    // wall. It rides the regional worker plumbing (group kind 10, retake_tree_hook) and wall_siege_step steers it until it is home.
    bool siege_unit;
    unsigned short siege_wall;      // the wall building id it is sent at (0 = between targets or on the way home)
    unsigned short siege_hex;       // that wall's hex, kept after it fell: the next wall is looked for within 1 hex of it
    unsigned short siege_band;      // the own band it recovers morale at until 100 (0 = none; route_hook::siege_morale)
    unsigned short work_source,work_reviewed_center,near_capture_hex;
    unsigned char near_capture_owner;
    int near_capture_day;
    unsigned short forced_siege_city;
    unsigned char forced_siege_reason;
    // Set only by the paid dispatcher for a fresh departure (see sortie_dispatch).
    bool dispatched;
    int dispatch_day;
    // Consecutive days on which every build site was rejected (see try_build).
    unsigned char build_rejections;
    int build_reject_day;
};
static Progress progress[501];
static __declspec(thread) unsigned campaign_group_march_depth;
static bool campaign_castle_locked(Obj army) { COST_SCOPE("ai_core:campaign_castle_locked");
    unsigned id=valid(army)?army_id(army):0;if(!id || id>500 || army[0x140])return false;
    const Progress &p=progress[id];
    return p.army==army && p.root==world() && p.commander==word(army,0x12) && p.force==army_force(army) &&
        p.forced_siege_city && (p.forced_siege_reason==1 || (p.forced_siege_reason==3 && !campaign_group_march_depth)) && !p.forced_return && !p.returning;
}
static bool campaign_forced_siege_priority(Obj army,Progress &p);
static bool campaign_operation_member(Obj army,const Progress &p);
#ifdef SORTIE_FORMATION
static bool campaign_group_marching(Obj army);
static bool campaign_group_member(Obj army);
#else
static bool campaign_group_marching(Obj) {return false;}
static bool campaign_group_member(Obj) {return false;}
#endif
static Obj army_area(Obj army)
{ COST_SCOPE("ai_core:army_area");
    Obj tile = table(0xE270, word(army, 0x2A), 48399);
    return valid(tile) ? fn<Obj(__fastcall *)(Obj)>(GA(GA_22B8E0))(tile) : nullptr;
}
static int distance(unsigned a, unsigned b) { return fn<int(__fastcall *)(int, int)>(GA(GA_2ACB80))(static_cast<int>(a), static_cast<int>(b)); }
static Progress *observe_capture(Obj army)
{ COST_SCOPE("ai_core:observe_capture");
    unsigned id = army_id(army);
    if (!id || id > 500) return nullptr;
    Progress &p = progress[id];
    unsigned owner = army_force(army);
    Obj root = world();
    int day=game_day();
    if (p.army != army || p.root != root || p.commander != word(army, 0x12) || p.force != owner || day<p.observed_day) {
        if (p.path_wall_lock_id && (p.army != army || p.root != root || p.commander != word(army, 0x12) || p.force != owner))
            log_event("path_wall_lock_release", army_id(army), p.path_wall_lock_id, 3);
        memset(&p, 0, sizeof(p)); p.army = army; p.root = root;
        p.commander = word(army, 0x12); p.force = static_cast<unsigned char>(owner);
        p.previous_center = 48400; p.construction_hex = 48400;
        p.region_target = 48400; p.staging_hex = 48400;
        p.build_center=48400;p.destroy_hex=48400;p.path_wall_hex=48400;p.path_wall_lock_hex=48400;
        p.work_reviewed_center=48400;
        p.near_capture_hex=48400;
        p.progress_day=day;
        p.motion_hex=word(army,0x2A);p.motion_day=day;
        p.recovery_hex=48400;p.region_blocked_day=-1;
        p.build_audit_day=day-1;
        p.build_retry_day=day-1;
        p.cut_day=day-1;
        p.guard_goal=48400;p.guard_hex=48400;p.combat_day=-1;
        p.fire_policy_turn=-1;p.defensive_hex=48400;
        /* Resume saved construction from native fields; capture credit itself
         * is observed after loading, not guessed from an already-owned region. */
        if (army[0x37] == 8 || army[0x37] == 9) {
            p.facility = army[0x46]; p.construction_hex = word(army, 0x42);
            p.built_once = p.facility!=0;
            p.build_chain=p.facility!=0;
        }
    }
    // Native group orders can clear action/target before our first callback,
    // but retain the builder's facility and construction hex. Reconcile those
    // fields with a nearby, owned, unfinished building before counting readiness.
    if(army[0x46]>=3 && (army[0x46]<=14 || army[0x46]==17) && word(army,0x42)<48400) {   // 17 rockfall: local53 trap list
        bool unfinished=army[0x37]==8;
        Obj site=table(0xE270,word(army,0x42),48399);
        if(valid(site) && word(site,0x1A)>0 && word(site,0x1A)<=3000) {
            unsigned building_id=word(site,0x1A);
            Obj b=table(0x6DA98,building_id,3000);
            if(valid(b) && b[0x13]==owner && b[0x12]==army[0x46] && word(b,0x10)==word(army,0x42)) {
                int max=fn<int(__fastcall *)(Obj)>(GA(GA_2AE450))(b);
                bool assigned=army[0x37]==9 && army[0x38]==11 && word(army,0x3A)==building_id;
                unfinished=max>0 && word(b,0x14)>0 && word(b,0x14)<max &&
                           (assigned || distance(word(army,0x2A),word(army,0x42))<=2);
            }
        }
        if(unfinished) {
            if(army[0x37]!=8 && army[0x37]!=9 && !p.facility)
                log_event("build_recovered_after_native_reset",id,army[0x46],word(army,0x42));
            p.facility=army[0x46];p.construction_hex=word(army,0x42);p.built_once=true;
            p.build_chain=true;p.finished_build=false;
        }
    }
    if (p.previous_center < 48400 && p.previous_owner != owner) {
        Obj previous = table(0xE270, p.previous_center, 48399);
        // Build policy v2 (2026-10-21): a captured region no longer obliges a field army to build.
        if ((p.regional_worker || !mod_features.mission_v2) && valid(previous) && previous[0x14] == owner && distance(p.previous_hex, p.previous_center) < 6) {
            p.credit = true;
            p.build_chain=true;p.build_center=p.previous_center;p.cycle_mask=0;p.progress_day=day;
            log_event("capture_credit", id, owner, p.previous_center);
        }
    }
    // A selected center can be captured between two AI observations without
    // the previous position having been inside its region. Track that mission
    // explicitly as well as the original vicinity observation.
    if((p.regional_worker || (!mod_features.mission_v2 && p.campaign)) && p.region_target<48400 && p.region_owner!=owner) {
        Obj center=table(0xE270,p.region_target,48399);
        // local355: a retake tour goal is an ordinary hostile tile, not a region's base: turning it is no capture (no credit / build)
        Obj region=valid(center)?table(0x6CAF0,word(center,0x12),500):nullptr;
        const bool tour_goal=p.retake && !(valid(region) && word(region,0x3A)==p.region_target);
        if(valid(center) && !tour_goal && center[0x14]==owner && distance(word(army,0x2A),p.region_target)<6) {
            if(!p.credit)log_event("capture_credit",id,owner,p.region_target);
            p.credit=true;p.region_owner=static_cast<unsigned char>(owner);
            p.build_chain=true;p.build_center=p.region_target;p.cycle_mask=0;p.progress_day=day;
        }
    }
    if(p.near_capture_hex<48400 && p.near_capture_owner!=owner) {
        Obj center=table(0xE270,p.near_capture_hex,48399);
        if(valid(center) && center[0x14]==owner && distance(word(army,0x2A),p.near_capture_hex)<6) {
            p.near_capture_owner=static_cast<unsigned char>(owner);
            Obj captured=table(0x6CAF0,word(center,0x12),500);
            if((p.regional_worker || !mod_features.mission_v2) && valid(captured) && !fn<int(__fastcall *)(Obj)>(GA(GA_234020))(captured) && !fn<int(__fastcall *)(Obj)>(GA(GA_234590))(captured)) {
                p.credit=true;p.build_chain=true;p.build_center=p.near_capture_hex;p.cycle_mask=0;p.progress_day=day;
            }
        }
    }
    Obj area = army_area(army);
    if (valid(area)) {
        p.previous_center = word(area, 0x3A);
        Obj center = table(0xE270, p.previous_center, 48399);
        p.previous_owner = valid(center) ? center[0x14] : 0;
        p.previous_hex = word(army, 0x2A);
        if(p.build_chain && p.build_center>=48400)p.build_center=p.previous_center;
    }
    p.observed_day=day;
    if(p.motion_hex!=word(army,0x2A)) {p.motion_hex=word(army,0x2A);p.motion_day=day;}
    return &p;
}
static bool reserved_hex(unsigned hex, Obj actor)
{ COST_SCOPE("ai_core:reserved_hex");
    for (unsigned i = 1; i <= 500; ++i) {
        Obj other = table(0x7E838, i, 500);
        if (!valid(other)) continue;
        if (word(other, 0x2A) == hex) return true;
        if (other != actor && (other[0x37] == 8 || other[0x37] == 9) && word(other, 0x42) == hex) return true;
    }
    return false;
}
static bool campaign_build_order(Obj army,unsigned facility,unsigned hex);
static Obj campaign_goal(unsigned city);
static bool hostile_city(Obj army, unsigned city);
static bool tribe_goal(unsigned city);
static bool attack_mode(unsigned mode);
// local340 (user 2026-11-26 「망루 투석대 뭐 그거 건설 금지하면 확실히 아예 모든 건설에서 빠져야해」) and the 2026-11-30 combat
// redesign stage 1 (user 「함정도 제거하고」, decision 「투석대는 건설 허가에서 늘 막음」): a banned kind is refused in every computer
// build: our orders (set_build), the original's permission 27AAC0 (build_permission, native_ai_wall.inl) and an order already
// under way (cancel_banned_build_order). [combat] ai_build_control bans 투석대 (6) and every trap; siege_no_watchtower stays an
// option for the watchtower (5). Traps = facility class 4: 11 불함정, 12 맹화함정, 13 화선, 14 구덩이, 17 낙석 (KB structs.md, 시설 id).
static bool trap_kind(unsigned kind) { return (kind >= 11 && kind <= 14) || kind == 17; }
// 2026-12-07 (user 「그냥 컴퓨터 군세는 망루 투석대 짓지말고 지금처럼 요새/진, 군악대만 짓기로하자」): 망루 (5) and 투석대 (6) are banned for
// every computer build whatever the switches; traps stay with ai_build_control. 2026-12-09 (user 「망루나 투석대 짓는 경로는 모두
// 지워줘」): the mod has no 망루·투석대 writer left; this ban only keeps the original's own orders and permission refused. The retired
// siege_no_watchtower flag is not read any more, nor the fixture switch tower_ban_always.
static bool build_kind_banned(unsigned kind) {
    return kind == 5 || kind == 6 || (trap_kind(kind) && mod_features.ai_build_control);
}
static bool military_class(unsigned facility);
// 2026-12-06 combat unification stage 1 (docs/COMBAT_REDESIGN.md 10.9; user 「건설루트는 모드가 무조건 지휘해야하고 기존 건설성향은
// … 반드시 퇴역」): the mod build ledger. Every build order the mod writes (campaign_build_order: the layer's fort, camp,
// watchtower, band and capture build, the morale bands) is noted as (force, hex, kind). A computer force's military facility or
// trap is then permitted by 27AAC0 (build_permission, native_ai_wall.inl) only inside the mod's own check (build_unlock_scope)
// or for a noted order. Every original build goes through army action 8 (+0x42 hex, +0x46 kind), which the original re-checks
// with 27A8D0 -> 27AAC0 when it plans the order, every day (273AC0) and at the start of work (28A200 -> 2DAE00) (KB
// rules_domestic 7.2-7.3, ai/roles 6 action table): an original order is refused when planned or cancelled by the original's
// own failure path. A load starts an empty ledger; the computer orders pending at that moment are adopted once, so a mod
// build under way keeps going. Walls (class 3) stay with ai_wall_block. The player force (direct and delegated corps) and
// tribes are never refused here.
// 2026-12-06 combat unification stage 4 (COMBAT_REDESIGN 10.9; user 「기존 규칙들 다 지우고 전투군세를 모드가 지휘하는거 하나로 통합」):
// the pre-layer siege writers (group / support step, near capture, siege priority, operation hold, idle recovery, the mission_v2
// march step and its native_on_mission pass, the old build credit and build_hold_wait) are no longer called in the game. An attack
// group the layer owns is commanded by the layer; one it does not own (or a fallback day) by the original tree, with the 0th-layer
// rules (individual priorities, cuts, banned-build cancels, facility destruction, the build ledger) on top. The fixture-only switch
// keeps the legacy fixture sequences that still exercise those functions; they go together in a later cleanup.
namespace layer_retired { static bool legacy_writers = false; }   // fixture switch only
namespace mod_build_ledger {
static bool rule_on = true;              // fixture switch only: the legacy permission fixtures run without the ledger rule
static bool retire_old_writers = true;   // fixture switch only: the legacy try_build sequence of native_fixture
struct Entry { Obj root = nullptr; int day = 0; unsigned short hex = 48400; unsigned char force = 0, kind = 0; };
static constexpr unsigned kSize = 1024;
static constexpr int kKeepDays = 180;   // an order older than this is not a live build any more
static Entry entries[kSize];
static unsigned next_slot;
static Obj adopted_root;
static SRWLOCK lock = SRWLOCK_INIT;
static bool ruled_kind(unsigned kind) { return kind && kind < 31 && (military_class(kind) || trap_kind(kind)); }
static void note_locked(unsigned force, unsigned kind, unsigned hex) {
    const int day = game_day();
    for (Entry &e : entries)
        if (e.root == world() && e.force == force && e.kind == kind && e.hex == hex) { e.day = day; return; }
    Entry &e = entries[next_slot++ % kSize];
    e.root = world(); e.day = day; e.hex = static_cast<unsigned short>(hex); e.force = static_cast<unsigned char>(force);
    e.kind = static_cast<unsigned char>(kind);
}
// A load or a new game: the pending computer build orders on the map are taken as the mod's (they survived the rule before).
static void adopt_locked() {
    if (adopted_root == world()) return;
    adopted_root = world();
    for (Entry &e : entries) e = Entry{};
    next_slot = 0;
    unsigned adopted = 0;
    for (unsigned i = 1; i <= 500; ++i) {
        Obj a = table(0x7E838, i, 500);
        if (!valid(a) || (a[0x37] != 8 && a[0x37] != 9) || word(a, 0x42) >= 48400 || !ruled_kind(a[0x46])) continue;
        const unsigned force = army_force(a);
        if (!computer_side_force(force)) continue;
        note_locked(force, a[0x46], word(a, 0x42));
        ++adopted;
    }
    log_event("build_ledger_adopt", adopted, 0, 0);
}
static void note(Obj army, unsigned kind, unsigned hex) {
    if (!valid(army) || hex >= 48400 || !ruled_kind(kind)) return;
    const unsigned force = army_force(army);
    if (!computer_side_force(force)) return;
    AcquireSRWLockExclusive(&lock);
    adopt_locked();
    note_locked(force, kind, hex);
    ReleaseSRWLockExclusive(&lock);
}
static bool has(unsigned force, unsigned kind, unsigned hex) {
    const int day = game_day();
    AcquireSRWLockExclusive(&lock);
    adopt_locked();
    bool found = false;
    for (const Entry &e : entries)
        if (e.root == world() && e.force == force && e.kind == kind && e.hex == hex && day - e.day <= kKeepDays) { found = true; break; }
    ReleaseSRWLockExclusive(&lock);
    return found;
}
}   // namespace mod_build_ledger
// Military spacing (user 2026-11-12 "간격 검사 넣기", report: two catapults side by side, one unfinished): the original
// 27AAC0 -> 27DAF0 ring finds neighbours through the tile's building id, and an unfinished site next to the chosen hex was
// not seen. A military facility (definition class +0x2C == 2) is never ordered within 2 hexes of another military
// facility of any force that already stands on the map, finished or not (fixdata interval 2). Armies only on their way
// to build are not counted (user: "건설하러 가는건 막으면 안돼").
static bool military_class(unsigned facility) {
    Obj d = facility && facility < 31 ? table(0x73958, facility, 30) : nullptr;
    return valid(d) && d[0x2C] == 2;
}
static bool military_spacing_blocked(Obj, unsigned facility, unsigned hex)
{ COST_SCOPE("ai_core:military_spacing_blocked");
    if (hex >= 48400 || !military_class(facility)) return false;
    for (unsigned i = 1; i <= 3000; ++i) {
        Obj b = table(0x6DA98, i, 3000);
        if (!valid(b) || b[0x12] >= 31 || word(b, 0x10) >= 48400 || word(b, 0x10) == hex || !military_class(b[0x12])) continue;
        if (distance(word(b, 0x10), hex) <= 2) return true;
    }
    return false;
}
// local166 (user 2026-11-15 "군사시설은 군사시설끼리 2헥스의 빈공간", "투석대를 연속해서 짓거나"): a new site is also not picked
// within 2 hexes of another army's pending military build order (action 8/9, Army+0x46 kind, +0x42 hex). Orders that are
// already on their way are left alone; the same hex (a group building one site together) does not count.
static bool military_order_near(Obj self, unsigned facility, unsigned hex)
{ COST_SCOPE("ai_core:military_order_near");
    if (hex >= 48400 || !military_class(facility)) return false;
    for (unsigned i = 1; i <= 500; ++i) {
        Obj other = table(0x7E838, i, 500);
        if (!valid(other) || other == self || (other[0x37] != 8 && other[0x37] != 9) || !military_class(other[0x46])) continue;
        const unsigned h = word(other, 0x42);
        if (h < 48400 && h != hex && distance(h, hex) <= 2) return true;
    }
    return false;
}
// local355 (user 2026-12-01 「군사시설 인접 몇헥스까지 건설불가인데 요새들 왜저래.. 그리고 왜이렇게 많이지어? 공성대상 10칸이내 건물제한
// 코드가 작동안하나봐」; local354 log: 22 of 24 capture builds stood 11..34 hexes from the target, outside the cap ring, and the
// original-path builds after a fallback had no cap at all). With [combat] military_layer, every computer build the mod orders
// (layer, capture, try_build) checks the building force's own military sites once: standing military facilities (class 2) and
// the force's pending military build orders (action 8/9, one per site, not the builder itself). A site is refused when an own
// military site stands within kOwnSpacing hexes (other than the site itself), or when it is a capped kind (진·요새·망루·투석대)
// and kBuildCap or more capped own sites stand within kSiteCapRange hexes of it with this one. The original 2-hex rule of any
// force stays (military_spacing_blocked / 27A8D0).
struct OwnSites { unsigned short hex[256]; unsigned char capped[256]; unsigned n = 0; };
static bool own_capped_kind(unsigned kind) { return kind >= 3 && kind <= 6; }
// 군악대 (7) keeps only the original 2-hex rule (user: the cap leaves the band out; local210 builds it at once on low morale).
static bool own_spaced_kind(unsigned kind) { return kind != 7 && military_class(kind); }
static bool own_rules_on(Obj builder) { return mod_features.military_layer && valid(builder) && computer_side_army(builder); }
static void own_military_sites(unsigned own, Obj self, OwnSites &s) { COST_SCOPE("ai_core:own_military_sites");
    s.n = 0;
    auto add = [&](unsigned hex, unsigned kind) {
        if (hex >= 48400 || s.n >= 256) return;
        for (unsigned k = 0; k < s.n; ++k) if (s.hex[k] == hex) return;
        s.hex[s.n] = static_cast<unsigned short>(hex); s.capped[s.n] = own_capped_kind(kind) ? 1 : 0; ++s.n;
    };
    for (unsigned i = 1; i <= 3000; ++i) {
        Obj b = table(0x6DA98, i, 3000);
        if (!valid(b) || b[0x13] != own || b[0x12] >= 31 || !own_spaced_kind(b[0x12])) continue;
        add(word(b, 0x10), b[0x12]);
    }
    for (unsigned i = 1; i <= 500; ++i) {
        Obj a = table(0x7E838, i, 500);
        if (!valid(a) || a == self || army_force(a) != own || (a[0x37] != 8 && a[0x37] != 9) || !own_spaced_kind(a[0x46])) continue;
        add(word(a, 0x42), a[0x46]);
    }
}
// 0 = allowed, 1 own spacing, 2 site cap.
static unsigned own_site_refused(const OwnSites &s, unsigned facility, unsigned hex) {
    if (hex >= 48400 || !own_spaced_kind(facility)) return 0;
    unsigned capped = 0;
    for (unsigned k = 0; k < s.n; ++k) {
        if (s.hex[k] == hex) continue;
        const int d = distance(s.hex[k], hex);
        if (!military_layer_policy::own_spaced(d)) return 1;
        if (s.capped[k] && d <= military_layer_policy::kSiteCapRange) ++capped;
    }
    return own_capped_kind(facility) && !military_layer_policy::build_room(capped, 1) ? 2u : 0u;
}
// local214 (user 2026-11-17 "원작의 건설 가능/불가능 조건을 반드시 만족해야해"): the final check 27A8D0 calls 27AAC0 with
// check_policy 0, and 27AAC0 runs the unlock check 2C6D40 (the force's policy effect level 41E7B0 >= the facility's
// threshold, e.g. band 13/4, fort 13/7, catapult 13/10, rockfall 24/5; KB rules_domestic 7.2 item 8) only when it is not 0
// (ghidra 27A8D0 / 27AAC0 / 2C6D40). local216 (user 2026-11-17 "굳이 중복비용들여야하나 ... 원작함수를 잘고쳐서 1번만 제대로
// 검사"): our orders make one call to 27A8D0 inside build_unlock_scope, and the 27AAC0 hook (build_permission, a core link
// of the combat module: without it no mod build code runs) turns 27A8D0's 0 into 1 for that call only, so the one
// original check covers the unlock too. Original AI and player calls keep their own argument.
static __declspec(thread) int build_unlock_scope;   // read by build_permission (native_ai_wall.inl)
static bool build_possible(GameList *people, Obj tile, Obj definition)
{ COST_SCOPE("ai_core:build_possible");
    ++build_unlock_scope;
    const bool ok = fn<int(__fastcall *)(GameList *, Obj, Obj)>(GA(GA_27A8D0))(people, tile, definition) != 0;
    --build_unlock_scope;
    return ok;
}
static bool set_build(Obj army, unsigned facility, unsigned hex)
{ COST_SCOPE("ai_core:set_build");
    if(campaign_castle_locked(army))return false;
    if (army[0x140] || !facility || facility >= 31 || hex >= 48400) return false;
    if (computer_army(army) && (facility == 9 || facility == 10)) return false;
    if (computer_army(army) && build_kind_banned(facility)) return false;   // local340, stage 1
    return campaign_build_order(army,facility,hex);
}

static bool continue_build(Obj army, Progress &p)
{
    COST_SCOPE("continue_build");
    if(campaign_castle_locked(army))return false;
    if (!p.facility || p.construction_hex >= 48400) return false;
    // local340: a banned kind keeps no build of ours (the order itself is taken back by cancel_banned_build_order in
    // apply_priority); the caller goes on with its mission.
    if (computer_army(army) && build_kind_banned(p.facility)) {
        p.facility = 0; p.credit = false; p.build_chain = false; p.finished_build = false;
        return false;
    }
    Obj tile = table(0xE270, p.construction_hex, 48399);
    if (!valid(tile)) { p.facility = 0; return false; }
    unsigned building_id = word(tile, 0x1A);
    if (building_id > 0 && building_id <= 3000) {
        Obj building = fn<Obj(__fastcall *)(Obj)>(GA(GA_2315A0))(tile);
        if (!valid(building) || building[0x13] != army_force(army) || building[0x12] != p.facility) {
            p.facility = 0; return false;
        }
        int maximum = fn<int(__fastcall *)(Obj)>(GA(GA_2AE450))(building);
        if (maximum <= 0) { p.facility = 0; return false; }
        if (word(building, 0x14) >= maximum) {
            p.cycle_mask|=1u<<p.facility;
            if((p.facility>=11 && p.facility<=14) || p.facility==17)p.cycle_mask|=(15u<<11)|(1u<<17);
            p.facility = 0; p.finished_build = true;
            // Keep the captured base until its native capacity is filled.
            p.build_chain=true;
            Obj context=pointer(world(),0x871E8);
            p.return_deadline_day=fn<int(__fastcall *)(Obj)>(GA(GA_32DD00))(context+0x34)+10;
            p.progress_day=game_day();
            log_event("build_finished_resume_campaign", army_id(army), p.city, p.construction_hex);
            return false;
        }
        return set_build(army, p.facility, p.construction_hex);
    }
    Obj person = table(0x158, word(army, 0x12), 6000);
    Obj definition = table(0x73958, p.facility, 30);
    Obj origin = fn<Obj(__fastcall *)(Obj)>(GA(GA_22BFE0))(army);
    Obj force = table(0xDF30, army_force(army), 51);
    if (!valid(person) || !valid(definition) || !valid(origin) || !valid(force)) {
        p.facility = 0; return false;
    }
    auto resource = *reinterpret_cast<int(__fastcall **)(Obj)>(pointer(origin, 0) + 0x90);
    int cost = fn<int(__fastcall *)(Obj, Obj)>(GA(GA_2AD6C0))(force, definition);
    if (cost < 0 || resource(origin) < cost) { p.facility = 0; return false; }
    GameList people; list_init(people, GA(GA_13466B0)); list_add(people, person);
    const bool possible = build_possible(&people, tile, definition);   // local216: one original check incl. unlock
    list_free(people);
    if (!possible) { p.facility = 0; return false; }
    if (military_spacing_blocked(army, p.facility, p.construction_hex)) {   // a neighbour started meanwhile: give the site up
        log_event("build_spacing_released", army_id(army), p.facility, p.construction_hex);
        p.facility = 0; return false;
    }
    return set_build(army, p.facility, p.construction_hex);
}

// ai_trace (user 2026-11-11 "원작 판단 방식을 알고싶어 ... 진단판으로 이걸 다 볼 수 있게", diagnostic build only): follow every
// computer departure the original orders to build (action 8/9) and every departure or army of a watched commander
// ([diagnostics] watch_officers) from the dispatch to its disappearance. Logs, all read only:
//   trace_departure       person, source city << 16 | soldiers, action << 24 | kind << 16 | facility
//   trace_departure_goal  person, target id (hex / city / facility), formation
//   trace_departure_call  person, 1st / 2nd game-image return address (RVA) of the dispatch call (which original node)
//   trace_departure_call2 person, 3rd / 4th return address
//   trace_departure_army  army, troops id << 16 | mission kind (troops +0x14), troops goal (+0x16)
//   trace_order           army, action << 24 | kind << 16 | target, hex           (each day it changed)
//   trace_troops          army, troops id << 16 | mission kind, goal               (each day it changed)
//   trace_build           army, facility << 24 | durability, max durability       (while building)
//   trace_gone            army, commander, last hex                                (left the map: home, defeat, merged)
#ifndef NO_RUNTIME_LOG
namespace ai_trace {
struct Track { Obj root = nullptr, army = nullptr; unsigned commander = 0, order = 0, troops = 0, hex = 48400, build = 0; int born = 0; };
static Track tracks[501];
static unsigned officers[16], officer_count; static bool loaded;
static void load() {
    if (loaded) return; loaded = true;
    wchar_t path[MAX_PATH], text[256] = {};
    if (!mod_ini_path(path, L"기능설정.ini")) return;
    GetPrivateProfileStringW(L"diagnostics", L"watch_officers", L"", text, 256, path);
    for (wchar_t *s = text; *s && officer_count < 16;) {
        while (*s && (*s < L'0' || *s > L'9')) ++s;
        unsigned v = 0; bool any = false; while (*s >= L'0' && *s <= L'9') { v = v * 10 + static_cast<unsigned>(*s - L'0'); ++s; any = true; }
        if (any && v) officers[officer_count++] = v;
    }
}
static bool officer(unsigned person) { load(); for (unsigned i = 0; i < officer_count; ++i) if (officers[i] == person) return true; return false; }
static bool tracked(Obj army) {
    if (!diagnostic_logging || !valid(army)) return false;
    const unsigned id = army_id(army);
    if (id && id <= 500 && tracks[id].root == world() && tracks[id].army == army && tracks[id].commander == word(army, 0x12)) return true;
    return officer(word(army, 0x12));
}
static unsigned order_of(Obj a) { return (static_cast<unsigned>(a[0x37]) << 24) | (static_cast<unsigned>(a[0x38]) << 16) | word(a, 0x3A); }
static unsigned troops_of(Obj a) {
    Obj t = table(0x7F8D8, word(a, 0x58), 500);
    return valid(t) ? (static_cast<unsigned>(word(a, 0x58)) << 16) | (word(t, 0x14) & 0xFFFF) : 0xFFFF0000u;
}
static unsigned goal_of(Obj a) { Obj t = table(0x7F8D8, word(a, 0x58), 500); return valid(t) ? word(t, 0x16) : 65535u; }
static size_t image_bytes() {
    static size_t n;
    if (!n && image) {
        const IMAGE_DOS_HEADER *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(image);
        n = reinterpret_cast<const IMAGE_NT_HEADERS *>(reinterpret_cast<const unsigned char *>(image) + dos->e_lfanew)->OptionalHeader.SizeOfImage;
    }
    return n;
}
// Called by sortie_dispatch with the final command and the army the original made (nullptr when refused).
static void departure(const unsigned *c, Obj army) {
    if (!diagnostic_logging || !c) return;
    const bool build = c[13] == 8 || c[13] == 9;
    if (!build && !officer(c[0])) return;
    Obj person = table(0x158, c[0], 6000);
    const unsigned city = valid(person) ? word(person, 0xE2) : 65535u;
    log_event("trace_departure", c[0], (city << 16) | (c[2] & 0xFFFF), (c[13] << 24) | ((c[14] & 0xFF) << 16) | (c[23] & 0xFFFF));
    log_event("trace_departure_goal", c[0], c[15], c[3]);
    void *frames[16] = {}; unsigned rva[4] = {}, found = 0;
    const USHORT n = RtlCaptureStackBackTrace(1, 16, frames, nullptr);
    const uintptr_t base = reinterpret_cast<uintptr_t>(image), size = image_bytes();
    for (USHORT i = 0; i < n && found < 4; ++i) {
        const uintptr_t at = reinterpret_cast<uintptr_t>(frames[i]);
        if (base && at >= base && at - base < size) rva[found++] = static_cast<unsigned>(at - base);
    }
    log_event("trace_departure_call", c[0], rva[0], rva[1]);
    log_event("trace_departure_call2", c[0], rva[2], rva[3]);
    if (!valid(army)) { log_event("trace_departure_army", 0, 0, c[0]); return; }
    const unsigned id = army_id(army);
    log_event("trace_departure_army", id, troops_of(army), goal_of(army));
    if (!id || id > 500) return;
    Track &t = tracks[id];
    t = Track{}; t.root = world(); t.army = army; t.commander = word(army, 0x12); t.born = game_day();
    t.order = order_of(army); t.troops = troops_of(army); t.hex = word(army, 0x2A);
}
// Daily (route_hook slot 0): each tracked army's order, troops mission and construction when they changed; the day it leaves.
static void daily() {
    if (!diagnostic_logging) return;
    load();
    for (unsigned i = 1; i <= 500; ++i) {
        Track &t = tracks[i];
        Obj a = table(0x7E838, i, 500);
        const bool alive = valid(a) && !a[0x140] && word(a, 0x2A) < 48400;
        if (t.root == world() && t.army) {
            if (!alive || a != t.army || word(a, 0x12) != t.commander) {
                log_event("trace_gone", i, t.commander, t.hex); t = Track{};
                if (!alive) continue;
            }
        }
        if (!alive) continue;
        if (!(t.root == world() && t.army == a)) {
            if (!officer(word(a, 0x12))) continue;
            t = Track{}; t.root = world(); t.army = a; t.commander = word(a, 0x12); t.born = game_day(); t.order = 0xFFFFFFFFu; t.troops = 0xFFFFFFFFu;
            log_event("trace_watch_start", i, t.commander, word(a, 0x2A));
        }
        t.hex = word(a, 0x2A);
        const unsigned order = order_of(a), troops = troops_of(a);
        if (order != t.order) { log_event("trace_order", i, order, t.hex); t.order = order; }
        if (troops != t.troops) { log_event("trace_troops", i, troops, goal_of(a)); t.troops = troops; }
        if (a[0x37] == 8 || a[0x37] == 9) {
            Obj tile = table(0xE270, word(a, 0x42), 48399);
            unsigned b = valid(tile) ? word(tile, 0x1A) : 0, state = 0, maximum = 0;
            if (b && b <= 3000) {
                Obj f = table(0x6DA98, b, 3000);
                if (valid(f)) { state = (static_cast<unsigned>(f[0x12]) << 24) | word(f, 0x14); maximum = static_cast<unsigned>(fn<int(__fastcall *)(Obj)>(GA(GA_2AE450))(f)); }
            } else state = static_cast<unsigned>(a[0x46]) << 24;
            if (state != t.build) { log_event("trace_build", i, state, maximum); t.build = state; }
        }
    }
}
}
#define AI_TRACE_DEPARTURE(c, army) ai_trace::departure((c), (army))
#define AI_TRACE_DAILY() ai_trace::daily()
#define AI_TRACE_TRACKED(army) ai_trace::tracked(army)
#else
#define AI_TRACE_DEPARTURE(c, army) ((void)0)
#define AI_TRACE_DAILY() ((void)0)
#define AI_TRACE_TRACKED(army) false
#endif
