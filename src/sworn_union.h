// Union of sworn-sibling groups for the mediation extension (native_mediation_plus.inl sworn_union).
// local315 (docs/PERFORMANCE_EQUIVALENCE_REVIEW.md R01/O14): pure logic without game access, so the fixture runs the same code.
//   group_of(person) = the person's sworn group id (+0xBC, 0 = none); member(id) = the live person of id 1..6000 or null.
// Order kept from the earlier inline code: the given people first, then each group's members by ascending id.
// More than 8 members answers 99. The 9th member ends the count at once, so out[] is never read past its 8 slots
// (the earlier duplicate check read out[8] once 9 were counted). A group already scanned in this call is not scanned
// again: while 8 or fewer are counted, all of its members are already in out[].
// sworn1225: who counts, who may swear and who may be picked are decided here too, so the fixture runs the game's own rule.
#pragma once

namespace sworn {
constexpr unsigned kSlots = 8, kTooMany = 99, kPeople = 6000, kMost = 3;
// An officer who died keeps his number and his +0xBC, and the original's validity test (331780 -> 235B90) still answers 1 for
// him; when a death is settled (2979B0) only the others' +0xBC is put right, and nobody's when the eldest lives on. So the
// status decides: 9 = dead. 7 (not yet on stage) and 8 (undiscovered) are living brothers and count.
constexpr unsigned char kDead = 9;
constexpr bool living(bool valid, unsigned char status) { return valid && status != kDead; }
template <class T, class GroupOf, class Member>
unsigned union_of(T *people, unsigned n, T *out, GroupOf group_of, Member member) {
    unsigned count = 0;
    auto add = [&](T p) {
        if (count > kSlots) return;
        for (unsigned i = 0; i < count; ++i) if (out[i] == p) return;
        if (count < kSlots) out[count] = p;
        ++count;
    };
    for (unsigned i = 0; i < n; ++i) add(people[i]);
    for (unsigned i = 0; i < n && count <= kSlots; ++i) {
        const unsigned short g = group_of(people[i]);
        if (!g) continue;
        bool scanned = false;
        for (unsigned j = 0; j < i; ++j) scanned = scanned || group_of(people[j]) == g;
        if (scanned) continue;
        for (unsigned id = 1; id <= kPeople && count <= kSlots; ++id) {
            T p = member(id);
            if (p && group_of(p) == g) add(p);
        }
    }
    return count > kSlots ? kTooMany : count;
}
// May these 2-3 different people of one sex swear? Not when they already are one group, not when more than three living would
// belong together, not when two of different groups are related. all[] = room for kSlots.
template <class T, class GroupOf, class Member, class Related>
bool may_swear(T *people, unsigned n, T *all, GroupOf group_of, Member member, Related related) {
    if (n < 2 || n > kMost) return false;
    const unsigned short g = group_of(people[0]);
    bool same = g != 0;
    for (unsigned i = 1; i < n; ++i) same = same && group_of(people[i]) == g;
    if (same) return false;
    const unsigned count = union_of(people, n, all, group_of, member);
    if (count < 2 || count > kMost) return false;
    for (unsigned i = 0; i < count; ++i)
        for (unsigned j = i + 1; j < count; ++j) {
            const unsigned short gi = group_of(all[i]);
            if ((!gi || gi != group_of(all[j])) && related(all[i], all[j])) return false;
        }
    return true;
}
// Two who already are brothers may be picked one after the other while a third place is free (the button waits for the third).
template <class T, class GroupOf, class Member>
bool room_for_third(T a, T b, T *all, GroupOf group_of, Member member) {
    T two[2] = {a, b};
    return group_of(a) && group_of(a) == group_of(b) && union_of(two, 2u, all, group_of, member) < kMost;
}
// After the oath: the living of the chosen ones' old groups take the new number. The dead keep the old one, as they do in the
// original when the eldest dies. Answers how many followed.
template <class T, class GroupOf, class Member, class Join>
unsigned bring_along(const unsigned short *old, unsigned n, unsigned short now, T *, GroupOf group_of, Member member, Join join) {
    unsigned moved = 0;
    for (unsigned i = 0; i < n; ++i) {
        if (!old[i] || old[i] == now) continue;
        for (unsigned id = 1; id <= kPeople; ++id) {
            T p = member(id);
            if (p && group_of(p) == old[i]) { join(p, now); ++moved; }
        }
    }
    return moved;
}
}  // namespace sworn
