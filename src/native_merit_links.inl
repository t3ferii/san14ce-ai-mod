#include "game_addresses.h"
#include "merit_parts.h"
struct MeritEntry {unsigned rva,size;unsigned char bytes[7];void *replacement;};
static const MeritEntry merit_entries[]={
    {GA(GA_234880),5,{0x48,0x89,0x5C,0x24,0x08},reinterpret_cast<void *>(&merit_has)},
    {GA(GA_22FDA0),5,{0x48,0x89,0x5C,0x24,0x08},reinterpret_cast<void *>(&merit_list)},
    {GA(GA_1ED8F0),6,{0x41,0x56,0x48,0x83,0xEC,0x30},reinterpret_cast<void *>(&merit_batch)},
    {GA(GA_273100),7,{0x48,0x8B,0xC4,0x4C,0x89,0x40,0x18},reinterpret_cast<void *>(&merit_join)},
    {GA(GA_2ABDE0),5,{0x48,0x89,0x5C,0x24,0x08},reinterpret_cast<void *>(&merit_query)},
    {GA(GA_229060),5,{0x48,0x89,0x5C,0x24,0x10},reinterpret_cast<void *>(&merit_reset)},
    {GA(GA_3589B0),7,{0x48,0x8B,0x05,0xA9,0x85,0x42,0x02},reinterpret_cast<void *>(&merit_effect_text)},
    {GA(GA_21CCC0),5,{0x48,0x8B,0xC4,0x41,0x54},reinterpret_cast<void *>(&merit_normalize)}
};
// links[10] = dialog toggle guard (7705F0). It has its own failure: an unresolved address, changed bytes or a failed publish only
// switches the dialog block off (merit_dialog_hook log); the confirm-time lock (links[2]) and the rest of merit keep working.
static const unsigned char merit_dialog_bytes[5]={0x40,0x53,0x55,0x56,0x57};
// links[11] = native lock display (6D9790 slot states, entry push rsi/push rdi/push r15), links[12] = auto-fill guard
// (6C40B0, entry push rdi/push r13/push r15). Each has its own failure like links[10]: only that part switches off
// (merit_lock_hook / merit_autofill_hook logs); the click guard and the confirm-time lock keep working.
static const unsigned char merit_slot_bytes[5]={0x40,0x56,0x57,0x41,0x57};
static const unsigned char merit_autofill_bytes[6]={0x40,0x57,0x41,0x55,0x41,0x57};
// compat1210c: late_batch / late_autofill = links[2] / links[12] were prepared but left to publish_merit_late() (IC check pending).
// links 8 and 9 are unused since s61a (they were the save host's, native_save_host_links.inl).
struct MeritCode {CodeLink links[13]{};bool dialog_ready=false,lock_ready=false,autofill_ready=false,late_batch=false,late_autofill=false;};
static bool merit_gameplay_guards_match() {
    for(const auto &entry:merit_entries)
        if(ga::mcmp_at(image,entry.rva,entry.bytes,entry.size))return false;
#ifdef LAYOUT_ROUTED
    return true;
#else
    return pointer(image,GA(GA_13A9BF0))==image+GA(GA_23AA60) && pointer(image,GA(GA_1416690))==image+GA(GA_90ACC0) && pointer(image,GA(GA_1416518))==image+GA(GA_87ABC0);
#endif
}
// compat1211-25: the merit switch's own links (entries 0-7, dialog / lock / auto-fill), prepared at start with the switch on or late
// from the title-screen mod window (relay page writable for that moment).
static bool prepare_merit_gameplay(MeritCode &code,Obj relay) {
    for(unsigned i=0;i<8;++i) {
        const auto &entry=merit_entries[i];Obj stub=relay+512+i*64,gate=stub+32;
        absolute_jump(stub,entry.replacement);memcpy(gate,entry.bytes,entry.size);
        if(entry.rva==GA(GA_3589B0)) {
            // Relocate its complete RIP-relative root-pointer load.
            intptr_t delta=reinterpret_cast<intptr_t>(image+GA(GA_2780F60))-reinterpret_cast<intptr_t>(gate+7);
            if(delta<INT32_MIN || delta>INT32_MAX)return false;
            int32_t relative=static_cast<int32_t>(delta);memcpy(gate+3,&relative,4);
        }
        absolute_jump(gate+entry.size,image+entry.rva+entry.size);
        if(!prepare_link(code.links[i],entry.rva,0xE9,stub))return false;
        // compat1210c (user 2026-12-10 「상대가 허용하는 바이트 모양」): only the 5-byte jump is written; the bytes behind it stay
        // original (never executed: the gate runs the copied prologue and jumps back to rva+size). IP 13번 MeritTraits accepts a
        // foreign function entry only as E9 rel32 (or FF25) out of the EXE with the rest of its 16-byte guard original
        // (merit_runtime.c foreign_jump); the former NOP padding at 1ED8F0+5 made it refuse all of 13번.
    }
    code.links[10]={};code.links[11]={};code.links[12]={};code.dialog_ready=code.lock_ready=code.autofill_ready=false;
    {
        // Stub/gate at relay+1088/1120 (clear of the entry stubs and the two archive bridges).
        unsigned rva=GA(GA_7726B0);bool ok=rva && GA(GA_783F50) && !ga::mcmp_at(image,rva,merit_dialog_bytes,5);
        if(ok) {
            Obj stub=relay+1088,gate=stub+32;
            absolute_jump(stub,reinterpret_cast<void *>(&merit_dialog_toggle));memcpy(gate,merit_dialog_bytes,5);
            absolute_jump(gate+5,image+rva+5);original_merit_dialog=reinterpret_cast<MeritDialogToggle>(gate);
            ok=prepare_link(code.links[10],rva,0xE9,stub);
        }
        code.dialog_ready=ok;
        log_event("merit_dialog_hook_prepare",ok?1u:0u,rva?1u:0u,GA(GA_783F50)?1u:0u);
        // Lock display: stub relay+1152 = mov r9,rbp (the row refresh keeps its row in RBP) + jump to merit_slot_states;
        // gate relay+1184 = the five prologue bytes + jump back.
        rva=GA(GA_6DBAA0);
        ok=rva && GA(GA_877D50) && GA(GA_358BF0) && !ga::mcmp_at(image,rva,merit_slot_bytes,5);
        if(ok) {
            Obj stub=relay+1152,gate=relay+1184;
            stub[0]=0x49;stub[1]=0x89;stub[2]=0xE9;absolute_jump(stub+3,reinterpret_cast<void *>(&merit_slot_states));
            memcpy(gate,merit_slot_bytes,5);absolute_jump(gate+5,image+rva+5);
            original_merit_slot_states=reinterpret_cast<MeritSlotStates>(gate);
            ok=prepare_link(code.links[11],rva,0xE9,stub);
        }
        code.lock_ready=ok;
        log_event("merit_lock_hook_prepare",ok?1u:0u,rva?1u:0u);
        // Auto fill: stub relay+1216, gate relay+1248 (six prologue bytes, the sixth patched byte is a NOP).
        rva=GA(GA_6C6810);
        ok=rva && GA(GA_783F50) && !ga::mcmp_at(image,rva,merit_autofill_bytes,6);
        if(ok) {
            Obj stub=relay+1216,gate=relay+1248;
            absolute_jump(stub,reinterpret_cast<void *>(&merit_autofill));
            memcpy(gate,merit_autofill_bytes,6);absolute_jump(gate+6,image+rva+6);
            original_merit_autofill=reinterpret_cast<MeritAutoFill>(gate);
            ok=prepare_link(code.links[12],rva,0xE9,stub);   // compat1210c: 5-byte jump, the sixth byte stays original (see above)
        }
        code.autofill_ready=ok;
        log_event("merit_autofill_hook_prepare",ok?1u:0u,rva?1u:0u);
    }
    return true;
}
static void merit_code_clear(MeritCode &code) {
    for(auto &link:code.links)link={};
    code.dialog_ready=code.lock_ready=code.autofill_ready=code.late_batch=code.late_autofill=false;
}
// The whole of the merit switch's links. A refusal leaves them empty: the caller switches merit alone off (the save host is not touched).
static bool prepare_merit(MeritCode &code,Obj relay) {
    if(!merit_gameplay_guards_match())return false;
    original_merit_has=reinterpret_cast<MeritHas>(relay+544);
    original_merit_list=reinterpret_cast<MeritList>(relay+608);
    original_merit_batch=reinterpret_cast<MeritBatch>(relay+672);
    original_merit_join=reinterpret_cast<MeritJoin>(relay+736);
    original_merit_query=reinterpret_cast<MeritQuery>(relay+800);
    original_merit_reset=reinterpret_cast<MeritReset>(relay+864);
    original_merit_text=reinterpret_cast<MeritText>(relay+928);
    original_merit_normalize=reinterpret_cast<MeritNormalize>(relay+992);
    merit_code_clear(code);
    if(prepare_merit_gameplay(code,relay))return true;
    merit_code_clear(code);return false;
}
// compat1211-25: the links in two parts, entries first.
// late = the IC check is pending: 1ED8F0 (links[2]) and 6C6810 (links[12]) wait for publish_merit_late.
static bool publish_merit_entries(MeritCode &code,bool late) {
    for(unsigned i=0;i<8;++i) {
        if(i==2 && late) {code.late_batch=true;continue;}
        if(!publish_link(code.links[i]))return false;
    }
    return true;
}
static bool publish_merit_extras(MeritCode &code,bool late) {
    if(code.dialog_ready) {   // own failure: dialog block off, everything else stays
        code.dialog_ready=publish_link(code.links[10]);
        log_event("merit_dialog_hook_published",code.dialog_ready?1u:0u);
    }
    if(code.lock_ready) {code.lock_ready=publish_link(code.links[11]);log_event("merit_lock_hook_published",code.lock_ready?1u:0u);}
    if(code.autofill_ready && late) {code.late_autofill=true;log_event("merit_autofill_hook_late",1,0,0);}
    else if(code.autofill_ready) {
        code.autofill_ready=publish_link(code.links[12]);log_event("merit_autofill_hook_published",code.autofill_ready?1u:0u);
    }
    // 13A6BB0 is its own owner (merit_prisoner): it yields to R1 PrisonerReturn without taking the rest of merit along.
    return ROUTE_VT(GA(GA_13A9BF0),GA(GA_23AA60),&merit_person_read,&next_merit_person_read) &&
           ROUTE_VT(GA(GA_1416690),GA(GA_90ACC0),&merit_profile,&next_merit_profile) &&
           ROUTE_VT(GA(GA_1416518),GA(GA_87ABC0),&merit_profile_tick,&next_merit_profile_tick);
}
// late = the IC check is pending (ic_gate::pending(), asked by the caller). compat1210c: 1ED8F0 (links[2]) and 6C6810 (links[12]) lie
// inside the ranges IC 2번 (auto invest/merit) and 3번 (merit at once) compare once at start (IC tables 0x9cba0 / 0xa06d0 of
// SAN14_IntegratedConvenience 47a62d84); with that check pending they publish from the IC late worker (publish_merit_late), the rest now.
// A refusal leaves what was written: the caller takes it back (restore_merit and the Layout manager's mark, or the journal row).
static bool publish_merit(MeritCode &code,bool late) {
    code.late_batch=code.late_autofill=false;
    return publish_merit_entries(code,late) && publish_merit_extras(code,late);
}
// compat1210c: the IC late worker (native_adapter.cpp ic_late_publish -> split_merit_publish_late), after the IC start check. A CAS
// on each 16-byte block, no game call. A refusal leaves only that entry original: 1ED8F0 = the confirm-time merit batch (논공 친애
// award and its grade snapshot), 6C6810 = the auto-fill guard; the rest of merit stays installed.
static void publish_merit_late(MeritCode &code) {
    if(code.late_batch) {
        code.late_batch=false;
        const bool ok=publish_link(code.links[2]);
        log_event(ok?"merit_batch_late":"merit_batch_late_rejected",GA(GA_1ED8F0),0,0);
    }
    if(code.late_autofill) {
        code.late_autofill=false;
        code.autofill_ready=publish_link(code.links[12]);
        log_event("merit_autofill_hook_published",code.autofill_ready?1u:0u,1,0);   // value 1 = published by the IC late worker
    }
}
// Takes back the merit switch's own links. Routed builds: the caller also rolls the Layout manager back to the mark before publish_merit.
static void restore_merit(MeritCode &code) {
    merit_scroll_stop();
#ifndef LAYOUT_ROUTED
    restore_pointer(GA(GA_13A9BF0),GA(GA_23AA60),reinterpret_cast<void *>(&merit_person_read));
    restore_pointer(GA(GA_1416690),GA(GA_90ACC0),reinterpret_cast<void *>(&merit_profile));
    restore_pointer(GA(GA_1416518),GA(GA_87ABC0),reinterpret_cast<void *>(&merit_profile_tick));
#endif
    for(auto &link:code.links)restore_link(link);
    code.dialog_ready=code.lock_ready=code.autofill_ready=code.late_batch=code.late_autofill=false;
}
// ---- core.stage "merit" (s61b, 2026-12-16; docs/PACKAGE_RULES.md 1.12, 1.14): the two functions the convenience module asks at its own
// places in split_prepare, split_publish and the mod window's switch (src/merit_stage.h). The split fixtures call them directly.
static MeritCode merit_stage_code;
static Obj merit_stage_relay;   // the stubs' own page near the game image; kept for a later install from the mod window
static bool merit_stage_relay_write(bool on) {
    DWORD old=0;
    if(!VirtualProtect(merit_stage_relay,0x1000,on?PAGE_EXECUTE_READWRITE:PAGE_EXECUTE_READ,&old))return false;
    return on || FlushInstructionCache(GetCurrentProcess(),merit_stage_relay,0x1000)!=0;
}
static bool merit_stage_links() {
    if(!merit_stage_relay)merit_stage_relay=allocate_near(image+GA(GA_234880));
    if(!merit_stage_relay || !merit_stage_relay_write(true))return false;
    const bool ok=prepare_merit(merit_stage_code,merit_stage_relay);
    return merit_stage_relay_write(false) && ok;   // links into a page that cannot run are never published
}
static uint32_t merit_stage_prepare(uint32_t parts) {
    uint32_t failed=0;
    if((parts&merit_parts::kGuards) && !merit_gameplay_guards_match())failed|=merit_parts::kGuards;
    if((parts&merit_parts::kLinks) && !merit_stage_links())failed|=merit_parts::kLinks;
    return failed;
}
static uint32_t merit_stage_publish(uint32_t parts) {
    uint32_t failed=0;
    if(parts&merit_parts::kRestore)restore_merit(merit_stage_code);
    if(parts&merit_parts::kScrollStop)merit_scroll_stop();
    if((parts&merit_parts::kLinks) && !publish_merit(merit_stage_code,(parts&merit_parts::kIcPending)!=0))failed|=merit_parts::kLinks;
    if(parts&merit_parts::kLate)publish_merit_late(merit_stage_code);
    return failed;
}
