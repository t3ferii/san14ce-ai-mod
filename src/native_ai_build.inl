#pragma once
// Combat AI: build orders (try_build / try_other), moved verbatim out of native_adapter.cpp (W6-D).
static void build_skip(Obj army, Progress &p, unsigned facility, const char *reason) { COST_SCOPE("ai_build:build_skip");
    int day=game_day();
    if(p.build_audit_day!=day) {p.build_audit_day=day;p.build_audit_mask=0;}
    unsigned bit=1u<<facility;if(p.build_audit_mask&bit)return;
    p.build_audit_mask|=bit;log_event(reason,army_id(army),facility,word(army,0x2A));
}
static bool campaign_mountain(unsigned hex);      // native_campaign_support.inl
// local211 (user 2026-11-17 "군악대 ... 매일 확인할때 목표로 가는 길쪽으로만 확인할수 있나? 산악지형에 올라갔다가 내려갔다가 반복할까봐"):
// the goal of the army asking for a morale band (campaign_morale_goal / the route hook's goal), set around its try_build.
static __declspec(thread) unsigned band_way_goal=48400;
// 2026-12-07: a second band for a cut army stands within 4 hexes of this one (both reach the same hexes; the original keeps 3 apart)
static __declspec(thread) unsigned band_near_hex=48400;
// local213 (user 2026-11-17 "하루한번이 한턴(한순 / 10일)이지? 그렇게 바꿔주고 원작 건설 조건을 만족해야해", "강이나 이웃 군사시설 2헥스
// 성 3헥스 내에 겹쳐짓는일이 있어선 안돼"): a morale band (preferred 7) is tried at most once per 순 per army (same army,
// commander and world). local215 (user 2026-11-17 "5일에 건설 실패 했어 그럼 15일날 다시풀리는거야? ... 1-10일 11-20일 21-30일
// 순서로 턴이 진행"): the period is the 순 (elapsed day / 10; months are 30 days, so 순 starts are 10 days apart, KB
// rules_time 1), not 10 days from the try: a try on day 5 opens again on day 11. The AI nodes that ask for a band run at
// the 순 start anyway (log: every build_started / route_morale_build day is a 순 start), several calls per army that day. The site still passes the original final check 27A8D0 -> 27AAC0 (band = class 2,
// terrain mask 0xE plain/road/sand: no river, no mountain; spacing ring; region cap; cost 2AD6C0), the strict rules hooked
// on 27AAC0 for computer forces (military 2-hex spacing incl. unfinished sites, nothing within 3 hexes of a city or gate
// footprint) and military_spacing_blocked / military_order_near below (other armies' pending military build orders).
static constexpr int kBandPeriodDays=10;
struct BandTry {Obj root=nullptr,army=nullptr;unsigned short commander=0;int day=0;};
static BandTry band_tries[501];
static bool band_try_due(Obj army,bool mark) {
    const unsigned id=army_id(army);if(!id || id>500)return false;
    BandTry &t=band_tries[id];const int day=game_day();
    if(t.root==world() && t.army==army && t.commander==word(army,0x12) && day>=t.day && day/kBandPeriodDays==t.day/kBandPeriodDays)return false;
    if(mark) {t.root=world();t.army=army;t.commander=static_cast<unsigned short>(word(army,0x12));t.day=day;}
    return true;
}
// A band site is on the way: not a mountain (9/10/19), at most 2 hexes of detour toward band_way_goal, and reached by a
// shortest hex line that steps on no mountain (each step takes a neighbour one hex closer, a non-mountain one).
static bool band_site_on_way(unsigned here,unsigned hex) {
    if(here>=48400 || hex>=48400 || campaign_mountain(hex))return false;
    const unsigned goal=band_way_goal;
    if(goal<48400 && goal!=here && distance(here,hex)+distance(hex,goal)>distance(here,goal)+2)return false;
    unsigned c=here;
    for(int step=0;step<12 && c!=hex;++step) {
        const int nd=distance(c,hex)-1;unsigned next=48400;
        for(unsigned d=0;d<6 && next>=48400;++d) {const unsigned n=sortie::neighbor(c,d);if(n<48400 && distance(n,hex)==nd && (n==hex || !campaign_mountain(n)))next=n;}
        if(next>=48400)return false;   // every closer step is a mountain
        c=next;
    }
    return c==hex;
}
static bool try_build(Obj army, Progress &p, unsigned /*cohort_center: retired 2026-12-09*/=48400,unsigned preferred=0)
{
    COST_SCOPE("try_build");
    if(campaign_castle_locked(army))return false;
    // local269: a 조타 ship builds nothing (every site is on land; 71180 build_skip_spacing army 63 was a ship looking for a band site)
    if(p.helm)return false;
    // local-flagfix (user 2026-11-24 「수송부대는 군악대 건설하면 안돼」): a transport (army +0x10 == 2) builds nothing
    if(army[0x10]==2)return false;
    if (continue_build(army, p)) return true;
    // 2026-12-09 (user 「망루나 투석대 짓는 경로는 모두 지워줘 … 퇴역」, 「건설분기를 깔끔하게 사기회복 군악대 + 성가장가까운 요새 + …
    // 이렇게만 정리해줘」; COMBAT_REDESIGN 10.21): this writer only starts the morale band (preferred 7: campaign_band_daily, route_hook,
    // the wall companions, the urgent band). The siege ring (3..6 / local53·263·264 slots: 투석대·망루·요새·진·군악대·함정), the plain
    // order, capture credit, operation and sortie-column builds are retired (development/retired/20261209_build_cleanup); the military
    // layer orders the one fort near the target and its band itself.
    if (preferred!=7 || !band_try_due(army,true)) return false;   // local213/215: one morale band try per 순
    if (build_kind_banned(7)) return false;
    if (!p.credit && !p.build_chain) return false;
    Obj area = army_area(army);
    if (!valid(area) || distance(word(army, 0x2A), word(area, 0x3A)) >= 11) return false;
    if(p.build_center>=48400)p.build_center=word(area,0x3A);
    if(word(area,0x3A)!=p.build_center)return false;
    if(area_full(area)) {
        // Mixed hostile capacity is handled by the existing demolition path.
        if(!area_hostile_facilities(army,area)) {
            p.credit=false;p.build_chain=false;p.work_reviewed_center=p.build_center;
            if(p.regional_worker)p.region_target=48400;
        }
        build_skip(army,p,0,"build_skip_area_cap");return false;
    }
    Obj person = table(0x158, word(army, 0x12), 6000);
    Obj troops = table(0x7F8D8, word(army, 0x58), 500);
    Obj origin = fn<Obj(__fastcall *)(Obj)>(GA(GA_22BFE0))(army);
    if (!valid(person) || !valid(troops) || !valid(origin)) return false;
    Obj district = fn<Obj(__fastcall *)(Obj)>(GA(GA_22D4E0))(troops);
    Obj goal = fn<Obj(__fastcall *)(Obj, unsigned)>(GA(GA_32E3B0))(world(), p.operation_city?p.operation_city:word(troops, 0x16));
    Obj goal_force = valid(goal) ? fn<Obj(__fastcall *)(Obj)>(GA(GA_22E3E0))(goal) : nullptr;
    if(p.regional_worker)goal_force=nullptr;   // home groups name their own source city, not an enemy force
    Obj force = table(0xDF30, army_force(army), 51);
    if (!valid(district) || !valid(force)) return false;
    auto resource = *reinterpret_cast<int(__fastcall **)(Obj)>(pointer(origin, 0) + 0x90);
    // local210 (user 2026-11-17 "사기 떨어졌을때 건설 가능하면 군악대 바로 건설") / 2026-12-07: a computer army's band stands within 6
    // hexes of the army on its way (band_site_on_way), never on a siege ring.
    const bool morale_band=computer_side_army(army);
    const unsigned facility=7;
    Obj definition = table(0x73958, facility, 30);
    if (!valid(definition)) {build_skip(army,p,facility,"build_skip_definition");return false;}
    const int cost = fn<int(__fastcall *)(Obj, Obj)>(GA(GA_2AD6C0))(force, definition);
    if (cost < 0 || resource(origin) < cost) {build_skip(army,p,facility,"build_skip_money");p.build_retry_day=game_day()+10;return false;}
    GameList people; list_init(people, GA(GA_13466B0)); list_add(people, person);
    GameList candidates; list_init(candidates);
    fn<void(__fastcall *)(Obj, Obj, Obj, GameList *, Obj, Obj, Obj)>(GA(GA_BA100))
        (area, person, definition, &candidates, goal_force, district, nullptr);
    {   // the own land of the region within 6 hexes of the army (10 around the region centre for a player-side caller), after the native sites
        GameList local;list_init(local);
        Obj center=table(0xE270,morale_band?word(army,0x2A):p.build_center,48399);
        if(valid(center))fn<void(__fastcall *)(Obj,int,GameList *)>(GA(GA_2A9C90))(center,morale_band?6:10,&local);
        for(Link *item=list_first(local);item;item=item->next)if(valid(item->value) &&
            item->value[0x14]==army_force(army) && fn<Obj(__fastcall *)(Obj)>(GA(GA_22B8E0))(item->value)==area)
            list_add(candidates,item->value);
        list_free(local);
    }
    bool applied=false,offered=list_first(candidates)!=nullptr,native_rejected=false,out_of_range=false,spaced=false,off_way=false;
    for (Link *item = list_first(candidates); item && !applied; item = item->next) {
        Obj tile = item->value;
        if (!valid(tile) || tile[0x14] != army_force(army)) continue;
        unsigned hex = fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F830))(tile);
        if (hex >= 48400 || reserved_hex(hex, army)) continue;
        if (military_spacing_blocked(army, facility, hex) || military_order_near(army, facility, hex)) {spaced=true;continue;}
        if(morale_band && distance(word(army,0x2A),hex)>6) {out_of_range=true;continue;}
        if(morale_band && !band_site_on_way(word(army,0x2A),hex)) {off_way=true;continue;}   // local211
        if(morale_band && band_near_hex<48400 && distance(band_near_hex,hex)>4) {out_of_range=true;continue;}   // 2026-12-07 overlap
        if (!build_possible(&people, tile, definition)) {native_rejected=true;continue;}   // local216: one original check incl. unlock
        if (set_build(army, facility, hex)) {
            p.facility = static_cast<unsigned char>(facility);
            p.construction_hex = static_cast<unsigned short>(hex); p.credit = false;
            p.built_once = true; p.finished_build = false;
            p.build_chain=true;
            p.build_retry_day=game_day();p.build_rejections=0;
            log_event("build_started", army_id(army), facility, hex);
            applied = true;
        }
    }
    list_free(candidates);
    list_free(people);
    if(!applied) {
        build_skip(army,p,facility,!offered?"build_skip_native_candidates":
                   (native_rejected?"build_skip_native_check":out_of_range?"build_skip_band_range":spaced?"build_skip_spacing":
                    off_way?"build_skip_band_way":"build_skip_no_free_site"));
        p.build_retry_day=game_day()+10;
    }
    return applied;
}

/* These nodes do not read their own node object. Each resolves the supplied
 * Army and only reports success when the native alternative was selected. */
static bool try_other(Obj army, Obj node, Obj context)
{ COST_SCOPE("ai_build:try_other");
    if (army[0x37] != 4 || army[0x38] != 5) return false;
    static const unsigned alternatives[] = { GA(GA_1FFC0), GA(GA_1FF40), GA(GA_1F100), GA(GA_1FE80), GA(GA_1FEE0)};
    for (unsigned rva : alternatives) {
        if (fn<Execute>(rva)(node, context, army) == 1) {
            log_event("city_alternative", army_id(army), rva, word(army, 0x2A));
            return true;
        }
    }
    return false;
}
