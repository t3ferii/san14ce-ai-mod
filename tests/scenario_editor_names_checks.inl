// edui1228-13 (user 2026-12-28 「이름 수정은 자유로워야해 직관적이고 (무장이나 성이름처럼 또 못고치면 안돼 화병나)」): every name a player can write, written again and again through the
// screen: written, written over, 저장 with the real file code, opened again as a new game does it, written once more, 되돌리기, the first name again. h.exe <fonts> <png> names <0 small | 1 large>
//   ends: the longest name and one letter more, an empty box, blanks only, blanks around it, Esc.   A mock check without the game, not an in-game check.
// Included after scenario_editor_storage_checks.inl (its made-up original scenario and its folder beside the exe).
namespace names {
using namespace screen;
static unsigned bad,done;static ULONGLONG now_;static const char *part="";static std::string who_;static Obj file_image;
static void wrong(const std::string &what,const std::wstring &got={}) {++bad;printf("MISS names %dx%d %s, %s: %s [%s] | %s\n",W,H,who_.c_str(),part,what.c_str(),storage::plain(got).c_str(),storage::plain(session::message).c_str());}
static void step() {settle(now_+=10000);}
static void press(unsigned id,unsigned arg) {if(!click(id,arg,now_+=10000))wrong("nothing to press "+std::to_string(id)+"/"+std::to_string(arg));}
static bool press_plate(unsigned pl,unsigned arg) {   // the name over the plate on the map, not the one of the card
    for(const map_draw::ChipRect &r:map_draw::chip_rects)if(r.key==(PlName|pl) && r.hots)for(const HotRect &t:*r.hots)if(t.id==HName && t.arg==arg) {
        const POINT at{r.x+(t.x0+t.x1)/2,r.y+(t.y0+t.y1)/2};const Hit h=hit_test(at,RECT{0,0,W,H});if(h.id!=HName || h.arg!=arg)return false;
        mouse(WM_MOUSEMOVE,at);mouse(WM_LBUTTONDOWN,at);edit_frame(now_+=10000);mouse(WM_LBUTTONUP,at);step();return true;}
    return false;
}
static void pick(unsigned list,int value) {
    const std::vector<int> &v=row_values[list];size_t i=0;while(i<v.size() && v[i]!=value)++i;if(i==v.size()) {wrong("a row of list "+std::to_string(list)+" for "+std::to_string(value));return;}
    reveal[list]=value;++rev;step();press(HRow,(list<<16)|static_cast<unsigned>(i));
}
static void letters(const std::wstring &t) {for(const wchar_t c:t)push(EvChar,static_cast<unsigned>(c));step();}
static void wipe_box() {while(!m.text.empty()) {const size_t n=m.text.size();m.caret=n;push(EvKey,VK_BACK);step();if(m.text.size()>=n) {wrong("Backspace takes a letter",m.text);m.text.clear();m.caret=0;}}}
static void enter() {push(EvNameCommit,VK_RETURN);InterlockedExchange(&text_focus,0);step();}
static void leave() {push(EvNameCancel);InterlockedExchange(&text_focus,0);step();}
enum Empty {Stays,FirstAgain,Taken};   // what an empty box does: the name stays, the first name comes back, or it is empty (이름 and 자 of an officer)
struct Name {
    std::string what;unsigned field,list,about,most;Empty empty;std::function<std::wstring()> read;std::vector<std::pair<const char *,std::function<bool()>>> ways;   // each opens its page and presses the box
    std::wstring first,last;bool ours=false;   // ours: made in the editor, no original to go back to
};
static std::vector<Name> all;
static bool box(Name &n,const std::pair<const char *,std::function<bool()>> &way) {
    who_=n.what+", "+way.first;if(m.text_field)leave();
    if(!way.second()) {wrong("the box is not there");return false;}
    if(m.text_field!=n.field || (n.field==TfText && m.text_list!=n.list) || m.text_about!=n.about || !text_focus) {wrong("the box does not open for it (field "+std::to_string(m.text_field)+", about "+std::to_string(m.text_about)+")");leave();return false;}
    if(m.text!=n.read())wrong("the box starts with another name",m.text);
    return true;
}
static void write(Name &n,size_t way,const std::wstring &t) {
    if(!box(n,n.ways[way%n.ways.size()]))return;
    wipe_box();letters(t);enter();++done;if(m.text_field)wrong("Enter ends it");if(n.read()!=t)wrong("the name that was written, "+storage::plain(t),n.read());else n.last=t;
}
static std::wstring word(unsigned round,unsigned most) {static const wchar_t *const w[]={L"가나다라마바사아",L"한밭골솔숲강물",L"달빛누리샘터길",L"새벽별구름산내"};return std::wstring(w[round%4]).substr(0,std::max(1u,std::min(most,2+round%2)));}
// ---- 저장 and the next start: the file on the disk is all that is left
static void save_and_open() {
    who_="all";step();image=file_image;storage::restart();save_scenario(false);const bool said=storage::claims();const std::wstring words=session::message,file=session::file;std::string text;sedit::Scenario s;unsigned skipped=0;
    const bool read=!file.empty() && read_file(share_folder()+L"\\"+file,text) && sedit::parse_scenario(text,s,&skipped);image=nullptr;
    if(!said || !read || skipped) {wrong("저장 and the file",words);return;}
    const presses::SessionKept kept=presses::keep_session();
    const size_t lines=s.edits.ops.size();storage::into_the_world(s.edits);presses::put_session(kept);
    edit::reset_current(1);edit::current=s.edits;edit::current.base=1;edit::current.file=file;edit::entry_file=file;sedit::learn_extras(edit::current.ops);
    m=Model();for(auto &v:search)v.clear();panel::reset();new_ui=true;refresh_owners();refresh_links();refresh_colors();++people_epoch;++rev;set_tab(TabBase);step();
    printf("  %s: %zu lines in the file, %zu bytes\n",part,lines,text.size());
    for(Name &n:all) {who_=n.what;if(n.read()!=n.last)wrong("after it was opened again it is not "+storage::plain(n.last),n.read());}
}
static void run() {
    using namespace sedit;now_=200000;
    if(!storage::own_place()) {printf("MISS names: this is no place for the check\n");++total_misses;return;}
    if(!sedit::treasure_at(game_world(),sedit::MaxTreasure))fake.make(sedit::off::TreasureTable,sedit::MaxTreasure,0x80);   // the mock world has no spare treasure; the original keeps 152..201 empty. Before remember(): what it puts back has to have it
    presses::remember();storage::wipe();storage::original();round_trip::start((storage::home()/L"stress_original").wstring());file_image=image;
    if(uint8_t *f=image?image+GA(GA_30E0B0):nullptr)if(GA(GA_30E0B0) && VirtualAlloc(reinterpret_cast<void *>(reinterpret_cast<uintptr_t>(f)&~uintptr_t{0xFFF}),0x2000,MEM_COMMIT,PAGE_EXECUTE_READWRITE)) {f[0]=0x31;f[1]=0xC0;f[2]=0xC3;}   // the 열전 저장 asks the game for: none here (xor eax,eax / ret)
    image=nullptr;storage::restart();origin::take(game_world());
    session::file.clear();session::base=1;session::blocked=false;session::name_edited=session::intro_edited=false;fixdefs::start_forms(game_world());
    const auto w=[] {return game_world();};
    // ---- what is made first: an officer, a trait, a tactic, a 국호, through the pages
    part="making";who_="new things";
    m.people_all=true;m.person=-1;step();const unsigned made_id=free_new_person(w());press(HAct,ActPeopleAll);press(HAct,ActNewPerson);pick(LCopyPick,27);press(HAct,ActMakePerson);if(!person_num(w(),made_id))wrong("a new officer");
    set_tab(TabTrait);m.trait=0;step();const unsigned trait=free_new_trait(w());press(HAct,ActNewTrait);pick(LCopyPick,5);if(m.trait!=trait)wrong("a new trait");
    set_tab(TabTactic);m.tactic=0;step();const unsigned tactic=free_tactic(w());press(HAct,ActNewTactic);pick(LCopyPick,8);if(m.tactic!=tactic)wrong("a new tactic");
    set_tab(TabForce);m.force_mode=FmKingdoms;m.force_back=FmList;step();press(HAct,ActKingdomNew);const unsigned kingdom=m.kingdom;if(!kingdom)wrong("a new 국호");
    // ---- the names and every way to their boxes
    const auto hit=[](unsigned field,unsigned list) {POINT at{};if(!find_hot(HName,(field<<8)|list,at))return false;return click(HName,(field<<8)|list,now_+=10000);};
    const auto person=[&](const char *what,unsigned id,unsigned kind,unsigned most) {
        Name n{what,TfText,kind,about_of(AbPerson,id),most,kind==TextSurname?Stays:Taken,[=] {return person_text(person_num(game_world(),id),kind);},{},L"",L""};
        n.ways.push_back({"card",[=] {set_tab(TabBase);m.people_all=true;m.person=static_cast<int>(id);m.page=0;++rev;step();return hit(TfText,kind);}});
        n.ways.push_back({"last page of the card",[=] {set_tab(TabBase);m.people_all=true;m.person=static_cast<int>(id);m.page=5;++rev;step();return hit(TfText,kind);}});
        n.ways.push_back({"집중 편집",[=] {set_tab(TabBase);if(!m.table)press(HAct,ActTable);if(POINT f{};find_hot(HAct,ActTableAllFilters,f))press(HAct,ActTableAllFilters);search[LTable].clear();reveal[LTable]=static_cast<int>(id);++rev;step();press(HCell,(id<<8)|CeName);const bool ok=hit(TfText,kind);return ok;}});
        all.push_back(n);
    };
    person("original officer, 성",21,TextSurname,6);person("original officer, 이름",21,TextGiven,6);person("original officer, 자",21,TextStyle,2);
    person("new officer, 성",made_id,TextSurname,6);person("new officer, 이름",made_id,TextGiven,6);person("new officer, 자",made_id,TextStyle,2);
    {   // the ruler's name on the page of his force
        const unsigned id=ruler_of(w(),2);person("ruler, 성",id,TextSurname,6);all.back().ways.push_back({"세력",[=] {set_tab(TabForce);m.force_mode=FmList;m.force_a=2;m.force_open=true;++rev;step();return hit(TfText,TextSurname);}});
    }
    const auto place=[&](const char *what,unsigned a) {
        Name n{what,TfPlace,0,about_of(AbArea,a),static_cast<unsigned>(place_name_limit(a)),Stays,[=] {return place_shown_name(game_world(),a);},{},L"",L""};
        const auto open=[=] {set_tab(TabBase);const unsigned b=area_place_base(game_world(),a);choose_place(b?b:PlaceTown|a);look(centre[a],46);++rev;step();step();};
        n.ways.push_back({"card",[=] {open();for(const HotRect &r:hots)if(r.id==HName && r.arg==(static_cast<unsigned>(TfPlace)<<8)) {const POINT at{pix_x+(r.x0+r.x1)/2,pix_y+(r.y0+r.y1)/2};mouse(WM_MOUSEMOVE,at);mouse(WM_LBUTTONDOWN,at);edit_frame(now_+=10000);mouse(WM_LBUTTONUP,at);step();return true;}return false;}});
        n.ways.push_back({"map",[=] {open();const unsigned b=area_place_base(game_world(),a);return press_plate(b?b:PlaceTown|a,static_cast<unsigned>(TfPlace)<<8);}});
        n.ways.push_back({"영역",[=] {set_tab(TabArea);choose_area(a);look(centre[a],46);++rev;step();return hit(TfPlace,0);}});
        n.ways.push_back({"집중 편집",[=] {set_tab(TabBase);if(!m.table)press(HAct,ActTable);press(HAct,ActKindPlaces);reveal[LTable]=static_cast<int>(a);++rev;step();press(HCell,(a<<8)|PcName);return m.text_field==TfPlace;}});
        all.push_back(n);
    };
    unsigned at[4]={};for(unsigned a=1;a<=Places;++a) {const unsigned k=area_kind_now(w(),a),i=k==TerrainCity?0:k==TerrainGate?1:k==TerrainTown?2:3;if(k && !at[i])at[i]=a;}
    place("city",at[0]);place("gate",at[1]);place("town",at[2]);place("port",at[3]);
    const auto page=[&](const char *what,unsigned field,unsigned list,unsigned about,unsigned most,Empty empty,std::function<std::wstring()> read,std::function<void()> open) {
        Name n{what,field,list,about,most,empty,std::move(read),{},L"",L""};n.ways.push_back({"page",[=] {open();++rev;step();return hit(field,list);}});all.push_back(n);};
    page("new 국호",TfText,TextKingdomName,about_of(AbKingdom,kingdom),3,Stays,[=] {return kingdom_name(game_world(),kingdom);},[=] {set_tab(TabForce);m.force_mode=FmKingdoms;m.kingdom=kingdom;});
    for(const unsigned id:{trait,7u}) {
        page(id==trait?"new trait":"original trait",TfTrait,0,about_of(AbTrait,id),5,Stays,[=] {return trait_name(game_world(),id);},[=] {set_tab(TabTrait);m.trait=id;m.full_page=false;});
        all.back().ways.push_back({"집중 편집",[=] {set_tab(TabBase);if(!m.table)press(HAct,ActTable);press(HAct,ActKindTraits);reveal[LTable]=static_cast<int>(id);++rev;step();press(HCell,(id<<8)|ThName);return hit(TfTrait,0);}});
    }
    for(const unsigned id:{tactic,9u}) {
        page(id==tactic?"new tactic":"original tactic",TfText,TextTacticName,about_of(AbTactic,id),4,Stays,[=] {return tactic_name(game_world(),id);},[=] {set_tab(TabTactic);m.tactic=id;m.full_page=false;});
        all.back().ways.push_back({"집중 편집",[=] {set_tab(TabBase);if(!m.table)press(HAct,ActTable);press(HAct,ActKindTactics);reveal[LTable]=static_cast<int>(id);++rev;step();press(HCell,(id<<8)|ThName);return hit(TfText,TextTacticName);}});
    }
    for(const unsigned id:{12u,16u})for(const unsigned kind:{static_cast<unsigned>(TextShipName),static_cast<unsigned>(TextShipShort)})
        page(id==12?kind==TextShipName?"original ship":"original ship, short":kind==TextShipName?"new ship":"new ship, short",TfText,kind,about_of(AbFormation,id),kind==TextShipName?6:2,FirstAgain,[=] {return ship_words(game_world(),id,kind);},[=] {set_tab(TabFormation);m.formation=id;});
    page("treasure",TfTreasure,0,about_of(AbTreasure,4),6,Stays,[=] {return treasure_name(game_world(),4);},[=] {set_tab(TabTreasure);m.treasure=4;});
    for(Name &n:all) {n.ours=n.what.compare(0,4,"new ")==0 && n.what.compare(0,8,"new ship")!=0;n.first=n.last=n.read();who_=n.what;if(n.first.empty() && n.empty!=Taken)wrong("it has a name");}
    // ---- every way: written, written over, back twice
    part="every way";
    for(Name &n:all)for(size_t k=0;k<n.ways.size();++k) {
        const size_t steps=edit::undo.size();write(n,k,word(static_cast<unsigned>(k),n.most));write(n,k,word(static_cast<unsigned>(k)+1,n.most));
        if(edit::undo.size()!=steps+2)wrong("two names are two steps, not "+std::to_string(static_cast<long long>(edit::undo.size())-static_cast<long long>(steps)));
        if(edit::undo.size()>steps)undo_last();step();if(n.read()!=word(static_cast<unsigned>(k),n.most))wrong("one 되돌리기: the name before",n.read());
        while(edit::undo.size()>steps)undo_last();step();if(n.read()!=n.first)wrong("되돌리기: the first name",n.read());n.last=n.read();
    }
    // ---- the ends
    part="ends";
    for(Name &n:all) {
        const size_t steps=edit::undo.size();const auto undone=[&] {while(edit::undo.size()>steps)undo_last();step();if(n.read()!=n.first)wrong("back after the end",n.read());};
        const std::wstring full=std::wstring(L"가나다라마바사아자차").substr(0,n.most);if(box(n,n.ways[0])) {wipe_box();letters(full+L"끝");if(m.text!=full)wrong("the longest name in the box",m.text);enter();if(n.read()!=full)wrong("the longest name",n.read());}undone();
        for(const wchar_t *t:{L"",L"  "})if(box(n,n.ways[0])) {
            wipe_box();letters(t);session::message.clear();enter();const std::wstring want=n.empty==Taken?L"":n.first;if(n.read()!=want)wrong(*t?"blanks only":"an empty box",n.read());
            if(n.empty==Stays && session::message.empty())wrong(*t?"blanks only: not a word why the name stays":"an empty box: not a word why the name stays");undone();}
        if(n.most>2 && box(n,n.ways[0])) {wipe_box();letters(L" 나 ");enter();if(n.read()!=L"나")wrong("blanks around it",n.read());undone();}
        if(box(n,n.ways[0])) {wipe_box();letters(L"다");leave();if(n.read()!=n.first || edit::undo.size()!=steps)wrong("Esc: the name stays",n.read());}undone();
    }
    // ---- 저장, open again, once more; three times, by another way each time
    for(unsigned round=0;round<3;++round) {
        static const char *const said[]={"first file","second file","third file"};part=said[round];
        for(Name &n:all)write(n,round,word(round+2,n.most));
        save_and_open();
        for(Name &n:all) {const std::wstring held=n.last;const size_t steps=edit::undo.size();write(n,round+1,word(round,n.most));while(edit::undo.size()>steps)undo_last();step();if(n.read()!=held)wrong("되돌리기 after it was opened again",n.read());n.last=n.read();}
    }
    part="longest in the file";for(Name &n:all)write(n,0,std::wstring(L"하파타카차자아사").substr(0,n.most));save_and_open();
    part="the first names written again";for(Name &n:all)if(!n.first.empty())write(n,1,n.first);else {if(box(n,n.ways[0])) {wipe_box();enter();if(!n.read().empty())wrong("empty again",n.read());n.last=n.read();}}
    save_and_open();for(Name &n:all) {who_=n.what;if(n.read()!=n.first)wrong("the first name",n.read());}
    // ---- 「고친 곳」 after it was opened again: the first name is there to read, and one press brings it back
    part="원본 값으로";for(Name &n:all)write(n,0,word(3,n.most));save_and_open();
    const auto line=[&](const Name &n,Change &out) {
        const unsigned id=n.about&0xFFFFFFu;const OpKind k=n.field==TfPlace?OpKind::PlaceName:n.field==TfTrait?OpKind::TraitName:n.field==TfTreasure?OpKind::TreasureName:OpKind::Text;
        for(const Change &c:changes(w()))if(c.kind==k && c.a==id && (k!=OpKind::Text || c.b==n.list)) {out=c;return true;}return false;};
    const auto lines=[&] {   // every name that is not the first one has a line that says so; one that is has none
        for(const Name &n:all) {who_=n.what;Change c{};const bool there=line(n,c);if(there!=(n.ours || n.read()!=n.first)) {wrong(there?"a line for a name that is the first one":"no line for a changed name",n.read());continue;}
            if(there && c.back==n.ours)wrong(n.ours?"a way back for a new thing":"no way back");if(there && !n.ours && c.was!=(n.first.empty()?std::wstring(L"없음"):n.first))wrong("the first name in the line",c.was);if(there && c.now!=n.read())wrong("the name now in the line",c.now);}};
    lines();
    const auto show=[&] {set_tab(TabChanges);++rev;step();step();};
    for(Name &n:all)if(!n.ours) {   // one at a time, with the button of the page
        who_=n.what;show();Change c{};if(!line(n,c))continue;const size_t steps=edit::undo.size();m.c_sel=change_key(c);++rev;step();press(HAct,ActChangeBack);if(n.read()!=n.first)wrong("back to the first name",n.read());
        if(edit::undo.size()!=steps+1)wrong("one step");undo_last();step();if(n.read()!=n.last)wrong("되돌리기 of it",n.read());}
    show();{const size_t steps=edit::undo.size();who_="all";press(HAct,ActChangeRedo);for(Name &n:all) {who_=n.what;if(n.read()!=(n.ours?n.last:n.first))wrong("all back at once",n.read());}lines();
        undo_last();step();who_="all";if(edit::undo.size()!=steps)wrong("one 되돌리기 for all");for(Name &n:all) {who_=n.what;if(n.read()!=n.last)wrong("되돌리기 of all",n.read());}lines();
        show();press(HAct,ActChangeRedo);for(Name &n:all)n.last=n.read();save_and_open();lines();}
    part="written after 원본 값으로";for(Name &n:all)write(n,1,word(1,n.most));lines();
    // ---- what was made in the editor has no first name: no line of 「고친 곳」 offers a way back, and 원본 값으로 for all leaves its name (edui1228-13: an empty place of the original has a name
    // of its own, 「국호」, and a new 국호 went back to that). With a new policy, treasure and formation beside the officer, the 국호, the trait and the tactic above.
    {part="made in the editor";who_="new things";
     set_tab(TabForce);m.force_mode=FmList;step();const unsigned policy=free_policy(w(),edit::current.ops);new_policy();step();if(!policy || m.policy!=policy)wrong("a new policy");
     set_tab(TabTreasure);m.treasure=0;step();const unsigned treasure=free_treasure_slot(w());press(HAct,ActTreasureNew);if(!treasure || m.treasure!=treasure)wrong("a new treasure");rename_treasure(treasure,L"새명품");step();
     set_tab(TabFormation);m.formation=1;step();const unsigned form=free_form();new_form();step();if(!form || m.formation!=form)wrong("a new formation");
     struct Made {const char *what;OpKind kind;unsigned a,b;std::function<std::wstring()> read;};
     const Made made[]={{"officer",OpKind::Text,made_id,TextGiven,[&] {return person_text(person_num(w(),made_id),TextGiven);}},{"국호",OpKind::Text,kingdom,TextKingdomName,[&] {return kingdom_name(w(),kingdom);}},
         {"trait",OpKind::TraitName,trait,0,[&] {return trait_name(w(),trait);}},{"tactic",OpKind::Text,tactic,TextTacticName,[&] {return tactic_name(w(),tactic);}},
         {"policy",OpKind::Text,policy,TextPolicyName,[&] {return wide_units(policy_at(w(),policy)+PolicyName,PolicyNameChars);}},{"treasure",OpKind::TreasureName,treasure,0,[&] {return treasure_name(w(),treasure);}},
         {"formation",OpKind::Text,form,TextShipName,[&] {return ship_words(w(),form,TextShipName);}}};
     const size_t many=sizeof(made)/sizeof(made[0]);std::vector<std::wstring> names;for(const Made &x:made) {who_=x.what;names.push_back(x.read());if(names.back().empty())wrong("it has a name");}
     const auto ways=[&](const char *when) {for(const Made &x:made) {who_=x.what;bool there=false;for(const Change &c:changes(w()))if(c.kind==x.kind && c.a==x.a && (x.kind!=OpKind::Text || c.b==x.b)) {there=true;if(c.back)wrong(std::string("a way back, ")+when,c.was);}
         if(!there)wrong(std::string("no line, ")+when);}};
     const auto same=[&](const char *when) {for(size_t i=0;i<many;++i) {who_=made[i].what;if(made[i].read()!=names[i])wrong(std::string("another name, ")+when,made[i].read());}};
     ways("just made");for(Name &n:all)n.last=n.read();save_and_open();same("opened again");ways("opened again");
     show();press(HAct,ActChangeRedo);same("after 원본 값으로 for all");
     printf("  made in the editor: %zu kinds\n",many);}
    presses::put_back();image=file_image;storage::wipe();image=nullptr;printf("  names: %zu names, %u written, %u bad\n",all.size(),done,bad);total_misses+=bad;
}
}
