// SAN14F_encircle.dll: the 포위점령 helper (encircle1218, 2026-12-18; docs/PACKAGE_RULES.md 2). Three Layout hooks of its own
// (the button in the row at the upper right, encirclebtn1224; the map's cell layers, uiview1226-13), a map tick
// (core.map_tick), an overlay with input (core.overlay) and the convenience module's input hold (package_ui_links.h). The rules are the
// shared header encircle_core.h. Without this DLL or with the switch off nothing is read or drawn.
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
#include "package_ui_links.h"
#include "native_layout_client.inl"
#include "native_encircle.inl"
namespace {
constexpr uint32_t kContext=1,kWindow=2;
bool __cdecl active() {return package_core::ensure_bound() && (mod_features.encircle_helper || encircle::hold_mode || encircle::ground.any());}   // switched off while holding or painted: gate() lets go, the tick takes the areas back
void __cdecl tick() {if(package_core::ensure_bound())encircle::map_tick();}
bool __cdecl gate() {return package_core::ensure_bound() && encircle::gate();}
void __cdecl draw(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC *desc,bool) {
    if(package_core::ensure_bound())encircle::draw(d,c,back,*desc);
}
bool __cdecl input(void *window,uint32_t message,uintptr_t wparam,intptr_t lparam) {
    return package_core::ensure_bound() && encircle::input(static_cast<HWND>(window),message,wparam,lparam);
}
const San14CoreTickV1 map_tick={sizeof(San14CoreTickV1),"encircle",40,&active,&tick};
const San14CoreOverlayV1 overlay={sizeof(San14CoreOverlayV1),"encircle",50,kContext|kWindow,5,&active,&gate,&gate,&draw,&input};   // gate first: it lets the input go
const San14CoreModuleV1 rows[]={{sizeof(San14CoreModuleV1),"encircle-helper","encircle",&package_core::run<&encircle::install>}};
bool __cdecl start(const San14HostApiV1 *host) {
    if(!host || host->size<offsetof(San14HostApiV1,ext_add)+sizeof(host->ext_add) || !host->ext_add)return false;
    if(host->ext_add("encircle",SAN14_EXT_CORE_MAP_TICK,san14_core_ext_version,&map_tick,sizeof(map_tick))<=0 ||
       host->ext_add("encircle",SAN14_EXT_CORE_OVERLAY,san14_core_ext_version,&overlay,sizeof(overlay))<=0)return false;
    return package_core::start_rows(host,"encircle",rows);
}
const San14FeatureDescV1 desc={sizeof(San14FeatureDescV1),san14_package_abi,"encircle",&start};
}
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {return abi==san14_package_abi?&desc:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
