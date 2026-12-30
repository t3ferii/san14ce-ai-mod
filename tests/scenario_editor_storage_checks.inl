// edui1227-35 (user 2026-12-27 「돌려 극한조건까지 전부 다」): 저장 when the disk does not do what it should, and files that are broken. The editor's own save_scenario with the real file code,
// a made-up original scenario and a folder beside the exe. Included after scenario_share_round.inl. h.exe <fonts> <png> saving [<lane> <lanes>] ; h.exe <fonts> <png> broken <first seed> <rounds of 21 files>
//   saving: every call that changes a file fails once, then everything from it on. After each: the old scenario or the new one is there whole, the words on the screen are true, the edits are
//           still there, the next 저장 works, old saves find their scenario, nothing is left lying about.
//   broken: each kind of file with lines and bytes changed. Nothing crashes, what is taken reads the same again, and it can be put into the world.
namespace storage {
namespace fs=std::filesystem;
static unsigned bad,cases;static std::map<std::string,unsigned> notes;
static std::string now_case;
static void miss(const std::string &what,const std::string &more={}) {++bad;const std::string k=what;if(++notes[k]<=3)printf("MISS storage %s: %s %s\n",now_case.c_str(),what.c_str(),more.c_str());}
static std::string plain(const std::wstring &w) {return import_old::utf8(w);}
static fs::path home() {return fs::path(game_folder());}
static bool own_place() {   // never a folder with a game in it
    return !fs::exists(home()/L"SAN14_EN.exe") && !fs::exists(home()/L"0002") && home().wstring().find(L"steamapps")==std::wstring::npos;
}
static void wipe() {
    std::error_code e;for(const wchar_t *d:{L"AI_TacticsMod",L"stress_original"}) {
        for(auto i=fs::recursive_directory_iterator(home()/d,e);!e && i!=fs::recursive_directory_iterator();i.increment(e))if(i->is_regular_file(e))SetFileAttributesW(i->path().c_str(),FILE_ATTRIBUTE_NORMAL);
        fs::remove_all(home()/d,e);}
    fs::create_directories(home()/L"AI_TacticsMod",e);
}
static void original() {   // a header the editor knows, and something after it
    std::string b(0x4000,'\0');b[sedit::HeaderVersionAt]=0x66;memcpy(&b[sedit::HeaderTagAt],"SN14SCEXVER0001",15);b[sedit::HeaderYearAt]=60;b[sedit::HeaderNameAt]=0x30;b[sedit::HeaderNameAt+1]=0x52;fs::create_directories(home()/L"stress_original"/L"0010_KO");
    std::ofstream(home()/L"stress_original"/L"0010_KO"/L"scedaexce01.s14",std::ios::binary)<<b;
}
static void restart() {   // what a new start of the game knows: nothing but the files
    share::arts.clear();share::art_files.clear();share::loose.clear();share::own_read.clear();share::book=sedit::FaceBook{};share::book_read=false;share::looked=share::swept=false;
    memset(library::cache_sig,0,sizeof(library::cache_sig));for(auto &s:library::slots)s=library::Slot{};
}
static void no_session() {
    session::file.clear();session::title=L"시험 시나리오";session::edit_name.clear();session::name_edited=false;session::edit_intro.clear();session::intro_edited=false;session::base=1;session::blocked=false;session::message.clear();
    session::year=190;session::month=1;session::fact=1;for(int &f:session::faces)f=-1;edit::entry_file.clear();edit::current=sedit::EditSet{};edit::current.base=1;edit::undo.clear();edit::dirty=0;
}
static void edits(unsigned n) {   // n different values; the old and the new list are told apart by them
    for(unsigned k=0;k<n;++k)edit::current.put(sedit::Op{sedit::OpKind::BaseFieldSet,1+k%40,sedit::BaseFieldGold,1000+n*100+k});
}
static uint32_t picture(unsigned seed) {const auto f=screen::shelf_test::face(seed);return share::keep_made(f.part[0],f.part[2],f.part[1]);}
static std::string ops_of(const std::vector<sedit::Op> &v) {   // without the tags that the first 저장 gives
    std::string s;for(const sedit::Op &o:v)if(o.kind!=sedit::OpKind::NumberTag)s+=sedit::op_line(o);return s;
}
struct Seen {std::wstring file,name;std::string ops;sedit::Scenario s;};
static std::vector<Seen> files(bool &whole) {
    std::vector<Seen> v;whole=true;std::error_code e;for(const auto &f:fs::directory_iterator(share_folder(),e)) {
        if(f.path().extension()!=ShareExtension)continue;
        std::string t;Seen x;unsigned skipped=0;x.file=f.path().filename().wstring();if(!read_file(f.path().wstring(),t) || !sedit::parse_scenario(t,x.s,&skipped) || skipped) {whole=false;continue;}x.name=x.s.name;x.ops=ops_of(x.s.edits.ops);v.push_back(std::move(x));}
    return v;
}
static unsigned temps() {unsigned n=0;std::error_code e;for(const auto &f:fs::recursive_directory_iterator(home()/L"AI_TacticsMod",e))n+=f.path().extension()==L".tmp";return n;}
static bool has(const std::wstring &t,const wchar_t *p) {return t.find(p)!=std::wstring::npos;}
static bool claims() {const std::wstring &t=session::message;return has(t,L"저장했") && !has(t,L"저장하지");}
static bool art_whole(const std::wstring &scenario,const sedit::Scenario &s) {   // the picture file beside it has every picture, unbroken
    std::set<uint32_t> want;for(const auto &t:sedit::tags_of(s.edits.ops,sedit::NumberFace))want.insert(t.second);if(want.empty())return true;
    const std::wstring path=share::art_of(share_folder()+L"\\"+scenario);share::Stamp st;std::vector<sedit::ArtPart> parts;if(!share::stamp_of(path,st) || !share::read_art_head(path,st.size,parts))return false;
    std::string b;for(const sedit::ArtPart &p:parts) {if(p.size && (!share::read_part(path,p.at,p.size,b) || sedit::tag_hash(b.data(),b.size())!=p.check))return false;want.erase(p.tag);}
    return want.empty();
}
struct Flow {const char *name;bool before,art,as_new,rename,erase;};
static const Flow flows[]={{"first save",false,false,false,false,false},{"first save, pictures",false,true,false,false,false},{"save again",true,false,false,false,false},{"save again, pictures",true,true,false,false,false},
    {"new copy",true,true,true,false,false},{"another name",true,false,false,true,false},{"another name, pictures",true,true,false,true,false},{"take away",true,true,false,false,true}};
static std::string old_ops,new_ops;static std::wstring old_file;static uint32_t face_[2];
static const std::string save_name="stress_save.s14";
static void prepare(const Flow &f) {
    file_faults::set();file_faults::unread[0]=0;wipe();original();restart();no_session();
    if(f.art)for(unsigned k=0;k<2;++k) {face_[k]=picture(11+k);if(!face_[k])miss("no picture for the case");}
    edits(6);if(f.art) {edit::current.put(sedit::Op{sedit::OpKind::PersonFieldSet,21,sedit::FieldFace,face_[0]});}
    old_ops=ops_of(edit::current.ops);
    if(f.before) {
        save_scenario(false);old_file=session::file;if(old_file.empty() || !claims())miss("a plain save does not work",plain(session::message));
        old_ops=ops_of(edit::current.ops);
        sedit::EditSet mark=edit::current;mark.base=1;mark.file=session::file;mark.name=session::title;write_file(marker_path(save_name),sedit::serialize(mark));   // a save of a game with it
        edits(9);if(f.art)edit::current.put(sedit::Op{sedit::OpKind::PersonFieldSet,22,sedit::FieldFace,face_[1]});
    } else old_file.clear();
    new_ops=ops_of(edit::current.ops);
    if(f.rename) {session::edit_name=L"다른 이름";session::name_edited=true;}
    session::message.clear();
}
static bool act(const Flow &f) {if(f.erase)return delete_scenario();save_scenario(f.as_new);return claims();}
static bool mark_found(std::string &ops) {std::string t;sedit::EditSet mark;if(!read_file(marker_path(save_name),t) || !sedit::parse(t,mark))return false;std::wstring file;sedit::Scenario s;if(scenario_of(mark,file,s))return false;ops=ops_of(s.edits.ops);return true;}
static void look_after(const Flow &f,bool said,const char *when) {
    const std::string w=std::string(" (")+when+")";bool whole=true;const auto v=files(whole);if(!whole)miss("a scenario file is broken"+w);
    if(f.erase) {
        const bool there=std::any_of(v.begin(),v.end(),[](const Seen &x) {return x.ops==old_ops;});std::error_code e;bool kept=false;for(const auto &x:fs::directory_iterator(fs::path(share_folder())/L"삭제됨",e))kept=kept || x.path().extension()==ShareExtension;
        if(!there && !kept)miss("the scenario is nowhere"+w);if(said && there)miss("it says taken away and it is there"+w);return;}
    if(f.before && !std::any_of(v.begin(),v.end(),[](const Seen &x) {return x.ops==old_ops || x.ops==new_ops;}))miss("neither the old scenario nor the new one is there"+w);
    if(f.as_new && !std::any_of(v.begin(),v.end(),[](const Seen &x) {return x.ops==old_ops && x.file==old_file;}))miss("a new copy changed the first one"+w);
    if(f.before) {std::string t;if(!mark_found(t))miss("an old save does not find its scenario"+w,std::to_string(v.size())+" files");}
    if(said) {const auto x=std::find_if(v.begin(),v.end(),[](const Seen &s) {return s.file==session::file;});if(x==v.end() || x->ops!=new_ops)miss("it says 저장 and the file is not so"+w,plain(session::message));
        else if(f.art && has(session::message,L"함께 주세요") && !art_whole(x->file,x->s))miss("it says the pictures are there and they are not"+w,plain(session::message));
        else if(f.art && !has(session::message,L"추가 그림"))miss("not a word about the pictures"+w,plain(session::message));}
}
static void one(const Flow &f,unsigned how,unsigned n,const wchar_t *unread=nullptr) {
    prepare(f);++cases;const unsigned was_number=library::number_of(old_file);now_case=std::string(f.name)+(unread?", cannot read "+plain(unread):how==file_faults::One?", call "+std::to_string(n):how?", from call "+std::to_string(n):std::string());
    if(unread)wcscpy_s(file_faults::unread,unread);
    file_faults::set(how,n);const bool said=act(f);const std::wstring words=session::message;file_faults::set();
    if(words.empty())miss("not a word on the screen");
    if(unread) {bool whole=true;file_faults::unread[0]=0;for(const Seen &x:files(whole))if(x.ops==new_ops && x.file!=old_file && !f.as_new && !f.rename)miss("another scenario was made without a word",plain(words));}
    if(unread && f.before) {   // the numbers of the list are the ones before
        const unsigned now_n=library::number_of(old_file);if(!f.rename && was_number && now_n && now_n!=was_number)miss("the number in the list moved",std::to_string(was_number)+" "+std::to_string(now_n));}
    if(how==file_faults::One && temps())miss("a half file is left",std::to_string(temps()));
    if(!f.erase && ops_of(edit::current.ops)!=new_ops)miss("the edits are gone from the screen");
    look_after(f,said,"at once");
    if(f.erase)return;
    {   // the program was gone in the middle: another start sees the same files
        const auto keep=share::arts;const auto list=share::art_files;const auto made=share::loose;const std::wstring kept=session::message;restart();library::scan();look_after(f,false,"after a new start");(void)keep;(void)list;(void)made;session::message=kept;}
    save_scenario(false);bool whole=true;const auto v=files(whole);const auto x=std::find_if(v.begin(),v.end(),[](const Seen &s) {return s.file==session::file;});
    if(!claims() || !whole || x==v.end() || x->ops!=new_ops)miss("the next 저장 does not work",plain(session::message));
    else {
        if(f.art && !art_whole(x->file,x->s))miss("the next 저장 has no pictures",plain(session::message));
        if(f.rename && x->name!=L"다른 이름")miss("the next 저장 forgot the name",plain(x->name));
        const size_t most=(f.as_new?2u:1u)+((has(words,L"남겨 두었습니다") || has(words,L"지우지 못해"))?1u:0u);if(v.size()>most)miss("a scenario is there twice",plain(words)+" / "+plain(session::message));}
    if(temps())miss("a half file stays after the next 저장",std::to_string(temps()));
    std::string t;if(f.before && !mark_found(t))miss("an old save is lost for good");
}
static void real_faults() {   // the disk itself says no
    const Flow &again=flows[2],&first=flows[0];const auto after=[&](const Flow &f,const char *what,const std::function<void()> &spoil,const std::function<void()> &mend) {
        prepare(f);++cases;now_case=what;spoil();const bool said=act(f);if(session::message.empty())miss("not a word on the screen");if(ops_of(edit::current.ops)!=new_ops)miss("the edits are gone from the screen");const bool shut=std::string(what)=="another program holds the file",broken_now=std::string(what)=="the file was broken by hand";const std::wstring words=session::message;if(shut)mend();
        if(broken_now) {if(!has(words,L"깨져"))miss("not a word about the broken file",plain(words));}else look_after(f,said,"at once");if(!shut)mend();   // a held file: nobody can look at it before
        save_scenario(false);if(!claims())miss("the next 저장 does not work",plain(session::message));bool whole=true;const auto v=files(whole);if(!whole || v.size()!=1 || v[0].ops!=new_ops)miss("the next 저장 is not whole",std::to_string(v.size()));};
    const auto target=[] {return share_folder()+L"\\"+old_file;};
    after(again,"the file can only be read",[&] {SetFileAttributesW(target().c_str(),FILE_ATTRIBUTE_READONLY);},[&] {SetFileAttributesW(target().c_str(),FILE_ATTRIBUTE_NORMAL);});
    for(const DWORD share_:{DWORD(FILE_SHARE_READ),DWORD(0)}) {HANDLE h=INVALID_HANDLE_VALUE;after(again,share_?"another program reads the file":"another program holds the file",[&] {h=CreateFileW(target().c_str(),GENERIC_READ,share_,nullptr,OPEN_EXISTING,0,nullptr);},[&] {CloseHandle(h);});}
    after(again,"a folder stands where the half file goes",[&] {fs::create_directories(target()+L".tmp");},[&] {fs::remove_all(target()+L".tmp");});
    after(first,"a file stands where the folder goes",[&] {std::error_code e;fs::remove_all(home()/L"AI_TacticsMod"/L"시나리오",e);std::ofstream(home()/L"AI_TacticsMod"/L"시나리오")<<"x";},[&] {std::error_code e;fs::remove(home()/L"AI_TacticsMod"/L"시나리오",e);});
    after(first,"no original scenario",[&] {fs::rename(home()/L"stress_original",home()/L"stress_away");},[&] {fs::rename(home()/L"stress_away",home()/L"stress_original");});
    {std::thread hand;after(again,"a scanner holds the file for a moment",[&] {const std::wstring at=target();HANDLE h=CreateFileW(at.c_str(),GENERIC_READ,0,nullptr,OPEN_EXISTING,0,nullptr);hand=std::thread([h] {Sleep(50);CloseHandle(h);});},[&] {hand.join();if(!claims())miss("a moment is too long",plain(session::message));});}
    after(again,"the file was broken by hand",[&] {std::ofstream(fs::path(target()),std::ios::binary)<<"broken";},[&] {std::error_code e;for(const auto &f:fs::directory_iterator(share_folder(),e))if(f.path().wstring()==target() && session::file!=old_file)fs::remove(f.path());});
    after(again,"the file was taken away by hand",[&] {fs::remove(target());},[] {});
}
static int saving(unsigned lane=0,unsigned lanes=1) {   // edui1228-31: the cases stand alone, so some lanes share them out; lane 0 has the disk itself too. All lanes = all cases
    unsigned at=0;const auto mine=[&] {return at++%lanes==lane;};
    if(!own_place()) {printf("MISS storage: this is no place for the check\n");return 1;}
    wipe();original();round_trip::start((home()/L"stress_original").wstring());base_state();
    unsigned most=0;for(const Flow &f:flows) {
        prepare(f);now_case=f.name;file_faults::set();const bool said=act(f);const unsigned n=static_cast<unsigned>(file_faults::calls);if(!said)miss("it does not work without a fault",plain(session::message));look_after(f,said,"no fault");most=std::max(most,n);
        printf("  %s: %u calls that change a file | %s\n",f.name,n,plain(session::message).c_str());if(!n)miss("nothing was written");
        for(unsigned k=1;k<=n;++k)for(const unsigned how:{unsigned(file_faults::One),unsigned(file_faults::From)})if(mine())one(f,how,k);
        if(f.before && !f.erase)for(const wchar_t *u:{L".s14scn",L".s14art",L"numbers.txt",L"\\saves\\"})if(mine())one(f,file_faults::None,0,u);
    }
    if(!lane)real_faults();
    wipe();
    for(const auto &k:notes)printf("  fault %u x %s\n",k.second,k.first.c_str());
    printf("  saving: %u cases of %u, %u bad, at most %u calls\n{\"misses\":%u}\n",cases,at,bad,most,bad);return bad?1:0;
}
// ---- broken files
static uint64_t dice;static unsigned roll(unsigned n) {dice^=dice<<13;dice^=dice>>7;dice^=dice<<17;return n?static_cast<unsigned>((dice>>11)%n):0u;}
static std::string bent_text(std::string s) {   // one to four things wrong with it
    static const char *const numbers[]={"-1","0","255","256","65535","65536","2147483647","2147483648","4294967295","4294967296","-2147483649","99999999999999999999","1e9","0x10","","007","3151","356","201","30000"};
    for(unsigned k=1+roll(4);k--;) {
        if(s.empty())return s;const size_t at=(static_cast<size_t>(roll(1u<<30))<<8|roll(256))%s.size();const size_t b=s.rfind('\n',at)==std::string::npos?0:s.rfind('\n',at)+1;size_t e=s.find('\n',at);e=e==std::string::npos?s.size():e+1;
        const std::string line=b<e?s.substr(b,e-b):std::string();
        switch(roll(12)) {
        case 0:s.resize(at);break;                                             // cut off
        case 1:s[at]=static_cast<char>(roll(256));break;
        case 2:case 3:case 4: {size_t d=s.find_first_of("0123456789",at);if(d==std::string::npos)break;size_t f=d;while(f<s.size() && s[f]>='0' && s[f]<='9')++f;s.replace(d,f-d,numbers[roll(static_cast<unsigned>(std::size(numbers)))]);break;}
        case 5:s.insert(b,line);break;                                         // twice
        case 6:s.erase(b,e-b);break;                                           // gone
        case 7:s.erase(b,e-b);s.insert(s.empty()?0:static_cast<size_t>(roll(1u<<30))%s.size(),line);break;   // elsewhere
        case 8:s.insert(at,std::string(1+roll(3000),static_cast<char>(roll(2)?'9':'A'+roll(26))));break;
        case 9:s.insert(at,1,'\0');break;
        case 10:s.insert(at,"\xED\xA0\x80\xFF\xC0");break;                     // no letters of any kind
        default:if(e>b+1)s.resize(b+roll(static_cast<unsigned>(e-b)));break;   // cut in a line
        }
    }
    return s;
}
static std::string bent_bytes(std::string s) {
    for(unsigned k=1+roll(4);k--;) {if(s.empty())return s;const size_t at=(roll(2)?roll(static_cast<unsigned>(std::min<size_t>(s.size(),600))):static_cast<size_t>(roll(1u<<30)))%s.size();
        switch(roll(5)) {case 0:s.resize(at);break;case 1:s[at]=static_cast<char>(roll(256));break;case 2:if(at+4<=s.size()) {static const uint32_t v[]={0,1,0xFFFFFFFFu,0x7FFFFFFFu,0x80000000u,0x10000u,0xFFFFu,3000u};memcpy(&s[at],&v[roll(8)],4);}break;case 3:s[at]=static_cast<char>(s[at]^(1<<roll(8)));break;default:s.insert(at,1+roll(40),static_cast<char>(roll(256)));}}
    return s;
}
static std::map<std::string,std::pair<unsigned,unsigned>> read_;static double slowest;static std::string slow_what;
template<class F> static void timed(const char *what,const F &f) {const auto busy=[] {FILETIME a,b,k,u;GetThreadTimes(GetCurrentThread(),&a,&b,&k,&u);return static_cast<double>((static_cast<uint64_t>(k.dwHighDateTime)<<32|k.dwLowDateTime)+(static_cast<uint64_t>(u.dwHighDateTime)<<32|u.dwLowDateTime))/10000;};const double t=busy();now_case=what;const bool taken=f();const double ms=busy()-t;auto &r=read_[what];++r.first;r.second+=taken;if(ms>slowest) {slowest=ms;slow_what=what;}if(ms>3000)miss("a broken file takes long",std::to_string(ms));++cases;}
static void into_the_world(sedit::EditSet &set) {   // what a new game does with it (presses::replay without its questions)
    using namespace screen;presses::put_back();const sedit::World w=game_world();area_ext::create(w,set,true);base_ext_hooks::begin(w,set,true);const size_t split=sedit::first_deferred(set);std::vector<sedit::Op> rest;
    sedit::apply_structure(w,set,split,&rest);marks::apply_map_marked(w,set);base_ext_hooks::finish(w);fixdefs::apply(w,set);
    for(size_t i=split;i<set.ops.size();++i)if(!sedit::map_level(set.ops[i].kind) && !sedit::load_level(set.ops[i]) && !sedit::treasure_op(set.ops[i].kind))sedit::apply_structure_op(w,set.ops[i]);
    const std::vector<sedit::Op> held=edit::current.ops;edit::current.ops=set.ops;refresh_owners();edit::current.ops=held;
}
static void text_files(const std::vector<std::string> &lists) {
    const std::string ops=lists[roll(static_cast<unsigned>(lists.size()))];const unsigned what=roll(10);
    if(what<6)timed("scenario",[&] {
        sedit::Scenario s;sedit::EditSet from;sedit::parse(ops,from);s.base=1;s.name=L"깨진 파일";s.intro=L"소개\n두 줄";s.year=200;s.month=3;s.fact=1;s.faces[0]=7001;s.face_tags[0]=77;s.edits=from;s.rulers={{3,40}};s.roster={"1 2 3"};
        const std::string t=bent_text(sedit::serialize_scenario(s));sedit::Scenario a,b,c;unsigned skipped=0;if(!sedit::parse_scenario(t,a,&skipped))return false;
        const std::string one=sedit::serialize_scenario(a);if(!sedit::parse_scenario(one,b,&skipped)) {miss("what was read is not read again");return true;}
        const std::string two=sedit::serialize_scenario(b);if(!sedit::parse_scenario(two,c,&skipped) || sedit::serialize_scenario(c)!=two)miss("it never comes to rest",std::to_string(two.size()));
        if(skipped)miss("the editor writes a line it does not read",std::to_string(skipped));
        if(roll(3)==0)into_the_world(a.edits);return true;});
    else if(what==6)timed("mark of a save",[&] {sedit::EditSet s;sedit::parse(ops,s);s.base=1;s.name=L"이름";s.file=L"이름.s14scn";const std::string t=bent_text(sedit::serialize(s));sedit::EditSet a;if(!sedit::parse(t,a))return false;sedit::marker_renamed(a,L"이름.s14scn",L"이름",true,1,L"새.s14scn");std::wstring f;sedit::Scenario out;scenario_of(a,f,out);return true;});
    else if(what==7)timed("numbers",[&] {std::vector<std::pair<unsigned,std::wstring>> r;for(unsigned n=105;n<150;++n)r.push_back({n,L"가 "+std::to_wstring(n)+L".s14scn"});const auto a=sedit::parse_numbers(bent_text(sedit::serialize_numbers(r)));std::vector<std::wstring> f;for(const auto &x:r)f.push_back(x.second);auto v=sedit::assign_numbers(f,a);
        std::sort(v.begin(),v.end());for(size_t i=1;i<v.size();++i)if(v[i] && v[i]==v[i-1])miss("two scenarios have one number",std::to_string(v[i]));return !a.empty();});
    else if(what==8)timed("numbers of pictures",[&] {std::string t;for(unsigned v=7000;v<7999;v+=7)t+=std::to_string(v)+" "+std::to_string(v*131)+"\n";sedit::FaceBook k;k.read(bent_text(t));std::set<uint32_t> tags;for(const auto &e:k.at)if(!sedit::own_face_number(e.first) || !tags.insert(e.second).second)miss("a wrong number of a picture",std::to_string(e.first));return !k.at.empty();});
    else timed("lists of packs, expected values, the screen, recipes",[&] {
        sedit::PackRow r;r.pack=L"묶음";r.file=L"가.s14scn";r.check=99;sedit::parse_pack(bent_text(sedit::pack_text({r,r,r})),true);std::vector<sedit::Expect> e;sedit::parse_expect(bent_text(std::string(sedit::ExpectHeader)+"\n1 2 3 4\n5 6 7 8\n"),e);
        {const std::string t=bent_text("numbers 1 2\r\nrecent 3 4 5\r\nrecent 16777217 9 1\r\n");write_file(panel::view::path(),t);panel::view::loaded=false;panel::view::other.clear();panel::view::load();if(panel::view::nums[0]>2 || panel::view::nums[1]>2 || panel::view::other.size()>400)miss("the screen remembers nonsense");panel::view::loaded=true;}
        std::vector<panel::photo::RecipeLine> v;bool p=false;panel::photo::recipe_lines(bent_text("1 0 500 500 500\r\n2 1 400 400 900\r\nname 그림.png\r\n"),p,v);return true;});
}
static std::vector<screen::shelf_test::Made> made_;static std::string png_,wrapped_,body_;
static void picture_files() {
    const unsigned what=roll(8);const std::wstring at=share_folder()+L"\\깨진 그림.s14art";
    if(what<4)timed("pictures of a scenario",[&] {   // the head, the checks or a picture whose check is right all the same
        std::vector<screen::shelf_test::Made> all=made_;if(roll(2)) {auto &m1=all[roll(static_cast<unsigned>(all.size()))];const unsigned k=roll(2)?0u:2u;std::string &z=m1.part[k];z=bent_bytes(z);uint32_t c[sedit::FaceParts]={};for(unsigned i=0;i<sedit::FaceParts;++i)c[i]=m1.part[i].empty()?0u:sedit::tag_hash(m1.part[i].data(),m1.part[i].size());m1.tag=sedit::face_tag(c);}
        std::string f=screen::shelf_test::file_of(all);if(roll(2))f=bent_bytes(f);if(!write_file(at,f))return false;share::look();bool any=false;
        std::vector<uint32_t> tags;for(const auto &a:share::arts)tags.push_back(a.first);
        for(const uint32_t t:tags)for(unsigned k=0;k<sedit::FaceParts;++k) {std::string z;if(!share::art_bytes(t,k,z))continue;const bool ok=share::picture_ok(z,k);const std::wstring to=share::file_of(t,k);if(!to.empty() && !ok && k!=1)miss("the game is given a picture that is none",std::to_string(t));any=any || ok;
            if(ok) {std::vector<uint8_t> g;art::Image im;if(face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(z.data()),z.size(),g))art::read_page(g.data(),g.size(),0,im);}std::error_code e;if(!to.empty())fs::remove(to,e);}
        return any;});
    else if(what==4)timed("a picture of the player",[&] {const std::wstring p=home()/L"AI_TacticsMod"/L"bent.png";write_file(p,bent_bytes(png_));art::Image im;const bool ok=art::load(p,im);if(ok && im.px.size()!=static_cast<size_t>(im.w)*im.h*4)miss("a picture has the wrong size");return ok;});
    else if(what==5)timed("the body of a scenario",[&] {size_t h=0;std::string out;const std::string b=bent_bytes(wrapped_);if(!scenario_body::unpack(b,h,out))return false;std::string mine=body_;mine[77]^=9;mine[900]^=5;std::string line=scenario_body::make_line(body_,mine),all=wrapped_;library::put_body(all,bent_text(line));return true;});
    else if(what==6)timed("small map of a save",[&] {small_map::Head h{};h.magic=small_map::Magic;h.version=1;std::string s(sizeof(h)+small_map::PictureBytes,'\0');memcpy(&s[0],&h,sizeof(h));write_file(data_folder(L"saves")+L"\\bent"+small_map::Extension,bent_bytes(s));small_map::read_kept();return !small_map::kept.empty();});
    else timed("list of faces of a changed game",[&] {std::string s(4000,'\0');for(char &c:s)c=static_cast<char>(roll(256));std::vector<face_files::Entry> v;return face_files::parse_index(reinterpret_cast<const uint8_t *>(s.data()),s.size(),v);});
}
static uint64_t from_;static unsigned rounds_;
static void tell_crash() {if(!now_case.empty())printf("at storage %s, case %u, first seed %llu\n",now_case.c_str(),cases,static_cast<unsigned long long>(from_));}
static void broken() {   // called with the made-up world ready
    if(!own_place()) {printf("MISS storage: this is no place for the check\n");++bad;return;}
    using namespace screen;wipe();original();restart();const std::vector<std::string> lists=walks::lists(from_,24,60);size_t ops=0,most=0;for(const auto &l:lists) {ops+=l.size();most=std::max(most,l.size());}
    made_={shelf_test::face(1),shelf_test::face(2),shelf_test::cut(3),shelf_test::writing(4,3)};png_=art::png_of(screen::shelf_test::paint(9,120,90));
    body_.assign(6000,'\0');for(size_t i=0;i<body_.size();++i)body_[i]=static_cast<char>(i*i>>5);wrapped_=scenario_body::pack(std::string(0x200,'h'),body_);if(png_.empty() || wrapped_.empty())miss("nothing to break");
    printf("  %zu lists of edits, %zu bytes, the longest %zu\n",lists.size(),ops,most);dice=from_*0x9E3779B97F4A7C15ull|1;
    for(unsigned r=0;r<rounds_;++r) {for(unsigned k=0;k<20;++k)text_files(lists);picture_files();}
    presses::put_back();now_case.clear();wipe();
    for(const auto &k:read_)printf("  %s: %u, still taken %u\n",k.first.c_str(),k.second.first,k.second.second);
    for(const auto &k:notes)printf("  fault %u x %s\n",k.second,k.first.c_str());
    printf("  broken: %u files, %u bad, slowest %.0f ms (%s)\n",cases,bad,slowest,slow_what.c_str());total_misses+=bad;
}
}
