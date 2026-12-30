// [combat] siege_guard (user 2026-11-10, local17). Computer siege-group field armies whose commander has
// effective intelligence >= 80 intercept player armies (direct or delegated corps) within siege_guard::kRadius = 6 hexes (local160; 10 at local148, 6 at local43, 5 before).
//
// Rule "off = original, nothing in the save": the original per-army tick 273AC0 reads the engage option
// Army+0x40 once at its start and never writes it (2 = engage enemies in range). The two outer callers
// (273100 at 2732CA, 276250 at 276296) are wrapped: only for a guard with a live player army within 5 hexes
// the option is set to 2 for the duration of that one call and put back afterwards (when it is still 2).
// The search inside the engage branch (2B76B0 at 27402F, native radius 3) uses radius 5 for that guard.
// The guard set is a memory-only table, rebuilt once per game day. Switch off or DLL unload = the three
// CALLs are restored; no Army field keeps a mod value.
#include "base_roster.h"
#include "siege_guard_policy.h"

static Obj allocate_near(Obj call,unsigned bytes);   // defined later in native_adapter.cpp

namespace siege_guard_hook {

struct Guard {
    Obj root = nullptr;      // world() when chosen
    Obj army = nullptr;      // guard army object
    unsigned commander = 0;  // Army+0x12 when chosen
};
static Guard guards[501];               // keyed by army id; static storage, game thread only
static unsigned players[500];           // live player-force army ids, refreshed once per game day
static unsigned player_count;
static int built_day = -1000000;
static Obj built_root;
static thread_local Obj active_army;    // army whose 273AC0 call currently runs with the transient option (review CR-06: per thread)

using Tick = void(__fastcall *)(Obj);
using Collect = unsigned(__fastcall *)(Obj, int, Obj);

static bool player_side_army(Obj army) { COST_SCOPE("siege_guard:player_side_army");
    unsigned player = player_force();
    return player && valid(army) && army_force(army) == player;
}

// [combat] wall_hold_chase (user 2026-11-21 「저돌이나 적근접시 공격을 가진 부대가 중립건물을 공격하고 있으면 바다위에서 갈팡질팡」,
// 2026-11-22 「중립건물 칠때만 무효화되어야해 다른때에는 저돌이 켜져야해」, docs/NEUTRAL_WALL_AGE.md 4절): the wall a computer-side army
// is attacking for the mod - a route_hook breach entry (hit response, shortest way, every fifth army, siege weapons) whose wall
// stands, or without route_hook the older destroy mission (destroy_reason 1..3, order 6/11 on a neutral wall). 0 = none: the
// original engage option and 저돌 work as usual (on the way home, between targets, every other army).
static unsigned wall_held(Obj army) { COST_SCOPE("siege_guard:wall_held");
    if (!mod_features.wall_hold_chase || !valid(army) || army[0x140] || !computer_side_army(army)) return 0;
    const unsigned id = army_id(army);
    const Progress *p = id && id <= 500 && progress[id].army == army && progress[id].root == world() ? &progress[id] : nullptr;
    unsigned wall = route_hook::holds_wall(army);
    // The older path still gives reason 2 without route_hook_hit and reasons 1/3 without route_hook_breach (path_wall off).
    if (!wall && p && p->destroy_reason >= 1 && p->destroy_reason <= 3 &&
        army[0x37] == 6 && army[0x38] == 11) {
        Obj b = table(0x6DA98, word(army, 0x3A), 3000);
        const unsigned kind = valid(b) ? b[0x12] : 0u;
        if ((kind == 9 || kind == 10 || kind == 16) && !b[0x13] && word(b, 0x14) && word(b, 0x10) < 48400) wall = word(army, 0x3A);
    }
    return wall_age::hold_chase(true, wall != 0, true, p && (p->returning || p->forced_return)) ? wall : 0u;
}

static bool capable(Obj army) { COST_SCOPE("siege_guard:capable");
    if (!valid(army) || army[0x140] || !computer_side_army(army)) return false;
    if (wall_held(army)) return false;   // wall_hold_chase: a wall breaker is no guard
    // local88: a home-capture / retake worker rides in a group of kind 10 too, but it is no siege army.
    { const unsigned id = army_id(army); if (id && id <= 500 && progress[id].army == army && progress[id].regional_worker) return false; }
    if (path_wall_locked(army, 0) || path_wall_done(army, 0)) return false;   // a path_wall demolition keeps its mission
    unsigned gid = word(army, 0x58);
    Obj group = gid && gid <= 500 ? table(0x7F8D8, gid, 500) : nullptr;
    if (!valid(group) || !attack_mode(word(group, 0x14)) || !belongs_to_troops(army, group)) return false;
    unsigned commander = word(army, 0x12);
    Obj c = commander ? table(0x158, commander, 6000) : nullptr;
    if (!valid(c) || word(c, 0x10) != commander) return false;
    unsigned value = static_cast<unsigned>(fn<int(__fastcall *)(Obj, unsigned, unsigned)>(GA(GA_231770))(c, 2, 0xFFF));
    return siege_guard::guard_capable(army[0x1B], value, false);
}

// Once per game day (first tick of the day): the guard table and the player army list.
static void rebuild() { COST_SCOPE("siege_guard:rebuild");
    Obj root = world();
    int day = game_day();
    if (root == built_root && day == built_day) return;
    built_root = root; built_day = day;
    player_count = 0;
    unsigned count = 0;
    for (unsigned id = 1; id <= 500; ++id) {
        guards[id] = Guard{};
        Obj a = root ? table(0x7E838, id, 500) : nullptr;
        if (!valid(a) || a[0x140]) continue;
        if (player_side_army(a)) { if (player_count < 500) players[player_count++] = id; continue; }
        if (!capable(a)) continue;
        guards[id].root = root; guards[id].army = a; guards[id].commander = word(a, 0x12);
        ++count;
    }
#ifndef NO_RUNTIME_LOG
    log_event("siege_guard_day", count, player_count, static_cast<unsigned>(day));
#endif
}

static bool is_guard(Obj army) { COST_SCOPE("siege_guard:is_guard");
    unsigned id = army_id(army);
    if (!id || id > 500) return false;
    const Guard &g = guards[id];
    return g.army == army && g.root == world() && word(army, 0x12) == g.commander && !army[0x140];
}

// [combat] siege_guard_range 1..4 -> 6/8/10/12 hexes (user 2026-11-15); kRadius is the default.
static int guard_radius() { return siege_guard::kRadius + 2 * (static_cast<int>(mod_features.siege_guard_range) - 1); }

static bool player_near(Obj army) { COST_SCOPE("siege_guard:player_near");
    unsigned here = word(army, 0x2A);
    if (here >= 48400) return false;
    for (unsigned i = 0; i < player_count; ++i) {
        Obj other = table(0x7E838, players[i], 500);
        if (!valid(other) || other[0x140] || !player_side_army(other)) continue;
        unsigned hex = word(other, 0x2A);
        if (hex < 48400 && distance(here, hex) <= guard_radius()) return true;
    }
    return false;
}

// Wrapper for the two outer 273AC0 calls. Recursive 274EA9 calls run inside it untouched.
static void __fastcall tick(Obj army) { COST_SCOPE("siege_guard:tick");
    Tick original = fn<Tick>(GA(GA_273AC0));
    if (!enabled || !mod_features.siege_guard || !army || active_army) { COST_ORIG("siege_guard:original"); original(army); return; }
    rebuild();
    // wall_hold_chase: an army assigned to a wall during the day leaves the guards at once (rebuild runs once a day).
    if (!is_guard(army) || wall_held(army) || !player_near(army)) { COST_ORIG("siege_guard:original"); original(army); return; }
    unsigned char old = army[0x40];
    static int logged_day[501];
    const unsigned id = army_id(army);
    if (id && id <= 500 && logged_day[id] != game_day()) {   // once per army and day: the guard engaged with option 2
        logged_day[id] = game_day();
        log_event("siege_guard_engage", id, word(army, 0x12), word(army, 0x2A));
    }
    active_army = army;
    if (old != 2) army[0x40] = 2;
    {COST_ORIG("siege_guard:original"); original(army);}
    if (old != 2 && army[0x40] == 2) army[0x40] = old;
    active_army = nullptr;
}

// The engage-branch search (sole 2B76B0 caller). Radius 5 only for the guard inside its wrapped tick.
// wall_hold_chase: for an army that breaks a neutral wall for the mod, no candidate (0 found, the list left empty), so 273AC0
// does not call 2903E0 and sets no chase target (KB: 273AC0 only acts on a count > 0; the engage option and 저돌 both reach
// the chase through this one call). Fighting an adjacent enemy stays the original combat's.
static unsigned __fastcall collect(Obj army, int radius, Obj list) { COST_SCOPE("siege_guard:collect");
    Collect original = fn<Collect>(GA(GA_2B76B0));
    if (enabled && army) {
        if (const unsigned wall = wall_held(army)) {
            static int logged_day[501];
            const unsigned id = army_id(army);
            if (id && id <= 500 && logged_day[id] != game_day() + 1) {   // once per army and day
                logged_day[id] = game_day() + 1;
                log_event("wall_chase_hold", id, wall, static_cast<unsigned>(radius));
            }
            return 0;
        }
    }
    if (enabled && mod_features.siege_guard && army && army == active_army && radius < guard_radius())
        radius = guard_radius();
    return original(army, radius, list);
}
static bool wanted() { return mod_features.siege_guard || mod_features.wall_hold_chase; }

static bool call_targets(unsigned site, unsigned target) { COST_SCOPE("siege_guard:call_targets");
    if (!image || image[site] != 0xE8) return false;
    int delta = 0;
    memcpy(&delta, image + site + 1, 4);
    return image + site + 5 + delta == image + target;
}

static CallLink calls[3];
static Obj relay;
static bool ready;

// 0 = prepared (or off), 1 = a CALL no longer targets its original function, 2 = prepare failed.
static unsigned prepare() { COST_SCOPE("siege_guard:prepare");
    for (auto &c : calls) c = CallLink{};
    ready = false;
    if (!wanted()) return 0;   // the tick CALLs pass straight through without siege_guard
    const unsigned sites[3] = {GA(GA_2732CA), GA(GA_276296), GA(GA_27402F)};
    const unsigned targets[3] = {GA(GA_273AC0), GA(GA_273AC0), GA(GA_2B76B0)};
    for (unsigned i = 0; i < 3; ++i) if (!sites[i] || !targets[i] || !call_targets(sites[i], targets[i])) return 1;
    if (!relay) relay = allocate_near(image + sites[0], 0x1000);
    if (!relay) return 2;
    DWORD old = 0;
    if (!VirtualProtect(relay, 4096, PAGE_EXECUTE_READWRITE, &old)) return 2;
    absolute_jump(relay, reinterpret_cast<void *>(&tick));
    absolute_jump(relay + 32, reinterpret_cast<void *>(&collect));
    bool ok = call_prepare(calls[0], sites[0], relay) && call_prepare(calls[1], sites[1], relay) &&
              call_prepare(calls[2], sites[2], relay + 32);
    if (!VirtualProtect(relay, 4096, PAGE_EXECUTE_READ, &old) || !FlushInstructionCache(GetCurrentProcess(), relay, 64)) ok = false;
    if (!ok) return 2;
    ready = true;
    return 0;
}

static void restore() { COST_SCOPE("siege_guard:restore");
    for (unsigned i = 3; i > 0; --i) call_restore(calls[i - 1]);
    ready = false;
}

// Each CALL is re-validated at publish; any failure restores the ones already written.
static bool publish() { COST_SCOPE("siege_guard:publish");
    if (!wanted()) return true;   // an off switch is not a publish failure
    bool ok = ready;
    for (unsigned i = 0; i < 3 && ok; ++i) {
        int delta = 0;
        memcpy(&delta, image + calls[i].site + 1, 4);
        ok = image[calls[i].site] == 0xE8 && delta == calls[i].original && call_publish(calls[i]);
    }
    if (!ok) restore();
#ifndef NO_RUNTIME_LOG
    log_event("siege_guard_installed", ok ? 1u : 0u, 0, 0);
#endif
    return ok;
}

}   // namespace siege_guard_hook
// [combat] siege_fort_first (local74, camp_hook: the original 61F10 camp became a fort or band) was retired by the 2026-12-06
// combat unification stage 1: the original camp is never planned for a computer force (camp_gate_hook below, mod_build_ledger).

