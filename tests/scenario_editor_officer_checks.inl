// The officer's card, the list of all officers and going back (edui1227-1): the two pictures that are dragged, 세력 and 성 from the top of the card, 찾기 that looks through everybody.
// Included in namespace screen of scenario_editor_panel_harness.cpp after scenario_editor_card_checks.inl.
static bool drag_hot(unsigned id,unsigned arg,double dx,double dy,ULONGLONG &now,const std::wstring *dir=nullptr,const wchar_t *name=nullptr) {   // dx, dy: how far, in the design's units
    POINT p{};if(!find_hot(id,arg,p)) {miss("nothing to drag",static_cast<long long>(id)<<16|arg);return false;}
    const double k=static_cast<double>(H)/1080;const POINT to{p.x+static_cast<LONG>(dx*k),p.y+static_cast<LONG>(dy*k)};
    mouse(WM_MOUSEMOVE,p);const int key=harness_key;harness_key=VK_LBUTTON;mouse(WM_LBUTTONDOWN,p);edit_frame(now);mouse(WM_MOUSEMOVE,POINT{(p.x+to.x)/2,(p.y+to.y)/2});edit_frame(now+=20);mouse(WM_MOUSEMOVE,to);edit_frame(now+=20);settle(now+=20);if(dir)shot(*dir,name);
    harness_key=key;mouse(WM_LBUTTONUP,to);settle(now+=10000);return true;
}
static void officer_checks(const std::wstring &dir,ULONGLONG &now) {
    const sedit::World w=game_world();const size_t steps=edit::undo.size();unsigned who=0,ruler=0;
    sedit::each_person(w,[&](unsigned n,uint8_t *p) {const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(!who && st==sedit::StPlain && place_of(w,p)==5)who=n;if(!ruler && st==sedit::StRuler)ruler=n;});
    if(!who || !ruler) {miss("an officer of city 5",who);return;}uint8_t *p=sedit::person_num(w,who);
    const auto undone=[&](const char *what) {if(edit::undo.size()!=steps+1)miss(what,static_cast<long long>(edit::undo.size()-steps));while(edit::undo.size()>steps)undo_last();settle(now+=10000);};
    go_home();m.home=false;++rev;settle(now+=10000);look(centre[5],46);click_map(centre[5],now+=10000);if(m.base_detail!=5)miss("the city opens",m.base_detail);
    open_person(who);++rev;settle(now+=10000);if(m.page!=CardMain)miss("능력 is open first",m.page);
    // 능력 as a pentagon: one corner out and in, one 되돌리기, the others stay
    {const std::vector<uint8_t> was(p,p+0x170);const auto stat=[&](unsigned k) {return sedit::read_person_field(p,*sedit::person_field(sedit::FieldStat+k));};
     const unsigned v=stat(0);const int up=v<70?-20:20;drag_hot(HPenta,0,0,up,now,&dir,L"120_penta");if((up<0)!=(stat(0)>v) || stat(0)==v)miss("the corner follows the hand",stat(0));
     for(unsigned k=1;k<5;++k)if(stat(k)!=was[0xEC+k])miss("the other corners stay",k);undone("a drag is one 되돌리기");if(memcmp(was.data(),p,was.size()))miss("and undone");
     drag_hot(HPenta,2,0,900,now);if(stat(2)<1)miss("never below 1",stat(2));while(edit::undo.size()>steps)undo_last();settle(now+=10000);}
    // edui1227-33 「120이 상한처럼 보이면 안돼」: the edge is 200, a corner goes there, a number too; with that part of the mod off it stops at 120 and says why
    {const auto stat=[&](unsigned k) {return sedit::read_person_field(p,*sedit::person_field(sedit::FieldStat+k));};const auto typed=[&](const wchar_t *t) {click(HName,(static_cast<unsigned>(TfNum)<<24)|(sedit::FieldStat+1),now+=10000);m.text.clear();m.caret=0;for(const wchar_t *c=t;*c;++c)push(EvChar,static_cast<unsigned>(*c));push(EvNameCommit,VK_RETURN);settle(now+=10000);};
     const auto told=[&] {return session::message.find(L"능력치는 200까지")!=std::wstring::npos;};
     drag_hot(HPenta,0,0,-900,now);if(stat(0)!=200)miss("a corner goes to 200",stat(0));typed(L"200");if(stat(1)!=200 || told())miss("200 typed",stat(1));shot(dir,L"122_stats_200");while(edit::undo.size()>steps)undo_last();settle(now+=10000);
     sedit::live_stat_cap()=sedit::StatCapBase;++rev;settle(now+=10000);session::message.clear();typed(L"150");if(stat(1)!=sedit::StatCapBase || !told())miss("why it stops",stat(1));while(edit::undo.size()>steps)undo_last();session::message.clear();settle(now+=10000);
     drag_hot(HPenta,0,0,-900,now);if(stat(0)!=sedit::StatCapBase || !told())miss("the corner stops there and says why",stat(0));while(edit::undo.size()>steps)undo_last();sedit::live_stat_cap()=sedit::StatCapWide;++rev;settle(now+=10000);}
    // the years
    click(HPage,0,now+=10000);
    {const auto year=[&](unsigned k) {return static_cast<int>(sedit::read_person_field(p,*sedit::person_field(sedit::FieldYear+k)));};const int born=year(1),out=year(0),gone=year(2);
     drag_hot(HYear,sedit::FieldYear+2,-30,0,now,&dir,L"121_years");if(year(2)>=gone || year(1)!=born || year(0)!=out)miss("졸년 follows the hand",year(2));undone("the year is one 되돌리기");if(year(2)!=gone)miss("the year undone",year(2));}
    // 세력 and 성 at the top of the card
    {const unsigned mine=sedit::person_force_of(w,p);unsigned other=0;click(HAct,ActCardForce,now+=10000);shot(dir,L"122_card_force");for(const int f:row_values[LCardForce])if(f && static_cast<unsigned>(f)!=mine && !other)other=static_cast<unsigned>(f);
     if(!other)miss("another force to join");else {size_t i=0;while(row_values[LCardForce][i]!=static_cast<int>(other))++i;click(HRow,(LCardForce<<16)|static_cast<unsigned>(i),now+=10000);
        if(sedit::person_force_of(w,p)!=other || sedit::base_force(w,place_of(w,p))!=other || m.card_pick)miss("he joins it and lives in its city",sedit::person_force_of(w,p));undone("joining is one 되돌리기");}
     click(HAct,ActCardForce,now+=10000);{size_t i=0;while(i<row_values[LCardForce].size() && row_values[LCardForce][i])++i;click(HRow,(LCardForce<<16)|static_cast<unsigned>(i),now+=10000);}if(sedit::field<uint8_t>(p,sedit::off::PersonStatus)!=sedit::StFree)miss("재야",sedit::field<uint8_t>(p,sedit::off::PersonStatus));undone("재야 is one 되돌리기");
     click(HAct,ActCardBase,now+=10000);if(!m.dest)miss("성 opens the bases");shot(dir,L"123_card_base");push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.dest || m.person!=static_cast<int>(who))miss("Esc closes the list, not the card",m.person);
     open_person(ruler);++rev;settle(now+=10000);POINT at{};if(find_hot(HAct,ActCardForce,at))miss("a ruler cannot change his force");open_person(who);++rev;settle(now+=10000);}
    // going back: city -> officer -> all officers -> trait and back again, each where it was
    go_home();m.home=false;++rev;settle(now+=10000);click_map(centre[5],now+=10000);click(HFace,who,now+=10000);if(m.person!=static_cast<int>(who)) {open_person(who);++rev;settle(now+=10000);}click(HPage,4,now+=10000);
    set_tab(TabTrait);m.trait=5;++rev;settle(now+=10000);shot(dir,L"124_trait_from_card");go_back();++rev;settle(now+=10000);if(m.person!=static_cast<int>(who) || m.page!=4)miss("back on his card, on the same row",m.person*10+static_cast<int>(m.page));
    click(HAct,ActGoBack,now+=10000);if(m.person>=0 || m.base_detail!=5)miss("back in the city",m.base_detail);click(HAct,ActGoBack,now+=10000);if(m.base_detail || m.person>=0 || m.people_all || !m.home)miss("the first screen",m.base_detail);m.home=false;++rev;settle(now+=10000);
    {POINT at{};if(find_hot(HAct,ActGoBack,at))miss("nothing to go back to on the first screen");}
    // 찾기 looks through everybody whatever 「보기」 says; the officers made here stand first
    click(HAct,ActPeopleAll,now+=10000);const size_t everyone=row_values[LPeople].size();unsigned all=0;sedit::each_person(w,[&](unsigned,uint8_t *) {++all;});if(everyone!=all)miss("everybody is listed at first",static_cast<long long>(everyone));
    click(HAct,ActListView,now+=10000);shot(dir,L"125_list_view");click(HRow,(LCardForce<<16)|5u,now+=10000);const size_t dead=row_values[LPeople].size();if(m.see!=5 || dead>=everyone)miss("보기: 사망",static_cast<long long>(dead));
    search[LPeople]=person_name_of(p);scroll[LPeople]=0;++rev;settle(now+=10000);if(std::find(row_values[LPeople].begin(),row_values[LPeople].end(),static_cast<int>(who))==row_values[LPeople].end())miss("찾기 does not mind 보기");search[LPeople].clear();
    click(HAct,ActListView,now+=10000);click(HRow,LCardForce<<16,now+=10000);if(row_values[LPeople].size()!=everyone)miss("보기: 모두");
    click(HAct,ActListConditions,now+=10000);shot(dir,L"126_list_conditions");click(HMode,41,now+=10000);if(!m.stat_on[1])miss("a condition is added");m.stat_lo[1]=90;m.stat_hi[1]=200;++rev;settle(now+=10000);
    {const size_t strong=row_values[LPeople].size();if(!strong || strong>=everyone)miss("무력 90 and more",static_cast<long long>(strong));}click(HAct,ActFilterReset,now+=10000);click(HAct,ActListConditions,now+=10000);if(row_values[LPeople].size()!=everyone)miss("the conditions are gone");
    click(HAct,ActNewPerson,now+=10000);look(centre[7],46);click_map(centre[7],now+=10000);if(m.mk_city!=7 || m.copy_pick!=CopyNewPerson)miss("the city pressed on the map",m.mk_city);
    click(HRow,LCopyPick<<16,now+=10000);click(HAct,ActMakePerson,now+=10000);const unsigned made=m.person>0?static_cast<unsigned>(m.person):0u;if(!made || place_of(w,sedit::person_num(w,made))!=7)miss("made there",made);
    click(HAct,ActPeopleAll,now+=10000);if(row_values[LPeople].empty() || row_values[LPeople][0]!=static_cast<int>(made))miss("who was just made stands first",row_values[LPeople].empty()?0:row_values[LPeople][0]);shot(dir,L"127_list_made");
    while(edit::undo.size()>steps)undo_last();go_home();m.home=false;++rev;settle(now+=10000);
}
// edui1227-32 (user 「개성 추가했을때 황금 개성 파란개성 적색개성 정렬좀 자동으로 해주라」): whatever puts a trait on an officer, his traits stand by their colours afterwards, in the same 되돌리기.
static void trait_order_checks(const std::wstring &dir,ULONGLONG &now) {
    const sedit::World w=game_world();const size_t steps=edit::undo.size();std::vector<unsigned> some;
    sedit::each_person(w,[&](unsigned n,uint8_t *p) {if(some.size()<3 && sedit::field<uint8_t>(p,sedit::off::PersonStatus)==sedit::StPlain && place_of(w,p)==5)some.push_back(n);});if(some.size()<3) {miss("three officers of city 5",static_cast<long long>(some.size()));return;}
    const unsigned who=some[0];std::vector<std::vector<uint8_t>> kept;for(const unsigned n:some)kept.push_back(std::vector<uint8_t>(sedit::person_num(w,n),sedit::person_num(w,n)+0x170));
    uint8_t color[12]{};const auto shade=[&](unsigned id)->uint8_t & {return sedit::field<uint8_t>(sedit::trait_at(w,id),sedit::off::TraitColor);};for(unsigned i=5;i<9;++i)color[i]=shade(i);shade(5)=2;shade(6)=1;shade(7)=3;shade(8)=2;
    const auto put=[&](unsigned n,std::initializer_list<unsigned> v) {uint8_t *q=sedit::person_num(w,n);unsigned k=0;for(const unsigned t:v)sedit::field<uint16_t>(q,sedit::off::PersonTraits+k++*2)=static_cast<uint16_t>(t);for(;k<sedit::TraitSlots;++k)sedit::field<uint16_t>(q,sedit::off::PersonTraits+k*2)=0;++rev;};
    const auto is=[&](unsigned n,std::initializer_list<unsigned> v) {sedit::TraitRow want{};unsigned k=0;for(const unsigned t:v)want[k++]=t;return sedit::trait_row(sedit::person_num(w,n))==want;};
    const auto pick=[&](unsigned list,int value) {const auto &v=row_values[list];const auto i=std::find(v.begin(),v.end(),value);if(i==v.end()) {miss("a trait in the list",value);return;}scroll[list]=static_cast<int>(std::max<long long>(0,i-v.begin()-2));++rev;settle(now+=10000);click(HRow,(list<<16)|static_cast<unsigned>(i-v.begin()),now+=10000);};
    const auto one=[&](const char *what) {if(edit::undo.empty()) {miss(what,0);return;}undo_last();settle(now+=10000);if(edit::undo.size()!=steps)miss(what,static_cast<long long>(edit::undo.size()-steps));};
    go_home();m.home=false;put(who,{5,6});open_person(who);++rev;settle(now+=10000);
    // mixed before: one button, there only then
    shot(dir,L"128_traits_mixed");click(HAct,ActTraitsOrder,now+=10000);if(!is(who,{6,5}))miss("황금·청·적 순서로 놓기");{POINT at{};if(find_hot(HAct,ActTraitsOrder,at))miss("in order: no button");}one("one 되돌리기");if(!is(who,{5,6}))miss("the order undone");
    // from the card
    click(HSlot,sedit::FieldTrait+2,now+=10000);pick(LPicker,7);if(!is(who,{7,6,5}) || edit::undo.size()!=steps+1)miss("a golden trait stands first",static_cast<long long>(edit::undo.size()-steps));shot(dir,L"129_traits_golden");
    click(HSlot,sedit::FieldTrait+1,now+=10000);click(HAct,ActPickClear,now+=10000);if(!is(who,{7,5}))miss("no hole where one was taken away");undo_last();one("the pick is one 되돌리기");if(!is(who,{5,6}))miss("and as it was");
    // from the trait
    set_tab(TabTrait);m.trait=7;++rev;settle(now+=10000);click(HAct,ActGive,now+=10000);pick(LGivePick,static_cast<int>(who));if(!is(who,{7,6,5}))miss("무장에게 주기");
    // the colour chosen afterwards, as for a trait just made: who had them in order has them so again, a mixed one stays
    {put(some[1],{5,7});click(HAct,ActGiveClose,now+=10000);m.trait=5;++rev;settle(now+=10000);color_trait(5,3);if(!is(who,{7,5,6}) || !is(some[1],{5,7}))miss("the colour is chosen afterwards");undo_last();settle(now+=10000);if(!is(who,{7,6,5}) || shade(5)!=2)miss("the colour and the places in one 되돌리기",shade(5));}
    one("무장에게 주기: one 되돌리기");m.trait=0;
    // 집중 편집
    put(some[0],{5,6});put(some[1],{8});put(some[2],{7,6});set_tab(TabBase);click(HAct,ActTable,now+=10000);table_clear();m.t_filters=false;m.t_kind=0;for(const unsigned n:some)table_mark(n,true);++m.t_sel_serial;table_settle();++rev;settle(now+=10000);shot(dir,L"130_table_order");
    click(HAct,ActBulkTraitsOrder,now+=10000);if(!is(some[0],{6,5}) || !is(some[1],{8}) || !is(some[2],{7,6}))miss("색 순서로, three officers");one("색 순서로: one 되돌리기");
    click(HAct,ActBulkTraitIn,now+=10000);pick(LCellPick,7);if(!is(some[0],{7,6,5}) || !is(some[1],{7,8}) || !is(some[2],{7,6}))miss("넣기, three officers");one("넣기: one 되돌리기");
    table_clear();++m.t_sel_serial;m.t_field=0;click(HAct,ActTable,now+=10000);
    // a new officer like him
    if(const unsigned made=person_from(who,7)) {if(!is(made,{6,5}))miss("a new officer like him has them in order",made);}else miss("a new officer");while(edit::undo.size()>steps)undo_last();
    for(size_t i=0;i<some.size();++i)memcpy(sedit::person_num(w,some[i])+sedit::off::PersonTraits,kept[i].data()+sedit::off::PersonTraits,sedit::TraitSlots*2);for(unsigned i=5;i<9;++i)shade(i)=color[i];
    go_home();m.home=false;++rev;settle(now+=10000);
}
// edui1227 8-4 「출진 화면에 보이기」: three ways for one 개성 on its own page, what comes of it in words and in the window drawn below, the eye on the officer's card; a line of the scenario and
// no line = the original's answer. The hook itself: tests/ship_original_emulate.py on the original's code.
static void sortie_checks(const std::wstring &dir,ULONGLONG &now) {
    const sedit::World w=game_world();const size_t steps=edit::undo.size(),lines=edit::current.ops.size();unsigned who=0;
    sedit::each_person(w,[&](unsigned n,uint8_t *p) {if(!who && sedit::field<uint8_t>(p,sedit::off::PersonStatus)==sedit::StPlain && place_of(w,p)==5)who=n;});if(!who) {miss("an officer of city 5");return;}
    uint8_t *p=sedit::person_num(w,who);const std::vector<uint8_t> kept(p,p+0x170);std::vector<uint8_t> rows[5];
    const unsigned effect[5]={5,15,19,40,5};for(unsigned i=0;i<5;++i) {uint8_t *t=sedit::trait_at(w,4+i);rows[i].assign(t,t+0xC0);sedit::field<uint8_t>(t,sedit::off::TraitEffect)=static_cast<uint8_t>(effect[i]);sedit::field<uint8_t>(t,sedit::off::TraitEffect+4)=0;
        sedit::field<uint8_t>(t,sedit::off::TraitFlags)|=static_cast<uint8_t>(sedit::TraitOn);sedit::field<uint8_t>(t,sedit::off::TraitColor)=static_cast<uint8_t>(i%3+1);sedit::field<uint8_t>(t,sedit::off::TraitCond)=1;}
    for(unsigned k=0;k<sedit::TraitSlots;++k)sedit::field<uint16_t>(p,sedit::off::PersonTraits+k*2)=static_cast<uint16_t>(k<5?4+k:0);
    const auto line=[&](unsigned t)->int {const sedit::Op *o=edit::current.find_keyed(sedit::OpKind::TraitShow,t,0);return o?static_cast<int>(o->c):-1;};
    const auto as_it_was=[&](const char *what) {if(edit::undo.size()!=steps || edit::current.ops.size()!=lines || sedit::sortie_shows()[5] || line(5)>=0)miss(what,static_cast<long long>(edit::undo.size()-steps));};
    if(!sortie::shown(w,4) || sortie::shown(w,5) || !sortie::shown(w,6) || sortie::shown(w,7))miss("as the original: by the kind of the effect");
    go_home();m.home=false;open_person(who);++rev;settle(now+=10000);shot(dir,L"130_card_eyes");
    set_tab(TabTrait);m.trait=5;++rev;settle(now+=10000);shot(dir,L"131_sortie_plain");
    click(HAct,ActSortie0+1,now+=10000);if(!sortie::shown(w,5) || line(5)!=1 || edit::undo.size()!=steps+1)miss("항상 보이기",line(5));shot(dir,L"132_sortie_always");
    click(HAct,ActSortie0+2,now+=10000);if(sortie::shown(w,5) || line(5)!=2)miss("숨기기",line(5));click(HAct,ActSortie0+2,now+=10000);if(edit::undo.size()!=steps+2)miss("the same way again: nothing");
    undo_last();settle(now+=10000);if(!sortie::shown(w,5) || line(5)!=1)miss("one 되돌리기 is one way back",line(5));click(HAct,ActSortie0,now+=10000);if(sortie::shown(w,5) || line(5)!=0)miss("원작대로",line(5));
    while(edit::undo.size()>steps)undo_last();settle(now+=10000);as_it_was("원작대로, undone");
    m.trait=4;++rev;settle(now+=10000);click(HAct,ActSortie0+2,now+=10000);if(sortie::shown(w,4) || sedit::sortie_answer(4,1)!=0 || sedit::sortie_answer(5,0)!=0 || sedit::sortie_answer(6,1)!=1)miss("one trait alone changes");shot(dir,L"133_sortie_hidden");
    m.full_page=true;++rev;settle(now+=10000);shot(dir,L"134_sortie_full");m.full_page=false;undo_last();settle(now+=10000);as_it_was("숨기기, undone");
    // another mod stands on the place: the two ways are locked and say why, 원작대로 stays
    sortie::harness_free=false;m.trait=5;++rev;settle(now+=10000);{POINT at{};if(find_hot(HAct,ActSortie0+1,at) || !find_hot(HAct,ActSortie0,at))miss("locked when the place is taken");}shot(dir,L"135_sortie_taken");sortie::harness_free=true;++rev;settle(now+=10000);
    // a new trait taken away takes its line with it; the next one on the number begins as the original; 되돌리기 brings the line back
    if(const unsigned id=trait_from(4,true)) {settle(now+=10000);click(HAct,ActSortie0+2,now+=10000);if(line(id)!=2)miss("a new trait",line(id));drop_thing(AbTrait,id);if(line(id)>=0 || sedit::sortie_shows()[id])miss("taken away with it",line(id));
        undo_last();if(line(id)!=2 || sedit::sortie_shows()[id]!=2)miss("and back with it",line(id));}else miss("a new trait is made");
    while(edit::undo.size()>steps)undo_last();settle(now+=10000);as_it_was("all undone");
    memcpy(p+sedit::off::PersonTraits,kept.data()+sedit::off::PersonTraits,sedit::TraitSlots*2);for(unsigned i=0;i<5;++i)memcpy(sedit::trait_at(w,4+i),rows[i].data(),rows[i].size());
    go_home();m.home=false;m.trait=0;++rev;settle(now+=10000);
}
