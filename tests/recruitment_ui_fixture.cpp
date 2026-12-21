/* Private synthetic native UI objects. Does not attach to the game and
 * cannot establish real rendering/ABI correctness. */
#define RECRUITMENT_UI_CANDIDATE
#define HIDDEN_LOYALTY
#define main personnel_fixture_main
#include "personnel_native_fixture.cpp"
#undef main
static void ui_expect(bool ok,unsigned line) {
    ++checks;if(!ok) {fprintf(stderr,"Recruitment UI fixture failed at line %u (check %u)\n",line,checks);exit(1);}
}
#define expect(value) ui_expect((value),__LINE__)
static std::map<Obj,std::wstring> ui_names;
static bool __fastcall ui_status(Obj person,unsigned status) {return person[0xE6]==status;}
// User decision 2026-10-25: replace the removed automatic button tests
// with native target multi-selection, close-hook and dispatch tests.
// User decision 2026-10-25: the decision event bypasses the confirm functor;
// test the common close slot with already populated output instead.
static Obj ui_district,ui_layout,ui_dialog,ui_target,ui_actor,ui_body,ui_widget;
static unsigned ui_original_calls,ui_setup_calls,ui_layout_calls,ui_collect_calls,ui_close_calls;
static bool ui_accept=true,ui_send=true,ui_poison_layout=false,ui_keep_current=false;
static bool ui_reuse_selector=false;static Obj ui_reuse_seen; // local217: cached target selector shown again
static int ui_cost=1;
static Obj ui_closed_dialog;
static unsigned ui_closed_code,ui_label_node=2;
static std::wstring ui_label,ui_name=L"은관";
static std::vector<Obj> ui_pick_list;
static unsigned char ui_config_copy[0x400];
static std::wstring ui_notice;
static unsigned ui_notices,ui_speaker;
static std::map<unsigned,std::wstring> ui_preview;
static unsigned ui_preview_calls;
static unsigned ui_reset_calls,ui_display_close_calls;
static bool ui_track_dispatch,ui_native_started;
static std::vector<unsigned> ui_dispatch_events;
static void ui_issue_event(PersonnelEmployCommand *command) {
    if(ui_track_dispatch)ui_dispatch_events.push_back(word(command->target,0x10));
}
static int __fastcall ui_order_cost() {return ui_cost;}
static unsigned __fastcall ui_layout_native(Obj layout,Obj district) {
    expect(layout==ui_layout && district==ui_district);++ui_layout_calls;return 7;
}
static uint64_t __fastcall ui_setup_native(Obj,Obj config) {
    ++ui_setup_calls;memcpy(ui_config_copy,config,0x400);
    return 1;
}
static void __fastcall ui_collect(Obj body,GameList *out) {
    expect(body==ui_body);++ui_collect_calls;
    for(Obj person:ui_pick_list)list_add(*out,person);
}
static void __fastcall ui_close(Obj dialog,unsigned result) {
    ui_closed_dialog=dialog;ui_closed_code=result;++ui_close_calls;
    if(dialog==ui_dialog)expect(recruit_pick_dialog==nullptr);
}
static Obj __fastcall ui_label_lookup(Obj graph,unsigned id) {
    expect(graph==ui_widget+0x130 && id==2);return ui_label_node==2?ui_widget:nullptr;
}
static const wchar_t *__fastcall ui_person_name(Obj person) {
    auto named=ui_names.find(person);if(named!=ui_names.end())return named->second.c_str();
    expect(person==recruit_multi.people[0]);return ui_name.c_str();
}
static void __fastcall ui_preview_text(Obj graph,unsigned id,const wchar_t *text,int flag) {
    if(graph==ui_widget+0x130) {
        expect(id==ui_label_node && flag==1);ui_label=text;++ui_preview_calls;return;
    }
    expect(graph==ui_layout+0x130 && (id==0xAB || id==0xAC) && flag==1);
    ui_preview[id]=text;++ui_preview_calls;
}
static void __fastcall ui_result_notice(unsigned speaker,const wchar_t *text) {
    if(ui_track_dispatch) {
        expect(!ui_native_started && pointer(ui_layout,0)==image+0x1443ED0);
        ui_dispatch_events.push_back(0x1F1DA0);
    }
    ++ui_notices;ui_speaker=speaker;ui_notice=text;
}
static void __fastcall ui_reset_display(Obj layout) {
    expect(layout==ui_layout && recruit_multi.count==0 && !ui_native_started);
    ++ui_reset_calls;ui_dispatch_events.push_back(0x6BFEA0);
    auto &actors=*reinterpret_cast<GameList *>(layout+0x190);
    list_free(actors);list_init(actors,0x13466B0);
    putptr(layout,0x188,nullptr);put32(layout,0x180,0);
}
static void __fastcall ui_close_display(Obj layout,unsigned code) {
    expect(layout==ui_layout && code==0x7FFFFFFD && !pointer(layout,0x188) &&
           dword(layout,0x180)==0 && !list_first(*reinterpret_cast<GameList *>(layout+0x190)));
    expect(!ui_dispatch_events.empty() && ui_dispatch_events.back()==0x6BFEA0);
    ++ui_display_close_calls;ui_dispatch_events.push_back(0x190);
    // A read after the direct close must fault, just like the native close.
    DWORD old=0;expect(VirtualProtect(layout,4096,PAGE_NOACCESS,&old)!=0);
}
static void __fastcall ui_state_native(Obj state) {
    ++ui_original_calls;expect(recruit_district==ui_district);
    Obj layout=pointer(state,0x478);unsigned operation=dword(layout,0x180);
    if(ui_track_dispatch) {
        ui_native_started=true;ui_dispatch_events.push_back(0x735F60);
        expect(recruit_multi.count==0);
    }
    expect(recruit_target_pick==(operation==2));
    expect(recruit_pick_layout==(operation==2?layout:nullptr));
    if(operation==2 && ui_reuse_selector) {
        // local217: 74FDD0 shows the cached selector again (45E090 -> vt+200, no vt+1F8 init); its rows draw on the
        // dialog thread, outside this TLS scope.
        RecruitScope dialog_thread(nullptr);ui_reuse_seen=recruit_pending_pick_district;
    } else if(operation==2) {
        GameList out;list_init(out,0x13466B0);
        unsigned char config[0x400]={};
        putptr(config,8,image+0x1A34310);putptr(config,16,image+0x1A2E830);
        put32(config,0x18,1);put32(config,0x1C,1);putptr(config,0x80,&out);
        recruit_selector_init(ui_dialog,config);
        putptr(ui_dialog,0x1A8,ui_config_copy);
        if(ui_accept)ui_collect(ui_body,&out);
        recruit_selector_close(ui_dialog,0x7FFFFFFE); // 8F19C0 ordinary decision path.
        Link *first=list_first(out);bool kept=false;
        // ui_keep_current models a picker that keeps a still-checked current target.
        if(ui_keep_current)for(Link *link=first;link;link=link->next)if(link->value==pointer(layout,0x188)) {kept=true;break;}
        if(first && !kept)putptr(layout,0x188,first->value);
        list_free(out); // Native 733BD0 releases the selection output.
    }
    if((operation==3 || operation==4) && ui_send) {
        auto &actors=*reinterpret_cast<GameList *>(layout+0x190);
        // The wrapper must already have sent extras and shown their notice.
        for(Link *link=list_first(actors);link;link=link->next) {
            PersonnelEmployCommand command={pointer(layout,0x188),link->value,0,0};
            if(mock_command_valid(&command) && ui_cost>=0 && ui_district[0x14]>=ui_cost)mock_issue(&command,1);
        }
    }
    if(operation==3 && ui_poison_layout) {
        // Any wrapper read after native close faults on this private page.
        DWORD old=0;expect(VirtualProtect(layout,4096,PAGE_NOACCESS,&old)!=0);
        return;
    }
    put32(layout,0x180,0);
}
// ---- 등용 조언 (hireadv1218) ----
static std::map<unsigned,bool> adv_today;          // envoy id -> the day's draw says yes
static std::map<Obj,std::wstring> adv_forces;
static std::map<Obj,int> adv_cities,adv_charm;
static int adv_accuracy=80,adv_gold_seen=0,adv_shows=0,adv_hides=0,adv_day=7;
static unsigned adv_press=0;static std::wstring adv_text;static bool adv_buttons=false;static float adv_area[4];static uint32_t adv_serial=0;
static bool adv_member(Obj p,Obj force) {return valid(p) && p[0xE6]!=7 && p[0xE6]!=9 && force && owners[p]==force;}
// 279DE0 in its own order (San14Library recon/rules/w56.cpp); roll -1 = the day's draw.
static int __fastcall adv_judge(Obj t,Obj e,int *roll) {
    Obj force=owners[e],ruler=table(0x158,word(force,0x10),6000),his=owners[t];
    Obj anchor=table(0x158,word(t,0xBC),6000),spouse=table(0x158,word(t,0xBA),6000);if(anchor==t)anchor=nullptr;
    if(t[0xE8]>=100 || (word(t,0x162) && word(t,0x162)==word(ruler,0x10)))return 0;
    if(t[0xE6]==1 && adv_cities[his]>0)return 0;
    if(adv_member(anchor,his))return 0;
    if(valid(anchor) && (anchor==ruler || anchor==e))return 1;
    if(adv_member(spouse,his))return 0;
    for(Obj k:{anchor,spouse})if(valid(k) && owners[k] && owners[k]!=force)return 0;
    if(valid(spouse) && (spouse==ruler || spouse==e))return 1;
    if(adv_member(anchor,force) || adv_member(spouse,force))return 1;
    if(mock_dislikes(t,ruler) || mock_dislikes(t,e))return 0;
    if(t[0xE6]==6)for(unsigned f:{0xB4u,0xB6u})if(adv_member(table(0x158,word(t,f),6000),force))return 1;
    if(static_cast<short>(word(t,0x16C))/5+t[0xE8]>95)return 0;
    return *roll==-1?(adv_today[word(e,0x10)]?1:0):*roll<50?1:0;
}
static const wchar_t *__fastcall adv_force_name(Obj f) {return adv_forces[f].c_str();}
static int __fastcall adv_city_count(Obj f) {return adv_cities[f];}
static int __fastcall adv_stat(Obj p,int which,int) {expect(which==4);return adv_charm[p];}
static int __fastcall adv_accuracy_of(Obj) {return adv_accuracy;}
static int __fastcall adv_gold(Obj base) {return adv_gold_seen=static_cast<int>(dword(base,0x34));}
static int __fastcall adv_today_number(Obj) {return adv_day;}
static void __cdecl adv_show(const recruit_advice_bridge::View *v) {
    ++adv_shows;adv_text=v->text;adv_buttons=v->buttons;memcpy(adv_area,v->area,sizeof(adv_area));adv_serial=v->serial;
}
static void __cdecl adv_hide() {++adv_hides;adv_text.clear();adv_buttons=false;}
static unsigned __cdecl adv_take(uint32_t serial) {const unsigned p=serial==adv_serial?adv_press:0;adv_press=0;return p;}
static const recruit_advice_bridge::Companion adv_table={sizeof(recruit_advice_bridge::Companion),&adv_show,&adv_hide,&adv_take};
struct AdvNode {int index;int pad;AdvNode *next;};
static AdvNode *adv_heads[8];static unsigned adv_mark_handle=1,adv_grey_handle=2;static Obj adv_page;
static void adv_set(unsigned handle,const std::vector<int> &rows) {
    while(AdvNode *n=adv_heads[handle]){adv_heads[handle]=n->next;delete n;}
    for(size_t i=rows.size();i-->0;)adv_heads[handle]=new AdvNode{rows[i],0,adv_heads[handle]};
}
static std::vector<int> adv_rows(unsigned handle){std::vector<int> v;for(AdvNode *n=adv_heads[handle];n;n=n->next)v.push_back(n->index);return v;}
static int adv_index(Obj p){Obj rows=pointer(adv_page,0x198);for(unsigned i=0;i<dword(adv_page,0x1A0);++i)if(pointer(rows,i*8)==p)return static_cast<int>(i);return -1;}
static void __fastcall adv_set_grey(Obj,Link **first,Obj *none) {   // 2EF250 replaces the greyed list
    expect(none && !*none);std::vector<int> v;for(Link *l=*first;l;l=l->next)v.push_back(adv_index(l->value));adv_set(adv_grey_handle,v);
}
static void __fastcall adv_set_marks(Obj,GameList *list) {std::vector<int> v;for(Link *l=list_first(*list);l;l=l->next)v.push_back(adv_index(l->value));adv_set(adv_mark_handle,v);}
static void test_policy() {
    using namespace recruit_advice;
    expect(subject(L"관우")==L"관우가" && subject(L"장합")==L"장합이" && recruit_advice::object(L"조운")==L"조운을" && names({L"가",L"나",L"다",L"라"},3)==L"가, 나, 다 외 1명");
    // 의리 cap: 100 = 의리 5 -> 92 and above refuse? value/5 + loyalty > 95.
    expect(loyalty_limit(20)==91 && loyalty_limit(0)==95 && loyalty_limit(8)==94);
    // 지력 100 (accuracy 100): never an offer, whatever else holds (user 2026-12-18).
    for(int a=0;a<=100;++a)expect(offers(1,a,false,false,false)==(a<100));   // 0 = no 군사 appointed: the stand-in offers too (hireadv1218-13)
    expect(!offers(2,80,false,false,false) && !offers(1,80,true,false,false) && !offers(1,80,false,true,false) && !offers(1,80,false,false,true));
    expect(clicked({1,2},{1,2,3},0)==3 && clicked({1,2},{1},0)==0 && clicked({},{1,2,3},2)==2 && clicked({1},{2},0)==2);
    for(unsigned day=0;day<60;++day)for(unsigned n:{1u,2u,5u,9u,10u,11u,23u,60u,200u})for(unsigned odds:{0u,10u,50u,90u,100u}) {
        std::vector<Envoy> e;unsigned wins=0;
        for(unsigned i=0;i<n;++i){const bool yes=mix(day,9,i+1000)%100<odds;wins+=yes;e.push_back({i+1,static_cast<int>(mix(day,3,i)%100),yes});}
        std::vector<Envoy> sorted=e;std::sort(sorted.begin(),sorted.end(),[](const Envoy &a,const Envoy &b){return a.charm!=b.charm?a.charm>b.charm:a.id<b.id;});
        unsigned top_failing=0;for(unsigned i=0;i<n && i<kTop;++i)top_failing+=!sorted[i].accepts;
        std::vector<unsigned> last;
        for(int step=1;step<=3;++step) {
            const Result r=eliminate(e,day,77,step),again=eliminate(e,day,77,step);
            expect(r.removed==again.removed && r.winners.size()==wins);
            if(!wins){expect(r.finished && r.removed.empty());continue;}   // told at the first step, nobody crossed out
            for(unsigned id:r.removed)expect(!e[id-1].accepts);   // a winner is never crossed out
            for(unsigned id:last)expect(std::find(r.removed.begin(),r.removed.end(),id)!=r.removed.end());
            expect(r.removed.size()>last.size() || r.removed.size()==n-wins);
            unsigned top_removed=0;for(unsigned i=0;i<n && i<kTop;++i)top_removed+=std::find(r.removed.begin(),r.removed.end(),sorted[i].id)!=r.removed.end();
            const bool others=n-wins-top_failing>=8;   // with hardly anyone else left a paid step still crosses out one
            if(step<3 && others && top_failing>=3)expect(top_failing-top_removed>=3);   // the charming ones stay a riddle
            if(step==1 && others)expect(top_removed<=2);
            if(step==3)expect(r.finished && r.removed.size()==n-wins);
            last=r.removed;
        }
    }
}
static void test_advice() {
    Obj layout=static_cast<Obj>(calloc(1,0x300));
    Obj force=table(0xDF30,1,51),ruler=table(0x158,word(force,0x10),6000),target=object(701),spouse=object(702),brother=object(703),lord=object(704),foe=object(60);
    std::vector<Obj> people;const std::vector<Obj> kept_envoys=envoys;const std::map<Obj,std::wstring> kept_names=ui_names;
    for(Obj o:{target,spouse,brother,lord})slot(0x158,word(o,0x10),o);
    for(unsigned i=0;i<20;++i){Obj o=object(710+i);slot(0x158,710+i,o);owners[o]=force;adv_charm[o]=100-static_cast<int>(i);adv_today[710+i]=i==4 || i==15;ui_names[o]=L"사자"+std::to_wstring(i);people.push_back(o);}
    envoys=people;put16(foe,0x10,704);owners[target]=foe;owners[lord]=foe;adv_forces[foe]=L"조조";adv_cities[foe]=3;
    ui_names[target]=L"장료";ui_names[spouse]=L"초선";ui_names[brother]=L"장비";ui_names[lord]=L"조조";target[0xE8]=50;
    Obj adviser=object(705);slot(0x158,705,adviser);put16(force,0x52,705);
    Obj base=object(1);void *vt[32]={};vt[16]=reinterpret_cast<void *>(&mock_order_district);vt[18]=reinterpret_cast<void *>(&adv_gold);putptr(base,0,vt);put32(base,0x34,1300);batch_city=base;put16(ruler,0xE2,1);
    native_functions[0x279DE0]=reinterpret_cast<void *>(&adv_judge);native_functions[0x230750]=reinterpret_cast<void *>(&adv_force_name);
    native_functions[0x22C410]=reinterpret_cast<void *>(&adv_city_count);native_functions[0x231770]=reinterpret_cast<void *>(&adv_stat);
    native_functions[0x26D150]=reinterpret_cast<void *>(&adv_accuracy_of);native_functions[0x32DD00]=reinterpret_cast<void *>(&adv_today_number);
    native_functions[0x2EF250]=reinterpret_cast<void *>(&adv_set_grey);native_functions[0x2F0A80]=reinterpret_cast<void *>(&adv_set_marks);
    auto told=[&]{recruit_advisor::Facts f;recruit_advisor::look(target,ui_district,f);return f;};
    auto says=[&](const wchar_t *part,bool decided){const auto f=told();if(f.text.find(part)==std::wstring::npos || f.decided!=decided)fprintf(stderr,"advice: %ls\n",f.text.c_str());return f.text.find(part)!=std::wstring::npos && f.decided==decided;};
    expect(says(L"청해 볼 만합니다",false));
    // The day's draw never shows in the free words: nobody would succeed, the words stay the same.
    {const auto before=told().text;const auto kept=adv_today;adv_today.clear();expect(told().text==before);adv_today=kept;}
    target[0xE8]=100;expect(says(L"아직 주군을 믿는 사람입니다. 충성이 95 이하로 떨어져야 말을 들을 것입니다. 지금은 100입니다.",true));
    // hireadv1218-15: the bond with the lord comes before the number, whatever the number is.
    for(unsigned loyalty:{100u,120u,150u,255u}) {
        target[0xE8]=static_cast<unsigned char>(loyalty);
        put16(target,0xC0,704);expect(says(L"주군 조조를 흠모하여 충성이 저절로 떨어지지 않고 이간도 통하지 않습니다. 다른 일로 95 이하로 떨어져야",true));
        put16(target,0xB4,704);expect(says(L"주군 조조의 자식이라",true));put16(target,0xB4,0);
        put16(target,0xBC,704);expect(says(L"주군 조조와 의형제로 맺어진",true));put16(target,0xBC,0);
        put16(target,0xBA,704);expect(says(L"주군 조조의 배필",true));put16(target,0xBA,0);put16(target,0xC0,0);
        put16(target,0xB4,703);owners[brother]=foe;expect(says(L"부친 장비가 조조 세력에 있습니다. 충성이 95 이하로",true));put16(target,0xB4,0);owners.erase(brother);
        expect(says((L"지금은 "+std::to_wstring(loyalty)+L"입니다").c_str(),true));
    }
    target[0xE6]=1;expect(says(L"한 세력의 군주",true));target[0xE6]=0;
    // hireadv1218-21: under the line a child or an admirer is heard like anyone; the lord's spouse or sworn brother is not, whatever the loyalty
    target[0xE8]=80;put16(target,0xB4,704);expect(!told().decided);put16(target,0xB4,0);put16(target,0xC0,704);expect(!told().decided);put16(target,0xC0,0);
    for(unsigned at:{0xBAu,0xBCu}){put16(target,at,704);expect(says(L"충성이 떨어져도",true));put16(target,at,0);}
    target[0xE8]=93;put16(target,0x16C,15);expect(says(L"아직 주군을 믿는 사람입니다. 충성이 92 이하로",true));put16(target,0x16C,0);
    target[0xE8]=92;put16(target,0x16C,20);expect(says(L"충성이 91 이하로",true));
    target[0xE8]=91;expect(says(L"청해 볼 만합니다",false));put16(target,0x16C,0);target[0xE8]=50;
    put16(target,0x162,word(ruler,0x10));expect(says(L"마음이 풀리기 전에는",true));
    target[0x164]=24;expect(says(L"앞으로 24달은",true));target[0x164]=1;expect(says(L"다음 달이면",true));
    put16(target,0x162,word(ruler,0x10)+1);expect(!says(L"섬기지 않겠다고",true));target[0x164]=0;put16(target,0x162,0);
    target[0xE6]=1;expect(says(L"한 세력의 군주",true));target[0xE6]=0;
    put16(target,0xD0,word(ruler,0x10));expect(says(L"우리 군주를 미워",true));
    // One envoy he hates: told, greyed, the others stay.
    put16(target,0xD0,712);{const auto f=told();expect(!f.decided && f.refused.size()==1 && f.refused[0]==people[2] && f.open.size()==19 && f.text.find(L"사자2의 말은")!=std::wstring::npos);}
    put16(target,0xD0,0);
    put16(target,0xBA,702);owners[spouse]=foe;expect(says(L"배필 초선이 조조 세력에 있어",true));
    owners[spouse]=force;expect(says(L"배필 초선이 우리 편에 있습니다",true) && says(L"누구를 보내셔도 반드시",true));
    envoys.push_back(spouse);expect(says(L"초선을 보내시면 반드시",true));envoys=people;
    put16(target,0xBA,0);put16(target,0xBC,703);owners[brother]=foe;put16(brother,0xBC,703);expect(says(L"의형제 장비가 조조 세력에 있어",true));
    owners[brother]=force;expect(says(L"의형제 장비가 우리 편에",true));put16(target,0xBC,0);
    target[0xE6]=6;put16(target,0xB4,703);expect(says(L"부친 장비가 우리 편에",true));target[0xE6]=0;expect(says(L"청해 볼 만합니다",false));put16(target,0xB4,0);

    // ---- the windows ----
    Obj dialog=static_cast<Obj>(calloc(1,0x400)),list=static_cast<Obj>(calloc(1,0x300)),page=static_cast<Obj>(calloc(1,0x300)),rows[32]={},tabs=static_cast<Obj>(calloc(1,256)),columns=static_cast<Obj>(calloc(8,0x60));
    Obj pages[1]={page};adv_page=page;putptr(dialog,0,image+GA(GA_13AF608));put32(dialog,0x40,0x20);putptr(dialog,0x180,list);
    putptr(list,0x130,pages);put32(list,0x20C,1);putptr(list,0x150,tabs);putptr(list,0x158,columns);int ids[]={0,1,-1};putptr(tabs,0,ids);
    for(unsigned i=0;i<2;++i){put32(columns+i*0x60,0x10,500);put32(columns+i*0x60,0x5C,1);}
    putptr(page,0x158,&adv_mark_handle);putptr(page,0x168,&adv_grey_handle);putptr(page,0x198,rows);
    const Obj kept_heads=pointer(image,GA(GA_1B5F9F0));putptr(image,GA(GA_1B5F9F0),adv_heads);put32(image,GA(GA_1B5FA20),8);
    recruit_advice_bridge::companion=&adv_table;
    rows[0]=target;rows[1]=lord;rows[2]=spouse;put32(page,0x1A0,3);
    auto tick=[&]{recruit_advisor::frame(dialog);};
    tick();expect(!adv_shows);   // another window of the game: nothing
    {
        recruit_advisor::Scope scope(recruit_advisor::kTargets,layout,ui_district,false);
        tick();expect(adv_shows==1 && adv_text.empty() && adv_area[0]>1000 && adv_area[2]>=300);
        adv_set(adv_mark_handle,{0});tick();expect(adv_text.find(L"장료. ")==0 && !adv_buttons);const uint32_t first=adv_serial;tick();expect(adv_serial==first);
        adv_set(adv_mark_handle,{0,2});tick();expect(adv_text.find(L"초선. ")==0 && adv_serial!=first);   // the last click, at once
        adv_set(adv_mark_handle,{0,1,2});tick();expect(adv_text.find(L"조조. ")==0);
        adv_set(adv_mark_handle,{0,2});tick();expect(adv_text.empty());                                    // its mark taken back
        put32(columns,0x10,1200);tick();expect(adv_area[1]>860);                                          // no room beside the columns
        put32(columns,0x10,500);put32(dialog,0x40,0);const int hides=adv_hides;tick();expect(adv_hides==hides+1);put32(dialog,0x40,0x20);
    }
    const int closed_shows=adv_shows;tick();expect(adv_shows==closed_shows && adv_text.empty());
    putptr(layout,0x188,target);
    for(unsigned i=0;i<20;++i)rows[i]=people[i];put32(page,0x1A0,20);adv_set(adv_mark_handle,{});adv_set(adv_grey_handle,{19});put16(target,0xD0,712);
    auto window=[&](bool many,auto body){recruit_advisor::Scope scope(recruit_advisor::kEnvoys,layout,ui_district,many);tick();body();};
    auto grey=[&](unsigned i){const auto v=adv_rows(adv_grey_handle);return std::find(v.begin(),v.end(),static_cast<int>(i))!=v.end();};
    window(true,[&]{expect(adv_text.empty() && !adv_buttons);});                       // several targets: no offer
    adv_accuracy=100;window(false,[&]{expect(adv_text.find(L"제 판단은 어긋나지 않으니")==0 && !adv_buttons && grey(2));});   // 지력 100: no offer but he is there (hireadv1218-17), the hated envoy greyed all the same
    adv_accuracy=0;window(false,[&]{expect(adv_buttons && adv_text.find(L"세작을 보내 장료의 정보를")==0);});   // hireadv1218-13: no 군사 appointed
    adv_accuracy=80;
    window(false,[&]{
        expect(adv_buttons && adv_text.find(L"세작을 보내 장료의 정보를")==0 && adv_text.find(L"200")!=std::wstring::npos && grey(2) && grey(19));   // the window's own grey stays
        adv_press=1;tick();expect(dword(base,0x34)==1100 && adv_buttons && adv_text.find(L"400")!=std::wstring::npos && !grey(4) && !grey(15));
    });
    const size_t after_one=adv_rows(adv_grey_handle).size();expect(after_one>2);
    adv_set(adv_grey_handle,{19});
    window(false,[&]{expect(adv_rows(adv_grey_handle).size()==after_one && adv_text.find(L"400")!=std::wstring::npos && dword(base,0x34)==1100);   // reopened the same day: still known
        adv_press=2;tick();expect(!adv_buttons && adv_text.find(L"알겠습니다")==0);tick();expect(!adv_buttons);});
    window(false,[&]{adv_press=1;tick();expect(dword(base,0x34)==700 && adv_text.find(L"800")!=std::wstring::npos);
        adv_press=1;tick();expect(dword(base,0x34)==700 && !adv_buttons && adv_text.find(L"못 미칩니다")!=std::wstring::npos);});              // not enough: nothing taken
    put32(base,0x34,900);adv_set(adv_mark_handle,{4,7});
    window(false,[&]{adv_press=1;tick();tick();expect(dword(base,0x34)==100 && !adv_buttons && adv_text.find(L"사자4, 사자15를 보내시면")==0);
        for(unsigned i=0;i<20;++i)expect(grey(i)==(i!=4 && i!=15));expect(adv_rows(adv_mark_handle)==std::vector<int>({4}));});                 // a crossed out officer loses his mark
    adv_day=8;adv_today.clear();put32(base,0x34,900);
    window(false,[&]{expect(adv_buttons);adv_press=1;tick();expect(dword(base,0x34)==700 && !adv_buttons && adv_text==L"설득할 만한 인재가 우리 진영에 없군요.");tick();expect(dword(base,0x34)==700);});
    put16(target,0xBA,702);owners[spouse]=force;window(false,[&]{expect(!adv_buttons && adv_text.find(L"세작을 쓸 일도 없습니다. ")==0 && adv_text.find(L"반드시 옵니다")!=std::wstring::npos);});   // decided already: no offer
    put16(target,0xBA,0);target[0xE8]=100;window(false,[&]{expect(!adv_buttons && adv_text.find(L"세작을 보내도 소용없습니다. ")==0);});target[0xE8]=50;   // hireadv1218-16
    put16(target,0xBA,0);put16(target,0xD0,0);
    putptr(image,GA(GA_1B5F9F0),kept_heads);recruit_advice_bridge::companion=nullptr;envoys=kept_envoys;ui_names=kept_names;
}
static void test_ui() {
    ui_district=table(0xE0D0,1,51);Obj force=table(0xDF30,1,51);
    ui_target=object(401);ui_actor=object(402);ui_actor[0xE0]=1;
    for(Obj o:{ui_target,ui_actor})slot(0x158,word(o,0x10),o);
    owners[ui_actor]=force;envoys={ui_actor};family.clear();advice={{{401,402},true}};
    batch_city=object(1);batch_district=ui_district;reject_batch=false;
    void *city_vtable[17]={};city_vtable[16]=reinterpret_cast<void *>(&mock_order_district);
    putptr(batch_city,0,city_vtable);
    ui_layout=static_cast<Obj>(VirtualAlloc(nullptr,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    ui_dialog=static_cast<Obj>(calloc(1,0x300));ui_body=object(1);
    Obj state=static_cast<Obj>(calloc(1,0x600));ui_widget=static_cast<Obj>(calloc(1,0x300));
    putptr(ui_layout,0,image+0x1443ED0);putptr(ui_layout,0x1A0,ui_district);
    putptr(state,0x478,ui_layout);putptr(state,0x470,ui_district);
    auto &actors=*reinterpret_cast<GameList *>(ui_layout+0x190);list_init(actors,0x13466B0);list_add(actors,ui_actor);
    native_functions[0x6F3FF0]=reinterpret_cast<void *>(&ui_layout_native);
    native_functions[0x2C2BA0]=reinterpret_cast<void *>(&ui_setup_native);
    native_functions[0x6C1040]=reinterpret_cast<void *>(&ui_close);
    native_functions[0x92F390]=reinterpret_cast<void *>(&ui_label_lookup);
    native_functions[0x230950]=reinterpret_cast<void *>(&ui_person_name);
    native_functions[0x5C1430]=reinterpret_cast<void *>(&ui_collect);
    native_functions[0x735F60]=reinterpret_cast<void *>(&ui_state_native);
    native_functions[0x6BFEA0]=reinterpret_cast<void *>(&ui_reset_display);
    putptr(image+0x1443ED0,0x190,reinterpret_cast<void *>(&ui_close_display));
    native_functions[0x1F1DA0]=reinterpret_cast<void *>(&ui_result_notice);
    native_functions[0x9332B0]=reinterpret_cast<void *>(&ui_preview_text);
    native_functions[0x6D5A50]=reinterpret_cast<void *>(&ui_order_cost);
    native_functions[0x234FF0]=reinterpret_cast<void *>(&ui_status);
    ui_names[ui_actor]=L"관우";
    for(unsigned i=0;i<213;++i)put32(image+0x1A2E830,i*0x60,i);
    unsigned char config[0x400]={};
    // personnel_recruitment_reason: the mod's own rules behind the batch dispatch and the computer's recruiting.
    for(unsigned loyalty:{100u,101u,120u,140u,255u}) {
        ui_target[0xE8]=static_cast<unsigned char>(loyalty);
        expect(personnel_recruitment_reason(ui_target,ui_district,ui_actor)==personnel::HighLoyalty);
        expect(personnel::recruitment_blocked(personnel::HighLoyalty));
    }
    ui_target[0xE8]=0;
    Obj enemy_force=object(501),enemy_ruler=object(502),spouse=object(503),brother=object(504);
    slot(0x158,502,enemy_ruler);slot(0x158,503,spouse);slot(0x158,504,brother);put16(enemy_force,0x10,502);
    owners[ui_target]=enemy_force;owners[spouse]=enemy_force;owners[brother]=enemy_force;
    {RecruitScope scope(ui_district);
        put16(ui_target,0xBA,503);
        expect(personnel_recruitment_reason(ui_target,ui_district,nullptr)==personnel::ForeignSpouse);
        owners[spouse]=nullptr;expect(personnel_recruitment_reason(ui_target,ui_district,nullptr)==personnel::ForeignSpouse);
        spouse[0xE6]=9;expect(personnel_recruitment_reason(ui_target,ui_district,nullptr)==personnel::Eligible);
        spouse[0xE6]=0;owners[spouse]=force;expect(personnel_recruitment_reason(ui_target,ui_district,nullptr)==personnel::Eligible);
        put16(ui_target,0xBA,0);put16(ui_target,0xBC,100);put16(brother,0xBC,100);family={brother};
        expect(personnel_recruitment_reason(ui_target,ui_district,nullptr)==personnel::ForeignSwornSibling);
        owners[brother]=force;expect(personnel_recruitment_reason(ui_target,ui_district,nullptr)==personnel::Eligible);
        put16(ui_target,0xBC,0);family.clear();
        put16(enemy_ruler,0xC0,401);expect(personnel_recruitment_reason(ui_target,ui_district,nullptr)==personnel::Eligible);
        put16(ui_target,0xC0,502);
        expect(personnel_recruitment_reason(ui_target,ui_district,nullptr)==personnel::LikesCurrentRuler);
        expect(!personnel::recruitment_blocked(personnel::LikesCurrentRuler));
        for(unsigned loyalty:{0u,1u,97u,99u,100u,101u,255u}) {
            ui_target[0xE8]=static_cast<unsigned char>(loyalty);
            unsigned reason=personnel_recruitment_reason(ui_target,ui_district,nullptr);
            expect((reason & personnel::LikesCurrentRuler)!=0);
            expect(personnel::recruitment_blocked(reason)==(loyalty>=100));
            // 96..99 trips 279DE0 rule 13 only until loyalty drops: still possible.
        }
        ui_target[0xE8]=97;
        // A caution must never hide a separate actual relationship blocker.
        put16(ui_target,0xD0,word(force,0x10));
        expect(personnel::recruitment_blocked(personnel_recruitment_reason(ui_target,ui_district,nullptr)));
        put16(ui_target,0xD0,0);
        put16(ui_target,0xBA,402);
        expect(personnel_recruitment_reason(ui_target,ui_district,ui_actor)==
               (personnel::FamilyEnvoyException|personnel::LikesCurrentRuler));
        ui_target[0xE8]=100;
        expect(personnel_recruitment_reason(ui_target,ui_district,ui_actor)==
               (personnel::HighLoyalty|personnel::LikesCurrentRuler));
        // Native ban comparison precedes the family exception and loyalty.
        put16(ui_target,0x162,word(force,0x10));
        ui_target[0xE8]=0;
        for(unsigned timer:{0u,1u,12u,24u,255u}) {
            ui_target[0x164]=static_cast<unsigned char>(timer);ui_target[0x165]=0xA5;
            expect(personnel_recruitment_reason(ui_target,ui_district,ui_actor)==
                   (personnel::ServiceBan|personnel::LikesCurrentRuler));
            expect(personnel::recruitment_hard_blocked(personnel::ServiceBan));
        }
        // An unrelated ruler, or a force slot that happens to match the ban,
        // does not forbid service to this recruiting ruler.
        put16(ui_target,0x162,502);
        expect(!personnel::recruitment_blocked(personnel_recruitment_reason(ui_target,ui_district,ui_actor)));
        put16(ui_target,0x162,ui_district[0x10]);
        expect(!personnel::recruitment_blocked(personnel_recruitment_reason(ui_target,ui_district,ui_actor)));
        // A ruler change must immediately change whose ban is relevant.
        put16(ui_target,0x162,word(force,0x10));
        unsigned previous_ruler=word(force,0x10);put16(force,0x10,502);
        expect(!(personnel_recruitment_reason(ui_target,ui_district,ui_actor)&personnel::ServiceBan));
        put16(force,0x10,previous_ruler);
        put16(ui_target,0x162,0);ui_target[0x164]=24;
        expect(!(personnel_recruitment_reason(ui_target,ui_district,ui_actor)&personnel::ServiceBan));
        ui_target[0x164]=0;ui_target[0x165]=0;
        ui_target[0xE8]=0;put16(ui_target,0xBA,0);put16(ui_target,0xC0,0);
    }
    // The removed automatic button allocates/registers no widget or callback.
    enabled=0;expect(recruit_layout_init(ui_layout,ui_district)==7);enabled=1;
    expect(recruit_layout_init(ui_layout,ui_district)==7 && ui_layout_calls==2);
    expect(pointer(ui_layout+0x130,8)==nullptr);

    Obj second=object(403),last=object(404),other_actor=object(405),third_actor=object(406);
    for(Obj o:{second,last,other_actor,third_actor})slot(0x158,word(o,0x10),o);
    for(Obj o:{other_actor,third_actor}) {owners[o]=force;o[0xE0]=1;}
    envoys={ui_actor,other_actor,third_actor};
    advice={{{401,402},true},{{403,402},true},{{401,405},true},{{403,406},true},{{404,402},true}};
    ui_district[0x14]=12;
    // Eligibility exclusions and exact caller restoration. Existing functor
    // storage remains untouched; close capture no longer depends on it.
    unsigned char original_config[0x400];
    for(unsigned scenario=0;scenario<10;++scenario) {
        memset(config,0,sizeof(config));putptr(config,8,image+0x1A34310);putptr(config,16,image+0x1A2E830);
        put32(config,0x18,1);put32(config,0x1C,1);
        memset(config+0x2C8,0xA5,56); // preserve nonzero unused inline bytes
        if(scenario==1)put32(config,0x18,2);
        if(scenario==2)put32(config,0x1C,2);
        if(scenario==3)putptr(config,0x300,ui_body);
        if(scenario==4)putptr(config,8,image+0x1A31390);
        if(scenario==5)putptr(config,16,image+0x1A2B8B0);
        ui_district[0x14]=scenario==6?1:scenario==7?0:12;
        ui_cost=scenario==8?0:scenario==9?-1:1;
        memcpy(original_config,config,sizeof(config));
        recruit_pick_dialog=nullptr;
        {
            RecruitScope scope(ui_district);RecruitTargetScope target_scope(ui_layout,scenario!=0);
            expect(recruit_selector_init(ui_dialog,config)==1);
        }
        expect(memcmp(config,original_config,sizeof(config))==0);
        // 2026-10-25: one-order picks (6,7) record dialog without changing mode.
        bool changed=scenario==3 || scenario>=8,recorded=changed || scenario==6 || scenario==7;
        expect(dword(ui_config_copy,0x18)==(changed?2:dword(config,0x18)));
        expect(dword(ui_config_copy,0x1C)==(changed?12:dword(config,0x1C)));
        expect(memcmp(ui_config_copy+0x2C8,config+0x2C8,64)==0);
        expect(recruit_pick_dialog==(recorded?ui_dialog:nullptr));
    }
    ui_cost=2;ui_district[0x14]=11;
    putptr(config,0x300,nullptr);put32(config,0x18,1);put32(config,0x1C,1);
    memcpy(original_config,config,sizeof(config));
    {RecruitScope scope(ui_district);RecruitTargetScope target_scope(ui_layout,true);
        expect(recruit_selector_init(ui_dialog,config)==1);}
    expect(dword(ui_config_copy,0x1C)==5 && memcmp(config,original_config,sizeof(config))==0);
    GameList selected;list_init(selected,0x13466B0);putptr(ui_config_copy,0x80,&selected);
    putptr(ui_dialog,0x1A8,ui_config_copy);
    unsigned closes_before=ui_close_calls,revision_before=recruit_multi_revision;
    // A different dialog must pass through exactly once without dereferencing
    // its config or consuming the recorded selection dialog.
    recruit_selector_close(ui_body,0x7FFFFFFD);
    expect(ui_close_calls==++closes_before && ui_closed_dialog==ui_body && ui_closed_code==0x7FFFFFFD &&
           recruit_pick_dialog==ui_dialog && recruit_multi_revision==revision_before);
    for(unsigned code:{0x7FFFFFFDu,0x7FFFFFFEu}) {
        for(unsigned count:{3u,0u,1u}) {
            list_free(selected);list_init(selected,0x13466B0);
            ui_pick_list=count==3?std::vector<Obj>{ui_target,second,last}:
                         count==1?std::vector<Obj>{ui_target}:std::vector<Obj>{};
            ui_collect(ui_body,&selected);
            {RecruitScope scope(ui_district);RecruitTargetScope target_scope(ui_layout,true);
                recruit_selector_init(ui_dialog,config);}
            putptr(ui_config_copy,0x80,&selected);putptr(ui_dialog,0x1A8,ui_config_copy);
            unsigned collected=ui_collect_calls,revision=recruit_multi_revision;
            // Snapshot context must come from initialization, outside its TLS scope.
            recruit_selector_close(ui_dialog,code);
            expect(ui_close_calls==++closes_before && ui_closed_dialog==ui_dialog && ui_closed_code==code);
            expect(!recruit_pick_dialog && ui_collect_calls==collected);
            expect(recruit_multi_revision==revision+(count?1u:0u));
            if(count==3) {
                expect(list_first(selected)->value==last && list_first(selected)->next->value==second &&
                       list_first(selected)->next->next->value==ui_target);
                expect(recruit_multi.count==3 && recruit_multi.people[0]==last && recruit_multi.people[1]==second &&
                       recruit_multi.people[2]==ui_target && recruit_multi.layout==ui_layout &&
                       recruit_multi.root==world() && recruit_multi.district==ui_district && recruit_multi.district_id==1);
            } else expect(recruit_multi.count==(count?0u:3u));
        }
    }
    // Other close codes release the record without inspecting output.
    {RecruitScope scope(ui_district);RecruitTargetScope target_scope(ui_layout,true);
        recruit_selector_init(ui_dialog,config);}
    putptr(ui_dialog,0x1A8,nullptr);revision_before=recruit_multi_revision;
    recruit_selector_close(ui_dialog,42);
    expect(ui_close_calls==++closes_before && ui_closed_code==42 && !recruit_pick_dialog &&
           recruit_multi_revision==revision_before);
    // local178: 74FDD0 reuses the cached selector through 45E090 -> vt+200
    // without init; its close is captured only while a target pick is pending.
    {
        RecruitMultiSnapshot before=recruit_multi;
        expect(recruit_cached_dialog==ui_dialog);
        list_free(selected);list_init(selected,0x13466B0);
        ui_pick_list={second,ui_target};ui_collect(ui_body,&selected);
        putptr(ui_config_copy,0x80,&selected);putptr(ui_dialog,0x1A8,ui_config_copy);
        unsigned revision=recruit_multi_revision;
        recruit_selector_close(ui_dialog,0x7FFFFFFD); // no pending target pick: native
        expect(ui_close_calls==++closes_before && recruit_multi_revision==revision && !recruit_pick_dialog);
        {RecruitScope scope(ui_district);RecruitTargetScope target_scope(ui_layout,true);
            recruit_selector_close(ui_dialog,0x7FFFFFFD);}
        expect(ui_close_calls==++closes_before && recruit_multi_revision==revision+1 && !recruit_pick_dialog &&
               recruit_multi.count==2 && recruit_multi.people[0]==ui_target && recruit_multi.people[1]==second &&
               recruit_multi.layout==ui_layout && recruit_multi.district==ui_district && recruit_multi.district_id==1 &&
               recruit_multi.root==world() && list_first(selected)->value==ui_target);
        expect(!recruit_pending_pick_layout && !recruit_pending_pick_district);
        // A selector built again at that address without a target pick drops the cache.
        recruit_selector_init(ui_dialog,config);
        expect(!recruit_cached_dialog);
        {RecruitScope scope(ui_district);RecruitTargetScope target_scope(ui_layout,true);
            recruit_selector_close(ui_dialog,0x7FFFFFFD);}
        expect(ui_close_calls==++closes_before && recruit_multi_revision==revision+1);
        recruit_multi=before;
    }
    list_free(selected);
    // local217 (user 2026-11-17): after the actor selector (another config unbinds the column context) the reused target
    // selector keeps its pick published for the dialog thread.
    {
        unsigned char actor_config[0x400]={};putptr(actor_config,8,image+0x1A31390);putptr(actor_config,16,image+0x1A2B8B0);
        {RecruitScope scope(ui_district);recruit_selector_init(ui_dialog,actor_config);}
        Obj kept_target=pointer(ui_layout,0x188);unsigned kept_operation=dword(ui_layout,0x180);
        ui_reuse_selector=true;ui_reuse_seen=nullptr;put32(ui_layout,0x180,2);recruit_state_update(state);ui_reuse_selector=false;
        expect(ui_reuse_seen==ui_district && recruit_district==nullptr);
        putptr(ui_layout,0x188,kept_target);put32(ui_layout,0x180,kept_operation);
    }
    // Native state selection releases its output; the copied snapshot lives on.
    ui_pick_list={ui_target,second,last};putptr(ui_layout,0x1A8,ui_widget);
    ui_cost=1;ui_district[0x14]=12;put32(ui_layout,0x180,2);recruit_state_update(state);
    expect(pointer(ui_layout,0x188)==last && recruit_multi.count==3 && recruit_district==nullptr && !recruit_target_pick);
    expect(ui_preview[0xAB]==L"9" && ui_preview[0xAC]==L"(^03-3^00)");
    expect(ui_label==L"은관 외 2명");
    unsigned previews_before=ui_preview_calls;recruit_state_update(state);
    expect(ui_preview_calls==previews_before); // no per-frame text writes
    ui_label_node=7;put32(ui_layout,0x180,1);recruit_state_update(state);
    expect(ui_label==L"은관 외 2명");
    ui_name.assign(100,L'가');put32(ui_layout,0x180,1);recruit_state_update(state);
    expect(ui_label.size()==63 && ui_label==ui_name.substr(0,63));ui_name=L"은관";
    putptr(ui_layout,0x1A8,nullptr);previews_before=ui_preview_calls;
    put32(ui_layout,0x180,1);recruit_state_update(state);
    expect(ui_preview_calls==previews_before+2);putptr(ui_layout,0x1A8,ui_widget);
    // Actor changes refresh only on native actions; use the district fallback
    // when layout+1A0 points elsewhere.
    Obj foreign_district=object(50);foreign_district[0x14]=99;putptr(ui_layout,0x1A0,foreign_district);
    list_add(actors,other_actor);put32(ui_layout,0x180,1);recruit_state_update(state);
    expect(ui_preview[0xAB]==L"8" && ui_preview[0xAC]==L"(^03-4^00)");
    list_free(actors);list_init(actors,0x13466B0);list_add(actors,ui_actor);
    putptr(ui_layout,0x1A0,ui_district);free(foreign_district);
    // Empty cancellation output retains the previous confirmed target.
    ui_accept=false;put32(ui_layout,0x180,2);recruit_state_update(state);ui_accept=true;
    expect(recruit_multi.count==3 && pointer(ui_layout,0x188)==last);
    // local175: a second multi-pick reopens with the current target pre-checked;
    // when the native keeps that target, 「외 N명」 and the batch must still match.
    {
        RecruitMultiSnapshot before=recruit_multi;
        ui_pick_list={ui_target,second};put32(ui_layout,0x180,2);recruit_state_update(state);
        expect(recruit_multi.count==2 && pointer(ui_layout,0x188)==second && recruit_multi.people[0]==second);
        ui_keep_current=true;ui_pick_list={second,ui_target,last};
        unsigned previews=ui_preview_calls;put32(ui_layout,0x180,2);recruit_state_update(state);ui_keep_current=false;
        expect(pointer(ui_layout,0x188)==second && recruit_multi.count==3 && recruit_multi.people[0]==second &&
               recruit_multi_matches(ui_layout,ui_district) && ui_preview_calls>previews && ui_label==L"은관 외 2명");
        // The native choice outside the snapshot stays unmatched (native single pick).
        RecruitMultiSnapshot kept=recruit_multi;putptr(ui_layout,0x188,other_actor);recruit_multi_align(ui_layout,ui_district,true);
        expect(!memcmp(&kept,&recruit_multi,sizeof(kept)) && !recruit_multi_matches(ui_layout,ui_district));
        recruit_multi=before;putptr(ui_layout,0x188,last);ui_pick_list={ui_target,second,last};
    }
    // A mismatched target, world, district or layout must never auto-dispatch.
    ui_send=false;batch_orders.clear();
    RecruitMultiSnapshot saved_batch=recruit_multi;
    for(unsigned operation:{3u,4u}) {
        for(unsigned mismatch=0;mismatch<5;++mismatch) {
            recruit_multi=saved_batch;putptr(ui_layout,0x188,last);
            if(mismatch==0)putptr(ui_layout,0x188,second);
            if(mismatch==1)recruit_multi.root=image;
            if(mismatch==2)recruit_multi.layout=ui_dialog;
            if(mismatch==3)recruit_multi.district=ui_body;
            if(mismatch==4)slot(0xE0D0,1,nullptr);
            expect(!recruit_multi_matches(ui_layout,ui_district));
            unsigned originals=ui_original_calls,notices=ui_notices,previews=ui_preview_calls;
            put32(ui_layout,0x180,operation);recruit_state_update(state);
            expect(ui_original_calls==originals+1 && batch_orders.empty() && recruit_multi.count==3 &&
                   ui_notices==notices && ui_preview_calls==previews);
            slot(0xE0D0,1,ui_district);
        }
    }
    recruit_multi=saved_batch;putptr(ui_layout,0x188,last);
    batch_issue_observer=&ui_issue_event;
    // User decision 2026-10-25: both 3/4 send extras and show the notice
    // before original entry, even if the native screen dispatch later fails.
    // Case 3 makes layout unreadable at native close: no post-call UI access.
    for(unsigned operation:{3u,4u})for(bool native_send:{false,true}) {
        for(Obj actor:envoys)put16(actor,0x15E,0);
        ui_district[0x14]=12;put32(ui_layout,0x180,2);recruit_state_update(state);batch_orders.clear();
        unsigned notices=ui_notices,originals=ui_original_calls,previews=ui_preview_calls;
        ui_send=native_send;ui_track_dispatch=true;ui_native_started=false;ui_dispatch_events.clear();
        ui_poison_layout=operation==3;
        put32(ui_layout,0x180,operation);recruit_state_update(state);
        std::vector<unsigned> expected={403,401,0x1F1DA0,0x735F60};
        if(native_send)expected.push_back(404);
        expect(ui_dispatch_events==expected && ui_original_calls==originals+1 && ui_notices==notices+1);
        expect(batch_orders.size()==(native_send?3u:2u) && batch_orders[0]==std::make_pair(403u,406u) &&
               batch_orders[1]==std::make_pair(401u,405u));
        expect(recruit_multi.count==0 && ui_district[0x14]==(native_send?9:10) && ui_preview_calls==previews);
        expect(ui_notice.find(L"인재 2명에게")!=std::wstring::npos);
        if(native_send)expect(batch_orders[2]==std::make_pair(404u,402u));
        else expect(!(word(ui_actor,0x15E)&1));
        if(ui_poison_layout) {
            DWORD old=0;expect(VirtualProtect(ui_layout,4096,PAGE_READWRITE,&old)!=0);
        }
        ui_track_dispatch=false;ui_poison_layout=false;
    }
    // All screen actors are excluded before native code has marked them busy.
    advice[{403,405}]=true;
    advice[{404,402}]=false;advice[{404,405}]=true; // A later actor's recommendation preserves BOTH native actors.
    for(Obj actor:envoys)put16(actor,0x15E,0);
    ui_district[0x14]=12;put32(ui_layout,0x180,2);recruit_state_update(state);
    list_add(actors,other_actor);batch_orders.clear();ui_send=true;
    ui_track_dispatch=true;ui_native_started=false;ui_dispatch_events.clear();
    put32(ui_layout,0x180,4);recruit_state_update(state);ui_track_dispatch=false;
    expect(ui_dispatch_events==std::vector<unsigned>({403,0x1F1DA0,0x735F60,404,404}));
    expect(batch_orders.size()==3 && batch_orders[0]==std::make_pair(403u,406u) &&
           batch_orders[1]==std::make_pair(404u,402u) && batch_orders[2]==std::make_pair(404u,405u) &&
           ui_district[0x14]==9);
    // Cost x two screen actors is reserved; an extra recommended actor must
    // not spend the last four orders before the original screen dispatch.
    Obj fourth_actor=object(407);slot(0x158,407,fourth_actor);owners[fourth_actor]=force;fourth_actor[0xE0]=1;
    envoys.push_back(fourth_actor);advice[{401,407}]=true;
    for(Obj actor:envoys)put16(actor,0x15E,0);
    ui_cost=batch_cost=2;ui_district[0x14]=6;put32(ui_layout,0x180,2);recruit_state_update(state);
    batch_orders.clear();put32(ui_layout,0x180,4);recruit_state_update(state);
    expect(batch_orders.size()==3 && batch_orders[0]==std::make_pair(403u,406u) &&
           batch_orders[1]==std::make_pair(404u,402u) && batch_orders[2]==std::make_pair(404u,405u));
    expect(ui_district[0x14]==0 && !(word(fourth_actor,0x15E)&1) && ui_notice.find(L"훗날을 기약하기로 했소")!=std::wstring::npos);
    ui_cost=batch_cost=1;envoys.pop_back();owners.erase(fourth_actor);slot(0x158,407,nullptr);free(fourth_actor);
    // Skipped-only results still show their notice before original entry.
    for(Obj actor:envoys)put16(actor,0x15E,0);
    ui_district[0x14]=2;put32(ui_layout,0x180,2);recruit_state_update(state);batch_orders.clear();
    ui_track_dispatch=true;ui_native_started=false;ui_dispatch_events.clear();
    put32(ui_layout,0x180,4);recruit_state_update(state);ui_track_dispatch=false;
    expect(ui_dispatch_events==std::vector<unsigned>({0x1F1DA0,0x735F60,404,404}));
    expect(batch_orders.size()==2 && ui_district[0x14]==0 && ui_notice.find(L"인재를 부를 때가 아닌 듯하오")!=std::wstring::npos);
    batch_issue_observer=nullptr;
    // User decision 2026-10-25: no recommended screen actor (including an
    // empty actor list) skips native dispatch, reports before reset, and
    // closes only case 3. All targets advised against still get one notice.
    auto saved_advice=advice;
    for(unsigned operation:{3u,4u})for(unsigned screen_actors:{0u,1u,2u})for(bool extras:{false,true}) {
        advice.clear();if(extras)advice[{403,402}]=true;
        for(Obj actor:envoys)put16(actor,0x15E,0);
        list_free(actors);list_init(actors,0x13466B0);
        if(screen_actors)list_add(actors,ui_actor);
        if(screen_actors==2)list_add(actors,other_actor);
        ui_district[0x14]=1;ui_pick_list={ui_target,second,last};
        // Use the confirmed snapshot already validated by the selector tests.
        recruit_multi=saved_batch;putptr(ui_layout,0x188,last);
        batch_orders.clear();ui_track_dispatch=true;ui_native_started=false;ui_dispatch_events.clear();
        batch_issue_observer=&ui_issue_event;
        unsigned originals=ui_original_calls,notices=ui_notices,resets=ui_reset_calls;
        unsigned closes=ui_display_close_calls,previews=ui_preview_calls;
        put32(ui_layout,0x180,operation);recruit_state_update(state);
        std::vector<unsigned> expected;
        if(extras)expected.push_back(403);
        expected.push_back(0x1F1DA0);expected.push_back(0x6BFEA0);
        if(operation==3)expected.push_back(0x190);
        expect(ui_dispatch_events==expected && ui_original_calls==originals && ui_notices==notices+1 &&
               ui_reset_calls==resets+1 && ui_display_close_calls==closes+(operation==3?1u:0u));
        expect(recruit_multi.count==0 && ui_preview_calls==previews);
        expect(batch_orders.size()==(extras?1u:0u) && ui_district[0x14]==(extras?0:1));
        if(extras)expect(batch_orders[0]==std::make_pair(403u,402u)); // Released actor AND last order.
        expect(ui_notice.find(extras?L"군사가 말린 1명에게는 사람을 보내지 않았소.":
                                    L"군사가 말린 3명에게는 사람을 보내지 않았소.")!=std::wstring::npos);
        if(operation==3) {
            DWORD old=0;expect(VirtualProtect(ui_layout,4096,PAGE_READWRITE,&old)!=0);
        }
        expect(!pointer(ui_layout,0x188) && dword(ui_layout,0x180)==0 && !list_first(actors));
        ui_track_dispatch=false;batch_issue_observer=nullptr;
    }
    advice=saved_advice;
    list_free(actors);list_init(actors,0x13466B0);list_add(actors,ui_actor);
    // One-person confirmation clears a prior multi snapshot; its dispatch is
    // wholly native, with no batch notice or preview replacement.
    for(Obj actor:envoys)put16(actor,0x15E,0);
    ui_district[0x14]=12;put32(ui_layout,0x180,2);recruit_state_update(state);
    expect(recruit_multi.count==3);ui_pick_list={ui_target};
    ui_district[0x14]=1;previews_before=ui_preview_calls;put32(ui_layout,0x180,2);recruit_state_update(state);
    expect(recruit_multi.count==0 && pointer(ui_layout,0x188)==ui_target && ui_preview_calls==previews_before);
    expect(dword(ui_config_copy,0x18)==1 && dword(ui_config_copy,0x1C)==1 && !recruit_pick_dialog);
    advice[{401,402}]=false; // One selected target keeps the original decision even without advice.
    unsigned notices_before=ui_notices,originals_before=ui_original_calls,resets_before=ui_reset_calls;
    batch_orders.clear();put32(ui_layout,0x180,4);recruit_state_update(state);
    expect(batch_orders.size()==1 && batch_orders[0]==std::make_pair(401u,402u) && ui_notices==notices_before &&
           ui_original_calls==originals_before+1 && ui_reset_calls==resets_before);
    advice=saved_advice;
    // Filtering: reject non-Person/invalid/duplicate entries; cap at 256.
    ui_pick_list={ui_target,nullptr,ui_target,ui_body,second,last};
    put32(ui_layout,0x180,2);recruit_state_update(state);
    expect(recruit_multi.count==3 && recruit_multi.people[0]==last);
    std::vector<Obj> many;
    for(unsigned id=3000;id<3260;++id) {Obj person=object(id);slot(0x158,id,person);many.push_back(person);}
    ui_pick_list=many;put32(ui_layout,0x180,2);recruit_state_update(state);
    expect(recruit_multi.count==256 && recruit_multi.people[0]==many[255] && recruit_multi.people[255]==many[0]);
    ui_pick_list.clear();revision_before=recruit_multi_revision;
    put32(ui_layout,0x180,2);recruit_state_update(state);
    expect(recruit_multi.count==256 && recruit_multi_revision==revision_before);recruit_multi={};
    for(Obj person:many) {slot(0x158,word(person,0x10),nullptr);free(person);}
    // Prefer own-force advisor, preserve the existing result notice wording.
    put16(force,0x52,402);
    PersonnelBatchResult partial;partial.sent=2;partial.no_orders=1;
    recruit_report_automatic(ui_district,partial);
    expect(ui_speaker==402 && ui_notice.find(L"인재 2명에게")!=std::wstring::npos);
    expect(ui_notice.find(L"군사의 진언을 받아들여")!=std::wstring::npos && ui_notice.find(L"명령서")==std::wstring::npos);
    expect(ui_notice.find(L"훗날을 기약하기로 했소")!=std::wstring::npos);
    owners[spouse]=enemy_force;put16(force,0x52,503);recruit_report_automatic(ui_district,partial);
    expect(ui_speaker==word(force,0x10));put16(force,0x52,0);
    partial.no_orders=0;partial.advised_against=1;recruit_report_automatic(ui_district,partial);
    expect(ui_notice.find(L"훗날을 기약하기로 했소")==std::wstring::npos);
    expect(ui_notice.find(L"군사가 말린 1명에게는 사람을 보내지 않았소.")!=std::wstring::npos);
    partial.sent=0;recruit_report_automatic(ui_district,partial);
    expect(ui_notice.find(L"인재를 부를 때가 아닌 듯하오")!=std::wstring::npos && ui_notice.find(L"군사의 뜻")!=std::wstring::npos);
    partial.sent=6000;partial.advised_against=6000;recruit_report_automatic(ui_district,partial);
    expect(ui_notice.find(L"군사가 말린 6000명에게는 사람을 보내지 않았소.")!=std::wstring::npos);
    expect(ui_notice.size()+1<=0x192/sizeof(wchar_t));
    bool close_registered=false;
    for(const auto &link:recruit_ui_links) {
        putptr(image,link.slot,image+link.original);
        if(link.slot==0x13AF798)close_registered=link.original==0x6C1040 &&
            link.replacement==reinterpret_cast<void *>(&recruit_selector_close);
    }
    expect(close_registered);
    expect(recruit_ui_guards_match());expect(publish_recruit_ui());expect(!recruit_ui_guards_match());
    restore_recruit_ui();expect(recruit_ui_guards_match());
    const unsigned char loyalty_number[]={0x48,0x0F,0x4E,0xC2},loyalty_string[]={0x0F,0x4F,0xD8};
    memcpy(image+0x34CB96,loyalty_number,4);memcpy(image+0x35EF25,loyalty_string,3);
    expect(loyalty_guards_match());image[0x34CB96]^=1;expect(!loyalty_guards_match());image[0x34CB96]^=1;
    image[0x35EF25]^=1;expect(!loyalty_guards_match());image[0x35EF25]^=1;
    list_free(actors);free(state);VirtualFree(ui_layout,0,MEM_RELEASE);free(ui_dialog);free(ui_widget);free(ui_body);free(batch_city);
}
static Obj alert_player,alert_hidden;
static int alert_native_result=7;
static unsigned alert_native_calls;
static Obj __fastcall alert_get_player(Obj) {return alert_player;}
static int __fastcall alert_native_candidate(Obj,Obj) {++alert_native_calls;return alert_native_result;}
static void __fastcall alert_native_location(Obj,int *kind,int *id) {*kind=5;*id=19;}
static Obj __fastcall alert_native_search(GameList *areas,int *people,int *items,int *scenery,int *selected) {
    expect(areas && selected && recruit_alert_force==alert_player);
    int kind,id;recruit_alert_location(alert_hidden,&kind,&id);
    *people=kind==5?1:0;*items=1;*scenery=1;*selected=19;
    return alert_hidden;
}
static void test_alert() {
    Obj district=table(0xE0D0,1,51),force=table(0xDF30,1,51);
    Obj target=object(2100),other_ruler=object(2101),context=object(1);
    slot(0x158,2101,other_ruler);putptr(root,0x871E8,context);alert_player=force;
    native_functions[0x330B90]=reinterpret_cast<void *>(&alert_get_player);
    native_functions[0x1F0A30]=reinterpret_cast<void *>(&alert_native_candidate);
    native_functions[0x233600]=reinterpret_cast<void *>(&alert_native_location);
    native_functions[0x2B5290]=reinterpret_cast<void *>(&alert_native_search);
    target[0xE6]=5;unsigned ruler=word(force,0x10);
    expect(recruit_alert_candidate(target,district)==7);
    for(unsigned i=0;i<8;++i) {
        put16(target,0xD0+i*2,ruler);
        unsigned char before[0x400];memcpy(before,target,sizeof(before));
        expect(recruit_alert_candidate(target,district)==0);
        expect(memcmp(target,before,sizeof(before))==0);
        put16(target,0xD0+i*2,0);
    }
    put16(target,0xD0,ruler);enabled=0;expect(recruit_alert_candidate(target,district)==7);enabled=1;
    alert_player=nullptr;expect(recruit_alert_candidate(target,district)==7);alert_player=force;
    unsigned own=district[0x10];district[0x10]=0;expect(recruit_alert_candidate(target,district)==7);district[0x10]=static_cast<unsigned char>(own);
    put16(force,0x10,2101);expect(recruit_alert_candidate(target,district)==7);put16(force,0x10,ruler);
    alert_native_result=0;expect(recruit_alert_candidate(target,district)==0);alert_native_result=7;
    expect(alert_native_calls==14);
    // Native location remains available outside the menu alert scope.
    int kind,id,people,items,scenery,selected;alert_hidden=target;target[0xE6]=8;
    recruit_alert_location(target,&kind,&id);expect(kind==5 && id==19);
    GameList areas={};recruit_alert_force=other_ruler;
    expect(recruit_alert_search(&areas,&people,&items,&scenery,&selected)==target);
    expect(!people && items==1 && scenery==1 && selected==19 && recruit_alert_force==other_ruler);
    recruit_alert_force=nullptr;put16(target,0xD0,0);
    recruit_alert_search(&areas,&people,&items,&scenery,&selected);expect(people==1 && items==1 && scenery==1);
    put16(target,0xD0,ruler);target[0xE6]=5;
    recruit_alert_search(&areas,&people,&items,&scenery,&selected);expect(people==1);
    // Actual emitted JMP stubs preserve RCX/RDX/R8/R9 and argument five.
    Obj relay=allocate_near(image+0x2E1534);
    expect(relay!=nullptr);RecruitAlertCode code;
    for(const auto &entry:recruit_alert_entries)memcpy(image+(entry.rva&~15u),entry.block,16);
    expect(recruit_alert_guards_match());
    for(const auto &entry:recruit_alert_entries) {
        image[entry.rva]^=1;expect(!recruit_alert_guards_match());image[entry.rva]^=1;
    }
    expect(prepare_recruit_alert(code,relay));DWORD old=0;
    expect(VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old));FlushInstructionCache(GetCurrentProcess(),relay,4096);
    expect(reinterpret_cast<int(__fastcall *)(Obj,Obj)>(relay+2944)(target,district)==0);
    target[0xE6]=8;
    expect(reinterpret_cast<Obj(__fastcall *)(GameList *,int *,int *,int *,int *)>(relay+2976)
        (&areas,&people,&items,&scenery,&selected)==target && !people && selected==19);
    expect(publish_recruit_alert(code));expect(!recruit_alert_guards_match());
    for(unsigned i=0;i<3;++i) {
        const auto &link=code.links[i];unsigned offset=link.rva-link.block;
        expect(image+link.rva+5+*reinterpret_cast<int *>(image+link.rva+1)==relay+2944+i*32);
        for(unsigned j=0;j<16;++j)if(j<offset || j>=offset+5)expect(image[link.block+j]==link.original[j]);
    }
    restore_recruit_alert(code);expect(recruit_alert_guards_match());
    expect(VirtualProtect(relay,4096,PAGE_READWRITE,&old));
    expect(prepare_recruit_alert(code,relay));image[code.links[1].block]^=1;
    expect(!publish_recruit_alert(code));restore_recruit_alert(code);
    expect(memcmp(image+code.links[0].block,code.links[0].original,16)==0);
    expect(image[code.links[1].block]==(code.links[1].original[0]^1));
    image[code.links[1].block]^=1;expect(recruit_alert_guards_match());
    VirtualFree(relay,0,MEM_RELEASE);putptr(root,0x871E8,nullptr);slot(0x158,2101,nullptr);
    free(context);free(target);free(other_ruler);
}
int main() {
    if(personnel_fixture_main()!=0)return 1;
    test_ui();
    test_policy();
    test_advice();
    test_alert();
    printf("{\"status\":\"recruitment_ui_fixture_passed\",\"checks\":%u,\"rendering_verified\":false,\"gameplay_verified\":false,\"installed\":false}\n",checks);
    return 0;
}
