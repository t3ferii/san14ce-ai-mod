#include "base_roster.h"
#pragma once
// Combat AI: wall/catapult build guards (build_permission and the order cancellers), moved verbatim out of native_adapter.cpp (W6-D).
// Shared native eligibility covers both dedicated AI builders and campaign
// construction. Tile ownership alone cannot identify the acting force.
// 27AAC0 answers in the whole EAX (27A8D0 and 37210 read it with `test eax,eax`), so both types are int. A bool answer sets AL only: in the
// release build the refusal was read as "allowed" and skipped every original check (hookret1225, MOD_DEV_LESSONS G19-1).
using BuildPermission = int(__fastcall *)(Obj, Obj, Obj, int);
static BuildPermission original_build_permission = nullptr;
static volatile LONG wall_log_day[52][2];
static unsigned blocked_wall_force(Obj force, Obj definition) { COST_SCOPE("ai_wall:blocked_wall_force");
    if (!definition || (definition != table(0x73958,9,30) && definition != table(0x73958,10,30))) return 0;
    unsigned player = player_force();
    if (!player && !observer_mode()) return 0;
    for (unsigned id = 1; id < 52; ++id)
        if (force && force == table(0xDF30,id,51) && valid(force)) return id != player && !tribe_force_id(id) ? id : 0;
    return 0;
}
// local166 strict build rules (user 2026-11-15 "건설 유효성을 엄격하게 해야해 / 군사시설은 군사시설끼리 2헥스의 빈공간이
// 있어야해(원작규칙) / 성이나 관문의 3헥스 내엔 못짓게"): after the original 27AAC0 accepts, a computer force is also refused
// (1) a military facility (class 2) within 2 hexes of any military facility on the map, finished or not: the original ring
// 27DAF0 reads the tile's building id and misses unfinished sites, so the arrival re-check in 28A200 let a second catapult
// start next to the first; (2) any facility within 3 hexes of a city or gate footprint (centre + 6 neighbours, i.e. centre
// distance <= 4; fixdata base interval 3). Every caller of 27AAC0 (original AI, our orders, the arrival re-check) gets it.
// The player's force (direct and delegated corps) keeps the original check only. Combat AI off or DLL absent = original.
struct BaseHexCache { Obj root=nullptr; int day=-1; unsigned count=0; unsigned short hex[base_roster::kSlots]={}; };
static BaseHexCache base_hex_cache;
static SRWLOCK base_hex_lock=SRWLOCK_INIT;
static bool near_base_footprint(unsigned hex) { COST_SCOPE("ai_wall:near_base_footprint");
    Obj root=world();
    if(!root)return false;
    const int day=game_day();
    BaseHexCache local;
    AcquireSRWLockShared(&base_hex_lock);
    const bool fresh=base_hex_cache.root==root && base_hex_cache.day==day;
    if(fresh)local=base_hex_cache;
    ReleaseSRWLockShared(&base_hex_lock);
    if(!fresh) {
        local.root=root;local.day=day;local.count=0;
        for(unsigned id=1;id<=base_roster::last();++id) {
            Obj base=fn<Obj(__fastcall *)(Obj,unsigned)>(GA(GA_32E3B0))(root,id);
            if(!valid(base) || word(base,0x4E)!=id)continue;
            const unsigned h=fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F190))(base);
            if(h<48400)local.hex[local.count++]=static_cast<unsigned short>(h);
        }
        AcquireSRWLockExclusive(&base_hex_lock);base_hex_cache=local;ReleaseSRWLockExclusive(&base_hex_lock);
    }
    for(unsigned i=0;i<local.count;++i)if(distance(local.hex[i],hex)<=4)return true;
    return false;
}
// local340 / stage 1 (build_kind_banned: [combat] ai_build_control 투석대·함정, siege_no_watchtower): the force id (low byte) |
// kind << 8 when the definition is a banned kind and the force is a computer force (not the player's direct or delegated corps,
// no tribe), else 0. Every caller of 27AAC0 gets it: the original AI's sites and starts (28A200 -> 27A8D0, 3AD0E0, ghidra callers
// of 2DAE00 on 1a4a447d), our build_possible and the arrival re-check. 48DF60 creates only the camp (3), which is never banned.
static volatile LONG banned_kind_log_day[52][3];
static unsigned banned_kind_force(Obj force,Obj definition) { COST_SCOPE("ai_wall:banned_kind_force");
    if(!force || !definition)return 0;   // 2026-12-07: 망루·투석대 are always banned (build_kind_banned)
    unsigned kind=0;
    for(unsigned k:{5u,6u,11u,12u,13u,14u,17u})if(table(0x73958,k,30)==definition){kind=k;break;}
    if(!kind || !build_kind_banned(kind))return 0;
    for(unsigned id=1;id<52;++id)if(force==table(0xDF30,id,51))return computer_side_force(id)?(id|kind<<8):0;
    return 0;
}
// Stage 1 of the 2026-11-30 combat redesign ([combat] ai_build_control; user 「원작의 바보같은 행동 삭제」, proposal: 「원작 군사시설
// 건설 출진 거절」): the original corps build sorties are refused while their decider node runs.
// - 2AB90 (CCommandAreaTryGetDepartureNode) sends its stage-2 build unit only when 27A8D0 accepts a camp hex in the target region
//   (ghidra 2AB90 on 1a4a447d: the whole stage-2 block with its 1EDC30 sortie sits under "hex list not empty"; stage 1, the
//   region-capture units, makes no build check).
// - 37210 (CGetCandidateFacilityListNode, two corps-tree nodes) lists the facilities whose 27AAC0 passes, 3A200
//   (CGetFacilityCandidateHexListNode) their hexes; the CDepartureNode / CDepartureTroopsCreateNode (type 5) of that branch run
//   only on a listed facility (bt_exce tree 1, nodes 3254 and 6736).
// Inside these three nodes build_permission answers no for a computer force. The daily action-8 re-check and the arrival re-check
// run outside them, so the mod's own builds (build_possible, morale bands) keep the original answer. The player's force (direct
// and delegated corps) keeps the original answer everywhere. Switch off = the three slots are not published.
static __declspec(thread) int corps_build_scope;
static uint64_t corps_build_scoped(unsigned original,Obj node,Obj context,Obj entity) {
    ++corps_build_scope;
    const uint64_t result=fn<Execute>(original)(node,context,entity);
    --corps_build_scope;
    return result;
}
static uint64_t __fastcall corps_build_area_node(Obj node,Obj context,Obj entity) { COST_SCOPE("corps_build_area_node");
    return corps_build_scoped(GA(GA_2AB90),node,context,entity);
}
static uint64_t __fastcall corps_build_candidate_node(Obj node,Obj context,Obj entity) { COST_SCOPE("corps_build_candidate_node");
    return corps_build_scoped(GA(GA_37210),node,context,entity);
}
static uint64_t __fastcall corps_build_hex_node(Obj node,Obj context,Obj entity) { COST_SCOPE("corps_build_hex_node");
    return corps_build_scoped(GA(GA_3A200),node,context,entity);
}
// The computer force id whose permission a corps build node asks right now, else 0.
static unsigned corps_build_refused_force(Obj force) { COST_SCOPE("ai_wall:corps_build_refused_force");
    if(!enabled || !mod_features.ai_build_control || corps_build_scope<=0 || build_unlock_scope || !force)return 0;
    for(unsigned id=1;id<52;++id)if(force==table(0xDF30,id,51))return computer_side_force(id)?id:0;
    return 0;
}
static volatile LONG corps_build_log_day[52];
// 10.9 stage 1 (mod_build_ledger, native_ai_core.inl): force id | kind << 8 when a computer force asks for a military facility or
// trap outside the mod's own check and the mod has no such order on its ledger, else 0.
static volatile LONG unledgered_log_day[52];
static unsigned unledgered_build_force(Obj force,Obj tile,Obj definition) { COST_SCOPE("ai_wall:unledgered_build_force");
    if(!mod_build_ledger::rule_on || build_unlock_scope || !force || !valid(tile) || !valid(definition))return 0;
    unsigned id=0;
    for(unsigned i=1;i<52;++i)if(force==table(0xDF30,i,51)){id=i;break;}
    if(!id || !computer_side_force(id))return 0;
    unsigned kind=0;
    for(unsigned k=1;k<31;++k)if(table(0x73958,k,30)==definition){kind=k;break;}
    if(!mod_build_ledger::ruled_kind(kind))return 0;
    const unsigned hex=fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F830))(tile);
    if(hex>=48400 || mod_build_ledger::has(id,kind,hex))return 0;
    return id|kind<<8;
}
static volatile LONG strict_build_log_day[52][2];
static bool strict_build_rules=true;   // fixture switch only
static bool strict_build_blocked(Obj force,Obj tile,Obj definition) { COST_SCOPE("ai_wall:strict_build_blocked");
    if(!enabled || !strict_build_rules || !force || !valid(tile) || !valid(definition))return false;
    unsigned id=0;
    for(unsigned i=1;i<52;++i)if(force==table(0xDF30,i,51)){id=i;break;}
    if(!id || id==player_force())return false;
    const unsigned hex=fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F830))(tile);
    if(hex>=48400)return false;
    unsigned kind=0;
    for(unsigned k=1;k<31;++k)if(table(0x73958,k,30)==definition){kind=k;break;}
    unsigned reason=0;
    if(military_spacing_blocked(nullptr,kind,hex))reason=1;
    else if(near_base_footprint(hex))reason=2;
    if(!reason)return false;
    // a = force, b = reason<<8 | facility kind (reason 1 military spacing, 2 castle/gate footprint), c = hex; once per force, reason and day.
    const LONG stamp=static_cast<LONG>(game_day()+1);
    if(InterlockedExchange(&strict_build_log_day[id][reason-1],stamp)!=stamp)
        log_event("build_rule_blocked",id,(reason<<8)|kind,hex);
    return true;
}
static int __fastcall build_permission(Obj force, Obj tile, Obj definition, int check_policy) { COST_SCOPE("build_permission");
    unsigned owner = enabled && mod_features.ai_wall_block ? blocked_wall_force(force,definition) : 0;
    if (owner) {
        unsigned facility = definition == table(0x73958,9,30) ? 9 : 10;
        LONG stamp = static_cast<LONG>(game_day()+1);
        if (InterlockedExchange(&wall_log_day[owner][facility-9],stamp) != stamp)
            log_event("ai_wall_build_blocked",0,(owner<<8)|facility,
                      valid(tile) ? fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F830))(tile) : 48400);
        return false;
    }
    owner=corps_build_refused_force(force);
    if(owner) {   // stage 1: an original corps build sortie asks; a = force, b = facility kind, c = hex; once per force and day
        LONG stamp=static_cast<LONG>(game_day()+1);
        if(InterlockedExchange(&corps_build_log_day[owner],stamp)!=stamp) {
            unsigned kind=0;
            for(unsigned k=1;k<31;++k)if(table(0x73958,k,30)==definition){kind=k;break;}
            log_event("corps_build_refused",owner,kind,valid(tile)?fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F830))(tile):48400);
        }
        return false;
    }
    owner=enabled ? banned_kind_force(force,definition) : 0;
    if(owner) {   // local340 / stage 1: a banned kind (build_kind_banned) for every computer caller
        const unsigned kind=owner>>8;owner&=0xFF;
        LONG stamp=static_cast<LONG>(game_day()+1);
        const unsigned slot=kind==6?0u:kind==5?1u:2u;
        if(InterlockedExchange(&banned_kind_log_day[owner][slot],stamp)!=stamp)
            log_event("build_kind_blocked",owner,kind,valid(tile)?fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F830))(tile):48400);
        return false;
    }
    owner=enabled ? unledgered_build_force(force,tile,definition) : 0;
    if(owner) {   // 10.9 stage 1: a computer military facility or trap the mod did not order (planned, re-checked or started)
        const unsigned kind=owner>>8;owner&=0xFF;
        LONG stamp=static_cast<LONG>(game_day()+1);
        if(InterlockedExchange(&unledgered_log_day[owner],stamp)!=stamp)
            log_event("build_refused_native",owner,kind,valid(tile)?fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F830))(tile):48400);
        return false;
    }
    // local216: inside the mod's own check (build_possible) the original runs with the unlock check 2C6D40 on (27A8D0 passes
    // 0; 27AAC0 skips 2C6D40 only for 0, so a non-zero argument is kept).
    bool allowed;{COST_ORIG("build_permission:original");allowed=original_build_permission(force,tile,definition,build_unlock_scope && !check_policy?1:check_policy)!=0;}
    if(!allowed)return false;
    return !strict_build_blocked(force,tile,definition);
}
static bool cancel_wall_order(Obj army, Progress &p) { COST_SCOPE("ai_wall:cancel_wall_order");
    if (!computer_army(army) || (army[0x37] != 8 && army[0x37] != 9) ||
        (army[0x46] != 9 && army[0x46] != 10)) return false;
    unsigned facility = army[0x46], hex = word(army,0x42);
    if(!order_layer::allow_cancel(army,2))return false;   // local361 order layer: a rule's cancel
    fn<void(__fastcall *)(Obj)>(GA(GA_A3370))(army);
    fn<void(__fastcall *)(Obj,int)>(GA(GA_2ECEA0))(army,13);
    fn<void(__fastcall *)(Obj,int,int)>(GA(GA_2ECF00))(army,255,0);
    army[0x46]=0;*reinterpret_cast<unsigned short *>(army+0x42)=48400;
    p.facility=0;p.construction_hex=48400;p.credit=false;p.build_chain=false;
    p.finished_build=false;
    {COST_EXTRA("mod_repath:ai_wall");fn<void(__fastcall *)(Obj)>(GA(GA_26E260))(army);}
    log_event("ai_wall_order_cancelled",army_id(army),facility,hex);
    return true;
}

