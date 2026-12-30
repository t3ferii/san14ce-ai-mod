// v1.6 evidence and exact source fingerprints: research/modpack_v16/INTEGRATION.md.
// s57 (2026-12-15): the body runs in SAN14F_modpack.dll (src/package_modpack.cpp, core.stage "modpack"); the convenience module compiles the
// tables and modpack_guards_match only and calls the package through src/modpack_stage.h. The address guard fixture compiles all of it.
// Battle deaths, the trait hover and traits9 are own source (native_battle_deaths.inl, native_trait_hover.inl, native_traits9.inl): this
// unit names none of them.
// edui1228-16 (2026-12-28): 능력치 상한 200 and its growth are native_stats200.inl.
#include "game_addresses.h"
#include "modpack_tables.h"
#if defined(SPLIT_PACKAGE) || defined(SPLIT_FIXTURE_MODPACK)
// Collab record callbacks run on native deserialization threads. The initial
// loader-time record sweep from the reference is deliberately unnecessary here.
using CollabRead=uint64_t(__fastcall *)(Obj,Obj,Obj,Obj);
static void collab_unlock(Obj object,bool trait) {
    Obj root=pointer(image,GA(GA_2780F60));if(!object || !root)return;
    unsigned table=trait?0x7DD18:0x774D0,stride=trait?0xE8:0x90;
    Obj first=pointer(root,table);if(!first || object<first)return;
    uintptr_t delta=static_cast<uintptr_t>(object-first);if(delta%stride)return;
    uintptr_t id=delta/stride;if(id>0xFFFF)return;
    const unsigned short *ids=trait?collab_traits:collab_tactics;
    size_t count=trait?sizeof(collab_traits)/2:sizeof(collab_tactics)/2;
    if(std::find(ids,ids+count,static_cast<unsigned short>(id))==ids+count)return;
    unsigned vt=trait?GA(GA_13AA230):GA(GA_13A9DF8),off=trait?0xC8:0x70,flag=trait?0xBF:0x44;
    if(pointer(object,0)!=image+vt)return;
    Obj storage=pointer(object,off);if(!storage || pointer(object,off+8)-storage!=(trait?4:40))return;
    using Codec=unsigned(__fastcall *)(Obj,unsigned,unsigned,unsigned);
    unsigned before=object[flag],encoded=*reinterpret_cast<unsigned *>(storage);
    unsigned read=reinterpret_cast<Codec>(pointer(image+vt,trait?0x58:0x48))(object,encoded,1,static_cast<unsigned>(id));
    if(read!=before)return;
    unsigned after=before|(trait?0x10:2);
    unsigned value=reinterpret_cast<Codec>(pointer(image+vt,trait?0x50:0x40))(object,after,1,static_cast<unsigned>(id));
    *reinterpret_cast<unsigned *>(storage)=value&(trait?0xFFFF:0xFF);object[flag]=static_cast<unsigned char>(after);
}
extern "C" void SAN14ModpackCollabBootstrap() { COST_SCOPE("SAN14ModpackCollabBootstrap");
    Obj root=pointer(image,GA(GA_2780F60));if(!root)return;
    for(auto id:collab_traits)collab_unlock(pointer(root,0x7DD18+id*8),true);
    for(auto id:collab_tactics)collab_unlock(pointer(root,0x774D0+id*8),false);
}
// Layout manager chain of the four record/scenery slots (design 8.0 G1; null: original game function).
static void *next_collab_trait,*next_collab_tactic,*next_scenery_tick,*next_scenery_discovery;
static uint64_t __fastcall collab_trait_read(Obj a,Obj b,Obj c,Obj d) { COST_SCOPE("modpack_collab_trait_read");
    auto result=next_or<CollabRead>(next_collab_trait,GA(GA_2404F0))(a,b,c,d);
    if(static_cast<unsigned>(result) && b && *reinterpret_cast<int *>(b+0x20)==1)collab_unlock(a,true);
    return result;
}
static uint64_t __fastcall collab_tactic_read(Obj a,Obj b,Obj c,Obj d) { COST_SCOPE("modpack_collab_tactic_read");
    auto result=next_or<CollabRead>(next_collab_tactic,GA(GA_241530))(a,b,c,d);
    if(static_cast<unsigned>(result) && b && *reinterpret_cast<int *>(b+0x20)==1)collab_unlock(a,false);
    return result;
}
// Scenery's own movie and discovery state callbacks only. Keep native rewards,
// history and state teardown, including the reference's Lv.6 special sequence.
// CSearchSceneryMovieState (vtable 13D2ED8) states, tick 421990:
//   0 = 420A60: save camera (+4A0..) and fly it to the scenery hex (451360)
//   1 = 4226C0: movie cut-in   2 = 422790: result message   3 = 422930: wait
//   +574 frames, fly the camera back to the saved +4E0.. position, then pop.
// Skip: state 0 -> our result line -> state 3 with its frame counter already
// past the threshold, so 422930 takes only its native "pop and continue"
// branch: no camera flight out and none back. No per-object table (v12.15 and
// earlier kept 16 slots that were never released; after 16 discoveries the
// native camera flight and movie ran again).
static void scenery_result(Obj o) {
    int message=*reinterpret_cast<int *>(o+0x498),amount=*reinterpret_cast<int *>(o+0x49C);
    if(message && amount>0) {
        Obj context=reinterpret_cast<Obj(__fastcall *)()>(image+GA(GA_3FA4A0))();
        context=reinterpret_cast<Obj(__fastcall *)(Obj)>(image+GA(GA_1D3BC0))(context);
        Obj text=image+GA(GA_1A26440);
        reinterpret_cast<void(__fastcall *)(Obj)>(image+GA(GA_30C380))(text);
        Obj target=pointer(o,0x490);
        if(message==0x5C75) {
            Obj data=reinterpret_cast<Obj(__fastcall *)(Obj)>(image+GA(GA_22C2C0))(target);
            reinterpret_cast<void(__fastcall *)(Obj,unsigned,unsigned)>(image+GA(GA_30F950))(text,*reinterpret_cast<unsigned short *>(data+0x4E),0);
        } else if(message==0x5C76)
            reinterpret_cast<void(__fastcall *)(Obj,int,int)>(image+GA(GA_30F9A0))(text,*reinterpret_cast<int *>(o+0x480),0);
        unsigned id=reinterpret_cast<unsigned(__fastcall *)(Obj)>(image+GA(GA_22B9C0))(target);
        reinterpret_cast<void(__fastcall *)(Obj,unsigned,unsigned)>(image+GA(GA_30FA60))(text,id,0);
        reinterpret_cast<void(__fastcall *)(Obj,Obj,unsigned)>(image+GA(GA_30FCB0))(text,target+0x10,0);
        reinterpret_cast<void(__fastcall *)(Obj,int,int)>(image+GA(GA_30FDB0))(text,amount,0);
        Obj formatted=reinterpret_cast<Obj(__fastcall *)(Obj,int)>(pointer(pointer(text,0),8))(text,message);
        Obj history=reinterpret_cast<Obj(__fastcall *)()>(image+GA(GA_1970E0))();
        reinterpret_cast<void(__fastcall *)(Obj,Obj,unsigned,Obj,Obj)>(image+GA(GA_197E50))(history,context,0x1000,image+GA(GA_139F770),formatted);
    }
    ++*reinterpret_cast<int *>(o+0x470);
}
static void __fastcall scenery_tick(Obj o) { COST_SCOPE("modpack_scenery_tick");
    if(scenery_collect_live && pointer(o,0)==image+GA(GA_13D5F68) && *reinterpret_cast<int *>(o+0x470)==0) {
        if(!reinterpret_cast<int(__fastcall *)(Obj)>(image+GA(GA_572670))(o))return;
        auto valid=reinterpret_cast<int(__fastcall *)(Obj)>(image+GA(GA_331780));
        if(valid(pointer(o,0x490)) && valid(pointer(o,0x488))) {
            *reinterpret_cast<int *>(o+0x470)=2;scenery_result(o); // -> 3
            *reinterpret_cast<unsigned *>(o+0x574)=0xFFFFFFFFu;     // camera return already "done"
        }
    }
    next_or<void(__fastcall *)(Obj)>(next_scenery_tick,GA(GA_423D00))(o);
}
static uint64_t __fastcall scenery_discovery(Obj o,Obj b,Obj c,Obj d) { COST_SCOPE("scenery_discovery");
    auto result=next_or<CollabRead>(next_scenery_discovery,GA(GA_724E40))(o,b,c,d);
    if(scenery_collect_live && static_cast<unsigned>(result) && *reinterpret_cast<int *>(o+0x4B0)==5) {
        auto hide=reinterpret_cast<void(__fastcall *)(Obj,unsigned)>(image+GA(GA_83E450));
        hide(o,3);hide(o,4);
        reinterpret_cast<void(__fastcall *)(Obj)>(pointer(pointer(o,0),0x40))(o);
        *reinterpret_cast<int *>(o+0x50C)=2;
    }
    return result;
}
static const SplitPointer modpack_pointers[]={
    {GA(GA_13AA260),GA(GA_2404F0),reinterpret_cast<void *>(&collab_trait_read),kPointerShared,&next_collab_trait},
    {GA(GA_13A9E28),GA(GA_241530),reinterpret_cast<void *>(&collab_tactic_read),kPointerShared,&next_collab_tactic},
    {GA(GA_13D5F90),GA(GA_423D00),reinterpret_cast<void *>(&scenery_tick),kPointerShared,&next_scenery_tick},
    {GA(GA_144A278),GA(GA_724E40),reinterpret_cast<void *>(&scenery_discovery),kPointerShared,&next_scenery_discovery}
};
#endif
// Feature-specific checks. Battle deaths (native_battle_deaths.inl) and the tooltip hover (trait_hover_stage.h: trait_hover_off /
// trait_hover_yield / trait_hover_wanted()) are own source with their own guards; the collab record slots and scenery are our
// own code and stay on with tooltip_collab.
static bool modpack_guards_match(bool collab=true,bool scenery=true) {
#ifndef LAYOUT_ROUTED   // routed: slot ownership is judged by the Layout hook manager
    for(unsigned i=0;i<4;++i)if(i<2?collab:scenery) {
        const auto &p=modpack_pointers[i];if(pointer(image,p.slot)!=image+p.original)return false;
    }
#else
    (void)collab;
#endif
    // 422930: MOV ECX,[RBX+574]; CMP ECX,R8D; JAE pop-branch (unsigned frame counter).
    const unsigned char scenery_wait[]={0x8B,0x8B,0x74,0x05,0x00,0x00,0x41,0x3B,0xC8,0x0F,0x83};
    return !scenery || !ga::mcmp(image,GA_424CE4,0,scenery_wait,sizeof(scenery_wait));
}
#if defined(SPLIT_PACKAGE) || defined(SPLIT_FIXTURE_MODPACK)
// Result: 3 = the guards no longer match (the caller then re-checks them), else 0: the slots need nothing made beforehand.
static unsigned prepare_modpack(bool collab,bool scenery) {return modpack_guards_match(collab,scenery)?0u:3u;}
#ifdef LAYOUT_ROUTED
// Pieces: tooltip_collab = collab record slots 0..1 (the hover tooltip is native_trait_hover.inl, its first tick runs the collab sweep);
// scenery_skip = slots 2..3. The flags are arguments (collab already without a same-function peer yield).
// 2026-11-05 local3: returns the FAILED pieces (bit1 collab slots, bit2 scenery slots; bit0 is stats200's, native_stats200.inl); each failed
// piece's still unpublished manager registrations are taken back here, the others stay registered. The caller switches only the failed features off.
static unsigned publish_modpack(bool collab,bool scenery) {
    unsigned failed=0;
    const size_t groups[2][2]={{0,2},{2,4}};
    for(unsigned g=0;g<2;++g) {
        if(!(g==0?collab:scenery))continue;
        unsigned mark=layout_client::current_mark();
        bool ok=true;
        for(size_t n=groups[g][0];n<groups[g][1] && ok;++n) {
            const auto &p=modpack_pointers[n];
            if(layout_client::vt(p.slot,reinterpret_cast<void *>(p.replacement),reinterpret_cast<void **>(p.next))<=0)ok=false;
        }
        if(!ok) {layout_client::rollback_to(mark);failed|=2u<<g;}
    }
    return failed;
}
#else
// No Layout manager (only the address guard fixture builds this unit unrouted, and it never publishes): nothing is applied.
static unsigned publish_modpack(bool collab,bool scenery) {return (collab?2u:0u)|(scenery?4u:0u);}
#endif
#endif
