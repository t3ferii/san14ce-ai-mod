// edui1228: the 진형 screen checked a second time, from development/proposals/editor_ux_1227/FORM_EXPECT.md alone, by somebody who did not write it.  h.exe <fonts> <png> formexpect <0 small | 1 large>
// Everything the game or the file could know is written down as facts and compared: after 되돌리기, after 저장 and the next start, after a save, after another scenario, after 지우기.
// A mock check without the game, not an in-game check. Included after scenario_editor_names_checks.inl (its presses).
namespace formexpect {
using namespace screen;using names::press;using names::pick;using names::step;using names::letters;using names::wipe_box;using names::enter;using names::wrong;using names::part;using names::who_;using names::now_;
using Facts=std::map<std::string,std::string>;
static std::string u8(const std::wstring &t) {return storage::plain(t);}
static std::string cover_of(unsigned mark) {   // a picture by what is on it: its number may change
    if(mark<sedit::PictureFirst)return std::to_string(mark);
    auto c=std::make_unique<form_art::Cover>();if(!ships::form_cover(mark,*c))return "no picture";
    uint64_t h=1469598103934665603ull;for(const uint8_t b:c->big)h=(h^b)*1099511628211ull;return "picture "+std::to_string(h);
}
static Facts facts() {
    Facts f;const sedit::World w=game_world();const sedit::FormRules &r=sedit::form_rules();const auto n=[](unsigned v) {return std::to_string(v);};
    for(unsigned id=1;id<=sedit::LastForm;++id) {
        const std::string k="form "+n(id);
        if(sedit::own_form(id)) {const sedit::FormDef &d=r.defs[id];if(!d.base) {if(d.mark || d.shape || std::wstring(d.name)!=sedit::form_first_text(id,sedit::TextShipName) || std::wstring(d.brief)!=sedit::form_first_text(id,sedit::TextShipShort) || d.desc[0])f[k+" gone, left"]=n(d.mark)+"/"+n(d.shape)+"/"+u8(d.name)+"/"+u8(d.brief)+"/"+u8(d.desc);}
            else {f[k+" base"]=n(d.base);f[k+" shape"]=n(d.shape);f[k+" picture"]=cover_of(d.mark);}}
        if(form_here(w,id) && (sedit::own_form(id) || sedit::land_place(id) || sedit::ship_number(id))) {
            for(unsigned v=0;v<sedit::FormationFields;++v)f[k+" value "+n(v)]=n(ship_value(w,id,v));
            f[k+" reach"]=n(ship_def(w,id,sedit::ShipFieldReach));f[k+" name"]=u8(ship_name(w,id));f[k+" short"]=u8(ship_words(w,id,sedit::TextShipShort));f[k+" words"]=u8(ship_words(w,id,sedit::TextShipDesc));}
        for(unsigned d=1;d<=sedit::LastForm;++d)for(uint32_t q=0;q<sedit::MatchKinds;++q)if(const unsigned v=sedit::match_value(r,id,d,q);v!=sedit::match_first(q))f["match "+n(id)+">"+n(d)+" "+n(q)]=n(v);
        for(uint32_t q=0;q<sedit::FrontParts;++q)if(const unsigned v=sedit::front_value(r,id,q))f["front "+n(id)+" "+n(q)]=n(v);
    }
    for(const FormUse &u:form_uses_all())f[std::string(u.trait?"trait ":"force ")+n(u.who)+" place "+n(u.place)]=n(u.form);
    for(unsigned t=1;t<=sedit::LastTrait;++t)if(uint8_t *row=sedit::trait_at(w,t)) {uint64_t h=7;for(unsigned i=0;i<0xB0;++i)h=(h^row[sedit::off::TraitName+i])*1099511628211ull;const std::wstring name=sedit::trait_name(w,t);if(!name.empty())f["trait "+n(t)]=u8(name)+(sedit::settled_trait(t)?" "+std::to_string(h):std::string());}
    sedit::each_person(w,[&](unsigned id,uint8_t *p) {std::string s=n(sedit::field<uint32_t>(p,0x12C))+":";for(const uint32_t t:sedit::trait_row(p))s+=" "+n(t);f["officer "+n(id)]=s;});
    for(unsigned k=1;k<=20;++k)if(uint8_t *p=sedit::formation_at(w,k)) {uint64_t h=7;for(unsigned i=sedit::ShipRowFrom;i<sedit::ShipRowCodes+16u;++i)h=(h^p[i])*1099511628211ull;f["row "+n(k)]=std::to_string(h);}
    return f;
}
static bool same(const Facts &was,const Facts &now,const std::string &what) {
    std::string out;unsigned k=0;
    for(const auto &a:was) {const auto b=now.find(a.first);if(b==now.end() || b->second!=a.second)if(++k<=6)out+=" | "+a.first+": "+a.second+" > "+(b==now.end()?std::string("-"):b->second);}
    for(const auto &b:now)if(!was.count(b.first))if(++k<=6)out+=" | "+b.first+": - > "+b.second;
    if(k)wrong(what+" ("+std::to_string(k)+" differ)"+out);return !k;
}
static bool speaks_of(const Facts &f,unsigned id,std::string &out) {   // anything left of a formation that was taken away
    const std::string n=std::to_string(id);bool any=false;
    for(const auto &a:f) {const bool here=!a.first.compare(0,6+n.size(),"form "+n+" ") || !a.first.compare(0,7+n.size(),"front "+n+" ") || (!a.first.compare(0,6,"match ") && (!a.first.compare(6,n.size()+1,n+">") || a.first.find(">"+n+" ")!=std::string::npos)) ||
        ((a.first.find(" place ")!=std::string::npos) && a.second==n);if(here) {any=true;out+=" | "+a.first+"="+a.second;}}
    return any;
}
static unsigned steps;
static void act(const char *what,const std::function<void()> &f) {   // done, 되돌리기 once, done again
    who_=what;const Facts was=facts();f();const Facts then=facts();++steps;if(then==was) {wrong("nothing happened");return;}
    undo_last();step();same(was,facts(),"되돌리기 once does not bring back what was");
    f();same(then,facts(),"done again after 되돌리기 it is not the same");
}
static void screen_open() {if(m.text_field)names::leave();set_tab(TabFormation);form_leave();step();}
static void choose(unsigned n) {screen_open();m.formation=n;reveal[LFormList]=static_cast<int>(n);++rev;step();press(HForm,n);if(m.formation!=n)wrong("the list does not choose "+std::to_string(n));}
static unsigned make(unsigned from,const std::wstring &name,const std::wstring &brief) {
    who_="new formation";screen_open();press(HAct,ActFormStart);reveal[LFormStart]=static_cast<int>(from);++rev;step();press(HName,(static_cast<unsigned>(TfFormFrom)<<8)|from);
    const unsigned n=m.formation;if(!sedit::own_form(n)) {wrong("no new formation from "+std::to_string(from));return 0;}
    if(m.text_field!=TfText || m.text_list!=sedit::TextShipName)wrong("the cursor is not in the name box");else {wipe_box();letters(name);enter();}
    press(HName,(static_cast<unsigned>(TfText)<<8)|sedit::TextShipShort);wipe_box();letters(brief);enter();
    if(ship_name(game_world(),n)!=name.substr(0,6))wrong("the name of a new one",ship_name(game_world(),n));return n;
}
static void give(unsigned n,bool trait,unsigned place,unsigned who) {   // who = NewTrait: 「이 진형만의 새 개성」
    choose(n);press(HAct,trait?ActFormGiveTrait:ActFormGiveForce);if(place)press(HFormPlace,place);
    if(who==NewTrait)press(HAct,ActFormGiveNew);else {reveal[LFormTo]=static_cast<int>(who);++rev;step();press(HFormWho,who);}
    press(HAct,ActFormGiveDo);
}
static uint8_t *officer(unsigned id) {return sedit::person_num(game_world(),id);}
static uint32_t knows(unsigned id) {uint8_t *p=officer(id);return p?sedit::field<uint32_t>(p,0x12C):0u;}
// ---- the file, the next start, a save
static sedit::EditSet last_file;static std::wstring last_name;
static bool save(const char *what) {
    who_=what;screen_open();image=names::file_image;storage::restart();save_scenario(false);const bool said=storage::claims();const std::wstring words=session::message;last_name=session::file;std::string text;sedit::Scenario s;unsigned skipped=0;
    const bool read=!last_name.empty() && read_file(share_folder()+L"\\"+last_name,text) && sedit::parse_scenario(text,s,&skipped);image=nullptr;
    if(!said || !read || skipped) {wrong("저장 and the file, lines not understood "+std::to_string(skipped),words);return false;}
    last_file=s.edits;return true;
}
static void new_game(sedit::EditSet set) {   // out of the file and nothing else
    storage::restart();share::seat(set.ops);const presses::SessionKept kept=presses::keep_session();storage::into_the_world(set);presses::put_session(kept);
    edit::reset_current(1);edit::current=set;edit::current.base=1;edit::current.file=last_name;edit::entry_file=last_name;sedit::learn_extras(edit::current.ops);
    m=Model();for(auto &v:search)v.clear();panel::reset();new_ui=true;refresh_owners();refresh_links();refresh_colors();++people_epoch;++rev;step();
}
static std::vector<sedit::Op> lines_of(std::vector<sedit::Op> v) {const auto drop=[](const sedit::Op &o) {return o.kind==sedit::OpKind::NumberTag;};v.erase(std::remove_if(v.begin(),v.end(),drop),v.end());return v;}
static std::string left_in_file(const sedit::EditSet &s,unsigned id) {
    std::string out;for(const sedit::Op &o:s.ops) {using K=sedit::OpKind;
        const bool here=((o.kind==K::FormBase || o.kind==K::FormFacing || o.kind==K::FormationDef || o.kind==K::ShipDef || (o.kind==K::Text && sedit::ship_text(o.b))) && o.a==id && o.c) || ((o.kind==K::TraitForm || o.kind==K::ForceForm) && o.c==id) || (o.kind==K::FormMatch && (o.a==id || sedit::match_to(o.b)==id));
        if(here)out+=" "+std::string(sedit::op_word(o.kind))+" "+std::to_string(o.a)+" "+std::to_string(o.b)+" "+std::to_string(o.c);}
    return out;
}
static void body() {
    using namespace sedit;now_=200000;::names::bad=0;const World w0=game_world();
    if(!storage::own_place()) {printf("MISS formexpect: this is no place for the check\n");++total_misses;return;}
    presses::remember();storage::wipe();storage::original();round_trip::start((storage::home()/L"stress_original").wstring());::names::file_image=image;
    if(uint8_t *f=image?image+GA(GA_30E0B0):nullptr)if(GA(GA_30E0B0) && VirtualAlloc(reinterpret_cast<void *>(reinterpret_cast<uintptr_t>(f)&~uintptr_t{0xFFF}),0x2000,MEM_COMMIT,PAGE_EXECUTE_READWRITE)) {f[0]=0x31;f[1]=0xC0;f[2]=0xC3;}
    image=nullptr;storage::restart();origin::take(w0);
    session::file.clear();session::base=1;session::blocked=false;session::name_edited=session::intro_edited=false;fixdefs::start_forms(w0);
    part="start";who_="start";const Facts first=facts();
    unsigned places[LandPlaces];for(unsigned i=0;i<LandPlaces;++i)places[i]=land_at(i);
    // ---- two formations with everything, through the screen
    part="making";
    const unsigned one=make(places[1],L"가나다라마바",L"가나"),two=make(places[4],L"둘째진",L"둘");if(!one || !two)return;
    choose(one);act("the shape",[&] {choose(one);press(HAct,ActFormShape);reveal[LShapeGrid]=7;++rev;step();press(HAct,ActShape0+7);});
    const uint32_t face=storage::picture(5);if(!face)wrong("no picture for the check");
    act("a picture of the player's",[&] {choose(one);form_mark_to(one,face);step();});
    choose(two);act("a picture of the original",[&] {choose(two);press(HAct,ActFormMark);reveal[LFormMarks]=static_cast<int>(places[2]);++rev;step();press(HFormMark,places[2]);});
    act("a value",[&] {choose(one);press(HPlus,0x600);});act("the reach",[&] {choose(one);press(HAct,ActFormReachTo0+2);});
    act("상성 both ways",[&] {choose(one);step_match((two<<3)|MatchShare,25,one);});act("상성 the other way",[&] {choose(one);step_match((two<<3)|4u|MatchMore,30,one);});
    act("상성 with the last number",[&] {choose(one);step_match((places[0]<<3)|MatchLess,40,one);});
    act("front",[&] {choose(one);m.face_tool=0;m.face_mirror=false;press_face(3,one);step();});act("the share from behind",[&] {choose(one);press(HPlus,FaceArg+1);});
    // ---- giving
    part="giving";unsigned who=0,full=0,have=0;const unsigned p1=places[1],p4=places[4];
    each_person(game_world(),[&](unsigned id,uint8_t *) {if(!person_field_allowed(game_world(),id,FieldFormation))return;const uint32_t k=formation_mask_fit(game_world(),knows(id));
        if(!(k>>p1&1u)) {const bool room=formation_mask_fit(game_world(),k|1u<<p1)==(k|1u<<p1);if(room && !who)who=id;}});
    if(!who)wrong("no officer to teach");
    const auto masks=[&] {std::string s;each_person(game_world(),[&](unsigned id,uint8_t *) {s+=std::to_string(knows(id))+",";});return s;};
    const std::string before=masks();act("to a force",[&] {give(one,false,p1,2);});if(masks()!=before)wrong("a force changed what officers know");
    if(form_rules().land[2][p1]!=one || form_rules().land[1][p1]==one || form_rules().land[2][p4])wrong("a force: not its place alone");
    const unsigned made=free_new_trait(game_world());const uint16_t desc0=trait_at(game_world(),made)?field<uint16_t>(trait_at(game_world(),made),off::TraitDesc):uint16_t{0};act("a trait of its own",[&] {give(one,true,p1,NewTrait);});
    if(form_rules().trait_land[made][p1]!=one)wrong("the new trait does not have it");if(m.form_over!=OvWho)wrong("it does not ask for the officers");
    act("the trait to an officer",[&] {choose(one);form_who_open(made);step();pick(LGivePick,static_cast<int>(who));});
    if(!officer_has(officer(who),made))wrong("the officer does not have the trait");if(!(knows(who)>>p1&1u))wrong("he did not learn the place");
    act("taken from him",[&] {choose(one);form_who_open(made);step();pick(LGivePick,static_cast<int>(who));});if(officer_has(officer(who),made))wrong("he still has it");if(!(knows(who)>>p1&1u))wrong("the place went away with the trait");
    act("to him again",[&] {choose(one);form_who_open(made);step();pick(LGivePick,static_cast<int>(who));});
    // an officer with five
    each_person(game_world(),[&](unsigned id,uint8_t *) {if(!full && id!=who && person_field_allowed(game_world(),id,FieldFormation) && !trait_row(officer(id))[TraitSlots-1])full=id;});
    if(full) {uint32_t mask=0;unsigned c=0;for(unsigned i=0;i<LandPlaces && c<5;++i)if(places[i]!=p1) {mask|=1u<<places[i];++c;}
        live_person_field(full,FieldFormation,mask);step();if(formation_mask_fit(game_world(),knows(full))!=mask)wrong("five formations for the check");
        act("an officer with five",[&] {choose(one);form_who_open(made);step();pick(LGivePick,static_cast<int>(full));});if(knows(full)!=mask)wrong("a sixth formation, or one was taken from him");if(!officer_has(officer(full),made))wrong("he did not get the trait");
        if(session::message.find(L"5")==std::wstring::npos && session::message.find(L"다섯")==std::wstring::npos)wrong("it does not say that his five are full",session::message);}
    each_person(game_world(),[&](unsigned id,uint8_t *p) {if(!have && id!=who && id!=full && person_field_allowed(game_world(),id,FieldFormation))for(const uint32_t t:trait_row(p))if(t && t<200 && !have && !(knows(id)>>p4&1u) && formation_mask_fit(game_world(),knows(id)|1u<<p4)==(knows(id)|1u<<p4) && trait_on(trait_at(game_world(),t)))have=(t<<12)|id;});
    if(have) {const unsigned t=have>>12,id=have&0xFFFu;act("to a trait officers have",[&] {give(two,true,p4,t);});if(!(knows(id)>>p4&1u))wrong("a holder did not learn the place");
        act("another one into the same place",[&] {give(one,true,p4,t);});if(form_rules().trait_land[t][p4]!=one)wrong("the second is not there");act("two in one trait",[&] {give(two,true,places[6],t);});act("the first back",[&] {give(two,true,p4,t);});}else wrong("no trait to give to");
    who_="an original in its own place";choose(p1);press(HAct,ActFormGiveForce);{POINT at{};if(find_hot(HFormPlace,p1,at))press(HFormPlace,p1);reveal[LFormTo]=1;++rev;step();press(HFormWho,1);const Facts was=facts();if(find_hot(HAct,ActFormGiveDo,at))press(HAct,ActFormGiveDo);
        if(form_rules().land[1][p1]==p1) {wrong("an original formation can stand in its own place");undo_last();}else same(was,facts(),"refused, and something changed");}
    // ---- names: an original one, the longest words, an empty box
    part="names";who_="an original's name";choose(p1);const std::wstring old=ship_name(game_world(),p1);press(HName,(static_cast<unsigned>(TfText)<<8)|TextShipName);wipe_box();letters(L"원작새이름임");enter();if(ship_name(game_world(),p1)!=L"원작새이름임")wrong("not written",ship_name(game_world(),p1));
    who_="an empty name";choose(two);press(HName,(static_cast<unsigned>(TfText)<<8)|TextShipName);wipe_box();enter();if(ship_name(game_world(),two).empty())wrong("a new formation without a name");
    who_="a letter too many";choose(two);press(HName,(static_cast<unsigned>(TfText)<<8)|TextShipName);wipe_box();letters(L"하나둘셋넷다섯여섯");enter();if(ship_name(game_world(),two).size()>6)wrong("a name of more than six",ship_name(game_world(),two));
    // ---- 저장, a new game, twice; a save
    part="file";const Facts whole=facts();if(!save("저장"))return;const EditSet ga=last_file;const std::wstring ga_name=last_name;
    who_="a new game";new_game(ga);const Facts opened=facts();same(whole,opened,"a new game with the file");
    if(save("저장 again")) {const std::string a=storage::ops_of(lines_of(ga.ops)),b=storage::ops_of(lines_of(last_file.ops));if(a!=b)wrong("the second file says something else ("+std::to_string(ga.ops.size())+" and "+std::to_string(last_file.ops.size())+" lines)");}
    who_="a save, the scenario edited later";{EditSet mark=edit::current;mark.base=1;mark.file=last_name;mark.name=session::title;
        choose(one);press(HName,(static_cast<unsigned>(TfText)<<8)|TextShipName);wipe_box();letters(L"세이브뒤");enter();choose(one);press(HPlus,0x601);const unsigned value=ship_value(game_world(),one,1);const Facts edited=facts();if(!save("저장 after the save"))return;
        storage::restart();new_game(mark);fixdefs::restore();EditSet set=mark;share::seat_save(game_world(),set);World w=game_world();follow_scenario(w,set);w.kept=true;extra_link::begin(set.ops);refresh_extras(w);fixdefs::apply(w,set);edit::current=set;++rev;step();
        who_="a save, the scenario edited later";if(ship_name(game_world(),one)!=L"세이브뒤")wrong("the save has the old name",ship_name(game_world(),one));if(ship_value(game_world(),one,1)!=value)wrong("the save has the old value");same(edited,facts(),"the save and the scenario");}
    // ---- another scenario after it: only what the game itself does (fixdefs::restore), the rows of the original looked at before anything else is put back
    part="another scenario";who_="nothing edited";new_game(ga);fixdefs::restore();{Facts now=facts(),was=first;for(Facts *f:{&now,&was})for(auto i=f->begin();i!=f->end();)i=!i->first.compare(0,8,"officer ") || (!i->first.compare(0,6,"trait ") && i->first.find(" place ")==std::string::npos && std::stoul(i->first.substr(6))>255)?f->erase(i):std::next(i);same(was,now,"the formations and traits of the original");
        if(uint8_t *row=trait_at(game_world(),made))if(field<uint16_t>(row,off::TraitDesc)!=desc0)wrong("the words of a new trait stay");}   // its name and its effect lie in the scenario copy, which a new game makes anew; its words do not
    presses::put_back();same(first,facts(),"a scenario without edits");
    who_="another one with the same numbers";fixdefs::start_forms(game_world());session::file.clear();{const unsigned n=make(places[7],L"나의것",L"나");choose(n);press(HPlus,0x602);if(n!=one)wrong("the check wants the same number");}
    const Facts other=facts();if(!save("저장 of the other"))return;const EditSet na=last_file;const std::wstring na_name=last_name;if(na_name==ga_name)wrong("the check wrote over the first file");
    new_game(ga);new_game(na);same(other,facts(),"the other after the first");last_name=ga_name;new_game(ga);same(opened,facts(),"the first again");
    // ---- 지우기
    part="taking away";new_game(ga);act("지우기",[&] {choose(one);press(HAct,ActFormDrop);});std::string left;if(speaks_of(facts(),one,left))wrong("left of it"+left);
    {const FormRules &r=form_rules();if(!form_there(r,two) || r.trait_land[have>>12][p4]!=two || r.trait_land[have>>12][places[6]]!=two)wrong("the other one lost something");}
    {std::string s;for(unsigned t=256;t<=LastTrait;++t)if(uint8_t *row=trait_at(game_world(),t)) {std::wstring d;for(unsigned i=0;i<off::TraitDescChars;++i)if(const wchar_t c=field<uint16_t>(row,off::TraitDesc+i*2))d+=c;else break;if(d.find(L"가나다라마바")!=std::wstring::npos)s+=" "+std::to_string(t);}if(!s.empty())wrong("a trait still speaks of it:"+s);}
    if(save("저장 without it")) {const std::string s=left_in_file(last_file,one);if(!s.empty())wrong("in the file"+s);const Facts was=facts();new_game(last_file);same(was,facts(),"opened without it");}
    who_="the number again";{const unsigned n=make(places[8],L"새것",L"새");if(n!=one)wrong("the check wants the same number");const FormDef &d=form_rules().defs[n];if(d.mark || d.shape)wrong("the picture or the shape of the one before");
        std::string s;for(const auto &a:facts())if(!a.first.compare(0,6,"front ") && a.first.find("front "+std::to_string(n)+" ")==0)s+=a.first;for(const FormUse &u:form_uses_all())if(u.form==n)s+=" use";if(!s.empty())wrong("it has something of the one before "+s);
        for(unsigned k=1;k<=LastForm;++k)for(uint32_t q=0;q<MatchKinds;++q)if(match_value(form_rules(),n,k,q)!=match_value(form_rules(),places[8],k,q) || match_value(form_rules(),k,n,q)!=match_value(form_rules(),k,places[8],q)) {wrong("상성 of the one before");k=LastForm;break;}}
    who_="a copy of a copy";{const unsigned n=make(two,L"베낌",L"베");const std::wstring name=ship_name(game_world(),n);choose(two);press(HAct,ActFormDrop);if(!form_here(game_world(),n) || ship_name(game_world(),n)!=name)wrong("the copy went with it");
        if(save("저장 of the copy")) {const Facts was=facts();new_game(last_file);same(was,facts(),"the copy opened again");}}
    // ---- brought into another scenario as a 프리셋: the other one has a formation of the same number
    part="프리셋";for(const bool gone:{false,true}) {
        const auto begin_new=[&] {presses::put_back();fixdefs::start_forms(game_world());session::file.clear();edit::current.file.clear();m=Model();++rev;step();};
        who_=gone?"from one where it was taken away":"from one that has it";begin_new();const unsigned a=make(places[2],L"가의진형",L"가");choose(a);press(HPlus,0x601);give(a,false,places[2],2);
        if(gone) {choose(a);press(HAct,ActFormDrop);const unsigned b=make(places[3],L"남은진형",L"남");if(b!=a)wrong("the check wants the same number");choose(b);press(HAct,ActFormDrop);choose(places[0]);press(HPlus,0x600);
            std::string ghosts;for(const Op &o:edit::current.ops) {Change c{};if((o.kind==OpKind::FormBase || o.kind==OpKind::FormationDef || o.kind==OpKind::ShipDef || o.kind==OpKind::FormMatch || o.kind==OpKind::FormFacing || (o.kind==OpKind::Text && ship_text(o.b))) && o.a==a && change_of(game_world(),o,c))ghosts+=" | "+u8(c.what)+": "+u8(c.now);}
            if(!ghosts.empty())wrong("「고친 곳」 lists what was taken away"+ghosts);}
        m.p_kinds=~0u;m.p_name=L"가프리셋";preset_save();const std::vector<PresetFile> v=preset_files;const PresetFile *f=nullptr;for(const PresetFile &x:v)if(x.name.compare(0,4,L"가프리셋")==0)f=&x;if(!f) {wrong("no 프리셋",session::message);continue;}const std::wstring file=f->file;
        begin_new();const unsigned b=make(places[5],L"나의진형",L"나");if(b!=a)wrong("the check wants the same number");choose(b);press(HPlus,0x602);give(b,false,places[5],3);const Facts was=facts();
        m.p_kinds=~0u;m.p_file=file;preset_here();step();Facts now=facts();if(!form_here(game_world(),b) || ship_name(game_world(),b)!=L"나의진형")wrong("the formation that was here is gone or has another name, "+std::string(form_here(game_world(),b)?"there":"gone"),ship_name(game_world(),b));if(form_rules().land[3][places[5]]!=b)wrong("the place it stood in");
        for(const auto &x:was)if(x.first.find("form "+std::to_string(b)+" ")==0 && now[x.first]!=x.second)wrong("the one that was here: "+x.first+" "+x.second+" > "+now[x.first]);
        if(!gone) {unsigned n=0;for(unsigned k=FirstOwnForm;k<=LastForm;++k)if(form_here(game_world(),k) && ship_name(game_world(),k)==L"가의진형")n=k;if(!n)wrong("the one that was brought is not here");else if(form_rules().land[2][places[2]]!=n)wrong("the brought one is not in its place");}
        DeleteFileW((preset_folder()+L"\\"+file).c_str());
    }
    // ---- every kind of picture, the least and the most of the values, the longest words; then on a PC that has none of it and whose numbers belong to other pictures
    part="another PC";who_="making";presses::put_back();fixdefs::start_forms(game_world());session::file.clear();edit::current.file.clear();m=Model();++rev;step();
    {const uint32_t mine=storage::picture(5),mine2=storage::picture(8);const unsigned marks_[]={0,1,14,15,18,MarkOfShape+1,MarkOfShape+sedit::TroopShapes,mine,mine2};std::vector<unsigned> ids;std::wstring words;for(unsigned i=0;i<ShipDescChars;++i)words+=static_cast<wchar_t>(L'가'+i);
        for(const unsigned k:marks_) {const unsigned n=make(places[2],std::wstring(L"그림진")+static_cast<wchar_t>(L'가'+ids.size()),L"그");if(!n)return;ids.push_back(n);if(k) {form_mark_to(n,k);step();}if(form_rules().defs[n].mark!=k)wrong("the picture "+std::to_string(k)+" is not taken, it has "+std::to_string(form_rules().defs[n].mark));}
        for(unsigned v=0;v<FormationFields;++v) {live_keyed({Op{OpKind::FormationDef,ids[0],v,1},Op{OpKind::FormationDef,ids[1],v,FormationCap}},{});}live_keyed({Op{OpKind::ShipDef,ids[1],ShipFieldReach,ShipReachMost},Op{OpKind::Text,ids[1],TextShipDesc,intern_text(words)}},{});
        const Facts was=facts();if(was.at("form "+std::to_string(ids[1])+" words")!=u8(words))wrong("the longest words");if(cover_of(mine)==cover_of(mine2) || cover_of(mine)=="no picture")wrong("the check wants two pictures");
        if(save("저장 of the pictures")) {
            const EditSet file=last_file;if(!storage::art_whole(last_name,[&] {Scenario x;x.edits=file;return x;}()))wrong("the picture file beside it is not whole");
            std::error_code e;std::filesystem::remove_all(share::made_folder(),e);std::filesystem::remove_all(data_folder(L"faces"),e);if(const std::wstring own=share::own_folder();!own.empty())printf("  the game's own folder of pictures: %s\n",u8(own).c_str());
            storage::restart();const uint32_t other1=storage::picture(21),other2=storage::picture(22);{const share::Guard hold;share::open_book();const uint32_t t1=share::tag_of(other1),t2=share::tag_of(other2);share::book.at.clear();share::book.at[mine]=t1;share::book.at[mine2]=t2;write_file(share::book_path(),share::book.text());}
            const std::string theirs1=cover_of(mine);if(theirs1==was.at("form "+std::to_string(ids[7])+" picture"))wrong("the check wants another picture under that number");
            who_="opened there";new_game(file);same(was,facts(),"the pictures on another PC");
            if(form_rules().defs[ids[7]].mark==mine)wrong("it took the number of another picture");if(cover_of(mine)!=theirs1)wrong("the picture that was there is another one now");
            if(save("저장 there")) {who_="and back";const EditSet there=last_file;new_game(there);same(was,facts(),"saved there and opened again");}
        }}
    // ---- 방향: what counts as the original
    part="front";who_="names of the sides alone";{const unsigned n=make(places[2],L"방향진",L"방");facing::Own o;const facing::Rule *r=front_rule(form_rules(),n,face_reach(n),o);if(r && !o.plain)wrong("nothing said, and it is not the original's");
        choose(n);m.face_tool=2;m.face_mirror=false;int cell=-1;{facing::Own q;const facing::Rule *x=face_rule(n,q);for(int i=1;x && i<facing::CellsAround && cell<0;++i)if(x->attack[i]=='1' && x->zone[i]!='s')cell=i;}
        press_face(cell,n);step();if(face_plain(n).empty())wrong("the side was not written");facing::Own a;r=front_rule(form_rules(),n,face_reach(n),a);if(r && !a.plain)wrong("a side's name alone makes it another rule");
        press(HPlus,FaceArg+1);facing::Own b;r=front_rule(form_rules(),n,face_reach(n),b);if(!r || b.plain)wrong("a share of more than 100 and it still is the original's");press(HMinus,FaceArg+1);facing::Own c;r=front_rule(form_rules(),n,face_reach(n),c);if(r && !c.plain)wrong("100 again and it is not the original's again");
        m.face_tool=0;press_face(cell,n);step();facing::Own d;r=front_rule(form_rules(),n,face_reach(n),d);if(!r || d.plain)wrong("a cell it does not attack and it still is the original's");press_face(0,n);step();facing::Own g;r=front_rule(form_rules(),n,face_reach(n),g);if(!r || r->attack[0]!='1')wrong("the cell straight ahead was switched off");m.face_tool=0;}
    if(GetEnvironmentVariableW(L"FX_SHORT",nullptr,0))return;
    // ---- a hundred
    part="a hundred";presses::put_back();fixdefs::start_forms(game_world());session::file.clear();who_="making";unsigned last=0;const wchar_t *const abc=L"가나다라마바사아자차";
    for(unsigned i=0;i<OwnForms;++i) {const std::wstring name=std::wstring(L"진형번호")+abc[i/10]+abc[i%10];const unsigned n=make(places[i%LandPlaces],name,name.substr(4));if(!n)return;last=n;if(i%9==4)press(HPlus,0x600+i%5);}
    if(last!=LastForm)wrong("the last number "+std::to_string(last));
    who_="one more";{const Facts was=facts();screen_open();m.formation=places[0];new_form();step();same(was,facts(),"a hundred and first");if(session::message.find(L"백")==std::wstring::npos)wrong("it does not say why");}
    who_="eleven in one trait";unsigned t11=0;for(unsigned i=0;i<LandPlaces;++i) {const unsigned n=FirstOwnForm+i;if(!i) {t11=free_new_trait(game_world());give(n,true,places[i],NewTrait);}else give(n,true,places[i],t11);}
    for(unsigned i=0;i<LandPlaces;++i)if(form_rules().trait_land[t11][places[i]]!=FirstOwnForm+i)wrong("place "+std::to_string(places[i])+" of the trait");
    who_="the ends of 상성";step_match((LastForm<<3)|MatchShare,1000,FirstOwnForm);step_match((LastForm<<3)|4u|MatchLess,5000,FirstOwnForm);step();
    if(match_value(form_rules(),FirstOwnForm,LastForm,MatchShare)!=MatchShareMost || match_value(form_rules(),LastForm,FirstOwnForm,MatchLess)!=MatchSoldiersMost || match_value(form_rules(),LastForm,FirstOwnForm,MatchShare)!=MatchPlain)wrong("the two ways are not apart");
    {const Facts was=facts();if(save("저장 of a hundred")) {new_game(last_file);same(was,facts(),"a hundred opened again");}}
    who_="all taken away";for(unsigned n=FirstOwnForm;n<=LastForm;++n) {m.formation=n;drop_form(n);}step();{std::string s;for(unsigned n=FirstOwnForm;n<=LastForm;++n)speaks_of(facts(),n,s);if(!s.empty())wrong("left"+s.substr(0,300));}
    if(save("저장 of none")) {std::string s;for(unsigned n=FirstOwnForm;n<=LastForm;++n)s+=left_in_file(last_file,n);if(!s.empty())wrong("in the file"+s.substr(0,300));}
}
static void run() {
    body();presses::put_back();image=::names::file_image;storage::wipe();image=nullptr;total_misses+=::names::bad;printf("formexpect %dx%d: %u steps undone and done again, %u misses\n",W,H,steps,::names::bad);
}
}