// The original camp of a computer 61F10 group (local340 siege_no_build, user 2026-11-26 「B안으로 진행」; since the 2026-11-30 combat
// redesign stage 1 part of [combat] ai_build_control, proposal 「원작 군세 진 건설 거절」). 61F10 reserves its camp build (+0x1F = 1;
// the final branch then calls 72D30, which writes build action 8 to every free member) only while the group's representative
// army (22FC40, CALL at 64907) stands under 11 hexes from the current relay region centre (2ACB80, CALL at 64912, then
// cmp eax,0Ah / jg past the reservation; KB ai/roles.md 6-1, bytes checked on 1a4a447d). For a computer army that distance
// answers 11, so the original skips its own reservation and runs CC160 as on any run without a camp site. Skipping 72D30 instead
// would leave stage 4, which the next run resets to 0 and reserves again: CC160 would run only every second run. The first CALL
// is only watched (the army it returns names the group); the other 2ACB80 calls of 61F10 stay untouched. Switch off or DLL
// unload = original bytes. A refused CALL switches only this camp refusal off (id 96; the 투석대·함정 bans and the corps build
// refusal stay), since the mod cancelling the members' orders of a reserved original camp would hold the group at stage 2.
namespace camp_gate_hook {
using Representative = Obj(__fastcall *)(Obj);
using Distance = int(__fastcall *)(unsigned, unsigned);
static CallLink calls[2];
static Obj relay;
static bool ready;
static bool failed;   // prepare or publish refused: the camp refusal alone is off (feature_off 96)
static bool wanted() { return mod_features.ai_build_control && !failed; }
static __declspec(thread) Obj last_army;
static Obj __fastcall representative(Obj troops) { COST_SCOPE("camp_gate:representative");
    Obj army = fn<Representative>(GA(GA_22FC40))(troops);
    last_army = army;
    return army;
}
static int __fastcall distance_gate(unsigned from, unsigned to) { COST_SCOPE("camp_gate:distance");
    const int d = fn<Distance>(GA(GA_2ACB80))(from, to);
    Obj army = last_army; last_army = nullptr;
    if (d > 10 || !enabled || !wanted()) return d;
    // 0 = gate the camp; 1 = no representative army seen, 2 = its hex is not the measured one, 3 = not a computer army (the
    // player's direct or delegated corps, a tribe, a band army).
    const unsigned miss = !valid(army) ? 1u : word(army, 0x2A) != (from & 0xFFFFu) ? 2u : !computer_side_army(army) ? 3u : 0u;
#ifndef NO_RUNTIME_LOG
    // siege_camp_gate: army, real distance, relay region centre. siege_camp_gate_miss: army (0 = none), reason, real distance
    // (a camp that still goes up is explained by the miss rows). Each once per army and day.
    static int logged[501], missed[501];
    const unsigned id = valid(army) ? army_id(army) : 0u;
    if (id <= 500) {
        int &last = miss ? missed[id] : logged[id];
        if (last != game_day() + 1) {
            last = game_day() + 1;
            if (miss) log_event("siege_camp_gate_miss", id, miss, static_cast<unsigned>(d));
            else log_event("siege_camp_gate", id, static_cast<unsigned>(d), to);
        }
    }
#endif
    return miss ? d : 11;
}
// 0 = prepared (or off), 1 = a CALL no longer targets its original function, 2 = prepare failed.
static unsigned prepare() { COST_SCOPE("camp_gate:prepare");
    calls[0] = calls[1] = CallLink{};
    ready = false; failed = false;
    if (!wanted()) return 0;
    const unsigned sites[2] = {GA(GA_64907), GA(GA_64912)};
    const unsigned targets[2] = {GA(GA_22FC40), GA(GA_2ACB80)};
    for (unsigned i = 0; i < 2; ++i) if (!sites[i] || !targets[i] || !siege_guard_hook::call_targets(sites[i], targets[i])) return 1;
    if (!relay) relay = allocate_near(image + sites[0], 0x1000);
    if (!relay) return 2;
    DWORD old = 0;
    if (!VirtualProtect(relay, 4096, PAGE_EXECUTE_READWRITE, &old)) return 2;
    absolute_jump(relay, reinterpret_cast<void *>(&representative));
    absolute_jump(relay + 32, reinterpret_cast<void *>(&distance_gate));
    bool ok = call_prepare(calls[0], sites[0], relay) && call_prepare(calls[1], sites[1], relay + 32);
    if (!VirtualProtect(relay, 4096, PAGE_EXECUTE_READ, &old) || !FlushInstructionCache(GetCurrentProcess(), relay, 64)) ok = false;
    if (!ok) return 2;
    ready = true;
    return 0;
}
static void restore() { COST_SCOPE("camp_gate:restore");
    for (unsigned i = 2; i > 0; --i) call_restore(calls[i - 1]);
    ready = false;
}
static bool publish() { COST_SCOPE("camp_gate:publish");
    if (!wanted()) return true;
    bool ok = ready;
    for (unsigned i = 0; i < 2 && ok; ++i) {
        int delta = 0;
        memcpy(&delta, image + calls[i].site + 1, 4);
        ok = image[calls[i].site] == 0xE8 && delta == calls[i].original && call_publish(calls[i]);
    }
    if (!ok) restore();
#ifndef NO_RUNTIME_LOG
    log_event("camp_gate_installed", ok ? 1u : 0u, 0, 0);
#endif
    return ok;
}
}   // namespace camp_gate_hook

