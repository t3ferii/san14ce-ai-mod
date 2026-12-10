// SAN14_Multiplay.dll: 2P / network play state (user 2026-11-24, docs/MULTIPLAYER_DESIGN.md). Stage 1 = hotseat: the user
// picks a second faction on the main screen; SAN14_Convenience.dll loads this module, publishes the hooks (player-faction
// getter 330B90, player checks 235150 / 2350F0, CStrategyState slot 5) and asks `active()` whose turn it is. This DLL
// touches no game memory and calls no game function; it only keeps the state, so the later command log and Steam lobby
// have one owner. Absent DLL or hotseat off = the convenience hooks stay unpublished = original game.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "multiplay_dll_api.h"
#include "multiplay_policy.h"
namespace {
multiplay_policy::State state;
SRWLOCK lock=SRWLOCK_INIT;
MultiplayLog log_sink;
void mp_log(const char *kind,unsigned a=0,unsigned b=0,unsigned c=0) {if(log_sink)log_sink(kind,a,b,c);}
void __cdecl start(MultiplayLog log) {AcquireSRWLockExclusive(&lock);log_sink=log;state=multiplay_policy::State{};ReleaseSRWLockExclusive(&lock);mp_log("multiplay_dll_start",multiplay_dll_abi,0,0);}
void __cdecl set_guest(unsigned force) {
    AcquireSRWLockExclusive(&lock);multiplay_policy::set_guest(state,force);const unsigned g=state.guest,a=state.active;ReleaseSRWLockExclusive(&lock);
    mp_log("multiplay_guest",g,a,0);
}
unsigned __cdecl guest() {AcquireSRWLockShared(&lock);const unsigned g=state.guest;ReleaseSRWLockShared(&lock);return g;}
unsigned __cdecl active() {AcquireSRWLockShared(&lock);const unsigned a=state.active;ReleaseSRWLockShared(&lock);return a;}
void __cdecl state_created(unsigned force) {
    AcquireSRWLockExclusive(&lock);const unsigned before=state.active;multiplay_policy::state_created(state,force);const unsigned after=state.active;ReleaseSRWLockExclusive(&lock);
    if(before!=after)mp_log("multiplay_active",after,force,0);
}
void __cdecl strategy_ended() {
    AcquireSRWLockExclusive(&lock);const unsigned before=state.active;multiplay_policy::strategy_ended(state);ReleaseSRWLockExclusive(&lock);
    if(before)mp_log("multiplay_active",0,0,1);
}
int __cdecl is_player(unsigned host,unsigned force) {AcquireSRWLockShared(&lock);const bool r=multiplay_policy::is_player(state,host,force);ReleaseSRWLockShared(&lock);return r?1:0;}
const MultiplayApi api={sizeof(MultiplayApi),multiplay_dll_abi,start,set_guest,guest,active,state_created,strategy_ended,is_player};
}
extern "C" __declspec(dllexport) const MultiplayApi *__cdecl SAN14MultiplayGetApi(unsigned abi) {return abi==multiplay_dll_abi?&api:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)DisableThreadLibraryCalls(module);
    return TRUE;
}
