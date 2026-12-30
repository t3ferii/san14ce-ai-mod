#pragma once
// compat1211-13/20 (user 2026-12-11 「둘다 한빌드로 진행해봐」, 「설치기에서 설치한 항목에 대해서만 훅을 걸어두고 모드탭에서 그걸 켜고 끌 수
// 있게 A안처럼」, docs/SETTINGS_LIVE.md): a key changed in the in-game mod window takes effect in the running game, without a restart.
//  - The window lives on the title screen only, so a change lands while no map, AI turn or screen of the game runs.
//  - Only the keys of kLive change at run time (LIVE_KEYS in tools/gen_installer_catalog.py -> catalog flag RowLive;
//    tests/verify_settings_live.py keeps the three equal). Hooks are installed at start only for the keys that are on then (the
//    installer's choice, as before); every hook entry and service of a live key reads its switch on each use and calls the original
//    when it is off (plan A: no hook is removed or written at run time).
//  - The rule for every live key: value = (file says on) && (on after this run's start guards). A key that started off, or that a
//    guard / address gate / refused hook switched off, stays off until the next launch; switching it off and on again works.
//  - Keys with screen records (records != 0) also point their ScreenLayout records at the mod or the previous entry
//    (native_layout_residue.inl, convenience only): during the first title visit, and on a later one while the game holds none of the
//    group's records (refactor1214-18); the main-screen, speed and footer records stay ours and the screens hide our nodes while the
//    key is off (refactor1214-19), so those keys switch at every title. Otherwise such a key keeps its value until the next launch. Keys that share a group (the two
//    delegation keys) move it only when the first of them comes on or the last one goes off.
//  - compat1211-21 (user 2026-12-11 「기존코드를 고쳐서라도 실시간으로 훅을 걸고 끄는 방법을 찾아줘」): keys with a row (convenience module
//    rows of native_split_install.inl kSplitLiveRows) really take their hooks out and put them back (patch_journal.h replay, Layout
//    unhook / rehook); a row that was off at start installs at the first switch-on (address gates and its guard first). Such keys work
//    both ways, also when they started off. A row that cannot switch keeps its keys as they were (settings_live_held).
//  - Every other key waits for the next launch (the window says so).
// Included at the end of native_core.inl. The combat module watches the generation (settings_live_signal.h); the convenience
// module, which also holds the mod window, applies at once inside the window's save.
#include "settings_live_signal.h"
namespace settings_live {
// also (compat1211-24): copies the fields that ride with the key (its derived values, numbers and children: duel_relay_join,
// band_troops, path_alt ...) from a fresh parse; they follow while the key is on, also when only a number changed.
struct Key {const wchar_t *section,*key;bool ModFeatures::*field;unsigned char records;const char *row;
            void (*also)(ModFeatures &,const ModFeatures &);
            bool ModFeatures::*parent=nullptr;};   // hireadv1218-20: a live child of another live key listed before it: never on without it
// Riding fields (compat1211-24): derived values and children copied from a fresh parse with their key.
inline void also_duel(ModFeatures &d,const ModFeatures &s) {d.duel_relay_gap=s.duel_relay_gap;d.duel_relay_join=s.duel_relay_join;d.duel_relay_cam=s.duel_relay_cam;}
inline void also_officer_quick(ModFeatures &d,const ModFeatures &s) {d.area_direct=s.area_direct;}   // march1227-1
inline void also_drag(ModFeatures &d,const ModFeatures &s) {d.drag_learn_multi=s.drag_learn_multi;}
inline void also_ambush(ModFeatures &d,const ModFeatures &s) {d.destruction_ticket=s.destruction_ticket;}
inline void also_briefing(ModFeatures &d,const ModFeatures &s) {d.briefing16=s.briefing16;}   // compat1212-09: folded into the key
inline void also_bands(ModFeatures &d,const ModFeatures &s) {d.band_troops=s.band_troops;d.band_morale=s.band_morale;}
inline void also_traits(ModFeatures &d,const ModFeatures &s) {d.region_officer_traits=s.region_officer_traits;}
inline void also_domestic(ModFeatures &d,const ModFeatures &s) {d.domestic_free=s.domestic_free;}
inline void also_population(ModFeatures &d,const ModFeatures &s) {d.population_rate=s.population_rate;}
inline void also_awards_ai(ModFeatures &d,const ModFeatures &s) {d.awards_v16=s.awards_v16;d.awards_horse=s.awards_horse;}   // refactor1214-59: folded 2026-12-07
inline void also_injury(ModFeatures &d,const ModFeatures &s) {d.injury_herbal=s.injury_herbal;}
inline void also_merit(ModFeatures &d,const ModFeatures &s) {d.merit_troops_level=s.merit_troops_level;}
inline void also_ramp(ModFeatures &d,const ModFeatures &s) {d.adjacency_ramp_choice=s.adjacency_ramp_choice;}   // adjramp1226: the days ride the switch
inline void also_battle_rules(ModFeatures &d,const ModFeatures &s) {d.expert_ingame=s.expert_ingame;}
inline void also_tactic_rate(ModFeatures &d,const ModFeatures &s) {d.ai_tactic_rate_mode=s.ai_tactic_rate_mode;}   // 2026-12-12: 1 / 2 rides the switch
// compat1211-25: the combat module's two folded keys (native_core.inl: their derived switches)
inline void also_aggression(ModFeatures &d,const ModFeatures &s) {
    d.ai_max_aggression=s.ai_max_aggression;d.ranged_facility_kill=s.ranged_facility_kill;
    d.attack_eval70=s.attack_eval70;d.retreat_eval60=s.retreat_eval60;d.siege_guard=s.siege_guard;
}
inline void also_neutral_wall(ModFeatures &d,const ModFeatures &s) {
    d.obstacle=s.obstacle;d.path_wall=s.path_wall;d.wall_age_pick=s.wall_age_pick;d.wall_hold_chase=s.wall_hold_chase;
    d.path_wall_siege=s.path_wall_siege;
}
inline void also_performance(ModFeatures &d,const ModFeatures &s) {
    d.fast_menu=s.fast_menu;d.area_index=s.area_index;d.path_fast=s.path_fast;d.path_alt=s.path_alt;d.sort_cache=s.sort_cache;
    d.path_city_ring=s.path_city_ring;d.appear_batch=s.appear_batch;d.rank_fast=s.rank_fast;d.face_keep=s.face_keep;
    d.face_prefetch=s.face_prefetch;d.strategy_chain=s.strategy_chain;
}
// keep in step with LIVE_KEYS in tools/gen_installer_catalog.py. records: layout_residue group (1 speed, 2 auto, 3 officer, 4 lord,
// 5 adjacency); every field layout_residue::active() reads carries its group here (tests/verify_settings_live.py).
// row (compat1211-21): the convenience module row whose hooks follow the key (native_split_install.inl kSplitLiveRows); nullptr = the
// hooks stay as installed at start and their entries read the switch (the start-on rule below).
inline const Key kLive[]={
    // compat1211-25: row "combat" = the combat module decides (its journal rows and route_hook latches, native_split_install.inl
    // combat_live_*); the convenience module follows its answer through combat.links live(). Both ways, also when off at start.
    {L"combat",L"morale",&ModFeatures::morale,0,"combat"},
    {L"combat",L"retake_adjacent",&ModFeatures::retake_adjacent,0,"combat"},
    {L"combat",L"gate_intercept",&ModFeatures::gate_intercept,0,"combat"},
    {L"combat",L"helm_intercept",&ModFeatures::helm_intercept,0,"combat"},
    {L"combat",L"no_tribe_target",&ModFeatures::no_tribe_target,0,"combat"},
    {L"combat",L"tribe_full_sortie",&ModFeatures::tribe_full_sortie,0,"combat"},   // s68: sortie_dispatch reads it at every order
    {L"combat",L"ai_tactic_order",&ModFeatures::ai_tactic_order,0,"combat"},
    {L"combat",L"ai_tactic_rate",&ModFeatures::ai_tactic_rate,0,"combat",&also_tactic_rate},   // 2026-12-12 row kCombatTacticRate
    {L"combat",L"siege_detachments",&ModFeatures::siege_detachments,0,"combat"},
    {L"combat",L"officer_rotation",&ModFeatures::officer_rotation,0,"combat"},
    {L"combat",L"aggression",&ModFeatures::aggression,0,"combat",&also_aggression},
    {L"combat",L"neutral_wall",&ModFeatures::neutral_wall,0,"combat",&also_neutral_wall},
    {L"combat",L"computer_trade",&ModFeatures::computer_trade,0,"combat"},
    // compat1211-20: convenience switches whose hook entries / services read them (and move_estimate, combat sortie links)
    {L"officer_ui",L"move_estimate",&ModFeatures::move_estimate,0,"route_display"},
    {L"domestic",L"officer_quick",&ModFeatures::officer_quick,0,nullptr,&also_officer_quick}, // ui1213-2; every domestic_shortcut entry reads it
    {L"game_flow",L"speed_buttons",&ModFeatures::speed_buttons,1,"speed_buttons"},
    {L"officer_ui",L"officer_filter",&ModFeatures::officer_filter,3,"officer_filter"},
    {L"officer_ui",L"lord_change",&ModFeatures::lord_change,4,"lord_change"},
    {L"officer_ui",L"stat_exp",&ModFeatures::stat_exp,0,"stat_exp"},
    {L"officer_ui",L"dispatch_days",&ModFeatures::dispatch_days,0,"dispatch_days"},
    {L"officer_ui",L"damage_preview",&ModFeatures::damage_preview,0,"damage_preview"},
    {L"officer_ui",L"encircle_helper",&ModFeatures::encircle_helper,0,"encircle"},
    {L"officer_ui",L"group_board",&ModFeatures::group_board,0,"group_board"},
    {L"officer_ui",L"board_routes",&ModFeatures::board_routes,0,nullptr},   // read when 명령 결정 is pressed
    {L"officer_ui",L"route_display",&ModFeatures::route_display,0,"route_display"},
    {L"domestic",L"region_officers",&ModFeatures::region_officers,0,"region_officers"},
    {L"game_flow",L"occupy_fast",&ModFeatures::occupy_fast,0,"occupy_fast"},
    {L"game_flow",L"caravan_stay",&ModFeatures::caravan_stay,0,"caravan_stay"},
    {L"game_flow",L"hire_editor",&ModFeatures::hire_editor,0,"hire"},
    {L"game_flow",L"district_policy",&ModFeatures::district_intercept_block,0,nullptr},   // s65: read at the departure gate of either module
    {L"personnel",L"governor_lead",&ModFeatures::governor_lead,0,nullptr},
    {L"stratagem",L"building_destruction_all",&ModFeatures::building_destruction_all,0,"building_destruction"},
    {L"stratagem",L"building_destruction_boost",&ModFeatures::building_destruction_boost,0,"building_destruction"},
    {L"diplomacy",L"diplomacy_counterturn",&ModFeatures::diplomacy_counterturn,0,"diplomacy_intel"},
    // compat1211-24: rows that were next-launch before (number keys ride their fields: relay join, band troops / morale)
    {L"extensions",L"duel_relay",&ModFeatures::duel_relay,0,"duel_multi",&also_duel},
    {L"extensions",L"duel_relay_cam",&ModFeatures::duel_relay_cam,0,"duel_multi"},
    {L"officer_ui",L"mediation_plus",&ModFeatures::mediation_plus,0,"mediation_plus"},
    {L"officer_ui",L"drag_learn",&ModFeatures::drag_learn,0,"drag_learn",&also_drag},
    {L"officer_ui",L"tactic_priority",&ModFeatures::tactic_priority,0,"tactic_priority"},
    {L"game_flow",L"auto_search",&ModFeatures::auto_search,2,"auto_commands"},
    {L"game_flow",L"auto_reward",&ModFeatures::auto_reward,2,"auto_commands"},
    {L"game_flow",L"advisor_briefing",&ModFeatures::advisor_briefing,0,"advisor_briefing",&also_briefing},   // compat1212-09
    {L"game_flow",L"ambush",&ModFeatures::ambush,0,"ambush",&also_ambush},
    {L"ccz",L"bands",&ModFeatures::ccz_bands,0,"ccz_bands",&also_bands},
    {L"ccz",L"band_setting",&ModFeatures::ccz_bands,0,"ccz_bands",&also_bands},
    {L"ccz",L"ccz_block",&ModFeatures::ccz_block,0,"ccz_combat"},
    {L"ccz",L"ccz_critical",&ModFeatures::ccz_critical,0,"ccz_combat"},
    {L"extensions",L"battle_deaths",&ModFeatures::battle_deaths,0,"battle_deaths"},
    {L"groups",L"performance",&ModFeatures::performance,0,"performance",&also_performance},
    {L"domestic",L"region_officer_trait_text",&ModFeatures::region_officer_trait_text,0,"region_officers",&also_traits},
    // compat1211-24 core bundle (split_publish steps in their own journal rows; native_split_install.inl kCoreLiveRows)
    {L"personnel",L"recruit",&ModFeatures::recruit,0,"recruit",nullptr,&ModFeatures::advisor_briefing},
    {L"personnel",L"recruit_ai",&ModFeatures::recruit_ai,0,"recruit_ai"},
    {L"personnel",L"awards",&ModFeatures::awards,0,"awards"},
    {L"personnel",L"awards_ai",&ModFeatures::awards_ai,0,"awards_ai",&also_awards_ai},
    {L"officer_ui",L"loyalty",&ModFeatures::loyalty,0,"loyalty"},
    {L"domestic",L"domestic",&ModFeatures::domestic,0,"domestic",&also_domestic},
    {L"domestic",L"population",&ModFeatures::population,0,"population",&also_population},
    {L"personnel",L"injury",&ModFeatures::injury,0,"injury",&also_injury},   // compat1211-25
    {L"personnel",L"merit",&ModFeatures::merit,0,"merit",&also_merit},
    {L"battle_rules",L"battle_rules",&ModFeatures::battle_rules,5,"battle_rules",&also_battle_rules},
    {L"battle_rules",L"adjacency_ramp",&ModFeatures::adjacency_ramp,0,"adjacency_ramp",&also_ramp},
    {L"scenario_editor",L"pack_seungrii",&ModFeatures::pack_seungrii,0,"editor_reads"},   // map1224-57: no hook; the scenario editor reads the key at every scenario list
};
constexpr unsigned kLiveCount=static_cast<unsigned>(sizeof(kLive)/sizeof(kLive[0]));
constexpr unsigned kRecordGroups=6;   // layout_residue groups 1..5, 0 = no screen records
inline ModFeatures start{};       // mod_features after this run's guards (split_activate, narrowed again after the late rows)
// compat1211-24: the ini as parsed at begin() (bytes where it differs from start = what the start pass vetoed: guards, address gates,
// peer yields such as fast_menu beside FastMenu) and the previous parse (an unchanged key copies only the riding values the ini changed).
inline ModFeatures start_parse{};
// compat1211-25: the convenience module's read-back of every live row (patch_journal::verify); returns the places that differ.
inline unsigned (*verify_all)(unsigned *places)=nullptr;
inline ModFeatures last_parse{};
inline volatile LONG started=0;
inline volatile LONG title_visits=0;   // the title state built in this process (native_ccz_title.inl), 1 = the first visit
inline SRWLOCK apply_lock=SRWLOCK_INIT;
// Screen records (convenience: native_layout_residue.inl sets these). allowed: may this group switch now; set: point it (true = mod).
inline bool (*record_allowed)(unsigned group)=nullptr;   // per-dll: the combat DLL has no screen records
inline bool (*record_set)(unsigned group,bool mod)=nullptr;   // per-dll: the combat DLL has no screen records
// known (refactor1214-18): our entries of the group are in the game's index, so a change that cannot happen now works at the next launch.
inline bool (*record_known)(unsigned group)=nullptr;   // per-dll: the combat DLL has no screen records
// refactor1214-18: does any key of the record group have its switch on in this value list?
inline bool group_on(const bool (&v)[kLiveCount],unsigned g) {
    for(unsigned i=0;i<kLiveCount;++i)if(kLive[i].records==g && v[i])return true;
    return false;
}
// Pure decision: the new value of one live key.
inline bool decide(bool file_on,bool start_on) {return file_on && start_on;}
inline const Key *find(const wchar_t *section,const wchar_t *key) {
    for(const Key &k:kLive)if(!wcscmp(k.section,section) && !wcscmp(k.key,key))return &k;
    return nullptr;
}
// compat1211-21 (convenience): rows whose hooks the window takes out / puts back (native_split_install.inl). ready: may this key of
// the row change now; sync: the row's hooks follow its wanted() after the new switches (true = they match).
inline bool (*row_ready)(const char *row,bool ModFeatures::*field)=nullptr;
inline bool (*row_sync)(const char *row)=nullptr;
inline bool rowed(const Key &k) {return k.row && row_ready && row_sync;}
// The mod window: does a change of this key apply now? Row keys: the row can switch (both ways, also a key that started off);
// other keys: on at this start. Keys with screen records also need their records to be switchable (layout_residue::group_allowed).
inline bool now(const wchar_t *section,const wchar_t *key) {
    const Key *k=InterlockedCompareExchange(&started,0,0)?find(section,key):nullptr;
    if(!k)return false;
    if(rowed(*k)?!row_ready(k->row,k->field):!(start.*k->field))return false;
    return !k->records || (record_allowed && record_allowed(k->records));
}
// refactor1214-18: a key with screen records that cannot change now, but whose records are installed: the saved value applies at the
// next launch (the window shows such a row as 「다시 시작 후」; without the records only the installer can put them in).
inline bool later(const wchar_t *section,const wchar_t *key) {
    const Key *k=find(section,key);
    return k && k->records && record_known && record_known(k->records);
}
// compat1211-21: the value a live key has in this module now (1 / 0), -1 = not a live key (the window reads it back after a save).
inline int current(const wchar_t *section,const wchar_t *key) {
    const Key *k=find(section,key);
    return k?((mod_features.*k->field)?1:0):-1;
}
// compat1211-25: the key is the only switch of its field (a value-list row like merit / population, where 0 = off), so the window can
// read it back as on / off; a value row riding another row's switch (band_setting under bands) cannot.
inline bool sole(const wchar_t *section,const wchar_t *key) {
    const Key *k=find(section,key);
    if(!k)return false;
    unsigned same=0;for(const Key &o:kLive)if(o.field==k->field)++same;
    return same==1;
}
inline void put(const Key &k,bool value) {*reinterpret_cast<volatile bool *>(&(mod_features.*k.field))=value;}   // readers take it on their next use
// compat1211-25: the convenience module runs the combat module's apply first (SAN14CombatLive), so its row "combat" answers are final.
inline void (*pre_apply)(LONG generation)=nullptr;   // per-dll: only the convenience module runs another module first
// compat1212-01: a layer of ours over the hook slots steps aside while the switches move (the convenience module: the diagnostic trace's
// node wrappers, ai_trace::hold) - true before the first switch, false after the last.
inline void (*step_aside)(bool out)=nullptr;   // per-dll: the convenience module holds its trace before it calls the combat module's apply
inline LONG applied_generation=0;   // one apply per saved generation (the combat watcher and the window's direct call)
inline unsigned apply(LONG generation) {
    if(pre_apply)pre_apply(generation);
    AcquireSRWLockExclusive(&apply_lock);
    if(generation>0 && generation==applied_generation) {ReleaseSRWLockExclusive(&apply_lock);return 0;}
    if(generation>0)applied_generation=generation;
    if(step_aside)step_aside(true);
    ModFeatures fresh;
    load_mod_features_into(fresh);
    bool before[kLiveCount],next[kLiveCount],held_key[kLiveCount]={};
    unsigned on=0,off=0,held=0;
    const unsigned gen=static_cast<unsigned>(generation);
    const ModFeatures saved=mod_features;   // the riding fields come back from here when their key is held
    auto hold=[&](unsigned i) {
        ++held;log_event("settings_live_held",i,next[i]?1u:0u,gen);next[i]=before[i];held_key[i]=true;
        if(kLive[i].also)kLive[i].also(mod_features,saved);
    };
    for(unsigned i=0;i<kLiveCount;++i) {
        const Key &k=kLive[i];
        before[i]=mod_features.*k.field;
        const bool want=fresh.*k.field;
        next[i]=rowed(k)?want:decide(want,start.*k.field);
        if(!rowed(k) && want && !(start.*k.field))++held;   // started off: next launch
        if(next[i]==before[i])continue;
        if(rowed(k) && !row_ready(k.row,k.field))hold(i);
    }
    // refactor1214-18: the record groups whose screens change sides - the first key of the group comes on or the last one goes off. A
    // group that cannot move keeps every key of it that was about to change. A module without screens (the combat module: no record
    // functions) has nothing to move; its copies follow the file.
    bool flip[kRecordGroups]={};
    const bool screens=record_allowed && record_set;
    auto hold_group=[&](unsigned g) {
        flip[g]=false;
        for(unsigned i=0;i<kLiveCount;++i)if(kLive[i].records==g && next[i]!=before[i]){put(kLive[i],before[i]);hold(i);}
    };
    for(unsigned g=1;g<kRecordGroups;++g) {
        flip[g]=screens && group_on(next,g)!=group_on(before,g);
        if(flip[g] && !record_allowed(g))hold_group(g);
    }
    // 1. screen records of groups going off (the previous entries come back before the hooks go)
    for(unsigned g=1;g<kRecordGroups;++g)if(flip[g] && group_on(before,g) && !record_set(g,false))hold_group(g);
    // 2. the switches, then the fields riding with keys that are on (an install below may read them, e.g. drag_learn_multi)
    for(unsigned i=0;i<kLiveCount;++i)if(next[i]!=before[i])put(kLive[i],next[i]);
    // A switched key takes its whole riding set from the new parse; an unchanged key that is on only the riding values the ini changed
    // since the last parse. Either way a value the start pass vetoed stays as the start left it (fast_menu beside a peer FastMenu, a
    // refused domestic_free). A held key keeps what hold() put back.
    unsigned riding=0;
    bool resync[kLiveCount]={};   // compat1211-25: only a riding value of a rowed key changed (injury_herbal, domestic_free ...)
    for(unsigned i=0;i<kLiveCount;++i) {
        const Key &k=kLive[i];
        const bool switched=next[i]!=before[i];
        if(!k.also || held_key[i] || (!next[i] && !switched))continue;
        ModFeatures probe=mod_features,ff=mod_features,fl=mod_features;
        k.also(ff,fresh);k.also(fl,last_parse);
        unsigned char *p=reinterpret_cast<unsigned char *>(&probe);
        const unsigned char *a=reinterpret_cast<const unsigned char *>(&ff),*b=reinterpret_cast<const unsigned char *>(&fl),
            *now=reinterpret_cast<const unsigned char *>(&mod_features),*sp=reinterpret_cast<const unsigned char *>(&start_parse),
            *st=reinterpret_cast<const unsigned char *>(&start);
        for(size_t n=0;n<sizeof(ModFeatures);++n) {
            if(switched || a[n]!=b[n])p[n]=a[n];
            if(p[n]!=now[n] && sp[n]!=st[n])p[n]=st[n];
        }
        if(!memcmp(&probe,&mod_features,sizeof(ModFeatures)))continue;
        mod_features=probe;
        if(!switched) {++riding;log_event("settings_live_also",i,1,gen);resync[i]=rowed(k);}   // only a number / child changed
    }
    last_parse=fresh;
    // 3. rows: hooks follow the switches; a row that cannot switch keeps every key of it as it was
    for(unsigned i=0;i<kLiveCount;++i) {
        const Key &k=kLive[i];
        if(k.parent && next[i] && !(mod_features.*k.parent)) {   // its parent's row could not go in: the child stays out too
            put(k,false);next[i]=false;++held;log_event("settings_live_parent_off",i,before[i]?1u:0u,gen);
        }
        if(next[i]==before[i] || !rowed(k))continue;
        bool first=true;
        for(unsigned j=0;j<i;++j)if(kLive[j].row && !strcmp(kLive[j].row,k.row) && next[j]!=before[j]) {first=false;break;}
        if(!first || row_sync(k.row))continue;
        for(unsigned j=i;j<kLiveCount;++j) {
            const Key &o=kLive[j];
            if(!o.row || strcmp(o.row,k.row) || next[j]==before[j])continue;
            put(o,before[j]);
            if(flip[o.records] && before[j])record_set(o.records,true);   // its records went to the previous entry in step 1
            hold(j);
        }
        row_sync(k.row);   // settle: the row matches the old switches again
    }
    // 3b. a rowed key whose riding values changed: its row follows them (a child such as injury_herbal has its own step); refused =
    // the riding values go back to what they were and the row settles on them
    for(unsigned i=0;i<kLiveCount;++i) {
        if(!resync[i] || row_sync(kLive[i].row))continue;
        kLive[i].also(mod_features,saved);row_sync(kLive[i].row);
        ++held;log_event("settings_live_held",i,2,gen);   // value 2 = a riding value held
    }
    // 4. screen records of groups going on (their hooks are in now)
    for(unsigned g=1;g<kRecordGroups;++g) {
        if(!flip[g] || group_on(before,g) || !group_on(next,g) || record_set(g,true))continue;
        hold_group(g);
        for(const Key &k:kLive)if(k.records==g && rowed(k))row_sync(k.row);
    }
    for(unsigned i=0;i<kLiveCount;++i) {
        if(next[i]==before[i])continue;
        if(next[i])++on;else ++off;
        log_event("settings_live_key",i,next[i]?1u:0u,gen);
    }
    log_event("settings_live_apply",on|(off<<8)|(riding<<16),held,gen);
    if(step_aside)step_aside(false);
    ReleaseSRWLockExclusive(&apply_lock);
    return on+off+riding;
}
inline DWORD WINAPI watch(LPVOID) {
    LONG seen=settings_live_signal::read();
    for(;;Sleep(250)) {
        const LONG cur=settings_live_signal::read();
        if(cur==seen)continue;
        seen=cur;
        apply(cur);
    }
}
inline unsigned start_mask() {unsigned mask=0;for(unsigned i=0;i<kLiveCount && i<32;++i)if(start.*kLive[i].field)mask|=1u<<i;return mask;}
// After the guards and the module rows: the snapshot; with watcher (combat) a 250 ms thread (memory reads only until a change).
inline void begin(bool watcher) {
    if(InterlockedCompareExchange(&started,1,0))return;
    AcquireSRWLockExclusive(&apply_lock);start=mod_features;group_pin_armed=true;load_mod_features_into(start_parse);last_parse=start_parse;ReleaseSRWLockExclusive(&apply_lock);
    HANDLE t=nullptr;
    if(watcher) {
        if(!settings_live_signal::cell()) {log_event("settings_live_off",GetLastError(),0,0);return;}
        t=CreateThread(nullptr,0,&watch,nullptr,0,nullptr);
        if(t)CloseHandle(t);
    }
    log_event("settings_live_start",t?1u:0u,start_mask(),kLiveCount);
}
// After the late rows (convenience): a feature a late row switched off may not come back this run.
inline void narrow() {
    if(!InterlockedCompareExchange(&started,0,0))return;
    AcquireSRWLockExclusive(&apply_lock);
    for(const Key &k:kLive)if(!(mod_features.*k.field))start.*k.field=false;
    ReleaseSRWLockExclusive(&apply_lock);
    log_event("settings_live_narrow",start_mask(),0,kLiveCount);
}
}   // namespace settings_live
