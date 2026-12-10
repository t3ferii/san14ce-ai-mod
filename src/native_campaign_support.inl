#include "game_addresses.h"
/* Existing AI caller thread and policy_lock only. No morale writes: recovery
 * comes from a real owned music band. Reuse native construction and safe paths. */
static bool campaign_mountain(unsigned hex) { COST_SCOPE("campaign_support:campaign_mountain");
    Obj tile=table(0xE270,hex,48399);
    return valid(tile) && (tile[0x10]==9 || tile[0x10]==10 || tile[0x10]==19);
}
static void campaign_morale_save(Obj army,Progress &p) { COST_SCOPE("campaign_support:campaign_morale_save");
    if(p.morale_saved)return;
    memcpy(p.morale_order,army+0x2C,sizeof(p.morale_order));p.morale_flags=dword(army,0x1F0);
    Obj group=table(0x7F8D8,word(army,0x58),500);
    p.morale_group_mode=valid(group)?word(group,0x14):0;
    p.morale_group_goal=valid(group)?word(group,0x16):0;
    p.morale_saved=true;
}
static void campaign_morale_finish(Obj army,Progress &p) { COST_SCOPE("campaign_support:campaign_morale_finish");
    if(p.morale_saved) {
        fn<void(__fastcall *)(Obj)>(GA(GA_A3370))(army);
        memcpy(army+0x2C,p.morale_order,sizeof(p.morale_order));
        // Old waypoints start at the pre-detour hex. Replan from the band's
        // position to the original typed target instead of walking backward.
        for(unsigned i=0;i<5;++i)*reinterpret_cast<unsigned short *>(army+0x2C+i*2)=48400;
        *reinterpret_cast<unsigned *>(army+0x1F0)=p.morale_flags;
        {COST_EXTRA("mod_repath:campaign_support");fn<void(__fastcall *)(Obj)>(GA(GA_26E260))(army);}
    }
    p.morale_recovering=false;p.morale_saved=false;p.morale_building=false;
    p.morale_band=0;p.morale_hex=48400;
    log_event(army[0x1A]>=100?"morale_recovered_resume":"morale_detour_cancelled",army_id(army),army[0x1A],p.city);
}
static bool campaign_band(Obj army,unsigned id,bool complete=true) { COST_SCOPE("campaign_support:campaign_band");
    Obj b=table(0x6DA98,id,3000);
    if(!valid(b) || b[0x12]!=7 || b[0x13]!=army_force(army) || !word(b,0x14) || word(b,0x10)>=48400)return false;
    int maximum=fn<int(__fastcall *)(Obj)>(GA(GA_2AE450))(b);
    return maximum>0 && (!complete || word(b,0x14)>=maximum);
}
// 2026-12-08 (user 「군악대를 왜 완공안하고 바로 다른행동하는거야..?」; local452 log, day 90360..90459: of 42 bands the mod started,
// 20 builders were sent home by the original retreat node 10..20 days later, while bands took 20..30 days to stand; and the urgent
// step's own hold below read only +0x46, and it did not hold the 6 builders already working on a placed band (act 9, target kind
// 0xB = the facility, KB ai/roles.md 6-4a, 273AC0 act 8 -> 9): they fell through to morale_band_repair every turn. Which write left
// +0x46 short is not known, so a placed band is read from the target facility itself): the army is building an unfinished own band
// = act 8 with build kind 7, or act 9 on an own band that is not finished.
static bool building_own_band(Obj army) {
    if(!valid(army) || army[0x140])return false;
    if(army[0x37]==8)return army[0x46]==7;
    if(army[0x37]!=9 || army[0x38]!=0x0B)return false;
    const unsigned id=word(army,0x3A);
    return id && id<=3000 && campaign_band(army,id,false) && !campaign_band(army,id);
}
// 2026-12-09 (user 「군악대는 두번째 부대들이 수리해서 완성하긴했어 근데 첫부대들이 뭔가 원작판단받고 가는거같아」; local456 log, day
// 90360..90473: of 37 bands, 11 first builders kept act 9 on their unfinished own band for 30..60 days (band_build_retreat_vetoed every
// turn) and did not finish it, while one 3,000 army builds a band in about 14 days. Traced army 4: band 43436 at 157/300 on day 90390,
// that turn day its relay +0x2C became 44095 (y200, two rows off the site; no mod relay log), it walked off and the durability stood
// still for 10 days; on 90400 the relays were empty again (B6B00 clears them before each group judgment, functions.md) and it went back
// and finished. The original group judgment writes member relays while act, kind and target stay, so the claim alone did not keep the
// builder at the site.) On the turn day, a builder of a placed own band whose relays lead away from the band, or that stands off it, gets
// the original resume shape again (as morale_band_repair: A3370, act 9, target facility, relays cleared, 26E260).
static void band_builder_hold(Obj army) {
    if(!ai_turn_today() || army[0x37]!=9 || army[0x38]!=0x0B)return;
    const unsigned id=word(army,0x3A);
    Obj b=table(0x6DA98,id,3000);if(!valid(b))return;
    const unsigned at=word(b,0x10),here=word(army,0x2A);if(at>=48400 || here>=48400)return;
    unsigned off=48400;
    for(unsigned i=0;i<5 && off>=48400;++i) {const unsigned h=word(army,0x2C+i*2);if(h<48400 && distance(h,at)>1)off=h;}
    if(off>=48400 && distance(here,at)<=1)return;
    fn<void(__fastcall *)(Obj)>(GA(GA_A3370))(army);
    fn<void(__fastcall *)(Obj,int)>(GA(GA_2ECEA0))(army,9);
    fn<void(__fastcall *)(Obj,int,int)>(GA(GA_2ECF00))(army,11,static_cast<int>(fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F930))(b)));
    for(unsigned i=0;i<5;++i)fn<void(__fastcall *)(Obj,int,unsigned)>(GA(GA_2F05A0))(army,static_cast<int>(i),48400u);
    {COST_EXTRA("mod_repath:band");fn<void(__fastcall *)(Obj)>(GA(GA_26E260))(army);}
    log_event("band_builder_relay_reset",army_id(army),(off<48400?off:65535u)|(static_cast<unsigned>(distance(here,at))<<16),at);
    army_journal::note(army,L"군악대 (%u,%u) 짓던 중 원작 경유점 → 건설 자리로 되돌림",at%220,at/220);
}
static CampaignRoute campaign_band_route(Obj army,unsigned band_hex) {
    COST_SCOPE("campaign_band_route");
    CampaignRoute best;size_t length=48401;
    unsigned here=word(army,0x2A);
    if(distance(here,band_hex)<=1 && here!=band_hex && !campaign_mountain(here) && !campaign_city_danger(army,here)) {
        best.cells.push_back(here);return best;
    }
    for(unsigned d=0;d<6;++d) {
        unsigned hex=sortie::neighbor(band_hex,d);Obj tile=table(0xE270,hex,48399);
        if(!valid(tile) || tile[0x14]!=army_force(army) || campaign_mountain(hex))continue;
        CampaignRoute route=campaign_safe_route(army,hex,true);
        // Recovery must not borrow an unassigned logistics guard.
        if(!route.cells.empty() && route.guards.empty() && route.cells.size()<length) {length=route.cells.size();best=std::move(route);}
    }
    return best;
}
static unsigned campaign_morale_goal(Obj army,const Progress &p) { COST_SCOPE("campaign_support:campaign_morale_goal");
    if(p.campaign) {Obj c=campaign_goal(p.city);if(c)return fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F190))(c);}
    if(army[0x38]==9 && word(army,0x3A)<48400)return word(army,0x3A);
    for(unsigned i=0;i<5;++i)if(word(army,0x2C+i*2)<48400)return word(army,0x2C+i*2);
    return word(army,0x2A);
}
// local210 (user 2026-11-17 "군악대 왜이렇게 덜짓는것처럼 보일까? 지금조건에서 사기 떨어졌을때 건설 가능하면 군악대 바로 건설"): the
// route hook (morale_member) judges morale only when the original re-plans the army's group, so a band was often never tried.
// Each day a computer-side army at morale <= 85 with no finished own band within 5 hexes, no band in its region and nothing
// under construction tries a band through try_build (original cost, site and permission checks); its own build state is kept.
// local317 (user 2026-11-23 「1번하고 3번 빌드에 추가하자」 after the log review: retake units stood beside their base building a band
// and then a camp although [combat] retake_build is off, one ran into the 4-turn retreat): a retake unit builds no band without
// retake_build, as in v16.3.1 (this daily band came with local210 and also reached the retake units).
// 2026-12-07 (user 「사기가 70이하이거나 병참단절 상태가 되면 군악대 건설이 레이어 최상층으로」 → 「수복부대나 조타부대는 군악대를 지으면
// 안돼」): urgent = morale <= 70 or the army's supply cut (+0x26 bit1 clear, KB structs ARMY). An urgent band writes under the kUrgent
// family (order_layer: below a return, above the layer, 조타, retake, campaign and work), and only a finished own band within 5 hexes
// stops it (not any band of the region). Retake units (detachments included) and 조타 ships never build one.
// 2026-12-07 (user 「군악대짓는 조건을 70이하 현재사기/최대사기 80%이하 로 바꾸자. 산지를 걷는게 아닌이상 군악대 짓게」): a band is needed at
// morale <= 70, or morale <= 80 % of the army's maximum (230460: 100 + policy effects 10 / 0x47), or a cut supply; not while the army
// stands on or heads through a mountain (its hex or a relay). Every such band is urgent (kUrgent).
static bool band_needed(Obj army) {
    const unsigned morale=army[0x1A];
    const unsigned cap=ga::known(GA_230460)?fn<unsigned(__fastcall *)(Obj)>(GA(GA_230460))(army):100u;
    const bool low=morale<=70 || morale*100u<=(cap?cap:100u)*80u || !(army[0x26]&2);
    if(!low || campaign_mountain(word(army,0x2A)))return false;
    for(unsigned i=0;i<5;++i) {const unsigned h=word(army,0x2C+i*2);if(h<48400 && campaign_mountain(h))return false;}
    return true;
}
// 2026-12-07 (user 「군악대를 먼저지어야해. 특히 병참단절에 군악대 2개의 중첩범위에 들어가면 오히려 사기가 회복되기때문에 … 병참 짤린부대가
// 잇는건 어려워. 후속부대가 오거나 군악대로 회복한 뒤에 뭘해야지」): the urgent morale step, under kUrgent (below a return, above every
// mod family). A supplied army wants one finished own band in reach, a cut one two (it stands where both reach: a band reaches 2 hexes,
// and the original keeps military facilities 3 apart, so the second is built 3..4 hexes from the first). Order: wait in reach of the
// finished bands it needs; else, while enough are being built, wait by them; else build one (the second within 4 hexes of the first).
// It holds until morale is back at 95 % of the maximum, then the mission goes on. Retake units and 조타 ships never take it.
static constexpr unsigned kBandReach=2,kBandLook=6,kBandHelpers=3;
static bool band_urgent_write(Obj army,unsigned hex,unsigned site) {
    if(hex>=48400)return false;
    const unsigned here=word(army,0x2A);
    if(here==hex) {
        if(army[0x37]==13 && army[0x38]==9 && word(army,0x3A)==here)return true;
        if(!order_layer::allow(army,order_layer::kUrgent,site))return false;
        fn<void(__fastcall *)(Obj,int)>(GA(GA_2ECEA0))(army,13);
        fn<void(__fastcall *)(Obj,int,int)>(GA(GA_2ECF00))(army,9,static_cast<int>(here));
        return true;
    }
    if(army[0x37]==1 && army[0x38]==9 && word(army,0x3A)==hex)return true;
    if(!order_layer::allow(army,order_layer::kUrgent,site))return false;
    fn<void(__fastcall *)(Obj)>(GA(GA_A3370))(army);
    fn<void(__fastcall *)(Obj,int)>(GA(GA_2ECEA0))(army,1);
    fn<void(__fastcall *)(Obj,int,int)>(GA(GA_2ECF00))(army,9,static_cast<int>(hex));
    {COST_EXTRA("mod_repath:band");fn<void(__fastcall *)(Obj)>(GA(GA_26E260))(army);}
    return true;
}
// The own, non-mountain hex nearest the army within kBandReach of every band in `bands` (count n), nobody else on it; 48400 = none.
static unsigned band_stand(Obj army,const unsigned *bands,unsigned n) {
    const unsigned here=word(army,0x2A),own=army_force(army);
    if(!n || bands[0]>=48400)return 48400;
    unsigned best=48400;int best_d=1000;
    const int cx=static_cast<int>(bands[0]%220),cy=static_cast<int>(bands[0]/220);
    for(int y=(std::max)(0,cy-2);y<=(std::min)(219,cy+2);++y)for(int x=(std::max)(0,cx-2);x<=(std::min)(219,cx+2);++x) {
        const unsigned q=static_cast<unsigned>(y*220+x);
        bool ok=true;for(unsigned i=0;i<n && ok;++i)ok=distance(q,bands[i])<=static_cast<int>(kBandReach) && q!=bands[i];
        if(!ok || campaign_mountain(q))continue;
        Obj t=table(0xE270,q,48399);if(!valid(t) || t[0x14]!=own || word(t,0x1A))continue;
        bool taken=false;
        for(unsigned i=1;i<=500 && !taken;++i) {Obj o=table(0x7E838,i,500);taken=valid(o) && o!=army && word(o,0x2A)==q;}
        if(taken)continue;
        const int d=distance(here,q);if(d<best_d) {best_d=d;best=q;}
    }
    return best;
}
static bool campaign_band_daily(Obj army,Progress &p) { COST_SCOPE("campaign_band_daily");
    if(!computer_side_army(army) || army[0x140] || campaign_castle_locked(army) || p.forced_return)return false;
    if(p.regional_worker && p.retake)return false;   // local317; 2026-12-07: a retake unit never takes a build path
    if(p.helm)return false;                          // 2026-12-07: a 조타 ship builds no band
    if(word(army,0x16)<1000 || army[0x37]==11 || army[0x37]==12 || army[0x10]==2)return false;   // +0x10 2 = transport (user 2026-11-24)
    const unsigned here=word(army,0x2A);if(here>=48400)return false;
    // 2026-12-08: a band under way is finished first, before the morale test below (morale may have passed the line meanwhile,
    // or the band came from the route hook without this step); only a return outranks it.
    if(building_own_band(army)) {
        if(!order_layer::claim(army,order_layer::kUrgent,50))return false;
        band_builder_hold(army);
        return true;
    }
    const unsigned morale=army[0x1A];
    const unsigned cap0=ga::known(GA_230460)?fn<unsigned(__fastcall *)(Obj)>(GA(GA_230460))(army):100u,cap=cap0?cap0:100u;
    // 2026-12-07 (user 「사기를 100이상까지 회복을해야지」): the step holds until morale 100 (the maximum when that is lower)
    const unsigned target=cap<100u?cap:100u;
    const bool recovering=p.urgent_morale && morale<target;
    if(!recovering && !band_needed(army)) {
        if(p.urgent_morale)army_journal::note(army,L"사기 회복 끝 (사기 %u / 최대 %u) → 임무로",morale,cap);
        p.urgent_morale=false;return false;
    }
    if(!p.urgent_morale)army_journal::note(army,L"긴급 사기 시작 (사기 %u / 최대 %u%s)",morale,cap,(army[0x26]&2)?L"":L", 병참 끊김");
    p.urgent_morale=true;
    order_layer::Scope family(order_layer::kUrgent);
    // 2026-12-07 (user 「군악대 짓는다면서 요새 짓는경우도 있고」): another kind adopted from the army's own build order (a layer fort) is
    // not this step's build; try_build would continue it as if it were the band.
    if(p.facility && p.facility!=7) {p.facility=0;p.construction_hex=48400;}
    const unsigned need=(army[0x26]&2)?1u:2u;
    unsigned done[8],doing[8];unsigned nd=0,ng=0;
    unsigned repair_id=0,repair_hex=48400,repair_workers=0;
    for(unsigned id=1;id<=3000;++id) {
        Obj b=table(0x6DA98,id,3000);if(!valid(b) || b[0x12]!=7 || b[0x13]!=army_force(army))continue;
        const unsigned at=word(b,0x10);if(at>=48400 || distance(here,at)>static_cast<int>(kBandLook))continue;
        if(campaign_band(army,id) && nd<8)done[nd++]=at;
        else if(campaign_band(army,id,false) && ng<8) {
            doing[ng++]=at;
            // 2026-12-07 (user 「군악대 수리도 안하고」): an unfinished / damaged own band nobody works on is repaired by this army.
            // 2026-12-07 (user 「완공을기다려야지그래도. 건설을 같이 협동해서 짓거나」): an urgent army also joins a band fewer than
            // kBandHelpers armies work on, instead of standing by it; the nearest such band first.
            unsigned workers=0;
            for(unsigned i=1;i<=500;++i) {Obj o=table(0x7E838,i,500);if(valid(o) && o!=army && (o[0x37]==8 || o[0x37]==9) && word(o,0x42)==at)++workers;}
            if(workers<kBandHelpers && (!repair_id || distance(here,at)<distance(here,repair_hex))) {repair_id=id;repair_hex=at;repair_workers=workers;}
        }
    }
    for(unsigned i=1;i<=500 && ng<8;++i) {   // band orders of the force not started yet
        Obj o=table(0x7E838,i,500);if(!valid(o) || army_force(o)!=army_force(army) || (o[0x37]!=8 && o[0x37]!=9) || o[0x46]!=7)continue;
        const unsigned at=word(o,0x42);if(at<48400 && distance(here,at)<=static_cast<int>(kBandLook))doing[ng++]=at;
    }
    if(nd>=need) {   // wait where the finished bands reach
        const unsigned stand=band_stand(army,done,need);
        if(stand<48400 && band_urgent_write(army,stand,51)) {
            log_event("morale_band_wait",army_id(army),morale|(need<<8)|((army[0x26]&2)?0u:0x100u),stand);
            return true;
        }
    }
    if(repair_id && nd<need && order_layer::allow(army,order_layer::kUrgent,52)) {   // the original's resume shape (720E0): 9 + facility
        fn<void(__fastcall *)(Obj)>(GA(GA_A3370))(army);
        fn<void(__fastcall *)(Obj,int)>(GA(GA_2ECEA0))(army,9);
        fn<void(__fastcall *)(Obj,int,int)>(GA(GA_2ECF00))(army,11,static_cast<int>(fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F930))(table(0x6DA98,repair_id,3000))));
        {COST_EXTRA("mod_repath:band");fn<void(__fastcall *)(Obj)>(GA(GA_26E260))(army);}
        log_event("morale_band_repair",army_id(army),morale|(repair_workers<<8),repair_hex);   // value = morale | armies already on it << 8
        army_journal::note(army,repair_workers?L"군악대 (%u,%u) 협동 건설 (사기 %u, 함께 %u부대)":L"군악대 (%u,%u) 수리·이어 짓기 (사기 %u)",
                           repair_hex%220,repair_hex/220,morale,repair_workers);
        return true;
    }
    if(nd+ng>=need) {   // enough on the way: wait by them
        unsigned all[16];unsigned na=0;for(unsigned i=0;i<nd;++i)all[na++]=done[i];for(unsigned i=0;i<ng && na<need;++i)all[na++]=doing[i];
        const unsigned stand=band_stand(army,all,need);
        if(stand<48400 && band_urgent_write(army,stand,51))return true;
    }
    // 2026-12-07 (user 「협동건설하다 건설완료되니까 잠깐 바보됐다가 다시 군악대 범위로 가네 … 이 바보되는 시간이 좀 아깝다」; local423 log armies
    // 48/51/52, day 76240: a cut army needs two bands, one was done, nobody could build the second (no free site) and nothing was written,
    // so the original wrote a wait and 48 hit the 40-day return): with fewer bands than needed, an army that does not build this 순
    // waits in the reach of the bands there are (finished first), so it recovers part way while the next band is found.
    auto stand_partial=[&]()->bool {
        unsigned some[16];unsigned ns=0;for(unsigned i=0;i<nd && ns<need;++i)some[ns++]=done[i];
        for(unsigned i=0;i<ng && ns<need;++i)some[ns++]=doing[i];
        while(ns) {   // the overlap of all of them first, then fewer
            const unsigned stand=band_stand(army,some,ns);
            if(stand<48400 && (stand==here || band_urgent_write(army,stand,51))) {
                log_event("morale_band_wait_partial",army_id(army),morale|(ns<<8)|(need<<12),stand);
                return true;
            }
            --ns;
        }
        return false;
    };
    if(!band_try_due(army,false))return stand_partial() || nd+ng>0;   // local213/215: one band try per 순
    Obj area=army_area(army);if(!valid(area))return false;
    const bool credit=p.credit,chain=p.build_chain;const unsigned short center=p.build_center;
    p.build_chain=true;p.build_center=word(area,0x3A);
    band_way_goal=campaign_morale_goal(army,p);   // local211: sites on the way only
    band_near_hex=nd?done[0]:ng?doing[0]:48400u;   // the second band within 4 hexes of the first
    const bool built=try_build(army,p,48400,7);
    band_way_goal=48400;band_near_hex=48400;
    p.credit=credit;p.build_chain=chain;p.build_center=center;
    if(built) {
        log_event("morale_urgent_band",army_id(army),morale|((army[0x26]&2)?0u:0x100u)|((nd+ng)<<9),p.construction_hex);
        army_journal::note(army,L"긴급 군악대 %s (사기 %u%s) → (%u,%u)",nd+ng?L"두 번째":L"건설",morale,(army[0x26]&2)?L"":L", 병참 끊김",
                           p.construction_hex%220,p.construction_hex/220);
        // 2026-12-07 (user 「처음부터 건설 규칙에 맞춰서 2개 3개 지으면 안되나? 지금은 1개 짓고 또 다음턴에 1개짓고」): the bands still missing are
        // built in the same turn by free members of the army's group (same group, computer side, 1,000+, not building, fighting or
        // retreating), each within 4 hexes of the first.
        unsigned have=nd+ng+1,helpers=0;const unsigned first=p.construction_hex,gid=word(army,0x58);
        for(unsigned i=1;i<=500 && (have<need || helpers<kBandHelpers-1);++i) {
            Obj mate=table(0x7E838,i,500);
            if(!valid(mate) || mate==army || word(mate,0x58)!=gid || !computer_side_army(mate) || mate[0x140] || word(mate,0x16)<1000)continue;
            const unsigned act=mate[0x37];if(act==6 || act==7 || act==8 || act==9 || act==11 || act==12)continue;
            Progress *q=observe_capture(mate);if(!q || q->retake || q->helm || q->forced_return)continue;
            if(have>=need) {
                // 2026-12-07 (user 「2개 짓는건 지금처럼 병렬로 짓고 남는부대가」 협동): a free mate left over within kBandLook of the first band
                // joins the urgent step (below its maximum morale); from the next day it builds with the others (the repair shape above).
                const unsigned mcap0=ga::known(GA_230460)?fn<unsigned(__fastcall *)(Obj)>(GA(GA_230460))(mate):100u,mcap=mcap0?mcap0:100u;
                if(q->urgent_morale || first>=48400 || word(mate,0x2A)>=48400 || distance(word(mate,0x2A),first)>static_cast<int>(kBandLook) ||
                   mate[0x1A]>=(mcap<100u?mcap:100u))continue;
                q->urgent_morale=true;++helpers;
                log_event("morale_urgent_band_helper",army_id(mate),army_id(army),first);
                army_journal::note(mate,L"같은 군세 긴급 군악대 (%u,%u) 협동 건설 합류",first%220,first/220);
                continue;
            }
            if(q->facility && q->facility!=7) {q->facility=0;q->construction_hex=48400;}
            Obj marea=army_area(mate);if(!valid(marea))continue;
            const bool c2=q->credit,ch2=q->build_chain;const unsigned short ce2=q->build_center;
            q->build_chain=true;q->build_center=word(marea,0x3A);
            band_near_hex=first;band_way_goal=48400;
            const bool mate_built=try_build(mate,*q,48400,7);
            band_near_hex=48400;
            q->credit=c2;q->build_chain=ch2;q->build_center=ce2;
            if(mate_built) {
                ++have;q->urgent_morale=true;
                log_event("morale_urgent_band_mate",army_id(mate),army_id(army),q->construction_hex);
                army_journal::note(mate,L"같은 군세 긴급 군악대 함께 짓기 → (%u,%u)",q->construction_hex%220,q->construction_hex/220);
            }
        }
    }
    if(!built && nd+ng>0)return stand_partial();
    return built;
}
static bool campaign_morale_priority(Obj army,Progress &p) {
    COST_SCOPE("campaign_morale_priority");
    if(!mod_features.morale)return false;   // [combat] morale
    if(route_hook_morale) {if(p.morale_recovering)campaign_morale_finish(army,p);return campaign_band_daily(army,p);}   // U39: route_hook owns morale (local210: daily band)
    if(campaign_castle_locked(army))return false;
    if(p.forced_return || word(army,0x16)<1000 || army[0x140] || army[0x37]==11 || army[0x37]==12 || army[0x10]==2)return false;
    unsigned morale=army[0x1A],here=word(army,0x2A);
    bool urgent=morale<=70 || campaign_mountain(here);
    for(unsigned i=0;i<5 && !urgent;++i) {
        unsigned h=word(army,0x2C+i*2);if(h<48400 && campaign_mountain(h))urgent=true;
    }
    // Recovery starts at morale <=85 (user 2026-11-10 "사기 회복값을 85이하로"; was 90); urgent <=70 or mountain.
    constexpr unsigned kMoraleRecoverStart=85;
    if(!p.morale_recovering && morale>kMoraleRecoverStart)return false;   // local38: a mountain no longer starts recovery above 85
    // A genuinely new group assignment supersedes a saved ordinary mission.
    Obj group=table(0x7F8D8,word(army,0x58),500);
    if(p.morale_saved && valid(group) &&
       (word(group,0x16)!=p.morale_group_goal || (word(group,0x14)!=p.morale_group_mode &&
        !(attack_mode(word(group,0x14)) && attack_mode(p.morale_group_mode)))) &&
       !(p.morale_building && word(group,0x14)==7)) {
        p.morale_recovering=false;p.morale_saved=false;p.morale_building=false;return false;
    }
    if(morale>=100 && !p.morale_building) {campaign_morale_finish(army,p);return true;}
    if(p.morale_building && p.facility==7) {
        if(continue_build(army,p))return true;
        p.morale_building=false;
        p.credit=p.morale_build_credit;p.build_chain=p.morale_build_chain;
        p.build_center=p.morale_build_center;p.cycle_mask=p.morale_build_cycle|(1u<<7);
        if(valid(group) && word(group,0x14)==7 && p.morale_group_mode) {
            *reinterpret_cast<unsigned short *>(group+0x14)=p.morale_group_mode;
            *reinterpret_cast<unsigned short *>(group+0x16)=p.morale_group_goal;
            p.campaign=attack_mode(p.morale_group_mode) && hostile_city(army,p.morale_group_goal);
            if(p.campaign)p.city=p.morale_group_goal;
        }
        if(morale>=100) {campaign_morale_finish(army,p);return true;}
    }
    CampaignRoute selected;unsigned chosen=0;size_t best=48401;
    unsigned goal=campaign_morale_goal(army,p);
    for(unsigned id=1;id<=3000;++id) {
        if(!campaign_band(army,id))continue;
        unsigned hex=word(table(0x6DA98,id,3000),0x10);int range=distance(here,hex);
        bool retained=p.morale_recovering && id==p.morale_band;
        if(!retained && range>5 && (!urgent || range>15 || distance(hex,goal)+range>distance(here,goal)+5))continue;
        CampaignRoute route=campaign_band_route(army,hex);
        if(!route.cells.empty() && (retained || route.cells.size()<best)) {
            selected=std::move(route);chosen=id;best=selected.cells.size();if(retained)break;
        }
    }
    if(chosen) {
        campaign_morale_save(army,p);
        if(!campaign_route_order(army,selected))return false;
        bool started=!p.morale_recovering || p.morale_band!=chosen;
        p.morale_recovering=true;p.morale_band=static_cast<unsigned short>(chosen);
        p.morale_hex=static_cast<unsigned short>(selected.cells.back());p.siege_city=0;
        if(started)log_event("morale_band_detour",army_id(army),morale,p.morale_hex);
        return true;
    }
    // Ordinary missions only visit existing bands. Urgent units build a band
    // before other facilities, through the original cost/site/permission checks.
    // local317: nor here (the fallback when route_hook is not installed): without retake_build a retake unit never builds.
    if((urgent || morale<=kMoraleRecoverStart) && !p.facility && !p.morale_building &&
       !(p.regional_worker && p.retake)) {
        Obj area=army_area(army);
        if(valid(area) && !(local_facilities(army,area)&(1u<<7))) {
            campaign_morale_save(army,p);
            bool credit=p.credit,chain=p.build_chain;unsigned short center=p.build_center;
            unsigned cycle=p.cycle_mask;
            p.build_chain=true;p.build_center=word(area,0x3A);
            band_way_goal=goal;const bool band_built=try_build(army,p,48400,7);band_way_goal=48400;   // local211
            if(band_built) {
                p.morale_build_credit=credit;p.morale_build_chain=chain;p.morale_build_center=center;p.morale_build_cycle=cycle;
                p.morale_recovering=true;p.morale_building=true;p.morale_hex=p.construction_hex;p.morale_band=0;p.siege_city=0;
                log_event("morale_band_build",army_id(army),morale,p.construction_hex);return true;
            }
            p.credit=credit;p.build_chain=chain;p.build_center=center;
        }
    }
    // Destroyed/unreachable band: stop pinning the old detour and restore its
    // mission. Never hold forever at a position without a recovery effect.
    if(p.morale_recovering) {campaign_morale_finish(army,p);return true;}
    p.morale_saved=false;return false;
}
struct CampaignStrength {uint64_t own=0,enemy=0;};
static bool campaign_request_reinforcements(Obj army,Progress &p,uint64_t needed,unsigned guard_region=0,unsigned guard_goal=48400);
static std::vector<unsigned> campaign_enemy_bases(Obj army,unsigned city) { COST_SCOPE("campaign_support:campaign_enemy_bases");
    std::vector<unsigned> result;Obj goal=campaign_goal(city);
    Obj force=goal?fn<Obj(__fastcall *)(Obj)>(GA(GA_22E3E0))(goal):nullptr;
    if(!valid(force))return result;
    auto id=*reinterpret_cast<unsigned(__fastcall **)(Obj)>(pointer(force,0)+0x60);
    unsigned owner=id(force),center=fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F190))(goal);
    Obj area=table(0x6CAF0,campaign_area_id(center),500);if(!valid(area))return result;
    for(unsigned i=0;i<8;++i) {
        unsigned region=word(area,0x56+i*2);Obj next=table(0x6CAF0,region,500);
        if(!(area[0x66]&(1u<<i)) || !region || !valid(next) || campaign_transit_region(region))continue;
        unsigned hex=word(next,0x3A);Obj tile=table(0xE270,hex,48399);
        if(valid(tile) && tile[0x14]==owner && std::find(result.begin(),result.end(),hex)==result.end())result.push_back(hex);
    }
    (void)army;return result;
}
[[maybe_unused]] static CampaignStrength campaign_strength(Obj army,unsigned center) { COST_SCOPE("campaign_support:campaign_strength");
    CampaignStrength result;unsigned own=army_force(army);
    for(unsigned id=1;id<=500;++id) {
        Obj a=table(0x7E838,id,500);if(!valid(a) || word(a,0x2A)>=48400 || distance(word(a,0x2A),center)>15)continue;
        unsigned force=army_force(a);
        if(force==own)result.own+=word(a,0x16);
        else if(fn<int(__fastcall *)(unsigned,unsigned)>(GA(GA_2CC630))(own,force))result.enemy+=word(a,0x16);
    }
    unsigned city=progress[army_id(army)].city;Obj goal=campaign_goal(city);
    if(goal && hostile_city(army,city))result.enemy+=dword(goal,0x3C);
    return result;
}
static CampaignRoute campaign_rally_route(Obj army,unsigned center) {
    COST_SCOPE("campaign_rally_route");
    CampaignRoute best;size_t length=48401;unsigned here=word(army,0x2A);
    if(distance(here,center)>=3 && distance(here,center)<=5) {best.cells.push_back(here);return best;}
    // Radius 3..5 keeps assembly outside castle fire. Enumerate a bounded hex
    // box, then use the existing adjacency/occupancy/native speed path checks.
    int cx=static_cast<int>(center%220),cy=static_cast<int>(center/220);
    std::vector<unsigned> candidates;
    for(int y=(std::max)(0,cy-5);y<=(std::min)(219,cy+5);++y)
        for(int x=(std::max)(0,cx-5);x<=(std::min)(219,cx+5);++x) {
            unsigned h=static_cast<unsigned>(y*220+x);int radius=distance(h,center);if(radius<3 || radius>5)continue;
            Obj t=table(0xE270,h,48399);if(!valid(t) || t[0x14]!=army_force(army) || campaign_mountain(h))continue;
            candidates.push_back(h);
        }
    std::sort(candidates.begin(),candidates.end(),[here](unsigned a,unsigned b){return distance(here,a)<distance(here,b);});
    for(unsigned h:candidates) {
        CampaignRoute route=campaign_safe_route(army,h,true);
        if(!route.cells.empty() && route.guards.empty())return route;
    }
    (void)length;
    return best;
}
// Implemented after the sortie helpers; all native orders remain on AI callbacks.
static bool campaign_siege_priority(Obj army,Progress &p);
static unsigned campaign_source_reserve(Obj source,unsigned force) {(void)force;return valid(source)?campaign::reserve(dword(source,0x3C),0):0;}
