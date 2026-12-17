#include "game_addresses.h"
/* Candidate bindings. Included only in an isolated personnel fixture until
 * install guards, all requested screens and saved ownership are validated.
 * All helper calls are synchronous native-thread calls, never remote calls. */
#include "personnel_policy.h"

static Obj personnel_context_object(Obj node,Obj context,unsigned field) {
    Obj value=nullptr,store=fn<Obj(__fastcall *)(Obj)>(GA(GA_1137FF0))(context);
    if(!fn<unsigned char(__fastcall *)(Obj,unsigned,Obj *,int)>(GA(GA_B28D20))
        (store,dword(node,field),&value,0))return nullptr;
    return value;
}
static bool personnel_healthy_actor(Obj node,Obj context,unsigned field) {
    Obj actor=personnel_context_object(node,context,field);
    return !valid(actor) || personnel::may_auto_work(game_view::person::injury_grade(actor)) || tribe_person(actor);   // tribe_hands_off
}
static Obj personnel_district(Obj officer) {
    return valid(officer)?table(0xE0D0,officer[0xE0],51):nullptr;
}
static Obj personnel_force(Obj officer) {
    return valid(officer)?fn<Obj(__fastcall *)(Obj)>(GA(GA_22E450))(officer):nullptr;
}
static bool personnel_foreign_family(Obj relative,Obj own_force) {
    if(!valid(relative) || relative[0xE6]==7 || relative[0xE6]==9)return false;
    Obj force=personnel_force(relative);
    // A living relative in no force is also absent from the recruiting force.
    return !valid(force) || force!=own_force;
}
static bool personnel_family_envoy(Obj target,Obj envoy) {
    if(!valid(target) || !valid(envoy) || target==envoy)return false;
    return word(target,0xBA)==word(envoy,0x10) ||
           (word(target,0xBC)>0 && word(target,0xBC)<=6000 &&
            word(target,0xBC)==word(envoy,0xBC));
}
static unsigned personnel_recruitment_reason(Obj target,Obj district,Obj envoy) {
    personnel::RecruitmentFacts facts={};
    Obj force=valid(district)?table(0xDF30,district[0x10],51):nullptr;
    Obj ruler=valid(force)?table(0x158,word(force,0x10),6000):nullptr;
    facts.context_known=valid(target) && valid(force) && valid(ruler);
    if(!facts.context_known)return personnel::MissingContext;
    Obj current_force=personnel_force(target);
    Obj current_ruler=valid(current_force)?table(0x158,word(current_force,0x10),6000):nullptr;
    // Direction matters: the target likes its current ruler. The reciprocal
    // ruler->target relation alone must not add this warning.
    facts.likes_current_ruler=valid(current_force) && current_force!=force && valid(current_ruler) &&
       fn<int(__fastcall *)(Obj,Obj)>(GA(GA_234880))(target,current_ruler)!=0;
    facts.high_loyalty=target[0xE8]>=100;
    // Native 2786DD compares the banned ruler's Person ID, not a force or
    // district ID. It does not gate on the byte timer at +164. Let native
    // expiry/clearing own that field, including a pending zero-timer record.
    facts.service_ban=word(target,0x162)!=0 && word(target,0x162)==word(ruler,0x10);
    if(facts.high_loyalty || facts.service_ban)return personnel::recruitment_reason(facts);
    facts.envoy_is_spouse_or_sworn_sibling=personnel_family_envoy(target,envoy);
    if(facts.envoy_is_spouse_or_sworn_sibling)return personnel::recruitment_reason(facts);
    facts.dislikes_ruler=fn<int(__fastcall *)(Obj,Obj)>(GA(GA_2343A0))(target,ruler)!=0;
    facts.foreign_spouse=personnel_foreign_family(table(0x158,word(target,0xBA),6000),force);
    // BC is a group ID, not the only sibling's Person ID. The native helper
    // enumerates every other group member; checking just its anchor loses
    // the third brother and the spouse/envoy exception.
    GameList siblings;list_init(siblings,GA(GA_13466B0));
    fn<unsigned(__fastcall *)(Obj,GameList *)>(GA(GA_2B79A0))(target,&siblings);
    for(Link *link=list_first(siblings);link;link=link->next)
        if(personnel_foreign_family(link->value,force)) {facts.foreign_sworn_sibling=true;break;}
    list_free(siblings);
    return personnel::recruitment_reason(facts);
}
static void personnel_remove(GameList &list,Obj officer) {
    fn<void(__fastcall *)(GameList *,Obj *)>(GA(GA_21A350))(&list,&officer);
}
static void personnel_filter_wounded(GameList &list) {
    // Remove may free every duplicate entry. Restart from the head after
    // removal instead of following a possibly freed saved next pointer.
    Link *link=list_first(list);
    while(link) {
        Obj person=link->value;
        if(valid(person) && !personnel::may_auto_work(game_view::person::injury_grade(person)) && !tribe_person(person)) {   // tribe_hands_off
            personnel_remove(list,person);link=list_first(list);
        } else link=link->next;
    }
}
#ifdef SPLIT_PACKAGE   // s62b: was the split convenience build (its split fixture has no corps tree)
#define CORPS_DOMESTIC_HOOKS 1   // local56: native_corps_domestic.inl (links slot) shares the two wrappers below
// Module boundary (2026-11-16, feature_deps D1/D4/D5/D10): the computer-corps calls and the injury switch reach these wrappers
// through this block. The stage fills it (native_personnel_stage.inl personnel_bind_links, first thing in each prepare, before
// any slot is published) with the same three corps_domestic functions as before - each still returns at once while its own switch is
// off - and the address of the injury switch, so a later split_feature_off is seen exactly as the direct read saw it.
namespace personnel_links {
static bool (*skip_second_search)(Obj context);
static void (*arm)(Obj context,bool selected);
static void (*learn_instead)(Obj officer);
static bool (*governor_home)(Obj officer);   // local362 governor_lead
static const bool *injury;
static bool injury_on() {return injury && *injury;}
}
#endif
static uint64_t personnel_actor_node(Obj node,Obj context,Obj subject,unsigned original_rva,unsigned output_field=0x38) {
    uint64_t result=fn<Execute>(original_rva)(node,context,subject);
    if(enabled && result==1) {
        Obj list=personnel_context_object(node,context,output_field);
        if(list)personnel_filter_wounded(*reinterpret_cast<GameList *>(list));
    }
    return result;
}
static uint64_t __fastcall personnel_employ_actors(Obj node,Obj context,Obj subject) { COST_SCOPE("personnel_employ_actors");
    return personnel_actor_node(node,context,subject,GA(GA_39FF0));
}
static uint64_t __fastcall personnel_search_actors(Obj node,Obj context,Obj subject) { COST_SCOPE("personnel_search_actors");
    return personnel_actor_node(node,context,subject,GA(GA_3DCD0));
}
static uint64_t __fastcall personnel_officer_candidates(Obj node,Obj context,Obj subject) { COST_SCOPE("personnel_officer_candidates");
#ifdef CORPS_DOMESTIC_HOOKS
    // local56: the slot is also published without injury protection (officer_first); the wounded filter stays injury's.
    if(!personnel_links::injury_on()) {
        uint64_t result=fn<Execute>(GA(GA_7F4F0))(node,context,subject);
        if(personnel_links::arm)personnel_links::arm(context,result==1);
        return result;
    }
    uint64_t result=personnel_actor_node(node,context,subject,GA(GA_7F4F0),0x3C);
    if(personnel_links::arm)personnel_links::arm(context,result==1);
    return result;
#else
    return personnel_actor_node(node,context,subject,GA(GA_7F4F0),0x3C);
#endif
}
static uint64_t personnel_healthy_command(Obj node,Obj context,Obj subject,unsigned original_rva,unsigned actor_field) {
    if(enabled && !personnel_healthy_actor(node,context,actor_field)) {
        Obj actor=personnel_context_object(node,context,actor_field);
        log_event("wounded_auto_command_blocked",game_view::person::game_id(actor),game_view::person::injury_grade(actor),original_rva);
        return 2;
    }
    return fn<Execute>(original_rva)(node,context,subject);
}
static uint64_t __fastcall personnel_departure(Obj node,Obj context,Obj subject) {
#ifdef SPLIT_BASE
    // The dispatcher lives in the combat DLL; update its TLS on this same
    // original AI caller thread, including exception unwinding.
    if(split_combat_api)split_combat_api->departure_scope(1);
    uint64_t result;
    __try {result=personnel_healthy_command(node,context,subject,GA(GA_35A70),0x38);}
    __finally {if(split_combat_api)split_combat_api->departure_scope(-1);}
    return result;
#elif defined(SPLIT_PACKAGE)
    // s62b: the same call through the convenience module (core.runtime departure_scope).
    services::departure_scope(1);
    uint64_t result;
    __try {result=personnel_healthy_command(node,context,subject,GA(GA_35A70),0x38);}
    __finally {services::departure_scope(-1);}
    return result;
#elif defined(SORTIE_FORMATION)
    ++sortie_auto_departure_scope;
    uint64_t result=personnel_healthy_command(node,context,subject,GA(GA_35A70),0x38);
    --sortie_auto_departure_scope;return result;
#else
    return personnel_healthy_command(node,context,subject,GA(GA_35A70),0x38);
#endif
}
static uint64_t __fastcall personnel_transport(Obj node,Obj context,Obj subject) { COST_SCOPE("personnel_transport");
    return personnel_healthy_command(node,context,subject,GA(GA_362D0),0x38);
}
static uint64_t __fastcall personnel_recruit_officer(Obj node,Obj context,Obj subject) { COST_SCOPE("personnel_recruit_officer");
    return personnel_healthy_command(node,context,subject,GA(GA_3E750),0x3C);
}
static uint64_t __fastcall personnel_training_officer(Obj node,Obj context,Obj subject) { COST_SCOPE("personnel_training_officer");
    return personnel_healthy_command(node,context,subject,GA(GA_3EF50),0x3C);
}
static uint64_t __fastcall personnel_spy_officer(Obj node,Obj context,Obj subject) { COST_SCOPE("personnel_spy_officer");
    return personnel_healthy_command(node,context,subject,GA(GA_3EBC0),0x3C);
}
[[maybe_unused]] static uint64_t __fastcall personnel_recruitment_targets(Obj node,Obj context,Obj subject) {
    uint64_t result=fn<Execute>(GA(GA_7C300))(node,context,subject);
    if(!enabled || result!=1)return result;
    Obj district=personnel_context_object(node,context,0x38);
    Obj output=personnel_context_object(node,context,0x3C);
    if(!valid(district) || !output)return result;
    GameList envoys;list_init(envoys,GA(GA_13466B0));
    fn<unsigned(__fastcall *)(Obj,GameList *)>(GA(GA_6DCBB0))(district,&envoys);
    personnel_filter_wounded(envoys);
    GameList &targets=*reinterpret_cast<GameList *>(output);
    Link *link=list_first(targets);
    while(link) {
        Obj target=link->value;
        unsigned reason=personnel_recruitment_reason(target,district,nullptr);
        if(personnel::recruitment_blocked(reason)) {
            bool exception=false;
            if(!personnel::recruitment_hard_blocked(reason))
                for(Link *actor=list_first(envoys);actor;actor=actor->next)
                    if(personnel_family_envoy(target,actor->value)) {exception=true;break;}
            if(!exception) {
                log_event("recruitment_target_blocked",word(target,0x10),reason,district[0x10]);
                personnel_remove(targets,target);link=list_first(targets);continue;
            }
        }
        link=link->next;
    }
    list_free(envoys);
    return result;
}
[[maybe_unused]] static uint64_t __fastcall personnel_employ_command(Obj node,Obj context,Obj subject) {
    if(enabled) {
        Obj actor=personnel_context_object(node,context,0x38);
        Obj target=personnel_context_object(node,context,0x3C);
        if(valid(actor) && valid(target)) {
            unsigned reason=personnel_recruitment_reason(target,personnel_district(actor),actor);
            if(!personnel::may_auto_work(game_view::person::injury_grade(actor)) || personnel::recruitment_blocked(reason)) {
                log_event("recruitment_command_blocked",word(target,0x10),reason,word(actor,0x10));
                return 2; // fail this AI node before allocating/spending a native order
            }
        }
    }
    return fn<Execute>(GA(GA_2D720))(node,context,subject);
}
static uint64_t __fastcall personnel_search_command(Obj node,Obj context,Obj subject) { COST_SCOPE("personnel_search_command");
#ifdef CORPS_DOMESTIC_HOOKS
    if(personnel_links::skip_second_search && personnel_links::skip_second_search(context)) {   // local56 ai_search2: computer corps, second pass
        if(personnel_links::learn_instead)personnel_links::learn_instead(personnel_context_object(node,context,0x3C));   // local150 ai_learn: a tactic with the order instead
        return 2;
    }
    // local362 governor_lead: a computer city's governor is not sent on search (before the order is spent)
    if(personnel_links::governor_home && personnel_links::governor_home(personnel_context_object(node,context,0x3C)))return 2;
    if(enabled && personnel_links::injury_on()) {
#else
    if(enabled) {
#endif
        Obj actor=personnel_context_object(node,context,0x3C);
        if(valid(actor) && !personnel::may_auto_work(game_view::person::injury_grade(actor)))return 2;
    }
    return fn<Execute>(GA(GA_54AD0))(node,context,subject);
}
