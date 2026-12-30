// local315 (docs/PERFORMANCE_EQUIVALENCE_REVIEW.md R01/O14): runs src/sworn_union.h, the code mediation_plus::sworn_union uses.
// The 8 output slots end at a no-access page, so any read past out[7] faults the fixture. 9 or more members still answer 99,
// and a group shared by several selected people is scanned once (counted through member()).
// sworn1225 (user 2026-12-25 「의형제 맺고 한명 죽었을때 새로의형제 맺기 가능해?」): the oath after a death. die() leaves the numbers as the
// original does (2979B0; tests/sworn_death_emulate.py runs its machine code and compares it with the same table of cases).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <initializer_list>
#include <vector>
#include "../src/sworn_union.h"
using Obj = unsigned char *;
static unsigned checks;
static void check(bool value, const char *label) {
    ++checks;
    if (!value) { fprintf(stderr, "FAILED: %s\n", label); exit(1); }
}
static unsigned char people[16][0x100];
static unsigned member_calls;
static unsigned short group_of(Obj p) { unsigned short g; memcpy(&g, p + 0xBC, 2); return g; }
static Obj member(unsigned id) { ++member_calls; return id >= 1 && id <= 16 ? people[id - 1] : nullptr; }
static void groups(std::initializer_list<unsigned short> g) {
    unsigned i = 0;
    for (unsigned short v : g) { memcpy(people[i] + 0xBC, &v, 2); ++i; }
    for (; i < 16; ++i) memset(people[i] + 0xBC, 0, 2);
}
static Obj *out;
static Obj living_member(unsigned id) {return id>=1 && id<=16 && sworn::living(people[id-1][0xE6]!=0,people[id-1][0xE6])?people[id-1]:nullptr;}
static Obj valid_member(unsigned id) {return id>=1 && id<=16 && people[id-1][0xE6]?people[id-1]:nullptr;}   // the rule until local741: 331780 only
static bool no_kin(Obj, Obj) { return false; }
static void set_group(Obj p, unsigned short g) { memcpy(p + 0xBC, &g, 2); }
// 2979B0 for the officer `who` (0-based; number = who + 1; a smaller number is the elder here).
static void die(unsigned who) {
    const unsigned short g = group_of(people[who]);
    people[who][0xE6] = 9;
    std::vector<unsigned> rest;   // the others of the group, the dead among them as well
    for (unsigned i = 0; i < 16; ++i) if (g && i != who && group_of(people[i]) == g) rest.push_back(i);
    if (rest.size() == 1) set_group(people[rest[0]], 0);
    else if (rest.size() > 1 && g == who + 1) for (unsigned i : rest) set_group(people[i], static_cast<unsigned short>(rest[0] + 1));
}
static void world(std::initializer_list<unsigned short> g) { for (unsigned i = 0; i < 16; ++i) people[i][0xE6] = 4; groups(g); }
template <class Member> static bool swear_with(Member member, std::initializer_list<unsigned> chosen) {
    Obj all[sworn::kSlots], p[3] = {};
    unsigned n = 0;
    for (unsigned c : chosen) p[n++] = people[c];
    return sworn::may_swear(p, n, all, group_of, member, no_kin);
}
static bool now_ok(std::initializer_list<unsigned> chosen) { return swear_with(living_member, chosen); }
static bool before_ok(std::initializer_list<unsigned> chosen) { return swear_with(valid_member, chosen); }
static bool pick_two(unsigned a, unsigned b) {
    Obj all[sworn::kSlots];
    return sworn::room_for_third(people[a], people[b], all, group_of, living_member);
}
// 6D2970 and what follows it: the chosen take the number of the eldest, the living of their old groups come along.
static unsigned oath(std::initializer_list<unsigned> chosen) {
    unsigned short old[3] = {}, now = 99;
    unsigned n = 0;
    for (unsigned c : chosen) { old[n++] = group_of(people[c]); if (c + 1 < now) now = static_cast<unsigned short>(c + 1); }
    for (unsigned c : chosen) set_group(people[c], now);
    return sworn::bring_along(old, 3, now, out, group_of, living_member, [](Obj p, unsigned short g) { set_group(p, g); });
}
static bool numbers(std::initializer_list<unsigned short> g) {
    unsigned i = 0;
    for (unsigned short v : g) if (group_of(people[i++]) != v) return false;
    return true;
}
static void after_a_death() {
    // people 0, 1, 2 swore (0 = the eldest); 3, 4 = free men
    world({1, 1, 1}); die(1);
    check(numbers({1, 1, 1, 0}), "the original leaves the dead one's number when the eldest lives on");
    check(!before_ok({0, 3}) && !before_ok({0, 2, 3}), "until local741 the dead one took the third place (the report)");
    check(now_ok({0, 3}) && now_ok({2, 3}) && now_ok({0, 2, 3}) && now_ok({3, 0, 2}), "a new one joins the two who are left, in any order");
    check(!now_ok({0, 3, 4}) && !now_ok({0, 2}), "two new ones would make four; the two alone already are brothers");
    check(pick_two(0, 2) && !pick_two(0, 3), "the two who are left may be picked first");
    check(oath({0, 3}) == 0 && numbers({1, 1, 1, 1}) && !now_ok({0, 4}) && !pick_two(0, 2), "the same number: nobody has to move, and the place is taken");
    world({0, 3, 3, 3}); die(2);   // the group's number is the ruler's (3), who dies
    check(numbers({0, 2, 3, 2}), "the eldest dies: the two left take the next one's number");
    check(before_ok({1, 0}) && now_ok({1, 0}), "that case worked before as well");
    check(oath({1, 0}) == 1 && numbers({1, 1, 3, 1}), "an older one joins: the unpicked brother follows, the dead one keeps his number");
    world({0, 2, 2, 2}); die(2);
    check(!before_ok({0, 1}) && now_ok({0, 1}) && oath({0, 1}) == 1 && numbers({1, 1, 2, 1}), "an older one joins after a younger one's death: brother follows, dead stays");
    world({1, 1}); die(1);
    check(numbers({0, 1}) && now_ok({0, 2}) && before_ok({0, 2}), "a pair with one dead: the one left is free again");
    check(oath({0, 2}) == 0 && numbers({1, 1, 1}) && !before_ok({0, 3}) && now_ok({0, 3}), "he swears again under the same number: a third may still join");
    world({1, 1, 1}); die(1); die(2);
    check(numbers({1, 1, 1}) && !before_ok({0, 3}) && now_ok({0, 3}) && now_ok({0, 3, 4}), "two of three dead: the last one may swear with one or two");
    world({1, 1, 1}); die(1); die(0);
    check(numbers({1, 2, 2}) && !swear_with(valid_member, {2, 3, 4}) && now_ok({2, 3}) && now_ok({2, 3, 4}), "the younger and then the eldest dead: the last one is free as well");
    for (int status : {7, 8}) {
        world({1, 1, 1}); people[1][0xE6] = static_cast<unsigned char>(status);
        check(!now_ok({0, 3}) && !now_ok({0, 2, 3}) && !pick_two(0, 2), "a brother not yet on stage or undiscovered keeps his place");
    }
    world({1, 1, 1, 4, 4}); die(1); die(4);
    check(now_ok({0, 3}) && numbers({1, 1, 1, 0, 4}), "the last one of another oath joins the two");
    world({1, 1, 1, 4, 4});  die(1);
    check(!now_ok({0, 3}) && !now_ok({0, 2, 3}), "two and two are too many");
}
static unsigned run(std::initializer_list<unsigned> chosen, std::vector<unsigned> &order) {
    Obj selected[3] = {};
    unsigned n = 0;
    for (unsigned c : chosen) selected[n++] = people[c];
    for (unsigned k = 0; k < 8; ++k) out[k] = nullptr;
    member_calls = 0;
    const unsigned r = sworn::union_of(selected, n, out, group_of, member);
    order.clear();
    for (unsigned k = 0; k < (r <= 8 ? r : 8u); ++k)
        for (unsigned i = 0; i < 16; ++i) if (out[k] == people[i]) order.push_back(i);
    return r;
}
int main() {
    unsigned char *pages = static_cast<unsigned char *>(VirtualAlloc(nullptr, 0x2000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    DWORD old = 0;
    check(pages && VirtualProtect(pages + 0x1000, 0x1000, PAGE_NOACCESS, &old), "guard page after the 8 output slots");
    out = reinterpret_cast<Obj *>(pages + 0x1000 - 8 * sizeof(Obj));
    std::vector<unsigned> order;
    groups({1, 1, 1, 1, 1, 2, 2, 2});   // 5 + 3
    check(run({0, 5}, order) == 8 && order == std::vector<unsigned>({0, 5, 1, 2, 3, 4, 6, 7}) && member_calls == 12000,
          "8 members fill the slots in the original order, one scan per group");
    groups({1, 1, 1, 1, 1, 1, 2, 2, 2});   // 6 + 3
    check(run({0, 6}, order) == 99, "9 members answer 99");
    groups({1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2});   // 6 + 6: the earlier duplicate check read out[8] here
    check(run({0, 6}, order) == 99, "12 members answer 99 without reading past the 8 slots");
    groups({1, 1, 1, 1, 1, 1, 1, 1, 1, 1});   // one group of 10, both selected in it
    check(run({0, 1}, order) == 99 && member_calls < 6000, "10 in one group answer 99 and the scan stops at the 9th");
    groups({3, 3, 3});   // both selected in one group
    check(run({0, 1}, order) == 3 && order == std::vector<unsigned>({0, 1, 2}) && member_calls == 6000,
          "a group shared by the selected people is scanned once");
    groups({3, 3, 3, 0, 4, 4});   // a shared group and another one
    check(run({0, 1, 4}, order) == 5 && order == std::vector<unsigned>({0, 1, 4, 2, 5}) && member_calls == 12000,
          "shared group once, the other group once, first-seen order kept");
    groups({5, 0, 5});   // the second selected has no group, the third shares the first one's
    check(run({0, 1, 2}, order) == 3 && order == std::vector<unsigned>({0, 1, 2}) && member_calls == 6000,
          "a group seen through an earlier person is not scanned again across a person without a group");
    groups({});
    check(run({0, 1}, order) == 2 && order == std::vector<unsigned>({0, 1}) && member_calls == 0, "no group, no scan");
    after_a_death();
    VirtualFree(pages, 0, MEM_RELEASE);
    printf("{\"status\":\"sworn_union_fixture_passed\",\"checks\":%u}\n", checks);
    return 0;
}
