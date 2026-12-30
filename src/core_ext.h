#pragma once
// core.* extension points (refactor stage 1.5, 2026-12-14; contracts in service_contracts.h): at prepare, after the built-in modules joined
// the core_services.h lists (module_subscribe_all, generated) and before the svc_install logs, SAN14_Convenience.dll takes every entry
// that a feature package (SAN14F_*.dll) registered on SAN14_Host.dll into the same lists, by the same rules (order, then registration
// order; the built-in rows were added first, so they come first among equal orders). Nothing registered (every install today) = the
// lists, the svc_install hashes and every call are exactly as before.
// Rows are taken once per prepare: the lists are read without a lock afterwards (core_services.h), so a later ext_add waits for the next
// start and a withdrawn entry keeps its row until then (a package turns its work off through active(); its DLL is pinned by ext_add).
// An entry is refused (counted, not taken) when its table is older than the fields read here, its owner is not 1..31 printable ASCII
// characters, its work function is null, or the list is full. Overlay entries go through kOverlaySlots fixed thunks because a package
// takes the texture description by pointer (C ABI) while the built-in rows take it by reference; the thunks also let the row's input
// take the window procedure's types.
#include "core_services.h"
#include "host_services.h"
#include "service_contracts.h"
namespace core_ext {
struct Taken {unsigned map_tick,domestic_tick,appear_prefetch,progress_flush,overlay,refused;};
inline bool owner_ok(const char *owner) {
    if(!owner)return false;
    unsigned n=0;
    for(;owner[n];++n)if(n>=31 || static_cast<unsigned char>(owner[n])<0x20 || static_cast<unsigned char>(owner[n])>0x7E)return false;   // as Host's names
    return n>0;
}
constexpr unsigned kOverlaySlots=5;
inline const San14CoreOverlayV1 *overlay_slot[kOverlaySlots];
template<unsigned I> void overlay_draw(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *b,const D3D11_TEXTURE2D_DESC &desc,bool rgba) {
    overlay_slot[I]->draw(d,c,b,&desc,rgba);
}
template<unsigned I> bool overlay_input(HWND window,UINT message,WPARAM wparam,LPARAM lparam) {
    return overlay_slot[I]->input(window,message,wparam,lparam);
}
using OverlayDraw=decltype(services::OverlaySub::draw);
using OverlayInput=decltype(services::OverlaySub::input);
constexpr OverlayDraw kOverlayDraw[kOverlaySlots]={&overlay_draw<0>,&overlay_draw<1>,&overlay_draw<2>,&overlay_draw<3>,&overlay_draw<4>};
constexpr OverlayInput kOverlayInput[kOverlaySlots]={&overlay_input<0>,&overlay_input<1>,&overlay_input<2>,&overlay_input<3>,&overlay_input<4>};
// Every entry of one point that is new enough for T (host_services::list filters by size), in registration order. What does not fit into
// the 16 is added to refused (logged with svc_ext).
template<class T,int N> inline int entries(const San14HostApiV1 *a,const char *point,const T *(&out)[N],unsigned &refused) {
    unsigned over=0;
    const int n=host_services::list<T>(a,point,san14_core_ext_version,out,N,&over);
    refused+=over;
    return n;
}
// Takes the registered entries into the lists. a == nullptr (no broker) takes nothing.
inline Taken take_all(const San14HostApiV1 *a) {
    Taken t={};
    if(!host_services::available(a))return t;
    const San14CoreTickV1 *ticks[16];
    for(int i=0,n=entries(a,SAN14_EXT_CORE_MAP_TICK,ticks,t.refused);i<n;++i) {
        const San14CoreTickV1 &e=*ticks[i];
        if(owner_ok(e.owner) && e.run && services::map_tick.add(e.owner,e.run,e.active,e.order))++t.map_tick;else ++t.refused;
    }
    for(int i=0,n=entries(a,SAN14_EXT_CORE_PROGRESS_FLUSH,ticks,t.refused);i<n;++i) {
        const San14CoreTickV1 &e=*ticks[i];
        if(owner_ok(e.owner) && e.run && services::progress_flush.add(e.owner,e.run,e.active,e.order))++t.progress_flush;else ++t.refused;
    }
    const San14CoreCityTickV1 *cities[16];
    for(int i=0,n=entries(a,SAN14_EXT_CORE_DOMESTIC_TICK,cities,t.refused);i<n;++i) {
        const San14CoreCityTickV1 &e=*cities[i];
        if(owner_ok(e.owner) && (e.pre || e.post) && services::domestic_tick.add(e.owner,{e.pre,e.post},e.active,e.order))++t.domestic_tick;
        else ++t.refused;
    }
    const San14CoreStateV1 *states[16];
    for(int i=0,n=entries(a,SAN14_EXT_CORE_APPEAR_PREFETCH,states,t.refused);i<n;++i) {
        const San14CoreStateV1 &e=*states[i];
        if(owner_ok(e.owner) && e.run && services::appear_prefetch.add(e.owner,e.run,e.active,e.order))++t.appear_prefetch;else ++t.refused;
    }
    const San14CoreOverlayV1 *overlays[16];
    unsigned slot=0;
    for(int i=0,n=entries(a,SAN14_EXT_CORE_OVERLAY,overlays,t.refused);i<n;++i) {
        const San14CoreOverlayV1 &e=*overlays[i];
        if(!owner_ok(e.owner) || !e.draw || slot>=kOverlaySlots) {++t.refused;continue;}
        overlay_slot[slot]=&e;
        const services::OverlaySub sub={e.flags&(services::kOverlayContext|services::kOverlayWindow),e.gate_order,e.gate,e.needs,
                                        kOverlayDraw[slot],e.input?kOverlayInput[slot]:nullptr};
        if(services::overlay.add(e.owner,sub,e.active,e.order)) {++slot;++t.overlay;} else {overlay_slot[slot]=nullptr;++t.refused;}
    }
    return t;
}
inline unsigned taken(const Taken &t) {return t.map_tick+t.domestic_tick+t.appear_prefetch+t.progress_flush+t.overlay;}
}
