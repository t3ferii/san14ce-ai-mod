#pragma once
// The consumers of the contracts between our DLLs (service_contracts.h), one place for all of them so a fixture can run them
// (tests/host_consumers_fixture.cpp). Each takes its contract from SAN14_Host.dll's broker; without a broker or without a provider on it
// the part behind the contract is simply not there (no start-menu row, no item trait, no redraw, no combat link).
// Refactor stage 3 (s70, 2026-12-16): until public v18.4 each consumer fell back to the other DLL's old export, found by DLL name. Those
// exports are gone with the fallback: the DLLs of one release are installed together (install_local.py, the installer), never mixed.
// State lives in the objects (one static object per use in the modules), the log goes to the caller's own log (Log).
#include <string>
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

// ---- title.forms (native_ccz_title.inl; original UI thread): the 「진형 규칙」 window. nullptr = no editor, no row.
inline const San14TitleFormsV1 *title_forms() {
    static host_services::Ref<San14TitleFormsV1> ref{SAN14_SVC_TITLE_FORMS,san14_title_forms_version};
    const San14TitleFormsV1 *t=ref.get(host_services::host());return t && t->ready && t->open && t->is_open && t->tick && t->leave?t:nullptr;
}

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

// ---- editor.texts (te1223; SAN14F_tactics.dll native_trait_hover.inl, SAN14F_merit.dll native_merit.inl; game UI thread): nullptr = no text of the scenario.
inline const San14EditorTextsV1 *editor_texts() {
    static host_services::Ref<San14EditorTextsV1> ref{SAN14_SVC_EDITOR_TEXTS,san14_editor_texts_version};
    return ref.get(host_services::host());
}
inline const wchar_t *written_tactic(unsigned id) {const San14EditorTextsV1 *t=editor_texts();return t && t->tactic?t->tactic(id):nullptr;}
inline const wchar_t *written_officer(unsigned number) {const San14EditorTextsV1 *t=editor_texts();return t && t->officer?t->officer(number):nullptr;}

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

// te1222-40: does the combat module put the bases beside the road into the lists of the attacking groups? No Host, no table, an older or
// other combat build without the function, 모드 전투 지휘 off or its hooks refused = no: the scenario editor does it (scenario_editor_march.h).
inline bool combat_marches() {const auto c=combat_fn(&San14CombatLinksV1::march_relays);return c.fn && c.fn();}

// ---- overlay.first (the scenario editor's services(), its first panel frame; game UI thread; refactor stage 4.7): the provider's
// install(). Returns what the editor logs (scenario_editor_services): 0 no Convenience on the broker, 1 no such function, 2 called.
inline unsigned overlay_first() {
    static host_services::Ref<San14OverlayFirstV1> ref{SAN14_SVC_OVERLAY_FIRST,san14_overlay_first_version};
    const San14OverlayFirstV1 *t=ref.get(host_services::host());
    if(!t)return 0;
    if(!t->install)return 1;
    t->install();return 2;
}

// ---- combat.reach (the scenario editor's formations, ships1226-16 and 24; game UI thread): hands the provider the function that says what the last 2C9080 of a thread was
// answered with, and says what comes of it: 0 no Convenience on the broker, 1 it does not hold the seven places now (three cells = two), 2 three cells work. Cheap: asked
// for every drawn page.
inline unsigned combat_reach(uint32_t (__cdecl *answer)()) {
    static host_services::Ref<San14CombatReachV2> ref{SAN14_SVC_COMBAT_REACH,san14_combat_reach_version};
    const San14CombatReachV2 *t=ref.get(host_services::host());
    if(!t || !t->set || !t->ready)return 0;
    t->set(answer);return t->ready()?2u:1u;
}

// ---- editor.forms (group board, route line, the sortie of 모드 전투 지휘; any thread): what stands in the place of a troop's formation. No editor, or no such edit in the
// game = what the callers did before.
inline const San14EditorFormsV1 *editor_forms() {
    static host_services::Ref<San14EditorFormsV1> ref{SAN14_SVC_EDITOR_FORMS,san14_editor_forms_version};
    return ref.get(host_services::host());
}
inline unsigned form_look(void *troop,unsigned was) {const San14EditorFormsV1 *t=editor_forms();return t && t->look && troop?t->look(troop):was;}   // a number of the original, or 100h | a ship of the editor
inline unsigned form_reach(void *troop) {const San14EditorFormsV1 *t=editor_forms();const int n=t && t->reach && troop?t->reach(troop):0;return n>0?static_cast<unsigned>(n):0u;}   // cells, 0 = ask the original
inline int form_value(unsigned force,unsigned place,unsigned stat,int was) {const San14EditorFormsV1 *t=editor_forms();const int n=t && t->value?t->value(force,place,stat):-1;return n<0?was:n;}