// [combat] military_layer (local351, user 2026-12-01 「전투부대 … 전부 우리 모드가 장악해서 출진하게한다. 레이어를 만들어서 겹치지 않게
// 이동하는것도 일단 원작을 복제하긴하는데 우리가 제어하게될거야」, docs/COMBAT_REDESIGN.md 10). A computer group that attacks a hostile city
// or gate (kind 8/9/10/11/22, every member a computer-side, sortie-controlled field army: no transport, no retake / intercept / wall
// companion, no path_wall lock) is the layer's: retake_tree_hook runs military_layer::run instead of the original group tree D4E20.
// Ownership is decided again at every tree run from these facts (Progress is cleared on load). The group tree runs only on the AI
// turn (game day % 10 == 0, once per 순; local356 log: all 1,144 layer lines on those days), so "day" below means that turn: the
// layer writes orders once per 순, the game rule (user 2026-12-01). Stages (military_layer_policy):
//   march    the group work list +0x18 (mission_v2's capture region and 61F10's front insert of the representative's hostile region
//            first, as city_node and 61F10 do inside the skipped tree); the first entry whose centre is not ours is the relay region,
//            members get the 73E60 shape 2ECEA0(1) + 2ECF00(9, centre) through the mod's move writer (A3370 ... 26E260), then 27D490
//            (kinds 8/9/10/22 only, as 61F10). No relay left: the original city attack shape (offensive_order / gate 2ECEA0(5) +
//            2ECF00(6, gate-51)). local367: a region base within kNearRange of the representative (not ours / allied, not the target
//            region, not port / castle, detour <= kNearDetour, reached within the 순) comes before the route list's region. A relay
//            region that turned ours gets no build (2026-12-09: the capture fort of local351/367 is retired, one fort near the
//            target is enough).
//   judgment representative within kJudgeRange of the target: fall days = durability / the members' daily breach (2AC5A0 ...,
//            the damage preview arithmetic); fort_first -> build, else assault.
//   build    an own finished fort/camp within kFortMax is used as it is; else the nearest legal own tile 5..10 from the target
//            (27A8D0 incl. unlock, spacing), every free member builds it together (72D30's shape, our set_build); build_room
//            keeps our own facilities near the target below kBuildCap in total (at most 3). No watchtower (2026-12-09 retired).
//            local367: an own fort under way within kFortMax gets every free member instead of a new fort; 2026-12-09: with a fort
//            order (new or joined) and kBandMembers free, one builds a 군악대 on the legal tile nearest the fort the same turn;
//            build_exit: kBuildWalkDays with nothing standing, no durability rise since the last 순, or kBuildMaxDays -> assault.
//   spring   free members gather within 2 hexes of the fort and hold (738A0's 2ECEA0(13) + 2ECF00(9, own hex)); assault when every
//            gathered member's buff (+0x53 / 4) lasts the walk + 3 days or after kSpringDays.
//   assault  the original city attack shape for every free member, then 27D490.
//   respond  (local359, before the stages; march, spring, assault outside the target region) 61F10 + 738A0: a member's commander sees
//            hostile armies within his 지력 radius (sight_radius); the first one reached within the 순 and the hostile armies within 8
//            hexes of it get free members (army attack 2ECEA0(7) + 2ECF00(0x1B, id)) until their strength (B6F50) passes each foe's;
//            the free members left keep the stage duty (local367: no guard stop, they march on to the next region).
// Busy members (facility / army attack, build, retreat, supply cut, route_hook wall, mod forced return or combat duty) keep their order;
// the unit tree (first_army_node and below) still runs for every member, so engagement, tactics and retreat stay the original's. The
// mod march / build writers of apply_priority, cut_node and retreat_node skip a member of a group the layer stepped today or yesterday
// (member()); a fallback day clears that stamp. Safety valve: a marching / assaulting group with nobody busy whose representative stood
// still more than kStillDays runs the original tree until it moves (layer_fallback). Switch off, DLL absent or the tree CALLs refused
// (feature_off 93) = the original group tree and the older mod writers as before.
#ifdef SORTIE_FORMATION
namespace military_layer {
using namespace military_layer_policy;
struct Mission {
    Obj root = nullptr, group = nullptr;
    unsigned short city = 0, leader = 0;
    Stage stage = kMarch;
    unsigned char fort_kind = 0;
    bool judged = false;
    unsigned short fort_hex = 48400, still_hex = 48400;
    int stage_day = 0, stamp = -1000000, step_day = -1000000, fallback_day = -1000000, still_day = 0;
    // local359 response: the foe's commander (738A0 keeps its opponent as the commander, +0x28), the members it ordered to fight, the
    // local367: local359's guard of the region taken last is gone (user 2026-12-02 「공성군세 적 감지하면 멈춰있는거 별로야 왜자꾸 멈추지
    // 계속 거점 점령해야지」): the members not sent against the foe go on with their stage.
    unsigned short foe_person = 0;
    unsigned short fighters[32] = {};
    unsigned char fighter_n = 0;
    // local367: the fort's durability at the layer's last turn (build_exit), and the one band ordered for this sortie's fort
    unsigned build_hp = 0;
    bool band_done = false;
};
static Mission missions[501];   // keyed by group id; game AI thread under policy_lock
// army_mod_label (2026-12-07): one journal line for every member of group gid (army_journal::note per army).
static void note_gid(unsigned gid, const wchar_t *format, ...) {
    if (!army_journal::on() || !gid || gid > 500) return;
    wchar_t text[army_journal::kText];
    va_list args; va_start(args, format); _vsnwprintf_s(text, army_journal::kText, _TRUNCATE, format, args); va_end(args);
    for (unsigned i = 1; i <= 500; ++i) {
        Obj a = table(0x7E838, i, 500);
        if (valid(a) && word(a, 0x58) == gid) army_journal::note(a, L"%s", text);
    }
}
static const wchar_t *stage_label(unsigned s) { static const wchar_t *const n[] = {L"진군", L"건설", L"대기", L"공격"}; return s < 4 ? n[s] : L"?"; }
static const wchar_t *facility_label(unsigned k) { return k == 3 ? L"진" : k == 4 ? L"요새" : k == 7 ? L"군악대" : L"시설"; }
static const wchar_t *stage_reason(unsigned r) {
    switch (r) {
    case 0: return L"성 앞 판단"; case 1: return L"기존 요새 사용"; case 2: return L"건물 상한"; case 3: return L"지을 칸 없음";
    case 4: return L"건설 명령 실패"; case 5: return L"건설 기한"; case 6: return L"칸 잃음"; case 7: return L"요새 잃음";
    case 8: return L"요새 버프 충분"; case 9: return L"대기 20일"; case 11: return L"내구 정지";
    default: return L"단계 판단";
    }
}
static const wchar_t *site_why(unsigned w) {
    switch (w) {
    case 0: return L"명령"; case 1: return L"자료 없음"; case 2: return L"돈 부족"; case 3: return L"합법 칸 없음";
    case 4: return L"자기 시설 간격·상한"; case 8: return L"이미 있음·합류";
    default: return L"거절";
    }
}
static constexpr unsigned kMaxMembers = 32;
struct Group { Obj troops = nullptr, rep = nullptr; unsigned gid = 0, city = 0, own = 0, hex = 48400, count = 0; Obj member[kMaxMembers] = {}; };

static unsigned city_owner(unsigned city) { COST_SCOPE("military_layer:city_owner");
    Obj goal = sortie_goal(city);
    Obj force = goal ? fn<Obj(__fastcall *)(Obj)>(GA(GA_22E3E0))(goal) : nullptr;
    return valid(force) ? (*reinterpret_cast<unsigned(__fastcall **)(Obj)>(pointer(force, 0) + 0x60))(force) : 0u;
}
// 2026-12-06 combat unification stage 5 (COMBAT_REDESIGN 10.9; proposal B 「군세마다 임무 하나」): the one mission a computer army has
// under the mod's command. Each mission keeps its own step code (siege: this layer; retake / detachment: retake_step; helm: helm_step;
// gate: intercept_step; wall companion: wall_siege_step), and the local360 order layer keeps one writer family per army and turn.
// This table is the single place that tells them apart (layer ownership 10.1 refuses a group with a member of another mission).
enum MissionKind : unsigned { kNoMission = 0, kSiegeMission = 1, kRetakeMission = 2, kHelmMission = 3, kGateMission = 4,
                              kDetachMission = 5, kWallMission = 6 };
static unsigned mission_of(Obj army) {
    const unsigned id = army_id(army);
    if (!id || id > 500 || !valid(army)) return kNoMission;
    const Progress &p = progress[id];
    const bool live = p.army == army && p.root == world() && p.commander == word(army, 0x12);
    if (live && p.regional_worker && p.detach_city) return kDetachMission;
    if (live && p.helm) return kHelmMission;
    if (live && p.intercept) return kGateMission;
    if (live && p.siege_unit) return kWallMission;
    if (live && p.regional_worker && p.retake) return kRetakeMission;
    return member(army) ? kSiegeMission : kNoMission;
}
// The facts of 10.1; the group's members and representative (22FC40, the army 61F10 measures) on success. why (layer_unowned):
// 1 transport member, 2 not a computer army / not mod-controlled, 3 a retake / intercept / wall companion member, 4 path_wall member,
// 5 no member on the map, 6 target not hostile, 7 tribe target, 8 no target hex. 10.9 stage 4: a member inside a castle (+0x140) and
// members past the 32nd are left out of the command instead of leaving the whole group to the original tree.
static bool owned(Obj troops, Group &g, unsigned *why = nullptr) { COST_SCOPE("military_layer:owned");
    if (!enabled || !mod_features.military_layer || !valid(troops) || !attack_mode(word(troops, 0x14))) return false;
    const unsigned city = word(troops, 0x16);
    if (!base_roster::base(city)) return false;
    g = Group{};
    g.troops = troops; g.city = city;
    auto refuse = [&](unsigned w) { if (why) *why = w; return false; };
    for (unsigned i = 1; i <= 500; ++i) {
        Obj a = table(0x7E838, i, 500);
        if (!valid(a) || !belongs_to_troops(a, troops)) continue;
        if (!g.gid) g.gid = word(a, 0x58);   // known to the caller even when the group is not owned (layer_day)
        if (a[0x140] || g.count == kMaxMembers) continue;   // 10.9: not commanded, the group stays the layer's
        if (a[0x10] == 2) return refuse(1);
        if (!computer_side_army(a) || !sortie_controlled(a)) return refuse(2);
        const Progress &p = progress[i];
        if (mission_of(a) > kSiegeMission || (p.army == a && p.root == world() && p.commander == word(a, 0x12) && p.regional_worker))
            return refuse(3);   // 10.9 stage 5: a member on another mission (retake, detachment, helm, gate, wall companion)
        if (path_wall_locked(a, 0) || path_wall_done(a, 0)) return refuse(4);
        g.member[g.count++] = a;
    }
    if (!g.count || !g.gid || g.gid > 500) return refuse(5);
    g.own = army_force(g.member[0]);
    if (!sortie_hostile(g.member[0], city)) return refuse(6);
    if (tribe_force_id(city_owner(city)) && !compat_ijok::open(g.own, city_owner(city))) return refuse(7);   // open: sam14 이민족 모드 runs
    Obj goal = sortie_goal(city);
    g.hex = goal ? fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F190))(goal) : 48400u;
    if (g.hex >= 48400) return refuse(8);
    Obj rep = fn<Obj(__fastcall *)(Obj)>(GA(GA_22FC40))(troops);
    g.rep = valid(rep) && belongs_to_troops(rep, troops) ? rep : g.member[0];
    return true;
}
static bool busy(Obj a) { COST_SCOPE("military_layer:busy");
    const unsigned act = a[0x37];
    if (act == 6 || act == 7 || act == 8 || act == 9 || act == 11 || act == 12) return true;
    if ((dword(a, 0x1F0) & 8) || campaign_castle_locked(a) || route_hook::holds_wall(a)) return true;
    const unsigned id = army_id(a);
    const Progress &p = progress[id];
    return id && p.army == a && p.root == world() &&
           (p.forced_return || p.returning || p.combat_target || p.combat_city || p.home_defense_city);
}
// The mod's move writer (campaign_route_order / campaign_safe_route shape); the 73E60 order 2ECEA0(1) + 2ECF00(9, hex).
static bool move_to(Obj a, unsigned hex) { COST_SCOPE("military_layer:move_to");
    if (hex >= 48400 || (a[0x37] == 1 && a[0x38] == 9 && word(a, 0x3A) == hex)) return false;
    if (!order_layer::allow(a, order_layer::kLayer, 28)) return false;   // local360 order layer
    fn<void(__fastcall *)(Obj)>(GA(GA_A3370))(a);
    fn<void(__fastcall *)(Obj, int)>(GA(GA_2ECEA0))(a, 1);
    fn<void(__fastcall *)(Obj, int, int)>(GA(GA_2ECF00))(a, 9, static_cast<int>(hex));
    {COST_EXTRA("mod_repath:military_layer"); fn<void(__fastcall *)(Obj)>(GA(GA_26E260))(a);}
    return true;
}
// 738A0's wait in place: 2ECEA0(13) + 2ECF00(9, own hex) (not the targetless 13/255/0 that recover_idle re-purposes).
static bool hold(Obj a) { COST_SCOPE("military_layer:hold");
    const unsigned here = word(a, 0x2A);
    if (here >= 48400 || (a[0x37] == 13 && a[0x38] == 9 && word(a, 0x3A) == here)) return false;
    if (!order_layer::allow(a, order_layer::kLayer, 29)) return false;   // local360 order layer
    fn<void(__fastcall *)(Obj, int)>(GA(GA_2ECEA0))(a, 13);
    fn<void(__fastcall *)(Obj, int, int)>(GA(GA_2ECF00))(a, 9, static_cast<int>(here));
    return true;
}
// 61F10's city attack: a city 2ECEA0(4) + 2ECF00(5, city) (offensive_order), a gate 2ECEA0(5) + 2ECF00(6, gate - 51).
static bool assault(Obj a, unsigned city) { COST_SCOPE("military_layer:assault");
    const bool gate = base_roster::gate(city);
    const unsigned act = gate ? 5u : 4u, kind = gate ? 6u : 5u, target = gate ? city - 51 : city;
    if (a[0x37] == act && a[0x38] == kind && word(a, 0x3A) == target) return false;
    if (path_wall_locked(a, 0) || path_wall_done(a, 0)) return false;
    if (!order_layer::allow(a, order_layer::kLayer, 30)) return false;   // local360 order layer
    if (gate) {
        fn<void(__fastcall *)(Obj)>(GA(GA_A3370))(a);
        fn<void(__fastcall *)(Obj, int)>(GA(GA_2ECEA0))(a, 5);
        fn<void(__fastcall *)(Obj, int, int)>(GA(GA_2ECF00))(a, 6, static_cast<int>(target));
    } else offensive_order(a, city, true);
    {COST_EXTRA("mod_repath:military_layer"); fn<void(__fastcall *)(Obj)>(GA(GA_26E260))(a);}
    return true;
}
static void blocker(const Group &g, Obj a) {   // 61F10's 27D490(group, army): an enemy facility on the way becomes the target
    const unsigned kind = word(g.troops, 0x14);
    if (kind == 8 || kind == 9 || kind == 10 || kind == 22) fn<void(__fastcall *)(Obj, Obj)>(GA(GA_27D490))(g.troops, a);
}
static bool hostile_owner(unsigned own, unsigned owner) {
    return owner && owner != own && owner < 52 && fn<int(__fastcall *)(unsigned, unsigned)>(GA(GA_2CC630))(own, owner) != 0;
}
// 61F10's front insert: the representative's region, when hostile and not listed, goes first (entries move back, 10 slots).
static void front_insert(const Group &g) { COST_SCOPE("military_layer:front_insert");
    const unsigned here = word(g.rep, 0x2A);
    const unsigned area = here < 48400 ? campaign_area_id(here) : 0u;
    Obj region = area ? table(0x6CAF0, area, 500) : nullptr;
    if (!valid(region)) return;
    const unsigned centre = word(region, 0x3A);
    Obj tile = centre < 48400 ? table(0xE270, centre, 48399) : nullptr;
    if (!valid(tile) || !hostile_owner(g.own, tile[0x14])) return;
    unsigned short *list = reinterpret_cast<unsigned short *>(g.troops + 0x18);
    for (unsigned i = 0; i < 10; ++i) if (list[i] == centre) return;
    for (unsigned i = 9; i > 0; --i) list[i] = list[i - 1];
    list[0] = static_cast<unsigned short>(centre);
}
// First work-list entry (0 / 48400+ empty) whose centre is not ours, outside the target's region and not a port / castle region.
static unsigned relay_region(const Group &g) { COST_SCOPE("military_layer:relay_region");
    const unsigned short *list = reinterpret_cast<const unsigned short *>(g.troops + 0x18);
    const unsigned target_area = campaign_area_id(g.hex);
    for (unsigned i = 0; i < 10; ++i) {
        const unsigned h = list[i];
        if (!h || h >= 48400) continue;
        const unsigned area = campaign_area_id(h);
        if (!area || area == target_area || campaign_transit_region(area)) continue;
        Obj tile = table(0xE270, h, 48399);
        if (valid(tile) && tile[0x14] != g.own) return h;
    }
    return 48400;
}
// local367 near base (military_layer_policy::near_base): a region base right in front of the representative before the route list's
// region: not ours and not allied (unowned counts), not the target's region, not a port / castle region, nearest first; the
// representative must reach it within the 순 (71270, as detect), at most kNearTries checks a turn.
static unsigned near_relay(const Group &g) { COST_SCOPE("military_layer:near_relay");
    const unsigned here = word(g.rep, 0x2A);
    if (here >= 48400) return 48400;
    const unsigned target_area = campaign_area_id(g.hex);
    const int to_target = distance(here, g.hex);
    std::vector<std::pair<int, unsigned>> bases;
    for (unsigned id = 1; id <= 500; ++id) {
        Obj r = table(0x6CAF0, id, 500);
        if (!valid(r) || id == target_area) continue;
        const unsigned base = word(r, 0x3A);
        if (base >= 48400 || base == here) continue;
        const int d = distance(here, base);
        if (!near_base(d, distance(base, g.hex), to_target) || campaign_transit_region(id)) continue;
        Obj t = table(0xE270, base, 48399);
        const unsigned owner = valid(t) ? t[0x14] : g.own;
        if (owner == g.own || (owner && !hostile_owner(g.own, owner))) continue;
        bases.push_back({d, base});
    }
    std::sort(bases.begin(), bases.end());
    unsigned tries = 0;
    for (const auto &b : bases) {
        if (++tries > kNearTries) break;
        Obj tile = table(0xE270, b.second, 48399);
        const float sun = valid(tile) ? fn<float(__fastcall *)(Obj, Obj, Obj)>(GA(GA_71270))(nullptr, g.rep, tile) : 1.0e9f;
        if (reachable(sun)) return b.second;
    }
    return 48400;
}
static Obj own_building(unsigned own, unsigned hex) {
    Obj tile = hex < 48400 ? table(0xE270, hex, 48399) : nullptr;
    if (!valid(tile) || !word(tile, 0x1A)) return nullptr;
    Obj b = fn<Obj(__fastcall *)(Obj)>(GA(GA_2315A0))(tile);
    return valid(b) && b[0x13] == own ? b : nullptr;
}
static bool finished(Obj b) {
    const int maximum = valid(b) ? fn<int(__fastcall *)(Obj)>(GA(GA_2AE450))(b) : 0;
    return maximum > 0 && word(b, 0x14) >= maximum;
}
static bool fort_kind(unsigned kind) { return kind == 3 || kind == 4; }
// The kinds the build cap counts: 진 3, 요새 4, 망루 5, 투석대 6 (군악대 7 stays free, user 2026-11-30 「군악대는 괜찮아」; traps are banned).
static bool capped_kind(unsigned kind) { return kind >= 3 && kind <= 6; }
// The building force's own capped facilities within kFortMax of the target (other forces' buildings never count): standing, or
// ordered (action 8/9) on a site without a building yet, one per site however many armies build it.
static unsigned count_built(unsigned own, unsigned centre) { COST_SCOPE("military_layer:count_built");
    unsigned n = 0;
    for (unsigned i = 1; i <= 3000; ++i) {
        Obj b = table(0x6DA98, i, 3000);
        if (!valid(b) || b[0x13] != own || word(b, 0x10) >= 48400) continue;
        if (capped_kind(b[0x12]) && distance(word(b, 0x10), centre) <= kFortMax) ++n;
    }
    unsigned short sites[64]; unsigned site_n = 0;
    for (unsigned i = 1; i <= 500; ++i) {
        Obj a = table(0x7E838, i, 500);
        if (!valid(a) || army_force(a) != own || (a[0x37] != 8 && a[0x37] != 9) || word(a, 0x42) >= 48400) continue;
        const unsigned h = word(a, 0x42);
        if (!capped_kind(a[0x46]) || distance(h, centre) > kFortMax || own_building(own, h)) continue;
        bool seen = false;
        for (unsigned k = 0; k < site_n && !seen; ++k) seen = sites[k] == h;
        if (seen) continue;
        if (site_n < 64) sites[site_n++] = static_cast<unsigned short>(h);
        ++n;
    }
    return n;
}
static unsigned nearest_fort(unsigned own, unsigned centre) { COST_SCOPE("military_layer:nearest_fort");
    unsigned best = 48400; int best_d = kFortMax + 1;
    for (unsigned i = 1; i <= 3000; ++i) {
        Obj b = table(0x6DA98, i, 3000);
        if (!valid(b) || b[0x13] != own || !fort_kind(b[0x12]) || word(b, 0x10) >= 48400 || !finished(b)) continue;
        const int d = distance(word(b, 0x10), centre);
        if (d < best_d) { best_d = d; best = word(b, 0x10); }
    }
    return best;
}
// local367: the building force's own 진·요새 under way within kFortMax of the target: a standing unfinished one, or a site an own army is
// ordered to build (action 8/9, kind +0x46, site +0x42) with nothing standing yet; nearest the target first. kind = its facility.
static unsigned building_fort(unsigned own, unsigned centre, unsigned &kind) { COST_SCOPE("military_layer:building_fort");
    unsigned best = 48400; int best_d = kFortMax + 1; kind = 0;
    for (unsigned i = 1; i <= 3000; ++i) {
        Obj b = table(0x6DA98, i, 3000);
        if (!valid(b) || b[0x13] != own || !fort_kind(b[0x12]) || word(b, 0x10) >= 48400 || finished(b)) continue;
        const int d = distance(word(b, 0x10), centre);
        if (d < best_d) { best_d = d; best = word(b, 0x10); kind = b[0x12]; }
    }
    for (unsigned i = 1; i <= 500; ++i) {
        Obj a = table(0x7E838, i, 500);
        if (!valid(a) || army_force(a) != own || (a[0x37] != 8 && a[0x37] != 9) || !fort_kind(a[0x46])) continue;
        const unsigned h = word(a, 0x42);
        if (h >= 48400 || own_building(own, h)) continue;
        const int d = distance(h, centre);
        if (d < best_d) { best_d = d; best = h; kind = a[0x46]; }
    }
    return best;
}
static bool fort_unlocked(Obj army) {   // native_ai_build: the force 27A8D0 hands to 2C6D40, fort threshold 13/7
    Obj person = table(0x158, word(army, 0x12), 6000);
    Obj force_obj = valid(person) ? fn<Obj(__fastcall *)(Obj)>(GA(GA_22E450))(person) : nullptr;
    Obj d = table(0x73958, 4, 30);
    return valid(force_obj) && valid(d) && fn<int(__fastcall *)(Obj, Obj)>(GA(GA_2C6D40))(force_obj, d) != 0;
}
// The nearest legal own tile min_d..max_d from centre (area_only: inside that region): empty, not reserved, the military spacing and
// pending-order rules, money (2AD6C0), then the original permission 27A8D0 with the unlock check (build_possible), at most 24 tries.
// local355: then the force's own spacing (5 hexes) and the site-centred cap (own_site_refused, native_ai_core.inl).
// why: 0 found, 1 no definition / builder data, 2 money, 3 no legal tile, 4 every tile refused by the own spacing / site cap.
static unsigned pick_site(Obj builder, unsigned kind, unsigned centre, int min_d, int max_d, unsigned area_only, unsigned skip, unsigned &why) {
    COST_SCOPE("military_layer:pick_site");
    why = 1;
    Obj def = table(0x73958, kind, 30);
    Obj person = table(0x158, word(builder, 0x12), 6000);
    Obj origin = fn<Obj(__fastcall *)(Obj)>(GA(GA_22BFE0))(builder);
    Obj force = table(0xDF30, army_force(builder), 51);
    Obj centre_tile = centre < 48400 ? table(0xE270, centre, 48399) : nullptr;
    if (!valid(def) || !valid(person) || !valid(origin) || !valid(force) || !valid(centre_tile)) return 48400;
    auto resource = *reinterpret_cast<int(__fastcall **)(Obj)>(pointer(origin, 0) + 0x90);
    const int cost = fn<int(__fastcall *)(Obj, Obj)>(GA(GA_2AD6C0))(force, def);
    if (cost < 0 || resource(origin) < cost) { why = 2; return 48400; }
    const unsigned own = army_force(builder);
    std::vector<std::pair<int, unsigned>> sites;
    GameList ring; list_init(ring);
    fn<void(__fastcall *)(Obj, int, GameList *)>(GA(GA_2A9C90))(centre_tile, max_d, &ring);
    for (Link *l = list_first(ring); l; l = l->next) {
        if (!valid(l->value)) continue;
        const unsigned h = fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F830))(l->value);
        if (h >= 48400 || h == skip) continue;
        const int d = distance(centre, h);
        Obj t = table(0xE270, h, 48399);
        if (d < min_d || d > max_d || !valid(t) || t[0x14] != own || word(t, 0x1A)) continue;
        if (area_only && campaign_area_id(h) != area_only) continue;
        sites.push_back({d, h});
    }
    list_free(ring);
    std::sort(sites.begin(), sites.end());
    GameList people; list_init(people, GA(GA_13466B0)); list_add(people, person);
    OwnSites own_sites; const bool own_rules = own_rules_on(builder);
    if (own_rules) own_military_sites(own, builder, own_sites);
    unsigned chosen = 48400, tries = 0, spaced = 0, capped = 0;
    for (const auto &s : sites) {
        if (reserved_hex(s.second, builder) || military_spacing_blocked(builder, kind, s.second) || military_order_near(builder, kind, s.second)) continue;
        if (own_rules) {
            const unsigned refused = own_site_refused(own_sites, kind, s.second);
            if (refused) { if (refused == 1) ++spaced; else ++capped; continue; }
        }
        if (++tries > 24) break;
        if (build_possible(&people, table(0xE270, s.second, 48399), def)) { chosen = s.second; break; }
    }
    list_free(people);
    why = chosen < 48400 ? 0u : (spaced || capped) && !tries ? 4u : 3u;
