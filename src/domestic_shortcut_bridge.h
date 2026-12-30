#pragma once
// 내정 단축 (ui1213-2, user 2026-12-13): the city tree menu rows of src/native_domestic_shortcut.inl. The terrain editor owns the
// tree menu build slot (143F950 -> 6ED8A0, core.stage "terrain_edit" kMenuBuild); its menu_build_from hands the 13-row city menu
// (call returning to 732FC9) here. Owned by the domestic-shortcut module; native_terrain_edit_ui.inl includes it.
namespace domestic_shortcut_bridge {
// march1227-1: 거점 → 지역내정 leaves the camera where it is. The 거점 menu's opening names its city; the next 내정 entry uses the word up, so the
// 본성 menu's own opening of the same city moves the camera as the original does. (tests/layout_p3_fixture.cpp)
struct CameraHold {
    const void *city=nullptr;
    void opened(bool on,const void *c) {city=on?c:nullptr;}
    bool entered(const void *c) {const bool ours=city && city==c;city=nullptr;return ours;}
};
// One native tree menu row: 6ED8A0 copies 0x20 bytes per row (group, child, label, enabled, style, option, reserved).
struct Row {int group,child;const wchar_t *label;int enabled,style,option,reserved;};
static_assert(sizeof(Row)==32,"native tree menu row");
// The rows to build instead of the native ones (count in *out_count), or nullptr to keep them. Set by domestic_shortcut::install.
using CityRows=const Row *(*)(void *menu,const Row *rows,int count,int *out_count);
inline CityRows city_rows=nullptr;   // both sides run in SAN14F_advisor.dll since s63b
}
