#pragma once
// Core services (docs/MODULARIZATION_PLAN.md W4-2..4-6). A service is a small ordered list that modules join through the generated
// registry (development/module_registry.json "subscriptions"), instead of the adapter naming each module. The lists are filled once
// at prepare time (before any hook is published), cleared on rollback, and only read afterwards: the per-call cost is the same
// loop-over-a-few-entries that the hard-coded calls were. Call order = (order, registration order); modules that need an explicit
// position carry an `order` constant (tests/core_services_fixture.cpp proves the historical sequences for every registration order).
#include <windows.h>
#include "core_module.h"
using Obj=unsigned char *;
struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11Texture2D;
struct D3D11_TEXTURE2D_DESC;
namespace services {
// A flag that is switched off (feature_guard_mismatch id) when the service's own guard fails: "service guard failure = all
// subscribers off".
struct Target {bool *flag;unsigned id;};
template<class Fn,unsigned N=8> struct Subscribers {
    struct Row {const char *owner;Fn fn;bool (*active)();unsigned order;};
    Row rows[N]={};unsigned count=0;
    Target fails[N]={};unsigned fail_count=0;
    // Stable insert by order: equal orders keep registration order.
    bool add(const char *owner,Fn fn,bool (*active)(),unsigned order) {
        if(count>=N)return false;
        unsigned at=count;
        while(at>0 && rows[at-1].order>order) {rows[at]=rows[at-1];--at;}
        rows[at]={owner,fn,active,order};++count;return true;
    }
    bool on_fail(bool *flag,unsigned id) {if(fail_count>=N)return false;fails[fail_count++]={flag,id};return true;}
    bool live(unsigned i) const {return !rows[i].active || rows[i].active();}
    bool any() const {for(unsigned i=0;i<count;++i)if(live(i))return true;return false;}
    // FNV over the owners in call order (svc_install log, compared with the fixture).
    unsigned order_hash() const {unsigned h=kModuleHashSeed;for(unsigned i=0;i<count;++i)h=module_name_hash(rows[i].owner,h);return h;}
    void clear() {count=0;fail_count=0;}
};
// map-tick: per-frame work on the game thread inside the map states' busy slot (installed by fast_menu).
using MapTick=void (*)();
inline Subscribers<MapTick,12> map_tick;
// compat1210c: GetTickCount64 of the first map-state frame (0 = no map yet); the FieldLeader3D wait counts its limit from here.
inline volatile LONG64 first_map_ms=0;
inline void run_map_tick() {
    if(!first_map_ms)InterlockedCompareExchange64(&first_map_ms,static_cast<LONG64>(GetTickCount64()),0);
    for(unsigned i=0;i<map_tick.count;++i)if(map_tick.live(i))map_tick.rows[i].fn();
}
// domestic-tick: GA 297070 (the per-city domestic tick). pre runs before the native tick, post after it for the subscribers whose
// pre ran. Failing guard of the hook switches all subscribers off.
struct DomesticTick {void (*pre)(Obj);void (*post)(Obj);};
inline Subscribers<DomesticTick> domestic_tick;
// appear-prefetch: frame hook of the army-appearance update (appear_batch) before its batch runs; face_keep subscribes to fetch the faces of the
// armies about to appear. Without a live subscriber the call does nothing (as the former direct call, which returned at once with face_prefetch off).
using AppearPrefetch=void (*)(Obj);
inline Subscribers<AppearPrefetch> appear_prefetch;
inline void run_appear_prefetch(Obj state) {for(unsigned i=0;i<appear_prefetch.count;++i)if(appear_prefetch.live(i))appear_prefetch.rows[i].fn(state);}
// ui-dialogs: users of the native dialog hooks (frame/controls/destroy slots of native_unified_dialogs.inl); the hooks are
// published only while a user is live. fn unused.
inline Subscribers<void (*)()> ui_dialogs;
// progress-flush: runs on the AI thread right after the timed original AI root (progress_native_ai); path_count flushes its per-thread
// counters here.
using ProgressFlush=void (*)();
inline Subscribers<ProgressFlush> progress_flush;
inline void run_progress_flush() {for(unsigned i=0;i<progress_flush.count;++i)if(progress_flush.live(i))progress_flush.rows[i].fn();}
// overlay: the shared Present overlay. gate = cheap "has something to draw" probe that lets draw() skip the frame; needs = per frame
// draw probe (null = always), draw = the work. flags: kContext needs a device context, kWindow binds the game window and records
// the buffer size first, kPerfTerrain is timed as terrain_us. input = window procedure hook (true = consumed).
enum : unsigned {kOverlayContext=1,kOverlayWindow=2,kOverlayPerfTerrain=4};
// Draw order constants (historical order of draw_locked).
enum : unsigned {kOverlayTerrain=10,kOverlayRoute=15,kOverlaySprites=20,kOverlayPreview=30,kOverlayDuel=35,kOverlayBriefing=40,kOverlayCompanion=41,kOverlayArmyLabel=45,kOverlayDelegate=47};   // kOverlayDelegate: 위임 메뉴·설정 창 (2026-12-08)   // kOverlayArmyLabel: hovered army mod journal (2026-12-07)   // kOverlayDuel: relay duel round number (local298)
// Entry-gate probe order constants (historical order of the gate in draw(): briefing, terrain, sprites, preview).
enum : unsigned {kGateBriefing=10,kGateCompanion=15,kGateTerrain=20,kGateRoute=25,kGateSprites=30,kGatePreview=40,kGateDuel=50,kGateArmyLabel=60,kGateDelegate=70};
// 위임 패널 (auto_commands, user 2026-12-08 「군사보고 형식으로」): the module sets these when it installs; the overlay row calls through them,
// so the generated row needs no symbol from a module that fixture builds leave out.
struct DelegatePanel {bool (*gate)();void (*draw)(ID3D11Device *,ID3D11DeviceContext *,ID3D11Texture2D *,const D3D11_TEXTURE2D_DESC &,bool);bool (*input)(HWND,UINT,WPARAM,LPARAM);};
inline DelegatePanel delegate_panel;
inline bool delegate_gate(){return delegate_panel.gate && delegate_panel.gate();}
inline void delegate_draw(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *b,const D3D11_TEXTURE2D_DESC &desc,bool rgba){if(delegate_panel.draw)delegate_panel.draw(d,c,b,desc,rgba);}
inline bool delegate_input(HWND h,UINT m,WPARAM w,LPARAM l){return delegate_panel.input && delegate_panel.input(h,m,w,l);}
struct OverlaySub {
    unsigned flags;unsigned gate_order;
    bool (*gate)();bool (*needs)();
    void (*draw)(ID3D11Device *,ID3D11DeviceContext *,ID3D11Texture2D *,const D3D11_TEXTURE2D_DESC &,bool);
    bool (*input)(HWND,UINT,WPARAM,LPARAM);
};
inline Subscribers<OverlaySub,16> overlay;   // 16 (2026-12-14): 8 built-in rows + room for package rows (core_ext.h)
// duel-grid (local236): the two duel layouts' hide (+0x40) and close (+0x28) slots belong to trait_hover (one owner per slot), while
// traits9_screens draws its own nine trait markers there. Each side fills its half after its own successful install, only on the UI
// thread: trait_hover's hide/close hooks call hide/close (traits9_screens: grid off / delete), traits9_screens calls note after
// drawing a duel grid (trait_hover: tooltip targets = the new markers). A null entry = that side is not installed (nothing happens).
struct DuelGrid {
    void (*hide)(Obj);void (*close)(Obj,uint64_t);                 // set by traits9_screens
    void (*note)(Obj owner,unsigned panel,Obj const *labels,const int *ids);   // set by trait_hover
};
inline DuelGrid duel_grid;
// collab unlock sweep (s57): the collab record slots' module sets it when it registers (SAN14F_modpack.dll through core.runtime bridge_cell),
// trait_hover runs it once at its first tick. Null = that module is not there (the records stay as the game loaded them).
inline void (*collab_bootstrap)()=nullptr;
// s60a: the diplomacy module (SAN14F_info.dll, core.runtime bridge_cell) sets it when it is installed: true = the final-phase CALL at 813A6D
// holds its own link with this displacement now. The briefing guard asks it. Null = nobody of ours redirects that CALL.
inline bool (*diplomacy_phase_link)(int redirected)=nullptr;
inline void reset_all() {map_tick.clear();domestic_tick.clear();appear_prefetch.clear();progress_flush.clear();ui_dialogs.clear();overlay.clear();duel_grid={};collab_bootstrap=nullptr;diplomacy_phase_link=nullptr;}
}
