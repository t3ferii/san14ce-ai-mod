#pragma once
// The report (군사의 열흘 보고, SAN14F_advisor.dll) as SAN14_Convenience.dll calls it (refactor s63c, 2026-12-16; docs/PACKAGE_RULES.md 1.17).
// Owned by advisor-briefing. The package sets the cell in its stage (package_advisor.cpp), the hub reads it (advisor_briefing_stage.h).
// Plain C only; no exception crosses.
#include <stdint.h>
namespace advisor_report_bridge {
struct Report {
    uint32_t size;
    void (__cdecl *hud)(uint8_t *layout,bool eligible,bool modal);   // the main HUD frame (advisor_hud::frame)
    bool (__cdecl *add_item)(const wchar_t *text);   // a line of the mod's own for the report; false = not taken
    void (__cdecl *publish_late)();   // after the integrated patch's check: the one deferred link
    bool (__cdecl *settled)();        // compat1212-09: false = a link goes in later from a worker
};
#ifndef SPLIT_PACKAGE
inline const Report *report=nullptr;   // core.runtime bridge_cell "advisor_briefing.report"
#endif
}
