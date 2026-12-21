#include "game_addresses.h"
// 등용 조언 (hireadv1218, user 2026-12-18 「등용보조를 등용조언으로 군사보고 밑에다가」): the adviser speaks in the two officer windows of the
// recruit screen. Included by native_recruit_ui.inl (game UI threads only; the state update below arms it around the window it waits for).
//  - 대상무장: the last clicked officer is told about at once: whether the original's fixed rules (279DE0 before its day's draw) refuse him for
//    good, why and because of whom, or which relative of ours brings him in. Never a chance, never the day's draw.
//  - 실행무장: envoys the target would never listen to are greyed for nothing. For one undecided target an adviser who can be wrong offers his
//    spies: 200, 400, 800 gold cross out officers who would fail today (the original's own answer for the day), the last leaves the winners.
//  - The head, the words and the buttons are drawn by the advisor overlay (recruit_advice_bridge.h); greyed rows are the list's own.
#include <map>
#include <string>
#include <vector>
#include "recruit_advice.h"
#include "recruit_advice_bridge.h"
namespace recruit_advisor {
#ifdef SPLIT_PACKAGE
static const services::FnCell<const recruit_advice_bridge::Companion *> companion_cell{"advisor_overlay.companion"};
static const recruit_advice_bridge::Companion *overlay() {const recruit_advice_bridge::Companion *c=companion_cell;return c && c->size>=sizeof(*c)?c:nullptr;}
#else
static const recruit_advice_bridge::Companion *overlay() {return recruit_advice_bridge::companion;}
#endif
enum : LONG {kNone=0,kEnvoys=1,kTargets=2};
// The window the recruit state waits for. Set on its thread; the window's frames run on the dialog thread meanwhile (recruit_pending_pick_*).
static volatile LONG stage;
static Obj volatile stage_layout,stage_district;
static bool volatile stage_many;   // 실행무장 for several targets
static unsigned volatile stage_serial;
struct Scope {
    LONG kept;
    Scope(LONG kind,Obj layout,Obj district,bool many):kept(stage) {
        if(kind==kNone)return;
        stage_layout=layout;stage_district=district;stage_many=many;++stage_serial;InterlockedExchange(&stage,kind);
    }
    ~Scope() {
        if(InterlockedExchange(&stage,kept)!=kNone)if(const auto *c=overlay())c->hide();
    }
};
static std::wstring person_name(Obj p) {const wchar_t *n=valid(p)?fn<const wchar_t *(__fastcall *)(Obj)>(GA(GA_230950))(p):nullptr;return n?n:L"";}
static std::wstring force_name(Obj f) {const wchar_t *n=valid(f)?fn<const wchar_t *(__fastcall *)(Obj)>(GA(GA_230750))(f):nullptr;return n?n:L"";}
static Obj person_at(unsigned id) {return id && id<=6000?table(0x158,id,6000):nullptr;}
static bool alive(Obj p) {return valid(p) && p[0xE6]!=7 && p[0xE6]!=9;}
// 279DE0 with a draw so high (or low) that only its fixed answers are left: certain = yes whatever the day, never = no whatever the day.
static constexpr int kHighRoll=1000000;
static int judge(Obj target,Obj envoy,int roll) {return fn<int(__fastcall *)(Obj,Obj,int *)>(GA(GA_279DE0))(target,envoy,&roll);}
static bool never(Obj target,Obj envoy) {return judge(target,envoy,-kHighRoll)==0;}
static bool certain(Obj target,Obj envoy) {return judge(target,envoy,kHighRoll)==1;}
static bool today(Obj target,Obj envoy) {return judge(target,envoy,-1)==1;}   // -1 = the original's own draw of the day, as the dispatch takes it
struct Kin {Obj person;const wchar_t *relation;};
static std::vector<Kin> kin_of(Obj target,bool prisoner) {
    std::vector<Kin> out;
    const auto add=[&](Obj p,const wchar_t *relation){if(!alive(p) || p==target)return;for(const Kin &k:out)if(k.person==p)return;out.push_back({p,relation});};
    add(person_at(word(target,0xBA)),L"배필");
    add(person_at(word(target,0xBC)),L"의형제");
    GameList siblings;list_init(siblings,GA(GA_13466B0));
    fn<unsigned(__fastcall *)(Obj,GameList *)>(GA(GA_2B79A0))(target,&siblings);
    unsigned scanned=0;
    for(Link *link=list_first(siblings);link && scanned<64;link=link->next,++scanned)if(valid(link->value))add(person_at(word(link->value,0x10)),L"의형제");
    list_free(siblings);
    if(prisoner){add(person_at(word(target,0xB4)),L"부친");add(person_at(word(target,0xB6)),L"모친");}
    return out;
}
struct Facts {
    bool hopeless=false;             // decided, and nobody is heard
    Obj root=nullptr,target=nullptr,district=nullptr;int day=-1;
    bool decided=false;              // nothing is left to luck: never, or a relative of ours brings him in
    std::wstring text;
    std::vector<Obj> refused;        // envoys he never listens to while another may be heard
    std::vector<Obj> open;           // the others
};
// hireadv1218-15/21: what ties him to his side comes before the number. Only a spouse or sworn brother in his own force refuses whatever the
// loyalty (279DE0, San14Library recon/rules/w56.cpp); a child, a parent or one who adores his lord is held by loyalty alone and can be heard
// once it falls (user 2026-12-18 「자식이라고해서 배신안하는거 아니던데 충성도 100 밑으로 떨어뜨리면 되던데」). So those ties only open the words.
// None of the three loses loyalty by itself (the quarterly loss skips them) nor to 이간 (1EC080): the words say that much.
static std::wstring tie(Obj target,Obj his,Obj lord) {
    const std::wstring name=valid(lord) && lord!=target?person_name(lord):std::wstring();
    if(!name.empty()) {
        const unsigned id=word(target,0x10),lords=word(lord,0x10);
        if(word(target,0xB4)==lords || word(target,0xB6)==lords)return L"주군 "+name+L"의 자식이라 충성이 저절로 떨어지지 않고 이간도 통하지 않습니다.";
        if(word(lord,0xB4)==id || word(lord,0xB6)==id)return L"주군 "+name+L"의 어버이라 충성이 저절로 떨어지지 않고 이간도 통하지 않습니다.";
        if(fn<int(__fastcall *)(Obj,Obj)>(GA(GA_234880))(target,lord))return L"주군 "+recruit_advice::object(name)+L" 흠모하여 충성이 저절로 떨어지지 않고 이간도 통하지 않습니다.";
    }
    for(unsigned at:{0xB4u,0xB6u})if(Obj parent=person_at(word(target,at));alive(parent) && valid(his) && personnel_force(parent)==his && !person_name(parent).empty())
        return std::wstring(at==0xB4u?L"부친 ":L"모친 ")+recruit_advice::subject(person_name(parent))+L" "+force_name(his)+L" 세력에 있습니다.";
    return {};
}
// Why nobody is heard: fixed answers of 279DE0. What no loyalty changes comes first, then the loyalty he must fall to.
static std::wstring refusal(Obj target,Obj force,Obj ruler,const std::vector<Kin> &kin) {
    Obj his=personnel_force(target);
    // hireadv1218-22: one slot per officer, whatever set it (kin executed, our own officer banished or gone, an event); only the months left are
    // kept (+0x164, one less on the first turn of each month; 0 = never runs out). San14Library rules_people.md 4.
    if(word(target,0x162) && word(target,0x162)==word(ruler,0x10)) {
        const unsigned months=target[0x164];const std::wstring why=L"우리 군주를 섬기지 않겠다고 마음먹은 사람입니다. 가까운 이를 처형했거나 우리 곁을 떠난 탓일 것입니다. ";
        if(!months)return why+L"그 마음이 풀리기 전에는 오지 않습니다.";
        return why+(months==1?std::wstring(L"다음 달이면 마음이 풀릴 것입니다."):L"앞으로 "+std::to_wstring(months)+L"달은 오지 않을 것입니다.");
    }
    if(recruit_status(target,1) && valid(his) && fn<int(__fastcall *)(Obj)>(GA(GA_22C410))(his)>0)return L"한 세력의 군주입니다. 거점이 남아 있는 한 우리를 따르지 않습니다.";
    Obj lord=valid(his)?person_at(word(his,0x10)):nullptr;
    bool ours=false;   // a spouse or sworn brother with us: he comes as soon as the loyalty is under 100
    for(const Kin &k:kin)if(k.relation[0]!=L'부' && k.relation[0]!=L'모') {
        Obj where=personnel_force(k.person);const std::wstring name=person_name(k.person);
        if(valid(where) && where==force)ours=true;
        if(!valid(where) || where==force || force_name(where).empty())continue;
        if(k.person==lord && lord!=target)
            return k.relation[0]==L'배'?L"주군 "+name+L"의 배필입니다. 충성이 떨어져도 곁을 떠나지 않을 것입니다."
                                       :L"주군 "+recruit_advice::with(name,L"과",L"와")+L" 의형제로 맺어진 사람입니다. 충성이 떨어져도 저버리지 않을 것입니다.";
        return std::wstring(k.relation)+L" "+recruit_advice::subject(name)+L" "+force_name(where)+L" 세력에 있어 우리에게 오지 않습니다.";
    }
    if(!ours && fn<int(__fastcall *)(Obj,Obj)>(GA(GA_2343A0))(target,ruler))return L"우리 군주를 미워하는 사람입니다. 누구를 보내도 듣지 않습니다.";
    const int loyalty=target[0xE8],own=recruit_advice::loyalty_limit(static_cast<short>(word(target,0x16C))),limit=ours?99:(std::min)(own,99);
    if(loyalty<=limit)return L"지금은 누구를 보내도 움직이지 않을 사람입니다.";
    std::wstring why=tie(target,his,lord);const bool held=why.find(L"이간")!=std::wstring::npos;
    if(why.empty())why=!ours && own<=91?L"의리가 두터운 사람입니다.":L"아직 주군을 믿는 사람입니다.";
    return why+(held?L" 다른 일로 ":L" 충성이 ")+std::to_wstring(limit)+L" 이하로 떨어져야 말을 들을 것입니다. 지금은 "+std::to_wstring(loyalty)+L"입니다.";
}
static void look(Obj target,Obj district,Facts &f) {
    f=Facts{};f.root=world();f.target=target;f.district=district;f.day=game_day();
    Obj force=table(0xDF30,district[0x10],51),ruler=valid(force)?person_at(word(force,0x10)):nullptr;
    if(!valid(force) || !valid(ruler) || !GA(GA_279DE0))return;
    const std::vector<Kin> kin=kin_of(target,recruit_status(target,6));
    GameList list;list_init(list,GA(GA_13466B0));
    fn<unsigned(__fastcall *)(Obj,GameList *)>(GA(GA_6DCBB0))(district,&list);   // the officers 746F10 puts in the 실행무장 window
    std::vector<Obj> envoys;
    for(Link *link=list_first(list);link && envoys.size()<6000;link=link->next)if(recruit_person(link->value))envoys.push_back(link->value);
    list_free(list);
    std::vector<Obj> sure;
    for(Obj e:envoys) {
        if(never(target,e)){f.refused.push_back(e);continue;}
        f.open.push_back(e);if(certain(target,e))sure.push_back(e);
    }
    const bool hopeless=envoys.empty()?never(target,ruler):f.open.empty();
    if(hopeless){f.decided=f.hopeless=true;f.refused.clear();f.text=refusal(target,force,ruler,kin);return;}
    if(!sure.empty() || (envoys.empty() && certain(target,ruler))) {
        f.decided=true;
        const bool any=sure.size()==envoys.size();   // whoever goes
        for(int pass=0;pass<2 && f.text.empty();++pass)for(const Kin &k:kin) {
            const bool goes=std::find(sure.begin(),sure.end(),k.person)!=sure.end();
            if(personnel_force(k.person)!=force || (pass==0 && !goes))continue;
            const std::wstring who=person_name(k.person);if(who.empty())continue;
            f.text=goes && !any && f.open.size()==sure.size()?std::wstring(k.relation)+L" "+recruit_advice::subject(who)+L" 직접 가야만 옵니다. 다른 사람의 말은 듣지 않습니다.":
                   goes?std::wstring(k.relation)+L" "+recruit_advice::subject(who)+L" 우리 편에 있습니다. "+recruit_advice::object(who)+L" 보내시면 반드시 옵니다.":
                   any?std::wstring(k.relation)+L" "+recruit_advice::subject(who)+L" 우리 편에 있습니다. 누구를 보내셔도 반드시 옵니다.":std::wstring();
            if(!f.text.empty())break;
        }
        if(f.text.empty()) {
            std::vector<std::wstring> who;for(Obj e:sure)who.push_back(person_name(e));
            f.text=any || who.empty()?std::wstring(L"누구를 보내셔도 반드시 옵니다."):recruit_advice::object(recruit_advice::names(who,3))+L" 보내시면 반드시 옵니다.";
        }
        return;
    }
    f.text=L"발을 묶는 사정은 보이지 않습니다. 청해 볼 만합니다.";
    Obj his=personnel_force(target),lord=valid(his) && his!=force?person_at(word(his,0x10)):nullptr;
    if(valid(lord) && lord!=target && fn<int(__fastcall *)(Obj,Obj)>(GA(GA_234880))(target,lord))f.text=L"주군을 흠모하는 사람이나 발을 묶는 사정은 보이지 않습니다.";
    if(!f.refused.empty()) {
        std::vector<std::wstring> who;for(Obj e:f.refused)who.push_back(person_name(e));
        f.text+=L" 다만 "+recruit_advice::names(who,3)+L"의 말은 듣지 않을 것입니다.";
    }
}
// ---- the list ----
struct Page {Obj list=nullptr,page=nullptr;int tab=0;};
static Page page_of(Obj dialog) {
    Page p;p.list=pointer(dialog,0x180);if(!p.list)return p;
    Obj array=pointer(p.list,0x130);const int n=static_cast<int>(dword(p.list,0x20C));p.tab=static_cast<int>(dword(p.list,0x208));
    if(array && p.tab>=0 && p.tab<n)p.page=pointer(array,static_cast<unsigned>(p.tab)*8);
    return p;
}
// Officers behind a row index list of a page: +0x158 the marked rows, +0x168 the greyed ones (a click on those is refused by 8789A0).
static void rows_of(Obj page,unsigned at,std::vector<Obj> &out) {
    const unsigned *handle=*reinterpret_cast<unsigned **>(page+at);Obj heads=pointer(image,GA(GA_1B5F9F0)),rows=pointer(page,0x198);
    if(!handle || !heads || !rows || *handle>=dword(image,GA(GA_1B5FA20)))return;
    const int count=static_cast<int>(dword(page,0x1A0));unsigned guard=0;
    for(Obj node=pointer(heads,*handle*8);node && guard<6000;node=pointer(node,8),++guard) {
        const int i=*reinterpret_cast<int *>(node);if(i>=0 && i<count)out.push_back(pointer(rows,static_cast<unsigned>(i)*8));
    }
}
static bool has(const std::vector<Obj> &v,Obj p) {return std::find(v.begin(),v.end(),p)!=v.end();}
// The greyed rows of the window plus ours (the original's and 무장 찾기's stay), and no mark left on an officer crossed out.
static void cross_out(Obj dialog,const Page &p,const std::vector<Obj> &ours) {
    std::vector<Obj> grey;rows_of(p.page,0x168,grey);
    Obj rows=pointer(p.page,0x198);const int count=static_cast<int>(dword(p.page,0x1A0));
    bool missing=false;
    for(int i=0;rows && i<count;++i) {Obj o=pointer(rows,static_cast<unsigned>(i)*8);if(has(ours,o) && !has(grey,o)){missing=true;grey.push_back(o);}}
    if(missing) {
        GameList list;list_init(list,GA(GA_13466B0));for(Obj o:grey)list_add(list,o);
        Link *first=list_first(list);Obj none=nullptr;
        fn<void(__fastcall *)(Obj,Link **,Obj *)>(GA(GA_2EF250))(p.list,&first,&none);
        list_free(list);
    }
    std::vector<Obj> marked;rows_of(p.page,0x158,marked);
    bool drop=false;for(Obj o:marked)drop=drop || has(ours,o);
    if(drop) {
        GameList keep;list_init(keep,GA(GA_13466B0));for(Obj o:marked)if(!has(ours,o))list_add(keep,o);
        fn<void(__fastcall *)(Obj,GameList *)>(GA(GA_2F0A80))(dialog,&keep);
        list_free(keep);
    }
    if(missing || drop)log_event("recruit_advice_rows",static_cast<unsigned>(ours.size()),missing?1u:0u,drop?1u:0u);
}
// Design pixels (1920 x 1080) inside the window (measured on the user's picture 2026-12-18): the rows start 21 right and 110 below its corner,
// 48 a row; the mark column is 48 wide, the name column starts after it. 2D8BF0 squeezes the columns into 1464.
enum : int {kRowsX=21,kRowsY=110,kMark=48,kRowsW=1464,kRowsBottom=700};
// The free place right of the last column; a tab that fills the window leaves the strip under it, right of 결정 / 뒤로.
static void place(Obj dialog,const Page &p,float area[4]) {
    int x=0,y=0;layout_client::ui_position(dialog,&x,&y);
    int width=kMark;
    Obj tabs=pointer(p.list,0x150),columns=pointer(p.list,0x158);const int *ids=tabs?reinterpret_cast<const int *>(pointer(tabs,static_cast<unsigned>(p.tab)*24)):nullptr;
    if(!ids || !columns)width=kRowsW;
    else for(int i=0;i<64 && ids[i]>=0;++i)if(dword(columns,static_cast<unsigned>(ids[i])*0x60+0x5C))width+=static_cast<int>(dword(columns,static_cast<unsigned>(ids[i])*0x60+0x10));
    const int room=kRowsW-width-14;
    const float side[4]={static_cast<float>(x+kRowsX+width+14),static_cast<float>(y+kRowsY),static_cast<float>(room),static_cast<float>(kRowsBottom-kRowsY)},
                below[4]={1118,872,786,200};
    memcpy(area,room>=300?side:below,sizeof(side));
}
// ---- the spies ----
struct Spy {int step=0;bool finished=false,none=false;std::vector<Obj> removed;std::vector<std::wstring> winners;};
static std::map<unsigned,Spy> spies;static int spy_day=-1;static Obj spy_world;   // by target, of this day; not saved
static Spy &spy_of(unsigned target,int day) {
    if(spy_day!=day || spy_world!=world()){spies.clear();spy_day=day;spy_world=world();}
    return spies[target];
}
// The ruler's base pays, as for the adviser's other proposals (native_ambush.inl answer): its getter and its field must agree.
static int *purse(Obj force) {
    Obj ruler=valid(force)?person_at(word(force,0x10)):nullptr;const unsigned id=valid(ruler)?word(ruler,0xE2):0;
    Obj base=id?fn<Obj(__fastcall *)(Obj,unsigned)>(GA(GA_32E3B0))(world(),id):nullptr;
    if(!valid(base))return nullptr;
    const int gold=reinterpret_cast<int(__fastcall *)(Obj)>(pointer(pointer(base,0),0x90))(base);
    int *field=reinterpret_cast<int *>(base+0x34);return gold==*field?field:nullptr;
}
static void learn(const Facts &f,Spy &s,int step) {
    std::vector<recruit_advice::Envoy> envoys;
    for(Obj e:f.open)envoys.push_back({word(e,0x10),fn<int(__fastcall *)(Obj,int,int)>(GA(GA_231770))(e,4,0xFFF),today(f.target,e)});
    const recruit_advice::Result r=recruit_advice::eliminate(envoys,static_cast<uint32_t>(f.day),word(f.target,0x10),step);
    s.step=step;s.finished=r.finished;s.none=r.winners.empty();s.removed.clear();s.winners.clear();
    for(unsigned id:r.removed)if(Obj p=person_at(id))s.removed.push_back(p);
    if(r.finished)for(unsigned id:r.winners)s.winners.push_back(person_name(person_at(id)));
    log_event("recruit_advice_spy",static_cast<unsigned>(step),static_cast<unsigned>(r.removed.size())|(static_cast<unsigned>(envoys.size())<<16),
        static_cast<unsigned>(r.winners.size())|(r.finished?1u<<16:0u));
}
static std::wstring offer_text(const std::wstring &who,const Spy &s) {
    const std::wstring gold=std::to_wstring(recruit_advice::kCost[s.step]);
    if(!s.step)return L"세작을 보내 "+who+L"의 정보를 얻어 오겠습니다. 금 "+gold+L"을 주시면 헛걸음할 사람을 몇 명 가려내겠습니다.";
    const std::wstring told=L"세작이 돌아왔습니다. 어둡게 칠한 "+std::to_wstring(s.removed.size())+L"명은 가도 소용없습니다. ";
    return told+(s.step==1?L"금 "+gold+L"을 더 주시면 더 가려내겠습니다.":L"금 "+gold+L"을 더 주시면 누가 가야 하는지 밝혀내겠습니다.");
}
static std::wstring answer_text(const std::wstring &who,const Spy &s) {
    if(s.none)return L"설득할 만한 인재가 우리 진영에 없군요.";
    if(s.removed.empty())return L"누구를 보내셔도 오늘은 "+recruit_advice::subject(who)+L" 따를 것입니다.";
    return recruit_advice::object(recruit_advice::names(s.winners,5))+L" 보내시면 오늘 "+recruit_advice::subject(who)+L" 따를 것입니다.";
}
// ---- a window's frame ----
struct Seen {
    unsigned stage=0;Obj dialog=nullptr,target=nullptr;Facts facts;
    std::vector<uintptr_t> marks;
    std::wstring text,notice;uint32_t serial=0;bool declined=false;
};
static Seen seen;
static void say(const std::wstring &text) {if(seen.text!=text){seen.text=text;++seen.serial;}}
static void work(Obj dialog) {
    const auto *c=overlay();const LONG kind=stage;Obj layout=stage_layout,district=stage_district;
    if(!c || kind==kNone || !enabled || !valid(district) || !layout)return;
    const Page p=page_of(dialog);if(!p.page || !pointer(p.page,0x198))return;
    std::vector<Obj> marked;rows_of(p.page,0x158,marked);
    std::vector<uintptr_t> marks;for(Obj o:marked)marks.push_back(reinterpret_cast<uintptr_t>(o));
    const bool opened=seen.stage!=stage_serial || seen.dialog!=dialog;
    if(opened) {
        const uint32_t serial=seen.serial+1;seen=Seen{};seen.serial=serial;seen.stage=stage_serial;seen.dialog=dialog;seen.marks=marks;
        log_event("recruit_advice_open",static_cast<unsigned>(kind),static_cast<unsigned>(marks.size()),stage_many?1u:0u);
    }
    recruit_advice_bridge::View view={sizeof(view)};
    if(kind==kTargets) {
        if(seen.marks!=marks) {   // a click; a page change of the same marks is none
            const int row=static_cast<int>(dword(p.page,0x80)),count=static_cast<int>(dword(p.page,0x1A0));
            const uintptr_t last=row>=0 && row<count?reinterpret_cast<uintptr_t>(pointer(pointer(p.page,0x198),static_cast<unsigned>(row)*8)):0;
            Obj target=reinterpret_cast<Obj>(recruit_advice::clicked(seen.marks,marks,last));
            seen.marks=marks;
            if(target && recruit_person(target)) {
                look(target,district,seen.facts);seen.target=target;
                seen.text=seen.facts.text.empty()?L"":person_name(target)+L". "+seen.facts.text;++seen.serial;   // the same officer again: the words come again
                log_event("recruit_advice_target",word(target,0x10),seen.facts.decided?1u:0u,static_cast<unsigned>(seen.facts.refused.size())|(static_cast<unsigned>(seen.facts.open.size())<<16));
            } else if(!target && (marks.empty() || std::find(marks.begin(),marks.end(),reinterpret_cast<uintptr_t>(seen.target))==marks.end()))say(L"");
        }
    } else {
        Obj target=pointer(layout,0x188);
        if(stage_many || !recruit_person(target)){if(opened)c->hide();return;}
        if(opened || seen.target!=target || seen.facts.day!=game_day()){look(target,district,seen.facts);seen.target=target;seen.notice.clear();}
        const Facts &f=seen.facts;Spy &s=spy_of(word(target,0x10),f.day);const std::wstring who=person_name(target);
        Obj force=table(0xDF30,district[0x10],51);
        const int accuracy=valid(person_at(word(force,0x52)))?fn<int(__fastcall *)(Obj)>(GA(GA_26D150))(force):0;
        if(opened)log_event("recruit_advice_envoys",word(target,0x10),static_cast<unsigned>(accuracy)|(f.decided?0x100u:0u)|(static_cast<unsigned>(s.step)<<12),
            static_cast<unsigned>(f.refused.size())|(static_cast<unsigned>(f.open.size())<<16));
        bool ask=recruit_advice::offers(1,accuracy,f.decided || f.open.empty(),seen.declined,s.finished);
        const unsigned pressed=ask?c->take(seen.serial):0;
        if(pressed==2) {
            seen.declined=true;ask=false;seen.notice=L"알겠습니다. 이 창을 다시 여시면 또 아뢰겠습니다.";log_event("recruit_advice_declined",word(target,0x10),static_cast<unsigned>(s.step),0);
        } else if(pressed==1) {
            const int cost=recruit_advice::kCost[s.step];int *gold=purse(force);
            if(!gold)seen.notice=L"군주께서 머무실 거점의 금을 셈하지 못했습니다. 이번에는 미루겠습니다.";
            else if(*gold<cost)seen.notice=L"군주 거점의 금이 "+std::to_wstring(cost)+L"에 못 미칩니다. 금이 모이면 다시 아뢰겠습니다.";
            else {*gold-=cost;seen.notice.clear();learn(f,s,s.step+1);}
            if(!seen.notice.empty()){seen.declined=true;log_event("recruit_advice_unpaid",static_cast<unsigned>(cost),gold?static_cast<unsigned>(*gold):0u,0);}
            ask=recruit_advice::offers(1,accuracy,f.decided,seen.declined,s.finished);
        }
        std::vector<Obj> ours=f.refused;ours.insert(ours.end(),s.removed.begin(),s.removed.end());
        if(!ours.empty())cross_out(dialog,p,ours);   // greyed by the list itself is enough (user 2026-12-18: no red lines)
        // hireadv1218-16 (user 「실행무장창인데도 세작이 안뜨고 조언을하고있어」): why no spies are offered comes first.
        say(!seen.notice.empty()?seen.notice:f.decided?(f.hopeless?L"세작을 보내도 소용없습니다. ":L"세작을 쓸 일도 없습니다. ")+f.text:s.finished?answer_text(who,s):ask?offer_text(who,s):
            // hireadv1218-17: an adviser who is never wrong sells nothing, but a missing head looked like a broken window.
            accuracy>=100?std::wstring(L"제 판단은 어긋나지 않으니 세작은 필요 없습니다. 군사추천에 표시된 사람을 보내십시오. 표시가 없으면 오늘은 보낼 사람이 없습니다."):std::wstring());
        view.buttons=ask;
        if(seen.text.empty()){c->hide();return;}
    }
    place(dialog,p,view.area);
    view.text=seen.text.c_str();view.serial=seen.serial;
    c->show(&view);
}
static void __cdecl frame(Obj dialog) { COST_SCOPE("recruit_advice:frame");
    if(stage==kNone || !dialog || pointer(dialog,0)!=image+GA(GA_13AF608))return;
    if(!(dword(dialog,0x40)&0x20)){if(const auto *c=overlay())c->hide();return;}   // 8637F0 began to close it
    try {work(dialog);} catch(...) {}   // out of memory: no words this frame
}
static void closed() {if(stage!=kNone)if(const auto *c=overlay())c->hide();}
#ifdef SPLIT_PACKAGE
static void bind() {services::FnCell<recruit_advice_bridge::Frame> cell{"recruit_advice.frame"};cell=&frame;}
#endif
}
