// The five places where a troop's formation is read for its values (ships1226-24) and the two where the original shows the damage of an attack (traits1227-2, 진형 상성): the scenario editor puts its relay on these CALLs while an edit about formations is in
// the game (scenario_editor_form_hooks.inl army_stat), and two of our own fingerprints cover them: damage_preview_profile.h (예상 피해량) and native_path_fast.inl (게임 렉 제거).
// What they check is the original's arithmetic around the read, so for them such a CALL counts as the original's when it leaves the game (a relay of the Layout manager);
// one that goes elsewhere inside the game is still a changed game.
#pragma once
#include <cstdint>
#include <cstring>
#include <windows.h>
#include "game_addresses.h"
namespace form_stat_sites {
constexpr unsigned Sites=7;
inline unsigned site(unsigned k) {const unsigned at[Sites]={GA(GA_2B268F),GA(GA_2B451A),GA(GA_2B481A),GA(GA_2AC68F),GA(GA_2AC186),GA(GA_7FCB23),GA(GA_7FCB4C)};return at[k];}
inline unsigned target(unsigned k) {const unsigned to[Sites]={GA(GA_2B24D0),GA(GA_2B4AA0),GA(GA_2B4A10),GA(GA_2B4B30),GA(GA_2AC010),GA(GA_16B180),GA(GA_16B180)};return to[k];}
inline bool relayed(const uint8_t *exe,unsigned at) {   // the CALL at `at` leaves the game
    if(exe[at]!=0xE8)return false;
    int32_t d;std::memcpy(&d,exe+at+1,4);const uintptr_t base=reinterpret_cast<uintptr_t>(exe),to=base+at+5+static_cast<intptr_t>(d);
    const auto *pe=reinterpret_cast<const IMAGE_NT_HEADERS64 *>(exe+reinterpret_cast<const IMAGE_DOS_HEADER *>(exe)->e_lfanew);
    return to<base || to>=base+pe->OptionalHeader.SizeOfImage;
}
struct Reader {   // made once for a check of a range: which of them are ours now
    const uint8_t *exe;unsigned at[Sites]={};uint8_t was[Sites][4]={};
    explicit Reader(const uint8_t *i):exe(i) {
        for(unsigned k=0;k<Sites;++k)if(site(k) && target(k) && relayed(i,site(k))) {at[k]=site(k);const int32_t d=static_cast<int32_t>(target(k)-site(k)-5);std::memcpy(was[k],&d,4);}
    }
    uint8_t operator()(unsigned rva) const {
        for(unsigned k=0;k<Sites;++k)if(at[k] && rva>at[k] && rva<at[k]+5)return was[k][rva-at[k]-1];
        return exe[rva];
    }
};
}
