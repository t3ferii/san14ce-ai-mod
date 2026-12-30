// core.stage "personnel" (refactor s62, 2026-12-16; docs/PACKAGE_RULES.md 1.12, 1.15): the steps of the personnel bundle the convenience
// module asks for at its own places (src/personnel_stage.h there, part bits in personnel_parts.h). Compiled into SAN14F_personnel.dll and,
// for the mock game image, into the split fixture. The bodies are the ones native_split_install.inl ran before the move: same bytes, same
// order inside a step, same log names. The stubs stand on one page of this module's own at the offsets they had on the shared relay page.
#include "personnel_parts.h"
#include "patch_journal.h"
struct PersonnelStageCode {CodeLink cost,budget,population;RecruitAlertCode alert;InjuryCode injury;AwardCode awards;};
static PersonnelStageCode personnel_code;
static Obj personnel_relay;   // kept for a later install from the mod window
static bool personnel_relay_write(bool on) {   // a late prepare writes its stub; execute stays (live hooks run from this page)
    DWORD old=0;
    if(!VirtualProtect(personnel_relay,0x1000,on?PAGE_EXECUTE_READWRITE:PAGE_EXECUTE_READ,&old))return false;
    return on || FlushInstructionCache(GetCurrentProcess(),personnel_relay,0x1000)!=0;
}
// The links between the bundle's own files, first thing in a prepare and before any slot is published (was split_bind_links).
static void personnel_bind_links() {
#ifdef SPLIT_PACKAGE
    recruit_advisor::bind();   // 등용 조언: the officer windows' frame (native_recruit_advice.inl)
#endif
#ifdef CORPS_DOMESTIC_HOOKS
    personnel_links::skip_second_search=&corps_domestic::skip_second_search;personnel_links::arm=&corps_domestic::arm;
    personnel_links::learn_instead=&corps_domestic::learn_instead;personnel_links::injury=&mod_features.injury;
    personnel_links::governor_home=&corps_domestic::governor_home;
#endif
}
struct DomesticSlot {unsigned part,slot,original;void *replacement;void **next;};
static const DomesticSlot domestic_slots[]={
    {personnel_parts::kDomesticOfficer,GA(GA_1349E98),GA(GA_36E80),reinterpret_cast<void *>(&domestic_officer_node),&next_domestic_officer},
    {personnel_parts::kDomesticSelection,GA(GA_134F918),GA(GA_7B0B0),reinterpret_cast<void *>(&domestic_selection_node),&next_domestic_selection}};
