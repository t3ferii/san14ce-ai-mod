#pragma once
// [combat] siege_guard (user 2026-11-10, local17): pure per-army guard test for computer siege groups.
// Every field-formation army (1-6) of a computer siege group whose commander's effective intelligence
// is at least 80 intercepts player armies within 6 hexes (local160; 10 at local148). Siege-weapon (8-10), march-column (7) and
// navy (11-13) formations and every player-force army (direct or delegated corps) never guard.
// The hook lives in src/native_siege_guard.inl; this header is fixture-testable without game memory.
namespace siege_guard {

constexpr int kRadius = 6;                    // player armies this close to a guard are intercepted (user 2026-11-10: 6; local148: 10; local160 2026-11-14 "6칸으로 다시": 6)
constexpr unsigned kMinIntelligence = 80;     // commander's effective intelligence (지력)

// Formations 1-6 fight in the field; 7 is the march column, 8-10 siege weapons, 11-13 navy.
inline bool field_formation(unsigned formation) { return formation >= 1 && formation <= 6; }

inline bool guard_capable(unsigned formation, unsigned intelligence, bool player) {
    return !player && field_formation(formation) && intelligence >= kMinIntelligence;
}

}   // namespace siege_guard

// [combat] military_layer (local351, user 2026-12-01 「군사행동은 그냥 우리모드가 장악하고싶어」, docs/COMBAT_REDESIGN.md 10.3): the pure
// stage rules of the mod layer that drives a computer siege group instead of the original group tree D4E20. The game side lives in
// src/native_siege_guard.inl (namespace military_layer); this part is fixture-testable without game memory.
namespace military_layer_policy {

enum Stage : unsigned char { kMarch = 0, kBuild = 1, kSpring = 2, kAssault = 3 };

constexpr int kJudgeRange = 10;        // representative within 10 hexes of the target centre: the one siege judgment
constexpr int kFortDays = 10;          // expected fall in 10 days or more -> fort (camp before research) first
constexpr int kFortMin = 5, kFortMax = 10;   // fort site: target centre distance 5..10 (outside the 3-hex castle footprint)
constexpr int kBuildCap = 4;           // the building force's own camps+forts+watchtowers+catapults within kFortMax stay fewer than 4
// local367 (user 2026-12-02 「요새지었는데 요새버프받고 성으로 공격가는게아니라 또 요새를 짓네 / 요새버프 받는거랑 요새 짓는거랑 레이어가
// 잘안맞는느낌이네」, proposal confirmed 「추천대로 진행」; local363 log: 17 of 55 forts were left at the fixed 30 days and finished after the
// group had gone): the build stage waits while the fort grows. No building on the site yet: up to kBuildWalkDays (the builders walk
// there, and no site chosen within that many days ends the stage too); standing: on while its durability rose since the layer's last
// turn (one decision per 순), never beyond kBuildMaxDays.
constexpr int kBuildWalkDays = 20;
constexpr int kBuildMaxDays = 60;
constexpr int kSpringDays = 20;        // spring wait at most 20 days (2 순)
constexpr int kSpringMargin = 3;       // the defence buff must outlast the walk to the target by 3 days
// local355 (local354 log: 75 fallbacks, every one after a single 10-day AI turn): the AI decides once per 순 (10 days), so 5 days
// fired on the next turn. Now two turns (20 days) without a representative move.
constexpr int kStillDays = 20;         // safety valve: a moving group whose representative stood still this long
constexpr int kEngageRange = 4;        // a member attacking the target (action 4/5) this near its centre is busy for the valve
// local355 (user 2026-12-01 「군사시설 인접 몇헥스까지 건설불가인데 요새들 왜저래.. 그리고 왜이렇게 많이지어? 공성대상 10칸이내 건물제한
// 코드가 작동안하나봐」, proposal confirmed 「진행」: 5 hexes): the mod's computer builds keep the building force's own military facilities
// (definition class 2: 진·요새·망루·투석대·군악대 …) more than kOwnSpacing hexes apart, and the build cap also counts around the site.
constexpr int kOwnSpacing = 4;         // own military facilities stay 5 hexes apart (4 hexes or nearer = refused); the original: 2, any force
// local357 (user 2026-12-01 「새 자리 주변 상한: 새로 지을 자리 10칸 안에 … 이걸 5칸으로 해달라는거야. 자기 시설 간격 말고」): 10 -> 5.
constexpr int kSiteCapRange = 5;       // site-centred cap: the force's own 진·요새·망루·투석대 within 5 hexes of the site stay fewer than kBuildCap
// local357 (user 2026-12-01 「같은 목표 반복 건설 … 이건 지워줘」): local355's limit of three build orders per force and target city in
// 90 days (kTargetOrders / kTargetOrderDays, layer_stage reason 10) is removed; the target ring cap (build_room) stays.
constexpr int kHexesPerDay = 3;        // walk estimate for the spring (the fort is 5..10 hexes away)
constexpr unsigned kSaturatedStock = 70000;   // [combat] saturated_departures: a city at 70,000+ soldiers
constexpr int kSaturatedRange = 100;   // nearest hostile city within 100 hexes
constexpr int kSaturatedDays = 30;     // once per city in 30 days
constexpr unsigned kSaturatedColumns = 3;     // up to three mod columns the same day
constexpr unsigned kSaturatedColumnMin = 10000;   // another column only while 10,000+ can still leave

// The structure damage of one attack, the same arithmetic as damage_preview::breach (convenience DLL, 2AC5A0 base, 22DB30 effect 0x45
// bonus for categories 2..4, 26BBE0 slot 103 wall bonus for category 3). Copied, not included: the combat DLL must not depend on a
// convenience header (feature_deps D2).
inline int percent(int value, int rate) { return static_cast<int>(static_cast<long long>(value) * rate / 100); }
inline int breach(int base, int durability, int category, int force_bonus, int wall_bonus) {
    if (base <= 0 || durability <= 0) return 0;
    int amount = base;
    if (category >= 2 && category <= 4 && force_bonus > 0) amount += percent(base, force_bonus) > 1 ? percent(base, force_bonus) : 1;
    if (category == 3 && wall_bonus) {
        const int change = percent(base, wall_bonus);
        amount += wall_bonus > 0 ? (change > 1 ? change : 1) : (change < -1 ? change : -1);
        if (amount < 1) amount = 1;
    }
    return amount < durability ? amount : durability;
}
// Days until the structure falls at `daily` damage (the combat runner 17B9E0 lets each army attack once a day). No damage = never.
inline int fall_days(int durability, int daily) {
    if (durability <= 0) return 0;
    if (daily <= 0) return 9999;
    return (durability + daily - 1) / daily;
}
// Local351 recommendation 2: build a fort first when the target holds 10 days or more, or its garrison is half our army or more.
inline bool fort_first(int fall, unsigned garrison, unsigned army) {
    return fall >= kFortDays || (army > 0 && static_cast<unsigned long long>(garrison) * 2 >= army);
}
// Build cap (user 2026-11-30 「공성 대상 주변 10헥스에 각 건물이 4개 미만이어야해」, 2026-12-01 「건물 수를 셀때에는 해당 건설 세력의
// 건물 횟수만 세는거야 그리고 종류별로가 아니라 전체 개수가 4개미만」): `adding` more facilities only while the building force's own
// total (standing + ordered, every counted kind together) stays below kBuildCap, so at most 3 stand.
inline bool build_room(unsigned count, unsigned adding) { return count + adding < static_cast<unsigned>(kBuildCap); }
inline int walk_days(int hexes) { return hexes <= 0 ? 0 : (hexes + kHexesPerDay - 1) / kHexesPerDay; }
// local367 build stage: 0 = keep building, 5 = limit (nothing standing after kBuildWalkDays, or kBuildMaxDays), 11 = stalled (standing,
// its durability did not rise since the last turn).
inline unsigned build_exit(int days, bool standing, bool grew) {
    if (days > kBuildMaxDays) return 5;
    if (!standing) return days > kBuildWalkDays ? 5u : 0u;
    return grew ? 0u : 11u;
}
// local367 band (user 「군악대 짓는걸 거의 못보네」; local363 log: the layer built none, the daily band of a layer member was refused 25 times
// by the order layer). 2026-12-09 (user 「군악대는 그러면 요새 건설명령이 내려지면 요새에서 가장가까운 합법건설칸에 동시에 짓는걸로하자」):
// the turn the layer orders a fort (a new one, or one under way that it joins), one free member builds a 군악대 on the legal tile nearest
// the fort, when kBandMembers or more are free (one for the fort, one for the band). The original keeps military facilities more than
// 2 hexes apart (any force), so the nearest legal tile is 3 or more hexes away; the search stops at kBandMax. Its morale effect
// reaches 1..2 hexes (192110), the members wait within 2 of the fort.
constexpr unsigned kBandMembers = 2;
constexpr int kBandMin = 1, kBandMax = 6;
// local367 near base (user 「매순마다 다시쓰는 명령에서 거점이 바로 코앞인데 그걸 빼먹네」): during the march a region base (not ours,
// not the target's region, not a port / castle region) within kNearRange hexes of the representative that adds at most kNearDetour
// hexes to its way to the target goes before the route list's next region.
constexpr int kNearRange = 8, kNearDetour = 5;   // 2026-12-07 (user 「영안에서 강주 공격갈때 부능은 왜 점령안하나?」): 6 / 3 -> 8 / 5
constexpr unsigned kNearTries = 2;
inline bool near_base(int to_base, int base_to_target, int to_target) {
    return to_base >= 0 && to_base <= kNearRange && to_base + base_to_target <= to_target + kNearDetour;
}
// local367 supply cut (user 「병참단절 6칸이내로 할 수 있으면 병참단절 먼저 하는게 낫지않나?」): the original cut node (1F380 / D1760) keeps
// planning; a layer member's victims are the player's armies as before (local45) and also hostile computer armies within kCutRange hexes.
constexpr int kCutRange = 6;
inline bool cut_victim(bool player_army, bool layer_cutter, int range) {
    return player_army || (layer_cutter && range >= 0 && range <= kCutRange);
}
// local367 [combat] siege_detachments (user 「공성군세 출발하면 1000명 봉시/장사/추행진 편성할 수 있으면 (통솔높은애들 공성군세 나가고 낮은
// 통솔 무장으로) 3부대정도 나가서 공성목표 인접거점을 한번에 동시에 서로다른 목표로 점령」, recommendation A: after its base the unit
// takes the next free one around the target, then goes home; sortie1228-2, user 2026-12-28 「공성분견대는 1부대로 줄이자」: one unit
// instead of three): up to kDetachUnits units of kDetachSoldiers, each while the source
// castle keeps kDetachKeep (the saturated sortie's floor, campaign::available).
constexpr unsigned kDetachUnits = 1, kDetachSoldiers = 1000, kDetachKeep = 4000;
constexpr int kDetachDays = 10;        // a request waits at most one 순 for its force's daily tick
inline bool detach_room(unsigned stock, unsigned sent) { return sent < kDetachUnits && stock >= kDetachSoldiers + kDetachKeep; }
// Formation order: 추행 7 (mobility 26), 봉시 2 (20), 장사 6 (strong in mountains and forests: first on a mountain base).
// 2026-12-07 (user 「진형선택도 추행진 비율이 너무 높아 봉시, 장사, 추행, 학익 순서로」): 봉시 2, 장사 6, 추행 7, 학익 5; a mountain base keeps
// 장사 first (추천 A). The retake units use the same order (capture_formation).
constexpr unsigned kCaptureForms = 4;
inline unsigned detach_formation(unsigned index, bool rough) {
    constexpr unsigned plain[kCaptureForms] = {2, 6, 7, 5}, hills[kCaptureForms] = {6, 2, 7, 5};
    return index < kCaptureForms ? (rough ? hills[index] : plain[index]) : 0u;
}
// Spring: assault once every waiting member's buff lasts the walk plus kSpringMargin days, or after kSpringDays of waiting.
// 0 = keep waiting, 1 = buff reached, 2 = timeout.
inline unsigned spring_exit(int buff_days_min, int walk, int waited) {
    if (buff_days_min >= walk + kSpringMargin) return 1;
    return waited >= kSpringDays ? 2u : 0u;
}
// Safety valve: only a moving stage (march, assault) with nobody busy falls back to the original tree after kStillDays.
inline bool fallback(Stage stage, bool any_busy, int still_days) {
    return (stage == kMarch || stage == kAssault) && !any_busy && still_days >= kStillDays;
}
// local355: a member already attacking the target (city 4 / gate 5) next to it counts as busy for the valve (local354: 26 assault
// fallbacks while the members stood at the walls).
inline bool engaged(unsigned action, int target_distance) { return (action == 4 || action == 5) && target_distance <= kEngageRange; }
inline bool own_spaced(int distance) { return distance > kOwnSpacing; }
// local359 (user 2026-12-01 「우리 모드가 지휘하는 부대도 원작처럼 매순마다 다시 계산해야 주변에 변하는 적의 위협을 시시각각 대응할 수 있는거
// 아닌가?」 + 「적을 무작정 감지하면 안돼. 무장의 지력에따라서 적을 감지하는 범위도 달라져야해 원작에도 비슷한 코드가 있을텐데」, confirmed
// 「A하고 대응할때 남은 구성원은 제자리 대기가 아니라 그 거점 점령하거나 지켜야지」): the enemy response of the skipped group tree (61F10 +
// 738A0), once per 순 like every layer order. A member's commander sees hostile armies within the original supply-cut node's 지력 radius
// (D1760 / 1F380, San14Library ai/roles.md 7절: 지력 < 65 6, < 75 9, < 85 12, else 15) instead of 61F10's fixed 5 hexes (64150
// mov edx,5); 738A0 fights the armies within 8 hexes of the first one (73A2F mov edx,8). An army-attack order lasts the 순, so a new
// foe is taken only when the member reaches it within one 순 (71270 <= 1.0), at most kReachTries checks a turn.
constexpr int kAssignRange = 8;
constexpr float kReachSun = 1.0f;
constexpr unsigned kReachTries = 3;
// 2026-12-09 (user 「지력감지 범위를 6/9/12/15 -> 3/6/9/12 로 바꿔주고」, 「지력이 낮은 장수는 그렇게 의도적으로 하고싶어서 그래 같은
// 범위로 바꿔」): three hexes under the original supply-cut radii, same 지력 steps; the supply relay search (route_hook relay_radius)
// shares the table on purpose.
inline int sight_radius(int intelligence) { return intelligence < 65 ? 3 : intelligence < 75 ? 6 : intelligence < 85 ? 9 : 12; }
inline bool reachable(float sun) { return sun >= 0.0f && sun <= kReachSun; }
// March and spring respond; assault only while the representative is outside the target's region (61F10: members outside the target
// castle region); building never (61F10 cancels the response on a build).
inline bool response_allowed(Stage stage, bool rep_in_target_region) {
    return stage == kMarch || stage == kSpring || (stage == kAssault && !rep_in_target_region);
}
// Saturated sortie: the city qualifies, and how many soldiers a column may take (all but campaign::available's 4,000).
inline bool saturated(unsigned stock) { return stock >= kSaturatedStock; }
inline bool another_column(unsigned available, unsigned sent) { return sent < kSaturatedColumns && available >= kSaturatedColumnMin; }

}   // namespace military_layer_policy

