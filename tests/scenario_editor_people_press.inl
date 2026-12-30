// te1223: what a player makes himself, pressed through the screen (included in namespace screen of scenario_editor_panel_harness.cpp): a new trait from another
// one, name, colour, text, effect; a new tactic; a new officer with name, face, voice, 열전; one 되돌리기 each; deleting; the edits written and read back.
static std::vector<uint8_t> bytes_of(uint8_t *o,size_t from,size_t to) {return o?std::vector<uint8_t>(o+from,o+to):std::vector<uint8_t>();}
static void people_checks(const std::wstring &dir,ULONGLONG &now) {
    const sedit::World w=game_world();
    const auto pick=[&](unsigned list,int value) {
        const std::vector<int> &v=row_values[list];size_t i=0;while(i<v.size() && v[i]!=value)++i;if(i==v.size()) {miss("a row of the list",static_cast<long long>(list)<<16|value);return;}
        reveal[list]=value;++rev;settle(now+=10000);click(HRow,(list<<16)|static_cast<unsigned>(i),now+=10000);
    };
    const auto wipe=[&]{m.text.clear();m.caret=0;};
    const auto write=[&](unsigned field,unsigned kind,const wchar_t *t) {click(HName,(field<<8)|kind,now+=10000);if(m.text_field!=field)miss("a text box opens",static_cast<long long>(field)<<8|kind);wipe();type(t,now+=10000);};
    const auto same_after_file=[&](const char *what) {   // the file holds all of it
        sedit::EditSet back_in;unsigned skipped=0;sedit::EditSet out=edit::current;
        if(!sedit::parse(sedit::serialize(out),back_in,&skipped) || skipped || back_in.ops.size()!=out.ops.size()) {miss(what,skipped);return;}
        for(size_t i=0;i<out.ops.size();++i) {
            const sedit::Op &a=out.ops[i],&b=back_in.ops[i];
            if(a.kind!=b.kind || a.a!=b.a || a.b!=b.b || (a.kind==sedit::OpKind::Text?sedit::text_of(a.c)!=sedit::text_of(b.c):a.c!=b.c)) {miss(what,static_cast<long long>(i));return;}
        }
    };
    const size_t steps=edit::undo.size(),ops=edit::current.ops.size();
    const auto undo_to=[&](size_t n) {while(edit::undo.size()>n)undo_last();settle(now+=10000);};
    // ---- 개성
    set_tab(TabTrait);m.trait=0;m.full_page=false;settle(now+=10000);
    const unsigned id=sedit::free_new_trait(w);if(!id)miss("a free trait number");if(w.valid(sedit::trait_at(w,id)))miss("a blank new trait is dead, as in the game (235C10)",id);
    const std::vector<uint8_t> trait_was=bytes_of(sedit::trait_at(w,id),0x10,0xC0);
    click(HAct,ActNewTrait,now+=10000);if(m.copy_pick!=CopyNewTrait)miss("새 개성 asks what to start from",m.copy_pick);
    pick(LCopyPick,5);if(m.trait!=id || edit::undo.size()!=steps+1)miss("a new trait opens, one step",m.trait);
    shot(dir,L"80_new_trait");
    uint8_t *t=sedit::trait_at(w,id);
    for(unsigned f:{0u,1u,5u,6u})if(sedit::read_trait_field(t,f)!=sedit::read_trait_field(sedit::trait_at(w,5),f))miss("it starts as the chosen one",f);
    write(TfTrait,0,L"화염장군");if(sedit::trait_name(w,id)!=L"화염장군")miss("its name");
    click(HAct,ActColor0+3,now+=10000);if(t[0xBE]!=3)miss("황금",t[0xBE]);click(HAct,ActColor0+2,now+=10000);if(t[0xBE]!=2)miss("적",t[0xBE]);
    // 누구에게 fills itself, a cleared first effect takes the second one's place
    click(HPick,0x100,now+=10000);if(m.trait_pick_field!=0)miss("언제 opens its list",m.trait_pick_field);pick(LTraitCondPick,9);
    if(sedit::read_trait_field(t,0)!=9 || !sedit::read_trait_field(t,2) || !sedit::read_trait_field(t,1))miss("a 둘레 condition gets its range and receivers",sedit::read_trait_field(t,2));
    click(HPick,0x105,now+=10000);pick(LTraitCondPick,5);
    if(!sedit::read_trait_field(t,7)) {click(HPick,0x107,now+=10000);pick(LTraitCondPick,62);}
    if(sedit::read_trait_field(t,7)!=62 || !sedit::read_trait_field(t,8))miss("a second effect with a value",sedit::read_trait_field(t,8));
    shot(dir,L"81_trait_two");
    {const size_t before=edit::undo.size();click(HPick,0x187,now+=10000);if(sedit::read_trait_field(t,7) || sedit::read_trait_field(t,8) || edit::undo.size()!=before+1)miss("× takes the second effect away",sedit::read_trait_field(t,7));undo_last();if(sedit::read_trait_field(t,7)!=62)miss("× undone");settle(now+=10000);}
    const std::wstring by_rule=shown_text(sedit::TextTraitDesc,id);if(by_rule.empty())miss("a sentence of its own");
    write(TfText,sedit::TextTraitDesc,L"불길 속에서 태어난 장수.");if(shown_text(sedit::TextTraitDesc,id)!=L"불길 속에서 태어난 장수." || !written_by_hand(sedit::TextTraitDesc,id))miss("the player's description");
    {const int v=sedit::read_trait_field(t,6);click(HPlus,0x106,now+=10000);if(sedit::read_trait_field(t,6)==v)miss("얼마나 steps",v);if(shown_text(sedit::TextTraitDesc,id)!=L"불길 속에서 태어난 장수.")miss("the description stays when the effect changes");}
    shot(dir,L"82_trait_words");same_after_file("the new trait in the file");
    click(HAct,ActTextOff+sedit::TextTraitDesc,now+=10000);if(written_by_hand(sedit::TextTraitDesc,id) || shown_text(sedit::TextTraitDesc,id).empty())miss("저절로 쓰기");
    click(HAct,ActFull,now+=10000);if(!m.full_page)miss("자세히");shot(dir,L"83_trait_full");click(HAct,ActEasy,now+=10000);
    click(HAct,ActDropThing,now+=10000);if(!m.trait)miss("지우기 asks first");click(HAct,ActDropThing,now+=100);if(m.trait || !sedit::trait_name(w,id).empty() || edit::current.ops.size()!=ops)miss("the trait is gone with its edits",static_cast<long long>(edit::current.ops.size()));
    undo_last();if(sedit::trait_name(w,id)!=L"화염장군")miss("지우기 undone");
    undo_to(steps);if(edit::current.ops.size()!=ops || bytes_of(sedit::trait_at(w,id),0x10,0xC0)!=trait_was)miss("the number is free again as it was",static_cast<long long>(edit::current.ops.size()));
    // ---- 전법
    set_tab(TabTactic);m.tactic=0;settle(now+=10000);
    const unsigned tid=sedit::free_tactic(w);if(!tid)miss("a free tactic number");
    const std::vector<uint8_t> tactic_was=bytes_of(sedit::tactic_at(w,tid),0x10,0x70);
    click(HAct,ActNewTactic,now+=10000);for(int v:row_values[LCopyPick])if(empty_tactic(sedit::tactic_at(w,static_cast<unsigned>(v))))miss("an unused number of the game is nothing to start from",v);
    pick(LCopyPick,8);if(m.tactic!=tid || !sedit::tactic_in_use(w,tid))miss("a new tactic opens",m.tactic);
    if(sedit::read_tactic(w,tid,sedit::TacticFieldUsable)!=1 || sedit::read_tactic(w,tid,sedit::TacticFieldLook)!=8)miss("usable, with the picture of the one it came from",sedit::read_tactic(w,tid,sedit::TacticFieldLook));
    write(TfText,sedit::TextTacticName,L"불벼락");write(TfText,sedit::TextTacticDesc,L"하늘에서 불이 떨어진다.");if(sedit::tactic_name(w,tid)!=L"불벼락" || shown_text(sedit::TextTacticDesc,tid)!=L"하늘에서 불이 떨어진다.")miss("the tactic's name and words");
    {const unsigned wait=sedit::read_tactic(w,tid,sedit::TacticFieldWait);click(HPlus,0x200+sedit::TacticFieldWait,now+=10000);if(sedit::read_tactic(w,tid,sedit::TacticFieldWait)!=(wait/4+1)*4)miss("대기 steps a day",sedit::read_tactic(w,tid,sedit::TacticFieldWait));}
    click(HAct,ActSiegeTactic,now+=10000);if(sedit::read_tactic(w,tid,sedit::TacticFieldSiege)!=1)miss("거점도 공격");shot(dir,L"84_new_tactic");
    {   // user 2026-12-23: 「시험전법」 stood on no formation, so nobody could choose it
        uint8_t *made=sedit::tactic_at(w,tid);
        {uint8_t was[8];memcpy(was,made+0x62,8);const uint8_t rally[8]={15,6,1,0,15,40,0,5};memcpy(made+0x62,rally,8);   // 격려 of the game
         const std::wstring s=tactic_sentence(made);if(s.find(L"위력 15")==std::wstring::npos || s.find(L"기간 10일")==std::wstring::npos || s.find(L"5단계 (25%)")==std::wstring::npos)miss("치1 is the power and the days, 치2 the steps");memcpy(made+0x62,was,8);}const size_t kept=edit::undo.size();const std::wstring fine=tactic_problem(made);if(!fine.empty())miss("a copied tactic has nothing wrong");
        set_tactic_field(tid,sedit::TacticFieldMask,0);set_tactic_field(tid,sedit::TacticFieldFamily,0);if(sedit::read_tactic_field(made,sedit::TacticFieldFamily))miss("the state of local704: no family");settle(now+=10000);if(tactic_problem(made).empty())miss("no formation is told");shot(dir,L"84b_tactic_no_form");
        {const size_t before=edit::undo.size();click(HAct,ActAllForms,now+=10000);if(sedit::read_tactic_field(made,sedit::TacticFieldFamily)!=1 || edit::undo.size()!=before+1)miss("모든 진형 gives a family too, one step",sedit::read_tactic_field(made,sedit::TacticFieldFamily));}
        if(!sedit::read_tactic_field(made,sedit::TacticFieldMask) || sedit::read_tactic_field(made,sedit::TacticFieldMask)!=all_forms(w) || !tactic_problem(made).empty())miss("모든 진형",sedit::read_tactic_field(made,sedit::TacticFieldMask));
        for(unsigned kind=1;kind<sedit::names::TacticKinds;++kind) {
            unsigned from=0;for(unsigned n=1;n<=sedit::MaxTactic && !from;++n)if(!sedit::spare_tactic(n) && sedit::read_tactic(w,n,0)==kind)from=n;
            if(!from || sedit::read_tactic_field(made,0)==kind)continue;
            const size_t before=edit::undo.size();pick_tactic_kind(tid,0,kind);if(sedit::read_tactic_field(made,0)!=kind || edit::undo.size()!=before+1)miss("a kind is taken in one step",kind);
            if(sedit::read_tactic(w,from,4) && !sedit::read_tactic_field(made,4))miss("a kind brings its values",kind);
        }
        undo_to(kept);
    }
    click(HAct,ActFull,now+=10000);click(HAct,ActFamily0+6,now+=10000);click(HAct,ActAbility2,now+=10000);if(sedit::read_tactic(w,tid,sedit::TacticFieldFamily)!=6 || sedit::read_tactic(w,tid,sedit::TacticFieldAbility)!=2)miss("계통 and 의존");
    click(HAct,ActLookPick,now+=10000);if(!m.look_pick || m.look_part)miss("그림과 글씨");click(HAct,ActLookPart0+LookIcon,now+=10000);pick(LLookPick,3);if(sedit::read_tactic(w,tid,sedit::TacticFieldLook)!=3 || m.look_part)miss("목록 아이콘",sedit::read_tactic(w,tid,sedit::TacticFieldLook));
    {   // map1224-62..64: the cut-in and the writing, from each of the places they can come from
        const auto value=[&](unsigned f) {return sedit::read_tactic(w,tid,f);};const size_t kept=edit::undo.size();
        click(HAct,ActLookPart0+LookCutTactic,now+=10000);for(int v:row_values[LLookPick])if(v && v!=static_cast<int>(sedit::CutShort) && !sedit::drawn_tactic(static_cast<unsigned>(v)))miss("a tactic without a cut-in is not in the list",v);
        pick(LLookPick,33);if(value(sedit::TacticFieldCut)!=33 || value(sedit::TacticFieldCutFace) || edit::undo.size()!=kept+1)miss("another tactic's cut-in, one step",value(sedit::TacticFieldCut));
        {const tactic_art::Pick p=tactic_art::cut_of(tid);if(p.kind!=tactic_art::KindCut || p.number!=33)miss("the battle asks for that picture",p.number);}
        set_tactic_art(tid,{{sedit::TacticFieldCutFace,12}});{const tactic_art::Pick p=tactic_art::cut_of(tid);if(p.kind!=tactic_art::KindLarge || p.number!=12)miss("a face goes before it",p.number);}++rev;settle(now+=10000);
        {   // a file of the player's: 200 x 100, red
            const unsigned wide=200,high=100;std::string b(54+wide*high*3,'\0');b[0]='B';b[1]='M';const uint32_t all=static_cast<uint32_t>(b.size()),at=54,head=40,ww=wide,hh=high;const uint16_t one=1,deep=24;
            memcpy(&b[2],&all,4);memcpy(&b[10],&at,4);memcpy(&b[14],&head,4);memcpy(&b[18],&ww,4);memcpy(&b[22],&hh,4);memcpy(&b[26],&one,2);memcpy(&b[28],&deep,2);for(size_t i=54;i<b.size();i+=3)b[i+2]=static_cast<char>(0xE0);
            if(!write_file(tactic_art::folder()+L"\\빨강.bmp",b))miss("the picture file could not be written");
        }
        click(HAct,ActLookPart0+LookCutFace,now+=10000);click(HAct,ActLookPart0+LookCutFile,now+=10000);shot(dir,L"85d_board_files");pick(LPicFiles,static_cast<int>(paste::files.empty()?0u:paste::files[0]));const uint32_t mine=value(sedit::TacticFieldCutFace);if(!sedit::own_face_number(mine) || !share::there(mine))miss("내 그림 파일 as the cut-in",mine);
        click(HAct,ActLookPart0+LookLetterTactic,now+=10000);click(HAct,ActLookPart0+LookLetterFile,now+=10000);pick(LPicFiles,static_cast<int>(paste::files.empty()?0u:paste::files[0]));const uint32_t word=value(sedit::TacticFieldLetter);if(!sedit::own_face_number(word) || word==mine || !share::there(word))miss("내 그림 파일 as the writing",word);
        {std::string z;std::vector<uint8_t> g;const uint32_t tag=share::shown(mine);if(!read_file(share::file_of(tag,0),z) || !share::picture_ok(z,0) || share::file_of(tag,1)!=share::file_of(tag,0))miss("the game's kind of file");
         face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(z.data()),z.size(),g);art::Image red;if(!art::read_page(g.data(),g.size(),0,red) || red.w!=1024 || red.h!=1024 || red.at(512,900)[0]<200 || red.at(512,900)[3]!=255 || red.at(512,100)[3])miss("red, standing on the lower edge, nothing above it");}
        settle(now+=10000);shot(dir,L"85b_tactic_art");same_after_file("the pictures of a tactic in the file");
        click(HAct,ActLetterName,now+=10000);{const tactic_art::Pick p=tactic_art::letter_of(tid,true);if(p.kind!=tactic_art::KindLarge || !share::there(static_cast<uint32_t>(p.number)))miss("이름으로 만들기",p.number);settle(now+=10000);shot(dir,L"85c_tactic_letter");
         click(HAct,ActLookClose,now+=10000);write(TfText,sedit::TextTacticName,L"새이름");click(HAct,ActLookPick,now+=10000);const tactic_art::Pick q=tactic_art::letter_of(tid,true);if(q.number==p.number || !q)miss("another name, another writing",q.number);if(tactic_art::letter_of(tid,false))miss("the list keeps its icon for this number");}
        click(HAct,ActLookPart0+LookLetterTactic,now+=10000);pick(LLookPick,40);{const tactic_art::Pick p=tactic_art::letter_of(tid,true);if(p.kind!=tactic_art::KindLetter || p.number!=40)miss("다른 전법 글씨",p.number);}
        click(HAct,ActCutOwn,now+=10000);if(tactic_art::cut_of(tid) || value(sedit::TacticFieldCut))miss("컷인 없음");
        {   // audit1226-13: nothing chosen = the big scene with the face of the leader; 「일반처럼 짧게」 = the short one; without the two places as before
            static int asked;static unsigned own_asked;const auto screen_was=tactic_art::next_screen;const auto person_was=tactic_art::next_person;const auto own_was=people::next_own;
            tactic_art::next_person=[](Obj)->int {return 0;};people::next_own=[](Obj)->uint64_t {++own_asked;return 7;};
            tactic_art::next_screen=[](Obj,int,int,uint64_t,int,Obj,Obj)->uint64_t {asked=tactic_art::hook_person(nullptr);return 5;};
            const auto face=[&](unsigned id) {asked=-1;if(tactic_art::hook_screen(nullptr,0,0,0,5,sedit::tactic_at(w,id),nullptr)!=5 || tactic_art::face_now)miss("the screen is the original's",id);return asked;};
            const auto big=[&](unsigned id) {return people::hook_own(sedit::tactic_at(w,id));};
            if(big(tid)!=1 || face(tid)!=1)miss("a new tactic comes big, with the face of its leader",static_cast<unsigned>(big(tid)));
            click(HAct,ActLookPart0+LookCutTactic,now+=10000);settle(now+=10000);shot(dir,L"85e_board_cut");if(row_values[LLookPick].size()<2 || row_values[LLookPick][1]!=static_cast<int>(sedit::CutShort))miss("일반처럼 짧게 is the second tile");
            pick(LLookPick,static_cast<int>(sedit::CutShort));if(value(sedit::TacticFieldCut)!=sedit::CutShort || big(tid)!=0 || face(tid)!=0 || tactic_art::cut_of(tid))miss("짧게",value(sedit::TacticFieldCut));
            settle(now+=10000);shot(dir,L"85f_cut_short");same_after_file("a short tactic in the file");
            set_tactic_art(tid,{{sedit::TacticFieldCut,33}});if(big(tid)!=1 || face(tid)!=0)miss("a chosen picture goes before the face");
            click(HAct,ActCutOwn,now+=10000);tactic_art::face_on=false;if(big(tid)!=0 || face(tid)!=0)miss("without the places as before");tactic_art::face_on=true;settle(now+=10000);shot(dir,L"85g_cut_leader");
            own_asked=0;if(big(40)!=7 || big(5)!=7 || own_asked!=2 || face(40)!=0)miss("a tactic of the original is the original's",own_asked);
            tactic_art::next_screen=screen_was;tactic_art::next_person=person_was;people::next_own=own_was;
        }
        undo_to(kept);if(value(sedit::TacticFieldCut) || value(sedit::TacticFieldCutFace) || value(sedit::TacticFieldLetter)!=sedit::LetterName)miss("되돌리기 brings the pictures back",value(sedit::TacticFieldLetter));
        for(const unsigned one:{40u,140u})if(tactic_art::cut_of(one) || tactic_art::letter_of(one,true) || tactic_art::letter_of(one,false))miss("a tactic nobody touched is the original's",one);
    }
    click(HAct,ActLookClose,now+=10000);if(m.look_pick)miss("닫기");
    shot(dir,L"85_tactic_full");same_after_file("the new tactic in the file");click(HAct,ActEasy,now+=10000);
    {const size_t kept=edit::undo.size();click(HAct,ActDropThing,now+=10000);click(HAct,ActDropThing,now+=100);if(sedit::tactic_in_use(w,tid) || edit::current.ops.size()!=ops)miss("the tactic is gone",static_cast<long long>(edit::current.ops.size()));undo_to(kept);if(sedit::tactic_name(w,tid)!=L"불벼락" || sedit::read_tactic(w,tid,sedit::TacticFieldLook)!=3)miss("the tactic is back");}
    undo_to(steps);if(edit::current.ops.size()!=ops || bytes_of(sedit::tactic_at(w,tid),0x10,0x70)!=tactic_was || sedit::tactic_looks()[tid] || sedit::tactic_arts()[tid].letter)miss("the tactic number is free again");
    m.tactic=0;
    // ---- 무장
    set_tab(TabBase);m.people_all=true;m.person=-1;m.plist_mode=0;settle(now+=10000);
    const unsigned who=sedit::free_new_person(w);if(!who)miss("a free officer number");
    const std::vector<uint8_t> slot_was=bytes_of(sedit::new_person_slot(w,who),0x10,0x198);
    // edui1227-1: nothing is made before 「이 무장 만들기」; name, force and city are chosen first, and they are one 되돌리기 with him
    click(HAct,ActNewPerson,now+=10000);shot(dir,L"86_new_officer_from");{POINT at{};if(find_hot(HAct,ActMakePerson,at))miss("nobody is made before one is chosen");}
    pick(LCopyPick,27);if(!m.mk_chosen || m.mk_from!=27 || edit::undo.size()!=steps || m.person>=0)miss("the chosen one only stands ready",m.mk_from);
    write(TfDraft,0,L"홍");click(HName,TfDraft<<8,now+=10000);push(EvKey,VK_TAB);settle(now+=10000);if(m.mk_name[0]!=L"홍" || m.text_field!=TfDraft || m.text_list!=1)miss("Tab goes on to 이름",m.text_list);
    write(TfDraft,1,L"길동");write(TfDraft,2,L"의적");click(HAct,ActMakeForce,now+=10000);shot(dir,L"86b_new_officer_force");
    unsigned joins=0;for(const int f:row_values[LCardForce])if(f && !joins)joins=static_cast<unsigned>(f);if(!joins)miss("the forces he can join");pick(LCardForce,static_cast<int>(joins));
    if(m.mk_force!=joins || sedit::base_force(w,m.mk_city)!=joins)miss("the city goes with the force",m.mk_city);
    click(HAct,ActMakeCity,now+=10000);if(row_values[LCardCity].size()<40)miss("the cities to start in",static_cast<long long>(row_values[LCardCity].size()));click(HAct,ActCardPickClose,now+=10000);
    shot(dir,L"86c_new_officer_ready");click(HAct,ActMakePerson,now+=10000);if(m.person!=static_cast<int>(who) || m.page!=CardMain || m.made!=who || edit::undo.size()!=steps+1)miss("made in one step, his card is open",static_cast<long long>(edit::undo.size()-steps));
    if(uint8_t *made=sedit::person_num(w,who)) {if(person_name_of(made).find(L"홍길동")!=0 || sedit::person_force_of(w,made)!=joins || place_of(w,made)!=m.mk_city)miss("with the name, the force and the city",sedit::person_force_of(w,made));}
    shot(dir,L"86d_new_officer_card");same_after_file("the officer made in one step in the file");undo_last();settle(now+=10000);if(sedit::person_num(w,who) || edit::current.ops.size()!=ops)miss("one 되돌리기 takes him away",static_cast<long long>(edit::current.ops.size()));
    click(HAct,ActPeopleAll,now+=10000);click(HAct,ActNewPerson,now+=10000);pick(LCopyPick,27);click(HAct,ActMakePerson,now+=10000);if(m.person!=static_cast<int>(who) || m.page!=CardMain)miss("a new officer opens on his card",m.person);
    uint8_t *p=sedit::person_num(w,who),*from=sedit::person_num(w,27);if(!p) {miss("the new officer");return;}
    if(memcmp(p+0xEC,from+0xEC,5) || sedit::field<uint16_t>(p,sedit::off::PersonTraits)!=sedit::field<uint16_t>(from,sedit::off::PersonTraits))miss("he has the abilities and traits of the chosen one");
    if(sedit::field<uint16_t>(p,sedit::off::PersonLikes) || sedit::field<uint8_t>(p,sedit::off::PersonStatus)!=sedit::StFree)miss("no ties, 재야",sedit::field<uint8_t>(p,sedit::off::PersonStatus));
    write(TfText,sedit::TextSurname,L"홍");write(TfText,sedit::TextGiven,L"길동");write(TfText,sedit::TextStyle,L"의적");
    if(person_name_of(p).find(L"홍길동")!=0)miss("the name everywhere");
    write(TfText,sedit::TextSurname,L"");if(sedit::person_text(p,sedit::TextSurname)!=L"홍")miss("the 성 cannot be empty: the game would show no name");
    for(unsigned page=0;page<6;++page) {click(HPage,page,now+=10000);const std::wstring to=page%2?L"길동":L"판서";write(TfText,sedit::TextGiven,to.c_str());if(sedit::person_text(p,sedit::TextGiven)!=to || m.page!=page)miss("the name is written at the top of every page",page);}
    if(m.page==5)click(HPage,5,now+=10000);if(m.page!=CardMain)miss("the open row pressed again goes back to the first",m.page);click(HPage,5,now+=10000);
    click(HAct,ActFemale,now+=10000);if(p[0xA9]!=1)miss("여성",p[0xA9]);click(HAct,ActMale,now+=10000);if(p[0xA9])miss("남성",p[0xA9]);
    click(HPage,0,now+=10000);click(HPlus,sedit::FieldCap,now+=10000);click(HAct,ActDeath1,now+=10000);if(p[0xB0]!=1)miss("수명",p[0xB0]);shot(dir,L"87b_years");click(HPage,5,now+=10000);
    shot(dir,L"87_new_officer");
    click(HAct,ActFaceGrid,now+=10000);if(!m.face_pick)miss("the face board opens");shot(dir,L"88_faces");
    {bool any=false;for(const HotRect &r:hots)any=any || r.id==HFaceCell;for(const Surface &f:surfaces)if(f.rev)for(const HotRect &r:f.hots)any=any || r.id==HFaceCell;
     if(any) {click(HAct,ActFaceKind0,now+=10000);scroll[LFaceGrid]=0;++rev;settle(now+=10000);click(HFaceCell,7,now+=10000);if(face_of(p)!=7)miss("a face is taken",face_of(p));}
     else printf("  no portraits here (SEDIT_FACES)\n");}
    click(HAct,ActFaceKind0+4,now+=10000);shot(dir,L"88d_no_own_faces");
    {   // the player's own picture: a file as 「무장 CG 추가 툴」 writes it (the zp1 of a portrait of the game stands in for it)
        const auto bust=faces_read::index.find(6000);std::vector<std::uint8_t> raw;const std::wstring was=faces_read::own_folder;
        if(bust!=faces_read::index.end() && faces_read::read(faces_read::pack(static_cast<unsigned>(bust->second.pack)),bust->second.offset,bust->second.size,raw)) {
            faces_read::own_folder=dir+L"\\own_";HANDLE h=CreateFileW(faces_read::own_path(3).c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,0,nullptr);DWORD put=0;
            if(h==INVALID_HANDLE_VALUE || !WriteFile(h,raw.data(),static_cast<DWORD>(raw.size()),&put,nullptr))miss("the picture of the check");if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);
            faces_read::index_own();++rev;settle(now+=10000);std::vector<std::uint8_t> own,game;
            if(!faces_read::decode(7003,own) || !faces_read::decode(6000,game) || own!=game)miss("an own picture is read");
            click(HFaceCell,7003,now+=10000);if(face_of(p)!=7003)miss("an own picture is taken",face_of(p));shot(dir,L"88e_own_face");
            undo_last();settle(now+=10000);if(face_of(p)==7003)miss("an own picture is undone",face_of(p));   // presses on faces in a row are one step
            DeleteFileW(faces_read::own_path(3).c_str());faces_read::index.erase(7003);faces_read::own_folder=was;
        }
    }
    {   // audit1226-11: a picture of the player's made into a face (tools/picture_maker.py puts the three files into the folder `made`): one to choose, all three sizes given to the game
        art::Image one;one.size(600,900);for(unsigned y=0;y<900;++y)for(unsigned x=0;x<600;++x) {uint8_t *q=one.at(x,y);const int dx=static_cast<int>(x)-300,dy=static_cast<int>(y)-230;const bool head=dx*dx+dy*dy<8100;q[0]=head?225:150;q[1]=head?185:30;q[2]=head?150:40;q[3]=head || (y>310 && std::abs(dx)<200)?255:0;}
        const art::FaceFrame frame=art::frame_default(one);const art::FaceImages i=art::face_images(one,frame);const art::FaceFiles z=art::face_parts(i);
        if(!(frame.cx>295 && frame.cx<305) || frame.cy<200 || frame.cy>300)miss("the face is found in a picture with an empty background",static_cast<long long>(frame.cx)*1000+static_cast<long long>(frame.cy));
        const auto a=[&](unsigned k,unsigned x,unsigned y){return i.part[k].at(x,y)[3];};
        if(a(0,121,500) || a(0,902,500) || a(1,12,500) || a(1,623,500) || a(1,300,900) || !a(0,512,700) || !a(1,318,700))miss("the places of the large and the middle one",a(0,512,700)<<8|a(1,318,700));
        for(unsigned y=0;y<512;y+=7)for(unsigned x=0;x<512;x+=7)if(a(2,x,y)!=255) {miss("the small one has no holes",y<<16|x);y=x=512;}
        if(i.part[2].at(242,225)[0]<200)miss("the head stands in the small one",i.part[2].at(242,225)[0]);
        uint32_t check[3];bool ok=z.good();for(unsigned k=0;k<3 && ok;++k) {check[k]=sedit::tag_hash(z.part[k].data(),z.part[k].size());ok=share::picture_ok(z.part[k],k);}
        if(!ok)miss("the three files are what the game's own tool makes");
        const uint32_t tag=sedit::face_tag(check);std::wstring file[3];for(unsigned k:{1u,2u,0u}) {wchar_t name[24];swprintf_s(name,L"\\%08x_%c.zp",tag,share::part_letter[k]);file[k]=share::made_folder()+name;if(!write_file(file[k],z.part[k]))miss("written",k);}
        share::look();uint32_t mine=0;for(const uint32_t n:share::faces_here())if(share::tag_of(n)==tag)mine=n;
        if(!mine || !share::there(mine))miss("a face of the player's own picture is there to choose",mine);
        for(unsigned k=0;k<3;++k)if(share::file_of(tag,k)!=file[k])miss("the game opens that size",k);
        const auto book=share::book.at;share::look();if(share::book.at!=book)miss("it keeps its number");
        DeleteFileW(file[1].c_str());share::loose.erase(tag);share::look();if(share::arts.count(tag))miss("a face that lost a size is not half shown");   // its tag speaks of all three
        for(const std::wstring &f:file)DeleteFileW(f.c_str());
    }
    {   // map1225-1 「이순신 얼굴 어디서 고르는거야」: the faces that came with a shared scenario are in the board, the pictures of its tactics are not. With a real .s14art beside the check, its pictures.
        share::prepare();share::look();const auto arts=share::arts;const auto book=share::book.at;const bool read_was=share::book_read;share::book_read=true;share::book.at.clear();
        bool any_face=false;for(const auto &a:share::arts)any_face=any_face || a.second.part[1].size;   // a clean folder has only the pictures of tactics the checks before made
        if(!any_face)for(uint32_t tag=1;tag<=8;++tag) {share::Art a;for(unsigned k=0;k<sedit::FaceParts;++k) {a.part[k].tag=tag;a.part[k].part=k;a.part[k].size=tag>6 && k==1?0u:9u;}share::arts[tag]=a;}
        uint32_t n=7000;size_t faces=0;std::vector<uint32_t> cuts;for(const auto &a:share::arts) {if(a.second.part[1].size)++faces;else cuts.push_back(n);share::book.at[n++]=a.first;}
        const auto cells=[&]() {std::vector<unsigned> v;const auto take=[&](const std::vector<HotRect> &h) {for(const HotRect &r:h)if(r.id==HFaceCell)v.push_back(r.arg);};take(hots);for(const Surface &f:surfaces)if(f.rev)take(f.hots);return v;};
        const auto redraw=[&]() {++rev;settle(now+=10000);};
        const std::vector<uint32_t> here=share::faces_here();if(here.size()!=faces)miss("every face of the scenario is offered",static_cast<long long>(here.size()));
        uint16_t &other=sedit::field<uint16_t>(from,0xA6);const uint16_t was=other;const uint32_t his=here[here.size()/2];other=static_cast<uint16_t>(his);++people_epoch;
        click(HAct,ActFaceKind0+4,now+=10000);redraw();shot(dir,L"88f_shared_faces");
        std::vector<unsigned> v=cells();for(const unsigned c:v)if(share::book.at.count(c) && !share::made_face(c))miss("신무장 그림 has only those of the game's tool",c);   // artmix1226: those of the scenarios are in 시나리오 그림 (scenario_editor_shelf_checks.inl)
        click(HAct,ActFaceKind0,now+=10000);redraw();
        for(const uint32_t c:cuts) {search[LFaceGrid]=L"#"+std::to_wstring(c);redraw();v=cells();if(std::find(v.begin(),v.end(),c)!=v.end())miss("a picture of a tactic is no face",c);}
        for(const uint32_t c:here) {search[LFaceGrid]=L"#"+std::to_wstring(c);redraw();v=cells();if(std::find(v.begin(),v.end(),c)==v.end()) {miss("every face of the scenario is under 모두",c);break;}}
        search[LFaceGrid]=person_name_of(from);redraw();v=cells();if(std::find(v.begin(),v.end(),his)==v.end())miss("a face is found by the name of who has it",v.empty()?0:v[0]);shot(dir,L"88g_face_by_name");
        click(HFaceCell,his,now+=10000);if(face_of(p)!=his)miss("the face of the scenario is taken",face_of(p));if(share::tag_of(his)!=share::book.at[his])miss("it is saved with its picture",share::tag_of(his));
        click(HAct,ActFaceGridClose,now+=10000);redraw();shot(dir,L"88h_his_face");undo_last();settle(now+=10000);if(face_of(p)==his)miss("and undone",face_of(p));
        click(HAct,ActFaceGrid,now+=10000);if(!m.face_pick || !search[LFaceGrid].empty())miss("the board opens again without the old search");
        other=was;++people_epoch;share::arts=arts;share::book.at=book;share::book_read=read_was;redraw();
    }
    click(HAct,ActFaceKind0,now+=10000);
    click(HAct,ActFaceGridClose,now+=10000);
    click(HAct,ActVoiceList,now+=10000);if(m.voice_pick!=1 || row_values[LVoicePick].size()!=sedit::VoiceMax+1)miss("every voice is in the list",static_cast<long long>(row_values[LVoicePick].size()));
    {const int v=p[0x14E]==7?8:7;pick(LVoicePick,v);if(p[0x14E]!=v || m.voice_pick!=1)miss("목소리: taken, the list stays",p[0x14E]);shot(dir,L"88b_voice_list");}
    click(HAct,ActVoiceKind0+2,now+=10000);click(HAct,ActVoiceKind0,now+=10000);click(HAct,ActVoiceClose,now+=10000);if(m.voice_pick)miss("the voice list closes");
    click(HAct,ActOwnList,now+=10000);pick(LVoicePick,30);if(p[0x14F]!=30)miss("an own voice",p[0x14F]);shot(dir,L"88c_own_voices");pick(LVoicePick,0);if(p[0x14F])miss("no own voice",p[0x14F]);
    if(!people_escape() || m.voice_pick)miss("Esc closes the voices");++rev;settle(now+=10000);
    write(TfText,sedit::TextBio,L"활빈당을 이끌었다.");if(shown_text(sedit::TextBio,who)!=L"활빈당을 이끌었다.")miss("열전");shot(dir,L"89_voice");same_after_file("the new officer in the file");
    {const size_t kept=edit::undo.size();click(HAct,ActDropThing,now+=10000);click(HAct,ActDropThing,now+=100);if(sedit::person_num(w,who) && sedit::person_number(p)==who)miss("the officer is gone",sedit::person_number(p));if(edit::current.ops.size()!=ops)miss("with his edits",static_cast<long long>(edit::current.ops.size()));
     undo_to(kept);if(!sedit::person_num(w,who) || person_name_of(p).find(L"홍길동")!=0)miss("the officer is back");}
    undo_to(steps);if(edit::current.ops.size()!=ops || bytes_of(sedit::new_person_slot(w,who),0x10,0x198)!=slot_was)miss("the slot is empty as it was",static_cast<long long>(edit::current.ops.size()));
    // 집중 편집: 새 무장 opens beside the table
    set_tab(TabBase);if(!m.table)click(HAct,ActTable,now+=10000);click(HAct,ActNewPerson,now+=10000);pick(LCopyPick,0);click(HAct,ActMakePerson,now+=10000);if(m.person!=static_cast<int>(who) || !m.table)miss("집중 편집 makes one too",m.person);shot(dir,L"8a_table_new_officer");
    undo_to(steps);if(m.table)click(HAct,ActTable,now+=10000);
    m.people_all=false;close_person();set_tab(TabBase);settle(now+=10000);
}
