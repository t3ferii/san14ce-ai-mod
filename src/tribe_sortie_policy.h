#pragma once
// [combat] tribe_full_sortie (refactor1214-50, user 2026-12-16 「삼국지14pk때는 2만명 꽉채워서 출진했거든? 이민족 영토에 들어가면
// 지금도 그랬으면 좋겠어 1000명 나오는게 싫네. 지휘무장이 이민족들은 2만명이야. 세력이 이민족일때만 적용해 다른 컴퓨터군단에는
// 적용하면 안돼」). The original answer to an army near a tribe's home base is 2C4D40: (the intruder's soldiers x 150% - the tribe's own
// soldiers within 5 hexes) split over up to three armies, 1,000..20,000 each. Only the soldiers of each such army are raised here; who
// leaves, how many armies, the formation and the target stay the original's. 2C4D40 reads the base's stock again for every army and
// subtracts only its own planned number from the need, so a larger army changes no later decision but the stock.
// Bandits (force 51) leave through the same function and are not tribes: they keep the original number.
namespace tribe_sortie {
constexpr unsigned kFull = 20000;   // the original's own ceiling for this order (1A4ADFC)
constexpr unsigned kHome = 20000;   // soldiers the home base keeps
constexpr unsigned kActionArmy = 7, kTargetArmy = 27;   // command[13], command[14] of 2C4D40; a castle sortie (2607E0) has 4 / 5
// The order this rule may touch: a tribe officer sent against an army.
inline bool order(bool tribe, unsigned action, unsigned target_kind) { return tribe && action == kActionArmy && target_kind == kTargetArmy; }
// Soldiers of that army: what its commander can lead (at most 20,000) while the base keeps 20,000; never fewer than the original planned.
inline unsigned soldiers(unsigned planned, unsigned commander, unsigned home_stock) {
    unsigned full = commander < kFull ? commander : kFull;
    const unsigned spare = home_stock > kHome ? home_stock - kHome : 0;
    if (full > spare) full = spare;
    return planned > full ? planned : full;
}
}