// [combat] helm_intercept (local355, user 2026-12-01 「조타 요격이 병사를 너무 많이 빼가서 성이 공격받는와중에 병사가 먼저 0명이되서
// 함락당했어」; local354 log: 건업 sailed a ring ship on its fourth "castle attacked" turn, 20 ships in the run): a river castle sails one
// ship only while no hostile army is within kFoeRange hexes, none of its own ships is out, and kKeep soldiers stay after it leaves;
// a hostile army within kRecallRange hexes of the castle calls its ships home.
namespace helm_policy {
constexpr int kFoeRange = 10;
constexpr unsigned kShips = 1;
constexpr unsigned kKeep = 6000;   // 10,000 until gamecheck1227-19 (user 2026-12-27 「추천안대로해」): the retake units' own floor
constexpr int kRecallRange = 3;
// 0 = may sail, 1 a hostile army near, 2 a ship already out, 3 too few soldiers.
inline unsigned hold(bool foe_near, unsigned ships_out, unsigned stock, unsigned wanted) {
    if (foe_near) return 1;
    if (ships_out >= kShips) return 2;
    return stock < wanted + kKeep ? 3u : 0u;
}
// gamecheck1227-20: the soldiers a ship leaves with. threshold = what its ship needs for the wider capture (0 = never wider), room = what the
// castle may give and the officer may lead, least = the smallest crew. 1,000 more than the threshold; fewer when the room ends there.
inline unsigned crew(unsigned threshold, unsigned room, unsigned least) {
    if (room < least) return 0;
    if (!threshold || room < threshold) return least;
    const unsigned most = threshold + 1000u < room ? threshold + 1000u : room;
    return most < least ? least : most;
}
// local359 (user 2026-12-01 「조타도 최종목적지가 1순안에 오면 더멀리 찍으면 되잖아」; orders go out once per 순, so one order must fill it):
// the hexes a ship sails in 1.3순 (73E60's horizon, node +0x50), as 71270 walks a way: the mobility stock grows each tick and the next
// hex is entered once the stock passes its cost (2304F0); 120 ticks a 순. Never below the older fixed thresholds (floor), never beyond
// what five relays at six hexes cover (cap).
constexpr int kReachTicks = 156;
inline int reach_hexes(int mobility, int cost, int floor_hexes, int cap) {
    if (mobility <= 0 || cost <= 0) return floor_hexes;
    const int hexes = kReachTicks * mobility / cost;
    return hexes < floor_hexes ? floor_hexes : hexes > cap ? cap : hexes;
}
}   // namespace helm_policy

