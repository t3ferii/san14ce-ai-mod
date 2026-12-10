#pragma once
// Convenience side of the scenario editor session (user 2026-12-02 v4 「원래 UI가 다 나오잖아」): SAN14_ScenarioEditor.dll exports
// SAN14EditorSessionActive(), true while its edit panel stands (300 ms heartbeat of the edit frame). Convenience hides its own
// strategy-screen parts while it is true (advisor briefing drawing and input, 탐색/포상위임 buttons). Without the editor DLL (or with it
// disabled) this is always false and nothing changes. Any thread: the advisor overlay asks from Present and the window procedure.
// The export is looked up again every 2 s until found (the load order of the two DLLs is not fixed); a found pointer is kept.
#include <windows.h>
namespace scenario_editor_link {
using ActiveFn=bool(__cdecl *)();
inline ActiveFn &active_fn() {static ActiveFn f=nullptr;return f;}
inline volatile LONG64 &next_lookup() {static volatile LONG64 t=0;return t;}
inline bool active() {
    ActiveFn f=reinterpret_cast<ActiveFn>(InterlockedCompareExchangePointer(reinterpret_cast<void *volatile *>(&active_fn()),nullptr,nullptr));
    if(!f) {
        const LONG64 now=static_cast<LONG64>(GetTickCount64());
        if(now<InterlockedCompareExchange64(&next_lookup(),0,0))return false;
        InterlockedExchange64(&next_lookup(),now+2000);
        HMODULE m=GetModuleHandleW(L"SAN14_ScenarioEditor.dll");
        f=m?reinterpret_cast<ActiveFn>(GetProcAddress(m,"SAN14EditorSessionActive")):nullptr;
        if(!f)return false;
        InterlockedExchangePointer(reinterpret_cast<void *volatile *>(&active_fn()),reinterpret_cast<void *>(f));
#ifndef NO_RUNTIME_LOG
        log_event("scenario_editor_link",1,0,0);   // found once per process (a race may log it twice)
#endif
    }
    return f();
}
}
