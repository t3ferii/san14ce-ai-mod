#pragma once
// 2P hotseat policy (user 2026-11-24, docs/MULTIPLAYER_DESIGN.md stage 1): which faction the game's "player faction"
// getter answers while a second human faction takes its own strategy turn. Pure header: SAN14_Multiplay.dll keeps the
// state, SAN14_Convenience.dll's hooks ask it, tests/multiplay_fixture.inl checks it without a game.
//   host   = the save's own player faction (world+0x3a, never changed here)
//   guest  = the second faction the user picked (0 = none)
//   active = guest while the guest's own CUserStrategyState runs, 0 (host) at every other time
namespace multiplay_policy {
enum : unsigned {kForceMax=0x34,kTribeFirst=46};   // 0xDF30 table has 0x34 slots; 46..51 are tribes/bandits (no strategy turn)
struct State {unsigned guest=0,active=0;};
// 44E8B0 made a strategy state (user or computer) for `force`: only the guest's own state puts the guest in front.
inline void state_created(State &s,unsigned force) {s.active=(s.guest && force==s.guest)?s.guest:0;}
inline void strategy_ended(State &s) {s.active=0;}
inline void set_guest(State &s,unsigned guest) {s.guest=guest<kForceMax?guest:0;if(s.active && s.active!=s.guest)s.active=0;}
inline bool is_player(const State &s,unsigned host,unsigned force) {return force!=0 && (force==host || (s.guest!=0 && force==s.guest));}
// The 2P button cycles: none -> the first living non-host faction above `current` -> ... -> none again.
// `alive` is ascending, host and tribes already removed.
inline unsigned next_guest(unsigned current,const unsigned *alive,unsigned count) {
    for(unsigned i=0;i<count;++i)if(alive[i]>current)return alive[i];
    return 0;
}
// A faction the guest can be: 1..45, alive, not the host.
inline bool guest_candidate(unsigned force,unsigned host,bool alive) {return alive && force!=0 && force<kTribeFirst && force!=host;}
}
