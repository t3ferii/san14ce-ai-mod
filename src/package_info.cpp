// SAN14F_info.dll: the on-screen information bundle as a feature package (refactor stage 5, fifth bundle, 2026-12-16; docs/PACKAGE_RULES.md
// 1.6 to 1.13, 2 and 4.6). The moved text is the one SAN14_Convenience.dll compiled before the move, and the convenience table keeps its
// rows (name, place, switch) and runs the installs through core.module, inside the row's journal scope, so the order, the mod window's live
// switch and the log lines stay as they were. Without this DLL (load_list.ini off) the rows install nothing, as with their switch off, and
// the game's own code runs.
//  - s59a: damage_preview (예상 피해량, native_damage_preview.inl). Its two Layout rows (owner damage_preview, layout_registry.h) go through
//    the convenience module's client (PACKAGE_RULES 1.8). It shares no state with another module.
//  - s60a: diplomacy_intel (외교 반격, native_diplomacy_intel.inl). Its start-up guard stays in the convenience module; the briefing guard
//    there asks phase_link below whether the final-phase CALL is this module's (services::diplomacy_phase_link).
//  - s60a: army_label (부대 이름표, native_army_label.inl) and route_display (경로 표시, native_route_display.inl). Their map tick and overlay
//    entries (core.map_tick, core.overlay) keep the owner names and the order values of the convenience rows, so the lists and their hashes are
//    as before. army_label has no table row and either entry may be called with every row of this package off, so each callback binds
//    core.runtime itself (ensure_bound); unbound = nothing is drawn and nothing is read. The combat module is asked through Host's
//    combat.links. groupmove1224: group_board (부대 배치판, native_group_board.inl) was made here. report1222-3: the route editor's site and the sortie days hook (native_sortie_days.inl) are this DLL's own.
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
#include "native_layout_client.inl"
#include "native_damage_preview.inl"
#include "native_diplomacy_intel.inl"
#include "native_army_label.inl"
#include "native_sortie_days.inl"
#include "native_move_outline.inl"
#include "native_route_display.inl"
#include "package_ui_links.h"
#include "native_group_board.inl"
namespace {
services::FnCell<bool (*)(int)> diplomacy_phase_link{"diplomacy_intel.phase_link"};
// Was the loop over diplomacy_intel::links in the briefing guard (2026-12-07: found by its call site, not by its slot).
bool phase_link(int redirected) {
    for(const auto &owned:diplomacy_intel::links)
        if(owned.site==GA(GA_813A6D))return owned.published && owned.redirected==redirected;
    return false;
}
bool diplomacy_install() {
    const bool ok=diplomacy_intel::install();
    diplomacy_phase_link=&phase_link;   // a failed install leaves every link unpublished: the answer is no
    return ok;
}
bool route_install() {return route_display::install();}
// core.overlay flags and gate_order as the convenience rows had them (core_services.h kOverlayContext, kGateArmyLabel, kGateRoute).
constexpr uint32_t kContext=1,kWindow=2,kGateBoard=6,kGateRoute=25,kGateArmyLabel=60;
template<bool (*Probe)()> bool __cdecl bound() {return package_core::ensure_bound() && Probe();}
bool label_on() {return mod_features.army_mod_label;}
bool route_on() {return mod_features.route_display;}
bool board_on() {return mod_features.group_board || group_board::busy();}   // switched off while open: it lets the screen go
void __cdecl board_tick() {if(package_core::ensure_bound())group_board::map_tick();}
void __cdecl board_draw(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC *desc,bool) {
    if(package_core::ensure_bound())group_board::draw(d,c,back,*desc);
}
bool __cdecl board_input(void *window,uint32_t message,uintptr_t wparam,intptr_t lparam) {
    return package_core::ensure_bound() && group_board::input(static_cast<HWND>(window),message,wparam,lparam);
}
void __cdecl label_tick() {if(package_core::ensure_bound())army_label::map_tick();}
void __cdecl route_tick() {if(package_core::ensure_bound())route_display::map_tick();}
void __cdecl label_draw(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC *desc,bool rgba) {
    if(package_core::ensure_bound())army_label::draw(d,c,back,*desc,rgba);
}
void __cdecl route_draw(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC *desc,bool rgba) {
    if(package_core::ensure_bound())route_display::draw(d,c,back,*desc,rgba);
}
const San14CoreTickV1 ticks[]={{sizeof(San14CoreTickV1),"army_label",30,&bound<&label_on>,&label_tick},
                               {sizeof(San14CoreTickV1),"route_display",35,&bound<&route_on>,&route_tick},
                               {sizeof(San14CoreTickV1),"group_board",50,&bound<&board_on>,&board_tick}};
const San14CoreOverlayV1 overlays[]={
    {sizeof(San14CoreOverlayV1),"army_label",45,kContext,kGateArmyLabel,&bound<&label_on>,&bound<&army_label::gate>,&bound<&army_label::gate>,&label_draw,nullptr},
    {sizeof(San14CoreOverlayV1),"route_display",15,kContext,kGateRoute,&bound<&route_on>,&bound<&route_display::gate>,&bound<&route_display::needs>,&route_draw,nullptr},
    {sizeof(San14CoreOverlayV1),"group_board",47,kContext|kWindow,kGateBoard,&bound<&board_on>,&bound<&group_board::gate>,&bound<&group_board::gate>,&board_draw,&board_input}};
// Row owner = the moved module's id (Host owner of its core.module entry; tools/runtime_table.py counts one entry per moved module).
const San14CoreModuleV1 rows[]={{sizeof(San14CoreModuleV1),"damage-preview","damage_preview",&package_core::run<&damage_forecast::install>},
                                {sizeof(San14CoreModuleV1),"diplomacy-intel","diplomacy_intel",&package_core::run<&diplomacy_install>},
                                {sizeof(San14CoreModuleV1),"route-display","route_display",&package_core::run<&route_install>},
                                {sizeof(San14CoreModuleV1),"group-board","group_board",&package_core::run<&group_board::install>}};
bool __cdecl start(const San14HostApiV1 *host) {
    // The list entries first (as package_perf.cpp's flush): a refusal leaves no row of this package.
    if(!host || host->size<offsetof(San14HostApiV1,ext_add)+sizeof(host->ext_add) || !host->ext_add)return false;
    for(const San14CoreTickV1 &t:ticks)if(host->ext_add(t.owner,SAN14_EXT_CORE_MAP_TICK,san14_core_ext_version,&t,sizeof(t))<=0)return false;
    for(const San14CoreOverlayV1 &o:overlays)if(host->ext_add(o.owner,SAN14_EXT_CORE_OVERLAY,san14_core_ext_version,&o,sizeof(o))<=0)return false;
    return package_core::start_rows(host,"info",rows);
}
const San14FeatureDescV1 desc={sizeof(San14FeatureDescV1),san14_package_abi,"info",&start};
}
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {return abi==san14_package_abi?&desc:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
