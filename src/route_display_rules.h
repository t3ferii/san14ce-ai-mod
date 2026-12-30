#pragma once
// Which own armies the idle map shows (route_display; pure, tests/route_display_rules_fixture.cpp).
// report1222-9 (user 2026-12-22): the army under the mouse only. report1222-12 (user 2026-12-22 「본성에서 출진한 부대는 대기상태여도 표시되게」):
// also an ordered army still standing on its own base's cell (2CB6C0): there the mouse finds the base, never the army.
namespace route_display_rules {
inline bool shown(bool route,bool home,unsigned id,unsigned hover) {return route && id && (home || id==hover);}
inline bool bright(unsigned id,unsigned hover) {return id && id==hover;}   // yellow line, relays and the bright label; the others grey
}
