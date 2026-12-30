// Address / guard fixture (user 2026-11-05 patch resilience). Maps an UNPACKED game EXE from disk as the process image, selects the
// address table of that build, switches every feature on and runs the real module guards (split_feature_guards / split_guards_match
// of src/native_split_install.inl, address gates included). Prints which features stay on and which the guards or gates switch off.
// local11: the observer block at the end hooks the entries of ga_observers (San14Sim version.dll) and runs every guard again.
// Reads files only, never the live game. Built twice: /DSPLIT_BASE and /DSPLIT_COMBAT (plus /DSPLIT_MODULE_FIXTURE), like the DLL fixtures.
//   address_guard_fixture <unpacked game exe>
#include "../src/split_module_api.h"
#include "../src/native_adapter.cpp"
#include <stdio.h>
// local10 G2 3.2: native_building_destruction.inl is not compiled here (adapter block 1854-1875), so its pure guard/form functions live in
// the profile header and are included on their own (pragma once keeps this harmless when the .inl is compiled too).
namespace building_destruction {
#include "../src/building_destruction_profile.h"
}
// local10 G4 5.1: same for the damage preview guard (native_damage_preview.inl is not compiled here either).
namespace damage_forecast {
#include "../src/damage_preview_profile.h"
}
// 2026-11-05 local3 (docs/HISTORY.md section 12): the convenience variant also runs the guards of the imported-code
// units (modpack, traits9: /DSPLIT_FIXTURE_MODPACK, generated payload headers from tools/build_addr_fixtures.ps1) and of the
// split_activate() installers (/DSPLIT_FIXTURE_ACTIVATE) against the real bytes of each build. Those used to be skipped by
// SPLIT_MODULE_FIXTURE, which is how the local2 rollback (imported code that only accepts the reference EXE) went unseen.
#ifdef SPLIT_FIXTURE_ACTIVATE
#include "../src/native_speed_buttons.inl"
#include "../src/native_stat_exp.inl"
#include "../src/native_dispatch_days.inl"
#include "../src/native_mediation_plus.inl"
#include "../src/native_ui_callable.inl"
#include "../src/native_lord_change.inl"
#include "../src/native_drag_learn.inl"   // before tactic_priority: the sortie 「전법 추가」 uses drag_learn::slots_used / can_learn
#include "../src/native_tactic_priority.inl"
#include "../src/native_region_officers.inl"
#include "../src/native_ccz_editor.inl"
#include "../src/native_ccz_title.inl"
// local5: installers whose guards used to be skipped by SPLIT_MODULE_FIXTURE (name_lookup was rejected in the real game on 1a4a447d)
#include "../src/native_name_lookup.inl"
#include "../src/native_occupy_fast.inl"
#include "../src/native_caravan_stay.inl"
#include "../src/native_hire.inl"
#endif

#include "map_exe.h"
#define FLAGS(X) X(merit) X(awards) X(recruit) X(injury) X(recruit_ai) X(awards_ai) X(injury_herbal) X(domestic) X(population) \
    X(region_officers) X(domestic_free) X(region_officer_traits) X(battle_rules) X(loyalty) X(terrain_edit) \
    X(building_destruction_all) X(building_destruction_boost) X(diplomacy_counterturn) X(damage_preview) X(traits9) X(tooltip_collab) \
    X(stats200) X(battle_deaths) X(scenery_skip) X(stats200_growth) X(speed_buttons) X(occupy_fast) X(fast_save) \
    X(caravan_stay) X(hire_editor) X(fast_menu) X(advisor_briefing) X(appear_batch) X(area_index) X(path_fast) X(face_keep) X(face_prefetch) \
    X(stat_exp) X(dispatch_days) X(mediation_plus) X(drag_learn) X(lord_change) X(tactic_priority) X(distance) X(name_lookup) X(layout_keep) X(group_board) X(board_routes) \
    X(ai_wall_block) X(ai_build_control) X(district_intercept_block) X(combat_cut) X(hit_response) X(obstacle) X(recall_veto) \
    X(sortie_formation) X(departures) X(group_advance) X(stationary_retreat) X(morale) X(support) X(mission_v2) \
    X(ai_max_aggression) X(attack_recheck_fix) X(ccz_sprites) X(ccz_block) X(ccz_critical)