static unsigned injury_link_part(const InjuryNodeLink &l) {
    return l.slot==GA(GA_134C580)?personnel_parts::kSearchSlot:l.slot==GA(GA_1355B18)?personnel_parts::kCandidateSlot:personnel_parts::kInjury;
}
static unsigned injury_part_row(unsigned part) {
    return part==personnel_parts::kSearchSlot?personnel_parts::kSearchRow:part==personnel_parts::kCandidateSlot?personnel_parts::kCandidateRow:personnel_parts::kInjuryRow;
}
static uint32_t personnel_stage_guards(uint32_t parts) {
    using namespace personnel_parts;
    uint32_t failed=0;
    if((parts&kCost) && ga::mcmp(image,GA_1EE815,0,kDomesticCostLoadBytes,6))failed|=kCost;
    if((parts&kBudget) && ga::mcmp(image,GA_36F83,0,kDomesticBudgetBranchBytes,6))failed|=kBudget;
    if((parts&kPopulation) && ga::mcmp(image,GA_304D70,0,population_entry,16))failed|=kPopulation;
#ifndef LAYOUT_ROUTED   // routed: the Layout hook manager judges the slots at publish
    for(const auto &d:domestic_slots)if((parts&d.part) && d.slot && d.original && slot_value(d.slot)!=image+d.original)failed|=d.part;
#endif
    if((parts&kRecruitUi) && !recruit_ui_guards_match())failed|=kRecruitUi;
    if((parts&kRecruitAlert) && !recruit_alert_guards_match())failed|=kRecruitAlert;
    if((parts&kRecruitAi) && !recruit_ai_guards_match())failed|=kRecruitAi;
    if((parts&kInjury) && !injury_guards_match(true,false,true))failed|=kInjury;
    if((parts&kHerbal) && !injury_guards_match(false,true))failed|=kHerbal;
    for(const auto &l:injury_links)if(injury_link_shared(l) && (parts&injury_link_part(l)) && !injury_slot_guards_match(l))failed|=injury_link_part(l);
    if((parts&kAwards) && !award_guards_match())failed|=kAwards;
    return failed;
}
static uint32_t personnel_stage_prepare(uint32_t parts) {
    using namespace personnel_parts;
    if(parts&kGuard)return personnel_stage_guards(parts&kAll);
    personnel_bind_links();
    auto &c=personnel_code;uint32_t failed=0;
    const uint32_t stubs=kCost|kPopulation|kRecruitAlert|kInjury|kHerbal|kAwards;   // the steps with a stub on the page
    if(parts&stubs) {
        if(!personnel_relay)personnel_relay=allocate_near(image+GA(GA_16AEF4));
        if(!personnel_relay || !personnel_relay_write(true))failed|=parts&stubs;
        else {
            Obj r=personnel_relay;
            if(parts&kCost) {
                make_domestic_cost_bridge(r+224);
                if(prepare_link(c.cost,GA(GA_1EE815),0xE8,r+224))c.cost.modified[GA(GA_1EE815)-c.cost.block+5]=0x90;else failed|=kCost;
            }
            if(parts&kPopulation) {
                absolute_jump(r+3840,reinterpret_cast<void *>(&population_growth));
                memcpy(r+3872,population_entry,5);absolute_jump(r+3877,image+GA(GA_304D75));
                original_population_growth=reinterpret_cast<PopulationGrowth>(r+3872);
                if(!prepare_link(c.population,GA(GA_304D70),0xE9,r+3840))failed|=kPopulation;
            }
            if((parts&kRecruitAlert) && !prepare_recruit_alert(c.alert,r))failed|=kRecruitAlert;
            // With the two shared slots asked for, their guards count too (the start); the mod window asks for each step alone.
            if((parts&(kInjury|kHerbal)) && !prepare_injury_parts(c.injury,r,(parts&kInjury)!=0,(parts&kHerbal)!=0,!(parts&(kSearchSlot|kCandidateSlot))))
                failed|=parts&(kInjury|kHerbal);
            if((parts&kAwards) && !prepare_awards(c.awards,r))failed|=kAwards;
            if(!personnel_relay_write(false))failed|=parts&stubs;   // links into a page that cannot run are never published
        }
    }
    const unsigned char no_budget[]={0x90,0x90,0x90,0x90,0x90,0x90};
    if((parts&kBudget) && !prepare_bytes(c.budget,GA(GA_36F83),no_budget,6))failed|=kBudget;
#ifdef CORPS_DOMESTIC_HOOKS
    if((parts&kCorps) && corps_domestic::prepare())failed|=kCorps;
#endif
    return failed;
}
// Injury protection, its parts in their own journal rows (compat1211-25). A refusal stops the step; the caller takes it back.
static bool publish_injury_parts(uint32_t parts) {
    using namespace personnel_parts;
    bool ok=true;
    for(const auto &l:injury_links) {
        if(!(parts&injury_link_part(l)))continue;
        patch_journal::Scope scope(injury_part_row(injury_link_part(l)));
        if(ok && !patch_pointer(l.slot,l.original,reinterpret_cast<void *>(l.replacement)))ok=false;
    }
    if(ok && (parts&kInjury)) {patch_journal::Scope scope(kInjuryRow);ok=publish_link(personnel_code.injury.rumor);}
    if(ok && (parts&kHerbal)) {patch_journal::Scope scope(kHerbalRow);ok=publish_link(personnel_code.injury.government);}
    return ok;
}
static void personnel_stage_restore(uint32_t parts) {
    using namespace personnel_parts;
    auto &c=personnel_code;
    if(parts&kAwards)restore_awards(c.awards);
    if(parts&(kInjury|kHerbal))restore_injury(c.injury,(parts&kInjury)!=0,(parts&kHerbal)!=0);
#ifdef CORPS_DOMESTIC_HOOKS
    if(parts&kCorps)corps_domestic::restore();
#endif
    if(parts&kRecruitAlert)restore_recruit_alert(c.alert);
    if(parts&kRecruitAi)restore_recruit_ai();
    if(parts&kRecruitUi)restore_recruit_ui();
#ifndef LAYOUT_ROUTED   // routed: the caller rolls the Layout manager back
    for(const auto &d:domestic_slots)if((parts&d.part) && d.slot && d.original)restore_pointer(d.slot,d.original,d.replacement);
#endif
    if(parts&kPopulation)restore_link(c.population);
    if(parts&kBudget)restore_link(c.budget);
    if(parts&kCost)restore_link(c.cost);
}
static uint32_t personnel_stage_publish(uint32_t parts) {
    using namespace personnel_parts;
    if(parts&kRestore) {personnel_stage_restore(parts&kAll);return 0;}
    auto &c=personnel_code;uint32_t failed=0;
    if((parts&kCost) && !publish_link(c.cost))failed|=kCost;
    if((parts&kBudget) && !publish_link(c.budget))failed|=kBudget;
    if((parts&kPopulation) && !publish_link(c.population))failed|=kPopulation;
    for(const auto &d:domestic_slots)if((parts&d.part) && d.slot && d.original && !ROUTE_VT(d.slot,d.original,d.replacement,d.next))failed|=d.part;
    if((parts&kRecruitUi) && !publish_recruit_ui())failed|=kRecruitUi;
    if((parts&kRecruitAlert) && !publish_recruit_alert(c.alert))failed|=kRecruitAlert;
    if((parts&kRecruitAi) && !publish_recruit_ai())failed|=kRecruitAi;
    const uint32_t hurt=parts&(kInjury|kHerbal|kSearchSlot|kCandidateSlot);
    if(hurt && !publish_injury_parts(hurt))failed|=hurt;
#ifdef CORPS_DOMESTIC_HOOKS
    if(parts&kCorps)failed|=corps_domestic::publish(kSearchRow,kCandidateRow);
#endif
    if((parts&kAwards) && !publish_awards(c.awards))failed|=kAwards;
    return failed;
}
