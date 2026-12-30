// Consumers of SAN14_Host.dll's contracts (review H-3, 2026-12-12). Compiles the real Host broker (HOST_FIXTURE) and the real consumer
// code of both DLLs (src/host_links.h, src/scenario_editor_link.h) with the test seam HOST_SERVICES_TEST (host_services.h: the broker comes
// from the fixture) and checks:
//  - Ref<T>: a provider registered later is found, a withdrawn one is dropped, a lookup during which the generation moved is not kept
//    (M-1), and many threads reading while providers come and go never leave an old table under a newer generation;
//  - each consumer (title row, item trait, editor session, terrain marks, combat.links, overlay.first) with Host and a provider, with a
//    provider that comes later, with Host and no provider, and without Host: the provider's functions and the log lines, or the part
//    simply not there (refactor stage 3, s70: the old exports and the lookup by DLL name are gone);
//  - the title row's choice: the first complete entry owns the row, its ready() shows it, its request()/idle() get the presses;
//  - combat.links (refactor stage 4.7, host_links.h combat_fn): "loaded" = the table is there, a null field = no such function;
//  - package_entry (s56a, package_entry.h): the relay entries of Layout whitelist slots;
//  - core.stage (s57, package_rows.h + modpack_stage.h): the parts handed to SAN14F_modpack.dll, and its switches without that package;
//  - core.stage "merit" (s61b, merit_stage.h): the same for SAN14F_merit.dll, whose live switch may ask without a package;
//  - core.stage "personnel" (s62b, personnel_stage.h): the fourteen switches without SAN14F_personnel.dll, the empty check that finds a
//    package that cannot run here, and the parts each question hands over;
//  - core.stage "trait_hover" (s62c, trait_hover_stage.h): the tooltips' start check in SAN14F_tactics.dll, and only them off without it;
//  - core.stage "advisor_briefing" (s63c, advisor_briefing_stage.h): the report's start check in SAN14F_advisor.dll, its switches off without it;
//  - core.stage "terrain_edit" (s63b, terrain_edit_stage.h): the editing screen's slots in SAN14F_advisor.dll, none wanted without it;
// Never touches the game; no game image is needed.
#define HOST_FIXTURE
#define HOST_SERVICES_TEST
#include "../src/attack_reach.h"
#include "../src/host_main.cpp"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
static void log_event(const char *event,unsigned a,unsigned b,unsigned c);   // scenario_editor_link.h writes to Convenience's log
#include "../src/host_links.h"
#include "../src/scenario_editor_link.h"
#include "../src/base_roster.h"
#include "../src/package_rows.h"
#include "../src/package_entry.h"
using namespace host;
static unsigned checks;
static void check(bool ok,const char *what) {
    ++checks;
    if(!ok) {printf("{\"status\":\"host_consumers_fixture_failed\",\"check\":%u,\"what\":\"%s\"}\n",checks,what);exit(1);}
}
struct Event {std::string kind;unsigned a,b;};
static std::vector<Event> events;
static void capture(const char *event,unsigned a,unsigned b) {events.push_back({event,a,b});}
static void log_event(const char *event,unsigned a,unsigned b,unsigned) {capture(event,a,b);}
// core.stage (s57): the switches modpack_stage.h reads, as the convenience module's ModFeatures has them
struct ModFeatures {bool stats200,stats200_growth,tooltip_collab,scenery_skip,traits9,merit;
    bool recruit,recruit_ai,injury,injury_herbal,ai_policy_cap,awards,awards_ai,domestic,domestic_free,population,ai_search2,officer_first,ai_learn,governor_lead;
    bool convenience,trace_original,terrain_edit,officer_quick,advisor_briefing,briefing16,ambush,destruction_ticket;};
static ModFeatures mod_features;
#include "../src/modpack_stage.h"
#include "../src/merit_stage.h"
#include "../src/personnel_stage.h"
#include "../src/trait_hover_stage.h"
#include "../src/terrain_edit_stage.h"
#include "../src/advisor_briefing_stage.h"
static unsigned count_events(const char *kind) {unsigned n=0;for(auto &e:events)if(e.kind==kind)++n;return n;}
static const Event *last_event(const char *kind) {const Event *r=nullptr;for(auto &e:events)if(e.kind==kind)r=&e;return r;}

static unsigned __cdecl new_describe(unsigned,unsigned,wchar_t *,unsigned) {return 2;}
static int new_overlay_calls;
static void __cdecl new_overlay() {++new_overlay_calls;}
// ---- the providers' tables (what the editor's offer_services and Convenience's terrain_edit_service register)
static int new_ready_calls,new_request_calls,new_idle_calls,new_marks_calls;
static bool new_ready_answer=true;
static bool __cdecl new_ready() {++new_ready_calls;return new_ready_answer;}
static bool __cdecl new_request() {++new_request_calls;return true;}
static void __cdecl new_idle() {++new_idle_calls;}
static bool session_answer=true;
static bool __cdecl new_session() {return session_answer;}
static unsigned __cdecl new_trait(unsigned kind,unsigned id) {return kind==1?id+200:0;}
static unsigned __cdecl zero_trait(unsigned,unsigned) {return 0;}
static unsigned last_marks_count,last_marks_hex,new_sync_calls;
static void __cdecl new_marks(const San14TerrainMark *m,unsigned count) {++new_marks_calls;last_marks_count=count;last_marks_hex=m->hex;}
static void __cdecl new_sync(unsigned) {++new_sync_calls;}
static const San14TitleEntryV1 title_entry={sizeof(San14TitleEntryV1),&new_ready,&new_request,&new_idle};
static const San14EditorSessionV1 session_table={sizeof(San14EditorSessionV1),&new_session};
static const San14ItemTraitV1 trait_entry={sizeof(San14ItemTraitV1),&new_trait},zero_entry={sizeof(San14ItemTraitV1),&zero_trait};
static const San14TerrainMarksV2 terrain_table={sizeof(San14TerrainMarksV2),nullptr,&new_marks,&new_sync};

// A new process for the consumers. The generation goes on from one case to the next: the two references that live in host_links.h itself
// (combat_links, overlay_first) are one per process, and a generation that came back would keep the last case's table.
static void fresh(bool host_present) {
    memset(services,0,sizeof(services));service_total=0;++service_generation;layout_api=nullptr;
    events.clear();
    new_ready_calls=new_request_calls=new_idle_calls=new_marks_calls=new_overlay_calls=0;new_sync_calls=0;
    new_ready_answer=session_answer=true;
    host_services::test().host=host_present?SAN14HostGetApi(san14_host_abi):nullptr;
}
static const San14HostApiV1 &broker() {return *SAN14HostGetApi(san14_host_abi);}

// ---- a broker whose generation moves while a lookup runs (M-1)
static uint32_t race_gen;static unsigned race_gets;static bool race_bump;
static struct T1 {uint32_t size;} race_a={sizeof(T1)},race_b={sizeof(T1)};
static const void *race_table=&race_a;
static uint32_t race_generation() {return race_gen;}
static const void *race_get(const char *,uint32_t,uint32_t *size) {++race_gets;if(race_bump) {++race_gen;race_bump=false;}if(size)*size=sizeof(T1);return race_table;}
static int race_list(const char *,uint32_t,const void **,int) {return 0;}