#ifndef NO_RUNTIME_LOG
    // local355 diagnostic: army | kind << 16, own spacing refusals | site cap refusals << 16, centre
    if (chosen >= 48400 && (spaced || capped)) log_event("layer_site_refused", army_id(builder) | (kind << 16), spaced | (capped << 16), centre);
#endif
    return chosen;
}
// The members' daily structure damage on the target (2AC5A0 -> breach, as the damage preview; one attack a day each).
static int daily_breach(const Group &g, Obj building) { COST_SCOPE("military_layer:daily_breach");
    Obj def = valid(building) ? table(0x73958, building[0x12], 30) : nullptr;
    if (!valid(def)) return 0;
    const int category = def[0x2C], durability = word(building, 0x14);
    int total = 0;
    for (unsigned i = 0; i < g.count; ++i) {
        Obj a = g.member[i];
        Obj shape = fn<Obj(__fastcall *)(Obj)>(GA(GA_22CAD0))(a);
        const float w = fn<float(__fastcall *)(Obj, Obj, int, int)>(GA(GA_2AC5A0))(a, shape, 1, 0);
        int wall = 0;
        if (category == 3) {
            int slots[127] = {};
            fn<void(__fastcall *)(Obj, int, int *, int, int)>(GA(GA_26BBE0))(a, 103, slots, 0, 0);
            wall = slots[103];
        }
        Obj force = fn<Obj(__fastcall *)(Obj)>(GA(GA_22E2A0))(a);
        const int bonus = valid(force) ? fn<int(__fastcall *)(Obj, unsigned)>(GA(GA_22DB30))(force, 0x45) : 0;
        const int base = !(w > 0.0f) || w > 3.0e38f ? 0 : w > 9999.0f ? 9999 : static_cast<int>(w);
        total += breach(base, durability, category, bonus, wall);
    }
    return total;
}
// local359 enemy response (military_layer_policy::sight_radius, docs/COMBAT_REDESIGN.md 10.3a).
static Obj person_army(unsigned person) {   // 738A0 reads its opponent as the commander's army, 22BAB0(person, 1)
    Obj p = person ? table(0x158, person, 6000) : nullptr;
    if (!valid(p) || word(p, 0x10) != person) return nullptr;
    Obj a = fn<Obj(__fastcall *)(Obj, int)>(GA(GA_22BAB0))(p, 1);
    return valid(a) && army_id(a) && word(a, 0x12) == person ? a : nullptr;
}
static int sight(Obj a) {   // the member's commander's 지력 (231770(person, 2), as siege_guard and D1760 read it) -> radius
    const unsigned commander = word(a, 0x12);
    Obj c = commander ? table(0x158, commander, 6000) : nullptr;
    const int intelligence = valid(c) && word(c, 0x10) == commander ? fn<int(__fastcall *)(Obj, unsigned, unsigned)>(GA(GA_231770))(c, 2, 0xFFF) : 0;
    return sight_radius(intelligence);
}
// Hostile (2CC630), not retreating (action 0xB / 0xC, as 61F10 and 738A0 pass them), not on its own base (2CB6C0, as the supply-cut
// node passes them: an army in its castle is the castle's).
static bool foe_ok(unsigned own, Obj e) {
    if (!valid(e) || !army_id(e) || word(e, 0x2A) >= 48400 || e[0x37] == 11 || e[0x37] == 12) return false;
    const unsigned force = army_force(e);
    if (!force || force == own || !fn<int(__fastcall *)(unsigned, unsigned)>(GA(GA_2CC630))(own, force)) return false;
    return !fn<int(__fastcall *)(Obj)>(GA(GA_2CB6C0))(e);
}
static bool seen(const Group &g, Obj e) {   // within some member's sight
    const unsigned at = word(e, 0x2A);
    for (unsigned i = 0; i < g.count; ++i) {
        const unsigned h = word(g.member[i], 0x2A);
        if (h < 48400 && distance(h, at) <= sight(g.member[i])) return true;
    }
    return false;
}
static float strength(Obj a) { return fn<float(__fastcall *)(Obj)>(GA(GA_B6F50))(a); }
static Obj attacked(Obj a) {   // the army a member's army-attack order names
    if (a[0x37] != 7 || a[0x38] != 0x1B) return nullptr;
    const unsigned id = word(a, 0x3A);
    Obj e = id && id <= 500 ? table(0x7E838, id, 500) : nullptr;
    return valid(e) && army_id(e) == id ? e : nullptr;
}
// 738A0's army attack: 2ECEA0(7) + 2ECF00(0x1B, 22F4A0(foe)), no relay reset and no repath (738A0 writes nothing else).
static bool attack(Obj a, Obj e) {
    const unsigned id = army_id(e);
    if (!id || attacked(a) == e) return false;
    if (!order_layer::allow(a, order_layer::kLayer, 31)) return false;   // local360 order layer
    fn<void(__fastcall *)(Obj, int)>(GA(GA_2ECEA0))(a, 7);
    fn<void(__fastcall *)(Obj, int, int)>(GA(GA_2ECF00))(a, 0x1B, static_cast<int>(fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F4A0))(e)));
    return true;
}
static void note_fighter(Mission &m, Obj a) {
    const unsigned id = army_id(a);
    for (unsigned k = 0; k < m.fighter_n; ++k) if (m.fighters[k] == id) return;
    if (id && m.fighter_n < 32) m.fighters[m.fighter_n++] = static_cast<unsigned short>(id);
}
// The response ends: the members it sent off the chase (738A0's wait in place); the stage duty writes their order this turn.
// reason 1 foe gone, 2 not hostile / retreating / on its base, 3 out of every member's sight, 4 stage without a response (build, assault at the target)
static void release(const Group &g, Mission &m, unsigned reason) {
    unsigned freed = 0;
    for (unsigned k = 0; k < m.fighter_n; ++k) {
        Obj a = table(0x7E838, m.fighters[k], 500);
        if (!valid(a) || army_id(a) != m.fighters[k] || !belongs_to_troops(a, g.troops) || !attacked(a)) continue;
        if (hold(a)) ++freed;
    }
    log_event("layer_respond_end", g.gid | (reason << 16), m.foe_person, freed);
    m.foe_person = 0; m.fighter_n = 0;
}
// A new foe: an army a member already attacks (61F10's first rule), else the first hostile army a member's commander sees (2A9680 over
// the 지력 radius, members in order: 61F10's second rule) that the member reaches within the 순 (71270; its node argument is unused,
// 71270 overwrites rcx before reading it).
static Obj detect(const Group &g, unsigned &radius, unsigned &tries) { COST_SCOPE("military_layer:detect");
    tries = 0;
    for (unsigned i = 0; i < g.count; ++i) {
        Obj e = attacked(g.member[i]);
        if (e && foe_ok(g.own, e)) { radius = 0; return e; }
    }
    for (unsigned i = 0; i < g.count && tries < kReachTries; ++i) {
        Obj a = g.member[i];
        if (word(a, 0x2A) >= 48400 || a[0x37] == 11 || a[0x37] == 12) continue;
        const int r = sight(a);
        GameList ring; list_init(ring, GA(GA_13453D0));
        fn<unsigned(__fastcall *)(Obj, int, GameList *)>(GA(GA_2A9680))(a, r, &ring);
        Obj found = nullptr;
        for (Link *l = list_first(ring); l && !found && tries < kReachTries; l = l->next) {
            Obj e = l->value;
            if (e == a || !foe_ok(g.own, e)) continue;
            ++tries;
            Obj tile = table(0xE270, word(e, 0x2A), 48399);
            const float sun = valid(tile) ? fn<float(__fastcall *)(Obj, Obj, Obj)>(GA(GA_71270))(nullptr, a, tile) : 1.0e9f;
            if (reachable(sun)) { found = e; radius = static_cast<unsigned>(r); }
#ifndef NO_RUNTIME_LOG
            // value = the army | reach in tenths of a 순 << 16 (999 = no way), hex = its hex
            else log_event("layer_respond_far", g.gid, army_id(e) | (static_cast<unsigned>(sun >= 0.0f && sun < 99.0f ? sun * 10.0f : 999.0f) << 16),
                           word(e, 0x2A));
#endif
        }
        list_free(ring);
        if (found) return found;
    }
    return nullptr;
}
// One turn of the response. true = the group fights a foe this turn.
static bool respond(const Group &g, Mission &m) { COST_SCOPE("military_layer:respond");
    const unsigned rep_hex = word(g.rep, 0x2A);
    const bool in_target = rep_hex < 48400 && campaign_area_id(rep_hex) == campaign_area_id(g.hex);
    const bool allowed = response_allowed(m.stage, in_target);
    Obj foe = nullptr;
    if (m.foe_person) {
        foe = person_army(m.foe_person);
        const unsigned reason = !foe ? 1u : !foe_ok(g.own, foe) ? 2u : !allowed ? 4u : !seen(g, foe) ? 3u : 0u;
        if (reason) { release(g, m, reason); foe = nullptr; }
    }
    if (!allowed) {
#ifndef NO_RUNTIME_LOG
        log_event("layer_respond_none", g.gid | (1u << 16), m.stage, rep_hex);   // reason 1 = a stage without a response
#endif
        return false;
    }
    const bool fresh = !foe;
    unsigned radius = 0, tries = 0;
    if (!foe) foe = detect(g, radius, tries);
    if (!foe) {
#ifndef NO_RUNTIME_LOG
        // reason 0 = no foe: value = stage | foes in sight checked for reach (0 = none in any member's sight) << 8, hex = representative
        log_event("layer_respond_none", g.gid, m.stage | (tries << 8), rep_hex);
#endif
        return false;
    }
    // 738A0: the foe, then the hostile armies within 8 hexes of it. Free members in order join the current foe until their strength
    // passes its own, then the next; siege weapons (formations 8-10) join only a foe on water (234560); a busy member keeps its order
    // (one already attacking a listed foe counts for it). Free members not needed are left to the stage duty.
    constexpr unsigned kFoes = 16;
    Obj foes[kFoes]; unsigned nf = 0; foes[nf++] = foe;
    GameList ring; list_init(ring, GA(GA_13453D0));
    fn<unsigned(__fastcall *)(Obj, int, GameList *)>(GA(GA_2A9680))(foe, kAssignRange, &ring);
    for (Link *l = list_first(ring); l && nf < kFoes; l = l->next)
        if (l->value != foe && foe_ok(g.own, l->value)) foes[nf++] = l->value;
    list_free(ring);
    float have[kFoes] = {};
    for (unsigned i = 0; i < g.count; ++i) {
        Obj e = attacked(g.member[i]);
        for (unsigned k = 0; e && k < nf; ++k) if (foes[k] == e) have[k] += strength(g.member[i]);
    }
    unsigned cur = 0, joined = 0;
    while (cur < nf && have[cur] > strength(foes[cur])) ++cur;
    for (unsigned i = 0; i < g.count && cur < nf; ++i) {
        Obj a = g.member[i];
        if (busy(a)) continue;
        const unsigned formation = a[0x1B];
        if (formation >= 8 && formation <= 10 && !fn<int(__fastcall *)(Obj)>(GA(GA_234560))(foes[cur])) continue;
        attack(a, foes[cur]); note_fighter(m, a); ++joined;
        have[cur] += strength(a);
        while (cur < nf && have[cur] > strength(foes[cur])) ++cur;
    }
    m.foe_person = word(foe, 0x12);
    const unsigned foe_hex = word(foe, 0x2A);
    // army = group | members sent this turn << 16 | new foe << 24 (local367: bit 25, local359's guard, is gone), value = foe | listed
    // foes << 16, hex = foe hex | sight radius of the member that saw it << 16 (0 = a foe kept or one a member already attacked)
    {   // radius 0 = a foe the layer already answers (kept, or one a member attacks): no new sighting this turn
        wchar_t seen[40];
        if (radius) swprintf_s(seen, L"감지 반경 %u칸", radius); else wcscpy_s(seen, L"이어 대응(새 감지 아님)");
        note_gid(g.gid, L"적 대응: 적 부대 %u(%u,%u)에 %u부대 배정 · %s · 목록 %u", army_id(foe), foe_hex % 220, foe_hex / 220, joined, seen, nf);
    }
    log_event("layer_respond", g.gid | ((std::min)(joined, 255u) << 16) | (fresh ? 1u << 24 : 0u),
              army_id(foe) | (nf << 16), foe_hex | (radius << 16));
    return true;
}
static void stage_to(Mission &m, unsigned gid, Stage next, unsigned reason, unsigned value) {
    note_gid(gid, L"레이어 %s→%s (%s, 값 %u)", stage_label(m.stage), stage_label(next), stage_reason(reason), value);
    log_event("layer_stage", gid | (static_cast<unsigned>(m.stage) << 16) | (static_cast<unsigned>(next) << 20) | (reason << 24), value, m.city);
    m.stage = next; m.stage_day = game_day();
    // local367 (local363 log, 강하: the fort finished on the day the safety valve counted the whole build as standing still): the
    // 20-day still count starts again with each stage.
    m.still_day = game_day();
}
struct DetachSpent { Obj root = nullptr, group = nullptr; unsigned short leader = 0, city = 0; };   // local367
static void keep_still(Obj a) {   // build / spring: standing is intended, the 40-day stationary retreat does not count it
    if (Progress *p = observe_capture(a)) p->motion_day = game_day();
}
// local357: local355's per-target order memory (three build orders per force and target in 90 days, reason 10) is removed.
// local367 band (military_layer_policy kBand*), 2026-12-09: one 군악대 on the legal tile nearest the fort (pick_site sorts by distance,
// kBandMin..kBandMax) by `member`, unless the force already has one within kBandMax of the fort, standing or ordered; the build cap
// does not count it (capped_kind). layer_build kind 7 (why 8 = one is there).
static void order_band(const Group &g, Mission &m, Obj member, unsigned fort) { COST_SCOPE("military_layer:order_band");
    if (m.band_done || !valid(member) || fort >= 48400 || build_kind_banned(7)) return;
    m.band_done = true;
    bool there = false;
    for (unsigned i = 1; i <= 3000 && !there; ++i) {
        Obj b = table(0x6DA98, i, 3000);
        there = valid(b) && b[0x13] == g.own && b[0x12] == 7 && word(b, 0x10) < 48400 && distance(word(b, 0x10), fort) <= kBandMax;
    }
    for (unsigned i = 1; i <= 500 && !there; ++i) {
        Obj a = table(0x7E838, i, 500);
        there = valid(a) && army_force(a) == g.own && (a[0x37] == 8 || a[0x37] == 9) && a[0x46] == 7 && word(a, 0x42) < 48400 &&
                distance(word(a, 0x42), fort) <= kBandMax;
    }
    unsigned why = 8, site = 48400;
    if (!there) site = pick_site(member, 7, fort, kBandMin, kBandMax, 0, 48400, why);
    const bool ordered = site < 48400 && set_build(member, 7, site);
    log_event("layer_build", g.gid | (7u << 16) | ((ordered ? 0u : why ? why : 4u) << 24), site, g.city);
    note_gid(g.gid, L"군악대 %s (%u,%u)", site_why(ordered ? 0u : why ? why : 4u), site % 220, site / 220);
}
// Build stage entry: an existing fort (spring), an own fort under way (local367: every free member helps it), or a new one (every free
// member). 2026-12-09: with a fort order (new or joined) and kBandMembers or more free, one of them builds a band on the legal tile
// nearest the fort the same turn; an existing finished fort gets no band order. false = no fort, go assault.
static bool start_build(const Group &g, Mission &m) { COST_SCOPE("military_layer:start_build");
    Obj free_list[kMaxMembers]; unsigned free_n = 0;
    for (unsigned i = 0; i < g.count; ++i) if (!busy(g.member[i])) free_list[free_n++] = g.member[i];
    const unsigned existing = nearest_fort(g.own, g.hex);
    if (existing < 48400) {
        m.fort_hex = static_cast<unsigned short>(existing); stage_to(m, g.gid, kSpring, 1, existing);
        return true;
    }
    unsigned under_kind = 0;
    const unsigned under = building_fort(g.own, g.hex, under_kind);
    if (under < 48400) {   // local367 (user 「장합이 이미 지어진 가까운 요새버프 받을 수 있었는데 새 요새를 짓는건 뭐였지」): help it
        if (!free_n) return true;
        const unsigned band_member = free_n >= kBandMembers ? free_n - 1 : kMaxMembers;
        unsigned builders = 0;
        for (unsigned i = 0; i < free_n; ++i) if (i != band_member && set_build(free_list[i], under_kind, under)) ++builders;
        log_event("layer_build", g.gid | (under_kind << 16) | (8u << 24), under, g.city);   // why 8 = joined an own fort under way
        note_gid(g.gid, L"짓는 중인 %s에 합류 (%u,%u)", facility_label(under_kind), under % 220, under / 220);
        if (!builders) { stage_to(m, g.gid, kAssault, 4, under); return false; }
        m.fort_hex = static_cast<unsigned short>(under); m.fort_kind = static_cast<unsigned char>(under_kind); m.build_hp = 0;
        if (band_member < kMaxMembers) order_band(g, m, free_list[band_member], under);
        return true;
    }
    const unsigned built = count_built(g.own, g.hex);
    if (!build_room(built, 1)) { stage_to(m, g.gid, kAssault, 2, built); return false; }
    if (!free_n) return true;   // everybody fights: decide again tomorrow (the stage stays build without a site)
    Obj builder = free_list[0];
    unsigned kind = fort_unlocked(builder) ? 4u : 3u, why = 0;
    unsigned site = pick_site(builder, kind, g.hex, kFortMin, kFortMax, 0, 48400, why);
    if (site >= 48400 && kind == 4) { kind = 3; site = pick_site(builder, kind, g.hex, kFortMin, kFortMax, 0, 48400, why); }
    log_event("layer_build", g.gid | (kind << 16) | (why << 24), site, g.city);
    note_gid(g.gid, L"%s 자리 %s (%u,%u) · 목표 %u~%u칸", facility_label(kind), site < 48400 ? L"고름" : site_why(why), site % 220, site / 220,
             static_cast<unsigned>(kFortMin), static_cast<unsigned>(kFortMax));
    if (site >= 48400) { stage_to(m, g.gid, kAssault, 3, why); return false; }
    const unsigned band_member = free_n >= kBandMembers ? free_n - 1 : kMaxMembers;   // the last free member: the band (2026-12-09)
    unsigned builders = 0;
    for (unsigned i = 0; i < free_n; ++i) if (i != band_member && set_build(free_list[i], kind, site)) ++builders;
    if (!builders) { stage_to(m, g.gid, kAssault, 4, site); return false; }
    m.fort_hex = static_cast<unsigned short>(site); m.fort_kind = static_cast<unsigned char>(kind); m.build_hp = 0;
    if (band_member < kMaxMembers) order_band(g, m, free_list[band_member], site);
    return true;
}
// One day of one owned group. fallback = the safety valve fired: nothing was written, the original tree runs today.
static void step(const Group &g, Mission &m, bool &fallback) { COST_SCOPE("military_layer:step");
    const int day = game_day();
    const bool responding = respond(g, m);   // local359: before the stages, so the members it sends are busy for them
    bool any_busy = false;
    for (unsigned i = 0; i < g.count; ++i) {
        const unsigned at = word(g.member[i], 0x2A);   // local355: attacking the target next to it is busy too (engaged)
        any_busy |= busy(g.member[i]) || (at < 48400 && engaged(g.member[i][0x37], distance(at, g.hex)));
    }
    const unsigned rep_hex = word(g.rep, 0x2A);
    if (rep_hex != m.still_hex || responding) { m.still_hex = static_cast<unsigned short>(rep_hex); m.still_day = day; }   // a turn of fighting is no stall
    fallback = military_layer_policy::fallback(m.stage, any_busy, day - m.still_day);
    if (fallback) return;
    if (m.stage == kMarch) {
        if (mod_features.mission_v2) mission_route_waypoint(g.troops);   // city_node runs it before the original tree
        front_insert(g);
        const unsigned front_base = near_relay(g);   // local367: a base right in front before the route list (near/far are windef macros)
        if (front_base < 48400) note_gid(g.gid, L"코앞 거점 (%u,%u) 먼저 (대표 6칸 안 · 우회 3칸 이하 · 1순 안)", front_base % 220, front_base / 220);
        const unsigned relay = front_base < 48400 ? front_base : relay_region(g);
        // 2026-12-09 (user 「거점점령 후 짓는 요새 분기도 삭제해줘 성 가장 가까운 곳에 짓는 요새 하나로 충분해」): a relay region that
        // turned ours gets no capture build any more (local351/355/367 capture fort retired).
        if (!m.judged && distance(rep_hex, g.hex) <= kJudgeRange) {
            m.judged = true;
            Obj building = table(0x6DA98, g.city, 3000);
            Obj goal = sortie_goal(g.city);
            unsigned army = 0;
            for (unsigned i = 0; i < g.count; ++i) army += word(g.member[i], 0x16);
            const unsigned garrison = goal ? dword(goal, 0x3C) : 0u;
            const int daily = daily_breach(g, building);
            const int fall = fall_days(valid(building) ? word(building, 0x14) : 0, daily);
            const bool fort = fort_first(fall, garrison, army);
            // value = fall days << 16 | daily damage, hex = garrison % of our army << 1 | fort
            log_event("layer_siege_plan", g.gid | (g.city << 16), (static_cast<unsigned>(fall > 9999 ? 9999 : fall) << 16) | static_cast<unsigned>(daily > 65535 ? 65535 : daily),
                      ((army ? static_cast<unsigned>(static_cast<unsigned long long>(garrison) * 100 / army) : 0u) << 1) | (fort ? 1u : 0u));
            stage_to(m, g.gid, fort ? kBuild : kAssault, 0, static_cast<unsigned>(fall));
        }
        if (m.stage == kMarch) {
            for (unsigned i = 0; i < g.count; ++i) {
                Obj a = g.member[i];
                if (busy(a)) continue;
                if (relay < 48400) move_to(a, relay); else assault(a, g.city);   // local367: no guard stop
                blocker(g, a);
            }
            return;
        }
    }
    if (m.stage == kBuild && m.fort_hex >= 48400) {
        if (day - m.stage_day > kBuildWalkDays) stage_to(m, g.gid, kAssault, 5, 0);   // local367: no site chosen within 20 days
        else start_build(g, m);   // may go on to spring (an existing fort) or assault (no site) at once
        if (m.stage == kBuild && m.fort_hex >= 48400) return;   // every member fights: decide again tomorrow
    }
    if (m.stage == kBuild) {
        Obj b = own_building(g.own, m.fort_hex);
        Obj tile = table(0xE270, m.fort_hex, 48399);
        // local367: on while the fort grows (build_exit: 5 limit, 11 stalled since the last turn)
        const unsigned hp = b ? word(b, 0x14) : 0u;
        const unsigned limit = b && finished(b) ? 0u : build_exit(day - m.stage_day, b != nullptr, hp > m.build_hp);
        m.build_hp = hp;
        if (b && finished(b)) stage_to(m, g.gid, kSpring, 0, m.fort_hex);
        else if (limit) stage_to(m, g.gid, kAssault, limit, m.fort_hex);
        else if (!valid(tile) || (word(tile, 0x1A) && !b) || (b && b[0x12] != m.fort_kind)) stage_to(m, g.gid, kAssault, 6, m.fort_hex);
        else {
            for (unsigned i = 0; i < g.count; ++i) {
                Obj a = g.member[i];
                keep_still(a);
                if (busy(a)) continue;
                set_build(a, m.fort_kind, m.fort_hex);   // back from a fight: help again
            }
            return;
        }
    }
    if (m.stage == kSpring) {
        Obj b = own_building(g.own, m.fort_hex);
        if (!b || !fort_kind(b[0x12])) { stage_to(m, g.gid, kAssault, 7, m.fort_hex); }
        else {
            int buff = 1 << 30; unsigned gathered = 0;
            unsigned short taken[kMaxMembers]; unsigned taken_n = 0;
            for (unsigned i = 0; i < g.count; ++i) {
                Obj a = g.member[i];
                keep_still(a);
                if (busy(a)) continue;
                const unsigned here = word(a, 0x2A);
                if (here < 48400 && distance(here, m.fort_hex) <= 2) {
                    ++gathered; buff = (std::min)(buff, static_cast<int>(a[0x53]) / 4);
                    hold(a);
                    continue;
                }
                // the free own tile within 2 hexes of the fort nearest this member (one member per tile today)
                unsigned best = 48400; int best_d = 1 << 30;
                GameList ring; list_init(ring);
                Obj ft = table(0xE270, m.fort_hex, 48399);
                if (valid(ft)) fn<void(__fastcall *)(Obj, int, GameList *)>(GA(GA_2A9C90))(ft, 2, &ring);
                for (Link *l = list_first(ring); l; l = l->next) {
                    if (!valid(l->value)) continue;
                    const unsigned h = fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F830))(l->value);
                    Obj t = h < 48400 ? table(0xE270, h, 48399) : nullptr;
                    if (!valid(t) || t[0x14] != g.own || word(t, 0x1A) || reserved_hex(h, a)) continue;
                    bool used = false; for (unsigned k = 0; k < taken_n; ++k) used |= taken[k] == h;
                    const int d = here < 48400 ? distance(here, h) : 0;
                    if (!used && d < best_d) { best_d = d; best = h; }
                }
                list_free(ring);
                if (best < 48400) { taken[taken_n++] = static_cast<unsigned short>(best); move_to(a, best); }
                else hold(a);   // no free tile next to the fort: wait where it stands (the 20-day limit still ends the wait)
            }
            const unsigned exit = spring_exit(gathered ? buff : 0, walk_days(distance(m.fort_hex, g.hex)), day - m.stage_day);
            if (!exit) return;
            // reason 8 buff reached / 9 timeout, value = gathered << 16 | the shortest buff in days
            stage_to(m, g.gid, kAssault, exit == 1 ? 8u : 9u, (gathered << 16) | static_cast<unsigned>(gathered ? buff : 0));
        }
    }
    if (m.stage == kAssault) {
        for (unsigned i = 0; i < g.count; ++i) {
            Obj a = g.member[i];
            if (busy(a)) continue;
            assault(a, g.city);
            blocker(g, a);
        }
    }
}
#ifndef NO_RUNTIME_LOG
// mission_census (diagnostic build, once a day): computer armies by mission: siege | retake << 8 | helm << 16 | gate << 24,
// detachment | wall << 8 | none << 16 (none = on the map without a mod mission, the original commands them), day.
static void mission_census(int day) {
    unsigned n[7] = {};
    for (unsigned i = 1; i <= 500; ++i) {
        Obj a = table(0x7E838, i, 500);
        if (!valid(a) || a[0x140] || !computer_side_army(a)) continue;
        ++n[mission_of(a)];
    }
    auto c = [&](unsigned k) { return (std::min)(n[k], 255u); };
    log_event("mission_census", c(1) | (c(2) << 8) | (c(3) << 16) | (c(4) << 24), c(5) | (c(6) << 8) | (c(0) << 16), static_cast<unsigned>(day));
}
static int day_seen = -1000000; static unsigned day_layer, day_original, day_fallback;
static void count_day(unsigned what) {   // layer_day: groups the layer ran / attack groups left to the original / fallbacks, per day
    const int day = game_day();
    if (day != day_seen) {
        if (day_seen > -1000000) mission_census(day_seen);   // 10.9 stage 5
        if (day_seen > -1000000 && (day_layer || day_original || day_fallback)) log_event("layer_day", day_layer, day_original | (day_fallback << 16), static_cast<unsigned>(day_seen));
        day_seen = day; day_layer = day_original = day_fallback = 0;
    }
    if (what == 0) ++day_layer; else if (what == 1) ++day_original; else ++day_fallback;
}
#else
static void count_day(unsigned) {}
#endif
// retake_tree_hook::tree, under policy_lock: true = the layer handled the group (the original tree must not run).
static bool run(Obj troops) { COST_SCOPE("military_layer:run");
    if (!mod_features.military_layer || !valid(troops)) return false;
    const int day = game_day();
    Group g;
    unsigned why = 0;
    if (!owned(troops, g, &why)) {
        // layer_day: an attack group left to the original, counted once per group and day
        if (g.gid && g.gid <= 500 && attack_mode(word(troops, 0x14))) {
            static int counted[501];
            if (counted[g.gid] != day + 1) {
                counted[g.gid] = day + 1; count_day(1);
                // 10.9 stage 4: why the layer does not own it (group | mode << 16, reason, target)
                if (why) log_event("layer_unowned", g.gid | (static_cast<unsigned>(word(troops, 0x14)) << 16), why, word(troops, 0x16));
                static const wchar_t *const unowned[] = {L"?", L"수송대 구성원", L"컴퓨터 통제 밖 구성원", L"다른 임무 구성원", L"방벽 고정 구성원",
                                                         L"지도 위 구성원 없음", L"목표가 적이 아님", L"이민족 목표", L"목표 칸 없음"};
                if (why) note_gid(g.gid, L"레이어가 맡지 않음: %s → 원작 판단표", why < 9 ? unowned[why] : L"?");
            }
        }
        return false;
    }
    Mission &m = missions[g.gid];
    if (m.root != world() || m.group != troops || m.city != g.city || m.leader != word(troops, 0x2C)) {
        m = Mission{};
        m.root = world(); m.group = troops; m.city = static_cast<unsigned short>(g.city); m.leader = word(troops, 0x2C);
        m.stage_day = day; m.still_day = day; m.still_hex = static_cast<unsigned short>(word(g.rep, 0x2A));
        log_event("layer_owned", g.gid | (g.count << 16), word(troops, 0x14), g.city);   // value = the group's mode (troops +0x14)
#ifndef NO_RUNTIME_LOG
        // local367 (local363 log review: which group 사마의 led could not be told): army = group | army << 16, value = commander, hex = city
        for (unsigned i = 0; i < g.count; ++i) log_event("layer_member", g.gid | (army_id(g.member[i]) << 16), word(g.member[i], 0x12), g.city);
#endif
        // local367 [combat] siege_detachments: once per sortie (root, group, leader, target), from the representative's castle
        if (mod_features.siege_detachments) {
            static DetachSpent detach_used[501];
            DetachSpent &d = detach_used[g.gid];
            if (d.root != world() || d.group != troops || d.leader != m.leader || d.city != m.city) {
                d = {world(), troops, m.leader, m.city};
                Obj origin = fn<Obj(__fastcall *)(Obj)>(GA(GA_22BFE0))(g.rep);
                const unsigned source = valid(origin) ? word(origin, 0x4E) : 0u;
                if (base_roster::city(source) && base_roster::city(g.city)) siege_detach::request(g.own, source, g.city);
            }
        }
    }
    if (m.step_day == day) return m.fallback_day != day;
    m.step_day = day;
    // local360 order layer: the group's free members are the layer's for this turn (a busy one fights, builds or goes home under its
    // own family); a fallback hands them back to the original tree and the older writers.
    order_layer::Scope family_scope(order_layer::kLayer);
    for (unsigned i = 0; i < g.count; ++i) if (!busy(g.member[i])) order_layer::claim(g.member[i], order_layer::kLayer, 44);
    bool fallback = false;
    step(g, m, fallback);
    if (fallback) {
        for (unsigned i = 0; i < g.count; ++i) order_layer::release(g.member[i], order_layer::kLayer);
        m.fallback_day = day; m.stamp = -1000000;
        log_event("layer_fallback", g.gid | (static_cast<unsigned>(m.stage) << 16), static_cast<unsigned>(day - m.still_day), word(g.rep, 0x2A));
        note_gid(g.gid, L"밸브: %s 단계 %d일 정지 → 이번 순 원작 판단표", stage_label(m.stage), day - m.still_day);
        count_day(2);
        return false;
    }
    m.stamp = day;
    count_day(0);
#ifndef NO_RUNTIME_LOG
    {   // local355 diagnostic, once per group and turn: the force's own military sites around the target (standing + ordered)
        OwnSites s; own_military_sites(g.own, nullptr, s);
        unsigned capped = 0, close_pairs = 0; int gap = 99;
        for (unsigned k = 0; k < s.n; ++k) {
            const int d = distance(s.hex[k], g.hex);
            if (s.capped[k] && d <= kFortMax) ++capped;
            if (d > 12) continue;
            ++close_pairs;
            for (unsigned j = 0; j < k; ++j) if (distance(s.hex[j], g.hex) <= 12) gap = (std::min)(gap, distance(s.hex[j], s.hex[k]));
        }
        // gid | capped 진·요새·망루·투석대 within 10 << 16 | military sites within 12 << 24, smallest gap among those (99 = fewer than 2), city
        log_event("layer_census", g.gid | ((std::min)(capped, 255u) << 16) | ((std::min)(close_pairs, 255u) << 24), static_cast<unsigned>(gap), g.city);
    }
#endif
    return true;
}
// A member of a group the layer stepped today or yesterday (apply_priority / cut_node / retreat_node skip their march and build
// writers for it). Group tree and unit tree order within a day is not established, so yesterday counts too.
static bool member(Obj army) {
    if (!mod_features.military_layer || !valid(army)) return false;
    const unsigned gid = word(army, 0x58);
    if (!gid || gid > 500) return false;
    const Mission &m = missions[gid];
    const int day = game_day();
    return m.root == world() && m.group && m.group == table(0x7F8D8, gid, 500) && day >= m.stamp && day - m.stamp <= 1 &&
           word(m.group, 0x16) == m.city;
}
// local355 (local354 log: after a fallback the older try_build path built 57 bands, 10 watchtowers and 3 forts): a group the layer
// stepped or fell back on within the last turn (10 days); its members get no build from the older mod writers (try_build,
// prepare_local_build). The original tree still marches them after a fallback.
static bool recent(Obj army) {
    if (!mod_features.military_layer || !valid(army)) return false;
    const unsigned gid = word(army, 0x58);
    if (!gid || gid > 500) return false;
    const Mission &m = missions[gid];
    const int day = game_day(), last = (std::max)(m.stamp, m.fallback_day);
    return m.root == world() && m.group && m.group == table(0x7F8D8, gid, 500) && word(m.group, 0x16) == m.city &&
           day >= last && day - last <= 10;
}
}   // namespace military_layer
#else
namespace military_layer {
static bool run(Obj) { return false; }
static bool member(Obj) { return false; }
static bool recent(Obj) { return false; }
}
#endif