// local340 / stage 1: a computer army's build order (action 8 start / 9 continue, Army+0x46 kind) for a banned kind
// (build_kind_banned) is taken back like the wall order above (same original calls). apply_priority asks it first, before the
// group and mission steps that return early.
static bool cancel_banned_build_order(Obj army,Progress *p) { COST_SCOPE("ai_wall:cancel_banned_build_order");
    if(!enabled || !computer_army(army) || (army[0x37]!=8 && army[0x37]!=9))return false;
    const unsigned kind=army[0x46],hex=word(army,0x42);
    if(!build_kind_banned(kind))return false;
    if(!order_layer::allow_cancel(army,3))return false;   // local361 order layer: a rule's cancel
    fn<void(__fastcall *)(Obj)>(GA(GA_A3370))(army);
    fn<void(__fastcall *)(Obj,int)>(GA(GA_2ECEA0))(army,13);
    fn<void(__fastcall *)(Obj,int,int)>(GA(GA_2ECF00))(army,255,0);
    army[0x46]=0;*reinterpret_cast<unsigned short *>(army+0x42)=48400;
    if(p) {p->facility=0;p->construction_hex=48400;p->credit=false;p->build_chain=false;p->finished_build=false;}
    {COST_EXTRA("mod_repath:ai_wall");fn<void(__fastcall *)(Obj)>(GA(GA_26E260))(army);}
    log_event("build_kind_order_cancelled",army_id(army),kind,hex);
    return true;
}

