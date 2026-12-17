#pragma once
// Shared by the military report (writer) and terrain edit (reader). Owned by
// advisor-briefing so the code dependency direction matches the installer
// Requires row: terrain edit needs the report UI that arms a city.
#include <stdint.h>
namespace terrain_edit {
struct AdvisorCity {void *city,*area;uint64_t armed_ms;};   // the city the report opened and its main area; game thread only
inline AdvisorCity advisor_city_cell={};   // both sides run in SAN14F_advisor.dll since s63c
inline AdvisorCity *advisor_city() {return &advisor_city_cell;}
}
