#include "game_addresses.h"
/* Supported original vtables and captured entry bytes. */
struct InjuryNodeLink {unsigned slot,original;Execute replacement;unsigned char bytes[16];};
static const InjuryNodeLink injury_links[]={
    {GA(GA_134A340),GA(GA_39FF0),&personnel_employ_actors,{0x48,0x89,0x5C,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xEC,0x20,0x48}},
    {GA(GA_134A550),GA(GA_3DCD0),&personnel_search_actors,{0x48,0x89,0x5C,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xEC,0x60,0x48}},
    {GA(GA_134C580),GA(GA_54AD0),&personnel_search_command,{0x48,0x89,0x5C,0x24,0x10,0x57,0x48,0x83,0xEC,0x30,0x33,0xC0,0x48,0x8B,0xF9,0x48}},
    {GA(GA_1355B18),GA(GA_7F4F0),&personnel_officer_candidates,{0x48,0x89,0x5C,0x24,0x10,0x57,0x48,0x83,0xEC,0x20,0x48,0x8B,0xF9,0x48,0xC7,0x44}},
    {GA(GA_1349B20),GA(GA_35A70),&personnel_departure,{0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x56,0x41,0x57,0x48,0x8D,0x6C,0x24,0xD9}},
    {GA(GA_1349BC8),GA(GA_362D0),&personnel_transport,{0x40,0x55,0x53,0x56,0x57,0x41,0x56,0x48,0x8D,0x6C,0x24,0xC9,0x48,0x81,0xEC,0x90}},
    {GA(GA_134AA50),GA(GA_3E750),&personnel_recruit_officer,{0x48,0x89,0x5C,0x24,0x10,0x48,0x89,0x74,0x24,0x20,0x4C,0x89,0x44,0x24,0x18,0x57}},
    {GA(GA_13487B8),GA(GA_3EF50),&personnel_training_officer,{0x48,0x89,0x5C,0x24,0x10,0x48,0x89,0x74,0x24,0x20,0x4C,0x89,0x44,0x24,0x18,0x57}},
    {GA(GA_134AF48),GA(GA_3EBC0),&personnel_spy_officer,{0x48,0x89,0x5C,0x24,0x10,0x55,0x56,0x57,0x41,0x56,0x41,0x57,0x48,0x8B,0xEC,0x48}},
    {GA(GA_1349C78),GA(GA_365A0),&injury_departure_create,{0x48,0x89,0x54,0x24,0x10,0x48,0x89,0x4C,0x24,0x08,0x55,0x56,0x57,0x41,0x54,0x41}},
    {GA(GA_134BCF8),GA(GA_53270),&injury_dual_destruction,{0x48,0x89,0x5C,0x24,0x10,0x55,0x56,0x57,0x48,0x8D,0x6C,0x24,0xB9,0x48,0x81,0xEC}},
    {GA(GA_134BDB8),GA(GA_533F0),&injury_estrange,{0x48,0x89,0x5C,0x24,0x10,0x55,0x56,0x57,0x48,0x8D,0x6C,0x24,0xB9,0x48,0x81,0xEC}},
    {GA(GA_134C110),GA(GA_54110),&injury_hidden_poison,{0x48,0x89,0x5C,0x24,0x10,0x55,0x56,0x57,0x48,0x8D,0x6C,0x24,0xB9,0x48,0x81,0xEC}},
    {GA(GA_134CEB0),GA(GA_54BC0),&injury_spy_away,{0x48,0x89,0x5C,0x24,0x10,0x57,0x48,0x83,0xEC,0x50,0x33,0xC0,0x48,0x8B,0xF9,0x48}},
};
static const unsigned char injury_government_call[]={0xE8,0x69,0xF8,0x20,0x00};
static const unsigned char injury_rumor_call[]={0x48,0x8B,0x4D,0xA0,0xE8,0xDE,0xD9,0x6A,0x00};
static const unsigned char injury_policy_apply_entry[]={0x48,0x8B,0xC4,0x44,0x89,0x48,0x20,0x4C,0x89,0x40,0x18,0x55,0x56,0x57,0x41,0x54};
static const unsigned char injury_policy_capacity_entry[]={0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x6C,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57};
static const unsigned char injury_assignment_clear_entry[]={0x40,0x55,0x41,0x56,0x41,0x57,0x48,0x83,0xEC,0x20,0x45,0x8B,0xF0,0x44,0x8B,0xFA};
static const unsigned char injury_policy_selection_entry[]={0x40,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8D,0xAC,0x24};
struct InjuryCode {CodeLink government,rumor;};
// compat1211-25: corps_domestic wraps these two slots with the same functions (ai_search2 / governor_lead, officer_first); each has
// its own journal row so either owner can switch at the title without taking the other's wrapper out.
static bool injury_link_shared(const InjuryNodeLink &l) {return l.slot==GA(GA_134C580) || l.slot==GA(GA_1355B18);}
static bool injury_slot_guards_match(const InjuryNodeLink &l) {return slot_value(l.slot)==image+l.original && !ga::mcmp_at(image,l.original,l.bytes,16);}
// map1224-33: the scenario editor puts its own seats of a force in front of 22ECF0 (E9 over the first instruction, 5 bytes) once a scenario asks for them;
// a part switched on at the title after that finds the jump. The function is only called here, through that hook.
static bool injury_capacity_entry_ok() {
    if(!ga::mcmp(image,GA_22ECF0,0,injury_policy_capacity_entry,16))return true;
    const unsigned char *at=image+GA(GA_22ECF0);return GA(GA_22ECF0) && at[0]==0xE9 && !memcmp(at+5,injury_policy_capacity_entry+5,11);
}
static bool injury_guards_match(bool protection=true,bool herbal=true,bool skip_shared=false) {
    if(protection)for(const auto &l:injury_links)
        if(!(skip_shared && injury_link_shared(l)) && !injury_slot_guards_match(l))return false;
    return (!protection || (!ga::mcmp(image,GA_2F849,0,injury_rumor_call,9) &&
        !ga::mcmp(image,GA_29DE10,0,injury_assignment_clear_entry,16))) && (!herbal ||
        (!ga::mcmp(image,GA_53CB2,0,injury_government_call,5) &&
        !ga::mcmp(image,GA_2EFA70,0,injury_policy_apply_entry,16) && injury_capacity_entry_ok() &&
        !ga::mcmp(image,GA_263520,0,injury_policy_selection_entry,16)));
}
// compat1211-25: the parts separately (a late install at the title prepares only the part that was off at start).
static bool prepare_injury_parts(InjuryCode &code,Obj relay,bool protection,bool herbal,bool skip_shared=false) {
    if(!injury_guards_match(protection,herbal,skip_shared))return false;
    // compat1211-25: only the stub of the part asked for (a late part never rewrites the live stub of the other one)
    if(herbal)absolute_jump(relay+1600,reinterpret_cast<void *>(&injury_government_selection));
    // Replay MOV RCX,[RBP-60] before the replacement CALL. The original
    // CALL crosses a 16-byte boundary: atomically replace its MOV prefix and
    // skip the untouched two-byte tail with JMP +2 on return.
    if(protection) {memcpy(relay+1632,injury_rumor_call,4);absolute_jump(relay+1636,reinterpret_cast<void *>(&injury_rumor_actors));}
    if((herbal && !prepare_link(code.government,GA(GA_53CB2),0xE8,relay+1600)) || (protection && !prepare_link(code.rumor,GA(GA_2F849),0xE8,relay+1632)))return false;
    if(protection) {code.rumor.modified[14]=0xEB;code.rumor.modified[15]=2;}
    return true;
}
[[maybe_unused]] static bool prepare_injury(InjuryCode &code,Obj relay) {   // fixtures; the stage prepares the parts itself
    bool protection=true,herbal=true;
#ifdef SPLIT_BASE
    protection=mod_features.injury;herbal=mod_features.injury_herbal || mod_features.ai_policy_cap;   // local156: the policy cap shares the call
#endif
    return prepare_injury_parts(code,relay,protection,herbal);
}
// v12.8: protection = AI/actor nodes + rumor filter; herbal = government planning call.
[[maybe_unused]] static bool publish_injury(InjuryCode &code,bool protection,bool herbal) {   // split_publish writes the parts itself (compat1211-25)
    if(protection) {
        for(const auto &l:injury_links)
            if(!patch_pointer(l.slot,l.original,reinterpret_cast<void *>(l.replacement)))return false;
        if(!publish_link(code.rumor))return false;
    }
    return !herbal || publish_link(code.government);
}
static void restore_injury(InjuryCode &code,bool protection=true,bool herbal=true) {   // indep1222-4: each part alone
    if(protection)restore_link(code.rumor);
    if(herbal)restore_link(code.government);
    if(protection)for(const auto &l:injury_links)restore_pointer(l.slot,l.original,reinterpret_cast<void *>(l.replacement));
}
