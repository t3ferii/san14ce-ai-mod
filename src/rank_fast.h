#pragma once
// [performance] rank_fast core (2026-12-03, user 「160만번 부르는 이유가 뭐야? 그거좀 해결해줘」). Pure decision code shared by
// src/native_rank_fast.inl and tests/rank_fast_fixture.cpp; no game headers.
//
// Original 97700(context, A, B) (asm read 2026-12-03, San14Library docs/orig/rules_people.md 「무장 순위 정렬 비교 97700」) is the
// comparator of the bucket insertion sort 50570 that 세력단위무장이동 (CForceCommandMoveNode 55310) runs:
//   key = 232C00(officer) / 1000 (signed truncation), dir = (context+8 == 0 && context+0xC != 0)
//   block 1 (unless context+8 != 0 && context+0xC == 0): over the officers of base *context, mA/mB = max relation grade 2A8C90
//     (1..5) of A/B with each live officer; keyA += (pow(c, mA) * dir == 0 ? -1 : +1), keyB likewise (UCOMISD: NaN -> +1)
//   block 2 (when dir is false): the same over A's location base with the opposite sign (== 0 -> +1)
//   keyA == keyB -> sums 231770(x,1,0xFFF) + 231770(x,0,0xFFF) decide, else the keys; dir ? A > B : B > A (SETG, EAX = 0/1)
// Both officers run over the same list and every grade is >= 1, so mA and mB are both 0 or both >= 1. When pow(c, 0..5) is finite
// and non-zero the two keys always get the same adjustment and the relation blocks cannot change the answer; they only cost
// 2 x officers x relation score per comparison (1.62M friend-list calls in one 조조 turn, local381). c is the double at 141357770
// (2.0 in build 1a4a447d); `constant_ok` is the install guard for it.
#include <cmath>
namespace rank_fast_core {
inline bool constant_ok(double c) {
    if(!std::isfinite(c))return false;
    const double a=std::fabs(c);
    return a>1e-40 && a<1e40;   // pow(c, 0..5) stays finite and non-zero
}
inline bool direction(int field8,int fieldC) {return field8==0 && fieldC!=0;}
// Same answer as 97700 for a constant that passes constant_ok. key(x) = 232C00(x); ability(x, i) = 231770(x, i, 0xFFF).
// Call order equals the original minus the relation blocks: key A, key B, then on a tie A1, A0, B1, B0.
template<class Officer,class Key,class Ability>
inline unsigned compare(int field8,int fieldC,Officer a,Officer b,Key key,Ability ability) {
    const bool dir=direction(field8,fieldC);
    const int ka=key(a)/1000,kb=key(b)/1000;
    if(ka!=kb)return dir?(ka>kb?1u:0u):(kb>ka?1u:0u);
    int sa=ability(a,1);sa+=ability(a,0);
    int sb=ability(b,1);sb+=ability(b,0);
    return dir?(sa>sb?1u:0u):(sb>sa?1u:0u);
}
// Reference model of the original with the relation blocks (fixture only): ma/mb per block are the max grades the loops find.
inline int adjust(double c,int m,bool dir,bool block2) {
    const double v=std::pow(c,static_cast<double>(m))*static_cast<double>(dir?1:0);
    const bool zero=!std::isnan(v) && v==0.0;
    return block2?(zero?1:-1):(zero?-1:1);
}
inline unsigned reference(int field8,int fieldC,int key_a,int key_b,int sum_a,int sum_b,double c,int ma1,int mb1,int ma2,int mb2) {
    const bool dir=direction(field8,fieldC),skip1=field8!=0 && fieldC==0,skip2=dir;
    int ka=key_a/1000,kb=key_b/1000;
    if(!skip1) {ka+=adjust(c,ma1,dir,false);kb+=adjust(c,mb1,dir,false);}
    if(!skip2) {ka+=adjust(c,ma2,dir,true);kb+=adjust(c,mb2,dir,true);}
    if(ka==kb)return dir?(sum_a>sum_b?1u:0u):(sum_b>sum_a?1u:0u);
    return dir?(ka>kb?1u:0u):(kb>ka?1u:0u);
}
}
