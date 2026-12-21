#pragma once
// 등용 조언 (hireadv1218) across the DLLs. The advice runs in SAN14F_personnel.dll; the adviser's head, his message and the buttons are drawn
// by the advisor overlay in SAN14_Convenience.dll (native_advisor_companion.inl). Plain C only. Two core.runtime bridge cells:
//  "recruit_advice.frame"   set by personnel: every frame of an officer select window, after the game's own frame (native_unified_dialogs.inl)
//  "advisor_overlay.companion"   set by the overlay. Unset on either side = no advice, the windows stay as the game makes them.
#include <stdint.h>
namespace recruit_advice_bridge {
using Frame=void (__cdecl *)(uint8_t *dialog);
struct View {
    uint32_t size;
    float area[4];              // x, y, w, h in design pixels (1920 x 1080): the head and the message stay inside
    const wchar_t *text;        // empty = the head alone; valid during the call
    uint32_t serial;            // another number = the words come from the start again
    bool buttons;               // 수락 / 거절 under the words
};
struct Companion {
    uint32_t size;
    void (__cdecl *show)(const View *view);         // every frame; it goes away by itself when the calls stop
    void (__cdecl *hide)();
    unsigned (__cdecl *take)(uint32_t serial);      // 1 수락, 2 거절 pressed on the words of that serial; 0 none
};
#ifndef SPLIT_PACKAGE
inline Frame frame=nullptr;
inline const Companion *companion=nullptr;
#endif
}
