#pragma once
// Relay entries for Layout whitelist slots (refactor frame 3, s56a, 2026-12-15; docs/PACKAGE_RULES.md 1.9). Convenience module side of
// core.runtime layout_entry (service_contracts.h).
//  - A row with LAYOUT_NEED_WHITELIST (layout_registry.h LF_CW / LF_CYW) must point into SAN14_Convenience.dll, SAN14_CombatAI.dll or
//    SAN14_CCZ.dll: other mods look the slot's module up by name (yuga: VirtualQuery) and Layout refuses any other replacement. So the
//    moved module's replacement gets one of these fixed functions of the convenience module in the slot, and the function calls it.
//  - One entry per slot. A second call for the same slot (the mod window installs a row again after a failure) keeps the entry and
//    re-points it. Entries are never given back: a slot may still hold one after its module was taken out.
//  - An entry passes the four register arguments and returns RAX. A slot whose function takes more than four arguments, or a floating
//    point one, cannot go through it (the row's own replacement says so by its type).
#include <stdint.h>
#include <windows.h>
namespace package_entry {
using Any=uint64_t(__fastcall *)(uint64_t,uint64_t,uint64_t,uint64_t);
constexpr unsigned kMax=4;
struct Row {unsigned slot;void *volatile target;};
inline Row rows[kMax];   // written on the install thread before Layout can put the entry in the slot
template<unsigned I> uint64_t __fastcall entry(uint64_t a,uint64_t b,uint64_t c,uint64_t d) {
    return reinterpret_cast<Any>(rows[I].target)(a,b,c,d);
}
inline constexpr Any kEntries[kMax]={&entry<0>,&entry<1>,&entry<2>,&entry<3>};
// slot = the registry row's RVA. nullptr = the row is not a whitelist slot, or no entry is left (the registration then fails).
inline void *take(unsigned slot,bool whitelisted,void *replacement) {
    if(!slot || !whitelisted || !replacement)return nullptr;
    for(unsigned i=0;i<kMax;++i)if(!rows[i].slot || rows[i].slot==slot) {
        InterlockedExchangePointer(&rows[i].target,replacement);rows[i].slot=slot;
        return reinterpret_cast<void *>(kEntries[i]);
    }
    return nullptr;
}
}