// ---- editor.matchup (native_damage_preview.inl; UI thread): the ordinary damage between two troops with the scenario's 진형 상성. No editor, nothing said = `was`.
inline int matchup_damage(void *from,void *to,int was) {
    static host_services::Ref<San14EditorMatchupV1> ref{SAN14_SVC_EDITOR_MATCHUP,san14_editor_matchup_version};
    const San14EditorMatchupV1 *t=ref.get(host_services::host());return t && t->damage && from && to?t->damage(from,to,was):was;
}

// ---- editor.strikes (native_campaign.inl; AI thread): 1 / 0 = the troop could / could not attack `to` from `from`; -1 = no editor, or its formation attacks the original's cells.
inline int form_strikes(void *troop,unsigned from,unsigned to) {
    static host_services::Ref<San14EditorStrikesV1> ref{SAN14_SVC_EDITOR_STRIKES,san14_editor_strikes_version};
    const San14EditorStrikesV1 *t=ref.get(host_services::host());return t && t->troop && troop?t->troop(troop,from,to):-1;
}

// ---- editor.rivers (native_river_castles.inl; AI thread): what the scenario says about 조타 ships. No editor = nothing is said.
struct Rivers {const volatile uint8_t *castle=nullptr,*closed=nullptr;unsigned helped=0,stamp=0;};
inline Rivers editor_rivers() {
    static host_services::Ref<San14EditorRiversV1> ref{SAN14_SVC_EDITOR_RIVERS,san14_editor_rivers_version};
    const San14EditorRiversV1 *t=ref.get(host_services::host());Rivers r;
    if(t && t->castle && t->closed && t->helped && t->stamp) {r.castle=t->castle;r.closed=t->closed;r.helped=*t->helped;r.stamp=*t->stamp;}
    return r;
}

// ---- editor.faces (own_face.inl of the group board and of the report; their worker threads): where the small picture of a scenario's own face lies. No editor = empty: the game shows
// its stand-in then, and so do they.
inline std::wstring shared_face(unsigned face) {
    static host_services::Ref<San14EditorFacesV1> ref{SAN14_SVC_EDITOR_FACES,san14_editor_faces_version};
    const San14EditorFacesV1 *t=ref.get(host_services::host());wchar_t at[1024];
    const uint32_t n=t && t->small_file?t->small_file(face,at,1024):0u;return n && n<1024?std::wstring(at,n):std::wstring();
}

// ---- traits.extra (traits1227-6; every feature that shows an officer's traits; any thread). The original's own functions answer with our numbers by themselves
// (232030, 2346A0): these are for code that reads the slots or the table of the original itself. No package, switch off = the original's answer.
inline const San14ExtraTraitsV1 *extra_traits() {
    static host_services::Ref<San14ExtraTraitsV1> ref{SAN14_SVC_EXTRA_TRAITS,san14_extra_traits_version};
    const San14ExtraTraitsV1 *t=ref.get(host_services::host());return t && t->ready && t->ready()?t:nullptr;
}
// What stands in slot k of an officer (`person` his record, `slot` the number his slot holds): ours when the cell of the slot counts.
inline unsigned officer_trait(const uint8_t *person,unsigned k,unsigned slot) {
    const San14ExtraTraitsV1 *t=person?extra_traits():nullptr;if(!t || k>=t->row_cells)return slot;
    const unsigned number=*reinterpret_cast<const uint16_t *>(person+0x10);if(number>=t->people)return slot;
    const San14ExtraTraitCellV1 c=t->rows[number*t->row_cells+k];return c.extra && c.base==slot?c.extra:slot;
}
inline unsigned officer_trait(const uint8_t *person,unsigned k) {return officer_trait(person,k,reinterpret_cast<const uint16_t *>(person+0x118)[k]);}
// The record of a number of ours, nullptr for the original's numbers and without the package.
inline uint8_t *extra_trait(unsigned number) {
    const San14ExtraTraitsV1 *t=number>355?extra_traits():nullptr;
    return t && number>=t->first && number<=t->last?t->objects+static_cast<size_t>(number-t->first)*t->object_size:nullptr;
}
// The record of any number: the table of the original (`root` = its world), ours beside it. nullptr = there is none.
inline uint8_t *trait_record(uint8_t *root,unsigned number) {
    constexpr uintptr_t offset=0x7DD18;   // the table of 356 in the world
    return number>355?extra_trait(number):root?*reinterpret_cast<uint8_t **>(root+offset+static_cast<size_t>(number)*8):nullptr;
}
// The number to compare with one of the original's: what one of ours was made after, 0 for one made from nothing.
inline unsigned trait_base(unsigned number) {
    const San14ExtraTraitsV1 *t=number>355?extra_traits():nullptr;return number<=355?number:t && number>=t->first && number<=t->last?t->bases[number]:0u;
}
// The number whose name stands at this address among ours, 0 = none (the game hands a name on as the address in the record).
inline unsigned extra_trait_named(const void *name) {
    const San14ExtraTraitsV1 *t=name?extra_traits():nullptr;if(!t)return 0;
    const uintptr_t at=reinterpret_cast<uintptr_t>(name)-reinterpret_cast<uintptr_t>(t->objects);
    return at<static_cast<uintptr_t>(t->last-t->first+1)*t->object_size && at%t->object_size==0x10?t->first+static_cast<unsigned>(at/t->object_size):0u;
}

