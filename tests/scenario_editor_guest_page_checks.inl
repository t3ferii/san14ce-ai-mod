// 「다른 시나리오의 무장 데려오기」 (edui1227-34), pressed through the screen (included in namespace screen of scenario_editor_panel_harness.cpp): a scenario and a preset with officers of their
// own, one without; choosing, the city, one 되돌리기, who is here already. SAN14_GUEST_FILES = a folder with list.txt (as scenario_guest_checks.inl): real ones, only for looking. Not an in-game check.
namespace guest_test {
using sedit::OpKind;
static std::vector<sedit::Op> officers() {   // 3150 with a picture, a trait and a tactic of his own; 3149 with things the game has; 3148 plain
    using namespace sedit;std::vector<Op> v;const auto man=[&](unsigned n,const wchar_t *a,const wchar_t *b,std::initializer_list<std::pair<unsigned,uint32_t>> f) {v.push_back(Op{OpKind::PersonNew,n,0,1});v.push_back(Op{OpKind::Text,n,TextSurname,intern_text(a)});v.push_back(Op{OpKind::Text,n,TextGiven,intern_text(b)});for(const auto &x:f)v.push_back(Op{OpKind::PersonFieldSet,n,x.first,x.second});};
    man(3150,L"이",L"순신",{{FieldStat,98},{FieldStat+1,81},{FieldFace,7001},{FieldTrait,300},{FieldTrait+1,5},{FieldTactic,184},{FieldTactic+1,2}});man(3149,L"원",L"균",{{FieldStat,41},{FieldFace,12},{FieldTrait,300}});man(3148,L"권",L"율",{{FieldFace,13}});
    for(const Op &o:trait_name_ops(300,L"거북선"))v.push_back(o);v.push_back(Op{OpKind::TraitDef,300,TraitFieldColor,3});v.push_back(Op{OpKind::TraitDef,300,0,1});v.push_back(Op{OpKind::TraitDef,300,4,1});v.push_back(Op{OpKind::TraitDef,300,5,20});
    v.push_back(Op{OpKind::Text,184,TextTacticName,intern_text(L"학익진")});v.push_back(Op{OpKind::TacticDef,184,TacticFieldFamily,2});v.push_back(Op{OpKind::NumberTag,NumberPerson,3150,0x1111});return v;
}
static bool put(const std::wstring &file,const wchar_t *name,std::vector<sedit::Op> ops) {sedit::Scenario s;s.base=s.edits.base=1;s.name=name;s.edits.ops=std::move(ops);return write_file(share_folder()+L"\\"+file+L".s14scn",sedit::serialize_scenario(s));}
static const wchar_t *const names[3]={L"가 데려올 곳",L"나 빈 곳",L"프리셋\\다 프리셋 무장"};
static bool files() {
    CreateDirectoryW((share_folder()+L"\\프리셋").c_str(),nullptr);const std::vector<shelf_test::Made> all={shelf_test::face(71)};std::vector<sedit::Op> ops=officers(),one(ops.begin(),ops.begin()+3);
    ops.push_back(sedit::Op{OpKind::NumberTag,sedit::NumberFace,7001,all[0].tag});if(!put(names[0],L"데려올 곳",ops) || !write_file(share_folder()+L"\\"+names[0]+L".s14art",shelf_test::file_of(all)))return false;
    one[0].a=one[1].a=one[2].a=3101;return put(names[1],L"빈 곳",{sedit::Op{OpKind::BaseOwner,3,1,0}}) && put(names[2],L"프리셋 무장",one);
}
// Many: 150 new officers and 20 of the game's with other pictures.
static const wchar_t *const many_name=L"라 많은 곳";
static bool many(unsigned made=150,unsigned changed=20) {
    using namespace sedit;std::vector<Op> v;
    for(unsigned k=0;k<made;++k) {const unsigned n=3150-k;v.push_back(Op{OpKind::PersonNew,n,0,1});v.push_back(Op{OpKind::Text,n,TextSurname,intern_text(L"장")});v.push_back(Op{OpKind::Text,n,TextGiven,intern_text(L"수"+std::to_wstring(k))});v.push_back(Op{OpKind::PersonFieldSet,n,FieldStat,50+k%50});v.push_back(Op{OpKind::PersonFieldSet,n,FieldFace,20+k});}
    for(unsigned k=0;k<changed;++k) {const unsigned n=101+k;v.push_back(Op{OpKind::Text,n,TextGiven,intern_text(L"옛"+std::to_wstring(k))});v.push_back(Op{OpKind::PersonFieldSet,n,FieldFace,700+k});}
    return put(many_name,L"많은 곳",v);
}
static void clean() {for(const wchar_t *e:{L".s14scn",L".s14art"})DeleteFileW((share_folder()+L"\\"+many_name+e).c_str());for(const wchar_t *n:names)for(const wchar_t *e:{L".s14scn",L".s14art"})DeleteFileW((share_folder()+L"\\"+n+e).c_str());share::look();}
static void all_read() {for(size_t i=0;i<400 && guests::looked<guests::files.size();++i)guests::look_on();}
static bool open_named(const wchar_t *name) {share::look();guests::start();all_read();for(size_t i=0;i<guests::found.size();++i)if(guests::found[i].name==name) {guests::open(static_cast<unsigned>(i));return true;}return false;}
static bool blank_body(int,std::string &body) {   // an original with the officers 101..120 and nothing else
    namespace at_=sedit::seat_body;body.assign(at_::PersonAt+at_::PersonRows*at_::PersonRow,0);const auto put32=[&](size_t at,uint32_t v) {memcpy(&body[at],&v,4);};for(unsigned t=1;t<=4;++t)put32(at_::Chain+(t-1)*8,t);put32(at_::PersonAt-8,10);put32(at_::PersonAt-4,at_::PersonRows);
    for(unsigned k=0;k<20;++k) {const size_t at=at_::PersonAt+k*at_::PersonRow;const uint16_t n=static_cast<uint16_t>(101+k),a=L'옛',b=static_cast<uint16_t>(L'가'+k);memcpy(&body[at+0x96],&n,2);memcpy(&body[at],&a,2);memcpy(&body[at+0x0E],&b,2);}
    return true;
}
static std::string real;   // the folder of real files
static bool real_body(int base,std::string &body) {std::ifstream f(std::filesystem::u8path(real+"/base_"+std::to_string(base)+".bin"),std::ios::binary);body.assign(std::istreambuf_iterator<char>(f),{});return !body.empty();}
}
static void guest_page_for_presses(int what) {   // 0 the scenarios, 1 the officers with some chosen, 2 the cities, 3 more officers than there is room for
    guest_test::files();if(what==3)guest_test::many();if(!guest_test::open_named(what==3?L"많은 곳":L"데려올 곳"))return;guests::chosen={3150,3149};guests::last_one=3150;++guests::serial;if(!what)guests::forget();if(what==2)m.card_pick=PickMakeCity;
}
static void many_guests(const std::wstring &dir,ULONGLONG &now) {   // 170 officers: rows below the edge, the wheel, the golden bar, the last row, no room left
    using namespace guest_test;const size_t steps=edit::undo.size();const auto redraw=[&] {++rev;settle(now+=10000);};const auto tile=[&](unsigned n) {POINT p{};return find_hot(HGuest,n,p);};
    guests::known.clear();if(!many() || !open_named(L"많은 곳") || guests::source.people.size()!=170) {miss("the big scenario",static_cast<long long>(guests::source.people.size()));return;}
    m.people_all=true;redraw();const unsigned first=guests::source.people.front().number;const std::vector<Row> rows=guests::shown();
    if(rows.size()!=170 || !tile(rows.front().number) || tile(rows.back().number))miss("the first row is there, the last is below the edge",first);
    push(EvWheel,HGuest,rows.front().number,-120);redraw();if(scroll[LGuests]!=1 || tile(rows.front().number))miss("the wheel over a portrait: one row",scroll[LGuests]);
    push(EvWheel,HList,LGuests,-240);redraw();if(scroll[LGuests]!=3)miss("the wheel between the portraits",scroll[LGuests]);push(EvWheel,HBar,LGuests,-120);redraw();if(scroll[LGuests]!=4)miss("the wheel over the bar",scroll[LGuests]);
    push(EvWheel,HList,LGuests,12000);redraw();if(scroll[LGuests])miss("the wheel stops at the first row",scroll[LGuests]);{const int had=scroll[LGuests];drag_hot(HBar,LGuests,0,60,now);redraw();if(scroll[LGuests]<=had)miss("the golden bar is dragged",scroll[LGuests]);}
    drag_hot(HBar,LGuests,0,450,now);redraw();if(!tile(rows.back().number))miss("the bar goes to the last row",scroll[LGuests]);
    click(HGuest,rows.back().number,now+=10000);if(guests::chosen.size()!=1 || !guests::chosen.count(rows.back().number))miss("one of the last row is chosen",static_cast<long long>(guests::chosen.size()));
    {   // under the mouse goes before the one pressed last
        const unsigned other=rows[rows.size()-2].number;if(guests::strip_of!=rows.back().number)miss("the strip shows who was pressed",guests::strip_of);InterlockedExchange64(&hover_key,static_cast<LONG64>((static_cast<uint64_t>(HGuest)<<32)|other));++rev;settle(now+=50);
        if(guests::strip_of!=other)miss("the strip shows who is under the mouse",guests::strip_of);InterlockedExchange64(&hover_key,0);redraw();if(guests::strip_of!=rows.back().number)miss("and the pressed one again",guests::strip_of);
    }
    click(HAct,ActGuestAll,now+=10000);const unsigned room=guests::room(game_world());if(guests::chosen.size()!=room || room>150 || session::message.find(std::to_wstring(170-room)+L"명은 고르지 않았습니다")==std::wstring::npos)miss("모두 고르기 stops at the last free number and says so",static_cast<long long>(guests::chosen.size()));
    shot(dir,L"153_guest_many");
    for(const Row &r:rows)if(!guests::chosen.count(r.number)) {guests::chosen.insert(r.number);++guests::serial;break;}
    redraw();{POINT p{};if(find_hot(HAct,ActGuestGo,p))miss("one too many: the button is locked");}shot(dir,L"154_guest_too_many");
    click(HAct,ActGuestNone,now+=10000);click(HAct,ActGuestAll,now+=10000);click(HAct,ActGuestGo,now+=10000);redraw();if(guests::room(game_world()) || edit::undo.size()!=steps+1)miss("all free numbers are taken in one 되돌리기",guests::room(game_world()));shot(dir,L"155_guest_full");
    if(!open_named(L"많은 곳"))miss("opened again");redraw();const size_t left=170-room;size_t free_=0;for(const Row &r:guests::shown())for(const sedit::Guest &g:guests::source.people)if(g.number==r.number)free_+=!sedit::guest_here(sedit::tags_of(edit::current.ops,sedit::NumberPerson),g);
    if(free_!=left)miss("who did not fit is still to be had",static_cast<long long>(free_));click(HAct,ActGuestAll,now+=10000);if(!guests::chosen.empty())miss("no room: nobody is chosen",static_cast<long long>(guests::chosen.size()));shot(dir,L"156_guest_no_room");
    click(HAct,ActCopyClose,now+=10000);while(edit::undo.size()>steps)undo_last();redraw();
}
static void guest_checks(const std::wstring &dir,ULONGLONG &now) {
    using namespace guest_test;const sedit::World w=game_world();const size_t steps=edit::undo.size();const auto book=share::book.at;const bool book_was=share::book_read;share::book_read=true;
    const auto redraw=[&] {++rev;settle(now+=10000);};const auto tile=[&](unsigned n) {POINT p{};return find_hot(HGuest,n,p);};
    clean();if(!files()) {miss("the scenarios are not written");return;}share::look();guests::known.clear();
    guests::start();all_read();if(guests::found.size()!=3 || guests::found[1].all || guests::found[1].note.empty() || guests::found[0].all!=3 || guests::found[0].note.empty())miss("without the original scenario the new officers are there all the same",static_cast<long long>(guests::found.size()));
    auto *const was_body=guests::plain_body;guests::plain_body=&blank_body;guests::known.clear();m.copy_pick=CopyNone;
    std::vector<std::vector<uint8_t>> was;for(unsigned n=1;n<=sedit::MaxPersonNumber;++n) {uint8_t *p=sedit::person_num(w,n);was.push_back(p?std::vector<uint8_t>(p,p+0x1C8):std::vector<uint8_t>());}
    const auto same=[&](const std::set<unsigned> &but) {unsigned bad_ones=0;for(unsigned n=1;n<=sedit::MaxPersonNumber;++n)if(!but.count(n)) {uint8_t *p=sedit::person_num(w,n);bad_ones+=(p?std::vector<uint8_t>(p,p+0x1C8):std::vector<uint8_t>())!=was[n-1];}return bad_ones;};
    go_home();m.home=false;set_tab(TabBase);click(HAct,ActPeopleAll,now+=10000);shot(dir,L"140_people_buttons");click(HAct,ActGuests,now+=10000);
    for(int i=0;i<40 && guests::looked<guests::files.size();++i)redraw();redraw();shot(dir,L"141_guest_from");
    if(m.copy_pick!=CopyGuests || row_values[LGuestFrom].size()!=2 || guests::nobody<1)miss("a scenario and a preset with officers are listed",static_cast<long long>(row_values[LGuestFrom].size())*100+guests::nobody);
    if(guests::found.size()!=2 || guests::found[0].all!=3 || guests::found[0].preset || !guests::found[1].preset || guests::found[1].all!=1) {miss("what is in them");clean();return;}
    click(HRow,LGuestFrom<<16,now+=10000);if(!guests::picked() || guests::source.people.size()!=3 || !tile(3150) || !tile(3149) || !tile(3148))miss("his officers by their portraits",static_cast<long long>(guests::source.people.size()));
    {POINT p{};if(find_hot(HAct,ActGuestGo,p))miss("nobody chosen: nothing to press");}
    click(HGuest,3150,now+=10000);click(HGuest,3149,now+=10000);if(guests::chosen.size()!=2 || guests::last_one!=3149)miss("two are chosen",static_cast<long long>(guests::chosen.size()));click(HGuest,3149,now+=10000);if(guests::chosen.size()!=1)miss("a second press takes him out");
    click(HAct,ActGuestAll,now+=10000);if(guests::chosen.size()!=3)miss("모두 고르기");click(HAct,ActGuestNone,now+=10000);if(!guests::chosen.empty())miss("모두 빼기");
    search[LGuests]=L"원균";redraw();if(!tile(3149) || tile(3150))miss("찾기");click(HAct,ActGuestAll,now+=10000);if(guests::chosen.size()!=1)miss("모두 고르기 of what is found",static_cast<long long>(guests::chosen.size()));search[LGuests].clear();redraw();
    click(HGuest,3150,now+=10000);shot(dir,L"142_guest_people");
    click(HAct,ActMakeCity,now+=10000);shot(dir,L"143_guest_city");{size_t i=0;while(i<row_values[LCardCity].size() && row_values[LCardCity][i]!=5)++i;click(HRow,(LCardCity<<16)|static_cast<unsigned>(i),now+=10000);}if(m.mk_city!=5 || m.card_pick || !guests::picked())miss("the city from the list",m.mk_city);
    look(centre[7],46);click_map(centre[7],now+=10000);if(m.mk_city!=7 || m.copy_pick!=CopyGuests || guests::chosen.size()!=2)miss("the city on the map",m.mk_city);
    const size_t made_before=made_now.size();click(HAct,ActGuestGo,now+=10000);shot(dir,L"144_guest_came");
    std::set<unsigned> came;for(size_t i=made_before;i<made_now.size();++i)came.insert(made_now[i]);unsigned admiral=0,other=0;for(const unsigned n:came)(person_name(w,n)==L"이순신"?admiral:other)=n;
    if(came.size()!=2 || !admiral || !other || edit::undo.size()!=steps+1 || m.copy_pick || !m.people_all || m.see!=6)miss("they came in one 되돌리기 and the list shows them",static_cast<long long>(came.size())*100+static_cast<long long>(edit::undo.size()-steps));
    if(admiral && other) {
        uint8_t *p=sedit::person_num(w,admiral),*q=sedit::person_num(w,other);const sedit::TraitRow t=sedit::trait_row(p);
        if(sedit::field<uint8_t>(p,sedit::off::PersonStatus)!=sedit::StFree || sedit::person_force_of(w,p) || place_of(w,p)!=7)miss("재야 in that city",place_of(w,p));
        if(sedit::read_person_field(p,*sedit::person_field(sedit::FieldStat))!=98 || person_name(w,other)!=L"원균")miss("their values");
        if(!sedit::new_trait_number(t[0]) || sedit::trait_name(w,t[0])!=L"거북선" || sedit::trait_row(q)[0]!=t[0] || !sedit::traits_in_order(w,p))miss("the trait came once, for both",t[0]);
        const unsigned art_=sedit::field<uint8_t>(p,0x130);if(!sedit::spare_tactic(art_) || sedit::tactic_name(w,art_)!=L"학익진" || sedit::field<uint8_t>(p,0x131)!=2)miss("his tactics",art_);
        const uint32_t f=face_of(p);if(!sedit::own_face_number(f) || share::tag_of(f)!=shelf_test::face(71).tag)miss("his picture has a number of this PC",f);
        if(!sedit::number_with(sedit::tags_of(edit::current.ops,sedit::NumberPerson),0x1111))miss("he keeps his tag");
    }
    if(const unsigned n=same(came))miss("nobody who was here changed",n);
    {const std::vector<recent::One> &r=recent::list;if(r.size()<2 || r[0].about>>24!=AbPerson || r[1].about>>24!=AbPerson)miss("the strip shows who came",static_cast<long long>(r.size()));}
    // again: who came is told and cannot be chosen
    click(HAct,ActGuests,now+=10000);for(int i=0;i<40 && guests::looked<guests::files.size();++i)redraw();click(HRow,LGuestFrom<<16,now+=10000);click(HGuest,3150,now+=10000);if(!guests::chosen.empty() || session::message.find(L"이미 데려왔습니다")==std::wstring::npos)miss("already here");click(HAct,ActGuestAll,now+=10000);
    if(guests::chosen.size()!=1 || !guests::chosen.count(3148))miss("모두 고르기 leaves those out",static_cast<long long>(guests::chosen.size()));shot(dir,L"145_guest_again");
    push(EvKey,VK_ESCAPE);settle(now+=10000);if(guests::picked() || m.copy_pick!=CopyGuests)miss("Esc: back to the scenarios");push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.copy_pick)miss("Esc: closed",m.copy_pick);
    undo_last();redraw();if(edit::undo.size()!=steps || same({}))miss("one 되돌리기 takes all of it back",same({}));for(unsigned id=sedit::FirstNewTrait;id<=sedit::LastNewTrait;++id)if(sedit::trait_in_use(w,id) && sedit::trait_name(w,id)==L"거북선")miss("the trait is gone too",id);
    // from the page of a new officer, with its city; from 프리셋
    click(HAct,ActPeopleAll,now+=10000);click(HAct,ActNewPerson,now+=10000);click_map(centre[7],now+=10000);click(HAct,ActGuests,now+=10000);if(m.copy_pick!=CopyGuests || m.mk_city!=7)miss("from 새 무장 만들기",m.mk_city);click(HAct,ActCopyClose,now+=10000);if(m.copy_pick)miss("그만두기");
    set_tab(TabPreset);m.p_file.clear();m.p_report=false;redraw();shot(dir,L"146_guest_preset");click(HAct,ActGuests,now+=10000);if(m.copy_pick!=CopyGuests || ui_mode()!=ModeOfficers)miss("from 프리셋",ui_mode());click(HAct,ActCopyClose,now+=10000);
    many_guests(dir,now);
    {   // 226DB0: a trait and a tactic of the original's own special people, given here: open as soon as the list of edits has them
        unsigned who=0;sedit::each_person(w,[&](unsigned n,uint8_t *) {if(!who && n<4000)who=n;});uint8_t &trait=sedit::field<uint8_t>(sedit::trait_at(w,159),sedit::off::TraitFlags),&tactic=sedit::field<uint8_t>(sedit::tactic_at(w,131),sedit::off::TacticFlags);const uint8_t was_trait=trait,was_tactic=tactic;
        trait=2;tactic=1;fixdefs::watch_locked();if(trait!=2 || tactic!=1)miss("nobody has them: they stay shut",trait);
        unsigned refused=0;const size_t had=edit::current.ops.size();live_bundle({sedit::Op{sedit::OpKind::PersonFieldSet,who,sedit::FieldTrait+8,159},sedit::Op{sedit::OpKind::PersonFieldSet,who,sedit::FieldTactic+9,131}},refused);fixdefs::watch_locked();
        if(trait!=18 || tactic!=3 || refused)miss("a special trait and tactic are opened for him",trait*100+tactic);if(edit::current.ops.size()!=had+2)miss("the list of edits has only what the player did",static_cast<long long>(edit::current.ops.size()-had));
        while(edit::undo.size()>steps)undo_last();fixdefs::watch_locked();if(trait!=2 || tactic!=1)miss("shut again when it is taken back",trait*100+tactic);trait=was_trait;tactic=was_tactic;redraw();
    }
    char folder[600]{};if(GetEnvironmentVariableA("SAN14_GUEST_FILES",folder,sizeof(folder))) {   // real ones, only looked at
        clean();real=folder;guests::plain_body=&real_body;std::ifstream list(std::filesystem::u8path(real+"/list.txt"));std::set<std::wstring> copied;
        for(std::string row;std::getline(list,row);) {const std::string at=row.substr(row.rfind('|')+1);const std::filesystem::path p=std::filesystem::u8path(at);std::error_code e;if(copied.insert(p.filename().wstring()).second) {std::filesystem::copy_file(p,std::filesystem::path(share_folder())/p.filename(),std::filesystem::copy_options::overwrite_existing,e);std::filesystem::path a=p;a.replace_extension(L".s14art");std::filesystem::copy_file(a,std::filesystem::path(share_folder())/a.filename(),std::filesystem::copy_options::overwrite_existing,e);copied.insert(a.filename().wstring());}}
        share::look();guests::known.clear();click(HAct,ActPeopleAll,now+=10000);click(HAct,ActGuests,now+=10000);LARGE_INTEGER hz{},t0{},t1{};QueryPerformanceFrequency(&hz);double worst=0,sum=0;
        while(guests::looked<guests::files.size()) {QueryPerformanceCounter(&t0);guests::look_on();QueryPerformanceCounter(&t1);const double ms=static_cast<double>(t1.QuadPart-t0.QuadPart)*1000.0/static_cast<double>(hz.QuadPart);worst=std::max(worst,ms);sum+=ms;}
        printf("  real scenarios: %zu looked into, %zu with officers, %.0f ms in all, the longest %.0f ms\n",guests::files.size(),guests::found.size(),sum,worst);redraw();shot(dir,L"147_real_from");scroll[LGuestFrom]=1000;redraw();shot(dir,L"157_real_from_end");scroll[LGuestFrom]=0;
        {   // the strip of every officer in them: how many traits and tactics find no room, at this size
            unsigned men=0,cut=0;std::string who;for(size_t i=0;i<guests::found.size();++i) {guests::open(static_cast<unsigned>(i));for(const sedit::Guest &g:guests::source.people) {guests::not_shown=0;guests::one_box(game_world(),&g,400,112);++men;if(guests::not_shown) {++cut;if(who.size()<60)who+=" "+std::to_string(g.number)+"+"+std::to_string(guests::not_shown);}}}
            printf("  the strips of %u real officers: %u say +N%s\n",men,cut,who.c_str());guests::forget();redraw();
        }
        for(size_t i=0;i<guests::found.size();++i)if(guests::found[i].name.find(L"일황팔왕")==0 || guests::found[i].name.find(L"임진왜란 확대2")==0) {
            const bool eight=guests::found[i].name.find(L"일황팔왕")==0;printf("  a real one: %zu, %u officers, %u made\n",i,guests::found[i].all,guests::found[i].made);if(m.copy_pick!=CopyGuests)click(HAct,ActGuests,now+=10000);while(guests::looked<guests::files.size())guests::look_on();guests::open(static_cast<unsigned>(i));redraw();unsigned k=0;for(const sedit::Guest &g:guests::source.people)if(k++%3==0 && guests::chosen.size()<(eight?6u:40u)) {guests::chosen.insert(g.number);guests::last_one=g.number;}++guests::serial;
            for(int t=0;t<200;++t) {Sleep(10);redraw();}shot(dir,eight?L"148_real_people":L"149_real_people2");if(eight) {click(HAct,ActGuestAll,now+=10000);shot(dir,L"150_real_all");}
            click(HAct,ActGuestGo,now+=10000);for(int t=0;t<50;++t) {Sleep(10);redraw();}shot(dir,eight?L"151_real_came":L"152_real_came2");while(edit::undo.size()>steps)undo_last();redraw();if(const unsigned n=same({}))miss("a real one taken back",n);
        }
        for(const std::wstring &f:copied)DeleteFileW((share_folder()+L"\\"+f).c_str());
    }
    guests::plain_body=was_body;guests::known.clear();while(edit::undo.size()>steps)undo_last();clean();share::book.at=book;share::book_read=book_was;go_home();m.home=false;redraw();
}