// local360 order layer (user 2026-12-02 「우리 모드끼리 이동명령 충돌을 레이어로 겹치지 않게 해결해야해」, 「병참 중계점은 공성군세에
// 하나 더 넣어두면 좋긴해」): on an AI turn one mod order family owns a computer army. A higher family arriving later takes it over, a
// lower one skips. A route correction rides on any owner but a return (delegation, as before); a supply relay goes only behind an
// original order, a 조타 ship or a military-layer member. Neither claims the army. The original's own writes are never counted.
namespace order_layer_policy {
// kUrgent (2026-12-07, user 「사기가 70이하이거나 병참단절 상태가 되면 군악대 건설이 레이어 최상층으로」, 추천 A): the urgent morale band ranks
// right below a return and above every other family; a unit that holds it is left alone by the others (a rule's cancel still rides).
enum Family : unsigned { kNone = 0, kReturn = 1, kLayer = 2, kHelm = 3, kRetake = 4, kCampaign = 5, kWork = 6, kCorrection = 7, kRelay = 8,
                         kUrgent = 9 };
constexpr unsigned kFamilies = 10;
enum Verdict : unsigned { kDeny = 0, kKeep = 1, kTake = 2 };   // keep = write, owner unchanged; take = write, the family owns the army
inline unsigned verdict(unsigned owner, unsigned family) {
    if (family == kNone || family >= kFamilies) return kKeep;
    if (family == kUrgent) return owner == kReturn ? kDeny : owner == kUrgent ? kKeep : kTake;
    if (owner == kUrgent) return family == kReturn ? kTake : family == kCorrection ? kKeep : kDeny;
    if (family == kCorrection) return owner == kReturn ? kDeny : kKeep;
    if (family == kRelay) return owner == kNone || owner == kHelm || owner == kLayer ? kKeep : kDeny;
    if (owner == kNone || owner >= kCorrection) return kTake;
    if (owner == family) return kKeep;
    return family < owner ? kTake : kDeny;
}
}   // namespace order_layer_policy
// gamecheck1227-9: the retake units (native_campaign.inl retake_step, native_ai_nodes.inl retake_adjacent_tick).
namespace retake_policy {
constexpr int kGuardRest=30,kGuardRestBroken=10;   // days a base still ours gets no other unit after one came home from it with nothing done; the second when the enemy holds tiles of its region
// The order written today stands: a move (1, 9) that has its first hex and goes to the unit's target, or to the end of the chain beyond it.
inline bool order_stands(int day, int order_day, unsigned action, unsigned kind, unsigned goal, unsigned step, unsigned target, unsigned chain_end) {
    return order_day == day && action == 1 && kind == 9 && step < 48400 && goal < 48400 && (goal == target || (chain_end && goal == chain_end));
}
inline bool guard_rests(int since, bool broken) { return since >= 0 && since < (broken ? kGuardRestBroken : kGuardRest); }
}   // namespace retake_policy
