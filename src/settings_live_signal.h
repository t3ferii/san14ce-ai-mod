#pragma once
// compat1211-13 (user 2026-12-11 「둘다 한빌드로 진행해봐」, docs/SETTINGS_LIVE.md): one 32-bit generation per game process, shared by
// the mod DLLs through a named page. The in-game mod window (title screen) increments it once its 기능설정.ini save is complete;
// every module that keeps mod_features watches it (settings_live.h) and re-reads the file. Writer and readers need no other link.
#include <windows.h>
#include <stdio.h>
namespace settings_live_signal {
inline volatile LONG *cell() {
    static void *volatile mapped=nullptr;
    if(void *c=mapped)return static_cast<volatile LONG *>(c);
    wchar_t name[64];
    swprintf_s(name,L"Local\\SAN14AI_SettingsGen_%lu",GetCurrentProcessId());
    HANDLE h=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,4096,name);
    if(!h)return nullptr;
    void *view=MapViewOfFile(h,FILE_MAP_ALL_ACCESS,0,0,4096);
    if(!view){CloseHandle(h);return nullptr;}
    // The handle and the view stay open for the process (the page lives while any module holds it).
    if(InterlockedCompareExchangePointer(&mapped,view,nullptr)!=nullptr) {
        UnmapViewOfFile(view);CloseHandle(h);
    }
    return static_cast<volatile LONG *>(mapped);
}
inline LONG bump() {volatile LONG *c=cell();return c?InterlockedIncrement(c):0;}
inline LONG read() {volatile LONG *c=cell();return c?InterlockedCompareExchange(c,0,0):0;}
}   // namespace settings_live_signal
