#pragma once
// Part bits of core.stage "personnel" (src/personnel_stage.h asks, src/native_personnel_stage.inl answers): one bit per step the convenience
// module switches on its own. The result holds the steps that failed, without the order bits.
namespace personnel_parts {
enum : unsigned {
    kCost=1,kBudget=2,kPopulation=4,        // its core links 3, 4, 5: free cost of the automatic domestic order, its budget branch, population growth
    kDomesticOfficer=8,kDomesticSelection=0x10,   // the two AI node slots of balanced development (one core step)
    kRecruitUi=0x20,kRecruitAlert=0x40,kRecruitAi=0x80,
    kInjury=0x100,kHerbal=0x200,            // injury protection (its own twelve slots and the rumor CALL), the government CALL (herbal, policy cap)
    kSearchSlot=0x400,kCandidateSlot=0x800, // the two slots injury protection shares with the corps rules (corps_domestic)
    kAwards=0x1000,kCorps=0x2000,
    kDomesticSlots=kDomesticOfficer|kDomesticSelection,kInjuryAll=kInjury|kSearchSlot|kCandidateSlot,
    kAll=0x3FFF,
    // Only in the result of publish(kCorps) (indep1222-3): kCorps = 시설 담당 (officer_first), these two = the search slot (ai_search2,
    // governor_lead) and the learn slot (ai_learn). Each piece is refused alone.
    kCorpsSearch=0x4000,kCorpsLearn=0x8000,
    kGuard=0x40000000,                      // prepare: only the steps' start checks, nothing is written
    kRestore=0x80000000                     // publish: take the steps back
};
// The convenience module's journal rows of the steps that share slots (native_split_install.inl asserts them against its own numbers).
enum : unsigned {kInjuryRow=211,kHerbalRow=212,kSearchRow=213,kCandidateRow=214};
}
