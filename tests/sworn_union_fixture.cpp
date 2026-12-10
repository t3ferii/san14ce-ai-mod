// local315 (docs/PERFORMANCE_EQUIVALENCE_REVIEW.md R01/O14): runs src/sworn_union.h, the code mediation_plus::sworn_union uses.
// The 8 output slots end at a no-access page, so any read past out[7] faults the fixture. 9 or more members still answer 99,
// and a group shared by several selected people is scanned once (counted through member()).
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
    VirtualFree(pages, 0, MEM_RELEASE);
    printf("{\"status\":\"sworn_union_fixture_passed\",\"checks\":%u}\n", checks);
    return 0;
}
