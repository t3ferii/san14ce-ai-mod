#pragma once
// SAN14_Multiplay.dll <-> SAN14_Convenience.dll contract (user 2026-11-24: 2P / network play gets its own DLL, 7th module).
// The convenience module loads the DLL next to itself, owns and publishes every hook, and asks this API who the active
// player faction is. The DLL holds the multiplayer state only (today: hotseat guest; later: command log, Steam lobby).
enum : unsigned {multiplay_dll_abi=1};
typedef void (__cdecl *MultiplayLog)(const char *kind,unsigned a,unsigned b,unsigned c);
struct MultiplayApi {
    unsigned size,abi;
    void (__cdecl *start)(MultiplayLog log);              // once after load (log sink may be null)
    void (__cdecl *set_guest)(unsigned force);            // 0 = no second player
    unsigned (__cdecl *guest)();
    unsigned (__cdecl *active)();                         // guest while the guest's strategy turn runs, else 0 (= host)
    void (__cdecl *state_created)(unsigned force);        // CStrategyState slot 5 made a strategy state for `force`
    void (__cdecl *strategy_ended)();                     // new turn / world change / load: back to the host
    int (__cdecl *is_player)(unsigned host,unsigned force);
};
typedef const MultiplayApi *(__cdecl *GetMultiplayApi)(unsigned abi);
