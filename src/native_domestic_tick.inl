#include "game_addresses.h"
// The city tick hook (GA 297070) and its driver: one hook for every subscriber of the domestic-tick service (core_services.h; awards,
// injury, domestic and Host entries). Stays in SAN14_Convenience.dll when its subscribers move to packages (PACKAGE_RULES 1.2; s62a cut it
// out of native_domestic.inl). The hook itself is core link 2 of native_split_install.inl.
using DomesticTick = int(__fastcall *)(Obj,int,int *);
static DomesticTick original_domestic_tick;
static int __fastcall domestic_tick(Obj city,int preview,int *output) {
    COST_SCOPE("domestic_tick");
    NativePhase phase("domestic_tick");
    // This tick hook is shared by its subscribers (domestic-tick service: awards, injury, domestic, in that order).
    bool run=enabled && preview==0;
    // tribe_hands_off: a base of a tribe force (46..50) gets no subscriber (awards, injury, domestic, rotation). The owner comes from
    // the district (city vtable +0x80 -> district+0x10 -> force table), as injury_synchronize_city reads it on every tick target.
    if(run && valid(city)) {
        Obj district=(*reinterpret_cast<Obj(__fastcall **)(Obj)>(pointer(city,0)+0x80))(city);
        if(valid(district) && tribe_force_object(table(0xDF30,district[0x10],51)))run=false;
    }
    unsigned ran=0;
    if(run)for(unsigned i=0;i<services::domestic_tick.count;++i)if(services::domestic_tick.live(i)) {
        ran|=1u<<i;
        if(services::domestic_tick.rows[i].fn.pre)services::domestic_tick.rows[i].fn.pre(city);
    }
    int result;
    {COST_SCOPE("native_domestic_tick");result=original_domestic_tick(city,preview,output);}
    for(unsigned i=0;i<services::domestic_tick.count;++i)if((ran&(1u<<i)) && services::domestic_tick.rows[i].fn.post)services::domestic_tick.rows[i].fn.post(city);
    return result;
}