int main(int argc,char **argv) {
    if(argc!=2) {fprintf(stderr,"usage: address_guard_fixture <exe>\n");return 2;}
    image=map_exe(argv[1]);
    if(!image) {fprintf(stderr,"cannot map %s\n",argv[1]);return 2;}
    // GA_FIXTURE_BUILD = column of a candidate table (tools/patch_next.py: [reference, target]); the committed table has one column (0)
    {char gb[16]={};if(GetEnvironmentVariableA("GA_FIXTURE_BUILD",gb,sizeof(gb)))ga::load_build(ga::state(),atoi(gb));}
    auto reset_features=[] {
        memset(&mod_features,1,sizeof(mod_features));
        mod_features.trace_original=false;mod_features.ai_trace=false;mod_features.convenience=true;mod_features.ccz_far_keep=false;
        mod_features.terrain_diag_mode=0;mod_features.population_rate=4;mod_features.merit_troops_level=4;
    };
    reset_features();
    bool before[128]={};
    unsigned n=0;
#define SAVE(name) before[n++]=mod_features.name;
    FLAGS(SAVE)
#undef SAVE
    bool guards_ok=true;
    const char *guard_only[128]={};unsigned guard_only_n=0;
    std::string single_json;
#ifndef SPLIT_COMBAT
    // each guard on its own (before the gates), so a failing feature can be traced to the function whose bytes differ
    struct G {const char *name;bool ok;};
    auto track=[](const char *name,bool ok) {return G{name,ok};};
    auto make_single=[&]()->std::vector<G> {return std::vector<G>{track("terrain_trees",terrain_trees_guards_match()),track("expert",expert_guards_match()),track("merit_save",merit_save_guards_match()),
        track("merit_gameplay",merit_gameplay_guards_match()),track("recruit_ui",recruit_ui_guards_match()),track("recruit_alert",recruit_alert_guards_match()),
        track("recruit_ai",recruit_ai_guards_match()),track("injury",injury_guards_match(true,false)),track("injury_herbal",injury_guards_match(false,true)),
        track("awards",award_guards_match()),track("loyalty",loyalty_guards_match()),track("area_index",area_index_guards_match()),track("path_fast",path_fast_guards_match()),track("path_fast_node_base",path_fast::node_base_ok()),
        track("building_destruction",building_destruction::guards_match()),track("damage_preview",damage_forecast::guards_match()),
        track("building_destruction_form",building_destruction::capture_shape_ok()),
        track("diplomacy_intel",diplomacy_intel_guards_match()),
        // diplomacy_rate_form / diplomacy_coeff_ids removed 2026-12-07 with the archived overinvest (development/retired/20261207_diplomacy_overinvest)
        track("advisor_briefing",advisor_briefing_guards_match()),track("terrain_edit",terrain_edit_guards_match())
#ifdef SPLIT_FIXTURE_MODPACK
        ,track("trait_hover",trait_hover_guards_ok()),track("battle_deaths",battle_deaths_guards_ok()),
        // docs/HISTORY.md 4-2: the four CALL rows (E8 -> original callee), the 295C5F span bytes and its je target, from the profile tables
        track("battle_deaths_rows",[]{
            for(const auto &st:battle_deaths_sites) {
                int rel=0;memcpy(&rel,image+st.site_rva+1,4);
                if(image[st.site_rva]!=0xE8 || static_cast<long long>(st.site_rva)+5+rel!=static_cast<long long>(st.original_rva))return false;
            }
            if(memcmp(image+battle_deaths_span_rva,battle_deaths_span_expect,battle_deaths_span_len)!=0)return false;
            int rel=0;memcpy(&rel,image+battle_deaths_span_rva+4,4);
            return static_cast<long long>(battle_deaths_span_rva)+8+rel==static_cast<long long>(battle_deaths_reject_rva);
        }()),track("modpack_stats200",stats200_guards_match(true,false)),
        track("modpack_growth",stats200_guards_match(false,true)),track("modpack_collab",modpack_guards_match(true,false)),
        track("modpack_scenery",modpack_guards_match(false,true)),track("traits9_slots",traits9_guards_match()),
        // local10 G3 4.1: the runtime `before` copy (guards passed first) equals the image of the running build for every core row and
        // site, and the manifest literals too (the literals are the bytes of the reference build, W1-E)
        track("traits9_before_runtime",[]{
            if(!traits9_guards_match() || !traits9_copy_before())return false;
            for(size_t n=0;n<sizeof(traits9_core)/sizeof(traits9_core[0]);++n) {
                const auto &r=traits9_core_rt[n];
                if(!r.rva || memcmp(r.before,image+r.rva,r.size) || memcmp(r.before,traits9_core[n].before,r.size))return false;
            }
            unsigned literal_differs=0;
            for(unsigned i=0;i<T9_SITE_COUNT;++i) {
                const auto &p=traits9_patches[i];const auto &s=traits9_sites[i];
                if(p.rva!=s.rva || p.size!=s.size || memcmp(p.before,image+p.rva,p.size))return false;
                if(memcmp(p.before,s.before,s.size))++literal_differs;
            }
            return literal_differs==0;
        }()),
        // local235 (2026-11-18): the source rewrite of the three borrowed caves builds its relays and the officer-list tables
        // from this EXE: loop heads from the original jl rel8, the ability-tab tables from the original RIP operands, the list
        // tables pass their shape checks, and the relays jump back to the end of each site.
        track("traits9_emit",[]{
            if(!prepare_traits9() || !traits9_list_ready)return false;
            auto target=[](unsigned stub,unsigned at) {int r;memcpy(&r,traits9_mem+stub+at,4);return traits9_mem+stub+at+4+r;};
            const unsigned basic=traits9_stub[T9_BASIC_INIT_COUNT],abil=traits9_stub[T9_ABIL_INIT_COUNT];
            if(target(basic,16)!=image+traits9_sites[T9_BASIC_INIT_COUNT].rva-0x55)return false;   // 8E1630 = 8E1685+6-0x5B
            if(target(abil,15)!=image+traits9_sites[T9_ABIL_INIT_COUNT].rva-0x70)return false;    // 8E25F0 = 8E2660+6-0x76
            static const int local[5]={19,20,21,22,23},parts[5]={50,51,52,53,54};
            if(memcmp(traits9_rip(traits9_sites[T9_ABIL_INIT_TABLE].rva,6,10),local,sizeof local) ||
               memcmp(traits9_map_table+19,parts,sizeof parts))return false;
            const unsigned char *data=traits9_mem+kT9Code;int *tab;memcpy(&tab,data+kT9PagesOff+kT9TraitPage*kT9PageRec,8);
            if(tab!=reinterpret_cast<const int *>(data+kT9TabOff) || tab[6]!=0xD5 || tab[10]!=-1)return false;
            unsigned header;memcpy(&header,data+kT9ColsOff+216*kT9ColRec+0x48,4);
            const unsigned list=traits9_stub[T9_LIST_INIT];
            return header==0x3EA && target(list,54)==image+traits9_sites[T9_LIST_INIT].rva+15;
        }()),
        // local236 편집 장수 일람(4CCBE3): 위 줄의 prepare_traits9() 결과를 그대로 본다(중괄호 목록은 왼쪽부터 평가).
        // 1형 표·탭 표 두 개가 모양 검사를 통과하고, 새 열 0x32 머리말 = 0x3EA, 두 탭 표의 개성 탭 = 확장 목록, 중계는 자리+15로 돌아감.
        track("traits9_edit_list",[]{
            if(!traits9_mem || !traits9_edit_list_ready)return false;
            auto target=[](unsigned stub,unsigned at) {int r;memcpy(&r,traits9_mem+stub+at,4);return traits9_mem+stub+at+4+r;};
            const unsigned char *data=traits9_mem+kT9Code;
            unsigned header;memcpy(&header,data+kT9EColsOff+(kT9ECols+3)*kT9ColRec+0x48,4);
            uint64_t number;memcpy(&number,data+kT9EColsOff+(kT9ECols+3)*kT9ColRec,8);
            for(unsigned off:{kT9EPagesAOff,kT9EPagesBOff}) {
                int *tab;memcpy(&tab,data+off+kT9ETraitPage*kT9PageRec,8);
                if(tab!=reinterpret_cast<const int *>(data+kT9ETabOff) || tab[6]!=0x2F || tab[9]!=0x32 || tab[10]!=-1)return false;
            }
            return header==0x3EA && number==0x32 && target(traits9_stub[T9_EDIT_LIST_INIT],75)==image+traits9_sites[T9_EDIT_LIST_INIT].rva+15;
        }()),
        // local236 traits9_screens(개성 9칸 범위 B): 자리 66개가 모두 풀리고 등록표 행과 하나씩 맞으며, 호출·점프 행은 이 EXE에서 원래
        // 대상으로 가고, 유닛 편성 탭 두 곳은 call [r10+138h] 그대로.
        track("traits9_screens_sites",[]{
            traits9_screens::Site s[traits9_screens::kMaxRows];
            const unsigned n=traits9_screens::build_sites(s);
            if(n!=traits9_screens::kRows || traits9_screens::registry_count()!=traits9_screens::kRows)return false;
            for(unsigned i=0;i<n;++i) {
                const LayoutRow *r=s[i].rva?traits9_screens::registry_row(s[i].rva):nullptr;
                if(!r || !r->original)return false;
                if(r->kind!=LR_VT) {
                    const unsigned char op=r->kind==LR_CALL?0xE8:0xE9;int rel;memcpy(&rel,image+r->rva+1,4);
                    if(image[r->rva]!=op || r->rva+5+rel!=r->original)return false;
                }
            }
            for(unsigned site:{GA(GA_7D4B72),GA(GA_7D5815)})
                if(!site || memcmp(image+site,traits9_screens::kUnitCall,7))return false;
            return true;
        }()),
        // ships1226-24: the scenario editor's relays on the five CALLs that read a formation and the two that show the damage of an attack (traits1227-2). Each of them, and all of them, leave both fingerprints whole; a CALL that goes
        // elsewhere inside the game, or another byte beside a relay, is still a changed game. The bytes are put back.
        track("form_stat_relays",[]{
            namespace sites=form_stat_sites;const auto whole=[]{return path_fast_guards_match() && damage_forecast::guards_match();};
            const auto turn=[](unsigned k,int to) {memcpy(image+sites::site(k)+1,&to,4);};
            const auto from=[](unsigned k,unsigned to) {return static_cast<int>(to-sites::site(k)-5);};
            bool ok=whole();
            for(unsigned k=0;k<sites::Sites;++k) {
                ok=ok && sites::site(k) && image[sites::site(k)]==0xE8 && !sites::relayed(image,sites::site(k));int was;memcpy(&was,image+sites::site(k)+1,4);ok=ok && was==from(k,sites::target(k));
                turn(k,from(k,0u-0x10000u));ok=ok && sites::relayed(image,sites::site(k)) && whole();
                unsigned char *beside=image+sites::site(k)+5;*beside^=1;ok=ok && !whole();*beside^=1;
                turn(k,from(k,sites::target(k?0u:1u)));ok=ok && !whole();turn(k,from(k,sites::target(k)));
            }
            for(unsigned k=0;k<sites::Sites;++k)turn(k,from(k,0u-0x10000u));
            ok=ok && whole();for(unsigned k=0;k<sites::Sites;++k)turn(k,from(k,sites::target(k)));
            return ok && whole();
        }()),
        // local236 traits9_screens 배치 계산(traits9_screens.h, 게임 함수 없음): 세로 5칸 → 2열, 편집기 2×3 → 3×3, 유닛 탭 2열×5행.
        // indep1222-8: 툴팁이 없으면 일기토 네 칸을 9칸 기능이 건다: 네 칸 모두 trait_hover의 vtable 행이고 이 EXE에서 원래 함수를 가리킨다.
        // 칸 trait_hover.yield가 없거나(편의 DLL이 낡음) 다른 모드 툴팁에 양보 중이거나 툴팁이 있으면 걸지 않는다.
        // review1228: the package of the new traits stands in 232030, 3507F0 and 361120. A relay on any of its places leaves both fingerprints whole; a jump that stays in the game, another byte beside it or a rest that is not filled is a changed game.
        track("extra_trait_places",[]{
            const auto whole=[]{return region_officers::guards_match() && trait_hover_guards_ok();};bool ok=whole();unsigned inside=0;
            for(const extra_trait_seen::Place &p:extra_trait_seen::places) {
                const unsigned at=GA(p.id)?GA(p.id)+p.at:0u;if(!at || memcmp(image+at,p.before,p.len)) {ok=false;continue;}
                const auto jump=[&](unsigned to) {const int d=static_cast<int>(to-at-5);image[at]=0xE9;memcpy(image+at+1,&d,4);memset(image+at+5,0x90,p.len-5);};
                jump(0u-0x10000u);ok=ok && whole();
                image[at+p.len]^=1;const bool beside=whole();image[at+p.len]^=1;jump(0x1000);const bool in_game=whole();jump(0u-0x10000u);image[at+5]=0x0F;const bool rest=whole();
                if(!beside || !in_game || !rest) {++inside;ok=ok && !beside && !in_game && !rest;}
                memcpy(image+at,p.before,p.len);
            }
            return ok && inside==3 && whole();
        }()),
        track("traits9_screens_duel_alone",[]{
            traits9_screens::Site own[4];traits9_screens::duel_sites(own);
            for(const auto &o:own) {
                const LayoutRow *r=nullptr;
                for(unsigned i=0;i<layout_row_count;++i)if(o.rva && layout_rows[i].rva==o.rva)r=&layout_rows[i];
                if(!r || r->kind!=LR_VT || !r->original || strcmp(r->owner,"trait_hover") || (r->flags&LAYOUT_NEED_WHITELIST))return false;
            }
            const bool yes=true,no=false;
            return t9s::own_duel(false,&no) && !t9s::own_duel(false,&yes) && !t9s::own_duel(false,nullptr) && !t9s::own_duel(true,&no);
        }()),
        track("traits9_screens_geometry",[]{
            const int slots5[5]={0,1,2,3,4},late[3]={0,2,6};
            if(t9s::wants_grid(5,slots5) || !t9s::wants_grid(6,slots5) || !t9s::wants_grid(3,late) || t9s::wants_grid(0,slots5))return false;
            t9s::Rect in[5],out[9];
            for(int i=0;i<5;++i)in[i]={100,10+i*30,120,24};
            if(!t9s::measure_grid(in,out) || out[1].x!=161 || out[1].w!=59 || out[8].x!=100 || out[8].y!=130)return false;
            for(int i=0;i<5;++i)in[i]={(i&1)?120:10,20+(i>>1)*30,100,24};
            if(!t9s::editor_grid(in,out) || out[1].x!=81 || out[1].w!=66 || out[8].x!=152 || out[8].y!=80)return false;
            int x=50,y=40,w=120;
            if(!t9s::unit_tab(0,nullptr,nullptr,x,y,w,24) || x!=50 || y!=40 || w!=59)return false;
            const t9s::Rect first={50,40,59,24};
            x=50;y=130;w=120;
            if(!t9s::unit_tab(3,&first,nullptr,x,y,w,24) || x!=111 || y!=70 || w!=59)return false;
            x=50;y=40;w=40;
            return !t9s::unit_tab(0,nullptr,nullptr,x,y,w,24) && w==40;   // 폭 62 미만: 원래 인자 그대로
        }()),
        // s67 refactor1214-41: 글자 노드 모형(뜬 글자·다음 글자). 폭을 바꾸면 뜬 글자가 다음 글자로 되돌아온다(원작 ACFEF0).
        // 첫 채우기 뒤 칸 1을 바꿔 다시 채우고 그려도 모든 칸이 새 글자여야 한다(5개·6개·9개, 줄었다 늘어나는 경우 포함).
        track("traits9_unit_text_order",[]{
            struct Node {int shown,next;} node[9]={};
            int wrote[9]={},mode=2;
            auto resize=[&](int to) {if(mode==to)return false;for(unsigned k=0;k<5;++k)node[k].next=node[k].shown;mode=to;return true;};
            auto fill=[&](const int *text,unsigned n) {
                for(unsigned u=0;u<n;++u) {
                    t9s::unit_before_text(u,resize,[&](unsigned k) {node[k].next=wrote[k];});
                    node[u].next=wrote[u]=text[u];
                }
                for(unsigned u=0;u<n;++u) {node[u].shown=node[u].next;if(node[u].shown!=text[u])return false;}
                return true;
            };
            const int a[9]={11,59,13,14,15,16,17,18,19},b[9]={11,10,13,14,15,16,17,18,19},c[9]={21,22,23,24,25,26,27,28,29};
            return fill(a,8) && fill(b,8) && fill(a,8) && fill(c,5) && fill(b,6) && fill(a,5) && fill(c,9) && fill(b,9);
        }()),
        // local10: 1a4a447d has the short JE+NOP3 whose JE target MOV ESI,100 is the relay site
        track("modpack_clamp_form",modpack_clamp_short()==GA(GA_231AFB)+0x47)
#endif
#ifdef SPLIT_FIXTURE_ACTIVATE
        ,track("activate_speed_buttons",speed_buttons::guards_match()),track("activate_lord_change",lord_change::guards_match()),track("activate_tactic_priority",tactic_priority::guards_match()),
        track("activate_region_officers",region_officers::guards_match()),track("activate_mediation_plus",mediation_plus::guards_match()),
        track("activate_stat_exp",stat_exp::guards_match()),track("activate_dispatch_days",dispatch_days::guards_match()),
        track("activate_ccz_title",ccz_title::guards_match()),track("activate_name_lookup",name_lookup_guards_match()),
        track("activate_occupy_fast",occupy_fast::guards_match()),track("activate_caravan_stay",caravan_stay::guards_match()),track("activate_hire",hire::guards_match()),
        track("activate_drag_learn",drag_learn::guards_match())
#endif
    };};
    const std::vector<G> single=make_single();
    unsigned slots_bad=0;
    for(const auto &p:split_pointers)if(p.slot && p.original && pointer(image,p.slot)!=image+p.original)++slots_bad;
    printf("{\"guard_single\":{");
    for(size_t k=0;k<single.size();++k)printf("%s\"%s\":%s",k?",":"",single[k].name,single[k].ok?"true":"false");
    printf(",\"split_pointer_slots_bad\":%u}}\n",slots_bad);
    for(size_t k=0;k<single.size();++k) {   // the same results as a flat list for the final JSON line
        char entry[96];snprintf(entry,sizeof(entry),"%s\"%s\":%s",single_json.empty()?"":",",single[k].name,single[k].ok?"true":"false");
        single_json+=entry;
    }
#endif
    // pass 1: original-byte guards only (gates return at once when no id is unresolved)
    {
        unsigned saved=ga::state().unresolved;ga::state().unresolved=0;
        auto copy=mod_features;
#ifdef SPLIT_COMBAT
        split_guards_match();
#else
        split_install.save_ready=true;split_feature_guards();
#endif
        unsigned j=0;
#define GONLY(name) if(before[j++] && !mod_features.name)guard_only[guard_only_n++]=#name;
        FLAGS(GONLY)
#undef GONLY
        ga::state().unresolved=saved;mod_features=copy;
    }
    // pass 2: guards plus address gates
#ifdef SPLIT_MODPACK
    trait_hover_off=false;
#endif
#ifdef SPLIT_COMBAT
    guards_ok=split_guards_match();
    const char *mode="combat";
#else
    split_install.save_ready=true;
    split_feature_guards();
    const char *mode="convenience";
#endif
    // Exactness of the known-build guards (B stage 2026-11-05): ga::mcmp / ga::mcmp_at compare the exact bytes of the known build,
    // so a changed byte inside a relocatable field (rel32 of the CALL at 2B07C0+0x12) is seen.
    int exact_pristine=-1,exact_tampered=-1,exact_at_pristine=-1,exact_at_tampered=-1;
    if(GA(GA_2B2A90)) {
        unsigned rv=GA(GA_2B2A90);
        unsigned char want[8]={};
        memcpy(want,image+rv+18,5);                  // the expectation = the pristine bytes of the reference build
        unsigned char *p=image+rv+19,keep=*p;
        exact_pristine=ga::mcmp(image,GA_2B2A90,18,want,5);
        exact_at_pristine=ga::mcmp_at(image,rv+18,want,5);
        *p=static_cast<unsigned char>(keep^1);
        exact_tampered=ga::mcmp(image,GA_2B2A90,18,want,5)!=0;
        exact_at_tampered=ga::mcmp_at(image,rv+18,want,5)!=0;
        *p=keep;
    }
    // the entry-hook relay copies the 5 displaced bytes from the image: the fifth byte is push r14 (0x56) in 1a4a447d
    const int adjacency_push=GA(GA_2B2A90)?image[GA(GA_2B2A90)+4]:-1;
    printf("{\"adjacency_push\":%d,\"exact_pristine\":%d,\"exact_tampered\":%d,\"exact_at_pristine\":%d,\"exact_at_tampered\":%d,\"status\":\"address_guard_fixture_done\",\"build\":\"%s\",\"module\":\"%s\",\"guards_ok\":%s,\"unresolved_ids\":%u,\"disabled\":[",
        adjacency_push,exact_pristine,exact_tampered,exact_at_pristine,exact_at_tampered,
        ga_builds[ga::state().build].name,mode,guards_ok?"true":"false",ga::state().unresolved);
    unsigned i=0,out=0;
#define SHOW(name) if(before[i++] && !mod_features.name)printf("%s\"%s\"",out++?",":"",#name);
    FLAGS(SHOW)
#undef SHOW
    // hover is an internal flag of tooltip_collab (no setting): reported as its own entry so the expected list names it
    bool hover_off=false;
#ifdef SPLIT_MODPACK
    hover_off=trait_hover_off && mod_features.tooltip_collab;   // hover is only an entry of its own while tooltip_collab (collab slots) stays on
    if(hover_off)printf("%s\"hover\"",out++?",":"");
#endif
    printf("],\"hover_off\":%s,\"disabled_by_guard_only\":[",hover_off?"true":"false");
    for(unsigned k=0;k<guard_only_n;++k)printf("%s\"%s\"",k?",":"",guard_only[k]);
    // local11 (docs/HISTORY.md section 18): shared read-only observer tolerance. San14Sim's version.dll replaces the entry of 24
    // original functions (ga_observers: 23 traced functions + the daily-progress entry) by E9 rel32 + NOP padding that leaves the image.
    // The same bytes are written into the mapped image here: with ALL entries hooked every guard, the whole-text readiness and the imported-code
    // judgement must give exactly the pristine result; an E9 into the game, other padding, a changed byte behind the prefix and a longer prefix
    // must still be rejected. Fields of "observer" below are all true in a passing run (tools/check_addresses.py (c3)).
    std::string observer_json="null";
    {
        auto dos=reinterpret_cast<IMAGE_DOS_HEADER *>(image);
        const unsigned image_size=reinterpret_cast<IMAGE_NT_HEADERS64 *>(image+dos->e_lfanew)->OptionalHeader.SizeOfImage;
        constexpr unsigned N=GA_OBSERVER_COUNT;
        unsigned rv[N],len[N];
        unsigned char keep[N][16];
        bool table_ok=true;   // the generated original prefix bytes equal the bytes of this build's unpacked EXE
        for(unsigned ei=0;ei<N;++ei) {
            rv[ei]=ga_observers[ei].rva[0];len[ei]=ga_observers[ei].len;memcpy(keep[ei],image+rv[ei],16);
            if(memcmp(image+rv[ei],ga_observers[ei].bytes,len[ei]))table_ok=false;
        }
        auto index_of=[&](unsigned rva) {for(unsigned ei=0;ei<N;++ei)if(rv[ei]==rva)return ei;return N;};
        // E9 rel32 to target_rva, bytes [5,pad_len) = pad (the observer writes exactly len bytes: pad_len==len)
        auto hook=[&](unsigned ei,unsigned long long target_rva,unsigned pad_len,unsigned char pad) {
            unsigned char *e=image+rv[ei];
            memset(e+5,pad,pad_len>5?pad_len-5:0);e[0]=0xE9;
            int rel=static_cast<int>(static_cast<long long>(target_rva)-static_cast<long long>(rv[ei]+5));memcpy(e+1,&rel,4);
        };
        auto restore=[&] {for(unsigned ei=0;ei<N;++ei)memcpy(image+rv[ei],keep[ei],16);};
        auto outside=[&](unsigned ei) {return image_size+0x1000ull+ei*0x40ull;};
        auto text_ok=[&] {ga::ObserverSet set;return crc32_text_observed(set)==text_crc_now();};
        auto ready_exact=[&] {text_exact=false;CodeReadiness r={};const bool first=code_unpacked_ready(r);return first && text_exact;};
        auto raw_crc_ok=[&] {return crc32(image+0x1000,text_size_now())==text_crc_now();};
        bool all_singles_unchanged=true,all_features_unchanged=true,each_ok=true,deaths_pristine=true,deaths_all=true;
        bool bd_inside_fails=true,adv_inside_fails=true,tail_fails=true,pad_fails=true,longer_fails=true,int3_ok=true,adv_each_ok=true;
#ifndef SPLIT_COMBAT
        const unsigned ibd=index_of(GA(GA_1F5680)),iadv0=index_of(GA(GA_44B090)),iadv1=index_of(GA(GA_44C340));
        auto guard_state=[&](std::string &singles,std::string &features) {
            singles.clear();features.clear();
            for(const auto &g:make_single()) {singles+=g.name;singles+=g.ok?"+":"-";singles+=",";}
            reset_features();
#ifdef SPLIT_MODPACK
            trait_hover_off=false;
#endif
            split_install.save_ready=true;split_feature_guards();
            unsigned j=0;
#define OBS_FEATURE(name) if(before[j++] && !mod_features.name){features+=#name;features+=",";}
            FLAGS(OBS_FEATURE)
#undef OBS_FEATURE
#ifdef SPLIT_MODPACK
            if(trait_hover_off)features+="hover,";
#endif
        };
        auto deaths_ok=[&](bool &ok) {
#ifdef SPLIT_MODPACK
            ok=battle_deaths_guards_ok();
#else
            ok=true;
#endif
        };
        std::string base_singles,base_features,s2,f2;
        guard_state(base_singles,base_features);
#endif
        const bool pristine_raw=raw_crc_ok(),pristine_ready=ready_exact();
#ifndef SPLIT_COMBAT
        deaths_ok(deaths_pristine);
#endif
        // (1) every entry hooked at once: the plain CRC is wrong (the local10 failure), the observed CRC is exact
        for(unsigned ei=0;ei<N;++ei)hook(ei,outside(ei),len[ei],0x90);
        const bool all_raw_differs=!raw_crc_ok(),all_text_ok=text_ok(),all_ready=ready_exact();
#ifndef SPLIT_COMBAT
        deaths_ok(deaths_all);
        guard_state(s2,f2);
        all_singles_unchanged=s2==base_singles;all_features_unchanged=f2==base_features;
        const bool all_bd=building_destruction::guards_match(),all_adv=advisor_briefing_guards_match();
#else
        const bool all_bd=true,all_adv=true;
#endif
        restore();
#ifndef SPLIT_COMBAT
        // (2) each entry alone: whole-text CRC, building_destruction and advisor_briefing guards, every guard of the module
        for(unsigned ei=0;ei<N;++ei) {
            hook(ei,outside(ei),len[ei],0x90);
            each_ok=each_ok && text_ok() && building_destruction::guards_match() && advisor_briefing_guards_match();
            guard_state(s2,f2);
            each_ok=each_ok && s2==base_singles && f2==base_features;
            restore();
        }
        // (3) rejections
        if(ibd<N) {
            hook(ibd,0x2000,len[ibd],0x90);   // JMP into the game image: another patch
            bd_inside_fails=!building_destruction::guards_match() && !text_ok();restore();
            hook(ibd,outside(ibd),len[ibd],0x90);image[rv[ibd]+len[ibd]]^=1;   // changed byte behind the prefix
            tail_fails=!building_destruction::guards_match() && !text_ok();restore();
            hook(ibd,outside(ibd),len[ibd]+1,0x90);   // observer longer than the table prefix: the byte behind it is no longer original
            longer_fails=!building_destruction::guards_match() && !text_ok();restore();
        } else bd_inside_fails=tail_fails=longer_fails=false;
        if(iadv0<N && iadv1<N) {
            hook(iadv0,0x2000,len[iadv0],0x90);adv_inside_fails=!advisor_briefing_guards_match();restore();
            hook(iadv0,outside(iadv0),len[iadv0],0x90);image[rv[iadv0]+len[iadv0]+3]^=1;
            tail_fails=tail_fails && !advisor_briefing_guards_match();restore();
            hook(iadv1,outside(iadv1),6,0x90);   // E9 + 1 NOP only: five original bytes of the 11-byte prefix remain
            pad_fails=!advisor_briefing_guards_match() && !text_ok();restore();
            hook(iadv1,outside(iadv1),len[iadv1],0xAA);   // padding that is neither NOP nor INT3
            pad_fails=pad_fails && !advisor_briefing_guards_match();restore();
            hook(iadv1,outside(iadv1),len[iadv1],0xCC);   // INT3 padding is accepted
            int3_ok=advisor_briefing_guards_match() && text_ok();restore();
        } else adv_inside_fails=pad_fails=int3_ok=false;
        adv_each_ok=advisor_briefing_guards_match();
#else
        if(index_of(GA(GA_44C340))<N) {
            const unsigned ei=index_of(GA(GA_44C340));
            hook(ei,0x2000,len[ei],0x90);bd_inside_fails=!text_ok();restore();
            hook(ei,outside(ei),len[ei],0x90);image[rv[ei]+len[ei]]^=1;tail_fails=!text_ok();restore();
            hook(ei,outside(ei),6,0x90);pad_fails=!text_ok();restore();
            hook(ei,outside(ei),len[ei]+1,0x90);longer_fails=!text_ok();restore();
            hook(ei,outside(ei),len[ei],0xCC);int3_ok=text_ok();restore();
        } else bd_inside_fails=tail_fails=pad_fails=longer_fails=int3_ok=false;
#endif
        // (4) a patch of an observed entry is a real conflict: the observer stays, the feature that wants the entry stays off
        bool conflict_blocks=false,pristine_link=false;
        {
            const unsigned ei=index_of(GA(GA_44C340))<N?index_of(GA(GA_44C340)):0;
            CodeLink link;
            pristine_link=prepare_link(link,rv[ei],0xE9,image+0x40);
            hook(ei,outside(ei),len[ei],0x90);
            conflict_blocks=!prepare_link(link,rv[ei],0xE9,image+0x40) && !prepare_bytes(link,rv[ei]+2,keep[ei],3) && ga::observer_overlaps(image,rv[ei],5);
            restore();
        }
        const bool pristine_after=raw_crc_ok() && ga::observer_overlaps(image,rv[0],5)==false;
        char text[1200];
        snprintf(text,sizeof(text),"{\"count\":%u,\"table_ok\":%s,\"pristine_raw\":%s,\"pristine_ready\":%s,\"deaths_pristine\":%s,\"all_raw_differs\":%s,\"all_text_ok\":%s,\"all_ready\":%s,"
            "\"deaths_all\":%s,\"all_bd\":%s,\"all_adv\":%s,\"all_singles_unchanged\":%s,\"all_features_unchanged\":%s,\"each_ok\":%s,\"inside_fails\":%s,\"adv_inside_fails\":%s,"
            "\"tail_fails\":%s,\"pad_fails\":%s,\"longer_fails\":%s,\"int3_ok\":%s,\"conflict_blocks\":%s,\"pristine_link\":%s,\"adv_pristine\":%s,\"restored\":%s}",
            N,table_ok?"true":"false",pristine_raw?"true":"false",pristine_ready?"true":"false",deaths_pristine?"true":"false",all_raw_differs?"true":"false",
            all_text_ok?"true":"false",all_ready?"true":"false",deaths_all?"true":"false",all_bd?"true":"false",all_adv?"true":"false",all_singles_unchanged?"true":"false",
            all_features_unchanged?"true":"false",each_ok?"true":"false",bd_inside_fails?"true":"false",adv_inside_fails?"true":"false",tail_fails?"true":"false",
            pad_fails?"true":"false",longer_fails?"true":"false",int3_ok?"true":"false",conflict_blocks?"true":"false",pristine_link?"true":"false",adv_each_ok?"true":"false",
            pristine_after?"true":"false");
        observer_json=text;
    }
    printf("],\"observer\":%s,\"guard_single\":{%s}}\n",observer_json.c_str(),single_json.c_str());
    return 0;
}
