#pragma once
#include <stdint.h>
// Stats200 growth past 100 (native_stats200.inl modpack_extended_growth, percent shown by native_stat_exp.inl). The experience table
// has rows up to 100 only, so the need for level L = 101..200 is t100 + (L-100)*step, with t99/t100 = that ability's need in rows 99/100
// and step = t100-t99, the original's last and largest step, carried on unchanged (user 2026-12-16 「매력만 조금 성장치를 높여주고 나머진
// 원작의 최고 경험치를 그대로 이어서 200까지 성장하게 해」): 39,701 for 통솔 무력 지력 정치. 매력's own step is only 10,199, about a
// quarter of the others, so past 100 it is doubled (kCharmFactor): 20,398. Rows up to 100 stay the original's for every ability.
// The base formula and safety rules are those of the old 모음팩 v1.9 SAN14_Stats200.dll. Safety (2026-11-18): no growth past 100 when
// t99==0, t100<=t99, t100>=0xF0000000, the row step exceeds 10,000,000 (e.g. a x1000 "suppressed" table) or the need no longer fits 32 bits.
namespace statgrowth {
constexpr unsigned kCharm=4,kCharmFactor=2;
inline uint64_t threshold(unsigned next,unsigned at99,unsigned at100,unsigned ability) {
    const uint64_t step=static_cast<uint64_t>(at100>at99?at100-at99:1u)*(ability==kCharm?kCharmFactor:1u);
    return static_cast<uint64_t>(at100)+step*(next>100?next-100:0);
}
inline bool usable(unsigned at99,unsigned at100) {
    return at99!=0 && at100>at99 && at100<0xF0000000u && at100-at99<=10000000u;
}
// The experience an officer at `current` (100..200) has at least. A scenario or edited officer above 100 starts with 0 (4C7E20 reads row 0
// for a value above 100), and one who grew under an older, lower need is below it too: both would stand still until the total caught up.
// The caller stores the floor, as 4C7E20 does for values up to 100; the ability itself is never lowered.
inline unsigned floor_of(unsigned current,unsigned experience,unsigned at99,unsigned at100,unsigned ability) {
    if(!usable(at99,at100) || current<100)return experience;
    const uint64_t need=threshold(current>200?200:current,at99,at100,ability);
    return need>UINT32_MAX || need<=experience?experience:static_cast<unsigned>(need);
}
inline unsigned advance(unsigned current,unsigned experience,unsigned at99,unsigned at100,unsigned ability) {
    if(!usable(at99,at100))return current;
    while(current<200) {
        const uint64_t need=threshold(current+1,at99,at100,ability);
        if(need>UINT32_MAX || need>experience)break;
        ++current;
    }
    return current;
}
// Progress to the next point, 0..99; -1 = nothing to show (200 reached, or no growth past 100 with these rows).
inline int percent(unsigned current,unsigned experience,unsigned at99,unsigned at100,unsigned ability) {
    if(!usable(at99,at100) || current<100 || current>=200)return -1;
    const uint64_t low=threshold(current,at99,at100,ability),high=threshold(current+1,at99,at100,ability);
    if(high>UINT32_MAX)return -1;
    return experience<=low?0:experience>=high?99:static_cast<int>((experience-low)*100/(high-low));
}
}
