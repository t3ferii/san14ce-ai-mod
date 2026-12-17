#pragma once
// San11 PK duel (일기토) rules as a pure engine (docs/MANUAL_DUEL.md section 10-2, research/s11_duel/ENGINE.md).
// Pure C++17: no Windows, no game memory, no globals. Every function names the San11 PK VA (ImageBase 0x400000) it translates;
// research/s11_duel/s11_engine.py is the same code in Python and research/s11_duel/verify_kernels_x86.py runs the original x86
// against it. Lines marked "deviation:" are the mod's changes, "approximation:" are inputs San11 reads elsewhere.
//
// Mod deviations (each is marked "deviation:" where it happens):
//   - 합 cap (Config::round_cap) with an HP verdict, once extended by Config::round_ext at Config::round_ext_pct %; the damage scale (Config::dmg_num / dmg_den) for non-special HP damage;
//   - a 필살 command without enough 투지 fails; retreat (action 3) and the item actions 6 / 7 cannot be picked (the scene opens
//     retreat with Config::retreat, which also settles its end HP for San14: retreat_end);
//   - the scene's switches per side (Config::swap_limit, commanded or AI; joins do not count);
//   - no San11 person-ID bonuses, no difficulty / player modifier, no item modifiers (see regular_resolve and friends).
// One step() = one San11 cycle (state table 0x8B06C0): special phase 3 -> 7 -> 8, or auto-join 4 -> stance / switch 5 -> exchange
// 6 -> apply 9, then the end-of-cycle state 0xB (limit check, timer tick). A cycle with a special has no join, stance, switch or
// regular exchange; in a regular exchange exactly ONE side attacks.
#include <cstdint>
namespace duel_s11 {

// ---------------------------------------------------------------- data
// Stance table 0x8B0740 (row 0x20): speed +0, hit +4, base damage +8, defence +C, +10, +14, damage multiple +18, 투지 +1C.
// Columns +10 / +14 have no reader in the image (accessors exist only for +0 +4 +8 +C +18 +1C); they are kept for the record.
// Stance 0 공격 중시, 1 방어 중시, 2 투지 중시, 3 일격 중시.
inline constexpr int kStance[4][8] = {{42, 71, 16, 12, 5, 25, 3, 4}, {10, 200, 14, 90, 32, 5, 2, 8},
                                      {15, 125, 14, 55, 12, 12, 3, 10}, {5, 71, 16, 22, 12, 12, 3, 7}};
inline constexpr int kCost[8] = {100, 100, 100, 100, 200, 300, 0, 0};          // 0x836558 투지 cost per action
inline constexpr int kInjuryPct[4] = {100, 80, 50, 30};                        // 0x4894D0 (stats 0..3)
inline constexpr int kJoinHp[4] = {80, 70, 60, 50};                            // 0x5080D0 by personality
// deviation: retreat (action 3) and the item actions 6 / 7 have an empty action slot (0x5083E0 gates on the slot), so nobody,
// manual or AI, can pick them (Config::retreat gives action 3 its slot back).
inline constexpr int kSlotEnabled[8] = {1, 1, 1, 0, 1, 1, 0, 0};

// Commands for step(). Specials map to San11 action ids 0, 1, 2, 4, 5; CmdRetreat to action 3 (legal only with Config::retreat).
enum Command : int {
    CmdAi = -1, CmdStance0 = 0, CmdStance1 = 1, CmdStance2 = 2, CmdStance3 = 3,
    CmdSpecial1 = 4, CmdAttackBuff = 5, CmdDefenseBuff = 6, CmdSpecial2 = 7, CmdSpecial3 = 8, CmdSwap = 9, CmdRetreat = 10,
    CmdAct0 = 11, CmdAct5 = 16     // deviation (Config::rps): the six actions (Act), CmdAct0 + act
};
constexpr int command_action(int cmd) {
    return cmd == 4 ? 0 : cmd == 5 ? 1 : cmd == 6 ? 2 : cmd == 7 ? 4 : cmd == 8 ? 5 : cmd == 10 ? 3 : -1;
}
// San14 round codes (3747A0 block): Counter is never produced by San11 (no counter-attack); the rps exchange uses it for 회피반격.
enum Code : int { CodeNormal = 0, CodeCrit = 1, CodeBlock = 2, CodeCounter = 3 };

// ---------------------------------------------------------------- rps exchange (deviation, Config::rps)
// User 2026-12-11 「일기토는 가위 바위 보구조여야 한다고 생각해 … 공격 - 빠른공격, 느린공격 / 방어 - 수비, 회피 후 반격 / … 각 행동마다
// 2가지씩 6가지 경우의수를 세워놓고 상성을 정해보자」 (「6개 한번에 가자」, 「추천안대로 진행해」): the regular exchange becomes both sides
// picking one action at once. 2026-12-17: five actions of two cells each (허초 and 기 모으기 became 기세), see below. Specials, joins,
// switches, retreat and the 합 cap stay San11's. rps_deal(a, b) / rps_gain(a, b) = HP dealt / 투지 gained by the side playing a at even
// strength. Five actions (odd) allow an equilibrium that uses all of them; tests/duel_s11_fixture.cpp checks that no action is
// worse than another against every action and that every action's value against the AI's base mix stays within 5 HP a 합.
// ActIdle (local619, user 「교대는 기합처럼 투지가 안오르지만 아무행동도 안하는 행동슬롯을 쓰고」): the 합 of a switch, no action - both
// cells open (빈틈), no 투지; never a command and never an AI pick.
enum Act : int { ActQuick = 0, ActHeavy = 1, ActGuard = 2, ActEvade = 3, ActFocus = 4, ActCount = 5, ActIdle = 5 };
constexpr bool act_command(int cmd) { return cmd >= CmdAct0 && cmd < CmdAct0 + ActCount; }
// Two cells (user 2026-12-17 「행동에는 두칸이 있고 버튼은 그걸 시각화하는거지」): every action is two cells played in order against the
// other side's two cells. 빠른 공격 = 공격 | 빈틈, 강한 공격 = 준비 | 강공, 수비 = 막기 | 막기, 반격 = 회피 | 반격, 기세 = 모으기 | 모으기.
//   - a strike on a cell that neither blocks nor dodges lands in full (won): strength, trait power and criticals apply to it;
//     a strike on 준비 lands x kRpsCutPct % and cuts the 강공 of the next cell
//   - strike against strike (공격 vs 공격, 강공 vs 강공) clashes: both deal kRpsClashPct %, not won
//   - 막기 stops 공격 and lets kRpsGuardHeavyPct % of 강공 through (not won); 회피 avoids only 공격
//   - 반격 goes out only after a 회피 that avoided a 공격 (「회피 실패하면 공격도 안나가야 정상이야」); so 기세 always beats 수비 and
//     반격 (「기세는 항상 수비,반격류를 이기는거야」): nothing reaches it and it gathers 투지 in both cells
// Hits that are not won take a quarter of the strength spread and no trait power (「상성이 지면 그것들은 크게 영향을 못미치게」).
enum Cell : int { CellAtk = 0, CellGap = 1, CellPrep = 2, CellHeavy = 3, CellBlock = 4, CellDodge = 5, CellCounter = 6, CellFocus = 7, CellNone = -1 };
inline constexpr int kActCell[6][2] = {{CellAtk, CellGap}, {CellPrep, CellHeavy}, {CellBlock, CellBlock}, {CellDodge, CellCounter},
                                       {CellFocus, CellFocus}, {CellGap, CellGap}};
// local623 (user 「급습 … 상대 필살기 게이지를 1칸 소모시키고 지금모션처럼 필살기 일때 때려서 취소시키는거지. 상대 필살기 게이지가 1칸이
// 안되면 남은 게이지를 모두 소모시키고」): 급소 (action 4) that lands takes kRpsDrain 투지 (one bar) from the other side, all of it when
// it has less, and the hit gives that side no 투지.
inline constexpr int kRpsDrain = 100;
inline constexpr int kRpsQuick = 18, kRpsHeavy = 27, kRpsCounter = 25, kRpsPoke = 3, kRpsClashPct = 50, kRpsGuardHeavyPct = 40, kRpsCutPct = 125;
inline constexpr int kGainHit = 10, kGainClash = 5, kGainBlock = 40, kGainBlockHeavy = 20, kGainDodge = 15, kGainFocus = 40;
struct RpsCell {
    int deal[2] = {0, 0};               // even-strength HP side s deals in this cell
    bool won[2] = {false, false};       // the strike landed on an open cell
    int gain[2] = {0, 0};               // 투지
    int kind[2] = {CellNone, CellNone}; // the cell each side really played (a cut 강공 / a 반격 without a dodge = 빈틈)
};
struct RpsPlay { RpsCell c[2]; bool cut[2] = {false, false}; bool dodged[2] = {false, false}; };
constexpr RpsPlay rps_play(int a, int b) {
    RpsPlay r{};
    const int act[2] = {a >= 0 && a <= ActIdle ? a : ActGuard, b >= 0 && b <= ActIdle ? b : ActGuard};
    for (int k = 0; k < 2; ++k) {
        RpsCell &c = r.c[k];
        int pw[2] = {0, 0};
        bool poked[2] = {false, false};
        for (int s = 0; s < 2; ++s) {
            int t = kActCell[act[s]][k];
            // a 반격 without a dodge is 빈틈, but against 기세 it still pokes (user 2026-12-17 「회피후 반격이 기모으기를 마지막에 약간
            // 막는걸로」): kRpsPoke flat, not a won cell, and the 기세 cell it lands on gathers half
            const bool poke = t == CellCounter && !r.dodged[s] && kActCell[act[1 - s]][k] == CellFocus;
            if ((t == CellHeavy && r.cut[s]) || (t == CellCounter && !r.dodged[s] && !poke)) t = CellGap;
            c.kind[s] = t;
            pw[s] = t == CellAtk ? kRpsQuick : t == CellHeavy ? kRpsHeavy : t == CellCounter ? (poke ? kRpsPoke : kRpsCounter) : 0;
            if (poke) poked[s] = true;
        }
        if (pw[0] > 0 && pw[1] > 0) {
            for (int s = 0; s < 2; ++s) { c.deal[s] = pw[s] * kRpsClashPct / 100; c.gain[s] += kGainClash; }
        } else {
            for (int s = 0; s < 2; ++s) {
                if (pw[s] <= 0) continue;
                const int o = 1 - s, to = c.kind[o];
                const bool heavy = c.kind[s] == CellHeavy;
                if (to == CellBlock) {
                    c.deal[s] = heavy ? pw[s] * kRpsGuardHeavyPct / 100 : 0;
                    c.gain[o] += heavy ? kGainBlockHeavy : kGainBlock;
                } else if (to == CellDodge && c.kind[s] == CellAtk) {
                    r.dodged[o] = true;
                    c.gain[o] += kGainDodge;
                } else {
                    c.deal[s] = to == CellPrep ? pw[s] * kRpsCutPct / 100 : pw[s];
                    c.won[s] = !poked[s];
                    if (!poked[s]) c.gain[s] += kGainHit;
                    if (to == CellPrep) r.cut[o] = true;
                }
            }
        }
        for (int s = 0; s < 2; ++s)
            if (c.kind[s] == CellFocus && (c.deal[1 - s] == 0 || poked[1 - s])) c.gain[s] += poked[1 - s] ? kGainFocus / 2 : kGainFocus;
    }
    return r;
}
constexpr int rps_deal(int a, int b) { const RpsPlay r = rps_play(a, b); return r.c[0].deal[0] + r.c[1].deal[0]; }
constexpr int rps_gain(int a, int b) { const RpsPlay r = rps_play(a, b); return r.c[0].gain[0] + r.c[1].gain[0]; }
inline constexpr int kRpsMix[5] = {28, 22, 22, 16, 12};       // the AI's base mix (percent)
// A side that lands on an opponent that dealt nothing may roll a critical (x3/2, code 1): 4 + (strength weighting - 50) / 4 + 투지 / 30
// percent, 1..25. A mutual trade (빠른 vs 빠른) never crits.
constexpr int rps_crit_chance(int p, int morale) {
    const int c = 4 + (p - 50) / 4 + morale / 30;
    return c < 1 ? 1 : c > 25 ? 25 : c;
}
// Even-strength damage scaled by the strength weighting p (1..99): x0.51 .. x1.49, at least 1 when the cell deals damage.
constexpr int rps_scale(int base, int p) { return base <= 0 ? 0 : (base * (50 + p) / 100 < 1 ? 1 : base * (50 + p) / 100); }
// The weighting a won hit is scaled by: the first kRpsEdgeFlat points off 50 count for a third (user 2026-12-17 「무력차이 +-7정도는
// 비슷하게 승률을 맞춰줘 상성이 우세하도록」), the rest in full. A hit that is not won takes a quarter of that spread.
inline constexpr int kRpsEdgeFlat = 3;
constexpr int rps_edge(int p) {
    const int d = p - 50, m = d < 0 ? -d : d, e = m <= kRpsEdgeFlat ? m / 3 : kRpsEdgeFlat / 3 + (m - kRpsEdgeFlat);
    return 50 + (d < 0 ? -e : e);
}
constexpr int rps_soft(int p) { return 50 + (rps_edge(p) - 50) / 4; }
enum EndReason : int { EndNone = 0, EndKo = 1, EndRoundCap = 2, EndHitLimit = 3, EndRetreat = 4 };

struct StrategyRow { int chance, kind, x; };
// Generated by research/s11_duel/gen_tables.py from San11 0x8AFA30 (20 tables, 162 rows incl. 20 terminators).
// Row = {chance, kind, x}; kind 39 ends a table. Index = bundle * 4 + selector (0 trigger, 1 action, 2 stance, 3 switch).
inline constexpr StrategyRow kStrategyRows[162] = {
    {100,1,300}, {5,6,0}, {5,5,0}, {10,8,0}, {80,3,0}, {60,2,50}, {100,0,25}, {30,7,0}, {100,8,0}, {0,39,0},   // bundle 0 selector 0
    {95,15,12}, {20,9,0}, {30,10,0}, {30,12,0}, {40,10,0}, {80,9,0}, {100,16,0}, {0,39,0},   // bundle 0 selector 1
    {100,22,0}, {95,32,1}, {50,25,80}, {10,29,0}, {5,30,0}, {100,17,0}, {0,39,0},   // bundle 0 selector 2
    {100,37,0}, {50,38,0}, {80,34,0}, {40,33,33}, {100,38,0}, {0,39,0},   // bundle 0 selector 3
    {100,1,300}, {80,6,0}, {40,8,0}, {20,0,50}, {10,7,0}, {100,8,0}, {0,39,0},   // bundle 1 selector 0
    {90,15,16}, {100,9,0}, {90,12,0}, {70,10,0}, {80,14,0}, {80,11,0}, {100,16,0}, {0,39,0},   // bundle 1 selector 1
    {100,22,0}, {80,24,40}, {90,32,3}, {80,30,0}, {50,20,25}, {100,17,0}, {0,39,0},   // bundle 1 selector 2
    {100,37,0}, {100,34,0}, {30,36,0}, {70,33,75}, {70,35,7}, {100,38,0}, {0,39,0},   // bundle 1 selector 3
    {100,1,300}, {80,3,0}, {50,6,0}, {10,5,0}, {90,4,0}, {40,8,0}, {10,0,50}, {100,8,0}, {0,39,0},   // bundle 2 selector 0
    {90,15,14}, {100,9,0}, {90,12,0}, {30,13,0}, {30,14,0}, {50,11,0}, {60,10,0}, {100,16,0}, {0,39,0},   // bundle 2 selector 1
    {100,22,0}, {90,32,3}, {70,24,40}, {60,30,0}, {30,29,0}, {50,20,33}, {100,17,0}, {0,39,0},   // bundle 2 selector 2
    {100,37,0}, {80,34,0}, {30,36,0}, {60,35,7}, {70,33,50}, {100,38,0}, {0,39,0},   // bundle 2 selector 3
    {100,1,300}, {5,6,0}, {5,5,0}, {80,3,0}, {10,8,0}, {60,4,0}, {35,0,50}, {80,2,25}, {35,7,0}, {100,8,0}, {0,39,0},   // bundle 3 selector 0
    {70,15,12}, {40,9,0}, {10,13,0}, {30,10,0}, {40,12,0}, {10,14,0}, {70,11,0}, {70,9,0}, {90,10,0}, {100,16,0}, {0,39,0},   // bundle 3 selector 1
    {100,22,0}, {90,32,2}, {40,25,75}, {60,20,40}, {10,30,0}, {10,29,0}, {100,17,0}, {0,39,0},   // bundle 3 selector 2
    {100,37,0}, {60,34,0}, {80,33,33}, {60,35,8}, {100,38,0}, {0,39,0},   // bundle 3 selector 3
    {100,1,300}, {20,5,0}, {40,4,0}, {60,0,33}, {60,2,33}, {50,7,0}, {100,8,0}, {0,39,0},   // bundle 4 selector 0
    {40,15,12}, {20,9,0}, {15,13,0}, {50,11,0}, {30,10,0}, {5,14,0}, {70,9,0}, {60,12,0}, {90,10,0}, {100,16,0}, {0,39,0},   // bundle 4 selector 1
    {100,22,0}, {90,32,1}, {90,20,50}, {60,25,80}, {5,31,0}, {10,29,0}, {100,17,0}, {0,39,0},   // bundle 4 selector 2
    {100,37,0}, {60,34,0}, {70,33,25}, {60,35,12}, {100,38,0}, {0,39,0},   // bundle 4 selector 3
};
inline constexpr int kStrategyStart[20] = {0,10,18,25,31,38,46,53,60,69,78,86,93,104,115,123,129,137,148,156};
constexpr const StrategyRow *strategy(int bundle, int selector) { return kStrategyRows + kStrategyStart[bundle * 4 + selector]; }

// ---------------------------------------------------------------- RNG (0x472490 / 0x472510, state 0x8A2D9C)
struct Rng {
    std::uint32_t state = 0;
    int next() { state = state * 1812433253u + 12345u; return static_cast<int>(state >> 16); }
    // R(n): 0..n-1. n < 2 (or low 16 bits 0) returns 0 WITHOUT advancing the state.
    int rand(int n) { return (n < 2 || (n & 65535) == 0) ? 0 : next() % (n & 65535); }
    // pct(n): n <= 0 returns 0 WITHOUT advancing the state; pct(100) advances and is always true.
    int pct(int n) { return n <= 0 ? 0 : (next() % 100 < n ? 1 : 0); }
};

// ---------------------------------------------------------------- kernels
constexpr int imin(int a, int b) { return a < b ? a : b; }
constexpr int imax(int a, int b) { return a > b ? a : b; }
constexpr int iabs(int a) { return a < 0 ? -a : a; }
constexpr long long advantage_weight(int s, int low, int cap, int step) {
    const int raw = 180 + s - low, u = imin(s - low, cap), v = imax(u - cap + step, 0);
    const long long w = static_cast<long long>(cap - u) * u + (u + 1) * u / 2 + v * imax(v - 1, 0) / 2 + 180 +
                        static_cast<long long>(imax(raw - cap - 181 + step, 0)) * step;
    return w * w;
}
// 0x509C30: weighting 1..99 of effective strength a against b (the other side reads 100 - P).
constexpr int duel_advantage(int a, int b) {
    const int low = imin(a, b), high = imax(a, b);
    const int cap = imax(high - 5, 0) * imax(high - 5, 0) / 1500, step = imax(iabs(a / 10 - b / 10), 1);
    const long long x = advantage_weight(a, low, cap, step), y = advantage_weight(b, low, cap, step);
    return x >= y ? imin(static_cast<int>(x * 100 / (x + y)), 99) : 100 - imin(static_cast<int>(y * 100 / (x + y)), 99);
}
// 0x508AB0: regular base damage.
constexpr int regular_base(int p, int stance) { return imax(3, kStance[stance][6] * (kStance[stance][2] * p / 50) * 7 / 27); }
struct Regular { int damage, attacker_input, defender_input; };
// 0x50B5E0: HP damage and both 투지 inputs of one hit. No 80 cap here.
// deviation: the player / difficulty factors (x11/10, x4/5), the item bits (x9/8, x10/9) and person 0x294's x13/11 are left out.
constexpr Regular regular_resolve(int base, int move, int outcome, bool attack_buff, bool defense_buff, int defender_stance,
                                  int defender_guard) {
    int v = base;
    if (attack_buff) v = v * 5 / 4;
    if (defense_buff) v = v * 3 / 4;
    if (move == 5) v = v * 3 / 4;
    else if (move == 6 || move == 7) return {0, 0, 0};
    if (defender_guard > 0) return {0, 0, (defender_stance == 1 || defender_stance == 2) ? imax(1, v / 2) : 0};
    if (outcome == 1) return {defender_stance == 1 ? imax(1, v * 3 / 10) : v / 2, v * 3 / 4, imax(1, v / 2)};
    if (outcome == 2) return {0, 0, defender_stance == 1 ? v : defender_stance == 2 ? imax(1, v / 2) : 0};
    return {v, v, v};
}
// 0x508B90: special damage, capped at 80.
// deviation: the player / difficulty factors, the item bits and the person-ID factors (x11/10, x13/11) are left out.
constexpr int special_damage(int p, int action, bool attack_buff, bool defense_buff, int defender_stance) {
    int v = p * 20 / 55;
    if (attack_buff) v = v * 5 / 4;
    if (defense_buff) v = v * 3 / 4;
    if (action == 1 || action == 2) v = 0;
    else if (action == 0 || action == 6) v = v * 6 / 5;
    else if (action == 5) v *= 3;
    else if (action == 7) v = v * 3 / 2;
    if (defender_stance == 1) v = v * 3 / 4;
    return imin(v, 80);
}
// 0x4FB980. deviation: the item score 0x58A440 is 0.
constexpr int candidate_score(int hp, int strength) {
    const int s = (strength + 4) / 5;
    return imax(1, ((hp + 9) / 10 + 20) * s * s * 96 / 10);
}
// 0x48A5E0 -> 0x4894D0: an injured stat is stat * (100, 80, 50, 30)% (at least 1).
// deviation: San11's person-ID strength bonuses (+3 / +5 / +10, 0x50CD90) are left out.
// approximation: the caller's 무력 already carries San14's own penalty for the start injury, so only the San11 ratio between the
// current and the start level is applied; San11's upper clamp of 100 is not applied to San14 values.
constexpr int effective_strength(int strength, int injury_start, int injury) {
    return injury == injury_start ? imax(1, strength) : imax(1, strength * kInjuryPct[injury] / kInjuryPct[injury_start]);
}
// 0x509240 with the perspective flag (+0x1C) 0: which side attacks. adv0 = 0x507040(side 0 active vs side 1 active).
// deviation: the item bit 0x10 and person 0x62 terms (+2 / -2) are left out.
inline int attacker_side(int speed0, int speed1, int adv0, Rng &rng) {
    const int total = imax(1, speed0 + speed1);
    const bool zero_fast = speed1 <= speed0;                       // ties favour side 0 (the perspective side)
    const int fast = zero_fast ? 0 : 1, top = zero_fast ? speed0 : speed1, p = zero_fast ? adv0 : 100 - adv0;
    int chance = (p - 50) / 2 + top * 100 / total;
    chance = chance < 2 ? 1 : chance > 98 ? 99 : chance;
    return rng.pct(chance) ? fast : 1 - fast;
}
// 0x5072A0: does the attacker get its stance's critical move.
// deviation: the person-ID bonuses (+2..+12) and the item bit 0x20 (+3) are left out. Literal: the RESULT of pct(5)
// (0 or 1) is added to the charge term; a charge below 6 forces 0 except in stance 3 (always 100).
inline int crit_check(int stance, int charge, Rng &rng, bool buff2 = false) {
    int chance = 100;
    if (stance == 0) chance = rng.pct(5) + charge * 2;
    else if (stance == 1) chance = rng.pct(5) + 5 + charge * 4;
    else if (stance == 2) chance = rng.pct(5) + 5 + charge * 3;
    if (buff2) chance += 5;
    if (charge < 6 && stance != 3) chance = 0;
    return rng.pct(chance);
}
// 0x509480: the attacker's move. 0..4 plain, 5 연속 공격 (3 + R(2) hits at 3/4 damage), 6 보호 (no attack; guard timer 5 + R(5),
// 0x507450), 7 투지 +100 (no attack). Stance 3 rolls among the three. A critical clears the charge counter.
inline int choose_move(int stance, int &charge, int &guard, Rng &rng, bool buff2 = false) {
    if (crit_check(stance, charge, rng, buff2)) {
        int move = -1;
        if (stance == 0) move = 5;
        else if (stance == 1) { if (guard <= 0) move = 6; }
        else if (stance == 2) move = 7;
        else if (guard <= 0 && rng.pct(10)) move = 6;
        else move = rng.pct(20) ? 7 : 5;
        charge = 0;
        if (move == 6) { guard = rng.rand(5) + 5; return 6; }
        if (move >= 0) return move;
    }
    return rng.rand(5);
}
// 0x50A1B0: a missed hit becomes a dodge (1 -> outcome 2) or a partial block (0 -> outcome 1).
inline int dodge_roll(int def_strength, int att_strength, int def_stance, Rng &rng) {
    int v = (def_strength - att_strength) / 3 + 10;
    v = v <= 5 ? 5 : v >= 30 ? 30 : v;
    if (def_stance == 1) v += 25;
    return rng.pct(v);
}
// 0x50BAB0: 0 full hit, 1 partial block, 2 dodge. An active guard timer gives 1 with no roll.
// deviation: the person-ID pair rule (three ids at 0x8365B0: pct(50) -> outcome 1) is left out.
inline int hit_outcome(int p, int att_stance, int def_stance, int def_guard, int att_strength, int def_strength, Rng &rng) {
    if (def_guard > 0) return 1;
    int v = rng.rand(10) + ((100 - kStance[def_stance][3]) * kStance[att_stance][1] / 80) * p * 2 / 100;
    v = v < 11 ? 10 : v > 98 ? 99 : v;
    if (rng.pct(v)) return 0;
    return dodge_roll(def_strength, att_strength, def_stance, rng) ? 2 : 1;
}
// 0x509F20: 투지 gained from an input amount. receiving = the side that was attacked (kind 0), else the attacker (kind 1).
// deviation: the difficulty / player factors (x6/5, x4/5) and the item bit 2 (x3/2) are left out.
constexpr int morale_gain(int stance, bool receiving, int amount, int hp) {
    if (amount <= 0) return 0;
    if (receiving && (stance == 1 || stance == 2) && amount < 5) amount = 5;
    else if (amount < 3) amount = 3;
    int v = kStance[stance][7] * amount / 7;
    if (receiving) v = v * 5 / 4;
    if (hp < 30) v *= 2;
    else if (hp < 50) v = v * 3 / 2;
    return imax(1, v);
}
// 0x50A2B0: injury chance of specials 4 / 5 (P * P / 50, 1..90).
// deviation: the difficulty factors, the person-ID cases and the defender's skill bit 0x20 (chance 0) are left out.
constexpr int injury_chance(int p) { return p * p / 50 < 2 ? 1 : imin(p * p / 50, 90); }
// 0x5070C0: hit events a special makes (1 for 0 and 4..7, 0 for the buffs and the retreat).
constexpr int special_events(int action) { return (action == 0 || (action >= 4 && action <= 7)) ? 1 : 0; }

// What 0x508F80 reads for one bench fighter (the candidate). [a] = toward the ally in slot a (the side's current fighter),
// [e] = toward the enemy in slot e. The caller maps San14 relations; see ENGINE.md for the San11 fields.
struct JoinRel {
    unsigned char sworn_or_spouse[3] = {};   // 0x488CC0 (+0x64 same sworn group) or 0x488C80 (+0x60 spouse id) with ally a
    unsigned char hates_enemy[3] = {};       // 0x488ED0: enemy e is in the candidate's +0x80 list (혐오)
    unsigned char hates_ally[3] = {};        // 0x488ED0: ally a is in the candidate's +0x80 list
    unsigned char hated_ally_gate[3] = {};   // ally a has +0xA0 == 0 (0x489120), a valid vfunc +0x40 value, equal to the candidate's
    unsigned char likes_or_kin[3] = {};      // 0x488E00 (+0x6C list, 친애) or 0x48C0B0 (+0x54 same blood) with ally a
    unsigned char same_e4[3] = {};           // person +0xE4 equal with ally a (meaning not identified)
    unsigned char affinity_dist[3] = {};     // 0x48A450: 상성 distance on the 150 circle, 0..75, to ally a
    unsigned char loyalty_ac = 0;            // candidate byte +0xAC (chance = value >> 2 in the hated-ally branch)
};
struct JoinRule { bool possible; int min_hap, chance; };
// 0x508F80 branch order: who may step in for the current fighter, from which 합 count, with what chance.
constexpr JoinRule join_rule(bool sworn_or_spouse, bool hates_enemy, bool hates_ally, bool hated_ally_gate, int loyalty_ac,
                             bool likes_or_kin, bool same_e4, int affinity_dist) {
    if (sworn_or_spouse) return {true, 3, 80};
    if (hates_enemy) return {true, 4, 60};
    if (hates_ally) return hated_ally_gate ? JoinRule{true, 4, loyalty_ac >> 2} : JoinRule{false, 0, 0};
    if (likes_or_kin) return {true, 6, 50};
    const int v = (75 - affinity_dist) / 2;
    return same_e4 ? JoinRule{true, 6, v + 10} : JoinRule{true, 6, imax(1, v)};
}

// ---------------------------------------------------------------- state
struct Fighter {
    int id = 0;             // opaque (the scene's officer id)
    int str = 70;           // 무력 as San14 reports it at the start (start injury included)
    int hp = 100;           // 0..100
    int injury = 0;         // 0..3, start level
    int personality = 0;    // San11 +0xFC: 0..3 -> strategy bundle 1..4, join HP gate 80/70/60/50
    int state = 2;          // 참가 상태: 0 fighting, 1 fought and waiting, 2 not entered yet. start() keeps the caller's states when
                            // exactly one slot of the side is 0; otherwise slot 0 fights and the rest have not entered.
    bool a0_zero = false;   // San11 person +0xA0 == 0 (switch rule kind 34)
    bool lubu_bundle = false;   // San11 gave person 0x294 its own strategy bundle 0; off unless the scene wants it
    JoinRel rel;
    int injury_start = 0;   // set by start()
    int power = 0;          // deviation (scene, local301): San14 duel trait bonus in percent on this fighter's regular hits
                            // (374440: effect 0x1E value + the 0x1F age step), 0 = San11
};
struct Side {
    Fighter f[3];
    int count = 1;                      // 1..3, slot 0 = the representative
    int active = 0;
    int morale = 0;                     // 투지 0..300, shared by the side (may be preset before start())
    int stance = 2;                     // shared by the side (0x506EE0 writes every slot)
    int join_timer = 0, switch_wait = 0, guard = 0, charge = 0;
    int buff[3] = {};                   // 0 attack, 1 defence, 2 never set by any action; -1 = until a swap
    int ai_opp = 0;                     // AI context +0x14: the opponent slot this side's AI last saw (0x4FB2A0)
    int swaps = 0;                      // deviation (scene, local305): switches this side made (commanded or AI; a join is not one)
    int read[6] = {};                   // deviation (Config::rps): the opponent's past actions as this side's AI remembers them
                                        // (x3/4 a 합, +4 for the action seen); never the current 합's command
};
struct Config {
    // deviation: scale of non-special HP damage. The request started from 1/3; the fixture's simulation (ENGINE.md) shows only
    // ~12% of equal duels end by KO inside 30 합 at 1/3 (42% at 1/2, 77% at 2/3), so 2/3 is the value in use.
    int dmg_num = 2, dmg_den = 3;
    int round_cap = 30;                 // deviation: 합 cap
    int round_ext = 0;                  // deviation (scene, local312, user 「낮은 확률로 … 최대 35합까지」): 합 added once when the cap
    int round_ext_pct = 0;              // is reached with both fighters standing, at round_ext_pct % (one rng roll then); 0 = none
    int hit_limit = 50;                 // San11 0x8B0810: landed-hit limit checked at 0x50AAA0
    int force_stance[2] = {-1, -1};     // simulation aid: a CmdAi side keeps this stance (0x4FC3B0 is not called)
    bool drop_swap_on_join = false;     // deviation (scene, user 2026-11-22): a swap command in a 합 where its side just had a join is dropped
    int join_cut_den = 0;               // deviation (scene, local303): a join's 무력-gap HP cut, gap / join_cut_den rounded up (join_cut);
                                        // 0 = San11 (no cut)
    int swap_limit = 0;                 // deviation (scene, local305, user 「교체는 1회로 제한하자」): switches per side, commanded or AI
                                        // (Side::swaps); a join is not one, a dropped or impossible switch spends nothing; 0 = San11
    bool retreat = false;               // deviation (scene, local306, user 「퇴각 … 삼11 코드로 확인해서」, 「1B 2A 3A 4A」): action 3 has
                                        // its slot (CmdRetreat, the AI's kind 15), San11's 투지 100; the end HP goes through retreat_end
    bool rps = false;                   // deviation (scene, user 2026-12-11): the regular exchange is the six-action rps exchange
                                        // (rps_play); stances stay at 2 and only specials read them; false = San11
};
struct Duel {
    Side side[2];
    Rng rng;
    Config cfg;
    int hap = 0;                        // San11 parent +0x10: hits that were not dodged (0x508190), NOT the 합 number
    int round = 0;                      // 합 (cycles) played
    bool finished = false;
    int winner = -1;                    // 0 / 1 = side, 2 = draw
    int end_reason = EndNone;
    bool extended = false;              // deviation (local312): the cap's one extension roll was made (cfg.round_ext)
    int swap_pick[2] = {-1, -1};        // deviation (scene, local301): the slot a CmdSwap of the next step() asks for (-1 = the
                                        // engine's pick); step() clears it
};
struct SideResult {
    int damage = 0;             // HP damage dealt this 합 (after the scale)
    int code = CodeNormal;      // San14 round code
    int special = -1;           // San11 action used (0, 1, 2, 4, 5), -1 none
    bool special_failed = false;    // commanded a special without enough 투지: no attack, nothing spent
    bool special_preempted = false; // commanded a legal special but the other side's ran this 합 (nothing spent)
    bool special_guarded = false;   // deviation (cfg.rps): this side played 수비 against the other side's special (half damage)
    int special_foe_act = -1;       // deviation (cfg.rps, local624): the action this side had picked when the other side's special ran
    int special_drain = 0;          // deviation (cfg.rps, local623): 투지 the other side's 급소 took from this side
    int swap_out = -1, swap_in = -1;    // commanded / AI switch
    int join_in = -1;           // auto-join: the slot that came in
    int join_cut = 0;           // HP this side's fighting slot lost to a join's 무력 gap (cfg.join_cut_den), before any switch
    int retreat_cut = 0;        // HP this side's retreating fighter gave up for San14's end-HP verdict (retreat_end; shown as the
                                // other side's damage)
    int move = -1;              // regular exchange move of the attacking side (0..7), -1 if it did not attack (rps: always -1)
    int act = -1;               // deviation (Config::rps): the action this side played in the regular exchange (Act), -1 none
    bool crit = false;          // deviation (Config::rps): this side's hit was a critical (x3/2, code 1)
    int cell[2] = {CellNone, CellNone};     // deviation (two cells): the cell this side played in cell 1 / 2 (Cell), CellNone = not played
    int cell_damage[2] = {0, 0};            // HP this side took off the other in each cell
    bool cell_won[2] = {false, false};      // that hit landed on an open cell (strength, trait power, criticals applied)
    bool cut = false, dodged = false;       // this side's 강공 was cut / its 회피 avoided a 공격
    int hits = 0, landed = 0;   // hits thrown / not dodged
    bool injured = false;       // this side's fighter took an injury level
    int hp = 0, morale = 0, stance = 0, active = 0;     // after the 합
};
struct RoundResult {
    SideResult side[2];
    int round = 0;
    bool finished = false;
    bool extended = false;      // deviation (local312): this 합 reached the cap and the roll added cfg.round_ext 합 (cfg.round_cap grew)
    int winner = -1;
    int end_reason = EndNone;
};

// ---------------------------------------------------------------- accessors
inline Fighter &current(Duel &d, int s) { return d.side[s].f[d.side[s].active]; }
inline const Fighter &current(const Duel &d, int s) { return d.side[s].f[d.side[s].active]; }
// The opponent fighter side s's AI looks at. San11's AI context caches the opponent's slot (+0x14) and 0x4FB2A0 refreshes it
// only at the start (0x4FB910) and when side s ITSELF swaps (0x509B20): after the other side swaps or brings someone in, this
// side's AI keeps judging the fighter that left (his HP, score, strength) until its own next swap. Kept as in San11.
inline const Fighter &seen(const Duel &d, int s) { return d.side[1 - s].f[d.side[s].ai_opp]; }
inline int eff(const Duel &d, int s, int slot) {
    const Fighter &f = d.side[s].f[slot];
    return effective_strength(f.str, f.injury_start, f.injury);
}
inline int eff(const Duel &d, int s) { return eff(d, s, d.side[s].active); }
// 0x507040: advantage of side s's fighter over the other side's.
inline int adv(const Duel &d, int s) { return duel_advantage(eff(d, s), eff(d, 1 - s)); }
// 0x50D0F0.
inline bool buff_on(const Duel &d, int s, int i) { return d.side[s].buff[i] > 0 || d.side[s].buff[i] == -1; }
inline bool any_buff(const Duel &d, int s) { return buff_on(d, s, 0) || buff_on(d, s, 1) || buff_on(d, s, 2); }
// 0x5083E0: action slot, 투지 cost, and the 합-count gate of action 7.
inline bool legal(const Duel &d, int s, int action) {
    if (action < 0 || action > 7 || !(kSlotEnabled[action] || (action == 3 && d.cfg.retreat))) return false;
    // deviation (cfg.rps, user 2026-12-17 「필살은 필살기 , 급소 두개 남기고」): only 필살기 (0), 급소 (4) and 퇴각 (3) for both sides
    if (d.cfg.rps && action != 0 && action != 4 && action != 3) return false;
    if (d.side[s].morale < kCost[action]) return false;
    return action != 7 || d.hap > 14;
}
inline bool any_legal(const Duel &d, int s) {
    for (int a = 0; a < 8; ++a) if (legal(d, s, a)) return true;
    return false;
}
inline int score(const Duel &d, int s, int slot) { return candidate_score(d.side[s].f[slot].hp, eff(d, s, slot)); }
// 0x4FBA70: best slot over EVERY roster slot (fighting, waiting or not entered); ties keep the earlier slot.
inline int best(const Duel &d, int s) {
    int top = 0, pick = -1;
    for (int i = 0; i < d.side[s].count; ++i) {
        const int v = score(d, s, i);
        if (v > top) { top = v; pick = i; }
    }
    return pick;
}
// 0x4FB3F0: strategy bundle of the current fighter.
inline int bundle(const Duel &d, int s) {
    const Fighter &f = current(d, s);
    return f.lubu_bundle ? 0 : (f.personality >= 0 && f.personality <= 3) ? f.personality + 1 : 1;
}

// ---------------------------------------------------------------- relay
// 0x509B20 / 0x50D120: swap the fighting slot. HP, injury and 투지 stay; buffs, charge and guard clear; both waits redraw.
inline void swap_in(Duel &d, int s, int slot) {
    Side &sd = d.side[s];
    sd.f[sd.active].state = 1;
    sd.f[slot].state = 0;
    sd.active = slot;
    sd.buff[0] = sd.buff[1] = sd.buff[2] = 0;
    sd.charge = 0;
    sd.join_timer = 4 + d.rng.rand(3);
    sd.switch_wait = 4 + d.rng.rand(3);
    sd.guard = 0;
    sd.ai_opp = d.side[1 - s].active;         // 0x4FB2A0, the swapping side's context only
}
// 0x506EE0: a stance change clears the charge counter.
inline void set_stance(Duel &d, int s, int stance) {
    if (d.side[s].stance != stance) d.side[s].charge = 0;
    d.side[s].stance = stance;
}
// CmdSwap target: the waiting (state 1) fighter with the most HP, earlier slot on ties; -1 if none.
inline int manual_swap_target(const Duel &d, int s) {
    const Side &sd = d.side[s];
    int pick = -1;
    for (int i = 0; i < sd.count; ++i)
        if (i != sd.active && sd.f[i].state == 1 && sd.f[i].hp > 0 && (pick < 0 || sd.f[i].hp > sd.f[pick].hp)) pick = i;
    return pick;
}
// deviation (scene, local301, user 「교대하는 무장을 선택할 수 있었으면」): the slot the player chose when it can come in now (waiting,
// HP left, not the fighter), else the engine's own pick.
inline int swap_target(const Duel &d, int s, int want) {
    const Side &sd = d.side[s];
    if (want >= 0 && want < sd.count && want != sd.active && sd.f[want].state == 1 && sd.f[want].hp > 0) return want;
    return manual_swap_target(d, s);
}

// deviation (scene, local305): side s may still switch (cfg.swap_limit 0 = no limit).
inline bool swap_left(const Duel &d, int s) { return d.cfg.swap_limit <= 0 || d.side[s].swaps < d.cfg.swap_limit; }

// ---------------------------------------------------------------- AI (tables at 0x8AFA30; every row rolls its own pct)
// 0x4FBC10: switch to the best slot. Needs another slot that already fought; wait W blocks unless HP <= 20 and W <= 2.
inline int ai_switch(Duel &d, int s) {
    const Side &sd = d.side[s];
    const int o = 1 - s;
    bool other = false;
    for (int i = 0; i < sd.count; ++i) if (i != sd.active && (sd.f[i].state == 0 || sd.f[i].state == 1)) other = true;
    if (!other) return -1;
    const int hp = current(d, s).hp;
    if ((hp > 20 || sd.switch_wait > 2) && sd.switch_wait > 0) return -1;
    const int candidate = best(d, s);
    if (candidate < 0) return -1;
    for (const StrategyRow *r = strategy(bundle(d, s), 3); r->kind != 39; ++r) {
        int p = r->chance;
        if (hp < 31) p = p * imin(30, 45 - hp) / 15;
        if (!d.rng.pct(imin(p, 100))) continue;
        if (hp > 32 && any_buff(d, s)) return -1;
        if ((r->kind == 33 && hp <= r->x) || (r->kind == 34 && current(d, s).a0_zero) ||
            (r->kind == 35 && eff(d, o, sd.ai_opp) - eff(d, s) > r->x) || (r->kind == 36 && candidate != sd.active)) return candidate;
        if (r->kind == 37 && sd.guard > 0) return -1;
        // kind 38 has no case in the EXE: the roll is spent and the next row follows.
    }
    return -1;
}
// 0x4FB6A0: does the AI want a special this 합.
inline int ai_trigger(Duel &d, int s) {
    const Side &sd = d.side[s];
    const int o = 1 - s;
    if (!any_legal(d, s)) return 0;
    for (const StrategyRow *r = strategy(bundle(d, s), 0); r->kind != 39; ++r) {
        if (!d.rng.pct(r->chance)) continue;
        if (r->kind == 8) return 0;
        if ((r->kind == 0 && current(d, s).hp <= r->x) || (r->kind == 1 && sd.morale >= r->x) ||
            (r->kind == 2 && seen(d, s).hp <= r->x) ||
            (r->kind == 3 && (legal(d, s, 6) || legal(d, s, 5)) && any_buff(d, o)) || (r->kind == 4 && legal(d, s, 4)) ||
            (r->kind == 5 && legal(d, s, 1) && !buff_on(d, s, 0)) || (r->kind == 6 && legal(d, s, 2) && !buff_on(d, s, 1)) ||
            r->kind == 7) return 1;
    }
    return 0;
}
// 0x4FBAE0: weighted pick among the legal specials (0:20 1:3 2:3 4:20 5:60 6:20 7:20; an active buff drops its action).
inline int ai_weighted(Duel &d, int s) {
    int cumulative[8] = {}, total = 0;
    for (int a = 0; a < 8; ++a) {
        if (!legal(d, s, a) || a == 3) continue;
        if ((a == 1 || a == 2) && buff_on(d, s, a - 1)) continue;
        total += (a == 1 || a == 2) ? 3 : a == 5 ? 60 : 20;
        cumulative[a] = total;
    }
    const int pick = d.rng.rand(total);
    for (int a = 0; a < 8; ++a) if (pick < cumulative[a]) return a;
    return -1;
}
// 0x4FBFF0: which special. Kind 12 passes a literal -1 in the EXE (never selectable). Kind 15 (retreat) still runs 0x4FBC10
// for its rolls, but action 3 is never legal here unless Config::retreat (deviation), so the row falls through.
// deviation (scene, local306 with Config::swap_limit): a side out of switches counts as having no switch target for kind 15.
inline int ai_special(Duel &d, int s) {
    if (!any_legal(d, s)) return -1;
    for (const StrategyRow *r = strategy(bundle(d, s), 1); r->kind != 39; ++r) {
        if (!d.rng.pct(r->chance)) continue;
        int action = -1;
        switch (r->kind) {
        case 9: action = 7; break;
        case 10: action = 6; break;
        case 11: action = 4; break;
        case 13: action = (legal(d, s, 1) && !buff_on(d, s, 0)) ? 1 : -1; break;
        case 14: action = (legal(d, s, 2) && !buff_on(d, s, 1)) ? 2 : -1; break;
        case 15:
            if (current(d, s).hp <= r->x && !(seen(d, s).hp <= r->x + 10)) {
                const int t = ai_switch(d, s);
                if (t < 0 || t > 3 || t == d.side[s].active || !swap_left(d, s)) action = 3;
            }
            break;
        case 16: action = ai_weighted(d, s); break;
        default: break;
        }
        if (action >= 0 && action < 8 && legal(d, s, action)) return action;
    }
    return -1;
}
// 0x4FC3B0: stance, -1 = keep. Kind 24 reads the landed-hit counter (parent +0x10), kind 32 the charge counter (+0x10C).
inline int ai_stance(Duel &d, int s) {
    const Side &sd = d.side[s];
    const int o = 1 - s, b0 = best(d, s), b1 = best(d, o);
    if (b0 < 0 || b1 < 0) return -1;
    const int hp = current(d, s).hp, ohp = seen(d, s).hp, oa = sd.ai_opp;
    for (const StrategyRow *r = strategy(bundle(d, s), 2); r->kind != 39; ++r) {
        if (!d.rng.pct(r->chance)) continue;
        const int k = r->kind, x = r->x;
        if (k == 17 || (k == 18 && hp >= x) || (k == 19 && hp * 2 <= ohp) || (k == 20 && ohp <= x) || (k == 21 && b1 != oa) ||
            (k == 22 && sd.guard > 0)) return 0;
        if ((k == 23 && b0 != sd.active) || (k == 24 && d.hap >= x)) return 1;
        if ((k == 25 && hp >= x) || (k == 26 && score(d, o, oa) >= score(d, s, sd.active)) || (k == 27 && b0 != sd.active) ||
            (k == 28 && b1 != oa) || (k == 29 && !buff_on(d, s, 0)) || (k == 30 && !buff_on(d, s, 1))) return 2;
        if (k == 31) return 3;
        if (k == 32 && sd.charge >= x) return -1;
    }
    return -1;
}
// deviation (scene, local303, user 「무장이 난입할때도 적용해주면 안되나? 교대할때는 적용X」; cfg.join_cut_den): after a 합's joins the
// weaker of the two fighting slots — a joiner against the fighter it meets, or the two joiners — loses the 무력 gap / join_cut_den
// (rounded up) in HP, at least 1 HP left: the scene's first-pair entry cut (duel_manual_script.h entry_cut) for every pair a join
// makes. A switch (command or AI) never cuts.
inline void join_cut(Duel &d, RoundResult &res) {
    if (d.cfg.join_cut_den <= 0 || (res.side[0].join_in < 0 && res.side[1].join_in < 0)) return;
    const int a = current(d, 0).str, b = current(d, 1).str;
    if (a == b) return;
    const int w = a < b ? 0 : 1, gap = a < b ? b - a : a - b;
    Fighter &f = current(d, w);
    if (f.hp <= 1) return;
    const int cut = (gap + d.cfg.join_cut_den - 1) / d.cfg.join_cut_den, v = f.hp - cut < 1 ? 1 : f.hp - cut;
    res.side[w].join_cut = f.hp - v;
    f.hp = v;
}
// 0x50B970 + 0x508F10 + 0x508F80: a fighter that has not entered yet steps in. The FIRST slot that passes, not the best.
inline int auto_join(Duel &d, int s) {
    const Side &sd = d.side[s];
    const int o = 1 - s;
    bool bench = false;
    for (int i = 0; i < sd.count; ++i) if (i != sd.active && sd.f[i].state == 2) bench = true;
    if (!bench || sd.join_timer > 0) return -1;
    if (current(d, s).hp > 32 && any_buff(d, s)) return -1;
    if (sd.guard > 0) return -1;
    const int a = sd.active, e = d.side[o].active;
    for (int i = 0; i < sd.count; ++i) {
        const Fighter &f = sd.f[i];
        if (f.state != 2) continue;
        if (f.hp < kJoinHp[(f.personality >= 0 && f.personality <= 2) ? f.personality : 3]) continue;
        const JoinRel &r = f.rel;
        const JoinRule rule = join_rule(r.sworn_or_spouse[a] != 0, r.hates_enemy[e] != 0, r.hates_ally[a] != 0,
                                        r.hated_ally_gate[a] != 0, r.loyalty_ac, r.likes_or_kin[a] != 0, r.same_e4[a] != 0,
                                        r.affinity_dist[a]);
        // deviation (cfg.rps, local623, user 「난입을 20합넘게 안해버리네」): 0x508F80 counts landed hits (d.hap); an rps 합 of 수비 /
        // 반격 lands none, so a run of them held every join back. The 합 count opens the gate as well.
        if (!rule.possible || (d.cfg.rps ? imax(d.hap, d.round) : d.hap) < rule.min_hap) continue;
        if (d.rng.pct(rule.chance)) return i;
    }
    return -1;
}

// ---------------------------------------------------------------- cycle pieces
// 0x507EE0: end-of-cycle timers. The charge counter grows by 1 and is held at 0 while the guard timer runs.
inline void tick(Duel &d) {
    for (Side &sd : d.side) {
        ++sd.charge;
        if (sd.join_timer > 0) --sd.join_timer;
        if (sd.switch_wait > 0) --sd.switch_wait;
        if (sd.guard > 0) { --sd.guard; sd.charge = 0; }
        for (int &b : sd.buff) if (b > 0) --b;
    }
}
// deviation: non-special HP damage is cut to dmg_num / dmg_den of the San11 value, never below 1 when San11 dealt damage.
inline int scaled(const Duel &d, int damage) { return damage <= 0 ? 0 : imax(1, damage * d.cfg.dmg_num / d.cfg.dmg_den); }
// deviation (scene, local301): the attacker's San14 duel trait bonus (Fighter::power, percent) on a regular hit's San11 damage,
// before the scale (374440 raises the round damage base by the same share). Specials keep their San11 damage.
inline int boosted(const Duel &d, int a, int damage) {
    const int p = d.side[a].f[d.side[a].active].power;
    return damage > 0 && p > 0 ? damage + damage * p / 100 : damage;
}
// 0x50D220: HP stays in 0..100. Returns the HP actually lost.
inline int hurt(Duel &d, int s, int amount) {
    Fighter &f = current(d, s);
    const int before = f.hp;
    f.hp = imax(0, imin(100, f.hp - amount));
    return before - f.hp;
}
// 0x50D2A0: 투지 stays in 0..300.
inline void add_morale(Duel &d, int s, int amount) { d.side[s].morale = imax(0, imin(300, d.side[s].morale + amount)); }

struct Exchange { int move = -1, count = 0, outcome[4] = {}; };
struct HitEvent { int damage, attacker_gain, defender_gain, flag; };
// 0x509480 + 0x50BFA0 once the attacker is known: the move, then every hit outcome (all rolled before any damage).
inline Exchange roll_exchange(Duel &d, int a) {
    Side &sa = d.side[a];
    const Side &sd = d.side[1 - a];
    Exchange x;
    x.move = choose_move(sa.stance, sa.charge, sa.guard, d.rng, buff_on(d, a, 2));
    x.count = x.move == 5 ? 3 + d.rng.rand(2) : 1;
    const int p = adv(d, a);
    for (int i = 0; i < x.count; ++i) x.outcome[i] = hit_outcome(p, sa.stance, sd.stance, sd.guard, eff(d, a), eff(d, 1 - a), d.rng);
    return x;
}
// 0x50C080: one hit's San11 HP damage, both 투지 gains (from the pre-exchange HP) and the landed flag fed to 0x508190.
inline HitEvent exchange_event(const Duel &d, int a, int move, int outcome) {
    const int o = 1 - a;
    const Side &sa = d.side[a], &sd = d.side[o];
    const Regular r = regular_resolve(regular_base(adv(d, a), sa.stance), move, outcome, buff_on(d, a, 0), buff_on(d, o, 1),
                                      sd.stance, sd.guard);
    HitEvent e{r.damage, morale_gain(sa.stance, false, r.attacker_input, current(d, a).hp),
               morale_gain(sd.stance, true, r.defender_input, current(d, o).hp), (move == 6 || move == 7) ? 0 : (outcome != 2 ? 1 : 0)};
    if (move == 7) e.attacker_gain = 100;
    return e;
}
inline void run_exchange(Duel &d, int a, RoundResult &res) {
    const int o = 1 - a;
    const Exchange x = roll_exchange(d, a);
    HitEvent ev[4] = {};
    for (int i = 0; i < x.count; ++i) ev[i] = exchange_event(d, a, x.move, x.outcome[i]);
    res.side[a].move = x.move;
    res.side[a].hits = x.count;
    for (int i = 0; i < x.count; ++i) {
        d.hap += ev[i].flag;
        res.side[a].landed += ev[i].flag;
        res.side[a].damage += hurt(d, o, scaled(d, boosted(d, a, ev[i].damage)));
        add_morale(d, a, ev[i].attacker_gain);
        add_morale(d, o, ev[i].defender_gain);
    }
}
// ---- rps exchange (deviation, Config::rps; rps_play) ----
// The AI's pick for side s (five actions), from what it remembers (Side::read) and never from this 합's other command: with 40 % (55 % for 냉정)
// the best answer to the opponent's remembered mix blended with the base mix, else the base mix bent by personality (San11 +0xFC:
// 0 소심 more 수비 / 회피반격, 2 대담 and 3 저돌 more attacks) and by HP (at 30 or less more 수비). One or two rng rolls.
inline int rps_ai_pick(Duel &d, int s) {
    const Side &sd = d.side[s];
    const Fighter &f = current(d, s);
    int read_total = 0;
    for (int v : sd.read) read_total += v;
    const int smart = f.personality == 1 ? 55 : 40;
    if (read_total >= 8 && d.rng.pct(smart)) {
        long long best = -1000000000LL;
        int pick = ActGuard;
        for (int a = 0; a < ActCount; ++a) {
            long long ev = 0;
            for (int b = 0; b < ActCount; ++b) {
                const long long w = static_cast<long long>(kRpsMix[b]) * read_total + static_cast<long long>(sd.read[b]) * 100;
                ev += w * ((rps_deal(a, b) - rps_deal(b, a)) * 100 + (rps_gain(a, b) - rps_gain(b, a)) * 22);
            }
            if (ev > best) { best = ev; pick = a; }
        }
        return pick;
    }
    int w[ActCount];
    for (int a = 0; a < ActCount; ++a) w[a] = kRpsMix[a];
    if (f.personality == 0) { w[ActGuard] += 8; w[ActEvade] += 4; w[ActHeavy] -= 4; }
    else if (f.personality == 2) { w[ActQuick] += 5; w[ActHeavy] += 4; w[ActFocus] += 3; }
    else if (f.personality == 3) { w[ActQuick] += 6; w[ActHeavy] += 8; w[ActGuard] -= 8; }
    if (f.hp <= 30) { w[ActGuard] += 10; w[ActFocus] -= 6; }
    int total = 0;
    for (int &v : w) { v = imax(1, v); total += v; }
    int r = d.rng.rand(total);
    for (int a = 0; a < ActCount; ++a) { if (r < w[a]) return a; r -= w[a]; }
    return ActGuard;
}
// Both sides' actions are known (act[s]); damage, 투지, crits and the codes of the 합. A side without an action of its own this 합
// (a commanded switch, a failed special) plays 수비. A mutual trade that would leave a fighter at 0 lands only one hit (side s with
// the strength weighting's chance), so a KO never comes from both rows in the same round of the block.
inline void run_rps(Duel &d, const int act[2], RoundResult &res) {
    const RpsPlay play = rps_play(act[0], act[1]);
    int gain[2] = {0, 0};
    bool crit[2] = {false, false};
    for (int s = 0; s < 2; ++s) { res.side[s].act = act[s]; res.side[s].cut = play.cut[s]; res.side[s].dodged = play.dodged[s]; }
    for (int k = 0; k < 2; ++k) {
        const RpsCell &c = play.c[k];
        int dmg[2] = {0, 0};
        bool cr[2] = {false, false};
        for (int s = 0; s < 2; ++s) {
            const int o = 1 - s;
            res.side[s].cell[k] = c.kind[s];
            gain[s] += c.gain[s];
            if (c.deal[s] <= 0) continue;
            int v = rps_scale(c.deal[s], c.won[s] ? rps_edge(adv(d, s)) : rps_soft(adv(d, s)));
            if (buff_on(d, s, 0)) v = v * 5 / 4;
            if (buff_on(d, o, 1)) v = v * 3 / 4;
            if (c.won[s]) {
                v = boosted(d, s, v);
                if (d.rng.pct(rps_crit_chance(adv(d, s), d.side[s].morale))) { v = v * 3 / 2; cr[s] = true; }
            }
            if (d.side[o].guard > 0) v = imax(1, v / 2);             // a 견수 timer halves what lands
            dmg[s] = imax(1, v);
        }
        if (dmg[0] > 0 && dmg[1] > 0 && (dmg[0] >= current(d, 1).hp || dmg[1] >= current(d, 0).hp)) {
            const int lander = d.rng.pct(adv(d, 0)) ? 0 : 1;
            dmg[1 - lander] = 0; cr[1 - lander] = false;
        }
        for (int s = 0; s < 2; ++s) {
            if (dmg[s] <= 0) continue;
            const int lost = hurt(d, 1 - s, dmg[s]);
            res.side[s].damage += lost;
            res.side[s].cell_damage[k] = lost;
            res.side[s].cell_won[k] = c.won[s];
            res.side[s].hits = res.side[s].landed = 1;
            ++d.hap;
            if (cr[s] && lost > 0) crit[s] = true;
        }
        if (current(d, 0).hp <= 0 || current(d, 1).hp <= 0) break;   // the 합 ends where a fighter falls
    }
    for (int s = 0; s < 2; ++s) {
        res.side[s].crit = crit[s];
        add_morale(d, s, gain[s] + (crit[s] ? 20 : 0));
    }
    // codes: only the original's pairs (a 2 or 3 on one side = the other dealt 0)
    SideResult &r0 = res.side[0], &r1 = res.side[1];
    r0.code = r1.code = CodeNormal;
    if (r0.damage > 0 && r1.damage > 0) return;                  // a trade: both swing
    if (r0.damage == 0 && r1.damage == 0) {
        // nobody landed: the side playing 수비 / 회피반격 shows the stop, else the side that did not attack, else side 1
        auto defensive = [](int a) { return a == ActGuard || a == ActEvade; };
        auto attacking = [](int a) { return a == ActQuick || a == ActHeavy; };
        const int stop = defensive(act[1]) ? 1 : defensive(act[0]) ? 0 : attacking(act[0]) ? 1 : attacking(act[1]) ? 0 : 1;
        res.side[stop].code = CodeBlock;
        return;
    }
    SideResult &w = r0.damage > 0 ? r0 : r1;
    const int wa = r0.damage > 0 ? act[0] : act[1];
    // a critical keeps the trade scene too (user 2026-12-17 「필살기가 아닌데 필살기 모션(붕붕 돌리기) 이나왔던거같아」): the 회심 scene
    // (code 1) is the specials' alone, the critical shows as its sticker and the won cell
    if (wa == ActGuard) w.code = CodeCounter;   // 수비 pushing 강한 back: the 반격 scene
    // a 반격 whose 회피 worked stays CodeNormal (local614 game run: the 반격 scene's requests are not the ids act_pose swaps, so
    // neither fighter showed the action's motion); the trade scene carries 회피반격 26 on the winner's attack request
}
// 0x50AFA0: a special. Damage (0x508B90, not scaled) and the defender's 투지 are fixed first, then the cost, then the effect:
// 1 / 2 set the user's attack / defence buff to -1 (until a swap), 4 rolls an injury, 5 rolls an injury and clears the
// opponent's buffs. Action 0 only deals damage. Counts as one landed hit.
inline void run_special(Duel &d, int s, int action, RoundResult &res, bool guarded = false) {
    const int o = 1 - s;
    Side &sd = d.side[s];
    res.side[s].special = action;
    const bool hit = special_events(action) != 0;
    // deviation (cfg.rps, 2026-12-17): the other side played 수비 this 합 -> half of the special's damage (never cut, never dodged)
    const int full = hit ? special_damage(adv(d, s), action, buff_on(d, s, 0), buff_on(d, o, 1), d.side[o].stance) : 0;
    const int dmg = guarded && full > 0 ? imax(1, full / 2) : full;
    res.side[o].special_guarded = guarded && full > 0;
    const int gain = hit ? morale_gain(d.side[o].stance, true, dmg, current(d, o).hp) : 0;
    add_morale(d, s, -kCost[action]);
    int injured = 0;
    if (action == 1) sd.buff[0] = -1;
    else if (action == 2) sd.buff[1] = -1;
    else if (action == 4 || action == 7) injured = d.rng.pct(injury_chance(adv(d, s)));
    else if (action == 5 || action == 6) {
        if (action == 5) injured = d.rng.pct(injury_chance(adv(d, s)));
        d.side[o].buff[0] = d.side[o].buff[1] = d.side[o].buff[2] = 0;
    }
    if (!hit) return;
    ++d.hap;
    res.side[s].hits = res.side[s].landed = 1;
    res.side[s].damage = hurt(d, o, dmg);
    if (injured) {                                              // 0x508350
        Fighter &f = current(d, o);
        f.injury = imin(3, f.injury + 1);
        res.side[o].injured = true;
    }
    if (d.cfg.rps && action == 4) {                             // deviation: 급소 takes one bar (kRpsDrain) and gives none
        res.side[o].special_drain = imin(d.side[o].morale, kRpsDrain);
        add_morale(d, o, -kRpsDrain);
    }
    else add_morale(d, o, gain);
}
// San11 outcome -> San14 round code (docs/MANUAL_DUEL.md section 6). The contract: a side with code 2 or 3 implies the OTHER
// side dealt 0 this 합.
//   damage dealt by a special (0 / 4 / 5) or by 연속 공격 (move 5)      -> that side 1 (회심)
//   an attack that dealt 0 (all dodged, or stopped by the guard timer)  -> the side that stopped it 2 (막음)
//   nobody attacked (buff 1 / 2, 보호 move 6, 투지 move 7, an empty cycle, both specials failed) -> both 2
//   everything else (full or partial hits, 투지 gains, stance changes)   -> 0
//   3 (반격) is never produced.
inline void set_codes(RoundResult &res) {
    SideResult &a = res.side[0], &b = res.side[1];
    if (a.damage + b.damage == 0) {
        const bool attack0 = a.special == 0 || a.special == 4 || a.special == 5 || (a.move >= 0 && a.move <= 5);
        const bool attack1 = b.special == 0 || b.special == 4 || b.special == 5 || (b.move >= 0 && b.move <= 5);
        if (attack0) b.code = CodeBlock;
        else if (attack1) a.code = CodeBlock;
        else a.code = b.code = CodeBlock;
        return;
    }
    for (SideResult &r : res.side) if (r.damage > 0 && (r.special >= 0 || r.move == 5)) r.code = CodeCrit;
}
// San11 0x50AFA0 case 3 (the 투지 cost, no hit) then state 0x50A9D0 -> 0x507E60: a retreat ends the duel in its own cycle and the
// retreating side loses (+0x588 the other side, +0x58C the retreating one).
// deviation (scene, local306 「1B」): San14 settles a duel on the two fighters' end HP (3747A0 picks the higher one), so a retreating
// fighter with at least the other fighter's HP gives up the difference + 1, shown as the other side's parting hit (both codes 0); it
// never goes below 1 HP (no death or capture: 376540 gates on HP 0), so against a fighter at 1 HP the retreat ends in a draw.
inline void retreat_end(Duel &d, int s, RoundResult &res) {
    const int o = 1 - s;
    Fighter &f = current(d, s);
    const int other = current(d, o).hp;
    if (f.hp >= other) {
        const int want = other > 1 ? other - 1 : 1;
        if (want < f.hp) {
            res.side[s].retreat_cut = f.hp - want;
            res.side[o].damage += f.hp - want;
            res.side[o].code = res.side[s].code = CodeNormal;
            f.hp = want;
        }
    }
    d.finished = true;
    d.end_reason = EndRetreat;
    d.winner = f.hp < other ? o : 2;
}

// ---------------------------------------------------------------- public API
// Start a duel. The caller fills side[].count, side[].f[] (id, str, hp, injury, personality, a0_zero, rel), optionally
// side[].morale, f[].state and cfg. 0x50B400 per side: slot 0 fights, the others have not entered (unless the caller's states
// name exactly one fighting slot), every slot starts in stance 2 (투지 중시)
// and 0x509B20 draws the join timer and the switch wait (4 + R(3) each), side 0 first.
inline void start(Duel &d, std::uint32_t seed) {
    d.rng.state = seed;
    d.hap = 0; d.round = 0; d.finished = false; d.winner = -1; d.end_reason = EndNone; d.extended = false;   // local312: extended per duel
    for (Side &sd : d.side) {
        sd.count = imax(1, imin(3, sd.count));                  // at most 3 per side
        sd.stance = 2; sd.guard = 0; sd.charge = 0; sd.swaps = 0;
        for (int &v : sd.read) v = 0;
        sd.buff[0] = sd.buff[1] = sd.buff[2] = 0;
        sd.morale = imax(0, imin(300, sd.morale));
        int fighting = 0, slot = 0;
        bool valid = true;
        for (int i = 0; i < sd.count; ++i) {
            if (sd.f[i].state < 0 || sd.f[i].state > 2) valid = false;
            if (sd.f[i].state == 0) { ++fighting; slot = i; }
        }
        const bool keep = valid && fighting == 1;               // caller-supplied 참가 상태
        sd.active = keep ? slot : 0;
        for (int i = 0; i < 3; ++i) {
            Fighter &f = sd.f[i];
            if (!keep) f.state = i == 0 ? 0 : 2;
            f.hp = imax(0, imin(100, f.hp));
            f.injury = imax(0, imin(3, f.injury));
            f.injury_start = f.injury;
        }
        sd.join_timer = 4 + d.rng.rand(3);
        sd.switch_wait = 4 + d.rng.rand(3);
    }
    for (int s = 0; s < 2; ++s) d.side[s].ai_opp = d.side[1 - s].active;       // 0x50C420 -> 0x4FB910
}
// One 합. cmd[s]: CmdAi (-1) = the San11 AI plays the side; 0..3 stance; 4..8 specials; 9 swap; 10 retreat (Config::retreat).
inline RoundResult step(Duel &d, const int cmd[2]) {
    RoundResult res;
    const int pick[2] = {d.swap_pick[0], d.swap_pick[1]};
    d.swap_pick[0] = d.swap_pick[1] = -1;
    const auto fill = [&]() {
        for (int s = 0; s < 2; ++s) {
            res.side[s].hp = current(d, s).hp; res.side[s].morale = d.side[s].morale;
            res.side[s].stance = d.side[s].stance; res.side[s].active = d.side[s].active;
        }
        res.round = d.round; res.finished = d.finished; res.winner = d.winner; res.end_reason = d.end_reason;
    };
    if (d.finished) { fill(); return res; }
    ++d.round;
    int request[2] = {-1, -1};
    bool failed[2] = {false, false};
    for (int s = 0; s < 2; ++s) {
        const int action = command_action(cmd[s]);
        if (action < 0) continue;
        if (legal(d, s, action)) request[s] = action;
        else {
            // deviation: a 필살 command without enough 투지 fails: no attack this 합, nothing spent, the side only defends with
            // its current stance (San11's UI simply does not offer the action).
            failed[s] = true;
            res.side[s].special_failed = true;
        }
    }
    // 0x50A0A0: a manual request wins (side 0 first); otherwise each AI side rolls its trigger and pct(50) picks when both want.
    int special_side = request[0] >= 0 ? 0 : request[1] >= 0 ? 1 : -1;
    if (special_side < 0) {
        int want[2] = {0, 0};
        for (int s = 0; s < 2; ++s) if (cmd[s] == CmdAi) want[s] = ai_trigger(d, s);
        if (want[0] && want[1]) {
            if (d.rng.pct(50)) want[0] = 0;
            else want[1] = 0;
        }
        special_side = want[0] ? 0 : want[1] ? 1 : -1;
    }
    if (special_side >= 0) {
        const int s = special_side;
        if (request[1 - s] >= 0) res.side[1 - s].special_preempted = true;
        const int action = request[s] >= 0 ? request[s] : ai_special(d, s);       // 0x507D00
        bool guarded = false;
        if (d.cfg.rps && action >= 0 && action < 8 && special_events(action) != 0) {
            const int o = 1 - s, c = cmd[o];
            const int foe = act_command(c) ? c - CmdAct0 : c == CmdAi ? rps_ai_pick(d, o) : -1;
            guarded = foe == ActGuard;
            res.side[o].special_foe_act = foe;
        }
        if (action >= 0 && action < 8) run_special(d, s, action, res, guarded);    // 0x4FC790
        // else: the AI wanted a special but 0x4FBFF0 found none; the cycle ends with only the timer tick (0x50BDC0 -> 0xB).
    } else {
        // 0x50BF70 works out both join candidates first; 0x50ADD0 brings them in, side 0 then side 1.
        const int cand[2] = {auto_join(d, 0), auto_join(d, 1)};
        for (int s = 0; s < 2; ++s)
            if (cand[s] >= 0 && cand[s] != d.side[s].active) { swap_in(d, s, cand[s]); res.side[s].join_in = cand[s]; }
        join_cut(d, res);   // deviation, off unless cfg.join_cut_den
        // 0x507C00: manual stances first, then the AI sides'. deviation (cfg.rps): no stances, they stay at the start's 2.
        for (int s = 0; s < 2; ++s) if (!d.cfg.rps && cmd[s] >= CmdStance0 && cmd[s] <= CmdStance3) set_stance(d, s, cmd[s]);
        for (int s = 0; s < 2; ++s) {
            if (cmd[s] != CmdAi || d.cfg.rps) continue;
            if (d.cfg.force_stance[s] >= 0) set_stance(d, s, d.cfg.force_stance[s]);
            else {
                const int st = ai_stance(d, s);
                if (st >= 0 && st <= 3) set_stance(d, s, st);
            }
        }
        // 0x507DC0 picks the switch targets; 0x50AEF0 applies them, side 0 then side 1.
        int target[2] = {-1, -1};
        for (int s = 0; s < 2; ++s) {
            // deviation (cfg.drop_swap_on_join, user 2026-11-22 「교대」 feedback): a queued manual swap is dropped in a 합 where the side
            // just had a join, so the joiner fights this 합 instead of leaving again at once (off = the parity games' rule).
            // deviation (cfg.swap_limit, local305): a side out of switches neither switches on command nor lets its AI roll for one.
            if (cmd[s] == CmdSwap) target[s] = (d.cfg.drop_swap_on_join && res.side[s].join_in >= 0) || !swap_left(d, s) ? -1 : swap_target(d, s, pick[s]);
            else if (cmd[s] == CmdAi) target[s] = swap_left(d, s) ? ai_switch(d, s) : -1;
        }
        for (int s = 0; s < 2; ++s)
            if (target[s] >= 0 && target[s] != d.side[s].active) {
                res.side[s].swap_out = d.side[s].active;
                swap_in(d, s, target[s]);
                res.side[s].swap_in = target[s];
                ++d.side[s].swaps;
            }
        // 0x50BFA0 / 0x50C080: one side attacks.
        int attacker = -1;
        if (failed[0] && failed[1]) attacker = -1;
        else if (failed[0]) attacker = 1;                       // deviation: no 0x509240 roll, a failed side cannot attack
        else if (failed[1]) attacker = 0;
        else if (!d.cfg.rps) attacker = attacker_side(kStance[d.side[0].stance][0], kStance[d.side[1].stance][0], adv(d, 0), d.rng);
        if (d.cfg.rps) {
            // deviation (cfg.rps): both sides act at once. The AI picks after joins and switches (the look-ahead of local305 still
            // matches: nothing before them reads the player's command) and never reads the other side's command of this 합.
            int act[2] = {ActGuard, ActGuard};
            for (int s = 0; s < 2; ++s) {
                if (act_command(cmd[s])) act[s] = cmd[s] - CmdAct0;
                else if (cmd[s] == CmdAi && !failed[s]) act[s] = rps_ai_pick(d, s);
                if (res.side[s].swap_in >= 0) act[s] = ActIdle;   // a switch is the side's 합: no action, no 투지
            }
            run_rps(d, act, res);
            for (int s = 0; s < 2; ++s) {
                int *r = d.side[s].read;
                for (int k = 0; k < ActCount; ++k) r[k] = r[k] * 3 / 4;
                if (act[1 - s] < ActCount) r[act[1 - s]] += 4;
            }
        }
        else if (attacker >= 0) run_exchange(d, attacker, res);
    }
    if (res.side[0].act < 0 && res.side[1].act < 0) set_codes(res);
    // 0x508980: the fighting slot at HP 0 loses for its side; both at 0 = draw.
    // deviation: (San11's own rule, kept on purpose and listed in the contract) no automatic next fighter when the fighting slot falls.
    const bool dead0 = current(d, 0).hp <= 0, dead1 = current(d, 1).hp <= 0;
    const int retreated = res.side[0].special == 3 ? 0 : res.side[1].special == 3 ? 1 : -1;   // one side's special a cycle
    if (retreated >= 0) {
        retreat_end(d, retreated, res);
    } else if (dead0 || dead1) {
        d.finished = true; d.end_reason = EndKo;
        d.winner = dead0 && dead1 ? 2 : dead0 ? 1 : 0;
    } else {
        bool cap = d.round >= d.cfg.round_cap;
        if (cap && d.hap < d.cfg.hit_limit && d.cfg.round_ext > 0 && !d.extended) {
            // deviation (local312): the cap reached with both standing rolls once; a hit adds round_ext 합 and the duel goes on.
            d.extended = true;
            if (d.rng.rand(100) < d.cfg.round_ext_pct) { d.cfg.round_cap += d.cfg.round_ext; res.extended = true; cap = false; }
        }
        if (cap || d.hap >= d.cfg.hit_limit) {
            // deviation: at the 합 cap (and at San11's own 50 landed hits, 0x50AAA0) the higher fighting HP wins, equal = draw.
            d.finished = true; d.end_reason = cap ? EndRoundCap : EndHitLimit;
            const int a = current(d, 0).hp, b = current(d, 1).hp;
            d.winner = a > b ? 0 : b > a ? 1 : 2;
        } else {
            tick(d);
        }
    }
    fill();
    return res;
}

} // namespace duel_s11
