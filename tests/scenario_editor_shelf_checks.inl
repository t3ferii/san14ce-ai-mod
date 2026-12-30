// artmix1226 「시나리오 그림」, pressed through the screen (included in namespace screen of scenario_editor_panel_harness.cpp): the pictures of two scenarios nobody has opened are on
// the boards of faces, cut-ins and writings with their names; looking takes no number and writes nothing; one press takes a picture; a writing stays as it is
// on a name of another length and the battle takes the layout of its own letters; a broken picture and a picture of the player's without all three sizes are told; the save holds the chosen ones and nothing else. A mock check, not an in-game check.
namespace shelf_test {
static art::Image paint(unsigned seed,unsigned wide,unsigned high) {
    art::Image p;p.size(wide,high);for(unsigned y=0;y<high;++y)for(unsigned x=0;x<wide;++x) {const unsigned c=(x/24*7+y/24*13+seed*31)*2654435761u;uint8_t *to=p.at(x,y);to[0]=static_cast<uint8_t>(c>>24);to[1]=static_cast<uint8_t>(c>>16);to[2]=static_cast<uint8_t>(seed*40);to[3]=255;}
    return p;
}
struct Made {std::string part[sedit::FaceParts];uint32_t tag=0;};
static Made made(const art::Parts &p,bool face) {
    Made m1;m1.part[0]=p.large;m1.part[2]=p.small_;if(face)m1.part[1]=p.large;
    uint32_t checks[sedit::FaceParts]={};for(unsigned k=0;k<sedit::FaceParts;++k)if(!m1.part[k].empty())checks[k]=sedit::tag_hash(m1.part[k].data(),m1.part[k].size());
    m1.tag=sedit::face_tag(checks);return m1;
}
static Made face(unsigned seed) {return made(art::cut_parts(paint(seed,512,512)),true);}
static Made cut(unsigned seed) {return made(art::cut_parts(paint(seed,300,400)),false);}
static Made writing(unsigned seed,size_t letters) {return made(art::writing_parts(paint(seed,static_cast<unsigned>(letters)*256,240),letters),false);}
static std::string file_of(const std::vector<Made> &all) {
    std::vector<sedit::ArtPart> rows;std::string body;
    for(const Made &x:all)for(unsigned k=0;k<sedit::FaceParts;++k) {sedit::ArtPart p;p.tag=x.tag;p.part=k;p.size=static_cast<uint32_t>(x.part[k].size());p.check=p.size?sedit::tag_hash(x.part[k].data(),x.part[k].size()):0u;rows.push_back(p);body+=x.part[k];}
    return sedit::art_head(rows)+body;
}
static sedit::Op words(unsigned a,unsigned kind,const wchar_t *t) {return sedit::Op{sedit::OpKind::Text,a,kind,sedit::intern_text(t)};}
static bool put(const std::wstring &stem,const wchar_t *name,std::vector<sedit::Op> ops,const std::vector<std::pair<uint32_t,const Made *>> &pictures,const std::vector<Made> &all) {
    sedit::Scenario s;s.base=s.edits.base=1;s.name=name;s.edits.ops=std::move(ops);for(const auto &p:pictures)s.edits.ops.push_back(sedit::Op{sedit::OpKind::NumberTag,sedit::NumberFace,p.first,p.second->tag});
    return write_file(share_folder()+L"\\"+stem+L".s14scn",sedit::serialize_scenario(s)) && write_file(share_folder()+L"\\"+stem+L".s14art",file_of(all));
}
static size_t files_in(const std::wstring &dir) {size_t n=0;WIN32_FIND_DATAW fd{};HANDLE h=FindFirstFileW((dir+L"\\*.zp").c_str(),&fd);if(h==INVALID_HANDLE_VALUE)return 0;do ++n;while(FindNextFileW(h,&fd));FindClose(h);return n;}
}
static void shelf_checks(const std::wstring &dir,ULONGLONG &now) {
    using namespace sedit;const World w=game_world();
    const size_t steps=edit::undo.size();const auto book=share::book.at;const bool read_was=share::book_read;share::book_read=true;share::book.at.clear();
    const auto redraw=[&]() {++rev;settle(now+=10000);};
    const auto there=[&](unsigned act) {bool yes=false;const auto look=[&](const std::vector<HotRect> &h) {for(const HotRect &x:h)yes=yes || (x.id==HAct && x.arg==act);};look(hots);for(const Surface &f:surfaces)if(f.rev)look(f.hots);return yes;};
    const auto offered=[&](uint32_t tag) {const std::vector<int> &v=row_values[LLookPick];return std::find(v.begin(),v.end(),static_cast<int>(share::board_place(tag)))!=v.end();};
    const auto pick=[&](unsigned list,int value) {
        const std::vector<int> &v=row_values[list];size_t i=0;while(i<v.size() && v[i]!=value)++i;if(i==v.size()) {miss("a picture of the board",static_cast<long long>(list)<<16|value);return;}
        reveal[list]=value;redraw();click(HRow,(list<<16)|static_cast<unsigned>(i),now+=10000);
    };
    const auto pick_tag=[&](uint32_t tag) {pick(LLookPick,static_cast<int>(share::board_place(tag)));};
    const auto name_of=[&](uint32_t tag) {const shelf::Picture *p=shelf::find(tag);return p?p->name:std::wstring();};
    constexpr unsigned Who=27,Tactic=31;uint8_t *p=person_num(w,Who);
    const auto open_faces=[&]() {if(m.look_pick) {if(m.look_part)click(HAct,ActLookPart0,now+=10000);click(HAct,ActLookClose,now+=10000);}set_tab(TabBase);m.people_all=true;m.person=Who;m.page=5;m.id_page=0;m.face_pick=false;redraw();click(HAct,ActFaceGrid,now+=10000);click(HAct,ActFaceKind0+5,now+=10000);redraw();};
    const auto open_tactic=[&](unsigned part) {m.person=-1;m.face_pick=false;set_tab(TabTactic);m.tactic=Tactic;m.look_pick=true;m.look_part=0;redraw();
        const bool words=part==LookLetterTactic || part==LookLetterShared || part==LookLetterFile;unsigned first=0;   // as the player does it: a press on the picture (or the writing) opens the board it came from, then the tab
        for(unsigned k=words?LookLetterTactic:LookCutTactic;k<=static_cast<unsigned>(words?LookLetterFile:LookCutFile) && !first;++k)if(there(ActLookPart0+k))first=k;
        if(!first) {miss("the picture opens a board",part);return;}
        click(HAct,ActLookPart0+first,now+=10000);redraw();if(first!=part)click(HAct,ActLookPart0+part,now+=10000);redraw();
    };
    size_t numbers=0;
    // ---- whatever .s14art files lie beside this program (a copy of real ones, when somebody put them there): only looked at
    LARGE_INTEGER hz{},t0{},t1{};QueryPerformanceFrequency(&hz);QueryPerformanceCounter(&t0);shelf::look();QueryPerformanceCounter(&t1);const size_t real=shelf::files.size();
    if(real)printf("  reading the folder: %.1f ms\n",static_cast<double>(t1.QuadPart-t0.QuadPart)*1000.0/static_cast<double>(hz.QuadPart));
    open_faces();shot(dir,L"8s_0_faces");if(!real && !row_values[LLookPick].empty())miss("pictures from nowhere");
    if(real) {
        size_t n=0,named=0;for(const shelf::File &f:shelf::files)for(const shelf::Picture &x:f.pictures) {++n;named+=x.name.compare(0,3,std::wstring(shelf::kind_word(x.kind))+L" ")!=0;}
        printf("  real files: %zu, pictures %zu, with a name %zu\n",real,n,named);if(named!=n)miss("a real picture without a name",static_cast<long long>(n-named));
        const std::vector<const shelf::Picture *> f=shelf::list(shelf::Face),c=shelf::list(shelf::Cut),t=shelf::list(shelf::Writing);printf("  on the boards: %zu faces, %zu cut-ins and faces, %zu writings\n",f.size(),c.size(),t.size());
        click(HAct,ActShelfFrom,now+=10000);shot(dir,L"8s_1_scenarios");click(HAct,ActShelfFrom,now+=10000);
        open_tactic(LookCutShared);shot(dir,L"8s_2_cuts");if(!share::book.at.empty())miss("looking took a number",static_cast<long long>(share::book.at.size()));
        open_tactic(LookLetterShared);shot(dir,L"8s_3_writings");numbers=share::book.at.size();   // 전법 글씨, the tab before it, makes the writing of the name: that one has a number
    }
    unsigned read_so_far=shelf::reads;QueryPerformanceCounter(&t0);shelf::look();QueryPerformanceCounter(&t1);if(shelf::reads!=read_so_far)miss("files that did not change are not read again",shelf::reads);
    if(real)printf("  and once more: %.1f ms\n",static_cast<double>(t1.QuadPart-t0.QuadPart)*1000.0/static_cast<double>(hz.QuadPart));
    // ---- two scenarios nobody opened here. Both give the number 7000 to another picture; one picture is in both.
    using shelf_test::Made;const Made fa=shelf_test::face(1),fb=shelf_test::face(2),both=shelf_test::face(3),ca=shelf_test::cut(4),cb=shelf_test::cut(5),wa=shelf_test::writing(6,4),bad=shelf_test::face(7),alone=shelf_test::writing(8,2);
    {
        std::vector<Op> a{Op{OpKind::PersonNew,FirstNewPerson,0,1},shelf_test::words(FirstNewPerson,TextSurname,L"가"),shelf_test::words(FirstNewPerson,TextGiven,L"장수"),Op{OpKind::PersonFieldSet,FirstNewPerson,FieldFace,7000},Op{OpKind::PersonFieldSet,12,FieldFace,7001},
            shelf_test::words(40,TextTacticName,L"번개치기"),Op{OpKind::TacticDef,40,TacticFieldCutFace,7002},Op{OpKind::TacticDef,40,TacticFieldLetter,7003}};
        std::vector<Op> b{Op{OpKind::PersonNew,FirstNewPerson,0,1},shelf_test::words(FirstNewPerson,TextSurname,L"나"),shelf_test::words(FirstNewPerson,TextGiven,L"장수"),Op{OpKind::PersonFieldSet,FirstNewPerson,FieldFace,7000},Op{OpKind::PersonFieldSet,13,FieldFace,7004},Op{OpKind::PersonFieldSet,14,FieldFace,7005},
            shelf_test::words(41,TextTacticName,L"화공"),Op{OpKind::TacticDef,41,TacticFieldCutFace,7001}};
        if(!shelf_test::put(L"시험 가",L"시험 가",a,{{7000u,&fa},{7001u,&both},{7002u,&ca},{7003u,&wa}},{fa,both,ca,wa}) || !shelf_test::put(L"시험 나",L"시험 나",b,{{7000u,&fb},{7004u,&both},{7005u,&bad},{7001u,&cb}},{fb,both,bad,cb,alone}))miss("the two scenarios of the check");
        std::string x;const std::wstring file=share_folder()+L"\\시험 나.s14art";   // one picture of the second has a wrong byte
        if(read_file(file,x)) {const size_t at=x.find(bad.part[0].substr(0,64));const size_t third=x.find(bad.part[0].substr(bad.part[0].size()/2,64));(void)at;if(third!=std::string::npos)x[third]^=0x55;write_file(file,x);}
    }
    const size_t loose=shelf_test::files_in(data_folder(L"faces"))+shelf_test::files_in(data_folder(L"made"));
    // ---- faces
    open_faces();shot(dir,L"8s_4_faces");
    if(shelf::reads!=read_so_far+2)miss("only the two new files are read",static_cast<long long>(shelf::reads)-read_so_far);
    if(shelf::files.size()!=real+2)miss("both scenarios are read",static_cast<long long>(shelf::files.size()));
    for(const Made *x:{&fa,&fb,&both,&bad})if(!offered(x->tag))miss("a face of a scenario nobody opened is offered",x->tag);
    for(const Made *x:{&ca,&cb,&wa,&alone})if(offered(x->tag))miss("a picture of a tactic is no face",x->tag);
    {const std::vector<int> &v=row_values[LLookPick];if(std::count(v.begin(),v.end(),static_cast<int>(share::board_place(both.tag)))!=1)miss("a picture two scenarios have is there once");}
    if(name_of(fa.tag)!=L"가장수" || name_of(fb.tag)!=L"나장수")miss("each has the name its own scenario gives it");
    if(name_of(both.tag)!=person_name(w,12) && name_of(both.tag)!=person_name(w,13))miss("an officer of the original has his name");
    if(name_of(ca.tag)!=L"번개치기" || name_of(cb.tag)!=L"화공" || name_of(wa.tag)!=L"번개치기")miss("the pictures of a tactic have its name");
    {const shelf::Picture *x=shelf::find(alone.tag);if(!x || x->kind!=shelf::Writing)miss("a writing nobody speaks of is known by its shape",x?x->kind:0);}
    {std::vector<std::uint8_t> px;if(!faces_read::decode(ArtShelf+share::board_place(fa.tag),px) || px.size()!=face_files::kPixelBytes || !faces_read::decode(ArtShelf+share::board_place(wa.tag),px) || px.size()!=face_files::kPixelBytes+1)miss("a picture is drawn straight out of its file",static_cast<long long>(px.size()));}
    if(share::book.at.size()!=numbers)miss("looking takes no number",static_cast<long long>(share::book.at.size()));
    if(shelf_test::files_in(data_folder(L"faces"))+shelf_test::files_in(data_folder(L"made"))!=loose)miss("looking writes no file");
    search[LLookPick]=L"나장수";redraw();if(row_values[LLookPick].empty() || row_values[LLookPick][0]!=static_cast<int>(share::board_place(fb.tag)))miss("found by name");search[LLookPick].clear();redraw();
    // one scenario alone
    click(HAct,ActShelfFrom,now+=10000);if(!m.shelf_open)miss("the list of scenarios opens");shot(dir,L"8s_5_which");
    {int at=0;for(size_t i=0;i<shelf::files.size();++i)if(shelf::files[i].title==L"시험 가")at=static_cast<int>(i)+1;pick(LShelf,at);}redraw();
    if(m.shelf_open || !offered(fa.tag) || !offered(both.tag) || offered(fb.tag) || row_values[LLookPick].size()!=2)miss("the pictures of one scenario",static_cast<long long>(row_values[LLookPick].size()));
    click(HAct,ActShelfFrom,now+=10000);if(!people_escape() || m.shelf_open || !m.face_pick)miss("Esc closes the list first");
    click(HAct,ActShelfFrom,now+=10000);pick(LShelf,0);redraw();if(!offered(fb.tag))miss("all of them again");
    // taking one
    const unsigned face_was=face_of(p);pick_tag(fa.tag);
    if(!own_face_number(face_of(p)) || share::tag_of(face_of(p))!=fa.tag || !share::there(face_of(p)))miss("a face is taken",face_of(p));if(share::book.at.size()!=numbers+1)miss("one number for one picture",static_cast<long long>(share::book.at.size()));
    const uint32_t first=face_of(p);redraw();shot(dir,L"8s_6_taken");pick_tag(fb.tag);if(share::tag_of(face_of(p))!=fb.tag || face_of(p)==first)miss("the other scenario's, which had the same number there",face_of(p));
    {const unsigned held=face_of(p);session::message.clear();pick_tag(bad.tag);if(face_of(p)!=held || session::message.find(L"깨져")==std::wstring::npos)miss("a broken picture is told and not taken",face_of(p));}
    click(HAct,ActFaceKind0+4,now+=10000);redraw();{const auto cells=[&]() {size_t n=0;for(const HotRect &r:hots)n+=r.id==HFaceCell;for(const Surface &f:surfaces)if(f.rev)for(const HotRect &r:f.hots)n+=r.id==HFaceCell;return n;};if(cells())miss("신무장 그림 has only those of the game's tool",static_cast<long long>(cells()));}
    click(HAct,ActFaceGridClose,now+=10000);redraw();shot(dir,L"8s_7_his_face");
    // ---- the cut-in
    open_tactic(LookCutShared);shot(dir,L"8s_8_cuts");
    for(const Made *x:{&ca,&cb,&fa,&both})if(!offered(x->tag))miss("cut-ins and faces for a cut-in",x->tag);
    if(offered(wa.tag) || offered(alone.tag))miss("a writing is no cut-in");
    {const std::vector<int> &v=row_values[LLookPick];const auto at=[&](uint32_t tag) {return std::find(v.begin(),v.end(),static_cast<int>(share::board_place(tag)))-v.begin();};if(at(cb.tag)>at(fa.tag))miss("the cut-ins stand first");}
    {const size_t before=edit::undo.size();pick_tag(cb.tag);const uint32_t n=read_tactic(w,Tactic,TacticFieldCutFace);if(share::tag_of(n)!=cb.tag || edit::undo.size()!=before+1 || m.look_part)miss("a cut-in is taken in one step",n);
     const tactic_art::Pick c=tactic_art::cut_of(Tactic);if(c.kind!=tactic_art::KindLarge || c.number!=static_cast<int>(n))miss("the battle asks for it",c.number);redraw();shot(dir,L"8s_9_cut_taken");
     if(!there(ActLookPart0+LookCutShared))miss("its board opens where it came from");}
    open_tactic(LookCutShared);pick_tag(fa.tag);if(share::tag_of(read_tactic(w,Tactic,TacticFieldCutFace))!=fa.tag)miss("a face of a scenario as the cut-in");open_tactic(LookCutShared);pick_tag(cb.tag);
    // ---- the writing: four letters on a name of another length. The battle shows places of 256 one by one, so the picture stays whole and says how many there are (artmix1226-6)
    open_tactic(LookLetterShared);shot(dir,L"8s_a_writings");if(!offered(wa.tag) || !offered(alone.tag) || offered(ca.tag) || offered(fa.tag))miss("only writings");
    const auto places=[&](uint32_t number) {std::string z;std::vector<uint8_t> g;art::Image page;return share::art_bytes(share::tag_of(number),0,z) && face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(z.data()),z.size(),g) && art::read_page(g.data(),g.size(),0,page)?art::places_in(page):0u;};
    const tactic_art::CountFn count_was=tactic_art::next_count;tactic_art::next_count=[](Obj name,int,char)->int {int n=0;while(n<4 && field<uint16_t>(name,static_cast<unsigned>(n)*2))++n;return n;};   // AC4B30
    const auto layout_for=[&](unsigned id) {return tactic_art::hook_count(tactic_at(w,id)+off::TacticName,-1,1);};   // 36C670: 00_86_01_unique_offset_txt_<answer>
    for(const wchar_t *name:{L"화공",L"대화공",L"대화공진"})for(const Made *x:{&wa,&alone}) {
        set_tab(TabTactic);apply_tactic_name(w,shelf_test::words(Tactic,TextTacticName,name));open_tactic(LookLetterShared);pick_tag(x->tag);
        const uint32_t n=read_tactic(w,Tactic,TacticFieldLetter);const int has=x==&wa?4:2;
        if(!own_face_number(n) || share::tag_of(n)!=x->tag || places(n)!=static_cast<unsigned>(has))miss("the writing stays as it is",static_cast<long long>(std::wcslen(name))<<8|places(n));
        if(layout_for(Tactic)!=has)miss("the battle has a place for each letter of the picture",static_cast<long long>(std::wcslen(name))<<8|layout_for(Tactic));
    }
    {   // the writing of another tactic of the original: its picture has the letters of its first name, whatever the scenario calls it now
        constexpr unsigned Other=40;const int own_=static_cast<int>(tactic_name(w,Other).size());const size_t kept=edit::undo.size();set_tactic_art(Tactic,{{TacticFieldLetter,LetterLook},{TacticFieldLook,Other}});
        if(own_<2 || layout_for(Tactic)!=own_)miss("another tactic's writing",static_cast<long long>(own_)<<8|layout_for(Tactic));
        if(layout_for(Other)!=own_)miss("a tactic nobody touched",layout_for(Other));
        if(!live_keyed({shelf_test::words(Other,TextTacticName,own_==2?L"네글자로":L"둘")},tactic_pieces(w,Other)))miss("the other tactic gets a name");if(tactic_name(w,Other).size()==static_cast<size_t>(own_) || layout_for(Tactic)!=own_)miss("the picture does not change with the name",static_cast<long long>(own_)<<8|layout_for(Tactic));
        while(edit::undo.size()>kept)undo_last();
    }
    tactic_art::next_count=count_was;
    for(const uint8_t kind:{uint8_t(0x59),uint8_t(0x06)}) {   // audit1226-2: what picture_ok lets through can be read (BC1 was not, so such a picture of another mod's folder stayed behind)
        std::string g=art::page_head(1024,256);g.resize(art::PageHead);g[0x21]=static_cast<char>(kind);static const uint8_t red[8]={0,0xF8,0,0,0,0,0,0};
        for(unsigned k=0;k<1024*256/16;++k)g.append(reinterpret_cast<const char *>(red),8);
        const uint32_t all=static_cast<uint32_t>(g.size());memcpy(&g[8],&all,4);art::Image out;
        if(!share::picture_ok(art::zp1_of(g),0))miss("a BC1 picture is let through",kind);
        if(!art::read_page(reinterpret_cast<const uint8_t *>(g.data()),g.size(),0,out) || out.w!=1024 || out.h!=256 || out.at(1023,255)[0]!=255 || out.at(1023,255)[1] || out.at(1023,255)[3]!=255)miss("and read",kind);
        g.resize(g.size()-8);if(art::read_page(reinterpret_cast<const uint8_t *>(g.data()),g.size(),0,out))miss("a short one is not",kind);
    }
    {   // audit1226-2: a scenario of 자료실 with pictures of its own brings them, under the rules of the scenario itself; a file of that name that is not ours stays
        const std::wstring root=game_folder()+L"\\AI_TacticsMod\\assets",up=root+L"\\scenarios",from=up+L"\\battles",to=share_folder()+L"\\";for(const auto *d:{&root,&up,&from})CreateDirectoryW(d->c_str(),nullptr);
        const auto had=packs::given;const bool did=packs::done[0];const std::string a[3]={shelf_test::file_of({shelf_test::face(71)}),shelf_test::file_of({shelf_test::face(72)}),shelf_test::file_of({shelf_test::face(73)})};
        const auto give=[&](unsigned k) {
            Scenario s;s.base=s.edits.base=1;s.name=L"시험 그림";s.intro=L"판 "+std::to_wstring(k);const std::string text=serialize_scenario(s);char line[24];snprintf(line,sizeof(line),"%016llx ",static_cast<unsigned long long>(file_check(text)));
            write_file(from+L"\\시험 그림.s14scn",text);write_file(from+L"\\시험 그림.s14art",a[k]);write_file(from+L"\\list.txt",std::string("san14-scenario-pack 1\n")+line+utf8(L"시험 그림.s14scn")+"\n");
            packs::done[0]=false;packs::look();return text;
        };
        const auto is=[&](const wchar_t *f,const std::string &want) {std::string t;return read_file(to+f,t) && t==want;};const auto none=[&](const wchar_t *f) {return GetFileAttributesW((to+f).c_str())==INVALID_FILE_ATTRIBUTES;};
        write_file(to+L"시험 그림.s14art","theirs");const std::string one=give(0);
        if(!is(L"시험 그림.s14scn",one) || !is(L"시험 그림.s14art","theirs") || !is(L"시험 그림 (그림).s14art",a[0]))miss("pictures given beside a file of the player's",0);
        DeleteFileW((to+L"시험 그림.s14art").c_str());const std::string two=give(1);
        if(!is(L"시험 그림.s14scn",two) || !is(L"시험 그림.s14art",a[1]))miss("a new version brings its pictures",1);
        write_file(to+L"시험 그림.s14scn",two+"# mine\n");give(2);
        if(!is(L"시험 그림.s14scn",two+"# mine\n") || !is(L"시험 그림.s14art",a[1]) || none(L"새 시험 그림.s14scn") || !is(L"새 시험 그림.s14art",a[2]))miss("a changed one keeps its pictures, the new one has its own",2);
        {   // cast1228-7: pictures of over 64 MB (faces for every officer of a scenario) are given whole, and not again when they are there
            const auto grown=[&](const std::wstring &at,uint64_t size) {
                HANDLE h=CreateFileW(at.c_str(),GENERIC_WRITE,0,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);if(h==INVALID_HANDLE_VALUE)return false;
                LARGE_INTEGER p{};p.QuadPart=static_cast<long long>(size);const bool ok=SetFilePointerEx(h,p,nullptr,FILE_BEGIN) && SetEndOfFile(h);CloseHandle(h);return ok;};
            const std::wstring big=from+L"\\시험 그림.s14art",here=to+L"시험 그림.s14art";share::Stamp s,t;constexpr uint64_t size=(70ull<<20)+5;
            write_file(big,a[0]);if(!grown(big,size))miss("a big file to try with",3);
            DeleteFileW(here.c_str());if(!packs::give_art(big,share_folder(),L"시험 그림.s14scn",true) || !share::stamp_of(here,s) || s.size!=size || !packs::same_file(big,here))miss("pictures of over 64 MB are given whole",3);
            Sleep(20);if(!packs::give_art(big,share_folder(),L"시험 그림.s14scn",true) || !share::stamp_of(here,t) || !(s==t))miss("the same pictures are not written again",3);
            std::vector<ArtPart> rows;if(!share::read_art_head(here,size,rows) || rows.size()!=FaceParts)miss("and the editor reads them",3);
            grown(here,size-1);if(packs::same_file(big,here))miss("another size is another file",3);
            if(!packs::give_art(from+L"\\없음.s14art",share_folder(),L"시험 그림.s14scn",true))miss("a scenario without pictures is given",3);
        }
        for(const wchar_t *f:{L"시험 그림.s14scn",L"시험 그림.s14art",L"시험 그림 (그림).s14art",L"새 시험 그림.s14scn",L"새 시험 그림.s14art"})DeleteFileW((to+f).c_str());
        for(const wchar_t *f:{L"\\list.txt",L"\\시험 그림.s14scn",L"\\시험 그림.s14art"})DeleteFileW((from+f).c_str());
        packs::given=had;packs::done[0]=did;write_file(packs::record(),pack_text(had));
    }
    {   // a picture of the player's: each letter in a place of its own, whatever the name is
        const wchar_t *const words[]={L"불",L"화공",L"대화공",L"재조지은"};
        for(unsigned k=0;k<4;++k)for(size_t name=1;name<=4;++name) {
            art::Image line,out;art::name_parts(words[k],false,&line);const art::Image t=art::trimmed(line);const art::Letters l=art::letters_in(t,name);const art::Parts q=art::writing_parts(line,name);std::vector<uint8_t> g;
            if(l.n!=k+1 || !q.good() || !face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(q.large.data()),q.large.size(),g) || !art::read_page(g.data(),g.size(),0,out)) {miss("the letters of a picture are counted",static_cast<long long>(k+1)<<8|l.n);continue;}
            unsigned cut=0,full=0;for(unsigned c=0;c<4;++c) {bool ink=false;for(unsigned y=0;y<out.h;++y)for(unsigned x=0;x<256;++x) {const bool on=out.at(c*256+x,y)[3]>8;ink=ink || on;cut+=on && (x<2 || x>253);}full+=ink;}
            if(cut || full!=k+1 || art::places_in(out)!=std::max(2u,k+1))miss("no letter stands over the edge of its place",static_cast<long long>(k+1)<<16|full<<8|std::min(255u,cut));
        }
    }
    shot(dir,L"8s_b_writing_taken");
    // ---- a picture of the game's own tool: with all three sizes it is a cut-in and is saved; with two it is told
    const auto own=[&](unsigned n,const Made &x,bool middle) {for(unsigned k=0;k<FaceParts;++k)if(k!=1 || middle) {const std::wstring f=share::own_file(FirstOwnFace+n,k);CreateDirectoryW(share::own_folder().c_str(),nullptr);CreateDirectoryW(f.substr(0,f.rfind(L'\\')).c_str(),nullptr);if(!write_file(f,x.part[k]))miss("a picture of the tool",n);}};
    const Made mine=shelf_test::face(11),half=shelf_test::face(12);own(5,mine,true);own(6,half,false);
    if(!share::sizes_missing(7005).empty() || share::sizes_missing(7006)!=L"중")miss("which size is missing");
    {   // audit1226-8: a number that was asked before its file came, another picture under a number that is shown, and a file that went away
        const auto on_page=[&](unsigned n) {std::vector<uint8_t> px;for(unsigned k=0;k<2;++k) {const uint8_t *at=faces_read::get(FirstOwnFace+n);faces_read::collect();if(at)px.assign(at,at+face_files::kPixelBytes);}const uint8_t *at=faces_read::get(FirstOwnFace+n);px.clear();if(at)px.assign(at,at+face_files::kPixelBytes);return px;};
        const LONG state_was=InterlockedExchange(&faces_read::state,2);const std::wstring folder_was=faces_read::own_folder;   // the worker of the page, without the archives of the game
        {const std::wstring f=share::own_file(FirstOwnFace+30,2);faces_read::own_folder=f.substr(0,f.rfind(L'\\')+1);if(faces_read::own_path(30)!=f)miss("the reader and the editor name the same file");}
        const ULONGLONG retry=faces_read::RetryMs;faces_read::RetryMs=~0ull;const Made late=shelf_test::face(21),other=shelf_test::face(22);
        if(!on_page(30).empty())miss("no file, no picture");own(30,late,true);if(!on_page(30).empty())miss("without a look at the folders the page waits");
        share::look();const auto a1=on_page(30);if(a1.empty())miss("a file put in while the game runs is shown after a look at the folders");
        own(30,other,true);share::look();const auto a2=on_page(30);if(a2.empty() || a2==a1)miss("another picture under the same number is shown");
        for(unsigned k=0;k<FaceParts;++k)DeleteFileW(share::own_file(FirstOwnFace+30,k).c_str());share::look();if(!on_page(30).empty())miss("a file that went away leaves no picture");
        own(30,late,true);faces_read::RetryMs=0;Sleep(20);if(on_page(30)!=a1)miss("a page that stays open finds the file by itself");
        for(unsigned k=0;k<FaceParts;++k)DeleteFileW(share::own_file(FirstOwnFace+30,k).c_str());faces_read::RetryMs=retry;share::look();
        // editor.faces: the group board and the report get the same file (audit1226-1)
        wchar_t at[1024]{};const uint32_t n=share::small_file(first,at,1024);if(!n || n!=std::wcslen(at) || share::reader_path(first)!=at || GetFileAttributesW(at)==INVALID_FILE_ATTRIBUTES)miss("the file of a scenario's face for the other DLLs",n);
        if(share::small_file(first,at,n) || share::small_file(first,nullptr,1024))miss("no room, no place: 0");if(share::small_file(27,at,1024))miss("no number of ours: 0");
        unsigned free_one=LastOwnFace;while(free_one>FirstOwnFace && share::shown(free_one))--free_one;if(share::small_file(free_one,at,1024))miss("a number without a picture: 0",free_one);
        InterlockedExchange(&faces_read::state,state_was);faces_read::own_folder=folder_was;
    }
    open_tactic(LookCutFace);session::message.clear();
    {Event e{};e.id=HFaceCell;e.arg=7005;e.about=about_of(AbTactic,Tactic);people_press(e,now);if(read_tactic(w,Tactic,TacticFieldCutFace)!=7005 || share::tag_of(7005)!=mine.tag || session::message.find(L"신무장 그림")!=std::wstring::npos)miss("the player's own picture as the cut-in");
     e.arg=7006;e.about=about_of(AbPerson,Who);people_press(e,now);if(face_of(p)!=7006 || session::message.find(L"「중」")==std::wstring::npos)miss("the missing size is told",face_of(p));redraw();}
    // ---- the save: what is used and nothing else, whoever it came from
    {
        open_faces();pick_tag(fb.tag);Scenario s;s.base=s.edits.base=1;s.name=L"섞은 것";s.edits.ops=edit::current.ops;s.edits.ops.push_back(Op{OpKind::PersonFieldSet,15,FieldFace,7006});
        static uint32_t seed=77;give_tags(s.edits.ops,[]() {return seed+=2654435761u;},&share::tag_of);if(untagged(s.edits.ops,NumberFace)!=1)miss("the one without all sizes is counted",untagged(s.edits.ops,NumberFace));
        unsigned pictures=0;const std::wstring file=share_folder()+L"\\섞은 것.s14scn";if(!write_file(file,serialize_scenario(s)) || !share::write_art(file,s,pictures))miss("the mixed scenario is not saved");
        std::set<uint32_t> want,have;for(const auto &t:tags_of(s.edits.ops,NumberFace))want.insert(t.second);{const auto f=share::art_files.find(share_folder()+L"\\섞은 것.s14art");if(f!=share::art_files.end())for(const auto &x:f->second.parts)have.insert(x.tag);}
        if(have!=want || !have.count(fb.tag) || !have.count(mine.tag) || have.count(both.tag) || have.count(ca.tag) || have.count(cb.tag))miss("only what is used",static_cast<long long>(have.size()));
        printf("  the mixed file: %zu pictures of the %zu on the boards\n",have.size(),shelf::list(shelf::Cut).size()+shelf::list(shelf::Writing).size());
    }
    {   // audit1226-2: what the editor alone says is missing (scenario_editor_dll.cpp alone)
        const auto table=::marks::harness_table;const unsigned cap=live_stat_cap();static San14TerrainMarksV2 ground{};
        ::marks::harness_table=nullptr;live_stat_cap()=StatCapBase;::alone::asked=0;if(::alone::missing()!=7)miss("no menu line, no ground, no 200",::alone::missing());
        ::marks::harness_table=&ground;live_stat_cap()=StatCapWide;::alone::asked=1;if(::alone::missing())miss("nothing is missing",::alone::missing());
        ::marks::harness_table=table;live_stat_cap()=cap;
    }
    // ---- as it was
    m.face_pick=false;m.look_pick=false;m.look_part=0;m.face_kind=0;m.shelf_open=false;m.shelf_from.clear();
    for(const wchar_t *f:{L"시험 가",L"시험 나",L"섞은 것"})for(const wchar_t *e:{L".s14scn",L".s14art"})DeleteFileW((share_folder()+L"\\"+f+e).c_str());
    for(unsigned n:{5u,6u})for(unsigned k=0;k<FaceParts;++k)DeleteFileW(share::own_file(FirstOwnFace+n,k).c_str());
    while(edit::undo.size()>steps)undo_last();
    if(face_of(p)!=face_was)miss("되돌리기 brings his face back",face_of(p));
    share::book.at=book;share::book_read=read_was;share::look();shelf::look();m.person=-1;m.tactic=0;m.people_all=false;set_tab(TabBase);redraw();
}
