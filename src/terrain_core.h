// Terrain engine service (interop ST, user 2026-11-16 "UI 진입점과 기능, 공용 엔진을 나눠서 의존"): the change/draw engine
// (terrain_render, terrain_foam, terrain_trees, water_diag, the collision-height link) is shared by its users and is on while ANY
// user is on. Users: 부동산 개발 real_estate.terrain_edit (its UI - the advisor-report button, the hex menu slots of core.stage "terrain_edit" and
// the .terrain sidecar - still follow terrain_edit alone) and the 4계절 disaster tiles season.season_tiles (flood / ice cells through
// terrain_edit::flood_sync). The adapter defines SAN14_TERRAIN_CORE_USERS with every user; a fixture that does not keeps the old
// single-user meaning (terrain_edit), so its mock flag struct needs no new member.
// 2026-12-04 (user 「맵에디터가 의존하는 … 부동산개발 … standalone으로 작동하게」): the scenario editor (SAN14_ScenarioEditor.dll,
// [scenario_editor] enabled) is a user too, and the engine may run without the convenience group for it: terrain_core_group() replaces the
// former `mod_features.convenience` term of the engine gates (adapter: convenience || scenario_editor; fixtures keep convenience alone).
#pragma once
#ifndef SAN14_TERRAIN_CORE_USERS
#define SAN14_TERRAIN_CORE_USERS (mod_features.terrain_edit)
#endif
#ifndef SAN14_TERRAIN_CORE_GROUP
#define SAN14_TERRAIN_CORE_GROUP (mod_features.convenience)
#endif
#define terrain_core_on() (SAN14_TERRAIN_CORE_USERS)
#define terrain_core_group() (SAN14_TERRAIN_CORE_GROUP)
