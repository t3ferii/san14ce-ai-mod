#pragma once
// Cells of SAN14_Convenience.dll that the moved 능력치 200 · 개성 9칸 code shares with code that stayed there (refactor s57, core.runtime
// bridge_cell; docs/PACKAGE_RULES.md 1.8 and 1.12). SPLIT_PACKAGE translation units only, after package_core.h and before the moved .inl: the
// names are the convenience module's, so the moved text is unchanged. person_list_tables.h does the same for the list tables.
//  - services::duel_grid: trait_hover (SAN14F_tactics.dll since s62c) owns the duel layouts' hide and close slots and the tooltips, traits9_screens (here)
//    draws the nine markers (core_services.h). Both packages include this header; the cells stay the convenience module's.
//  - services::collab_bootstrap: set by SAN14F_modpack.dll, run by trait_hover's first tick.
//  - scenery_collect_live: the advisor briefing's topic 「명승지 발견」. Unbound = 0, the game's own scenery scene.
#ifndef SPLIT_PACKAGE
#error "modpack_bridge.h belongs to SPLIT_PACKAGE translation units"
#endif
namespace services {
struct DuelGrid {
    FnCell<void (*)(Obj)> hide{"duel_grid.hide"};
    FnCell<void (*)(Obj,uint64_t)> close{"duel_grid.close"};
    FnCell<void (*)(Obj owner,unsigned panel,Obj const *labels,const int *ids)> note{"duel_grid.note"};
};
inline DuelGrid duel_grid;
inline FnCell<void (*)()> collab_bootstrap{"collab.bootstrap"};
}
struct SceneryLive {
    operator LONG() const {void **c=services::bridge_cell("scenery_collect_live");return c?*reinterpret_cast<const volatile LONG *>(c):0;}
};
inline constexpr SceneryLive scenery_collect_live{};
#ifndef NO_RUNTIME_LOG
// Bit per borrowed cell that is there (63 = all): an unbound one fails silently (no nine-trait columns in the officer filter's copy, no
// duel marker clean-up, the game's own scenery scene), so the log has to tell.
inline unsigned modpack_bridge_bound() {
    unsigned bound=0,bit=1;
    for(const char *name:{"duel_grid.hide","duel_grid.close","duel_grid.note","collab.bootstrap","person_list_tables.traits9","scenery_collect_live"}) {
        if(services::bridge_cell(name))bound|=bit;
        bit<<=1;
    }
    return bound;
}
#endif
