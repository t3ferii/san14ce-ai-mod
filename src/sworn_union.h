// Union of sworn-sibling groups for the mediation extension (native_mediation_plus.inl sworn_union).
// local315 (docs/PERFORMANCE_EQUIVALENCE_REVIEW.md R01/O14): pure logic without game access, so the fixture runs the same code.
//   group_of(person) = the person's sworn group id (+0xBC, 0 = none); member(id) = the live person of id 1..6000 or null.
// Order kept from the earlier inline code: the given people first, then each group's members by ascending id.
// More than 8 members answers 99. The 9th member ends the count at once, so out[] is never read past its 8 slots
// (the earlier duplicate check read out[8] once 9 were counted). A group already scanned in this call is not scanned
// again: while 8 or fewer are counted, all of its members are already in out[].
#pragma once

namespace sworn {
constexpr unsigned kSlots = 8, kTooMany = 99, kPeople = 6000;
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
}  // namespace sworn
