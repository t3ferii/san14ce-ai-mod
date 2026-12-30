// artmix1226 「시나리오 그림」: the pictures inside the .s14art files of the scenario folder, with the names their scenarios give them, on the boards of faces, cut-ins and
// writings. Looking takes no number and writes no file. A picture that is chosen gets a number of this PC (share::take), and the next save puts it into the scenario's own
// .s14art beside whatever else it uses, so pictures of several scenarios and of the player's own end in one file. Included by scenario_editor_people_pages.inl.
// Edit frame only; the reader's worker asks share::board_bytes.
namespace shelf {
enum Kind:unsigned {Cut=1,Face,Writing,Mark};   // Mark: edui1228-6, the picture of a formation
struct Picture {uint32_t tag=0;unsigned kind=0,number=0;std::wstring name,key;};   // number: the one it has in its own scenario
struct File {std::wstring path,title;bool preset=false;std::vector<Picture> pictures;};
static std::vector<File> files;static bool looked,unsure;   // unsure: a name could not be told because it is changed in what is being edited now
static const wchar_t *kind_word(unsigned kind) {return kind==Face?L"얼굴":kind==Writing?L"글씨":kind==Mark?L"진형":L"컷인";}
static bool wide_page(uint32_t tag) {   // a picture no line of a scenario speaks of: its shape says whether it is a writing
    static std::map<uint32_t,bool> known;const auto was=known.find(tag);if(was!=known.end())return was->second;
    std::string z;std::vector<uint8_t> g;art::Image page;
    if(!share::art_bytes(tag,2,z))return false;   // not read this time: asked again
    return known[tag]=face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(z.data()),z.size(),g) && art::read_page(g.data(),g.size(),0,page) && page.w>=page.h*3;
}
// A name as that scenario shows it: its own words, else those of the original. Empty = nobody here knows (the word is changed in what is being edited now).
using Words=std::map<std::pair<unsigned,unsigned>,uint32_t>;
static bool changed_here(unsigned a,unsigned kind) {EditGuard guard;const bool yes=edit::current.find_keyed(sedit::OpKind::Text,a,kind)!=nullptr;unsure=unsure || yes;return yes;}
// The officers of a scenario stand in the body of its file: the original one of this PC with what the scenario changed in it. An imported one (`body`) has all its names there and no
// line of words for them, so the same number is 이순신 there and 아회남 in the original (artmix1226-5). Not the world on the screen: that is another scenario.
struct Officers {bool known=false;std::map<unsigned,std::pair<std::wstring,std::wstring>> name;};
static std::map<int,std::string> bodies;   // the original ones, while the folder is read
static Officers officers_of(const sedit::Scenario &s) {
    using namespace sedit::seat_body;Officers out;auto b=bodies.find(s.base);
    if(b==bodies.end()) {std::string file,plain;size_t head=0;if(s.base<1 || !read_original(s.base,file) || !scenario_body::unpack(file,head,plain))plain.clear();b=bodies.emplace(s.base,std::move(plain)).first;}
    std::string body=b->second;Place t;if(body.empty() || (!s.body.empty() && scenario_body::apply_line(body,s.body)!=scenario_body::Good) || !places(body,t))return out;
    out.known=true;for(size_t k=0;k<PersonRows;++k) {const size_t at=PersonAt+k*PersonRow;if(const unsigned n=u16(body,at+0x96))out.name[n]={words(body,at,7),words(body,at+0x0E,7)};}
    return out;
}
static std::wstring officer_word(const sedit::World &w,const Words &words,const Officers &all,bool own_body,unsigned n) {
    std::wstring out;const auto is=all.name.find(n);
    for(const unsigned kind:{static_cast<unsigned>(sedit::TextSurname),static_cast<unsigned>(sedit::TextGiven)}) {
        const auto t=words.find({n,kind});if(t!=words.end()) {out+=sedit::text_of(t->second);continue;}
        if(sedit::new_number_ok(n))continue;   // a new one: the officer of that number here is another
        if(is!=all.name.end()) {out+=kind==sedit::TextSurname?is->second.first:is->second.second;continue;}
        if(own_body || changed_here(n,kind))return {};   // its names cannot be read here: no name rather than a wrong one
        out+=sedit::person_text(sedit::person_num(w,n),kind);
    }
    return out;
}
static std::wstring tactic_word(const sedit::World &w,const Words &words,unsigned id) {
    const auto t=words.find({id,static_cast<unsigned>(sedit::TextTacticName)});if(t!=words.end())return sedit::text_of(t->second);
    return changed_here(id,sedit::TextTacticName) || sedit::made_tactic(id)?std::wstring():sedit::tactic_name(w,id);
}
static void read_names(const sedit::World &w,File &f) {
    const size_t slash=f.path.rfind(L'\\'),dot=f.path.rfind(L'.');const std::wstring stem=f.path.substr(slash+1,dot-slash-1);
    std::string text;sedit::Scenario s;const bool have=read_file(f.path.substr(0,dot)+ShareExtension,text) && library::parsed(text,s);
    f.title=(f.preset?L"프리셋 · ":L"")+(have && !s.name.empty()?s.name:stem);
    std::map<uint32_t,Picture *> of;for(Picture &p:f.pictures)of[p.tag]=&p;
    if(have) {
        const sedit::Tags tags=sedit::tags_of(s.edits.ops,sedit::NumberFace);Words words;
        for(const sedit::Op &o:s.edits.ops)if(o.kind==sedit::OpKind::Text)words[{o.a,o.b}]=o.c;
        const auto said=[&](uint32_t number,unsigned kind,const std::wstring &name) {
            const auto t=tags.find(number);const auto p=t!=tags.end()?of.find(t->second):of.end();if(p==of.end())return;
            Picture &x=*p->second;x.number=number;if(!x.kind)x.kind=kind;
            if(name.empty())return;
            if(x.name.empty())x.name=name;
            x.key+=name+L" ";
        };
        const auto wears=[](const sedit::Op &o) {return o.kind==sedit::OpKind::PersonFieldSet && o.b==sedit::FieldFace && sedit::own_face_number(o.c);};
        const Officers all=std::any_of(s.edits.ops.begin(),s.edits.ops.end(),[&](const sedit::Op &o) {return wears(o) && !sedit::new_number_ok(o.a);})?officers_of(s):Officers();
        for(const sedit::Op &o:s.edits.ops)if(wears(o))said(o.c,Face,officer_word(w,words,all,!s.body.empty(),o.a));
        for(const sedit::Op &o:s.edits.ops)if(o.kind==sedit::OpKind::TacticDef && (o.b==sedit::TacticFieldCutFace || o.b==sedit::TacticFieldLetter) && sedit::own_face_number(o.c))said(o.c,o.b==sedit::TacticFieldLetter?Writing:Cut,tactic_word(w,words,o.a));
        for(const sedit::Op &o:s.edits.ops)if(o.kind==sedit::OpKind::FormBase && o.b==sedit::FormBaseMark && sedit::own_face_number(o.c)) {const auto t=words.find({o.a,static_cast<unsigned>(sedit::TextShipName)});said(o.c,Mark,t!=words.end()?sedit::text_of(t->second):std::wstring());}
    }
    unsigned count[5]={};
    for(Picture &p:f.pictures) {
        if(!p.kind) {const share::Guard hold;const auto a=share::arts.find(p.tag);if(a!=share::arts.end() && a->second.part[1].size)p.kind=Face;}   // audit1226-11: only a face has a middle size
        if(!p.kind)p.kind=wide_page(p.tag)?Writing:Cut;
        ++count[p.kind];if(p.name.empty())p.name=kind_word(p.kind)+std::wstring(L" ")+std::to_wstring(count[p.kind]);
        p.key+=p.name+L" "+f.title;
    }
    std::stable_sort(f.pictures.begin(),f.pictures.end(),[](const Picture &a,const Picture &b) {return a.kind!=b.kind?a.kind<b.kind:a.number<b.number;});
}
struct Kept {share::Stamp art,words;File file;};   // a scenario is read again only when one of its two files changed (four of them took 0.4 s)
static std::map<std::wstring,Kept> kept;static unsigned reads;   // files read so far
static std::vector<const File *> first;static std::map<uint32_t,std::wstring> keys;   // the scenario with the most pictures speaks first: one that took a few of them has its own officers behind them. keys: every name a picture has anywhere, to be found by
static void look() {
        share::look();looked=true;files.clear();const sedit::World w=game_world();
    {
        const share::Guard hold;
        for(const auto &a:share::art_files) {
            if(a.first.find(L"\\삭제됨\\")!=std::wstring::npos)continue;
            File f;f.path=a.first;f.preset=a.first.find(L"\\프리셋\\")!=std::wstring::npos;
            for(size_t i=0;i+sedit::FaceParts<=a.second.parts.size();i+=sedit::FaceParts) {Picture p;p.tag=a.second.parts[i].tag;p.kind=a.second.parts[i+1].size?Face:0u;f.pictures.push_back(p);}
            if(!f.pictures.empty())files.push_back(std::move(f));
        }
    }
    std::map<std::wstring,Kept> now;
    for(File &f:files) {
        Kept k;const bool stamped=share::stamp_of(f.path,k.art);share::stamp_of(f.path.substr(0,f.path.rfind(L'.'))+ShareExtension,k.words);
        const auto was=kept.find(f.path);if(stamped && was!=kept.end() && was->second.art==k.art && was->second.words==k.words) {f=was->second.file;now[f.path]=was->second;continue;}
        unsure=false;read_names(w,f);++reads;if(stamped && !unsure) {k.file=f;now[f.path]=k;}
    }
    kept.swap(now);bodies.clear();
    std::stable_sort(files.begin(),files.end(),[](const File &a,const File &b) {return a.preset!=b.preset?b.preset:a.title<b.title;});
    std::map<std::wstring,unsigned> named;for(const File &f:files)++named[f.title];
    for(File &f:files)if(named[f.title]>1) {const size_t slash=f.path.rfind(L'\\');f.title+=L" ("+f.path.substr(slash+1,f.path.rfind(L'.')-slash-1)+L")";}   // two of one name: with the name of the file
    first.clear();keys.clear();for(const File &f:files) {first.push_back(&f);for(const Picture &p:f.pictures)keys[p.tag]+=p.key+L" ";}
    std::stable_sort(first.begin(),first.end(),[](const File *a,const File *b) {return a->pictures.size()>b->pictures.size();});
    size_t n=0;for(const File &f:files)n+=f.pictures.size();
    editor_log("scenario_editor_shelf",static_cast<unsigned>(files.size()),static_cast<unsigned>(n));
}
static bool fits(unsigned want,unsigned kind) {return want==Cut?kind!=Writing && kind!=Mark:kind==want;}   // a face can be a cut-in too (it has the same large size)
static const File *chosen() {for(const File &f:files)if(f.path==m.shelf_from)return &f;return nullptr;}
static std::vector<const Picture *> list(unsigned want) {   // each picture once: a scenario that was saved under two names holds the same ones
    std::vector<const Picture *> out;std::set<uint32_t> seen;const File *one=chosen();
    for(const File *f:first)if(!one || f==one)for(const Picture &p:f->pictures)if(fits(want,p.kind) && seen.insert(p.tag).second)out.push_back(&p);
    std::stable_sort(out.begin(),out.end(),[](const Picture *a,const Picture *b) {return a->kind<b->kind;});return out;
}
static const Picture *find(uint32_t tag) {   // as the board shows it: of the scenario that is chosen, else of the first that has it
    if(const File *one=chosen())for(const Picture &p:one->pictures)if(p.tag==tag)return &p;
    for(const File *f:first)for(const Picture &p:f->pictures)if(p.tag==tag)return &p;
    return nullptr;
}
static std::wstring count_words(const File &f,unsigned want) {
    unsigned n[5]={};for(const Picture &p:f.pictures)++n[p.kind];
    return want==Face?std::to_wstring(n[Face])+L"장":want==Writing?std::to_wstring(n[Writing])+L"장":L"컷인 "+std::to_wstring(n[Cut])+L" · 얼굴 "+std::to_wstring(n[Face]);
}
}
// The board from y down: which scenario, the search, the pictures. `now` = the picture number the officer or the tactic has.
static void shelf_board(unsigned want,uint32_t now,double y) {
    using namespace gfx;
    if(!shelf::looked)shelf::look();
    const shelf::File *one=shelf::chosen();const std::vector<const shelf::Picture *> all=shelf::list(want);
    {const Why why(L"그림이 든 시나리오가 아직 없습니다. 공유받은 .s14scn과 .s14art를 시나리오 폴더에 함께 넣으세요.");button(24,y,432,30,L"",HAct,ActShelfFrom,!shelf::files.empty(),m.shelf_open,SPlain,FSmall);}
    fit_text(34,y,300,30,one?one->title:std::wstring(L"모든 시나리오"),FBody,shelf::files.empty()?tone::Off:tone::Text,DT_LEFT);
    text(334,y,112,30,std::to_wstring(all.size())+L"장  "+(m.shelf_open?L"▲":L"▼"),FSmall,tone::Muted,DT_RIGHT);
    const double top=y+38;
    if(m.shelf_open) {
        std::vector<Row> rows;Row every;every.text=L"모든 시나리오";every.value=0;every.selected=!one;rows.push_back(every);
        for(size_t i=0;i<shelf::files.size();++i) {
            bool any=false;for(const shelf::Picture &p:shelf::files[i].pictures)any=any || shelf::fits(want,p.kind);
            if(!any)continue;
            Row r;r.text=shelf::files[i].title;r.right=shelf::count_words(shelf::files[i],want);r.value=static_cast<int>(i)+1;r.selected=one==&shelf::files[i];rows.push_back(r);
        }
        list_box(LShelf,24,top,432,852-top,rows);return;
    }
    search_box(LLookPick,24,top,432);
    const uint32_t mine=share::tag_of(now);std::vector<Row> rows;
    for(const shelf::Picture *p:all) {Row r;r.text=p->name;r.key=one?p->key:shelf::keys[p->tag];r.value=static_cast<int>(share::board_place(p->tag));r.number=ArtShelf+static_cast<unsigned>(r.value);r.selected=mine && p->tag==mine;rows.push_back(r);}
    const bool seek=filter_rows(LLookPick,rows);
    std::vector<int> &values=row_values[LLookPick];values.clear();for(const Row &r:rows)values.push_back(r.value);
    const double grid=top+38,high=806-grid;const int across=want==shelf::Writing?2:want==shelf::Face?5:4,down=want==shelf::Writing?6:4;const double box=want==shelf::Writing?51:want==shelf::Face?78:94;
    tile_box(LLookPick,grid,high,across,down,rows.size(),[&](size_t at,double x,double ty,double wide,bool hv) {
        const Row &r=rows[at];const uint32_t edge=r.selected?tone::Accent:hv?tone::Gold:tone::GoldDim;
        if(want==shelf::Writing)draw_wide(r.number,L"…",x,ty,wide,box,edge);else draw_picture(r.number,L"…",x+(wide-box)/2,ty,box,edge);
        fit_text(x,ty+box,wide,24,r.text,FTiny,r.selected?tone::AccentHi:hv?tone::Text:tone::Muted,DT_CENTER);
        if(r.selected)chosen_spot(HRow,(LLookPick<<16)|static_cast<unsigned>(at));
    });
    if(rows.empty())para(38,grid+14,404,200,seek?std::wstring(L"맞는 그림이 없습니다. 무장이나 전법, 시나리오의 이름으로 찾습니다."):shelf::files.empty()?
        std::wstring(L"그림이 든 시나리오가 아직 없습니다.\n\n1. 공유받은 .s14scn 파일과 .s14art 파일을 게임 폴더의 AI_TacticsMod\\시나리오 폴더에 함께 넣으세요.\n2. 「시나리오 그림」을 다시 누르세요."):
        L"고른 시나리오에는 "+std::wstring(shelf::kind_word(want))+L" 그림이 없습니다.",FSmall,tone::Muted);
    para(24,814,432,38,want==shelf::Face?L"누르면 얼굴이 바로 바뀝니다. 원래 시나리오는 그대로입니다. 저장하면 고른 그림만 내 .s14art에 담깁니다.":
        want==shelf::Writing?L"누르면 이 전법의 글씨가 바뀝니다. 이름과 글자 수가 달라도 그림 그대로 나옵니다. 저장하면 고른 그림만 내 .s14art에 담깁니다.":
        L"누르면 이 전법의 컷인이 바뀝니다. 앞은 전법 컷인, 뒤는 무장 얼굴입니다. 저장하면 고른 그림만 내 .s14art에 담깁니다.",FTiny,tone::Muted);
}
static void shelf_opened(uint32_t now) {   // the tab was pressed: the folder is read again, and the picture in use comes into view
    shelf::look();m.shelf_open=false;scroll[LLookPick]=0;search[LLookPick].clear();
    const uint32_t tag=share::tag_of(now);if(tag && shelf::find(tag))reveal[LLookPick]=static_cast<int>(share::board_place(tag));
}
static void set_tactic_art(unsigned id,std::initializer_list<std::pair<unsigned,uint32_t>> values);
static void shelf_picked(unsigned about,unsigned place) {
    const uint32_t tag=share::board_tag(place);const shelf::Picture *p=shelf::find(tag);if(!tag || !p)return;
    std::wstring why;const std::wstring name=L"「"+p->name+L"」";const uint32_t wanted=p->number;
    if(about>>24==AbPerson) {
        const unsigned n=target(about,AbPerson);if(!n)return;
        const uint32_t face=share::take(tag,wanted,why);if(!face) {session::say(why);return;}
        if(live_person_field(n,sedit::FieldFace,face))session::say(name+L" 그림으로 바꿨습니다. 마음에 들면 「닫기」를 누르세요.");
        return;
    }
    const unsigned id=target(about,AbTactic),part=m.look_part;if(!id)return;
    const bool writing=part==LookLetterShared;const uint32_t n=share::take(tag,wanted,why);   // a writing for another count of letters too: the battle goes by the picture (tactic_art::letters_of)
    if(!n) {session::say(why);return;}
    m.look_part=0;
    if(writing)set_tactic_art(id,{{sedit::TacticFieldLetter,n}});else set_tactic_art(id,{{sedit::TacticFieldCutFace,n}});
    session::say(name+(writing?L" 글씨를":L" 그림을")+L" 넣었습니다. 시나리오를 저장하면 내 .s14art 파일에 함께 담깁니다.");
}
static unsigned picture_tab(uint32_t number,bool writing) {   // where a picture of a tactic came from: the tab that opens first
    if(!writing && share::theirs(number))return LookCutFace;
    {const share::Guard hold;const auto a=share::arts.find(share::tag_of(number));if(a!=share::arts.end() && !a->second.loose)return writing?LookLetterShared:LookCutShared;}
    return writing?LookLetterFile:LookCutFile;
}
