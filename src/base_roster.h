#pragma once
// Which numbers are cities and gates in the running game (baseid-10, user 2026-12-18 「AI모드랑 호환시키자 이제」). The game has cities 1..51 and
// gates 52..61; a scenario of the editor can add gates (62 and up) and cities (127 and down), and where the one kind ends differs per game. So no
// feature compares a base number with 51 / 52 / 61: it asks here. The editor offers the table (base.roster, service_contracts.h); without the
// editor and without new bases every answer is the original's.
// Orders: a city is goal kind 5 with its number, a gate goal kind 6 with number - 51. A force or corps number is not a base number.
#include "host_services.h"
#include "service_contracts.h"
namespace base_roster {
constexpr unsigned kSlots=128,kCityLast=51,kGateLast=61;   // kSlots: the size of an array by base number
#if defined(BASE_ROSTER_TEST)
inline const San14BaseRosterV1 *&test_table() {static const San14BaseRosterV1 *t=nullptr;return t;}
inline const San14BaseRosterV1 *table() {return test_table();}
#else
inline const San14BaseRosterV1 *table() {
    static host_services::Ref<San14BaseRosterV1> ref{SAN14_SVC_BASE_ROSTER,san14_base_roster_version};
    return ref.get(host_services::host());
}
#endif
// 5 city, 6 gate, 0 neither, of a number above 61.
inline unsigned extra(unsigned n) {
    if(n<=kGateLast || n>=kSlots)return 0;
    const San14BaseRosterV1 *t=table();return t && *t->last>kGateLast?t->kind[n]:0u;
}
inline unsigned kind(unsigned n) {return !n?0u:n<=kCityLast?5u:n<=kGateLast?6u:extra(n);}
inline bool city(unsigned n) {return kind(n)==5;}
inline bool gate(unsigned n) {return kind(n)==6;}
inline bool base(unsigned n) {return kind(n)!=0;}
// The last number a loop has to look at; the loop asks city() / gate() itself.
inline unsigned last() {const San14BaseRosterV1 *t=table();const unsigned n=t?*t->last:0u;return n>kGateLast && n<kSlots?n:kGateLast;}
inline unsigned last_city() {const unsigned n=last();return n>kGateLast?n:kCityLast;}
inline bool extended() {return last()>kGateLast;}
}
