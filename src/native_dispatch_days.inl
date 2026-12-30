// [officer_ui] dispatch_days (2026-10-23, user request; behaviour of reference_mod SAN14_DispatchDays,
// re-derived from the original). The right-side dispatch list shows "N일" after the destination:
// days until the officer is back (remaining mission + return trip).
// Original (근거: 1a4a447d 이전 기록, docs/HISTORY.md):
//   897FA0(row) person = row+178, unit = 22AA70(person); destination text CALL 930D20(row+130,3,text)
//   at 898083; gauge = unit vtable+A8 (end-start days) - vtable+B0 (today-start), as the game draws it.
//   Return trip (1F6720 builds it): days = 231510(vtable+118(unit) tile, 22D500(home base) tile, list, 0).
//   Units without a return leg: trade 13A28B8 (enters the city on its last day), person move 13A1D30
//   (arrival city is the new home), return trip 13A1E78 (already returning).
// Mod: that text call gets " N일" appended: the remaining mission days (end - today).
// 2026-10-23: the return-trip estimate was removed. vtable+118 is the position getter only on the
// return-trip unit 1F6720 builds; on search/recruit units it is another method, and calling it
// crashed the game in 32F500 right after a dispatch (user reports, WER offset 32F509).
#include "game_addresses.h"
namespace dispatch_days {
static const unsigned kTextCall=GA(GA_89A373),kText=GA(GA_9332B0);
static bool guards_match() { COST_SCOPE("dispatch_days:guards_match");
    static const unsigned char before[]={0x41,0x8D,0x51,0x02};   // lea edx,[r9+2] (element 3)
    // The CALL target (930D20 or another mod's chain) is judged by the Layout hook manager.
    return image[kTextCall]==0xE8 && !ga::mcmp_at(image,kTextCall-4,before,4);
}
static int virtual_int(Obj o,unsigned slot) {return (*reinterpret_cast<int(__fastcall **)(Obj)>(pointer(o,0)+slot))(o);}
static void (__fastcall *next_text)(Obj,int,const wchar_t *,int);   // Layout manager: next of the 898083 CALL (original 930D20 unless chained)
static void __fastcall text(Obj set,int element,const wchar_t *value,int flag) { COST_SCOPE("dispatch_days::text");
    auto original=next_pick(next_text,kText);
    if(!mod_features.dispatch_days || !value)return original(set,element,value,flag);
    Obj person=pointer(set-0x130,0x178);
    if(!valid(person))return original(set,element,value,flag);
    Obj unit=fn<Obj(__fastcall *)(Obj)>(GA(GA_22C4B0))(person);
    if(!unit)return original(set,element,value,flag);
    int left=virtual_int(unit,0xA8)-virtual_int(unit,0xB0);if(left<0)left=0;
    int days=left;   // remaining mission days only (2026-10-23: return estimate removed, see header)
    wchar_t buffer[96];
    if(swprintf_s(buffer,L"%s %d일",value,days)<0)return original(set,element,value,flag);
    original(set,element,buffer,flag);
}
static bool install() { COST_SCOPE("dispatch_days:install");
    if(!guards_match()) {log_event("dispatch_days_guard_rejected");return false;}
    if(layout_client::call(kTextCall,reinterpret_cast<void *>(&text),reinterpret_cast<void **>(&next_text))<=0) {
        log_event("dispatch_days_register_rejected");return false;
    }
    log_event("dispatch_days_installed");return true;
}
}
