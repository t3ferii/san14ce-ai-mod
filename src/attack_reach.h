#pragma once
// The reach of an attack in cells (사거리), asked at the seven places of the original that make one (native_expert_links.inl range_sites; tests/ship_original_emulate.py 11
// runs them). The original says 1 + bit 0 of +A6h of the formation's row (2C9080): 2 for 안행 (3) and 누선 (13). What the mod adds:
//   안행 사거리 (숙련 설정, user 2026-11-13)          formation 3 with two cells gets three
//   사거리 of a formation (scenario editor, ships1226-16 and 24)  what stands in the place of the troop's formation attacks over three cells (service combat.reach)
// Both only lengthen a reach of two: 2C9080 answers for the formation that stands there, and one cell stays one cell.
namespace attack_reach {
constexpr int Wedge=3;
inline int cells(bool two,int number,bool wedge_three,bool three) {return !two?1:three || (number==Wedge && wedge_three)?3:2;}
}