// ---- tactics.extra (traits1227-6; any thread). The original's own functions answer with our numbers by themselves (22BD60 officer, slot; 93770 has he this one): these are for
// code that reads the slots or the table of the original itself. No package, switch off = the original's answer.
inline const San14ExtraTacticsV1 *extra_tactics() {
    static host_services::Ref<San14ExtraTacticsV1> ref{SAN14_SVC_EXTRA_TACTICS,san14_extra_tactics_version};
    const San14ExtraTacticsV1 *t=ref.get(host_services::host());return t && t->ready && t->ready()?t:nullptr;
}
// What stands in slot k of an officer (`person` his record).
inline unsigned officer_tactic(const uint8_t *person,unsigned k) {
    if(!person || k>=10)return 0;
    const unsigned slot=person[0x130+k],number=*reinterpret_cast<const uint16_t *>(person+0x10);const San14ExtraTacticsV1 *t=extra_tactics();
    if(!t || k>=t->row_cells || number>=t->people)return slot;
    const San14ExtraTacticCellV1 c=t->rows[number*t->row_cells+k];return c.extra && c.base==slot?c.extra:slot;
}
// What stands in slot k (0..2) of a troop; `place` = its place in the table of the world (22F4A0).
inline unsigned troop_tactic(const uint8_t *troop,unsigned place,unsigned k) {
    if(!troop || k>=3)return 0;
    const unsigned slot=troop[0x1D+k];const San14ExtraTacticsV1 *t=extra_tactics();if(!t || place>=t->armies)return slot;
    const San14ExtraTacticCellV1 c=t->army_rows[place*t->army_cells+k];return c.extra && c.base==slot?c.extra:slot;
}
// The record of a number of ours, nullptr for the original's numbers and without the package.
inline uint8_t *extra_tactic(unsigned number) {
    const San14ExtraTacticsV1 *t=number>255?extra_tactics():nullptr;
    return t && number>=t->first && number<=t->last?t->objects+static_cast<size_t>(number-t->first)*t->object_size:nullptr;
}
// The number of a record of ours, 0 = it is none of them.
inline unsigned extra_tactic_number(const void *record) {
    const San14ExtraTacticsV1 *t=record?extra_tactics():nullptr;if(!t)return 0;
    const uintptr_t at=reinterpret_cast<uintptr_t>(record)-reinterpret_cast<uintptr_t>(t->objects);
    return at<static_cast<uintptr_t>(t->last-t->first+1)*t->object_size && at%t->object_size==0?t->first+static_cast<unsigned>(at/t->object_size):0u;
}
// The number whose name stands at this address among ours, 0 = none (extra_trait_named).
inline unsigned extra_tactic_named(const void *name) {return name?extra_tactic_number(static_cast<const uint8_t *>(name)-0x10):0u;}
// The number to compare with one of the original's: what one of ours was made after, 0 = there is no such tactic.
inline unsigned tactic_base(unsigned number) {
    const San14ExtraTacticsV1 *t=number>255?extra_tactics():nullptr;return number<=200?number:t && number>=t->first && number<=t->last?t->bases[number]:0u;
}
}
