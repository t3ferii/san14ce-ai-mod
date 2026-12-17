#pragma once
// The 「고용무장 편집기」 row of the title screen (native_ccz_title.inl, SAN14_Convenience.dll) and its window (SAN14F_hire.dll), through the
// convenience module's bridge cell "hire.title". Not set (package absent) = no row. Original UI thread only.
#include <stdint.h>
namespace hire_title_bridge {
struct Window {
    uint32_t size;
    bool (__cdecl *ready)();                                   // the feature is on and its rules are installed
    bool (__cdecl *open)(void *state);                         // title frame, phase 0x13, after a click on the row
    bool (__cdecl *is_open)();                                 // the window or its trait list is up (the menu rows stay hidden)
    void (__cdecl *tick)(void *state,unsigned phase,bool top); // every title frame while is_open()
    void (__cdecl *leave)(void *state,void *next);             // the title goes: before the native destroy sequence
};
#ifndef SPLIT_PACKAGE
inline const Window *window=nullptr;
inline bool ready() {return window && window->size>=sizeof(Window) && window->ready();}
#endif
}