// [combat] retake_adjacent, the group side (local88, user 2026-11-12 "적접근시 [공격]이 켜져있는것처럼 빨려들어가네 ... 공성부대에서
// 켜지는 메뉴처럼", "계속 똑같이 북쪽에서 나오고 원하는대로 움직이지 않아"). A retake unit rides in a group of kind 10 whose goal is
// its own castle. The original runs that kind through the castle-siege nodes (69AB0 / 61F10, San14Sim/docs/orig/ai/
// roles.md 6-1): every turn they clear the member relay points (B6B00), rewrite the member orders, and because the goal
// castle is not hostile they turn the group to kind 7, which the next run re-purposes, e.g. to an interception of a
// nearby army (replay 18:00: group 10/35 -> 1/4 on day 6). That is what pulled the units into the player's armies and
// wiped the departure's way out of the castle. The two CALLs that run a group's tree (4403E0 at 44079D, 440B30 at
// 4414D0 -> D4E20) are wrapped: for a group whose members are all live retake units the original tree is not run, and
// the members take the retake step instead. Any other group runs the original unchanged. Switch off = CALLs restored.
namespace retake_tree_hook {
using Tree = void(__fastcall *)(Obj, Obj);
static CallLink calls[2];
static Obj relay;
static bool ready;
// local351: military_layer rides on the same two CALLs (a refused CALL = feature_off 93 also switches the layer off).
static bool wanted() { return mod_features.retake_adjacent || mod_features.gate_intercept || mod_features.helm_intercept || mod_features.path_wall_siege || mod_features.military_layer; }
static bool retake_group(Obj troops) { COST_SCOPE("retake_tree:retake_group");
    if (!valid(troops)) return false;
    bool any = false;
    for (unsigned i = 1; i <= 500; ++i) {
        Obj a = table(0x7E838, i, 500);
        if (!valid(a) || !belongs_to_troops(a, troops)) continue;
        const Progress &p = progress[i];
        if (p.army != a || p.root != world() || p.commander != word(a, 0x12) || !p.regional_worker || !computer_side_army(a)) return false;
        // gate_intercept: an intercept unit is the mod's until it is home (its return order is the mod's too).
        if (p.intercept) { if (!(p.helm ? mod_features.helm_intercept : mod_features.gate_intercept)) return false; any = true; continue; }
        // path_wall_siege (local316, docs/NEUTRAL_WALL_AGE.md 5절): a companion is the mod's until it is home too.
        if (p.siege_unit) { if (!mod_features.path_wall_siege) return false; any = true; continue; }
        // local367 siege_detachments: a detachment (retake-style worker) is the mod's while it captures, whatever retake_adjacent says.
        if (p.retake && p.detach_city) { if (!mod_features.siege_detachments || p.forced_return || p.returning) return false; any = true; continue; }
        if (!mod_features.retake_adjacent || !p.retake || p.forced_return || p.returning) return false;
        any = true;
    }
    return any;
}
static void __fastcall tree(Obj manager, Obj troops) { COST_SCOPE("retake_tree:tree");
    if (!enabled || !wanted() || in_policy || native_search_depth) {
        fn<Tree>(GA(GA_D4E20))(manager, troops);
        return;
    }
    if (!retake_group(troops)) {
        // local351 military_layer: an owned computer siege group takes the layer's day instead of the original tree.
        bool handled = false;
        if (mod_features.military_layer) {
            ++in_policy;
            AcquireSRWLockExclusive(&policy_lock);
            handled = military_layer::run(troops);
            ReleaseSRWLockExclusive(&policy_lock);
            --in_policy;
        }
        if (!handled) fn<Tree>(GA(GA_D4E20))(manager, troops);
        return;
    }
    ++in_policy;
    AcquireSRWLockExclusive(&policy_lock);
    for (unsigned i = 1; i <= 500; ++i) {
        Obj a = table(0x7E838, i, 500);
        if (!valid(a) || !belongs_to_troops(a, troops)) continue;
        Progress *p = observe_capture(a);
        if (!p) continue;
        if (p->intercept) { intercept_step(a, *p); continue; }
        if (p->siege_unit) { wall_siege_step(a, *p); continue; }
#ifndef NO_RUNTIME_LOG
        // value = position, hex = first hex of the stored way (+0x48). local317: per unit and only when either changed (the
        // global 400-line cap ran out at day 70370 of the 2026-11-23 run and hid the unit that stood still); 20,000 lines at
        // most. The tree runs under policy_lock (exclusive), so the per-unit record needs no lock of its own.
        static Obj skipped_root; static unsigned skipped_last[501]; static LONG lines;
        if (skipped_root != world()) { skipped_root = world(); for (unsigned &v : skipped_last) v = 0xFFFFFFFFu; }
        const unsigned now = (static_cast<unsigned>(word(a, 0x2A)) << 16) | word(a, 0x48);
        if (skipped_last[i] != now && lines < 20000) {
            skipped_last[i] = now; ++lines;
            log_event("retake_tree_skipped", i, word(a, 0x2A), word(a, 0x48));
        }
#endif
        // A planned supply cut (original cut node) or a build keeps its order; otherwise the retake step steers.
        if (!p->facility) { p->credit = false; p->build_chain = false; }   // retake_build archived 2026-12-07
        if ((dword(a, 0x1F0) & 8) || p->credit || p->build_chain || p->facility || word(a, 0x16) < 1000) continue;
        retake_step(a, *p);
    }
    ReleaseSRWLockExclusive(&policy_lock);
    --in_policy;
}
static unsigned prepare() { COST_SCOPE("retake_tree:prepare");
    calls[0] = calls[1] = CallLink{}; ready = false;
    if (!wanted()) return 0;
    const unsigned sites[2] = {GA(GA_44079D), GA(GA_4414D0)}, target = GA(GA_D4E20);
    if (!target || !siege_guard_hook::call_targets(sites[0], target) || !siege_guard_hook::call_targets(sites[1], target)) return 1;
    if (!relay) relay = allocate_near(image + sites[0], 0x1000);
    if (!relay) return 2;
    DWORD old = 0;
    if (!VirtualProtect(relay, 4096, PAGE_EXECUTE_READWRITE, &old)) return 2;
    absolute_jump(relay, reinterpret_cast<void *>(&tree));
    bool ok = call_prepare(calls[0], sites[0], relay) && call_prepare(calls[1], sites[1], relay);
    if (!VirtualProtect(relay, 4096, PAGE_EXECUTE_READ, &old) || !FlushInstructionCache(GetCurrentProcess(), relay, 32)) ok = false;
    if (!ok) return 2;
    ready = true;
    return 0;
}
static void restore() { COST_SCOPE("retake_tree:restore"); call_restore(calls[1]); call_restore(calls[0]); ready = false; }
static bool publish() { COST_SCOPE("retake_tree:publish");
    if (!wanted()) return true;
    bool ok = ready;
    for (unsigned i = 0; i < 2 && ok; ++i) {
        int delta = 0;
        memcpy(&delta, image + calls[i].site + 1, 4);
        ok = image[calls[i].site] == 0xE8 && delta == calls[i].original && call_publish(calls[i]);
    }
    if (!ok) restore();
#ifndef NO_RUNTIME_LOG
    log_event("retake_tree_installed", ok ? 1u : 0u, 0, 0);
#endif
    return ok;
}
}   // namespace retake_tree_hook
// [combat] ranged_facility_kill (user 2026-11-13 "원작의 안행진으로 원거리에서 망루나 투석대 요새등 군사시설 타격하면 체력이 1에서
// 더 안떨어지는 문제 ... 근접해서 공격하지 않아도 시설물 파괴하도록"). The original facility damage 2A0750(building, damage,
// attacker army) caps the damage at durability - 1 unless the attacker stands exactly at the touching distance
// (1 for a facility or a gate, 2 for a city: 233FF0 -> EDI = 2 : 1):
//   2A09A4  3B C7        cmp eax,edi            ; eax = distance(attacker, building)
//           74 04        je  +4
//           45 8D 7D FF  lea r15d,[r13-1]       ; r13d = durability, r15d = the damage cap
// These eight bytes become a CALL to a stub that skips the cap when EDI == 1 (a facility: watchtower, catapult, fort,
// walls, traps), so ranged attacks can bring it to 0 and the original removal runs. Cities and gates keep the
// original cap. The following `cmp r14d,r15d` sets the flags again; the stub uses no stack. Off = bytes restored.
namespace ranged_facility_hook {
static CodeLink link;
static Obj relay;
static bool ready;
static constexpr unsigned char kSite[]={0x3B,0xC7,0x74,0x04,0x45,0x8D,0x7D,0xFF,0x45,0x3B,0xF7};
static constexpr unsigned char kStub[]={0x83,0xFF,0x01, 0x74,0x08, 0x3B,0xC7, 0x74,0x04, 0x45,0x8D,0x7D,0xFF, 0xC3};
static unsigned prepare() { COST_SCOPE("ranged_facility:prepare");
    link = CodeLink{}; ready = false;
    if (!mod_features.ranged_facility_kill) return 0;
    const unsigned site = GA(GA_2A09A4);
    if (!site || memcmp(image + site, kSite, sizeof(kSite))) return 1;
    if (!relay) relay = allocate_near(image + site, 0x1000);
    if (!relay) return 2;
    DWORD old = 0;
    if (!VirtualProtect(relay, 4096, PAGE_EXECUTE_READWRITE, &old)) return 2;
    memcpy(relay, kStub, sizeof(kStub));
    if (!VirtualProtect(relay, 4096, PAGE_EXECUTE_READ, &old) || !FlushInstructionCache(GetCurrentProcess(), relay, sizeof(kStub))) return 2;
    if (!prepare_link(link, site, 0xE8, relay)) return 3;
    const unsigned off = site - link.block;
    if (off + 8 > 16) return 3;
    memset(link.modified + off + 5, 0x90, 3);   // the CALL covers five of the eight bytes
    ready = true;
    return 0;
}
static void restore() { COST_SCOPE("ranged_facility:restore"); restore_link(link); ready = false; }
static bool publish() { COST_SCOPE("ranged_facility:publish");
    if (!mod_features.ranged_facility_kill) return true;
    const bool ok = ready && publish_link(link);
    log_event(ok ? "ranged_facility_installed" : "ranged_facility_rejected", ready ? 1u : 0u);
    return ok;
}
}   // namespace ranged_facility_hook
