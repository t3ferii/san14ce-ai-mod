// core.stage "terrain_edit" (refactor s63b, 2026-12-16; docs/PACKAGE_RULES.md 1.12, 1.17): the six vtable slots of the 부동산 개발 editing
// screen (native_terrain_edit_ui.inl), the former split_pointers rows. The convenience module asks for them at its own places
// (src/terrain_edit_stage.h there, part bits in terrain_edit_bridge.h). Compiled into SAN14F_advisor.dll and, for the mock game image, into
// the split fixtures. Direct patches, not Layout rows, as before the move; the hub opens the journal scope and logs each step.
// The tree menu build slot (143F950) also carries the 내정 단축 rows of the city menu (ui1213-2), so it goes in for either switch.
struct TerrainScreenSlot {uint32_t part;unsigned slot,original;void *replacement;};
static const TerrainScreenSlot terrain_screen_slots[]={
    {terrain_edit_parts::kDomesticClick,GA(GA_14503D8),GA(GA_7A9D40),reinterpret_cast<void *>(&terrain_edit::domestic_click)},
    {terrain_edit_parts::kHexState,GA(GA_1444140),GA(GA_726AE0),reinterpret_cast<void *>(&terrain_edit::hex_menu_state)},
    {terrain_edit_parts::kHexExit,GA(GA_1444148),GA(GA_720530),reinterpret_cast<void *>(&terrain_edit::hex_menu_exit)},
    {terrain_edit_parts::kHexClick,GA(GA_1450DB0),GA(GA_7A9F40),reinterpret_cast<void *>(&terrain_edit::hex_menu_click)},
    {terrain_edit_parts::kHexHint,GA(GA_1450DE8),GA(GA_7AB260),reinterpret_cast<void *>(&terrain_edit::hex_menu_hint)},
    {terrain_edit_parts::kMenuBuild,GA(GA_143F950),GA(GA_6ED8A0),reinterpret_cast<void *>(&terrain_edit::menu_build)}};
// Guards only (nothing to prepare): the slots asked for, and with kBytes every byte the screen relies on. Unresolved address = skipped.
uint32_t terrain_screen_prepare(uint32_t parts) {
    if(!(parts&terrain_edit_parts::kGuard))return 0;
    uint32_t failed=0;
    for(const auto &s:terrain_screen_slots)
        if((parts&s.part) && s.slot && s.original && slot_value(s.slot)!=image+s.original)failed|=s.part;
    if((parts&terrain_edit_parts::kBytes) && !terrain_edit_guards_match())failed|=terrain_edit_parts::kBytes;
    return failed;
}
uint32_t terrain_screen_publish(uint32_t parts) {
    uint32_t failed=0;
    if(parts&terrain_edit_parts::kRestore) {
        for(const auto &s:terrain_screen_slots)if((parts&s.part) && s.slot && s.original)restore_pointer(s.slot,s.original,s.replacement);
        return 0;
    }
    terrain_edit::bind_screen();   // the engine's resets reach this screen before any of its hooks can run
    for(const auto &s:terrain_screen_slots)
        if((parts&s.part) && s.slot && s.original && !patch_pointer(s.slot,s.original,s.replacement))failed|=s.part;
    return failed;
}
