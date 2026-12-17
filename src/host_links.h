#pragma once
// The consumers of the contracts between our DLLs (service_contracts.h), one place for all of them so a fixture can run them
// (tests/host_consumers_fixture.cpp). Each takes its contract from SAN14_Host.dll's broker; without a broker or without a provider on it
// the part behind the contract is simply not there (no start-menu row, no item trait, no redraw, no combat link).
// Refactor stage 3 (s70, 2026-12-16): until public v18.4 each consumer fell back to the other DLL's old export, found by DLL name. Those
// exports are gone with the fallback: the DLLs of one release are installed together (install_local.py, the installer), never mixed.
// State lives in the objects (one static object per use in the modules), the log goes to the caller's own log (Log).
#include "service_contracts.h"
#include "host_services.h"
namespace host_links {
using Log=void (*)(const char *event,unsigned a,unsigned b);

// ---- title.menu (SAN14_Convenience.dll native_ccz_title.inl; original UI thread, no locking).
// The first entry with all three functions (service_contracts.h), looked up again whenever the broker changed. Logged once when found,
// and once when the menu asked and there was none.
struct Title {
    const San14TitleEntryV1 *entry=nullptr;uint32_t seen=~0u;bool logged=false,logged_none=false;
    const San14TitleEntryV1 *find(Log log) {
        const San14HostApiV1 *api=host_services::host();
        if(!host_services::available(api))entry=nullptr;
        else {
            const uint32_t g=api->svc_generation();
            if(g!=seen) {
                seen=g;entry=nullptr;
                const San14TitleEntryV1 *list[4];
                const int n=host_services::list(api,SAN14_EXT_TITLE_MENU,san14_title_menu_version,list,4);
                for(int i=0;i<n && !entry;++i)if(list[i]->ready && list[i]->request && list[i]->idle)entry=list[i];   // one row: the first complete entry
            }
        }
        if(entry) {if(!logged) {logged=true;log("ccz_title_editor_link",1,1);}}
        else if(!logged_none) {logged_none=true;log("ccz_title_editor_link",0,0);}
        return entry;
    }
    bool on(Log log) {const San14TitleEntryV1 *e=find(log);return e && e->ready();}
    void idle(Log log) {if(const San14TitleEntryV1 *e=find(log))e->idle();}
    bool request(Log log) {const San14TitleEntryV1 *e=find(log);return e && e->request();}
};

// ---- item.extra_trait (SAN14_Convenience.dll native_awards.inl): the first nonzero answer of the entries, 0 = no trait.
struct ItemTrait {
    unsigned trait(unsigned kind,unsigned id) {
        const San14ItemTraitV1 *list[4];
        const int n=host_services::list(host_services::host(),SAN14_EXT_ITEM_TRAIT,san14_item_trait_version,list,4);
        for(int i=0;i<n;++i)if(list[i]->trait)if(const unsigned t=list[i]->trait(kind,id))return t;
        return 0;
    }
};

// ---- editor.session (SAN14_Convenience.dll scenario_editor_link.h; any thread: Present and the window procedure ask at once).
struct Session {
    host_services::Ref<San14EditorSessionV1> ref{SAN14_SVC_EDITOR_SESSION,san14_editor_session_version};
    bool active() {const San14EditorSessionV1 *s=ref.get(host_services::host());return s && s->active && s->active();}
};

// ---- terrain.marks (the scenario editor's flush; game UI thread): the provider's table, logged once when found; nullptr = none (yet).
struct Terrain {
    host_services::Ref<San14TerrainMarksV2> ref{SAN14_SVC_TERRAIN_MARKS,san14_terrain_marks_version};
    bool logged=false;
    static unsigned mask(const San14TerrainMarksV2 *t) {return (t->mark?1u:0u)|(t->marks?2u:0u)|(t->sync?4u:0u);}
    const San14TerrainMarksV2 *resolve(Log log) {
        const San14TerrainMarksV2 *t=ref.get(host_services::host());
        if(t && !logged) {logged=true;log("scenario_editor_terrain_link",mask(t),0);}
        return t;
    }
};

// ---- combat.links (ai-trace, ambush, army-label, the season rules, route-display, wall-age-save, the mod window's live link; refactor
// stage 4.7). One function of the combat module: the field of its table on the broker. loaded = the table is there (the combat module is
// on and offered it): the callers keep their "not there yet, ask again" and their log values (loaded for the module, fn for the
// function; a null field = this combat build has no such function). Any thread (army-label asks from Present).
inline const San14CombatLinksV1 *combat_links() {
    static host_services::Ref<San14CombatLinksV1> ref{SAN14_SVC_COMBAT_LINKS,san14_combat_links_version};
    return ref.get(host_services::host());
}
template<class F> struct CombatFn {bool loaded;F fn;};
template<class F> inline CombatFn<F> combat_fn(F San14CombatLinksV1::*field) {
    const San14CombatLinksV1 *t=combat_links();
    return t?CombatFn<F>{true,t->*field}:CombatFn<F>{false,nullptr};
}

// ---- overlay.first (the scenario editor's services(), its first panel frame; game UI thread; refactor stage 4.7): the provider's
// install(). Returns what the editor logs (scenario_editor_services): 0 no Convenience on the broker, 1 no such function, 2 called.
inline unsigned overlay_first() {
    static host_services::Ref<San14OverlayFirstV1> ref{SAN14_SVC_OVERLAY_FIRST,san14_overlay_first_version};
    const San14OverlayFirstV1 *t=ref.get(host_services::host());
    if(!t)return 0;
    if(!t->install)return 1;
    t->install();return 2;
}
}
