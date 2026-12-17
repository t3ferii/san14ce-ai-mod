#pragma once
// The calls between the terrain engine (native_terrain_edit.inl with the .terrain sidecar, SAN14_Convenience.dll) and the 부동산 개발 editing
// screen (native_terrain_edit_ui.inl, SAN14F_advisor.dll since s63b) (refactor stage 5, 2026-12-16; docs/PACKAGE_RULES.md 1.17). Owned by the
// engine's module. terrain_edit_parts: the part bits of core.stage "terrain_edit" (terrain_edit_stage.h, native_terrain_edit_stage.inl).
// C ABI: no std types and no exception across a call; everything runs on the game's UI thread or the save host's thread, as before.
#include <stdint.h>
namespace terrain_edit_bridge {
struct Engine {   // set by the engine
    uint32_t size;
    void (__cdecl *check_world)();
    void (__cdecl *apply_tile)(uint8_t *tile,unsigned terrain);
    unsigned (__cdecl *tile_hex)(uint8_t *tile);
    bool (__cdecl *occupied)(unsigned hex);
};
struct Screen {   // set by the screen: forget the calling thread's menu / highlight record (no game read or write)
    uint32_t size;
    void (__cdecl *reset_menu)();
    void (__cdecl *reset_highlight)();
};
#ifndef SPLIT_PACKAGE
inline const Engine *engine=nullptr;
inline const Screen *screen=nullptr;
#else   // the convenience module's cells (core.runtime bridge_cell)
inline services::FnCell<const Engine *> engine{"terrain_edit.engine"};
inline services::FnCell<const Screen *> screen{"terrain_edit.screen"};
#endif
}
namespace terrain_edit_parts {
constexpr uint32_t kDomesticClick=1u,kHexState=2u,kHexExit=4u,kHexClick=8u,kHexHint=16u,kMenuBuild=32u;   // the six slots, in this order
constexpr uint32_t kTerrainSlots=31u,kSlots=63u;
constexpr uint32_t kBytes=64u;   // guards only: every byte and pointer the screen relies on
constexpr uint32_t kAll=127u,kGuard=0x40000000u,kRestore=0x80000000u;
}
