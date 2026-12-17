// SAN14F_duel.dll: the relay duel (릴레이 일기토, [extensions] duel_relay) as a feature package (2026-12-16, s64; docs/PACKAGE_RULES.md 1.6 to
// 1.9, 1.13, 1.18 and 2). The moved text is the one SAN14_Convenience.dll compiled before the move, and the convenience table keeps its row
// duel_multi (name, place, switch) and runs the install through core.module, inside the row's journal scope, so the order, the mod window's
// live switch, the late start with another mod's start check (native_split_install.inl split_ic_late_row) and the log lines stay as they
// were. Without this DLL (load_list.ini off) the row installs nothing, as with its switch off, and every duel is the game's own.
//  - native_duel_multi.inl: the CALLs of the duel scene, the extra riders, the waiting bars. Its one Layout row (the bars' UI owner, GA_82AF0F)
//    goes through the convenience module's client (PACKAGE_RULES 1.8).
//  - native_duel_manual.inl (duel_manual_script.h, duel_s11_rules.h): the relay itself (rounds, command window, settlement, camera).
//  - native_duel_digits.inl: the round number, the 투지 bars and the command window drawn in Present. Its core.overlay entry keeps the owner name
//    and the order values of the convenience row, so the list and its hash are as before. The entry is called with the switch off too, so each
//    callback binds core.runtime itself (ensure_bound); unbound = nothing is drawn.
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
#include "native_layout_client.inl"
#include "native_duel_digits.inl"
#include "native_duel_multi.inl"
#include "native_duel_manual.inl"
namespace {
// core.overlay flags and gate_order as the convenience row had them (core_services.h kOverlayContext, kGateDuel).
constexpr uint32_t kContext=1,kGateDuel=50;
template<bool (*Probe)()> bool __cdecl bound() {return package_core::ensure_bound() && Probe();}
bool relay_on() {return mod_features.duel_relay;}
void __cdecl digits_draw(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC *desc,bool) {
    if(package_core::ensure_bound())duel_digits::draw(d,c,back,*desc);
}
const San14CoreOverlayV1 digits={sizeof(San14CoreOverlayV1),"duel_digits",35,kContext,kGateDuel,&bound<&relay_on>,&bound<&duel_digits::gate>,
                                 &bound<&duel_digits::gate>,&digits_draw,nullptr};
// Row owner = the moved module's id (Host owner of its core.module entry; tools/runtime_table.py counts one entry per moved module).
const San14CoreModuleV1 rows[]={{sizeof(San14CoreModuleV1),"duel-relay","duel_multi",&package_core::run<&duel_multi::install>}};
bool __cdecl start(const San14HostApiV1 *host) {
    // The overlay entry first (as package_info.cpp): a refusal leaves no row of this package.
    if(!host || host->size<offsetof(San14HostApiV1,ext_add)+sizeof(host->ext_add) || !host->ext_add)return false;
    if(host->ext_add(digits.owner,SAN14_EXT_CORE_OVERLAY,san14_core_ext_version,&digits,sizeof(digits))<=0)return false;
    return package_core::start_rows(host,"duel",rows);
}
const San14FeatureDescV1 desc={sizeof(San14FeatureDescV1),san14_package_abi,"duel",&start};
}
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {return abi==san14_package_abi?&desc:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
