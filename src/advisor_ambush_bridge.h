#pragma once
// Owned by advisor-briefing (same pattern as advisor_terrain_bridge.h). The ambush module (installer Requires
// game_flow.advisor_briefing) plugs its monthly tick, blue head count and one-time proposal into the report here at
// install. nullptr = no ambush: the report and the head stay exactly as before (off = original).
// s62c (2026-12-16): ambush runs in SAN14F_tactics.dll and sets the briefing's cell through core.runtime bridge_cell, so the table is
// plain C: the report text is handed to the reader's own function instead of a std::wstring (docs/PACKAGE_RULES.md 1).
namespace advisor_bridge {
struct AmbushHooks {
    unsigned size;                // sizeof(AmbushHooks); another size = another build's table, the briefing leaves it alone
    void (*tick)();               // player frame, outside the progress phase
    unsigned (*badge)();          // blue count left of the head = pending proposals only (0 = none)
    bool (*offer_pending)();      // first head click of this turn opens the proposal
    void (*offer_shown)();
    void (*answer)(bool accept);  // 수락 / 거절
    unsigned (*offers)();         // pending proposals: the report shows a [군사 제안] button that reopens one (local63)
    unsigned (*tickets)();        // ready tickets (blue head count)
    void (*status)(void (*put)(void *ctx,const wchar_t *text),void *ctx);   // the [군사 제안] page: armies on an ambush + ready tickets;
                                  // nothing to say = put is not called (local67)
    unsigned (*offer_kind)();     // kind of the pending proposal: 0 ambush, 1 building destruction (destruction_ticket)
};
#ifdef SPLIT_PACKAGE
inline services::FnCell<const AmbushHooks *> ambush{"advisor_bridge.ambush"};   // the convenience module's cell (package_core.h)
#else
inline const AmbushHooks *ambush=nullptr;
#endif
}
