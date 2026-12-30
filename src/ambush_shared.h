#pragma once
// [game_flow] ambush (user 2026-11-11, docs/AMBUSH.md): one table shared by the two DLLs.
// SAN14_Convenience.dll owns the state (tickets, sidecar, UI) and is the only writer (game UI thread).
// SAN14_CombatAI.dll owns the effects and only reads it: combat.links ambush(kAmbushVersion). Without it (모드 전투 지휘 off, or refused)
// the ambush module writes a table of its own and SAN14_Convenience.dll applies the effects (native_combat_standin.inl, indep1222-3).
// expiry[leader person id] = first absolute game day (32DD00) on which the ambush is over; 0 = none.
#include <windows.h>
#include <vector>
static const unsigned kAmbushVersion=2,kAmbushPeople=6001;
// local67 (user 2026-11-12): at most 120 days from the departure; from the first day the army is under ZOC (the
// original 2B7BC0 score > 0: hostile armies within 3 hexes or hostile-owned hexes around it) 30 more days at most.
// The combat module shortens expiry[] on that day (compare-exchange, only ever to an earlier day).
// local68 (user 2026-11-12): 180 days at most, 60 from the first ZOC day; the mobility is halved only until that day
// (contact[leader] = 1 from then on, written by the combat module, cleared with the entry).
static const int kAmbushMaxDays=180,kAmbushContactDays=60;
struct AmbushTable {
    unsigned size,version;
    volatile LONG count;                 // entries with a non-zero expiry (readers skip all work at 0)
    volatile LONG expiry[kAmbushPeople];
    volatile LONG contact[kAmbushPeople];
};
using GetAmbushTable=AmbushTable *(__cdecl *)(unsigned version);
// audit1226-30: the record of a save that was read while the switch is off. It was thrown away until then, so switching on in the middle of the game began with an empty
// table and the next save wrote that emptiness over the record. Held here, and taken once by the first look with the switch on.
struct AmbushLate {
    std::vector<unsigned char> body;
    void hold(const unsigned char *b,size_t n) {body.assign(b,b+n);}
    void drop() {body.clear();}
    template<class F> bool take(bool on,F read) {if(!on || body.empty())return false;std::vector<unsigned char> b;b.swap(body);read(b.data());return true;}
};
namespace ambush_standin {
// The ambush module's two questions (tests/ambush_link_fixture.cpp). Which table does it write: the combat module's, else its own.
inline AmbushTable *pick(AmbushTable *combat,AmbushTable *own) {return combat && combat->size==sizeof(AmbushTable) && combat->version==kAmbushVersion?combat:own;}
// Are the hidden-march effects in: the combat module reads the table in use now, or the stand-in says so. A combat module that is only loaded
// (its hooks refused) hands no table over.
inline bool effects_in(const AmbushTable *used,const AmbushTable *combat,bool (*standin)()) {return used && ((combat && combat==used) || (standin && standin()));}
#ifdef SPLIT_PACKAGE
inline services::FnCell<AmbushTable *> table{"ambush.table"};   // the convenience module's cells (package_core.h)
inline services::FnCell<bool (*)()> march{"ambush.march"};
#else
inline AmbushTable *table=nullptr;     // written by the ambush module's install
inline bool (*march)()=nullptr;        // are the hidden-march effects in, by the stand-in?
#endif
}