int main() {
    // ===== Ref<T>: refresh by generation (M-1) =====
    fresh(true);
    {
        const San14HostApiV1 *self=&broker();
        host_services::Ref<San14EditorSessionV1> ref(SAN14_SVC_EDITOR_SESSION,san14_editor_session_version);
        check(ref.get(self)==nullptr,"Ref: nothing before the provider");
        const int h=broker().svc_provide("scenario_editor",SAN14_SVC_EDITOR_SESSION,san14_editor_session_version,&session_table,sizeof(session_table));
        check(h>0 && ref.get(self)==&session_table,"Ref: a provider registered later is found");
        check(broker().svc_withdraw(h)==0 && ref.get(self)==nullptr,"Ref: a withdrawn provider is dropped at the next generation");
        San14HostApiV1 race={sizeof(San14HostApiV1),san14_host_abi,nullptr,&race_get,nullptr,&race_list,nullptr,&race_generation};
        host_services::Ref<T1> r("race.svc",1);
        race_gen=5;race_gets=0;race_bump=true;
        check(r.get(&race)==&race_a && race_gets==1,"Ref: the lookup's table is returned");
        race_table=&race_b;
        check(r.get(&race)==&race_b && race_gets==2,"Ref: a lookup during which the generation moved is not kept (asked again)");
        check(r.get(&race)==&race_b && race_gets==2,"Ref: a lookup with a steady generation is kept (no new lookup)");
        race_table=&race_a;
        check(r.get(&race)==&race_b && race_gets==2,"Ref: the kept table stays until the generation moves");
        ++race_gen;
        check(r.get(&race)==&race_a && race_gets==3,"Ref: a new generation looks again");
    }
    // threads reading while providers come and go: after they stop, the reference must give the current table
    fresh(true);
    {
        const San14HostApiV1 *self=&broker();
        host_services::Ref<San14EditorSessionV1> ref(SAN14_SVC_EDITOR_SESSION,san14_editor_session_version);
        std::atomic<bool> stop{false};
        auto reader=[&] {while(!stop.load())ref.get(self);};
        std::thread t1(reader),t2(reader),t3(reader);
        static San14EditorSessionV1 tables[24];
        int h=0;
        for(int i=0;i<24;++i) {
            tables[i]={sizeof(San14EditorSessionV1),&new_session};
            if(h>0)broker().svc_withdraw(h);
            h=broker().svc_provide("scenario_editor",SAN14_SVC_EDITOR_SESSION,san14_editor_session_version,&tables[i],sizeof(tables[i]));
            for(int k=0;k<2000;++k)ref.get(self);
        }
        stop=true;t1.join();t2.join();t3.join();
        check(h>0 && ref.get(self)==&tables[23],"Ref: concurrent readers never keep an old table under a newer generation");
    }

    // ===== title.menu: the 「시나리오 편집」 row =====
    fresh(true);
    broker().ext_add("scenario_editor",SAN14_EXT_TITLE_MENU,san14_title_menu_version,&title_entry,sizeof(title_entry));
    {
        host_links::Title t;
        check(t.on(&capture) && new_ready_calls==1,"title, Host + provider: the broker's entry");
        check(t.request(&capture) && new_request_calls==1,"title, Host + provider: the press goes to the same entry");
        t.idle(&capture);
        check(new_idle_calls==1,"title, Host + provider: idle goes to the same entry");
        check(count_events("ccz_title_editor_link")==1 && last_event("ccz_title_editor_link")->a==1 && last_event("ccz_title_editor_link")->b==1,"title, Host + provider: linked once, logged once (1,1)");
        new_ready_answer=false;
        check(!t.on(&capture),"title: not ready = no row");
    }
    // no entry (the editor is off or not there): no row, logged once (0,0); an entry registered later is found and logged once (1,1)
    fresh(true);
    {
        host_links::Title t;
        check(!t.on(&capture) && !t.request(&capture),"title, Host without provider: no row, no press");
        t.idle(&capture);t.on(&capture);
        check(new_ready_calls==0 && new_idle_calls==0 && count_events("ccz_title_editor_link")==1 && last_event("ccz_title_editor_link")->a==0,"title, Host without provider: (0,0) logged once");
        broker().ext_add("scenario_editor",SAN14_EXT_TITLE_MENU,san14_title_menu_version,&title_entry,sizeof(title_entry));
        check(t.on(&capture) && t.request(&capture) && new_ready_calls==1 && new_request_calls==1,"title: an entry registered later gives the row");
        check(count_events("ccz_title_editor_link")==2 && last_event("ccz_title_editor_link")->a==1,"title: the entry found later is logged once");
    }
    // no Host (a folder without SAN14_Host.dll): no row
    fresh(false);
    {
        host_links::Title t;
        check(!t.on(&capture) && !t.request(&capture) && count_events("ccz_title_editor_link")==1 && last_event("ccz_title_editor_link")->a==0,"title, no Host: no row, (0,0) logged once");
    }
    // the row's choice: the first complete entry owns it; its ready() shows or hides it, a later entry is not shown in its place
    fresh(true);
    {
        static const San14TitleEntryV1 incomplete={sizeof(San14TitleEntryV1),&new_ready,&new_request,nullptr};
        static int second_ready;
        struct Second {static bool __cdecl ready() {++second_ready;return true;}};
        static const San14TitleEntryV1 second={sizeof(San14TitleEntryV1),&Second::ready,&new_request,&new_idle};
        broker().ext_add("a",SAN14_EXT_TITLE_MENU,san14_title_menu_version,&incomplete,sizeof(incomplete));
        broker().ext_add("b",SAN14_EXT_TITLE_MENU,san14_title_menu_version,&title_entry,sizeof(title_entry));
        broker().ext_add("c",SAN14_EXT_TITLE_MENU,san14_title_menu_version,&second,sizeof(second));
        host_links::Title t;
        check(t.on(&capture) && new_ready_calls==1 && second_ready==0,"title choice: an incomplete entry is skipped, the first complete one owns the row");
        new_ready_answer=false;
        check(!t.on(&capture) && second_ready==0,"title choice: the owner not ready hides the row (a later entry is not shown instead)");
        check(t.request(&capture) && new_request_calls==1,"title choice: the press goes to the owner");
    }

    // ===== item.extra_trait (the 명품 board) =====
    fresh(true);
    {
        host_links::ItemTrait t;
        check(t.trait(1,7)==0,"trait, Host without provider: no trait");
        broker().ext_add("x",SAN14_EXT_ITEM_TRAIT,san14_item_trait_version,&zero_entry,sizeof(zero_entry));
        broker().ext_add("scenario_editor",SAN14_EXT_ITEM_TRAIT,san14_item_trait_version,&trait_entry,sizeof(trait_entry));
        check(t.trait(1,7)==207,"trait, Host + provider (registered later): the first nonzero answer");
        check(t.trait(0,7)==0,"trait, Host + provider: all zero = no trait");
    }
    fresh(false);
    {
        host_links::ItemTrait t;
        check(t.trait(1,9)==0,"trait, no Host: no trait");
    }

    // ===== editor.session (hiding Convenience's parts while editing; any thread) =====
    fresh(true);
    {
        host_links::Session s;
        check(!s.active(),"session, Host without provider: false");
        const int h=broker().svc_provide("scenario_editor",SAN14_SVC_EDITOR_SESSION,san14_editor_session_version,&session_table,sizeof(session_table));
        check(s.active(),"session: a provider registered later is asked");
        session_answer=false;
        check(!s.active(),"session: the provider's own answer each time");
        session_answer=true;
        check(broker().svc_withdraw(h)==0 && !s.active(),"session: a withdrawn provider = false");
    }
    fresh(false);
    {
        host_links::Session s;
        check(!s.active(),"session, no Host: false");
    }
    fresh(true);
    broker().svc_provide("scenario_editor",SAN14_SVC_EDITOR_SESSION,san14_editor_session_version,&session_table,sizeof(session_table));
    check(scenario_editor_link::active(),"scenario_editor_link.h: the provider's answer");
    host_services::test().host=nullptr;
    check(!scenario_editor_link::active(),"scenario_editor_link.h: no Host = false");

    // ===== terrain.marks (the editor's flush) =====
    const San14TerrainMark pending[2]={{42,1,2,0},{43,1,2,0}};
    fresh(true);
    {
        host_links::Terrain t;
        check(t.resolve(&capture)==nullptr && count_events("scenario_editor_terrain_link")==0,"terrain, Host without provider: nothing, no log");
        broker().svc_provide("terrain",SAN14_SVC_TERRAIN_MARKS,san14_terrain_marks_version,&terrain_table,sizeof(terrain_table));
        const San14TerrainMarksV2 *r=t.resolve(&capture);
        check(r==&terrain_table,"terrain: a provider registered later is found");
        r->marks(pending,2);r->sync(1);
        check(new_marks_calls==1 && last_marks_count==2 && last_marks_hex==42 && new_sync_calls==1,"terrain: the flush reaches the provider unchanged");
        t.resolve(&capture);
        check(count_events("scenario_editor_terrain_link")==1 && last_event("scenario_editor_terrain_link")->a==6,"terrain: linked once, logged with its functions");
    }
    fresh(false);
    {
        host_links::Terrain t;
        check(t.resolve(&capture)==nullptr && count_events("scenario_editor_terrain_link")==0,"terrain, no Host: nothing");
    }

    // ===== combat.links (stage 4.7): one function of the combat module =====
    // no table (combat off, or no combat module): not loaded, nothing (the callers ask again later); a table offered later is found
    fresh(true);
    {
        const auto l=host_links::combat_fn(&San14CombatLinksV1::describe_army);
        check(!l.loaded && !l.fn,"combat.links, Host without provider: not loaded, nothing");
        static const San14CombatLinksV1 full={sizeof(San14CombatLinksV1),nullptr,nullptr,&new_describe,nullptr,nullptr,nullptr,nullptr,nullptr};
        broker().svc_provide("combat",SAN14_SVC_COMBAT_LINKS,san14_combat_links_version,&full,sizeof(full));
        const auto m=host_links::combat_fn(&San14CombatLinksV1::describe_army);
        check(m.loaded && m.fn && m.fn(1,0,nullptr,0)==2,"combat.links, Host + provider: the table's function");
        const auto n=host_links::combat_fn(&San14CombatLinksV1::trace_step);
        check(n.loaded && !n.fn,"combat.links, a build without the function: loaded, none");
        check(!host_links::combat_marches(),"march_relays, a build without the function: the editor does it");
    }
    for(const bool on:{true,false}) {   // te1222-40: whoever has the hook does it, never both
        fresh(true);
        check(!host_links::combat_marches(),"march_relays_absent: no combat module, the editor does it");
        static bool yes;yes=on;
        static const San14CombatLinksV1 has={sizeof(San14CombatLinksV1),nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,[]() {return yes;}};
        broker().svc_provide("combat",SAN14_SVC_COMBAT_LINKS,san14_combat_links_version,&has,sizeof(has));
        check(host_links::combat_marches()==on,"march_relays: the combat module's answer (off or refused = the editor does it)");
    }
    fresh(false);
    {
        const auto l=host_links::combat_fn(&San14CombatLinksV1::describe_army);
        check(!l.loaded && !l.fn,"combat.links, no Host: not loaded, nothing");
    }

    // ===== overlay.first (stage 4.7): the editor asks Convenience to subscribe its overlay first =====
    fresh(true);
    check(host_links::overlay_first()==0 && new_overlay_calls==0,"overlay.first, Host without provider (0)");
    {
        static const San14OverlayFirstV1 overlay={sizeof(San14OverlayFirstV1),&new_overlay};
        broker().svc_provide("overlay",SAN14_SVC_OVERLAY_FIRST,san14_overlay_first_version,&overlay,sizeof(overlay));
        check(host_links::overlay_first()==2 && new_overlay_calls==1,"overlay.first, Host + provider: install() called (2)");
    }
    fresh(true);
    {
        static const San14OverlayFirstV1 none={sizeof(San14OverlayFirstV1),nullptr};
        broker().svc_provide("overlay",SAN14_SVC_OVERLAY_FIRST,san14_overlay_first_version,&none,sizeof(none));
        check(host_links::overlay_first()==1 && new_overlay_calls==0,"overlay.first, a provider without install() (1)");
    }
    fresh(false);
    check(host_links::overlay_first()==0,"overlay.first, no Host (0)");

    // ===== combat.reach v2 (ships1226-16, 24): the scenario editor's 사거리 of what stands in a formation's place, asked by Convenience where the original makes a reach =====
    {
        using Answer=uint32_t (__cdecl *)();static int sets;static bool holds;static Answer given;static const Answer mine=[]() -> uint32_t {return 3u|(15u<<8);};
        const auto ask=[&]() {return host_links::combat_reach(mine);};
        sets=0;given=nullptr;check(ask()==0 && !sets,"combat_reach_absent: no Host, three cells stay two and the editor says so (0)");
        fresh(true);check(ask()==0 && !sets,"combat_reach_absent: Host without Convenience (0)");
        static const San14CombatReachV2 none={sizeof(San14CombatReachV2),nullptr,nullptr};
        const int h=broker().svc_provide("battle_rules",SAN14_SVC_COMBAT_REACH,san14_combat_reach_version,&none,sizeof(none));
        check(ask()==0,"combat.reach, a provider without its functions (0)");broker().svc_withdraw(h);
        static const San14CombatReachV2 has={sizeof(San14CombatReachV2),[]() {return holds?1:0;},[](Answer a) {++sets;given=a;}};
        broker().svc_provide("battle_rules",SAN14_SVC_COMBAT_REACH,san14_combat_reach_version,&has,sizeof(has));
        holds=false;check(ask()==1 && sets==1 && given==mine && given()==(3u|(15u<<8)),"combat.reach, 숙련 모드 공방 설정 off: the answer is handed over all the same (1)");
        holds=true;check(ask()==2,"combat.reach, switched on later: three cells work at once (2)");
        using attack_reach::cells;
        for(int n=0;n<=33;++n)check(cells(false,n,true,true)==1 && cells(true,n,false,false)==2 && cells(true,n,false,true)==3 && cells(true,n,true,false)==(n==3?3:2),"one cell stays one, 안행 사거리 is 안행's own, three only where it is said");
    }
    fresh(false);

    // ===== editor.forms (ships1226-24): what stands in the place of a troop's formation, asked by the group board, the helm and the sorties =====
    {
        static int troop;void *const army=&troop;
        check(host_links::form_look(army,13)==13 && host_links::form_reach(army)==0 && host_links::form_value(1,3,1,30)==30,"editor.forms, no Host: the original's answers");
        fresh(true);check(host_links::form_look(army,13)==13 && host_links::form_reach(army)==0 && host_links::form_value(1,3,1,30)==30,"editor.forms, no editor: the original's answers");
        static bool lit;
        static const San14EditorFormsV1 forms={sizeof(San14EditorFormsV1),[](void *a) -> uint32_t {return lit && a==&troop?0x10Fu:13u;},[](void *a) {return lit && a==&troop?3:0;},[](uint32_t f,uint32_t p,uint32_t s) {return lit && f==1 && p==3 && s==1?44:-1;}};
        broker().svc_provide("scenario_editor",SAN14_SVC_EDITOR_FORMS,san14_editor_forms_version,&forms,sizeof(forms));
        lit=false;check(host_links::form_look(army,13)==13 && host_links::form_reach(army)==0 && host_links::form_value(1,3,1,30)==30,"editor.forms, a game without such an edit: the original's answers");
        lit=true;check(host_links::form_look(army,13)==0x10F && host_links::form_reach(army)==3 && host_links::form_value(1,3,1,30)==44 && host_links::form_value(1,3,4,30)==30 && host_links::form_value(2,3,1,30)==30,"editor.forms, 판옥선 in the place of 누선");
    }
    fresh(false);

    // ===== title.forms (formrules1228): the 「진형 규칙」 window of the start menu =====
    {
        check(!host_links::title_forms(),"title.forms, no Host: no row");fresh(true);check(!host_links::title_forms(),"title.forms, no editor: no row");
        static San14TitleFormsV1 table={sizeof(San14TitleFormsV1),[]() {return true;},[](void *) {return true;},[]() {return false;},[](void *,unsigned,bool) {},nullptr};
        broker().svc_provide("scenario_editor",SAN14_SVC_TITLE_FORMS,san14_title_forms_version,&table,sizeof(table));check(!host_links::title_forms(),"title.forms, a table with a hole: no row");
        table.leave=[](void *,void *) {};check(host_links::title_forms()==&table,"title.forms, the editor's table");
    }
    fresh(false);

    // ===== editor.matchup (traits1227-2): the damage 예상 피해량 shows between two troops =====
    {
        static int from,to;
        check(host_links::matchup_damage(&from,&to,300)==300,"editor.matchup, no Host: the original's number");
        fresh(true);check(host_links::matchup_damage(&from,&to,300)==300,"editor.matchup, no editor: the original's number");
        static const San14EditorMatchupV1 table={sizeof(San14EditorMatchupV1),[](void *a,void *b,int was) {return a==&from && b==&to?was*13/10:was;}};
        broker().svc_provide("scenario_editor",SAN14_SVC_EDITOR_MATCHUP,san14_editor_matchup_version,&table,sizeof(table));
        check(host_links::matchup_damage(&from,&to,300)==390 && host_links::matchup_damage(&to,&from,300)==300 && host_links::matchup_damage(nullptr,&to,300)==300 && host_links::matchup_damage(&from,nullptr,300)==300,"editor.matchup: one way of one pair, two troops");
    }
    fresh(false);

    // ===== editor.strikes (formrules1228-19): whether a troop could attack one cell from another =====
    {
        static int troop;
        check(host_links::form_strikes(&troop,1,2)==-1,"editor.strikes, no Host: as before");fresh(true);check(host_links::form_strikes(&troop,1,2)==-1,"editor.strikes, no editor: as before");
        static const San14EditorStrikesV1 table={sizeof(San14EditorStrikesV1),[](void *a,uint32_t from,uint32_t to) {return a!=&troop?-1:from==7 && to==9?1:0;}};
        broker().svc_provide("scenario_editor",SAN14_SVC_EDITOR_STRIKES,san14_editor_strikes_version,&table,sizeof(table));
        check(host_links::form_strikes(&troop,7,9)==1 && host_links::form_strikes(&troop,9,7)==0 && host_links::form_strikes(nullptr,7,9)==-1,"editor.strikes: from and to in their order, nobody is as before");
    }
    fresh(false);

    // ===== editor.rivers (audit1226-24): what the scenario says about 조타 ships =====
    {
        check(!host_links::editor_rivers().castle && !host_links::editor_rivers().helped,"editor.rivers, no Host: nothing is said");
        fresh(true);check(!host_links::editor_rivers().castle,"editor.rivers, no editor: nothing is said");
        static volatile uint8_t castle[128],closed[128];static volatile uint32_t helped=28,stamp=7;castle[28]=1;closed[33]=1;
        static const San14EditorRiversV1 half={sizeof(San14EditorRiversV1),castle,nullptr,&helped,&stamp};const int h=broker().svc_provide("scenario_editor",SAN14_SVC_EDITOR_RIVERS,san14_editor_rivers_version,&half,sizeof(half));
        check(!host_links::editor_rivers().castle && !host_links::editor_rivers().stamp,"editor.rivers, half a table: nothing is said");broker().svc_withdraw(h);
        static const San14EditorRiversV1 all={sizeof(San14EditorRiversV1),castle,closed,&helped,&stamp};broker().svc_provide("scenario_editor",SAN14_SVC_EDITOR_RIVERS,san14_editor_rivers_version,&all,sizeof(all));
        const host_links::Rivers r=host_links::editor_rivers();check(r.castle && r.castle[28]==1 && r.closed[33]==1 && r.helped==28 && r.stamp==7,"editor.rivers: the scenario's own list");
        stamp=8;check(host_links::editor_rivers().stamp==8,"editor.rivers: a change is seen");
    }
    fresh(false);

    // ===== editor.faces (audit1226-1): where the small picture of a face that came with a scenario lies =====
    {
        check(host_links::shared_face(7003).empty(),"editor.faces, no Host: no file");
        fresh(true);check(host_links::shared_face(7003).empty(),"editor.faces, no editor: no file");
        static const San14EditorFacesV1 none={sizeof(San14EditorFacesV1),nullptr};const int h=broker().svc_provide("scenario_editor",SAN14_SVC_EDITOR_FACES,san14_editor_faces_version,&none,sizeof(none));
        check(host_links::shared_face(7003).empty(),"editor.faces, a provider without its function: no file");broker().svc_withdraw(h);
        static const San14EditorFacesV1 has={sizeof(San14EditorFacesV1),[](uint32_t face,wchar_t *out,uint32_t room) -> uint32_t {if(face!=7003 || room<4)return 0;wmemcpy(out,L"a_S",4);return 3;}};
        broker().svc_provide("scenario_editor",SAN14_SVC_EDITOR_FACES,san14_editor_faces_version,&has,sizeof(has));
        check(host_links::shared_face(7003)==L"a_S" && host_links::shared_face(7004).empty(),"editor.faces: the editor's file, none for another number");
    }
    fresh(false);

    // ===== base.roster (baseid-10): the editor's table of new cities and gates =====
#ifndef NO_RUNTIME_LOG
    fresh(true);
    check(!base_roster::extended() && base_roster::city(51) && base_roster::gate(61) && !base_roster::base(62),"base.roster, no editor: the original numbers");
    {
        static unsigned char kinds[256];static uint32_t last=61;static const San14BaseRosterV1 roster={sizeof(San14BaseRosterV1),kinds,&last};
        broker().svc_provide("scenario_editor",SAN14_SVC_BASE_ROSTER,san14_base_roster_version,&roster,sizeof(roster));
        check(!base_roster::extended() && !base_roster::base(62),"base.roster, a game without new bases");
        kinds[62]=6;kinds[126]=5;last=126;
        check(base_roster::extended() && base_roster::last()==126 && base_roster::gate(62) && base_roster::city(126) && !base_roster::base(127),"base.roster, the table changes with the game");
    }
    fresh(false);check(!base_roster::extended() && !base_roster::base(126),"base.roster, no Host");
#endif

    // ===== editor.texts (te1223): the texts of the scenario, none without an editor =====
    fresh(true);
    check(!host_links::written_tactic(27) && !host_links::written_officer(13),"editor.texts, no editor");
    {
        static const San14EditorTextsV1 texts={sizeof(San14EditorTextsV1),[](unsigned id)->const wchar_t * {return id==27?L"t27":nullptr;},[](unsigned n)->const wchar_t * {return n==13?L"o13":nullptr;}};
        broker().svc_provide("scenario_editor",SAN14_SVC_EDITOR_TEXTS,san14_editor_texts_version,&texts,sizeof(texts));
        check(host_links::written_tactic(27) && !wcscmp(host_links::written_tactic(27),L"t27") && !host_links::written_tactic(28) && host_links::written_officer(13) && !host_links::written_officer(14),"editor.texts, both functions");
    }
    fresh(false);check(!host_links::written_tactic(27),"editor.texts, no Host");

    // ===== core.module / core.runtime (stage 2 pilots, PACKAGE_RULES 1.6): the moved rows of the convenience table =====
    fresh(true);
    package_rows::log=&log_event;
    check(package_rows::take(nullptr)==0 && package_rows::row_count==0,"package rows: no broker, nothing taken");
    check(package_rows::take(&broker())==0 && !package_rows::provided && !broker().svc_get(SAN14_SVC_CORE_RUNTIME,san14_core_runtime_version,nullptr),
          "package rows: no package, nothing taken and no core.runtime");
    check(package_rows::install("caravan_stay") && count_events("package_row_missing")==1 && last_event("package_row_missing")->a==package_rows::hash("caravan_stay")
          && last_event("package_row_missing")->b==0,"package rows: a row without its package installs nothing, true, logged with the name hash");
    check(package_rows::install("caravan_stay") && count_events("package_row_missing")==1,"package rows: the miss is logged once per row");
    {
        package_rows::runtime={};package_rows::runtime.size=sizeof(San14CoreRuntimeV1);
        static const San14CoreRuntimeV1 *seen;static int a_calls,b_calls;
        struct I {static bool __cdecl a(const San14CoreRuntimeV1 *r) {++a_calls;seen=r;return true;}
                  static bool __cdecl b(const San14CoreRuntimeV1 *r) {++b_calls;seen=r;return false;}};
        static const San14CoreModuleV1 row_a={sizeof(San14CoreModuleV1),"caravan-stay","row_a",&I::a},
            row_b={sizeof(San14CoreModuleV1),"name-lookup","row_b",&I::b},
            row_dup={sizeof(San14CoreModuleV1),"other","row_a",&I::b},
            row_null={sizeof(San14CoreModuleV1),"other","row_c",nullptr},
            row_badname={sizeof(San14CoreModuleV1),"other","bad\tname",&I::a};
        for(const San14CoreModuleV1 *r:{&row_a,&row_dup,&row_b,&row_null,&row_badname})
            check(broker().ext_add(r->owner,SAN14_EXT_CORE_MODULE,san14_core_module_version,r,sizeof(*r))>0,"package rows: ext_add accepted");
        check(package_rows::take(&broker())==2 && package_rows::refused==3,"package rows: two taken; duplicate name, null install and bad name refused");
        uint32_t size=0;
        check(package_rows::provided && broker().svc_get(SAN14_SVC_CORE_RUNTIME,san14_core_runtime_version,&size)==&package_rows::runtime
              && size==sizeof(San14CoreRuntimeV1),"package rows: a taken row offers core.runtime (the convenience module's table)");
        check(package_rows::install("row_a") && a_calls==1 && b_calls==0 && seen==&package_rows::runtime,"package rows: the row's install gets the runtime (first entry wins)");
        check(!package_rows::install("row_b") && b_calls==1,"package rows: the install's result is returned as is");
        check(package_rows::install("row_c") && count_events("package_row_missing")==2 && last_event("package_row_missing")->b==2,
              "package rows: a refused row counts as missing");
        check(package_rows::take(&broker())==2 && broker().svc_get(SAN14_SVC_CORE_RUNTIME,san14_core_runtime_version,nullptr)==&package_rows::runtime,
              "package rows: a second take keeps the one core.runtime");
    }
    {   // s62d: as many rows as the list holds are all taken and installed (the 18 real rows did not get through a 16-entry buffer)
        fresh(true);
        package_rows::provided=false;
        static char names[package_rows::kMax+1][12];static San14CoreModuleV1 many[package_rows::kMax+1];static unsigned installed;
        struct I {static bool __cdecl one(const San14CoreRuntimeV1 *) {++installed;return true;}};
        for(unsigned i=0;i<package_rows::kMax+1;++i) {
            sprintf_s(names[i],"row_%u",i);many[i]={sizeof(San14CoreModuleV1),"many",names[i],&I::one};
            if(i<package_rows::kMax)broker().ext_add("many",SAN14_EXT_CORE_MODULE,san14_core_module_version,&many[i],sizeof(many[i]));
        }
        check(package_rows::kMax>16 && package_rows::take(&broker())==package_rows::kMax && package_rows::refused==0 && count_events("package_rows_over")==0,
              "package rows: a full list is taken whole");
        for(unsigned i=0;i<package_rows::kMax;++i)package_rows::install(names[i]);
        check(installed==package_rows::kMax && count_events("package_row_missing")==0,"package rows: every row of a full list installs");
        broker().ext_add("many",SAN14_EXT_CORE_MODULE,san14_core_module_version,&many[package_rows::kMax],sizeof(many[0]));
        check(package_rows::take(&broker())==package_rows::kMax && package_rows::refused==1 && count_events("package_rows_over")==1
              && last_event("package_rows_over")->a==0 && last_event("package_rows_over")->b==1,"package rows: one row too many is counted and logged");
    }
    package_rows::log=nullptr;

    // ===== core.stage (s57, PACKAGE_RULES 1.12): the 능력치 200 · 개성 9칸 prepare and publish in SAN14F_modpack.dll =====
    {
        const auto all_on=[]{mod_features={true,true,true,true,true};};
        const unsigned stats_h=package_rows::hash("stats200"),row_h=package_rows::hash("modpack"),t9_h=package_rows::hash("traits9");
        const auto missed=[](unsigned h){unsigned n=0;for(auto &e:events)if(e.kind=="package_row_missing" && e.a==h)++n;return n;};
        fresh(true);
        package_rows::log=&log_event;package_rows::provided=false;   // a new broker
        package_rows::runtime={};package_rows::runtime.size=sizeof(San14CoreRuntimeV1);
        static const San14CoreRuntimeV1 *seen;static uint32_t prepared,published,answer,stats_prepared,stats_published,stats_answer;static int calls;static std::string order;
        struct T {static uint32_t __cdecl prepare(const San14CoreRuntimeV1 *r,uint32_t p) {++calls;order+='s';seen=r;stats_prepared=p;return stats_answer;}
                  static uint32_t __cdecl publish(const San14CoreRuntimeV1 *r,uint32_t p) {++calls;order+='S';seen=r;stats_published=p;return stats_answer;}};
        struct S {static uint32_t __cdecl prepare(const San14CoreRuntimeV1 *r,uint32_t p) {++calls;order+='m';seen=r;prepared=p;return answer;}
                  static uint32_t __cdecl publish(const San14CoreRuntimeV1 *r,uint32_t p) {++calls;order+='M';seen=r;published=p;return answer;}};
        static const San14CoreStageV1 stats={sizeof(San14CoreStageV1),"modpack-v16","stats200",&T::prepare,&T::publish},pack={sizeof(San14CoreStageV1),"modpack-v16","modpack",&S::prepare,&S::publish},
            nine={sizeof(San14CoreStageV1),"traits9-captive","traits9",&S::prepare,&S::publish},
            dup={sizeof(San14CoreStageV1),"other","modpack",&S::publish,&S::prepare},
            half={sizeof(San14CoreStageV1),"other","half",&S::prepare,nullptr};
        for(const San14CoreStageV1 *s:{&stats,&pack,&dup,&half})
            check(broker().ext_add(s->owner,SAN14_EXT_CORE_STAGE,san14_core_stage_version,s,sizeof(*s))>0,"core.stage: ext_add accepted");
        // without the traits9 stage: that feature goes off, the others are untouched
        check(package_rows::take(&broker())==0 && package_rows::stage_count==2 && package_rows::refused==2 && package_rows::stage("stats200")==&stats && package_rows::stage("modpack")==&pack && !package_rows::stage("traits9"),
              "core.stage: two stages taken; a second entry of a name and an entry without publish refused");
        check(package_rows::provided && broker().svc_get(SAN14_SVC_CORE_RUNTIME,san14_core_runtime_version,nullptr)==&package_rows::runtime,
              "core.stage: a package with stages only is offered core.runtime too");
        all_on();modpack_stage::switch_off_missing();
        check(mod_features.stats200 && mod_features.stats200_growth && mod_features.tooltip_collab && mod_features.scenery_skip && !mod_features.traits9
              && missed(row_h)==0 && missed(t9_h)==1,"core.stage: only the feature without a stage goes off, logged once");
        check(broker().ext_add(nine.owner,SAN14_EXT_CORE_STAGE,san14_core_stage_version,&nine,sizeof(nine))>0 && package_rows::take(&broker())==0 && package_rows::stage_count==3,
              "core.stage: all three stages taken");
        all_on();modpack_stage::switch_off_missing();
        check(mod_features.stats200 && mod_features.traits9 && missed(row_h)==0 && missed(stats_h)==0 && missed(t9_h)==1,"core.stage: with every stage no switch changes");
        // the parts and the failed parts pass unchanged, prepare and publish each reach their own function
        using namespace modpack_parts;
        calls=0;answer=stats_answer=0;order.clear();
        check(prepare_modpack(true,false,false,false)==0 && stats_prepared==kStats && prepared==0 && order=="sm" && seen==&package_rows::runtime,"core.stage: prepare, the editor-only part");
        stats_answer=1;
        check(prepare_modpack(true,true,true,true)==1 && stats_prepared==(kStats|kGrowth) && prepared==(kCollab|kScenery),"core.stage: a failed part of stats200 is its own");
        stats_answer=0;answer=3;
        check(prepare_modpack(true,true,true,true)==3,"core.stage: changed guards of either one answer 3");
        stats_answer=1;answer=6;order.clear();
        check(publish_modpack(false,true,false,true)==7 && stats_published==kGrowth && published==kScenery && order=="SM","core.stage: publish joins the failed parts, stats200 first");
        stats_answer=0;
        answer=0;check(prepare_traits9() && prepared==1 && publish_traits9(false)==0 && published==0,"core.stage: traits9, nothing failed, slots off");
        answer=1;check(!prepare_traits9() && publish_traits9(true)==1 && published==1 && calls==12,"core.stage: traits9 failed, slots on");
        check(mod_features.stats200 && mod_features.traits9,"core.stage: a failed part leaves the switches to the hub's own feature_off");
        // a package built for another core.runtime: nothing failed, its switches go off, the hover stays
        stats_answer=san14_core_stage_refused;answer=0;
        check(prepare_modpack(true,true,true,true)==0 && !mod_features.stats200 && !mod_features.stats200_growth && mod_features.scenery_skip && missed(stats_h)==1 && missed(row_h)==0,
              "core.stage: a refusing stats200 stage takes only its two switches");
        all_on();answer=san14_core_stage_refused;
        check(prepare_modpack(true,true,true,true)==0 && !mod_features.stats200 && !mod_features.stats200_growth && !mod_features.scenery_skip
              && mod_features.tooltip_collab && mod_features.traits9 && missed(row_h)==1,"core.stage: a refusing modpack stage counts as missing, the trait hover stays on");
        check(prepare_traits9() && !mod_features.traits9 && publish_traits9(false)==0 && missed(t9_h)==1,"core.stage: a refusing traits9 stage counts as missing");
        // no package at all: as with the switches off at all five call sites
        fresh(true);
        check(package_rows::take(&broker())==0 && package_rows::stage_count==0,"core.stage: no package, no stage");
        all_on();modpack_stage::switch_off_missing();
        check(!mod_features.stats200 && !mod_features.stats200_growth && !mod_features.scenery_skip && !mod_features.traits9 && mod_features.tooltip_collab,
              "core.stage: no package, everything that moved is off and the trait hover is on");
        calls=0;
        check(prepare_modpack(true,false,false,false)==0 && prepare_modpack(false,false,true,false)==0 && publish_modpack(false,false,true,false)==0 && prepare_traits9()
              && publish_traits9(false)==0 && calls==0,"core.stage: no package, every call does nothing and fails nothing");
        mod_features={};events.clear();modpack_stage::switch_off_missing();
        check(events.empty(),"core.stage: no package and the switches off already: no log line");
    }
    package_rows::log=nullptr;

    // ===== core.stage "merit" (s61b, PACKAGE_RULES 1.14): guards, links, the late part, the take-back and the wheel hook of SAN14F_merit.dll =====
    {
        using namespace merit_parts;
        const unsigned h=package_rows::hash("merit");
        const auto missed=[h]{unsigned n=0;for(auto &e:events)if(e.kind=="package_row_missing" && e.a==h)++n;return n;};
        static uint32_t prepared,published,answer;static int calls;
        struct S {static uint32_t __cdecl prepare(const San14CoreRuntimeV1 *,uint32_t p) {++calls;prepared=p;return answer;}
                  static uint32_t __cdecl publish(const San14CoreRuntimeV1 *,uint32_t p) {++calls;published=p;return answer;}};
        static const San14CoreStageV1 merit={sizeof(San14CoreStageV1),"merit","merit",&S::prepare,&S::publish};
        // no package: the switch goes off before the guards, logged once; every later call fails its parts, the take-back does nothing
        fresh(true);
        package_rows::log=&log_event;package_rows::provided=false;package_rows::runtime={};package_rows::runtime.size=sizeof(San14CoreRuntimeV1);
        check(package_rows::take(&broker())==0 && !merit_stage::there(),"merit stage: no package, no stage");
        mod_features={};mod_features.merit=true;mod_features.stats200=true;merit_stage::switch_off_missing();merit_stage::switch_off_missing();
        check(!mod_features.merit && mod_features.stats200 && missed()==1,"merit stage: without the package only merit goes off, logged once");
        calls=0;merit_stage::publish_late();merit_stage::restore();merit_stage::scroll_stop();
        check(!merit_stage::guards() && !merit_stage::prepare() && !merit_stage::publish(false) && calls==0,"merit stage: without the package nothing is prepared or published");
        mod_features.merit=false;events.clear();merit_stage::switch_off_missing();
        check(events.empty(),"merit stage: no package and the switch off already: no log line");
        // the package there: each question reaches its own function with its own bit
        check(broker().ext_add(merit.owner,SAN14_EXT_CORE_STAGE,san14_core_stage_version,&merit,sizeof(merit))>0 && package_rows::take(&broker())==0 && merit_stage::there(),
              "merit stage: taken");
        mod_features.merit=true;merit_stage::switch_off_missing();answer=0;calls=0;
        check(mod_features.merit && merit_stage::guards() && prepared==kGuards && merit_stage::prepare() && prepared==kLinks,"merit stage: guards and links are asked apart");
        check(merit_stage::publish(false) && published==kLinks && merit_stage::publish(true) && published==(kLinks|kIcPending),"merit stage: publish says whether the 통합패치 check is pending");
        merit_stage::publish_late();check(published==kLate,"merit stage: the late part");
        merit_stage::restore();check(published==kRestore,"merit stage: the take-back");
        merit_stage::scroll_stop();check(published==kScrollStop && calls==7,"merit stage: the wheel hook ends");
        answer=kGuards;check(!merit_stage::guards() && mod_features.merit,"merit stage: a refused guard leaves the switch to the hub's split_disable");
        answer=kLinks;check(!merit_stage::prepare() && !merit_stage::publish(false) && mod_features.merit,"merit stage: refused links leave the switch to the hub's feature_off");
        events.clear();answer=san14_core_stage_refused;
        check(!merit_stage::guards() && !mod_features.merit,"merit stage: a package of another build counts as missing: merit goes off and its guard fails");
    }
    package_rows::log=nullptr;

    // ===== core.stage "personnel" (s62b, PACKAGE_RULES 1.15): the switches, guards, steps and the take-back of SAN14F_personnel.dll =====
    {
        using namespace personnel_parts;
        const unsigned h=package_rows::hash("personnel");
        const auto missed=[h]{unsigned n=0;for(auto &e:events)if(e.kind=="package_row_missing" && e.a==h)++n;return n;};
        const auto own=[]{return mod_features.recruit || mod_features.recruit_ai || mod_features.injury || mod_features.injury_herbal || mod_features.ai_policy_cap
            || mod_features.awards || mod_features.awards_ai || mod_features.domestic || mod_features.domestic_free || mod_features.population
            || mod_features.ai_search2 || mod_features.officer_first || mod_features.ai_learn || mod_features.governor_lead;};
        const auto all_on=[]{bool *b=reinterpret_cast<bool *>(&mod_features);for(size_t i=0;i<sizeof(mod_features);++i)b[i]=true;};
        static uint32_t prepared,published,answer;static int calls;
        struct S {static uint32_t __cdecl prepare(const San14CoreRuntimeV1 *,uint32_t p) {++calls;prepared=p;return answer;}
                  static uint32_t __cdecl publish(const San14CoreRuntimeV1 *,uint32_t p) {++calls;published=p;return answer;}};
        static const San14CoreStageV1 personnel={sizeof(San14CoreStageV1),"personnel","personnel",&S::prepare,&S::publish};
        // no package: the bundle's fourteen switches go off before the guards, logged once; the steps fail, the take-back does nothing
        fresh(true);
        package_rows::log=&log_event;package_rows::provided=false;package_rows::runtime={};package_rows::runtime.size=sizeof(San14CoreRuntimeV1);
        check(package_rows::take(&broker())==0 && !personnel_stage::there(),"personnel stage: no package, no stage");
        all_on();personnel_stage::switch_off_missing();personnel_stage::switch_off_missing();
        check(!own() && mod_features.merit && mod_features.stats200 && mod_features.traits9 && missed()==1,"personnel stage: without the package only its fourteen switches go off, logged once");
        calls=0;personnel_stage::restore();
        check(!personnel_stage::guards(kCost) && !personnel_stage::prepare(kInjury) && !personnel_stage::publish(kAwards) && personnel_stage::run(true,kInjuryAll)==kInjuryAll && calls==0,
              "personnel stage: without the package every asked step fails");
        mod_features={};events.clear();personnel_stage::switch_off_missing();check(events.empty(),"personnel stage: no package and the switches off already: no log line");
        // the package there: an empty check first, then each question reaches its own function with its own bits; a failed step comes back as its bit
        check(broker().ext_add(personnel.owner,SAN14_EXT_CORE_STAGE,san14_core_stage_version,&personnel,sizeof(personnel))>0 && package_rows::take(&broker())==0 && personnel_stage::there(),
              "personnel stage: taken");
        all_on();answer=0;calls=0;events.clear();personnel_stage::switch_off_missing();
        check(own() && mod_features.domestic && calls==1 && prepared==kGuard && events.empty(),"personnel stage: the empty check leaves the switches on");
        check(personnel_stage::guards(kBudget|kPopulation) && prepared==(kGuard|kBudget|kPopulation) && personnel_stage::prepare(kCorps) && prepared==kCorps,"personnel stage: guards and steps are asked apart");
        check(personnel_stage::publish(kAwards) && published==kAwards,"personnel stage: publish hands its step over");
        personnel_stage::restore();check(published==(kAll|kRestore),"personnel stage: the take-back asks for every step");
        personnel_stage::restore(kRecruitAi);check(published==(kRecruitAi|kRestore) && calls==6,"personnel stage: the take-back of one step");
        answer=kHerbal;check(personnel_stage::run(true,kInjuryAll)==kHerbal && own(),"personnel stage: a failed step leaves the switches to the hub's feature_off");
        // built for another ModFeatures: found by the empty check, before any core link is asked
        answer=san14_core_stage_refused;events.clear();personnel_stage::switch_off_missing();
        check(!own() && mod_features.merit && missed()==0 && personnel_stage::run(true,kDomesticSlots)==kDomesticSlots,
              "personnel stage: a package that cannot run here counts as missing before the guards (the line of the name was logged above, once per start)");
        mod_features={};
    }
    package_rows::log=nullptr;

    // ===== core.stage "advisor_briefing" (s63c, PACKAGE_RULES 1.17): the report in SAN14F_advisor.dll =====
    {
        namespace S=advisor_briefing_stage;namespace B=advisor_report_bridge;
        const unsigned h=package_rows::hash("advisor_briefing");
        const auto missed=[h]{unsigned n=0;for(auto &e:events)if(e.kind=="package_row_missing" && e.a==h)++n;return n;};
        static uint32_t prepared,answer;static int calls;static int huds,items,lates;static bool settled_answer;
        struct P {static uint32_t __cdecl prepare(const San14CoreRuntimeV1 *,uint32_t p) {++calls;prepared=p;return answer;}
                  static uint32_t __cdecl publish(const San14CoreRuntimeV1 *,uint32_t p) {return p;}
                  static void __cdecl hud(uint8_t *layout,bool eligible,bool modal) {huds+=layout && eligible && !modal;}
                  static bool __cdecl add_item(const wchar_t *text) {++items;return text[0]==L'a';}
                  static void __cdecl late() {++lates;}
                  static bool __cdecl settled() {return settled_answer;}};
        static const San14CoreStageV1 stage={sizeof(San14CoreStageV1),"advisor-briefing","advisor_briefing",&P::prepare,&P::publish};
        const auto on=[]{mod_features={};mod_features.advisor_briefing=mod_features.briefing16=mod_features.scenery_skip=mod_features.terrain_edit=mod_features.ambush=mod_features.destruction_ticket=mod_features.officer_quick=true;};
        const auto all_off=[]{const auto &f=mod_features;return !f.advisor_briefing && !f.briefing16 && !f.scenery_skip && !f.terrain_edit && !f.ambush && !f.destruction_ticket;};
        uint8_t layout=0;
        fresh(true);
        package_rows::log=&log_event;package_rows::provided=false;package_rows::runtime={};package_rows::runtime.size=sizeof(San14CoreRuntimeV1);
        check(package_rows::take(&broker())==0 && !S::there(),"advisor_briefing stage: no package, no stage");
        mod_features={};S::switch_off_missing();check(missed()==0,"advisor_briefing stage: no package and the switch off: no log line");
        on();S::switch_off_missing();S::switch_off_missing();
        check(all_off() && mod_features.officer_quick && missed()==1,"advisor_briefing stage: without the package the report and every switch under it are off, logged once");
        S::hud(&layout,true,false);S::publish_late();
        check(!S::add_item(L"a") && S::settled() && huds==0 && lates==0,"advisor_briefing stage: without the package every call of the hub does nothing");
        check(broker().ext_add(stage.owner,SAN14_EXT_CORE_STAGE,san14_core_stage_version,&stage,sizeof(stage))>0 && package_rows::take(&broker())==0 && S::there(),"advisor_briefing stage: taken");
        on();answer=0;calls=0;S::switch_off_missing();
        check(mod_features.advisor_briefing && mod_features.ambush && calls==1 && prepared==0,"advisor_briefing stage: the empty check leaves a running package alone");
        check(S::guards_match() && prepared==1,"advisor_briefing stage: the start check passes");
        answer=1;check(!S::guards_match() && mod_features.advisor_briefing && mod_features.ambush && S::there(),"advisor_briefing stage: a failed start check leaves the switch to the hub's feature_off line");
        static B::Report table={sizeof(B::Report),&P::hud,&P::add_item,&P::late,&P::settled};
        B::report=&table;S::hud(&layout,true,false);S::publish_late();settled_answer=false;
        check(huds==1 && lates==1 && S::add_item(L"a") && !S::add_item(L"b") && items==2 && !S::settled(),"advisor_briefing stage: the hub reaches the report through its table");
        table.size-=8;S::hud(&layout,true,false);check(huds==1 && !S::add_item(L"a") && S::settled(),"advisor_briefing stage: a table of another build is not called");
        B::report=nullptr;
        on();answer=san14_core_stage_refused;S::switch_off_missing();calls=0;
        check(!S::there() && all_off() && !S::guards_match() && calls==0,"advisor_briefing stage: a package that cannot run here counts as missing from then on");
    }
    // ===== core.stage "terrain_edit" (s63b, PACKAGE_RULES 1.17): the six slots of the 부동산 개발 editing screen in SAN14F_advisor.dll =====
    {
        using namespace terrain_edit_parts;
        const unsigned h=package_rows::hash("terrain_edit");
        const auto missed=[h]{unsigned n=0;for(auto &e:events)if(e.kind=="package_row_missing" && e.a==h)++n;return n;};
        static uint32_t prepared,published,answer;static int calls;
        struct S {static uint32_t __cdecl prepare(const San14CoreRuntimeV1 *,uint32_t p) {++calls;prepared=p;return answer;}
                  static uint32_t __cdecl publish(const San14CoreRuntimeV1 *,uint32_t p) {++calls;published=p;return answer;}};
        static const San14CoreStageV1 screen={sizeof(San14CoreStageV1),"terrain-edit-ui","terrain_edit",&S::prepare,&S::publish};
        const auto on=[]{mod_features={};mod_features.convenience=mod_features.terrain_edit=mod_features.officer_quick=true;};
        fresh(true);
        package_rows::log=&log_event;package_rows::provided=false;package_rows::runtime={};package_rows::runtime.size=sizeof(San14CoreRuntimeV1);
        check(package_rows::take(&broker())==0 && !terrain_edit_stage::there(),"terrain_edit stage: no package, no stage");
        mod_features={};mod_features.convenience=true;terrain_edit_stage::switch_off_missing();
        check(missed()==0,"terrain_edit stage: no package and both switches off: no log line");
        on();terrain_edit_stage::switch_off_missing();terrain_edit_stage::switch_off_missing();
        check(!mod_features.terrain_edit && mod_features.officer_quick && terrain_edit_stage::wanted()==0 && missed()==1,"terrain_edit stage: without the package the editing screen is off and the shared menu slot is not wanted, logged once");
        calls=0;terrain_edit_stage::restore();
        check(terrain_edit_stage::guards(0)==0 && calls==0,"terrain_edit stage: without the package nothing is asked");
        check(broker().ext_add(screen.owner,SAN14_EXT_CORE_STAGE,san14_core_stage_version,&screen,sizeof(screen))>0 && package_rows::take(&broker())==0 && terrain_edit_stage::there(),"terrain_edit stage: taken");
        on();answer=0;calls=0;terrain_edit_stage::switch_off_missing();
        check(mod_features.terrain_edit && calls==1 && prepared==kGuard,"terrain_edit stage: the empty check leaves a running package alone");
        check(terrain_edit_stage::wanted()==kSlots,"terrain_edit stage: both switches on, the six slots");
        mod_features.officer_quick=false;check(terrain_edit_stage::wanted()==kSlots,"terrain_edit stage: 부동산 개발 alone, the six slots");
        mod_features.terrain_edit=false;mod_features.officer_quick=true;check(terrain_edit_stage::wanted()==kMenuBuild,"terrain_edit stage: 내정 단축 alone, the menu slot");
        mod_features.officer_quick=false;check(terrain_edit_stage::wanted()==0,"terrain_edit stage: both off, none");
        on();mod_features.convenience=false;check(terrain_edit_stage::wanted()==0,"terrain_edit stage: the group off, none");
        on();mod_features.trace_original=true;check(terrain_edit_stage::wanted()==0,"terrain_edit stage: original trace, none");
        on();answer=kHexExit;
        check(terrain_edit_stage::guards(kSlots)==kHexExit && prepared==(kSlots|kGuard) && mod_features.terrain_edit,"terrain_edit stage: a refused guard leaves the switch to the hub");
        check(!terrain_edit_stage::publish(kHexExit) && published==kHexExit && mod_features.terrain_edit,"terrain_edit stage: so does a refused slot");
        answer=0;check(terrain_edit_stage::publish(kMenuBuild) && published==kMenuBuild,"terrain_edit stage: one slot at a time");
        terrain_edit_stage::restore();check(published==(kSlots|kRestore),"terrain_edit stage: the take-back names every slot");
        answer=san14_core_stage_refused;on();terrain_edit_stage::switch_off_missing();calls=0;
        check(!terrain_edit_stage::there() && !mod_features.terrain_edit && mod_features.officer_quick && terrain_edit_stage::wanted()==0 && calls==0,"terrain_edit stage: a package that cannot run here counts as missing from then on");
        terrain_edit_stage::restore();check(calls==0,"terrain_edit stage: and is not asked again");
    }
    // ===== core.stage "trait_hover" (s62c, PACKAGE_RULES 1.16): the start check of the tooltips in SAN14F_tactics.dll =====
    {
        const unsigned h=package_rows::hash("trait_hover");
        const auto missed=[h]{unsigned n=0;for(auto &e:events)if(e.kind=="package_row_missing" && e.a==h)++n;return n;};
        static uint32_t prepared,answer;static int calls;
        struct S {static uint32_t __cdecl prepare(const San14CoreRuntimeV1 *,uint32_t p) {++calls;prepared=p;return answer;}
                  static uint32_t __cdecl publish(const San14CoreRuntimeV1 *,uint32_t p) {return p;}};
        static const San14CoreStageV1 hover={sizeof(San14CoreStageV1),"trait-hover","trait_hover",&S::prepare,&S::publish};
        fresh(true);
        package_rows::log=&log_event;package_rows::provided=false;package_rows::runtime={};package_rows::runtime.size=sizeof(San14CoreRuntimeV1);
        check(package_rows::take(&broker())==0,"trait_hover stage: no package, no stage");
        mod_features={};mod_features.tooltip_collab=true;trait_hover_off=trait_hover_yield=modpack_yield_collab=false;
        check(trait_hover_wanted(),"trait_hover stage: wanted before the check");
        trait_hover_switch_off_missing();trait_hover_switch_off_missing();
        check(trait_hover_off && !trait_hover_wanted() && mod_features.tooltip_collab && missed()==1,"trait_hover stage: without the package only the tooltips go off, logged once; the collab slots' switch stays");
        check(broker().ext_add(hover.owner,SAN14_EXT_CORE_STAGE,san14_core_stage_version,&hover,sizeof(hover))>0 && package_rows::take(&broker())==0,"trait_hover stage: taken");
        trait_hover_off=false;answer=0;calls=0;events.clear();trait_hover_switch_off_missing();
        check(!trait_hover_off && calls==0 && trait_hover_guards_ok() && calls==1 && prepared==1 && events.empty(),"trait_hover stage: the hub asks the start check once, in its own place");
        answer=1;check(!trait_hover_guards_ok() && !trait_hover_off,"trait_hover stage: a failed check leaves the switch to the hub's feature_off line");
        answer=san14_core_stage_refused;check(!trait_hover_guards_ok() && trait_hover_off,"trait_hover stage: a package of another build counts as missing");
        trait_hover_off=false;trait_hover_yield=true;check(!trait_hover_wanted(),"trait_hover stage: a peer's tooltips win");
        trait_hover_yield=false;mod_features={};
    }
    package_rows::log=nullptr;

    // ===== package_entry (s56a, PACKAGE_RULES 1.9): whitelist slots point into this module and call the package's replacement =====
    {
        static uint64_t seen[4];static int x_calls,y_calls;
        struct F {static uint64_t __fastcall x(uint64_t a,uint64_t b,uint64_t c,uint64_t d) {++x_calls;seen[0]=a;seen[1]=b;seen[2]=c;seen[3]=d;return 0x1122334455667788ull;}
                  static uint64_t __fastcall y(uint64_t a,uint64_t,uint64_t,uint64_t) {++y_calls;return a+1;}};
        void *const x=reinterpret_cast<void *>(&F::x),*const y=reinterpret_cast<void *>(&F::y);
        check(!package_entry::take(0x100,false,x) && !package_entry::take(0,true,x) && !package_entry::take(0x100,true,nullptr) && !package_entry::rows[0].slot,
              "package entry: a row without the whitelist flag, no slot or no replacement gets none");
        void *const first=package_entry::take(0x100,true,x);
        check(first && first!=x,"package entry: a whitelist slot gets an entry that is not the replacement itself");
        const uint64_t r=reinterpret_cast<package_entry::Any>(first)(0xF000000000000001ull,2,0xFFFFFFFFFFFFFFFFull,4);
        check(r==0x1122334455667788ull && x_calls==1 && seen[0]==0xF000000000000001ull && seen[1]==2 && seen[2]==0xFFFFFFFFFFFFFFFFull && seen[3]==4,
              "package entry: four arguments and the 64-bit result pass unchanged");
        check(package_entry::take(0x100,true,y)==first && reinterpret_cast<package_entry::Any>(first)(7,0,0,0)==8 && x_calls==1 && y_calls==1,
              "package entry: the same slot keeps its entry and calls the new replacement");
        void *const second=package_entry::take(0x200,true,x);
        check(second && second!=first && reinterpret_cast<package_entry::Any>(first)(1,0,0,0)==2 && reinterpret_cast<package_entry::Any>(second)(1,0,0,0)==r,
              "package entry: every slot has its own entry");
        HMODULE own=nullptr,self=GetModuleHandleW(nullptr);
        check(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,static_cast<const wchar_t *>(first),&own) && own==self,
              "package entry: the entry lies in the module that compiled package_entry.h");
        check(package_entry::take(0x300,true,x) && package_entry::take(0x400,true,x) && !package_entry::take(0x500,true,x) && package_entry::take(0x200,true,y)==second,
              "package entry: none left for a fifth slot; a known slot still answers");
    }
    printf("{\"status\":\"host_consumers_fixture_passed\",\"checks\":%u,\"gameplay_verified\":false}\n",checks);
    return 0;
}
